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


package java.text;

/**
 * The collator of Collator.getInstance(): the order of a dictionary, for
 * languages written with Latin letters. First the letters count, then the
 * accents, then lower before upper case. Spaces and hyphens count only if all
 * else is equal, as in the JDK. Some languages have letters of their own that
 * follow another one ("\u00e5" after "z" in Swedish): these are in OWN.
 */
final class DictionaryCollator extends Collator
{
  /** The order of the marks, digits and letters. Spaces and hyphens are not listed. */
  private static final String ORDER =
    "_\u00af,;:!\u00a1?\u00bf/.\u00b4`^\u00a8~\u00b7\u00b8'\"\u00ab\u00bb()[]{}\u00a7\u00b6\u00a9\u00ae@\u00a4\u00a2$\u20ac\u00a3\u00a5"
    + "*\\&#%+\u00b1\u00f7\u00d7<=>\u00ac|\u00a6\u00b0\u00b50123456789\u00bc\u00bd\u00beabcdefghijklmnopqrstuvwxyz";

  /** The letters from 0xc0 to 0x17f without their accents */
  private static final String BASE =
    "aaaaaaaceeeeiiiidnooooo*ouuuuytsaaaaaaaceeeeiiiidnooooo*ouuuuyty"
    + "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkkllllllllllnnnnnnnnnoooooooorrrrrrssssssss"
    + "ttttttuuuuuuuuuuuuwwyyyzzzzzzs";

  /** Their accents, a is none */
  private static final String ACCENT =
    "cbejhgomcbehcbehojcbejhaocbehboocbejhgomcbehcbehojcbejhaocbehboh"
    + "llddnnbbeekkffffoollddkknnffeeddkkmmeeoojjllddnnkoooeemmobbmmffoooobbmmffooollddiioobbmmffbbeemmff"
    + "mmffoojjllddggiinneeeehbbkkffo";

  /** The same accents as characters of their own, from 0x300 */
  private static final String COMBINING = "cbejl?dkh?gif";

  /**
   * Languages, and behind each letter those that follow it there as letters of
   * their own; '=' before one with the same place, '*' for "ch"
   */
  private static final String[] OWN =
  {
    "sv fi", "z\u00e5\u00e4\u00f6=\u00f8",
    "da no nb nn", "z\u00e6=\u00e4\u00f8=\u00f6\u00e5",
    "es gl", "n\u00f1",
    "pl", "a\u0105 c\u0107 e\u0119 l\u0142 n\u0144 o\u00f3 s\u015b z\u017a\u017c",
    "cs", "c\u010d h* r\u0159 s\u0161 z\u017e",
    "sk", "a\u00e4 c\u010d h* o\u00f4 s\u0161 z\u017e",
    "hr bs sr sh sl", "c\u010d\u0107 d\u0111 s\u0161 z\u017e",
    "hu", "o\u00f6=\u0151 u\u00fc=\u0171",
    "tr az", "c\u00e7 g\u011f h\u0131 o\u00f6 s\u015f u\u00fc",
    "ro mo", "a\u0103\u00e2 i\u00ee s\u0219=\u015f t\u021b=\u0163",
    "lv", "c\u010d g\u0123 k\u0137 l\u013c n\u0146 s\u0161 z\u017e",
    "lt", "c\u010d s\u0161 z\u017e",
    "et", "s\u0161 w\u00f5\u00e4\u00f6\u00fc",
    "sq", "c\u00e7 e\u00eb",
    "is", "a\u00e1 d\u00f0 e\u00e9 i\u00ed o\u00f3 u\u00fa y\u00fd z\u00fe\u00e6\u00f6"
  };

  /** Between two places of ORDER there is room for the letters of OWN */
  private static final int STEP = 8;

  /** The letters of this language, their places and accents, null for none */
  private transient String letters;
  private transient int[] numbers;
  private transient boolean hasCh;

  /** The place of the characters below 0x100 in ORDER, 0 for the others */
  private static final char[] PLACE = new char[256];

  static
  {
    for (int i = 0; i < ORDER.length(); i++)
      if (ORDER.charAt(i) < 256)
        PLACE[ORDER.charAt(i)] = (char) ((i + 1) * STEP);
  }

  DictionaryCollator(String language)
  {
    setDecomposition(NO_DECOMPOSITION);
    for (int i = 0; i < OWN.length && language.length() == 2; i += 2)
      if (OWN[i].indexOf(language) >= 0)
        {
          String own = OWN[i + 1];
          StringBuffer b = new StringBuffer();
          numbers = new int[own.length()];
          int place = 0;
          for (int k = 0; k < own.length(); k++)
            {
              char c = own.charAt(k);
              if (c == ' ')
                place = 0;
              else if (place == 0)
                place = PLACE[c] << 16;
              else if (c == '*')
                hasCh = true;
              else if (c == '=')
                {
                  numbers[b.length()] = place | 0x100;
                  b.append(own.charAt(++k));
                }
              else
                {
                  place += 0x10000;
                  numbers[b.length()] = place;
                  b.append(c);
                }
            }
          letters = b.toString();
        }
  }

  /**
   * One number for each letter: its place, and in the low bytes the accent and
   * the case. The place is 0 for what counts only if all else is equal.
   */
  private int[] elements(String s)
  {
    int length = s.length(), n = 0;
    int[] e = new int[length * 2 + 1];
    for (int i = 0; i < length; i++)
      {
        char c = s.charAt(i);
        int upper = 0;
        if (c < 0x80)
          {
            if (c >= 'A' && c <= 'Z')
              {
                c += 32;
                upper = 1;
              }
            if (c == 'h' && hasCh && i > 0 && (s.charAt(i - 1) | 32) == 'c')
              e[n - 1] = PLACE['h'] + 1 << 16 | e[n - 1] & 0xff;
            else if (PLACE[c] != 0)
              e[n++] = PLACE[c] << 16 | upper;
            else if (c == '-')
              e[n++] = 0x4000;
            else if (c == ' ' || c >= '\t' && c <= '\r')
              e[n++] = 0x100;
            // Other control characters do not count
            continue;
          }
        if (letters != null)
          {
            char lower = Character.toLowerCase(c);
            int k = letters.indexOf(lower);
            if (k >= 0)
              {
                e[n++] = numbers[k] | (lower != c ? 1 : 0);
                continue;
              }
          }
        if (c >= 0xc0 && c < 0x180)
          {
            if (c == 0xd7 || c == 0xf7)
              {
                e[n++] = PLACE[c] << 16;
                continue;
              }
            upper = Character.isUpperCase(c) ? 1 : 0;
            char second = 0;
            if (c == 0xdf)
              second = 's';
            else if (c == 0xc6 || c == 0xe6 || c == 0x152 || c == 0x153)
              second = 'e';
            else if (c == 0xde || c == 0xfe)
              second = 'h';
            char b = BASE.charAt(c - 0xc0);
            if (second != 0)
              {
                e[n++] = PLACE[b] << 16 | upper + 2;
                e[n++] = PLACE[second] << 16 | 1;
              }
            else
              e[n++] = PLACE[b] << 16 | (ACCENT.charAt(c - 0xc0) - 'a') << 8 | upper;
            continue;
          }
        if (c >= 0x300 && c < 0x370)
          {
            int accent = c == 0x327 ? 'm' : c == 0x328 ? 'n' : c - 0x300 < COMBINING.length() ? COMBINING.charAt(c - 0x300) : 'p';
            // On the letter before it, as if they were one character
            if (n > 0 && (e[n - 1] & 0xff00) == 0)
              e[n - 1] |= accent - 'a' << 8;
            else
              e[n++] = accent - 'a' << 8;
            continue;
          }
        if (c < 0x100 && PLACE[c] != 0)
          e[n++] = PLACE[c] << 16;
        else if (c == 0x20ac)
          e[n++] = (ORDER.indexOf(c) + 1) * STEP << 16;
        else if (c == 0xa0)
          e[n++] = 0x200;
        else if (c == 0xad || c >= 0x2010 && c <= 0x2015)
          e[n++] = 0x4100;
        else if (c >= 0x80 && c < 0xa0)
          continue;
        else
          {
            char lower = Character.toLowerCase(c);
            e[n++] = 0x7fff0000;
            e[n++] = (lower >> 1) + 1 << 16 | (lower & 1) << 8 | (lower != c ? 1 : 0);
          }
      }
    e[n] = -1;
    return e;
  }

  public int compare(String source, String target)
  {
    if (source.equals(target))
      return 0;
    int[] a = elements(source), b = elements(target);
    int i = 0, j = 0, d;
    do
      {
        while (a[i] >= 0 && a[i] < 0x10000)
          i++;
        while (b[j] >= 0 && b[j] < 0x10000)
          j++;
        d = (a[i] >> 16) - (b[j] >> 16);
        if (d != 0)
          return d < 0 ? -1 : 1;
      }
    while (a[i++] != -1 & b[j++] != -1);
    if (getStrength() == PRIMARY)
      return 0;
    for (i = 0; a[i] != -1 && b[i] != -1; i++)
      {
        d = (a[i] & 0xff00) - (b[i] & 0xff00);
        if (d != 0)
          return d < 0 ? -1 : 1;
      }
    if (a[i] != b[i])
      return a[i] == -1 ? -1 : 1;
    if (getStrength() == SECONDARY)
      return 0;
    for (i = 0; a[i] != -1; i++)
      {
        d = (a[i] & 0xff) - (b[i] & 0xff);
        if (d != 0)
          return d < 0 ? -1 : 1;
      }
    if (getStrength() == TERTIARY)
      return 0;
    return source.compareTo(target) < 0 ? -1 : 1;
  }

  /** The key has the places, then the accents, then the cases, then the text itself */
  public CollationKey getCollationKey(String source)
  {
    if (source == null)
      return null;
    int[] e = elements(source);
    int n = 0, size = 0, strength = getStrength();
    while (e[n] != -1)
      n++;
    byte[] key = new byte[n * 4 + 5 + (strength == IDENTICAL ? source.length() * 2 : 0)];
    for (int i = 0; i < n; i++)
      if (e[i] >= 0x10000)
        {
          key[size++] = (byte) (e[i] >> 24);
          key[size++] = (byte) (e[i] >> 16);
        }
    size += 2;
    if (strength != PRIMARY)
      {
        for (int i = 0; i < n; i++)
          key[size++] = (byte) ((e[i] >> 8) + 1);
        size++;
      }
    if (strength == TERTIARY || strength == IDENTICAL)
      {
        for (int i = 0; i < n; i++)
          key[size++] = (byte) (e[i] + 1);
        size++;
      }
    if (strength == IDENTICAL)
      for (int i = 0; i < source.length(); i++)
        {
          key[size++] = (byte) (source.charAt(i) >> 8);
          key[size++] = (byte) source.charAt(i);
        }
    byte[] result = new byte[size];
    System.arraycopy(key, 0, result, 0, size);
    return new CollationKey(this, source, result);
  }

  public boolean equals(Object o)
  {
    String own = o instanceof DictionaryCollator ? ((DictionaryCollator) o).letters : "";
    return (own == letters || own != null && own.equals(letters)) && o instanceof DictionaryCollator && super.equals(o);
  }

  public int hashCode()
  {
    return getStrength() + 1;
  }
}
