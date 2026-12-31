#!/bin/sh
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# The class library for the version with Java 17: modules of a JDK 17,
# unchanged. Its licence (GPL 2 with Classpath Exception) has to go with it,
# OUT/licence has the texts.
#   ci/java17-classes.sh OUT   -> OUT/lib/, conf/, licence/, release
# lib, conf and release belong beside the program java: lib/modules has the
# classes, the rest of lib/ time zones and certificates, conf/ settings.
set -eu
JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
mkdir -p "$1"
OUT=$(cd "$1" && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "${WORK:?}"' EXIT
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS || true
# Those without windows and what looks into the VM. Languages: those of the
# Amiga catalogs
MODULES=java.base,java.logging,java.net.http,java.xml,java.compiler,java.sql,java.naming,java.prefs,java.scripting,java.instrument,java.transaction.xa,jdk.unsupported,jdk.crypto.ec,jdk.httpserver,jdk.localedata,jdk.zipfs
LOCALES=en,de,fr,it,es,pt,nl,da,sv,no,fi,pl,cs,hu,sl,hr,tr,el,ru
# (jlink also adds the forms of java.lang.invoke that most programs need)
"$JDK17/bin/jlink" --endian big --add-modules "$MODULES" --include-locales="$LOCALES" --output "$WORK/jre"
rm -rf "${OUT:?}/licence" "${OUT:?}/lib" "${OUT:?}/conf"
mkdir "$OUT/lib"
cp -rL "$WORK/jre/lib/modules" "$WORK/jre/lib/jrt-fs.jar" "$WORK/jre/lib/tzdb.dat" "$WORK/jre/lib/security" "$OUT/lib"
cp -rL "$WORK/jre/conf" "$OUT/conf"
cp "$WORK/jre/release" "$OUT/release"
cp -rL "$WORK/jre/legal" "$OUT/licence"
chmod -R u+w "$OUT/lib" "$OUT/conf" "$OUT/licence"
ls -l "$OUT/lib/modules"
