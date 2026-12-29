/*
 * File:    classpath/java/nio/channels/Channels.java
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

package java.nio.channels;

import gnu.java.nio.ChannelInputStream;
import gnu.java.nio.ChannelOutputStream;
import gnu.java.nio.ChannelReader;
import gnu.java.nio.ChannelWriter;
import gnu.java.nio.InputStreamChannel;
import gnu.java.nio.OutputStreamChannel;

import java.io.InputStream;
import java.io.OutputStream;
import java.io.Reader;
import java.io.Writer;
import java.nio.charset.Charset;
import java.nio.charset.CharsetDecoder;
import java.nio.charset.CharsetEncoder;

/**
 * Streams from channels and channels from streams
 */
public final class Channels
{
  private Channels()
  {
  }

  public static InputStream newInputStream(ReadableByteChannel channel)
  {
    if (channel == null)
      throw new NullPointerException();
    return new ChannelInputStream(channel);
  }

  public static OutputStream newOutputStream(WritableByteChannel channel)
  {
    if (channel == null)
      throw new NullPointerException();
    return new ChannelOutputStream(channel);
  }

  public static ReadableByteChannel newChannel(InputStream in)
  {
    if (in == null)
      throw new NullPointerException();
    return new InputStreamChannel(in);
  }

  public static WritableByteChannel newChannel(OutputStream out)
  {
    if (out == null)
      throw new NullPointerException();
    return new OutputStreamChannel(out);
  }

  public static Reader newReader(ReadableByteChannel channel, CharsetDecoder decoder, int size)
  {
    decoder.reset();
    return new ChannelReader(channel, decoder, size);
  }

  public static Reader newReader(ReadableByteChannel channel, String charset)
  {
    return newReader(channel, Charset.forName(charset).newDecoder(), -1);
  }

  public static Writer newWriter(WritableByteChannel channel, CharsetEncoder encoder, int size)
  {
    encoder.reset();
    return new ChannelWriter(channel, encoder, size);
  }

  public static Writer newWriter(WritableByteChannel channel, String charset)
  {
    return newWriter(channel, Charset.forName(charset).newEncoder(), -1);
  }
}
