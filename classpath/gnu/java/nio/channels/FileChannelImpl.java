/*
 * File:    classpath/gnu/java/nio/channels/FileChannelImpl.java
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

package gnu.java.nio.channels;

import gnu.classpath.Configuration;
import gnu.java.nio.Buffers;

import java.io.FileNotFoundException;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.MappedByteBuffer;
import java.nio.MappedByteBufferImpl;
import java.nio.channels.AsynchronousCloseException;
import java.nio.channels.ClosedByInterruptException;
import java.nio.channels.ClosedChannelException;
import java.nio.channels.FileChannel;
import java.nio.channels.FileLock;
import java.nio.channels.FileLockInterruptionException;
import java.nio.channels.NonReadableChannelException;
import java.nio.channels.NonWritableChannelException;
import java.nio.channels.OverlappingFileLockException;
import java.nio.channels.ReadableByteChannel;
import java.nio.channels.WritableByteChannel;
import java.util.ArrayList;

/**
 * An open file, also that of FileInputStream, FileOutputStream and
 * RandomAccessFile. The native methods are in javanio.library.
 */
public final class FileChannelImpl extends FileChannel implements Buffers.NIOFile
{
  // The mode
  public static final int READ = 1;
  public static final int WRITE = 2;
  public static final int APPEND = 4;
  /** The file must be new (File.createTempFile()) */
  public static final int EXCL = 8;
  public static final int SYNC = 16;
  public static final int DSYNC = 32;

  /** For transferTo() and transferFrom() */
  private static final int PART = 16384;

  private static native void init();

  static
  {
    if (Configuration.INIT_LOAD_LIBRARY)
      System.loadLibrary("javanio");
    init();
  }

  public static FileChannelImpl in;
  public static FileChannelImpl out;
  public static FileChannelImpl err;

  // The library knows these two
  private int fd = -1;
  private int mode;

  private String path;

  /**
   * The position if it is behind the end of the file, else -1. AmigaDOS has
   * no such position; the next write() fills the gap.
   */
  private long behind = -1;
  /** There are buffers from map() that can be changed */
  private boolean mapped;
  /** behind or mapped need attention */
  private boolean special;

  /** The FileLocks */
  private ArrayList locks;

  public FileChannelImpl()
  {
  }

  public FileChannelImpl(String path, int mode) throws FileNotFoundException
  {
    fd = open(path, mode);
    this.mode = mode;
    this.path = path;
  }

  /** For init() */
  FileChannelImpl(int fd, int mode)
  {
    this.fd = fd;
    this.mode = mode;
  }

  protected void finalize() throws IOException
  {
    close();
  }

  // --- in the library ---

  private native int open(String path, int mode) throws FileNotFoundException;

  private native int available0() throws IOException;

  private native long position0() throws IOException;

  private native void seek0(long position) throws IOException;

  private native void truncate0(long size) throws IOException;

  private native long size0() throws IOException;

  private native int read0() throws IOException;

  private native int read0(byte[] buffer, int offset, int length) throws IOException;

  private native void write0(int b) throws IOException;

  private native void write0(byte[] buffer, int offset, int length) throws IOException;

  private native void flush0() throws IOException;

  private native void close0() throws IOException;

  /** Returns false if another program has a lock there */
  private native boolean lock0(int position, int size, boolean shared);

  private native void unlock0(int position, int size);

  // --- for the streams ---

  public int available() throws IOException
  {
    if (special && beforeRead())
      return 0;
    return available0();
  }

  public int read() throws IOException
  {
    if (special && beforeRead())
      return -1;
    return read0();
  }

  public int read(byte[] buffer, int offset, int length) throws IOException
  {
    if (special && beforeRead())
      {
        if (offset < 0 || length < 0 || length > buffer.length - offset)
          throw new ArrayIndexOutOfBoundsException();
        return length == 0 ? 0 : -1;
      }
    return read0(buffer, offset, length);
  }

  public void write(int b) throws IOException
  {
    if (special)
      beforeWrite();
    write0(b);
  }

  public void write(byte[] buffer, int offset, int length) throws IOException
  {
    if (special && length > 0)
      beforeWrite();
    write0(buffer, offset, length);
  }

  /** Returns whether the position is behind the end */
  private boolean beforeRead() throws IOException
  {
    if (mapped)
      MappedRegion.force(this);
    return behind >= 0 && behind >= size0();
  }

  private void beforeWrite() throws IOException
  {
    if (mapped)
      MappedRegion.force(this);
    fillGap();
  }

  /** Up to the position "behind" the file gets zeros */
  private void fillGap() throws IOException
  {
    if (behind < 0)
      return;
    long end = behind;
    long size = size0();
    behind = -1;
    special = mapped;
    if (size >= end)
      {
        // (something else has made it longer)
        seek0(end);
        return;
      }
    seek0(size);
    byte[] zeros = new byte[(int) Math.min(end - size, PART)];
    while (size < end)
      {
        int n = (int) Math.min(end - size, zeros.length);
        write0(zeros, 0, n);
        size += n;
      }
  }

  private long getPosition() throws IOException
  {
    return behind >= 0 ? behind : position0();
  }

  /** The file has at least this size */
  private long known;

  private void setPosition(long position) throws IOException
  {
    // Behind the end Seek() fails, but not that of AROS: it goes there,
    // and something is read. So this looks before
    if (position <= known || position <= (known = size0()))
      {
        behind = -1;
        special = mapped;
        seek0(position);
        return;
      }
    seek0(known);
    behind = position;
    special = true;
  }

  // --- the channel ---

  protected void implCloseChannel() throws IOException
  {
    if (locks != null)
      {
        synchronized (locks)
          {
            for (int i = 0; i < locks.size(); i++)
              {
                FileLock l = (FileLock) locks.get(i);
                unlock0(start(l.position()), length(l.position(), l.size()));
              }
            locks.clear();
          }
      }
    if (mapped)
      MappedRegion.close(this);
    close0();
  }

  /**
   * An interrupted thread closes the channel. Files never wait, so once
   * before the work is enough. Not in a synchronized method: close() has its
   * own lock.
   */
  private void checkInterrupted() throws IOException
  {
    if (isOpen() && Thread.currentThread().isInterrupted())
      {
        close();
        throw new ClosedByInterruptException();
      }
  }

  private void check() throws ClosedChannelException
  {
    if (! isOpen())
      throw new ClosedChannelException();
  }

  private void checkRead() throws ClosedChannelException
  {
    check();
    if ((mode & READ) == 0)
      throw new NonReadableChannelException();
  }

  private void checkWrite() throws ClosedChannelException
  {
    check();
    if ((mode & WRITE) == 0)
      throw new NonWritableChannelException();
  }

  public int read(ByteBuffer dst) throws IOException
  {
    checkInterrupted();
    synchronized (this)
      {
        checkRead();
        Buffers.checkWritable(dst);
        return read1(dst);
      }
  }

  private int read1(ByteBuffer dst) throws IOException
  {
    int length = dst.remaining();
    if (length == 0)
      return 0;
    int n;
    if (dst.hasArray())
      {
        n = read(dst.array(), dst.arrayOffset() + dst.position(), length);
        if (n > 0)
          dst.position(dst.position() + n);
      }
    else
      {
        byte[] buffer = new byte[Math.min(length, PART)];
        int all = 0;
        do
          {
            n = read(buffer, 0, Math.min(length - all, buffer.length));
            if (n > 0)
              {
                dst.put(buffer, 0, n);
                all += n;
              }
          }
        while (n == buffer.length && all < length);
        if (all > 0)
          n = all;
      }
    return n;
  }

  public int read(ByteBuffer dst, long position) throws IOException
  {
    checkInterrupted();
    synchronized (this)
      {
        if (position < 0)
          throw new IllegalArgumentException("Negative position");
        checkRead();
        Buffers.checkWritable(dst);
        long old = getPosition();
        setPosition(position);
        try
          {
            return read1(dst);
          }
        finally
          {
            if (isOpen())
              setPosition(old);
          }
      }
  }

  public long read(ByteBuffer[] dsts, int offset, int length) throws IOException
  {
    checkRead();
    return Buffers.read(this, dsts, offset, length);
  }

  public int write(ByteBuffer src) throws IOException
  {
    checkInterrupted();
    synchronized (this)
      {
        checkWrite();
        if ((mode & APPEND) != 0)
          setPosition(size0());
        return write1(src);
      }
  }

  private int write1(ByteBuffer src) throws IOException
  {
    int length = src.remaining();
    if (src.hasArray())
      {
        write(src.array(), src.arrayOffset() + src.position(), length);
        src.position(src.limit());
      }
    else
      {
        byte[] buffer = new byte[Math.min(length, PART)];
        while (src.hasRemaining())
          {
            int n = Math.min(src.remaining(), buffer.length);
            src.get(buffer, 0, n);
            write(buffer, 0, n);
          }
      }
    return length;
  }

  public int write(ByteBuffer src, long position) throws IOException
  {
    checkInterrupted();
    synchronized (this)
      {
        if (position < 0)
          throw new IllegalArgumentException("Negative position");
        checkWrite();
        long old = getPosition();
        setPosition(position);
        try
          {
            return write1(src);
          }
        finally
          {
            if (isOpen())
              setPosition(old);
          }
      }
  }

  public long write(ByteBuffer[] srcs, int offset, int length) throws IOException
  {
    checkWrite();
    return Buffers.write(this, srcs, offset, length);
  }

  /** For MappedRegion */
  synchronized void writeAt(byte[] data, int offset, int length, long position) throws IOException
  {
    long old = getPosition();
    boolean wasMapped = mapped;
    // (its changes are on the way already)
    mapped = false;
    try
      {
        setPosition(position);
        if (special)
          fillGap();
        write0(data, offset, length);
        flush0();
      }
    finally
      {
        mapped = wasMapped;
        setPosition(old);
      }
  }

  public MappedByteBuffer map(MapMode mapMode, long position, long size) throws IOException
  {
    checkInterrupted();
    synchronized (this)
      {
        if (mapMode != MapMode.READ_ONLY && mapMode != MapMode.READ_WRITE && mapMode != MapMode.PRIVATE)
          throw new IllegalArgumentException("Unsupported mode");
        if (position < 0 || size < 0 || position + size < 0 || size > Integer.MAX_VALUE)
          throw new IllegalArgumentException();
        check();
        if (mapMode != MapMode.READ_ONLY && (mode & WRITE) == 0)
          throw new NonWritableChannelException();
        if ((mode & READ) == 0)
          throw new NonReadableChannelException();
        if (mapped)
          MappedRegion.force(this);
        long old = getPosition();
        byte[] data;
        try
          {
            if (size() < position + size)
              {
                if ((mode & WRITE) == 0)
                  throw new IOException("Channel not open for writing - cannot extend file to required size");
                setPosition(position + size);
                if (behind >= 0)
                  fillGap();
              }
            try
              {
                data = new byte[(int) size];
              }
            catch (OutOfMemoryError e)
              {
                throw new IOException("Map failed: not enough memory");
              }
            setPosition(position);
            for (int done = 0, n; done < size; done += n)
              {
                n = read0(data, done, (int) size - done);
                if (n <= 0)
                  throw new IOException("Map failed: the file is too short");
              }
          }
        finally
          {
            setPosition(old);
          }
        MappedData m = null;
        if (mapMode == MapMode.READ_WRITE && size > 0)
          {
            m = new MappedData(new MappedRegion(this, path, position, data));
            mapped = true;
            special = true;
          }
        return MappedByteBufferImpl.create(data, mapMode == MapMode.READ_ONLY, m);
      }
  }

  public synchronized void force(boolean metaData) throws IOException
  {
    check();
    if ((mode & WRITE) != 0)
      flush0();
  }

  public long transferTo(long position, long count, WritableByteChannel target) throws IOException
  {
    check();
    if (! target.isOpen())
      throw new ClosedChannelException();
    checkRead();
    if (target instanceof FileChannelImpl)
      ((FileChannelImpl) target).checkWrite();
    if (position < 0 || count < 0)
      throw new IllegalArgumentException();
    ByteBuffer buffer = ByteBuffer.allocate((int) Math.min(PART, Math.min(count, Math.max(size() - position, 0))));
    long all = 0;
    while (all < count && buffer.capacity() > 0)
      {
        buffer.clear();
        if (count - all < buffer.capacity())
          buffer.limit((int) (count - all));
        if (read(buffer, position + all) <= 0)
          break;
        buffer.flip();
        int n = target.write(buffer);
        all += n;
        if (buffer.hasRemaining())
          break;
      }
    return all;
  }

  public long transferFrom(ReadableByteChannel src, long position, long count) throws IOException
  {
    check();
    if (! src.isOpen())
      throw new ClosedChannelException();
    checkWrite();
    if (src instanceof FileChannelImpl)
      ((FileChannelImpl) src).checkRead();
    if (position < 0 || count < 0)
      throw new IllegalArgumentException();
    if (position > size())
      return 0;
    ByteBuffer buffer = ByteBuffer.allocate((int) Math.min(PART, count));
    long all = 0;
    while (all < count)
      {
        buffer.clear();
        if (count - all < buffer.capacity())
          buffer.limit((int) (count - all));
        if (src.read(buffer) <= 0)
          break;
        buffer.flip();
        all += write(buffer, position + all);
      }
    return all;
  }

  public synchronized long position() throws IOException
  {
    check();
    return getPosition();
  }

  public synchronized FileChannel position(long newPosition) throws IOException
  {
    check();
    if (newPosition < 0)
      throw new IllegalArgumentException();
    setPosition(newPosition);
    return this;
  }

  public synchronized long size() throws IOException
  {
    check();
    return size0();
  }

  public synchronized FileChannel truncate(long size) throws IOException
  {
    check();
    if (size < 0)
      throw new IllegalArgumentException();
    checkWrite();
    if (mapped)
      MappedRegion.force(this);
    long position = getPosition();
    if (size < size0())
      {
        truncate0(size);
        // (size0() goes back to the old position, which may be gone)
        known = size;
      }
    setPosition(Math.min(position, size));
    return this;
  }

  // --- locks ---

  // LockRecord() has 32 bits

  private static int start(long position)
  {
    return (int) Math.min(position, Integer.MAX_VALUE);
  }

  private static int length(long position, long size)
  {
    return (int) Math.min(size, Integer.MAX_VALUE - start(position));
  }

  /** Returns null if another program has a lock there */
  private FileLock lock1(long position, long size, boolean shared) throws IOException
  {
    if (position < 0 || size < 0 || position + size < 0)
      throw new IllegalArgumentException();
    check();
    if (shared && (mode & READ) == 0)
      throw new NonReadableChannelException();
    if (! shared && (mode & WRITE) == 0)
      throw new NonWritableChannelException();
    synchronized (this)
      {
        if (locks == null)
          locks = new ArrayList(2);
      }
    synchronized (locks)
      {
        for (int i = 0; i < locks.size(); i++)
          if (((FileLock) locks.get(i)).overlaps(position, size))
            throw new OverlappingFileLockException();
        if (! lock0(start(position), length(position, size), shared))
          return null;
        FileLock l = new FileLockImpl(this, position, size, shared);
        locks.add(l);
        return l;
      }
  }

  public FileLock tryLock(long position, long size, boolean shared) throws IOException
  {
    return lock1(position, size, shared);
  }

  public FileLock lock(long position, long size, boolean shared) throws IOException
  {
    for (;;)
      {
        FileLock l = lock1(position, size, shared);
        if (l != null)
          return l;
        try
          {
            Thread.sleep(100);
          }
        catch (InterruptedException e)
          {
            Thread.currentThread().interrupt();
            throw new FileLockInterruptionException();
          }
        if (! isOpen())
          throw new AsynchronousCloseException();
      }
  }

  /** Called by FileLockImpl */
  void release(FileLock l)
  {
    synchronized (locks)
      {
        if (locks.remove(l))
          unlock0(start(l.position()), length(l.position(), l.size()));
      }
  }

  boolean isValid(FileLock l)
  {
    synchronized (locks)
      {
        return isOpen() && locks.contains(l);
      }
  }
}
