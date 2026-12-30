#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Compares ci/EncodingTest.java in vamos with the JDK (JAVA_HOME, 8):
# ci/encoding-test.sh <command that starts java> <directory for the results>
# The command gets the arguments of java, such as ci/vamos.sh; the directory
# must be one for the Amiga, too (relative).
RUN=$1; OUT=$2; HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$OUT/classes"
"$JAVA_HOME/bin/javac" -nowarn -source 1.4 -target 1.4 -d "$OUT/classes" "$HERE/EncodingTest.java" 2>&1 | grep -A3 error:
PARTS=("names" "xml" "streams 0 3" "streams 1 3" "streams 2 3")
for i in 0 1 2 3 4 5 6 7; do PARTS+=("all $i 8"); done
one() {
  "$JAVA_HOME/bin/java" -Dfile.encoding=ISO-8859-1 -cp "$OUT/classes" EncodingTest $2 > "$OUT/$1.jdk" 2>/dev/null
  $RUN -cp "$OUT/classes/" EncodingTest $2 > "$OUT/$1.txt" 2>&1
  diff "$OUT/$1.jdk" "$OUT/$1.txt" > "$OUT/$1.diff" && [ -s "$OUT/$1.jdk" ]
}
n=0
for i in "${!PARTS[@]}"; do
  one $i "${PARTS[$i]}" & PIDS[$i]=$!
  n=$((n + 1)); [ $((n % ${JOBS:-4})) = 0 ] && for k in $(seq $((n - ${JOBS:-4})) $((n - 1))); do wait ${PIDS[$k]} || BAD="$BAD $k"; done
done
for k in $BAD; do echo "different: EncodingTest ${PARTS[$k]}"; head -20 "$OUT/$k.diff"; done
[ -z "$BAD" ] && echo "encodings: ${#PARTS[@]} parts like the JDK"
