#!/bin/sh
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Builds JAmiga-NetBeans-<version>.lha with the drawer NetBeans-29, which fetches
# NetBeans 29 for Java 17 (release/netbeans29; NetBeans itself is not in it).
# Needs a JDK 17, jlha (jlha-utils) and python3.
#   ci/make-netbeans29.sh <out-dir> [index.zip of ci/netbeans29-index.sh]
set -eu
JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SRC=$ROOT/release/netbeans29
VERSION=$(sed -n 's/^#define JAMIGA_VERSION_NUMBER "\(.*\)"/\1/p' "$ROOT/config.h")
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS || true
WORK=$(mktemp -d)
trap 'rm -rf "${WORK:?}"' EXIT
D=$WORK/NetBeans-29
mkdir -p "$D" "$WORK/classes"
"$JDK17/bin/javac" --release 17 -encoding UTF-8 -d "$WORK/classes" "$SRC"/*.java
cp "$SRC/parts.txt" "$WORK/classes"
"$JDK17/bin/jar" cfm "$D/start.jar" "$SRC/manifest.txt" -C "$WORK/classes" .
[ -z "${2:-}" ] || cp "$2" "$D/index.zip"
cp "$SRC/Start" "$SRC/NetBeansHolen" "$D"
sed "s/@VERSION@/$VERSION/g" "$SRC/NetBeans.txt" | iconv -f UTF-8 -t ISO-8859-1 > "$D/NetBeans.txt"
cp "$ROOT/release/icons/NetBeans29.info" "$D/Start.info"
cp "$ROOT/release/icons/NetBeans29.info" "$D/NetBeansHolen.info"
cp "$ROOT/release/icons/Text.info" "$D/NetBeans.txt.info"
cp "$ROOT/release/icons/JAmiga.info" "$D.info"
chmod -R u+rwX,go+rX "$D"
(cd "$WORK" && jlha a level2.lha NetBeans-29 NetBeans-29.info) >/dev/null
python3 "$ROOT/ci/lha-level0.py" "$WORK/level2.lha" "$OUT/JAmiga-NetBeans-$VERSION.lha" NetBeans-29/Start NetBeans-29/NetBeansHolen
ls -l "$OUT/JAmiga-NetBeans-$VERSION.lha"
