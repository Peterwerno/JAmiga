#!/bin/sh
# Puts the corrected classes of the spreadsheet Jeppers into its JAR: saving
# a workbook with formulas failed, with every Java (examples/apps/jeppers/).
# Usage: ci/jeppers.sh <original jeppers.jar> <new jar>
# Needs a JDK 8 javac on PATH and python3.
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
javac -nowarn -source 1.4 -target 1.4 -encoding ISO-8859-1 -cp "$1" -d "$WORK" "$ROOT"/examples/apps/jeppers/*.java 2> "$WORK/log" ||
  { cat "$WORK/log" >&2; exit 1; }
# Fixed times, so that the same sources give the same JAR
python3 - "$1" "$2" "$WORK" <<'PY'
import os, sys, zipfile
old, new, work = sys.argv[1:]
classes = {}
for d, _, files in os.walk(work):
    for f in files:
        if f.endswith('.class'):
            p = os.path.join(d, f)
            classes[os.path.relpath(p, work)] = open(p, 'rb').read()
with zipfile.ZipFile(old) as z:
    entries = [(i.filename, z.read(i)) for i in z.infolist()]
# The anonymous and inner classes of the old versions go, too
changed = {n.split('$')[0].replace('.class', '') for n in classes}
entries = [e for e in entries if e[0].split('$')[0].replace('.class', '') not in changed]
with zipfile.ZipFile(new, 'w', zipfile.ZIP_DEFLATED) as z:
    for name, data in entries + sorted(classes.items()):
        z.writestr(zipfile.ZipInfo(name, (2026, 12, 26, 0, 0, 0)), data, zipfile.ZIP_DEFLATED if data else zipfile.ZIP_STORED)
PY
rm -rf "${WORK:?}"
