// fileseen.h -- has a file been written since the last look? The FIRST look only remembers it: what stands in it is from an earlier run
// (F-606: a test command left in sh2vr_newgun.txt drew a gun at the next start). Pure: tests/fileseen_test.cpp.
#pragma once

namespace sh2vr {

struct FileSeen {
    bool looked = false;
    unsigned long long time = 0;   // 0 = it was not there

    bool changed(bool there, unsigned long long written) {
        const bool first = !looked;
        looked = true;
        if (!there) return false;
        if (written == time) return false;
        time = written;
        return !first;
    }
};

} // namespace sh2vr
