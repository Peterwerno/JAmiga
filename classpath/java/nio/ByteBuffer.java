/*
 * File:    classpath/java/nio/ByteBuffer.java
 * Project: JAmiga
 *
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 *
 */

package java.nio;

import gnu.java.nio.channels.MappedData;

/**
 * A buffer of bytes. The bytes are always in an array, also those of a direct
 * buffer (for native methods an array of the VM is as good as any other
 * memory) and of a file in memory (MappedByteBuffer).
 */
public abstract class ByteBuffer extends Buffer implements Comparable
{
  final byte[] data;
  /** Where the buffer begins in the array */
  final int base;
  final boolean readOnly;
  /** The low byte goes first */
  boolean little;
  /** Has to know what is changed, if this is a part of a file; else null */
  final MappedData mapped;

  ByteBuffer(byte[] data, int base, int capacity, int limit, int position, int mark,
             boolean readOnly, MappedData mapped)
  {
    super(capacity, limit, position, mark);
    this.data = data;
    this.base = base;
    this.readOnly = readOnly;
    this.mapped = mapped;
  }

  public static ByteBuffer allocateDirect(int capacity)
  {
    if (capacity < 0)
      throw new IllegalArgumentException();
    return new ByteBufferImpl(new byte[capacity], 0, capacity, capacity, 0, -1, false, true);
  }

  public static ByteBuffer allocate(int capacity)
  {
    if (capacity < 0)
      throw new IllegalArgumentException();
    return new ByteBufferImpl(new byte[capacity], 0, capacity, capacity, 0, -1, false, false);
  }

  public static ByteBuffer wrap(byte[] array, int offset, int length)
  {
    checkRange(array.length, offset, length);
    return new ByteBufferImpl(array, 0, array.length, offset + length, offset, -1, false, false);
  }

  public static ByteBuffer wrap(byte[] array)
  {
    return new ByteBufferImpl(array, 0, array.length, array.length, 0, -1, false, false);
  }

  /** Another buffer with the same bytes */
  abstract ByteBuffer copy(int base, int capacity, int limit, int position, int mark, boolean readOnly);

  public ByteBuffer slice()
  {
    int n = limit - pos;
    return copy(base + pos, n, n, 0, -1, readOnly);
  }

  public ByteBuffer duplicate()
  {
    return copy(base, cap, limit, pos, mark, readOnly);
  }

  public ByteBuffer asReadOnlyBuffer()
  {
    return copy(base, cap, limit, pos, mark, true);
  }

  public abstract boolean isDirect();

  public boolean isReadOnly()
  {
    return readOnly;
  }

  /** Before the buffer is changed */
  private void checkWrite()
  {
    if (readOnly)
      throw new ReadOnlyBufferException();
  }

  /** The place in the array for the next n bytes */
  private int put(int n)
  {
    if (readOnly)
      throw new ReadOnlyBufferException();
    return base + nextPut(n);
  }

  private int putAt(int index, int n)
  {
    if (readOnly)
      throw new ReadOnlyBufferException();
    return base + check(index, n);
  }

  /** After a change, for a file (before it, force() in another thread could miss it) */
  private ByteBuffer changed(int from, int count)
  {
    if (mapped != null)
      mapped.changed(from, count);
    return this;
  }

  public byte get()
  {
    int p = pos;
    if (p >= limit)
      throw new BufferUnderflowException();
    pos = p + 1;
    return data[base + p];
  }

  public byte get(int index)
  {
    if (index < 0 || index >= limit)
      throw new IndexOutOfBoundsException();
    return data[base + index];
  }

  public ByteBuffer put(byte b)
  {
    int p = put(1);
    data[p] = b;
    return changed(p, 1);
  }

  public ByteBuffer put(int index, byte b)
  {
    int p = putAt(index, 1);
    data[p] = b;
    return changed(p, 1);
  }

  public ByteBuffer get(byte[] dst, int offset, int length)
  {
    checkRange(dst.length, offset, length);
    System.arraycopy(data, base + nextGet(length), dst, offset, length);
    return this;
  }

  public ByteBuffer get(byte[] dst)
  {
    return get(dst, 0, dst.length);
  }

  public ByteBuffer put(byte[] src, int offset, int length)
  {
    checkWrite();
    checkRange(src.length, offset, length);
    int p = put(length);
    System.arraycopy(src, offset, data, p, length);
    return changed(p, length);
  }

  public final ByteBuffer put(byte[] src)
  {
    return put(src, 0, src.length);
  }

  public ByteBuffer put(ByteBuffer src)
  {
    if (src == this)
      throw new IllegalArgumentException();
    checkWrite();
    int n = src.limit - src.pos;
    int p = put(n);
    System.arraycopy(src.data, src.base + src.pos, data, p, n);
    src.pos += n;
    return changed(p, n);
  }

  public ByteBuffer compact()
  {
    checkWrite();
    int n = limit - pos;
    System.arraycopy(data, base + pos, data, base, n);
    pos = n;
    limit = cap;
    mark = -1;
    return changed(base, n);
  }

  public final boolean hasArray()
  {
    return ! readOnly && ! isDirect();
  }

  public final byte[] array()
  {
    checkArray();
    return data;
  }

  public final int arrayOffset()
  {
    checkArray();
    return base;
  }

  private void checkArray()
  {
    if (isDirect())
      throw new UnsupportedOperationException();
    checkWrite();
  }

  public int hashCode()
  {
    int h = 1;
    for (int i = base + limit - 1, end = base + pos; i >= end; i--)
      h = 31 * h + data[i];
    return h;
  }

  public boolean equals(Object obj)
  {
    return obj instanceof ByteBuffer && ((ByteBuffer) obj).remaining() == remaining() && compareTo(obj) == 0;
  }

  public int compareTo(Object obj)
  {
    ByteBuffer other = (ByteBuffer) obj;
    int n = Math.min(remaining(), other.remaining());
    int a = base + pos;
    int b = other.base + other.pos;
    for (int i = 0; i < n; i++)
      {
        byte x = data[a + i];
        byte y = other.data[b + i];
        if (x != y)
          return x < y ? -1 : 1;
      }
    return remaining() - other.remaining();
  }

  public final ByteOrder order()
  {
    return little ? ByteOrder.LITTLE_ENDIAN : ByteOrder.BIG_ENDIAN;
  }

  public final ByteBuffer order(ByteOrder order)
  {
    little = order == ByteOrder.LITTLE_ENDIAN;
    return this;
  }

  // --- char ---

  public CharBuffer asCharBuffer()
  {
    int n = (limit - pos) / 2;
    return new CharViewBufferImpl(this, base + pos, n, n, 0, -1, readOnly);
  }

  public char getChar()
  {
    return Bits.getChar(data, base + nextGet(2), little);
  }

  public char getChar(int index)
  {
    return Bits.getChar(data, base + check(index, 2), little);
  }

  public ByteBuffer putChar(char value)
  {
    int p = put(2);
    Bits.putChar(data, p, value, little);
    return changed(p, 2);
  }

  public ByteBuffer putChar(int index, char value)
  {
    int p = putAt(index, 2);
    Bits.putChar(data, p, value, little);
    return changed(p, 2);
  }

  // --- short ---

  public ShortBuffer asShortBuffer()
  {
    int n = (limit - pos) / 2;
    return new ShortViewBufferImpl(this, base + pos, n, n, 0, -1, readOnly);
  }

  public short getShort()
  {
    return Bits.getShort(data, base + nextGet(2), little);
  }

  public short getShort(int index)
  {
    return Bits.getShort(data, base + check(index, 2), little);
  }

  public ByteBuffer putShort(short value)
  {
    int p = put(2);
    Bits.putShort(data, p, value, little);
    return changed(p, 2);
  }

  public ByteBuffer putShort(int index, short value)
  {
    int p = putAt(index, 2);
    Bits.putShort(data, p, value, little);
    return changed(p, 2);
  }

  // --- int ---

  public IntBuffer asIntBuffer()
  {
    int n = (limit - pos) / 4;
    return new IntViewBufferImpl(this, base + pos, n, n, 0, -1, readOnly);
  }

  public int getInt()
  {
    return Bits.getInt(data, base + nextGet(4), little);
  }

  public int getInt(int index)
  {
    return Bits.getInt(data, base + check(index, 4), little);
  }

  public ByteBuffer putInt(int value)
  {
    int p = put(4);
    Bits.putInt(data, p, value, little);
    return changed(p, 4);
  }

  public ByteBuffer putInt(int index, int value)
  {
    int p = putAt(index, 4);
    Bits.putInt(data, p, value, little);
    return changed(p, 4);
  }

  // --- long ---

  public LongBuffer asLongBuffer()
  {
    int n = (limit - pos) / 8;
    return new LongViewBufferImpl(this, base + pos, n, n, 0, -1, readOnly);
  }

  public long getLong()
  {
    return Bits.getLong(data, base + nextGet(8), little);
  }

  public long getLong(int index)
  {
    return Bits.getLong(data, base + check(index, 8), little);
  }

  public ByteBuffer putLong(long value)
  {
    int p = put(8);
    Bits.putLong(data, p, value, little);
    return changed(p, 8);
  }

  public ByteBuffer putLong(int index, long value)
  {
    int p = putAt(index, 8);
    Bits.putLong(data, p, value, little);
    return changed(p, 8);
  }

  // --- float ---

  public FloatBuffer asFloatBuffer()
  {
    int n = (limit - pos) / 4;
    return new FloatViewBufferImpl(this, base + pos, n, n, 0, -1, readOnly);
  }

  public float getFloat()
  {
    return Bits.getFloat(data, base + nextGet(4), little);
  }

  public float getFloat(int index)
  {
    return Bits.getFloat(data, base + check(index, 4), little);
  }

  public ByteBuffer putFloat(float value)
  {
    int p = put(4);
    Bits.putFloat(data, p, value, little);
    return changed(p, 4);
  }

  public ByteBuffer putFloat(int index, float value)
  {
    int p = putAt(index, 4);
    Bits.putFloat(data, p, value, little);
    return changed(p, 4);
  }

  // --- double ---

  public DoubleBuffer asDoubleBuffer()
  {
    int n = (limit - pos) / 8;
    return new DoubleViewBufferImpl(this, base + pos, n, n, 0, -1, readOnly);
  }

  public double getDouble()
  {
    return Bits.getDouble(data, base + nextGet(8), little);
  }

  public double getDouble(int index)
  {
    return Bits.getDouble(data, base + check(index, 8), little);
  }

  public ByteBuffer putDouble(double value)
  {
    int p = put(8);
    Bits.putDouble(data, p, value, little);
    return changed(p, 8);
  }

  public ByteBuffer putDouble(int index, double value)
  {
    int p = putAt(index, 8);
    Bits.putDouble(data, p, value, little);
    return changed(p, 8);
  }
}
