#!/bin/sh
# Runs the rmic command (tools/rmi.c, de.jamiga.rmi.Rmic) under vamos and
# RmiTest with its stubs on the JDK, which checks the class files strictly.
# Expects src/java, build/libs, build/rmic, classes.zip and extra.zip; JDK 8 on PATH.
# Usage: ci/rmic-test.sh [68000|68020]
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
CPU=${1:-68020}
WORK=$(mktemp -d)
cp "$ROOT/src/java" "$ROOT/build/rmic" "$ROOT/classes.zip" "$ROOT/extra.zip" "$WORK/"
cd "$WORK"
mkdir plain sub
javac -nowarn -source 1.4 -target 1.4 -d plain "$ROOT/ci/RmiTest.java" 2>/dev/null
cat > Bad.java <<'JAVA'
interface I extends java.rmi.Remote { void x(); }
public class Bad implements I { public void x() { } }
JAVA
mkdir -p p
echo 'package p; public class Empty implements java.rmi.Remote { }' > Empty.java
javac -nowarn -source 1.4 -target 1.4 -d . Bad.java Empty.java 2>/dev/null
cp -r plain stubs

# wanted return code, wanted text ("" for no output at all), command
check() {
  want=$1; text=$2; shift 2; rc=0
  timeout 60 vamos -C "$CPU" -m 8192 -s 64 -V "jam:$ROOT" -a libs:jam:build/libs \
    --set-var JAMIGALIBPATH=jam:build/libs/ -- "$@" > all.txt 2>&1 || rc=$?
  grep -v 'mem_alloc\|libmgr\|WARNING:  ' all.txt > result.txt || true
  if [ "$rc" = "$want" ] && { [ -n "$text" ] && grep -q -e "$text" result.txt || [ -z "$text$(cat result.txt)" ]; }; then echo "ok   $*"
  else echo "FAIL $*: rc $rc"; cat result.txt; exit 1; fi
}
check 0 "" rmic -classpath plain -d stubs -keep 'RmiTest$ServiceImpl' RmiTest.CounterImpl 'RmiTest$CallbackImpl'
check 0 "wrote p/Empty_Stub.class" rmic -verbose p.Empty
check 10 "x must throw java.rmi.RemoteException" rmic Bad
check 10 "class not found: Nothing" rmic Nothing
check 10 "is an interface" rmic -classpath plain -d sub 'RmiTest$Service'
check 10 "the drawer does not exist" rmic -d nowhere p.Empty
check 10 "Usage" rmic
# The source of -keep is what the class files do
mkdir source; cp -r plain/. source/
javac -nowarn -source 1.4 -target 1.4 -cp plain -d source stubs/*_Stub.java 2>/dev/null
for d in plain stubs source; do java -Xverify:all -cp $d RmiTest 2>/dev/null > $d.txt; done
grep -q '^DONE' plain.txt
diff stubs.txt source.txt
diff plain.txt stubs.txt
java -verbose:class -cp stubs RmiTest 2>/dev/null | grep -q 'RmiTest$ServiceImpl_Stub'
echo "ok   RmiTest with the stubs"
rm -rf "$WORK"
