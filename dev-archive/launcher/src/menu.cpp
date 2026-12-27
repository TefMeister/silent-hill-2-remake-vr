// menu.cpp -- see menu.h
#include "menu.h"

#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>

#include <string>

#include "choices.h"
#include "settings.h"

using choices_text::Choices;

namespace {
// Control ids
constexpr int ID_NIGHTMARE = 101, ID_VANILLA = 102;
constexpr int ID_STRENGTH0 = 110;            // + index, five of them
constexpr int ID_OFXR = 120, ID_AFW = 121, ID_OFXR_FOLDER = 122, ID_OFXR_STATE = 123, ID_CHEEKY = 124, ID_CHEEKY_FOLDER = 125;
constexpr int ID_PLAY = 130, ID_SETTINGS = 131, ID_CLOSE = 132, ID_NOTE = 133;

// Layout, in pixels at 96 dots an inch (scaled by the screen's own setting)
constexpr int MARGIN = 18, COL_W = 260, COL_GAP = 16, ROW_H = 26, HEAD_H = 24, BTN_H = 36, NOTE_H = 44;
constexpr int ROWS = 5;                      // the tallest column: five strengths
constexpr int CLIENT_W = MARGIN * 2 + COL_W * 3 + COL_GAP * 2;
constexpr int CLIENT_H = MARGIN + HEAD_H + ROW_H * ROWS + 12 + NOTE_H + 12 + BTN_H + MARGIN;

struct State {
    const Places* pl = nullptr;
    Choices was;
    bool first_time = false;
    MenuResult result = MenuResult::Closed;
    HFONT font = nullptr, bold = nullptr;
    int dpi = 96;
};
State g;

int px(int v) { return MulDiv(v, g.dpi, 96); }

HWND add(HWND parent, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id, bool bold = false) {
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, px(x), px(y), px(w), px(h), parent, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
    SendMessageW(c, WM_SETFONT, (WPARAM)(bold ? g.bold : g.font), TRUE);
    return c;
}

bool checked(HWND w, int id) { return IsDlgButtonChecked(w, id) == BST_CHECKED; }

Choices read(HWND w) {
    Choices c;
    c.vanilla = checked(w, ID_VANILLA);
    for (int i = 0; i < choices_text::STRENGTH_COUNT; ++i) if (checked(w, ID_STRENGTH0 + i)) c.strength = i;
    c.ofxr = checked(w, ID_OFXR);
    c.afw = checked(w, ID_AFW);
    c.cheeky = checked(w, ID_CHEEKY);
    return c;
}

void show_ofxr_state(HWND w) {   // one line for both separate programs: found, or where to get them
    const bool o = !ofxr_folder(*g.pl).empty(), c = !cheeky_folder(*g.pl).empty();
    const std::wstring text = std::wstring(L"OFXR-Bridge: ") + (o ? L"found" : L"not found") + L".  Cheeky: " + (c ? L"found" : L"not found") +
                              L".\nBoth are separate free programs: unpack your own download, then point to its folder.";
    SetDlgItemTextW(w, ID_OFXR_STATE, text.c_str());
}

void pick_folder(HWND w, bool cheeky) {
    BROWSEINFOW bi{};
    bi.hwndOwner = w;
    bi.lpszTitle = cheeky ? L"The folder where you unpacked Cheeky Foveated DLSS's UEVR zip (it holds plugins and scripts)"
                          : L"The folder where you unpacked OFXR-Bridge (it holds OFXRBridgeTray.exe)";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE pid = SHBrowseForFolderW(&bi);
    if (pid == nullptr) return;
    wchar_t path[MAX_PATH]{};
    const bool got = SHGetPathFromIDListW(pid, path) != FALSE;
    CoTaskMemFree(pid);
    if (!got) return;
    if (!(cheeky ? set_cheeky_folder(*g.pl, path) : set_ofxr_folder(*g.pl, path))) {
        if (MessageBoxW(w, cheeky ? L"That is not Cheeky's unpacked UEVR zip (no plugins\\CheekyFoveatedDLSS.dll in it).\n\nOpen its download page?"
                                  : L"OFXRBridgeTray.exe is not in that folder.\n\nOpen OFXR-Bridge's download page?", L"Silent Hill 2 VR", MB_YESNO | MB_ICONINFORMATION) == IDYES)
            ShellExecuteW(w, L"open", cheeky ? cfg::CHEEKY_PAGE : cfg::OFXR_PAGE, nullptr, nullptr, SW_SHOWNORMAL);
    } else if (cheeky && !cheeky_setup(*g.pl).empty() &&
               MessageBoxW(w, L"Cheeky needs its own VR layer on this PC, installed once by its own setup program (Windows asks for a Yes).\n\nRun Cheeky's setup now? (Say No if you have done it before.)",
                           L"Silent Hill 2 VR", MB_YESNO | MB_ICONQUESTION) == IDYES) {
        ShellExecuteW(w, L"open", cheeky_setup(*g.pl).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
    show_ofxr_state(w);
}

bool keep(HWND w) {   // remember what is ticked and make the files agree
    const bool ok = save_and_apply_choices(*g.pl, read(w), g.was, g.first_time);
    g.was = read(w); g.first_time = false;
    if (!ok) MessageBoxW(w, L"Some of the choices could not be written. The launcher's log says which.", L"Silent Hill 2 VR", MB_OK | MB_ICONWARNING);
    return ok;
}

void build(HWND w) {
    const int x1 = MARGIN, x2 = x1 + COL_W + COL_GAP, x3 = x2 + COL_W + COL_GAP, top = MARGIN, rows = top + HEAD_H;
    add(w, L"STATIC", L"How to play", 0, x1, top, COL_W, HEAD_H, -1, true);
    add(w, L"BUTTON", L"The Twisted Nightmare (our changes)", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, x1, rows, COL_W, ROW_H, ID_NIGHTMARE);
    add(w, L"BUTTON", L"Vanilla (no new guns)", BS_AUTORADIOBUTTON, x1, rows + ROW_H, COL_W, ROW_H, ID_VANILLA);

    add(w, L"STATIC", L"PC strength", 0, x2, top, COL_W, HEAD_H, -1, true);
    static const wchar_t* HINT[] = {L"Weak (the floor)", L"Mid-tier (RTX 3070 / 4060 Ti)", L"Strong (a step below ours)", L"Beefy (RTX 5080: as built)", L"Max (room to spare)"};
    for (int i = 0; i < choices_text::STRENGTH_COUNT; ++i)
        add(w, L"BUTTON", HINT[i], BS_AUTORADIOBUTTON | (i == 0 ? WS_GROUP | WS_TABSTOP : 0), x2, rows + ROW_H * i, COL_W, ROW_H, ID_STRENGTH0 + i);

    add(w, L"STATIC", L"Extras (optional)", 0, x3, top, COL_W, HEAD_H, -1, true);
    add(w, L"BUTTON", L"OFXR-Bridge (extra frames)", BS_AUTOCHECKBOX | WS_GROUP | WS_TABSTOP, x3, rows, COL_W, ROW_H, ID_OFXR);
    add(w, L"BUTTON", L"AFW (frame warp)", BS_AUTOCHECKBOX | WS_TABSTOP, x3, rows + ROW_H, COL_W, ROW_H, ID_AFW);
    add(w, L"BUTTON", L"Cheeky Foveated DLSS", BS_AUTOCHECKBOX | WS_TABSTOP, x3, rows + ROW_H * 2, COL_W, ROW_H, ID_CHEEKY);
    const int half = (COL_W - 8) / 2;
    add(w, L"BUTTON", L"OFXR folder...", BS_PUSHBUTTON | WS_TABSTOP, x3, rows + ROW_H * 3 + 2, half, ROW_H, ID_OFXR_FOLDER);
    add(w, L"BUTTON", L"Cheeky folder...", BS_PUSHBUTTON | WS_TABSTOP, x3 + half + 8, rows + ROW_H * 3 + 2, half, ROW_H, ID_CHEEKY_FOLDER);

    const int note_y = rows + ROW_H * ROWS + 12;
    add(w, L"STATIC", L"A new PC strength replaces your settings file with that preset (the old one is kept beside it). "
                      L"The same strength again leaves your own edits alone.", 0, x1, note_y, COL_W * 2 + COL_GAP, NOTE_H, ID_NOTE);
    add(w, L"STATIC", L"", 0, x3, note_y - 6, COL_W, NOTE_H + 10, ID_OFXR_STATE);
    const int by = note_y + NOTE_H + 12, bw = (CLIENT_W - MARGIN * 2 - COL_GAP * 2) / 3;
    add(w, L"BUTTON", L"PLAY", BS_DEFPUSHBUTTON | WS_GROUP | WS_TABSTOP, x1, by, bw, BTN_H, ID_PLAY, true);
    add(w, L"BUTTON", L"Open my settings file", BS_PUSHBUTTON | WS_TABSTOP, x1 + bw + COL_GAP, by, bw, BTN_H, ID_SETTINGS);
    add(w, L"BUTTON", L"Close", BS_PUSHBUTTON | WS_TABSTOP, x1 + (bw + COL_GAP) * 2, by, bw, BTN_H, ID_CLOSE);

    CheckRadioButton(w, ID_NIGHTMARE, ID_VANILLA, g.was.vanilla ? ID_VANILLA : ID_NIGHTMARE);
    CheckRadioButton(w, ID_STRENGTH0, ID_STRENGTH0 + choices_text::STRENGTH_COUNT - 1, ID_STRENGTH0 + g.was.strength);
    CheckDlgButton(w, ID_OFXR, g.was.ofxr ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(w, ID_AFW, g.was.afw ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(w, ID_CHEEKY, g.was.cheeky ? BST_CHECKED : BST_UNCHECKED);
    show_ofxr_state(w);
}

LRESULT CALLBACK proc(HWND w, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: build(w); return 0;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_PLAY:
            if (checked(w, ID_OFXR) && ofxr_folder(*g.pl).empty() &&
                MessageBoxW(w, L"OFXR-Bridge is ticked but its folder is not known yet.\n\nStart without it this time?", L"Silent Hill 2 VR", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0;
            keep(w); g.result = MenuResult::Play; DestroyWindow(w); return 0;
        case ID_SETTINGS:
            keep(w);
            if (ensure_settings_file(*g.pl)) ShellExecuteW(w, L"open", L"notepad.exe", (L"\"" + settings_file(*g.pl).wstring() + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
            else MessageBoxW(w, L"The settings file could not be made. The launcher's log says why.", L"Silent Hill 2 VR", MB_OK | MB_ICONWARNING);
            return 0;
        case ID_OFXR_FOLDER: pick_folder(w, false); return 0;
        case ID_CHEEKY_FOLDER: pick_folder(w, true); return 0;
        case ID_CLOSE: case IDCANCEL: DestroyWindow(w); return 0;
        }
        break;
    case WM_CTLCOLORSTATIC: SetBkMode((HDC)wp, TRANSPARENT); return (LRESULT)GetSysColorBrush(COLOR_WINDOW);
    case WM_CLOSE: DestroyWindow(w); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}
}  // namespace

MenuResult show_menu(const Places& pl) {
    g = State{};
    g.pl = &pl;
    g.first_time = !have_choices(pl);
    g.was = load_choices(pl);
    HDC screen = GetDC(nullptr);
    g.dpi = GetDeviceCaps(screen, LOGPIXELSY);
    ReleaseDC(nullptr, screen);
    NONCLIENTMETRICSW m{sizeof(m)};
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(m), &m, 0);
    g.font = CreateFontIndirectW(&m.lfMessageFont);
    LOGFONTW b = m.lfMessageFont; b.lfWeight = FW_BOLD;
    g.bold = CreateFontIndirectW(&b);

    WNDCLASSW wc{};
    wc.lpfnWndProc = proc; wc.hInstance = GetModuleHandleW(nullptr); wc.lpszClassName = L"SH2VRMenu";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW); wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    RegisterClassW(&wc);
    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r{0, 0, px(CLIENT_W), px(CLIENT_H)};
    AdjustWindowRect(&r, style, FALSE);
    const int w = r.right - r.left, h = r.bottom - r.top;
    HWND win = CreateWindowExW(0, wc.lpszClassName, L"Silent Hill 2 VR", style, (GetSystemMetrics(SM_CXSCREEN) - w) / 2, (GetSystemMetrics(SM_CYSCREEN) - h) / 2,
                               w, h, nullptr, nullptr, wc.hInstance, nullptr);
    if (win == nullptr) { logf(L"! the launcher's window could not be made (error %lu): use the command line", GetLastError()); return MenuResult::Closed; }
    ShowWindow(win, SW_SHOWNORMAL);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (IsDialogMessageW(win, &msg)) continue;
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
    DeleteObject(g.font); DeleteObject(g.bold);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return g.result;
}
