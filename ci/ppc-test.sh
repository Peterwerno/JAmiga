#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Tests the native version for AmigaOS 4 under Linux with ci/os4run (no
# windows, no network): the results must be those of the JDK.
# Needs ci/build-ppc.sh, classes.zip and extra.zip of ci/classpath.sh, a JDK 8
# and qemu-ppc-static.
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
cp classes.zip extra.zip lines.dat "$WORK/"
javac -nowarn -encoding ISO-8859-1 -source 1.4 -target 1.4 -bootclasspath classes.zip:extra.zip -d "$WORK" ci/{StartTest,JitTest,FloatTest,ObjectTest,NativeTest,InlineTest,InitTest,FieldTest,PathTest,RefTest,GarbageTest,ThreadTest,RegexTest,BigDecimalTest,XmlTest,HoldTest}.java 2>&1 | grep error
errors=0
java_ppc() { (cd "$WORK" && PATH="$ROOT/ci/os4run/bin:$PATH" timeout 120 vamos -V "jam:$ROOT" -- java -cp "" "$@" 2>&1); }
result() {
  if [ "$1" = 0 ]; then echo "ok    $2"; else echo "WRONG $2"; errors=$((errors + 1)); fi
}
java_ppc -version | tee "$WORK/version.txt"
grep -q 'native PowerPC' "$WORK/version.txt"; result $? "java -version"
# The same as with the JDK (which needs a large stack for the long text of RegexTest)
for t in "FloatTest check" "InlineTest check" InitTest FieldTest PathTest RegexTest BigDecimalTest XmlTest; do
  java -Xss16m -cp "$WORK" $t > "$WORK/jdk.txt" 2>/dev/null
  java_ppc $t > "$WORK/ppc.txt"
  diff "$WORK/jdk.txt" "$WORK/ppc.txt" | head -20
  [ -s "$WORK/ppc.txt" ] && cmp -s "$WORK/jdk.txt" "$WORK/ppc.txt"; result $? "$t"
done
# Class files newer than Java 1.4
javac -nowarn -source 1.8 -target 1.8 -d "$WORK" ci/DefaultTest.java
java -cp "$WORK" DefaultTest > "$WORK/jdk.txt"
for jit in on t1 off; do
  (export JAMIGAJIT=$jit; java_ppc DefaultTest) > "$WORK/ppc.txt"
  diff "$WORK/jdk.txt" "$WORK/ppc.txt" | head -20
  [ -s "$WORK/ppc.txt" ] && cmp -s "$WORK/jdk.txt" "$WORK/ppc.txt"; result $? "DefaultTest, JAMIGAJIT=$jit"
done
# Random programs, each method translated at once, after three calls or never
RANDOM_FROM=${RANDOM_FROM:-1} RANDOM_TO=${RANDOM_TO:-20}
for i in $(seq $RANDOM_FROM $RANDOM_TO); do python3 ci/random-java.py $i > "$WORK/F$i.java"; done
(cd "$WORK" && javac -nowarn -source 1.4 -target 1.4 -bootclasspath classes.zip:extra.zip F*.java 2>&1 | grep -A2 error)
wrong=0
for i in $(seq $RANDOM_FROM $RANDOM_TO); do
  java -Xint -cp "$WORK" F$i > "$WORK/jdk.txt" 2>&1
  case $((i % 4)) in 0) jit=off;; 1) jit=t3;; *) jit=t1;; esac
  (export JAMIGAJIT=$jit; java_ppc F$i) > "$WORK/ppc.txt"
  cmp -s "$WORK/jdk.txt" "$WORK/ppc.txt" || { echo "random-java.py $i, JAMIGAJIT=$jit: another result"; wrong=1; }
done
result $wrong "random programs $RANDOM_FROM to $RANDOM_TO"
# These know themselves what is right. The second time with little memory, a
# change of tasks every 0.3 ms and all methods translated at once
for small in "" "OS4RUN_MEM=14 OS4RUN_TICK=300 JAMIGAJIT=t1"; do
  for t in JitTest "ObjectTest check" "NativeTest check" RefTest ThreadTest "HoldTest 5"; do
    env $small true && (export $small x=; java_ppc $t) > "$WORK/ppc.txt"
    grep -qE '^(ALL OK|0 errors)' "$WORK/ppc.txt"; rc=$?
    [ $rc = 0 ] || tail -20 "$WORK/ppc.txt"
    result $rc "$t $small"
  done
done
(export OS4RUN_MEM=16; java_ppc GarbageTest 0 500) > "$WORK/ppc.txt"
grep -q '^ALL OK' "$WORK/ppc.txt"; result $? GarbageTest
echo "$errors errors"
[ $errors = 0 ]
