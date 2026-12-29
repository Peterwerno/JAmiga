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

package de.jamiga.sound;

import java.io.BufferedReader;
import java.io.IOException;
import java.io.InputStreamReader;

import java.net.URL;

import java.util.ArrayList;
import java.util.Enumeration;
import java.util.Iterator;

/**
 * The providers of a kind: first JAmiga's own, then those that the program
 * brings (META-INF/services in its JAR), which are searched for only if they
 * are needed. (ServiceFactory of GNU Classpath would load java.util.logging.)
 */
public final class Providers implements Iterator
{
  private final Class kind;
  private Object own;
  private Iterator others;

  private Providers(Class kind, Object own)
  {
    this.kind = kind;
    this.own = own;
  }

  /** The names are those of the classes in javax.sound.sampled.spi and javax.sound.midi.spi */
  public static Iterator of(Class kind)
  {
    String name = kind.getName();
    name = name.substring(name.lastIndexOf('.') + 1);
    Object own = null;
    if (name.equals("AudioFileReader"))
      own = new SoundFileReader();
    else if (name.equals("AudioFileWriter"))
      own = new SoundFileWriter();
    else if (name.equals("FormatConversionProvider"))
      own = new Converter();
    else if (name.equals("MidiFileReader"))
      own = new MidiFile();
    else if (name.equals("MidiFileWriter"))
      own = new gnu.javax.sound.midi.file.MidiFileWriter();
    else if (name.equals("MidiDeviceProvider"))
      own = new MidiProvider();
    return new Providers(kind, own);
  }

  /** Those that the program brings */
  public static ArrayList search(Class kind)
  {
    ArrayList result = new ArrayList();
    try
      {
        ClassLoader loader = Thread.currentThread().getContextClassLoader();
        if (loader == null)
          loader = ClassLoader.getSystemClassLoader();
        for (Enumeration e = loader.getResources("META-INF/services/" + kind.getName()); e.hasMoreElements();)
          {
            BufferedReader in = new BufferedReader(new InputStreamReader(((URL) e.nextElement()).openStream(), "UTF-8"));
            try
              {
                String line;
                while ((line = in.readLine()) != null)
                  {
                    int comment = line.indexOf('#');
                    if (comment >= 0)
                      line = line.substring(0, comment);
                    line = line.trim();
                    if (line.length() > 0)
                      add(result, kind, line, loader);
                  }
              }
            finally
              {
                in.close();
              }
          }
      }
    catch (IOException e)
      {
        // Then there are only those that were found until now
      }
    return result;
  }

  /** A provider that does not work here must not stop the others */
  private static void add(ArrayList result, Class kind, String name, ClassLoader loader)
  {
    try
      {
        Object provider = Class.forName(name, true, loader).newInstance();
        if (kind.isInstance(provider))
          result.add(provider);
      }
    catch (Exception e)
      {
      }
    catch (LinkageError e)
      {
      }
  }

  public boolean hasNext()
  {
    if (own != null)
      return true;
    if (others == null)
      others = search(kind).iterator();
    return others.hasNext();
  }

  public Object next()
  {
    if (! hasNext())
      throw new java.util.NoSuchElementException();
    Object next = own;
    own = null;
    return next != null ? next : others.next();
  }

  public void remove()
  {
    throw new UnsupportedOperationException();
  }
}
