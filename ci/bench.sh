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
mkdir -p "$OUT" "$WORK/out"
# Boot disk: an FFS hard disk image like the one Peter uses in vAmiga
# (ci/make-hdf.sh), so class loading pays for real FFS seeks. Results and
# marker files go to a second drive OUT: that is a host directory.
"$ROOT/ci/make-hdf.sh" "$WORK/jamiga.hdf" "${AROS_FILES:-}" >/dev/null
cat >"$WORK/Startup-Sequence" <<SEQ
Stack 65536
FailAt 30
CD SYS:
C:Assign LIBS: SYS:Libs
Echo "boot ok" >OUT:boot.txt
; VM start-up only (Bench 0 does no work): classes from the hard disk ...
Echo >OUT:m1.txt
java >OUT:start-hd.txt -cp classes.zip Bench 0
Echo >OUT:m2.txt
; ... and from RAM:, to see how much of the start-up is disk access
C:Copy SYS:classes.zip RAM:classes.zip
Echo >OUT:m3.txt
java >OUT:start-ram.txt -cp RAM:classes.zip Bench 0
Echo >OUT:m4.txt
C:Delete RAM:classes.zip QUIET
java >OUT:bench.txt Bench $ROUNDS
Echo "all done" >OUT:done.txt
SEQ
xdftool "$WORK/jamiga.hdf" delete S/Startup-Sequence + write "$WORK/Startup-Sequence" S/Startup-Sequence >/dev/null
chmod -R u+rwX,go+rX "$WORK/out"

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
hard_drive_0 = jamiga.hdf
hard_drive_1 = out
hard_drive_1_label = OUT
hard_drive_1_priority = -128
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
(cd "$WORK" && DISPLAY=:98 SDL_AUDIODRIVER=dummy fs-uae bench.fs-uae >"$OUT/fs-uae-$MACHINE.log" 2>&1) &
UAE=$!
# Poll once a second and note when each marker file appears. FS-UAE runs
# at real Amiga speed, so host seconds are Amiga seconds (+-1 s).
t=0
while [ $t -lt "${BENCH_TIMEOUT:-1500}" ]; do
  sleep 1; t=$((t+1))
  for m in m1 m2 m3 m4; do
    eval "seen=\${T_$m:-}"
    [ -z "$seen" ] && [ -f "$WORK/out/$m.txt" ] && eval "T_$m=$t"
  done
  [ -f "$WORK/out/done.txt" ] && break
done
kill $UAE 2>/dev/null; sleep 1; kill $XVFB 2>/dev/null
{
  echo "$MACHINE: host time ${t}s (boot + VM starts + Bench)"
  [ -n "${T_m1:-}" ] && [ -n "${T_m2:-}" ] && echo "VM start, classes.zip on FFS hard disk: $((T_m2-T_m1)) s"
  [ -n "${T_m3:-}" ] && [ -n "${T_m4:-}" ] && echo "VM start, classes.zip in RAM: $((T_m4-T_m3)) s"
} >"$OUT/$MACHINE.txt"
cat "$WORK/out/bench.txt" >>"$OUT/$MACHINE.txt" 2>/dev/null || echo "(no output)" >>"$OUT/$MACHINE.txt"
cp "$WORK"/out/*.txt "$OUT/" 2>/dev/null
cat "$OUT/$MACHINE.txt"
