#!/bin/sh
# Runs ci/LoaderTest.java with the JDK and under vamos: the output must be
# the same. Expects src/java, build/libs and classes.zip.
# Usage: ci/loader-test.sh [68000|68020 ...]
set -eu
cd "$(dirname "$0")/.."
WORK=$(mktemp -d)
mkdir "$WORK/plugin" "$WORK/test"
javac -nowarn -source 1.4 -target 1.4 -bootclasspath classes.zip -d "$WORK/plugin" ci/loadertest/*.java 2>/dev/null
rm "$WORK/plugin/plug/Gone.class"
(cd "$WORK/plugin" && jar cf ../plugin.jar .)
javac -nowarn -source 1.4 -target 1.4 -bootclasspath classes.zip -d "$WORK/test" ci/LoaderTest.java 2>/dev/null
java -cp "$WORK/test" LoaderTest "$WORK/plugin.jar" > "$WORK/jdk.txt"
rm -rf loader-out && mkdir loader-out && cp "$WORK/plugin.jar" loader-out/ && cp -r "$WORK/test" loader-out/
for run in ${*:-68000 68020}; do
  for jit in on off; do
    timeout 300 vamos -C "$run" -m 8192 -s 64 -V jam:"$PWD" -a libs:jam:build/libs \
      --set-var JAMIGALIBPATH=jam:build/libs/ --set-var JAMIGAJIT=$jit -- src/java -cp loader-out/test/ LoaderTest loader-out/plugin.jar 2>&1 |
      grep -v 'mem_alloc\|WARNING' > "$WORK/vm.txt" || true
    diff "$WORK/jdk.txt" "$WORK/vm.txt"
    echo "LoaderTest $run, JIT $jit: OK"
  done
done
rm -rf "$WORK" loader-out
