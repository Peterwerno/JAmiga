#!/usr/bin/env python3
"""Makes the locale data of the class library from the CLDR of the Unicode
Consortium: classpath/gnu/java/locale/data/<language> (month names, formats),
data/names/<language> (names of languages and countries) and Countries.java
(currencies, first day of the week). The results are in the repository; this
script is only needed to change them (another language, a new currency).

Usage: ci/locales.py <folder with the unpacked packages>

The packages (npm pack cldr-dates-full@33.0.0 and so on, each unpacked into a
folder named as below): dates and numbers are those of CLDR 33, because later
ones have characters that ISO-8859-1 does not know (thin spaces) and that
programs for Java 1.4 do not expect; names and currencies are of today."""
import json, os, re, sys

SRC = sys.argv[1]
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, 'classpath/gnu/java/locale/data')
DATES, NUMBERS = 'cldr-dates-full-33.0.0', 'cldr-numbers-full-33.0.0'
NAMES, CORE = 'cldr-localenames-full-49.1.0', 'cldr-core-49.1.0'

# Language in Java -> in CLDR, and its countries (those of Sun's Java 1.4 and
# a few more). Java has the old codes iw, in and no.
LANGUAGES = {
    'ar': ('ar', 'AE BH DZ EG IQ JO KW LB LY MA OM QA SA SD SY TN YE'),
    'be': ('be', 'BY'), 'bg': ('bg', 'BG'), 'ca': ('ca', 'ES'), 'cs': ('cs', 'CZ'),
    'cy': ('cy', 'GB'), 'da': ('da', 'DK'),
    'de': ('de', 'AT BE CH DE LI LU'),
    'el': ('el', 'CY GR'),
    'en': ('en', 'AU BE CA GB HK IE IN MT NZ PH SG US ZA'),
    'es': ('es', 'AR BO CL CO CR DO EC ES GT HN MX NI PA PE PR PY SV US UY VE'),
    'et': ('et', 'EE'), 'eu': ('eu', 'ES'), 'fi': ('fi', 'FI'),
    'fr': ('fr', 'BE CA CH FR LU'),
    'ga': ('ga', 'IE'), 'gl': ('gl', 'ES'), 'hi': ('hi', 'IN'), 'hr': ('hr', 'HR'),
    'hu': ('hu', 'HU'), 'in': ('id', 'ID'), 'is': ('is', 'IS'),
    'it': ('it', 'CH IT'), 'iw': ('he', 'IL'), 'ja': ('ja', 'JP'), 'ko': ('ko', 'KR'),
    'lt': ('lt', 'LT'), 'lv': ('lv', 'LV'), 'mk': ('mk', 'MK'), 'ms': ('ms', 'MY'),
    'mt': ('mt', 'MT'), 'nb': ('nb', 'NO'), 'nl': ('nl', 'BE NL'), 'nn': ('nn', 'NO'),
    'no': ('nb', 'NO'), 'pl': ('pl', 'PL'), 'pt': ('pt', 'BR PT'), 'ro': ('ro', 'RO'),
    'ru': ('ru', 'RU UA'), 'sh': ('sr-Latn', 'YU'), 'sk': ('sk', 'SK'), 'sl': ('sl', 'SI'),
    'sq': ('sq', 'AL'), 'sr': ('sr', 'BA ME RS YU'), 'sv': ('sv', 'FI SE'), 'th': ('th', 'TH'),
    'tr': ('tr', 'TR'), 'uk': ('uk', 'UA'), 'vi': ('vi', 'VN'), 'zh': ('zh', 'CN HK SG TW'),
}
# Countries whose data have another name than <language>-<country>
SPECIAL = {'zh_TW': 'zh-Hant', 'zh_HK': 'zh-Hant-HK', 'zh_SG': 'zh-Hans-SG', 'zh_CN': 'zh',
           'sr_BA': 'sr-Cyrl-BA', 'sr_ME': 'sr', 'sr_RS': 'sr', 'sr_YU': 'sr', 'sh_YU': 'sr-Latn'}
# The country that is meant when a locale has none
MAIN = {'ar': 'EG', 'ca': 'ES', 'cs': 'CZ', 'cy': 'GB', 'da': 'DK', 'el': 'GR', 'en': 'US', 'et': 'EE',
        'eu': 'ES', 'ga': 'IE', 'gl': 'ES', 'hi': 'IN', 'in': 'ID', 'iw': 'IL', 'ja': 'JP',
        'ko': 'KR', 'ms': 'MY', 'nb': 'NO', 'nn': 'NO', 'no': 'NO', 'sh': 'RS', 'sl': 'SI', 'sq': 'AL',
        'sr': 'RS', 'sv': 'SE', 'uk': 'UA', 'vi': 'VN', 'zh': 'CN', 'be': 'BY'}
DAYS = ('sun', 'mon', 'tue', 'wed', 'thu', 'fri', 'sat')
ZONES = (('GMT', 'GMT', 'GMT', 'GMT'), ('WET', 'Europe_Western', 'WET', 'WEST'),
         ('CET', 'Europe_Central', 'CET', 'CEST'), ('EET', 'Europe_Eastern', 'EET', 'EEST'),
         ('PST', 'America_Pacific', 'PST', 'PDT'), ('MST', 'America_Mountain', 'MST', 'MDT'),
         ('CST', 'America_Central', 'CST', 'CDT'), ('EST', 'America_Eastern', 'EST', 'EDT'))

cache = {}
def load(package, name):
    path = os.path.join(SRC, package, name)
    if path not in cache:
        cache[path] = json.load(open(path, encoding='utf-8')) if os.path.exists(path) else None
    return cache[path]

def main(package, cldr, name):
    """The data of a locale; if it has none of its own, those of its language"""
    while True:
        d = load(package, 'main/%s/%s.json' % (cldr, name))
        if d:
            return d['main'][cldr]
        if '-' not in cldr:
            sys.exit('no %s for %s' % (name, cldr))
        cldr = cldr[:cldr.rindex('-')]

def plain(s):
    """Characters that a program for Java 1.4 does not expect"""
    s = s.replace('\u2019', "'")
    for a, b in (('\u200e', ''), ('\u200f', ''), ('\u061c', ''), ('\u202f', '\xa0'), ('\u2212', '-'), ('\u066a', '%')):
        s = s.replace(a, b)
    return s

def date_pattern(p):
    if isinstance(p, dict):
        p = p['_value']
    parts = re.split("('[^']*')", plain(p.replace('\u2019', "''")))
    for i in range(0, len(parts), 2):
        s = parts[i]
        s = re.sub('(?<!y)y(?!y)', 'yyyy', s)          # y has two digits in Java 1.4
        s = re.sub('G+', 'G', s).replace('cccc', 'EEEE').replace('ccc', 'EEE').replace('L', 'M')
        s = re.sub('z+', 'z', s)
        parts[i] = s
    return ''.join(parts)

def short(names, order, alone):
    """Short names: without the dots if they are also used that way"""
    result = []
    for k in order:
        a, b = names['format']['abbreviated'][k], names['stand-alone']['abbreviated'][k]
        result.append(b if alone or a.rstrip('.') == b.rstrip('.') else a)
    return result

def data(cldr, country):
    g = main(DATES, cldr, 'ca-gregorian')['dates']['calendars']['gregorian']
    z = main(DATES, cldr, 'timeZoneNames')['dates']['timeZoneNames'].get('metazone', {})
    n = main(NUMBERS, cldr, 'numbers')['numbers']
    c = main(NUMBERS, cldr, 'currencies')['numbers']['currencies']
    months = [str(i) for i in range(1, 13)]
    d = {}
    d['months'] = [g['months']['format']['wide'][m] for m in months]
    d['shortMonths'] = short(g['months'], months, cldr[:2] == 'de')
    d['weekdays'] = [g['days']['format']['wide'][x] for x in DAYS]
    d['shortWeekdays'] = short(g['days'], DAYS, False)
    p = g['dayPeriods']['format']['abbreviated']
    d['ampms'] = [p['am'], p['pm']] if cldr[:2] != 'de' else ['AM', 'PM']   # as in Sun's Java
    e = g['eras']['eraAbbr']
    d['eras'] = [e['0'], e['1']]
    d['dates'] = [date_pattern(g['dateFormats'][k]) for k in ('full', 'long', 'medium', 'short')]
    d['times'] = [date_pattern(g['timeFormats'][k]) for k in ('full', 'long', 'medium', 'short')]
    s = n['symbols-numberSystem-latn']
    d['decimal'] = [plain(s['decimal'])]
    d['group'] = [plain(s['group'])]
    for key, name in (('number', 'decimal'), ('percent', 'percent'), ('currency', 'currency')):
        f = n[name + 'Formats-numberSystem-latn']['standard']
        f = plain(f)
        # The pattern for negative numbers only if it is not the usual one
        if ';' in f and f.split(';')[1] == '-' + f.split(';')[0]:
            f = f.split(';')[0]
        d[key] = [f]
    zones = []
    for id_, meta, std, dst in ZONES:
        m = z.get(meta, {})
        l, t = m.get('long', {}), m.get('short', {})
        name = l.get('generic') if meta.startswith('Europe') else None
        name = name or l.get('standard')
        if not name:
            continue
        zones += [id_, name, t.get('standard', std), l.get('daylight', name), t.get('daylight', dst)]
    d['zones'] = zones
    # Only symbols that are no code; the one of the country itself comes first
    symbols = []
    for code in ('EUR', 'USD', 'GBP', 'JPY', currency_of(country)):
        x = c.get(code, {})
        symbol = x.get('symbol', code)
        if code == currency_of(country):
            symbol = x.get('symbol-alt-narrow', symbol) if symbol == code or len(symbol) > 2 and symbol.endswith('$') else symbol
        if symbol != code and code not in symbols:
            symbols += [code, plain(symbol)]
    d['symbols'] = symbols
    for k, v in d.items():
        if k not in ('dates', 'times'):
            d[k] = v = [plain(x) for x in v]
        for x in v:
            assert '|' not in x and '\n' not in x, (cldr, k, x)
    return d

currencies = load(CORE, 'supplemental/currencyData.json')['supplemental']['currencyData']
region = {}
for country, history in currencies['region'].items():
    now = [list(h)[0] for h in history if '_to' not in list(h.values())[0] and list(h.values())[0].get('_tender') != 'false']
    if len(country) == 2 and now:
        region[country] = now[0]
region['YU'] = region['CS'] = region['RS']
region['ZR'], region['TP'], region['FX'], region['AN'] = region['CD'], region['TL'], region['FR'], 'ANG'

def currency_of(country):
    return region[country]

def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w', encoding='utf-8', newline='\n').write(text)

def lines(d):
    return ''.join('%s=%s\n' % (k, '|'.join(v)) for k, v in d.items())

def names(cldr):
    l = main(NAMES, cldr, 'languages')['localeDisplayNames']['languages']
    t = main(NAMES, cldr, 'territories')['localeDisplayNames']['territories']
    l = {k: v for k, v in l.items() if re.fullmatch('[a-z]{2}', k)}
    # Java's old codes, and languages that CLDR has under another name
    for old, new in (('iw', 'he'), ('in', 'id'), ('ji', 'yi'), ('no', 'no'), ('sh', 'sh'), ('jw', 'jv'), ('mo', 'ro'), ('tl', 'fil')):
        full = main(NAMES, cldr, 'languages')['localeDisplayNames']['languages']
        if old not in l and new in full:
            l[old] = full[new]
    t = {k: v for k, v in t.items() if re.fullmatch('[A-Z]{2}', k) and k not in ('EU', 'EZ', 'UN', 'XA', 'XB', 'ZZ', 'QO')}
    return l, t

for d, _, files in os.walk(OUT):
    for f in files:
        os.remove(os.path.join(d, f))
available = []
english = names('en')
for language, (cldr, countries) in sorted(LANGUAGES.items()):
    countries = countries.split()
    first = MAIN.get(language, language.upper())
    base = data(cldr, first)
    text = lines(base)
    available.append(language)
    for country in countries:
        key = language + '_' + country
        available.append(key)
        other = data(SPECIAL.get(key, cldr + '-' + country), country)
        diff = {k: v for k, v in other.items() if v != base[k]}
        # Nearly the same everywhere, and long
        if key not in ('fr_CA', 'pt_PT', 'zh_TW', 'zh_HK'):
            diff.pop('zones', None)
        if diff:
            text += '[%s]\n%s' % (country, lines(diff))
    write(os.path.join(OUT, language), text)
    # Names that are missing are the English ones
    for name, source in [(language, cldr)] + [(k, v) for k, v in (('pt_PT', 'pt-PT'), ('zh_TW', 'zh-Hant')) if k[:2] == language]:
        n = names(source)
        write(os.path.join(OUT, 'names', name),
              ''.join('%s=%s\n' % (k, plain(v)) for e, m in zip(english, n) for k, v in sorted(m.items()) if language == 'en' or e.get(k) != v))

week = load(CORE, 'supplemental/weekData.json')['supplemental']['weekData']
def by_value(d, value):
    return ' '.join(sorted(k for k, v in d.items() if v == value and re.fullmatch('[A-Z]{2}', k)))
days = {k: v for k, v in week['firstDay'].items()}
assert days['001'] == 'mon' and week['minDays']['001'] == '1'
digits = {k: v['_digits'] for k, v in currencies['fractions'].items() if k != 'DEFAULT' and v['_digits'] != '2'}
# CLDR counts what is paid in cash; ISO 4217 has two digits for these
iso = {'BHD': 3, 'IQD': 3, 'JOD': 3, 'KWD': 3, 'LYD': 3, 'OMR': 3, 'TND': 3, 'CLF': 4,
       'BIF': 0, 'CLP': 0, 'DJF': 0, 'GNF': 0, 'ISK': 0, 'JPY': 0, 'KMF': 0, 'KRW': 0, 'PYG': 0, 'RWF': 0,
       'UGX': 0, 'UYI': 0, 'VND': 0, 'VUV': 0, 'XAF': 0, 'XOF': 0, 'XPF': 0,
       'ITL': 0, 'ESP': 0, 'BEF': 0, 'LUF': 0, 'PTE': 0, 'GRD': 0, 'TRL': 0}
codes = set(region.values()) | set(iso) | {list(h)[0] for r in currencies['region'].values() for h in r}
codes = sorted(c for c in codes if re.fullmatch('[A-Z]{3}', c))

def java(text, indent='    '):
    """A string constant in several lines"""
    return ('"\n' + indent + '+ "').join(text[i:i + 65] for i in range(0, len(text), 65)).join('""')

write(os.path.join(os.path.dirname(OUT), 'Countries.java'), '''/* Countries.java -- currencies and calendars of the countries
 *
 * Made by ci/locales.py from the CLDR of the Unicode Consortium (see
 * classpath/gnu/java/locale/LICENSE-CLDR.txt). Do not change it by hand.
 */

package gnu.java.locale;

/** Data that depend on the country alone, as strings: they cost no objects */
final class Countries
{
  private Countries()
  {
  }

  /** Two letters for the country, three for its currency */
  static final String CURRENCIES
    = %s;

  /** All currency codes that are known, also those of the past */
  static final String CODES
    = %s;

  /** Currencies without two digits after the point */
  static final String DIGITS
    = %s;

  /** Weeks begin on Monday, but not here */
  static final String SUNDAY
    = %s;
  static final String SATURDAY
    = %s;
  static final String FRIDAY
    = %s;

  /** The first week of a year has one day at least, but four here */
  static final String FOUR_DAYS
    = %s;

  /** The country for a language without one, if it is not the same code */
  static final String MAIN
    = %s;

  /** All locales with data */
  static final String AVAILABLE
    = %s;
}
''' % tuple(java(x) for x in (
    ''.join(k + v for k, v in sorted(region.items())),
    ' '.join(codes),
    ' '.join('%s%d' % x for x in sorted(iso.items())),
    by_value(days, 'sun'), by_value(days, 'sat'), by_value(days, 'fri'),
    ' '.join(sorted(set(by_value(week['minDays'], '4').split()) | {'YU'})),
    ' '.join('%s_%s' % x for x in sorted(MAIN.items())),
    ' '.join(available))))
