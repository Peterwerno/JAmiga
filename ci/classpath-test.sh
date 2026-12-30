#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Class-Path in the manifests of JARs (ci/ClassPathTest.java): makes the JARs
# and compares <command that starts java> with the JDK (JAVA_HOME, 8).
# ci/classpath-test.sh <directory for the JARs> <command> ...   (such as ci/vamos.sh, whole path)
# The command runs in the directory of the JARs.
OUT=$1; shift; HERE=$(cd "$(dirname "$0")" && pwd); PATH=$JAVA_HOME/bin:$PATH
mkdir -p "$OUT/classes" "$OUT/src/three" "$OUT/lib/more" "$OUT/lib/with space" "$OUT/lib/folder"
cd "$OUT" || exit 1
ln -sf "$HERE"/../classes.zip "$HERE"/../extra.zip .
for c in One Two Four Five; do echo "public class $c { public String toString() { return \"I am $c\"; } }" > src/$c.java; done
echo 'package three; public class Three { public String toString() { return "Three of " + getClass().getPackage(); } }' > src/three/Three.java
javac -nowarn -source 1.4 -target 1.4 -d classes "$HERE/ClassPathTest.java" src/*.java src/three/*.java 2>&1 | grep -A3 error:
printf 'in two' > data.txt; printf 'in a folder' > lib/folder/dir.txt
# (the second name is over the end of a line of 72 letters)
printf 'Main-Class: ClassPathTest\nClass-Path: lib/missing/this-is-not-there-but-has-a-long-name.jar lib/one.jar ./lib/folder/\n' > m; jar cfm main.jar m -C classes ClassPathTest.class
printf 'class-path: more/two.jar with%%20space/four.jar\n' > m; jar cfm lib/one.jar m -C classes One.class
printf 'Class-Path: ../one.jar ../three.jar\n' > m; jar cfm lib/more/two.jar m -C classes Two.class data.txt
jar cf test.jar -C classes ClassPathTest.class
jar cf lib/three.jar -C classes three
jar cf "lib/with space/four.jar" -C classes Four.class
cp classes/Five.class lib/folder/
for a in "-jar main.jar" "-cp main.jar ClassPathTest" "-cp test.jar ClassPathTest lib/one.jar" "-cp test.jar ClassPathTest main.jar"; do
  java $a > jdk.txt 2>/dev/null; "$@" $a > jam.txt 2>&1
  if diff jdk.txt jam.txt && [ -s jdk.txt ]; then echo "java $a: like the JDK"; else BAD=1; fi
done
exit ${BAD:-0}
