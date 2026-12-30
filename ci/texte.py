#!/usr/bin/env python3
"""
The texts of the example programs: python3 ci/texte.py <destination>

Makes a ResourceBundle for each program and language from the files
examples/texte/LANGUAGE.properties (UTF-8, all programs together) and checks
that no text is missing or left over. English goes to the bundles without a
language. Called by ci/examples.sh.
"""
import glob, os, re, sys

EXAMPLES = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'examples')
dest = os.path.join(sys.argv[1], 'texte')
os.makedirs(dest, exist_ok=True)
errors = []


def load(path):
    texts = {}
    for line in open(path, encoding='utf-8'):
        line = line.rstrip('\n')
        if line and line[0] != '#':
            key, text = line.split('=', 1)
            if key in texts:
                errors.append('%s: %s twice' % (path, key))
            texts[key] = text
    return texts


languages = {os.path.basename(p)[:-11]: load(p) for p in sorted(glob.glob(EXAMPLES + '/texte/*.properties'))}
english = languages['en']
for name, texts in languages.items():
    for key in sorted(set(english) ^ set(texts)):
        errors.append('%s: %s is %s' % (name, key, 'missing' if key in english else 'not in English'))
    for key in set(english) & set(texts):
        if sorted(re.findall(r'\{\d\}', english[key])) != sorted(re.findall(r'\{\d\}', texts[key])):
            errors.append('%s: %s has other places than in English' % (name, key))
        if english[key].count('|') != texts[key].count('|'):
            errors.append('%s: %s is a list of another length than in English' % (name, key))
used = set()
for source in sorted(glob.glob(EXAMPLES + '/*.java')):
    code = open(source, encoding='latin-1').read()
    m = re.search(r'new Texte\("(\w+)"\)', code)
    if not m or source.endswith('/Texte.java') or source.endswith('Test.java'):
        continue
    program = m.group(1)
    literals = set(re.findall(r'"(\w+)"', code))
    keys = {}
    for k in sorted(literals):
        for key in (program + '.' + k, k):
            if key in english:
                keys[k] = key
                used.add(key)
                break
    for k in re.findall(r'\bT\.(?:get|list)\("(\w+)"', code):
        if k not in keys:
            errors.append('%s: no text for %s' % (program, k))
    for name, texts in languages.items():
        with open('%s/%s%s.properties' % (dest, program, '' if name == 'en' else '_' + name), 'w', encoding='ascii') as f:
            for k, key in keys.items():
                f.write(k + '=' + re.sub(r'[^\x00-\x7f]', lambda c: '\\u%04x' % ord(c.group()), texts.get(key, '')) + '\n')
for key in sorted(set(english) - used):
    errors.append('not used: ' + key)
if errors:
    sys.exit('\n'.join(errors))
