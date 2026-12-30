#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Compares ci/ZoneTest.java in vamos with ci/zones.txt, the output of the JDK
# that made the files with the time zones (ci/TimeZones.java):
# ci/zone-test.sh <command that starts java> <directory for the results>
# ci/zone-test.sh jdk     writes ci/zones.txt with the JDK in JAVA_HOME
HERE=$(cd "$(dirname "$0")" && pwd); N=${N:-8}
if [ "$1" = jdk ]; then
  D=$(mktemp -d); "$JAVA_HOME/bin/javac" -nowarn -d "$D" "$HERE/ZoneTest.java"
  { "$JAVA_HOME/bin/java" -Duser.timezone=GMT -Duser.language=en -cp "$D" ZoneTest
    "$JAVA_HOME/bin/java" -cp "$D" ZoneTest all 0 1 | tail -n +2; } > "$HERE/zones.txt"
  rm -rf "$D"; exit
fi
RUN=$1; OUT=$2; mkdir -p "$OUT/classes"
"${JAVA_HOME:+$JAVA_HOME/bin/}javac" -nowarn -source 1.4 -target 1.4 -d "$OUT/classes" "$HERE/ZoneTest.java" 2>&1 | grep -A3 error:
$RUN -cp "$OUT/classes/" ZoneTest > "$OUT/dates.txt" 2>&1 &
for i in $(seq 0 $((N - 1))); do
  $RUN -cp "$OUT/classes/" ZoneTest all $i $N > "$OUT/all$i.txt" 2>&1 & [ $((i % 4)) = 2 ] && wait
done
wait
{ cat "$OUT/dates.txt"; for i in $(seq 0 $((N - 1))); do tail -n +2 "$OUT/all$i.txt"; done; } > "$OUT/all.txt"
if diff <(LC_ALL=C sort "$HERE/zones.txt") <(LC_ALL=C sort "$OUT/all.txt") > "$OUT/diff.txt"; then echo "time zones: $(wc -l < "$HERE/zones.txt") lines like the JDK"
else head -${LINES_MAX:-40} "$OUT/diff.txt"; exit 1; fi
