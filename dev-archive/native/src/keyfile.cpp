// keyfile.cpp -- see keyfile.h.
#include "keyfile.h"

#include <windows.h>

#include <cstdio>

#include "common.h"
#include "settings.h"

namespace sh2vr::keyfile {

namespace {
constexpr size_t FILE_MAX = 64u * 1024u;   // no switch file is anywhere near this

// `opened` (when asked for): false when the file is THERE but could not be opened (held by someone): a writer must
// then leave it alone, or it would replace the whole file with its one line
std::string slurp(const std::wstring& path, bool* opened = nullptr) {
    std::string text;
    FILE* f = nullptr;
    if (opened != nullptr) *opened = true;
    if (_wfopen_s(&f, path.c_str(), L"rb") != 0 || f == nullptr) {
        if (opened != nullptr && GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES) *opened = false;
        return text;
    }
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0 && text.size() < FILE_MAX) text.append(buf, n);
    std::fclose(f);
    return text;
}
} // namespace

std::wstring profile_path(const wchar_t* name) { return appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\" + name; }

bool exists(const wchar_t* name) { return GetFileAttributesW(profile_path(name).c_str()) != INVALID_FILE_ATTRIBUTES; }

keyfile_text::Found read(const wchar_t* name, const char* key, double* out, int n) {
    return keyfile_text::read(slurp(profile_path(name)), key, out, n);
}

bool write(const wchar_t* name, const char* key, const double* v, int n, bool off) {
    const std::wstring path = profile_path(name), tmp = path + L".bridge-new";
    bool opened = true;
    const std::string was = slurp(path, &opened);
    if (!opened) return false;
    const std::string text = keyfile_text::write(was, key, v, n, off);
    FILE* f = nullptr;
    if (_wfopen_s(&f, tmp.c_str(), L"wb") != 0 || f == nullptr) return false;
    const bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    std::fclose(f);
    return ok && MoveFileExW(tmp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}

} // namespace sh2vr::keyfile
