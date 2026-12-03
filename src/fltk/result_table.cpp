#include "result_table.h"
#include "i18n.h"
#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Menu_Button.H>
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <charconv>
#include <numeric>
#include <FL/fl_draw.H>
#ifdef _WIN32
#include <windows.h>
#endif

namespace pgjr
{
namespace
{
std::string folded(std::string value)
{
    for (auto &ch : value) ch=static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return value;
}
// Compare PostgreSQL decimal text without converting exact numerics to double.
// Scientific notation is normalized to significant digits and decimal order.
int compareNumber(const std::string &a,const std::string &b)
{
    auto rank=[](const std::string &value) {
        const auto text=folded(value);
        if(text=="-infinity" || text=="-inf") return 0;
        if(text=="infinity" || text=="inf") return 2;
        if(text=="nan") return 3;
        return 1;
    };
    const int left_rank=rank(a),right_rank=rank(b);
    if(left_rank!=right_rank) return left_rank<right_rank ? -1 : 1;
    if(left_rank!=1) return 0;
    struct Decimal { bool negative=false,valid=true; long long order=0; std::string digits; };
    auto parse=[](const std::string &value) {
        Decimal out; std::size_t i=0;
        if(i<value.size() && (value[i]=='-' || value[i]=='+')) out.negative=value[i++]=='-';
        long long before=0; bool dot=false;
        for(;i<value.size() && value[i]!='e' && value[i]!='E';++i)
        {
            if(value[i]=='.' && !dot) { dot=true; continue; }
            if(value[i]<'0' || value[i]>'9') { out.valid=false; return out; }
            out.digits+=value[i]; if(!dot) ++before;
        }
        long long exponent=0;
        if(i<value.size())
        {
            ++i; if(i<value.size() && value[i]=='+') ++i;
            auto result=std::from_chars(value.data()+i,value.data()+value.size(),exponent);
            if(result.ec!=std::errc{} || result.ptr!=value.data()+value.size() || exponent>1000000 || exponent< -1000000)
                out.valid=false;
        }
        auto first=out.digits.find_first_not_of('0');
        if(out.digits.empty()) out.valid=false;
        if(first==std::string::npos) { out.digits="0"; out.negative=false; }
        else { out.order=before+exponent-static_cast<long long>(first); out.digits.erase(0,first); }
        while(out.digits.size()>1 && out.digits.back()=='0') out.digits.pop_back();
        return out;
    };
    const auto left=parse(a),right=parse(b);
    if(left.valid!=right.valid) return left.valid ? -1 : 1;
    if(!left.valid) return a.compare(b);
    if(left.negative!=right.negative) return left.negative ? -1 : 1;
    int result=0;
    if(left.digits=="0" || right.digits=="0")
        result=left.digits==right.digits ? 0 : left.digits=="0" ? -1 : 1;
    else if(left.order!=right.order) result=left.order<right.order ? -1 : 1;
    else result=left.digits.compare(right.digits);
    return left.negative ? -result : result;
}
}
ResultTable::ResultTable(int x, int y, int w, int h, FLTK_Css &css) : Fl_Table(x, y, w, h), css_(css)
{
    color(FL_BACKGROUND2_COLOR);
    cols(1);
    rows(0);
    col_width_all(200);
    col_resize(1);
    row_height_all(27);
    row_header(0);
    col_header(1);
    col_header_height(28);
    tooltip("Drag column-header borders to resize. Double-click a cell for details.");
    col_resize_min(40);
    when(FL_WHEN_RELEASE);
    end();
    number_.format.decimals = -1;
    callback(
        [](Fl_Widget *widget, void *)
        {
            auto &table = *static_cast<ResultTable *>(widget);
            if (Fl::event() != FL_RELEASE || Fl::event_button() != FL_LEFT_MOUSE ||
                table.callback_context() != CONTEXT_CELL || !Fl::event_clicks())
                return;
            auto row = table.callback_row(), col = table.callback_col();
            if (row < 0 || col < 0 || static_cast<std::size_t>(row) >= table.rows_.size())
                return;
            const auto &ref = table.rows_[row];
            if (ref.kind != Row::Data)
                return;
            const auto &values = table.sections_[ref.section].rows[ref.row];
            if (static_cast<std::size_t>(col) < values.size() && table.inspect)
            {
                Fl::event_clicks(0);
                table.inspect(values[col]);
            }
        });
}
// FLTK's built-in header grip is only three pixels wide. Keep the visual border
// thin, but accept an eight-pixel margin on either side for both hover and drag.
int ResultTable::resizeColumnAt(int px, int py)
{
    if (!col_resize() || !col_header())
        return -1;
    int hx, hy, hw, hh;
    get_bounds(CONTEXT_COL_HEADER, hx, hy, hw, hh);
    if (px < hx || px >= hx + hw || py < hy || py >= hy + hh)
        return -1;
    int nearest = -1, distance = 9;
    for (int col = std::max(0, leftcol - 1); col <= rightcol && col < cols(); ++col)
    {
        int x, y, w, h;
        if (find_cell(CONTEXT_COL_HEADER, 0, col, x, y, w, h) < 0)
            continue;
        const int border = x + w;
        const int delta = std::abs(px - border);
        if (border >= hx && border < hx + hw && delta < distance)
        {
            nearest = col;
            distance = delta;
        }
    }
    return nearest;
}
int ResultTable::handle(int event)
{
    if(event==FL_MOUSEWHEEL && Fl::event_dy() && !Fl::event_dx() && vscrollbar->visible())
    {
        // Native Fl_Scrollbar defaults to 16 pixels per wheel unit, less than one
        // result row. Use rows and the Windows wheel preference, keeping scrollbar
        // arrows, horizontal input and the user's selection independent.
        unsigned lines=3;
        bool page=false;
#ifdef _WIN32
        UINT setting=3;
        if(SystemParametersInfoW(SPI_GETWHEELSCROLLLINES,0,&setting,0))
        {
            page=setting==WHEEL_PAGESCROLL;
            if(!page) lines=setting;
        }
#endif
        const int height=rows() ? std::max(1,row_height(std::clamp(row_position(),0,rows()-1))) : 27;
        const double step=page ? std::max(height,tih-height) : static_cast<double>(lines)*height;
        const int next=static_cast<int>(vscrollbar->clamp(vscrollbar->value()+step*Fl::event_dy()));
        if(vscrollbar->value(next)) vscrollbar->do_callback();
        return 1;
    }
    if (event==FL_PUSH && Fl::event_button()==FL_RIGHT_MOUSE)
    {
        take_focus();
        const int clicked_x=Fl::event_x();
        Fl_Menu_Button menu(Fl::event_x(),Fl::event_y(),0,0);
        const auto text=selectionText();
        menu.add(tr("Select all"),FL_CTRL+'a',nullptr,nullptr,rows() ? 0 : FL_MENU_INACTIVE);
        menu.add(tr("Copy selection"),FL_CTRL+'c',nullptr,nullptr,text.empty() ? FL_MENU_INACTIVE : 0);
        menu.add(tr("Copy all"),0,nullptr,nullptr,FL_MENU_DIVIDER|(sections_.empty() ? FL_MENU_INACTIVE : 0));
        const int disabled=sections_.empty() || !export_results ? FL_MENU_INACTIVE : 0;
        menu.add(tr("Export all loaded rows as CSV..."),0,nullptr,nullptr,disabled);
        menu.add(tr("Export all loaded rows as XLSX..."),0,nullptr,nullptr,disabled);
        menu.add(tr("Sort ascending (loaded rows)"));
        menu.add(tr("Sort descending (loaded rows)"));
        menu.add(tr("Clear loaded-row sorting"));
        FLTK_Css::apply_menu_defaults(menu);
        const auto *chosen=menu.popup();
        if (!chosen) return 1;
        const auto action=chosen-menu.menu();
        if (action==0) selectAll();
        if (action==1 || action==2)
        {
            const auto value=action==1 ? text : copyText();
            if (!value.empty()) Fl::copy(value.c_str(),static_cast<int>(value.size()),1);
        }
        if ((action==3 || action==4) && export_results) export_results(action==4);
        if(action==5 || action==6)
        {
            for(int col=0;col<cols();++col)
            {
                int x,y,w,h;
                if(find_cell(CONTEXT_COL_HEADER,0,col,x,y,w,h)>=0 && clicked_x>=x && clicked_x<x+w)
                { sort(col,action==6); break; }
            }
        }
        if(action==7) { sort_column_=-1; rebuild(); }
        return 1;
    }
    if (event==FL_KEYDOWN && (Fl::event_state()&FL_CTRL))
    {
        if (Fl::event_key()=='a') { selectAll(); return 1; }
        if (Fl::event_key()=='c')
        {
            const auto value=selectionText();
            if (!value.empty()) Fl::copy(value.c_str(),static_cast<int>(value.size()),1);
            return 1;
        }
    }
    if (resizing_column_ >= 0)
    {
        if (event == FL_DRAG)
        {
            col_width(resizing_column_, std::clamp(resize_start_width_ + Fl::event_x() - resize_start_x_,
                                                   col_resize_min(), 4096));
            change_cursor(FL_CURSOR_WE);
            if (window())
                window()->cursor(FL_CURSOR_WE);
            redraw();
            return 1;
        }
        if (event == FL_RELEASE)
        {
            resizing_column_ = -1;
            change_cursor(resizeColumnAt(Fl::event_x(), Fl::event_y()) >= 0 ? FL_CURSOR_WE
                                                                            : FL_CURSOR_DEFAULT);
            return 1;
        }
    }
    if (event == FL_MOVE || event == FL_PUSH)
    {
        const int col = resizeColumnAt(Fl::event_x(), Fl::event_y());
        if (col >= 0 && (event == FL_MOVE || Fl::event_button() == FL_LEFT_MOUSE))
        {
            change_cursor(FL_CURSOR_WE);
            if (window())
                window()->cursor(FL_CURSOR_WE);
            if (event == FL_PUSH)
            {
                resizing_column_ = col;
                resize_start_x_ = Fl::event_x();
                resize_start_width_ = col_width(col);
            }
            return 1;
        }
    }
    return Fl_Table::handle(event);
}
// Select the current bounded preview. Status/title rows are ignored when copied.
void ResultTable::selectAll()
{
    if (rows() && cols()) set_selection(0,0,rows()-1,cols()-1);
    redraw();
}
// Copy only selected data cells as TSV, preserving exact retained text and NULL.
// Per-section column headers accompany data; no status strings enter the rectangle.
std::string ResultTable::selectionText()
{
    std::string out;
    std::size_t section=static_cast<std::size_t>(-1);
    for (std::size_t row=0;row<rows_.size();++row)
    {
        const auto &ref=rows_[row];
        if (ref.kind!=Row::Data) continue;
        std::string line,header; bool any=false;
        const auto &data=sections_[ref.section];
        for (std::size_t col=0;col<data.rows[ref.row].size();++col)
        {
            if (!is_selected(static_cast<int>(row),static_cast<int>(col))) continue;
            if (any) { line+='\t'; header+='\t'; }
            auto field=cellText(data.rows[ref.row][col]);
            line+=field.find_first_of("\t\r\n\"")==std::string::npos ? field : csvField(field);
            if (col<data.columns.size()) header+=data.columns[col];
            any=true;
        }
        if (!any) continue;
        if (section!=ref.section) { out+=header+'\n'; section=ref.section; }
        out+=line+'\n';
    }
    return out;
}
void ResultTable::clear(bool all)
{
    sections_.clear();
    rows_.clear();
    all_ = all;
    last_ = 0;
    filter_.clear(); sort_column_=-1; search_row_=-1; search_col_=-1;
    rows(0);
    redraw();
}
void ResultTable::append(std::size_t index, Section batch)
{
    if (!all_ && index != last_)
        sections_.clear();
    last_ = index;
    auto position = all_ ? index : 0;
    if (sections_.size() <= position)
        sections_.resize(position + 1);
    auto &section = sections_[position];
    section.title = batch.title;
    section.columns = std::move(batch.columns);
    section.status = std::move(batch.status);
    section.count = batch.count;
    section.elapsed_ms = batch.elapsed_ms;
    section.clipped = section.clipped || batch.clipped;
    section.error = batch.error;
    section.rows.insert(section.rows.end(), std::make_move_iterator(batch.rows.begin()),
                        std::make_move_iterator(batch.rows.end()));
    rebuild();
}
void ResultTable::rebuild()
{
    rows_.clear();
    int columns = 1;
    for (std::size_t i = 0; i < sections_.size(); ++i)
    {
        const auto &section = sections_[i];
        columns = std::max(columns, static_cast<int>(section.columns.size()));
        if (sections_.size() > 1)
            rows_.push_back({i, 0, Row::Title});
        if (sections_.size() > 1 && !section.columns.empty())
            rows_.push_back({i, 0, Row::Columns});
        std::vector<std::size_t> order;
        for (std::size_t row = 0; row < section.rows.size(); ++row)
        {
            bool matches=filter_.empty();
            for(const auto &cell : section.rows[row])
                if(!matches && folded(cellText(cell)).find(filter_)!=std::string::npos) matches=true;
            if(matches) order.push_back(row);
        }
        if(sort_column_>=0)
            std::stable_sort(order.begin(),order.end(),[&](std::size_t a,std::size_t b) {
                const auto &left=section.rows[a],&right=section.rows[b];
                const auto column=static_cast<std::size_t>(sort_column_);
                if(column>=left.size() || column>=right.size()) return false;
                const auto &l=left[column],&r=right[column];
                int comparison=0;
                if(l.null!=r.null) comparison=l.null ? -1 : 1;
                else if(!l.null)
                {
                    const bool numeric=l.type==20 || l.type==21 || l.type==23 || l.type==26 || l.type==700 || l.type==701 || l.type==1700;
                    comparison=numeric ? compareNumber(l.text,r.text) : cellText(l).compare(cellText(r));
                }
                return descending_ ? comparison>0 : comparison<0;
            });
        for(auto row : order) rows_.push_back({i,row,Row::Data});
        rows_.push_back({i, 0, Row::Status});
    }
    saved_widths_ = widths();
    int previous = cols();
    cols(columns);
    for (int col = previous; col < columns; ++col)
        col_width(col, col < static_cast<int>(saved_widths_.size()) ? saved_widths_[col] : 200);
    rows(static_cast<int>(rows_.size()));
    set_selection(-1,-1,-1,-1);
    search_row_=-1; search_col_=-1;
    row_height_all(27);
    redraw();
}
// Keep original retained batches untouched: sorting/filtering only rebuilds row references.
void ResultTable::filter(std::string value)
{
    filter_=folded(std::move(value));
    rebuild();
}
void ResultTable::sort(int column,bool descending)
{
    if(column<0 || column>=cols()) return;
    sort_column_=column; descending_=descending;
    rebuild();
}
std::vector<Section> ResultTable::visibleSections() const
{
    auto out=sections_;
    for(auto &section : out) section.rows.clear();
    for(const auto &row : rows_)
        if(row.kind==Row::Data) out[row.section].rows.push_back(sections_[row.section].rows[row.row]);
    return out;
}
// Search walks only visible data cells and wraps once, retaining exact selection
// coordinates across repeated Enter presses. Batch/filter changes restart the walk.
bool ResultTable::findNext(const std::string &value)
{
    const auto needle=folded(value);
    if(needle.empty() || rows_.empty()) return false;
    if(search_!=needle) { search_row_=-1; search_col_=-1; search_=needle; }
    const auto total=rows_.size()*static_cast<std::size_t>(cols());
    const auto start=search_row_<0 ? total-1 : static_cast<std::size_t>(search_row_)*cols()+search_col_;
    for(std::size_t n=1;n<=total;++n)
    {
        const auto position=(start+n)%total;
        const int row=static_cast<int>(position/cols()),col=static_cast<int>(position%cols());
        const auto &ref=rows_[row];
        if(ref.kind!=Row::Data) continue;
        const auto &cells=sections_[ref.section].rows[ref.row];
        if(static_cast<std::size_t>(col)<cells.size() && folded(cellText(cells[col])).find(needle)!=std::string::npos)
        {
            search_row_=row; search_col_=col;
            set_selection(row,col,row,col); row_position(row); col_position(col); redraw(); return true;
        }
    }
    return false;
}
void ResultTable::draw()
{
    Fl_Table::draw();
    if(sections_.empty())
    {
        fl_color(labelcolor()); fl_font(FL_HELVETICA,13);
        fl_draw(tr("No results yet. Connect and run SQL."),x()+12,y()+42,w()-24,36,FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
    }
}
std::string ResultTable::columnLabel(int col) const
{
    if (col < 0)
        return {};
    if (sections_.size() == 1)
        return static_cast<std::size_t>(col) < sections_.front().columns.size()
                   ? sections_.front().columns[col]
                   : "";
    return sections_.empty() ? "" : std::to_string(col + 1);
}
void ResultTable::draw_cell(TableContext context, int row, int col, int x, int y, int w, int h)
{
    if (context == CONTEXT_COL_HEADER)
    {
        FLTK_Css_Node node;
        node.type = "cell";
        node.classes = {"header"};
        auto style = fltk_cell::cellStyle(css_, node);
        fltk_cell::CellValue value = columnLabel(col);
        text_.draw({{x, y, w, h}, value, style, {}});
        return;
    }
    if (context != CONTEXT_CELL || row < 0 || static_cast<std::size_t>(row) >= rows_.size())
        return;
    const auto &ref = rows_[row];
    const auto &section = sections_[ref.section];
    FLTK_Css_Node node;
    node.type = "cell";
    fltk_cell::CellValue value = std::string();
    const fltk_cell::TableCellDrawer *drawer = &text_;
    if (ref.kind == Row::Title || ref.kind == Row::Status)
    {
        if (col != leftcol)
            return;
        x = this->x() + 2;
        w = this->w() - 20;
        node.classes = {ref.kind == Row::Title ? "section" : "status"};
        value = ref.kind == Row::Title
                    ? std::to_string(ref.section + 1) + ". " + section.title
                    : section.status + " | " + std::to_string(section.count) + tr(" rows | ") +
                          std::to_string(section.elapsed_ms) + tr(" ms (client, including fetch)") +
               (section.clipped ? tr(" [PREVIEW CLIPPED]") : "") +
               (!filter_.empty() || sort_column_>=0 ? std::string(" | ")+tr("Loaded rows only: filtered/sorted") : "");
    }
    else if (ref.kind == Row::Columns)
    {
        node.classes = {"header"};
        if (static_cast<std::size_t>(col) < section.columns.size())
            value = section.columns[col];
    }
    else if (static_cast<std::size_t>(col) < section.rows[ref.row].size())
    {
        const auto &cell = section.rows[ref.row][col];
        if (cell.null)
        {
            value = std::monostate{};
            node.classes = {"null"};
        }
        else if (cell.type == 17 && !cell.clipped)
        {
            value = fltk_cell::BytesView{cell.binary.data(), cell.binary.size()};
            drawer = &hex_;
        }
        else if (cell.type == 16)
        {
            value = cell.text == "t";
            drawer = &check_;
        }
        else if (cell.type == 20 || cell.type == 21 || cell.type == 23 || cell.type == 26 ||
                 cell.type == 700 || cell.type == 701 || cell.type == 1700)
        {
            value = fltk_cell::Decimal{cell.text};
            drawer = &number_;
        }
        else
        {
            auto end = std::min<std::size_t>(cell.text.size(), 1024);
            while (end && end < cell.text.size() &&
                   (static_cast<unsigned char>(cell.text[end]) & 0xc0) == 0x80)
                --end;
            value = cell.text.substr(0, end) + (end < cell.text.size() || cell.clipped ? " ..." : "");
        }
    }
    auto style = fltk_cell::cellStyle(css_, node);
    if (ref.kind == Row::Title || ref.kind == Row::Columns)
        style.font = FL_HELVETICA_BOLD;
    number_.format.decimal_separator = language() == "en" ? '.' : ',';
    number_.format.group_separator = language() == "en" ? ',' : '.';
    drawer->draw({{x, y, w, h}, value, style, {is_selected(row, col) != 0, false, true}});
}
std::vector<int> ResultTable::widths()
{
    auto out = saved_widths_;
    out.resize(std::max(out.size(), static_cast<std::size_t>(cols())));
    for (int col = 0; col < cols(); ++col)
        out[col] = col_width(col);
    return out;
}
void ResultTable::widths(const std::vector<int> &values)
{
    saved_widths_ = values;
    for (std::size_t i = 0; i < values.size() && i < static_cast<std::size_t>(cols()); ++i)
        col_width(static_cast<int>(i), std::clamp(values[i], 40, 4096));
}
std::string ResultTable::copyText() const
{
    std::string out;
    auto field = [](std::string value)
    {
        if (value.find_first_of("\t\r\n\"") != std::string::npos)
            return csvField(value);
        return value;
    };
    for (const auto &section : visibleSections())
    {
        out += section.title + '\n';
        for (std::size_t col = 0; col < section.columns.size(); ++col)
        {
            if (col)
                out += '\t';
            out += field(section.columns[col]);
        }
        out += '\n';
        for (const auto &row : section.rows)
        {
            for (std::size_t col = 0; col < row.size(); ++col)
            {
                if (col)
                    out += '\t';
                out += field(cellText(row[col]));
            }
            out += '\n';
        }
        out += section.status + " | " + std::to_string(section.count) + tr(" rows | ") +
               std::to_string(section.elapsed_ms) + tr(" ms (client, including fetch)") +
               (section.clipped ? tr(" [PREVIEW CLIPPED]") : "") + "\n\n";
    }
    return out;
}
} // namespace pgjr
