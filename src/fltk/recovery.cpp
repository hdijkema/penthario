#include "recovery.h"
#include "recovery_stamp.h"
#include <stdexcept>

namespace pgjr
{
namespace
{
std::string stamp(const std::filesystem::path &path)
{
    return std::filesystem::exists(path) ? detail::recoveryStamp(std::filesystem::last_write_time(path).time_since_epoch().count()) : "missing";
}
std::filesystem::path checkpoint(const std::filesystem::path &settings)
{
    auto file=settings; file+=".recovery"; return file;
}
// Validate the recovery envelope before handing restored content to the GUI loader.
Json envelope(const std::filesystem::path &file)
{
    auto value=Json::parse(readFile(file));
    if(value.value("version",0)!=1 || !value.contains("base") || !value["base"].is_string() ||
       !value.contains("workspace") || !value["workspace"].is_object() ||
       !value["workspace"].contains("tabs") || !value["workspace"]["tabs"].is_array())
        throw std::runtime_error("Invalid SQL recovery checkpoint");
    for(const auto &tab : value["workspace"]["tabs"])
    {
        const auto text=tab.at("sql").get<std::string>();
        if(text.size()>8*1024*1024 || text.find('\0')!=std::string::npos)
            throw std::runtime_error("Invalid SQL recovery text");
    }
    return value;
}
}
WorkspaceRecovery::WorkspaceRecovery(std::filesystem::path settings)
    : settings_(std::move(settings)),worker_([this] { run(); }) {}
WorkspaceRecovery::~WorkspaceRecovery()
{
    { std::lock_guard<std::mutex> lock(mutex_); stopping_=true; }
    cv_.notify_all(); worker_.join();
}
std::optional<Json> WorkspaceRecovery::restore(const std::filesystem::path &settings)
{
    const auto primary=checkpoint(settings);
    auto previous=primary; previous+=".previous";
    bool damaged=false;
    for(const auto &file : {primary,previous})
    {
        if(!std::filesystem::exists(file)) continue;
        try
        {
            const auto value=envelope(file);
            if(value.at("base")==stamp(settings)) return value.at("workspace");
            // A valid but stale checkpoint must not replace a newer normal save.
            return {};
        }
        catch(const std::exception &) { damaged=true; }
    }
    if(damaged) throw std::runtime_error("SQL recovery checkpoints could not be read; original files were preserved.");
    return {};
}
void WorkspaceRecovery::submit(Json workspace)
{
    Json value={{"version",1},{"base",stamp(settings_)},{"workspace",std::move(workspace)}};
    { std::lock_guard<std::mutex> lock(mutex_); pending_=std::move(value); }
    cv_.notify_all();
}
void WorkspaceRecovery::flush()
{
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock,[this] { return !pending_ && !writing_; });
    if(!error_.empty()) throw std::runtime_error(error_);
}
std::string WorkspaceRecovery::error()
{
    std::lock_guard<std::mutex> lock(mutex_); return error_;
}
// Coalesce pending snapshots. Serialize/write off the GUI thread; atomic publication
// leaves the old checkpoint intact if interrupted, with one validated previous copy.
void WorkspaceRecovery::run()
{
    for(;;)
    {
        Json value;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock,[this] { return stopping_ || pending_; });
            if(!pending_) return;
            value=std::move(*pending_); pending_.reset(); writing_=true;
        }
        std::string failure;
        try
        {
            // Never replace a recoverable checkpoint with text the workspace
            // loader would reject on restart, even if a large paste reached the editor.
            for(const auto &tab : value.at("workspace").at("tabs"))
            {
                const auto &text=tab.at("sql").get_ref<const std::string &>();
                if(text.size()>8*1024*1024 || text.find('\0')!=std::string::npos)
                    throw std::runtime_error("SQL recovery requires at most 8 MiB per tab without NUL.");
            }
            const auto serialized=value.dump();
            if(serialized.size()>64*1024*1024) throw std::runtime_error("SQL recovery exceeds 64 MiB.");
            if(serialized!=last_)
            {
                const auto file=checkpoint(settings_);
                if(!file.parent_path().empty()) std::filesystem::create_directories(file.parent_path());
                if(std::filesystem::exists(file))
                {
                    std::optional<Json> old;
                    try { old=envelope(file); } catch(const std::exception &) {}
                    if(old) { auto previous=file; previous+=".previous"; writeFile(previous,old->dump()); }
                }
                writeFile(file,serialized); last_=serialized;
            }
        }
        catch(const std::exception &ex) { failure=ex.what(); }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            error_=std::move(failure); writing_=false;
        }
        cv_.notify_all();
    }
}
}
