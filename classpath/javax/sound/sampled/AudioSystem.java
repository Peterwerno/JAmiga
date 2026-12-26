/*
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
 */

package javax.sound.sampled;

import de.jamiga.sound.AmigaMixer;
import de.jamiga.sound.Providers;

import java.io.File;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;

import java.net.URL;

import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collection;
import java.util.HashSet;
import java.util.Iterator;

import javax.sound.sampled.spi.AudioFileReader;
import javax.sound.sampled.spi.AudioFileWriter;
import javax.sound.sampled.spi.FormatConversionProvider;
import javax.sound.sampled.spi.MixerProvider;

/**
 * The entry to all sounds. JAmiga's own parts are in de.jamiga.sound; a
 * program can bring more file formats and conversions as usual.
 */
public class AudioSystem
{
  public static final int NOT_SPECIFIED = -1;

  private AudioSystem()
  {
  }

  private static Iterator readers()
  {
    return Providers.of(AudioFileReader.class);
  }

  private static Iterator writers()
  {
    return Providers.of(AudioFileWriter.class);
  }

  private static Iterator converters()
  {
    return Providers.of(FormatConversionProvider.class);
  }

  // ----- mixers and lines -----

  private static ArrayList mixers()
  {
    ArrayList result = new ArrayList();
    result.add(AmigaMixer.get());
    for (Iterator i = Providers.of(MixerProvider.class); i.hasNext();)
      {
        MixerProvider p = (MixerProvider) i.next();
        Mixer.Info[] infos = p.getMixerInfo();
        for (int j = 0; j < infos.length; j++)
          result.add(p.getMixer(infos[j]));
      }
    return result;
  }

  public static Mixer.Info[] getMixerInfo()
  {
    ArrayList m = mixers();
    Mixer.Info[] result = new Mixer.Info[m.size()];
    for (int i = 0; i < result.length; i++)
      result[i] = ((Mixer) m.get(i)).getMixerInfo();
    return result;
  }

  /** null: the default mixer */
  public static Mixer getMixer(Mixer.Info info)
  {
    if (info == null || info == AmigaMixer.get().getMixerInfo())
      return AmigaMixer.get();
    for (Iterator i = mixers().iterator(); i.hasNext();)
      {
        Mixer m = (Mixer) i.next();
        if (info.equals(m.getMixerInfo()))
          return m;
      }
    throw new IllegalArgumentException("Mixer not supported: " + info);
  }

  public static Line.Info[] getSourceLineInfo(Line.Info info)
  {
    ArrayList result = new ArrayList();
    for (Iterator i = mixers().iterator(); i.hasNext();)
      result.addAll(Arrays.asList(((Mixer) i.next()).getSourceLineInfo(info)));
    return (Line.Info[]) result.toArray(new Line.Info[result.size()]);
  }

  public static Line.Info[] getTargetLineInfo(Line.Info info)
  {
    ArrayList result = new ArrayList();
    for (Iterator i = mixers().iterator(); i.hasNext();)
      result.addAll(Arrays.asList(((Mixer) i.next()).getTargetLineInfo(info)));
    return (Line.Info[]) result.toArray(new Line.Info[result.size()]);
  }

  private static Mixer mixerFor(Line.Info info)
  {
    // (without a search for others)
    if (AmigaMixer.get().isLineSupported(info))
      return AmigaMixer.get();
    for (Iterator i = mixers().iterator(); i.hasNext();)
      {
        Mixer m = (Mixer) i.next();
        if (m.isLineSupported(info))
          return m;
      }
    return null;
  }

  public static boolean isLineSupported(Line.Info info)
  {
    return mixerFor(info) != null;
  }

  public static Line getLine(Line.Info info) throws LineUnavailableException
  {
    Mixer m = mixerFor(info);
    if (m == null)
      throw new IllegalArgumentException("No line matching " + info + " is supported.");
    return m.getLine(info);
  }

  public static Clip getClip() throws LineUnavailableException
  {
    return (Clip) getLine(new Line.Info(Clip.class));
  }

  public static Clip getClip(Mixer.Info info) throws LineUnavailableException
  {
    return (Clip) getMixer(info).getLine(new Line.Info(Clip.class));
  }

  public static SourceDataLine getSourceDataLine(AudioFormat format) throws LineUnavailableException
  {
    return (SourceDataLine) getLine(new DataLine.Info(SourceDataLine.class, format));
  }

  public static SourceDataLine getSourceDataLine(AudioFormat format, Mixer.Info info)
    throws LineUnavailableException
  {
    return (SourceDataLine) getMixer(info).getLine(new DataLine.Info(SourceDataLine.class, format));
  }

  public static TargetDataLine getTargetDataLine(AudioFormat format) throws LineUnavailableException
  {
    return (TargetDataLine) getLine(new DataLine.Info(TargetDataLine.class, format));
  }

  public static TargetDataLine getTargetDataLine(AudioFormat format, Mixer.Info info)
    throws LineUnavailableException
  {
    return (TargetDataLine) getMixer(info).getLine(new DataLine.Info(TargetDataLine.class, format));
  }

  // ----- conversions -----

  private static AudioFormat.Encoding[] encodings(Collection c)
  {
    return (AudioFormat.Encoding[]) c.toArray(new AudioFormat.Encoding[c.size()]);
  }

  public static AudioFormat.Encoding[] getTargetEncodings(AudioFormat.Encoding source)
  {
    HashSet result = new HashSet();
    for (Iterator i = converters(); i.hasNext();)
      {
        FormatConversionProvider p = (FormatConversionProvider) i.next();
        if (p.isSourceEncodingSupported(source))
          result.addAll(Arrays.asList(p.getTargetEncodings()));
      }
    return encodings(result);
  }

  public static AudioFormat.Encoding[] getTargetEncodings(AudioFormat source)
  {
    HashSet result = new HashSet();
    for (Iterator i = converters(); i.hasNext();)
      result.addAll(Arrays.asList(((FormatConversionProvider) i.next()).getTargetEncodings(source)));
    return encodings(result);
  }

  public static AudioFormat[] getTargetFormats(AudioFormat.Encoding target, AudioFormat source)
  {
    ArrayList result = new ArrayList();
    for (Iterator i = converters(); i.hasNext();)
      result.addAll(Arrays.asList(((FormatConversionProvider) i.next()).getTargetFormats(target, source)));
    return (AudioFormat[]) result.toArray(new AudioFormat[result.size()]);
  }

  public static boolean isConversionSupported(AudioFormat.Encoding target, AudioFormat source)
  {
    for (Iterator i = converters(); i.hasNext();)
      if (((FormatConversionProvider) i.next()).isConversionSupported(target, source))
        return true;
    return false;
  }

  public static boolean isConversionSupported(AudioFormat target, AudioFormat source)
  {
    for (Iterator i = converters(); i.hasNext();)
      if (((FormatConversionProvider) i.next()).isConversionSupported(target, source))
        return true;
    return false;
  }

  public static AudioInputStream getAudioInputStream(AudioFormat.Encoding target, AudioInputStream source)
  {
    if (source.getFormat().getEncoding().equals(target))
      return source;
    for (Iterator i = converters(); i.hasNext();)
      {
        FormatConversionProvider p = (FormatConversionProvider) i.next();
        if (p.isConversionSupported(target, source.getFormat()))
          return p.getAudioInputStream(target, source);
      }
    throw new IllegalArgumentException("Unsupported conversion: " + target + " from " + source.getFormat());
  }

  public static AudioInputStream getAudioInputStream(AudioFormat target, AudioInputStream source)
  {
    if (source.getFormat().matches(target))
      return source;
    for (Iterator i = converters(); i.hasNext();)
      {
        FormatConversionProvider p = (FormatConversionProvider) i.next();
        if (p.isConversionSupported(target, source.getFormat()))
          return p.getAudioInputStream(target, source);
      }
    throw new IllegalArgumentException("Unsupported conversion: " + target + " from " + source.getFormat());
  }

  // ----- files -----

  public static AudioFileFormat getAudioFileFormat(InputStream in)
    throws UnsupportedAudioFileException, IOException
  {
    for (Iterator i = readers(); i.hasNext();)
      try
        {
          return ((AudioFileReader) i.next()).getAudioFileFormat(in);
        }
      catch (UnsupportedAudioFileException e)
        {
        }
    throw new UnsupportedAudioFileException("file is not a supported file type");
  }

  public static AudioFileFormat getAudioFileFormat(URL url) throws UnsupportedAudioFileException, IOException
  {
    for (Iterator i = readers(); i.hasNext();)
      try
        {
          return ((AudioFileReader) i.next()).getAudioFileFormat(url);
        }
      catch (UnsupportedAudioFileException e)
        {
        }
    throw new UnsupportedAudioFileException("file is not a supported file type");
  }

  public static AudioFileFormat getAudioFileFormat(File file) throws UnsupportedAudioFileException, IOException
  {
    for (Iterator i = readers(); i.hasNext();)
      try
        {
          return ((AudioFileReader) i.next()).getAudioFileFormat(file);
        }
      catch (UnsupportedAudioFileException e)
        {
        }
    throw new UnsupportedAudioFileException("file is not a supported file type");
  }

  public static AudioInputStream getAudioInputStream(InputStream in)
    throws UnsupportedAudioFileException, IOException
  {
    for (Iterator i = readers(); i.hasNext();)
      try
        {
          return ((AudioFileReader) i.next()).getAudioInputStream(in);
        }
      catch (UnsupportedAudioFileException e)
        {
        }
    throw new UnsupportedAudioFileException("could not get audio input stream from input stream");
  }

  public static AudioInputStream getAudioInputStream(URL url) throws UnsupportedAudioFileException, IOException
  {
    for (Iterator i = readers(); i.hasNext();)
      try
        {
          return ((AudioFileReader) i.next()).getAudioInputStream(url);
        }
      catch (UnsupportedAudioFileException e)
        {
        }
    throw new UnsupportedAudioFileException("could not get audio input stream from input URL");
  }

  public static AudioInputStream getAudioInputStream(File file) throws UnsupportedAudioFileException, IOException
  {
    for (Iterator i = readers(); i.hasNext();)
      try
        {
          return ((AudioFileReader) i.next()).getAudioInputStream(file);
        }
      catch (UnsupportedAudioFileException e)
        {
        }
    throw new UnsupportedAudioFileException("could not get audio input stream from input file");
  }

  private static AudioFileFormat.Type[] types(Collection c)
  {
    return (AudioFileFormat.Type[]) c.toArray(new AudioFileFormat.Type[c.size()]);
  }

  public static AudioFileFormat.Type[] getAudioFileTypes()
  {
    HashSet result = new HashSet();
    for (Iterator i = writers(); i.hasNext();)
      result.addAll(Arrays.asList(((AudioFileWriter) i.next()).getAudioFileTypes()));
    return types(result);
  }

  public static AudioFileFormat.Type[] getAudioFileTypes(AudioInputStream in)
  {
    HashSet result = new HashSet();
    for (Iterator i = writers(); i.hasNext();)
      result.addAll(Arrays.asList(((AudioFileWriter) i.next()).getAudioFileTypes(in)));
    return types(result);
  }

  public static boolean isFileTypeSupported(AudioFileFormat.Type type)
  {
    for (Iterator i = writers(); i.hasNext();)
      if (((AudioFileWriter) i.next()).isFileTypeSupported(type))
        return true;
    return false;
  }

  public static boolean isFileTypeSupported(AudioFileFormat.Type type, AudioInputStream in)
  {
    return writer(type, in) != null;
  }

  private static AudioFileWriter writer(AudioFileFormat.Type type, AudioInputStream in)
  {
    for (Iterator i = writers(); i.hasNext();)
      {
        AudioFileWriter w = (AudioFileWriter) i.next();
        if (w.isFileTypeSupported(type, in))
          return w;
      }
    return null;
  }

  public static int write(AudioInputStream in, AudioFileFormat.Type type, OutputStream out) throws IOException
  {
    AudioFileWriter w = writer(type, in);
    if (w == null)
      throw new IllegalArgumentException("could not write audio file: file type not supported: " + type);
    return w.write(in, type, out);
  }

  public static int write(AudioInputStream in, AudioFileFormat.Type type, File out) throws IOException
  {
    AudioFileWriter w = writer(type, in);
    if (w == null)
      throw new IllegalArgumentException("could not write audio file: file type not supported: " + type);
    return w.write(in, type, out);
  }
}
