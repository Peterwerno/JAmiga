#!/bin/sh
# Builds a reduced GNU Classpath 0.12 plus JAmiga's own classes into
# ./classpath-build, compiled for Java 1.4. Copy that folder to where the
# VM looks for classes (CLASSPATH, default "classes.zip,classpath/"), or
# use ./classes.zip, which is built as well.
# Only java.lang, java.io, java.util and what they reference are built,
# plus the charset coders that are loaded by name; AWT is not included yet.
# Usage: ci/classpath.sh <classpath-0.12.tar.gz>
# Needs a JDK 8 javac on PATH.
set -eu
TARBALL=$1
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
tar xzf "$TARBALL" -C "$WORK"
CP=$(echo "$WORK"/classpath-*)

# gnu/classpath/Configuration.java, configured as in README section 1.2
CFG=$CP/gnu/classpath/Configuration.java
sed -e 's/@[A-Za-z_]*@/false/g' "$CFG.in" > "$CFG"
set_cfg() { sed -i -E "s|^( *[A-Za-z]+ $1 *=).*;|\1 $2;|" "$CFG"; }
set_cfg CLASSPATH_HOME '"classpath"'
set_cfg CLASSPATH_VERSION '"0.12"'
set_cfg DEBUG false
set_cfg INIT_LOAD_LIBRARY true
set_cfg HAVE_NATIVE_GET_PROXY_CLASS false
set_cfg HAVE_NATIVE_GET_PROXY_DATA false
set_cfg HAVE_NATIVE_GENERATE_PROXY_CLASS false
set_cfg default_awt_peer_toolkit '"org.jamiga.intuition.peer.IntuiToolkit"'
set_cfg JAVA_LANG_SYSTEM_EXPLICIT_INITIALIZATION false
grep -nE "^ *[A-Za-z]+ [A-Za-z_]+ *=" "$CFG"

# Source roots: Classpath library, reference VM classes, JAmiga classes.
SP="$CP:$CP/vm/reference:$CP/external/sax:$CP/external/w3c_dom:$ROOT/classpath"
OUT=$ROOT/classpath-build
rm -rf "$OUT"; mkdir -p "$OUT"
# Start from the core packages; javac pulls in whatever they reference.
ROOTS=$(cd "$CP" && ls java/lang/*.java java/io/*.java java/util/*.java gnu/classpath/*.java gnu/java/io/encode/*.java gnu/java/io/decode/*.java 2>/dev/null | sed "s|^|$CP/|")
ROOTS="$ROOTS $(ls "$CP"/vm/reference/java/lang/*.java "$CP"/vm/reference/java/io/*.java 2>/dev/null || true)"
if [ "${WITH_AWT:-0}" = 1 ]; then
  # AWT with the Intuition peers and the AWT test programs
  ROOTS="$ROOTS $(cd "$CP" && ls java/awt/*.java java/awt/event/*.java | sed "s|^|$CP/|")"
  ROOTS="$ROOTS $(find "$ROOT/classpath/org/jamiga/intuition" -name "*.java") $(ls "$ROOT"/classpath/Test*.java)"
fi
ROOTS="$ROOTS $(find "$ROOT/classpath/org/jamiga/io" "$ROOT/classpath/org/jamiga/msg" -name "*.java") $ROOT/classpath/HelloWorld.java $ROOT/classpath/Bench.java"
javac -nowarn -source 1.4 -target 1.4 -encoding ISO-8859-1 \
  -bootclasspath "$OUT" -sourcepath "$SP" -d "$OUT" $ROOTS 2>&1 | grep -v '^Note:' | tail -40
echo "classes: $(find "$OUT" -name '*.class' | wc -l), size: $(du -sh "$OUT" | cut -f1)"
# The same classes in one uncompressed ZIP for the VM's default classpath
# (classes.zip): needs no inflater, and the classic FFS allows only 30
# characters per file name, which many class files exceed.
rm -f "$ROOT/classes.zip"
(cd "$OUT" && jar cf0M "$ROOT/classes.zip" .)
echo "classes.zip: $(du -h "$ROOT/classes.zip" | cut -f1)"
