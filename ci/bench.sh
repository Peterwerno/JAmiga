#!/bin/sh
# Runs the Bench class (classpath/Bench.java) in FS-UAE at the real speed of
# a classic Amiga, so the times printed by Bench are what a real machine
# would show. Expects src/java, build/libs and classes.zip (ci/classpath.sh).
# Usage: AROS_FILES=<dir> ci/bench.sh <a500|a1200> [rounds]
#   a500:  68000 at 7 MHz, 1 MB chip + 8 MB fast RAM
#   a1200: 68020 at 14 MHz, 2 MB chip + 8 MB fast RAM
# Results go to bench-out/<machine>.txt.
set -u
MACHINE=${1:-a1200}
ROUNDS=${2:-2000}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
OUT=$ROOT/bench-out
mkdir -p "$OUT" "$WORK/dh0/Libs" "$WORK/dh0/S" "$WORK/dh0/out"
cp "$ROOT/src/java" "$WORK/dh0/java"
cp "$ROOT"/build/libs/*.library "$WORK/dh0/Libs/"
cp "$ROOT/classes.zip" "$WORK/dh0/classes.zip"
[ -n "${AROS_FILES:-}" ] && cp -r "$AROS_FILES"/. "$WORK/dh0/"
cat >"$WORK/dh0/S/Startup-Sequence" <<SEQ
Stack 65536
FailAt 30
CD DH0:
C:Assign LIBS: DH0:Libs
Echo "boot ok" >DH0:out/boot.txt
java >DH0:out/bench.txt Bench $ROUNDS
Echo "all done" >DH0:out/done.txt
SEQ
chmod -R u+rwX,go+rX "$WORK/dh0"

case $MACHINE in
  a500)  MODEL="amiga_model = A500
chip_memory = 1024" ;;
  *)     MODEL="amiga_model = A1200" ;;
esac
cat >"$WORK/bench.fs-uae" <<CFG
[fs-uae]
$MODEL
kickstart_file = internal
fast_memory = 8192
hard_drive_0 = dh0
hard_drive_0_label = DH0
floppy_drive_count = 0
fullscreen = 0
automatic_input_grab = 0
sound_card = none
CFG
if [ -n "${AROS_FILES:-}" ] && [ -f "$AROS_FILES/../aros-rom/aros-rom.bin" ]; then
  sed -i "s|^kickstart_file = .*|kickstart_file = $AROS_FILES/../aros-rom/aros-rom.bin\nkickstart_ext_file = $AROS_FILES/../aros-rom/aros-ext.bin|" "$WORK/bench.fs-uae"
fi

Xvfb :98 -screen 0 1024x768x24 >/dev/null 2>&1 &
XVFB=$!
sleep 2
START=$(date +%s)
(cd "$WORK" && DISPLAY=:98 SDL_AUDIODRIVER=dummy fs-uae bench.fs-uae >"$OUT/fs-uae-$MACHINE.log" 2>&1) &
UAE=$!
t=0
while [ $t -lt "${BENCH_TIMEOUT:-1500}" ]; do
  sleep 5; t=$((t+5))
  [ -f "$WORK/dh0/out/done.txt" ] && break
done
kill $UAE 2>/dev/null; sleep 1; kill $XVFB 2>/dev/null
echo "$MACHINE: host time ${t}s (boot + VM start + Bench)" >"$OUT/$MACHINE.txt"
cat "$WORK/dh0/out/bench.txt" >>"$OUT/$MACHINE.txt" 2>/dev/null || echo "(no output)" >>"$OUT/$MACHINE.txt"
cat "$OUT/$MACHINE.txt"
