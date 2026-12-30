#!/usr/bin/env python3
"""java.nio for ci/classpath.sh: CharBuffer, ShortBuffer, IntBuffer, LongBuffer,
FloatBuffer and DoubleBuffer, which differ only in the type. Those of GNU
Classpath 0.12 (and 0.92) had many errors: slices of slices, order(), compact(),
direct buffers, ... ByteBuffer is in classpath/java/nio, the channels are in
classpath/gnu/java/nio. The classes for programs in java.nio.channels come
from 0.92.
Usage: ci/nio.py <classpath-0.12> <classpath-0.92>
"""
import glob
import os
import shutil
import sys

CP, NEW = sys.argv[1:3]
HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "classpath")
HEAD = open(os.path.join(HERE, "java/nio/Buffer.java")).read().split("package java.nio;")[0]

BUFFER = """package java.nio;

/** Made by ci/nio.py */
public abstract class @T@Buffer extends Buffer implements Comparable@MORE@
{
  final boolean readOnly;

  @T@Buffer(int capacity, int limit, int position, int mark, boolean readOnly)
  {
    super(capacity, limit, position, mark);
    this.readOnly = readOnly;
  }

  public static @T@Buffer allocate(int capacity)
  {
    if (capacity < 0)
      throw new IllegalArgumentException();
    return new @T@BufferImpl(new @t@[capacity], 0, capacity, capacity, 0, -1, false);
  }

  public static @T@Buffer wrap(@t@[] array, int offset, int length)
  {
    checkRange(array.length, offset, length);
    return new @T@BufferImpl(array, 0, array.length, offset + length, offset, -1, false);
  }

  public static @T@Buffer wrap(@t@[] array)
  {
    return new @T@BufferImpl(array, 0, array.length, array.length, 0, -1, false);
  }

  /** Another buffer with the same values, its first is value number "first" of this one */
  abstract @T@Buffer copy(int first, int capacity, int limit, int position, int mark, boolean readOnly);

  /** Value number i, without a check */
  abstract @t@ at(int i);

  /** Copies inside of the buffer, without a check */
  abstract void move(int from, int to, int count);

  public @T@Buffer slice()
  {
    int n = limit - pos;
    return copy(pos, n, n, 0, -1, readOnly);
  }

  public @T@Buffer duplicate()
  {
    return copy(0, cap, limit, pos, mark, readOnly);
  }

  public @T@Buffer asReadOnlyBuffer()
  {
    return copy(0, cap, limit, pos, mark, true);
  }

  public boolean isReadOnly()
  {
    return readOnly;
  }

  final void checkWrite()
  {
    if (readOnly)
      throw new ReadOnlyBufferException();
  }

  public abstract @t@ get();

  public abstract @t@ get(int index);

  public abstract @T@Buffer put(@t@ value);

  public abstract @T@Buffer put(int index, @t@ value);

  public @T@Buffer get(@t@[] dst, int offset, int length)
  {
    checkRange(dst.length, offset, length);
    int p = nextGet(length);
    for (int i = 0; i < length; i++)
      dst[offset + i] = at(p + i);
    return this;
  }

  public @T@Buffer get(@t@[] dst)
  {
    return get(dst, 0, dst.length);
  }

  public @T@Buffer put(@t@[] src, int offset, int length)
  {
    checkWrite();
    checkRange(src.length, offset, length);
    if (length > limit - pos)
      throw new BufferOverflowException();
    for (int i = 0; i < length; i++)
      put(src[offset + i]);
    return this;
  }

  public final @T@Buffer put(@t@[] src)
  {
    return put(src, 0, src.length);
  }

  public @T@Buffer put(@T@Buffer src)
  {
    if (src == this)
      throw new IllegalArgumentException();
    checkWrite();
    int n = src.limit - src.pos;
    if (n > limit - pos)
      throw new BufferOverflowException();
    // (through an array: both can be parts of the same one)
    @t@[] values = new @t@[n];
    src.get(values);
    return put(values);
  }

  public @T@Buffer compact()
  {
    checkWrite();
    int n = limit - pos;
    move(pos, 0, n);
    pos = n;
    limit = cap;
    mark = -1;
    return this;
  }

  public final boolean hasArray()
  {
    return ! readOnly && this instanceof @T@BufferImpl;
  }

  public final @t@[] array()
  {
    checkArray();
    return ((@T@BufferImpl) this).data;
  }

  public final int arrayOffset()
  {
    checkArray();
    return ((@T@BufferImpl) this).base;
  }

  private void checkArray()
  {
    if (! (this instanceof @T@BufferImpl))
      throw new UnsupportedOperationException();
    checkWrite();
  }

  public abstract boolean isDirect();

  public abstract ByteOrder order();

  public int hashCode()
  {
    int h = 1;
    for (int i = limit - 1; i >= pos; i--)
      h = 31 * h + (int) at(i);
    return h;
  }

  public boolean equals(Object obj)
  {
    return obj instanceof @T@Buffer && ((@T@Buffer) obj).remaining() == remaining() && compareTo(obj) == 0;
  }

  public int compareTo(Object obj)
  {
    @T@Buffer other = (@T@Buffer) obj;
    int n = Math.min(remaining(), other.remaining());
    for (int i = 0; i < n; i++)
      {
        @t@ x = at(pos + i);
        @t@ y = other.at(other.pos + i);
        if (x != y@NAN@)
          return x < y@NANLESS@ ? -1 : 1;
      }
    return remaining() - other.remaining();
  }
@EXTRA@}
"""

CHARS = """
  /** The text cannot be changed */
  public static CharBuffer wrap(CharSequence text, int start, int end)
  {
    int n = text.length();
    if (start < 0 || start > end || end > n)
      throw new IndexOutOfBoundsException();
    return new CharBufferImpl(text.toString().toCharArray(), 0, n, end, start, -1, true);
  }

  public static CharBuffer wrap(CharSequence text)
  {
    return wrap(text, 0, text.length());
  }

  public CharBuffer put(String src, int start, int end)
  {
    checkRange(src.length(), start, end - start);
    checkWrite();
    if (end - start > limit - pos)
      throw new BufferOverflowException();
    for (int i = start; i < end; i++)
      put(src.charAt(i));
    return this;
  }

  public final CharBuffer put(String src)
  {
    return put(src, 0, src.length());
  }

  // CharSequence: what remains

  public final int length()
  {
    return limit - pos;
  }

  public final char charAt(int index)
  {
    if (index < 0 || index >= limit - pos)
      throw new IndexOutOfBoundsException();
    return at(pos + index);
  }

  public CharSequence subSequence(int start, int end)
  {
    if (start < 0 || end < start || end > limit - pos)
      throw new IndexOutOfBoundsException();
    return copy(0, cap, pos + end, pos + start, -1, readOnly);
  }

  public String toString()
  {
    char[] text = new char[limit - pos];
    for (int i = 0; i < text.length; i++)
      text[i] = at(pos + i);
    return new String(text);
  }
"""

HEAP = """package java.nio;

/** With an array. Made by ci/nio.py */
final class @T@BufferImpl extends @T@Buffer
{
  final @t@[] data;
  /** Where the buffer begins in the array */
  final int base;

  @T@BufferImpl(@t@[] data, int base, int capacity, int limit, int position, int mark, boolean readOnly)
  {
    super(capacity, limit, position, mark, readOnly);
    this.data = data;
    this.base = base;
  }

  @T@Buffer copy(int first, int capacity, int limit, int position, int mark, boolean readOnly)
  {
    return new @T@BufferImpl(data, base + first, capacity, limit, position, mark, readOnly);
  }

  @t@ at(int i)
  {
    return data[base + i];
  }

  void move(int from, int to, int count)
  {
    System.arraycopy(data, base + from, data, base + to, count);
  }

  public @t@ get()
  {
    return data[base + nextGet(1)];
  }

  public @t@ get(int index)
  {
    return data[base + check(index, 1)];
  }

  public @T@Buffer put(@t@ value)
  {
    checkWrite();
    data[base + nextPut(1)] = value;
    return this;
  }

  public @T@Buffer put(int index, @t@ value)
  {
    checkWrite();
    data[base + check(index, 1)] = value;
    return this;
  }

  public @T@Buffer get(@t@[] dst, int offset, int length)
  {
    checkRange(dst.length, offset, length);
    System.arraycopy(data, base + nextGet(length), dst, offset, length);
    return this;
  }

  public @T@Buffer put(@t@[] src, int offset, int length)
  {
    checkWrite();
    checkRange(src.length, offset, length);
    System.arraycopy(src, offset, data, base + nextPut(length), length);
    return this;
  }

  public boolean isDirect()
  {
    return false;
  }

  public ByteOrder order()
  {
    return ByteOrder.nativeOrder();
  }
}
"""

VIEW = """package java.nio;

/** The bytes of a ByteBuffer as numbers. Made by ci/nio.py */
final class @T@ViewBufferImpl extends @T@Buffer
{
  private final ByteBuffer bytes;
  private final byte[] data;
  /** Where the buffer begins in the array */
  private final int base;
  private final boolean little;

  @T@ViewBufferImpl(ByteBuffer bytes, int base, int capacity, int limit, int position, int mark, boolean readOnly)
  {
    this(bytes, base, capacity, limit, position, mark, readOnly, bytes.little);
  }

  /** (the order of the bytes stays, whatever happens to the ByteBuffer) */
  private @T@ViewBufferImpl(ByteBuffer bytes, int base, int capacity, int limit, int position, int mark,
                            boolean readOnly, boolean little)
  {
    super(capacity, limit, position, mark, readOnly);
    this.bytes = bytes;
    this.data = bytes.data;
    this.base = base;
    this.little = little;
  }

  @T@Buffer copy(int first, int capacity, int limit, int position, int mark, boolean readOnly)
  {
    return new @T@ViewBufferImpl(bytes, base + first * @n@, capacity, limit, position, mark, readOnly, little);
  }

  @t@ at(int i)
  {
    return Bits.get@T@(data, base + i * @n@, little);
  }

  private void set(int i, @t@ value)
  {
    int p = base + i * @n@;
    Bits.put@T@(data, p, value, little);
    if (bytes.mapped != null)
      bytes.mapped.changed(p, @n@);
  }

  void move(int from, int to, int count)
  {
    System.arraycopy(data, base + from * @n@, data, base + to * @n@, count * @n@);
    if (bytes.mapped != null)
      bytes.mapped.changed(base + to * @n@, count * @n@);
  }

  public @t@ get()
  {
    return at(nextGet(1));
  }

  public @t@ get(int index)
  {
    return at(check(index, 1));
  }

  public @T@Buffer put(@t@ value)
  {
    checkWrite();
    set(nextPut(1), value);
    return this;
  }

  public @T@Buffer put(int index, @t@ value)
  {
    checkWrite();
    set(check(index, 1), value);
    return this;
  }

  public boolean isDirect()
  {
    return bytes.isDirect();
  }

  public ByteOrder order()
  {
    return little ? ByteOrder.LITTLE_ENDIAN : ByteOrder.BIG_ENDIAN;
  }
}
"""

# Only the exceptions and ByteOrder stay
for f in glob.glob(os.path.join(CP, "java/nio/*.java")):
    if not f.endswith(("Exception.java", "ByteOrder.java")):
        os.remove(f)
for t, n in (("char", 2), ("short", 2), ("int", 4), ("long", 8), ("float", 4), ("double", 8)):
    T = t.capitalize()
    real = t in ("float", "double")
    for name, text in ((T + "Buffer", BUFFER), (T + "BufferImpl", HEAP), (T + "ViewBufferImpl", VIEW)):
        for a, b in (("@EXTRA@", CHARS if t == "char" else ""),
                     ("@MORE@", ", CharSequence" if t == "char" else ""),
                     # NaN is equal to itself and larger than the rest
                     ("@NAN@", " && (x == x || y == y)" if real else ""),
                     ("@NANLESS@", " || y != y" if real else ""),
                     ("@T@", T), ("@t@", t), ("@n@", str(n))):
            text = text.replace(a, b)
        path = "java/nio/%s.java" % name
        with open(os.path.join(CP, path), "w") as f:
            f.write(HEAD.replace("classpath/java/nio/Buffer.java", path) + text)

# The channels: what programs see, from 0.92, and our own classes behind it
for d in ("java/nio/channels", "java/nio/channels/spi", "gnu/java/nio", "gnu/java/nio/channels"):
    for f in glob.glob(os.path.join(CP, d, "*.java")):
        os.remove(f)
for d in ("java/nio/channels", "java/nio/channels/spi"):
    for f in glob.glob(os.path.join(NEW, d, "*.java")):
        if not os.path.exists(os.path.join(HERE, d, os.path.basename(f))):
            shutil.copy(f, os.path.join(CP, d))
for f in ("VMSelector.java", "VMPipe.java"):
    os.remove(os.path.join(CP, "vm/reference/gnu/java/nio", f))


def patch(name, reps):
    path = os.path.join(CP, name)
    with open(path, encoding="latin-1") as f:
        s = f.read()
    for old, new in reps:
        assert s.count(old) == 1, (name, old, s.count(old))
        s = s.replace(old, new)
    with open(path, "w", encoding="latin-1") as f:
        f.write(s)


# These went on with the next buffer when one was not full, and lost the end
for name, a, b in (("SocketChannel", "dsts", "dsts"), ("DatagramChannel", "dsts", "srcs")):
    patch("java/nio/channels/%s.java" % name, [
        ("    long b = 0;\n\n    for (int i = 0; i < %s.length; i++)\n      b += %s(%s[i]);\n\n    return b;\n" % (v, call, v),
         "    return %s(%s, 0, %s.length);\n" % (call, v, v)) for call, v in (("read", a), ("write", b))])
# (the end was one too far, and a lock up to Long.MAX_VALUE had none)
patch("java/nio/channels/FileLock.java", [
    ("    if (position > this.position + this.size)\n", "    long end = this.position + this.size;\n    if (end > 0 && position >= end)\n"),
    ("    if (position + size < this.position)\n", "    end = position + size;\n    if (end > 0 && end <= this.position)\n"),
])

# (a thread that suspends itself must not keep its lock: nobody could resume it)
patch("java/lang/Thread.java", [("  public final synchronized void %s()\n" % m, "  public final void %s()\n" % m) for m in ("suspend", "resume")])

# A thread that waits in a channel or a selector
patch("java/lang/Thread.java", [
    ("  public synchronized void interrupt()\n  {\n    checkAccess();\n    VMThread t = vmThread;\n    if (t != null)\n	t.interrupt();\n",
     "  public void interrupt()\n  {\n    checkAccess();\n    synchronized (this)\n      {\n        VMThread t = vmThread;\n        if (t != null)\n	  t.interrupt();\n      }\n"
     "    gnu.java.nio.Interrupts.interrupted(this);\n"),
])
