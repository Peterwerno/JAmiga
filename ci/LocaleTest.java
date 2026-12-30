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

import java.text.*;
import java.util.*;

/**
 * Dates, numbers, currencies, names and sorting in many languages. The output
 * must be that of ci/locale-expected.txt, which was compared with the JDK.
 * "LocaleTest system" shows what java has taken from the system.
 */
public class LocaleTest {
    static final String[] LOCALES = { "en_US", "en_GB", "de_DE", "de_AT", "de_CH", "fr_FR", "it_IT", "es_ES", "nl_NL", "pl_PL",
        "sv_SE", "da_DK", "no_NO", "fi_FI", "pt_BR", "cs_CZ", "hu_HU", "tr_TR", "ru_RU", "el_GR", "ja_JP" };
    static final String[] SORT = { "de", "Zebra \u00e4pfel Apfel \u00f6l Ofen \u00c4rger azur", "sv", "zebra \u00e5l \u00e4rta \u00f6l apa ost",
        "da", "zebra \u00e5l \u00e6re \u00f8l apa", "es", "nz \u00f1a na oz", "pl", "\u0142za lz ma \u0107ma cz d", "cs", "chyba cz hz ia \u010din da",
        "tr", "\u0131\u015f\u0131k hz iz ja \u00e7ay cz" };

    static void print(String s) {
        StringBuffer b = new StringBuffer();
        for(int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if(c < 127) b.append(c);
            else b.append('{').append(Integer.toHexString(c)).append('}');
        }
        System.out.println(b);
    }

    public static void main(String[] args) throws Exception {
        if(args.length > 0) {
            print(Locale.getDefault() + " " + month(Calendar.MARCH) + " " + NumberFormat.getInstance().format(1234.5));
            return;
        }
        TimeZone utc = TimeZone.getTimeZone("UTC");
        Date date = new Date(1078660800000L + 43500000L);
        for(int i = 0; i < LOCALES.length; i++) {
            Locale l = new Locale(LOCALES[i].substring(0, 2), LOCALES[i].substring(3));
            DateFormat day = DateFormat.getDateInstance(DateFormat.FULL, l), brief = DateFormat.getDateTimeInstance(DateFormat.SHORT, DateFormat.SHORT, l);
            day.setTimeZone(utc);
            brief.setTimeZone(utc);
            String text = day.format(date);
            print(l + ": " + text + " | " + brief.format(date) + " | " + NumberFormat.getInstance(l).format(-1234567.891) + " | "
                + NumberFormat.getCurrencyInstance(l).format(1234.5) + " | " + NumberFormat.getPercentInstance(l).format(0.5) + " | "
                + l.getDisplayLanguage(l) + " | " + l.getDisplayCountry(l) + " | " + Calendar.getInstance(l).getFirstDayOfWeek());
            if(!day.format(day.parse(text)).equals(text)) print("  wrong: " + day.format(day.parse(text)));
            double d = NumberFormat.getInstance(l).parse(NumberFormat.getInstance(l).format(-1234567.891)).doubleValue();
            if(d != -1234567.891) print("  wrong: " + d);
        }
        for(int i = 0; i < SORT.length; i += 2) {
            String[] words = split(SORT[i + 1]);
            Arrays.sort(words, Collator.getInstance(new Locale(SORT[i], "")));
            print(SORT[i] + ": " + Arrays.asList(words));
        }
        print("" + Currency.getInstance("JPY").getDefaultFractionDigits() + " " + Currency.getInstance(Locale.GERMANY).getSymbol(Locale.GERMANY));
        String[] languages = { "de", "pl", "nb", "ja" };
        for(int i = 0; i < languages.length; i++) {
            Locale.setDefault(new Locale(languages[i], ""));
            print(languages[i] + ": " + de.jamiga.io.Words.get("Cancel") + " " + de.jamiga.io.Words.get("Open") + " " + de.jamiga.io.Words.get("nothing"));
        }
    }

    static String month(int month) {
        return new DateFormatSymbols().getMonths()[month];
    }

    static String[] split(String s) {
        StringTokenizer t = new StringTokenizer(s);
        String[] all = new String[t.countTokens()];
        for(int i = 0; i < all.length; i++) all[i] = t.nextToken();
        return all;
    }
}
