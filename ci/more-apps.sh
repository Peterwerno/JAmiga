#!/bin/sh
# Fetches more programs by other authors for the drawer Apps and puts their
# JARs into a folder, for APPS=<dir> ci/make-hdf.sh. Two are compiled here:
# ZPlet (no JAR for Java 1.4) and Reversi (colours and width for the
# Workbench screen; the sources with these changes are in the JAR).
# Usage: [CACHE=<dir>] ci/more-apps.sh <dir>
# CACHE: a folder with files downloaded before (SourceForge limits how often)
# Expects classes.zip, swing.zip and extra.zip (ci/classpath.sh, WITH_AWT=1).
# Needs a JDK 8 on PATH, curl, unzip and python3.
set -eu
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
cd "$WORK"

fetch() { # file, sha256, URL
  if [ -n "${CACHE:-}" ] && [ -f "$CACHE/$1" ] && echo "$2  $CACHE/$1" | sha256sum -c --quiet 2>/dev/null; then
    cp "$CACHE/$1" .
    return
  fi
  curl -fsSL --retry 5 --retry-delay 5 --retry-all-errors -o "$1" "$3"
  echo "$2  $1" | sha256sum -c --quiet
}
RAW=https://raw.githubusercontent.com
SF=https://sourceforge.net/projects

# Keith Fenske, Apache 2.0 or GPL: made for Java 1.4
fetch hexedit.jar ac50b62b26073885bd7ff08f182118cd66c9b307a49555c99ab17a0767b30c6f $RAW/kwfenske/hex-file-editor-java/42f0f00f2e81d4235d7ce98439004b11f16c2ae4/HexEdit2.jar
fetch checksum.jar 6511e59b873ab7947c3bebb05aa8e070d749386e4e10280acaf55c610cbc047c $RAW/kwfenske/file-checksum-java/438c297c1b3d2a165e88064bb7330fa594cf4198/FileChecksum3.jar
fetch finddup.jar 798f2c4eaa0c8d5386a16a533c1d42a6650df98a988aff84f1bd80e05f888724 $RAW/kwfenske/find-duplicate-files-java/2c5c125789a07ba192b5f44e763a686eb38a1212/FindDupFiles3.jar
fetch compare.jar 8bdb9751ca5a12dee167ae1e20f2cf4ce64713e9fb545f7060e02da473c919f0 $RAW/kwfenske/compare-folders-java/ee8016665045c53bcbebf3435b5b3a284e045e5f/CompareFolders3.jar
fetch Reversi2.java d58f13de7a3c9ca81fc81020c5151ecc2dce26d03f27c8542555008e5dbaa3d4 $RAW/kwfenske/reversi-game-java/eb6c84670d7821ace403a6e3538b9a643ffed838/Reversi2.java
# The three Zork games by Infocom, MIT
fetch zork1.z3 37084966477dff679282de42974b2077156b1bd68fad92a65d4ea94d8eb64d79 $RAW/historicalsource/zork1/97b7b3d68c075dd9af7da499c3e9690ada3471fd/COMPILED/zork1.z3
fetch zork2.z3 3ae7d5558943e9721f3e4b273c8a7faec1a03a604e1ae4ee1cde472c21cb24ac $RAW/historicalsource/zork2/3da9661098809788a99cef00f00c865c6c204f96/COMPILED/zork2.z3
fetch zork3.z3 b637a242865d059890184164ce8dec28554cc80901dcbf26c740b2d1ed0d4eb8 $RAW/historicalsource/zork3/3ec9ed412b5f3cafe65d83c727d07db1fe4a86a8/COMPILED/zork3.z3
# Telnet (GPL), drawing (LGPL), database (BSD), Z-machine (Artistic License)
fetch jta.jar 6242d19554b0a00bfe6acb4e1e7cec6979d615964353bbacc9bf625ce09ea55c "$SF/jta/files/Java%20Telnet_SSH/JTA%202.5b-p1/jta25b.jar/download"
fetch JHotDraw.zip bf13ba03969f55b2c323ef84bad70cb7b710c249356959dc98b01782e8c7e1b0 $SF/jhotdraw/files/JHotDraw/5.3/JHotDraw_5_3.zip/download
unzip -q -j JHotDraw.zip JHotDraw/jhotdraw.jar
fetch hsqldb.jar 2e87fe7234968e37ac88302dfb0582775967134d5fe73fc7481d83acc45bcf4d https://maven-central.storage.googleapis.com/maven2/hsqldb/hsqldb/1.7.3.0/hsqldb-1.7.3.0.jar
fetch zplet.zip 4228391b99f67e9730b49bf6f79ceb6d71a97c1c56820c06ba564313193a1c70 $SF/zplet/files/Zplet-source/ZPlet-src-20060707/ZPlet-src-20060707.zip/download

compile() { # target dir, sources ...
  mkdir "$1"
  dir=$1
  shift
  javac -nowarn -source 1.4 -target 1.4 -encoding ISO-8859-1 -d "$dir" \
    -bootclasspath "$ROOT/classes.zip:$ROOT/swing.zip:$ROOT/extra.zip" "$@" 2> log || { cat log >&2; exit 1; }
}
change() { # file, old, new (each old text must be there once)
  python3 - "$@" <<'PY'
import sys
name, old, new = sys.argv[1:]
s = open(name, encoding='latin-1', newline='').read()
if s.count(old) != 1:
    sys.exit('%s: %d times: %s' % (name, s.count(old), old))
open(name, 'w', encoding='latin-1', newline='').write(s.replace(old, new))
PY
}
pack() { # JAR, dir; fixed times, so that the same sources give the same JAR
  python3 - "$1" "$2" <<'PY'
import os, sys, zipfile
jar, top = sys.argv[1:]
names = sorted(os.path.relpath(os.path.join(d, f), top) for d, _, files in os.walk(top) for f in files)
with zipfile.ZipFile(jar, 'w', zipfile.ZIP_DEFLATED) as z:
    for n in names:
        z.writestr(zipfile.ZipInfo(n, (2026, 12, 27, 0, 0, 0)), open(os.path.join(top, n), 'rb').read(), zipfile.ZIP_DEFLATED)
PY
}

unzip -q zplet.zip
# An int, not an Integer that Java 5 turns into one
change zplet/src/russotto/zplet/Zplet.java 'Integer.valueOf (font_size)' 'Integer.parseInt (font_size)'
# shellcheck disable=SC2046
compile zp $(find zplet/src -name '*.java')
cp zplet/LICENSE zp/
pack zplet.jar zp

# Four colours have no pink and no light cyan: both sides were white. And the
# buttons did not fit into 640 pixels.
change Reversi2.java 'BACKGROUND = new Color(255, 204, 204); // light pink' 'BACKGROUND = new Color(170, 170, 170); // grey (changed for JAmiga)'
change Reversi2.java 'ColorCOMPUTER = new Color(204, 255, 255); // light cyan' 'ColorCOMPUTER = Color.white; // (changed for JAmiga)'
change Reversi2.java 'ColorGRIDLINE = new Color(204, 153, 153); // darker pink' 'ColorGRIDLINE = Color.black; // (changed for JAmiga)'
change Reversi2.java 'ColorUSER = new Color(51, 51, 51); // dark grey' 'ColorUSER = Color.black; // (changed for JAmiga)'
change Reversi2.java 'Panel(new GridLayout(1, 2, 20, 0))' 'Panel(new GridLayout(1, 2, 5, 0))'
change Reversi2.java 'Panel(new FlowLayout(FlowLayout.CENTER, 20, 5))' 'Panel(new FlowLayout(FlowLayout.CENTER, 5, 5))'
change Reversi2.java '    panel5.add(label3);' '//  panel5.add(label3); // (changed for JAmiga)'
compile rev Reversi2.java
cp Reversi2.java rev/
pack reversi.jar rev

cp hexedit.jar checksum.jar finddup.jar compare.jar zork?.z3 jta.jar jhotdraw.jar hsqldb.jar zplet.jar reversi.jar "$OUT/"
cd "$OUT"
rm -rf "${WORK:?}"
ls -l
