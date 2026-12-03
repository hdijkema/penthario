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
    // Format the selection, or the whole buffer if unselected, using sqlJavascriptArray.
    // GUI thread only; no buffer/cursor/undo changes. A detached editor formats empty SQL.
    // Returns owned text; invalid UTF-8 throws. copyJavascriptArray publishes to clipboard 1
    // only after conversion succeeds, reports errors in a dialog and ignores detached editors.
    std::string javascriptArray() const;
    void copyJavascriptArray();
    // GUI-thread action: edit the result annotation at a UTF-8 byte position (-1: caret).
    // Uses splitSql's comment ranges, a localized modal prompt and one undoable edit.
    // Cancel/invalid SQL leave the buffer and selection unchanged; empty removes names.
    // No query execution or persistence. The host still owns the attached buffer.
    void nameResult(int position = -1);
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
