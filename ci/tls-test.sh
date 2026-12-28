#!/bin/sh
# Tests java-ssl/ on this computer: connections to good and bad servers
# (ci/tlsserver.py), with checks for wrong memory accesses. No network.
# Usage: ci/tls-test.sh [<work dir>]
#        ci/tls-test.sh math      (the assembler routines, in vamos)
# Needs gcc, python3 and openssl 3; for "math" gcc, vamos and build/tlsmath.
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
if [ "${1:-}" = math ]; then
  S=$ROOT/java-ssl
  W=$(mktemp -d)
  gcc -O1 -Wall -fsanitize=address,undefined -DBR_LE_UNALIGNED=0 -I"$S" -I"$S/picotls" -I"$S/bearssl/inc" -I"$S/bearssl/src" -o "$W/tlsmath" \
    "$ROOT/ci/tlsmath.c" "$S"/tls.c "$S"/tls13.c "$S"/picotls/picotls.c "$S"/curves.c "$S"/cipher.c "$S"/bignum.c "$S"/bearssl/src/*.c
  "$W/tlsmath" > "$W/here.txt"
  test "$(wc -l < "$W/here.txt")" -eq 178
  for run in "68000" "68020" "68020 fast"; do
    # shellcheck disable=SC2086
    set -- $run
    timeout 300 vamos -C "$1" -m 8192 -s 64 -- "$ROOT/build/tlsmath" ${2:-} 2>&1 | grep -v 'mem_alloc\|WARNING' > "$W/amiga.txt"
    diff "$W/here.txt" "$W/amiga.txt" && echo "ok $run"
  done
  exit 0
fi
W=${1:-$(mktemp -d)}
PORT=${PORT:-4430}
S=$ROOT/java-ssl
mkdir -p "$W"
cat > "$W/Makefile" <<M
CFLAGS = -Wall -Wextra -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined \\
  -DBR_LE_UNALIGNED=0 -DBR_USE_URANDOM=0 -I$S -isystem $S/picotls -I$S/bearssl/inc -I$S/bearssl/src
vpath %.c $S:$S/picotls:$S/bearssl/src:$ROOT/ci
picotls.o: CFLAGS += -w
tlstest: tls.o tls13.o picotls.o curves.o bignum.o cipher.o tlstest.o $(cd "$S/bearssl/src" && ls ./*.c | sed 's|^\./||; s|c$|o|' | tr '\n' ' ')
	\$(CC) \$(CFLAGS) \$^ -o \$@
M
make -s -j"$(nproc)" -C "$W"
rm -f "$W/ready"
python3 "$ROOT/ci/tlsserver.py" "$W" "$PORT" & SERVER=$!
trap 'kill $SERVER' EXIT
for i in $(seq 60); do [ -f "$W/ready" ] && break; sleep .5; done
openssl x509 -in "$W/root.pem" -outform DER -out "$W/root.der"
mkdir -p "$W/none"
FAILED=0
# (memory that is still in use at a failure is not of interest)
export ASAN_OPTIONS=detect_leaks=0
t() { # expected text, number of the server, path, options ...
  want=$1; n=$2; path=$3; shift 3
  out=$(timeout 60 "$W/tlstest" -r "$W/none" -a "$W/root.der" "$@" localhost $((PORT + n)) "$path" 2>&1) || true
  if echo "$out" | grep -q -- "$want" && ! echo "$out" | grep -q "Sanitizer\|runtime error"; then
    echo "ok     $n $path $* ($want)"
  else
    echo "FAILED $n $path $*: no \"$want\" in:"; echo "$out" | tail -20; FAILED=1
  fi
}
for n in 0 1 2 3 4 5 6 7 8 9; do
  P=; [ $n = 2 ] && P=-p
  t "^hello TLSv1.2" $n /hello $P
  t "bytes ok" $n /echo -b 70000 $P
  t "resumed" $n /connection -s $P
  # without the offer of TLS 1.3
  t "^hello TLSv1.2" $n /hello -v 1 $P
  t "resumed" $n /connection -v 1 -s $P
done
t "version 0304 cipher 1303 curve 29" 23 /hello
t "version 0304 cipher 1301 curve 29" 24 /hello
t "version 0304 cipher 1302 curve 29" 25 /hello
t "version 0304 cipher .* curve 23" 27 /hello
t "version 0304 cipher .* curve 24" 28 /hello -p
for n in 20 23 24 25 26 27 28; do
  P=; [ $n = 28 ] && P=-p
  t "^hello TLSv1.3" $n /hello $P
  t "^hello TLSv1.3" $n /hello -v 2 $P
  t "bytes ok" $n /echo -b 70000 $P
  t "^300... bytes, error 0" $n "/data?300000" $P
  t "resumed" $n /connection -s $P
  t "resumed" $n /connection -s -v 2 $P
  t "0 bytes, error 27" $n /hello -w $P
done
t "0 bytes, error 296" 28 /hello
t "^hello TLSv1.2" 26 /hello -v 1
t "0 bytes, error 326" 23 /hello -v 1
t "0 bytes, error 326" 0 /hello -v 2
t "0 bytes, error 2048" 29 /hello
t "[1-9][0-9]* bytes, error 7" 30 "/data?100000"
t "0 bytes, error 27" 0 /hello -w
t "0 bytes, error 27" 0 /hello -w -v 1
t "0 bytes, error 27" 1 /hello -w
t "0 bytes, error 296" 2 /hello
t "^[0-9]* bytes, error 0" 0 "/data?300000"
t "^100... bytes" 1 "/data?100000"
t "end without close" 1 /cut
t "verify: -1001" 10 /hello
t "verify: -54" 11 /hello
t "verify: -54" 12 /hello
t "wrong name" 13 /hello
t "^hello" 13 /hello -n other.example
t "verify: -5[89]" 14 /hello
t "verify: -52" 15 /hello
t "verify: -" 16 /hello
t "verify: -60" 17 /hello
t "verify: -1004" 18 /hello
t "wrong name" 19 /hello
t "end without close" 21 /hello
t "0 bytes, error 3" 22 /hello
t "0 bytes, error 3" 22 /hello -v 1
t "0 bytes, error 10[0-9][0-9]" 22 /hello -v 2
t "wrong name" 0 /hello -n localhos
t "wrong name" 0 /hello -n a.b.test.example
t "^hello" 0 /hello -n a.TEST.example
t "^hello" 0 /hello -n 127.0.0.1
t "wrong name" 0 /hello -n 127.0.0.2
[ $FAILED = 0 ] && echo "all tests passed"
exit $FAILED
