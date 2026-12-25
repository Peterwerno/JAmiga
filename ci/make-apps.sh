#!/bin/sh
# Builds the archive with programs by other authors for a release:
# JAmiga-Apps-<version>.lha (unpacks to JAmiga/Apps, next to the archive of
# ci/make-release.sh) and JAmiga-Apps-<version>-src.zip with the sources
# of the GPL and LGPL ones. Their packages come from SourceForge.
# Usage: ci/make-apps.sh <out-dir> <dir with the JARs, see ci/make-hdf.sh>
# Needs jlha (Debian/Ubuntu: jlha-utils), python3, curl, unzip and zip.
set -eu
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
APPS=$2
ROOT=$(cd "$(dirname "$0")/.." && pwd)
VERSION=$(sed -n 's/^#define JAMIGA_VERSION_NUMBER "\(.*\)"/\1/p' "$ROOT/config.h")
ARCHIVE=JAmiga-Apps-$VERSION.lha
SOURCES=JAmiga-Apps-$VERSION-src.zip
WORK=$(mktemp -d)
D=$WORK/JAmiga/Apps
mkdir -p "$D/Licenses" "$WORK/src" "$WORK/pkg"

# The JARs that were tested, no others
(cd "$APPS" && sha256sum -c --quiet) <<'SUMS'
294e6ccfb0127fb56c083632ffbb35e860dc746e2a3ca2d7c3ac08ff98a1dbcd  jiu.jar
02464b0a6cf90fa404d0b62ebb587b96a38e118420a7adc467c1550f889fa41b  luaj.jar
5d3941a94a2fbfc6da76f4b42ccad8cdcc13dc525afe7f44a3ebdb9cadb26008  jscheme.jar
9bf1fea6c1763447ee7ea08385b3ebeb8fc2a0dbc4f468aefc8311a6d880e2f9  jtidy.jar
577db35611681577e2cdd863ac94af666cf97e7a962240163244fc304f9a7eec  hsol.jar
a27c001763a0ed1faa918ba0b0fce97a80489463541967f12d71ee3b8656c119  jeppers.jar
f3fdfd2f0afba808ca726c29e3c23056a2d2189f9d3a9a0f2a696fde71bef1c8  ecj21.jar
SUMS
for j in jiu luaj jscheme jtidy hsol jeppers ecj21; do cp "$APPS/$j.jar" "$D/"; done
cp "$ROOT"/examples/apps/hallo.* "$ROOT/examples/apps/Hallo.java" "$D/"

# directory below $WORK, file, path at SourceForge, sha256
fetch() {
  curl -fsSL --retry 3 -o "$WORK/$1/$2" "https://sourceforge.net/projects/$3/download"
  echo "$4  $WORK/$1/$2" | sha256sum -c --quiet
}
fetch src java-imaging-utilities-0.14.3.zip jiu/files/jiu/0.14.3/java-imaging-utilities-0.14.3.zip \
  fd66ce37731f5f3557a9e48e363c4dd22dd4062ae19680eab0b16a4af75c8e38
fetch src hsolitaire-0.9.tar.gz hsolitaire/files/hsolitaire/0.9/hsolitaire-0.9.tar.gz \
  6d83d1517a1ab880e0bc6a60cac8d9458af8fecc826026d9734d8253dfcd626d
fetch src jeppers.zip jeppers/files/Jeppers/JSpread/jeppers.zip \
  be58a2fb86361bbf4ba43b0ade7438651495bc601ea11fa59593a0aefd8731b3
fetch src JGrid-1.1.zip jeppers/files/JGrid/1.1/JGrid-1.1.zip \
  70c7ae280dc81bbb67a898282fa71e1a2eb4dd4fc60be4cf45a88c7da2a45893
fetch src jexpression-beta4.zip jeppers/files/Jexpression/pre1.0/jexpression-beta4.zip \
  073fc1a4f714b16f3bcf8e4c4e8ee5c78d311f4c8419f8a55e236ab79c4ef874
fetch pkg hecl.tgz hecl/files/hecl/20060105/hecl-20060105.tgz \
  6533dab4b22a7e1a0ad6a4538403667e443c0559ae95d84b7486d194358b8456
tar xzf "$WORK/pkg/hecl.tgz" -O hecl/Hecl.jar > "$D/hecl.jar"
fetch pkg jscheme.zip jscheme/files/jscheme/7.2/jscheme-7.2.zip \
  2cb41ee3985266d013766fddcf6b1559e94fa6fb8ed290cde1e69240a908fa2d
fetch pkg jtidy.zip jtidy/files/JTidy/r938/jtidy-r938-sources.zip \
  50d7d93aeb9b53f4fe3e46a685c334482f2e15da7f81c93b53aec128f1fd7aa6

# License texts, as they come with each program
L=$D/Licenses
unzip -p "$WORK/src/java-imaging-utilities-0.14.3.zip" jiu-0.14.3/LICENSE > "$L/JIU-GPL"
# HSolitaire names the GPL 2 but has no copy of it: the one of Jeppers
unzip -p "$WORK/src/jeppers.zip" jeppers/gpl.txt > "$L/HSolitaire-GPL"
unzip -p "$WORK/src/jeppers.zip" jeppers/gpl.txt > "$L/Jeppers-GPL"
unzip -p "$WORK/src/jeppers.zip" jeppers/lgpl.txt > "$L/Jeppers-LGPL"
unzip -p "$WORK/src/jeppers.zip" jeppers/LICENSE.txt > "$L/Jeppers-LICENSE"
unzip -p "$APPS/jeppers.jar" LICENSE > "$L/Jeppers-Symbole-Sun"
tar xzf "$WORK/pkg/hecl.tgz" -O hecl/LICENSE > "$L/Hecl-Apache"
tar xzf "$WORK/pkg/hecl.tgz" -O hecl/NOTICE > "$L/Hecl-NOTICE"
unzip -p "$WORK/pkg/jscheme.zip" jscheme-7.2/licenses/JScheme.txt > "$L/JScheme-zlib"
unzip -p "$WORK/pkg/jscheme.zip" jscheme-7.2/licenses/ApacheSoftwareLicense.txt > "$L/JScheme-Apache"
unzip -p "$WORK/pkg/jtidy.zip" '*LICENSE.txt' > "$L/JTidy-LICENSE"
cp "$ROOT/release/apps/LuaJ-MIT.txt" "$L/LuaJ-MIT"
cp "$ROOT/release/apps/CPL-1.0.txt" "$L/ECJ-CPL"
for f in "$L"/*; do
  [ -s "$f" ] || { echo "empty: $f" >&2; exit 1; }
  # Line ends of DOS and of the old Mac
  python3 - "$f" <<'PY'
import sys
data = open(sys.argv[1], "rb").read()
open(sys.argv[1], "wb").write(data.replace(b"\r\n", b"\n").replace(b"\r", b"\n"))
PY
done

# Start scripts, to be run in the drawer Apps ("/" is the parent drawer);
# each line: name, arguments of java, "|", default for what follows the name.
# Java itself only knows ".." for the parent drawer
SCRIPTS=""
while IFS='|' read -r line default; do
  name=${line%% *}
  printf '.KEY args/F\n.BRA {\n.KET }\n%s\n' "/java ${line#* } {args${default:+\$$default}}" > "$D/$name"
  SCRIPTS="$SCRIPTS JAmiga/Apps/$name"
done <<'LIST'
JIU -cp jiu.jar net.sourceforge.jiu.apps.jiuawt|../Programs/Galerie/Plasma.iff
HSolitaire -cp hsol.jar org.qfirst.asolitaire.Main
Jeppers -cp jeppers.jar grid.designer.SpreadsheetDesigner
LuaJ -cp luaj.jar lua|hallo.lua
JScheme -cp jscheme.jar jscheme.REPL|hallo.scm
Hecl -cp hecl.jar Hecl|hallo.hcl
ECJ -cp ecj21.jar org.eclipse.jdt.internal.compiler.batch.Main -bootclasspath /classes.zip -classpath .|Hallo.java
ECJSwing -cp ecj21.jar org.eclipse.jdt.internal.compiler.batch.Main -bootclasspath /classes.zip,/swing.zip -classpath .
JTidy -cp jtidy.jar org.w3c.tidy.Tidy|hallo.html
LIST
for f in LIESMICH README; do
  sed "s/@VERSION@/$VERSION/g; s/@ARCHIVE@/$ARCHIVE/g; s/@SOURCES@/$SOURCES/g" "$ROOT/release/apps/$f.txt" |
    iconv -f UTF-8 -t ISO-8859-1 > "$D/$f"
done

(cd "$WORK" && jlha a level2.lha JAmiga) >/dev/null
# shellcheck disable=SC2086
python3 "$ROOT/ci/lha-level0.py" "$WORK/level2.lha" "$OUT/$ARCHIVE" $SCRIPTS
(cd "$WORK/src" && zip -q -0 "$WORK/sources.zip" ./*)
mv -f "$WORK/sources.zip" "$OUT/$SOURCES"
rm -rf "${WORK:?}"
ls -l "$OUT/$ARCHIVE" "$OUT/$SOURCES"
