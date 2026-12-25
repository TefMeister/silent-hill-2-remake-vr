// oldercard.cpp -- see oldercard.h
#include "oldercard.h"

#include <windows.h>
#include <shellapi.h>

#include <system_error>
#include <utility>
#include <vector>

#include "install.h"
#include "oldercard_text.h"
#include "settings.h"
#include "steam.h"
#include "weakerpc_text.h"

namespace {
fs::path exe_folder(const Places& pl) { return pl.game_dir / cfg::GAME_EXE_REL; }
fs::path choice_file(const Places& pl) { return pl.our_dir / cfg::OLDER_CARD_FILE; }

// the first RTX 20/30 in the PC, else the first card there is (a laptop has two)
std::wstring find_card(const Places& pl, const std::wstring& test_card) {
    if (pl.test && !test_card.empty()) return test_card;
    std::wstring first;
    DISPLAY_DEVICEW d{};
    d.cb = sizeof(d);
    for (DWORD i = 0; EnumDisplayDevicesW(nullptr, i, &d, 0); ++i) {
        const std::wstring name = d.DeviceString;
        if (oldercard_text::card_series(name) != 0) return name;
        if (first.empty()) first = name;
        d.cb = sizeof(d);
    }
    return first;
}

// the tool is in when its settings file is beside the exe; by_us = the launcher put it there
bool is_in(const Places& pl, bool& by_us) {
    std::error_code ec;
    const fs::path ini = exe_folder(pl) / cfg::SM86_INI;
    by_us = placed_by_us(pl, ini);
    return fs::exists(ini, ec);
}

bool complete(const fs::path& dir) {
    std::error_code ec;
    return fs::exists(dir / cfg::SM86_INI, ec) && fs::exists(dir / cfg::SM86_DIR / L"backend" / L"sm86_backend.dll", ec) &&
           fs::exists(dir / L"version.dll", ec);
}

// the folder that holds the tool's files: the one given, or one folder further in (as unpacking often leaves it)
fs::path find_download(const fs::path& given) {
    std::error_code ec;
    if (complete(given)) return given;
    for (const auto& e : fs::directory_iterator(given, ec)) if (e.is_directory(ec) && complete(e.path())) return e.path();
    return {};
}

int place(const Places& pl, const fs::path& given) {
    const fs::path from = find_download(given);
    if (from.empty()) {
        logf(L"! that folder does not hold the unpacked tool (%s, version.dll and the %s folder).", cfg::SM86_INI, cfg::SM86_DIR);
        logf(L"  Unpack the whole download first, then give the folder it made.");
        return 8;
    }
    const fs::path to = exe_folder(pl);
    std::error_code ec;
    auto names = oldercard_text::loaders();
    for (auto& n : names) { n.there = fs::exists(to / n.name, ec); n.ours = n.there && placed_by_us(pl, to / n.name); }
    const auto pick = oldercard_text::pick_loader(names);
    if (!pick.has_value()) { logf(L"! every name the tool can use is taken by other files beside the game: nothing was placed."); return 8; }
    const auto& loader = names[*pick];
    if (!fs::exists(from / loader.from, ec)) { logf(L"! the download has no %s: nothing was placed.", loader.from.c_str()); return 8; }

    std::wstring settings = read_text_file(from / cfg::SM86_INI);
    if (!oldercard_text::fit_settings(settings)) {
        logf(L"! this version of the tool has a settings file the launcher does not know: nothing was placed.");
        return 8;
    }

    std::vector<std::pair<fs::path, fs::path>> files;
    for (auto it = fs::recursive_directory_iterator(from / cfg::SM86_DIR, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
        if (it->is_regular_file()) files.push_back({it->path(), to / fs::relative(it->path(), from)});
    if (ec) { logf(L"! the download could not be read (%S): nothing was placed.", ec.message().c_str()); return 8; }
    files.push_back({from / loader.from, to / loader.name});   // the loader last: without the rest it must not be there

    if (loader.name != L"version.dll") logf(L"version.dll beside the game belongs to something else and stays: the tool goes in as %s", loader.name.c_str());
    if (!write_setting_file(pl, to / cfg::SM86_INI, settings) || !place_files(pl, files)) {
        logf(L"! not every file could be placed; taking the tool out again.");
        clean_older_card(pl);
        take_out_under(pl, {to / cfg::SM86_DIR, to / cfg::SM86_INI, to / loader.name});
        return 8;
    }
    write_text_file(choice_file(pl), L"on\n");
    logf(L"Faster DLSS is in (%zu files). It works at the DLSS settings Performance and Ultra Performance, and needs NVIDIA driver 580 or newer.", files.size() + 1);
    logf(L"To take it out again: SH2VR.exe --older-card off");
    return 0;
}

int take_out(const Places& pl) {
    std::error_code ec;
    fs::create_directories(pl.our_dir, ec);
    write_text_file(choice_file(pl), L"off\n");   // the offer is not made again
    bool by_us = false;
    const bool in = is_in(pl, by_us);
    if (in && !by_us) { logf(L"The tool beside the game was not put there by this launcher: it is left alone."); return 0; }
    if (!in) { logf(L"Faster DLSS for RTX 20/30: not in, nothing to take out."); return 0; }
    const fs::path to = exe_folder(pl);
    clean_older_card(pl);
    std::vector<fs::path> what{to / cfg::SM86_DIR, to / cfg::SM86_INI};
    for (const auto& n : oldercard_text::loaders()) if (placed_by_us(pl, to / n.name)) what.push_back(to / n.name);
    if (!take_out_under(pl, what)) return 8;
    logf(L"Faster DLSS for RTX 20/30: taken out again.");
    return 0;
}
}  // namespace

void clean_older_card(const Places& pl) {
    const fs::path dir = exe_folder(pl) / cfg::SM86_DIR;
    if (pl.game_dir.empty() || !placed_by_us(pl, dir)) return;   // only in the folder we made
    std::error_code ec;
    for (auto* sub : cfg::SM86_WRITTEN) fs::remove_all(dir / sub, ec);
}

int older_card(const Places& pl, const std::wstring& what, const std::wstring& test_card) {
    const std::wstring word = weakerpc_text::trimmed_lower(what);
    if (word == L"page") {
        logf(L"The tool's download page: %s", cfg::SM86_PAGE);
        logf(L"Take the newest .zip there, unpack it, and drop the unpacked folder on \"RTX 20-30 faster DLSS.bat\".");
        if (!pl.test) ShellExecuteW(nullptr, L"open", cfg::SM86_PAGE, nullptr, nullptr, SW_SHOWNORMAL);
        return 0;
    }
    if (!pl.test && !looks_like_game_dir(pl.game_dir)) { logf(L"! Silent Hill 2 was not found. Run once with --game \"<the game's folder>\"."); return 2; }
    if (word == L"off") return take_out(pl);

    const std::wstring card = find_card(pl, test_card);
    if (oldercard_text::card_series(card) == 0) {
        logf(L"This PC's card is \"%s\". The tool is only for GeForce RTX 20 and 30 cards: nothing was placed.", card.c_str());
        return 8;
    }
    bool by_us = false;
    if (is_in(pl, by_us) && !by_us) { logf(L"The tool is already beside the game, not put there by this launcher: it is left alone."); return 8; }
    return place(pl, what);
}

void offer_older_card(const Places& pl, const std::wstring& test_card) {
    bool by_us = false;
    if (is_in(pl, by_us)) return;
    if (weakerpc_text::trimmed_lower(read_text_file(choice_file(pl))) == L"off") return;
    const std::wstring card = find_card(pl, test_card);
    if (oldercard_text::card_series(card) == 0) return;
    logf(L"(%s: a separate free tool can make DLSS faster on this card. See \"RTX 20-30 faster DLSS.bat\" beside this program.)", card.c_str());
}

void say_older_card(const Places& pl, const std::wstring& test_card) {
    const std::wstring card = find_card(pl, test_card);
    bool by_us = false;
    const bool in = is_in(pl, by_us);
    logf(L"Graphics card: %s%s", card.c_str(),
         in ? (by_us ? L"  (the faster DLSS for RTX 20/30 is in)" : L"  (the faster DLSS for RTX 20/30 is in, not by this launcher)")
            : (oldercard_text::card_series(card) != 0 ? L"  (faster DLSS is possible: RTX 20-30 faster DLSS.bat)" : L""));
}
