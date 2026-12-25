#!/usr/bin/env bash
# The older-card option (SH2-076) with real files, in a throw-away folder: a made-up game folder and a made-up download.
# Nothing real is touched (--test-root), nothing is fetched. Run: bash dev-archive/launcher/tests/oldercard_files.sh
set -u
HERE="$(cd "$(dirname "$0")/.." && pwd)"
EXE="$HERE/build/Release/SH2VR.exe"
[ -f "$EXE" ] || { echo "build the launcher first"; exit 1; }
T="$(mktemp -d)"; trap 'rm -rf "$T"' EXIT
BIN="$T/root/Game/SHProto/Binaries/Win64"; DL="$T/dl/dlssg-release"; FAIL=0
ok()  { if eval "$2"; then echo "PASS  $1"; else echo "FAIL  $1"; FAIL=1; fi; }
run() { "$EXE" --test-root "$(cygpath -w "$T/root")" "$@" > "$T/out.txt" 2>&1; RC=$?; }
snap() { (cd "$BIN" && find . -type f -o -type d | sort; cd "$BIN" && find . -type f -exec sha256sum {} + | sort); }

mkdir -p "$BIN" "$DL/dlssg_sm86/backend" "$DL/dlssg_sm86/sr" "$DL/alternatives"
echo game > "$BIN/SHProto-Win64-Shipping.exe"
printf '; note\r\n[General]\r\nEnabled=1\r\n[SuperResolution]\r\nMode=Off\r\n' > "$DL/dlssg_sm86.ini"
echo v > "$DL/version.dll"; echo w > "$DL/alternatives/winmm.dll"; echo b > "$DL/dlssg_sm86/backend/sm86_backend.dll"; echo k > "$DL/dlssg_sm86/sr/sr_kernels.dll"
D="$(cygpath -w "$T/dl")"; CARD="NVIDIA GeForce RTX 3070"

A="$(snap)"
run --card "NVIDIA GeForce RTX 5080" --older-card "$D"
ok "a newer card: refused, and the folder is as it was" '[ $RC -ne 0 ] && grep -q "only for GeForce RTX 20 and 30" "$T/out.txt" && [ "$(snap)" = "$A" ]'
run --card "$CARD" --older-card "$(cygpath -w "$T/root")"; ok "a folder without the tool: refused, nothing placed" '[ $RC -ne 0 ] && [ "$(snap)" = "$A" ]'
run --card "$CARD" status; ok "status names the card and that it is possible" 'grep -q "RTX 3070  (faster DLSS is possible" "$T/out.txt"'
run --no-install --card "$CARD"; ok "a start on such a card mentions it in one line" 'grep -c "a separate free tool" "$T/out.txt" | grep -qx 1'
run --no-install --card "NVIDIA GeForce RTX 5080"; ok "a start on another card says nothing of it" '! grep -q "separate free tool" "$T/out.txt"'

run --card "$CARD" --older-card "$D"
ok "placed: the loader, the settings, the folder" '[ -f "$BIN/version.dll" ] && [ -f "$BIN/dlssg_sm86.ini" ] && [ -f "$BIN/dlssg_sm86/sr/sr_kernels.dll" ]'
ok "frame generation off, DLSS speed-up on" 'grep -q "^Enabled=0" "$BIN/dlssg_sm86.ini" && grep -q "^Mode=Auto-PERF" "$BIN/dlssg_sm86.ini"'
mkdir -p "$BIN/dlssg_sm86/logs" "$BIN/dlssg_sm86/jit"; echo x > "$BIN/dlssg_sm86/logs/dlssg_sm86.log"; echo x > "$BIN/dlssg_sm86/jit/a.bin"
run --card "$CARD" --older-card "$D"; ok "a second time (an update) works" 'grep -q "is in" "$T/out.txt"'
run --older-card off; ok "off: everything out again, its log and cache too" '[ $RC = 0 ] && [ "$(snap)" = "$A" ]'
run --no-install --card "$CARD"; ok "after off a start does not mention it any more" '! grep -q "separate free tool" "$T/out.txt"'

echo "somebody else's loader" > "$BIN/version.dll"; B="$(snap)"
run --card "$CARD" --older-card "$D"
ok "version.dll taken: untouched, the tool goes in as winmm.dll" '[ "$(cat "$BIN/version.dll")" = "somebody else'"'"'s loader" ] && [ "$(cat "$BIN/winmm.dll")" = w ]'
mkdir -p "$BIN/dlssg_sm86/logs"; echo x > "$BIN/dlssg_sm86/logs/dlssg_sm86.log"
run uninstall; ok "the whole mod's uninstall takes it out too" '[ "$(snap)" = "$B" ]'

echo mine > "$BIN/dlssg_sm86.ini"; C="$(snap)"
run --card "$CARD" --older-card "$D"; run --older-card off
ok "a tool put there by hand is never touched" '[ "$(snap)" = "$C" ]'
echo "$([ $FAIL = 0 ] && echo "oldercard_files: all passed" || echo "oldercard_files: FAILED")"
exit $FAIL
