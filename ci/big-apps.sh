#!/bin/sh
# Fetches six larger programs by other authors for the drawer Apps and puts
# each into a drawer of its own: jEdit, Jext, FreeMind, GanttProject, ImageJ and
# the mail program Pooka (ci/pooka.sh).
# ci/make-hdf.sh and ci/make-apps.sh take them from there.
# Usage: [CACHE=<dir>] ci/big-apps.sh <dir>
# CACHE: a folder with files downloaded before (SourceForge limits how often)
# Expects classes.zip, swing.zip and extra.zip (ci/classpath.sh, WITH_AWT=1).
# Needs a JDK 8 on PATH, curl, unzip, tar, bzip2 and python3.
#
# They are the originals, only with less in the drawers: no files for other
# systems, no names longer than the 30 letters of an Amiga disk, no
# documentation of the classes of jEdit, no Python library of Jext. ImageJ
# comes as source: compiled here, without QuickTime, TWAIN and the plugin
# that calls the compiler of a JDK. Three classes of jEdit are corrected
# (ci/jedit-paths.py): it took "RAM:x" for a relative path, and its file window
# could not go into any drawer.
set -eu
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
cd "$WORK"

fetch() { # file, sha256, path at SourceForge
  if [ -n "${CACHE:-}" ] && [ -f "$CACHE/$1" ] && echo "$2  $CACHE/$1" | sha256sum -c --quiet 2>/dev/null; then
    cp "$CACHE/$1" .
    return
  fi
  curl -fsSL --retry 5 --retry-delay 5 --retry-all-errors -o "$1" "https://sourceforge.net/projects/$3/download"
  echo "$2  $1" | sha256sum -c --quiet
}
fetch jedit42install.jar 5a48dec0997bb67cfa1f626f6c8cb945ec1d6a8ff592850e8589d67a4fa9bfca jedit/files/jedit/4.2/jedit42install.jar
fetch jedit42source.tar.gz 12a5037126b87ae00157b0201818fa97b777c824543e87a79b6064c1357c78b2 jedit/files/jedit/4.2/jedit42source.tar.gz
fetch jext-3.1.tar.gz 5558607963410fa3ca703ad999884032eb5d980d344d73e493fdcd80ca73a242 jext/files/OldFiles/jext-3.1.tar.gz
fetch freemind-bin-0_7_1.zip dacae7d784d9f2dbf814e4daaac73726c80699486a1cf0057d236e89ec28fb9b freemind/files/freemind/0.7.1/freemind-bin-0_7_1.zip
fetch ganttproject-1.10.3.jar a605a76314ae4912622a6fed5e3017229d7634313d8ad83d799102165f2e1e88 ganttproject/files/OldFiles/ganttproject-1.10.3.jar
fetch ij124-src.zip 1e68a733cdba1c0797566f61de97b3ef8601e5379cd5903f3a11f4d08eb6e5cf imagej/files/imagej/1.24/ij124-src.zip

mkdir jEdit Jext FreeMind GanttProject ImageJ source
unzip -q -j jedit42install.jar 'installer/jedit-program.tar.bz2' 'installer/jedit-macros.tar.bz2'
tar xjf jedit-program.tar.bz2 -C jEdit
tar xjf jedit-macros.tar.bz2 -C jEdit
rm -rf jEdit/doc/api jEdit/jedit.cmd jEdit/jars/MacOS.jar
# (its help window complains when there is no list at all)
mkdir jEdit/doc/api
printf '<?xml version="1.0"?>\n<TOC></TOC>\n' > jEdit/doc/api/toc.xml
mkdir jedit-src jedit-classes
tar xzf jedit42source.tar.gz -C jedit-src
python3 "$ROOT/ci/jedit-paths.py" jedit-src/jEdit > files
(cd jedit-src/jEdit && javac -nowarn -source 1.4 -target 1.4 -encoding ISO-8859-1 -d "$WORK/jedit-classes" \
  -bootclasspath "$ROOT/classes.zip:$ROOT/swing.zip:$ROOT/extra.zip" -cp "$WORK/jEdit/jedit.jar" $(cat "$WORK/files")) 2> log || { cat log >&2; exit 1; }
python3 "$ROOT/ci/jedit-paths.py" jEdit/jedit.jar jedit-classes

tar xzf jext-3.1.tar.gz -C Jext
# (their names have letters outside of ASCII)
mv Jext/bin/lang/Fran*_pack.jar Jext/bin/lang/Francais_pack.jar
mv Jext/bin/lang/Espa*_pack.jar Jext/bin/lang/Espanol_pack.jar
rm -rf Jext/lib/Lib Jext/bin/Jext.exe Jext/bin/MouseWheel.dll Jext/bin/*.bat Jext/bin/jext.js Jext/bin/jext.ncf Jext/bin/jextlauncher.ini Jext/bin/jext

unzip -q freemind-bin-0_7_1.zip -d FreeMind
rm -f FreeMind/Freemind.exe FreeMind/freemind.bat FreeMind/freemind.sh

cp ganttproject-1.10.3.jar GanttProject/ganttproject.jar

unzip -q ij124-src.zip -d source
rm -rf source/source/plugins source/source/ij/plugin/Compiler.java
grep -rlE 'import (quicktime|SK\.gnome)' source/source --include='*.java' | xargs -r rm
mkdir classes ImageJ/plugins
find source/source -name '*.java' > files
javac -nowarn -source 1.4 -target 1.4 -encoding ISO-8859-1 -d classes \
  -bootclasspath "$ROOT/classes.zip:$ROOT/swing.zip:$ROOT/extra.zip" @files 2> log || { cat log >&2; exit 1; }
cp source/source/IJ_Props.txt classes/
cp source/source/*.gif classes/
cp source/source/aREADME.txt ImageJ/README
python3 - ImageJ/ij.jar classes <<'PY'
import os, sys, zipfile
jar, top = sys.argv[1:]
names = sorted(os.path.relpath(os.path.join(d, f), top) for d, _, files in os.walk(top) for f in files)
with zipfile.ZipFile(jar, 'w', zipfile.ZIP_DEFLATED) as z:
    for n in names:
        z.writestr(zipfile.ZipInfo(n, (2026, 12, 28, 0, 0, 0)), open(os.path.join(top, n), 'rb').read(), zipfile.ZIP_DEFLATED)
PY
echo "Drawer for plugins of ImageJ (class files)" > ImageJ/plugins/README

for a in jEdit Jext FreeMind GanttProject ImageJ; do
  find "$a" -type f | awk -F/ 'length($NF) > 30' | tr '\n' '\0' | xargs -0 -r rm
  find "$a" -depth -type d -empty -exec rmdir {} \;
  chmod -R u+rwX,go+rX "$a"
  rm -rf "${OUT:?}/$a"
  mv "$a" "$OUT/"
done
cd "$OUT"
rm -rf "${WORK:?}"
CACHE=${CACHE:-} "$ROOT/ci/pooka.sh" "$OUT"
du -sh jEdit Jext FreeMind GanttProject ImageJ
