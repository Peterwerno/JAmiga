#!/bin/sh
# Builds the example programs (examples/*.java) into examples/examples.jar
# and fetches the open source test programs into examples/jars/ (all as
# stored, uncompressed JARs, which is what JAmiga can read).
# Usage: ci/examples.sh   (needs classes.zip from ci/classpath.sh, a JDK 8
# javac on PATH, python3 and curl)
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT=$ROOT/examples/jars
mkdir -p "$OUT"
M2=https://repo1.maven.org/maven2
# Google's copy of Maven Central, which answers 429 (too many requests) at times
M2COPY=https://maven-central.storage.googleapis.com/maven2

# name, URL, sha256 (Maven Central)
fetch() {
  [ -f "$OUT/$1.orig" ] || curl -sSfL -o "$OUT/$1.orig" "$2" ||
    curl -sSfL -o "$OUT/$1.orig" "$M2COPY${2#"$M2"}"
  echo "$3  $OUT/$1.orig" | sha256sum -c --quiet
}
fetch scimark-2.0.jar "$M2/gov/nist/math/scimark/2.0/scimark-2.0.jar" \
  6f84f949c3167b385da1a9957ecd53fe0111b42e981e0c481be53dba0504305f
fetch junit-3.8.1.jar "$M2/junit/junit/3.8.1/junit-3.8.1.jar" \
  b58e459509e190bed737f3592bc1950485322846cf10e78ded1d065153012d70
fetch bsh-1.3.0.jar "$M2/org/beanshell/bsh/1.3.0/bsh-1.3.0.jar" \
  9b04edc75d19db54f1b4e8b5355e9364384c6cf71eb0a1b9724c159d779879f8
fetch js-1.5R4.1.jar "$M2/rhino/js/1.5R4.1/js-1.5R4.1.jar" \
  d817bcb40cfa7c237d5619421db98e0dcb9f68f863c296ac045b9134b61596fa

# Re-pack without compression
repack() {
  python3 - "$1" "$2" <<'PY'
import sys, zipfile
src, dest = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(src) as zin, zipfile.ZipFile(dest, "w", zipfile.ZIP_STORED) as zout:
    for info in zin.infolist():
        if info.is_dir():
            continue
        out = zipfile.ZipInfo(info.filename, info.date_time)
        zout.writestr(out, zin.read(info.filename))
PY
}
for j in scimark-2.0 junit-3.8.1 bsh-1.3.0 js-1.5R4.1; do
  repack "$OUT/$j.jar.orig" "$OUT/$j.jar"
done

# The example programs (Java 1.4, against JAmiga's class library)
TMP=$(mktemp -d)
# The AWT programs only when classes.zip was built with WITH_AWT=1
SRC="$ROOT/ci/SyncTest.java $ROOT/ci/ObjectTest.java $ROOT/ci/NativeTest.java $ROOT/ci/InitTest.java $ROOT/ci/BreakTest.java"
HAVE_AWT=$(python3 -c "import sys, zipfile; print(int('java/awt/Frame.class' in zipfile.ZipFile(sys.argv[1]).namelist()))" "$ROOT/classes.zip")
# Swing has a ZIP of its own
BOOT=$ROOT/classes.zip
[ "$HAVE_AWT" = 1 ] && BOOT=$BOOT:$ROOT/swing.zip
for f in "$ROOT"/examples/*.java; do
  if [ "$HAVE_AWT" = 1 ] || ! grep -q '^import javax*\.\(awt\|swing\)' "$f"; then SRC="$SRC $f"; fi
done
[ "$HAVE_AWT" = 1 ] || echo "classes.zip without AWT: AWT examples left out"
javac -nowarn -source 1.4 -target 1.4 -encoding ISO-8859-1 \
  -bootclasspath "$BOOT" -classpath "$OUT/junit-3.8.1.jar" \
  -d "$TMP" $SRC > "$TMP.log" 2>&1 || { cat "$TMP.log"; exit 1; }
grep -v '^warning\|^Note:\|^[0-9]* warning' "$TMP.log" || true
rm -f "$TMP.log"
(cd "$TMP" && python3 - "$OUT/examples.jar" <<'PY'
import os, sys, zipfile
with zipfile.ZipFile(sys.argv[1], "w", zipfile.ZIP_STORED) as z:
    for d, _, files in os.walk("."):
        for f in sorted(files):
            p = os.path.join(d, f)[2:]
            z.write(p, p)
PY
)
rm -rf "$TMP"
ls -l "$OUT"/*.jar
