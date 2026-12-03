#include "window.h"
#include "widgets.h"
#include "libraries.h"
#include <fltk_cell_editor.h>
#include <FL/Fl.H>
#include <FL/Fl_Image_Surface.H>
#include <FL/Fl_Menu_Window.H>
#include <FL/Fl_PNG_Image.H>
#include <FL/Fl_Help_View.H>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Return_Button.H>
#include <fstream>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#ifdef _WIN32
#include <windows.h>
#endif

void require(bool value, const char *message)
{
    if (!value)
        throw std::runtime_error(message);
}
pgjr::QueryTab *findTab(Fl_Group &group, const std::string &name = {})
{
    for (int i = 0; i < group.children(); ++i)
    {
        if (auto *tab = dynamic_cast<pgjr::QueryTab *>(group.child(i)))
            if (name.empty() || tab->name == name)
                return tab;
        if (auto *child = dynamic_cast<Fl_Group *>(group.child(i)))
            if (auto *tab = findTab(*child, name))
                return tab;
    }
    return nullptr;
}
// Locate the browser by its isolated profile, independently of the widget layout.
Fl_Tree *findProfileTree(Fl_Group &group, const char *profile)
{
    for (int i = 0; i < group.children(); ++i)
    {
        if (auto *tree = dynamic_cast<Fl_Tree *>(group.child(i)))
            if (tree->find_item(profile))
                return tree;
        if (auto *child = dynamic_cast<Fl_Group *>(group.child(i)))
            if (auto *tree = findProfileTree(*child, profile))
                return tree;
    }
    return nullptr;
}
// Dispatch mouse events only inside our own test window, never to the desktop.
void mouse(Fl_Window &window, int event, int x, int y, int button = FL_LEFT_MOUSE, int clicks = 0)
{
    Fl::e_x = x;
    Fl::e_y = y;
    Fl::e_x_root = window.x_root() + x;
    Fl::e_y_root = window.y_root() + y;
    Fl::e_keysym = FL_Button + button;
    Fl::e_state = event == FL_RELEASE ? 0 : button == FL_RIGHT_MOUSE ? FL_BUTTON3 : FL_BUTTON1;
    Fl::e_clicks = clicks;
    Fl::e_is_click = event == FL_PUSH;
    Fl::handle(event, &window);
}
void snapshot(Fl_Window &window, const std::filesystem::path &file)
{
    Fl_Image_Surface surface(window.w(), window.h());
    Fl_Surface_Device::push_current(&surface);
    surface.draw(&window);
    std::unique_ptr<Fl_RGB_Image> image(surface.image());
    Fl_Surface_Device::pop_current();
    require(image && fl_write_png(file.u8string().c_str(), image.get()) == 0, "UI render artifact");
}
// Inspect the rendered modal, not only its image pointer. RGB avoids native alpha
// transfers; background corners and elephant colors must survive the actual draw.
void aboutLogoSnapshot(Fl_Window &dialog, Fl_Group &page, const std::filesystem::path &file)
{
    Fl_Widget *logo = nullptr;
    for (int i = 0; i < page.children(); ++i)
        if (page.child(i)->image()) logo = page.child(i);
    require(logo && logo->image()->d() == 3 && logo->image()->w() == 112 && logo->image()->h() == 112,
            "About logo is an opaque RGB image at its logical display size");
    snapshot(dialog, file);
    Fl_PNG_Image rendered(file.u8string().c_str());
    require(!rendered.fail() && rendered.array && rendered.d() >= 3,
            "About application page can be captured");
    const int stride = rendered.ld() ? rendered.ld() : rendered.data_w() * rendered.d();
    const auto *corner = rendered.array + logo->y() * stride + logo->x() * rendered.d();
    uchar red, green, blue;
    Fl::get_color(page.color(), red, green, blue);
    require(corner[0] == red && corner[1] == green && corner[2] == blue,
            "Transparent artwork corners match the active theme surface");
    int blue_pixels = 0, turquoise_pixels = 0;
    for (int y = logo->y(); y < logo->y() + logo->h(); ++y)
        for (int x = logo->x(); x < logo->x() + logo->w(); ++x)
        {
            const auto *pixel = rendered.array + y * stride + x * rendered.d();
            if (pixel[2] > pixel[0] + 30 && pixel[1] > pixel[0] + 15) ++blue_pixels;
            if (pixel[2] > pixel[0] + 60 && pixel[1] > pixel[0] + 60) ++turquoise_pixels;
        }
    require(blue_pixels > 3000 && turquoise_pixels > 500,
            "Rendered About page contains the blue logo and turquoise elephant");
}
namespace pgjr
{
// Feed completed catalog results through the real browser population path, without
// a database connection. Verify overload identity, group navigation and refresh cleanup.
struct CatalogTest
{
    // Actual app timer + background writer probe. The parent test terminates only
    // this child process after its checkpoint is published; no normal save runs.
    static void settle(Window &window,Session &session)
    {
        const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(15);
        while(session.busy() && std::chrono::steady_clock::now()<deadline)
        { window.pump(); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
        require(!session.busy(),"Native SQL workflow timed out");
        for(int i=0;i<5;++i) { std::this_thread::sleep_for(std::chrono::milliseconds(10)); window.pump(); }
    }
    // Invoked only by the owned PostgreSQL runner. Confirm the data_directory
    // before creating any fixture or issuing transaction/write operations.
    static int workflow(const std::filesystem::path &directory)
    {
        const char *port=std::getenv("PGADM_TEST_PORT"),*data=std::getenv("PGADM_TEST_DATA");
        require(port && data,"An owned disposable PostgreSQL cluster is required");
        Profile profile; profile.id="workflow-test"; profile.name="Disposable workflow";
        profile.host="127.0.0.1"; profile.port=port;
        std::filesystem::create_directories(directory);
        writeFile(directory/"workspace.json",Json{{"profiles",std::vector<Profile>{profile}}}.dump());
        FLTK_Css css; Window window(css,directory/"workspace.json",true);
        auto *tab=window.current();
        tab->session=std::make_unique<Session>(); tab->session->connect(profile,"postgres","");
        const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(15);
        std::vector<Event> events;
        auto collect=[&] {
            events.clear(); bool done=false;
            while(std::chrono::steady_clock::now()<deadline && !done)
            {
                for(auto &event : tab->session->poll())
                { if(event.kind==Event::Connected || event.kind==Event::Finished || event.kind==Event::ConnectionError) done=true; events.push_back(std::move(event)); }
                std::this_thread::sleep_for(std::chrono::milliseconds(5));
            }
            require(done,"Ownership validation timed out");
        };
        collect(); require(tab->session->connected(),"Disposable workflow connection");
        tab->session->execute("SHOW data_directory;"); collect();
        std::string actual;
        for(const auto &event : events) for(const auto &row : event.section.rows) if(!row.empty()) actual=row[0].text;
        require(!actual.empty() && std::filesystem::equivalent(std::filesystem::u8path(actual),std::filesystem::u8path(data)),
                "Refusing workflow writes outside runner-owned data_directory");
        auto run=[&](const std::string &text,QueryAction action) {
            tab->sql.text(text.c_str()); tab->sql.unselect();
            tab->editor->insert_position(static_cast<int>(text.size()));
            window.execute(action); settle(window,*tab->session);
        };
        run("CREATE TEMP TABLE readiness_fixture(id int); INSERT INTO readiness_fixture VALUES(1);",QueryAction::Script);
        require(tab->result->sections().size()==2,"Whole script executes all statements");
        tab->sql.text("SELECT 10;\nSELECT 20;"); tab->editor->insert_position(16);
        tab->sql.select(0,10); tab->output->value(tab->plan_panel);
        window.execute(); settle(window,*tab->session);
        require(tab->result->sections().size()==1 && tab->result->sections()[0].rows[0][0].text=="20" && !tab->pending_plan,
                "Default execution uses cursor statement even with another selection and plan page open");
        window.execute(QueryAction::Selection); settle(window,*tab->session);
        require(tab->result->sections()[0].rows[0][0].text=="10","Explicit selection executes only selected SQL");
        tab->sql.unselect(); const auto request=tab->session->request();
        window.execute(QueryAction::Selection);
        require(tab->session->request()==request,"Empty selection submits no request");
        tab->sql.text("SELECT 42;"); tab->sql.unselect(); tab->output->value(tab->plan_panel);
        tab->analyze->value(0); tab->planOptionsChanged(); window.play(); settle(window,*tab->session);
        require(tab->pending_plan && !tab->analyze->value() && tab->plan.length()>0,"Explicit Explain produces a plan without ANALYZE");
        tab->sql.text("UPDATE readiness_fixture SET id=2 RETURNING id;");
        tab->analyze->value(1); tab->analyze->do_callback(); window.play(); settle(window,*tab->session);
        require(tab->analyze->value() && !tab->session->inTransaction(),"Explicit Analyze completes rollback cleanup");
        require(std::string(window.run_->tooltip())==tr("Explain Analyze (Shift+F7)"),"Play tooltip names its contextual analyzed plan action");
        run("SELECT id FROM readiness_fixture;",QueryAction::Statement);
        require(tab->result->sections()[0].rows[0][0].text=="1","Analyze did not commit fixture writes");
        const auto retained=tab->result->copyText();
        window.transaction("BEGIN;"); settle(window,*tab->session);
        require(tab->session->inTransaction() && tab->result->copyText()==retained,"Begin preserves retained result cells and columns");
        run("SELECT missing_column;",QueryAction::Statement);
        require(tab->session->failedTransaction() && !window.commit_->active() && window.rollback_->active(),
                "Failed transaction disables Commit and enables Rollback");
        const auto failed_request=tab->session->request(); window.transaction("COMMIT;");
        require(tab->session->request()==failed_request,"Commit cannot conceal a failed transaction");
        window.transaction("ROLLBACK;"); settle(window,*tab->session);
        require(!tab->session->inTransaction() && !tab->session->failedTransaction(),"Native Rollback recovers transaction");
        const std::string bad="SELECT 10;\nSELECT 'caf\u00e9', missing_column;";
        for(auto action : {QueryAction::Statement,QueryAction::Explain})
        {
            run(bad,action);
            require(tab->error_position==static_cast<int>(bad.find("missing_column")),"SQL diagnostic maps Unicode source and any Explain prefix");
            if(action==QueryAction::Explain)
                require(tab->planSelected() && tab->plan.length()>0,"A failed plan stays on its page so Play retry preserves plan mode");
            window.jumpToError(); require(tab->editor->insert_position()==tab->error_position,"Error action navigates to the exact byte position");
        }
        tab->sql.insert(0,"-- edited\n"); tab->editor->insert_position(0); window.jumpToError();
        require(tab->editor->insert_position()==0,"Changed SQL never receives stale diagnostic navigation");
        tab->session.reset();
        std::cout<<"Native execution/transaction/error workflow passed on owned PostgreSQL\n";
        return 0;
    }
    static int recoveryProbe(const std::filesystem::path &directory,bool write)
    {
        std::filesystem::create_directories(directory);
        FLTK_Css css;
        Window window(css,directory/"workspace.json",!write);
        if(write)
        {
            window.current()->sql.text("SELECT 'caf\u00e9';");
            window.current()->rename("Unsaved first");
            window.newQuery({},"postgres","SELECT '\U0001f337';","Unsaved second");
            window.current()->editor->insert_position(8);
            window.show();
            const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(30);
            bool ready=false;
            while(std::chrono::steady_clock::now()<deadline)
            {
                Fl::wait(.02);
                if(!ready && std::filesystem::exists(directory/"workspace.json.recovery"))
                { writeFile(directory/"ready","published"); ready=true; }
            }
            throw std::runtime_error("Recovery probe was not terminated by its owning parent");
        }
        require(window.queries_.size()==2,"Crash restores all unsaved tabs without a normal settings file");
        char *raw=window.current()->sql.text(); const std::string restored=raw; std::free(raw);
        require(restored=="SELECT '\U0001f337';" && window.current()->editor->insert_position()==8,
                "Crash restores active Unicode SQL and its cursor");
        for(const auto &tab : window.queries_)
            require(tab->dirty && !tab->session,"Recovered SQL is dirty and does not reconnect or execute");
        writeFile(directory/"verified","restored without SQL execution");
        return 0;
    }
    // Drive real modal controls on synthetic library files. No SQL or OS clipboard
    // is involved; assertions run before publication as well as after each action.
    static void queryForms(Window &window,const std::filesystem::path &directory)
    {
        auto *previous=window.current();
        QueryLibrary library(window.settings_.parent_path()/"queries");
        library.save("Existing query","SELECT 'old';","Group/one",{160});
        library.save("Literal category","SELECT 1;","Category",{160});
        window.newQuery({}, {}, "SELECT 'draft';", "New draft");
        auto *draft=window.current();
        struct Form { Fl_Window *window; Fl_Input *name; Fl_Input_Choice *category; Fl_Check_Button *replace; Fl_Button *save,*cancel; };
        auto form=[] {
            Form out{}; out.window=Fl::modal(); require(out.window,"Combined query form is modal");
            for(int i=0;i<out.window->children();++i)
            {
                auto *widget=out.window->child(i);
                if(auto *field=dynamic_cast<Fl_Input *>(widget)) out.name=field;
                if(auto *field=dynamic_cast<Fl_Input_Choice *>(widget)) out.category=field;
                if(auto *field=dynamic_cast<Fl_Check_Button *>(widget)) out.replace=field;
                if(auto *button=dynamic_cast<Fl_Button *>(widget))
                {
                    if(std::string(button->label())==tr("Cancel")) out.cancel=button;
                    else if(dynamic_cast<Fl_Return_Button *>(button)) out.save=button;
                }
            }
            require(out.name && out.category && out.replace && out.save && out.cancel,"One form contains name, category, replacement consent and action buttons");
            return out;
        };
        std::function<void()> action;
        auto invoke=[](void *data) { (*static_cast<std::function<void()> *>(data))(); };
        action=[&] {
            auto f=form(); f.name->value("Cancelled query"); f.name->do_callback();
            f.category->value("Unused category"); f.cancel->do_callback();
        };
        const auto old_theme=window.theme().name(); const auto old_css=window.theme().file();
        const auto old_language=language(); language("nl");
        for(const char* palette : {"light","dark","classic","office"})
        {
            window.useTheme(palette);
            action=[&] {
                auto f=form();
                auto *styled=dynamic_cast<Fl_Css_Input_Choice *>(f.category);
                auto *name=dynamic_cast<Fl_Css_Input *>(f.name);
                require(styled && name && styled->css_style().border_width>=1 && name->css_style().border_width>=1,
                        "Both fields use CSS input frames in every standard theme");
                require(f.category->x()==f.name->x() && f.category->w()==f.name->w(),"Name and category share a field alignment grid");
                bool literal_category=false;
                for(const auto* item=f.category->menubutton()->menu();item && item->text;++item)
                    if(std::string(item->label())=="Category") literal_category=true;
                require(literal_category,"Dutch UI translation never changes category data matching a source caption");
                snapshot(*f.window,directory/(std::string("query-form-")+palette+".png"));
                bool menu_seen=false;
                std::function<void()> observe=[&] {
                    auto *popup=Fl::grab(); require(popup,"Category dropdown is open");
                    snapshot(*popup,directory/(std::string("query-menu-")+palette+".png"));
                    menu_seen=true; Fl::e_keysym=FL_Escape; Fl::e_state=0; Fl::handle(FL_KEYDOWN,popup);
                };
                Fl::add_timeout(.05,invoke,&observe);
                auto *arrow=f.category->menubutton();
                mouse(*f.window,FL_PUSH,arrow->x()+10,arrow->y()+10);
                Fl::remove_timeout(invoke,&observe); require(menu_seen,"Category popup renders in the selected theme");
                f.name->value("Cancelled query"); f.name->do_callback();
                f.category->value("Unused category"); f.cancel->do_callback();
            };
            Fl::add_timeout(.05,invoke,&action); window.saveNamed(); Fl::remove_timeout(invoke,&action);
            require(draft->saved_name.empty() && draft->dirty && library.existingName("Cancelled query").empty(),"Cancel preserves unsaved editor binding and creates no library entry");
        }
        language(old_language); window.useTheme(old_theme,old_css);
        action=[&] {
            auto f=form();
            require(std::string(f.name->value())=="New draft","Save suggests the current tab name");
            require(Fl::get_color(f.window->color())==Fl::get_color(window.theme().style("window").background),"Save form follows the current theme");
            bool literal=false;
            for(const auto *item=f.category->menubutton()->menu();item && item->text;++item)
                if(std::string(item->label())=="Group/one") literal=!(item->flags&FL_SUBMENU);
            require(literal,"Existing category slash stays a literal editable dropdown choice");
            f.name->value("../bad"); f.name->do_callback(); require(!f.save->active(),"Invalid name is rejected inline");
            f.name->value("Friendly query"); f.name->do_callback();
            f.category->value("New category"); require(f.save->active(),"New name/category can be saved together");
            snapshot(*f.window,directory/"query-save-form.png"); f.save->do_callback();
        };
        Fl::add_timeout(.05,invoke,&action); window.saveNamed(); Fl::remove_timeout(invoke,&action);
        require(draft->saved_name=="Friendly query" && !draft->dirty && library.read("Friendly query")=="SELECT 'draft';","Successful form publishes SQL then binds the clean editor");
        bool category_saved=false;
        for(const auto &entry : library.entries()) if(entry.name=="Friendly query") category_saved=entry.category=="New category";
        require(category_saved,"Typed new category is persisted with the query");
        draft->sql.append(" -- direct save"); window.saveSql();
        require(!Fl::modal() && library.read("Friendly query").find("direct save")!=std::string::npos && !draft->dirty,"Ctrl+S path saves bound query without another dialog");
        window.newQuery({}, {}, "SELECT 'replacement';", "existing QUERY");
        auto *replacement=window.current();
        action=[&] {
            auto f=form(); require(f.replace->visible() && !f.replace->value() && !f.save->active(),"Collision requires explicit inline consent");
            f.cancel->do_callback();
        };
        Fl::add_timeout(.05,invoke,&action); window.saveNamed(); Fl::remove_timeout(invoke,&action);
        require(library.read("Existing query")=="SELECT 'old';" && replacement->dirty,"Cancel cannot overwrite a collision");
        action=[&] {
            auto f=form(); f.replace->value(1); f.replace->do_callback();
            require(f.save->active() && std::string(f.save->label())==tr("Replace"),"Explicit consent changes the action to Replace");
            f.category->value("Replaced category"); f.save->do_callback();
        };
        Fl::add_timeout(.05,invoke,&action); window.saveNamed(); Fl::remove_timeout(invoke,&action);
        require(replacement->saved_name=="Existing query" && library.read("Existing query")=="SELECT 'replacement';","Replacement keeps canonical spelling and saves supplied SQL");
        Fl_Tree_Item *selected=nullptr;
        for(const auto &[item,entry] : window.library_items_) if(entry.name=="Friendly query") selected=item;
        require(selected,"Saved query appears in library"); window.library_tree_->select_only(selected,0);
        action=[&] {
            auto f=form(); f.name->value("Existing query"); f.name->do_callback();
            require(!f.save->active() && !f.replace->visible(),"Renaming cannot replace another query");
            f.name->value("Renamed query"); f.name->do_callback(); f.category->value("Renamed category"); f.save->do_callback();
        };
        Fl::add_timeout(.05,invoke,&action); window.libraryAction(1); Fl::remove_timeout(invoke,&action);
        require(draft->saved_name=="Renamed query" && library.existingName("Friendly query").empty() &&
                library.read("Renamed query").find("direct save")!=std::string::npos,"Combined metadata edit updates open binding and preserves saved SQL");
        window.tabs_->value(replacement); window.closeQuery();
        window.tabs_->value(draft); window.closeQuery(); window.tabs_->value(previous);
        library.remove("Existing query"); library.remove("Renamed query"); library.remove("Literal category"); window.refreshLibrary();
    }
    // Dispatch wheel events through a real table; read but never change the user's
    // Windows preference. Native scroll callbacks must update row positions/limits.
    static void tableWheel(Window &owner)
    {
        struct Table : ResultTable
        {
            using ResultTable::ResultTable;
            int pixels() const { return vscrollbar->value(); }
            int horizontal() const { return hscrollbar->value(); }
            int maximum() const { return static_cast<int>(vscrollbar->maximum()); }
            int viewport() const { return tih; }
        };
        Fl_Double_Window fixture(520,360,"Table wheel contracts");
        auto *table=new Table(12,12,496,336,owner.css);
        fixture.end();
        Section section; section.columns={"row"}; section.count=200;
        for(int i=0;i<200;++i) { Cell cell; cell.text=std::to_string(i); section.rows.push_back({cell}); }
        table->append(0,std::move(section)); table->col_width(0,1000);
        fixture.show(); Fl::check();
        table->set_selection(5,0,5,0); const auto selected=table->selectionText();
        auto wheel=[&](int dy,int dx=0) {
            Fl::e_x=table->x()+100; Fl::e_y=table->y()+80;
            Fl::e_x_root=fixture.x_root()+Fl::e_x; Fl::e_y_root=fixture.y_root()+Fl::e_y;
            Fl::e_dy=dy; Fl::e_dx=dx; Fl::e_state=0;
            Fl::handle(FL_MOUSEWHEEL,&fixture); Fl::e_dy=Fl::e_dx=0;
        };
        unsigned lines=3; bool page=false;
#ifdef _WIN32
        UINT setting=3;
        if(SystemParametersInfoW(SPI_GETWHEELSCROLLLINES,0,&setting,0))
        { page=setting==WHEEL_PAGESCROLL; if(!page) lines=setting; }
#endif
        const double step=page ? std::max(27,table->viewport()-27) : static_cast<double>(lines)*27;
        wheel(1);
        require(table->pixels()==static_cast<int>(std::min(step,static_cast<double>(table->maximum()))),
                "One wheel unit follows the system row/page preference instead of 16 pixels");
        wheel(-1); require(table->pixels()==0,"Reverse wheel returns to the first row");
        wheel(4);
        require(table->pixels()==static_cast<int>(std::min(4*step,static_cast<double>(table->maximum()))),"Multi-unit wheel input retains its magnitude");
        wheel(-10000); require(table->pixels()==0,"Wheel cannot scroll above the first row");
        wheel(10000);
        require(table->pixels()==(lines || page ? table->maximum() : 0),"Large wheel input clamps to the last row or respects disabled wheel scrolling");
        const auto vertical=table->pixels(); wheel(0,1);
        require(table->pixels()==vertical && table->horizontal()>0,"Horizontal wheel remains native and does not move vertical rows");
        require(table->selectionText()==selected,"Wheel scrolling preserves exact selected cells");
        fixture.hide();
    }
    // Use painted label hit areas rather than hard-coded label widths, including
    // translated names. Every press/release pair must select its target once.
    static void tabClick(Window &window,fltk_dock::Tabs &tabs,Fl_Widget &page)
    {
        int hit=-1;
        for(int x=tabs.x()+8;x<tabs.x()+tabs.w()-8;++x)
            if(tabs.which(x,tabs.y()+14)==&page) { hit=x+8; break; }
        require(hit>=0,"Target tab label is visible");
        mouse(window,FL_PUSH,hit,tabs.y()+14); mouse(window,FL_RELEASE,hit,tabs.y()+14);
        require(tabs.value()==&page,"One native press/release pair selects the clicked tab");
    }
    static void singleClicks(Window &window,QueryTab &tab)
    {
        window.newQuery({}, {}, {}, "Single-click query"); auto *other=window.current();
        for(int i=0;i<4;++i)
        {
            mouse(window,FL_PUSH,other->editor->x()+80,other->editor->y()+20);
            mouse(window,FL_RELEASE,other->editor->x()+80,other->editor->y()+20);
            tabClick(window,*window.tabs_,tab);
            mouse(window,FL_PUSH,tab.editor->x()+80,tab.editor->y()+20);
            mouse(window,FL_RELEASE,tab.editor->x()+80,tab.editor->y()+20);
            tabClick(window,*window.tabs_,*other);
        }
        window.tabs_->value(other); window.closeQuery(); window.tabs_->value(&tab);
        tab.output->value(tab.plan_panel);
        for(int i=0;i<4;++i)
        {
            mouse(window,FL_PUSH,tab.analyze->x()+8,tab.analyze->y()+12);
            mouse(window,FL_RELEASE,tab.analyze->x()+8,tab.analyze->y()+12);
            tabClick(window,*tab.output,*tab.result_panel);
            mouse(window,FL_PUSH,tab.result->x()+40,tab.result->y()+50);
            mouse(window,FL_RELEASE,tab.result->x()+40,tab.result->y()+50);
            tabClick(window,*tab.output,*tab.message_panel);
            mouse(window,FL_PUSH,tab.message_view->x()+40,tab.message_view->y()+20);
            mouse(window,FL_RELEASE,tab.message_view->x()+40,tab.message_view->y()+20);
            tabClick(window,*tab.output,*tab.plan_panel);
        }
        tab.output->value(tab.result_panel);
    }
    static void resultTools(Window &window)
    {
        auto *parent=Fl_Group::current(); Fl_Group::current(nullptr);
        ResultTable table(0,0,500,250,window.css); Fl_Group::current(parent);
        Section section; section.columns={"exact numeric","name"}; section.count=4;
        for(const auto &pair : std::vector<std::pair<std::string,std::string>>{{"9007199254740994","pear"},{"9007199254740993","apple"},{"-2","Apple pie"},{"10","plum"}})
        {
            Cell number,name; number.text=pair.first; number.type=1700; name.text=pair.second;
            section.rows.push_back({number,name});
        }
        table.append(0,section); table.sort(0,false);
        auto visible=table.visibleSections();
        require(visible[0].rows[0][0].text=="-2" && visible[0].rows[2][0].text=="9007199254740993",
                "Loaded numeric sorting preserves exact values beyond double precision");
        table.filter("APPLE"); visible=table.visibleSections();
        require(visible[0].rows.size()==2 && table.sections()[0].rows.size()==4,
                "Local filtering changes view references without dropping retained export data");
        require(table.findNext("apple") && table.selectionText().find("Apple pie")!=std::string::npos,
                "Find selects matching visible cell");
        require(table.findNext("apple") && table.selectionText().find("apple")!=std::string::npos,
                "Repeated find advances in visible sort order");
        require(!table.findNext("pear"),"Find never searches filtered-out retained rows");
        table.sort(0,true); visible=table.visibleSections();
        require(visible[0].rows[0][0].text=="9007199254740993","Descending sort applies to filtered rows");
        table.filter("");
        require(table.visibleSections()[0].rows.size()==4,"Clearing a local filter restores all retained rows without SQL");
        table.clear(true); section.rows.clear();
        for(const auto &value : {"NaN","0","-Infinity","-0","Infinity"})
        { Cell cell; cell.text=value; cell.type=701; section.rows.push_back({cell}); }
        table.append(0,section); table.sort(0,false); visible=table.visibleSections();
        require(visible[0].rows.front()[0].text=="-Infinity" && visible[0].rows.back()[0].text=="NaN" &&
                visible[0].rows[3][0].text=="Infinity","Numeric special values and signed zero have consistent sort ordering");
        const auto blocked=window.settings_.parent_path()/"blocked-recovery";
        writeFile(blocked,"not a directory");
        auto original=std::move(window.recovery_);
        window.recovery_=std::make_unique<WorkspaceRecovery>(blocked/"workspace.json");
        window.recovery_->submit(window.workspace());
        window.save();
        require(Json::parse(readFile(window.settings_)).contains("tabs"),"A recovery IO failure never blocks normal workspace saving");
        window.recovery_=std::move(original);
        std::filesystem::remove(blocked);
    }
    static void run(Window &window, const Profile &profile)
    {
        auto *server = window.tree_->find_item(profile.name.c_str());
        Cell database;
        database.text = profile.database;
        Section databases;
        databases.rows = {{database}};
        window.populateCatalog(server, 1, {databases});
        auto *db = server->child(0);
        Cell schema;
        schema.text = "public";
        Section schemas;
        schemas.rows = {{schema}};
        window.populateCatalog(db, 2, {schemas});
        auto *root = db->child(0);
        Section objects;
        const auto row = [](const char *name, const char *type, const char *arguments, const char *oid)
        {
            std::vector<Cell> cells(4);
            cells[0].text = name;
            cells[1].text = type;
            cells[2].text = arguments;
            cells[3].text = oid;
            return cells;
        };
        objects.rows = {row("same_name", "r", "", "1"), row("partitioned", "p", "", "2"),
                        row("same_name", "v", "", "3"), row("cache", "m", "", "4"),
                        row("counter", "S", "", "5"), row("remote", "f", "", "6"),
                        row("calculate", "F", "value integer", "7"),
                        row("calculate", "F", "value text", "8"),
                        row("refresh_cache", "P", "", "9"), row("on_change", "T", "", "10")};
        window.populateCatalog(root, 3, {objects});
        require(root->children() == 8, "Schema has eight separate object categories");
        require(std::string(root->child(0)->label()) == "Tables (2)" &&
                    root->child(0)->children() == 2,
                "Ordinary and partitioned tables share a counted category");
        require(root->child(1)->children() == 1 && root->child(2)->children() == 1 &&
                    root->child(3)->children() == 1 && root->child(4)->children() == 1,
                "Views, materialized views, sequences and foreign tables stay distinct");
        auto *functions = root->child(5);
        require(std::string(functions->label()) == "Functions (2)" &&
                    std::string(functions->child(0)->label()) == "calculate(value integer)" &&
                    std::string(functions->child(1)->label()) == "calculate(value text)",
                "Function overloads retain their signatures");
        const auto &routine = window.nodes_.at(functions->child(1));
        require(routine.kind == 6 && routine.oid == "8" && routine.name == "calculate" &&
                    routine.profile == profile.id && routine.database == profile.database &&
                    routine.schema == "public" && routine.loaded,
                "Routine metadata targets its exact OID and database without a column request");
        auto *procedure = root->child(6)->child(0);
        auto *trigger = root->child(7)->child(0);
        require(window.nodes_.at(procedure).object_type == "P" &&
                    window.nodes_.at(trigger).object_type == "T",
                "Procedures and trigger functions have separate identities");
        window.tree_->select_only(functions, 0);
        window.newQuery({}, {}, {}, "Catalog group target");
        auto *tab = findTab(window, "Catalog group target");
        require(tab && tab->database == profile.database && !tab->session,
                "A group can open a query in its owning database without executing SQL");
        window.closeQuery();
        pgjr::language("nl");
        window.localizeCatalog();
        require(std::string(functions->label()) == "Functies (2)" &&
                    std::string(functions->child(0)->label()) == "calculate(value integer)",
                "Only group captions are translated, never object names");
        pgjr::language("en");
        window.refreshCatalog();
        require(window.nodes_.size() == 1 && server->children() == 0,
                "Catalog refresh releases all group, relation and routine metadata");
        window.newQuery(profile.id, profile.database, "SELECT 42;", "Keep this name");
        auto *renamed = findTab(window, "Keep this name");
        window.newQuery(profile.id, "unrelated_database", {}, "Other database");
        auto *unrelated = findTab(window, "Other database");
        window.databaseRenamed(profile.id, profile.database, "renamed_database");
        auto *script = renamed->sql.text();
        const std::string sql = script;
        std::free(script);
        require(renamed->database == "renamed_database" && renamed->name == "Keep this name" &&
                    sql == "SELECT 42;",
                "Renaming updates connection targets while keeping custom tab names");
        require(unrelated->database == "unrelated_database" &&
                    window.profile(profile.id)->database == "renamed_database",
                "Renaming updates maintenance database without changing unrelated tabs");
        const auto saved = Json::parse(readFile(window.settings_));
        require(saved["profiles"][0]["database"] == "renamed_database",
                "Renamed maintenance database is persisted");
        window.databaseRenamed(profile.id, "renamed_database", profile.database);
        window.closeQuery();
        renamed->dirty = false;
        window.closeQuery();
    }
    // Verify selection/whole-query scope without changing the user's system clipboard.
    // The host and editor menus use the same conversion and publication method.
    // Completion text is assembled on the GUI thread. Server diagnostics and
    // identifiers must remain byte-identical while UI status words switch locale.
    static void translationCoverage()
    {
        Event event; event.kind=Event::Finished; event.elapsed_ms=37; event.transaction=true;
        event.detail="ERROR: relation \"Completed\" does not exist";
        for(const char* locale : {"en","nl","de"}) {
            language(locale);
            auto text=eventText(event);
            require(text.find(tr("Completed"))==0 && text.find(tr("Transaction open"))!=std::string::npos &&
                    text.find("37 ms")!=std::string::npos && text.find(event.detail)!=std::string::npos,
                    "Completion UI is localized without changing server diagnostics");
            event.success=false; event.cancelled=true;
            require(eventText(event).find(tr("Cancelled"))==0,"Cancellation completion follows the current locale");
            event.cancelled=false;
            require(eventText(event).find(tr("Failed"))==0,"Failed completion follows the current locale");
            event.success=true;
        }
        language("nl");
        require(std::string(tr("Disconnected"))=="Niet verbonden" &&
                std::string(tr("Catalog loaded"))=="Catalogus geladen" &&
                std::string(tr("Match selected"))=="Overeenkomst geselecteerd",
                "Dutch dynamic target, catalog and search messages have translations");
        language("en");
    }
    static void javascriptCopy(Window &window)
    {
        Fl_Text_Buffer sql;
        SqlEditor editor(0, 0, 320, 180);
        require(editor.javascriptArray() == sqlJavascriptArray(""), "Detached SQL editor formats an empty array item");
        editor.buffer(&sql);
        const std::string source = "SELECT 'caf\u00e9';\n\nSELECT \"name\";\n";
        sql.text(source.c_str());
        editor.insert_position(3);
        require(editor.javascriptArray() == sqlJavascriptArray(source), "Unselected JavaScript copy uses the whole query");
        const int first = static_cast<int>(source.find('\''));
        const int last = static_cast<int>(source.find('\'', first + 1) + 1);
        sql.select(first, last);
        require(editor.javascriptArray() == sqlJavascriptArray("'caf\u00e9'"), "JavaScript copy uses the exact partial-line Unicode selection");
        int selected_first = 0, selected_last = 0;
        require(sql.selection_position(&selected_first, &selected_last) && selected_first == first && selected_last == last &&
                    editor.insert_position() == 3, "JavaScript conversion preserves selection and insertion point");
        sql.unselect();
        require(editor.javascriptArray() == sqlJavascriptArray(source), "Repeated conversion leaves the entire SQL buffer unchanged");
        require(window.menu_->find_item("Edit/Copy as JavaScript array"), "JavaScript copy is discoverable in Edit");
    }
    // Exercise the real prompt and native undo on SQL fixtures, without executing
    // statements, opening files, touching credentials or using the OS clipboard.
    static void resultNames(Window &window, QueryTab &tab)
    {
        struct Prompt { std::string answer, initial; bool cancel = false, seen = false; } prompt;
        auto respond = [](void *data) {
            auto &state = *static_cast<Prompt *>(data);
            auto *dialog = Fl::modal();
            require(dialog, "Result-name action opens a native modal prompt");
            Fl_Input *input = nullptr;
            Fl_Button *button = nullptr;
            for (int i = 0; i < dialog->children(); ++i)
            {
                if (auto *field = dynamic_cast<Fl_Input *>(dialog->child(i))) input = field;
                if (auto *candidate = dynamic_cast<Fl_Button *>(dialog->child(i)))
                    if (state.cancel ? candidate->label() && std::string(candidate->label()) == tr("Cancel")
                                     : dynamic_cast<Fl_Return_Button *>(candidate) != nullptr) button = candidate;
            }
            require(input && button, "Result-name prompt contains a field and the chosen action");
            state.initial = input->value();
            input->value(state.answer.c_str());
            state.seen = true;
            button->do_callback();
        };
        auto read = [&] { char *raw = tab.sql.text(); std::string value = raw; std::free(raw); return value; };
        const auto original = read();
        auto edit = [&](const std::string &name, int position, bool cancel = false) {
            prompt = {name, {}, cancel};
            Fl::add_timeout(.02, respond, &prompt);
            tab.editor->nameResult(position);
            Fl::remove_timeout(respond, &prompt);
            require(prompt.seen, "Result-name prompt was exercised");
        };
        const std::string source = "SELECT 1;\n\nSELECT 'caf\u00e9;';\n";
        tab.sql.text(source.c_str()); tab.sql.unselect();
        tab.editor->insert_position(3);
        const int second = static_cast<int>(source.find("SELECT", 1));
        tab.sql.select(second, second + 6);
        edit("  Tweede \u00e9\U0001f337  ", second + 9);
        std::string error;
        auto parts = splitSql(read(), error);
        require(error.empty() && parts.size() == 2 && parts[0].title.empty() && parts[1].title == "Tweede \u00e9\U0001f337",
                "Naming targets the supplied statement without changing neighboring SQL");
        int a = 0, b = 0;
        tab.sql.selection_position(&a, &b);
        require(tab.editor->insert_position() == 3 && read().substr(a, b - a) == "SELECT",
                "Naming preserves a distant caret and shifts the selected SQL");
        require(tab.sql.undo() && read() == source, "A single Undo restores the exact SQL before naming");
        tab.sql.text("-- @resultaat: Oud\r\nSELECT 1;\r\n");
        tab.editor->insert_position(tab.sql.length());
        edit("Nieuw", -1);
        require(prompt.initial == "Oud" && read() == "-- @resultaat: Nieuw\r\nSELECT 1;\r\n",
                "Rename prefills the current name and preserves CRLF");
        const auto before_cancel = read();
        edit("Cancelled", -1, true);
        require(read() == before_cancel, "Cancel preserves SQL exactly");
        tab.sql.text("-- @resultaat: First\n/* -- @resultaat: not metadata */\n-- @resultaat: Last\nSELECT '-- @resultaat: literal';");
        tab.editor->insert_position(tab.sql.length());
        edit("", -1);
        parts = splitSql(read(), error);
        require(parts.size() == 1 && parts[0].title.empty() && read().find("/* -- @resultaat: not metadata */") != std::string::npos &&
                    read().find("'-- @resultaat: literal'") != std::string::npos,
                "Clearing removes all real annotations while retaining comments and string contents");
        tab.sql.text("SELECT 1;SELECT 2;");
        tab.editor->insert_position(tab.sql.length());
        edit("Inline", -1);
        require(read() == "SELECT 1;\n-- @resultaat: Inline\nSELECT 2;", "Inline statements get a separate annotation line");
        tab.sql.text("SELECT 1;"); tab.editor->insert_position(0);
        edit("First", -1);
        require(tab.editor->insert_position() == static_cast<int>(read().find("SELECT")),
                "A caret at the insertion boundary stays on its SQL");
        // Choose the actual localized context entry by its native mnemonic.
        language("nl");
        prompt = {{}, {}, true};
        auto choose_name = [](void *) {
            auto *popup = Fl::grab(); require(popup, "SQL result-name context menu is open");
            const auto key = Fl::e_keysym, state = Fl::e_state;
            auto *old_text = Fl::e_text;
            const int old_length = Fl::e_length;
            char entered[] = "n";
            Fl::e_keysym = 'n'; Fl::e_state = 0; Fl::e_text = entered; Fl::e_length = 1;
            Fl::handle(FL_SHORTCUT, popup);
            Fl::e_keysym = key; Fl::e_state = state; Fl::e_text = old_text; Fl::e_length = old_length;
        };
        Fl::add_timeout(.02, choose_name);
        Fl::add_timeout(.05, respond, &prompt);
        mouse(window, FL_PUSH, tab.editor->x() + 60, tab.editor->y() + 30, FL_RIGHT_MOUSE);
        Fl::remove_timeout(choose_name); Fl::remove_timeout(respond, &prompt);
        require(prompt.seen && read() == "-- @resultaat: First\nSELECT 1;",
                "Localized context menu reaches result naming and cancellation preserves SQL");
        language("en");
        tab.sql.text(original.c_str()); tab.sql.unselect();
    }
    // Exercise actual nested tab input and host/library actions on isolated files.
    // The test never executes SQL and never invokes the OS clipboard commands.
    // Composite only our owned root and its native menu windows for visual review.
    // Native menus live in separate windows and do not appear in a root-only draw.
    static void menubarSnapshot(Window &window,const std::filesystem::path &path)
    {
        struct Capture { Window* owner; std::filesystem::path path; } capture{&window,path};
        auto take=[](void *data) {
            auto& capture=*static_cast<Capture*>(data);
            auto& owner=*capture.owner;
            auto* grabbed=Fl::grab(); require(grabbed,"Synthetic menubar has grabbed its popup");
            Fl_Image_Surface surface(owner.w(),owner.h());
            Fl_Surface_Device::push_current(&surface); surface.draw(&owner);
            for(auto* menu=Fl::first_window();menu;menu=Fl::next_window(menu))
                if(menu->shown() && dynamic_cast<Fl_Menu_Window*>(menu))
                    surface.draw(menu,menu->x_root()-owner.x_root(),menu->y_root()-owner.y_root());
            std::unique_ptr<Fl_RGB_Image> pixels(surface.image());
            Fl_Surface_Device::pop_current();
            require(fl_write_png(capture.path.string().c_str(),pixels.get())==0,"Write native menubar composite");
            const int key=Fl::e_keysym; Fl::e_keysym=FL_Escape;
            Fl::handle(FL_KEYDOWN,grabbed); Fl::e_keysym=key;
        };
        Fl::e_x=window.menu_->x()+22; Fl::e_y=window.menu_->y()+12;
        Fl::e_x_root=window.x_root()+Fl::e_x; Fl::e_y_root=window.y_root()+Fl::e_y;
        Fl::add_timeout(.05,take,&capture);
        window.menu_->play_menu(window.menu_->menu());
        Fl::remove_timeout(take,&capture);
    }
    static void interactions(Window &window,QueryTab &tab,const std::filesystem::path &directory)
    {
        translationCoverage();
        javascriptCopy(window);
        resultNames(window, tab);
        queryForms(window,directory);
        tableWheel(window);
        singleClicks(window,tab);
        tab.output->value(tab.plan_panel); Fl::check();
        for(auto *option : {tab.analyze,tab.buffers,tab.verbose,tab.costs,tab.timing})
        {
            if(!option->active()) continue;
            const int before=option->value();
            mouse(window,FL_PUSH,option->x()+9,option->y()+12);
            mouse(window,FL_RELEASE,option->x()+9,option->y()+12);
            require(option->value()!=before,"Execution plan checkbox responds through nested native tabs");
        }
        require(bool(tab.timing->active())==bool(tab.analyze->value()),"Timing follows ANALYZE policy");
        require(tab.analyze->active() && tab.plan_warning->visible() && tab.plan_warning->label() && *tab.plan_warning->label(),
                "ANALYZE stays editable and shows its execution warning inline");
        snapshot(window,directory/"interaction-plan.png");
        const auto first=tab.result_panel->x();
        Fl::e_x=tab.output->x()+18; Fl::e_y=tab.output->y()+12; Fl::e_dx=0; Fl::e_dy=1;
        Fl::handle(FL_MOUSEWHEEL,&window); Fl::e_dy=0;
        require(tab.result_panel->x()==first,"Wheel over fitting result tabs preserves page bounds");
        tab.output->value(tab.result_panel); Fl::check();
        struct Key { int key,state; bool invoked=false; std::filesystem::path screenshot; };
        auto choose=[](void *data) {
            auto &key=*static_cast<Key*>(data); auto *popup=Fl::grab();
            if(!popup) throw std::runtime_error("Context menu did not grab input");
            if(!key.screenshot.empty()) snapshot(*popup,key.screenshot);
            const auto old_key=Fl::e_keysym,old_state=Fl::e_state;
            Fl::e_keysym=key.key; Fl::e_state=key.state;
            key.invoked=true; Fl::handle(FL_KEYDOWN,popup);
            Fl::e_keysym=old_key; Fl::e_state=old_state;
        };
        Key select{'a',FL_CTRL};
        Fl::add_timeout(.05,choose,&select);
        mouse(window,FL_PUSH,tab.result->x()+25,tab.result->y()+50,FL_RIGHT_MOUSE);
        Fl::remove_timeout(choose,&select);
        require(select.invoked && !tab.result->selectionText().empty(),"Result context Select all selects actual data");
        require(tab.result->selectionText().find("9007199254740993.125")!=std::string::npos,"Selected TSV preserves exact numeric text");
        int saved=0; const auto original_save=tab.editor->save_query;
        tab.editor->save_query=[&] { ++saved; };
        language("nl");
        require(std::string(Fl_Input::copy_menu_text)=="Kopi\u00ebren","Native FLTK context captions follow Dutch");
        Key save{'s',FL_CTRL|FL_SHIFT};
        save.screenshot=directory/"sql-context-padded.png";
        auto hover=[](void *) {
            auto *popup=Fl::grab();
            require(popup,"Synthetic SQL menu is open before hovering");
            Fl::e_x=popup->w()-5; Fl::e_y=75;
            Fl::e_x_root=popup->x_root()+Fl::e_x; Fl::e_y_root=popup->y_root()+Fl::e_y;
            popup->handle(FL_MOVE);
        };
        Fl::add_timeout(.02,hover);
        Fl::add_timeout(.05,choose,&save);
        mouse(window,FL_PUSH,tab.editor->x()+60,tab.editor->y()+30,FL_RIGHT_MOUSE);
        Fl::remove_timeout(choose,&save); Fl::remove_timeout(hover); tab.editor->save_query=original_save;
        require(save.invoked && saved==1,"Localized SQL context Save as named query reaches the host once");
        window.changeLanguage("nl");
        require(window.menu_->find_item("Bewerken/Kopi\u00ebren als JavaScript-array"), "JavaScript copy has a Dutch Edit menu entry");
        require(window.execution_menu_->size()>=6 && (window.execution_menu_->menu()[1].flags&FL_MENU_INACTIVE),
                "Native toolbar execution menu exposes explicit actions and disables empty selection");
        snapshot(window,directory/"readiness-nl.png");
        window.changeLanguage("en");
        require(std::string(tab.plan_panel->label())=="Execution plan","Language round-trip distinguishes Explain action from its output page");
        const auto original_run=tab.editor->run_query;
        std::vector<QueryAction> dispatched;
        tab.editor->run_query=[&](QueryAction action) { dispatched.push_back(action); };
        tab.sql.select(0,6);
        const int run_keys[]={FL_F+5,FL_F+5,FL_F+5,FL_F+7,FL_F+7};
        const int states[]={0,FL_SHIFT,FL_CTRL,0,FL_SHIFT};
        for(int i=0;i<5;++i)
        {
            Key command{run_keys[i],states[i]};
            Fl::add_timeout(.05,choose,&command);
            mouse(window,FL_PUSH,tab.editor->x()+60,tab.editor->y()+30,FL_RIGHT_MOUSE);
            Fl::remove_timeout(choose,&command);
            require(command.invoked && dispatched.size()==static_cast<std::size_t>(i+1) && dispatched.back()==static_cast<QueryAction>(i),
                    "SQL context shortcuts dispatch their explicit execution action once");
        }
        tab.editor->run_query=original_run; tab.sql.unselect();
        resultTools(window);
        Key cancel{FL_Escape,0};
        Fl::add_timeout(.05,choose,&cancel);
        mouse(window,FL_PUSH,tab.editor->x()+60,tab.editor->y()+30,FL_RIGHT_MOUSE);
        Fl::remove_timeout(choose,&cancel);
        window.refreshLibrary();
        Fl_Tree_Item *item=nullptr;
        for(const auto &[node,value] : window.library_items_) if(value.name=="Regression query") item=node;
        require(item,"Isolated saved query exists");
        window.library_tree_->select_only(item,0);
        char *raw=tab.sql.text(); const std::string old_sql=raw; std::free(raw);
        const auto name=tab.name,profile=tab.profile_id,database=tab.database;
        tab.dirty=false; window.openNamed(true);
        raw=tab.sql.text(); const std::string copied=raw; std::free(raw);
        require(copied=="select 1;" && tab.name==name && tab.profile_id==profile && tab.database==database && tab.dirty && !tab.session,
                "Copy saved query keeps current target and creates dirty text without executing SQL");
        tab.sql.text(old_sql.c_str()); tab.dirty=false;
        window.library_tree_->show_item(item); window.redraw(); Fl::check();
        const auto count=window.queries_.size();
        mouse(window,FL_PUSH,item->x()+25,item->y()+item->h()/2,FL_LEFT_MOUSE,1);
        mouse(window,FL_RELEASE,item->x()+25,item->y()+item->h()/2,FL_LEFT_MOUSE,1);
        require(window.queries_.size()==count+1 && window.current()->saved_name=="Regression query" && !window.current()->session,
                "Double-click on an already selected saved query opens exactly one new tab without SQL");
        window.closeQuery();
        Key library_cancel{FL_Escape,0};
        Fl::add_timeout(.05,choose,&library_cancel);
        mouse(window,FL_PUSH,item->x()+25,item->y()+item->h()/2,FL_RIGHT_MOUSE);
        Fl::remove_timeout(choose,&library_cancel);
        require(library_cancel.invoked && window.queries_.size()==count,"Saved-query context menu cancels without opening or deleting");
        for(const char *palette : {"dark","light"})
        {
            window.useTheme(palette);
            struct Alert { const Theme *theme; bool valid=false; } alert{&window.theme()};
            auto inspect=[](void *data) {
                auto &state=*static_cast<Alert*>(data); auto *dialog=Fl::modal();
                if(!dialog) throw std::runtime_error("Native input dialog is missing");
                state.valid=Fl::get_color(dialog->color())==Fl::get_color(state.theme->style("window").background);
                dialog->hide();
            };
            Fl::add_timeout(.05,inspect,&alert); safeInput("Query name:","synthetic"); Fl::remove_timeout(inspect,&alert);
            require(alert.valid,"Native input dialog follows current dark/light palette");
            alert.valid=false;
            Fl::add_timeout(.05,inspect,&alert); window.searchReplace(); Fl::remove_timeout(inspect,&alert);
            require(alert.valid,"Application dialog follows current dark/light theme");
        }
    }
};
} // namespace pgjr

int main(int argc, char **argv)
{
    try
    {
        Fl::lock();
        if(argc==3 && std::string(argv[1])=="--workflow-integration")
            return pgjr::CatalogTest::workflow(std::filesystem::u8path(argv[2]));
        if(argc==4 && std::string(argv[1])=="--recovery-probe")
            return pgjr::CatalogTest::recoveryProbe(std::filesystem::u8path(argv[2]),std::string(argv[3])=="write");
        auto directory = argc > 1 ? std::filesystem::u8path(argv[1])
                                  : std::filesystem::temp_directory_path() / pgjr::newId();
        std::filesystem::create_directories(directory);
        auto settings = directory / "ui-workspace.json";
        pgjr::Json state = {
            {"profiles", pgjr::Json::array()},
            {"tabs",
             pgjr::Json::array(
                 {{{"profile", ""},
                   {"database", "postgres"},
                   {"name", "Cell renderer check"},
                   {"sql", "-- @resultaat: Rendering check\nSELECT 9007199254740993.125, true, 'hello';"},
                   {"widths", {280, 210, 160, 100}}}})}};
        state["history"] = pgjr::Json::array({{{"sql", "select * from t_object limit 10"},
                                               {"profile", ""},
                                               {"database", "postgres"},
                                               {"plan", false}}});
        pgjr::Profile profile;
        profile.id = "regression-profile";
        profile.name = "Regression server";
        profile.database = "selected_database";
        state["profiles"] = std::vector<pgjr::Profile>{profile};
        const auto monitors = pgjr::monitorConfiguration();
        // Hosted desktops can be smaller than the rendering fixture used below.
        // Save a rectangle that fits this work area, so exact restoration is meaningful.
        int work_x, work_y, work_w, work_h;
        Fl::screen_work_area(work_x, work_y, work_w, work_h, 0);
        const int saved_width = std::min(1100, std::max(160, work_w - 16));
        const int saved_height = std::min(720, std::max(100, work_h - 48));
        state["layouts"][monitors] = {
            {"window", {{"x", work_x + 8}, {"y", work_y + 40}, {"w", saved_width}, {"h", saved_height}}},
            {"dialogs",
             {{"cell-details", {{"x", work_x + 40}, {"y", work_y + 60}, {"w", 850}, {"h", 590}}}}}};
        state["layouts"]["other-monitor-configuration"] = {
            {"window", {{"x", 2000}, {"y", 80}, {"w", 1400}, {"h", 900}}}};
        pgjr::writeFile(settings, state.dump());
        pgjr::QueryLibrary(settings.parent_path() / "queries")
            .save("Regression query", "select 1;", "Regression/category", {});
        FLTK_Css css;
        require(css.parse("window { background: #edf1f5; color: #203040; } button { background: #e0e8f0; "
                          "color: #203040; border: 1px solid #a0b0c0; border-radius: 4px; } cell { "
                          "background: #ffffff; color: #203040; border: 1px solid #c0ccd8; font-size: 14px; "
                          "} cell.section { background: #c5d7e9; } cell.header { background: #dce6f0; }"),
                "CSS parse");
        pgjr::Window window(css, settings);
        require(window.w() == saved_width && window.h() == saved_height,
                ("Main size restores from the current monitor configuration: expected " +
                 std::to_string(saved_width) + "x" + std::to_string(saved_height) + ", got " +
                 std::to_string(window.w()) + "x" + std::to_string(window.h()))
                    .c_str());
        {
            Fl_Double_Window dialog(500, 300);
            dialog.end();
            dialog.resizable(dialog);
            pgjr::restoreRectangle(dialog, {{"x", -90000}, {"y", -90000}, {"w", 90000}, {"h", 90000}});
            int sx, sy, sw, sh;
            Fl::screen_work_area(sx, sy, sw, sh, dialog.x(), dialog.y());
            require(dialog.x() >= sx && dialog.y() >= sy && dialog.x() + dialog.w() <= sx + sw &&
                        dialog.y() + dialog.h() <= sy + sh,
                    "A disconnected screen or oversized rectangle stays in the current work area");
            pgjr::Json dialogs = pgjr::Json::object();
            {
                pgjr::DialogPlacement placement(dialog, dialogs, "test", window);
                dialog.resize(sx + 40, sy + 60, 600, 380);
            }
            dialog.resize(sx + 80, sy + 80, 500, 300);
            {
                pgjr::DialogPlacement placement(dialog, dialogs, "test", window);
                require(dialog.w() == 600 && dialog.h() == 380 && dialog.x() == sx + 40,
                        "Resizable dialog position and size restore independently");
            }
            Fl_Double_Window form(470, 430);
            form.end();
            {
                pgjr::DialogPlacement placement(form, dialogs, "test", window);
                require(form.w() == 470 && form.h() == 430 && form.x() == sx + 40,
                        "Fixed forms restore position while retaining usable control dimensions");
            }
        }
        window.refreshLibrary();
        window.refreshLibrary(false);
        auto broken = directory / "broken-workspace.json";
        pgjr::writeFile(broken, "{broken");
        bool protected_file = false;
        try
        {
            pgjr::Window invalid(css, broken);
        }
        catch (...)
        {
            protected_file = true;
        }
        require(protected_file && pgjr::readFile(broken) == "{broken",
                "Invalid workspace is never overwritten on startup");
        auto *tab = findTab(window);
        require(tab && tab->name == "Cell renderer check", "Restored named tab");
        auto *browser = findProfileTree(window, profile.name.c_str());
        require(browser != nullptr, "Isolated profile appears in browser");
        pgjr::CatalogTest::run(window, profile);
        struct AboutCheck
        {
            std::filesystem::path screenshot;
            std::filesystem::path logo_screenshot;
            bool valid = false;
        };
        const bool was_shown=window.shown();
        window.show(); Fl::check();
        for (const char *theme : {"classic", "office", "light", "dark"})
        {
            window.useTheme(theme);
            pgjr::CatalogTest::menubarSnapshot(window,directory/(std::string("menubar-join-")+theme+".png"));
            auto *selected=browser->find_item(profile.name.c_str());
            browser->select_only(selected,0);
            const auto ink=fl_contrast(selected->labelfgcolor(),browser->selection_color());
            require(Fl::get_color(ink)==Fl::get_color(FL_WHITE) || std::string(theme)=="dark",
                    "Light tree selection has white text on blue");
            snapshot(window,directory/(std::string("tree-selection-")+theme+".png"));
            AboutCheck about_check{directory / (std::string("fltk-about-") + theme + ".png"),
                                   directory / (std::string("fltk-about-logo-") + theme + ".png")};
            Fl::add_timeout(0.05, [](void *data)
            {
                auto &check = *static_cast<AboutCheck *>(data);
                if (auto *dialog = Fl::modal())
                {
                    Fl_Tabs *tabs = nullptr;
                    for (int i = 0; i < dialog->children(); ++i)
                        if (auto *candidate = dynamic_cast<Fl_Tabs *>(dialog->child(i))) tabs = candidate;
                    require(tabs && tabs->children() == 2, "About uses native application/library tabs");
                    auto *general = tabs->child(0)->as_group();
                    auto *libraries = tabs->child(1)->as_group();
                    require(general && libraries, "Both About tab pages are real groups");
                    require(Fl::get_color(tabs->selection_color())==Fl::get_color(general->color()),
                            "About active tab shares its page surface instead of the selection accent");
                    aboutLogoSnapshot(*dialog, *general, check.logo_screenshot);
                    for (int i = 0; i < general->children(); ++i)
                        if (auto *link = dynamic_cast<Fl_Help_View *>(general->child(i)))
                            check.valid = link->value() &&
                                std::string(link->value()).find("href=\"https://hdijkema.github.io/penthario/\"") != std::string::npos &&
                                !link->scrollbar()->visible() && !link->hscrollbar()->visible();
                    tabs->value(libraries);
                    for (int i = 0; i < libraries->children(); ++i)
                        if (auto *view = dynamic_cast<Fl_Help_View *>(libraries->child(i)))
                        {
                            const std::string value = view->value() ? view->value() : "";
                            for (const auto &item : pgjr::builtLibraries)
                                require(value.find(std::string(item.name)+"</td><td>"+item.version)!=std::string::npos &&
                                            value.find(item.license_url)!=std::string::npos && value.find(item.homepage)!=std::string::npos,
                                        "About shows actual build versions and both library links");
                            require(value.find("PostgreSQL libpq")!=std::string::npos && value.find("nlohmann/json")!=std::string::npos,
                                    "About includes loaded libpq and JSON dependencies");
                            require(Fl::get_color(view->color())==Fl::get_color(dialog->color()), "Library view follows the active dialog theme");
                        }
                    snapshot(*dialog, check.screenshot);
                    dialog->hide();
                }
            }, &about_check);
            window.about();
            require(about_check.valid, "About contains the homepage hyperlink without scrollbars");
        }
        if(!was_shown) window.hide();
        browser->select_only(browser->find_item(profile.name.c_str()), 0);
        window.newQuery({}, {}, {}, "Selected database");
        auto *selected_tab = findTab(window, "Selected database");
        require(selected_tab && selected_tab->profile_id == profile.id &&
                    selected_tab->database == "selected_database" && !selected_tab->session,
                "New query uses browser selection instead of the active tab without connecting");
        window.newQuery(profile.id, "explicit_database", {}, "Explicit database");
        auto *explicit_tab = findTab(window, "Explicit database");
        require(explicit_tab && explicit_tab->database == "explicit_database" && !explicit_tab->session,
                "Explicit query target takes precedence over browser selection");
        window.closeQuery();
        window.closeQuery();
        pgjr::language("nl");
        pgjr::localize(window);
        require(std::string(tab->result_panel->label()) == "Resultaten", "Dutch native translation catalog");
        pgjr::language("de");
        pgjr::localize(window);
        require(std::string(tab->result_panel->label()) == "Ergebnisse", "German native translation catalog");
        pgjr::language("en");
        pgjr::localize(window);
        auto original =
            std::string("-- @resultaat: Rendering check\nSELECT 9007199254740993.125, true, 'hello';");
        tab->sql.text("alpha alphabet ALPHA");
        tab->editor->insert_position(0);
        require(tab->editor->replace("alpha", "x", true, false, true) == 2,
                "Whole-word replace without changing partial identifiers");
        char *replaced = tab->sql.text();
        require(std::string(replaced) == "x alphabet x", "Replacement contents");
        std::free(replaced);
        tab->sql.text("SELECT 1;\nSELECT 2;");
        tab->sql.select(0, tab->sql.length());
        tab->editor->toggleComment();
        char *commented = tab->sql.text();
        require(std::string(commented) == "-- SELECT 1;\n-- SELECT 2;", "Line comment toggle");
        std::free(commented);
        tab->editor->toggleComment();
        tab->sql.unselect();
        tab->editor->insert_position(6);
        tab->editor->indent();
        char *indented = tab->sql.text();
        require(std::string(indented) == "SELECT     1;\nSELECT 2;", "Tab inserts spaces at the caret");
        std::free(indented);
        tab->sql.text(original.c_str());
        require(!tab->session, "Startup must not connect or execute SQL");
        pgjr::Section section;
        section.title = "Typed values";
        section.columns = {"Text", "Exact numeric", "Binary", "Boolean"};
        section.count = 2;
        section.status = "SELECT 2";
        pgjr::Cell text;
        text.null = false;
        text.type = 25;
        text.text = "Double-click for wrapped cell details";
        pgjr::Cell number = text;
        number.type = 1700;
        number.text = "9007199254740993.125";
        pgjr::Cell binary = text;
        binary.type = 17;
        binary.text.clear();
        binary.binary = {0, 31, 163, 255};
        pgjr::Cell boolean = text;
        boolean.type = 16;
        boolean.text = "t";
        auto null = text;
        null.null = true;
        section.rows = {{text, number, binary, boolean}, {null, number, binary, boolean}};
        tab->result->clear(true);
        tab->result->append(0, section);
        require(tab->result->columnLabel(0) == "Text" && tab->result->rows() == 3,
                "A single result starts with named column headers and data, without duplicate headings");
        require(tab->result->widths() == std::vector<int>({280, 210, 160, 100}),
                "Column widths survive first result");
        require(tab->result->copyText().find("9007199254740993.125") != std::string::npos,
                "Copy retains exact numeric source");
        section.title = "Second statement";
        tab->result->append(1, section);
        require(tab->result->sections().size() == 2, "Continuous intermediate results");
        tab->result->clear(false);
        tab->result->append(0, section);
        tab->result->append(1, section);
        require(tab->result->sections().size() == 1, "Last result only");
        tab->result->clear(true);
        tab->result->append(0, section);
        tab->result->append(1, section);
        window.show();
        window.resize(window.x(), window.y(), 1200, 820);
        Fl::check();
        // Verify the real widget hierarchy dispatches native table header drags.
        tab->result->clear(true);
        tab->result->append(0, section);
        const int header_x =
            tab->result->x() + Fl::box_dx(tab->result->box()) + tab->result->col_width(0) - 7;
        const int header_y = tab->result->y() + Fl::box_dy(tab->result->box()) + 14;
        const int old_width = tab->result->col_width(0);
        mouse(window, FL_MOVE, header_x, header_y);
        mouse(window, FL_MOVE, header_x + 1, header_y);
#ifdef _WIN32
        require(GetCursor() == LoadCursorW(nullptr, MAKEINTRESOURCEW(32644)),
                "Resize cursor survives consecutive moves through the parent hierarchy");
#endif
        mouse(window, FL_PUSH, header_x, header_y);
        mouse(window, FL_DRAG, header_x + 60, header_y);
        mouse(window, FL_RELEASE, header_x + 60, header_y);
        require(tab->result->col_width(0) > old_width + 40,
                "Column header border can be resized with the mouse");
        tab->result->widths({280, 210, 160, 100});
        const int right_grip = header_x + 14;
        mouse(window, FL_PUSH, right_grip, header_y);
        mouse(window, FL_DRAG, right_grip + 35, header_y);
        mouse(window, FL_RELEASE, right_grip + 35, header_y);
        require(tab->result->col_width(0) == 315, "Wide grip works on both sides of a column border");
        tab->result->widths({280, 210, 160, 100});
        int inspections = 0;
        auto inspect = tab->result->inspect;
        tab->result->inspect = [&](const auto &) { ++inspections; };
        const int cell_x = tab->result->x() + 20,
                  cell_y = tab->result->y() + tab->result->col_header_height() + 14;
        mouse(window, FL_PUSH, cell_x, cell_y, FL_LEFT_MOUSE, 1);
        require(inspections == 0, "Double-click press does not open a cell dialog");
        mouse(window, FL_RELEASE, cell_x, cell_y, FL_LEFT_MOUSE, 1);
        require(inspections == 1, "Double-click opens cell details exactly once");
        tab->result->inspect = inspect;
        const int old_editor = tab->editor->h();
        const int split_x = tab->splitter->x() + tab->splitter->w() / 2, split_y = tab->splitter->y() + 2;
        mouse(window, FL_PUSH, split_x, split_y);
        mouse(window, FL_DRAG, split_x, split_y - 65);
        mouse(window, FL_RELEASE, split_x, split_y - 65);
        require(tab->editor->h() < old_editor - 40 && tab->result->h() > 100,
                "Dragging the splitter gives results more height");
        const auto split = tab->splitRatio();
        window.resize(window.x(), window.y(), 1100, 760);
        require(tab->splitRatio() == split, "Query split ratio survives window resize");
        window.resize(window.x(), window.y(), 1200, 820);
        auto original_callback = browser->callback();
        auto *original_data = browser->user_data();
        int contexts = 0;
        browser->callback([](Fl_Widget *, void *data) { ++*static_cast<int *>(data); }, &contexts);
        auto *profile_item = browser->find_item(profile.name.c_str());
        const int tree_x = profile_item->x() + 80, tree_y = profile_item->y() + profile_item->h() / 2;
        mouse(window, FL_PUSH, tree_x, tree_y, FL_RIGHT_MOUSE);
        mouse(window, FL_RELEASE, tree_x, tree_y, FL_RIGHT_MOUSE);
        require(contexts == 1 && browser->callback_item() == profile_item,
                "Right-click forwards the clicked tree item once, even when already selected");
        browser->callback(original_callback, original_data);
        struct PopupProbe
        {
            bool seen = false;
            int x = 0, y = 0;
        } probe;
        auto observe_popup = +[](void *data)
        {
            auto &probe = *static_cast<PopupProbe *>(data);
            if (auto *popup = Fl::grab())
            {
                probe.seen = true;
                probe.x = popup->x_root();
                probe.y = popup->y_root();
                Fl::e_keysym = FL_Escape;
                Fl::e_state = 0;
                Fl::handle(FL_KEYBOARD, popup);
            }
        };
        Fl::add_timeout(0.05, observe_popup, &probe);
        mouse(window, FL_PUSH, tree_x, tree_y, FL_RIGHT_MOUSE);
        Fl::remove_timeout(observe_popup, &probe);
        mouse(window, FL_RELEASE, tree_x, tree_y, FL_RIGHT_MOUSE);
        require(probe.seen && std::abs(probe.x - (window.x_root() + tree_x)) <= 2 &&
                    std::abs(probe.y - (window.y_root() + tree_y)) <= 2,
                "Real context menu opens at the clicked screen position without doubling window offset");
        auto *menu = dynamic_cast<Fl_Menu_Bar *>(window.child(0));
        require(menu, "Main menu exists");
        std::vector<std::string> top_menus;
        for (auto *item = menu->menu(); item && item->text; item = item->next())
            top_menus.emplace_back(item->text);
        require(top_menus == std::vector<std::string>({"File", "Edit", "Query", "Results", "Connection",
                                                       "Database", "View", "Help"}),
                "Main menu order places editing near files and Help last");
        require(menu->find_item("Query/Saved queries/Manage...") && menu->find_item("View/Language/English"),
                "Saved query management and language options are grouped");
        int icon_buttons = 0;
        std::function<void(Fl_Group &)> check_toolbar = [&](Fl_Group &group)
        {
            for (int n = 0; n < group.children(); ++n)
            {
                if (auto *button = dynamic_cast<Fl_Button *>(group.child(n)))
                    if (button->image())
                    {
                        ++icon_buttons;
                        require(
                            (!button->label() || !*button->label()) && button->tooltip() && button->deimage(),
                            "Toolbar buttons have owned normal/disabled icons and a tooltip without text");
                    }
                if (auto *child = group.child(n)->as_group())
                    check_toolbar(*child);
            }
        };
        check_toolbar(window);
        require(icon_buttons == 5, "All five toolbar actions remain available");
        tab->output->value(tab->plan_panel);
        Fl::check();
        for (auto *option : {tab->analyze, tab->buffers, tab->verbose, tab->costs, tab->timing})
            require(option->y() >= tab->plan_panel->y() + 4 &&
                        option->x() + option->w() <= tab->plan_panel->x() + tab->plan_panel->w(),
                    "Explain options stay inside the content panel below its tab strip");
        require(tab->plan_view->y() > tab->format->y() + tab->format->h(),
                "Plan output does not overlap the options");
        snapshot(window, directory / "fltk-plan.png");
        pgjr::CatalogTest::interactions(window,*tab,directory);
        tab->output->value(tab->result_panel);
        snapshot(window, directory / "fltk-single-result.png");
        tab->result->append(1, section);
        Fl::check();
        Fl_Image_Surface surface(window.w(), window.h());
        Fl_Surface_Device::push_current(&surface);
        surface.draw(&window);
        std::unique_ptr<Fl_RGB_Image> image(surface.image());
        Fl_Surface_Device::pop_current();
        require(image && image->w() == 1200, "Window rendered to image surface");
        require(fl_write_png((directory / "fltk-results.png").u8string().c_str(), image.get()) == 0,
                "Render artifact");
        // One input overlay, independent of the drawer/data. Cancellation is delivered once.
        int before = tab->result->children(), cancelled = 0;
        fltk_cell::TableCellTextEditor editor;
        editor.begin(*tab->result, {300, 500, 160, 28}, std::string("test"),
                     [&](auto value)
                     {
                         if (!value)
                             ++cancelled;
                     });
        require(editor.active() && tab->result->children() == before + 1, "Single editor overlay");
        editor.cancel();
        require(cancelled == 1 && !editor.active() && tab->result->children() == before,
                "Editor cancellation/lifetime");
        Fl::check();
        const auto split_before_theme = tab->splitRatio();
        auto *sql_before_theme = tab->sql.text();
        const std::string preserved_sql = sql_before_theme;
        std::free(sql_before_theme);
        fltk_dock::Host *dock = nullptr;
        for (int n = 0; n < window.children(); ++n)
            if (auto *host = dynamic_cast<fltk_dock::Host *>(window.child(n)))
                dock = host;
        require(dock, "Dock host exists for theme propagation");
        fltk_dock::Panel *floating = nullptr;
        std::function<void(Fl_Group &)> find_panel = [&](Fl_Group &group)
        {
            for (int n = 0; n < group.children(); ++n)
            {
                if (auto *panel = dynamic_cast<fltk_dock::Panel *>(group.child(n)))
                    if (panel->id() == "library")
                        floating = panel;
                if (auto *child = group.child(n)->as_group())
                    find_panel(*child);
            }
        };
        find_panel(*dock);
        require(floating, "Library dock panel exists");
        const auto layout = dock->save_layout();
        dock->float_panel(*floating, window.x_root() + 360, window.y_root() + 140);
        window.useTheme("dark");
        require(window.theme().name() == "dark" &&
                    tab->editor->color() == window.theme().style("editor").background,
                "Dark CSS updates the native SQL editor");
        require(browser->item_labelfgcolor() == window.theme().style("tree").color &&
                    floating->labelcolor() == window.theme().style("panel").color &&
                    floating->window()->color() == window.theme().style("window").background,
                "Trees and native floating panels receive the same palette");
        require(tab->splitRatio() == split_before_theme, "Changing theme preserves splitter geometry");
        char *sql_after_theme = tab->sql.text();
        require(std::string(sql_after_theme) == preserved_sql, "Changing theme preserves SQL contents");
        std::free(sql_after_theme);
        dock->restore_layout(layout);
        Fl::check();
        snapshot(window, directory / "theme-dark.png");
        const auto custom = directory / "custom-theme.css";
        pgjr::writeFile(custom, "editor { background: #142337; } cell.header { background: #445566; }");
        window.useTheme("dark", custom);
        require(tab->editor->color() == fl_rgb_color(20, 35, 55),
                "Local CSS overrides the selected base theme");
        const auto invalid_css = directory / "invalid-theme.css";
        pgjr::writeFile(invalid_css, "button { unsupported-property: yes; }");
        bool rejected_css = false;
        try
        {
            window.useTheme("light", invalid_css);
        }
        catch (const std::exception &)
        {
            rejected_css = true;
        }
        require(rejected_css && window.theme().name() == "dark" && window.theme().file() == custom &&
                    tab->editor->color() == fl_rgb_color(20, 35, 55),
                "Invalid CSS leaves the active theme, palette and preference intact");
        pgjr::writeFile(custom, "editor { background: #162839; }");
        window.reloadThemeCss();
        require(tab->editor->color() == fl_rgb_color(22, 40, 57), "Reload CSS applies edited local styles");
        window.useTheme("classic");
        require(window.theme().style("button").border_radius == 0, "Classic theme has square button borders");
        Fl::check();
        snapshot(window, directory / "theme-classic.png");
        window.useTheme("light");
        Fl::check();
        snapshot(window, directory / "theme-light.png");
        window.useTheme("dark", custom);
        {
            FLTK_Css restored_css;
            pgjr::Window restored(restored_css, settings, true);
            auto *restored_tab = findTab(restored);
            require(restored.theme().name() == "dark" && restored.theme().file() == custom && restored_tab &&
                        restored_tab->editor->color() == fl_rgb_color(22, 40, 57),
                    "Theme base and CSS path are restored from the isolated workspace");
        }
        tab->output->value(tab->plan_panel);
        // Rendering uses an intentionally fixed canvas; persistence uses a visible rectangle.
        pgjr::restoreRectangle(window, pgjr::windowRectangle(window));
        const auto saved_configuration = pgjr::monitorConfiguration();
        window.exit();
        const auto saved_workspace = pgjr::Json::parse(pgjr::readFile(settings));
        const auto &saved_layouts = saved_workspace.at("layouts");
        require(saved_layouts.contains("other-monitor-configuration"),
                "Saving one monitor configuration preserves other configurations");
        const auto &saved_layout = saved_layouts.at(saved_configuration);
        require(saved_layout.at("dialogs").at("cell-details") ==
                    state.at("layouts").at(monitors).at("dialogs").at("cell-details"),
                "Dialog rectangles survive a workspace load and save");
        {
            FLTK_Css restored_css;
            const auto configuration = pgjr::monitorConfiguration();
            pgjr::Window restored(restored_css, settings, true);
            if (configuration == saved_configuration)
                require(restored.w() == saved_layout.at("window").at("w") &&
                            restored.h() == saved_layout.at("window").at("h"),
                        "Main dimensions survive restart for the same monitor configuration");
            require(findTab(restored)->planSelected(), "The selected result page survives restart");
        }
        {
            auto maximized_state = saved_workspace;
            const auto configuration = pgjr::monitorConfiguration();
            maximized_state["layouts"][configuration] = saved_layout;
            maximized_state["layouts"][configuration]["window"]["maximized"] = true;
            const auto isolated = directory / "maximized-workspace.json";
            pgjr::writeFile(isolated, maximized_state.dump());
            FLTK_Css maximized_css;
            pgjr::Window maximized(maximized_css, isolated);
            // Saving before show must retain the request and its normal restore rectangle.
            maximized.useTheme("light");
            const auto persisted = pgjr::Json::parse(pgjr::readFile(isolated));
            const auto &geometry = persisted.at("layouts").at(configuration).at("window");
            require(geometry.at("maximized") == true && geometry.at("w") == saved_layout.at("window").at("w"),
                    "A pending maximize preserves the normal window size");
        }
        require(saved_workspace.at("tabs").at(0).at("widths").at(0) == 280, "Workspace width persistence");
        require(saved_workspace.at("tabs").at(0).at("split").get<double>() == tab->splitRatio(),
                "Query splitter position is persisted");
        std::cout << "FLTK UI contracts passed; rendered " << (directory / "fltk-results.png").u8string()
                  << '\n';
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
