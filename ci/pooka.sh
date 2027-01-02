#!/bin/sh
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Builds the drawer of the mail program Pooka 1.1 (GPL 2) from its sources.
# Usage: [CACHE=<dir>] ci/pooka.sh <dir> [<dir for the sources>]
# CACHE: a folder with files downloaded before (SourceForge limits how often)
# With a second folder, all sources that its licenses ask for go there.
# Needs a JDK 8 on PATH, curl, unzip, tar, patch and python3. Compiled against
# the classes of JAmiga for Java 1.4 (ci/classpath.sh, WITH_AWT=1), or those of
# release 1.4.3 when they are not built (then also jlha).
#
# The package of 2006 has libraries of Sun that must not be passed on alone.
# Here are the free versions instead, and the smaller libraries are compiled,
# too. examples/apps/pooka/pooka.patch has all changes ("JAmiga:"). The sources
# have line ends of DOS here and there; the patch expects them without.
set -eu
mkdir -p "$1" "${2:-$1}"
OUT=$(cd "$1" && pwd)
SRC=${2:+$(cd "$2" && pwd)}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "${WORK:?}"' EXIT
cd "$WORK"

fetch() { # file, sha256, URL
  if [ -n "${CACHE:-}" ] && [ -f "$CACHE/$1" ] && echo "$2  $CACHE/$1" | sha256sum -c --quiet 2>/dev/null; then
    cp "$CACHE/$1" .
    return
  fi
  curl -fsSL --retry 5 --retry-delay 5 --retry-all-errors -o "$1" "$3"
  echo "$2  $1" | sha256sum -c --quiet
}
SF=https://downloads.sourceforge.net/project
# (the mirror of Maven Central that does not limit how often)
MAVEN=https://maven-central.storage.googleapis.com/maven2
fetch pooka_11_060227.jar 5613c94b0b015e0543759bc60eaf887c4d5f9b46efbf3e8354bb5813518ebc9e "$SF/pooka/Pooka-1.1%20%28jdk1.4%29/060227/pooka_11_060227.jar"
fetch pooka_src_060227.jar 6f96482aa9b41a6d113c277ca7b7c6acd2e51c5c4d2bb927e8bf2d3918e5caa5 "$SF/pooka/Pooka-1.1%20%28jdk1.4%29/060227/pooka_src_060227.jar"
fetch javamail-crypto-src_060622.jar fab53a625904054d0130679ebe95e9fb495689be0bf4b0d70a96eb58b072d981 $SF/javamail-crypto/javamail-crypto/0.5.3/javamail-crypto-src_060622.jar
fetch javamaildir-0.6.tar.gz a0eb03e767b0c719f984c49b9e15539c92f9e19c9e772ae85284eb51b32b36d4 $SF/javamaildir/javamaildir/javamaildir-0.6/javamaildir-0.6.tar.gz
fetch javax.mail-1.4.7.jar f56957fcc9a91d011acec066100f6acfe3c130e325db552b8ea26118e1d07029 $MAVEN/com/sun/mail/javax.mail/1.4.7/javax.mail-1.4.7.jar
fetch activation-1.1.1.jar ae475120e9fcd99b4b00b38329bd61cdc5eb754eee03fe66c01f50e137724f99 $MAVEN/javax/activation/activation/1.1.1/activation-1.1.1.jar
fetch javahelp-2.0.05.jar fcf4922d38ff85184f1d2328317bb60826e14da948abd606ee3d5b8c6a70debd $MAVEN/javax/help/javahelp/2.0.05/javahelp-2.0.05.jar

if [ -f "$ROOT/classes.zip" ] && [ -f "$ROOT/swing.zip" ] && [ -f "$ROOT/extra.zip" ]; then
  CLASSES=$ROOT
else
  fetch JAmiga-1.4.3-AmigaOS4.lha bc627d6650f6543f09de93017ea9ed7affcf50f9fbab349870f2e82f2db3c05b https://github.com/Peterwerno/JAmiga/releases/download/v1.4.3/JAmiga-1.4.3-AmigaOS4.lha
  mkdir release
  (cd release && jlha xq ../JAmiga-1.4.3-AmigaOS4.lha) > /dev/null
  CLASSES=$WORK/release/JAmiga
fi

mkdir package pooka crypto maildir classes
unzip -q pooka_11_060227.jar -d package
unzip -q pooka_src_060227.jar 'net/*' -d pooka
# (the JAR of the program has the sources of the mbox provider)
unzip -q pooka_11_060227.jar 'dog/*.java' -d pooka
unzip -q javamail-crypto-src_060622.jar 'src/net/*.java' -d crypto
cp -r crypto/src/net pooka/
tar xzf javamaildir-0.6.tar.gz -C maildir
cp -r maildir/src/net pooka/
find pooka -type f \( -name '*.java' -o -name '*.properties' \) -exec sed -i 's/\r$//' {} +
(cd pooka && patch -s -p1 --no-backup-if-mismatch < "$ROOT/examples/apps/pooka/pooka.patch")

find pooka -name '*.java' > files
javac -nowarn -source 1.4 -target 1.4 -encoding ISO-8859-1 -d classes \
  -bootclasspath "$CLASSES/classes.zip:$CLASSES/swing.zip:$CLASSES/extra.zip" \
  -cp javax.mail-1.4.7.jar:activation-1.1.1.jar:javahelp-2.0.05.jar @files 2> log || { cat log >&2; exit 1; }
(cd pooka && find net -type f ! -name '*.java' ! -name '*.class') > files
while read -r f; do mkdir -p "classes/$(dirname "$f")"; cp "pooka/$f" "classes/$f"; done < files
rm classes/net/suberic/pooka/conf/Pooka.iconset.crystalclear.properties
cp -r package/org classes/
mkdir classes/META-INF Pooka Pooka/Licenses
cp package/META-INF/javamail.providers classes/META-INF/
python3 -I - Pooka/pooka.jar classes <<'PY'
import os, sys, zipfile
jar, top = sys.argv[1:]
names = sorted(os.path.relpath(os.path.join(d, f), top) for d, _, files in os.walk(top) for f in files)
with zipfile.ZipFile(jar, 'w', zipfile.ZIP_DEFLATED) as z:
    for n in names:
        z.writestr(zipfile.ZipInfo(n, (2027, 1, 2, 0, 0, 0)), open(os.path.join(top, n), 'rb').read(), zipfile.ZIP_DEFLATED)
PY
cp javax.mail-1.4.7.jar Pooka/mail.jar
cp activation-1.1.1.jar Pooka/activation.jar
cp javahelp-2.0.05.jar Pooka/jh.jar
iconv -f UTF-8 -t ISO-8859-1 "$ROOT/release/apps/Pooka.txt" > Pooka/README
tr -d '\r' < pooka/net/suberic/pooka/COPYING > Pooka/Licenses/GPL
cp "$ROOT/LICENSE" Pooka/Licenses/LGPL
unzip -p javax.mail-1.4.7.jar META-INF/LICENSE.txt | tr -d '\r' > Pooka/Licenses/CDDL-and-GPL
for f in Pooka/Licenses/*; do [ -s "$f" ] || { echo "empty: $f" >&2; exit 1; }; done
chmod -R u+rwX,go+rX Pooka
rm -rf "${OUT:?}/Pooka"
mv Pooka "$OUT/"

if [ -n "$SRC" ]; then
  fetch javax.mail-1.4.7-sources.jar 32504c1dff4652fa91a1a252b00336613089f5ef7525ff5ce1085049d39d48ad $MAVEN/com/sun/mail/javax.mail/1.4.7/javax.mail-1.4.7-sources.jar
  fetch activation-1.1.1-sources.jar 8f0625a411700ec64163f8d4bba860475519acb9799f47139c7f49740fd93703 $MAVEN/javax/activation/activation/1.1.1/activation-1.1.1-sources.jar
  fetch javahelp-2.0.05-sources.jar a6c4fd6d86d2002609c5d1753378304255f2bbcf0c5055efd5025b4ead3184f9 $MAVEN/javax/help/javahelp/2.0.05/javahelp-2.0.05-sources.jar
  mkdir -p "$SRC/pooka-jamiga"
  # (without the libraries of Sun: of the package only the mbox provider and the icons)
  (cd maildir && tar czf "$SRC/pooka-jamiga/javamaildir-0.6-src.tar.gz" AUTHORS COPYING build.xml src)
  jar cfM "$SRC/pooka-jamiga/pooka-package-parts.zip" -C package org -C package dog -C package META-INF/javamail.providers
  cp pooka_src_060227.jar javamail-crypto-src_060622.jar ./*-sources.jar \
    "$ROOT/ci/pooka.sh" "$ROOT/examples/apps/pooka/pooka.patch" "$SRC/pooka-jamiga/"
fi
du -sh "$OUT/Pooka"
