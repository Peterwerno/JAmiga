#!/bin/sh
# Builds a release archive: JAmiga-<version>-<system>.lha with
# one drawer (VM, compiler, libraries, classes.zip, swing.zip, extra.zip, lines.dat, examples, guide, test run).
# Expects src/java, build/libs, build/Farben, build/javac (ci/build.sh), classes.zip
# (ci/classpath.sh with WITH_AWT=1), ecj.jar (ci/ecj.sh) and examples/jars/examples.jar (ci/examples.sh).
# For AmigaOS4 and MorphOS: the programs of ci/build-ppc.sh in place of src/java,
# build/libs, build/Farben and build/javac.
# Usage: ci/make-release.sh <out-dir> <classpath-0.12.tar.gz> [68k|AmigaOS4|MorphOS]
# Needs jlha (Debian/Ubuntu: jlha-utils) and python3.
set -eu
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
CPTAR=$2
SYSTEM=${3:-68k}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
VERSION=$(sed -n 's/^#define JAMIGA_VERSION_NUMBER "\(.*\)"/\1/p' "$ROOT/config.h")
ARCHIVE=JAmiga-$VERSION-$SYSTEM.lha
WORK=$(mktemp -d)
D=$WORK/JAmiga
mkdir -p "$D/Programs" "$D/Licenses"
case $SYSTEM in
  68k) BIN= ;;
  AmigaOS4) BIN=$ROOT/out/ppc-amigaos ;;
  MorphOS) BIN=$ROOT/out/ppc-morphos ;;
  *) echo "unknown system: $SYSTEM" >&2; exit 1 ;;
esac

python3 - "$ROOT/classes.zip" <<'PY'
import sys, zipfile
if 'java/awt/Frame.class' not in zipfile.ZipFile(sys.argv[1]).namelist():
    sys.exit("classes.zip has no AWT: build it with WITH_AWT=1")
PY
cp "$ROOT/classes.zip" "$ROOT/swing.zip" "$ROOT/extra.zip" "$ROOT/lines.dat" "$ROOT/ecj.jar" "$D/"
if [ -z "$BIN" ]; then
  cp "$ROOT/src/java" "$ROOT/build/javac" "$ROOT"/build/rmi[cdr]* "$D/"
  mkdir "$D/Libs"
  cp "$ROOT"/build/libs/*.library "$D/Libs/"
  # Runs a program on a screen with more colours (tools/Farben.c)
  cp "$ROOT/build/Farben" "$D/Programs/"
else
  # The native methods are inside java
  for p in java javac rmic rmiregistry rmid; do cp "$BIN/$p" "$D/"; done
fi
cp "$ROOT/examples/jars/examples.jar" "$ROOT"/examples/*.bild "$ROOT/examples/freunde.txt" "$ROOT/examples/Hallo.java" "$ROOT/examples/Fehlersuche.java" "$ROOT/examples/buecher.xml" "$ROOT"/examples/*.xsl "$D/Programs/"
mkdir "$D/Programs/Galerie"
cp "$ROOT"/examples/bilder/* "$D/Programs/Galerie/"
mkdir "$D/Programs/Klaenge"
cp "$ROOT"/examples/klaenge/* "$D/Programs/Klaenge/"
mkdir "$D/Programs/Musik"
cp "$ROOT"/examples/musik/* "$D/Programs/Musik/"
mkdir "$D/Programs/Seiten"
cp "$ROOT"/examples/seiten/* "$D/Programs/Seiten/"
# Start scripts, to be run in the drawer Programs ("/" is the parent drawer).
# What follows the name goes to the program
for p in TicTacToe MineSweeper Bedienelemente Zeichenbrett Bilder Bildwandler Drucken Ziehen Baelle Geisterhand Adressen Browser Uhr Fehlersuche Mandelbrot MandelbrotFPU Schlange Klavier Abspielen MidiSpieler MidiAufnahme Tonaufnahme Rechner Umwandeln Tresor Holen WebServer LdapSuche AdressServer Plauderei; do
  args='{args}'
  [ $p != Zeichenbrett ] || args='{args$Haus.bild}'
  [ $p != Adressen ] && [ $p != AdressServer ] || args='{args$freunde.txt}'
  [ $p != Umwandeln ] || args='{args$buecher.xml liste.xsl}'
  [ $p != Browser ] || args='{args$Seiten/index.html}'
  [ $p != Abspielen ] || args='{args$Klaenge}'
  [ $p != MidiSpieler ] || args='{args$Musik}'
  [ $p != Drucken ] || args='{args$Galerie/Landschaft.jpg}'
  [ $p != Bilder ] || args='{args$Galerie/Landschaft.jpg}'
  [ $p != Bildwandler ] || args='{args$Galerie/Landschaft.jpg}'
  options=
  [ $p != Fehlersuche ] || options='-ea '
  printf '.KEY args/F\n.BRA {\n.KET }\n%s\n' "/java $options-cp examples.jar $p $args" > "$D/Programs/$p"
done
cp "$ROOT/release/Testlauf" "$D/"
# The language of the programs
cp "$ROOT/release/Sprache" "$D/Programs/"
for f in LIESMICH README; do
  sed "s/@VERSION@/$VERSION/g; s/@ARCHIVE@/$ARCHIVE/g" "$ROOT/release/$f.txt" |
    iconv -f UTF-8 -t ISO-8859-1 > "$D/$f"
done
# Icons (tools/icons/make.py): for the drawers, the programs with a window and the guides
cp "$ROOT/release/icons/JAmiga.info" "$WORK/"
cp "$ROOT/release/icons/Programs.info" "$D/"
for f in LIESMICH README; do cp "$ROOT/release/icons/Text.info" "$D/$f.info"; done
for i in "$ROOT"/release/icons/*.info; do
  p=$(basename "$i" .info)
  [ ! -f "$D/Programs/$p" ] || cp "$i" "$D/Programs/"
done
cp "$ROOT/LICENSE" "$D/Licenses/JAmiga-LGPL"
cp "$ROOT/release/CPL-1.0.txt" "$D/Licenses/ECJ-CPL"
cp "$ROOT/classpath/de/jamiga/print/fonts/OFL.txt" "$D/Licenses/Liberation-OFL"
cp "$ROOT/release/W3C-SAX.txt" "$D/Licenses/W3C-SAX"
cp "$ROOT/java-ssl/bearssl/LICENSE.txt" "$D/Licenses/BearSSL"
cp "$ROOT/classpath/gnu/java/locale/LICENSE-CLDR.txt" "$D/Licenses/Unicode-CLDR"
cp "$ROOT/java-ssl/picotls/LICENSE.txt" "$D/Licenses/picotls"
tar xzf "$CPTAR" -C "$WORK" --wildcards '*/COPYING' '*/LICENSE'
cat "$WORK"/classpath*/LICENSE > "$D/Licenses/Classpath-LICENSE"
cat "$WORK"/classpath*/COPYING > "$D/Licenses/Classpath-GPL"

(cd "$WORK" && jlha a level2.lha JAmiga JAmiga.info) >/dev/null
# Header level 0 for old LhA versions, script bit for the start scripts
python3 "$ROOT/ci/lha-level0.py" "$WORK/level2.lha" "$OUT/$ARCHIVE" JAmiga/Testlauf \
  JAmiga/Programs/TicTacToe JAmiga/Programs/MineSweeper JAmiga/Programs/Bedienelemente \
  JAmiga/Programs/Zeichenbrett JAmiga/Programs/Bilder JAmiga/Programs/Bildwandler JAmiga/Programs/Drucken JAmiga/Programs/Ziehen JAmiga/Programs/Baelle JAmiga/Programs/Geisterhand JAmiga/Programs/Adressen JAmiga/Programs/Browser JAmiga/Programs/Uhr JAmiga/Programs/Fehlersuche JAmiga/Programs/Mandelbrot JAmiga/Programs/MandelbrotFPU JAmiga/Programs/Schlange JAmiga/Programs/Klavier JAmiga/Programs/Abspielen JAmiga/Programs/MidiSpieler JAmiga/Programs/MidiAufnahme JAmiga/Programs/Tonaufnahme \
  JAmiga/Programs/Rechner JAmiga/Programs/Umwandeln JAmiga/Programs/Tresor JAmiga/Programs/Holen JAmiga/Programs/WebServer \
  JAmiga/Programs/LdapSuche JAmiga/Programs/AdressServer JAmiga/Programs/Plauderei
rm -rf "${WORK:?}"
ls -l "$OUT/$ARCHIVE"
