#!/usr/bin/env python3
"""
Languages and countries: python3 ci/i18n.py <classpath-0.12>

Changes the sources of GNU Classpath 0.12 so that they take months, formats,
currencies and names from the own files (classpath/gnu/java/locale), not from
ResourceBundles. Called by ci/classpath.sh. See docs/BUILDING.md, "Languages".
"""
import os, re, sys

CP = sys.argv[1]

def read(name):
    return open(CP + '/' + name, encoding='latin-1').read()

def write(name, text):
    open(CP + '/' + name, 'w', encoding='latin-1').write(text)

def patch(name, pairs):
    s = read(name)
    for old, new in pairs:
        assert s.count(old) == 1, (name, s.count(old), old)
        s = s.replace(old, new)
    write(name, s)

def body(name, head, new):
    """Replace the body of the method whose declaration contains head"""
    s = read(name)
    assert s.count(head) == 1, (name, s.count(head), head)
    i = s.index('\n  {\n', s.index(head)) + 5
    j = s.index('\n  }\n', i) + 1
    write(name, s[:i] + new + s[j:])

AVAILABLE = '    return gnu.java.locale.LocaleData.getAvailableLocales();\n'

# The own ones
for name in ('java/text/DecimalFormat', 'java/text/DecimalFormatSymbols', 'java/text/DateFormatSymbols',
             'java/text/SimpleDateFormat', 'java/util/Currency'):
    os.remove(CP + '/' + name + '.java')

# java.text.NumberFormat
name = 'java/text/NumberFormat.java'
body(name, 'Locale[] getAvailableLocales', AVAILABLE)
body(name, 'NumberFormat computeInstance(', '''    // The pattern of a country may be a different one
    return new DecimalFormat(gnu.java.locale.LocaleData.get(loc).getString(resource), new DecimalFormatSymbols(loc));
''')
body(name, 'NumberFormat getCurrencyInstance (Locale loc)', '''    NumberFormat format = computeInstance(loc, "currency", null);
    String code = gnu.java.locale.LocaleData.currency(loc.getCountry());
    int digits = code == null ? 2 : gnu.java.locale.LocaleData.fractionDigits(code);
    if (digits != 2 && digits >= 0)
      {
        format.setMinimumFractionDigits(digits);
        format.setMaximumFractionDigits(digits);
      }
    return format;
''')
body(name, 'NumberFormat getIntegerInstance(Locale', '''    NumberFormat format = computeInstance(locale, "number", null);
    format.setMaximumFractionDigits(0);
    format.setParseIntegerOnly(true);
    return format;
''')
patch(name, [
    ('computeInstance (loc, "numberFormat", "#,##0.###")', 'computeInstance (loc, "number", null)'),
    ('computeInstance (loc, "percentFormat", "#,##0%")', 'computeInstance (loc, "percent", null)'),
    # A long is not rounded to a double
    ('      return format(((Number) obj).doubleValue(), sbuf, pos);\n',
     '''      {
        if (this instanceof DecimalFormat)
          return ((DecimalFormat) this).formatNumber((Number) obj, sbuf, pos);
        if (obj instanceof Long || obj instanceof Integer || obj instanceof Short || obj instanceof Byte)
          return format(((Number) obj).longValue(), sbuf, pos);
        return format(((Number) obj).doubleValue(), sbuf, pos);
      }
'''),
])

# java.text.DateFormat
name = 'java/text/DateFormat.java'
body(name, 'DateFormat computeInstance (int dateStyle', '''    return new SimpleDateFormat(gnu.java.locale.LocaleData.get(loc).datePattern(use_date ? dateStyle : -1, use_time ? timeStyle : -1), loc);
''')
body(name, 'Locale[] getAvailableLocales', AVAILABLE)
# The copy had the same calendar
body(name, 'Object clone ()', '''    DateFormat f = (DateFormat) super.clone();
    if (calendar != null)
      f.calendar = (Calendar) calendar.clone();
    if (numberFormat != null)
      f.numberFormat = (NumberFormat) numberFormat.clone();
    return f;
''')

# java.text.MessageFormat: "{0,number,integer}" has a separator, too
patch('java/text/MessageFormat.java', [('''	    NumberFormat nf = NumberFormat.getNumberInstance(loc);
	    nf.setMaximumFractionDigits(0);
	    nf.setGroupingUsed(false);
	    format = nf;
''', '''	    format = NumberFormat.getIntegerInstance(loc);
''')])

# java.util.Date.toString() is always English
patch('java/util/Date.java', [('''				       TimeZone.SHORT) + " " +''', '''				       TimeZone.SHORT, Locale.US) + " " +''')])

# java.text.BreakIterator
name = 'java/text/BreakIterator.java'
body(name, 'Locale[] getAvailableLocales', AVAILABLE)

# java.util.TimeZone
name = 'java/util/TimeZone.java'
body(name, 'String getDisplayName(boolean dst, int style, Locale', '''    String name = gnu.java.locale.LocaleData.zoneName(this, dst, style == LONG, gnu.java.locale.LocaleData.get(locale).getZones());
    return name != null ? name : getDefaultDisplayName(dst);
''')

# java.util.Calendar
name = 'java/util/Calendar.java'
patch(name, [
    ('''    ResourceBundle rb = getBundle(locale);
    firstDayOfWeek = ((Integer) rb.getObject("firstDayOfWeek")).intValue();
    minimalDaysInFirstWeek = ((Integer) rb.getObject("minimalDaysInFirstWeek")).intValue();
''', '''    firstDayOfWeek = gnu.java.locale.LocaleData.firstDayOfWeek(locale);
    minimalDaysInFirstWeek = gnu.java.locale.LocaleData.minimalDaysInFirstWeek(locale);
'''),
])
body(name, 'Locale[] getAvailableLocales', AVAILABLE)
body(name, 'Calendar getInstance(TimeZone zone, Locale locale)', '''    return new GregorianCalendar(zone, locale);
''')

# java.util.Locale
name = 'java/util/Locale.java'
body(name, 'Locale[] getAvailableLocales', AVAILABLE)
body(name, 'String[] getISOCountries', '    return gnu.java.locale.Codes.countries();\n')
body(name, 'String[] getISOLanguages', '    return gnu.java.locale.Codes.languages();\n')
for kind in ('Language', 'Country'):
    low = kind.lower()
    body(name, 'String getISO3' + kind, '''    if (%s.length() == 0)
      return "";
    String code = gnu.java.locale.Codes.%s(%s);
    if (code == null)
      throw new MissingResourceException("Couldn't find 3-letter %s code for " + %s, "java.util.Locale", %s);
    return code;
''' % (low, low, low, low, low, low))
    body(name, 'String getDisplay' + kind + '(Locale', '''    String name = gnu.java.locale.LocaleData.name(%s, locale);
    return name == null ? %s : name;
''' % (low, low))
patch(name, [('int index = "he,id,yi".indexOf(language);', 'int index = language.length() != 2 ? -1 : "he,id,yi".indexOf(language);')])
# "Deutsch (Deutschland)", but only the country if there is no language
body(name, 'String getDisplayName(Locale', '''    String[] parts = { getDisplayLanguage(locale), getDisplayCountry(locale), getDisplayVariant(locale) };
    StringBuffer result = new StringBuffer();
    int count = 0;
    for (int i = 0; i < 3; i++)
      if (parts[i].length() != 0)
        {
          result.append(count == 0 ? "" : count == 1 ? " (" : ",").append(parts[i]);
          count++;
        }
    if (count > 1)
      result.append(')');
    return result.toString();
''')

# In Turkish, "TITLE".toLowerCase() has no i with a dot. The library has these
# only for keywords, names of files and protocols.
for top in ('java', 'javax', 'gnu'):
    for d, _, files in os.walk(CP + '/' + top):
        for f in files:
            if not f.endswith('.java') or f == 'String.java':
                continue
            p = d + '/' + f
            s = open(p, encoding='latin-1').read()
            t = re.sub(r'\.to(Lower|Upper)Case ?\(\)', r'.to\1Case(java.util.Locale.ENGLISH)', s)
            if s != t:
                open(p, 'w', encoding='latin-1').write(t)

# The words on the buttons and in the titles of Swing's dialogs
# (de.jamiga.io.Words)
def words(name, *all):
    s = read(name)
    for w in all:
        assert '"%s"' % w in s, (name, w)
        # Not the names of properties and constants of the API
        s = s.replace('"%s"' % w, 'de.jamiga.io.Words.get("%s")' % w)
    write(name, s)

# (without WITH_AWT=1 these are still the unused files of 0.12)
if os.environ.get('WITH_AWT') == '1':
    S = 'javax/swing/'
    BUTTONS = 'Cancel', 'Open', 'Save', 'Help', 'Update', 'Abort file chooser dialog', 'Open selected file', \
              'Save selected file', 'Update directory listing'
    words(S + 'JOptionPane.java', 'Select an Option', 'Input', 'Message')
    words(S + 'JFileChooser.java', 'Open', 'Save')
    words(S + 'JColorChooser.java', 'Cancel', 'Reset')
    words(S + 'ProgressMonitor.java', 'Cancel', 'Progress ...')
    words(S + 'colorchooser/DefaultSwatchChooserPanel.java', 'Recent:', 'Swatches')
    words(S + 'colorchooser/DefaultRGBChooserPanel.java', 'Red', 'Green', 'Blue')
    words(S + 'colorchooser/DefaultPreviewPanel.java', 'Preview')
    words(S + 'plaf/basic/BasicInternalFrameTitlePane.java', 'Close', 'Minimize', 'Maximize', 'Move', 'Restore', 'Size')
    words(S + 'plaf/basic/BasicOptionPaneUI.java', 'Yes', 'No', 'Cancel')
    words(S + 'plaf/basic/BasicFileChooserUI.java', *BUTTONS + ('Open selected directory',))
    name = S + 'plaf/basic/BasicDefaults.java'
    s = read(name).replace('"All Files (*.*)"', '"All Files"')
    s = s.replace('"Sample Text  Sample Text"', '"Sample Text"')
    write(name, s)
    words(name, 'Preview', 'Reset', 'Blue', 'Green', 'Red', 'Sample Text', 'Swatches', 'Recent:', 'All Files', 'Directory',
          'Generic File', 'Error creating new folder', 'Submit Query', 'Yes', 'No', *BUTTONS)
    name = S + 'plaf/metal/MetalFileChooserUI.java'
    s = read(name).replace('"Filechooser help"', '"FileChooser help"')
    for w in 'File Name:', 'Files of Type:', 'Look In:', 'Save In:':
        assert '"%s "' % w in s, w
        s = s.replace('"%s "' % w, 'de.jamiga.io.Words.get("%s") + " "' % w)
    write(name, s)
    words(name, 'Open selected directory', 'FileChooser help', 'Name', 'Size', 'Modified', *BUTTONS)
    words(S + 'plaf/metal/MetalRootPaneUI.java', 'Close')
