#!/bin/sh
# Builds the example programs (examples/*.java) into examples/examples.jar
# (stored, which loads a little faster) and fetches the open source test
# programs into examples/jars/, compressed as they are.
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
  # (up to round 31 there was a repacked JAR with this name)
  echo "$3  $OUT/$1" | sha256sum -c --status 2>/dev/null ||
    curl -sSfL -o "$OUT/$1" "$2" || curl -sSfL -o "$OUT/$1" "$M2COPY${2#"$M2"}"
  echo "$3  $OUT/$1" | sha256sum -c --quiet
}
fetch scimark-2.0.jar "$M2/gov/nist/math/scimark/2.0/scimark-2.0.jar" \
  6f84f949c3167b385da1a9957ecd53fe0111b42e981e0c481be53dba0504305f
fetch junit-3.8.1.jar "$M2/junit/junit/3.8.1/junit-3.8.1.jar" \
  b58e459509e190bed737f3592bc1950485322846cf10e78ded1d065153012d70
fetch bsh-1.3.0.jar "$M2/org/beanshell/bsh/1.3.0/bsh-1.3.0.jar" \
  9b04edc75d19db54f1b4e8b5355e9364384c6cf71eb0a1b9724c159d779879f8
fetch js-1.5R4.1.jar "$M2/rhino/js/1.5R4.1/js-1.5R4.1.jar" \
  d817bcb40cfa7c237d5619421db98e0dcb9f68f863c296ac045b9134b61596fa

# The example programs (Java 1.4, against JAmiga's class library)
TMP=$(mktemp -d)
# The AWT programs only when classes.zip was built with WITH_AWT=1
SRC="$ROOT/ci/SyncTest.java $ROOT/ci/ObjectTest.java $ROOT/ci/NativeTest.java $ROOT/ci/InlineTest.java $ROOT/ci/InitTest.java $ROOT/ci/TraceTest.java $ROOT/ci/RefTest.java $ROOT/ci/BreakTest.java $ROOT/ci/FieldTest.java $ROOT/ci/PathTest.java $ROOT/ci/NetTest.java $ROOT/ci/NioTest.java $ROOT/ci/CryptoTest.java $ROOT/ci/XmlTest.java $ROOT/ci/PrefsTest.java"
HAVE_AWT=$(python3 -c "import sys, zipfile; print(int('java/awt/Frame.class' in zipfile.ZipFile(sys.argv[1]).namelist()))" "$ROOT/classes.zip")
# Swing has a ZIP of its own, and so have XML, preferences and a few more
BOOT=$ROOT/classes.zip:$ROOT/extra.zip
[ "$HAVE_AWT" = 1 ] && BOOT=$BOOT:$ROOT/swing.zip
SRC="$SRC $ROOT/ci/SoundTest.java $ROOT/ci/MidiTest.java $ROOT/ci/FloatTest.java"
# java.beans and pictures need AWT, and java.rmi is tested with them
[ "$HAVE_AWT" = 1 ] && SRC="$SRC $ROOT/ci/ExtraTest.java $ROOT/ci/ImageIOTest.java $ROOT/ci/RmiTest.java $ROOT/ci/PrintTest.java $ROOT/ci/RobotTest.java $ROOT/ci/InnerClassTest.java"
[ "$HAVE_AWT" = 1 ] && SRC="$SRC $ROOT/ci/Test14.java $ROOT/ci/ArrayStoreTest.java $ROOT/ci/EncodingTest.java $ROOT/ci/UrlTest.java $ROOT/ci/ZoneTest.java $ROOT/ci/ThreadTest.java"
for f in "$ROOT"/examples/*.java; do
  if [ "$HAVE_AWT" = 1 ] || ! grep -q '^import javax*\.\(awt\|swing\)\|^public class .* extends Mandelbrot' "$f"; then SRC="$SRC $f"; fi
done
[ "$HAVE_AWT" = 1 ] || echo "classes.zip without AWT: AWT examples left out"
javac -nowarn -source 1.4 -target 1.4 -encoding ISO-8859-1 \
  -bootclasspath "$BOOT" -classpath "$OUT/junit-3.8.1.jar" \
  -d "$TMP" $SRC > "$TMP.log" 2>&1 || { cat "$TMP.log"; exit 1; }
grep -v '^warning\|^Note:\|^[0-9]* warning' "$TMP.log" || true
rm -f "$TMP.log"
# The texts of the example programs in all languages
python3 "$ROOT/ci/texte.py" "$TMP"
# What "NioTest check" compares with
(cd "$TMP" && java -cp . NioTest > NioTest.txt && tail -1 NioTest.txt | grep -q ', 0 failed$')
# What "CryptoTest compare" compares with
(cd "$TMP" && java -Djdk.crypto.KeyAgreement.legacyKDF=true -cp . CryptoTest > CryptoTest.txt && tail -1 CryptoTest.txt | grep -q '^DONE$')
[ "$HAVE_AWT" = 0 ] || (cd "$TMP" && java -Djava.awt.headless=true -cp . ImageIOTest > ImageIOTest.txt && tail -1 ImageIOTest.txt | grep -q '^DONE$')
[ "$HAVE_AWT" = 0 ] || (cd "$TMP" && java -cp . RmiTest > RmiTest.txt && tail -1 RmiTest.txt | grep -q '^DONE$')
[ "$HAVE_AWT" = 0 ] || (cd "$TMP" && java -Djava.awt.headless=true -Djavax.accessibility.assistive_technologies= -cp . PrintTest > PrintTest.txt && tail -1 PrintTest.txt | grep -q '^OWN$')
# What Test14 compares with
[ "$HAVE_AWT" = 0 ] || (cd "$TMP" && java -XX:-OmitStackTraceInFastThrow -Dfile.encoding=ISO-8859-1 -cp . Test14 jdk . && cp "$ROOT/ci/zones.txt" .)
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
