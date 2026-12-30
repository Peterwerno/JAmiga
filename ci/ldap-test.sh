#!/bin/sh
# Runs ci/NamingTest.java, ci/LdapTest.java and ci/UrlTest.java (FTP) in FS-UAE
# (like ci/ssl-test.sh) with the servers of ci/ldapserver.py and
# ci/ftpserver.py on this computer; all must print the
# same as with the JDK. Expects src/java, build/libs and classes.zip,
# swing.zip, extra.zip; needs slapd and openssl.
# Usage: AROS_FILES=<dir> ci/ldap-test.sh [<name of a test> ...]   Results go to ldap-out/.
# CPU=68030, 68040 or 68060: with that processor, results in ldap-out-<CPU>/ (see ci/fs-uae/cpu.sh).
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
OUT=$ROOT/ldap-out${CPU:+-$CPU}
SCREEN=${SCREEN:-96}
PORT=${PORT:-3890}
mkdir -p "$OUT" "$WORK/dh0/Libs" "$WORK/dh0/S" "$WORK/dh0/out" "$WORK/dh0/test"
rm -f "$OUT"/*
cp "$ROOT/src/java" "$ROOT/classes.zip" "$ROOT/swing.zip" "$ROOT/extra.zip" "$ROOT/lines.dat" "$WORK/dh0/"
cp "$ROOT"/build/libs/*.library "$WORK/dh0/Libs/"
cp -r "$AROS_FILES"/. "$WORK/dh0/"
cp "$ROOT/ci/fs-uae/Pulse" "$WORK/dh0/S/"
chmod -R u+rwX,go+rX "$WORK/dh0"
javac -nowarn -source 1.4 -target 1.4 -bootclasspath "$ROOT/classes.zip:$ROOT/extra.zip" -d "$WORK/dh0/test" "$ROOT/ci/LdapTest.java" "$ROOT/ci/NamingTest.java" "$ROOT/ci/UrlTest.java"
python3 "$ROOT/ci/ldapserver.py" "$WORK/ldap" "$PORT" & SERVER=$!
# FTP: a server each for the JDK and for JAmiga, as the test writes files, too
python3 "$ROOT/ci/ftpserver.py" $((PORT + 4)) & FTP1=$!
ROUTER=1 python3 "$ROOT/ci/ftpserver.py" $((PORT + 5)) & FTP2=$!
i=0
while [ ! -f "$WORK/ldap/ready" ] && [ $i -lt 60 ]; do sleep 1; i=$((i+1)); done
cp "$WORK/ldap/root.pem" "$WORK/dh0/"
# (newer JDKs do not make objects of what is in a directory, unless they are told to)
java -Dfile.encoding=ISO-8859-1 -cp "$WORK/dh0/test" NamingTest > "$OUT/naming-jdk.txt"
java -Dfile.encoding=ISO-8859-1 -Dport="$PORT" -Dcom.sun.jndi.ldap.object.trustSerialData=true "-Djdk.jndi.ldap.object.factoriesFilter=*" \
  -cp "$WORK/dh0/test" LdapTest "$@" > "$OUT/ldap-jdk.txt"
java -Dfile.encoding=ISO-8859-1 -cp "$WORK/dh0/test" UrlTest $((PORT + 4)) | sed "s/127.0.0.1:$((PORT + 4))/127.0.0.1:$((PORT + 5))/" > "$OUT/ftp-jdk.txt"
cat > "$WORK/dh0/S/Startup-Sequence" <<SEQ
Stack 65536
FailAt 30
CD DH0:
C:Assign LIBS: DH0:Libs
C:Assign DEVS: DH0:Devs
Run >NIL: Execute DH0:S/Pulse
java >DH0:out/naming.txt -cp DH0:test/ NamingTest
java >DH0:out/ldap.txt -Dport=$PORT -cp DH0:test/ LdapTest $*
java >DH0:out/tls.txt -Dde.jamiga.ssl.roots=root.pem -Dport=$PORT -cp DH0:test/ LdapTest tls
java >DH0:out/ftp.txt -cp DH0:test/ UrlTest $((PORT + 5))
Echo "all done" >DH0:out/done.txt
SEQ
sed "s|^kickstart_file = .*|kickstart_file = $AROS_FILES/../aros-rom/aros-rom.bin\nkickstart_ext_file = $AROS_FILES/../aros-rom/aros-ext.bin|" \
  "$ROOT/ci/fs-uae/jamiga.fs-uae" > "$WORK/jamiga.fs-uae"
[ -z "${CPU:-}" ] || "$ROOT/ci/fs-uae/cpu.sh" "$CPU" "$WORK/jamiga.fs-uae"
Xvfb :$SCREEN -screen 0 1024x768x24 >/dev/null 2>&1 & XVFB=$!
sleep 2
(cd "$WORK" && DISPLAY=:$SCREEN SDL_AUDIODRIVER=dummy exec fs-uae jamiga.fs-uae >"$OUT/fs-uae.log" 2>&1) & UAE=$!
t=0
while [ $t -lt "${LDAP_TIMEOUT:-300}" ] && [ ! -f "$WORK/dh0/out/done.txt" ]; do
  sleep 1; t=$((t+1))
  case $(ps -o stat= -p $UAE) in ""|Z*) echo "FS-UAE has ended"; break;; esac
done
kill $UAE $XVFB $SERVER $FTP1 $FTP2 2>/dev/null
cp "$WORK"/dh0/out/*.txt "$OUT/" 2>/dev/null
rm -rf "$WORK"
echo "$t seconds"
status=0
cat > "$OUT/tls-jdk.txt" <<'TLS'
--- tls
ldaps [userPassword=[bytes 97 109 105 103 97]]
ssl [o=[JAmiga]]
wrong name refused
StartTls [userPassword=[bytes 97 109 105 103 97]]
javax.naming.CommunicationException
--- end
TLS
for f in naming ldap tls ftp; do
  if diff -a "$OUT/$f-jdk.txt" "$OUT/$f.txt" > "$OUT/$f-diff.txt"; then
    echo "$f: the same as with the JDK"
  else
    echo "FAILED $f:"
    head -40 "$OUT/$f-diff.txt"
    status=1
  fi
done
exit $status
