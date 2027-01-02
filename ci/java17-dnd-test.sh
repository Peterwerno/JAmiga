#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Drag and drop with the version for Java 17, java.awt.Robot at the mouse:
# ci/DndTest.java must print what it prints with Java 1.4 (ci/dnd-expected.txt,
# see ci/dnd-test.sh), and ci/DropTest17.java what is below. With ci/os4run
# (after ci/build-ppc.sh), or with "68k" on a 68060 in FS-UAE, which needs what
# ci/java17-68k-test.sh needs; only os4run drops icons. All parts run at once.
# CLASSES: a drawer of ci/java17-classes.sh, if that is there already.
#   ci/java17-dnd-test.sh [68k]
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
export JDK17
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS
J=$WORK/Java17 OUT=$WORK/out
mkdir -p "$J" "$OUT"
if [ -n "${CLASSES:-}" ]; then cp -rs "$(cd "$CLASSES" && pwd)/." "$J/"
else "$ROOT/ci/java17-classes.sh" "$J" || exit 1; fi
rm -rf "$J/test" "$J/java"
"$JDK17/bin/javac" -nowarn -Xlint:none -d "$J/test" "$ROOT"/ci/{DndTest,DropTest17}.java 2>/dev/null || exit 1
MODE=${1:-}
if [ "$MODE" = 68k ]; then cp "${JAVA17:-$ROOT/out/m68k-amigaos-17-fpu/java}" "$J/java" || exit 1
else cp "$ROOT/out/ppc-amigaos-17/java" "$J/java" || exit 1; fi

# <name> <screen> <class> <arguments>
part() {
  name=$1 screen=$2; shift 2
  if [ "$MODE" != 68k ]; then
    [ -f "$WORK/$name.input" ] || echo 'wait 100' > "$WORK/$name.input"
    (cd "$J" && OS4RUN_INPUT=$WORK/$name.input OS4JAVA="$J/java" PATH="$ROOT/ci/os4run/bin:$PATH" \
      timeout "${TIMEOUT:-300}" vamos -V "jam:$J" -- java -cp test "$@" 2>&1 | grep -v '^os4run: ' > "$OUT/$name.txt")
    return
  fi
  w=$WORK/$name
  mkdir -p "$w/dh0/S" "$w/dh0/Java17" "$w/out"
  cp -r "${AROS_FILES:?}"/. "$w/dh0/"
  cp -rs "$J/." "$w/dh0/Java17/"
  cat > "$w/dh0/S/Startup-Sequence" <<S
Stack 100000
FailAt 30
C:MakeDir RAM:T
C:Assign T: RAM:T
CD SYS:Java17
java -cp test $* >OUT:result.txt
Echo done >OUT:done.txt
S
  # (windows of Java 17 need a screen with true colours; a joystick would be the mouse)
  cat > "$w/a.fs-uae" <<C
[fs-uae]
amiga_model = A4000/040
cpu = 68060
uae_cpu_speed = max
kickstart_file = $AROS_FILES/../aros-rom/aros-rom.bin
kickstart_ext_file = $AROS_FILES/../aros-rom/aros-ext.bin
fast_memory = 0
zorro_iii_memory = 131072
graphics_card = uaegfx
graphics_memory = 8192
hard_drive_0 = $w/dh0
hard_drive_1 = $w/out
hard_drive_1_label = OUT
hard_drive_1_priority = -128
floppy_drive_count = 0
joystick_port_1 = none
C
  Xvfb ":$screen" -screen 0 1024x768x24 >/dev/null 2>&1 &
  xvfb=$!
  sleep 2
  (cd "$w" && HOME=$w DISPLAY=:$screen SDL_AUDIODRIVER=dummy exec fs-uae a.fs-uae >uae.log 2>&1) &
  uae=$!
  begin=$SECONDS
  while [ $((SECONDS - begin)) -lt "${TIMEOUT:-400}" ] && [ ! -f "$w/out/done.txt" ]; do sleep 1; done
  kill $uae $xvfb 2>/dev/null
  wait $uae $xvfb 2>/dev/null
  cp "$w/out/result.txt" "$OUT/$name.txt"
}

part flavors 331 DndTest flavors &
part awt 332 DndTest mouse - awt &
part swing 333 DndTest mouse - swing &
part close 334 DropTest17 close &
if [ "$MODE" != 68k ]; then
  # Two icons of the Workbench, again and again until the program has seen enough
  mkdir "$WORK/A drawer"
  echo text > "$WORK/Grüße.txt"
  for i in $(seq 60); do
    printf 'wait 50\ndrop 100 120 %s\n' "$WORK/A drawer" "$WORK/Grüße.txt"
  done > "$WORK/icons.input"
  part icons 335 DropTest17 icons 4 &
fi
wait

errors=0
# <name>, what is expected: standard input
compare() {
  if diff - "$OUT/$1.txt" > "$WORK/diff.txt"; then echo "ok    $1"
  else echo "WRONG $1"; head -40 "$WORK/diff.txt"; errors=$((errors + 1)); fi
}
# The three parts of the file: the mouse begins with "----- ", AWT and Swing have an "end" each
E="$ROOT/ci/dnd-expected.txt"
sed '/^-----/,$d' "$E" | compare flavors
sed -n '/^-----/,/^end$/p' "$E" | sed '/^end$/q' | compare awt
tac "$E" | sed '1!{/^end$/,$d}' | tac | compare swing
# (the JDK goes on dragging when the source closes: Intuition tells nobody any more then)
compare close <<T
----- nothing closes
enter, files: false, text: true
text dragged 0
end, success: true
----- the source closes
enter, files: false, text: true
exit
end, success: false
----- the target closes
enter, files: false, text: true
exit
end, success: false
done
T
if [ "$MODE" != 68k ]; then
  # (it may begin with either of the two)
  sort -u "$OUT/icons.txt" > "$OUT/sorted" && mv "$OUT/sorted" "$OUT/icons.txt"
  LC_ALL=C.UTF-8 sort -u <<T | compare icons
done
enter, files: true, text: false
file A drawer, there: true, drawer: true
file Grüße.txt, there: true, drawer: false
T
fi
echo "$errors errors"
[ $errors = 0 ]
