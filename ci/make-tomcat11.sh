#!/bin/sh
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Builds the archive with the web server Tomcat 11 for Java 17:
# JAmiga-Tomcat-<version>.lha. It unpacks to Tomcat-11, beside JAmiga-17-68k or
# JAmiga-17-ppc of ci/make-release17.sh. (ci/make-tomcat.sh: Java 1.4.)
# What is changed in it, and the licenses: release/tomcat11/Licenses/README
# Usage: [CACHE=<dir>] ci/make-tomcat11.sh <out-dir>
# CACHE: a folder with files downloaded before
# Needs jlha (Debian/Ubuntu: jlha-utils), zip, python3 and curl.
set -eu
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SRC=$ROOT/release/tomcat11
VERSION=$(sed -n 's/^#define JAMIGA_VERSION_NUMBER "\(.*\)"/\1/p' "$ROOT/config.h")
ARCHIVE=JAmiga-Tomcat-$VERSION.lha
TOMCAT=11.0.30
SUM=52d494ecbae8359a086cca3cf5c378ca1fbecd226d1faa15df9d6c43947edbdaf392e56526ab14806628f97b014063f3849f11de6df61727c1a359eb5f2feec3
WORK=$(mktemp -d)
trap 'rm -rf "${WORK:?}"' EXIT
T=$WORK/Tomcat-11
TAR=apache-tomcat-$TOMCAT.tar.gz
if [ -f "${CACHE:-}/$TAR" ]; then cp "$CACHE/$TAR" "$WORK/"
else
  curl -fsSL --retry 5 --retry-delay 5 --retry-all-errors -o "$WORK/$TAR" \
    "https://archive.apache.org/dist/tomcat/tomcat-11/v$TOMCAT/bin/$TAR"
fi
echo "$SUM  $WORK/$TAR" | sha512sum -c --quiet
tar xzf "$WORK/$TAR" -C "$WORK"
mv "$WORK/apache-tomcat-$TOMCAT" "$T"

# Not for the Amiga
find "$T/bin" -mindepth 1 ! -name bootstrap.jar ! -name tomcat-juli.jar -delete
find "$T/lib" -name 'tomcat-i18n-*.jar' ! -name tomcat-i18n-de.jar -delete
rm "$T"/lib/jakartaee-migration-*.jar
find "$T/webapps/docs" -name '*.plantuml' -delete

# Without its signature, see README. (conf/catalina.properties knows the name
# ecj-*.jar: with another one Tomcat looks through it for every program)
ECJ=$(basename "$T"/lib/ecj-*.jar .jar); ECJ=${ECJ#ecj-}
zip -qd "$T/lib/ecj-$ECJ.jar" 'META-INF/ECLIPSE_*'

# Names of at most 30 characters
python3 - "$T/webapps/examples/WEB-INF" <<'PY'
import os, shutil, sys, zipfile
top = os.path.join(sys.argv[1], "classes")
names = sorted(os.path.relpath(os.path.join(d, f), top) for d, _, files in os.walk(top) for f in files)
with zipfile.ZipFile(os.path.join(sys.argv[1], "lib", "examples.jar"), "w", zipfile.ZIP_DEFLATED) as z:
    for n in names:
        z.writestr(zipfile.ZipInfo(n, (2026, 12, 8, 0, 0, 0)), open(os.path.join(top, n), "rb").read(), zipfile.ZIP_DEFLATED)
shutil.rmtree(top)
PY
for p in spec impl; do
  mv "$T/webapps/examples/WEB-INF/lib/taglibs-standard-$p-"*.jar "$T/webapps/examples/WEB-INF/lib/taglibs-standard-$p-1.jar"
done
mv "$T/webapps/docs/jndi-datasource-examples-howto.html" "$T/webapps/docs/jndi-datasource-howto.html"
grep -rl jndi-datasource-examples-howto "$T/webapps" | xargs sed -i 's/jndi-datasource-examples-howto/jndi-datasource-howto/g'
# ... and of files that Tomcat makes: the log of the visits has the date in its
# name, and a page becomes basic_002dcomparisons_jsp.class
sed -i 's/prefix="localhost_access_log"/prefix="access"/' "$T/conf/server.xml"
grep -q 'prefix="access" suffix=".txt"' "$T/conf/server.xml"
find "$T/webapps/examples" -name 'basic-comparisons*' | while read -r f; do mv "$f" "$(dirname "$f")/$(basename "$f" | sed 's/basic-comparisons/basic-compare/')"; done
grep -rl basic-comparisons "$T/webapps" | xargs sed -i 's/basic-comparisons/basic-compare/g'

mkdir -p "$T/webapps/amiga/WEB-INF/tags" "$T/Licenses"
cp "$SRC/amiga/index.jsp" "$T/webapps/amiga/"
cp "$SRC/amiga/zeile.tag" "$T/webapps/amiga/WEB-INF/tags/"
# The archive has no empty drawers, and Tomcat needs these
for d in logs temp work; do echo "This drawer is for files that Tomcat makes." > "$T/$d/empty"; done
cp "$SRC/Start" "$T/"
fill() {
  sed "s/@VERSION@/$VERSION/g; s/@ARCHIVE@/$ARCHIVE/g; s/@TOMCAT@/$TOMCAT/g; s/@ECJMAVEN@/3.$((${ECJ#4.} + 5)).100/g; s/@ECJ@/$ECJ/g" "$1" | iconv -f UTF-8 -t ISO-8859-1 > "$2"
}
fill "$SRC/Tomcat.txt" "$T/Tomcat.txt"
fill "$SRC/Licenses/README" "$T/Licenses/README"
chmod -R u+rwX,go+rX "$T"
long=$(find "$T" | awk -F/ 'length($NF) > 30')
[ -z "$long" ] || { echo "names too long: $long" >&2; exit 1; }

(cd "$WORK" && jlha a level2.lha Tomcat-11) >/dev/null
python3 "$ROOT/ci/lha-level0.py" "$WORK/level2.lha" "$OUT/$ARCHIVE" Tomcat-11/Start
ls -l "$OUT/$ARCHIVE"
