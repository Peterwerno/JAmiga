#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Runs the script on standard input once for each argument, as many at a time
# as there are processors: ci/each.sh "68020 on" "68020 off" <<'RUN' ... RUN
# In the script $1, $2 ... are the words of the argument, and $N is the number
# of the run, for the names of files. It ends at the first error (bash -e).
# The output comes in the order of the arguments. Fails if one of them fails.
SCRIPT=$(cat); OUT=$(mktemp -d); JOBS=${JOBS:-$(nproc)}
one() { # number, argument
  # shellcheck disable=SC2086
  N=$1 bash -e -c "$SCRIPT" each $2 > "$OUT/$1" 2>&1 < /dev/null; echo $? > "$OUT/$1.rc"
}
n=0
for a in "$@"; do
  [ $n -ge "$JOBS" ] && wait -n
  n=$((n + 1)); one $n "$a" &
done
wait
n=0; BAD=0
for a in "$@"; do
  n=$((n + 1)); echo "== $a"; cat "$OUT/$n"
  [ "$(cat "$OUT/$n.rc")" = 0 ] || { echo "FAILED: $a"; BAD=1; }
done
rm -rf "${OUT:?}"
exit $BAD
