#!/bin/sh
# Cross-compiles JAmiga with an Amiga gcc toolchain.
# Usage: ci/build.sh <target>   e.g. m68k-amigaos, ppc-amigaos
# The original Makefiles call plain "gcc", so we put a "gcc" wrapper for the
# cross compiler first on PATH instead of editing every Makefile.
set -u
TARGET=${1:-m68k-amigaos}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WRAP=$(mktemp -d)
CC=$(command -v "$TARGET-gcc") || { echo "$TARGET-gcc not found" >&2; exit 2; }
printf '#!/bin/sh\nexec %s "$@"\n' "$CC" > "$WRAP/gcc"
chmod +x "$WRAP/gcc"
PATH="$WRAP:$PATH"; export PATH

mkdir -p "$ROOT/build/libs" "$ROOT/out"
LOG="$ROOT/out/build-$TARGET.log"
: > "$LOG"
status=0
# Parts in build order: the VM executable first, then the native libraries.
for part in src java-lang java-io java-nio java-util jamiga/jamint jamiga/jammsg; do
  echo "===== $part" | tee -a "$LOG"
  if make -k -C "$ROOT/$part" >>"$LOG" 2>&1; then
    echo "OK   $part" | tee -a "$ROOT/out/summary-$TARGET.txt"
  else
    echo "FAIL $part" | tee -a "$ROOT/out/summary-$TARGET.txt"
    status=1
  fi
done
echo "errors: $(grep -c ' error: ' "$LOG")  warnings: $(grep -c ' warning: ' "$LOG")" | tee -a "$ROOT/out/summary-$TARGET.txt"
exit $status
