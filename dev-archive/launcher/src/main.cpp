// SH2VR.exe: one program for the Silent Hill 2 VR mod. With no command it installs or updates the mod, puts the
// controls back to the game's defaults, starts the game through Steam and loads UEVR into it, then exits.
//
//   SH2VR.exe                     play (the default)
//   SH2VR.exe install             install / update only
//   SH2VR.exe uninstall           take everything out again, from the install record
//   SH2VR.exe status              where everything is, what is installed
//   SH2VR.exe attach              load UEVR into a game that is already running
// Options: --game <folder>  (remembered)   --uevr <folder> (another UEVR build, e.g. PureDark's AFW)
//          --sim (the OpenXR Simulator plays the headset)   --runtime-json <file> (any OpenXR runtime file): both
//          start the game's exe directly instead of through Steam, since Steam's start passes no environment
//          --weaker-pc on|off  (remembered: fewer shadows for a weaker PC; given alone it only sets it and exits)
//          --older-card page|off|<folder>  (oldercard.h: a separate tool for faster DLSS on RTX 20/30 cards; places or
//          removes it and exits)   --card <name> (a made-up graphics card, only with --test-root)
//          --no-install (start and load VR only: for a test run with a freshly built plugin, which `play` would
//          otherwise replace with the package's own)   --openvr   --nullify   --delay <ms>   --test-root <folder> (every destination goes there; nothing real
//          is touched and nothing is launched)
#include "choices.h"
#include "common.h"
#include "inject.h"
#include "install.h"
#include "menu.h"
#include "oldercard.h"
#include "settings.h"
#include "steam.h"
#include "upscaler.h"
#include "weakerpc.h"

#include <windows.h>

#include <algorithm>
#include <cwchar>
#include <vector>
#include <string>

namespace {
// 2026-12-04 (Tefa's button fault: the morning's log was overwritten by the next start before anyone read it). The VR
// injector writes a fresh log.txt at every start, so the last run's is copied to <profile>\logs-kept\log-<its own
// last-written time>.txt first; the oldest go when there are more than LOGS_KEPT.
constexpr size_t LOGS_KEPT = 40;
void keep_last_log(const Places& pl) {
    std::error_code ec;
    const fs::path log = pl.profile_dir / L"log.txt";
    if (pl.test || !fs::exists(log, ec) || fs::file_size(log, ec) == 0) return;
    WIN32_FILE_ATTRIBUTE_DATA d{};
    if (!GetFileAttributesExW(log.c_str(), GetFileExInfoStandard, &d)) return;
    FILETIME local{}; SYSTEMTIME t{};
    FileTimeToLocalFileTime(&d.ftLastWriteTime, &local); FileTimeToSystemTime(&local, &t);
    wchar_t name[64];
    swprintf(name, 64, L"log-%04u-%02u-%02u-%02u%02u%02u.txt", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    const fs::path dir = pl.profile_dir / L"logs-kept";
    fs::create_directories(dir, ec);
    if (fs::exists(dir / name, ec)) return;   // this run's log is already kept
    fs::copy_file(log, dir / name, ec);
    if (ec) { logf(L"(the last run's log could not be kept: %s)", widen(ec.message()).c_str()); return; }
    logf(L"The last run's log is kept: logs-kept/%s", name);
    std::vector<fs::path> all;
    for (const auto& e : fs::directory_iterator(dir, ec)) if (e.path().extension() == L".txt") all.push_back(e.path());
    std::sort(all.begin(), all.end());   // the names sort by time
    for (size_t i = 0; all.size() > LOGS_KEPT && i < all.size() - LOGS_KEPT; ++i) fs::remove(all[i], ec);
}
} // namespace

namespace {

struct Args {
    std::wstring command = L"play";
    fs::path game, uevr, test_root, runtime_json;  // runtime_json set: start the exe directly with that runtime
    InjectOptions inj{false, false, cfg::INJECT_DELAY_MS};
    bool no_install = false;
    bool bad = false;
    std::wstring weaker_pc;        // --weaker-pc on|off (empty: not given)
    std::wstring older_card;        // --older-card page|off|<folder>
    std::wstring card;             // --card <name>: only with a test root
    bool command_given = false;    // a command word was typed (with --weaker-pc alone nothing is started)
    std::wstring mode, strength, ofxr, afw, cheeky;   // 2026-12-27 (choices.h): --mode vanilla|nightmare  --strength <name>  --ofxr on|off|<folder>  --afw on|off  --cheeky on|off|<folder>
};

Args parse(int argc, wchar_t** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        std::wstring s = argv[i];
        auto next = [&]() -> std::wstring { return i + 1 < argc ? argv[++i] : (a.bad = true, L""); };
        if (s == L"--game") a.game = next();
        else if (s == L"--uevr") a.uevr = next();
        else if (s == L"--test-root") a.test_root = next();
        else if (s == L"--runtime-json") a.runtime_json = next();
        else if (s == L"--sim") a.runtime_json = known_folder_local() / cfg::SIM_JSON_REL;
        else if (s == L"--openvr") a.inj.openvr = true;
        else if (s == L"--no-install") a.no_install = true;
        else if (s == L"--weaker-pc") a.weaker_pc = next();
        else if (s == L"--older-card") a.older_card = next();
        else if (s == L"--card") a.card = next();
        else if (s == L"--mode") a.mode = next();
        else if (s == L"--strength") a.strength = next();
        else if (s == L"--ofxr") a.ofxr = next();
        else if (s == L"--afw") a.afw = next();
        else if (s == L"--cheeky") a.cheeky = next();
        else if (s == L"--nullify") a.inj.nullify = true;
        else if (s == L"--delay") a.inj.delay_ms = (uint32_t)wcstoul(next().c_str(), nullptr, 10);
        else if (s.rfind(L"--", 0) == 0) a.bad = true;
        else { a.command = s; a.command_given = true; }
    }
    return a;
}

Places resolve(const Args& a) {
    Places pl;
    pl.launcher_dir = exe_dir();
    pl.uevr_dir = a.uevr.empty() ? pl.launcher_dir / cfg::PKG_UEVR : a.uevr;
    if (!a.test_root.empty()) {
        pl.test = true;
        fs::path r = fs::absolute(a.test_root);
        pl.profile_dir = r / L"Roaming" / L"UnrealVRMod" / cfg::PROFILE_NAME;
        pl.savegames_dir = r / L"Local" / cfg::SAVEGAMES_REL;
        pl.our_dir = r / L"Local" / cfg::OUR_DIR;
        pl.game_dir = a.game.empty() ? r / L"Game" : a.game;
        return pl;
    }
    pl.profile_dir = known_folder_roaming() / L"UnrealVRMod" / cfg::PROFILE_NAME;
    pl.savegames_dir = known_folder_local() / cfg::SAVEGAMES_REL;
    pl.our_dir = known_folder_local() / cfg::OUR_DIR;

    fs::path remembered = pl.our_dir / cfg::GAME_DIR_FILE;
    if (!a.game.empty()) {
        pl.game_dir = a.game;
        std::error_code ec;
        fs::create_directories(pl.our_dir, ec);
        write_text_file(remembered, pl.game_dir.wstring());
    } else {
        std::wstring r = read_text_file(remembered);
        while (!r.empty() && (r.back() == L'\n' || r.back() == L'\r')) r.pop_back();
        pl.game_dir = !r.empty() ? fs::path(r) : find_game_dir();
    }
    // 2026-12-05: a launcher started from its build folder has no uevr\ beside it, so VR never started ("UEVR file
    // missing ... openxr_loader.dll", 2026-12-04). A --uevr choice is remembered like --game, and used when the
    // launcher's own uevr\ folder has no backend.
    fs::path uevr_remembered = pl.our_dir / cfg::UEVR_DIR_FILE;
    std::error_code uec;
    if (!a.uevr.empty()) {
        fs::create_directories(pl.our_dir, uec);
        write_text_file(uevr_remembered, fs::absolute(a.uevr).wstring());
    } else if (!fs::exists(pl.uevr_dir / cfg::UEVR_BACKEND, uec)) {
        std::wstring r = read_text_file(uevr_remembered);
        while (!r.empty() && (r.back() == L'\n' || r.back() == L'\r')) r.pop_back();
        if (!r.empty() && fs::exists(fs::path(r) / cfg::UEVR_BACKEND, uec)) {
            pl.uevr_dir = r;
            pl.uevr_remembered = true;   // said in the log once it is open (run())
        }
    }
    return pl;
}

int play(const Places& pl, const InjectOptions& inj, bool launch, const fs::path& runtime_json, bool no_install, const std::wstring& card) {
    if (!pl.test && !looks_like_game_dir(pl.game_dir)) {
        logf(L"! Silent Hill 2 was not found. Run once with --game \"<the game's folder>\".");
        return 2;
    }
    uint32_t pid = find_game_pid();
    if (pid && module_loaded(pid, cfg::UEVR_BACKEND)) { logf(L"The game is already running in VR."); return 0; }
    if (no_install) logf(L"(--no-install: the installed files are left as they are)");
    if (!pid && !no_install) {   // only while the game is closed: the profile and the button file are in use once it runs
        if (!install_all(pl)) logf(L"! some files were not placed (see above); trying anyway");
        reset_vanilla(pl);
    }
    if (!pid) keep_last_log(pl);   // 2026-12-04: the injector starts a fresh log.txt at every start; the last run's is kept first
    if (!pid) apply_weaker_pc(pl);  // 2026-12-18 (SH2-070): the remembered weaker-PC choice into the plugin's switch file
    if (!pid) apply_choices_before_start(pl);   // 2026-12-27 (SH2-171..174): way to play, settings file, AFW, OFXR-Bridge; never chosen = nothing
    if (!pid) check_upscaler(pl);   // 2026-11-15: the game switches DLSS off by itself now and then; also on --no-install runs
    if (!pid) offer_older_card(pl, card);   // 2026-12-25 (SH2-076): one line, only on an RTX 20/30
    if (pl.test) { logf(L"(test root: not launching anything)"); return 0; }

    if (!pid) {
        if (!launch) { logf(L"! the game is not running."); return 3; }
        if (runtime_json.empty()) {
            logf(L"Starting Silent Hill 2 through Steam...");
            if (!launch_through_steam()) { logf(L"! Steam did not take the start request."); return 4; }
        } else {
            std::error_code ec;
            if (!fs::exists(runtime_json, ec)) { logf(L"! the OpenXR runtime file is not there: %s", runtime_json.c_str()); return 4; }
            if (!steam_running()) { logf(L"! start Steam first (the game needs it for your account and saves)."); return 4; }
            logf(L"Starting Silent Hill 2 with the OpenXR runtime %s...", runtime_json.filename().c_str());
            if (!launch_direct(pl, runtime_json)) { logf(L"! the game's exe did not start (error %lu).", GetLastError()); return 4; }
        }
        pid = wait_for_game(cfg::WAIT_PROCESS_MS);
        if (!pid) { logf(L"! the game did not start within %u s.", cfg::WAIT_PROCESS_MS / 1000); return 5; }
    }
    logf(L"Waiting for the game's window...");
    if (!wait_for_window(pid, cfg::WAIT_WINDOW_MS)) { logf(L"! the game's window never showed."); return 6; }
    Sleep(inj.delay_ms);
    return inject_uevr(pid, pl, inj) ? 0 : 7;
}

// Started by a double-click, the console window is ours alone and closes the moment we exit: on a failure keep it
// open until Enter, so the player can read why; on success leave it up a few seconds.
int finish(int rc) {
    DWORD ids[4];
    if (GetConsoleProcessList(ids, 4) == 1) {
        if (rc != 0) {
            wprintf(L"\nSomething went wrong (see above). Press Enter to close this window.\n");
            (void)getwchar();
        } else {
            Sleep(cfg::CLOSE_AFTER_OK_MS);
        }
    }
    return rc;
}

int run(int argc, wchar_t** argv);

}  // namespace

int wmain(int argc, wchar_t** argv) { return finish(run(argc, argv)); }

namespace {

int run(int argc, wchar_t** argv) {
    Args a = parse(argc, argv);
    if (a.bad) { wprintf(L"Unknown or incomplete option. See the top of main.cpp / the readme.\n"); return 1; }
    Places pl = resolve(a);
    log_open(pl.our_dir / cfg::LOG_FILE);
    logf(L"SH2VR launcher, command: %s%s", a.command.c_str(), pl.test ? L" (test root)" : L"");
    if (pl.uevr_remembered) logf(L"(no UEVR beside the launcher: using the remembered one, %s)", pl.uevr_dir.c_str());

    if (!a.weaker_pc.empty()) {
        const auto want = weakerpc_text::parse_choice(a.weaker_pc);
        if (!want.has_value()) { logf(L"! --weaker-pc takes on or off."); return 1; }
        if (!set_weaker_pc(pl, *want)) return 8;
        if (!a.command_given) return 0;   // only the setting was asked for: nothing is started
    }
    if (!a.mode.empty() || !a.strength.empty() || !a.ofxr.empty() || !a.afw.empty() || !a.cheeky.empty()) {
        const bool first = !have_choices(pl);
        const choices_text::Choices was = load_choices(pl);
        choices_text::Choices now = was;
        if (!a.mode.empty()) {
            const std::wstring m = choices_text::lower_trim(a.mode);
            if (m != L"vanilla" && m != L"nightmare") { logf(L"! --mode takes vanilla or nightmare."); return 1; }
            now.vanilla = m == L"vanilla";
        }
        if (!a.strength.empty()) {
            const int i = choices_text::strength_index(a.strength);
            if (i < 0) { logf(L"! --strength takes weak, mid-tier, strong, beefy or max."); return 1; }
            now.strength = i;
        }
        if (!a.ofxr.empty()) {
            const std::wstring o = choices_text::lower_trim(a.ofxr);
            if (o == L"on" || o == L"off") now.ofxr = o == L"on";
            else if (set_ofxr_folder(pl, a.ofxr)) now.ofxr = true;   // a folder: remembered, and switched on
            else return 8;
        }
        if (!a.afw.empty()) {
            const std::wstring w = choices_text::lower_trim(a.afw);
            if (w != L"on" && w != L"off") { logf(L"! --afw takes on or off."); return 1; }
            now.afw = w == L"on";
        }
        if (!a.cheeky.empty()) {
            const std::wstring k = choices_text::lower_trim(a.cheeky);
            if (k == L"on" || k == L"off") now.cheeky = k == L"on";
            else if (set_cheeky_folder(pl, a.cheeky)) now.cheeky = true;
            else return 8;
        }
        if (find_game_pid() && !pl.test) { logf(L"! close the game first."); return 3; }
        if (!save_and_apply_choices(pl, now, was, first)) return 8;
        if (!a.command_given) { say_choices(pl); return 0; }   // only the choices were asked for: nothing is started
    }
    // 2026-12-27: the window. Asked for by name, or a double-click with nothing typed (a console of our own, no arguments).
    DWORD only_us[2];
    const bool double_clicked = argc == 1 && GetConsoleProcessList(only_us, 2) == 1;
    if (a.command == L"menu" || double_clicked) {
        if (find_game_pid() && !pl.test) { logf(L"The game is already running: close it to change the choices."); return 3; }
        if (show_menu(pl) != MenuResult::Play) return 0;
        return play(pl, a.inj, true, a.runtime_json, a.no_install, a.card);
    }
    if (!a.older_card.empty()) {
        if (find_game_pid() && !pl.test && a.older_card != L"page") { logf(L"! close the game first."); return 3; }
        return older_card(pl, a.older_card, a.card);
    }
    if (a.command == L"play") return play(pl, a.inj, true, a.runtime_json, a.no_install, a.card);
    // 2026-12-05: an attach never installs (it printed "some files were not placed" when the game was not up yet)
    if (a.command == L"attach") return play(pl, a.inj, false, a.runtime_json, true, a.card);
    if (a.command == L"status") { print_status(pl); say_weaker_pc(pl); say_older_card(pl, a.card); say_choices(pl); return 0; }
    if (a.command == L"install" || a.command == L"uninstall") {
        if (find_game_pid() && !pl.test) { logf(L"! close the game first."); return 3; }
        if (a.command == L"uninstall") { clean_older_card(pl); return uninstall_all(pl) ? 0 : 8; }
        bool ok = install_all(pl);
        return reset_vanilla(pl) && ok ? 0 : 8;
    }
    logf(L"! unknown command: %s", a.command.c_str());
    return 1;
}

}  // namespace
