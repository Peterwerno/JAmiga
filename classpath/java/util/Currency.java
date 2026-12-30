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

package java.util;

import gnu.java.locale.LocaleData;
import java.io.Serializable;

/**
 * A currency. That of GNU Classpath 0.12 knew only the currencies of its three
 * languages, and for Germany the mark.
 */
public final class Currency implements Serializable
{
  private static final long serialVersionUID = -158308464356906721L;

  private static final HashMap cache = new HashMap();

  /** The name is fixed by the serialization spec */
  private final String currencyCode;

  private Currency(String code)
  {
    currencyCode = code;
  }

  public static Currency getInstance(String currencyCode)
  {
    synchronized (cache)
      {
        Currency c = (Currency) cache.get(currencyCode);
        if (c == null)
          {
            if (! LocaleData.isCurrency(currencyCode))
              throw new IllegalArgumentException(currencyCode);
            c = new Currency(currencyCode);
            cache.put(currencyCode, c);
          }
        return c;
      }
  }

  /** The currency of a country, null if it has none */
  public static Currency getInstance(Locale locale)
  {
    String country = locale.getCountry();
    if (country.length() != 2)
      throw new IllegalArgumentException("no country: " + locale);
    String code = LocaleData.currency(country);
    if (code == null && ! country.equals("AQ"))
      throw new IllegalArgumentException("unknown country: " + locale);
    return code == null ? null : getInstance(code);
  }

  public String getCurrencyCode()
  {
    return currencyCode;
  }

  public String getSymbol()
  {
    return getSymbol(Locale.getDefault());
  }

  public String getSymbol(Locale locale)
  {
    return LocaleData.symbol(currencyCode, locale);
  }

  public int getDefaultFractionDigits()
  {
    return LocaleData.fractionDigits(currencyCode);
  }

  public String toString()
  {
    return currencyCode;
  }

  private Object readResolve()
  {
    return getInstance(currencyCode);
  }
}
