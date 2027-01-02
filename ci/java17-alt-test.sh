#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Keys with Alt in text fields with the version for Java 17, in ci/os4run
# (after ci/build-ppc.sh): ci/AltTest17.java gets Shift+Alt+2 and others.
# CLASSES: a drawer of ci/java17-classes.sh, if that is there already; JAVA: the VM.
#   ci/java17-alt-test.sh
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
export JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS
J=$WORK/Java17
mkdir -p "$J"
if [ -n "${CLASSES:-}" ]; then cp -rs "$(cd "$CLASSES" && pwd)/." "$J/"
else "$ROOT/ci/java17-classes.sh" "$J" || exit 1; fi
rm -rf "$J/test" "$J/java"
"$JDK17/bin/javac" -d "$J/test" "$ROOT/ci/AltTest17.java" || exit 1
cp "${JAVA:-$ROOT/out/ppc-amigaos-17/java}" "$J/java" || exit 1
# The steps wait for the word of the program
printf 'read %s/go\n' "$WORK" > "$WORK/input"
# a, Shift+Alt+2, Alt+[, b, Alt+D (the menu); then @ in the other two
cat > "$WORK/keys" <<K
key 0x20
key 0x02 17
key 0x1a 16
key 0x35
key 0x22 16
wait 6500
key 0x02 17
wait 4000
key 0x02 17
wait 100
K
(cd "$J" && OS4RUN_INPUT=$WORK/input OS4JAVA="$J/java" PATH="$ROOT/ci/os4run/bin:$PATH" \
  timeout 60 vamos -V "jam:$J" -- java -cp test AltTest17 2>&1 | grep --line-buffered -v '^os4run: ' |
  while read -r l; do echo "$l"; [ "$l" != ready ] || mv "$WORK/keys" "$WORK/go"; done) > "$WORK/out.txt"
diff - "$WORK/out.txt" <<'T' && echo "Keys with Alt: OK"
ready
JTextField: a@[b
Menu open: true
JTextArea: @
TextField: @
T
