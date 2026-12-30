/*
 * File:    classpath/gnu/java/io/encode/EncoderCharset.java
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

package gnu.java.io.encode;

import gnu.java.nio.ChannelWriter;
import java.io.IOException;
import java.io.OutputStream;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.charset.Charset;
import java.nio.charset.CharsetEncoder;
import java.nio.charset.CodingErrorAction;

/**
 * Every character set of java.nio.charset for String and OutputStreamWriter.
 * EncodingManager loads it by its name, because it is in extra.zip.
 */
public final class EncoderCharset extends Encoder
{
  private final CharsetEncoder encoder;
  /** null: for Strings */
  private final ChannelWriter writer;

  public EncoderCharset(OutputStream out, String name)
  {
    this(out, Charset.forName(name));
  }

  private EncoderCharset(OutputStream out, Charset charset)
  {
    super(out, oldName(charset.name()));
    encoder = charset.newEncoder().onMalformedInput(CodingErrorAction.REPLACE)
      .onUnmappableCharacter(CodingErrorAction.REPLACE);
    writer = out == null ? null : new ChannelWriter(out, encoder, -1);
  }

  /** The name in java.io and java.lang, which is older than java.nio */
  public static String oldName(String name)
  {
    if (name.startsWith("windows-"))
      return "Cp" + name.substring(8);
    if (name.startsWith("ISO-8859-"))
      return "ISO8859_" + name.substring(9);
    if (name.startsWith("IBM"))
      return "Cp" + name.substring(3);
    if (name.startsWith("x-IBM"))
      return "Cp" + name.substring(5);
    if (name.startsWith("x-Mac"))
      return name.substring(2);
    if (name.equals("KOI8-R"))
      return "KOI8_R";
    if (name.equals("UTF-16BE"))
      return "UnicodeBigUnmarked";
    if (name.equals("UTF-16LE"))
      return "UnicodeLittleUnmarked";
    if (name.equals("x-UTF-16LE-BOM"))
      return "UnicodeLittle";
    if (name.equals("x-windows-874"))
      return "MS874";
    return name;
  }

  // One instance is used for all Strings
  public synchronized byte[] convertToBytes(char[] buf, int offset, int len)
  {
    try
      {
        ByteBuffer b = encoder.encode(CharBuffer.wrap(buf, offset, len));
        byte[] result = new byte[b.remaining()];
        b.get(result);
        return result;
      }
    catch (java.nio.charset.CharacterCodingException e)
      {
        throw new Error(e.toString());
      }
  }

  public int bytesInCharArray(char[] buf, int offset, int len)
  {
    return convertToBytes(buf, offset, len).length;
  }

  public byte[] convertToBytes(char[] buf, int offset, int len, byte[] bbuf, int bbuf_offset)
  {
    byte[] b = convertToBytes(buf, offset, len);
    System.arraycopy(b, 0, bbuf, bbuf_offset, b.length);
    return bbuf;
  }

  /** (the character set has its own one) */
  public void setBadCharValue(char bad)
  {
  }

  public void write(int c) throws IOException
  {
    writer.write(c);
  }

  public void write(char[] buf, int offset, int len) throws IOException
  {
    writer.write(buf, offset, len);
  }

  public void flush() throws IOException
  {
    writer.flush();
  }

  public void close() throws IOException
  {
    writer.close();
  }
}
