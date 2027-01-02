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

package de.jamiga.prefs;

import java.io.BufferedInputStream;
import java.io.BufferedOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InterruptedIOException;
import java.io.OutputStream;
import java.util.Enumeration;
import java.util.HashMap;
import java.util.HashSet;
import java.util.Iterator;
import java.util.Map;
import java.util.Properties;
import java.util.prefs.BackingStoreException;

/**
 * A tree of preferences in one text file, SYS:Prefs/JAmiga/User.prefs (the
 * drawer Prefs/JAmiga in user.home). A file per node, as others do it, would
 * need names longer than the 30 characters of the FFS.
 *
 * The file is a properties file with the lines "/node/name=" for each node
 * and "/node/name//key=value" for its entries (a path never has "//").
 * It is read when a program asks for its preferences, and written by flush()
 * and when the program ends. Other programs may have changed it meanwhile:
 * so it is read again before, and only what was changed here is put in.
 */
final class Store
{
  /** About two seconds */
  private static final int TRIES = 25;

  private final File file;
  private final File temporary;
  /** Open while a program writes, also until the new file has its name */
  private final File busy;
  private Properties data;
  /** Not in the file yet: line to value, or to null if it is to go */
  private final HashMap changes = new HashMap();
  /** Nodes removed before these changes */
  private final HashSet removed = new HashSet();
  private boolean hooked;

  Store(String name)
  {
    String home = System.getProperty("user.home");
    File dir = new File(new File(home == null ? "" : home, "Prefs"), "JAmiga");
    file = new File(dir, name);
    temporary = new File(dir, name + ".new");
    busy = new File(dir, name + ".lock");
    try
      {
        data = read();
      }
    catch (IOException e)
      {
        data = new Properties();
      }
  }

  /** Another program can have the file just now: then once more */
  private Properties read() throws IOException
  {
    for (int attempt = 0; ; attempt++)
      try
        {
          return readOnce();
        }
      catch (IOException e)
        {
          if (attempt == TRIES)
            throw e;
          pause();
        }
  }

  private Properties readOnce() throws IOException
  {
    Properties p = new Properties();
    // The old file is away for a moment while another program writes
    File f = file.exists() || !temporary.exists() ? file : temporary;
    if (!f.exists())
      return p;
    InputStream in = new BufferedInputStream(new FileInputStream(f), 4096);
    try
      {
        p.load(in);
      }
    finally
      {
        in.close();
      }
    return p;
  }

  synchronized String get(String path, String key)
  {
    return data.getProperty(path + "//" + key);
  }

  /** @param value null removes the entry */
  synchronized void put(String path, String key, String value)
  {
    if (value == null)
      key.length();	// NullPointerException for null
    change(path + "//" + key, value);
  }

  private void change(String line, String value)
  {
    String old = data.getProperty(line);
    if (value == null ? old == null : value.equals(old))
      return;
    if (value == null)
      data.remove(line);
    else
      data.setProperty(line, value);
    changes.put(line, value);
    hook();
  }

  /** Tells if the node is a new one */
  synchronized boolean addNode(String path)
  {
    if (data.getProperty(path) != null)
      return false;
    change(path, "");
    return true;
  }

  synchronized void removeNode(String path)
  {
    remove(data, path);
    remove(changes, path);
    removed.add(path);
    hook();
  }

  private static void remove(Map map, String path)
  {
    String below = path + "/";
    Iterator i = map.keySet().iterator();
    while (i.hasNext())
      {
        String line = (String) i.next();
        if (line.startsWith(below) || line.equals(path))
          i.remove();
      }
  }

  synchronized String[] keys(String path)
  {
    String start = path + "//";
    HashSet found = new HashSet();
    Enumeration e = data.keys();
    while (e.hasMoreElements())
      {
        String line = (String) e.nextElement();
        if (line.startsWith(start))
          found.add(line.substring(start.length()));
      }
    return (String[]) found.toArray(new String[found.size()]);
  }

  synchronized String[] children(String path)
  {
    String start = path + "/";
    HashSet found = new HashSet();
    Enumeration e = data.keys();
    while (e.hasMoreElements())
      {
        String line = (String) e.nextElement();
        if (!line.startsWith(start))
          continue;
        int end = line.indexOf('/', start.length());
        String name = end < 0 ? line.substring(start.length()) : line.substring(start.length(), end);
        if (name.length() > 0)
          found.add(name);
      }
    return (String[]) found.toArray(new String[found.size()]);
  }

  /** Reads what other programs have written, and writes what is new here */
  synchronized void sync() throws BackingStoreException
  {
    if (!changes.isEmpty() || !removed.isEmpty())
      {
        write();
        return;
      }
    try
      {
        data = read();
      }
    catch (IOException e)
      {
        throw new BackingStoreException(e);
      }
  }

  synchronized void write() throws BackingStoreException
  {
    if (changes.isEmpty() && removed.isEmpty())
      return;
    try
      {
        file.getParentFile().mkdirs();
        OutputStream turn = lock();
        try
          {
            replace();
          }
        finally
          {
            turn.close();
          }
      }
    catch (IOException e)
      {
        throw new BackingStoreException(e);
      }
  }

  /** The new file. Nobody else writes meanwhile */
  private void replace() throws IOException
  {
    OutputStream out = new BufferedOutputStream(new FileOutputStream(temporary), 4096);
    boolean good = false;
    Properties p;
    try
      {
        p = file.exists() ? read() : new Properties();
        for (Iterator i = removed.iterator(); i.hasNext(); )
          remove(p, (String) i.next());
        for (Iterator i = changes.entrySet().iterator(); i.hasNext(); )
          {
            Map.Entry e = (Map.Entry) i.next();
            if (e.getValue() == null)
              p.remove(e.getKey());
            else
              p.put(e.getKey(), e.getValue());
          }
        store(p, out);
        good = true;
      }
    finally
      {
        out.close();
        if (!good)
          temporary.delete();
      }
    // (who reads the old file, without a lock, soon closes it)
    for (int attempt = 0; file.exists() && !file.delete() || !temporary.renameTo(file); attempt++)
      {
        if (attempt == TRIES)
          throw new IOException("cannot write " + file);
        pause();
      }
    data = p;
    changes.clear();
    removed.clear();
  }

  /**
   * As Properties.store(), but without the date: its classes take longer to
   * load than all of the rest (3 seconds on an A1200)
   */
  private static void store(Properties p, OutputStream out) throws IOException
  {
    StringBuffer b = new StringBuffer("#Preferences of Java programs (java.util.prefs)\n");
    for (Iterator i = p.entrySet().iterator(); i.hasNext(); )
      {
        Map.Entry e = (Map.Entry) i.next();
        escape((String) e.getKey(), true, b);
        b.append('=');
        escape((String) e.getValue(), false, b);
        b.append('\n');
        out.write(b.toString().getBytes("ISO-8859-1"));
        b.setLength(0);
      }
    // Without any entry there is still the first line
    out.write(b.toString().getBytes("ISO-8859-1"));
  }

  private static void escape(String s, boolean key, StringBuffer b)
  {
    for (int i = 0; i < s.length(); i++)
      {
        char c = s.charAt(i);
        if (c < ' ' || c > '~')
          {
            b.append("\\u");
            for (int shift = 12; shift >= 0; shift -= 4)
              b.append("0123456789abcdef".charAt(c >> shift & 15));
          }
        else
          {
            if (c == '\\' || c == '#' || c == '!' || c == '=' || c == ':' || c == ' ' && (key || i == 0))
              b.append('\\');
            b.append(c);
          }
      }
  }

  /**
   * AmigaDOS lets only one program write to a file: the others wait, for
   * up to ten seconds. The file stays when it is closed, so that a disk that
   * cannot be written is told from one that is busy: there is none there
   */
  private OutputStream lock() throws IOException
  {
    for (int attempt = 0; ; attempt++)
      try
        {
          return new FileOutputStream(busy);
        }
      catch (IOException e)
        {
          if (attempt == 5 * TRIES || attempt >= 2 && !busy.exists())
            throw e;
          pause();
        }
  }

  /** Not always the same time, so that two programs do not meet again and again */
  private static void pause() throws IOException
  {
    try
      {
        Thread.sleep(50 + (System.currentTimeMillis() & 63));
      }
    catch (InterruptedException e)
      {
        Thread.currentThread().interrupt();
        throw new InterruptedIOException();
      }
  }

  /** Programs seldom call flush(): the end of the program does it */
  private void hook()
  {
    if (hooked)
      return;
    hooked = true;
    try
      {
        Runtime.getRuntime().addShutdownHook(new Thread("Preferences")
          {
            public void run()
            {
              try
                {
                  write();
                }
              catch (BackingStoreException e)
                {
                  System.err.println("Preferences not saved: " + e.getMessage());
                }
            }
          });
      }
    catch (IllegalStateException e)
      {
        // The program is at its end already: only flush() helps
      }
  }
}
