#!/bin/sh
# Puts what NetBeans 3.5.1 needs into a drawer Apps: the start script, the
# guide, NetBeansHolen (fetches NetBeans and unpacks it on the Amiga),
# nb-unpack.py (unpacks it on a PC or Mac), and nb.jar (NetBeansHolen.java and
# two small classes for NetBeans, see release/netbeans/sun). NetBeans itself is
# not there: its package has no license that allows us to pass it on.
# Usage: ci/netbeans.sh <drawer Apps>
# Needs a JDK 8 on PATH and python3.
set -eu
APPS=$(cd "$1" && pwd)
cd "$(dirname "$0")/../release/netbeans"
cp NetBeans NetBeansHolen "$APPS/"
cp unpack.py "$APPS/nb-unpack.py"
iconv -f UTF-8 -t ISO-8859-1 NetBeans.txt > "$APPS/NetBeans.txt"
WORK=$(mktemp -d)
javac -nowarn -source 1.4 -target 1.4 -d "$WORK" NetBeansHolen.java sun/net/www/protocol/jar/*.java 2> "$WORK/log" || { cat "$WORK/log" >&2; exit 1; }
rm "$WORK/log"
python3 - "$APPS/nb.jar" "$WORK" <<'PY'
import os, sys, zipfile
jar, top = sys.argv[1:]
names = sorted(os.path.relpath(os.path.join(d, f), top) for d, _, files in os.walk(top) for f in files)
with zipfile.ZipFile(jar, 'w', zipfile.ZIP_DEFLATED) as z:
    for n in names:
        z.writestr(zipfile.ZipInfo(n, (2026, 12, 28, 0, 0, 0)), open(os.path.join(top, n), 'rb').read(), zipfile.ZIP_DEFLATED)
PY
rm -rf "${WORK:?}"
