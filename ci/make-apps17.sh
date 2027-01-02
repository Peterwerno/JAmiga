#!/bin/sh
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Builds the archive with the programs by other authors for Java 17:
# JAmiga-Apps-<version>.lha. It unpacks to the drawer Apps, which belongs into
# JAmiga-17-68k or JAmiga-17-ppc of ci/make-release17.sh, and is the same for
# all. JAmiga-Apps-<version>-src.zip has the sources their licenses ask for.
# The programs are those of the release 1.4.2 (ci/make-apps.sh on the branch
# 1.4 builds them), only the guides are new. Instead of NetBeans 3.5.1 there is
# a script that starts NetBeans 29 from its drawer (ci/make-netbeans29.sh), and
# there is the mail program Pooka (ci/pooka.sh).
# Usage: [CACHE=<dir>] ci/make-apps17.sh <out-dir>
# CACHE: a folder with files downloaded before
# Needs jlha (Debian/Ubuntu: jlha-utils), zip and what ci/pooka.sh needs.
set -eu
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
ROOT=$(cd "$(dirname "$0")/.." && pwd)
VERSION=$(sed -n 's/^#define JAMIGA_VERSION_NUMBER "\(.*\)"/\1/p' "$ROOT/config.h")
ARCHIVE=JAmiga-Apps-$VERSION.lha SOURCES=JAmiga-Apps-$VERSION-src.zip
WORK=$(mktemp -d)
trap 'rm -rf "${WORK:?}"' EXIT
fetch() {
  if [ -f "${CACHE:-}/$1" ]; then cp "$CACHE/$1" "$WORK/"
  else curl -fsSL --retry 5 --retry-all-errors -o "$WORK/$1" "https://github.com/Peterwerno/JAmiga/releases/download/v1.4.2/$1"; fi
  echo "$2  $WORK/$1" | sha256sum -c --quiet
}
fetch JAmiga-Apps-1.4.2.lha d04358973dd95e1d44cb5a3df632068b1429f5b18e79ca5e3748625ed6d82ea3
fetch JAmiga-Apps-1.4.2-src.zip 20a7a0828cc37addc526535af8dbd0a83f49eb39c262225994a2a2d1af1ef4bf

mkdir "$WORK/old"
(cd "$WORK/old" && jlha xq ../JAmiga-Apps-1.4.2.lha) > /dev/null
mv "$WORK/old/JAmiga/Apps" "$WORK/old/JAmiga/Apps.info" "$WORK/"
D=$WORK/Apps
rm "$D"/NetBeans* "$D"/nb*
sed "s/@VERSION@/$VERSION/" "$ROOT/release/apps/NetBeans-29" > "$D/NetBeans-29"
cp "$ROOT/release/icons/NetBeans29.info" "$D/NetBeans-29.info"
CACHE=${CACHE:-} "$ROOT/ci/pooka.sh" "$D/Big" "$WORK/src"
LINE=$(sed -n 's/^Pooka //p' "$ROOT/release/apps/big.txt")
printf '.KEY args/F\n.BRA {\n.KET }\nCD Big/Pooka\n///java %s {args}\nCD //\n' "$LINE" > "$D/Pooka"
cp "$ROOT/release/icons/Pooka.info" "$D/"
python3 "$ROOT/ci/apps17-guide.py" "$ROOT/release/apps" "$D" "$VERSION" "$ARCHIVE" "$SOURCES"
(cd "$WORK" && jlha a level2.lha Apps Apps.info) > /dev/null
python3 "$ROOT/ci/lha-level0.py" "$WORK/level2.lha" "$OUT/$ARCHIVE" $(cd "$WORK" && grep -sl -d skip '^\.KEY ' Apps/*)
(cd "$WORK/src" && zip -q -r -0 "$WORK/JAmiga-Apps-1.4.2-src.zip" ./*)
cp "$WORK/JAmiga-Apps-1.4.2-src.zip" "$OUT/$SOURCES"
ls -l "$OUT/$ARCHIVE" "$OUT/$SOURCES"
