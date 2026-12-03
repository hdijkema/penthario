#include "window.h"
#include "assets.h"
#include "libraries.h"
#include <FL/Fl_Help_View.H>
#include <FL/Fl_SVG_Image.H>
#include <libpq-fe.h>
#include <algorithm>
#include <cmath>
#include <sstream>

namespace pgjr
{
namespace
{
// Flatten SVG alpha in CPU memory, avoiding display-driver AlphaBlend for About.
// Use the highest connected screen scale so moving the modal retains sharp edges.
std::unique_ptr<Fl_RGB_Image> aboutLogo(Fl_Color background)
{
    float scale = 1;
    for (int screen = 0; screen < Fl::screen_count(); ++screen)
        scale = std::max(scale, Fl::screen_scale(screen));
    const int size = static_cast<int>(std::ceil(112 * scale));
    Fl_SVG_Image svg(nullptr, appSvg);
    svg.resize(size, size);
    if (!svg.array || svg.fail() || svg.d() != 4)
        return {};
    uchar red, green, blue;
    Fl::get_color(background, red, green, blue);
    const uchar surface[] = {red, green, blue};
    auto pixels = std::make_unique<uchar[]>(size * size * 3);
    for (int pixel = 0; pixel < size * size; ++pixel)
    {
        const auto *source = svg.array + pixel * 4;
        for (int channel = 0; channel < 3; ++channel)
            pixels[pixel * 3 + channel] = static_cast<uchar>(
                (source[channel] * source[3] + surface[channel] * (255 - source[3]) + 127) / 255);
    }
    auto image = std::make_unique<Fl_RGB_Image>(pixels.get(), size, size, 3);
    image->alloc_array = 1;
    pixels.release();
    image->scale(112, 112);
    return image;
}
// Text goes into native Help HTML; library labels and translated captions are data.
std::string html(const std::string &text)
{
    std::string out;
    for (char c : text)
    {
        if (c == '&') out += "&amp;";
        else if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '"') out += "&quot;";
        else out += c;
    }
    return out;
}
// libpq reports the actually loaded client, independently of server/tool versions.
std::string pqVersion()
{
    const int version = PQlibVersion();
    if (version >= 100000)
        return std::to_string(version / 10000) + "." + std::to_string(version % 10000);
    return std::to_string(version / 10000) + "." + std::to_string(version / 100 % 100) + "." + std::to_string(version % 100);
}
// Keep license notices independent of whether the user follows any web link.
std::string libraryHtml()
{
    std::ostringstream out;
    out << R"(<html><body><table cellpadding="5" cellspacing="0" width="100%"><tr>)";
    for (const char *caption : {"Library", "Version", "License", "Links"})
        out << "<td><b>" << html(tr(caption)) << "</b></td>";
    out << "</tr>";
    auto row = [&](const LibraryInfo &item)
    {
        out << "<tr><td>" << html(item.name) << "</td><td>" << html(item.version)
            << "</td><td>" << html(item.license) << "</td><td><a href=\"" << item.homepage
            << "\">" << html(tr("Homepage")) << "</a> | <a href=\"" << item.license_url
            << "\">" << html(tr("License")) << "</a></td></tr>";
    };
    const auto fltk_version = std::to_string(FL_MAJOR_VERSION) + "." + std::to_string(FL_MINOR_VERSION) + "." + std::to_string(FL_PATCH_VERSION);
    row({"FLTK", fltk_version.c_str(), "LGPL-2.0 + FLTK exception", "https://www.fltk.org/", "https://www.fltk.org/COPYING.php"});
    for (const auto &item : builtLibraries) row(item);
    const auto json_version = std::to_string(NLOHMANN_JSON_VERSION_MAJOR) + "." + std::to_string(NLOHMANN_JSON_VERSION_MINOR) + "." + std::to_string(NLOHMANN_JSON_VERSION_PATCH);
    row({"nlohmann/json", json_version.c_str(), "MIT", "https://json.nlohmann.me/", "https://json.nlohmann.me/home/license/"});
    const auto pq_version = pqVersion();
    row({"PostgreSQL libpq", pq_version.c_str(), "PostgreSQL", "https://www.postgresql.org/", "https://www.postgresql.org/about/licence/"});
    row({"Lucide (icons)", tr("SVG assets"), "ISC / MIT (Feather)", "https://lucide.dev/", "https://lucide.dev/license"});
    out << "</table><p>" << html(tr("Versions describe this build and the loaded libpq client, not the connected server."))
        << "</p><p>" << html(tr("Bundled license notices also cover image codecs and third-party dependencies of the PostgreSQL client tools."))
        << "</p></body></html>";
    return out.str();
}
}
// Native tabs split application identity from scrollable dependency/license details.
// Stack widgets detach before their groups; the scoped image outlives the modal.
void Window::about()
{
    std::unique_ptr<Fl_RGB_Image> icon;
    Fl_Double_Window dialog(760, 500, "About Penthario");
    Fl_Tabs tabs(12, 12, 736, 430);
    Fl_Group general(12, 40, 736, 402, "About");
    Fl_Box image(32, 75, 112, 112);
    Fl_Box text(170, 64, 545, 150);
    text.align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    text.copy_label((std::string("Penthario ") + PGADM_APP_VERSION +
                    std::string("\n") + tr("The Master of Transactions") + "\n\n" + tr("Native PostgreSQL administration")).c_str());
    Fl_Help_View homepage(170, 225, 545, 56);
    homepage.box(FL_FLAT_BOX);
    general.end();
    Fl_Group libraries(12, 40, 736, 402, "Libraries");
    Fl_Help_View details(24, 52, 712, 378);
    libraries.end();
    tabs.end();
    Fl_Button close(630, 456, 118, 30, "Close");
    close.callback([](Fl_Widget *, void *p) { static_cast<Fl_Window *>(p)->hide(); }, &dialog);
    dialog.end();
    dialog.set_modal();
    localize(dialog);
    theme_.apply(dialog);
    icon = aboutLogo(general.color());
    image.image(icon.get());
    if (!icon)
        image.label("Penthario");
    for (auto *view : {&homepage, &details})
    {
        view->color(dialog.color());
        view->textfont(text.labelfont());
        view->textsize(text.labelsize());
        view->textcolor(text.labelcolor());
    }
    homepage.value(R"(<a href="https://hdijkema.github.io/penthario/">https://hdijkema.github.io/penthario/</a>)");
    const auto content = libraryHtml();
    details.value(content.c_str());
    tabs.value(&general);
    DialogPlacement placement(dialog, dialogs_, "about-libraries", *this);
    dialog.show();
    while (dialog.shown()) Fl::wait();
    image.image(nullptr);
}
} // namespace pgjr
