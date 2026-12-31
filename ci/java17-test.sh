#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Tests the version with Java 17 (AmigaOS 4) under Linux with ci/os4run: the
# results must be those of the JDK. Needs ci/build-ppc.sh and a JDK 17.
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
export JDK17
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS
"$ROOT/ci/java17-classes.sh" "$WORK" || exit 1
"$JDK17/bin/javac" -encoding UTF-8 -d "$WORK/test" "$ROOT"/ci/java17/*.java || exit 1
# (PROGDIR: is the directory of the program, lib/ and conf/ are there)
cp "$ROOT/out/ppc-amigaos-17/java" "$WORK/java" || exit 1
errors=0
for t in "$ROOT"/ci/java17/*.java; do
  t=$(basename "$t" .java)
  (cd "$WORK" && "$JDK17/bin/java" -cp test "$t") > "$WORK/jdk.txt"
  for jit in on t1 off; do
    (cd "$WORK" && OS4JAVA="$WORK/java" JAMIGAJIT=$jit PATH="$ROOT/ci/os4run/bin:$PATH" \
      timeout 120 vamos -V "jam:$WORK" -- java -cp test "$t" 2>&1) > "$WORK/ppc.txt"
    if [ -s "$WORK/ppc.txt" ] && cmp -s "$WORK/jdk.txt" "$WORK/ppc.txt"; then echo "ok    $t, JAMIGAJIT=$jit"
    else
      echo "WRONG $t, JAMIGAJIT=$jit"
      diff "$WORK/jdk.txt" "$WORK/ppc.txt" | head -20
      errors=$((errors + 1))
    fi
  done
done
echo "$errors errors"
[ $errors = 0 ]
