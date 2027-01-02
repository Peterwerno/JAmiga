#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Tests the version with Java 17 for fast 68k Amigas in FS-UAE with the ROM of
# AROS, on an A4000 with a 68060: the results must be those of the JDK.
# Needs out/m68k-amigaos-17-fpu/java (or the program in JAVA17), AROS_FILES (ci/fetch-aros-libs.sh), a JDK 17,
# fs-uae and Xvfb. Every test has an Amiga of its own, JOBS of them at a time.
#   ci/java17-68k-test.sh [test ...]
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
export JDK17 ROOT TIMEOUT=${TIMEOUT:-600}
export AROS_FILES=${AROS_FILES:?} OUT=${OUT:-$ROOT/java17-68k-out}
export WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS
"$ROOT/ci/java17-classes.sh" "$WORK/java17" || exit 1
"$JDK17/bin/javac" -encoding UTF-8 -d "$WORK/java17/test" "$ROOT"/ci/java17/*.java || exit 1
cp "${JAVA17:-$ROOT/out/m68k-amigaos-17-fpu/java}" "$WORK/java17/java" || exit 1
mkdir -p "$OUT"

one() {
  t=$1 screen=$2 w=$WORK/$1
  mkdir -p "$w/dh0/S" "$w/out" "$w/dh0/Java17"
  (cd "$WORK/java17" && "$JDK17/bin/java" -cp test "$t"; rm -f left?.txt leak.txt) > "$w/jdk.txt"
  cp -r "$AROS_FILES"/. "$w/dh0/"
  cp -rs "$WORK/java17/." "$w/dh0/Java17/"
  # The VM must not leave files open: nobody could use them until the next start
  after=
  if [ "$t" = OpenTest ]; then
    after="$(for a in "" exit; do for i in 1 2 3; do
      [ $i = 1 ] && [ -n "$a" ] && echo "java -cp test $t $a >>OUT:result.txt"
      echo "Type left$i.txt >>OUT:result.txt"; echo "Delete left$i.txt QUIET >>OUT:result.txt"
      echo "If EXISTS left$i.txt"; echo "Echo left$i.txt is still there >>OUT:result.txt"; echo EndIf
    done; done)
java -cp test.jar >>OUT:result.txt"
    for a in 1 2; do
      [ $a = 2 ] && echo "open: 3"
      printf 'written by a %s\n' stream RandomAccessFile channel
    done >> "$w/jdk.txt"
    # (options without the name of a class: a message, not silence)
    cat >> "$w/jdk.txt" <<T
Error: the name of the class is missing
Usage: java -cp test.jar ClassName
    or java -jar test.jar
(java -help shows all options)
T
  fi
  cat > "$w/dh0/S/Startup-Sequence" <<S
Stack 100000
FailAt 30
C:MakeDir RAM:T
C:Assign T: RAM:T
CD SYS:Java17
java -cp test $t >OUT:result.txt
$after
Echo done >OUT:done.txt
S
  cat > "$w/a.fs-uae" <<C
[fs-uae]
amiga_model = A4000/040
cpu = 68060
uae_cpu_speed = max
kickstart_file = $AROS_FILES/../aros-rom/aros-rom.bin
kickstart_ext_file = $AROS_FILES/../aros-rom/aros-ext.bin
# (AROS does not find Zorro III memory beside fast memory)
fast_memory = 0
zorro_iii_memory = 131072
hard_drive_0 = $w/dh0
hard_drive_1 = $w/out
hard_drive_1_label = OUT
hard_drive_1_priority = -128
floppy_drive_count = 0
joystick_port_1 = none
bsdsocket_library = 1
C
  Xvfb ":$screen" -screen 0 1024x768x24 >/dev/null 2>&1 &
  xvfb=$!
  sleep 2
  (cd "$w" && HOME=$w DISPLAY=:$screen SDL_AUDIODRIVER=dummy exec fs-uae a.fs-uae >uae.log 2>&1) &
  uae=$!
  begin=$SECONDS
  while [ $((SECONDS - begin)) -lt "$TIMEOUT" ] && [ ! -f "$w/out/done.txt" ]; do sleep 1; done
  kill $uae $xvfb 2>/dev/null
  wait $uae $xvfb 2>/dev/null
  # (the bsdsocket.library of the emulator forgets the seconds of SO_LINGER)
  sed -i 's/^options: true 0 /options: true 7 /' "$w/out/result.txt" 2>/dev/null
  cp "$w/out/result.txt" "$OUT/$t.txt" 2>/dev/null
  if [ -f "$w/out/done.txt" ] && [ -s "$w/jdk.txt" ] && cmp -s "$w/jdk.txt" "$w/out/result.txt"; then
    echo "ok    $t, $((SECONDS - begin)) s"
  else
    echo "WRONG $t, $((SECONDS - begin)) s"
    diff "$w/jdk.txt" "$w/out/result.txt" 2>&1 | head -20
    exit 1
  fi
}
export -f one

[ $# -gt 0 ] || set -- $(cd "$ROOT/ci/java17" && ls ./*.java | sed 's|^./||; s|\.java$||')
n=300
for t in "$@"; do echo "$t $((n = n + 1))"; done | xargs -P "${JOBS:-3}" -L1 bash -c 'one $0 $1'
