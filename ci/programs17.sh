#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Puts the example programs of JAmiga 1.4, compiled for Java 17, with their
# start scripts, icons, pictures and texts into the drawer Programs of the
# version with Java 17. Not the one that needs drag and drop.
#   ci/programs17.sh DRAWER
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
D=$(cd "$1" && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "${WORK:?}"' EXIT
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS
# name, options of java, "|", default for what follows the name
LIST="TicTacToe
MineSweeper
Bedienelemente
Zeichenbrett|Haus.bild
Bilder|Galerie/Landschaft.jpg
Bildwandler|Galerie/Landschaft.jpg
Baelle
Geisterhand
Adressen|freunde.txt
Browser|Seiten/index.html
Uhr
Fehlersuche -ea
Mandelbrot
MandelbrotFPU
Klavier
Abspielen|Klaenge
MidiSpieler|Musik
MidiAufnahme
Tonaufnahme
Schlange
Rechner
Umwandeln|buecher.xml liste.xsl
Tresor
Holen
WebServer
LdapSuche
AdressServer|freunde.txt
Plauderei
Drucken|Galerie/Landschaft.jpg"
mkdir "$WORK/c"
"$JDK17/bin/javac" -nowarn -Xlint:none -encoding ISO-8859-1 --release 17 -sourcepath "$ROOT/examples" -d "$WORK/c" \
  $(echo "$LIST" | sed "s/[ |].*//; s|.*|$ROOT/examples/&.java|")
python3 "$ROOT/ci/texte.py" "$WORK/c"
"$JDK17/bin/jar" --create --file "$D/examples.jar" -C "$WORK/c" .
cp "$ROOT"/examples/*.bild "$ROOT"/examples/{freunde.txt,Fehlersuche.java,buecher.xml} "$ROOT"/examples/*.xsl "$ROOT/release/Sprache" "$D/"
for p in Galerie:bilder Seiten:seiten Klaenge:klaenge Musik:musik; do
  mkdir "$D/${p%:*}"
  cp "$ROOT/examples/${p#*:}"/* "$D/${p%:*}/"
done
echo "$LIST" | while IFS='|' read -r line default; do
  name=${line%% *} options=${line#"${line%% *}"}
  printf '.KEY args/F\n.BRA {\n.KET }\n%s\n' "/java${options} -cp examples.jar $name {args${default:+\$$default}}" > "$D/$name"
  [ ! -f "$ROOT/release/icons/$name.info" ] || cp "$ROOT/release/icons/$name.info" "$D/"
done
