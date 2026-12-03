#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace pgjr
{
using Json = nlohmann::json;
struct Profile
{
    std::string id, name, host = "localhost", port = "5432", user = "postgres", database = "postgres",
                          ssl = "prefer";
    bool remember = false;
    int timeout = 10;
};
void to_json(Json &, const Profile &);
void from_json(const Json &, Profile &);
struct SqlRange { std::size_t first = 0, last = 0; };
struct Statement
{
    std::string sql, title, keyword;
    std::size_t offset = 0; // Original UTF-8 byte offset, including leading comments/space.
    // Recognized leading result-name comments, absolute byte ranges excluding line endings.
    std::vector<SqlRange> result_names;
};
enum class QueryAction { Statement, Selection, Script, Explain, ExplainAnalyze };
// Resolve explicit editor scope using the PostgreSQL-aware splitter. Empty selections
// never fall back to a script. Explain uses a selection or the current statement.
SqlRange executionRange(const std::string &, std::size_t cursor, SqlRange selection,
                        QueryAction, std::string &error);
// Convert a PostgreSQL one-based character position to a bounded UTF-8 byte offset.
std::size_t sqlBytePosition(const std::string &, std::size_t character);
// Split PostgreSQL statements outside strings, dollar bodies and nested comments; preserve result
// annotations.
std::vector<Statement> splitSql(const std::string &, std::string &error);
std::string quoteIdentifier(const std::string &);
std::string quoteLiteral(const std::string &);
std::string csvField(const std::string &);
// Return a JavaScript array literal with one string per LF-delimited SQL line.
// Joining with "\n" restores the exact UTF-8 input, including empty/trailing lines
// and CR bytes. No SQL parsing or side effects; invalid UTF-8 throws before copying.
std::string sqlJavascriptArray(const std::string &);
std::string readFile(const std::filesystem::path &);
std::string readSqlFile(const std::filesystem::path &, bool *bom = nullptr);
// Write beside the destination and atomically replace it; failed publication preserves the previous file.
void writeFile(const std::filesystem::path &, const std::string &);
// Existing per-user workspace directory; JSON settings and native-vault IDs are retained.
std::filesystem::path configDirectory();
std::filesystem::path executableDirectory();
std::string newId();
std::string password(const Profile &);
std::string credentialKey(const Profile &);
void erasePassword(const Profile &);
void rememberPassword(const Profile &, const std::string &);
struct Cell
{
    std::string text;
    std::vector<std::uint8_t> binary;
    bool null = false, clipped = false;
    std::uint32_t type = 0;
};
struct Section
{
    std::string title, status;
    std::vector<std::string> columns;
    std::vector<std::vector<Cell>> rows;
    std::uint64_t count = 0;
    std::int64_t elapsed_ms = 0;
    bool clipped = false, error = false;
};
std::string cellText(const Cell &);
std::string exportCsv(const std::vector<Section> &);
} // namespace pgjr
