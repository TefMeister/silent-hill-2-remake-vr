/* pixload.asi: loaded by the game's ASI loader (version.dll, scripts folder) at process start. Loads Microsoft PIX's
   GPU capturer before the game makes its D3D12 device, so `pixtool attach <pid> take-capture` works on a game that
   Steam / our launcher started (pixtool's own `launch` makes this game quit within seconds: 2026-12-18, SH2-045).
   Only when the file pixload.on lies beside it; a line goes to pixload.log either way. Testing only, never shipped. */
#include <windows.h>
#include <stdio.h>

static void say(const wchar_t* dir, const char* text) {
    wchar_t p[MAX_PATH]; FILE* f = NULL;
    swprintf(p, MAX_PATH, L"%ls\\pixload.log", dir);
    if (_wfopen_s(&f, p, L"a") == 0 && f) { fprintf(f, "%s\n", text); fclose(f); }
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    wchar_t dir[MAX_PATH], on[MAX_PATH], pix[MAX_PATH], line[600]; char out[700];
    GetModuleFileNameW(inst, dir, MAX_PATH);
    wchar_t* slash = wcsrchr(dir, L'\\'); if (slash) *slash = 0;
    swprintf(on, MAX_PATH, L"%ls\\pixload.on", dir);
    FILE* f = NULL;
    if (_wfopen_s(&f, on, L"r") != 0 || !f) { say(dir, "pixload.on missing: capturer not loaded"); return TRUE; }
    pix[0] = 0; fgetws(pix, MAX_PATH, f); fclose(f);            /* the file's one line: the capturer's full path */
    size_t n = wcslen(pix); while (n && (pix[n-1] == L'\n' || pix[n-1] == L'\r' || pix[n-1] == L' ')) pix[--n] = 0;
    HMODULE h = GetModuleHandleW(L"WinPixGpuCapturer.dll");
    const BOOL d3d = GetModuleHandleW(L"d3d12.dll") != NULL;
    if (!h) h = LoadLibraryW(pix);
    swprintf(line, 600, L"capturer %ls (error %lu); d3d12.dll already loaded: %d", h ? L"LOADED" : L"NOT loaded", h ? 0 : GetLastError(), d3d);
    WideCharToMultiByte(CP_UTF8, 0, line, -1, out, 700, NULL, NULL); say(dir, out);
    return TRUE;
}
