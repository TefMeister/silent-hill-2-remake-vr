// devturn.cpp -- see devturn.h.
#include "devturn.h"

#include <windows.h>

#include <cmath>
#include <cstdio>
#include <string>

#include "common.h"
#include "settings.h"

namespace sh2vr::devturn {

void tick(float delta) {
    static float in = 0.0f;
    in -= delta;
    if (in > 0.0f) return;
    in = settings::DEVTURN_LOOK_S;
    const std::wstring p = appdata_dir() + L"\\" + settings::PROFILE_DIR + L"\\sh2vr_turn.txt";
    if (GetFileAttributesW(p.c_str()) == INVALID_FILE_ATTRIBUTES) return;
    float yaw = 0.0f;
    bool got = false;
    FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"r") == 0 && f != nullptr) { got = fscanf_s(f, "%f", &yaw) == 1; std::fclose(f); }
    DeleteFileW(p.c_str());
    if (!got || yaw < -360.0f || yaw > 360.0f) { LOGI("%s devturn: sh2vr_turn.txt held no yaw in degrees: nothing done", TAG); return; }
    // 2026-12-22: the first try (the pack told to turn James and forget its own direction) moved nothing: the eyes' yaw
    // in this mod is the injector's own "rotation offset" plus the headset. So the offset is turned: a turn about the
    // headset's up axis by `yaw` degrees, on top of whatever it is now (+ = to the right).
    UEVR_Quaternionf q = API::VR::get_rotation_offset();
    const float half = yaw * 3.14159265f / 360.0f;
    const float s = std::sin(half), c = std::cos(half);
    // (0, s, 0, c) x q
    UEVR_Quaternionf n;
    n.w = c * q.w - s * q.y;
    n.x = c * q.x + s * q.z;
    n.y = c * q.y + s * q.w;
    n.z = c * q.z - s * q.x;
    API::VR::set_rotation_offset(n);
    LOGI("%s devturn: the view's turn offset turned by %.1f degrees (sh2vr_turn.txt, a dev helper): was %.3f %.3f %.3f %.3f, now %.3f %.3f %.3f %.3f", TAG, yaw, q.x, q.y, q.z, q.w, n.x, n.y, n.z, n.w);
}

} // namespace sh2vr::devturn
