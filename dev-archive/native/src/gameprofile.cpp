// gameprofile.cpp -- see gameprofile.h.
#include "gameprofile.h"

#include <windows.h>

#include <fstream>
#include <iterator>

#include "common.h"
#include "settings.h"

namespace sh2vr::gameprofile {

bool vanilla() {
    static const bool answer = [] {
        const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_profile.txt";
        std::ifstream f(p, std::ios::binary);
        const bool there = f.good();
        const std::string text{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
        const bool v = there && parse_vanilla(text);
        LOGI("%s profile: %s (%s)", TAG, v ? "VANILLA: the game's own content, none of our additions (no new guns)" : "THE TWISTED NIGHTMARE: our own changes included",
             there ? "sh2vr_profile.txt" : "no sh2vr_profile.txt: the default");
        return v;
    }();
    return answer;
}

} // namespace sh2vr::gameprofile
