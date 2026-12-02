#pragma once
#include "core.h"
#include <condition_variable>
#include <mutex>
#include <optional>
#include <thread>

namespace pgjr
{
// Owns one background writer for this explicit workspace path. GUI submits value
// snapshots only; the worker never accesses widgets, sessions, passwords or libpq.
// Keeps the latest two atomic checkpoints; restore ignores snapshots predating a
// normal settings save. Destruction joins; flush reports IO failure to its caller.
class WorkspaceRecovery
{
  public:
    explicit WorkspaceRecovery(std::filesystem::path settings);
    ~WorkspaceRecovery();
    static std::optional<Json> restore(const std::filesystem::path &settings);
    void submit(Json workspace);
    void flush();
    std::string error();
  private:
    void run();
    std::filesystem::path settings_;
    std::mutex mutex_;
    std::condition_variable cv_;
    std::optional<Json> pending_;
    bool writing_ = false, stopping_ = false;
    std::string error_, last_;
    std::thread worker_;
};
}
