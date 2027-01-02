#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Makes index.zip for ci/make-netbeans29.sh: NetBeans reads all classes of a new
# Java before it runs the first program (3 minutes on AmigaOS 4.1 in QEMU). Here
# it does so in ci/os4run, and release/netbeans29/Index.java puts the result into
# its cache on the Amiga. It fits only one lib/modules, so make it again for
# each release (other files: NetBeans reads the classes itself, as before).
# Needs ci/build-ppc.sh, qemu-ppc-static, a JDK 17 and zip. Takes 3 minutes.
#   ci/netbeans29-index.sh <drawer with lib and conf> <index.zip> [netbeans-29-bin.zip]
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
LIBRARY=$(cd "$1" && pwd)
OUT=$(realpath "$2")
WORK=$(mktemp -d)
VM=
stop() { [ -z "$VM" ] || kill "$VM" 2>/dev/null || true; rm -rf "${WORK:?}"; }
trap stop EXIT
N=$WORK/NetBeans-29
P=$N/Projects/Index
mkdir -p "$WORK/classes" "$P/nbproject" "$P/src/index" "$N/user/config/Preferences/org/netbeans/modules" "$WORK/out"
"$JDK17/bin/javac" --release 17 -encoding UTF-8 -d "$WORK/classes" "$ROOT"/release/netbeans29/*.java
cp "$ROOT/release/netbeans29/parts.txt" "$WORK/classes"
"$JDK17/bin/jar" cfm "$N/start.jar" "$ROOT/release/netbeans29/manifest.txt" -C "$WORK/classes" .
"$JDK17/bin/java" -cp "$N/start.jar" Holen ${3:+FROM "$(realpath "$3")"} | tail -1
cp "${OS4JAVA:-$ROOT/out/ppc-amigaos-17/java}" "$WORK/java"
cp -rL "$LIBRARY/lib" "$LIBRARY/conf" "$LIBRARY/release" "$WORK"
chmod -R u+w "$WORK"
# A project that is open from the start
cat > "$P/nbproject/project.xml" <<X
<?xml version="1.0" encoding="UTF-8"?>
<project xmlns="http://www.netbeans.org/ns/project/1">
    <type>org.netbeans.modules.java.j2seproject</type>
    <configuration>
        <data xmlns="http://www.netbeans.org/ns/j2se-project/3">
            <name>Index</name>
            <source-roots><root id="src.dir"/></source-roots>
            <test-roots/>
        </data>
    </configuration>
</project>
X
cat > "$P/nbproject/project.properties" <<X
build.classes.dir=build/classes
build.dir=build
javac.classpath=
javac.source=17
javac.target=17
platform.active=default_platform
run.classpath=\${build.classes.dir}
src.dir=src
X
echo 'package index; class Index { }' > "$P/src/index/Index.java"
printf 'openProjectsURLs.0=file:/SYS:/NetBeans-29/Projects/Index/\nopenProjectsDisplayNames.0=Index\n' > "$N/user/config/Preferences/org/netbeans/modules/projectui.properties"
echo "wait 600000" > "$WORK/input"
(cd "$WORK" && OS4RUN_MEM=512 OS4RUN_INPUT="$WORK/input" OS4RUN_ASSIGN=libs=/tmp exec qemu-ppc-static "${OS4RUN:-$ROOT/out/os4run}" ./java -jar /SYS:/NetBeans-29/start.jar) > "$WORK/log" 2>&1 &
VM=$!
LOG=$N/user/var/log/messages.log
for i in $(seq 600); do
  sleep 1
  grep -q 'Complete indexing of .* source roots' "$LOG" 2>/dev/null && break
  kill -0 $VM 2>/dev/null || { tail -20 "$WORK/log"; exit 1; }
done
grep 'Complete indexing' "$LOG" || { echo "NetBeans has not read the classes"; exit 1; }
sleep 3
kill $VM; wait $VM 2>/dev/null || true; VM=
"$JDK17/bin/java" -cp "$N/start.jar" Index "$N/user/cache" "$WORK/lib/modules" "$WORK/out"
[ -s "$WORK/out/java.base/java/15/crc.properties" ]
rm -f "$OUT"
(cd "$WORK/out" && find . -type f | sed 's|^\./||' | sort | TZ=UTC zip -q9X "$OUT" -@)
ls -l "$OUT"
