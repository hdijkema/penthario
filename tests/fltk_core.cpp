#include "core.h"
#include "session.h"
#include "tool_job.h"
#include "query_library.h"
#include "xlsx_writer.h"
#include "recovery.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <thread>
#ifdef _WIN32
#include <windows.h>
#endif

void require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
std::vector<pgjr::Event> wait(pgjr::Session &session)
{
    std::vector<pgjr::Event> events;
    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(15);
    bool complete = false;
    while (std::chrono::steady_clock::now() < deadline)
    {
        for (auto &e : session.poll())
        {
            if (e.kind == pgjr::Event::Finished || e.kind == pgjr::Event::Connected ||
                e.kind == pgjr::Event::ConnectionError)
                complete = true;
            events.push_back(std::move(e));
        }
        if (complete)
            return events;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    throw std::runtime_error("Session timeout");
}
int main(int argc, char **argv)
{
    try
    {
        if (argc == 3 && std::string(argv[1]) == "--xlsx-fixture")
        {
            pgjr::Section section;
            section.title = "Exact values";
            section.columns = {"numeric", "formula text", "Unicode", "empty", "NULL"};
            pgjr::Cell number;
            number.text = "9007199254740993.125";
            pgjr::Cell formula;
            formula.text = "=1+2";
            pgjr::Cell unicode;
            unicode.text = "café ☃";
            pgjr::Cell empty;
            pgjr::Cell null;
            null.null = true;
            section.rows = {{number, formula, unicode, empty, null}};
            section.status = "SELECT 1";
            pgjr::exportXlsx(std::filesystem::u8path(argv[2]), {section}, {220, 180, 150, 80, 80});
            return 0;
        }
        std::string error;
        pgjr::Profile first;
        first.id = "credential-contract";
        auto changed = first;
        changed.database = "other";
        require(pgjr::credentialKey(first) == pgjr::credentialKey(changed),
                "Credential sharing across databases");
        changed.host = "other-server";
        require(pgjr::credentialKey(first) != pgjr::credentialKey(changed),
                "Credentials bound to server host");
        require(!pgjr::Json(first).contains("password"), "Passwords excluded from JSON");
        auto statements =
            pgjr::splitSql("-- @resultaat: First\nSELECT ';'; /* /* nested */ ok */ SELECT $$a;b$$;", error);
        require(error.empty() && statements.size() == 2 && statements.front().title == "First",
                "SQL splitter/annotation");
        const std::string named = "-- @resultaat: First\r\n/* -- @resultaat: ignored */\r\n--  @RESULTAAT: Last\r\nSELECT '-- @resultaat: literal';\r\n-- @resultaat: Next\r\nSELECT $$-- @resultaat: body$$;";
        statements = pgjr::splitSql(named, error);
        require(error.empty() && statements.size() == 2 && statements[0].title == "Last" && statements[1].title == "Next" &&
                    statements[0].result_names.size() == 2 && statements[1].result_names.size() == 1,
                "Result annotations use leading line comments only and handle CRLF");
        for (const auto &statement : statements)
            for (const auto &range : statement.result_names)
                require(range.first >= statement.offset && range.last <= statement.offset + statement.sql.size() &&
                            named.substr(range.first, range.last - range.first).find_first_of("\r\n") == std::string::npos,
                        "Result-name ranges are absolute byte ranges excluding line endings");
        pgjr::splitSql("SELECT 'open", error);
        require(!error.empty(), "Unterminated SQL must fail");
        const std::string script="-- before\nSELECT ';';\n/* nested /* ; */ */ SELECT $$a;b$$;\nSELECT 3;";
        const auto parts=pgjr::splitSql(script,error);
        auto range=pgjr::executionRange(script,script.find("$$a"),{},pgjr::QueryAction::Statement,error);
        require(error.empty() && script.substr(range.first,range.last-range.first)==parts[1].sql,
                "Current statement respects quoted semicolons and nested comments");
        range=pgjr::executionRange(script,script.size(),{0,6},pgjr::QueryAction::Statement,error);
        require(range.first==parts[2].offset,"Statement scope ignores a selection in another statement");
        range=pgjr::executionRange(script,0,{},pgjr::QueryAction::Selection,error);
        require(!error.empty() && range.first==range.last,"Empty selection never executes the script");
        range=pgjr::executionRange(script,0,{3,9},pgjr::QueryAction::Script,error);
        require(range.first==0 && range.last==script.size(),"Script scope ignores cursor and selection");
        range=pgjr::executionRange(script,0,{3,9},pgjr::QueryAction::Explain,error);
        require(range.first==3 && range.last==9,"Explain uses exactly the selected range");
        require(pgjr::sqlBytePosition("a\xc3\xa9\xf0\x9f\x8c\xb7z",4)==7,
                "PostgreSQL character positions map to UTF-8 bytes");
        require(pgjr::quoteIdentifier("a\"b") == "\"a\"\"b\"", "Identifier escaping");
        require(pgjr::csvField("a\"b") == "\"a\"\"b\"", "CSV escaping");
        require(pgjr::sqlJavascriptArray("SELECT \"name\", 'a\\b';\nFROM people;") ==
                    "[\n  \"SELECT \\\"name\\\", 'a\\\\b';\",\n  \"FROM people;\"\n]",
                "SQL JavaScript array has readable lines and escaped quotes/backslashes");
        const std::vector<std::string> javascript_cases = {
            "", "SELECT 1;", "\n", "\nSELECT 1;\n\n", "SELECT 1;\r\n-- comment\r\n",
            "SELECT '\r\t\b\f';", std::string("a\0b", 3),
            "-- caf\u00e9 \U0001f337\nSELECT $$quotes ' \" \\ ;$$;\n-- final comment",
            "SELECT '\u2028\u2029';", "SELECT 'unfinished"
        };
        for (const auto &sql : javascript_cases)
        {
            const auto encoded = pgjr::sqlJavascriptArray(sql);
            const auto lines = pgjr::Json::parse(encoded);
            require(lines.is_array() && !lines.empty(), "JavaScript copy is always an array of strings");
            std::string restored;
            for (std::size_t i = 0; i < lines.size(); ++i)
            {
                if (i) restored += '\n';
                restored += lines[i].get<std::string>();
            }
            require(restored == sql, "JavaScript array joined with LF restores every SQL byte");
        }
        require(pgjr::sqlJavascriptArray("caf\u00e9 \U0001f337").find("caf\u00e9 \U0001f337") != std::string::npos &&
                    pgjr::sqlJavascriptArray("\u2028\u2029") == "[\n  \"\\u2028\\u2029\"\n]",
                "JavaScript copy preserves readable Unicode and escapes JS line separators");
        bool invalid_javascript_utf8 = false;
        try { pgjr::sqlJavascriptArray(std::string("\xff", 1)); }
        catch (const pgjr::Json::type_error &) { invalid_javascript_utf8 = true; }
        require(invalid_javascript_utf8, "Invalid UTF-8 is reported rather than silently changing SQL");
        auto temp =
            std::filesystem::temp_directory_path() / std::filesystem::u8path("pgjr-test-" + pgjr::newId());
        std::filesystem::create_directory(temp);
        pgjr::writeFile(temp / "data.json", "first");
        pgjr::writeFile(temp / "data.json", "second");
        require(pgjr::readFile(temp / "data.json") == "second", "Atomic file replacement");
        // A real existing settings file exercises the native file-clock baseline,
        // while a later normal save invalidates precisely that checkpoint.
        const auto stamped_settings=temp/"stamped-workspace.json";
        pgjr::writeFile(stamped_settings,"{}");
        const auto original_stamp=std::filesystem::last_write_time(stamped_settings);
        {
            pgjr::WorkspaceRecovery recovery(stamped_settings);
            recovery.submit({{"tabs",pgjr::Json::array({{{"sql","SELECT 'clock';"}}})}});
            recovery.flush();
        }
        require(pgjr::WorkspaceRecovery::restore(stamped_settings).has_value(),"Existing-file clock baseline restores");
        std::filesystem::last_write_time(stamped_settings,original_stamp+std::chrono::seconds(2));
        require(!pgjr::WorkspaceRecovery::restore(stamped_settings),"Changed native file-clock baseline is stale");
        std::filesystem::remove(stamped_settings);
        auto stamped_checkpoint=stamped_settings; stamped_checkpoint+=".recovery";
        std::filesystem::remove(stamped_checkpoint);
        const auto recovery_settings=temp/"recovery-workspace.json";
        pgjr::Json snapshot={{"tabs",pgjr::Json::array({{{"sql","SELECT 'caf\u00e9';"},{"dirty",true}}})}};
        {
            pgjr::WorkspaceRecovery recovery(recovery_settings);
            recovery.submit(snapshot); recovery.flush();
            snapshot["tabs"][0]["sql"]="SELECT 2;";
            recovery.submit(snapshot); recovery.flush();
            auto oversized=snapshot; oversized["tabs"][0]["sql"]=std::string(8*1024*1024+1,'x');
            recovery.submit(std::move(oversized));
            bool rejected=false; try { recovery.flush(); } catch(...) { rejected=true; }
            require(rejected,"Oversized editor text cannot replace the last recoverable checkpoint");
        }
        auto recovered=pgjr::WorkspaceRecovery::restore(recovery_settings);
        require(recovered && (*recovered)["tabs"][0]["sql"]=="SELECT 2;","Latest background SQL snapshot restores");
        auto recovery_file=recovery_settings; recovery_file+=".recovery";
        pgjr::writeFile(recovery_file,"{interrupted");
        recovered=pgjr::WorkspaceRecovery::restore(recovery_settings);
        require(recovered && (*recovered)["tabs"][0]["sql"]=="SELECT 'caf\u00e9';","Damaged primary falls back to validated previous SQL");
        pgjr::writeFile(recovery_settings,"{}");
        require(!pgjr::WorkspaceRecovery::restore(recovery_settings),"Normal settings save supersedes crash snapshots");
        auto previous=recovery_file; previous+=".previous";
        pgjr::writeFile(previous,"broken");
        bool damaged_rejected=false;
        try { pgjr::WorkspaceRecovery::restore(recovery_settings); } catch(...) { damaged_rejected=true; }
        require(damaged_rejected && pgjr::readFile(recovery_file)=="{interrupted","Unreadable checkpoints stay intact and are reported");
        {
            const auto blocked=temp/"blocked"; pgjr::writeFile(blocked,"not a directory");
            pgjr::WorkspaceRecovery recovery(blocked/"workspace.json");
            recovery.submit(snapshot);
            bool failed=false; try { recovery.flush(); } catch(...) { failed=true; }
            require(failed && !recovery.error().empty(),"Recovery write failures reach the owner without terminating its worker");
        }
        pgjr::QueryLibrary library(temp / "queries");
        library.save("Exact numeric", "SELECT 1;", "Maintenance", {120, 300});
        require(library.entries().size() == 1 && library.entries()[0].category == "Maintenance",
                "Query categories");
        library.rename("Exact numeric", "Renamed");
        require(library.read("Renamed") == "SELECT 1;", "Named query rename");
        library.categorize("Renamed", "Analysis");
        library.widths("Renamed", {240});
        require(library.entries()[0].widths == std::vector<int>{240}, "Named-query widths");
        library.edit("Renamed","Final query","Combined category");
        require(library.entries()[0].category=="Combined category" && library.entries()[0].widths==std::vector<int>{240} &&
                library.read("Final query")=="SELECT 1;","Combined metadata edit preserves SQL and widths");
        library.save("Other query","SELECT 2;","Other");
        bool collision=false;
        try { library.edit("Final query","OTHER QUERY","Unexpected"); } catch(...) { collision=true; }
        require(collision && library.read("Other query")=="SELECT 2;","Case collision cannot overwrite another saved query");
#ifdef _WIN32
        // Readable metadata whose delete-sharing is denied fails atomic publication
        // after SQL/name mutation, exercising real rollback rather than a mock.
        const auto metadata_path=temp/"queries/queries.json";
        HANDLE locked=CreateFileW(metadata_path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        require(locked!=INVALID_HANDLE_VALUE,"Metadata sharing-lock fixture");
        bool save_failed=false,edit_failed=false;
        try { library.save("Final query","SELECT 'must roll back';","Changed"); } catch(...) { save_failed=true; }
        try { library.edit("Final query","Unpublished name","Changed"); } catch(...) { edit_failed=true; }
        CloseHandle(locked);
        require(save_failed && edit_failed && library.read("Final query")=="SELECT 1;" && library.existingName("Unpublished name").empty(),
                "Metadata publication failure restores original SQL and query name");
#endif
        library.remove("Final query"); library.remove("Other query");
        bool rejected = false;
        try
        {
            library.save("../escape", "SELECT 1;", "");
        }
        catch (...)
        {
            rejected = true;
        }
        require(rejected, "Query path traversal rejected");
        require(pgjr::renameDatabaseSql("old\"db", "new;db") ==
                    "ALTER DATABASE \"old\"\"db\" RENAME TO \"new;db\";",
                "Database rename quotes both identifiers, including SQL punctuation");
        for (const auto &invalid : {std::string(), std::string(64, 'x'), std::string("bad\nname")})
        {
            rejected = false;
            try
            {
                pgjr::renameDatabaseSql("database", invalid);
            }
            catch (const std::exception &)
            {
                rejected = true;
            }
            require(rejected, "Invalid rename target rejected before connecting");
        }
        require(pgjr::maintenanceSql(pgjr::Task::Vacuum, "db", "a\"b", "table") ==
                    "VACUUM (VERBOSE, ANALYZE) \"a\"\"b\".\"table\";",
                "Maintenance identifier quoting");
        require(pgjr::roleSql(pgjr::Json{{"name", "odd\"role"}, {"login", true}})
                        .find("CREATE ROLE \"odd\"\"role\" WITH LOGIN") != std::string::npos,
                "Role quoting");
        rejected = false;
        try
        {
            pgjr::roleSql(pgjr::Json{{"name", "pg_reserved"}});
        }
        catch (...)
        {
            rejected = true;
        }
        require(rejected, "Reserved role guard");
        pgjr::writeFile(temp / "limit.xlsx", "previous");
        pgjr::Section oversized;
        pgjr::Cell huge;
        huge.text = std::string(33000, 'x');
        oversized.rows = {{huge}};
        rejected = false;
        try
        {
            pgjr::exportXlsx(temp / "limit.xlsx", {oversized}, {});
        }
        catch (...)
        {
            rejected = true;
        }
        require(rejected && pgjr::readFile(temp / "limit.xlsx") == "previous",
                "Failed XLSX retains destination");
        std::filesystem::remove(temp / "limit.xlsx");
        std::filesystem::remove(temp / "queries/queries.json");
        std::filesystem::remove(temp / "queries");
        std::filesystem::remove(temp / "data.json");
        for(const auto &file : {recovery_settings,recovery_file,previous,temp/"blocked"})
            std::filesystem::remove(file);
        std::filesystem::remove(temp);
        if (auto port = std::getenv("PGADM_TEST_PORT"))
        {
            auto owned_data = std::getenv("PGADM_TEST_DATA");
            require(owned_data && std::filesystem::exists(std::filesystem::u8path(owned_data) / "PG_VERSION"),
                    "Use the isolated integration runner; an owned test cluster is required");
            pgjr::Profile profile;
            profile.host = "127.0.0.1";
            profile.port = port;
            profile.ssl = "disable";
            pgjr::Session session;
            session.connect(profile, "postgres", "");
            auto events = wait(session);
            require(session.connected(), "Disposable PostgreSQL connection");
            session.execute("SHOW data_directory;");
            events = wait(session);
            bool owned = false;
            for (const auto &event : events)
                for (const auto &row : event.section.rows)
                    if (!row.empty())
                        owned = std::filesystem::equivalent(std::filesystem::u8path(row[0].text),
                                                            std::filesystem::u8path(owned_data));
            require(owned, "Refusing to mutate a server outside the owned test cluster");
            if (auto stall = std::getenv("PGADM_TEST_STALL_PORT"))
            {
                auto stalled = profile;
                stalled.port = stall;
                pgjr::Session connecting;
                auto start = std::chrono::steady_clock::now();
                connecting.connect(stalled, "postgres", "");
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
                connecting.cancel();
                auto cancelled = wait(connecting);
                require(!connecting.connected() && !cancelled.back().success &&
                            std::chrono::steady_clock::now() - start < std::chrono::seconds(2),
                        "Cancel a stalled connection handshake");
            }
            session.execute("CREATE TEMP TABLE fltk_test (id int); INSERT INTO fltk_test VALUES (1);");
            events = wait(session);
            require(events.back().success, "Temporary fixture");
            session.execute("EXPLAIN ANALYZE UPDATE fltk_test SET id=2;", true);
            events = wait(session);
            require(events.back().success && !session.inTransaction(), "Explain rollback");
            session.execute("SELECT id FROM fltk_test;");
            events = wait(session);
            bool original = false;
            for (const auto &e : events)
                for (const auto &row : e.section.rows)
                    if (!row.empty() && row[0].text == "1")
                        original = true;
            require(original, "Explain must not commit changes");
            session.execute("BEGIN; UPDATE fltk_test SET id=3;");
            wait(session);
            session.execute("EXPLAIN ANALYZE UPDATE fltk_test SET id=4; EXPLAIN SELECT 1/0;", true);
            events = wait(session);
            require(!events.back().success && session.inTransaction(), "Savepoint cleanup on SQL error");
            session.execute("SELECT id FROM fltk_test;");
            events = wait(session);
            original = false;
            for (const auto &e : events)
                for (const auto &row : e.section.rows)
                    if (!row.empty() && row[0].text == "3")
                        original = true;
            require(original, "Earlier transaction work retained");
            session.execute("ROLLBACK;");
            wait(session);
            session.execute("BEGIN; SELECT 1/0;");
            events=wait(session);
            require(!events.back().success && session.failedTransaction(),"Failed transaction is distinct from an open transaction");
            session.execute("ROLLBACK;"); wait(session);
            require(!session.failedTransaction() && !session.inTransaction(),"Rollback recovers failed transaction state");
            session.execute("SELECT 1;\nSELECT 'caf\u00e9', missing_column;");
            events=wait(session);
            bool diagnostic=false;
            for(const auto &event : events)
                if(event.kind==pgjr::Event::SqlError)
                    diagnostic=event.statement==1 && event.sqlstate=="42703" && event.position==std::string("\nSELECT 'caf\u00e9', ").size();
            require(diagnostic,"Structured server error retains second-statement identity, SQLSTATE and UTF-8 byte position");
            session.execute("SELECT pg_sleep(10);");
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            session.cancel();
            events = wait(session);
            require(!events.back().success, "Cancellation");
            pgjr::Session other;
            other.connect(profile, "postgres", "");
            wait(other);
            other.execute("SELECT * FROM fltk_test;");
            events = wait(other);
            require(!events.back().success, "Temporary tables stay in their own tab session");
            auto output = std::filesystem::temp_directory_path() /
                          std::filesystem::u8path("pgjr-export-" + pgjr::newId() + ".csv");
            session.execute(
                "SELECT n, 9007199254740993.125::numeric AS exact_value FROM generate_series(1,51000) n;",
                false, output);
            events = wait(session);
            require(events.back().success, "Full CSV export");
            auto csv = pgjr::readFile(output);
            require(csv.find("\"51000\",\"9007199254740993.125\"") != std::string::npos,
                    "Export includes rows beyond preview without numeric loss");
            std::size_t retained = 0;
            bool clipped = false;
            for (const auto &event : events)
            {
                retained += event.section.rows.size();
                clipped = clipped || event.section.clipped;
            }
            require(retained == 50000 && clipped, "Preview is bounded and marked");
            session.execute("SELECT 1; SELECT 1/0;", false, output);
            events = wait(session);
            require(!events.back().success && pgjr::readFile(output) == csv,
                    "Failed export preserves existing destination");
            std::filesystem::remove(output);
            session.execute(
                "SELECT NULL::text, ''::text, '\\x00ff'::bytea, true, repeat(U&'\\2603',700000);");
            events = wait(session);
            bool types = false;
            for (const auto &event : events)
                for (const auto &row : event.section.rows)
                    if (row.size() == 5)
                        types = row[0].null && !row[1].null && row[1].text.empty() &&
                                row[2].binary == std::vector<std::uint8_t>({0, 255}) && row[3].text == "t" &&
                                row[4].clipped && row[4].text.size() % 3 == 0;
            require(types, "NULL, empty string, bytea, bool and large-cell clipping remain distinct");
            auto directory = std::filesystem::temp_directory_path() /
                             std::filesystem::u8path("pgjr-tools-" + pgjr::newId());
            std::filesystem::create_directory(directory);
            auto xlsx = directory / "full.xlsx";
            session.execute("SELECT 9007199254740993.125::numeric, '=1+2'::text;", false, xlsx);
            events = wait(session);
            require(events.back().success && pgjr::readFile(xlsx).substr(0, 2) == "PK",
                    "Full XLSX generation");
            auto runTool = [&](pgjr::ToolRequest request)
            {
                request.profile = profile;
                request.bin = pgjr::executableDirectory();
                pgjr::ToolJob job(std::move(request));
                auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(30);
                std::string log;
                while (job.busy() && std::chrono::steady_clock::now() < deadline)
                {
                    log += job.output();
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                }
                log += job.output();
                if (!job.success())
                    std::cerr << log;
                return !job.busy() && job.success();
            };
            auto database = u8"pgjr caf\u00e9 ' " + pgjr::newId();
            pgjr::ToolRequest request;
            request.task = pgjr::Task::Create;
            request.database = database;
            require(runTool(request), "Create database with quoted/spaced name");
            pgjr::Session fixture;
            fixture.connect(profile, database, "");
            wait(fixture);
            fixture.execute(
                "CREATE TABLE fixture (id int, data bytea); INSERT INTO fixture VALUES(1, '\\x00ff');");
            require(wait(fixture).back().success, "Backup fixture");
            auto archive = directory / std::filesystem::u8path(u8"caf\u00e9 \u03bb quoted ' backup.dump");
            request.task = pgjr::Task::Backup;
            request.file = archive;
            require(runTool(request), "Custom backup");
            auto plain = directory / "plain.sql";
            request.file = plain;
            request.plain = true;
            require(runTool(request), "Plain SQL backup");
            fixture.execute("DROP TABLE fixture;");
            wait(fixture);
            request.task = pgjr::Task::Restore;
            request.file = archive;
            request.skip_owners = true;
            require(runTool(request), "Archive restore");
            fixture.execute("SELECT encode(data,'hex') FROM fixture;");
            events = wait(fixture);
            bool restored = false;
            for (const auto &event : events)
                for (const auto &row : event.section.rows)
                    if (!row.empty() && row[0].text == "00ff")
                        restored = true;
            require(restored, "Binary backup data preserved");
            fixture.execute("DROP TABLE fixture;");
            wait(fixture);
            request.file = plain;
            require(runTool(request), "SQL restore through psql");
            for (auto task : {pgjr::Task::Vacuum, pgjr::Task::Analyze, pgjr::Task::Reindex})
            {
                fixture.execute(pgjr::maintenanceSql(task, database, "public", "fixture"));
                require(wait(fixture).back().success, "Independent maintenance execution");
            }
            auto role = "pgjr ' role " + pgjr::newId();
            pgjr::Json desired = {
                {"name", role}, {"login", true}, {"password", "temporary ' test \\ secret"}};
            fixture.execute(pgjr::roleSql(desired));
            require(wait(fixture).back().success, "Create role with password escaping");
            auto updated = desired;
            updated["createdb"] = true;
            fixture.execute(pgjr::roleSql(updated, desired));
            require(wait(fixture).back().success, "Edit role");
            fixture.execute(pgjr::rightsSql(role, database,
                                            pgjr::Json{{"CONNECT", true}, {"CONNECT_grant", true}},
                                            pgjr::Json::object(), false));
            require(wait(fixture).back().success, "Database privilege grant");
            fixture.execute("DROP OWNED BY " + pgjr::quoteIdentifier(role) + "; DROP ROLE " +
                            pgjr::quoteIdentifier(role) + ";");
            require(wait(fixture).back().success, "Role fixture cleanup");
            fixture.execute("SELECT pg_terminate_backend(pg_backend_pid());");
            wait(fixture);
            other.execute(pgjr::renameDatabaseSql(database, "postgres"));
            require(!wait(other).back().success, "Rename refuses an existing database name");
            auto renamed = database + " renamed\"";
            other.execute(pgjr::renameDatabaseSql(database, renamed));
            require(wait(other).back().success, "Rename disposable database from maintenance session");
            fixture.connect(profile, renamed, "");
            require(wait(fixture).back().kind == pgjr::Event::Connected, "Connect to renamed database");
            fixture.execute("SELECT data FROM fixture;");
            require(wait(fixture).back().success, "Database rename preserves restored data");
            fixture.execute("SELECT pg_terminate_backend(pg_backend_pid());");
            wait(fixture);
            other.execute(pgjr::renameDatabaseSql(renamed, database));
            require(wait(other).back().success, "Rename back for fixture cleanup");
            request.task = pgjr::Task::Drop;
            request.file.clear();
            require(runTool(request), "Drop disposable database");
            for (const auto &file : std::filesystem::directory_iterator(directory))
                std::filesystem::remove(file.path());
            std::filesystem::remove(directory);
        }
        std::cout << "FLTK/STL core contracts passed\n";
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
