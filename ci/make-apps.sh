#!/bin/sh
# Builds the archive with programs by other authors for a release:
# JAmiga-Apps-<version>.lha (unpacks to JAmiga/Apps, next to the archive of
# ci/make-release.sh) and JAmiga-Apps-<version>-src.zip with the sources
# of the GPL and LGPL ones. Their packages come from SourceForge.
# Usage: [CACHE=<dir>] ci/make-apps.sh <out-dir> <dir with the JARs>
# The JARs: those of ci/make-hdf.sh and, in the same folder, ci/more-apps.sh
# and ci/big-apps.sh.
# CACHE: a folder with files downloaded before (SourceForge limits how often)
# Needs a JDK 8, jlha (Debian/Ubuntu: jlha-utils), python3, curl, unzip and zip.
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
1132c4e5a5160b3812afd5ce3d00ea551c1e0a9f940c3ad06e00e4c0ae5c48f8  zplet.jar
f3e9eeed373f0b6a0ef14bb656231ba89a4659151c2967aca16fe45c12d15ac5  reversi.jar
8075058a911d1617cd5068bfb3679d31de8bbe53985a62c8ee008e49f21846e8  jhotdraw.jar
6242d19554b0a00bfe6acb4e1e7cec6979d615964353bbacc9bf625ce09ea55c  jta.jar
2e87fe7234968e37ac88302dfb0582775967134d5fe73fc7481d83acc45bcf4d  hsqldb.jar
ac50b62b26073885bd7ff08f182118cd66c9b307a49555c99ab17a0767b30c6f  hexedit.jar
6511e59b873ab7947c3bebb05aa8e070d749386e4e10280acaf55c610cbc047c  checksum.jar
798f2c4eaa0c8d5386a16a533c1d42a6650df98a988aff84f1bd80e05f888724  finddup.jar
8bdb9751ca5a12dee167ae1e20f2cf4ce64713e9fb545f7060e02da473c919f0  compare.jar
37084966477dff679282de42974b2077156b1bd68fad92a65d4ea94d8eb64d79  zork1.z3
3ae7d5558943e9721f3e4b273c8a7faec1a03a604e1ae4ee1cde472c21cb24ac  zork2.z3
b637a242865d059890184164ce8dec28554cc80901dcbf26c740b2d1ed0d4eb8  zork3.z3
SUMS
for j in jiu luaj jscheme jtidy hsol zplet reversi jhotdraw jta hsqldb hexedit checksum finddup compare; do cp "$APPS/$j.jar" "$D/"; done
cp "$APPS"/zork?.z3 "$D/"
# Jeppers with our corrections; their sources go into the archive of the sources
"$ROOT/ci/jeppers.sh" "$APPS/jeppers.jar" "$D/jeppers.jar"
mkdir "$WORK/src/jeppers-jamiga"
cp "$ROOT"/examples/apps/jeppers/*.java "$ROOT/ci/jeppers.sh" "$WORK/src/jeppers-jamiga/"
cp "$ROOT"/examples/apps/hallo.* "$D/"
mkdir "$D/Big"
for a in jEdit Jext FreeMind GanttProject ImageJ Pooka; do cp -r "$APPS/$a" "$D/Big/"; done

# directory below $WORK, file, path at SourceForge, sha256
# (or a whole URL)
fetch() {
  if [ -n "${CACHE:-}" ] && [ -f "$CACHE/$2" ] && echo "$4  $CACHE/$2" | sha256sum -c --quiet 2>/dev/null; then
    cp "$CACHE/$2" "$WORK/$1/$2"
    return
  fi
  case $3 in
    https:*) url=$3 ;;
    *) url=https://sourceforge.net/projects/$3/download ;;
  esac
  curl -fsSL --retry 5 --retry-delay 5 --retry-all-errors -o "$WORK/$1/$2" "$url"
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
fetch src JHotDraw.zip jhotdraw/files/JHotDraw/5.3/JHotDraw_5_3.zip \
  bf13ba03969f55b2c323ef84bad70cb7b710c249356959dc98b01782e8c7e1b0
fetch src jta25b-src.jar jta/files/Java%20Telnet_SSH/JTA%202.5b-p1/jta25b-src.jar \
  92e8b5ca9741f98ab6e0a11aa61169cc406d1a897533e2281c6b1ac0de91998a
fetch src zplet.zip zplet/files/Zplet-source/ZPlet-src-20060707/ZPlet-src-20060707.zip \
  4228391b99f67e9730b49bf6f79ceb6d71a97c1c56820c06ba564313193a1c70
fetch pkg hsqldb.zip hsqldb/files/hsqldb/hsqldb_1_7_3/hsqldb_1_7_3_3.zip \
  4b801275dfb95a8bd9adc59fbc708568c78c255558137cf7a1a717cf66720e10
RAW=https://raw.githubusercontent.com
fetch pkg gpl3.txt $RAW/kwfenske/reversi-game-java/eb6c84670d7821ace403a6e3538b9a643ffed838/LICENSE \
  3972dc9744f6499f0f9b2dbf76696f2ae7ad8af9b23dde66d6af86c9dfb36986
fetch pkg apache2.txt $RAW/kwfenske/compare-folders-java/ee8016665045c53bcbebf3435b5b3a284e045e5f/LICENSE \
  c71d239df91726fc519c6eb72d318ec65820627232b2f796219e87dcf35d0ab4
fetch pkg zork-mit.txt $RAW/historicalsource/zork1/97b7b3d68c075dd9af7da499c3e9690ada3471fd/LICENSE \
  98a96c38494df4963951e32b81ec4effebe4c8a812ab8d9e7d185d59e86fe2fc
fetch src jedit42source.tar.gz jedit/files/jedit/4.2/jedit42source.tar.gz \
  12a5037126b87ae00157b0201818fa97b777c824543e87a79b6064c1357c78b2
fetch src jext-sources-3.1.tar.gz jext/files/OldFiles/jext-sources-3.1.tar.gz \
  065abface1412e2b0c11870e9ef1d836fe9dad15e046b0df0ec7957fd1c9ba3a
fetch src freemind-src-0_7_1.tar.gz freemind/files/freemind/0.7.1/freemind-src-0_7_1.tar.gz \
  39bc7f6794c470060b4a639c014f913803059ab2e755defc9f6c886c4bdc7202
fetch src ganttproject-1.10.3-src.zip ganttproject/files/OldFiles/ganttproject-1.10.3-src.zip \
  7cd716431aee0e7cc11e08897a8e65fa257c55b8437a06092ac8e3620cc4e158
# What was left out of the large programs, and what was changed in jEdit
mkdir "$WORK/src/big-jamiga"
cp "$ROOT/ci/big-apps.sh" "$ROOT/ci/jedit-paths.py" "$WORK/src/big-jamiga/"
# Pooka with its libraries, and our changes
CACHE=${CACHE:-} "$ROOT/ci/pooka.sh" "$WORK/pkg" "$WORK/src"
# What was changed in ZPlet and Reversi: the script that makes the changes,
# and the changed source of Reversi
mkdir "$WORK/src/zplet-reversi-jamiga"
cp "$ROOT/ci/more-apps.sh" "$WORK/src/zplet-reversi-jamiga/"
unzip -q -j "$APPS/reversi.jar" Reversi2.java -d "$WORK/src/zplet-reversi-jamiga"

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
unzip -p "$WORK/src/jta25b-src.jar" jta25b/license/COPYING > "$L/Telnet-GPL"
unzip -p "$WORK/src/jta25b-src.jar" jta25b/de/mud/ssh/license.txt > "$L/Telnet-SSH"
unzip -p "$WORK/src/zplet.zip" zplet/LICENSE > "$L/ZPlet-Artistic"
unzip -p "$WORK/pkg/hsqldb.zip" hsqldb/doc/hsqldb_lic.txt hsqldb/doc/hypersonic_lic.txt > "$L/HSQLDB-BSD"
cp "$WORK/pkg/gpl3.txt" "$L/Reversi-GPL3"
cp "$WORK/pkg/apache2.txt" "$L/Fenske-Apache"
cp "$WORK/pkg/zork-mit.txt" "$L/Zork-MIT"
# JHotDraw has the LGPL 2.1 as HTML only, JAmiga has the same one as text;
# the notice of its authors is in the README
cp "$ROOT/LICENSE" "$L/JHotDraw-LGPL"
unzip -p "$WORK/src/JHotDraw.zip" JHotDraw/README.html > "$WORK/pkg/jhotdraw.html"
python3 - "$WORK/pkg/jhotdraw.html" > "$L/JHotDraw-NOTICE" <<'PY'
import html, re, sys
text = open(sys.argv[1], encoding="latin-1").read()
text = re.sub(r"\s+", " ", html.unescape(re.sub(r"<[^>]*>", " ", text)))
start = text.index("The original version of JHotDraw is copyright")
end = text.index("all copies.", start) + len("all copies.")
import textwrap
print("JHotDraw 5.3 is distributed under the LGPL, see JHotDraw-LGPL.\n")
print(textwrap.fill(text[start:end], 76))
PY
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
JTidy -cp jtidy.jar org.w3c.tidy.Tidy|hallo.html
Zork1 -cp zplet.jar russotto.zplet.ZJApp zork1.z3
Zork2 -cp zplet.jar russotto.zplet.ZJApp zork2.z3
Zork3 -cp zplet.jar russotto.zplet.ZJApp zork3.z3
ZPlet -cp zplet.jar russotto.zplet.ZJApp
Reversi -cp reversi.jar Reversi2
JHotDraw -cp jhotdraw.jar CH.ifa.draw.samples.javadraw.JavaDrawApp
Telnet -cp jta.jar de.mud.jta.Main
HSQLDB -cp hsqldb.jar org.hsqldb.util.DatabaseManager -url|jdbc:hsqldb:mem:test
HexEdit -cp hexedit.jar HexEdit2|LIESMICH
Checksum -cp checksum.jar FileChecksum3
FindDup -cp finddup.jar FindDupFiles3
Compare -cp compare.jar CompareFolders3 -b64K
LIST
# The large ones run in a drawer of their own; the screen of the user stays
while read -r name line; do
  printf '.KEY args/F\n.BRA {\n.KET }\nCD Big/%s\n///java %s {args}\nCD //\n' "$name" "$line" > "$D/$name"
  SCRIPTS="$SCRIPTS JAmiga/Apps/$name"
done < "$ROOT/release/apps/big.txt"
# NetBeans: only the guide and what starts it
"$ROOT/ci/netbeans.sh" "$D"
SCRIPTS="$SCRIPTS JAmiga/Apps/NetBeans JAmiga/Apps/NetBeansHolen"
for f in LIESMICH README; do
  sed "s/@VERSION@/$VERSION/g; s/@ARCHIVE@/$ARCHIVE/g; s/@SOURCES@/$SOURCES/g" "$ROOT/release/apps/$f.txt" |
    iconv -f UTF-8 -t ISO-8859-1 > "$D/$f"
done

# Icons (tools/icons/make.py) for the drawer, the programs with a window and the guides
cp "$ROOT/release/icons/Apps.info" "$WORK/JAmiga/"
for f in LIESMICH README; do cp "$ROOT/release/icons/Text.info" "$D/$f.info"; done
for i in "$ROOT"/release/icons/*.info; do
  p=$(basename "$i" .info)
  [ ! -f "$D/$p" ] || cp "$i" "$D/"
done

(cd "$WORK" && jlha a level2.lha JAmiga) >/dev/null
# shellcheck disable=SC2086
python3 "$ROOT/ci/lha-level0.py" "$WORK/level2.lha" "$OUT/$ARCHIVE" $SCRIPTS
(cd "$WORK/src" && zip -q -r -0 "$WORK/sources.zip" ./*)
mv -f "$WORK/sources.zip" "$OUT/$SOURCES"
rm -rf "${WORK:?}"
ls -l "$OUT/$ARCHIVE" "$OUT/$SOURCES"
