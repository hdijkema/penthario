#pragma once
#include <string>
class Fl_Widget;
namespace pgjr
{
struct Event;
void language(std::string);
const std::string &language();
const char *tr(const char *);
// Render worker completion fields in the current UI language. Raw server/OS text
// is retained; no worker reads the process-wide GUI locale or catalog.
std::string eventText(const Event &);
void localize(Fl_Widget &);
int chooseAction(const char *message, const char *cancel, const char *action, const char *alternative);
const char *safeInput(const char *message, const char *value = "");
const char *safePassword(const char *message, const char *value = "");
} // namespace pgjr
