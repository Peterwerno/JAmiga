#!/bin/sh
# Builds a bootable hard disk image (FFS, no RDB) with JAmiga for emulators
# such as vAmiga or FS-UAE with the free AROS kickstart (aros-rom.bin and
# aros-ext.bin, see ci/fetch-aros-libs.sh). C: and the disk libraries come
# from AROS too.
# Expects src/java, build/libs and classes.zip (ci/classpath.sh).
# Usage: ci/make-hdf.sh <out.hdf> [<aros-files dir with C, Libs, Fonts>]
# Needs xdftool (pip3 install amitools).
set -eu
OUTHDF=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
AROS=${2:-}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
D=$WORK/root
mkdir -p "$D/S" "$D/Libs" "$D/Fonts"
cp "$ROOT/src/java" "$D/java"
cp "$ROOT"/build/libs/*.library "$D/Libs/"
cp "$ROOT/classes.zip" "$D/classes.zip"
# Example and test programs (ci/examples.sh), if built
if [ -f "$ROOT/examples/jars/examples.jar" ]; then
  mkdir -p "$D/Programs"
  cp "$ROOT"/examples/jars/*.jar "$ROOT"/examples/hallo.bsh "$ROOT"/examples/hallo.js "$D/Programs/"
  cp "$ROOT/examples/README.md" "$D/Programs/README"
  cp "$ROOT/LICENSE" "$D/Programs/lizenz.txt"
fi
if [ -n "$AROS" ]; then
  cp -r "$AROS/C" "$D/"
  cp "$AROS"/Libs/* "$D/Libs/"
  # FFS allows 30 characters per name
  for f in "$AROS"/Fonts/*; do
    n=$(basename "$f"); [ ${#n} -le 30 ] && cp -r "$f" "$D/Fonts/"
  done
fi
cat > "$D/S/Startup-Sequence" <<'SEQ'
Stack 65536
FailAt 30
CD SYS:
C:Assign LIBS: SYS:Libs
C:Assign FONTS: SYS:Fonts
Echo "JAmiga - Java for Amiga"
Echo "Try: java -version, java HelloWorld, java TestFrame, java TestGraphics"
If EXISTS SYS:Programs
  Echo "Example programs: see SYS:Programs/README (Type SYS:Programs/README)"
EndIf
SEQ
SIZE=$(du -sm "$D" | cut -f1)
rm -f "$OUTHDF"
xdftool "$OUTHDF" create size=$((SIZE + 8))Mi + format JAmiga ffs >/dev/null
(cd "$D" && find . -mindepth 1 -type d | sed 's|^\./||' | sort | while IFS= read -r d; do
  xdftool "$OUTHDF" makedir "$d" >/dev/null; done)
(cd "$D" && find . -type f | sed 's|^\./||' | while IFS= read -r f; do
  xdftool "$OUTHDF" write "$f" "$f" >/dev/null; done)
rm -rf "$WORK"
echo "$OUTHDF: $(du -h "$OUTHDF" | cut -f1)"
