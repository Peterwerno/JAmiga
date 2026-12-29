#!/bin/sh
# java.rmi in FS-UAE (like ci/ssl-test.sh): ci/RmiTest.java alone, as client of
# the JDK on this computer and as its server, and ci/ActivationTest.java with
# the command rmid. All must print the same as with the JDK.
# Expects src/java, build/libs, build/rmid, classes.zip, swing.zip, extra.zip;
# JDK 8 on PATH (or up to 14: ActivationTest needs its rmid).
# Usage: AROS_FILES=<dir> ci/rmi-test.sh   Results go to rmi-out/.
# CPU=68030, 68040 or 68060: with that processor, results in rmi-out-<CPU>/ (see ci/fs-uae/cpu.sh).
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
OUT=$ROOT/rmi-out${CPU:+-$CPU}
SCREEN=${SCREEN:-95}
# Four ports from here on
PORT=${PORT:-4200}
T=$WORK/dh0/test
mkdir -p "$OUT" "$WORK/dh0/Libs" "$WORK/dh0/S" "$WORK/dh0/out" "$T"
rm -f "$OUT"/*
cp "$ROOT/src/java" "$ROOT/build/rmid" "$ROOT/build/rmiregistry" "$ROOT/classes.zip" "$ROOT/swing.zip" "$ROOT/extra.zip" "$ROOT/lines.dat" "$WORK/dh0/"
cp "$ROOT"/build/libs/*.library "$WORK/dh0/Libs/"
cp -r "$AROS_FILES"/. "$WORK/dh0/"
cp "$ROOT/ci/fs-uae/Pulse" "$WORK/dh0/S/"
chmod -R u+rwX,go+rX "$WORK/dh0"
javac -nowarn -source 1.4 -target 1.4 -bootclasspath "$ROOT/classes.zip:$ROOT/extra.zip" -d "$T" "$ROOT/ci/RmiTest.java" "$ROOT/ci/ActivationTest.java"

# What the JDK prints
echo 'grant { permission java.security.AllPermission; };' > "$WORK/all.policy"
rmid -port $((PORT+3)) -log "$WORK/log" -J-Dsun.rmi.activation.execPolicy=none > "$OUT/rmid-jdk.txt" 2>&1 & RMID=$!
java -cp "$T" RmiTest > "$OUT/rmi-jdk.txt" 2>/dev/null & TEST=$!
java -Djava.rmi.activation.port=$((PORT+3)) -Dpolicy="$WORK/all.policy" -cp "$T" ActivationTest "$T" > "$OUT/activation-jdk.txt" 2>/dev/null
wait $TEST
kill $RMID
grep -q '^DONE' "$OUT/rmi-jdk.txt" || { echo "RmiTest fails with the JDK"; exit 1; }
sed -n '/^--- values/,$p' "$OUT/rmi-jdk.txt" > "$OUT/client-jdk.txt"
cp "$OUT/client-jdk.txt" "$OUT/server-jdk.txt"

# The other side of the Amiga
java -cp "$T" RmiTest server $PORT > "$OUT/other-server.txt" 2>&1 & SERVER=$!
(
  # (what the server prints comes only at its end)
  until python3 -c "import socket; socket.create_connection(('127.0.0.1', $((PORT+1))))" 2>/dev/null; do sleep 1; done
  sleep 1
  java -cp "$T" RmiTest client localhost $((PORT+1)) > "$OUT/server.txt" 2>/dev/null
) & CLIENT=$!
cat > "$WORK/dh0/S/Startup-Sequence" <<SEQ
Stack 65536
FailAt 30
CD DH0:
C:Assign LIBS: DH0:Libs
C:Assign DEVS: DH0:Devs
C:Assign T: RAM:
Run >NIL: Execute DH0:S/Pulse
java >DH0:out/rmi.txt -cp DH0:test/ RmiTest
java >DH0:out/client.txt -cp DH0:test/ RmiTest client localhost $PORT
java >DH0:out/amiga-server.txt -cp DH0:test/ RmiTest server $((PORT+1))
Run >NIL: rmid >DH0:out/rmid.txt -port $((PORT+2)) -log DH0:out/log
java >DH0:out/activation.txt -cp DH0:test/ -Djava.rmi.activation.port=$((PORT+2)) ActivationTest DH0:test/
rmid -port $((PORT+2)) -stop
Echo "all done" >DH0:out/done.txt
SEQ
# rmid starts further VMs: they need more memory than the 8 MB of the other tests
sed "s|^kickstart_file = .*|kickstart_file = $AROS_FILES/../aros-rom/aros-rom.bin\nkickstart_ext_file = $AROS_FILES/../aros-rom/aros-ext.bin|;s|A1200|A4000|;s|^accuracy = .*|zorro_iii_memory = 65536|" \
  "$ROOT/ci/fs-uae/jamiga.fs-uae" > "$WORK/jamiga.fs-uae"
[ -z "${CPU:-}" ] || "$ROOT/ci/fs-uae/cpu.sh" "$CPU" "$WORK/jamiga.fs-uae"
Xvfb :$SCREEN -screen 0 1024x768x24 >/dev/null 2>&1 & XVFB=$!
sleep 2
(cd "$WORK" && DISPLAY=:$SCREEN SDL_AUDIODRIVER=dummy exec fs-uae jamiga.fs-uae >"$OUT/fs-uae.log" 2>&1) & UAE=$!
t=0
while [ $t -lt "${RMI_TIMEOUT:-300}" ] && [ ! -f "$WORK/dh0/out/done.txt" ]; do
  sleep 1; t=$((t+1))
  case $(ps -o stat= -p $UAE) in ""|Z*) echo "FS-UAE has ended"; break;; esac
done
DISPLAY=:$SCREEN import -window root "$OUT/shot.png" 2>/dev/null
kill $UAE $XVFB $SERVER $CLIENT 2>/dev/null
cp "$WORK"/dh0/out/*.txt "$OUT/" 2>/dev/null
rm -rf "$WORK"
echo "$t seconds"
status=0
for f in rmi client server activation; do
  if diff -a "$OUT/$f-jdk.txt" "$OUT/$f.txt" > "$OUT/$f-diff.txt"; then
    echo "$f: the same as with the JDK"
  else
    echo "FAILED $f:"
    head -40 "$OUT/$f-diff.txt"
    status=1
  fi
done
exit $status
