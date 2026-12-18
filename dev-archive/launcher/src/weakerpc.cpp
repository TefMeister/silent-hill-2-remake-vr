// weakerpc.cpp -- see weakerpc.h
#include "weakerpc.h"

#include <system_error>

#include "install.h"
#include "settings.h"

namespace {
fs::path remembered_file(const Places& pl) { return pl.our_dir / cfg::WEAKER_PC_FILE; }
fs::path switch_file(const Places& pl) { return pl.profile_dir / cfg::LESSDRAW_FILE; }

// writes the switch file only when it does not already say so, then reads it back: the line proves its own effect
bool put_switch(const Places& pl, bool on) {
    const fs::path sw = switch_file(pl);
    const std::wstring before = read_text_file(sw);
    if (weakerpc_text::switch_agrees(before, on)) return true;
    if (!write_setting_file(pl, sw, weakerpc_text::switch_text(on))) {
        logf(L"! the weaker-PC switch could not be written: %s", sw.c_str());
        return false;
    }
    const std::wstring after = weakerpc_text::trimmed_lower(read_text_file(sw));
    logf(L"Weaker-PC setting: the plugin's switch file said \"%s\", now \"%s\" (%s)",
         weakerpc_text::trimmed_lower(before).empty() ? L"nothing" : weakerpc_text::trimmed_lower(before).c_str(), after.c_str(),
         weakerpc_text::switch_agrees(after, on) ? L"as wanted" : L"NOT as wanted");
    return weakerpc_text::switch_agrees(after, on);
}
}  // namespace

bool set_weaker_pc(const Places& pl, bool on) {
    std::error_code ec;
    fs::create_directories(pl.our_dir, ec);
    if (!write_text_file(remembered_file(pl), weakerpc_text::remembered_text(on))) {
        logf(L"! the weaker-PC choice could not be remembered: %s", remembered_file(pl).c_str());
        return false;
    }
    logf(on ? L"Weaker-PC setting: ON (moving things cast no shadows from fixed lamps; a little faster)"
            : L"Weaker-PC setting: OFF (the full picture)");
    return put_switch(pl, on);
}

void apply_weaker_pc(const Places& pl) {
    const auto choice = weakerpc_text::parse_choice(read_text_file(remembered_file(pl)));
    if (!choice.has_value()) return;   // never chosen: the switch file is nobody's business here
    put_switch(pl, *choice);
}

void say_weaker_pc(const Places& pl) {
    const auto choice = weakerpc_text::parse_choice(read_text_file(remembered_file(pl)));
    const std::wstring sw = weakerpc_text::trimmed_lower(read_text_file(switch_file(pl)));
    logf(L"Weaker PC:     %s%s%s%s", !choice.has_value() ? L"never chosen (the full picture)" : (*choice ? L"ON" : L"OFF"),
         sw.empty() ? L"" : L"  (the plugin's switch file says ", sw.c_str(), sw.empty() ? L"" : L")");
}
