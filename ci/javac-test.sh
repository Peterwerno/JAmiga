#!/bin/sh
# Runs the javac command (tools/javac.c, ecj.jar) under vamos.
# Expects src/java, build/libs, build/javac, classes.zip, extra.zip and ecj.jar (ci/ecj.sh).
# Usage: ci/javac-test.sh [68000|68020]
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
CPU=${1:-68020}
WORK=$(mktemp -d)
cp "$ROOT/src/java" "$ROOT/build/javac" "$ROOT/classes.zip" "$ROOT/extra.zip" "$ROOT/ecj.jar" "$ROOT/examples/Hallo.java" "$WORK/"
cd "$WORK"
mkdir -p src/p out
cat > src/A.java <<'JAVA'
import java.util.*;
public class A {
    interface Shape { int size(); }
    public static void main(String[] args) {
        assert args != null;
        List list = new ArrayList();
        for (int i = 3; i > 0; i--) list.add(new Integer(p.B.twice(i)));
        Collections.sort(list, new Comparator() {
            public int compare(Object a, Object b) { return ((Comparable) a).compareTo(b); }
        });
        Shape s = new Shape() { public int size() { return 7; } };
        System.out.println("A " + list + " " + s.size());
    }
}
JAVA
echo 'package p; public class B { public static int twice(int x) { return 2 * x; } }' > src/p/B.java
echo 'import org.w3c.dom.*; public class X { public static void main(String[] a) throws Exception { Document d = javax.xml.parsers.DocumentBuilderFactory.newInstance().newDocumentBuilder().newDocument(); d.appendChild(d.createElement("x1")); System.out.println(d.getDocumentElement().getTagName()); } }' > X.java
cat > T.java <<'JAVA'
public class T {
    public static void main(String[] args) {
        int x = args.length;
        assert x == 1 : "x is " + x;
        System.out.println("off");
    }
}
JAVA
echo 'public class Wrong { int x = "text"; Missing m; }' > Wrong.java
printf -- '-d out -nowarn\n"src/A.java"\n' > args

run() {
  rc=0
  timeout 200 vamos -C "$CPU" -m 8192 -s 64 -V "jam:$ROOT" -a libs:jam:build/libs \
    --set-var JAMIGALIBPATH=jam:build/libs/ -- "$@" > all.txt 2>&1 || rc=$?
  grep -v 'mem_alloc\|libmgr\|WARNING:  ' all.txt > result.txt || true
}
# description, wanted return code, wanted text ("" for no output at all)
check() {
  if [ "$rc" = "$2" ] && { [ -n "$3" ] && grep -q -e "$3" result.txt || [ -z "$3$(cat result.txt)" ]; }; then echo "ok   $1"
  else echo "FAIL $1: rc $rc"; cat result.txt; exit 1; fi
}
version() { od -An -tu1 -j7 -N1 "$1" | tr -d ' '; }

run javac Hallo.java;                         check "compile" 0 ""
run java Hallo;                               check "run the class" 0 "5050"
[ "$(version Hallo.class)" = 48 ]
run javac -d out -sourcepath src src/A.java;  check "-d, -sourcepath" 0 ""
[ -f out/p/B.class ]
run java -cp out/ A;                          check "run it" 0 '^A \[2, 4, 6\] 7'
rm -r out/*
run javac -cp src @args;                      check "@file" 0 ""
[ -f out/A.class ]
run javac X.java;                             check "classes in extra.zip" 0 ""
run java X;                                   check "run it" 0 "^x1"
run javac -target 1.1 -d out '*.jav' ;        check "pattern without files" 10 "no files match"
run javac -target 1.1 -d out 'H*.java';       check "pattern, -target 1.1" 0 ""
[ "$(version out/Hallo.class)" = 45 ]
run javac T.java;                             check "assert" 0 ""
run java T;                                   check "assertions are off" 0 "^off"
run java -ea T;                               check "java -ea, line numbers" 0 'T.main(T.java:4)'
run javac -d out Wrong.java;                  check "errors in the source" 10 "Missing cannot be resolved"
run javac nothing.java;                       check "missing file" 10 "file not found: nothing.java"
run javac -source 1.5 Hallo.java;             check "-source 1.5" 10 "Java 1.1 to 1.4"
run javac -bootclasspath classes.zip -d out Hallo.java; check "-bootclasspath" 0 ""
run javac -version;                           check "-version" 0 "^javac "
rm -rf "${WORK:?}"
echo "ALL OK"
