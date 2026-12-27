// choices.cpp -- see choices.h
#include "choices.h"

#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>

#include <system_error>
#include <utility>
#include <vector>

#include "install.h"
#include "settings.h"

using choices_text::Choices;

namespace {
fs::path remembered_file(const Places& pl) { return pl.our_dir / cfg::CHOICES_FILE; }
fs::path profile_switch(const Places& pl) { return pl.profile_dir / cfg::PROFILE_SWITCH_FILE; }
fs::path warp_switch(const Places& pl) { return pl.profile_dir / cfg::WARP_SWITCH_FILE; }

// the preset files: beside the launcher in a package, or in the source tree when the launcher runs from its build folder
fs::path preset_file(const Places& pl, int strength) {
    const std::wstring name = std::wstring(L"sh2vr-preset-") + choices_text::STRENGTHS[strength] + L".txt";
    std::error_code ec;
    for (const fs::path& dir : {pl.launcher_dir / cfg::PKG_PRESETS, pl.launcher_dir / L".." / L".." / L"presets"})
        if (fs::exists(dir / name, ec)) return dir / name;
    return {};
}

bool tray_running() {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe{sizeof(pe)};
    bool found = false;
    for (BOOL ok = Process32FirstW(snap, &pe); ok && !found; ok = Process32NextW(snap, &pe)) found = _wcsicmp(pe.szExeFile, cfg::OFXR_TRAY_EXE) == 0;
    CloseHandle(snap);
    return found;
}

bool put_cheeky(const Places& pl, bool on);   // below

// the mod's two switch files made to agree with the choices; each line says what it found and what it left
bool put_switches(const Places& pl, const Choices& c) {
    bool ok = true;
    const std::wstring want = choices_text::profile_switch_text(c.vanilla);
    if (read_text_file(profile_switch(pl)) != want) {
        ok = write_setting_file(pl, profile_switch(pl), want) && ok;
        logf(L"Way to play: %s (the mod's switch file %s)", c.vanilla ? L"VANILLA (no new guns, none of our additions)" : L"THE TWISTED NIGHTMARE (our own changes included)",
             read_text_file(profile_switch(pl)) == want ? L"says so now" : L"could NOT be written");
    }
    std::error_code ec;
    const bool warp_there = fs::exists(warp_switch(pl), ec);
    if (c.afw && !warp_there) {
        ok = write_setting_file(pl, warp_switch(pl), L"on\n# The alternate-eye frame warp (AFW) is switched on a few seconds into the run. Written by the launcher.\n") && ok;
        logf(L"AFW (frame warp): ON from the next start");
    } else if (!c.afw && warp_there && placed_by_us(pl, warp_switch(pl))) {   // a switch file put there by hand is not ours to take
        ok = take_out_under(pl, {warp_switch(pl)}) && ok;
        logf(L"AFW (frame warp): OFF from the next start");
    }
    ok = put_cheeky(pl, c.cheeky) && ok;
    return ok;
}

// Cheeky's plugin files in or out of the profile; true when the profile is as wanted
bool put_cheeky(const Places& pl, bool on) {
    std::error_code ec;
    const fs::path marker = pl.profile_dir / cfg::CHEEKY_PLUGIN, enable = pl.profile_dir / cfg::CHEEKY_ENABLE_FILE;
    if (!on) {
        if (!fs::exists(marker, ec) || !placed_by_us(pl, marker)) return true;   // not there, or put there by hand: not ours to take
        std::vector<fs::path> what{enable};
        for (const wchar_t* rel : cfg::CHEEKY_PLACED) what.push_back(pl.profile_dir / rel);
        const bool ok = take_out_under(pl, what);
        logf(ok ? L"Cheeky Foveated DLSS: taken out of the profile" : L"! Cheeky Foveated DLSS could not be taken out whole");
        return ok;
    }
    const fs::path dir = cheeky_folder(pl);
    if (dir.empty()) { logf(L"Cheeky Foveated DLSS is chosen but its folder is not known: get its UEVR zip from %s, unpack it, then: SH2VR.exe --cheeky \"<that folder>\"", cfg::CHEEKY_PAGE); return false; }
    std::vector<std::pair<fs::path, fs::path>> files;
    for (const wchar_t* rel : cfg::CHEEKY_PLACED) {
        const fs::path from = dir / rel;
        if (fs::is_directory(from, ec)) {
            for (const auto& e : fs::recursive_directory_iterator(from, ec))
                if (e.is_regular_file(ec)) files.push_back({e.path(), pl.profile_dir / rel / fs::relative(e.path(), from, ec)});
        } else if (fs::exists(from, ec)) files.push_back({from, pl.profile_dir / rel});
    }
    bool same = !files.empty();
    for (const auto& f : files) same = same && fs::exists(f.second, ec) && fs::file_size(f.second, ec) == fs::file_size(f.first, ec);
    if (!same) {
        if (!place_files(pl, files)) { logf(L"! Cheeky Foveated DLSS's files could not be placed"); return false; }
        logf(L"Cheeky Foveated DLSS: %zu file(s) placed in the profile (its menu: UEVR > LuaLoader > Cheeky Foveated DLSS)", files.size());
    }
    if (read_text_file(enable) != L"disableMod=0\n" && !write_setting_file(pl, enable, L"disableMod=0\n")) return false;
    return true;
}

// the chosen strength's preset becomes the settings file; what stood there is kept beside it
bool put_preset(const Places& pl, int strength) {
    const fs::path src = preset_file(pl, strength), dest = settings_file(pl);
    if (src.empty()) { logf(L"! the preset file for \"%s\" was not found beside the launcher: the settings file is left as it is", choices_text::STRENGTH_LABELS[strength]); return false; }
    std::error_code ec;
    if (fs::exists(dest, ec)) {
        if (read_text_file(dest) == read_text_file(src)) return true;
        const fs::path keep = dest.parent_path() / (dest.filename().wstring() + L".before-" + now_stamp());
        fs::copy_file(dest, keep, fs::copy_options::overwrite_existing, ec);
        if (ec) { logf(L"! the settings file could not be kept first (%s): left as it is", keep.filename().c_str()); return false; }
        logf(L"Your settings file as it was is kept: %s", keep.filename().c_str());
    }
    if (!write_setting_file(pl, dest, read_text_file(src))) { logf(L"! the settings file could not be written: %s", dest.c_str()); return false; }
    logf(L"PC strength: %s (the settings file now holds that preset; \"Open my settings file\" shows it)", choices_text::STRENGTH_LABELS[strength]);
    return true;
}
}  // namespace

fs::path settings_file(const Places& pl) { return pl.profile_dir / cfg::SETTINGS_FILE; }

bool have_choices(const Places& pl) { std::error_code ec; return fs::exists(remembered_file(pl), ec); }

Choices load_choices(const Places& pl) { return choices_text::parse(read_text_file(remembered_file(pl))); }

bool save_and_apply_choices(const Places& pl, const Choices& now, const Choices& was, bool first_time) {
    std::error_code ec;
    fs::create_directories(pl.our_dir, ec);
    fs::create_directories(pl.profile_dir, ec);
    if (!write_text_file(remembered_file(pl), choices_text::format(now))) { logf(L"! the choices could not be remembered: %s", remembered_file(pl).c_str()); return false; }
    bool ok = put_switches(pl, now);
    if (first_time || now.strength != was.strength || !fs::exists(settings_file(pl), ec)) ok = put_preset(pl, now.strength) && ok;
    if (now.ofxr && ofxr_folder(pl).empty())
        logf(L"OFXR-Bridge is chosen but its folder is not known yet: get it from %s, unpack it, then: SH2VR.exe --ofxr \"<that folder>\" (or the button in the window)", cfg::OFXR_PAGE);
    return ok;
}

bool ensure_settings_file(const Places& pl) {
    std::error_code ec;
    if (fs::exists(settings_file(pl), ec)) return true;
    fs::create_directories(pl.profile_dir, ec);
    return put_preset(pl, load_choices(pl).strength);
}

fs::path ofxr_folder(const Places& pl) {
    std::wstring r = read_text_file(pl.our_dir / cfg::OFXR_DIR_FILE);
    while (!r.empty() && (r.back() == L'\n' || r.back() == L'\r' || r.back() == L' ')) r.pop_back();
    std::error_code ec;
    return !r.empty() && fs::exists(fs::path(r) / cfg::OFXR_TRAY_EXE, ec) ? fs::path(r) : fs::path();
}

bool set_ofxr_folder(const Places& pl, const fs::path& folder) {
    std::error_code ec;
    const fs::path abs = fs::absolute(folder, ec);
    if (!fs::exists(abs / cfg::OFXR_TRAY_EXE, ec)) { logf(L"! %s is not in that folder: %s", cfg::OFXR_TRAY_EXE, abs.c_str()); return false; }
    fs::create_directories(pl.our_dir, ec);
    if (!write_text_file(pl.our_dir / cfg::OFXR_DIR_FILE, abs.wstring())) return false;
    logf(L"OFXR-Bridge's folder is remembered: %s", abs.c_str());
    return true;
}

fs::path cheeky_folder(const Places& pl) {
    std::wstring r = read_text_file(pl.our_dir / cfg::CHEEKY_DIR_FILE);
    while (!r.empty() && (r.back() == L'\n' || r.back() == L'\r' || r.back() == L' ')) r.pop_back();
    std::error_code ec;
    return !r.empty() && fs::exists(fs::path(r) / cfg::CHEEKY_PLUGIN, ec) ? fs::path(r) : fs::path();
}

bool set_cheeky_folder(const Places& pl, const fs::path& folder) {
    std::error_code ec;
    const fs::path abs = fs::absolute(folder, ec);
    if (!fs::exists(abs / cfg::CHEEKY_PLUGIN, ec)) { logf(L"! that is not Cheeky's unpacked UEVR zip (no %s in it): %s", cfg::CHEEKY_PLUGIN, abs.c_str()); return false; }
    fs::create_directories(pl.our_dir, ec);
    if (!write_text_file(pl.our_dir / cfg::CHEEKY_DIR_FILE, abs.wstring())) return false;
    logf(L"Cheeky Foveated DLSS's folder is remembered: %s", abs.c_str());
    return true;
}

fs::path cheeky_setup(const Places& pl) {
    const fs::path dir = cheeky_folder(pl);
    std::error_code ec;
    return !dir.empty() && fs::exists(dir / cfg::CHEEKY_SETUP_REL, ec) ? dir / cfg::CHEEKY_SETUP_REL : fs::path();
}

void apply_choices_before_start(const Places& pl) {
    if (!have_choices(pl)) return;   // never chosen: nothing here is anybody's business (a dev run stays a dev run)
    const Choices c = load_choices(pl);
    put_switches(pl, c);
    ensure_settings_file(pl);
    if (!c.ofxr) return;
    const fs::path dir = ofxr_folder(pl);
    if (dir.empty()) { logf(L"OFXR-Bridge is chosen but not found: starting without it (its page: %s)", cfg::OFXR_PAGE); return; }
    if (tray_running()) { logf(L"OFXR-Bridge is already running."); return; }
    if (pl.test) { logf(L"(test root: OFXR-Bridge would be started from %s)", dir.c_str()); return; }
    const fs::path exe = dir / cfg::OFXR_TRAY_EXE;
    const auto rc = (INT_PTR)ShellExecuteW(nullptr, L"open", exe.c_str(), nullptr, dir.c_str(), SW_SHOWMINNOACTIVE);
    logf(rc > 32 ? L"OFXR-Bridge started (its tray icon; turn Virtual Desktop's own smoothing off with it)." : L"! OFXR-Bridge did not start (error %d): starting without it", rc > 32 ? 0 : (int)rc);
    if (rc > 32) Sleep(cfg::OFXR_SETTLE_MS);   // its OpenXR layer must be registered before the game asks for the headset
}

void say_choices(const Places& pl) {
    if (!have_choices(pl)) { logf(L"Choices:       never made (the mod as built: The Twisted Nightmare, no preset, no extras)"); return; }
    const Choices c = load_choices(pl);
    const fs::path dir = ofxr_folder(pl);
    logf(L"Way to play:   %s", c.vanilla ? L"Vanilla" : L"The Twisted Nightmare");
    logf(L"PC strength:   %s", choices_text::STRENGTH_LABELS[c.strength]);
    logf(L"OFXR-Bridge:   %s%s%s", c.ofxr ? L"ON" : L"off", dir.empty() ? L"  (folder not known)" : L"  in ", dir.empty() ? L"" : dir.c_str());
    logf(L"AFW:           %s", c.afw ? L"ON" : L"off");
    logf(L"Cheeky DLSS:   %s%s", c.cheeky ? L"ON" : L"off", cheeky_folder(pl).empty() ? L"  (folder not known)" : L"");
    logf(L"Settings file: %s", settings_file(pl).c_str());
}
