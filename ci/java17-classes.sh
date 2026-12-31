#!/bin/sh
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# The class library for the version with Java 17: the module java.base of a
# JDK 17, unchanged, as a ZIP file. Its licence (GPL 2 with Classpath
# Exception) has to go with it, OUT/licence has the texts. lib/ (time zones,
# certificates) and conf/ (settings) belong beside the program java.
#   ci/java17-classes.sh OUT   -> OUT/java17.zip, lib/, conf/, licence/
set -eu
JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS || true
# (jlink also adds the forms of java.lang.invoke that most programs need)
"$JDK17/bin/jlink" --add-modules java.base --output "$WORK/jre"
"$JDK17/bin/jimage" extract --dir "$WORK/classes" "$WORK/jre/lib/modules"
rm -f "$OUT/java17.zip"
(cd "$WORK/classes/java.base" && zip -q -9 -r -X "$OUT/java17.zip" .)
rm -rf "$OUT/licence" "$OUT/lib" "$OUT/conf"
mkdir "$OUT/lib"
cp -rL "$WORK/jre/lib/tzdb.dat" "$WORK/jre/lib/security" "$OUT/lib"
cp -rL "$WORK/jre/conf" "$OUT/conf"
chmod -R u+w "$OUT/lib" "$OUT/conf"
cp -rL "$WORK/jre/legal/java.base" "$OUT/licence"
ls -l "$OUT/java17.zip"
