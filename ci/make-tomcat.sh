#!/bin/sh
# Builds the archive with the web server Tomcat 5.0.30 for a release:
# JAmiga-Tomcat-<version>.lha (unpacks to JAmiga/Apps, next to the archive of
# ci/make-release.sh; the archive of ci/make-apps.sh is not needed).
# What is changed in it, and the licenses: release/tomcat/Licenses/README
# Usage: [CACHE=<dir>] ci/make-tomcat.sh <out-dir>
# CACHE: a folder with files downloaded before
# Needs a JDK 8 on PATH, jlha (Debian/Ubuntu: jlha-utils), python3 and curl.
set -eu
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
ROOT=$(cd "$(dirname "$0")/.." && pwd)
SRC=$ROOT/release/tomcat
VERSION=$(sed -n 's/^#define JAMIGA_VERSION_NUMBER "\(.*\)"/\1/p' "$ROOT/config.h")
ARCHIVE=JAmiga-Tomcat-$VERSION.lha
WORK=$(mktemp -d)
D=$WORK/JAmiga/Apps
T=$D/Big/Tomcat
mkdir -p "$D/Big"

TAR=jakarta-tomcat-5.0.30.tar.gz
SUM=4d6bfeadee07cc49e3001d7cffb4fcbc4fe336fdffd899cd67824e08966fbcd3
if [ -f "${CACHE:-}/$TAR" ]; then
  cp "$CACHE/$TAR" "$WORK/"
else
  curl -fsSL --retry 5 --retry-delay 5 --retry-all-errors -o "$WORK/$TAR" \
    "https://archive.apache.org/dist/tomcat/tomcat-5/v5.0.30/bin/$TAR"
fi
echo "$SUM  $WORK/$TAR" | sha256sum -c --quiet
tar xzf "$WORK/$TAR" -C "$WORK"
mv "$WORK/jakarta-tomcat-5.0.30" "$T"

# Not for the Amiga: scripts and programs for Windows and Unix, class documentation
find "$T/bin" -mindepth 1 -maxdepth 1 ! -name bootstrap.jar ! -name commons-daemon.jar \
  ! -name commons-logging-api.jar ! -name jmx.jar -exec rm -r {} +
for d in catalina jasper jspapi servletapi; do rm -r "$T/webapps/tomcat-docs/$d"; done

# Classes of the examples: names of more than 30 letters, so into a JAR
for e in jsp-examples servlets-examples; do
  python3 - "$T/webapps/$e/WEB-INF" <<'PY'
import os, shutil, sys, zipfile
top = os.path.join(sys.argv[1], "classes")
os.makedirs(os.path.join(sys.argv[1], "lib"), exist_ok=True)
names = sorted(os.path.relpath(os.path.join(d, f), top) for d, _, files in os.walk(top) for f in files)
with zipfile.ZipFile(os.path.join(sys.argv[1], "lib", "examples.jar"), "w", zipfile.ZIP_DEFLATED) as z:
    for n in names:
        z.writestr(zipfile.ZipInfo(n, (2004, 11, 24, 0, 0, 0)), open(os.path.join(top, n), "rb").read(), zipfile.ZIP_DEFLATED)
shutil.rmtree(top)
PY
done

# ... and two pages: the class of basic-comparisons.jsp would have 31
mv "$T/webapps/tomcat-docs/jndi-datasource-examples-howto.html" "$T/webapps/tomcat-docs/jndi-datasource-howto.html"
mv "$T/webapps/tomcat-docs/printer/jndi-datasource-examples-howto.html" "$T/webapps/tomcat-docs/printer/jndi-datasource-howto.html"
grep -rl jndi-datasource-examples-howto "$T/webapps" | xargs sed -i 's/jndi-datasource-examples-howto/jndi-datasource-howto/g'
find "$T/webapps" -name 'basic-comparisons*' | while read -r f; do mv "$f" "$(dirname "$f")/$(basename "$f" | sed 's/basic-comparisons/basic-compare/')"; done
grep -rl basic-comparisons "$T/webapps" | xargs sed -i 's/basic-comparisons/basic-compare/g'

# Our Compiler for JSP, in place of the one that uses Ant
mkdir "$T/JAmiga"
cp "$SRC/Compiler.java" "$T/JAmiga/"
CP=$(find "$T/common/lib" "$T/bin" -name '*.jar' | tr '\n' ':')
javac -nowarn -source 1.4 -target 1.4 -cp "$CP" -d "$T/common/classes" "$SRC/Compiler.java" 2> "$WORK/log" ||
  { cat "$WORK/log" >&2; exit 1; }

mkdir -p "$T/webapps/amiga/WEB-INF/tags"
cp "$SRC/amiga/index.jsp" "$T/webapps/amiga/"
cp "$SRC/amiga/zeile.tag" "$T/webapps/amiga/WEB-INF/tags/"
cp -r "$SRC/Licenses" "$T/"
# The archive has no empty drawers, and Tomcat needs these
for d in logs temp work; do echo "This drawer is for files that Tomcat makes." > "$T/$d/empty"; done
cp "$SRC/Tomcat" "$D/"
sed "s/@VERSION@/$VERSION/g; s/@ARCHIVE@/$ARCHIVE/g" "$SRC/Tomcat.txt" | iconv -f UTF-8 -t ISO-8859-1 > "$D/Tomcat.txt"
chmod -R u+rwX,go+rX "$WORK/JAmiga"

(cd "$WORK" && jlha a level2.lha JAmiga) >/dev/null
python3 "$ROOT/ci/lha-level0.py" "$WORK/level2.lha" "$OUT/$ARCHIVE" JAmiga/Apps/Tomcat
rm -rf "${WORK:?}"
ls -l "$OUT/$ARCHIVE"
