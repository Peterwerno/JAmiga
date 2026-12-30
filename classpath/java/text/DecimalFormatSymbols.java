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

import gnu.java.locale.LocaleData;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.Serializable;
import java.util.Currency;
import java.util.Locale;

/** The characters in numbers, for java.text.DecimalFormat */
public final class DecimalFormatSymbols implements Cloneable, Serializable
{
  private static final long serialVersionUID = 5772796243397350300L;

  // These names are fixed by the serialization spec.
  private char zeroDigit = '0';
  private char groupingSeparator;
  private char decimalSeparator;
  private char perMill = '\u2030';
  private char percent = '%';
  private char digit = '#';
  private char patternSeparator = ';';
  private String infinity = "\u221e";
  private String NaN = "\ufffd";
  private char minusSign = '-';
  private String currencySymbol;
  private String intlCurrencySymbol;
  private char monetarySeparator;
  private char exponential = 'E';
  private Locale locale;
  private int serialVersionOnStream = 2;

  private transient Currency currency;

  public DecimalFormatSymbols()
  {
    this(Locale.getDefault());
  }

  public DecimalFormatSymbols(Locale locale)
  {
    this.locale = locale;
    LocaleData data = LocaleData.get(locale);
    decimalSeparator = monetarySeparator = data.getString("decimal").charAt(0);
    groupingSeparator = data.getString("group").charAt(0);
    String code = LocaleData.currency(locale.getCountry());
    if (code == null)
      {
        intlCurrencySymbol = "XXX";
        currencySymbol = "\u00a4";
      }
    else
      {
        intlCurrencySymbol = code;
        currencySymbol = LocaleData.symbol(code, locale);
      }
  }

  public char getZeroDigit()
  {
    return zeroDigit;
  }

  public void setZeroDigit(char c)
  {
    zeroDigit = c;
  }

  public char getGroupingSeparator()
  {
    return groupingSeparator;
  }

  public void setGroupingSeparator(char c)
  {
    groupingSeparator = c;
  }

  public char getDecimalSeparator()
  {
    return decimalSeparator;
  }

  public void setDecimalSeparator(char c)
  {
    decimalSeparator = c;
  }

  public char getPerMill()
  {
    return perMill;
  }

  public void setPerMill(char c)
  {
    perMill = c;
  }

  public char getPercent()
  {
    return percent;
  }

  public void setPercent(char c)
  {
    percent = c;
  }

  public char getDigit()
  {
    return digit;
  }

  public void setDigit(char c)
  {
    digit = c;
  }

  public char getPatternSeparator()
  {
    return patternSeparator;
  }

  public void setPatternSeparator(char c)
  {
    patternSeparator = c;
  }

  public String getInfinity()
  {
    return infinity;
  }

  public void setInfinity(String s)
  {
    infinity = s;
  }

  public String getNaN()
  {
    return NaN;
  }

  public void setNaN(String s)
  {
    NaN = s;
  }

  public char getMinusSign()
  {
    return minusSign;
  }

  public void setMinusSign(char c)
  {
    minusSign = c;
  }

  public char getMonetaryDecimalSeparator()
  {
    return monetarySeparator;
  }

  public void setMonetaryDecimalSeparator(char c)
  {
    monetarySeparator = c;
  }

  char getExponential()
  {
    return exponential;
  }

  public String getCurrencySymbol()
  {
    return currencySymbol;
  }

  public void setCurrencySymbol(String s)
  {
    currencySymbol = s;
  }

  public String getInternationalCurrencySymbol()
  {
    return intlCurrencySymbol;
  }

  /** The code of a currency also sets the currency and its symbol */
  public void setInternationalCurrencySymbol(String code)
  {
    intlCurrencySymbol = code;
    currency = null;
    if (code != null && LocaleData.isCurrency(code))
      setCurrency(Currency.getInstance(code));
  }

  public Currency getCurrency()
  {
    if (currency == null && intlCurrencySymbol != null && LocaleData.isCurrency(intlCurrencySymbol))
      currency = Currency.getInstance(intlCurrencySymbol);
    return currency;
  }

  public void setCurrency(Currency currency)
  {
    if (currency == null)
      throw new NullPointerException();
    this.currency = currency;
    intlCurrencySymbol = currency.getCurrencyCode();
    currencySymbol = currency.getSymbol(locale);
  }

  public Object clone()
  {
    try
      {
        return super.clone();
      }
    catch (CloneNotSupportedException e)
      {
        return null;
      }
  }

  private static boolean same(String a, String b)
  {
    return a == null ? b == null : a.equals(b);
  }

  public boolean equals(Object o)
  {
    if (! (o instanceof DecimalFormatSymbols))
      return false;
    DecimalFormatSymbols s = (DecimalFormatSymbols) o;
    return zeroDigit == s.zeroDigit && groupingSeparator == s.groupingSeparator
      && decimalSeparator == s.decimalSeparator && perMill == s.perMill && percent == s.percent
      && digit == s.digit && patternSeparator == s.patternSeparator && minusSign == s.minusSign
      && monetarySeparator == s.monetarySeparator && exponential == s.exponential
      && same(infinity, s.infinity) && same(NaN, s.NaN)
      && same(currencySymbol, s.currencySymbol) && same(intlCurrencySymbol, s.intlCurrencySymbol);
  }

  public int hashCode()
  {
    return (zeroDigit * 37 + groupingSeparator) * 37 + decimalSeparator;
  }

  private void readObject(ObjectInputStream stream) throws IOException, ClassNotFoundException
  {
    stream.defaultReadObject();
    if (serialVersionOnStream < 1)
      {
        monetarySeparator = decimalSeparator;
        exponential = 'E';
      }
    if (serialVersionOnStream < 2 || locale == null)
      locale = Locale.getDefault();
    serialVersionOnStream = 2;
  }
}
