#!/bin/sh
# Builds a reduced GNU Classpath 0.12 plus JAmiga's own classes into
# ./classpath-build, compiled for Java 1.4. Copy that folder to where the
# VM looks for classes (CLASSPATH, default "classes.zip,classpath/"), or
# use ./classes.zip, which is built as well.
# Only java.lang, java.io, java.util and what they reference are built,
# plus the charset coders that are loaded by name, and AWT with WITH_AWT=1.
# classpath-0.92.tar.gz must be next to the tarball (ci/fetch-classpath.sh
# does that): java.net.URI and, with WITH_AWT=1, Swing come from there, see
# ci/net.py and ci/swing.py. Swing gets a file of its own, swing.zip, and the
# packages of ci/extra.py (XML, preferences, java.beans, java.sql, sound, https) extra.zip.
# lines.dat has the line numbers of all these classes (ci/lines.py).
# With WITH_AWT=1 classpath-0.98.tar.gz is needed too, for HTML (ci/html.py).
# certifi.whl has the root certificates for https (ci/cacerts.py).
# Usage: ci/classpath.sh <classpath-0.12.tar.gz>
# Needs a JDK 8 javac on PATH.
set -eu
TARBALL=$1
SWING=$(dirname "$1")/classpath-0.92.tar.gz
HTML=$(dirname "$1")/classpath-0.98.tar.gz
CERTS=$(dirname "$1")/certifi.whl
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
tar xzf "$TARBALL" -C "$WORK"
CP=$(echo "$WORK"/classpath-*)

# gnu/classpath/Configuration.java, configured as in README section 1.2
CFG=$CP/gnu/classpath/Configuration.java
sed -e 's/@[A-Za-z_]*@/false/g' "$CFG.in" > "$CFG"
set_cfg() { sed -i -E "s|^( *[A-Za-z]+ $1 *=).*;|\1 $2;|" "$CFG"; }
set_cfg CLASSPATH_HOME '"classpath"'
set_cfg CLASSPATH_VERSION '"0.12"'
set_cfg DEBUG false
set_cfg INIT_LOAD_LIBRARY true
set_cfg HAVE_NATIVE_GET_PROXY_CLASS false
set_cfg HAVE_NATIVE_GET_PROXY_DATA false
set_cfg HAVE_NATIVE_GENERATE_PROXY_CLASS false
set_cfg default_awt_peer_toolkit '"de.jamiga.intuition.peer.IntuiToolkit"'
set_cfg JAVA_LANG_SYSTEM_EXPLICIT_INITIALIZATION false
grep -nE "^ *[A-Za-z]+ [A-Za-z_]+ *=" "$CFG"

# java.lang.reflect.Array: its natives are in the VM, there is no
# javalangreflect.library (loading it printed "Cannot open Library")
sed -i '/System.loadLibrary("javalangreflect");/d' "$CP/java/lang/reflect/Array.java"

# java.io.PrintWriter: checkError() after close() reported an error
python3 - "$CP/java/io/PrintWriter.java" <<'PY'
import sys
s = open(sys.argv[1], encoding='latin-1').read()
for old, new in (("  private boolean error;\n", "  private boolean error;\n\n  private boolean closed;\n"),
                 ("    flush();\n    return error;\n", "    if (! closed)\n      flush();\n    return error;\n"),
                 ("	out.close();\n", "	closed = true;\n	out.close();\n")):
    assert s.count(old) == 1, old
    s = s.replace(old, new)
open(sys.argv[1], 'w', encoding='latin-1').write(s)
PY

# java.io.PrintStream: every print() went PrintWriter -> encoder ->
# ForwardStream -> PrintStream.write(), which flushed the whole chain before
# and after each piece, so a println() made two console writes and about
# ten flush calls (~116 ms per line on a 14 MHz 68020). Bytes forwarded
# from the PrintWriter now only fill the buffer; print() and println()
# flush once at the end, as before when auto-flush is on.
python3 - "$CP/java/io/PrintStream.java" <<'PY'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
def rep(old, new):
    global s
    assert old in s, old
    s = s.replace(old, new, 1)
rep("  private boolean closed;\n", "  private boolean closed;\n\n  /** true while the PrintWriter hands bytes to write() (see ForwardStream) */\n  private boolean forwarding;\n")
for sig, call in (("write (byte[] b) throws IOException", "PrintStream.this.write (b);"),
                  ("write (byte[] b, int off, int len) throws IOException", "PrintStream.this.write (b, off, len);"),
                  ("write (int b) throws IOException", "PrintStream.this.write (b);")):
    rep("    public void " + sig + "\n    {\n\t" + call + "\n    }",
        "    public void " + sig + "\n    {\n\tforwarding = true;\n\ttry\n\t  {\n\t    " + call + "\n\t  }\n\tfinally\n\t  {\n\t    forwarding = false;\n\t  }\n    }")
rep("    // things get written in the right order.\n    flush();\n\n    try\n      {\n        out.write (oneByte & 0xff);\n        \n        if (auto_flush && (oneByte == '\\n'))",
    "    // things get written in the right order.\n    if (!forwarding)\n      flush();\n\n    try\n      {\n        out.write (oneByte & 0xff);\n        \n        if (auto_flush && !forwarding && (oneByte == '\\n'))")
rep("    // things get written in the right order.\n    flush();\n\n    try\n      {\n        out.write (buffer, offset, len);\n        \n        if (auto_flush)",
    "    // things get written in the right order.\n    if (!forwarding)\n      flush();\n\n    try\n      {\n        out.write (buffer, offset, len);\n        \n        if (auto_flush && !forwarding)")
rep("  public void print (char[] charArray)\n  {\n    pw.print (charArray);\n  }",
    "  public void print (char[] charArray)\n  {\n    pw.print (charArray);\n\n    if (auto_flush)\n      flush ();\n  }")
open(p, 'w', encoding='latin-1').write(s)
PY

# In the console, letters that ISO 8859-1 does not have look like others
# (de.jamiga.io.Latin), not like question marks
python3 - "$CP/java/io/PrintStream.java" "$CP/gnu/java/io/encode/EncoderEightBitLookup.java" <<'PY'
import sys
def patch(p, old, new):
    s = open(p, encoding='latin-1').read()
    assert s.count(old) == 1, old
    open(p, 'w', encoding='latin-1').write(s.replace(old, new))
patch(sys.argv[1], """    ForwardStream ()
    {
    }
""", """    ForwardStream ()
    {
    }

    /** For EncoderEightBitLookup */
    public String toString ()
    {
      return PrintStream.this == System.out || PrintStream.this == System.err ? "console" : super.toString ();
    }
""")
patch(sys.argv[2], """  convertToBytes(buf, offset, len, bbuf, 0);
""", """  for (int i = offset; i < offset + len; i++)
    if (buf[i] > 0xff)
      {
        // (toString() of a ByteArrayOutputStream is all of it)
        if (! (out instanceof java.io.ByteArrayOutputStream) && out.toString().equals("console"))
          {
            char[] like = new char[len];
            for (int k = 0; k < len; k++)
              like[k] = de.jamiga.io.Latin.map(buf[offset + k]);
            buf = like;
            offset = 0;
          }
        break;
      }
  out.write(bbuf, 0, encode(buf, offset, len, bbuf, 0));
""")
# What the encoding does not have becomes "?" (String.getBytes() returned
# null), and only one for the two halves of a pair
patch(sys.argv[2], """  out.write(bbuf);
""", "")
patch(sys.argv[2], """  return(len);
""", """  int n = len;
  for (int i = offset + 1; i < offset + len; i++)
    if (isPair(buf, i))
      n--;
  return n;
""")
patch(sys.argv[2], """              if (bad_char_set)
                bbuf[bbuf_offset + i] = encoding_table[bad_char];
              else
                throw new CharConversionException("Encountered unencodable character: " + buf[buf_offset + i]);
""", """              if (i > 0 && isPair(buf, buf_offset + i))
                bbuf_offset--;
              else
                bbuf[bbuf_offset + i] = bad_char_set ? encoding_table[bad_char] : (byte) '?';
""")
s = open(sys.argv[2], encoding='latin-1').read()
i = s.index("public byte[]\nconvertToBytes(")
j = s.index("  return(bbuf);", i)
k = s.rindex("/**", 0, i)
s = s[:k] + """private static boolean isPair(char[] buf, int i)
{
  return buf[i] >= 0xDC00 && buf[i] < 0xE000 && buf[i - 1] >= 0xD800 && buf[i - 1] < 0xDC00;
}

public byte[]
convertToBytes(char[] buf, int offset, int len)
{
  byte[] bbuf = new byte[len];
  int n = encode(buf, offset, len, bbuf, 0);
  if (n < len)
    {
      byte[] b = new byte[n];
      System.arraycopy(bbuf, 0, b, 0, n);
      return b;
    }
  return bbuf;
}

public byte[]
convertToBytes(char[] buf, int buf_offset, int len, byte[] bbuf, int bbuf_offset)
{
  encode(buf, buf_offset, len, bbuf, bbuf_offset);
  return bbuf;
}

/** Returns the number of bytes */
""" + s[i:j].replace("public byte[]\nconvertToBytes(", "private int\nencode(").replace(" throws CharConversionException", "") \
    .replace("  for (int i = 0; i < len; i++)\n", "  int start = bbuf_offset;\n  for (int i = 0; i < len; i++)\n", 1) + "  return bbuf_offset + len - start;" + s[j + len("  return(bbuf);"):]
open(sys.argv[2], 'w', encoding='latin-1').write(s)
PY

# java.util.zip.ZipFile: the central directory was read with two or three file
# accesses per entry. Now it goes through a buffer (javac reads the 2600
# entries of classes.zip and swing.zip with it).
python3 - "$CP/java/util/zip/ZipFile.java" <<'PY'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
def rep(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)
rep("""    raf.seek(centralOffset);
    
    byte[] buffer = new byte[16];
""", """    raf.seek(centralOffset);
    
    byte[] buffer = new byte[4096];
    int pos0 = 0, end = 0;
""")
start = s.index("      \traf.readFully(ebs);\n\tif (readLeInt(ebs, 0) != CENSIG)")
stop = s.index("\tentry.offset = offset;\n", start)
s = s[:start] + """	if (end - pos0 < CENHDR)
	  {
	    end = fill(buffer, pos0, end, CENHDR);
	    pos0 = 0;
	  }
	if (readLeInt(buffer, pos0) != CENSIG)
	  throw new ZipException("Wrong Central Directory signature: " + name);

	int method = readLeShort(buffer, pos0 + CENHOW);
	int dostime = readLeInt(buffer, pos0 + CENTIM);
	int crc = readLeInt(buffer, pos0 + CENCRC);
	int csize = readLeInt(buffer, pos0 + CENSIZ);
	int size = readLeInt(buffer, pos0 + CENLEN);
	int nameLen = readLeShort(buffer, pos0 + CENNAM);
	int extraLen = readLeShort(buffer, pos0 + CENEXT);
	int commentLen = readLeShort(buffer, pos0 + CENCOM);
	int offset = readLeInt(buffer, pos0 + CENOFF);
	pos0 += CENHDR;

	int rest = nameLen + extraLen + commentLen;
	if (end - pos0 < rest)
	  {
	    if (rest > buffer.length)
	      {
		byte[] larger = new byte[rest];
		System.arraycopy(buffer, pos0, larger, 0, end - pos0);
		buffer = larger;
		end -= pos0;
		pos0 = 0;
	      }
	    end = fill(buffer, pos0, end, rest);
	    pos0 = 0;
	  }
	String name = new String(buffer, 0, pos0, nameLen);
	pos0 += nameLen;

	ZipEntry entry = new ZipEntry(name);
	entry.setMethod(method);
	entry.setCrc(crc & 0xffffffffL);
	entry.setSize(size & 0xffffffffL);
	entry.setCompressedSize(csize & 0xffffffffL);
	entry.setDOSTime(dostime);
	if (extraLen > 0)
	  {
	    byte[] extra = new byte[extraLen];
	    System.arraycopy(buffer, pos0, extra, 0, extraLen);
	    entry.setExtra(extra);
	    pos0 += extraLen;
	  }
	if (commentLen > 0)
	  {
	    entry.setComment(new String(buffer, pos0, commentLen));
	    pos0 += commentLen;
	  }
""" + s[stop:]
rep("""  /**
   * Closes the ZipFile.  This also closes all input streams given by
""", """  /**
   * Moves the bytes from pos to end to the front of the buffer and reads on
   * until it has at least the given number of bytes.
   *
   * @return the new end.
   */
  private int fill(byte[] buffer, int pos, int end, int wanted)
    throws IOException
  {
    end -= pos;
    System.arraycopy(buffer, pos, buffer, 0, end);
    while (end < wanted)
      {
	int count = raf.read(buffer, end, buffer.length - end);
	if (count <= 0)
	  throw new EOFException(name);
	end += count;
      }
    return end;
  }

  /**
   * Closes the ZipFile.  This also closes all input streams given by
""")
open(p, 'w', encoding='latin-1').write(s)
PY

# java.awt.KeyboardFocusManager: getCurrentKeyboardFocusManager() created
# the manager unsynchronized, so when the window's event thread and main
# asked at the same time each got its own one, and the loser threw
# "SecurityException: ... isn't associated with the current thread group"
# (TestGraphics start in vAmiga, about every second run). The map is now
# only touched under its own lock, and the first manager stored wins.
# (A synchronized static method deadlocked against the AWT start-up.)
python3 - "$CP/java/awt/KeyboardFocusManager.java" <<'PY'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
def rep(old, new):
    global s
    assert old in s, old
    s = s.replace(old, new, 1)
rep("""    ThreadGroup currentGroup = Thread.currentThread ().getThreadGroup ();

    if (currentKeyboardFocusManagers.get (currentGroup) == null)
      setCurrentKeyboardFocusManager (null);

    return (KeyboardFocusManager) currentKeyboardFocusManagers.get (currentGroup);""",
"""    ThreadGroup currentGroup = Thread.currentThread ().getThreadGroup ();
    Object manager;

    synchronized (currentKeyboardFocusManagers)
      {
        manager = currentKeyboardFocusManagers.get (currentGroup);
      }
    if (manager != null)
      return (KeyboardFocusManager) manager;

    KeyboardFocusManager created = new DefaultKeyboardFocusManager ();
    synchronized (currentKeyboardFocusManagers)
      {
        manager = currentKeyboardFocusManagers.get (currentGroup);
        if (manager == null)
          {
            currentKeyboardFocusManagers.put (currentGroup, created);
            manager = created;
          }
      }
    return (KeyboardFocusManager) manager;""")
rep("""    currentKeyboardFocusManagers.put (currentGroup, manager);
  }""", """    synchronized (currentKeyboardFocusManagers)
      {
        currentKeyboardFocusManagers.put (currentGroup, manager);
      }
  }""")
rep("""    KeyboardFocusManager managerForCallingThread
      = (KeyboardFocusManager) currentKeyboardFocusManagers.get (currentGroup);""",
"""    KeyboardFocusManager managerForCallingThread;
    synchronized (currentKeyboardFocusManagers)
      {
        managerForCallingThread
          = (KeyboardFocusManager) currentKeyboardFocusManagers.get (currentGroup);
      }""")
open(p, 'w', encoding='latin-1').write(s)
PY

# java.awt.DefaultKeyboardFocusManager: a component that was removed from its
# window before its FOCUS_GAINED came ended in a ClassCastException.
python3 - "$CP/java/awt/DefaultKeyboardFocusManager.java" <<'PY'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
for old, new in [
("""            Window toplevel = parent == null ?
              (Window) target : (Window) parent;
""", """            Window toplevel = parent != null ? (Window) parent :
              target instanceof Window ? (Window) target : null;
"""),
("""            if (focusOwner != null
                && ! (focusOwner instanceof Window))
              toplevel""", """            if (toplevel != null && focusOwner != null
                && ! (focusOwner instanceof Window))
              toplevel""")]:
    assert s.count(old) == 1, old
    s = s.replace(old, new)
open(p, 'w', encoding='latin-1').write(s)
PY

# java.awt.DefaultKeyboardFocusManager: key events only went to the
# permanent focus owner, and a Window can never become one here, so a Frame
# without focusable children (the usual game or canvas window) never got a
# keyPressed(). Without a focus owner the key now goes to its source, the
# window the peer posted it for.
python3 - "$CP/java/awt/DefaultKeyboardFocusManager.java" <<'PY'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
old = """        Component focusOwner = getGlobalPermanentFocusOwner ();

        if (focusOwner != null)
          processKeyEvent (focusOwner, (KeyEvent) e);"""
assert old in s
s = s.replace(old, """        Component focusOwner = getGlobalPermanentFocusOwner ();
        if (focusOwner == null && e.getSource () instanceof Component)
          focusOwner = (Component) e.getSource ();

        if (focusOwner != null)
          processKeyEvent (focusOwner, (KeyEvent) e);""", 1)
old = """    Component focusOwner = getGlobalPermanentFocusOwner ();

    if (focusOwner != null)
      redispatchEvent(focusOwner, e);"""
assert old in s
s = s.replace(old, """    Component focusOwner = getGlobalPermanentFocusOwner ();
    if (focusOwner == null && e.getSource () instanceof Component)
      focusOwner = (Component) e.getSource ();

    if (focusOwner != null)
      redispatchEvent(focusOwner, e);""", 1)
# The TreeSet of delayed key events is made when first needed: creating it
# in the constructor loaded TreeSet, TreeMap and three more classes at
# every AWT start, before the first window could open.
old = "  private SortedSet delayRequests = new TreeSet ();"
assert old in s
s = s.replace(old, """  private SortedSet delayRequests;

  private synchronized SortedSet delayRequests ()
  {
    if (delayRequests == null)
      delayRequests = new TreeSet ();
    return delayRequests;
  }""", 1)
assert s.count("delayRequests.") == 9
s = s.replace("delayRequests.", "delayRequests ().")
open(p, 'w', encoding='latin-1').write(s)
PY

# java.util.zip.DeflaterEngine: with the levels 1 to 3 a block that a repeated
# piece had filled went on: ArrayIndexOutOfBoundsException.
python3 - "$CP/java/util/zip/DeflaterEngine.java" <<'PY'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
a = s.index("  private boolean deflateFast(")
for old, new in (("\t    huffman.tallyDist(strstart - matchStart, matchLen);\n",
                  "\t    boolean full = huffman.tallyDist(strstart - matchStart, matchLen);\n"),
                 ("\t    continue;\n", "\t    if (! full)\n\t      continue;\n")):
    i = s.index(old, a)
    s = s[:i] + new + s[i + len(old):]
open(p, 'w', encoding='latin-1').write(s)
PY

# java.awt: what the controls and dialogs need.
# - Container.paint() painted heavyweight children as well (the Intuition
#   peers do that, in the right place and with their own clip), and
#   getComponent() took the tree lock, which a thread that waits for a
#   window's listener can hold.
# - Dialog.show() waited for a modal dialog with the dialog's monitor and
#   started a second event queue with its own thread for the time. Now the
#   event thread goes on with its queue inside show(): one process less,
#   and events stay in one thread.
# - Component.getGraphics() of a closed dialog drew into the owner window,
#   Window.requestFocus() ended in a NullPointerException.
# - TextComponent.select() compared with the old end of the selection.
# - List.select() did nothing before the window was open.
# - A Checkbox that is created or set "on" becomes the selected one of its
#   group; Button.setLabel() leaves a chosen action command alone, and a
#   new text invalidates the layout; MenuBar.getMenu() knows the help menu, which getMenuCount()
#   counts; EventQueue.peekEvent(int) looped forever.
# BufferedImage: createGraphics() draws into bitplanes of the toolkit, see
# de.jamiga.intuition.peer.BufferedPicture. ImageState tells when they and
# the pixels are to be copied to the other. The two missing types are added.
python3 - "$CP/java/awt/image/BufferedImage.java" <<'PY'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
def rep(old, new, count=1):
    global s
    assert s.count(old) == count, (s.count(old), old)
    s = s.replace(old, new)
rep("import gnu.java.awt.ComponentDataBlitOp;", "import gnu.java.awt.ComponentDataBlitOp;\nimport gnu.java.awt.image.ImageState;")
rep("  Vector observers;\n", """  Vector observers;
  /** Whether the pixels are newer than what is drawn, or the other way round */
  private final ImageState state = new ImageState();
""")
for call in ("""    init(indexcolormodel,
""", """    init(colormodel, writableraster,"""):
    rep(call, "    state.written = true;\n" + call)
rep("""	 TYPE_CUSTOM);
    // TODO: perhaps try to identify type?
  }
""", """	 typeOf(colormodel, writableraster, premultiplied));
  }

  private static int typeOf(ColorModel cm, WritableRaster raster, boolean premultiplied)
  {
    if (raster.getDataBuffer() instanceof DataBufferByte
        && raster.getSampleModel() instanceof ComponentSampleModel)
      {
        int[] order = ((ComponentSampleModel) raster.getSampleModel()).getBandOffsets();
        if (cm instanceof IndexColorModel)
          {
            IndexColorModel m = (IndexColorModel) cm;
            if (order.length != 1 || m.getPixelSize() != 8)
              return TYPE_CUSTOM;
            boolean grey = m.getMapSize() == 256;
            for (int i = 0; grey && i < 256; i++)
              grey = m.getRGB(i) == (0xff000000 | i * 0x10101);
            return grey ? TYPE_BYTE_GRAY : TYPE_BYTE_INDEXED;
          }
        if (!cm.getColorSpace().isCS_sRGB())
          return TYPE_CUSTOM;
        int d = order.length - 3;
        if (d < 0 || d > 1 || cm.hasAlpha() != (d == 1) || order[0] != d + 2
            || order[1] != d + 1 || order[2] != d || d == 1 && order[3] != 0)
          return TYPE_CUSTOM;
        return d == 0 ? TYPE_3BYTE_BGR : premultiplied ? TYPE_4BYTE_ABGR_PRE : TYPE_4BYTE_ABGR;
      }
    if (!(cm instanceof DirectColorModel)
        || cm.getTransferType() != DataBuffer.TYPE_INT)
      return TYPE_CUSTOM;
    DirectColorModel d = (DirectColorModel) cm;
    if (d.getGreenMask() != 0xff00)
      return TYPE_CUSTOM;
    if (d.getRedMask() == 0xff0000 && d.getBlueMask() == 0xff)
      switch (d.getAlphaMask())
        {
        case 0:
          return TYPE_INT_RGB;
        case 0xff000000:
          return premultiplied ? TYPE_INT_ARGB_PRE : TYPE_INT_ARGB;
        }
    else if (d.getRedMask() == 0xff && d.getBlueMask() == 0xff0000
             && d.getAlphaMask() == 0)
      return TYPE_INT_BGR;
    return TYPE_CUSTOM;
  }
""")
rep("""      case TYPE_INT_BGR:
	String msg =
	  "FIXME: Programmer is confused. Why (and how) does a " +
	  "TYPE_INT_BGR image use ComponentColorModel to store " +
	  "8-bit values? Is data type TYPE_INT or TYPE_BYTE. What " +
	  "is the difference between TYPE_INT_BGR and TYPE_3BYTE_BGR?";
	throw new UnsupportedOperationException(msg);
""", """      case TYPE_INT_BGR:
	cm = new DirectColorModel(cs, 24, 0xff, 0xff00, 0xff0000, 0, false,
				  DataBuffer.TYPE_INT);
	break;
""")
rep("bits4 = { 8, 8, 8 }", "bits4 = { 8, 8, 8, 8 }")
rep("""      case TYPE_BYTE_BINARY:
	byte[] vals""", """      case TYPE_BYTE_GRAY:
	byte[] grey = new byte[256];
	for (int i = 0; i < 256; i++)
	  grey[i] = (byte) i;
	cm = new IndexColorModel(8, 256, grey, grey, grey);
	break;
      case TYPE_BYTE_BINARY:
	byte[] vals""")
rep("""      case TYPE_4BYTE_ABGR_PRE:
      case TYPE_BYTE_GRAY:
      case""", """      case TYPE_4BYTE_ABGR_PRE:
      case""")
rep("""	case TYPE_BYTE_GRAY:
	  bits = bits1byte;
	  break;
""", "")
rep("""    init(cm,
	 cm.createCompatibleWritableRaster(w, h),
""", """    // Blue comes first in the memory, as the names say
    WritableRaster pixels;
    if (type == TYPE_3BYTE_BGR)
      pixels = Raster.createInterleavedRaster(DataBuffer.TYPE_BYTE, w, h, 3 * w, 3,
                                              new int[] { 2, 1, 0 }, null);
    else if (type == TYPE_4BYTE_ABGR || type == TYPE_4BYTE_ABGR_PRE)
      pixels = Raster.createInterleavedRaster(DataBuffer.TYPE_BYTE, w, h, 4 * w, 4,
                                              new int[] { 3, 2, 1, 0 }, null);
    else
      pixels = cm.createCompatibleWritableRaster(w, h);

    init(cm,
	 pixels,
""")
rep("""	String msg2 = "type not implemented yet";
	throw new UnsupportedOperationException(msg2);
	// FIXME: build color-cube and create color model
""", """	// 6 x 6 x 6 colours and 40 grey tones
	byte[] red = new byte[256], green = new byte[256], blue = new byte[256];
	for (int i = 0; i < 216; i++)
	  {
	    red[i] = (byte) (i / 36 * 51);
	    green[i] = (byte) (i / 6 % 6 * 51);
	    blue[i] = (byte) (i % 6 * 51);
	  }
	for (int i = 0; i < 40; i++)
	  red[216 + i] = green[216 + i] = blue[216 + i] = (byte) (6 + i * 6);
	cm = new IndexColorModel(8, 256, red, green, blue);
	break;
""")
def first(method, what):
    # what: the first line of the method
    global s
    i = s.index(method)
    i = s.index("{\n", i) + 2
    s = s[:i] + "    " + what + ";\n" + s[i:]
first("public void coerceData(", "state.write()")
first("public WritableRaster copyData(", "state.read()")
first("public WritableRaster getAlphaRaster(", "state.share()")
first("public int getRGB(int x, int y)", "state.read()")
first("public int[] getRGB(int startX", "state.read()")
first("public WritableRaster getRaster()", "state.share()")
first("public WritableRaster getWritableTile(", "state.share()")
first("public void setData(", "state.write()")
first("public void setRGB(int x, int y", "state.write()")
first("public void setRGB(int startX", "state.write()")
first("public Object getProperty(String string, ImageObserver", """if (ImageState.NAME.equals(string))
      return state""")
rep("  public SampleModel getSampleModel()\n", """  /**
   * For the toolkit: the raster, which it does not change behind the back
   * of the program
   */
  public WritableRaster getRaster(ImageState owner)
  {
    if (owner != state)
      throw new IllegalArgumentException();
    return raster;
  }

  public SampleModel getSampleModel()
""")
rep("ColorModel model = getColorModel();", "ColorModel model = ColorModel.getRGBdefault();  // see getRGB()")
# a consumer takes itself off the list when it has the picture (PixelGrabber)
old = "          Iterator i = consumers.iterator();\n"
assert s.count(old) == 1
s = s.replace(old, "          Iterator i = ((HashSet) consumers.clone()).iterator();\n")
open(p, 'w', encoding='latin-1').write(s)
PY

python3 - "$CP/java/awt" <<'PY'
import sys
def patch(name, reps):
    p = sys.argv[1] + '/' + name
    s = open(p, encoding='latin-1').read()
    for old, new in reps:
        assert old in s, old
        s = s.replace(old, new, 1)
    open(p, 'w', encoding='latin-1').write(s)

patch('Container.java', [
("""    synchronized (getTreeLock ())
      {
        if (n < 0 || n >= ncomponents)
          throw new ArrayIndexOutOfBoundsException("no such component");

        return component[n];
      }
""", """    if (n < 0 || n >= ncomponents)
      throw new ArrayIndexOutOfBoundsException("no such component");

    return component[n];
"""),
("""    // Visit heavyweights as well, in case they were
    // erased when we cleared the background for this container.
    visitChildren(g, GfxPaintVisitor.INSTANCE, false);""",
"""    // The peer paints the heavyweight children.
    visitChildren(g, GfxPaintVisitor.INSTANCE, true);""")])

patch('../../gnu/java/awt/ClasspathToolkit.java', [
("""  public abstract GraphicsEnvironment getLocalGraphicsEnvironment();
""", """  public abstract GraphicsEnvironment getLocalGraphicsEnvironment();

  /**
   * A component has a cursor of its own: from now on the toolkit must look
   * which one is under the mouse
   */
  public void cursorUsed ()
  {
  }

  /**
   * The program has a place where something can be dropped: from now on the
   * toolkit must also take what comes from other programs
   *
   * @param target the DropTarget, or null
   */
  public void dropsUsed (Object target)
  {
  }

  /**
   * Tells once that the component which got the mouse button has started a
   * drag, so that it gets no more events of the mouse
   */
  public boolean dragBegan ()
  {
    return false;
  }
""")])

patch('Component.java', [
# frames of an animation: not for a component that is gone
("""    return (flags & (ALLBITS | ABORT | ERROR)) == 0;
""", """    return (flags & (ALLBITS | ABORT | ERROR)) == 0
           && ((flags & FRAMEBITS) == 0 || isShowing ());
"""),
# the peer of the window sets the pointer of the mouse
("""      case FocusEvent.FOCUS_GAINED:
      case FocusEvent.FOCUS_LOST:
        return (focusListener""", """      case MouseEvent.MOUSE_WHEEL:
        return (mouseWheelListener != null
                || (eventMask & AWTEvent.MOUSE_WHEEL_EVENT_MASK) != 0);

      case FocusEvent.FOCUS_GAINED:
      case FocusEvent.FOCUS_LOST:
        return (focusListener"""),
("""    this.cursor = cursor;
    if (peer != null)
      peer.setCursor(cursor);
""", """    this.cursor = cursor;
    if (cursor != null)
      ((gnu.java.awt.ClasspathToolkit) Toolkit.getDefaultToolkit()).cursorUsed();
    if (peer != null)
      {
        peer.setCursor(cursor);
        Component c = this;
        while (c != null && ! (c instanceof Window))
          c = c.parent;
        if (c != null && c.peer != null)
          c.peer.updateCursorImmediately();
      }
"""),
("""        if (parent != null)
          {
            gfx = parent.getGraphics();
            Rectangle bounds""", """        if (parent != null && isLightweight())
          {
            gfx = parent.getGraphics();
            if (gfx == null)
              return null;
            Rectangle bounds"""),
("""  public void requestFocus ()
  {
    if (isDisplayable ()""", """  public void requestFocus ()
  {
    if (this instanceof Window)
      {
        if (peer != null && isShowing ())
          peer.requestFocus ();
        return;
      }

    if (isDisplayable ()""")])

patch('TextArea.java', [
("""    if (peer != null)
      peer.insert (str, peer.getText().length ());
""", """    if (peer != null)
      peer.insert (str, peer.getText().length ());
    else
      setText (getText () + str);
"""),
("""    if (peer != null)
      peer.insert (str, pos);
""", """    if (peer != null)
      peer.insert (str, pos);
    else
      replaceText (str, pos, pos);
"""),
("""    if (peer != null)
      peer.replaceRange (str, start, end);
""", """    if (peer != null)
      peer.replaceRange (str, start, end);
    else
      {
        String old = getText ();
        setText (old.substring (0, start) + str + old.substring (end));
      }
""")])

patch('TextComponent.java', [
("  if (selectionStart > getSelectionEnd())", "  if (selectionStart > selectionEnd)")])

patch('List.java', [
("private int[] selected;", "private int[] selected = new int[0];"),
("""  items.clear();
""", """  items.clear();
  selected = new int[0];
"""),
("""  if (lp != null)
    lp.select(index);
""", """  if (lp != null)
    lp.select(index);
  else if (index >= 0 && index < items.size() && !isIndexSelected(index))
    {
      int n = multipleMode ? selected.length : 0;
      int[] s = new int[n + 1];
      System.arraycopy(selected, 0, s, 0, n);
      s[n] = index;
      selected = s;
    }
"""),
("""  if (lp != null)
    lp.deselect(index);
""", """  if (lp != null)
    lp.deselect(index);
  else if (isIndexSelected(index))
    {
      int[] s = new int[selected.length - 1];
      for (int i = 0, n = 0; i < selected.length; i++)
        if (selected[i] != index)
          s[n++] = selected[i];
      selected = s;
    }
""")])

patch('Checkbox.java', [
("""  this.label = label;
  if (peer != null)""", """  this.label = label;
  invalidate();
  if (peer != null)"""),
("""  this.group = group;
}
""", """  this.group = group;
  if (state && group != null)
    group.setSelectedCheckbox (this);
}
"""),
("""setState(boolean state)
{
""", """setState(boolean state)
{
  if (state && group != null && group.getSelectedCheckbox () != this)
    {
      // turns the old one off and calls this method again
      group.setSelectedCheckbox (this);
      return;
    }
""")])

patch('Font.java', [
# without its last character
("return getStringBounds (str, 0, str.length () - 1, frc);", "return getStringBounds (str, 0, str.length (), frc);"),
("return getLineMetrics (str, 0, str.length () - 1, frc);", "return getLineMetrics (str, 0, str.length (), frc);"),
# Serialization: the peer cannot be written; name, style and size can, but
# were never set. A font that is read gets a new peer.
("""  private ClasspathFontPeer peer;
""", """  private transient ClasspathFontPeer peer;

  private void writeObject (java.io.ObjectOutputStream s)
    throws java.io.IOException
  {
    name = getName ();
    style = getStyle ();
    size = getSize ();
    s.defaultWriteObject ();
  }

  private void readObject (java.io.ObjectInputStream s)
    throws java.io.IOException, ClassNotFoundException
  {
    s.defaultReadObject ();
    HashMap attrs = new HashMap ();
    ClasspathFontPeer.copyStyleToAttrs (style, attrs);
    ClasspathFontPeer.copySizeToAttrs (size, attrs);
    peer = getPeerFromToolkit (name, attrs);
  }
"""),
])
patch('Button.java', [
("""  this.label = label;
  actionCommand = label;
  if (peer != null)
    {""", """  this.label = label;
  invalidate();
  if (peer != null)
    {"""),
("""  this.label = label;
  actionCommand = label;
""", """  this.label = label;
"""),
("  return(actionCommand);", "  return(actionCommand == null ? label : actionCommand);")])

patch('Label.java', [
("""  this.text = text;

  if (peer != null)""", """  this.text = text;
  invalidate();

  if (peer != null)""")])

patch('MenuBar.java', [
("  return((Menu)menus.elementAt(index));", """  if (helpMenu != null && index == menus.size())
    return(helpMenu);
  return((Menu)menus.elementAt(index));""")])

patch('EventQueue.java', [
("""        if (qevt.id == id)
          return qevt;
""", """        if (qevt.id == id)
          return qevt;
        if (++i == queue.length)
          i = 0;
"""),
("""  /**
   * Return the event currently being dispatched""", """  /**
   * Handles events until a modal dialog is closed; called by the dispatch
   * thread, which waits for the dialog in Dialog.show().
   */
  static void pumpEvents(Dialog dialog)
  {
    AWTEvent current = getCurrentEvent();
    EventDispatchThread t = (EventDispatchThread) Thread.currentThread();
    t.pump(dialog);
    EventQueue eq = Toolkit.getDefaultToolkit().getSystemEventQueue();
    while (eq.next != null)
      eq = eq.next;
    eq.currentEvent = current;
  }

  /**
   * Return the event currently being dispatched""")])

patch('EventDispatchThread.java', [
("""  public void run()
  {
    while (true)
""", """  public void run()
  {
    pump(null);
  }

  /** Handles events: all of them, or until a modal dialog is closed. */
  void pump(Dialog dialog)
  {
    while (dialog == null || dialog.isBlocked())
"""),
("""	catch (InterruptedException ie)
	{
""", """	catch (InterruptedException ie)
	{
	  if (dialog != null)
	    interrupt();
""")])

p = sys.argv[1] + '/Dialog.java'
s = open(p, encoding='latin-1').read()
a = s.index("public synchronized void\nshow()")
b = s.index("/*************************************************************************/", a)
s = s[:a] + """public void
show()
{
  synchronized (this)
    {
      // If already shown (and blocked) just return
      if (blocked)
        return;
      blocked = modal;
    }

  super.show();

  if (!isBlocked ())
    return;

  if (EventQueue.isDispatchThread ())
    EventQueue.pumpEvents (this);
  else
    synchronized (this)
      {
        try
          {
            while (blocked)
              wait ();
          }
        catch (InterruptedException e)
          {
            Thread.currentThread ().interrupt ();
          }
      }
  synchronized (this)
    {
      blocked = false;
    }
}

/** True while show() waits for this modal dialog to be closed. */
synchronized boolean
isBlocked()
{
  return blocked;
}

/** Lets show() return. */
private void
unblock()
{
  synchronized (this)
    {
      if (!blocked)
        return;
      blocked = false;
      notifyAll ();
    }
  // The dispatch thread may wait for the next event
  EventQueue.invokeLater (new Runnable ()
    {
      public void run ()
      {
      }
    });
}

""" + s[b:]
for m in ("hide", "dispose"):
    old = "public synchronized void \n" + m + " ()\n{\n  if (blocked)\n    {\n      notifyAll ();\n    }\n\n  super." + m + "();\n"
    assert old in s, m
    s = s.replace(old, "public void\n" + m + " ()\n{\n  super." + m + "();\n  unblock ();\n")
s = s.replace("private EventQueue eq2 = null;", "")
open(p, 'w', encoding='latin-1').write(s)
PY

# java.awt: ScrollPane, popup menus.
# - ScrollPane: the child stayed where it was when the scroll position
#   changed, a position was never limited, and without scroll bars there was
#   none at all. add() did a layout before there was a peer, and any child
#   but a Panel was put into one, so getComponent(0) returned the wrong one
#   (now only lightweight ones, as documented).
# - ScrollPaneAdjustable: listeners were never stored nor called, setValue()
#   did not scroll, paramString() threw an Error. The unit increment starts
#   with 8, a step of one pixel is of no use.
# - Popup menus of a component got their peer when they were shown for the
#   first time; the peer has to know before that where the right mouse
#   button is not for the menu bar.
# - Menu.insert() did nothing without a peer and never set the parent.
python3 - "$CP/java/awt" <<'PY'
import sys
def patch(name, reps):
    p = sys.argv[1] + '/' + name
    s = open(p, encoding='latin-1').read()
    for old, new in reps:
        assert old in s, old
        s = s.replace(old, new, 1)
    open(p, 'w', encoding='latin-1').write(s)

def method(name, start, new, end="\n}\n"):
    """Replaces a method, from its first line to the closing brace"""
    p = sys.argv[1] + '/' + name
    s = open(p, encoding='latin-1').read()
    assert s.count(start) == 1, start
    a = s.index(start)
    b = s.index(end, a) + len(end)
    open(p, 'w', encoding='latin-1').write(s[:a] + new + s[b:])

# A dialog is showing even if the window that it belongs to is not (programs
# show some at the start): it stayed empty
patch('Window.java', [("    return super.isShowing();\n", "    return isVisible() && getPeer() != null;\n")])

# (the other way round)
patch('Frame.java', [('''    if (!isDisplayable ())
      throw new IllegalComponentStateException ();

    this.undecorated''', '''    if (isDisplayable ())
      throw new IllegalComponentStateException ("The frame is displayable.");

    this.undecorated''')])

method('ScrollPane.java', "public Point\ngetScrollPosition()\n", """public Point
getScrollPosition()
{
  return(new Point(scrollPosition));
}
""")
method('ScrollPane.java', "public void\nsetScrollPosition(int x, int y)\n", """public void
setScrollPosition(int x, int y)
{
  // Before the first layout any position is kept, layout() limits it
  if (viewWidth >= 0)
    {
      Component c = ncomponents > 0 ? component[0] : null;
      x = Math.min(x, (c == null ? 0 : c.width) - viewWidth);
      y = Math.min(y, (c == null ? 0 : c.height) - viewHeight);
    }
  x = Math.max(0, x);
  y = Math.max(0, y);
  boolean h = x != scrollPosition.x, v = y != scrollPosition.y;
  scrollPosition.x = x;
  scrollPosition.y = y;
  if (hAdjustable != null)
    hAdjustable.value = x;
  if (vAdjustable != null)
    vAdjustable.value = y;
  if (viewWidth >= 0 && ncomponents > 0)
    {
      // Not setLocation(): nothing needs a new layout
      Component c = component[0];
      Insets in = getInsets();
      c.x = in.left - x;
      c.y = in.top - y;
      if ((h || v) && c.componentListener != null)
        getToolkit().getSystemEventQueue().postEvent
          (new java.awt.event.ComponentEvent(c, java.awt.event.ComponentEvent.COMPONENT_MOVED));
      ScrollPanePeer spp = (ScrollPanePeer)getPeer();
      if (spp != null)
        spp.setScrollPosition(x, y);
    }
  if (h && hAdjustable != null)
    hAdjustable.changed();
  if (v && vAdjustable != null)
    vAdjustable.changed();
}
""")
method('ScrollPane.java', "public void\nlayout()\n", """public void
layout()
{
  Dimension vp = getViewportSize ();
  viewWidth = Math.max(0, vp.width);
  viewHeight = Math.max(0, vp.height);
  ScrollPanePeer spp = (ScrollPanePeer) getPeer ();
  int w = 0, h = 0;
  if (ncomponents > 0)
    {
      Component c = component[0];
      Dimension dim = c.getPreferredSize ();
      w = Math.max(dim.width, viewWidth);
      h = Math.max(dim.height, viewHeight);
      int x = Math.max(0, Math.min(scrollPosition.x, w - viewWidth));
      int y = Math.max(0, Math.min(scrollPosition.y, h - viewHeight));
      Insets in = getInsets();
      c.setBounds(in.left - x, in.top - y, w, h);
      setScrollPosition(x, y);
    }
  if (hAdjustable != null)
    hAdjustable.setSpan(w, viewWidth);
  if (vAdjustable != null)
    vAdjustable.setSpan(h, viewHeight);
  if (spp != null)
    spp.childResized (w, h);
}

/** The part in sight after the last layout, -1: none yet */
private int viewWidth = -1, viewHeight = -1;
""")
patch('ScrollPane.java', [
("""  setPeer((ComponentPeer)getToolkit().createScrollPane(this));
""", """  if (getPeer() == null)
    setPeer((ComponentPeer)getToolkit().createScrollPane(this));
"""),
("list.length > 0 && ! (list[0] instanceof Panel))", "list.length > 0 && list[0].isLightweight())"),
("""  super.addImpl(component, constraints, -1);

  doLayout();
""", """  super.addImpl(component, constraints, -1);
"""),
])
patch('ScrollPaneAdjustable.java', [
("  int unitIncrement = 1;", "  int unitIncrement = 8;"),
("    AWTEventMulticaster.add (adjustmentListener", "    adjustmentListener = AWTEventMulticaster.add (adjustmentListener"),
("    AWTEventMulticaster.remove (adjustmentListener", "    adjustmentListener = AWTEventMulticaster.remove (adjustmentListener"),
("    throw new Error (\"not implemented\");", """    return (orientation == HORIZONTAL ? "horizontal" : "vertical") + ",[0.." + maximum
           + "],val=" + value + ",vis=" + visibleAmount + ",unit=" + unitIncrement
           + ",block=" + blockIncrement + ",isAdjusting=" + valueIsAdjusting;"""),
])
method('ScrollPaneAdjustable.java', "  public void setValue (int value)\n", """  public void setValue (int value)
  {
    Point p = sp.getScrollPosition ();
    if (orientation == HORIZONTAL)
      sp.setScrollPosition (value, p.y);
    else
      sp.setScrollPosition (p.x, value);
  }

  /** The ScrollPane was laid out */
  void setSpan (int maximum, int visibleAmount)
  {
    this.minimum = 0;
    this.maximum = maximum;
    this.visibleAmount = visibleAmount;
    this.blockIncrement = Math.max (1, visibleAmount * 9 / 10);
  }

  /** The value has changed */
  void changed ()
  {
    if (adjustmentListener != null)
      adjustmentListener.adjustmentValueChanged
        (new java.awt.event.AdjustmentEvent (this, java.awt.event.AdjustmentEvent.ADJUSTMENT_VALUE_CHANGED,
                                             java.awt.event.AdjustmentEvent.TRACK, value, valueIsAdjusting));
  }
""", end="\n  }\n")
patch('Component.java', [
("""    peer.setEventMask(eventMask);
    /* We do not invalidate here""", """    peer.setEventMask(eventMask);
    if (popups != null)
      for (int i = 0; i < popups.size(); i++)
        ((PopupMenu) popups.elementAt(i)).addNotify();
    /* We do not invalidate here"""),
("""  public void removeNotify()
  {
""", """  public void removeNotify()
  {
    if (popups != null)
      for (int i = 0; i < popups.size(); i++)
        ((PopupMenu) popups.elementAt(i)).removeNotify();
"""),
("""    if (popups != null)
      popups.remove(popup);
""", """    if (popups != null && popups.remove(popup))
      {
        popup.removeNotify();
        popup.parent = null;
      }
"""),
("""    if (popups == null)
      popups = new Vector();
    popups.add(popup);

    if (popup.parent != null)
      popup.parent.remove(popup);
""", """    if (popup.parent != null)
      popup.parent.remove(popup);

    if (popups == null)
      popups = new Vector();
    popups.add(popup);
"""),
])
s = open(sys.argv[1] + '/Menu.java', encoding='latin-1').read()
a = s.index("  MenuPeer peer = (MenuPeer) getPeer();\n  if (peer == null)\n    return;\n")
end = "  items.insertElementAt(item, index);\n"
b = s.index(end, a) + len(end)
s = s[:a] + """  if (item.parent != null)
    item.parent.remove(item);
  items.insertElementAt(item, Math.min(index, items.size()));
  item.parent = this;
  if (peer != null)
    ((MenuPeer) peer).addItem(item);
""" + s[b:]
open(sys.argv[1] + '/Menu.java', 'w', encoding='latin-1').write(s)
PY

# java.awt: less work for each event (round 19).
# - The focus manager is asked for with every event, the focus owner two or
#   three times with every key: remember the last manager found, and look
#   into the map of the owners instead of walking through it.
# - No copies of the empty lists of key dispatchers and post processors, no
#   TreeSet for delayed keys that nobody asked for, and no AWTKeyStrokes for
#   a letter or digit while only the default focus traversal keys (Tab) are
#   in use. KEY_TYPED never is a traversal key: these have a key code.
# - The peer gets to know which mouse events somebody wants
#   (addMouseMotionListener() did not enable MOUSE_MOTION events).
# - As in the JDK, a component with listeners or enableEvents() gets no
#   events of AWT 1.0 on top (newEventsOnly was never set).
python3 - "$CP/java/awt" <<'PY'
import sys
def patch(name, reps):
    p = sys.argv[1] + '/' + name
    s = open(p, encoding='latin-1').read()
    for old, new in reps:
        assert s.count(old) == 1, (name, s.count(old), old)
        s = s.replace(old, new)
    open(p, 'w', encoding='latin-1').write(s)

patch('KeyboardFocusManager.java', [
("""    ThreadGroup currentGroup = Thread.currentThread ().getThreadGroup ();
    Object manager;

    synchronized (currentKeyboardFocusManagers)
      {
        manager = currentKeyboardFocusManagers.get (currentGroup);
      }
""", """    ThreadGroup currentGroup = Thread.currentThread ().getThreadGroup ();
    Object manager;

    Object[] last = lastManager;
    if (last != null && last[0] == currentGroup)
      return (KeyboardFocusManager) last[1];
    synchronized (currentKeyboardFocusManagers)
      {
        manager = currentKeyboardFocusManagers.get (currentGroup);
        if (manager != null)
          lastManager = new Object[] { currentGroup, manager };
      }
"""),
("""  private static Map currentKeyboardFocusManagers = new HashMap ();
""", """  private static Map currentKeyboardFocusManagers = new HashMap ();

  /** The ThreadGroup and the manager that were asked for last; the array
      is never changed, only replaced (with the lock of the map). */
  private static volatile Object[] lastManager;

  /** True once a program has set focus traversal keys of its own. */
  static volatile boolean ownTraversalKeys;
"""),
("""        currentKeyboardFocusManagers.put (currentGroup, manager);
      }
  }""", """        currentKeyboardFocusManagers.put (currentGroup, manager);
        lastManager = null;
      }
  }"""),
("""    KeyboardFocusManager managerForCallingThread;
    synchronized (currentKeyboardFocusManagers)
      {
        managerForCallingThread
          = (KeyboardFocusManager) currentKeyboardFocusManagers.get (currentGroup);
      }

    if (this != managerForCallingThread)
      throw new SecurityException ("Attempted to retrieve an object from a "
                                   + "keyboard focus manager that isn't "
                                   + "associated with the current thread group.");

    synchronized (globalMap)
      {
""", """    KeyboardFocusManager managerForCallingThread;
    Object[] last = lastManager;
    if (last != null && last[0] == currentGroup)
      managerForCallingThread = (KeyboardFocusManager) last[1];
    else
      synchronized (currentKeyboardFocusManagers)
        {
          managerForCallingThread
            = (KeyboardFocusManager) currentKeyboardFocusManagers.get (currentGroup);
        }

    if (this != managerForCallingThread)
      throw new SecurityException ("Attempted to retrieve an object from a "
                                   + "keyboard focus manager that isn't "
                                   + "associated with the current thread group.");

    synchronized (globalMap)
      {
        // Only one group has an object, and mostly it is this one
        Object own = globalMap.get (currentGroup);
        if (own != null || globalMap.isEmpty ())
          return own;

"""),
("    defaultFocusKeys[id] = keystrokes;\n", "    defaultFocusKeys[id] = keystrokes;\n    ownTraversalKeys = true;\n"),
("    return (List) keyEventDispatchers.clone ();", """    if (keyEventDispatchers.isEmpty ())
      return Collections.EMPTY_LIST;
    return (List) keyEventDispatchers.clone ();"""),
("    return (List) keyEventPostProcessors.clone ();", """    if (keyEventPostProcessors.isEmpty ())
      return Collections.EMPTY_LIST;
    return (List) keyEventPostProcessors.clone ();"""),
])

patch('DefaultKeyboardFocusManager.java', [
("""        Iterator i = getKeyEventDispatchers().iterator();

        while (i.hasNext ())""", """        List dispatchers = getKeyEventDispatchers ();
        Iterator i = dispatchers.isEmpty () ? null : dispatchers.iterator ();

        while (i != null && i.hasNext ())"""),
("""    Iterator i = getKeyEventPostProcessors().iterator();

    while (i.hasNext ())""", """    List processors = getKeyEventPostProcessors ();
    Iterator i = processors.isEmpty () ? null : processors.iterator ();

    while (i != null && i.hasNext ())"""),
("""  private boolean enqueueKeyEvent (KeyEvent e)
  {
""", """  private boolean enqueueKeyEvent (KeyEvent e)
  {
    if (delayRequests == null)
      return false;
"""),
("""    AWTKeyStroke eventKeystroke = AWTKeyStroke.getAWTKeyStrokeForEvent (e);
""", """    if (e.id == KeyEvent.KEY_TYPED
        || (e.getKeyCode () != KeyEvent.VK_TAB && ! ownTraversalKeys))
      return;
    AWTKeyStroke eventKeystroke = AWTKeyStroke.getAWTKeyStrokeForEvent (e);
"""),
("import java.util.LinkedList;\n", "import java.util.LinkedList;\nimport java.util.List;\n"),
])

# Layout managers with a memory of their own (those of the windows of Swing)
# were not told that the size of the container has changed
patch('Container.java', [
("""  public void invalidate()
  {
    super.invalidate();
""", """  public void invalidate()
  {
    super.invalidate();
    if (layoutMgr instanceof LayoutManager2)
      ((LayoutManager2) layoutMgr).invalidateLayout(this);
"""),
])

patch('Container.java', [
("    focusTraversalKeys[id] = keystrokes;\n", "    focusTraversalKeys[id] = keystrokes;\n    KeyboardFocusManager.ownTraversalKeys = true;\n"),
])

patch('Component.java', [
("    focusTraversalKeys[id] = keystrokes;\n", "    focusTraversalKeys[id] = keystrokes;\n    KeyboardFocusManager.ownTraversalKeys = true;\n"),
("""    if (mouseMotionListener != null)
      enableEvents(AWTEvent.MOUSE_EVENT_MASK);
""", """    if (mouseMotionListener != null)
      enableEvents(AWTEvent.MOUSE_EVENT_MASK | AWTEvent.MOUSE_MOTION_EVENT_MASK);
"""),
("""  protected final void enableEvents(long eventsToEnable)
  {
    eventMask |= eventsToEnable;
""", """  protected final void enableEvents(long eventsToEnable)
  {
    newEventsOnly = true;
    enableEventsImpl(eventsToEnable);
  }

  /** Also for a container that gets the events for its lightweight children */
  final void enableEventsImpl(long eventsToEnable)
  {
    eventMask |= eventsToEnable;
"""),
("      parent.enableEvents(eventsToEnable);\n", "      parent.enableEventsImpl(eventsToEnable);\n"),
("""    Event oldEvent = translateEvent (e);

    if (oldEvent != null)
      postEvent (oldEvent);
""", """    if (! newEventsOnly)
      {
        Event oldEvent = translateEvent (e);

        if (oldEvent != null)
          postEvent (oldEvent);
      }
"""),
("""                || mouseMotionListener != null
                || (eventMask & AWTEvent.MOUSE_EVENT_MASK) != 0);
""", """                || mouseMotionListener != null
                || (eventMask & (AWTEvent.MOUSE_EVENT_MASK
                                 | AWTEvent.MOUSE_MOTION_EVENT_MASK)) != 0);
"""),
])

# A container gets the events for its lightweight children
p = sys.argv[1] + '/Container.java'
s = open(p, encoding='latin-1').read()
assert s.count("enableEvents (") == 3 and s.count("enableEvents(comp") == 1
s = s.replace("enableEvents (", "enableEventsImpl (").replace("enableEvents(comp", "enableEventsImpl(comp")
open(p, 'w', encoding='latin-1').write(s)

for name, listeners in (('Button.java', ('action',)), ('Checkbox.java', ('item',)),
                        ('Choice.java', ('item',)), ('List.java', ('action', 'item'))):
    patch(name, [("  %s_listeners = AWTEventMulticaster.add(%s_listeners, listener);\n" % (l, l),
                  "  %s_listeners = AWTEventMulticaster.add(%s_listeners, listener);\n  newEventsOnly = true;\n" % (l, l))
                 for l in listeners])
PY

# java.awt.MenuItem: the menu above got each ActionEvent of its items too. A
# program that listens to both ran every command twice (JIU opened its file
# dialog again after the picture). As in the JDK the menu only gets those
# that the item has no listener for, and is their source then.
python3 - "$CP/java/awt" <<'PY'
import sys
p = sys.argv[1] + '/MenuItem.java'
s = open(p, encoding='latin-1').read()
old = """    processEvent(e);

  // Send the event to the parent menu if it has not yet been
  // consumed.
  if (!e.isConsumed ())
    ((Menu) getParent ()).processEvent (e);
"""
assert s.count(old) == 1
s = s.replace(old, """    processEvent(e);
  else if (e instanceof ActionEvent && getParent() instanceof Menu)
    {
      e.setSource(getParent());
      ((Menu) getParent()).dispatchEvent(e);
    }
""")
open(p, 'w', encoding='latin-1').write(s)
PY

# java.awt: programs with the events of Java 1.0 (keyDown(), mouseEnter(),
# action(), handleEvent()), as the first applets have them, up to 1997:
# - Keys went only to components with a KeyListener somewhere, and gave the
#   code of the key instead of the character (always a capital letter). They
#   and the focus now always go through the focus manager.
# - There were no events for the focus, closing a window, a Checkbox, Choice,
#   List, Scrollbar or menu item. The middle and the right mouse button were
#   mixed up, clickCount was never set.
# - A component without a MouseListener got no MOUSE_ENTER, EXIT, MOVE and
#   DRAG, because the peer does not send them (oldEventMask()).
# - The position was not changed on the way to the parent.
python3 - "$CP/java/awt" <<'PY'
import re, sys
def read(name):
    return open(sys.argv[1] + '/' + name, encoding='latin-1').read()
def write(name, s):
    open(sys.argv[1] + '/' + name, 'w', encoding='latin-1').write(s)
def one(s, old, new):
    assert s.count(old) == 1, (s.count(old), old)
    return s.replace(old, new)

s = read('Component.java')
s = one(s, "import java.awt.event.ActionEvent;\n",
        "import java.awt.event.ActionEvent;\nimport java.awt.event.AdjustmentEvent;\nimport java.awt.event.ItemEvent;\n")
a = s.index("  static Event translateEvent (AWTEvent e)")
b = s.index("\n  }\n", a) + 5
s = s[:a] + """  static Event translateEvent (AWTEvent e)
  {
    Object target = e.getSource ();
    int id = e.id;
    if (e instanceof MouseEvent)
      {
        MouseEvent me = (MouseEvent) e;
        int oldID;
        switch (id)
          {
          case MouseEvent.MOUSE_PRESSED:
            oldID = Event.MOUSE_DOWN;
            break;
          case MouseEvent.MOUSE_RELEASED:
            oldID = Event.MOUSE_UP;
            break;
          case MouseEvent.MOUSE_MOVED:
            oldID = Event.MOUSE_MOVE;
            break;
          case MouseEvent.MOUSE_DRAGGED:
            oldID = Event.MOUSE_DRAG;
            break;
          case MouseEvent.MOUSE_ENTERED:
            oldID = Event.MOUSE_ENTER;
            break;
          case MouseEvent.MOUSE_EXITED:
            oldID = Event.MOUSE_EXIT;
            break;
          default:
            return null;
          }
        Event old = new Event (target, me.getWhen (), oldID, me.getX (),
                               me.getY (), 0, oldModifiers (me));
        if (id == MouseEvent.MOUSE_PRESSED)
          old.clickCount = me.getClickCount ();
        return old;
      }
    if (e instanceof KeyEvent)
      {
        KeyEvent ke = (KeyEvent) e;
        if (id != KeyEvent.KEY_PRESSED && id != KeyEvent.KEY_RELEASED)
          return null;
        boolean pressed = id == KeyEvent.KEY_PRESSED;
        int key = oldActionKey (ke.getKeyCode ());
        int oldID = pressed ? Event.KEY_ACTION : Event.KEY_ACTION_RELEASE;
        if (key == 0)
          {
            key = ke.getKeyChar ();
            if (key == KeyEvent.CHAR_UNDEFINED)
              return null;
            oldID = pressed ? Event.KEY_PRESS : Event.KEY_RELEASE;
          }
        return new Event (target, ke.getWhen (), oldID, 0, 0, key,
                          oldModifiers (ke));
      }
    switch (id)
      {
      case FocusEvent.FOCUS_GAINED:
        return new Event (target, Event.GOT_FOCUS, null);
      case FocusEvent.FOCUS_LOST:
        return new Event (target, Event.LOST_FOCUS, null);
      case WindowEvent.WINDOW_CLOSING:
        return new Event (target, Event.WINDOW_DESTROY, null);
      case WindowEvent.WINDOW_ICONIFIED:
        return new Event (target, Event.WINDOW_ICONIFY, null);
      case WindowEvent.WINDOW_DEICONIFIED:
        return new Event (target, Event.WINDOW_DEICONIFY, null);
      case ActionEvent.ACTION_PERFORMED:
        Object arg = target instanceof Button ? ((Button) target).getLabel ()
          : target instanceof MenuItem ? ((MenuItem) target).getLabel ()
          : ((ActionEvent) e).getActionCommand ();
        return new Event (target, 0, Event.ACTION_EVENT, 0, 0, 0,
                          ((ActionEvent) e).getModifiers (), arg);
      case ItemEvent.ITEM_STATE_CHANGED:
        ItemEvent ie = (ItemEvent) e;
        boolean on = ie.getStateChange () == ItemEvent.SELECTED;
        if (target instanceof List)
          return new Event (target, on ? Event.LIST_SELECT : Event.LIST_DESELECT,
                            ie.getItem ());
        return new Event (target, Event.ACTION_EVENT, target instanceof Choice
                          ? ie.getItem () : on ? Boolean.TRUE : Boolean.FALSE);
      case AdjustmentEvent.ADJUSTMENT_VALUE_CHANGED:
        AdjustmentEvent ae = (AdjustmentEvent) e;
        int type;
        switch (ae.getAdjustmentType ())
          {
          case AdjustmentEvent.UNIT_INCREMENT:
            type = Event.SCROLL_LINE_DOWN;
            break;
          case AdjustmentEvent.UNIT_DECREMENT:
            type = Event.SCROLL_LINE_UP;
            break;
          case AdjustmentEvent.BLOCK_INCREMENT:
            type = Event.SCROLL_PAGE_DOWN;
            break;
          case AdjustmentEvent.BLOCK_DECREMENT:
            type = Event.SCROLL_PAGE_UP;
            break;
          default:
            type = Event.SCROLL_ABSOLUTE;
          }
        return new Event (target, type, new Integer (ae.getValue ()));
      default:
        return null;
      }
  }

  private static int oldModifiers (InputEvent e)
  {
    int mods = e.getModifiers ();
    int old = mods & (Event.SHIFT_MASK | Event.CTRL_MASK);
    if ((mods & (InputEvent.META_MASK | InputEvent.BUTTON3_MASK)) != 0)
      old |= Event.META_MASK;
    if ((mods & (InputEvent.ALT_MASK | InputEvent.BUTTON2_MASK)) != 0)
      old |= Event.ALT_MASK;
    return old;
  }

  /** The number of a key without a character in Java 1.0, 0 for the others */
  private static int oldActionKey (int code)
  {
    if (code >= KeyEvent.VK_F1 && code <= KeyEvent.VK_F12)
      return Event.F1 + code - KeyEvent.VK_F1;
    switch (code)
      {
      case KeyEvent.VK_HOME:
        return Event.HOME;
      case KeyEvent.VK_END:
        return Event.END;
      case KeyEvent.VK_PAGE_UP:
        return Event.PGUP;
      case KeyEvent.VK_PAGE_DOWN:
        return Event.PGDN;
      case KeyEvent.VK_UP:
      case KeyEvent.VK_KP_UP:
        return Event.UP;
      case KeyEvent.VK_DOWN:
      case KeyEvent.VK_KP_DOWN:
        return Event.DOWN;
      case KeyEvent.VK_LEFT:
      case KeyEvent.VK_KP_LEFT:
        return Event.LEFT;
      case KeyEvent.VK_RIGHT:
      case KeyEvent.VK_KP_RIGHT:
        return Event.RIGHT;
      case KeyEvent.VK_INSERT:
        return Event.INSERT;
      case KeyEvent.VK_PAUSE:
        return Event.PAUSE;
      case KeyEvent.VK_PRINTSCREEN:
        return Event.PRINT_SCREEN;
      case KeyEvent.VK_CAPS_LOCK:
        return Event.CAPS_LOCK;
      case KeyEvent.VK_NUM_LOCK:
        return Event.NUM_LOCK;
      case KeyEvent.VK_SCROLL_LOCK:
        return Event.SCROLL_LOCK;
      default:
        return 0;
      }
  }

  /**
   * The mouse events that the methods of Java 1.0 in a class of the program
   * wait for. The peer sends only what somebody wants.
   */
  private long oldEventMask ()
  {
    if (newEventsOnly || isLightweight ())
      return 0;
    long mask = 0;
    for (Class c = getClass (); ; c = c.getSuperclass ())
      {
        String name = c.getName ();
        if (name.startsWith ("java.") || name.startsWith ("javax."))
          return mask;
        java.lang.reflect.Method[] methods;
        try
          {
            methods = c.getDeclaredMethods ();
          }
        catch (LinkageError e)
          {
            // A class it mentions is missing
            return AWTEvent.MOUSE_EVENT_MASK | AWTEvent.MOUSE_MOTION_EVENT_MASK;
          }
        for (int i = 0; i < methods.length; i++)
          {
            name = methods[i].getName ();
            if (name.equals ("mouseEnter") || name.equals ("mouseExit"))
              mask |= AWTEvent.MOUSE_EVENT_MASK;
            else if (name.equals ("mouseMove") || name.equals ("mouseDrag"))
              mask |= AWTEvent.MOUSE_MOTION_EVENT_MASK;
            else if (name.equals ("handleEvent") || name.equals ("postEvent"))
              mask |= AWTEvent.MOUSE_EVENT_MASK | AWTEvent.MOUSE_MOTION_EVENT_MASK;
          }
      }
  }
""" + s[b:]
assert "setEventMask(eventMask)" in s
s = s.replace("setEventMask(eventMask)", "setEventMask(eventMask | oldEventMask())")
s = one(s, """      // FIXME: need to translate event coordinates to parent's
      // coordinate space.
      handled = getParent ().postEvent (e);
""", """      {
        e.translate (getX (), getY ());
        handled = getParent ().postEvent (e);
      }
""")
a = s.index("    if (! newEventsOnly)\n      {\n        Event oldEvent = translateEvent (e);")
b = s.index("        processEvent (e);\n      }\n", a)
s = s[:a] + """    // The trick we use to communicate between dispatch and redispatch
    // is to have KeyboardFocusManager.redispatch synchronize on the
    // object itself. We then do not redispatch to KeyboardFocusManager
    // if we are already holding the lock.
    switch (e.id)
      {
      case WindowEvent.WINDOW_GAINED_FOCUS:
      case WindowEvent.WINDOW_LOST_FOCUS:
      case KeyEvent.KEY_PRESSED:
      case KeyEvent.KEY_RELEASED:
      case KeyEvent.KEY_TYPED:
      case FocusEvent.FOCUS_GAINED:
      case FocusEvent.FOCUS_LOST:
        if (! Thread.holdsLock (e)
            && KeyboardFocusManager.getCurrentKeyboardFocusManager ()
               .dispatchEvent (e))
          return;
      }
    if (eventTypeEnabled (e.id))
      processEvent (e);
    if (! newEventsOnly)
      {
        Event oldEvent = translateEvent (e);
        if (oldEvent != null && postEvent (oldEvent))
          e.consume ();
      }
""" + s[b + len("        processEvent (e);\n      }\n"):]
write('Component.java', s)

s = read('Window.java')
for name in ('windowListener', 'windowFocusListener', 'windowStateListener'):
    s, n = re.subn(r"(\n    %s = AWTEventMulticaster\.add\s*\(%s,\s*\w+\); *\n)" % (name, name),
                   r"\1    newEventsOnly = true;\n", s)
    assert n == 1, name
# The listener that Window has itself is not one of the program
s = one(s, """              }
          }
        }
      });
  }
""".replace("              }\n          }", "                }\n            }", 1), """                }
            }
        }
      });
    newEventsOnly = false;
  }
""")
s = one(s, """      processEvent(e);
    else
      super.dispatchEventImpl(e);
""", """      {
        processEvent(e);
        if (! newEventsOnly)
          {
            Event oldEvent = translateEvent(e);
            if (oldEvent != null)
              postEvent(oldEvent);
          }
      }
    else
      super.dispatchEventImpl(e);
""")
write('Window.java', s)
s = read('Frame.java')
s = one(s, "  this.menuBar = menuBar;\n}", """  if (this.menuBar != null)
    this.menuBar.setParent(null);
  if (menuBar != null)
    menuBar.setParent(this);
  this.menuBar = menuBar;
}""")
write('Frame.java', s)

# Menu items: up to the frame, unless a menu has a listener
s = read('MenuComponent.java')
s, n = re.subn(r"(postEvent\(Event event\)\n\{\n).*?\n\}", r"\1  MenuContainer container = getParent();\n  return container != null && container.postEvent(event);\n}", s, flags=re.S)
assert n == 1
write('MenuComponent.java', s)
s = read('MenuItem.java')
s = one(s, "  else if (e instanceof ActionEvent && getParent() instanceof Menu)\n", """  else if (oldEvents())
    {
      Event old = Component.translateEvent(e);
      if (old != null)
        postEvent(old);
    }
  else if (e instanceof ActionEvent && getParent() instanceof Menu)
""")
a = s.index("void\ndispatchEventImpl(AWTEvent e)")
s = s[:a] + """/** Tells if neither this item nor a menu above has a listener */
private boolean oldEvents()
{
  for (Object m = this; m instanceof MenuItem; m = ((MenuItem) m).getParent())
    if (((MenuItem) m).action_listeners != null || ((MenuItem) m).eventMask != 0)
      return false;
  return true;
}

""" + s[a:]
write('MenuItem.java', s)

# java.awt: print() did nothing with controls, and containers printed their
# lightweight children twice. Texts are as wide on paper as on the screen, see
# PaperGraphics.
s = read('Component.java')
s = one(s, """  public void print(Graphics g)
  {
    paint(g);
  }
""", """  public void print(Graphics g)
  {
    g = de.jamiga.intuition.peer.IntuiToolkit.paper(g);
    if (! isLightweight() && getBackground() != null)
      {
        g.setColor(getBackground());
        g.fillRect(0, 0, width, height);
      }
    if (getForeground() != null)
      g.setColor(getForeground());
    if (getFont() != null)
      g.setFont(getFont());
    if (! isLightweight() && peer != null)
      peer.print(g);
    paint(g);
  }
""")
s = one(s, """  public void printAll(Graphics g)
  {
    paintAll(g);
  }
""", """  public void printAll(Graphics g)
  {
    if (visible)
      print(g);
  }
""")
write('Component.java', s)

s = read('Container.java')
s = one(s, """    super.print(g);
    visitChildren(g, GfxPrintVisitor.INSTANCE, true);
""", """    g = de.jamiga.intuition.peer.IntuiToolkit.paper(g);
    super.print(g);
    // paint() has done the lightweight ones
    for (int i = ncomponents - 1; i >= 0; --i)
      {
        Component comp = component[i];
        if (comp.isVisible() && ! comp.isLightweight())
          visitChild(g, GfxPrintVisitor.INSTANCE, comp);
      }
""")
write('Container.java', s)
PY

# java.awt.Frame.getFrames() threw an UnsupportedOperationException. The VM
# has no weak references, so it knows the frames from addNotify() (pack(),
# show()) to dispose() only, and no program loses memory to it.
python3 - "$CP/java/awt" <<'PY'
import sys
p = sys.argv[1] + '/Frame.java'
s = open(p, encoding='latin-1').read()
def rep(old, new):
    global s
    assert s.count(old) == 1, (s.count(old), old)
    s = s.replace(old, new)
rep("""  //Frame[] array = new Frames[frames.size()];
  //return frames.toArray(array);
  String msg = "FIXME: can't be implemented without weak references";
  throw new UnsupportedOperationException(msg);
}
""", """  synchronized (frames)
    {
      Frame[] array = new Frame[frames.size()];
      frames.copyInto(array);
      return array;
    }
}

/** The frames that have a peer */
private static final java.util.Vector frames = new java.util.Vector();
""")
rep("""  if (peer == null)
    peer = getToolkit ().createFrame (this);
""", """  if (peer == null)
    peer = getToolkit ().createFrame (this);
  synchronized (frames)
    {
      if (!frames.contains(this))
        frames.addElement(this);
    }
""")
rep("""    menuBar.removeNotify();
  super.removeNotify();
""", """    menuBar.removeNotify();
  synchronized (frames)
    {
      frames.removeElement(this);
    }
  super.removeNotify();
""")
open(p, 'w', encoding='latin-1').write(s)
PY

# java.awt images. Classpath 0.12 was in the middle of this:
# - MediaTracker noticed an image that is complete at once only by its
#   observer, waitForAll(ms) waited forever and forgot what it had found out.
# - PixelGrabber reported an error for each complete image, and took a
#   byte above 127 as a negative colour number.
# - MemoryImageSource copied the array (a program that changes it for an
#   animation, as the JDK allows, never saw anything) and sent the wrong
#   rows and the wrong status for a changed part.
# - The scale filters lost rows; RGBImageFilter went through the pixels in
#   the wrong order and made them brighter; CropImageFilter sent them to
#   the old place.
# - IndexColorModel ignored the transparent colour, returned wrong single
#   colours and needed BigInteger for each new one; DirectColorModel had
#   transparent pixels when there is no alpha.
# - The first ColorModel made the ICC profile of sRGB, tables with thousands
#   of floating point powers: more than 15 s on an A1200, minutes on an A500.
python3 - "$CP/java/awt" <<'PY'
import sys
def load(name):
    global p, s
    p = sys.argv[1] + '/' + name
    s = open(p, encoding='latin-1').read()
def save():
    open(p, 'w', encoding='latin-1').write(s)
def rep(old, new, n=1):
    global s
    assert s.count(old) == n, (p, s.count(old), old)
    s = s.replace(old, new)
def body(start, new):
    """Replaces a method (from its first line to the brace that closes it)"""
    global s
    a = s.index(start)
    i = s.index('{', a)
    level = 0
    while True:
        level += {'{': 1, '}': -1}.get(s[i], 0)
        i += 1
        if level == 0:
            break
    s = s[:a] + new.strip('\n').lstrip() + s[i:]

load('MediaTracker.java')
body("    public boolean imageUpdate(Image img", """
    public boolean imageUpdate(Image img, int flags, int x, int y,
                               int width, int height)
    {
      synchronized (MediaTracker.this)
        {
          if (set(flags))
            MediaTracker.this.notifyAll();
          // If the image is not done then we need more updates.
          return !done();
        }
    }

    /** Takes over a final state; returns false when there is none yet */
    private boolean set(int flags)
    {
      if ((flags & ERROR) != 0)
        status = ERRORED;
      else if ((flags & ABORT) != 0)
        status = ABORTED;
      else if ((flags & (ALLBITS | FRAMEBITS)) != 0)
        status = COMPLETE;
      else
        return false;
      return true;
    }

    boolean done()
    {
      return (status & (COMPLETE | ERRORED | ABORTED)) != 0;
    }

    /** Starts loading if that has not happened yet */
    void load()
    {
      if (status != 0)
        return;
      status = LOADING;
      if (width > 0 && height > 0
          ? target.prepareImage(image, width, height, this)
          : target.prepareImage(image, this))
        status = COMPLETE;
    }
""")
for sig, test in (("checkAll(boolean load)", ""), ("checkID(int id, boolean load)", "e.id == id && ")):
    body("  public boolean " + sig, "  public synchronized boolean " + sig + """
  {
    boolean result = true;
    for (MediaEntry e = head; e != null; e = e.next)
      if (""" + test + """!e.done())
        {
          if (load)
            e.load();
          if (!e.done())
            result = false;
        }
    return result;
  }""")
for sig, test in (("statusAll(boolean load)", ""), ("statusID(int id, boolean load)", "if (e.id == id)\n        ")):
    body("  public int " + sig, "  public synchronized int " + sig + """
  {
    int result = 0;
    for (MediaEntry e = head; e != null; e = e.next)
      """ + test + """{
          if (load)
            e.load();
          result |= e.status;
        }
    return result;
  }""")
for sig, call in (("waitForAll(long ms)", "checkAll("), ("waitForID(int id, long ms)", "checkID(id, ")):
    body("  public boolean " + sig, "  public synchronized boolean " + sig + """ throws InterruptedException
  {
    long end = System.currentTimeMillis() + ms;
    while (!""" + call + """true))
      {
        if (ms == 0)
          wait();
        else
          {
            long left = end - System.currentTimeMillis();
            if (left <= 0)
              return false;
            wait(left);
          }
      }
    return (""" + ("statusAll(false)" if "All" in sig else "statusID(id, false)") + """ & (ERRORED | ABORTED)) == 0;
  }""")
rep("""	    else
	      prev.next = e.next;
	  }
	prev = e;
""", """	    else
	      prev.next = e.next;
	  }
	else
	  prev = e;
""")
save()

load('image/PixelGrabber.java')
rep("    byte_pixel_buffer = new byte[pix.length * 4];\n", "")
rep("""    // Initialize the byte array in case ip sends us byte-formatted
    // pixel data.
""", "")
rep("""	int_pixel_buffer = new int[width * height];
	byte_pixel_buffer = new byte[width * height];
""", """	scansize = width;
""")
rep("""    if (int_pixel_buffer == null)
      int_pixel_buffer = new int[this.width * this.height];

    if (byte_pixel_buffer == null)
      byte_pixel_buffer = new byte[this.width * this.height];
""", "")
# In the caller's thread, as the JDK does it: no process for each grab
body("  public synchronized void startGrabbing()", """
  public synchronized void startGrabbing()
  {
    if (grabbing)
      return;
    grabbing = true;
    consumerStatus = 0;
    observerStatus &= ~ImageObserver.ABORT;
    ip.startProduction (this);
  }""")
rep("""	// Interrupt the grabbing thread.
        Thread moribund = grabberThread;
        grabberThread = null;
        moribund.interrupt();

""", "")
rep("  private Thread grabberThread;\n", "")
rep("""    else
      wait ();
""", """    else
      while (grabbing)
        wait ();
""")
for f in ("IMAGEERROR", "IMAGEABORTED", "STATICIMAGEDONE", "SINGLEFRAMEDONE"):
    rep("(consumerStatus & " + f + ") != 0", "consumerStatus == " + f)
def grab(kind, inner):
    return """  public synchronized void setPixels(int x, int y, int w, int h,
                                     ColorModel model, """ + kind + """[] pixels,
                                     int offset, int scansize)
  {
    if (model == null)
      model = this.model;

    // Only the pixels that we are grabbing
    int x1 = Math.max(x, this.x), y1 = Math.max(y, this.y);
    int x2 = Math.min(x + w, this.x + this.width);
    int y2 = Math.min(y + h, this.y + this.height);
    int n = x2 - x1;
    if (n <= 0)
      return;

    for (int yp = y1; yp < y2; yp++)
      {
        int i = (yp - this.y) * this.scansize + (x1 - this.x) + this.offset;
        int p = (yp - y) * scansize + (x1 - x) + offset;
""" + inner + """      }
  }"""
ints = """            if (int_pixel_buffer == null)
              int_pixel_buffer = new int[width * height];
            ints_delivered = true;
"""
body("  public synchronized void setPixels(int x, int y, int w, int h, \n				     ColorModel model, byte[]", grab("byte", """        if (forceRGB)
          {
""" + ints + """            for (int k = 0; k < n; k++)
              int_pixel_buffer[i + k] = model.getRGB(pixels[p + k] & 0xff);
          }
        else
          {
            if (byte_pixel_buffer == null)
              byte_pixel_buffer = new byte[width * height];
            bytes_delivered = true;
            this.model = model;
            System.arraycopy(pixels, p, byte_pixel_buffer, i, n);
          }
"""))
body("  public synchronized void setPixels(int x, int y, int w, int h, \n				     ColorModel model, int[]", grab("int", "        {\n" + ints + """            if (!forceRGB)
              this.model = model;
            if (!forceRGB || model == ColorModel.getRGBdefault())
              System.arraycopy(pixels, p, int_pixel_buffer, i, n);
            else
              for (int k = 0; k < n; k++)
                int_pixel_buffer[i + k] = model.getRGB(pixels[p + k]);
        }
"""))
save()

load('image/MemoryImageSource.java')
for t in ("byte", "int"):
    v = "pixel" + t[0]
    rep("	int max = (( scansize > width ) ? scansize : width );\n	" + v + " = new " + t + "[ max  * height ];\n"
        "	System.arraycopy( pix, 0, " + v + ", 0, max * height );\n", "	" + v + " = pix;\n")
body("    public void startProduction(ImageConsumer ic)", """
    public void startProduction(ImageConsumer ic) {
	addConsumer(ic);
	sendPicture(ic);
	ic.imageComplete(animated ? ImageConsumer.SINGLEFRAMEDONE
			 : ImageConsumer.STATICIMAGEDONE);
    }""")
rep("ic.imageComplete( ImageConsumer.SINGLEFRAME );\n		}	", "ic.imageComplete( ImageConsumer.SINGLEFRAMEDONE );\n		}	")
rep("""	ic.setHints( ImageConsumer.TOPDOWNLEFTRIGHT );
	if( props""", """	ic.setHints( animated ? ImageConsumer.RANDOMPIXELORDER
		     : ImageConsumer.TOPDOWNLEFTRIGHT | ImageConsumer.COMPLETESCANLINES
		       | ImageConsumer.SINGLEPASS | ImageConsumer.SINGLEFRAME );
	if( props""")
i = s.index("				       int h,\n				       boolean framenotify)")
a = s.rindex("    public synchronized void newPixels(", 0, i)
rest = s[a:]
s = s[:a]
body("    public synchronized void newPixels(int x", """
    public void newPixels(int x, int y, int w, int h)
    {
	newPixels(x, y, w, h, true);
    }""")
keep = s
s = rest
body("    public synchronized void newPixels(int x", """
    public synchronized void newPixels(int x,
				       int y,
				       int w,
				       int h,
				       boolean framenotify)
    {
	if( !animated )
	    return;
	if( fullbuffers )
	    {
		x = y = 0;
		w = width;
		h = height;
	    }
	// Only what there is
	if( x < 0 ) { w += x; x = 0; }
	if( y < 0 ) { h += y; y = 0; }
	if( w > width - x ) w = width - x;
	if( h > height - y ) h = height - y;
	boolean some = w > 0 && h > 0;
	if( !some && !framenotify )
	    return;
	Vector list = (Vector) consumers.clone();
	for(int i = 0; i < list.size(); i++) {
	    ImageConsumer ic = (ImageConsumer) list.elementAt(i);
	    int start = offset + y * scansize + x;
	    if( some && pixeli != null )
		ic.setPixels( x, y, w, h, cm, pixeli, start, scansize );
	    else if( some )
		ic.setPixels( x, y, w, h, cm, pixelb, start, scansize );
	    if( framenotify )
		ic.imageComplete( ImageConsumer.SINGLEFRAMEDONE );
	}
    }""")
s = keep + s
save()

load('image/ReplicateScaleFilter.java')
rep("destWidth = (int) (width * ((double) destHeight / srcHeight));",
    "destWidth = Math.max(1, (int) ((long) width * destHeight / srcHeight));")
rep("destHeight = (int) (height * ((double) destWidth / srcWidth));",
    "destHeight = Math.max(1, (int) ((long) height * destWidth / srcWidth));")
a = s.index("setPixels(int x, int y")
a = s.rindex("    /**", 0, a)
def scale(t):
    return """    public void setPixels(int x, int y, int w, int h,
	   ColorModel model, """ + t + """[] pixels, int offset, int scansize)
    {
	if (srccols == null)
	    makeTables();
	// The columns and rows whose middle is in this part
	int x1 = 0, x2, y1 = 0, y2;
	while (x1 < destWidth && srccols[x1] < x) x1++;
	for (x2 = x1; x2 < destWidth && srccols[x2] < x + w; x2++);
	while (y1 < destHeight && srcrows[y1] < y) y1++;
	for (y2 = y1; y2 < destHeight && srcrows[y2] < y + h; y2++);
	int n = x2 - x1;
	if (n == 0)
	    return;
	""" + t + """[] row = new """ + t + """[n];
	int last = -1;
	for (int yp = y1; yp < y2; yp++)
	{
	    if (srcrows[yp] != last)
	    {
		last = srcrows[yp];
		int start = offset + (last - y) * scansize - x;
		for (int i = 0; i < n; i++)
		    row[i] = pixels[start + srccols[x1 + i]];
	    }
	    consumer.setPixels(x1, yp, n, 1, model, row, 0, n);
	}
    }

"""
s = s[:a] + """    /** The source column and row for each one of the result */
    private void makeTables()
    {
	srccols = new int[destWidth];
	for (int i = 0; i < destWidth; i++)
	    srccols[i] = (2 * i + 1) * srcWidth / (2 * destWidth);
	srcrows = new int[destHeight];
	for (int i = 0; i < destHeight; i++)
	    srcrows[i] = (2 * i + 1) * srcHeight / (2 * destHeight);
    }

""" + scale("byte") + scale("int") + "}\n"
save()

load('image/AreaAveragingScaleFilter.java')
a = s.index("setHints(int flags)")
a = s.rindex("    /**", 0, a)
s = s[:a] + """    /** True when whole rows come from top to bottom, false: replicate */
    private boolean inOrder;

    /** The rows that make up the next row of the result: how much of each
	colour (and of alpha) there is, and how much of it is still missing */
    private int[] sum;
    private int destRow, missing;

    public void setHints(int flags)
    {
	int needed = TOPDOWNLEFTRIGHT | COMPLETESCANLINES;
	inOrder = (flags & needed) == needed;
	consumer.setHints(flags);
    }

    public void setColorModel(ColorModel model)
    {
	consumer.setColorModel(ColorModel.getRGBdefault());
    }

    public void setPixels(int x, int y, int w, int h,
	   ColorModel model, byte[] pixels, int offset, int scansize)
    {
	if (!inOrder)
	{
	    super.setPixels(x, y, w, h, model, pixels, offset, scansize);
	    return;
	}
	int[] row = new int[w];
	for (int i = 0; i < h; i++)
	{
	    for (int k = 0; k < w; k++)
		row[k] = model.getRGB(pixels[offset + i * scansize + k] & 0xff);
	    addRow(y + i, row, 0);
	}
    }

    public void setPixels(int x, int y, int w, int h,
	   ColorModel model, int[] pixels, int offset, int scansize)
    {
	if (!inOrder)
	{
	    super.setPixels(x, y, w, h, model, pixels, offset, scansize);
	    return;
	}
	boolean direct = model == ColorModel.getRGBdefault();
	int[] row = direct ? pixels : new int[w];
	for (int i = 0; i < h; i++)
	{
	    int start = offset + i * scansize;
	    if (!direct)
	    {
		for (int k = 0; k < w; k++)
		    row[k] = model.getRGB(pixels[start + k]);
		start = 0;
	    }
	    addRow(y + i, row, start);
	}
    }

    /** Adds a row of the source. All sums fit into an int up to 8192 pixels */
    private void addRow(int y, int[] pixels, int start)
    {
	if (y == 0)
	{
	    sum = new int[4 * destWidth];
	    destRow = 0;
	    missing = srcHeight;
	}

	// The means in this row, 0 to 255 * 16. A pixel of the source is
	// destWidth wide, one of the result srcWidth.
	int[] mean = new int[4 * destWidth];
	int d = 0, room = srcWidth, a = 0, r = 0, g = 0, b = 0;
	for (int x = 0; x < srcWidth; x++)
	{
	    int c = pixels[start + x];
	    int ca = c >>> 24, cr = (c >> 16) & 0xff, cg = (c >> 8) & 0xff, cb = c & 0xff;
	    if (ca != 255)
	    {
		// Transparent colours do not count
		cr = cr * ca / 255;
		cg = cg * ca / 255;
		cb = cb * ca / 255;
	    }
	    int left = destWidth;
	    while (left > 0)
	    {
		int n = left < room ? left : room;
		a += n * ca;
		r += n * cr;
		g += n * cg;
		b += n * cb;
		left -= n;
		room -= n;
		if (room == 0)
		{
		    mean[d] = (a << 4) / srcWidth;
		    mean[d + 1] = (r << 4) / srcWidth;
		    mean[d + 2] = (g << 4) / srcWidth;
		    mean[d + 3] = (b << 4) / srcWidth;
		    d += 4;
		    a = r = g = b = 0;
		    room = srcWidth;
		}
	    }
	}

	int left = destHeight;
	while (left > 0 && destRow < destHeight)
	{
	    int n = left < missing ? left : missing;
	    for (int i = 0; i < mean.length; i++)
		sum[i] += n * mean[i];
	    left -= n;
	    missing -= n;
	    if (missing == 0)
	    {
		int[] row = new int[destWidth];
		int all = srcHeight << 4, half = all >> 1;
		for (int i = 0, k = 0; i < destWidth; i++, k += 4)
		{
		    int ma = (sum[k] + half) / all;
		    int mr = (sum[k + 1] + half) / all;
		    int mg = (sum[k + 2] + half) / all;
		    int mb = (sum[k + 3] + half) / all;
		    if (ma != 0 && ma != 255)
		    {
			mr = Math.min(255, mr * 255 / ma);
			mg = Math.min(255, mg * 255 / ma);
			mb = Math.min(255, mb * 255 / ma);
		    }
		    row[i] = ma << 24 | mr << 16 | mg << 8 | mb;
		    sum[k] = sum[k + 1] = sum[k + 2] = sum[k + 3] = 0;
		}
		consumer.setPixels(0, destRow++, destWidth, 1, ColorModel.getRGBdefault(), row, 0, destWidth);
		missing = srcHeight;
	    }
	}
    }
}
"""
save()

load('image/RGBImageFilter.java')
rep("""	origmodel = model;
	newmodel = model;

	if( ( model instanceof IndexColorModel) && canFilterIndexColorModel  ) {
		newmodel = filterIndexColorModel( (IndexColorModel) model );
""", """	if( ( model instanceof IndexColorModel) && canFilterIndexColorModel  ) {
		substituteColorModel( model, filterIndexColorModel( (IndexColorModel) model ) );
""")
body("    public void filterRGBPixels(int x", """
    public void filterRGBPixels(int x,
				int y,
				int w,
				int h,
				int[] pixels,
				int off,
				int scansize)
    {
	for (int yp = y; yp < y + h; yp++, off += scansize)
	    for (int i = 0; i < w; i++)
		pixels[off + i] = filterRGB(x + i, yp, pixels[off + i]);
	consumer.setPixels(x, y, w, h, ColorModel.getRGBdefault(), pixels, off - h * scansize, scansize);
    }""")
a = s.index("    public void setPixels(int x")
a = s.rindex("    /**", 0, a)
b = s.index("    /**", s.index("private int makeColor( int a"))
def flt(t, mask):
    return """    public void setPixels(int x, int y, int w, int h,
                          ColorModel model, """ + t + """[] pixels,
                          int offset, int scansize)
    {
	if (model == origmodel && model != null)
	{
	    consumer.setPixels(x, y, w, h, newmodel, pixels, offset, scansize);
	    return;
	}
	int[] row = new int[w];
	for (int i = 0; i < h; i++, offset += scansize)
	{
	    for (int k = 0; k < w; k++)
		row[k] = model.getRGB(pixels[offset + k]""" + mask + """);
	    filterRGBPixels(x, y + i, w, 1, row, 0, w);
	}
    }

"""
s = s[:a] + flt("byte", " & 0xff") + flt("int", "") + s[b:]
save()

load('image/CropImageFilter.java')
a = s.index("    public void setPixels(int x")
a = s.rindex("    /**", 0, a)
def crop(t):
    return """    public void setPixels(int x, int y, int w, int h,
	   ColorModel model, """ + t + """[] pixels, int offset, int scansize)
    {
	int x1 = Math.max(x, this.x), y1 = Math.max(y, this.y);
	int x2 = Math.min(x + w, this.x + width);
	int y2 = Math.min(y + h, this.y + height);
	if (x1 < x2 && y1 < y2)
	    consumer.setPixels(x1 - this.x, y1 - this.y, x2 - x1, y2 - y1, model, pixels,
			       offset + (y1 - y) * scansize + x1 - x, scansize);
    }

"""
s = s[:a] + crop("byte") + crop("int") + "}\n"
save()

load('image/Raster.java')
# The two distances were the wrong way round
rep("""    SampleModel sm = new ComponentSampleModel(dataBuffer.getDataType(),
					      w, h,
					      scanlineStride,
					      pixelStride,
""", """    SampleModel sm = new PixelInterleavedSampleModel(dataBuffer.getDataType(),
					      w, h,
					      pixelStride,
					      scanlineStride,
""")
rep("    SampleModel sm = new ComponentSampleModel(dataType,", "    SampleModel sm = new PixelInterleavedSampleModel(dataType,")
save()
# Equal models had to be the same object
for name, ints, arrays in (('ComponentSampleModel', 'scanlineStride pixelStride', 'bandOffsets bankIndices'),
                           ('SinglePixelPackedSampleModel', 'scanlineStride', 'bitMasks')):
    load('image/%s.java' % name)
    tests = ['m.%s == %s' % (f, f) for f in ('width height numBands dataType ' + ints).split()]
    tests += ['java.util.Arrays.equals(m.%s, %s)' % (f, f) for f in arrays.split()]
    s = s[:s.rindex('}')] + """
  public boolean equals(Object o)
  {
    if (o == null || o.getClass() != getClass())
      return false;
    %s m = (%s) o;
    return %s;
  }

  public int hashCode()
  {
    return ((width * 31 + height) * 31 + numBands) * 31 + scanlineStride;
  }
}
""" % (name, name, ' && '.join(tests))
    save()

load('image/IndexColorModel.java')
rep("  private BigInteger validBits = BigInteger.ZERO;", "  /** null: all of them (made when a program asks for it) */\n  private BigInteger validBits;")
rep("""    // Generate a bigint with 1's for every pixel
    validBits = validBits.setBit(size).subtract(BigInteger.ONE);
""", "    init(bits);\n", 3)
rep("    if (!hasAlpha)\n      for (int i = 0; i < size; i++)\n	rgb[i] = cmap[i + start] | 0xff000000;\n    else\n      System.arraycopy(cmap, start, rgb, 0, size);\n  }",
    "    System.arraycopy(cmap, start, rgb, 0, size);\n    init(bits);\n  }")
rep("    this (bits, size, reds, greens, blues, (byte[]) null);\n    this.trans = trans;",
    "    this (bits, size, reds, greens, blues, (byte[]) null);\n    this.trans = trans;\n    init(bits);")
# A completely transparent colour is the transparent pixel
rep("                      | (blues[i] & 0xff));\n          }\n      }\n\n    init", "                      | (blues[i] & 0xff));\n            if (alphas[i] == 0 && trans < 0)\n              trans = i;\n          }\n      }\n\n    init")
rep("  public final int getMapSize ()", """  private void init (int bits)
  {
    // The constructors of ColorModel take these for the size of a colour
    pixel_bits = bits;
    this.bits = nArray(8, 4);
    transferType = bits <= 8 ? DataBuffer.TYPE_BYTE : DataBuffer.TYPE_USHORT;
    if (trans >= 0 && trans < map_size)
      {
        rgb[trans] &= 0xffffff;
        hasAlpha = true;
        if (opaque)
          transparency = BITMASK;
      }
    else
      {
        trans = -1;
        hasAlpha = !opaque;
        if (opaque)
          transparency = OPAQUE;
      }
  }

  public final int getMapSize ()""")
rep("(byte) ((generateMask (ci)  & rgb[i]) >> (ci * pixel_bits))", "(byte) (rgb[i] >> (ci * 8))")
for i, c in enumerate(("Blue", "Green", "Red", "Alpha")):
    body("  public final int get" + c + " (int pixel)", "  public final int get" + c + " (int pixel)\n  {\n    return (getRGB (pixel) >> " + str(8 * i) + ") & 0xff;\n  }")
rep("    if (pixel < map_size)\n	    return rgb[pixel];", "    if (pixel >= 0 && pixel < map_size)\n	    return rgb[pixel];")
a = s.index("   //pixel_bits is number of bits to be in generated mask")
b = s.index("  private int generateMask")
s = s[:a] + s[b:]
body("  private int generateMask (int offset)", """
  private BigInteger allBits ()
  {
    return BigInteger.ONE.shiftLeft (map_size).subtract (BigInteger.ONE);
  }""")
rep("return validBits.testBit(pixel);", "return pixel >= 0 && pixel < map_size && (validBits == null || validBits.testBit(pixel));")
body("  public boolean isValid()", "  public boolean isValid()\n  {\n    return validBits == null || validBits.equals (allBits ());\n  }")
rep("    return validBits;", "    if (validBits == null)\n      validBits = allBits ();\n    return validBits;")
# Without these there is no BufferedImage with a palette
end = s.rindex("}")
s = s[:end] + """
  public SampleModel createCompatibleSampleModel(int w, int h)
  {
    return new PixelInterleavedSampleModel(transferType, w, h, 1, w,
                                           new int[] { 0 });
  }

  public WritableRaster createCompatibleWritableRaster(int w, int h)
  {
    return Raster.createWritableRaster(createCompatibleSampleModel(w, h), null);
  }

  public boolean isCompatibleSampleModel(SampleModel sm)
  {
    return sm.getTransferType() == transferType && sm.getNumBands() == 1;
  }

  /** The last colour that nearest() was asked for, and its answer */
  private transient int lastColor;
  private transient int lastPixel = -1;

  /**
   * Finds the colour in the map that comes closest to another one
   */
  private synchronized int nearest(int argb)
  {
    if (trans >= 0 && (argb >>> 24) < 128)
      return trans;
    if (lastPixel >= 0 && argb == lastColor)
      return lastPixel;
    int best = 0;
    int bestDistance = Integer.MAX_VALUE;
    for (int i = 0; i < map_size && bestDistance > 0; i++)
      {
        int c = rgb[i];
        if (i == trans)
          continue;
        int a = (c >>> 24) - (argb >>> 24);
        int r = ((c >> 16) & 0xff) - ((argb >> 16) & 0xff);
        int g = ((c >> 8) & 0xff) - ((argb >> 8) & 0xff);
        int b = (c & 0xff) - (argb & 0xff);
        int distance = a * a + r * r + g * g + b * b;
        if (distance < bestDistance)
          {
            bestDistance = distance;
            best = i;
          }
      }
    lastColor = argb;
    lastPixel = best;
    return best;
  }

  public Object getDataElements(int argb, Object pixel)
  {
    int i = nearest(argb);
    if (transferType == DataBuffer.TYPE_BYTE)
      {
        byte[] b = pixel == null ? new byte[1] : (byte[]) pixel;
        b[0] = (byte) i;
        return b;
      }
    short[] s = pixel == null ? new short[1] : (short[]) pixel;
    s[0] = (short) i;
    return s;
  }
}
"""
save()

load('image/ColorModel.java')
rep("    return new DirectColorModel(32, 0xff0000, 0xff00, 0xff, 0xff000000);", """    synchronized (ColorModel.class)
      {
        if (rgbDefault == null)
          rgbDefault = new DirectColorModel(32, 0xff0000, 0xff00, 0xff, 0xff000000);
        return rgbDefault;
      }""")
rep("  int[] bits;\n", "  private static ColorModel rgbDefault;\n\n  int[] bits;\n")
save()

load('image/ComponentColorModel.java')
# Bytes in RGB, the usual case, without floating point numbers (which were
# also rounded down to 0 or 255 here)
rep("  public int getRGB(Object inData)\n  {\n", """  public int getRGB(Object inData)
  {
    if (simple(inData))
      {
        byte[] b = (byte[]) inData;
        int rgb = (b[0] & 255) << 16 | (b[1] & 255) << 8 | (b[2] & 255);
        int a = hasAlpha() ? b[3] & 255 : 255;
        if (a != 0 && a != 255 && isAlphaPremultiplied())
          rgb = Math.min(255, (b[0] & 255) * 255 / a) << 16
                | Math.min(255, (b[1] & 255) * 255 / a) << 8
                | Math.min(255, (b[2] & 255) * 255 / a);
        return a << 24 | rgb;
      }
""")
rep("  public Object getDataElements(int rgb, Object pixel)\n  {\n", """  private boolean simple(Object pixel)
  {
    return transferType == DataBuffer.TYPE_BYTE && cspace.isCS_sRGB()
           && (pixel == null || pixel instanceof byte[]) && bits.length >= 3
           && bits[0] == 8 && bits[1] == 8 && bits[2] == 8;
  }

  public Object getDataElements(int rgb, Object pixel)
  {
    if (simple(pixel))
      {
        byte[] b = pixel == null ? new byte[getNumComponents()] : (byte[]) pixel;
        int red = (rgb >> 16) & 255, green = (rgb >> 8) & 255, blue = rgb & 255;
        if (hasAlpha())
          {
            int a = rgb >>> 24;
            b[3] = (byte) a;
            if (isAlphaPremultiplied())
              {
                red = red * a / 255;
                green = green * a / 255;
                blue = blue * a / 255;
              }
          }
        b[0] = (byte) red;
        b[1] = (byte) green;
        b[2] = (byte) blue;
        return b;
      }
""")
save()

load('color/ColorSpace.java')
rep("            ICC_Profile profile = new ICC_Profile(colorspace);\n", "")
rep("new ICC_ColorSpace(profile);", """colorspace == CS_sRGB
              ? new ICC_ColorSpace()
              : new ICC_ColorSpace(new ICC_Profile(colorspace));""")
save()

load('color/ICC_ColorSpace.java')
rep("    converter = getConverter(profile);\n    thisProfile = profile;\n    nComponents = profile.getNumComponents();\n    type = profile.getColorSpaceType();\n    makeArrays();\n  }\n",
    "    converter = getConverter(profile);\n    thisProfile = profile;\n    nComponents = profile.getNumComponents();\n    type = profile.getColorSpaceType();\n    makeArrays();\n  }\n" """
  /** sRGB: its profile is only made when a program asks for it */
  ICC_ColorSpace()
  {
    super(TYPE_RGB, 3);
    converter = new SrgbConverter();
    nComponents = 3;
    type = TYPE_RGB;
    makeArrays();
  }

  private void writeObject(java.io.ObjectOutputStream s) throws IOException
  {
    getProfile();
    s.defaultWriteObject();
  }
""")
body("  public ICC_Profile getProfile()", """
  public synchronized ICC_Profile getProfile()
  {
    if (thisProfile == null)
      thisProfile = new ICC_Profile(CS_sRGB);
    return thisProfile;
  }""")
save()

load('image/DirectColorModel.java')
rep("    if (!hasAlpha())\n      return 0;", "    if (!hasAlpha())\n      return 255;")
rep("""    int field = pixel & getMask(component);
    int to8BitShift =
      8 - shifts[component] - getComponentSize(component);
    return (to8BitShift>0) ?
      (field << to8BitShift) :
      (field >>> (-to8BitShift));""", """    int size = getComponentSize(component);
    int value = (pixel & getMask(component)) >>> shifts[component];
    if (size == 8 || size == 0)
      return value;
    if (size > 8)
      return value >>> (size - 8);
    return value * 255 / ((1 << size) - 1);""")
rep("      value = value*255/getAlpha(pixel);", """      {
        int alpha = getAlpha(pixel);
        value = alpha == 0 ? 0 : Math.min(255, value * 255 / alpha);
      }""")
body("  public final int getRGB(int pixel)", """
  public final int getRGB(int pixel)
  {
    if (this == getRGBdefault())
      return pixel;
    return super.getRGB(pixel);
  }""")
save()

load('Image.java')
body("  public Image getScaledInstance(int width, int height, int flags)", """
  public Image getScaledInstance(int width, int height, int flags)
  {
    boolean smooth = (flags & (SCALE_SMOOTH | SCALE_AREA_AVERAGING)) != 0;
    ReplicateScaleFilter filter = smooth
      ? new AreaAveragingScaleFilter(width, height)
      : new ReplicateScaleFilter(width, height);
    return Toolkit.getDefaultToolkit().createImage(
      new FilteredImageSource(getSource(), filter));
  }""")
if "AreaAveragingScaleFilter;" not in s:
    rep("import java.awt.image.ReplicateScaleFilter;", "import java.awt.image.AreaAveragingScaleFilter;\nimport java.awt.image.ReplicateScaleFilter;")
save()
PY

# java.awt.AWTKeyStroke: the static initializer filled a table of all
# VK_ names by reflection over KeyEvent (getFields() and Field.get() for
# 240 fields). On an A1200 that took 28 s, and every AWT program paid it
# at start-up (the event thread initializes the class, main waits for it).
# The table is only needed by getAWTKeyStroke(String): build it there.
python3 - "$CP/java/awt/AWTKeyStroke.java" <<'PY'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
def rep(old, new):
    global s
    assert old in s, old
    s = s.replace(old, new, 1)
rep("""  private static final HashMap vktable = new HashMap();
  static
  {""", """  private static HashMap vktable;
  private static synchronized HashMap getVKTable()
  {
    if (vktable != null)
      return vktable;
    vktable = new HashMap();""")
rep("""          return null;
        }
      });
  }""", """          return null;
        }
      });
    return vktable;
  }""")
rep("Integer code = (Integer) vktable.get(token);", "Integer code = (Integer) getVKTable().get(token);")
open(p, 'w', encoding='latin-1').write(s)
PY

# java.lang.VMString: intern() is native. The VM keeps one table for string
# literals (ldc) and String.intern(), so "a" + "b" interned is the literal
# "ab", as the JLS wants. (The reference version kept its own WeakHashMap
# that the literals never got into.)
python3 - "$CP/vm/reference/java/lang/VMString.java" <<'PY'
import re, sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
new, n = re.subn(r"  static String intern\(String str\)\n  \{.*?\n    return str;\n  \}",
                 "  static native String intern(String str);", s, flags=re.S)
assert n == 1
new = new.replace("  private static final WeakHashMap internTable = new WeakHashMap();\n", "")
open(p, 'w', encoding='latin-1').write(new)
PY

# java.lang.VMThrowable: stack traces. A Throwable keeps the methods and program
# counters of the frames; the VM makes text of them, with file names and line
# numbers, when somebody wants to see them (src/lines.c). The reference
# version had none at all.
cat > "$CP/vm/reference/java/lang/VMThrowable.java" <<'JAVA'
package java.lang;

/** Stack traces for JAmiga, see ci/classpath.sh */
final class VMThrowable
{
  /** Two for each frame: the method (an address in the VM) and the pc */
  private final int[] frames;

  private VMThrowable(int[] frames)
  {
    this.frames = frames;
  }

  private static native int[] frames();

  /** "class method line file" for each frame, see src/lines.h */
  private static native String describe(int[] frames);

  static VMThrowable fillInStackTrace(Throwable t)
  {
    int[] f = frames();
    return f == null ? null : new VMThrowable(f);
  }

  StackTraceElement[] getStackTrace(Throwable t)
  {
    String text = describe(frames);
    if (text == null)
      return new StackTraceElement[0];
    StackTraceElement[] result = new StackTraceElement[frames.length / 2];
    int start = 0;
    for (int k = 0; k < result.length; k++)
      {
        int end = text.indexOf('\n', start);
        int a = text.indexOf(' ', start);
        int b = text.indexOf(' ', a + 1);
        int c = text.indexOf(' ', b + 1);
        int line = Integer.parseInt(text.substring(b + 1, c));
        result[k] = new StackTraceElement(c + 1 < end ? text.substring(c + 1, end) : null, line,
                                          text.substring(start, a).replace('/', '.'),
                                          text.substring(a + 1, b), line == -2);
        start = end + 1;
      }
    return result;
  }
}
JAVA

# java.lang.StackTraceElement: as the JDK prints it, "Hello.main(Hello.java:5)"
# without a space, and native methods have a file name.
python3 - "$CP/java/lang/StackTraceElement.java" <<'PY'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
for old, new in (('sb.append(" (");\n    if (fileName != null)', 'sb.append(\'(\');\n    if (fileName != null && !isNative)'),):
    assert s.count(old) == 1, old
    s = s.replace(old, new)
open(p, 'w', encoding='latin-1').write(s)
PY

# The texts of a NumberFormatException, as with Sun's JDK
python3 - "$CP/java/lang" <<'PY'
import sys
def patch(name, pairs):
    p = sys.argv[1] + '/' + name + '.java'
    s = open(p, encoding='latin-1').read()
    for old, new, n in pairs:
        assert s.count(old) == n, (name, old)
        s = s.replace(old, new)
    open(p, 'w', encoding='latin-1').write(s)

none = 'throw new NumberFormatException()'
text = 'throw new NumberFormatException(NumberFormatException.text(str))'
patch('NumberFormatException', (('''    super(s);
  }
''', '''    super(s);
  }

  /** The message for a string that is no number. */
  static String text(String s)
  {
    return s == null ? "null" : "For input string: \\"" + s + '"';
  }
''', 1),))
patch('Integer', ((none, text, 6),))
patch('Long', ((none, text, 6),))
for name, type in (('Byte', 'byte'), ('Short', 'short')):
    test = '    if ((%s) i != i)\n      ' % type
    patch(name, (
        ('radix, false);\n' + test + none, 'radix, false);\n' + test
         + 'throw new NumberFormatException("Value out of range. Value:\\"" + s + "\\" Radix:" + radix)', 1),
        ('10, true);\n' + test + none, '10, true);\n' + test
         + 'throw new NumberFormatException("Value " + i + " out of range from input " + s)', 1)))
PY

# java -ea: the options of the command line (src/main.c). Without them no class
# checks its assertions, as with other VMs; the reference version had them
# always on.
python3 - "$CP/vm/reference/java/lang/VMClassLoader.java" "$CP/java/lang/Class.java" <<'PY'
import re, sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
def rep(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)
rep("""  static final boolean defaultAssertionStatus()
  {
    return true;
  }
""", """  static final boolean defaultAssertionStatus()
  {
    return assertionStatus("");
  }

  /** The same for the classes of the system (java -esa) */
  static final boolean systemAssertionStatus()
  {
    return assertionStatus("S");
  }

  /** One line for each option: + or -, then "S", ":package...", ":class" or nothing */
  private static native String assertionOptions();

  /** The last option of this kind counts */
  private static boolean assertionStatus(String kind)
  {
    String options = assertionOptions();
    if (options == null)
      return false;
    options = "\\n" + options;
    return options.lastIndexOf("\\n+" + kind + "\\n") > options.lastIndexOf("\\n-" + kind + "\\n");
  }

  /** The options for packages, or those for classes */
  private static Map assertionMap(boolean packages)
  {
    Map map = new HashMap();
    String options = assertionOptions();
    if (options == null)
      return map;
    int end;
    for (int i = 0; (end = options.indexOf('\\n', i)) >= 0; i = end + 1)
      {
        String name = options.substring(i + 1, end);
        if (! name.startsWith(":") || name.endsWith("...") != packages)
          continue;
        name = name.substring(1, name.length() - (packages ? 3 : 0));
        // (null: the package without a name)
        map.put(packages && name.length() == 0 ? null : name, Boolean.valueOf(options.charAt(i) == '+'));
      }
    return map;
  }
""")
for name, packages in (("package", "true"), ("class", "false")):
    rep("  static final Map %sAssertionStatus()\n  {\n    return new HashMap();\n" % name,
        "  static final Map %sAssertionStatus()\n  {\n    return assertionMap(%s);\n" % (name, packages))
s = s.replace("   * XXX - Not implemented yet; this requires native help.\n   *\n", "")
open(p, 'w', encoding='latin-1').write(s)
p = sys.argv[2]
s = open(p, encoding='latin-1').read()
rep("return VMClassLoader.defaultAssertionStatus();", "return VMClassLoader.systemAssertionStatus();")
open(p, 'w', encoding='latin-1').write(s)
PY

# java.lang.VMClassLoader: the boot class loader is the VM's class path.
# loadClass() returned null (so Class.forName(name, init, null), e.g. in
# ObjectInputStream, never found a class) and getResources() built file:
# URLs, which threw an Error as there is no file: handler. Resources now
# come from the class path as jres: URLs (de.jamiga.io.Resources), so
# ResourceBundle and the locale data find their .properties.
# Thread.holdsLock() called notify() and caught the exception. The AWT asks
# with each event.
# Capital and small letters: most texts are ASCII. The tables of Character
# take a quarter of a second to load, and each AWT program needed them for
# the name of its font.
python3 - "$CP/java/lang/String.java" <<'PY2'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
for name, first in (('toLowerCase', 'A'), ('toUpperCase', 'a')):
    head = '  public String %s(Locale loc)\n  {\n' % name
    assert s.count(head) == 1
    s = s.replace(head, head + """    String ascii = changeAscii(loc, '%s');
    if (ascii != null)
      return ascii;

""" % first)
i = s.rindex('}')
s = s[:i] + """
  /**
   * Changes the case of the 26 letters from a first one on. Returns null if
   * there are other characters than ASCII, or special rules.
   */
  private String changeAscii(Locale loc, char first)
  {
    if ("tr".equals(loc.getLanguage()))
      return null;
    char[] text = value;
    char last = (char) (first + 25);
    int end = offset + count;
    for (int i = offset; i < end; i++)
      {
        char c = text[i];
        if (c >= 128)
          return null;
        if (c >= first && c <= last)
          {
            if (text == value)
              text = (char[]) value.clone();
            text[i] = (char) (c ^ 32);
          }
      }
    return text == value ? this : new String(text, offset, count, true);
  }
""" + s[i:]
open(p, 'w', encoding='latin-1').write(s)
PY2

python3 - "$CP/vm/reference/java/lang/VMThread.java" <<'PY2'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
a = s.index('    static boolean holdsLock(Object obj)')
s = s[:a] + '    static native boolean holdsLock(Object obj);\n}\n'
# (src/threads.c: from here on no stop() any more. The VM stops no thread
# whose current method is in this class)
a = '\t    running = false;\n'
assert s.count(a) == 1
s = s.replace(a, '\t    nativeStop(null);\n' + a)
open(p, 'w', encoding='latin-1').write(s)
PY2

python3 - "$CP/vm/reference/java/lang/VMClassLoader.java" <<'PY2'
import re, sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
new, n = re.subn(r"(  static final Class loadClass\(String name, boolean resolve\)\n    throws ClassNotFoundException\n  \{\n)    return null;\n",
                 r"\1    try\n      {\n        return VMClass.forName(name);\n      }\n    catch (ClassNotFoundException e)\n      {\n        return null;\n      }\n", s)
assert n == 1
new, n = re.subn(r"(  static Enumeration getResources\(String name\)\n  \{\n).*?\n    return v.elements\(\);\n",
                 r"\1    Vector v = new Vector();\n    URL url = de.jamiga.io.Resources.find(name);\n    if (url != null)\n      v.add(url);\n    return v.elements();\n", new, flags=re.S)
assert n == 1
open(p, 'w', encoding='latin-1').write(new)
PY2

# URL.getContent(): the type of a file or resource was not guessed from its
# name, and there was no handler for pictures: a program got an InputStream
# where the JDK returns an ImageProducer (JHotDraw had no pictures in its
# buttons).
python3 - "$CP/java/net/URLConnection.java" <<'PY2'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
old = "    String type = getContentType();\n"
assert s.count(old) == 1
s = s.replace(old, old + "    if (type == null)\n      type = guessContentTypeFromName(url.getFile());\n")
open(p, 'w', encoding='latin-1').write(s)
PY2

# java.lang.Package: getPackage() returned null for each class, and programs
# that ask for their own version (JHotDraw) ended in a NullPointerException.
# Now the manifests of the JAR files on the class path are read
# (de.jamiga.io.ClassPathPackages). A class always has a package, as in the
# JDK; the one without a name is null there, too.
# The system class loader has no URLs: the VM finds what is on the class
# path, so ClassLoader.getResources() would list all of it twice.
# java.util.Properties: getProperty(name) called getProperty(name, null). A
# subclass that overrides the second one with the help of the first (the
# telnet program JTA) ran in a circle until the memory was full.
python3 - "$CP/vm/reference/java/lang/VMClassLoader.java" "$CP/java/lang/Class.java" "$CP/java/lang/ClassLoader.java" "$CP/java/util/Properties.java" "$CP/java/lang/Package.java" <<'PY2'
import re, sys
vmcl, cls, loader, props, package = sys.argv[1:]

def change(path, pairs):
    s = open(path, encoding='latin-1').read()
    for old, new in pairs:
        assert s.count(old) == 1, (path, old)
        s = s.replace(old, new)
    open(path, 'w', encoding='latin-1').write(s)

change(vmcl, [("""  static Package getPackage(String name)
  {
    return null;
  }
""", """  static Package getPackage(String name)
  {
    synchronized (packages)
      {
        Package p = (Package) packages.get(name);
        if (p == null)
          {
            Object[] info = de.jamiga.io.ClassPathPackages.find(name);
            if (info != null)
              p = addPackage(name, info);
          }
        return p;
      }
  }

  /** The packages somebody asked for */
  private static final HashMap packages = new HashMap();

  private static Package addPackage(String name, Object[] info)
  {
    Package p = new Package(name, (String) info[0], (String) info[1],
                            (String) info[2], (String) info[3],
                            (String) info[4], (String) info[5], (URL) info[6]);
    packages.put(name, p);
    return p;
  }

  /** The package of a class of the VM: there is one in any case */
  static Package getClassPackage(String name)
  {
    if (name.length() == 0)
      return null;
    synchronized (packages)
      {
        Package p = getPackage(name);
        return p != null ? p : addPackage(name, new Object[7]);
      }
  }
"""), ("""    return new Package[0];
""", """    String[] names = de.jamiga.io.ClassPathPackages.names();
    synchronized (packages)
      {
        for (int i = 0; i < names.length; i++)
          getPackage(names[i]);
        return (Package[]) packages.values().toArray(new Package[packages.size()]);
      }
""")])
change(cls, [("""      return cl.getPackage(getPackagePortion(getName()));
    return null;
""", """      {
        Package p = cl.getPackage(getPackagePortion(getName()));
        // (the VM has loaded it, without a manifest)
        return p != null || isArray() || cl != ClassLoader.systemLoader() ? p
          : VMClassLoader.getClassPackage(getPackagePortion(getName()));
      }
    return isPrimitive() || isArray() ? null
      : VMClassLoader.getClassPackage(getPackagePortion(getName()));
""")])
change(package, [("cl.getPackage(name) : null;", "cl.getPackage(name) : VMClassLoader.getPackage(name);"),
                 ("cl.getPackages() : new Package[0];", "cl.getPackages() : VMClassLoader.getPackages();"),
                 ("""    // Sun's implementation returns the packages loaded by the bootstrap
    // classloader if cl is null, but right now our bootstrap classloader
    // does not create any Packages.
""", ""),
                 ("""    StringTokenizer versionTokens""", """    if (specVersion == null)
      throw new NumberFormatException("no version");
    StringTokenizer versionTokens""")])
s = open(loader, encoding='latin-1').read()
s, n = re.subn(r"(  private static URL\[\] getSystemClassLoaderUrls\(\)\n  \{\n).*?\n  \}\n",
               r"\1    return new URL[0];\n  }\n", s, flags=re.S)
assert n == 1
open(loader, 'w', encoding='latin-1').write(s)
change(props, [("""    return getProperty(key, null);
""", """    Properties prop = this;
    do
      {
        String value = (String) prop.get(key);
        if (value != null)
          return value;
        prop = prop.defaults;
      }
    while (prop != null);
    return null;
""")])
PY2

# ClassLoader.definePackage(): version and vendor were mixed up, so NetBeans
# and others saw "NetBeans" as the version of a package.
# FontMetrics.getStringBounds() was missing.
python3 - "$CP/java/lang/ClassLoader.java" "$CP/java/awt/FontMetrics.java" <<'PY2'
import sys
def patch(p, reps):
    s = open(p, encoding='latin-1').read()
    for old, new in reps:
        assert s.count(old) == 1, (p, old)
        s = s.replace(old, new)
    open(p, 'w', encoding='latin-1').write(s)
patch(sys.argv[1], [("""                                  String specVendor, String specVersion,
                                  String implTitle, String implVendor,
                                  String implVersion, URL sealed)
""", """                                  String specVersion, String specVendor,
                                  String implTitle, String implVersion,
                                  String implVendor, URL sealed)
""")])
patch(sys.argv[2], [("""// Generic FontRenderContext used when getLineMetrics is called with a
""", """/** The place that a text takes, relative to the start of its base line. */
public java.awt.geom.Rectangle2D
getStringBounds(String text, Graphics g)
{
  return new java.awt.geom.Rectangle2D.Float(0, -getAscent(), stringWidth(text), getHeight());
}

// Generic FontRenderContext used when getLineMetrics is called with a
""")])
PY2

# Class.forName(name) only loaded the class: static { ... } blocks (drivers
# that register themselves) did not run until the first use.
python3 - "$CP/java/lang/Class.java" <<'PY2'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
old = "\t\t\t     VMSecurityManager.getClassContext()[1].getClassLoader());\n    return result;"
assert s.count(old) == 1
s = s.replace(old, old.replace("    return", "    else\n      VMClass.initialize(result);\n    return"))
open(p, 'w', encoding='latin-1').write(s)
PY2

# Start-up (round 11): System.<clinit> spent a fifth of the HelloWorld
# start on its properties. initProperties() put 60 encoding aliases into
# the properties and then copied all of them (clone()); the aliases are now
# a small table in EncodingManager, and the properties are not copied:
# setProperties(null) builds the defaults again instead. EncodingManager
# read its two properties through AccessController.doPrivileged(), which
# loaded 25 classes (security, ThreadLocal, WeakHashMap, ...): without a
# security manager it now asks System.getProperty() directly. The system
# class loader (URLClassLoader, URL, File, the default Policy, ...) is made
# on first use instead of in System.<clinit> and for the main thread's
# context class loader; the VM loads classes itself.
python3 - "$CP/java/lang/System.java" "$CP/gnu/java/io/EncodingManager.java" "$CP/java/lang/ClassLoader.java" "$CP/java/lang/Thread.java" <<'PY2'
import re, sys
def patch(p, f):
    s = open(p, encoding='latin-1').read()
    s = f(s)
    open(p, 'w', encoding='latin-1').write(s)

def rep(s, old, new, count=1):
    assert s.count(old) == count, old
    return s.replace(old, new)

def system(s):
    s = rep(s, "  static void initProperties() {\n    Properties defaultProperties = Runtime.defaultProperties;\n",
               "  static void initProperties() {\n    // JAmiga: the defaults are the system properties (no clone)\n"
               "    properties = Runtime.defaultProperties;\n    addDefaultProperties(properties);\n  }\n\n"
               "  static void addDefaultProperties(Properties defaultProperties) {\n")
    s, n = re.subn(r"\n    // Common encoding aliases\. See gnu\.java\.io\.EncodingManager\..*?\"8859_1\"\);\n\n    // 8859_1 is a safe",
                   "\n    // Encoding aliases: see EncodingManager.alias() (JAmiga)\n\n    // 8859_1 is a safe", s, flags=re.S)
    assert n == 1
    s = rep(s, "    // Note that we use clone here and not new.  Some programs assume\n    // that the system properties do not have a parent.\n    properties = (Properties) Runtime.defaultProperties.clone();\n  }\n",
               "  }\n")
    s, n = re.subn(r"(\n[ \t]*)properties = \(Properties\) Runtime\.defaultProperties\.clone\(\);",
                   r"\1properties = new Properties();\1VMRuntime.insertSystemProperties(properties);\1addDefaultProperties(properties);", s)
    assert n == 1
    s = rep(s, "  static void initSystemClassLoader() {\n    systemClassLoader = VMClassLoader.getSystemClassLoader();\n  }",
               "  static void initSystemClassLoader() {\n    // JAmiga: made on first use, see ClassLoader.systemLoader()\n  }")
    s = rep(s, "Class.forName(secman, false, systemClassLoader)", "Class.forName(secman, false, ClassLoader.systemLoader())")
    return s

def encoding(s):
    s = rep(s, "private static String getSystemProperty(String propName, String defaultValue)\n{\n",
               "private static String getSystemProperty(String propName, String defaultValue)\n{\n"
               "    // JAmiga: doPrivileged() is only needed with a security manager\n"
               "    if (System.getSecurityManager() == null)\n"
               "      return System.getProperty(propName, defaultValue);\n")
    s = rep(s, "  encoding = getSystemProperty(\"gnu.java.io.encoding_scheme_alias.\" + \n                                    encoding, encoding);\n",
               "  encoding = alias(encoding);\n", 2)
    s = rep(s, "static \n{\n  // Initialize hashtables\n",
               """/**
 * Resolves an encoding alias: a property gnu.java.io.encoding_scheme_alias.NAME
 * first, then the aliases that System used to put into the properties
 * (JAmiga: a table here, so start-up need not add 60 properties).
 */
private static String alias(String encoding)
{
  String a = getSystemProperty("gnu.java.io.encoding_scheme_alias." + encoding, null);
  if (a != null)
    return a;
  // Without "-", "_", ":" and the like, in small letters
  StringBuffer b = new StringBuffer();
  for (int i = 0; i < encoding.length(); i++)
    {
      char c = encoding.charAt(i);
      if (c >= 'A' && c <= 'Z')
        c += 32;
      if (c >= 'a' && c <= 'z' || c >= '0' && c <= '9')
        b.append(c);
    }
  String n = b.toString();
  if (n.equals("utf8"))
    return "UTF8";
  if (n.equals("ascii") || n.equals("usascii") || n.equals("646")
      || n.equals("iso646us") || n.equals("ascii7"))
    return "ASCII";
  if (n.equals("cp819") || n.equals("ibm819"))
    return "8859_1";
  // latin5 is number 9, but the first four are the same
  String[] prefixes = { "iso8859", "8859", "latin", "isolatin", "l" };
  for (int i = 0; i < prefixes.length; i++)
    {
      String p = prefixes[i];
      if (n.length() == p.length() + 1 && n.startsWith(p))
        {
          char c = n.charAt(p.length());
          if (c >= '1' && c <= (i < 2 ? '5' : '4'))
            return "8859_" + c;
        }
    }
  if (n.equals("cyrillic"))
    return "8859_5";
  return encoding;
}

static 
{
  // Initialize hashtables
""")
    # All others are those of java.nio.charset, which are in extra.zip
    for kind, stream in (("Decoder", "InputStream"), ("Encoder", "OutputStream")):
        low = kind.lower()
        var = "in" if kind == "Decoder" else "out"
        s = rep(s, "private static Constructor find%sConstructor(String encoding)" % kind, """private static %s charset%s(%s stream, String encoding)
    throws UnsupportedEncodingException
{
  try
    {
      return (%s) Class.forName("gnu.java.io.%s.%sCharset")
        .getConstructor(new Class[] { %s.class, String.class })
        .newInstance(new Object[] { stream, encoding });
    }
  catch (Exception e)
    {
      throw new UnsupportedEncodingException(encoding);
    }
}

private static Constructor find%sConstructor(String encoding)""" % (kind, kind, stream, kind, low[:6], kind, stream, kind))
        s = rep(s, "  Constructor cons = find%sConstructor(encoding);\n" % kind,
                   "  if (! isOld(encoding))\n    return charset%s(%s, encoding);\n  Constructor cons = find%sConstructor(encoding);\n" % (kind, var, kind))
        s = rep(s, "  try\n    {\n      Object[] params = new Object[] { %s };\n" % var,
                   "  try\n    {\n      if (! isOld(default_name))\n        return charset%s(%s, default_name);\n      Object[] params = new Object[] { %s };\n" % (kind, var, var))
    s = rep(s, "  // Load the class\n  try\n    {\n", """  // Load the class
  try
    {
      default_name = default_encoding;
      if (! isOld(default_encoding))
        try
          {
            default_decoder_instance = charsetDecoder(null, default_encoding);
            default_encoder_instance = charsetEncoder(null, default_encoding);
          }
        catch (UnsupportedEncodingException e)
          {
            // (as a JDK does)
            default_name = default_encoding = "8859_1";
          }
      if (isOld(default_encoding))
      {
""")
    s = rep(s, "      // Add items to the hashtable;\n", "      }\n      // Add items to the hashtable;\n")
    s = rep(s, "private static String default_encoding;\n", """private static String default_encoding;
private static String default_name;

/** Is it one of the classes of this package (UTF-8, ASCII, ISO 8859-1, 2, 4
    and 5; the table of number 3 has gaps in the wrong places)? */
private static boolean isOld(String encoding)
{
  String a = alias(encoding);
  return a.equals("UTF8") || a.equals("ASCII") || a.startsWith("8859_") && a.length() == 6 && ! a.equals("8859_3")
    || ! encoding_path.equals("gnu.java.io");
}
""")
    return s

def classloader(s):
    n = s.count("System.systemClassLoader")
    assert n == 6, n
    s = s.replace("System.systemClassLoader", "systemLoader()")
    s = rep(s, "  public static ClassLoader getSystemClassLoader()\n",
               """  /** JAmiga: the system class loader, made on first use */
  private static final Object systemLoaderLock = new Object();

  static ClassLoader systemLoader()
  {
    synchronized (systemLoaderLock)
      {
        if (System.systemClassLoader == null)
          System.systemClassLoader = VMClassLoader.getSystemClassLoader();
        return System.systemClassLoader;
      }
  }

  public static ClassLoader getSystemClassLoader()
""")
    return s

def thread(s):
    # the main thread's context class loader is the system class loader,
    # which is made when someone asks for it
    s = rep(s, "  private ClassLoader contextClassLoader;\n",
               "  private ClassLoader contextClassLoader;\n\n  /** JAmiga: true while the context class loader is the system class loader */\n  private boolean contextClassLoaderIsSystem;\n")
    s = rep(s, "    contextClassLoader = current.contextClassLoader;\n",
               "    contextClassLoader = current.contextClassLoader;\n    contextClassLoaderIsSystem = current.contextClassLoaderIsSystem;\n")
    s = rep(s, "    this.contextClassLoader = ClassLoader.getSystemClassLoader();\n",
               "    this.contextClassLoaderIsSystem = true;\n")
    s = rep(s, "      sm.checkPermission(new RuntimePermission(\"getClassLoader\"));\n    return contextClassLoader;\n",
               "      sm.checkPermission(new RuntimePermission(\"getClassLoader\"));\n    if (contextClassLoaderIsSystem)\n      return ClassLoader.getSystemClassLoader();\n    return contextClassLoader;\n")
    s = rep(s, "    this.contextClassLoader = classloader;\n",
               "    this.contextClassLoader = classloader;\n    this.contextClassLoaderIsSystem = false;\n")
    return s

patch(sys.argv[1], system)
patch(sys.argv[2], encoding)
patch(sys.argv[3], classloader)
patch(sys.argv[4], thread)
PY2

# java.util.VMTimeZone: the reference version looked for /etc/timezone and
# /etc/localtime, which on AmigaOS are paths in the parent directory. Only
# TZ (ENV:TZ) and the javautil.library native are used now.
python3 - "$CP/vm/reference/java/util/VMTimeZone.java" <<'PY2'
import re, sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
new, n = re.subn(r"\n    // Try to parse /etc/timezone.\n.*?\n    // Try some system specific way\n",
                 "\n    // Try some system specific way\n", s, flags=re.S)
assert n == 1
open(p, 'w', encoding='latin-1').write(new)
PY2

# java.io.File: AmigaOS paths. "Work:dir/file" is absolute (a volume or
# assign before the colon), "/" at the start means the parent directory, so
# user.dir and names are joined without a "/" after a colon ("Ram:" + "x"
# is "Ram:x"; "Ram:/x" would be the parent of Ram:).
python3 - "$CP/java/io/File.java" "$CP/vm/reference/java/io/VMFile.java" <<'PY2'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
def rep(old, new):
    global s
    assert old in s, old
    s = s.replace(old, new, 1)
# "Work:/x" would be the parent of a volume, which AmigaOS has not: it is
# what programs get from user.dir + "/" + name, so it means "Work:x".
rep("""  private String normalizePath(String p)
  {
""", """  private String normalizePath(String p)
  {
    for (int i = p.indexOf (":/"); i >= 0; i = p.indexOf (":/"))
      p = p.substring (0, i + 1) + p.substring (i + 2);
    // The path of a URL: "file:/Work:dir/file"
    if (p.startsWith ("/") && p.indexOf (':') > 1 && p.lastIndexOf ('/', p.indexOf (':')) == 0)
      p = p.substring (1);
""")
rep("""    path = normalizePath(uri.getPath());
""", """    // "file:Work:dir/file" has no path for a URI
    String p = uri.getPath();
    path = normalizePath(p == null ? uri.getSchemeSpecificPart() : p);
""")
rep("""    if (separatorChar == '\\\\')
      abspath = separatorChar + abspath;
""", """    if (abspath.indexOf (':') >= 0)
      abspath = separatorChar + abspath;
""")
rep("""	    if (dirPath.charAt(dirPath.length() - 1) == separatorChar
		|| name.length() == 0)""", """	    if (dirPath.charAt(dirPath.length() - 1) == separatorChar
		|| dirPath.charAt(dirPath.length() - 1) == ':'
		|| name.length() == 0)""")
rep("""    else
      return System.getProperty ("user.dir") + separatorChar + path;
  }""", """    else
      {
        String dir = System.getProperty ("user.dir");
        if (dir == null || dir.length() == 0)
          return path;
        char last = dir.charAt (dir.length() - 1);
        if (last == ':' || last == separatorChar)
          return dir + path;
        return dir + separatorChar + path;
      }
  }""")
rep("""    if (separatorChar == '/' && path.charAt (0) == '/')
      {
        prefix = "/";
        nameSeqIndex = 1;
      }""", """    if (path.indexOf (':') >= 0)
      {
        // AmigaOS: "Volume:" (or "Assign:")
        nameSeqIndex = path.indexOf (':') + 1;
        prefix = path.substring (0, nameSeqIndex);
      }
    else if (path.length () == 0)
      return null;""")
rep("""    else
	return path.startsWith(separator);
  }""", """    else
	return path.indexOf(':') >= 0;
  }""")
open(p, 'w', encoding='latin-1').write(s)
p = sys.argv[2]
s = open(p, encoding='latin-1').read()
rep("""	// FIXME: this only works on UNIX
	return PlatformHelper.toCanonicalForm(path);""", """	// Without "." and "..", as src/amigapath.h does it for AmigaDOS
	if (path.indexOf ('.') < 0)
	  return path;
	int start = path.lastIndexOf (':') + 1;
	StringBuffer buf = new StringBuffer (path.substring (0, start));
	java.util.StringTokenizer st = new java.util.StringTokenizer (path.substring (start), "/");
	while (st.hasMoreTokens ())
	  {
	    String name = st.nextToken ();
	    if (name.equals ("."))
	      continue;
	    if (name.equals (".."))
	      {
	        int pos = buf.length ();
	        while (pos > start && buf.charAt (--pos) != '/')
	          ;
	        buf.setLength (pos);
	        continue;
	      }
	    if (buf.length () > start)
	      buf.append ('/');
	    buf.append (name);
	  }
	return buf.toString ();""")
rep("""	int pos = PlatformHelper.lastIndexOfSeparator(path);
	if (pos == -1)
	  return path;
	
	if (PlatformHelper.endWithSeparator(path))
	  return "";
""", """	// The name of "Work:Tools" is "Tools"; a volume itself has none
	int colon = path.indexOf (':');
	if (colon >= 0)
	  path = path.substring (colon + 1);
	int pos = PlatformHelper.lastIndexOfSeparator(path);
	if (pos == -1)
	  return path;
	
	if (PlatformHelper.endWithSeparator(path))
	  return "";
""")
# The mounted volumes, not "/"
i = s.index("  static File[] listRoots()\n")
s = s[:i] + "  static native File[] listRoots();\n" + s[s.index("  }\n", i) + 4:]
open(p, 'w', encoding='latin-1').write(s)
PY2

# java.math.BigDecimal: compareTo() compared the digits after the point
# without their place (0.05 was equal to 0.5), 0/0 was 0, and texts like ""
# and "1e" threw a StringIndexOutOfBoundsException.
python3 - "$CP/java/math/BigDecimal.java" <<'PY'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
def rep(old, new, n=1):
    global s
    assert s.count(old) == n, (s.count(old), old)
    s = s.replace(old, new)
a = s.index("    BigInteger thisParts[] = ")
b = s.index("  public int compareTo (Object val)")
s = s[:a] + """    // The one with fewer digits after the point gets zeros
    if (scale < val.scale)
      return intVal.multiply (BigInteger.valueOf (10).pow (val.scale - scale))
	.compareTo (val.intVal);
    return intVal.compareTo
      (val.intVal.multiply (BigInteger.valueOf (10).pow (scale - val.scale)));
  }

""" + s[b:]
rep("    int len = num.length();\n", """    int len = num.length();
    if (len == 0)
      throw new NumberFormatException ("no digits seen");
""")
rep("        if (num.charAt(point) == '+')\n", "        if (point < len && num.charAt(point) == '+')\n")
rep("    if (intVal.signum () == 0)	// handle", """    if (val.intVal.signum () == 0)
      throw new ArithmeticException ("division by zero");

    if (intVal.signum () == 0)	// handle""")
# Of two equal numbers max() and min() return this one
rep("      case 1:\n	return this;\n", "      case 0:\n      case 1:\n	return this;\n")
rep("      case -1:\n	return this;\n", "      case 0:\n      case -1:\n	return this;\n")
open(p, 'w', encoding='latin-1').write(s)
PY

# Swing and java.net.URI, from a later Classpath
mkdir "$WORK/swing"
tar xzf "$SWING" -C "$WORK/swing"
if [ "${WITH_AWT:-0}" = 1 ]; then
  python3 "$ROOT/ci/swing.py" "$CP" "$WORK"/swing/classpath-*
  # HTML and styled text, from the last Classpath
  mkdir "$WORK/html"
  tar xzf "$HTML" -C "$WORK/html"
  python3 "$ROOT/ci/html.py" "$CP" "$WORK"/html/classpath-*
  # Drag and drop
  python3 "$ROOT/ci/dnd.py" "$CP" "$WORK"/swing/classpath-* "$ROOT/classpath"
  # BufferStrategy and Robot
  python3 "$ROOT/ci/buffers.py" "$CP" "$ROOT/classpath"
fi

# java.net on top of java-net/ (javanet.library)
python3 "$ROOT/ci/net.py" "$CP" "$WORK"/swing/classpath-*
# java.security, for javax.crypto (extra.zip)
python3 "$ROOT/ci/security.py" "$CP"

# Corrections that programs in need of extra.zip showed.
# java.util.logging: there is no logging.properties, and looking for it ended
# in an endless loop of the file: handler, which turned a URL with a host into
# an ftp: one that it got back. Without a file of the program's own, messages
# from INFO on go to the console, as with the JDK. The handlers are in extra.zip.
python3 - "$CP" "$WORK"/swing/classpath-* <<'PY'
import sys
def patch(name, old, new):
    p = sys.argv[1] + '/' + name
    s = open(p, encoding='latin-1').read()
    assert s.count(old) == 1, old
    open(p, 'w', encoding='latin-1').write(s.replace(old, new))
patch('java/util/logging/LogManager.java', '''      String url = (System.getProperty("gnu.classpath.home.url")
		    + "/logging.properties");
      inputStream = new URL(url).openStream();
''', '''      inputStream = new java.io.StringBufferInputStream(
        "handlers=java.util.logging.ConsoleHandler\\n.level=INFO\\n");
''')
# Serialization: 0.12 skipped the constructor of an abstract class that is not
# Serializable, and searched the methods and fields of the class again for
# every single object (17 seconds for a file of 3 KB on a 14 MHz 68020)
for name in ('ObjectInputStream', 'ObjectOutputStream', 'ObjectStreamClass', 'ObjectStreamField'):
    s = open(sys.argv[2] + '/java/io/' + name + '.java', encoding='utf-8').read()
    open(sys.argv[1] + '/java/io/' + name + '.java', 'w', encoding='latin-1').write(s)
# without the enums of Java 5
p = sys.argv[1] + '/java/io/ObjectInputStream.java'
s = open(p, encoding='latin-1').read()
i = s.index('       case TC_ENUM:')
s = s[:i] + s[s.index('       default:', i):]
s = s.replace('new IllegalArgumentException(e)', 'new IllegalArgumentException(e.toString())')
open(p, 'w', encoding='latin-1').write(s)
# As in the JDK, only primitive types must be the same: the class of the other
# fields can be unknown to the loader, or loaded by another one
patch('java/io/ObjectInputStream.java', '''		if (stream_field.getType() != real_field.getType())
''', '''		if ((stream_field.isPrimitive() || real_field.isPrimitive())
		    && stream_field.getTypeCode() != real_field.getTypeCode())
''')
# A byte[] was read byte by byte: 1.2 seconds for 20000 of them (14 MHz 68020)
patch('java/io/ObjectInputStream.java', '''	    byte[] cast_array = (byte[])array;
	    for (int i=0; i < cast_array.length; i++)
	      cast_array[i] = this.realInputStream.readByte();
''', '''	    this.realInputStream.readFully((byte[])array);
''')
p = sys.argv[1] + '/java/io/ObjectOutputStream.java'
s = open(p, encoding='latin-1').read()
i = s.index('	    if (osc.isEnum())')
s = s[:i] + s[s.index('	    if ((replacementEnabled', i):]
open(p, 'w', encoding='latin-1').write(s)
patch('java/io/ObjectOutputStream.java', '''(clazz.getName()
					       + " in "
					       + obj.getClass());''', '(clazz.getName());')
patch('java/io/ObjectOutputStream.java', '''	if (osc.isEnum())
	  realOutput.writeLong(0L);
	else
''', '')
patch('java/io/ObjectStreamClass.java', '''    if (cl.isEnum() || cl == Enum.class)
      flags |= ObjectStreamConstants.SC_ENUM;
''', '')
patch('java/io/ObjectStreamClass.java', ' || isEnum())', ')')
patch('java/io/ObjectStreamClass.java', '''  boolean isEnum()
  {
    return (flags & ObjectStreamConstants.SC_ENUM) != 0;
  }
''', '')
s = open(sys.argv[2] + '/vm/reference/java/io/VMObjectStreamClass.java', encoding='utf-8').read()
s = s.replace('import gnu.classpath.Configuration;\n', '').replace('if (Configuration.INIT_LOAD_LIBRARY)', '')
open(sys.argv[1] + '/vm/reference/java/io/VMObjectStreamClass.java', 'w', encoding='latin-1').write(s)
# Locale wrote its fields in another order than it said, and read nothing that
# the JDK wrote. Now with the fields of the JDK; what has no hashcode is an old
# file, with language and country the wrong way round.
p = sys.argv[1] + '/java/util/Locale.java'
s = open(p, encoding='latin-1').read()
a = s.index('    s.writeObject(language);')
b = s.index('  }', a)
s = s[:a] + """    ObjectOutputStream.PutField f = s.putFields();
    f.put("hashcode", -1);
    f.put("country", country);
    f.put("language", language);
    f.put("variant", variant);
    s.writeFields();
""" + s[b:]
a = s.index('    language = ((String) s.readObject()).intern();')
b = s.index('    // Recompute hashcode.', a)
s = s[:a] + """    ObjectInputStream.GetField f = s.readFields();
    boolean old = f.defaulted("hashcode");
    language = ((String) f.get(old ? "country" : "language", "")).intern();
    country = ((String) f.get(old ? "language" : "country", "")).intern();
    variant = ((String) f.get("variant", "")).intern();
""" + s[b:]
s = s.replace('import java.io.ObjectOutputStream;\n', 'import java.io.ObjectOutputStream;\nimport java.io.ObjectStreamField;\n', 1)
s = s.replace('serialVersionUID = 9149081749638150636L;\n', """serialVersionUID = 9149081749638150636L;

  private static final ObjectStreamField[] serialPersistentFields =
    {
      new ObjectStreamField("hashcode", int.class),
      new ObjectStreamField("country", String.class),
      new ObjectStreamField("language", String.class),
      new ObjectStreamField("variant", String.class)
    };
""", 1)
open(p, 'w', encoding='latin-1').write(s)
# Every stream computed the serialVersionUID of its classes again. The one of an
# array says nothing (and is another one with the JDK).
patch('java/io/ObjectStreamClass.java', '''    cacheMethods();

    long class_uid = getClassUID(cl);
''', '''    ObjectStreamClass local = lookupForClassObject(cl);
    readObjectMethod = local.readObjectMethod;
    readResolveMethod = local.readResolveMethod;
    writeReplaceMethod = local.writeReplaceMethod;
    writeObjectMethod = local.writeObjectMethod;

    long class_uid = local.uid;
''')
# To compute it, the provider loaded 25 classes, and SHA got every byte alone
patch('java/io/ObjectStreamClass.java', '''	MessageDigest md;
	try 
	  {
	    md = MessageDigest.getInstance("SHA");
	  }
	catch (NoSuchAlgorithmException e)
	  {
	    // If a provider already provides SHA, use it; otherwise, use this.
	    Gnu gnuProvider = new Gnu();
	    Security.addProvider(gnuProvider);
	    md = MessageDigest.getInstance("SHA");
	  }

	DigestOutputStream digest_out =
	  new DigestOutputStream(nullOutputStream, md);
''', '''	ByteArrayOutputStream digest_out = new ByteArrayOutputStream(1000);
''')
patch('java/io/ObjectStreamClass.java', 'md.digest()', 'new gnu.java.security.provider.SHA().digest(digest_out.toByteArray())')
patch('java/io/ObjectStreamClass.java', '''    catch (NoSuchAlgorithmException e)
      {
	throw new RuntimeException
	  ("The SHA algorithm was not found to use in computing the Serial Version UID for class "
	   + cl.getName(), e);
      }
''', '')
patch('java/io/ObjectStreamClass.java', '  private static final NullOutputStream nullOutputStream = new NullOutputStream();\n', '')
# The natives that set the fields of an object that is read never found the
# field if it was an object, so all of these stayed null. Field can set them.
p = sys.argv[1] + '/vm/reference/java/io/VMObjectStreamClass.java'
s = open(p, encoding='latin-1').read()
import re
s, n = re.subn(r'static native void set(\w+)Native\((Field field, Object obj, \w+ val)\)\s*(?:throws \w+)?;',
               lambda m: """static void set%sNative(%s)
  {
    try
      {
        field.set%s(obj, val);
      }
    catch (IllegalAccessException e)
      {
        throw (InternalError) new InternalError(field.toString()).initCause(e);
      }
  }""" % (m.group(1), m.group(2), m.group(1).replace('Object', '')), s)
assert n == 9, n
open(p, 'w', encoding='latin-1').write(s)
# The JDK leaves ABSTRACT out for an interface without methods. Older versions of
# JAmiga did not, so the number of an interface is not compared, either.
patch('java/io/ObjectStreamClass.java', '''	data_out.writeInt(modifiers);

	// Pretend''', '''	if (cl.isInterface() && cl.getDeclaredMethods().length == 0)
	  modifiers &= ~Modifier.ABSTRACT;
	data_out.writeInt(modifiers);

	// Pretend''')
patch('java/io/ObjectStreamClass.java', '	if (uid != class_uid)', '	if (uid != class_uid && !cl.isArray() && !cl.isInterface())')
# There are no security files either: the first use of java.security (writing
# an object is enough) printed a warning about them. The provider is the one
# that classpath.security names.
patch('java/security/Security.java', '''      GetPropertyAction getProp = new GetPropertyAction("gnu.classpath.home.url");
      String base = (String) AccessController.doPrivileged(getProp);
      getProp = new GetPropertyAction("gnu.classpath.vm.shortname");
      String vendor = (String) AccessController.doPrivileged(getProp);

      // Try VM specific security file
      boolean loaded = loadProviders (base, vendor);
    
      // Append classpath standard provider if possible
      if (!loadProviders (base, "classpath")
	  && !loaded
	  && providers.size() == 0)
        {
	  // No providers found and both security files failed to load properly.
	  System.err.println
	    ("WARNING: could not properly read security provider files:");
	  System.err.println
	    ("         " + base + "/security/" + vendor + ".security");
	  System.err.println
	    ("         " + base + "/security/" + "classpath" + ".security");
	  System.err.println
	    ("         Falling back to standard GNU security provider");
	  providers.addElement (new gnu.java.security.provider.Gnu());
        }
''', '''      secprops.put("security.provider.1", "gnu.java.security.provider.Gnu");
      secprops.put("keystore.type", "jks");
      providers.addElement (new gnu.java.security.provider.Gnu());
''')
p = sys.argv[1] + '/java/security/Security.java'
s = open(p, encoding='latin-1').read()
i = s.index('  /**\n   * Tries to load the vender specific')
j = s.index('  /**\n   * Gets a specified property for an algorithm.', i)
open(p, 'w', encoding='latin-1').write(s[:i] + s[j:])
patch('gnu/java/net/protocol/file/Handler.java', '''	setURL (url, "ftp", url.getHost(), url.getPort(), url.getFile(),
	        url.getRef());
	return url.openConnection();
''', '''	throw new IOException("ftp is not supported: " + url);
''')
# The calendar of 0.12 got the month wrong after set(), mixed up 0 and 12 and
# ignored set() after setTimeInMillis(): the one of 0.92 is right more often
for name in ('Calendar', 'GregorianCalendar'):
    s = open(sys.argv[2] + '/java/util/' + name + '.java', encoding='utf-8').read()
    open(sys.argv[1] + '/java/util/' + name + '.java', 'w', encoding='latin-1').write(s)
patch('java/util/Calendar.java', '"gnu.java.locale.LocaleInformation"', '"gnu.java.locale.Calendar"')
p = sys.argv[1] + '/java/util/Calendar.java'
s = open(p, encoding='latin-1').read()
i = s.index('    String[] days = { "", "sun"')
j = s.index('    clear();', i)
s = s[:i] + '''    ResourceBundle rb = getBundle(locale);
    firstDayOfWeek = ((Integer) rb.getObject("firstDayOfWeek")).intValue();
    minimalDaysInFirstWeek = ((Integer) rb.getObject("minimalDaysInFirstWeek")).intValue();
''' + s[j:]
open(p, 'w', encoding='latin-1').write(s)
# set(DAY_OF_MONTH, 35), then get(): the fields as they were set
patch('java/util/Calendar.java', '''    if (! isTimeSet)
      computeTime();
    if (! areFieldsSet)
      computeFields();
''', '''    if (! isTimeSet)
      {
        computeTime();
        areFieldsSet = false;
      }
    if (! areFieldsSet)
      computeFields();
    cleared = false;
''')
# set(WEEK_OF_YEAR) keeps the day of the week, except after clear()
p = sys.argv[1] + '/java/util/Calendar.java'
s = open(p, encoding='latin-1').read()
assert s.count('if (! isSet[DAY_OF_WEEK])') == 3
s = s.replace('if (! isSet[DAY_OF_WEEK])', 'if (! isSet[DAY_OF_WEEK] && cleared)')
open(p, 'w', encoding='latin-1').write(s)
patch('java/util/Calendar.java', '  private static final String calendarClassName', '''  /** The fields come from clear() */
  private transient boolean cleared;

  private static final String calendarClassName''')
patch('java/util/Calendar.java', '''    fields = tempFields;
''', '''    fields = tempFields;
    cleared = true;
''')
patch('java/util/Calendar.java', '''    isTimeSet = true;
    computeFields();
''', '''    isTimeSet = true;
    computeFields();
    cleared = false;
''')
G = 'java/util/GregorianCalendar.java'
# Without anything else it is the day of the month that counts
patch(G, 'if (! isSet[MONTH] && (! isSet[DAY_OF_WEEK] || isSet[WEEK_OF_YEAR]))', 'if (! isSet[MONTH] && (isSet[DAY_OF_YEAR] || isSet[WEEK_OF_YEAR]))')
patch(G, '    if (isSet[HOUR])\n', '    if (isSet[HOUR] && ! isSet[HOUR_OF_DAY])\n')
patch(G, '''	fields[YEAR] += amount;
	isTimeSet = false;
	break;
''', '''	fields[YEAR] += amount;
	int lastDay = getActualMaximum(DAY_OF_MONTH);
	if (fields[DAY_OF_MONTH] > lastDay)
	  fields[DAY_OF_MONTH] = lastDay;
	set(YEAR, fields[YEAR]);
	set(MONTH, fields[MONTH]);
	break;
''')
# The same time of day after a change to summer time
p = sys.argv[1] + '/' + G
s = open(p, encoding='latin-1').read()
for days in ('', '7 * '):
    old = '''	if (! isTimeSet)
	  computeTime();
	time += amount * (%s24 * 60 * 60 * 1000L);
	areFieldsSet = false;
''' % days
    assert s.count(old) == 1, old
    s = s.replace(old, '''	addDays(%samount);
''' % days)
j = s.rindex('}')
s = s[:j] + '''
  private void addDays(int days)
  {
    complete();
    int offset = fields[ZONE_OFFSET] + fields[DST_OFFSET];
    time += days * (24 * 60 * 60 * 1000L);
    computeFields();
    offset -= fields[ZONE_OFFSET] + fields[DST_OFFSET];
    if (offset != 0)
      {
	time += offset;
	computeFields();
      }
  }
''' + s[j:]
open(p, 'w', encoding='latin-1').write(s)
# Weeks at the turn of the year, and with minimalDaysInFirstWeek
p = sys.argv[1] + '/' + G
s = open(p, encoding='latin-1').read()
i = s.index('    fields[WEEK_OF_MONTH] = (fields[DAY_OF_MONTH] - relativeWeekday')
j = s.index('    int hourOfDay = millisInDay', i)
s = s[:i] + '''    int minDays = getMinimalDaysInFirstWeek();
    fields[WEEK_OF_MONTH] = week(fields[DAY_OF_MONTH], relativeWeekday, minDays);

    int dayOfYear = fields[DAY_OF_YEAR];
    int weekOfYear = week(dayOfYear, relativeWeekday, minDays);
    if (weekOfYear == 0)
      // The last week of the year before
      weekOfYear = week(dayOfYear + (isLeapYear(fields[YEAR] - 1) ? 366 : 365), relativeWeekday, minDays);
    else if (dayOfYear - relativeWeekday + 6 - (isLeapYear(fields[YEAR]) ? 366 : 365) >= minDays)
      weekOfYear = 1;
    fields[WEEK_OF_YEAR] = weekOfYear;

''' + s[j:]
j = s.rindex('}')
s = s[:j] + '''
  /**
   * The week of a day (from 1) of the month or year
   * @param weekday from 0, the first day of the week
   */
  private static int week(int day, int weekday, int minDays)
  {
    int first = ((weekday - day + 1) % 7 + 7) % 7;
    return (day - 1 + first) / 7 + (7 - first >= minDays ? 1 : 0);
  }
''' + s[j:]
open(p, 'w', encoding='latin-1').write(s)
# File.toURL() leaves a space as it is, File.toURI() and links make it %20
patch('gnu/java/net/protocol/file/Connection.java', '    file = new File (getURL().getFile());\n', '    file = file(getURL());\n')
patch('gnu/java/net/protocol/file/Connection.java', '''  /**
   * "Connects" to the file by opening it.
''', '''  /** The file that a URL means */
  public static File file(URL url)
  {
    String path = url.getFile();
    File file = new File(path);
    if (path.indexOf('%') < 0 || file.exists())
      return file;
    try
      {
        return new File(java.net.URLDecoder.decode(path.replaceAll("[+]", "%2B"), "UTF-8"));
      }
    catch (Exception e)
      {
        return file;
      }
  }

  /**
   * "Connects" to the file by opening it.
''')
# ... and the same for "jar:file:RAM%20Disk:x.jar!/" (Tomcat, which gets it from Xerces)
patch('gnu/java/net/protocol/jar/Connection.java', '              File f = new File (url.getFile());\n', '              File f = gnu.java.net.protocol.file.Connection.file (url);\n')
# The file system of the Amiga allows names of 30 letters, so a temporary file gets a shorter prefix.
# File.canWrite() of a directory makes one with 31 letters, so no directory was writable on a disk
patch('java/io/File.java', '            String filename = prefix + System.currentTimeMillis() + suffix;\n', '''            String time = String.valueOf(System.currentTimeMillis());
            int room = Math.max(3, 30 - time.length() - suffix.length());
            String filename = (prefix.length() > room ? prefix.substring(0, room) : prefix) + time + suffix;
''')
# Applet.newAudioClip(): the sounds are in extra.zip (classpath/de/jamiga/sound)
patch('java/applet/Applet.java', '''    // This requires an implementation of AudioClip in gnu.java.applet.
    throw new Error("Not implemented");
''', '''    if (url == null)
      throw new NullPointerException();
    try
      {
	return (AudioClip) Class.forName("de.jamiga.sound.AppletClip")
	  .getConstructor(new Class[] { URL.class }).newInstance(new Object[] { url });
      }
    catch (Exception e)
      {
	throw new Error(e.toString());
      }
''')
PY

# Languages and countries
python3 "$ROOT/ci/i18n.py" "$CP"
python3 "$ROOT/ci/timezones.py" "$CP"

# java.nio
python3 "$ROOT/ci/nio.py" "$CP" "$WORK/swing/classpath-0.92"

# Encodings of our own for String and java.io (those that need a character set
# of java.nio.charset are in extra.zip)
cp "$ROOT"/classpath/gnu/java/io/encode/EncoderUTF8.java "$ROOT"/classpath/gnu/java/io/encode/EncoderASCII.java "$CP/gnu/java/io/encode/"
cp "$ROOT"/classpath/gnu/java/io/decode/DecoderUTF8.java "$ROOT"/classpath/gnu/java/io/decode/DecoderASCII.java "$CP/gnu/java/io/decode/"

# InputStreamReader and OutputStreamWriter with a Charset, CharsetDecoder or
# CharsetEncoder
python3 - "$CP/java/io" <<'PY2'
import sys
def patch(name, reps):
    p = sys.argv[1] + '/' + name
    s = open(p, encoding='latin-1').read()
    for old, new in reps:
        assert s.count(old) == 1, (name, old)
        s = s.replace(old, new)
    open(p, 'w', encoding='latin-1').write(s)
patch('InputStreamReader.java', [
    ('  private Decoder in;\n', """  private Reader in;

  static String oldName(String name)
  {
    return name.startsWith("8859_") ? "ISO" + name : name;
  }

  public InputStreamReader(InputStream in, java.nio.charset.Charset charset)
  {
    this(in, charset.newDecoder()
             .onMalformedInput(java.nio.charset.CodingErrorAction.REPLACE)
             .onUnmappableCharacter(java.nio.charset.CodingErrorAction.REPLACE));
  }

  public InputStreamReader(InputStream in, java.nio.charset.CharsetDecoder decoder)
  {
    this.in = gnu.java.nio.ChannelReader.forStream(in, decoder);
  }
"""),
    ('    return in != null ? in.getSchemeName() : null;\n', """    if (in instanceof Decoder)
      return oldName(((Decoder) in).getSchemeName());
    return in == null ? null : ((gnu.java.nio.ChannelReader) in).getEncoding();
"""),
])
patch('OutputStreamWriter.java', [
    ('  private Encoder out;\n', """  private Writer out;

  public OutputStreamWriter(OutputStream out, java.nio.charset.Charset charset)
  {
    this(out, charset.newEncoder()
              .onMalformedInput(java.nio.charset.CodingErrorAction.REPLACE)
              .onUnmappableCharacter(java.nio.charset.CodingErrorAction.REPLACE));
  }

  public OutputStreamWriter(OutputStream out, java.nio.charset.CharsetEncoder encoder)
  {
    this.out = new gnu.java.nio.ChannelWriter(out, encoder, -1);
  }
"""),
    ('    return out != null ? out.getSchemeName () : null;\n', """    if (out instanceof Encoder)
      return InputStreamReader.oldName(((Encoder) out).getSchemeName());
    return out == null ? null : ((gnu.java.nio.ChannelWriter) out).getEncoding();
"""),
])
s = open(sys.argv[1] + '/OutputStreamWriter.java', encoding='latin-1').read()
assert s.count("this.out.setBadCharValue('?');") == 2
s = s.replace("this.out.setBadCharValue('?');", "((Encoder) this.out).setBadCharValue('?');")
open(sys.argv[1] + '/OutputStreamWriter.java', 'w', encoding='latin-1').write(s)
PY2

# NetBeans looks for the private field "context" of AccessControlContext.
python3 - "$CP" <<'PY2'
import sys
p = sys.argv[1] + '/java/security/AccessControlContext.java'
s = open(p, encoding='latin-1').read()
assert s.count("protectionDomains") > 5
open(p, 'w', encoding='latin-1').write(s.replace("    protectionDomains = ", "    this.context = ").replace("protectionDomains", "context"))
PY2

# new URL(jarUrl, "../dir/file"): the ".." stayed in the name of the entry
python3 - "$CP/gnu/java/net/protocol/jar/Handler.java" <<'PY2'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
old = """        setURL (url, "jar", url.getHost(), url.getPort(), file, null);
        return;
"""
assert s.count(old) == 1
s = s.replace(old, """        int top = file.lastIndexOf ("!/") + 1;
        for (int i = file.indexOf ("/./", top); i >= 0; i = file.indexOf ("/./", top))
          file = file.substring (0, i) + file.substring (i + 2);
        for (int i = file.indexOf ("/../", top + 1); i >= 0; i = file.indexOf ("/../", top + 1))
          file = file.substring (0, Math.max (top, file.lastIndexOf ('/', i - 1))) + file.substring (i + 3);
""" + old)
open(p, 'w', encoding='latin-1').write(s)
PY2

# AccessController.checkPermission() refused everything: the VM does not say
# which classes are on the stack, and no protection domain was no permission
python3 - "$CP/vm/reference/java/security/VMAccessController.java" <<'PY2'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
old = "    inGetContext.set(Boolean.TRUE);\n\n    Object[][] stack = getStack();\n"
assert s.count(old) == 1
s = s.replace(old, """    Object[][] stack = getStack();
    if (stack[0].length == 0)
      {
        LinkedList given = (LinkedList) contexts.get();
        AccessControlContext acc = given == null ? null : (AccessControlContext) given.getFirst();
        return acc == null ? DEFAULT_CONTEXT : acc;
      }
    inGetContext.set(Boolean.TRUE);
""")
open(p, 'w', encoding='latin-1').write(s)
PY2

# Class.getProtectionDomain() knew nothing about classes from the class path,
# and getResource("") did not give the drawer of the package
python3 - "$CP/java/lang/Class.java" <<'PY2'
import sys
p = sys.argv[1]
s = open(p, encoding='latin-1').read()
old = "    return pd == null ? StaticData.unknownProtectionDomain : pd;\n"
assert s.count(old) == 1
s = s.replace(old, "    if (pd != null)\n      return pd;\n    ProtectionDomain found = de.jamiga.io.CodeLocation.find(this);\n    return found == null ? StaticData.unknownProtectionDomain : found;\n")
a = s.index("  private String resourcePath(String resourceName)")
b = s.index("    return resourceName;", a)
s = s[:a] + '''  private String resourcePath(String resourceName)
  {
    if (resourceName.startsWith("/"))
      return resourceName.substring(1);
    String pkg = getPackagePortion(getName());
    if (pkg.length() > 0)
      resourceName = pkg.replace('.', '/') + '/' + resourceName;
''' + s[b:]
open(p, 'w', encoding='latin-1').write(s)
PY2

# Runtime.exec(): our own class
rm "$CP/vm/reference/java/lang/VMProcess.java"

# Source roots: Classpath library, reference VM classes, JAmiga classes.
SP="$CP:$CP/vm/reference:$CP/external/sax:$CP/external/w3c_dom:$ROOT/classpath"
OUT=$ROOT/classpath-build
rm -rf "$OUT"; mkdir -p "$OUT"
# Start from the core packages; javac pulls in whatever they reference.
ROOTS=$(cd "$CP" && ls java/lang/*.java java/io/*.java java/util/*.java gnu/classpath/*.java gnu/java/io/encode/*.java gnu/java/io/decode/*.java gnu/java/security/provider/*.java 2>/dev/null | sed "s|^|$CP/|")
ROOTS="$ROOTS $ROOT/classpath/java/lang/VMProcess.java"
ROOTS="$ROOTS $(ls "$CP"/vm/reference/java/lang/*.java "$CP"/vm/reference/java/io/*.java 2>/dev/null || true)"
if [ "${WITH_AWT:-0}" = 1 ]; then
  # Texts in several lines: Classpath only has the names of the methods
  for f in LineBreakMeasurer TextMeasurer; do
    rm "$CP/java/awt/font/$f.java"
    ROOTS="$ROOTS $ROOT/classpath/java/awt/font/$f.java"
  done
  python3 - "$CP/java/awt/font" <<'PY2'
import sys
def patch(name, reps):
    p = sys.argv[1] + '/' + name
    s = open(p, encoding='latin-1').read()
    for old, new in reps:
        assert s.count(old) == 1, (name, old)
        s = s.replace(old, new)
    open(p, 'w', encoding='latin-1').write(s)
# (one character too far to the right)
patch('TextHitInfo.java', [('return new TextHitInfo (offset, false);', 'return new TextHitInfo (offset - 1, false);')])
patch('TextLayout.java', [('getNextLeftHit(hit.getCharIndex())', 'getNextLeftHit(hit.getInsertionIndex())'),
                          ('getNextRightHit(hit.getCharIndex())', 'getNextRightHit(hit.getInsertionIndex())')])
PY2
  # AWT with the Intuition peers and the AWT test programs
  ROOTS="$ROOTS $(cd "$CP" && ls java/awt/*.java java/awt/event/*.java java/awt/datatransfer/*.java \
    java/awt/image/*Filter.java java/awt/image/*ImageSource.java java/awt/image/PixelGrabber.java \
    java/awt/image/*Op.java java/awt/image/*Table.java java/awt/geom/*.java java/awt/font/*.java \
    java/awt/dnd/*.java | sed "s|^|$CP/|")"
  ROOTS="$ROOTS $(find "$ROOT/classpath/de/jamiga/intuition" -name "*.java") $(ls "$ROOT"/classpath/Test*.java)"
  # URL.getContent() of pictures, by name
  ROOTS="$ROOTS $(ls "$ROOT"/classpath/gnu/java/net/content/image/*.java)"
  # In extra.zip
  rm "$CP/javax/imageio/ImageIO.java"
  # The own one
  rm "$CP/java/awt/image/MultiPixelPackedSampleModel.java"
  ROOTS="$ROOTS $ROOT/classpath/java/awt/image/MultiPixelPackedSampleModel.java"
  # Swing, with what is loaded by name
  ROOTS="$ROOTS $(find "$CP/javax/swing" "$CP/javax/accessibility" "$CP/gnu/javax/swing" "$ROOT/classpath/de/jamiga/swing" -name "*.java")"
fi
ROOTS="$ROOTS $(find "$ROOT/classpath/de/jamiga/io" "$ROOT/classpath/de/jamiga/msg" -name "*.java") $ROOT/classpath/HelloWorld.java $ROOT/classpath/Bench.java"
# Loaded by name: resource URLs
ROOTS="$ROOTS $ROOT/classpath/gnu/java/net/protocol/jres/Handler.java"
# Languages (ci/i18n.py)
ROOTS="$ROOTS $(ls "$ROOT"/classpath/gnu/java/locale/*.java "$ROOT"/classpath/java/text/D[ae]*.java "$ROOT"/classpath/java/text/SimpleDateFormat.java "$ROOT"/classpath/java/util/Currency.java)"
# Regular expressions: the own ones, those of 0.12 (gnu.regexp) know only a part
rm "$CP/java/util/regex/Pattern.java" "$CP/java/util/regex/Matcher.java"
ROOTS="$ROOTS $CP/java/util/regex/PatternSyntaxException.java $(ls "$ROOT"/classpath/java/util/regex/*.java)"
# References that the garbage collector knows (src/gc.c)
rm "$CP"/java/lang/ref/*.java
ROOTS="$ROOTS $(ls "$ROOT"/classpath/java/lang/ref/*.java)"
# Not used by the library itself, but by programs
ROOTS="$ROOTS $CP/java/math/BigDecimal.java $CP/java/lang/reflect/UndeclaredThrowableException.java"
# ZIP, GZIP and JAR streams, and the URLs for URLClassLoader (by name, too)
ROOTS="$ROOTS $(ls "$CP"/java/util/zip/*.java "$CP"/java/util/jar/*.java "$CP"/gnu/java/net/protocol/file/*.java "$CP"/gnu/java/net/protocol/jar/*.java)"
# The provider, which only has names of classes
ROOTS="$ROOTS $ROOT/classpath/gnu/java/security/provider/Gnu.java"
# Keys and certificates, for programs with https (extra.zip)
ROOTS="$ROOTS $(ls "$CP"/java/security/*.java "$CP"/java/security/cert/*.java "$CP"/java/security/interfaces/*.java "$CP"/java/security/spec/*.java)"
# Channels (by name, too)
ROOTS="$ROOTS $(ls "$CP"/java/nio/*.java "$CP"/java/nio/channels/*.java "$CP"/java/nio/channels/spi/*.java "$ROOT"/classpath/java/nio/*.java "$ROOT"/classpath/java/nio/channels/spi/*.java "$ROOT"/classpath/gnu/java/nio/*.java "$ROOT"/classpath/gnu/java/nio/channels/*.java "$ROOT"/classpath/java/nio/channels/*.java)"
# Sockets, and http: URLs (by name, too)
ROOTS="$ROOTS $(ls "$CP"/java/net/*.java "$CP"/gnu/java/net/protocol/http/*.java "$ROOT"/classpath/gnu/java/net/protocol/http/*.java)"
# Twice: a second time with line numbers, which go to lines.dat (ci/lines.py)
LINES=$WORK/lines
mkdir -p "$LINES"
javac -nowarn -g:source,lines -source 1.4 -target 1.4 -encoding ISO-8859-1 \
  -bootclasspath "$LINES" -sourcepath "$SP" -d "$LINES" $ROOTS >"$WORK/lines.log" 2>&1 &
LINES_PID=$!
javac -nowarn -g:none -source 1.4 -target 1.4 -encoding ISO-8859-1 \
  -bootclasspath "$OUT" -sourcepath "$SP" -d "$OUT" $ROOTS >"$WORK/javac.log" 2>&1 || { grep -v '^Note:' "$WORK/javac.log" | tail -${ERRS:-40}; exit 1; }
wait $LINES_PID || { grep -v '^Note:' "$WORK/lines.log" | tail -40; exit 1; }
# What needs character sets goes to extra.zip, with those of 0.92 (ci/extra.py)
rm -rf "$OUT/java/nio/charset" "$OUT/gnu/java/nio/charset" "$OUT/java/nio/channels/Channels.class" \
  "$OUT"/gnu/java/nio/Channel*.class "$OUT"/gnu/java/nio/InputStreamChannel.class "$OUT"/gnu/java/nio/OutputStreamChannel.class
# Data of the languages (ci/locales.py); the names of languages and countries
# are in extra.zip
mkdir -p "$OUT/gnu/java/locale/data"
cp "$ROOT"/classpath/gnu/java/locale/data/[a-z][a-z] "$OUT/gnu/java/locale/data/"
mkdir -p "$OUT/gnu/java/util"
cp -r "$ROOT/classpath/gnu/java/util/zones" "$OUT/gnu/java/util/"
if [ "${WITH_AWT:-0}" = 1 ]; then
  cp "$CP/resource/javax/swing/text/html/default.css" "$OUT/javax/swing/text/html/"
fi
# The packages for extra.zip (ci/extra.py), compiled on their own: so nothing
# in classes.zip depends on them
OUT2=$WORK/extra-classes
mkdir -p "$OUT2" "$WORK/extra-src"
python3 "$ROOT/ci/extra.py" "$CP" "$WORK/swing/classpath-0.92" "$OUT" "$WORK/extra-src" > "$WORK/extra-roots"
javac -nowarn -g:none -source 1.4 -target 1.4 -encoding ISO-8859-1 \
  -bootclasspath "$OUT" -sourcepath "$WORK/extra-src:$ROOT/classpath" -d "$OUT2" @"$WORK/extra-roots" >"$WORK/javac.log" 2>&1 || { grep -v '^Note:' "$WORK/javac.log" | tail -40; exit 1; }
mkdir -p "$WORK/extra-lines"
javac -nowarn -g:source,lines -source 1.4 -target 1.4 -encoding ISO-8859-1 \
  -bootclasspath "$OUT" -sourcepath "$WORK/extra-src:$ROOT/classpath" -d "$WORK/extra-lines" @"$WORK/extra-roots" >"$WORK/lines.log" 2>&1 || { grep -v '^Note:' "$WORK/lines.log" | tail -40; exit 1; }
# The root certificates for https (de.jamiga.ssl.Roots)
python3 "$ROOT/ci/cacerts.py" "$CERTS" "$OUT2/de/jamiga/ssl"
# Names of languages and countries (ci/locales.py)
mkdir -p "$OUT2/gnu/java/locale/data"
cp -r "$ROOT/classpath/gnu/java/locale/data/names" "$OUT2/gnu/java/locale/data/"
# The words of the library itself (de.jamiga.io.Words)
mkdir -p "$OUT2/de/jamiga/io"
cp -r "$ROOT/classpath/de/jamiga/io/words" "$OUT2/de/jamiga/io/"
# The fonts for printing (ci/printfonts.py)
cp -r "$ROOT/classpath/de/jamiga/print/fonts" "$OUT2/de/jamiga/print/"
echo "classes: $(find "$OUT" -name '*.class' | wc -l), size: $(du -sh "$OUT" | cut -f1)"
# The same classes in one uncompressed ZIP for the VM's default classpath
# (classes.zip): needs no inflater, and the classic FFS allows only 30
# characters per file name, which many class files exceed.
# JAMIGA.PKG: the packages in all files, for javac (tools/ecj)
({ cd "$OUT" && find . -name '*.class'; cd "$OUT2" && find . -name '*.class'; } | sed -n 's|^\./\(.*\)/[^/]*$|\1|p' |
  awk -F/ '{ p = ""; for (i = 1; i <= NF; i++) { p = p (i > 1 ? "/" : "") $i; if (!(p in seen)) { seen[p] = 1; print p } } }' |
  LC_ALL=C sort > "$OUT/JAMIGA.PKG")
rm -f "$ROOT/classes.zip" "$ROOT/swing.zip" "$ROOT/extra.zip"
# Data in start-up load order (ci/class-order.txt) so the VM reads the ZIP
# front to back; central directory sorted by name (byte order). The first
# entry, JAMIGA.IDX, lists where they are for the VM.
# Swing goes to swing.zip, so that programs without it need not read and
# keep the names of its classes. The VM opens swing.zip and extra.zip only for
# names that begin as listed in src/jnienv.c.
cat > "$WORK/mkzip.py" <<'PY'
import os, re, struct, sys, zipfile
root, dest, order_file, vm = sys.argv[1:5]
starts = {n: tuple(re.findall('"([^"]*)"', re.search(n + r"Names\[\] = \{(.*?)\};", open(vm).read(), re.S).group(1)))
          for n in ("swing", "extra")}
kind = os.path.basename(dest)[:-4]
names = []
for d, _, files in os.walk(root):
    for f in files:
        n = os.path.relpath(os.path.join(d, f), root).replace(os.sep, "/")
        if kind == "extra":
            assert n.startswith(starts["extra"]), "not in extraNames of src/jnienv.c: " + n
        elif n.startswith(starts["swing"]) != (kind == "swing"):
            continue
        names.append(n)
names.sort(key=lambda s: s.encode())
first = []
if os.path.exists(order_file):
    have = set(names)
    for line in open(order_file):
        n = line.strip()
        if n and not n.startswith("#") and n in have and n not in first:
            first.append(n)
rest = [n for n in names if n not in set(first)]
order = first + rest

# JAMIGA.IDX, the first entry: where the VM finds each entry, so it need
# not seek to the central directory at the end (see src/zipfile.c), and where
# the part in the order of loading ends.
def make_index(offsets, zip_size):
    entries = []
    for n in names:
        h = 0   # nameHash() in src/zipfile.c
        for c in n.encode():
            h = (h * 31 + c) & 0xffffffff
        entries.append((h, offsets.get(n, 0), os.path.getsize(os.path.join(root, n))))
    entries.sort()
    return b"JIDX" + struct.pack(">4I", 4, zip_size, len(names), offsets.get(rest[0], zip_size) if rest else zip_size) + b"".join(struct.pack(">3I", *e) for e in entries)

def write(index):
    with zipfile.ZipFile(dest, "w", zipfile.ZIP_STORED) as z:
        z.writestr(zipfile.ZipInfo("JAMIGA.IDX", (2026, 1, 1, 0, 0, 0)), index)
        for n in order:
            i = zipfile.ZipInfo(n, (2026, 1, 1, 0, 0, 0))
            # The data starts at a multiple of four: copying is much slower
            # from an odd address
            gap = -(z.fp.tell() + 30 + len(n.encode())) % 4
            if gap:
                i.extra = struct.pack("<HH", 0xcafe, gap) + bytes(gap)
            with open(os.path.join(root, n), "rb") as f:
                z.writestr(i, f.read())
        offsets = {i.filename: i.header_offset for i in z.infolist()}
        z.filelist.sort(key=lambda i: i.filename.encode())
    return offsets

# Twice: the index has the same length both times, so the offsets and the
# file size of the first pass are those of the second.
offsets = write(make_index({}, 0))
offsets = write(make_index(offsets, os.path.getsize(dest)))
assert offsets == write(make_index(offsets, os.path.getsize(dest)))
PY
for z in classes swing extra; do
  [ $z = swing ] && [ "${WITH_AWT:-0}" != 1 ] && continue
  [ $z = extra ] && FROM=$OUT2 || FROM=$OUT
  python3 "$WORK/mkzip.py" "$FROM" "$ROOT/$z.zip" "$ROOT/ci/class-order.txt" "$ROOT/src/jnienv.c"
  echo "$z.zip: $(du -h "$ROOT/$z.zip" | cut -f1)"
done
# lines.dat: the line numbers of all three, for stack traces
python3 "$ROOT/ci/lines.py" "$ROOT/lines.dat" "$LINES:$OUT" "$WORK/extra-lines:$OUT2"
# classpath-build has everything
cp -r "$OUT2/." "$OUT/"
