#!/bin/sh
# Runs HelloWorld, TestThreads, ci/SyncTest, ci/ObjectTest, ci/InitTest, ci/RefTest, ci/ThreadTest, ci/BreakTest (Ctrl-C),
# ci/ImageTest, ci/AnimTest, ci/RobotTest, ci/ResizeTest, ci/KeyTest, ci/TreeTableTest, ci/OldEventTest, ci/HtmlTest, ci/NetTest, ci/ExecTest, ci/PrefsTest, ci/ExtraTest, ci/SerialTest (fonts) and TestFrame in FS-UAE (built-in AROS ROM) under Xvfb
# and takes screenshots. Expects src/java, build/libs
# and classes.zip, swing.zip, extra.zip (from ci/classpath.sh with WITH_AWT=1). Results go to gui-out/.
# CPU=68030, 68040 or 68060: with that processor, results in gui-out-<CPU>/ (see ci/fs-uae/cpu.sh).
# ci/NioTest runs after NetTest, ci/ImageIOTest after ImageTest.
# PART=vm or PART=windows: only that half (see ci/fs-uae/Startup-Sequence), so that CI can run both at the same time.
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
OUT=$ROOT/gui-out${CPU:+-$CPU}
SCREEN=${SCREEN:-99}
mkdir -p "$OUT" "$WORK/dh0/Libs" "$WORK/dh0/S" "$WORK/dh0/out"
cp "$ROOT/src/java" "$WORK/dh0/java"
cp "$ROOT/build/BreakRun" "$WORK/dh0/"
cp "$ROOT"/build/libs/*.library "$WORK/dh0/Libs/"
# Classes from the stored ZIP (the VM default classpath, see src/zipfile.h)
cp "$ROOT/classes.zip" "$ROOT/swing.zip" "$ROOT/extra.zip" "$ROOT/lines.dat" "$WORK/dh0/"
awk -v part="${PART:-}" '/^; PART /{skip = part != "" && $3 != "all" && $3 != part} !skip' "$ROOT/ci/fs-uae/Startup-Sequence" > "$WORK/dh0/S/Startup-Sequence"
# Disk libraries and fonts from AROS (see ci/fetch-aros-libs.sh)
[ -n "${AROS_FILES:-}" ] && cp -r "$AROS_FILES"/. "$WORK/dh0/"
chmod -R u+rwX,go+rX "$WORK/dh0"
echo "Peter" > "$WORK/dh0/in.txt"
# Several threads on the same locks: only possible here, vamos has no processes
mkdir -p "$WORK/dh0/test"
javac -nowarn -source 1.4 -target 1.4 -bootclasspath "$ROOT/classes.zip:$ROOT/swing.zip:$ROOT/extra.zip" -d "$WORK/dh0/test" "$ROOT/ci/SyncTest.java" "$ROOT/ci/ObjectTest.java" "$ROOT/ci/ImageTest.java" "$ROOT/ci/AnimTest.java" "$ROOT/ci/RobotTest.java" "$ROOT/ci/ResizeTest.java" \
  "$ROOT/ci/InitTest.java" "$ROOT/ci/RefTest.java" "$ROOT/ci/ThreadTest.java" "$ROOT/ci/BreakTest.java" "$ROOT/ci/KeyTest.java" "$ROOT/ci/TreeTableTest.java" "$ROOT/ci/OldEventTest.java" "$ROOT/ci/HtmlTest.java" "$ROOT/ci/NetTest.java" "$ROOT/ci/ExecTest.java" "$ROOT/ci/PrefsTest.java" "$ROOT/ci/ExtraTest.java" "$ROOT/ci/SerialTest.java"
# Must print the same as with the JDK (the emulator lends its bsdsocket.library)
java -cp "$WORK/dh0/test" NetTest > "$OUT/net-jdk.txt"
javac -nowarn -source 1.4 -target 1.4 -bootclasspath "$ROOT/classes.zip:$ROOT/extra.zip" -d "$WORK/dh0/test" "$ROOT/ci/NioTest.java"
javac -nowarn -source 1.4 -target 1.4 -bootclasspath "$ROOT/classes.zip:$ROOT/extra.zip" -d "$WORK/dh0/test" "$ROOT/ci/ImageIOTest.java"
java -Djava.awt.headless=true -cp "$WORK/dh0/test" ImageIOTest > "$WORK/dh0/test/ImageIOTest.txt"
(cd "$WORK" && java -cp dh0/test NioTest > "$OUT/nio-jdk.txt")
java -cp "$WORK/dh0/test" ExtraTest > "$OUT/extra-jdk.txt"
(java -Djava.util.prefs.userRoot="$WORK" -cp "$WORK/dh0/test" PrefsTest; java -Djava.util.prefs.userRoot="$WORK" -cp "$WORK/dh0/test" PrefsTest events) > "$OUT/prefs-jdk.txt" 2>/dev/null
mkdir -p "$WORK/dh0/bilder"
cp "$ROOT"/examples/bilder/* "$WORK/dh0/bilder/"
# (a joystick at port 1 would be the mouse, which RobotTest needs)
sed "s/^\[fs-uae\]/&\njoystick_port_1 = none/" "$ROOT/ci/fs-uae/jamiga.fs-uae" > "$WORK/jamiga.fs-uae"
if [ -n "${AROS_FILES:-}" ] && [ -f "$AROS_FILES/../aros-rom/aros-rom.bin" ]; then
  sed -i "s|^kickstart_file = .*|kickstart_file = $AROS_FILES/../aros-rom/aros-rom.bin\nkickstart_ext_file = $AROS_FILES/../aros-rom/aros-ext.bin|" "$WORK/jamiga.fs-uae"
fi

[ -z "${CPU:-}" ] || "$ROOT/ci/fs-uae/cpu.sh" "$CPU" "$WORK/jamiga.fs-uae"

Xvfb :$SCREEN -screen 0 1024x768x24 >/dev/null 2>&1 &
XVFB=$!
sleep 2
(cd "$WORK" && DISPLAY=:$SCREEN SDL_AUDIODRIVER=dummy fs-uae jamiga.fs-uae >"$OUT/fs-uae.log" 2>&1) &
UAE=$!

# Screenshot every 5 s until the test is done (max ${GUI_TIMEOUT:-600} s)
t=0
while [ $t -lt "${GUI_TIMEOUT:-600}" ]; do
  sleep 5; t=$((t+5))
  DISPLAY=:$SCREEN import -window root "$OUT/shot-$(printf %03d $t).png" 2>/dev/null
  [ -f "$WORK/dh0/out/done.txt" ] && break
done
kill $UAE 2>/dev/null; sleep 1; kill $XVFB 2>/dev/null
cp "$WORK"/dh0/out/* "$OUT/" 2>/dev/null
for f in boot version hello threads sync objects init refs stop break net exec extra prefs serial image imageio anim robot resize keys treetable oldevents html frame avail status done; do
  [ -n "${PART:-}" ] && [ ! -f "$OUT/$f.txt" ] && ! grep -q "out/$f.txt" "$WORK/dh0/S/Startup-Sequence" && continue
  echo "----- $f.txt"; cat "$OUT/$f.txt" 2>/dev/null || echo "(missing)"
done
[ "${PART:-vm}" = vm ] && { echo "----- nio.txt (what differs from the JDK)"; diff "$OUT/nio-jdk.txt" "$OUT/nio.txt" && echo "nothing"; }
echo "----- fs-uae.log (tail)"; tail -15 "$OUT/fs-uae.log"
