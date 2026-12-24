#!/bin/bash
# Boot the Wii build in a headless Dolphin (the dolphin-felk fork, which has Python
# scripting), draw, save and exit, then check the saved PNG.
#   make NO_DOLXZ=1 && tests/wii/run.sh [boot.dol]
# Needs: DOLPHIN_NOGUI=<path to dolphin-emu-nogui> and assets/ (tools/prep_assets.sh).
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
DOL="${1:-$ROOT/boot.dol}"
NOGUI="${DOLPHIN_NOGUI:?set DOLPHIN_NOGUI to a dolphin-felk dolphin-emu-nogui}"
OUT="${KP_OUT:-$ROOT/tests/out/wii}"

rm -rf "$OUT"
mkdir -p "$OUT/user/Config" "$OUT/sd/apps/kidpix"
cp -RL "$ROOT/assets" "$OUT/sd/apps/kidpix/assets"
cat > "$OUT/user/Config/Dolphin.ini" <<EOF
[Core]
WiiSDCard = True
WiiSDCardAllowWrites = True
WiiSDCardEnableFolderSync = True
SIDevice0 = 0
[General]
WiiSDCardPath = $OUT/sd.raw
WiiSDCardSyncFolder = $OUT/sd
[Interface]
UsePanicHandlers = False
ConfirmStop = False
[Analytics]
PermissionAsked = True
Enabled = False
EOF
cat > "$OUT/user/Config/WiimoteNew.ini" <<EOF
[Wiimote1]
Source = 1
EOF

KP_OUT="$OUT" "$NOGUI" -u "$OUT/user" -p headless -v Vulkan \
    --script "$ROOT/tests/wii/dolphin_test.py" -e "$DOL" > "$OUT/dolphin.log" 2>&1 &
PID=$!
trap 'kill $PID 2>/dev/null || true' EXIT
for _ in $(seq 1 "${KP_TIMEOUT:-600}"); do
    sleep 1
    kill -0 $PID 2>/dev/null || break
    if grep -q DONE "$OUT/test.log" 2>/dev/null; then sleep 8; break; fi
done
kill $PID 2>/dev/null || true
wait $PID 2>/dev/null || true
trap - EXIT

SAVED=$(find "$OUT/sd/apps/kidpix/saves" -name 'kidpix-*.png' 2>/dev/null | head -1)
[ -n "$SAVED" ] || { echo "FAIL: no drawing was saved (see $OUT)"; exit 1; }
cp "$SAVED" "$OUT/saved.png"
echo "PASS: saved $(basename "$SAVED"); screenshots in $OUT"
