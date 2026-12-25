#!/bin/sh
# Builds ./ecj.jar, the compiler behind the javac command (tools/javac.c):
# the batch compiler of ECJ 2.1 (Eclipse JDT Core 2.1.0, Common Public
# License) without the parts for the Eclipse IDE, plus the start class in
# tools/ecj. The class files of ECJ are unchanged, but stored instead of
# compressed, which loads faster on the Amiga.
# Usage: ci/ecj.sh [<jdtcore-2.1.0.jar>]   (without it: from Maven Central;
# needs classes.zip from ci/classpath.sh, a JDK 8 javac on PATH, python3)
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
JAR=${1:-$WORK/jdtcore-2.1.0.jar}
if [ $# -eq 0 ]; then
  P=eclipse/jdtcore/2.1.0/jdtcore-2.1.0.jar
  # The second one is Google's copy of Maven Central (which answers 429 at times)
  curl -sSfL -o "$JAR" "https://repo1.maven.org/maven2/$P" ||
    curl -sSfL -o "$JAR" "https://maven-central.storage.googleapis.com/maven2/$P"
fi
echo "f3fdfd2f0afba808ca726c29e3c23056a2d2189f9d3a9a0f2a696fde71bef1c8  $JAR" | sha256sum -c --quiet
mkdir "$WORK/classes"
javac -nowarn -g:none -source 1.4 -target 1.4 -bootclasspath "$ROOT/classes.zip" -classpath "$JAR" \
  -d "$WORK/classes" "$ROOT/tools/ecj/de/jamiga/javac/Main.java" 2>&1 | grep -v '^Note:' || true
[ -f "$WORK/classes/de/jamiga/javac/Main.class" ]
python3 - "$JAR" "$WORK/classes" "$ROOT/release/CPL-1.0.txt" "$ROOT/ecj.jar" <<'PY'
import os, sys, zipfile
jar, classes, licence, dest = sys.argv[1:]
KEEP = ("org/eclipse/jdt/internal/compiler/", "org/eclipse/jdt/core/compiler/")
if os.path.exists(dest):
    os.remove(dest)
with zipfile.ZipFile(jar) as src, zipfile.ZipFile(dest, "w", zipfile.ZIP_STORED) as z:
    def add(name, data):
        z.writestr(zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0)), data)
    add("META-INF/MANIFEST.MF", "Manifest-Version: 1.0\r\nMain-Class: org.eclipse.jdt.internal.compiler.batch.Main\r\n\r\n")
    add("META-INF/ECJ-CPL.txt", open(licence, "rb").read())
    for i in src.infolist():
        if i.filename.startswith(KEEP) and not i.filename.endswith("/"):
            add(i.filename, src.read(i))
    for d, _, files in sorted(os.walk(classes)):
        for f in sorted(files):
            p = os.path.join(d, f)
            add(os.path.relpath(p, classes).replace(os.sep, "/"), open(p, "rb").read())
PY
rm -rf "${WORK:?}"
ls -l "$ROOT/ecj.jar"
