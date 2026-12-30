/*
 * File:    classpath/gnu/java/io/decode/DecoderCharset.java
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

package gnu.java.io.decode;

import gnu.java.nio.ChannelReader;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.CharBuffer;
import java.nio.charset.Charset;
import java.nio.charset.CharsetDecoder;
import java.nio.charset.CodingErrorAction;

/**
 * Every character set of java.nio.charset for String and InputStreamReader.
 * EncodingManager loads it by its name, because it is in extra.zip.
 */
public final class DecoderCharset extends Decoder
{
  private final CharsetDecoder decoder;
  /** null: for Strings */
  private final ChannelReader reader;

  public DecoderCharset(InputStream in, String name)
  {
    this(in, Charset.forName(name));
  }

  private DecoderCharset(InputStream in, Charset charset)
  {
    super(in, gnu.java.io.encode.EncoderCharset.oldName(charset.name()));
    decoder = charset.newDecoder().onMalformedInput(CodingErrorAction.REPLACE)
      .onUnmappableCharacter(CodingErrorAction.REPLACE);
    reader = in == null ? null : ChannelReader.forStream(in, decoder);
  }

  // One instance is used for all Strings
  public synchronized char[] convertToChars(byte[] buf, int offset, int len)
  {
    try
      {
        CharBuffer c = decoder.decode(ByteBuffer.wrap(buf, offset, len));
        char[] result = new char[c.remaining()];
        c.get(result);
        return result;
      }
    catch (java.nio.charset.CharacterCodingException e)
      {
        throw new Error(e.toString());
      }
  }

  public int charsInByteArray(byte[] buf, int offset, int len)
  {
    return convertToChars(buf, offset, len).length;
  }

  public char[] convertToChars(byte[] buf, int offset, int len, char[] cbuf, int cbuf_offset)
  {
    char[] c = convertToChars(buf, offset, len);
    System.arraycopy(c, 0, cbuf, cbuf_offset, c.length);
    return cbuf;
  }

  public int read() throws IOException
  {
    return reader.read();
  }

  public int read(char[] cbuf, int offset, int len) throws IOException
  {
    return reader.read(cbuf, offset, len);
  }

  public boolean ready() throws IOException
  {
    return reader.ready();
  }

  public void close() throws IOException
  {
    reader.close();
  }
}
