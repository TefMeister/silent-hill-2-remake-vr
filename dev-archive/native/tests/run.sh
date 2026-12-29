#!/usr/bin/env bash
# Build and run the pure-number tests of the plugin and the launcher (no game, no UEVR): bash dev-archive/native/tests/run.sh
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="$HERE/../build/tests"
mkdir -p "$OUT"
INST="C:\\Program Files (x86)\\Microsoft Visual Studio\\Installer"
VS="$("/c/Program Files (x86)/Microsoft Visual Studio/Installer/vswhere.exe" -latest -products '*' -property installationPath 2>/dev/null | tr -d '\r')"
REAL_INI="$LOCALAPPDATA/SilentHill2/Saved/Config/Windows/GameUserSettings.ini"
JOBS="${JOBS:-6}"   # 2026-12-23: the tests do not depend on each other: this many are built and run side by side

one() {   # build and run one test; everything it says goes to its own log, its verdict to its own file
    local t="$1" name bat arg=()
    name="$(basename "$t" .cpp)"
    bat="$OUT/$name.build.bat"
    {
        printf '@set "PATH=%s;%%PATH%%"\r\n' "$INST"
        printf '@call "%s\\VC\\Auxiliary\\Build\\vcvars64.bat" >nul\r\n' "$VS"
        printf '@cd /d "%s"\r\n' "$(cygpath -w "$OUT")"
        printf '@cl /nologo /std:c++20 /EHsc /O2 /W4 /I"%s" /Fe%s.exe "%s"\r\n' "$(cygpath -w "$HERE/../include")" "$name" "$(cygpath -w "$t")"
    } > "$bat"
    rm -f "$OUT/$name.exe"   # a failed build must never run an old test
    if ! cmd //c "$(cygpath -w "$bat")" >"$OUT/$name.build.log" 2>&1; then echo "BUILD FAILED: $name"; cat "$OUT/$name.build.log"; echo 1 > "$OUT/$name.verdict"; return; fi
    echo "== $name"
    if [ "$name" = upscaler_test ] && [ -f "$REAL_INI" ]; then cp "$REAL_INI" "$OUT/GameUserSettings.copy.ini"; arg=("$OUT/GameUserSettings.copy.ini"); fi   # a copy: the real one is never handed over
    if "$OUT/$name.exe" "${arg[@]}"; then echo 0 > "$OUT/$name.verdict"; else echo 1 > "$OUT/$name.verdict"; fi
}

tests=("$HERE"/*_test.cpp "$HERE"/../../launcher/tests/*_test.cpp)
if [ $# -gt 0 ]; then tests=(); for n in "$@"; do tests+=("$HERE/${n%_test}_test.cpp"); done; fi   # run.sh skiphold faderamp = only these (while working; the build runs them all)
for t in "${tests[@]}"; do
    name="$(basename "$t" .cpp)"
    rm -f "$OUT/$name.verdict"
    while [ "$(jobs -rp | wc -l)" -ge "$JOBS" ]; do wait -n || true; done
    one "$t" >"$OUT/$name.run.log" 2>&1 &
done
wait
fail=0
for t in "${tests[@]}"; do
    name="$(basename "$t" .cpp)"
    cat "$OUT/$name.run.log"
    [ "$(cat "$OUT/$name.verdict" 2>/dev/null)" = 0 ] || { echo "FAILED: $name"; fail=1; }   # no verdict at all = failed too
done
echo "${#tests[@]} test program(s), $([ $fail = 0 ] && echo "all passed" || echo "NOT all passed")"
exit $fail
