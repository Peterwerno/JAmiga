#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Builds the release archives of the version with Java 17:
# JAmiga-<version>-<68k|AmigaOS4|MorphOS>.lha, each with one drawer
# (JAmiga-17-68k or JAmiga-17-ppc), and JAmiga-<version>-openjdk-src.zip, the
# source of the modules in lib/modules, which the GPL asks for.
# Needs the programs of ci/build-ppc.sh and m68k/Makefile (java with and
# without FPU=1, javac), a JDK 17 with its packages openjdk-17-source and
# openjdk-17-demo (fetched with apt-get unless DEBS has the .deb files),
# jlha (jlha-utils), zip and python3.
#   ci/make-release17.sh OUT [68k] [AmigaOS4] [MorphOS] [src]
set -eu
export JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
shift
[ $# -gt 0 ] || set -- 68k AmigaOS4 MorphOS src
VERSION=$(sed -n 's/^#define JAMIGA_VERSION_NUMBER "\(.*\)"/\1/p' "$ROOT/config.h")
WORK=$(mktemp -d)
trap 'rm -rf "${WORK:?}"' EXIT
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS
ALL=$WORK/all
mkdir -p "$ALL/Programs" "$ALL/Demos" "$WORK/deb" "$WORK/new"

# ecj.jar without its signature: checking that takes a 68060 a minute
ECJ_SHA=07e034c44a019c0c6394a06ee7b5c344e5518f6083c0fd046f2d8fd16a6760e2
ECJ=${ECJ:-$WORK/ecj.jar}
[ -f "$ECJ" ] || curl -sSfL --retry 3 -o "$ECJ" https://maven-central.storage.googleapis.com/maven2/org/eclipse/jdt/ecj/3.32.0/ecj-3.32.0.jar
echo "$ECJ_SHA  $ECJ" | sha256sum -c --quiet
cp "$ECJ" "$ALL/ecj.jar"
zip -qd "$ALL/ecj.jar" 'META-INF/ECLIPSE_*'

# The packages must be of the same version as the JDK, whose modules we take
if [ -n "${DEBS:-}" ]; then cp "$DEBS"/openjdk-17-source_*.deb "$DEBS"/openjdk-17-demo_*.deb "$WORK/deb"
else (cd "$WORK/deb" && apt-get download openjdk-17-source openjdk-17-demo >/dev/null 2>&1); fi
JAVA=$("$JDK17/bin/java" --version | sed -n '2s/.*build \([0-9.]*\).*/\1/p')
for d in "$WORK"/deb/*.deb; do
  case $(dpkg-deb -f "$d" Version) in "$JAVA"*) ;; *) echo "$d is not of Java $JAVA" >&2; exit 1;; esac
  dpkg-deb -x "$d" "$WORK/deb/x"
done

KEEP_LWAWT=$WORK/lwawt "$ROOT/ci/java17-classes.sh" "$ALL"
mv "$ALL/licence" "$ALL/Licenses"
sh "$ROOT/ci/java17-report.sh" "$ALL/Testlauf17.jar"
mkdir "$ALL/Licenses/JAmiga" "$ALL/Licenses/ecj"
cp "$ROOT/LICENSE" "$ALL/Licenses/JAmiga/LGPL"
unzip -qjo "$ECJ" about.html -d "$ALL/Licenses/ecj"
# The demos with their source, where the licence is
for p in SwingSet2 J2Ddemo Notepad Metalworks; do
  d=$(find "$WORK/deb/x" -type d -path "*/demo/jfc/$p")
  mkdir "$WORK/$p"
  (cd "$WORK/$p" && unzip -qo "$d/$p.jar" && unzip -qo "$d/src.zip" && cp "$d/README.txt" .)
  "$JDK17/bin/jar" cfm "$ALL/Demos/$p.jar" "$WORK/$p/META-INF/MANIFEST.MF" -C "$WORK/$p" .
done
# The examples: class files and source (ISO-8859-1, as on the Amiga)
"$JDK17/bin/javac" -nowarn -encoding UTF-8 --release 17 -d "$ALL/Programs" "$ROOT"/examples/java17/*.java
rm "$ALL/Programs"/Selbst17*.class	# for javac on the Amiga
"$JDK17/bin/javac" -nowarn -Xlint:-options -encoding UTF-8 --release 8 -d "$ALL/Programs" "$ROOT"/examples/Mandelbrot.java "$ROOT"/examples/MandelbrotFPU.java
for f in "$ROOT"/examples/java17/*.java "$ROOT"/examples/Mandelbrot.java "$ROOT"/examples/MandelbrotFPU.java; do
  iconv -f UTF-8 -t ISO-8859-1 "$f" > "$ALL/Programs/$(basename "$f")"
done
# Those of JAmiga 1.4 with their start scripts
"$ROOT/ci/programs17.sh" "$ALL/Programs"
# Names of more than 30 characters do not fit into the old file systems
long=$(find "$ALL" | awk -F/ 'length($NF) > 30')
[ -z "$long" ] || { echo "names too long: $long" >&2; exit 1; }

pack() {
  case $1 in
    68k) drawer=JAmiga-17-68k bin=$ROOT/out/m68k-amigaos-17 ;;
    AmigaOS4) drawer=JAmiga-17-ppc bin=$ROOT/out/ppc-amigaos-17 ;;
    MorphOS) drawer=JAmiga-17-ppc bin=$ROOT/out/ppc-morphos-17 ;;
  esac
  w=$WORK/pack-$1 name=JAmiga-$VERSION-$1.lha
  mkdir "$w"
  cp -rl "$ALL" "$w/$drawer"
  cp "$bin/javac" "$w/$drawer/javac"
  if [ "$1" = 68k ]; then
    cp "$bin-fpu/java" "$w/$drawer/java"
    cp "$bin/java" "$w/$drawer/java.nofpu"
  else cp "$bin/java" "$w/$drawer/java"; fi
  for f in LIESMICH README; do
    sed "s/@VERSION@/$VERSION/g; s/@DRAWER@/$drawer/g; s/@JAVA@/$JAVA/g" "$ROOT/release/java17/$f.txt" | iconv -f UTF-8 -t ISO-8859-1 > "$w/$drawer/$f"
    cp "$ROOT/release/icons/Text.info" "$w/$drawer/$f.info"
  done
  cp "$ROOT/release/icons/JAmiga.info" "$w/$drawer.info"
  cp "$ROOT/release/icons/Programs.info" "$w/$drawer/"
  (cd "$w" && jlha a level2.lha "$drawer" "$drawer.info") > /dev/null
  # (the start scripts get the script bit)
  python3 "$ROOT/ci/lha-level0.py" "$w/level2.lha" "$OUT/$name" $(cd "$w" && grep -sl -d skip '^\.KEY ' "$drawer"/Programs/*)
}
sources() {
  # lib/src.zip of the JDK, only our modules, and the files for java.desktop
  mkdir "$WORK/src"
  (cd "$WORK/src" && unzip -q "$(find "$WORK/deb/x" -name src.zip -path '*/lib/*' -o -name src.zip -path '*openjdk-17/src.zip' | head -1)" \
    $(sed -n 's/^MODULES="\(.*\)"/\1/p' "$ALL/release" | tr ' ' '\n' | sed 's|$|/*|'))
  mkdir "$WORK/src/JAmiga-java.desktop"
  cp -r "$ROOT/java17/desktop/." "$WORK/src/JAmiga-java.desktop/"
  cp -r "$WORK/lwawt/." "$WORK/src/JAmiga-java.desktop/"
  cp -r "$WORK/src/JAmiga-java.desktop/java.xml" "$WORK/src/JAmiga-java.desktop/java.prefs" "$WORK/src/JAmiga-java.desktop/java.base" "$WORK/src/"	# (the changed classes)
  rm -r "${WORK:?}/src/JAmiga-java.desktop/java.xml" "${WORK:?}/src/JAmiga-java.desktop/java.prefs" "${WORK:?}/src/JAmiga-java.desktop/java.base"
  cp -r "$ROOT/java17/base/." "$WORK/src/java.base/"
  cp "$ROOT/ci/java17-classes.sh" "$ROOT/ci/java17-nohashes.py" "$ROOT/ci/java17-provides.py" "$ROOT/java17/order.txt" "$WORK/src/JAmiga-java.desktop/"
  cp "$ALL/Licenses/java.base/LICENSE" "$ALL/Licenses/java.base/ASSEMBLY_EXCEPTION" "$WORK/src/"
  rm -f "$OUT/JAmiga-$VERSION-openjdk-src.zip"
  (cd "$WORK/src" && zip -qr9 "$OUT/JAmiga-$VERSION-openjdk-src.zip" .)
}
pids=
for s in "$@"; do
  if [ "$s" = src ]; then sources & else pack "$s" & fi
  pids="$pids $!"
done
for p in $pids; do wait "$p"; done
ls -l "$OUT"
