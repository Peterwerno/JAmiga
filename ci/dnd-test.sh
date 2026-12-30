#!/bin/sh
# Runs ci/DndTest.java (drag and drop) in FS-UAE, with tools/MouseRun.c at the
# mouse, and compares with ci/dnd-expected.txt. That is what the JDK prints too,
# except for the AWT part: under X11 "over" comes more often and some events
# in another order. Needs what ci/gui-test.sh needs, and AROS_FILES. Results go
# to dnd-out/.
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT=$ROOT/dnd-out
SCREEN=${SCREEN:-97}
rm -rf "$OUT"
mkdir -p "$OUT"
CLASSES=$(mktemp -d)
javac -nowarn -source 1.4 -target 1.4 -bootclasspath "$ROOT/classes.zip:$ROOT/swing.zip:$ROOT/extra.zip" -d "$CLASSES" "$ROOT/ci/DndTest.java" 2>/dev/null

# <screen> <name> <arguments of DndTest>
part() {
  (
  D=$1; NAME=$2; shift 2
  WORK=$(mktemp -d)
  mkdir -p "$WORK/dh0/Libs" "$WORK/dh0/S" "$WORK/dh0/out"
  cp "$ROOT/src/java" "$ROOT/build/MouseRun" "$ROOT/classes.zip" "$ROOT/swing.zip" "$ROOT/extra.zip" "$ROOT/lines.dat" "$WORK/dh0/"
  cp "$ROOT"/build/libs/*.library "$WORK/dh0/Libs/"
  cp -r "$CLASSES" "$WORK/dh0/test"
  cp -r "$AROS_FILES"/. "$WORK/dh0/"
  chmod -R u+rwX,go+rX "$WORK/dh0"
  cat > "$WORK/dh0/S/Startup-Sequence" <<S
Stack 65536
FailAt 30
CD DH0:
C:Assign LIBS: DH0:Libs
C:Assign FONTS: DH0:Fonts
C:Assign DEVS: DH0:Devs
C:Assign T: RAM:
java >DH0:out/$NAME.txt -cp DH0:test/ DndTest $*
Echo "all done" >DH0:out/done.txt
S
  # (a joystick at port 1 would be the mouse)
  sed "s/^\[fs-uae\]/&\njoystick_port_1 = none/" "$ROOT/ci/fs-uae/jamiga.fs-uae" > "$WORK/jamiga.fs-uae"
  if [ -f "$AROS_FILES/../aros-rom/aros-rom.bin" ]; then
    sed -i "s|^kickstart_file = .*|kickstart_file = $AROS_FILES/../aros-rom/aros-rom.bin\nkickstart_ext_file = $AROS_FILES/../aros-rom/aros-ext.bin|" "$WORK/jamiga.fs-uae"
  fi
  Xvfb :$D -screen 0 1024x768x24 >/dev/null 2>&1 &
  XVFB=$!
  sleep 1
  cd "$WORK"
  DISPLAY=:$D SDL_AUDIODRIVER=dummy fs-uae jamiga.fs-uae > "$OUT/$NAME-uae.log" 2>&1 &
  UAE=$!
  t=0
  while [ $t -lt "${DND_TIMEOUT:-300}" ] && [ ! -f dh0/out/done.txt ]; do
    sleep 3; t=$((t+3))
    DISPLAY=:$D import -window root "$OUT/$NAME-$(printf %03d $t).png" 2>/dev/null
  done
  kill $UAE; sleep 1; kill $XVFB
  cp "dh0/out/$NAME.txt" "$OUT/"
  cd /; rm -rf "${WORK:?}"
  )
}
part $SCREEN flavors flavors &
part $((SCREEN + 1)) awt mouse MouseRun awt &
part $((SCREEN + 2)) swing mouse MouseRun swing &
wait
rm -rf "${CLASSES:?}"
cat "$OUT/flavors.txt" "$OUT/awt.txt" "$OUT/swing.txt" > "$OUT/result.txt"
diff "$ROOT/ci/dnd-expected.txt" "$OUT/result.txt" && echo "drag and drop: ALL OK"
