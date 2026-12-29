#!/bin/sh
# Runs ci/SslTest.java in FS-UAE (like ci/gui-test.sh) with the servers of
# ci/tlsserver.py on this computer. Expects src/java, build/libs and
# classes.zip, swing.zip, extra.zip.
# Usage: AROS_FILES=<dir> ci/ssl-test.sh   Results go to ssl-out/.
# CPU=68030, 68040 or 68060: with that processor, results in ssl-out-<CPU>/ (see ci/fs-uae/cpu.sh).
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
OUT=$ROOT/ssl-out${CPU:+-$CPU}
SCREEN=${SCREEN:-97}
PORT=${PORT:-4430}
mkdir -p "$OUT" "$WORK/dh0/Libs" "$WORK/dh0/S" "$WORK/dh0/out" "$WORK/dh0/test"
rm -f "$OUT"/*
cp "$ROOT/src/java" "$ROOT/classes.zip" "$ROOT/swing.zip" "$ROOT/extra.zip" "$ROOT/lines.dat" "$WORK/dh0/"
cp "$ROOT"/build/libs/*.library "$WORK/dh0/Libs/"
cp -r "$AROS_FILES"/. "$WORK/dh0/"
cp "$ROOT/ci/fs-uae/Pulse" "$WORK/dh0/S/"
chmod -R u+rwX,go+rX "$WORK/dh0"
javac -nowarn -source 1.4 -target 1.4 -bootclasspath "$ROOT/classes.zip:$ROOT/extra.zip" -d "$WORK/dh0/test" "$ROOT/ci/SslTest.java"
python3 "$ROOT/ci/tlsserver.py" "$WORK/tls" "$PORT" & SERVER=$!
i=0
while [ ! -f "$WORK/tls/ready" ] && [ $i -lt 60 ]; do sleep 1; i=$((i+1)); done
cp "$WORK/tls/root.pem" "$WORK/dh0/"
cat > "$WORK/dh0/S/Startup-Sequence" <<SEQ
Stack 65536
FailAt 30
CD DH0:
C:Assign LIBS: DH0:Libs
C:Assign DEVS: DH0:Devs
Run >NIL: Execute DH0:S/Pulse
java >DH0:out/ssl.txt -Dde.jamiga.ssl.roots=root.pem -Dport=$PORT -cp DH0:test/ SslTest
Echo "all done" >DH0:out/done.txt
SEQ
sed "s|^kickstart_file = .*|kickstart_file = $AROS_FILES/../aros-rom/aros-rom.bin\nkickstart_ext_file = $AROS_FILES/../aros-rom/aros-ext.bin|" \
  "$ROOT/ci/fs-uae/jamiga.fs-uae" > "$WORK/jamiga.fs-uae"
[ -z "${CPU:-}" ] || "$ROOT/ci/fs-uae/cpu.sh" "$CPU" "$WORK/jamiga.fs-uae"
Xvfb :$SCREEN -screen 0 1024x768x24 >/dev/null 2>&1 & XVFB=$!
sleep 2
(cd "$WORK" && DISPLAY=:$SCREEN SDL_AUDIODRIVER=dummy exec fs-uae jamiga.fs-uae >"$OUT/fs-uae.log" 2>&1) & UAE=$!
t=0
while [ $t -lt "${SSL_TIMEOUT:-300}" ] && [ ! -f "$WORK/dh0/out/done.txt" ]; do
  sleep 1; t=$((t+1))
  case $(ps -o stat= -p $UAE) in ""|Z*) echo "FS-UAE has ended"; break;; esac
done
kill $UAE $XVFB $SERVER 2>/dev/null
cp "$WORK"/dh0/out/*.txt "$OUT/" 2>/dev/null
rm -rf "$WORK"
cat "$OUT/ssl.txt"
grep -q '^--- end' "$OUT/ssl.txt" && ! grep -q '^FAILED' "$OUT/ssl.txt"
