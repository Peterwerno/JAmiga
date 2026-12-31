#!/bin/sh
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Makes Testlauf17.jar, the tests of ci/java17 for an Amiga (java -jar):
#   ci/java17-report.sh OUT/Testlauf17.jar
set -eu
JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
trap 'rm -rf "${WORK:?}"' EXIT
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS || true
"$JDK17/bin/javac" -nowarn -encoding UTF-8 -d "$WORK" "$ROOT"/ci/java17/*.java "$ROOT/ci/Testlauf17.java"
(cd "$WORK" && "$JDK17/bin/java" -cp . Testlauf17 .)
"$JDK17/bin/jar" cfe "$1" Testlauf17 -C "$WORK" .
