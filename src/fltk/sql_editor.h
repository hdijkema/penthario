#pragma once
#include "core.h"
#include <FL/Fl_Text_Editor.H>
#include <string>
#include <vector>
#include <functional>
namespace pgjr
{
class SqlEditor : public Fl_Text_Editor
{
  public:
    SqlEditor(int, int, int, int);
    int handle(int) override;
    void completionWords(std::vector<std::string> words)
    {
        words_ = std::move(words);
    }
    void complete();
    // Host-owned action; empty for a standalone editor. Invoked only by the menu.
    std::function<void()> save_query;
    std::function<void(QueryAction)> run_query;
    void indent(bool remove = false);
    void toggleComment();
    bool find(const std::string &, bool backwards = false, bool match_case = false, bool whole = false);
    int replace(const std::string &, const std::string &, bool all, bool match_case = false,
                bool whole = false);

  private:
    std::vector<std::string> words_;
};
} // namespace pgjr
