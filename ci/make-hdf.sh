#!/bin/sh
# Builds a bootable hard disk image (FFS, no RDB) with JAmiga for emulators
# such as vAmiga or FS-UAE with the free AROS kickstart (aros-rom.bin and
# aros-ext.bin, see ci/fetch-aros-libs.sh). C: and the disk libraries come
# from AROS too.
# Expects src/java, build/libs and classes.zip, swing.zip, extra.zip (ci/classpath.sh);
# with build/javac and ecj.jar (ci/ecj.sh) the image gets the javac command.
# Usage: [APPS=<dir>] ci/make-hdf.sh <out.hdf> [<aros-files dir with C, Libs, Fonts>]
# APPS: folder with the JARs of programs from the net (jiu, luaj, jscheme,
# hecl, jtidy, hsol, jeppers; see examples/apps/LIESMICH.txt for where they
# come from). They go to SYS:Apps with a start script each. With those of
# ci/more-apps.sh in the same folder, too. And the drawers of ci/big-apps.sh.
# Needs xdftool (pip3 install amitools).
# AROSTCP (aros-net/, see ci/fetch-aros-libs.sh) is for network tests inside
# of the emulator.
set -eu
OUTHDF=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
AROS=${2:-}
SCRIPTS=""
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
D=$WORK/root
mkdir -p "$D/S" "$D/Libs" "$D/Fonts"
cp "$ROOT/src/java" "$D/java"
cp "$ROOT"/build/libs/*.library "$D/Libs/"
cp "$ROOT/classes.zip" "$D/classes.zip"
for z in swing.zip extra.zip lines.dat; do [ ! -f "$ROOT/$z" ] || cp "$ROOT/$z" "$D/"; done
for c in rmic rmiregistry rmid; do [ ! -f "$ROOT/extra.zip" ] || cp "$ROOT/build/$c" "$D/"; done
[ ! -f "$ROOT/ecj.jar" ] || cp "$ROOT/ecj.jar" "$ROOT/build/javac" "$D/"
# Start scripts in a drawer; each line of the input: name, arguments of java, "|", default
start_scripts() {
  while IFS='|' read -r line default; do
    name=${line%% *}
    {
      printf '.KEY args/F\n.BRA {\n.KET }\n'
      echo "SYS:java ${line#* } {args${default:+\$$default}}"
    } > "$D/$1/$name"
    SCRIPTS="$SCRIPTS $1/$name"
  done
}
# Example and test programs (ci/examples.sh), if built
if [ -f "$ROOT/examples/jars/examples.jar" ]; then
  mkdir -p "$D/Programs"
  cp "$ROOT"/examples/jars/*.jar "$ROOT"/examples/hallo.bsh "$ROOT"/examples/hallo.js "$ROOT"/examples/*.bild "$ROOT/examples/freunde.txt" "$ROOT/examples/Hallo.java" "$ROOT/examples/Fehlersuche.java" "$ROOT/examples/buecher.xml" "$ROOT"/examples/*.xsl "$D/Programs/"
  mkdir -p "$D/Programs/Galerie"
  cp "$ROOT"/examples/bilder/* "$D/Programs/Galerie/"
  mkdir -p "$D/Programs/Klaenge"
  cp "$ROOT"/examples/klaenge/* "$D/Programs/Klaenge/"
  mkdir -p "$D/Programs/Musik"
  cp "$ROOT"/examples/musik/* "$D/Programs/Musik/"
  mkdir -p "$D/Programs/Seiten"
  cp "$ROOT"/examples/seiten/* "$D/Programs/Seiten/"
  iconv -f UTF-8 -t ISO-8859-1 "$ROOT/examples/LIESMICH.txt" > "$D/Programs/LIESMICH"
  cp "$ROOT/LICENSE" "$D/Programs/lizenz.txt"
  # The language of the programs: Sprache polski
  cp "$ROOT/release/Sprache" "$D/Programs/"
  SCRIPTS="$SCRIPTS Programs/Sprache"
  # Runs a program on a screen with more colours (tools/Farben.c)
  [ ! -f "$ROOT/build/Farben" ] || cp "$ROOT/build/Farben" "$D/Programs/"
  # Looks for errors of an emulator with transparent pictures (tools/BlitTest.c)
  [ ! -f "$ROOT/build/BlitTest" ] || cp "$ROOT/build/BlitTest" "$D/Programs/"
  # One-word start scripts (script bit set below): CD SYS:Programs, TicTacToe
  # What follows the name goes to the program; after "|": the default for it
  P=SYS:Programs
  start_scripts Programs <<LIST
TicTacToe -cp $P/examples.jar TicTacToe
MineSweeper -cp $P/examples.jar MineSweeper
Bedienelemente -cp $P/examples.jar Bedienelemente
Zeichenbrett -cp $P/examples.jar Zeichenbrett|$P/Haus.bild
Bilder -cp $P/examples.jar Bilder|$P/Galerie/Landschaft.jpg
Bildwandler -cp $P/examples.jar Bildwandler|$P/Galerie/Landschaft.jpg
Drucken -cp $P/examples.jar Drucken|$P/Galerie/Landschaft.jpg
Ziehen -cp $P/examples.jar Ziehen
Baelle -cp $P/examples.jar Baelle
Geisterhand -cp $P/examples.jar Geisterhand
Adressen -cp $P/examples.jar Adressen|$P/freunde.txt
Browser -cp $P/examples.jar Browser|$P/Seiten/index.html
Uhr -cp $P/examples.jar Uhr
Fehlersuche -ea -cp $P/examples.jar Fehlersuche
TraceTest -cp $P/examples.jar TraceTest
Mandelbrot -cp $P/examples.jar Mandelbrot
MandelbrotFPU -cp $P/examples.jar MandelbrotFPU
Klavier -cp $P/examples.jar Klavier
Abspielen -cp $P/examples.jar Abspielen|$P/Klaenge
MidiSpieler -cp $P/examples.jar MidiSpieler|$P/Musik
MidiAufnahme -cp $P/examples.jar MidiAufnahme
Tonaufnahme -cp $P/examples.jar Tonaufnahme
Schlange -cp $P/examples.jar Schlange
Rechner -cp $P/examples.jar Rechner
Woerter -cp $P/examples.jar Woerter|$P/lizenz.txt
Umwandeln -cp $P/examples.jar Umwandeln|$P/buecher.xml $P/liste.xsl
Sprachtest -cp $P/examples.jar Sprachtest
Bibliothek -cp $P/examples.jar Bibliothek
SyncTest -cp $P/examples.jar SyncTest
ObjectTest -cp $P/examples.jar ObjectTest
NativeTest -cp $P/examples.jar NativeTest
InlineTest -cp $P/examples.jar InlineTest
FloatTest -cp $P/examples.jar FloatTest|time
InitTest -cp $P/examples.jar InitTest
RefTest -cp $P/examples.jar RefTest|threads large
FieldTest -cp $P/examples.jar FieldTest
PathTest -cp $P/examples.jar PathTest
NetTest -cp $P/examples.jar NetTest
NioTest -cp $P/examples.jar NioTest|check
Holen -cp $P/examples.jar Holen|http://127.0.0.1:8080/
WebServer -cp $P/examples.jar WebServer|SYS:
LdapSuche -cp $P/examples.jar LdapSuche
AdressServer -cp $P/examples.jar AdressServer|$P/freunde.txt
Plauderei -cp $P/examples.jar Plauderei
RmiTest -cp $P/examples.jar RmiTest|check
XmlTest -cp $P/examples.jar XmlTest
PrefsTest -cp $P/examples.jar PrefsTest
ExtraTest -cp $P/examples.jar ExtraTest
ImageIOTest -cp $P/examples.jar ImageIOTest|compare
PrintTest -cp $P/examples.jar PrintTest|compare
Test14 -cp $P/examples.jar Test14
RobotTest -cp $P/examples.jar RobotTest|time
CryptoTest -cp $P/examples.jar CryptoTest|compare
Tresor -cp $P/examples.jar Tresor
SoundTest -cp $P/examples.jar SoundTest|play
MidiTest -cp $P/examples.jar MidiTest|check
BreakTest -cp $P/examples.jar BreakTest|loop
JUnitTest -cp $P/examples.jar,$P/junit-3.8.1.jar junit.textui.TestRunner RechnerTest
BeanShell -cp $P/bsh-1.3.0.jar bsh.Interpreter|$P/hallo.bsh
Rhino -cp $P/js-1.5R4.1.jar org.mozilla.javascript.tools.shell.Main|$P/hallo.js
SciMark -cp $P/scimark-2.0.jar jnt.scimark2.commandline
LIST
fi
if [ -n "${APPS:-}" ]; then
  mkdir -p "$D/Apps"
  for j in jiu luaj jscheme hecl jtidy hsol; do cp "$APPS/$j.jar" "$D/Apps/"; done
  "$ROOT/ci/jeppers.sh" "$APPS/jeppers.jar" "$D/Apps/jeppers.jar"
  cp "$ROOT"/examples/apps/hallo.* "$D/Apps/"
  iconv -f UTF-8 -t ISO-8859-1 "$ROOT/examples/apps/LIESMICH.txt" > "$D/Apps/LIESMICH"
  A=SYS:Apps
  start_scripts Apps <<LIST
JIU -cp $A/jiu.jar net.sourceforge.jiu.apps.jiuawt|SYS:Programs/Galerie/Plasma.iff
HSolitaire -cp $A/hsol.jar org.qfirst.asolitaire.Main
Jeppers -cp $A/jeppers.jar grid.designer.SpreadsheetDesigner
LuaJ -cp $A/luaj.jar lua|$A/hallo.lua
JScheme -cp $A/jscheme.jar jscheme.REPL|$A/hallo.scm
Hecl -cp $A/hecl.jar Hecl|$A/hallo.hcl
JTidy -cp $A/jtidy.jar org.w3c.tidy.Tidy|$A/hallo.html
LIST
  if [ -f "$APPS/zplet.jar" ]; then
    for j in zplet reversi jhotdraw jta hsqldb hexedit checksum finddup compare; do cp "$APPS/$j.jar" "$D/Apps/"; done
    cp "$APPS"/zork?.z3 "$D/Apps/"
    # The buffers of CompareFolders3 take 8 MB unless told otherwise
    start_scripts Apps <<LIST
Zork1 -cp $A/zplet.jar russotto.zplet.ZJApp $A/zork1.z3
Zork2 -cp $A/zplet.jar russotto.zplet.ZJApp $A/zork2.z3
Zork3 -cp $A/zplet.jar russotto.zplet.ZJApp $A/zork3.z3
ZPlet -cp $A/zplet.jar russotto.zplet.ZJApp
Reversi -cp $A/reversi.jar Reversi2
JHotDraw -cp $A/jhotdraw.jar CH.ifa.draw.samples.javadraw.JavaDrawApp
Telnet -cp $A/jta.jar de.mud.jta.Main
HSQLDB -cp $A/hsqldb.jar org.hsqldb.util.DatabaseManager -url|jdbc:hsqldb:mem:test
HexEdit -cp $A/hexedit.jar HexEdit2|$A/LIESMICH
Checksum -cp $A/checksum.jar FileChecksum3
FindDup -cp $A/finddup.jar FindDupFiles3
Compare -cp $A/compare.jar CompareFolders3 -b64K
LIST
  fi
  # The large ones (ci/big-apps.sh) have a drawer each and run in it, with
  # 256 colours or more; drawer, arguments of java
  if [ -d "$APPS/jEdit" ]; then
    mkdir "$D/Apps/Big"
    while read -r name line; do
      cp -r "$APPS/$name" "$D/Apps/Big/"
      set -- $line
      python3 - "$D/Apps/Big/$name" "$2" "$3" <<'PY'
import os, sys, zipfile
top, jars, main = sys.argv[1:]
if not any(main.replace('.', '/') + '.class' in zipfile.ZipFile(os.path.join(top, j)).namelist() for j in jars.split(',')):
    sys.exit('%s: not found: %s' % (top, main))
PY
      printf '.KEY args/F\n.BRA {\n.KET }\nCD %s/Big/%s\nSYS:Programs/Farben 256 SYS:java %s {args}\nCD %s\n' "$A" "$name" "$line" "$A" > "$D/Apps/$name"
      SCRIPTS="$SCRIPTS Apps/$name"
    done < "$ROOT/release/apps/big.txt"
    # NetBeans: only the guide and what starts it
    "$ROOT/ci/netbeans.sh" "$D/Apps"
    SCRIPTS="$SCRIPTS Apps/NetBeans Apps/NetBeansHolen"
  fi
fi
if [ -n "$AROS" ]; then
  cp -r "$AROS/C" "$D/"
  cp "$AROS"/Libs/* "$D/Libs/"
  mkdir -p "$D/Devs"
  cp "$AROS"/Devs/* "$D/Devs/"
  # FFS allows 30 characters per name
  for f in "$AROS"/Fonts/*; do
    n=$(basename "$f"); [ ${#n} -le 30 ] && cp -r "$f" "$D/Fonts/"
  done
fi
# The TCP/IP stack of AROS, started by the script "Netzwerk"
NET=${AROS:+$AROS/../aros-net}
if [ -n "$NET" ] && [ -d "$NET" ] && [ -d "$D/Programs" ]; then
  cp -r "$NET"/. "$D/"
  # WaitForPort waits 10 seconds, a 68000 needs longer
  cat > "$D/Programs/Netzwerk" <<'SEQ'
C:Assign EXISTS ENV: >NIL:
If WARN
  C:MakeDir RAM:ENV
  C:Assign ENV: RAM:ENV
  C:Assign ENVARC: RAM:ENV
EndIf
CD SYS:System/Network/AROSTCP
C:Run >NIL: C/AROSTCP
CD SYS:Programs
C:WaitForPort AROSTCP
If WARN
  C:WaitForPort AROSTCP
EndIf
If WARN
  C:WaitForPort AROSTCP
EndIf
If WARN
  C:WaitForPort AROSTCP
EndIf
If WARN
  Echo "Der Netzwerkstack startet nicht."
Else
  Echo "Der Netzwerkstack von AROS läuft. Er erreicht nur diesen Amiga (127.0.0.1)."
EndIf
SEQ
  iconv -f UTF-8 -t ISO-8859-1 "$D/Programs/Netzwerk" > "$WORK/netz" && mv "$WORK/netz" "$D/Programs/Netzwerk"
  SCRIPTS="$SCRIPTS Programs/Netzwerk"
fi
for tool in ChipRev WBMode UaeWecker; do
  [ ! -f "$ROOT/build/$tool" ] || { mkdir -p "$D/C"; cp "$ROOT/build/$tool" "$D/C/"; }
done
cat > "$D/S/Startup-Sequence" <<'SEQ'
FailAt 30
; FS-UAE can lose the end of a disk access; ends at once elsewhere
If EXISTS SYS:C/UaeWecker
  SYS:C/UaeWecker
EndIf
If EXISTS SYS:C/ChipRev
  SYS:C/ChipRev
EndIf
; With a graphics card a larger Workbench; before anything is printed
If EXISTS SYS:C/WBMode
  SYS:C/WBMode 1024 768 24
EndIf
Stack 65536
CD SYS:
C:Assign LIBS: SYS:Libs
; java and javac in every drawer
C:Assign C: SYS: ADD
C:Assign FONTS: SYS:Fonts
If EXISTS SYS:Devs
  C:Assign DEVS: SYS:Devs
EndIf
C:MakeDir RAM:T
C:Assign T: RAM:T
; This disk has no Preferences: java takes the language from this variable
C:MakeDir RAM:ENV
C:Assign ENV: RAM:ENV
C:Assign ENVARC: RAM:ENV
Echo >ENV:Language "@LANGUAGE@" NOLINE
Echo "JAmiga - Java for Amiga"
Echo "Try: java -version, java HelloWorld, java TestFrame, java TestGraphics"
If EXISTS SYS:Programs
  Echo "Beispielprogramme: CD SYS:Programs, dann z.B. TicTacToe eintippen"
  Echo "Liste aller Programme: Type SYS:Programs/LIESMICH"
EndIf
If EXISTS SYS:javac
  Echo "Java-Compiler: CD SYS:Programs, dann javac Hallo.java und java Hallo"
EndIf
If EXISTS SYS:Apps
  Echo "Fertige Java-Programme aus dem Netz: Type SYS:Apps/LIESMICH"
EndIf
SEQ
sed -i "s/@LANGUAGE@/${HDF_LANGUAGE:-deutsch}/" "$D/S/Startup-Sequence"
# Every start script must find its class and its files. Without AWT (no
# swing.zip) ci/examples.sh leaves out the window programs: no scripts then.
SCRIPTS=$(python3 - "$D" $SCRIPTS <<'PY'
import os, sys, zipfile
root, scripts = sys.argv[1], sys.argv[2:]
awt = os.path.exists(os.path.join(root, 'swing.zip'))
def local(path):
    return os.path.join(root, path[len('SYS:'):])
wrong = []
for script in scripts:
    text = open(os.path.join(root, script), encoding='latin-1').read()
    line = [l for l in text.splitlines() if l.startswith('SYS:java -cp ')]
    if not line:
        print(script)
        continue
    words = line[0].replace('{args$', ' ').replace('{args}', ' ').replace('}', ' ').split()
    jars, main = words[2].split(','), words[3]
    lost = [f for f in jars + words[4:] if f.startswith('SYS:') and not os.path.exists(local(f))]
    name = main.replace('.', '/') + '.class'
    if not any(name in zipfile.ZipFile(local(j)).namelist() for j in jars if j not in lost):
        lost.append(main)
    if not lost:
        print(script)
    elif awt:
        wrong.append('%s: not found: %s' % (script, ' '.join(lost)))
    else:
        os.remove(os.path.join(root, script))
if wrong:
    sys.exit('\n'.join(wrong))
PY
)
SIZE=$(du -sm "$D" | cut -f1)
rm -f "$OUTHDF"
xdftool "$OUTHDF" create size=$((SIZE + 8))Mi + format JAmiga ffs >/dev/null
(cd "$D" && find . -mindepth 1 -type d | sed 's|^\./||' | sort | while IFS= read -r d; do
  xdftool "$OUTHDF" makedir "$d" >/dev/null; done)
(cd "$D" && find . -type f | sed 's|^\./||' | while IFS= read -r f; do
  printf '+\nwrite\n%s\n%s\n' "$f" "$f"; done | tr '\n' '\0' |
  # many files in one call: a call for each took minutes
  xargs -0 -n 800 sh -c 'image=$1; shift 2; xdftool "$image" "$@" >/dev/null' sh "$OUTHDF")
for f in $SCRIPTS; do xdftool "$OUTHDF" protect "$f" srwed >/dev/null; done
rm -rf "$WORK"
echo "$OUTHDF: $(du -h "$OUTHDF" | cut -f1)"
