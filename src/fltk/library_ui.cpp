#include "window.h"
#include "legacy_workspace.h"
#include <FL/Fl_Native_File_Chooser.H>
#include <FL/Fl.H>
#include <FL/fl_ask.H>
#include <FL/Fl_Menu_Button.H>
#include <algorithm>
#include <cctype>
#include <set>
#include <cstdlib>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Return_Button.H>
namespace pgjr
{
void Window::importWorkspace()
{
    Fl_Native_File_Chooser chooser;
    chooser.title("Import legacy workspace");
    chooser.type(Fl_Native_File_Chooser::BROWSE_FILE);
    chooser.filter("Workspace\t*.ini");
    if (chooser.show())
        return;
    auto source = std::filesystem::u8path(chooser.filename());
    if (chooseAction(
            "Import profiles, tabs and saved queries? Existing tabs are kept, query-file collisions are "
            "skipped and no SQL runs. Old settings remain untouched. Enter passwords again when connecting.",
            "Cancel", "Import", nullptr) != 1)
        return;
    try
    {
        auto state = readLegacyWorkspace(source);
        auto imported = state["profiles"].get<std::vector<Profile>>();
        auto categories = readLegacyCategories(source.parent_path() / "queries/categories.ini");
        save();
        std::map<std::string, std::string> ids;
        for (auto p : imported)
        {
            auto old = p.id;
            if (p.id.empty() || profile(p.id))
                p.id = newId();
            ids[old] = p.id;
            profiles_.push_back(p);
            auto *item = tree_->add(tree_->root(), p.name.c_str());
            nodes_[item] = {0, p.id, p.database, "", "", false};
        }
        for (const auto &entry : state["tabs"])
        {
            auto old = entry.value("profile", "");
            newQuery(ids.count(old) ? ids[old] : "", entry.value("database", "postgres"),
                     entry.value("sql", ""), entry.value("name", "Query"));
            current()->path = entry.value("path", "");
            current()->saved_name = entry.value("library", "");
            current()->bom = entry.value("bom", false);
            current()->dirty = entry.value("dirty", true);
            if (!current()->saved_name.empty())
            {
                current()->path.clear();
                current()->bom = false;
            }
            current()->rename(current()->name);
            current()->result->widths(entry.value("widths", std::vector<int>{}));
            current()->editor->insert_position(
                std::clamp(entry.value("cursor", 0), 0, current()->sql.length()));
        }
        QueryLibrary library(settings_.parent_path() / "queries");
        std::set<std::string> existing;
        for (const auto &entry : library.entries())
            existing.insert(entry.name);
        auto directory = source.parent_path() / "queries";
        int copied = 0, skipped = 0;
        if (std::filesystem::exists(directory))
            for (const auto &file : std::filesystem::directory_iterator(directory))
                if (file.is_regular_file() && file.path().extension() == ".sql")
                {
                    auto name = file.path().stem().u8string();
                    if (existing.count(name) || !library.existingName(name).empty())
                    {
                        ++skipped;
                        continue;
                    }
                    QueryLibrary::validate(name);
                    library.save(name, readFile(file.path()), categories[name]);
                    existing.insert(name);
                    ++copied;
                }
        for (const auto &entry : state["history"])
        {
            if (history_.size() == 100)
                break;
            auto history = entry;
            auto old = history.value("profile", "");
            history["profile"] = ids.count(old) ? ids[old] : "";
            history_.push_back(std::move(history));
        }
        refreshLibrary();
        save();
        tree_->redraw();
        fl_message("Imported %d query files; skipped %d existing files. No SQL was executed.", copied,
                   skipped);
    }
    catch (const std::exception &e)
    {
        fl_alert("Import failed: %s", e.what());
    }
}
void Window::refreshLibrary(bool reload)
{
    library_items_.clear();
    history_items_.clear();
    library_tree_->clear();
    history_tree_->clear();
    // clear() also deletes the root; parent-based add() requires a live root.
    library_tree_->root(new Fl_Tree_Item(library_tree_));
    history_tree_->root(new Fl_Tree_Item(history_tree_));
    auto lower = [](std::string value)
    {
        for (char &c : value)
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return value;
    };
    auto filter = lower(library_filter_->value());
    try
    {
        std::map<std::string, Fl_Tree_Item *> groups;
        if (reload)
            library_cache_ = QueryLibrary(settings_.parent_path() / "queries").entries();
        for (const auto &entry : library_cache_)
        {
            if (!filter.empty() && lower(entry.name + " " + entry.category).find(filter) == std::string::npos)
                continue;
            auto category = entry.category.empty() ? "Uncategorized" : entry.category;
            auto *group = groups[category];
            if (!group)
            {
                group = library_tree_->add(library_tree_->root(), category.c_str());
                groups[category] = group;
            }
            auto *item = library_tree_->add(group, entry.name.c_str());
            library_items_[item] = entry;
        }
    }
    catch (const std::exception &e)
    {
        status_->copy_label(e.what());
    }
    for (std::size_t i = 0; i < history_.size(); ++i)
    {
        auto text = history_[i].value("sql", "");
        std::replace(text.begin(), text.end(), '\n', ' ');
        if (text.size() > 65)
        {
            std::size_t end = 65;
            while (end && (static_cast<unsigned char>(text[end]) & 0xc0) == 0x80)
                --end;
            text = text.substr(0, end) + "...";
        }
        auto label = std::to_string(i + 1) + ". " + text;
        auto *item = history_tree_->add(history_tree_->root(), label.c_str());
        history_items_[item] = history_[i];
    }
    library_tree_->redraw();
    history_tree_->redraw();
}
// Context commands use the clicked, selected query; category rows never execute actions.
void Window::libraryMenu()
{
    if (!library_items_.count(library_tree_->first_selected_item())) return;
    Fl_Menu_Button menu(Fl::event_x(),Fl::event_y(),0,0);
    FLTK_Css::apply_menu_defaults(menu);
    menu.add(tr("Copy to current query window"));
    menu.add(tr("Open as new query"),0,nullptr,nullptr,FL_MENU_DIVIDER);
    menu.add(tr("Rename / category"));
    menu.add(tr("Delete query"));
    const auto *chosen=menu.popup();
    if (!chosen) return;
    const auto action=chosen-menu.menu();
    if (action<2) openNamed(action==0);
    else libraryAction(action==2 ? 1 : 2);
}
void Window::libraryAction(int action)
{
    auto item = library_items_.find(library_tree_->first_selected_item());
    if (item == library_items_.end())
    {
        fl_message("Select a saved query first.");
        return;
    }
    auto entry = item->second;
    if (!action) action = 1;
    try
    {
        QueryLibrary library(settings_.parent_path() / "queries");
        if (action == 1)
        {
            auto draft=entry;
            if(!queryDetails(draft,true)) return;
            for(auto &tab : queries_)
                if(tab->saved_name==entry.name)
                {
                    tab->saved_name=draft.name;
                    if(tab->name==entry.name) tab->rename(draft.name);
                }
            status_->copy_label(tr("Query updated"));
        }
        if (action == 2 &&
            chooseAction("Delete the selected saved query file? Open editor tabs are retained.", "Cancel",
                         "Delete", nullptr) == 1)
        {
            library.remove(entry.name);
            for (auto &tab : queries_)
                if (tab->saved_name == entry.name)
                    tab->saved_name.clear();
        }
        refreshLibrary();
    }
    catch (const std::exception &e)
    {
        fl_alert("%s", e.what());
    }
}
// Save-as binds the editor only after the combined name/category form publishes
// successfully. Existing named queries use saveSql for direct Ctrl+S updates.
void Window::saveNamed()
{
    auto *tab=current();
    if(!tab) return;
    try
    {
        SavedQuery draft;
        draft.name=tab->saved_name.empty() ? tab->name : tab->saved_name;
        draft.widths=tab->result->widths();
        for(const auto &entry : QueryLibrary(settings_.parent_path()/"queries").entries())
            if(entry.name==tab->saved_name) draft.category=entry.category;
        if(!queryDetails(draft,false)) return;
        tab->saved_name=draft.name; tab->path.clear(); tab->bom=false; tab->dirty=false;
        tab->rename(draft.name);
        status_->copy_label(tr("Query saved"));
        refreshLibrary();
    }
    catch(const std::exception &ex) { fl_alert("%s",ex.what()); }
}
// Compose ordinary FLTK controls; validation and publication remain application
// policy. Native menu items keep category slashes literal, not submenu separators.
bool Window::queryDetails(SavedQuery &draft,bool editing)
{
    QueryLibrary library(settings_.parent_path()/"queries");
    const auto entries=library.entries();
    auto *tab=editing ? nullptr : current();
    if(!editing && !tab) return false;
    std::string sql;
    if(tab) { char *raw=tab->sql.text(); sql=raw; std::free(raw); }
    Fl_Double_Window dialog(520,352,editing ? "Edit saved query" : "Save query");
    Fl_Box name_label(24,20,472,20,"Name"); name_label.align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
    Fl_Css_Input name(css,24,44,472,32,"Name"); name.labeltype(FL_NO_LABEL); name.value(draft.name.c_str());
    Fl_Box category_label(24,88,472,20,"Category"); category_label.align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
    Fl_Css_Input_Choice category(css,24,112,472,32,"Category"); category.labeltype(FL_NO_LABEL);
    std::set<std::string> categories;
    for(const auto &entry : entries) if(!entry.category.empty()) categories.insert(entry.category);
    std::vector<Fl_Menu_Item> choices;
    for(const auto &value : categories) { Fl_Menu_Item item{}; item.label(value.c_str()); choices.push_back(item); }
    choices.push_back(Fl_Menu_Item{});
    category.value(draft.category.c_str());
    Fl_Css_Box hint(css,24,156,472,36,"Choose a category or type a new one. Blank means no category.");
    hint.css_classes({"description"}); hint.align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);
    Fl_Check_Button replace(24,204,472,26,"Replace the existing query"); replace.hide();
    Fl_Css_Box feedback(css,24,242,472,40); feedback.css_classes({"warning"}); feedback.align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);
    Fl_Css_Button cancel(css,274,300,105,32,"Cancel");
    Fl_Css_Widget<Fl_Return_Button> accept(css,391,300,105,32,"Save"); accept.css_classes({"primary"});
    bool submit=false,valid=false;
    std::string last_name=name.value(),canonical;
    std::function<void()> validate=[&] {
        if(last_name!=name.value()) { replace.value(0); last_name=name.value(); }
        valid=false; canonical.clear();
        replace.hide(); accept.copy_label(tr("Save"));
        try
        {
            QueryLibrary::validate(name.value());
            canonical=library.existingName(name.value());
            const bool collision=!canonical.empty() && (!editing || canonical!=draft.name);
            if(collision)
            {
                if(!editing) replace.show();
                if(editing || !replace.value())
                {
                    feedback.copy_label(tr(editing ? "A query with this name exists. Choose another name." : "A query with this name exists. Choose another name or explicitly allow replacement."));
                    accept.deactivate(); dialog.redraw(); return;
                }
                accept.copy_label(tr("Replace"));
            }
            feedback.copy_label(""); valid=true; accept.activate();
        }
        catch(const std::exception &ex) { feedback.copy_label(tr(ex.what())); accept.deactivate(); }
        dialog.redraw();
    };
    auto changed=[](Fl_Widget *,void *data) { (*static_cast<std::function<void()> *>(data))(); };
    name.when(FL_WHEN_CHANGED); name.callback(changed,&validate);
    category.callback(changed,&validate); replace.callback(changed,&validate);
    accept.callback([](Fl_Widget *,void *data) { *static_cast<bool *>(data)=true; },&submit);
    cancel.callback([](Fl_Widget *,void *data) { static_cast<Fl_Window *>(data)->hide(); },&dialog);
    dialog.end(); dialog.set_modal();
    localize(dialog);
    // Category labels are user data. Populate after translating UI captions so
    // a category called "Category" or "General" cannot be renamed by localization.
    category.menubutton()->copy(choices.data());
    theme_.apply(dialog);
    DialogPlacement placement(dialog,dialogs_,editing ? "edit-query" : "save-query",*this);
    validate();
    name.insert_position(name.size(),0); name.take_focus(); dialog.show(); name.take_focus();
    while(dialog.shown())
    {
        Fl::wait();
        if(!submit) continue;
        submit=false; validate();
        if(!valid) continue;
        try
        {
            const auto target=canonical.empty() ? std::string(name.value()) : canonical;
            if(editing) library.edit(draft.name,target,category.value());
            else library.save(target,sql,category.value(),draft.widths);
            draft.name=target; draft.category=category.value();
            dialog.hide(); return true;
        }
        catch(const std::exception &ex) { feedback.copy_label(tr(ex.what())); dialog.redraw(); }
    }
    return false;
}
void Window::searchReplace()
{
    auto *tab = current();
    if (!tab)
        return;
    Fl_Double_Window dialog(550, 210, "Find and replace");
    Fl_Input needle(110, 15, 420, 28, "Find"), replacement(110, 50, 420, 28, "Replace with");
    Fl_Check_Button match(110, 86, 180, 25, "Match case"), whole(300, 86, 230, 25, "Whole words");
    Fl_Button previous(12, 130, 90, 30, "Previous"), next(109, 130, 90, 30, "Next"),
        one(206, 130, 90, 30, "Replace"), all(303, 130, 110, 30, "Replace all"),
        close(420, 130, 110, 30, "Close");
    Fl_Box status(12, 170, 518, 25);
    struct Search
    {
        QueryTab *tab;
        Fl_Input *needle, *replacement;
        Fl_Check_Button *match, *whole;
        Fl_Box *status;
    };
    Search state{tab, &needle, &replacement, &match, &whole, &status};
    next.callback(
        [](Fl_Widget *, void *p)
        {
            auto *s = static_cast<Search *>(p);
            s->status->copy_label(
                s->tab->editor->find(s->needle->value(), false, s->match->value(), s->whole->value())
                    ? "Match selected"
                    : "No match");
        },
        &state);
    previous.callback(
        [](Fl_Widget *, void *p)
        {
            auto *s = static_cast<Search *>(p);
            s->status->copy_label(
                s->tab->editor->find(s->needle->value(), true, s->match->value(), s->whole->value())
                    ? "Match selected"
                    : "No match");
        },
        &state);
    one.callback(
        [](Fl_Widget *, void *p)
        {
            auto *s = static_cast<Search *>(p);
            auto count = s->tab->editor->replace(s->needle->value(), s->replacement->value(), false,
                                                 s->match->value(), s->whole->value());
            s->status->copy_label((std::to_string(count) + " replacements").c_str());
        },
        &state);
    all.callback(
        [](Fl_Widget *, void *p)
        {
            auto *s = static_cast<Search *>(p);
            auto count = s->tab->editor->replace(s->needle->value(), s->replacement->value(), true,
                                                 s->match->value(), s->whole->value());
            s->status->copy_label((std::to_string(count) + " replacements").c_str());
        },
        &state);
    close.callback([](Fl_Widget *, void *p) { static_cast<Fl_Window *>(p)->hide(); }, &dialog);
    dialog.end();
    dialog.set_modal();
    localize(dialog);
    theme_.apply(dialog);
    DialogPlacement placement(dialog, dialogs_, "find-replace", *this);
    dialog.show();
    while (dialog.shown())
        Fl::wait();
}
} // namespace pgjr
