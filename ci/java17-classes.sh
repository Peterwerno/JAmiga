#!/bin/sh
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# The class library for the version with Java 17: modules of a JDK 17. They
# are unchanged except java.base, which gets java17/base, one class each of
# java.xml and java.prefs, and java.desktop, where java17/desktop and sun.lwawt
# of OpenJDK (its version for the Mac) replace what draws on X11,
# de.jamiga.sound what plays and de.jamiga.print what prints. The licence of
# OpenJDK (GPL 2 with Classpath Exception) has to go with it, OUT/licence has
# the texts, and those of the fonts and libraries.
#   ci/java17-classes.sh OUT   -> OUT/lib/, conf/, licence/, release
# lib, conf and release belong beside the program java: lib/modules has the
# classes, the rest of lib/ time zones and certificates, conf/ settings.
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "${WORK:?}"' EXIT
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS || true

# java.desktop. The sources of sun.lwawt come from GitHub, or are in LWAWT.
JMODS="$JDK17/jmods"
TAG=jdk-17.0.2-ga
LW="$WORK/lwawt"
mkdir -p "$LW/sun/lwawt" "$LW/sun/awt" "$WORK/new" "$WORK/jmods"
if [ -n "${LWAWT:-}" ]; then cp -r "$LWAWT/sun" "$LWAWT/javax" "$LW"
else
  for c in awt/FullScreenCapable lwawt/PlatformEventNotifier lwawt/PlatformComponent lwawt/PlatformDropTarget lwawt/PlatformWindow lwawt/SecurityWarningWindow \
      lwawt/LWButtonPeer lwawt/LWCanvasPeer lwawt/LWCheckboxPeer lwawt/LWChoicePeer lwawt/LWComponentPeer lwawt/LWContainerPeer lwawt/LWCursorManager \
      lwawt/LWGraphicsConfig lwawt/LWKeyboardFocusManagerPeer lwawt/LWLabelPeer lwawt/LWLightweightFramePeer lwawt/LWListPeer lwawt/LWMouseInfoPeer \
      lwawt/LWPanelPeer lwawt/LWRepaintArea lwawt/LWScrollBarPeer lwawt/LWScrollPanePeer lwawt/LWTextAreaPeer lwawt/LWTextComponentPeer lwawt/LWTextFieldPeer \
      lwawt/LWToolkit lwawt/LWWindowPeer; do
    echo "url = https://raw.githubusercontent.com/openjdk/jdk17u/$TAG/src/java.desktop/macosx/classes/sun/$c.java"
    echo "output = $LW/sun/$c.java"
  done > "$WORK/curl.txt"
  # Two classes that have a list of all kinds of pictures: IFF ILBM is missing in it
  SOURCE=sun/awt/image/InputStreamImageSource.java REGISTRY=javax/imageio/spi/IIORegistry.java
  # and one that opens the devices for MIDI
  MIDI=javax/sound/midi/MidiSystem.java
  # and the dialog of javax.print
  DIALOG=javax/print/ServiceUI.java
  mkdir -p "$LW/sun/awt/image" "$LW/javax/imageio/spi" "$LW/javax/sound/midi" "$LW/javax/print"
  for c in "$SOURCE" "$REGISTRY" "$MIDI" "$DIALOG"; do
    echo "url = https://raw.githubusercontent.com/openjdk/jdk17u/$TAG/src/java.desktop/share/classes/$c"
    echo "output = $LW/$c"
  done >> "$WORK/curl.txt"
  curl -fsS --retry 5 --parallel -K "$WORK/curl.txt"
  sed -i "s|return new PNGImageDecoder(this, is);|&\\
            } else if (c1 == 'F' \&\& c2 == 'O' \&\& c3 == 'R' \&\& c4 == 'M') { // (JAmiga)\\
                return new sun.awt.amiga.IlbmDecoder(this, is);|" "$LW/$SOURCE"
  sed -i "s|registerServiceProvider(new JPEGImageWriterSpi());|&\\
        registerServiceProvider(new sun.awt.amiga.IlbmReader.Spi()); // (JAmiga)|" "$LW/$REGISTRY"
  sed -i "s|getDefaultDeviceWrapper(Receiver.class);|getDefaultDeviceWrapper(de.jamiga.sound.Defaults.receiverKind()); // (JAmiga)|
    s|= device.getReceiver();|= de.jamiga.sound.Defaults.receiver(device); // (JAmiga)|
    s|= device.getTransmitter();|= de.jamiga.sound.Defaults.transmitter(device); // (JAmiga)|
    s|^        if (connected) {|        Sequencer own = connected ? de.jamiga.sound.Defaults.connected(seq) : null; // (JAmiga)\\
        if (own != null) return own;\\
&|" "$LW/$MIDI"
  sed -i "s|^        DialogOwner dlgOwner = .*|        if (true) return new de.jamiga.print.PrintDialog(services, defaultIndex, attributes).ask(x, y); // (JAmiga)\\
&|" "$LW/$DIALOG"
  # Toolkit.getPrintJob(): twice, the first one would forget the Properties
  sed -i "s|^        return getPrintJob(frame, doctitle, null, null);|        if (GraphicsEnvironment.isHeadless()) throw new IllegalArgumentException(); // (JAmiga)\\
        return de.jamiga.print.OldJob.get(frame, doctitle, props);|
    s|^        PrintJob2D printJob = .*|        if (true) return de.jamiga.print.OldJob.get(frame, doctitle, jobAttributes, pageAttributes); // (JAmiga)\\
&|" "$LW/sun/lwawt/LWToolkit.java"
  # Component.printAll() left out what the peers draw: background and controls
  sed -i "s|^        getTarget().print(g);|        printPeer(g); // (JAmiga)\\
&|
    s|^    protected final void paintPeer(final Graphics g) {|    private void printPeer(Graphics g) {\\
        Rectangle r = getSize();\\
        g.setColor(getBackground());\\
        g.fillRect(0, 0, r.width, r.height);\\
        D delegate = getDelegate();\\
        if (delegate != null) {\\
            // (from the thread of the program, which may print while the other one waits for it)\\
            synchronized (getDelegateLock()) {\\
                delegate.print(g);\\
            }\\
        }\\
        g.setColor(getForeground());\\
        g.setFont(getFont());\\
    }\\
\\
&|" "$LW/sun/lwawt/LWComponentPeer.java"
  [ "$(grep -c printPeer "$LW/sun/lwawt/LWComponentPeer.java")" = 2 ]
  grep -q JAmiga "$LW/$DIALOG" && [ "$(grep -c JAmiga "$LW/sun/lwawt/LWToolkit.java")" = 2 ]
  grep -q JAmiga "$LW/$SOURCE" && grep -q JAmiga "$LW/$REGISTRY" && [ "$(grep -c JAmiga "$LW/$MIDI")" = 4 ]
fi
# Sound: the classes of Java 1.4, without the parts for which OpenJDK has its own
mkdir -p "$LW/de/jamiga/sound"
cp "$ROOT"/classpath/de/jamiga/sound/*.java "$LW/de/jamiga/sound"
rm "$LW/de/jamiga/sound/Providers.java" "$LW/de/jamiga/sound/Converter.java" "$LW/de/jamiga/sound/SoundFileWriter.java"
# Printing, the same way. Text is drawn with OpenJDK's fonts (java17/desktop/de/jamiga/print)
mkdir -p "$LW/de/jamiga/print" "$LW/de/jamiga/io" "$WORK/new/de/jamiga/io"
for c in "$ROOT"/classpath/de/jamiga/print/*.java; do
  case ${c##*/} in Letters.java|PaperMetrics.java|PrintContext.java) continue ;; esac
  [ -f "$ROOT/java17/desktop/de/jamiga/print/${c##*/}" ] || cp "$c" "$LW/de/jamiga/print"
done
cp "$ROOT/classpath/de/jamiga/io/Words.java" "$LW/de/jamiga/io"
cp -r "$ROOT/classpath/de/jamiga/io/words" "$LW/de/jamiga/io"
cp -r "$ROOT/classpath/de/jamiga/io/words" "$WORK/new/de/jamiga/io"
# java.xml: "file:/Work:/x.xml" is a whole path here and not one with a letter for
# the drive, which this class would put behind the current drawer
RESOLVER=com/sun/org/apache/xml/internal/utils/SystemIDResolver
mkdir -p "$WORK/xmlsrc/${RESOLVER%/*}" "$WORK/xmlnew"
if [ -n "${LWAWT:-}" ]; then cp "$LWAWT/java.xml/$RESOLVER.java" "$WORK/xmlsrc/$RESOLVER.java"
else curl -fsS --retry 5 -o "$WORK/xmlsrc/$RESOLVER.java" "https://raw.githubusercontent.com/openjdk/jdk17u/$TAG/src/java.xml/share/classes/$RESOLVER.java"; fi
sed -i "s|if (secondColonIndex > 0)\$|if (secondColonIndex > 0 \&\& File.separatorChar != '/') // (JAmiga)|" "$WORK/xmlsrc/$RESOLVER.java"
grep -q JAmiga "$WORK/xmlsrc/$RESOLVER.java"
"$JDK17/bin/javac" -XDignore.symbol.file -nowarn -encoding UTF-8 --patch-module "java.xml=$WORK/xmlsrc" -d "$WORK/xmlnew" "$WORK/xmlsrc/$RESOLVER.java"
# java.prefs: a program reads again what another one has saved meanwhile only if
# nothing has changed (also elsewhere, seen with JDK 17 on Linux), so the values of
# two programs replace each other
PREFS=java/util/prefs/FileSystemPreferences
mkdir -p "$WORK/prefssrc/${PREFS%/*}" "$WORK/prefsnew"
if [ -n "${LWAWT:-}" ]; then cp "$LWAWT/java.prefs/$PREFS.java" "$WORK/prefssrc/$PREFS.java"
else
  curl -fsS --retry 5 -o "$WORK/prefssrc/$PREFS.java" "https://raw.githubusercontent.com/openjdk/jdk17u/$TAG/src/java.prefs/unix/classes/$PREFS.java"
  sed -i "s/\(RootModified = [a-z]*RootModTime\) == nmt;/\1 != nmt; \/\/ (JAmiga)/" "$WORK/prefssrc/$PREFS.java"
fi
[ "$(grep -c JAmiga "$WORK/prefssrc/$PREFS.java")" = 2 ]
"$JDK17/bin/javac" -XDignore.symbol.file -nowarn -encoding UTF-8 --patch-module "java.prefs=$WORK/prefssrc" -d "$WORK/prefsnew" "$WORK/prefssrc/$PREFS.java"
# java.base: a program that lists all classes (NetBeans does when it opens a project)
# waits for the names, which are put together from single bytes: three times each
# here, with all drawers above it, although they lie in the drawer that is listed
READER=jdk/internal/jimage/ImageReader
mkdir -p "$WORK/basesrc/${READER%/*}"
if [ -n "${LWAWT:-}" ]; then cp "$LWAWT/java.base/$READER.java" "$WORK/basesrc/$READER.java"
else
  curl -fsS --retry 5 -o "$WORK/basesrc/$READER.java" "https://raw.githubusercontent.com/openjdk/jdk17u/$TAG/src/java.base/share/classes/$READER.java"
  sed -i -e 's|^\( *\)String path = childloc.getFullName();|\1if (loc.getModuleOffset() != 0 \&\& childloc.getModuleOffset() != loc.getModuleOffset()) { // (JAmiga)\n\1    Resource res = new Resource(name + "/" + getBaseExt(childloc), childloc, imageFileAttributes());\n\1    dir.addChild(res);\n\1    nodes.put(res.getName(), res);\n\1    return;\n\1}\n&|' \
    -e 's|^\( *\)static Resource create(Directory parent, ImageLocation loc,.*|\1Resource(String name, ImageLocation loc, BasicFileAttributes fileAttrs) { // (JAmiga)\n\1    super(name, fileAttrs);\n\1    this.loc = loc;\n\1}\n\n&|' "$WORK/basesrc/$READER.java"
fi
[ "$(grep -c JAmiga "$WORK/basesrc/$READER.java")" = 2 ]
[ -z "${KEEP_LWAWT:-}" ] || { cp -r "$LW" "$KEEP_LWAWT"; cp -r "$WORK/xmlsrc" "$KEEP_LWAWT/java.xml"; cp -r "$WORK/prefssrc" "$KEEP_LWAWT/java.prefs"; cp -r "$WORK/basesrc" "$KEEP_LWAWT/java.base"; }	# for the archive with the source
"$JDK17/bin/javac" -XDignore.symbol.file -nowarn -encoding UTF-8 --patch-module "java.desktop=$ROOT/java17/desktop:$LW" -d "$WORK/new" \
  $(find "$ROOT/java17/desktop" "$LW" -name '*.java') 2>&1 | grep -v '^Note' || true
[ -f "$WORK/new/sun/awt/amiga/AmigaToolkit.class" ]
"$JDK17/bin/jmod" extract --dir "$WORK/desktop" "$JMODS/java.desktop.jmod" &
"$JDK17/bin/jmod" extract --dir "$WORK/xml" "$JMODS/java.xml.jmod" &
"$JDK17/bin/jmod" extract --dir "$WORK/prefs" "$JMODS/java.prefs.jmod" &
"$JDK17/bin/jmod" extract --dir "$WORK/base" "$JMODS/java.base.jmod"
wait
(cd "$WORK/desktop/classes" && rm -rf sun/awt/X11 sun/awt/X11* sun/java2d/x11 sun/java2d/xr sun/java2d/opengl sun/awt/UNIXToolkit* sun/awt/screencast \
  com/sun/media/sound/DirectAudioDevice* com/sun/media/sound/PortMixer* com/sun/media/sound/MidiInDevice* com/sun/media/sound/MidiOutDevice* \
  com/sun/media/sound/AbstractMidiDeviceProvider* com/sun/media/sound/RealTimeSequencer* com/sun/media/sound/JavaSoundAudioClip*)
cp -r "$WORK/new/." "$WORK/desktop/classes"
# What plays. (OpenJDK asks the last one first. Its synthesizer in Java stays
# as a second one, its readers for sounds are asked before that of JAmiga,
# which also knows 8SVX. SoftMidiAudioFileReader takes MIDI files for sounds and
# would calculate the music in Java.)
S=com.sun.media.sound J=de.jamiga.sound
python3 "$ROOT/ci/java17-provides.py" "$WORK/desktop/classes/module-info.class" \
  javax.sound.sampled.spi.MixerProvider -$S.DirectAudioDeviceProvider -$S.PortMixerProvider +$J.AmigaMixerProvider \
  javax.sound.sampled.spi.AudioFileReader ^$J.SoundFileReader -$S.SoftMidiAudioFileReader \
  javax.sound.midi.spi.MidiFileReader +$J.MidiFile \
  javax.sound.midi.spi.MidiDeviceProvider -$S.MidiInDeviceProvider -$S.MidiOutDeviceProvider -$S.RealTimeSequencerProvider +$J.MidiProvider \
  javax.print.PrintServiceLookup -sun.print.PrintServiceLookupProvider +de.jamiga.print.SystemPrinters \
  javax.print.StreamPrintServiceFactory -sun.print.PSStreamPrinterFactory '+de.jamiga.print.FileService$PostScript' '+de.jamiga.print.FileService$PDF'
# java.base: ProcessImpl, which starts commands of AmigaDOS, and the class from above
rm "$WORK/base/classes/java/lang/"ProcessImpl*.class
"$JDK17/bin/javac" -XDignore.symbol.file -XDstringConcat=inline -nowarn -encoding UTF-8 --patch-module "java.base=$ROOT/java17/base:$WORK/basesrc" -d "$WORK/base/classes" $(find "$ROOT/java17/base" "$WORK/basesrc" -name '*.java')
"$JDK17/bin/java" --add-exports java.base/jdk.internal.org.objectweb.asm=ALL-UNNAMED "$ROOT/ci/Java17Streams.java" "$WORK/base/classes/java/io/ObjectStreamClass.class"
cp -r "$WORK/xmlnew/." "$WORK/xml/classes"
cp -r "$WORK/prefsnew/." "$WORK/prefs/classes"
python3 "$ROOT/ci/java17-nohashes.py" "$WORK/base/classes/module-info.class"
"$JDK17/bin/jmod" create --class-path "$WORK/desktop/classes" --legal-notices "$WORK/desktop/legal" --config "$WORK/desktop/conf" "$WORK/jmods/java.desktop.jmod" &
"$JDK17/bin/jmod" create --class-path "$WORK/xml/classes" --legal-notices "$WORK/xml/legal" "$WORK/jmods/java.xml.jmod" &
"$JDK17/bin/jmod" create --class-path "$WORK/prefs/classes" --legal-notices "$WORK/prefs/legal" "$WORK/jmods/java.prefs.jmod" &
"$JDK17/bin/jmod" create --class-path "$WORK/base/classes" --legal-notices "$WORK/base/legal" --config "$WORK/base/conf" --libs "$WORK/base/lib" "$WORK/jmods/java.base.jmod"
wait
for m in "$JMODS"/*.jmod; do [ -f "$WORK/jmods/$(basename "$m")" ] || ln -s "$m" "$WORK/jmods"; done

# Those without what looks into the VM. Languages: those of the
# Amiga catalogs
MODULES=java.base,java.desktop,java.datatransfer,java.logging,java.net.http,java.xml,java.compiler,java.sql,java.naming,jdk.naming.rmi,java.prefs,java.rmi,java.scripting,java.instrument,java.management,java.management.rmi,java.security.jgss,java.sql.rowset,java.transaction.xa,java.xml.crypto,jdk.management,jdk.jdi,jdk.xml.dom,jdk.unsupported,jdk.crypto.ec,jdk.httpserver,jdk.localedata,jdk.zipfs
LOCALES=en,de,fr,it,es,pt,nl,da,sv,no,fi,pl,cs,hu,sl,hr,tr,el,ru
# order.txt: the classes that programs load first go to the front of the file (from a
# VM built with -DIMAGE_LIST, see image.c)
# (jlink also adds the forms of java.lang.invoke that most programs need)
"$JDK17/bin/jlink" --endian big --order-resources="@$ROOT/java17/order.txt" --module-path "$WORK/jmods" --add-modules "$MODULES" --include-locales="$LOCALES" --output "$WORK/jre"
rm -rf "${OUT:?}/licence" "${OUT:?}/lib" "${OUT:?}/conf"
mkdir "$OUT/lib"
cp -rL "$WORK/jre/lib/modules" "$WORK/jre/lib/jrt-fs.jar" "$WORK/jre/lib/tzdb.dat" "$WORK/jre/lib/security" "$OUT/lib"
cp -rL "$WORK/jre/conf" "$OUT/conf"
cp "$WORK/jre/release" "$OUT/release"
cp -rL "$WORK/jre/legal" "$OUT/licence"
# Fonts (package fonts-dejavu-core, or FONTS)
FONTS=${FONTS:-/usr/share/fonts/truetype/dejavu}
mkdir "$OUT/lib/fonts"
cp "$FONTS"/DejaVuSans.ttf "$FONTS"/DejaVuSans-Bold.ttf "$FONTS"/DejaVuSerif.ttf "$FONTS"/DejaVuSerif-Bold.ttf "$FONTS"/DejaVuSansMono.ttf "$FONTS"/DejaVuSansMono-Bold.ttf "$OUT/lib/fonts"
mkdir "$OUT/licence/fonts" "$OUT/licence/freetype" "$OUT/licence/jpeg" "$OUT/licence/lcms"
cp "$ROOT/java17/dejavu.txt" "$OUT/licence/fonts/LICENSE"
cp "$ROOT/java17/freetype/FTL.TXT" "$ROOT/java17/freetype/LICENSE.TXT" "$OUT/licence/freetype"
cp "$ROOT/java17/jpeg/README" "$ROOT/java17/jpeg/README.JAmiga" "$OUT/licence/jpeg"
cp "$ROOT/java17/lcms/LICENSE" "$ROOT/java17/lcms/README.JAmiga" "$OUT/licence/lcms"
[ ! -f "$WORK/jre/lib/psfontj2d.properties" ] || cp "$WORK/jre/lib/psfontj2d.properties" "$OUT/lib"
chmod -R u+w "$OUT/lib" "$OUT/conf" "$OUT/licence"
ls -l "$OUT/lib/modules"
