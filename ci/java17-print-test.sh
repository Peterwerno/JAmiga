#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Printing with the version for Java 17: ci/PrintTest.java must give the formats
# and attributes of the JDK, and the PDF and PostScript files of
# ci/PrintTest17.java must have the text that it prints (read with pdftotext
# and Ghostscript). With ci/os4run (after ci/build-ppc.sh), or with "68k" on a
# 68060 in FS-UAE, which needs what ci/java17-68k-test.sh needs.
# CLASSES: a drawer of ci/java17-classes.sh, if that is there already.
#   ci/java17-print-test.sh [68k]
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
export JDK17
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS
J=$WORK/dh0/Java17 OUT=$WORK/out
mkdir -p "$J" "$OUT" "$WORK/dh0/S"
if [ -n "${CLASSES:-}" ]; then cp -rs "$(cd "$CLASSES" && pwd)/." "$J/"
else "$ROOT/ci/java17-classes.sh" "$J" || exit 1; fi
rm -rf "$J/test" "$J/java"
"$JDK17/bin/javac" -nowarn -Xlint:none -d "$J/test" "$ROOT"/ci/{PrintTest,PrintTest17}.java 2>/dev/null || exit 1
"$JDK17/bin/java" -Djava.awt.headless=true -cp "$J/test" PrintTest > "$WORK/jdk.txt"
tail -1 "$WORK/jdk.txt" | grep -q '^OWN$' || exit 1
mv "$WORK/jdk.txt" "$J/test/PrintTest.txt"

if [ "${1:-}" = 68k ]; then
  cp -r "${AROS_FILES:?}"/. "$WORK/dh0/"
  cp "${JAVA17:-$ROOT/out/m68k-amigaos-17-fpu/java}" "$J/java" || exit 1
  cat > "$WORK/dh0/S/Startup-Sequence" <<S
Stack 100000
FailAt 30
C:MakeDir RAM:T
C:Assign T: RAM:T
CD SYS:Java17
java -cp test PrintTest compare >OUT:compare.txt
java -cp test PrintTest17 OUT:p.pdf OUT:p.ps >OUT:files.txt
Echo done >OUT:done.txt
S
  # (windows of Java 17 need a screen with true colours)
  cat > "$WORK/a.fs-uae" <<C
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
hard_drive_0 = $WORK/dh0
hard_drive_1 = $OUT
hard_drive_1_label = OUT
hard_drive_1_priority = -128
floppy_drive_count = 0
joystick_port_1 = none
C
  Xvfb :321 -screen 0 1024x768x24 >/dev/null 2>&1 &
  xvfb=$!
  sleep 2
  (cd "$WORK" && HOME=$WORK DISPLAY=:321 SDL_AUDIODRIVER=dummy exec fs-uae a.fs-uae >uae.log 2>&1) &
  uae=$!
  begin=$SECONDS
  while [ $((SECONDS - begin)) -lt "${TIMEOUT:-300}" ] && [ ! -f "$OUT/done.txt" ]; do sleep 1; done
  kill $uae $xvfb 2>/dev/null
  wait $uae $xvfb 2>/dev/null
else
  cp "$ROOT/out/ppc-amigaos-17/java" "$J/java" || exit 1
  run() { (cd "$J" && OS4JAVA="$J/java" PATH="$ROOT/ci/os4run/bin:$PATH" timeout 120 vamos -V "jam:$J" -- java -cp test "$@" 2>&1); }
  run PrintTest compare > "$OUT/compare.txt" &
  # (a file with input gives it a screen)
  echo 'wait 100' > "$WORK/input"
  OS4RUN_INPUT=$WORK/input run PrintTest17 p.pdf p.ps > "$OUT/files.txt" &
  wait
  mv "$J"/p.* "$OUT/"
fi

errors=0
if grep -q '^ALL OK' "$OUT/compare.txt"; then echo "ok    PrintTest"
else echo "WRONG PrintTest"; grep -v '^ok ' "$OUT/compare.txt" | head -20; errors=1; fi
pdftotext -layout "$OUT/p.pdf" "$OUT/pdf.txt"
gs -q -sDEVICE=txtwrite -o "$OUT/ps.txt" "$OUT/p.ps" > /dev/null 2>&1
for f in pdf ps; do
  for t in 'Grüße € Łódź' 'Ελληνικά Русский' 'bold and plain' turned Knopf Schild Haken Zelle 4711; do
    grep -qs "$t" "$OUT/$f.txt" && continue
    echo "WRONG $f: no $t"; errors=$((errors + 1))
  done
done
[ $errors = 0 ] && echo "ok    the text of PDF and PostScript" || cat "$OUT/files.txt"
echo "$errors errors"
[ $errors = 0 ]
