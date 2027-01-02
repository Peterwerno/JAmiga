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

# Per-target overrides for the original (OS4-oriented) Makefiles.
case "$TARGET" in
  m68k-*) MAKEVARS="LIBS=-lm" ;;
  *)      MAKEVARS="" ;;
esac

mkdir -p "$ROOT/build/libs" "$ROOT/out"
LOG="$ROOT/out/build-$TARGET.log"
: > "$LOG"
status=0
# Parts in build order: the VM executable first, then the native libraries.
for part in src java-lang java-io java-nio java-net java-ssl java-crypto java-print java-sound java-util jamiga/jamint jamiga/jammsg; do
  echo "===== $part" | tee -a "$LOG"
  extra="DUMMY_UNUSED=1"
  # SRC_LFLAGS (optional) overrides the link flags of the VM, e.g. to keep symbols
  if [ "$part" = src ] && [ -n "${SRC_LFLAGS:-}" ]; then extra="LFLAGS=$SRC_LFLAGS"; fi
  make -k -C "$ROOT/$part" $MAKEVARS "$extra" > "$LOG.part" 2>&1
  rc=$?
  cat "$LOG.part" >> "$LOG"
  # Show errors and the make failures in the CI log, not every warning.
  grep -E " error: |\*\*\*|undefined reference|multiple definition|No such file|ld: " "$LOG.part" | head -60
  if [ $rc -eq 0 ]; then
    echo "OK   $part" | tee -a "$ROOT/out/summary-$TARGET.txt"
  else
    echo "FAIL $part" | tee -a "$ROOT/out/summary-$TARGET.txt"
    status=1
  fi
done
# Small commands for the hard disk image
case "$TARGET" in
  m68k-*)
    for tool in Farben BlitTest ChipRev BreakRun MouseRun WBMode UaeWecker javac rmic rmiregistry rmid; do
      source=$tool; options=
      case $tool in rmic) source=rmi ;; rmiregistry) source=rmi; options=-DREGISTRY ;; rmid) source=rmi; options=-DRMID ;; esac
      if gcc -O2 -Wall -noixemul -s $options -o "$ROOT/build/$tool" "$ROOT/tools/$source.c" >> "$LOG" 2>&1; then
        echo "OK   tools/$tool" | tee -a "$ROOT/out/summary-$TARGET.txt"
      else
        echo "FAIL tools/$tool" | tee -a "$ROOT/out/summary-$TARGET.txt"
        status=1
      fi
    done
    # Tests the assembler routines for https (ci/tls-test.sh math)
    if (cd "$ROOT/java-ssl" && gcc -O2 -Wall -noixemul -s -I. -Ipicotls -Ibearssl/inc -Ibearssl/src -o ../build/tlsmath ../ci/tlsmath.c \
        tls.o tls13.o picotls/picotls.o curves.o cipher.o bignum.o bignum68k.o cipher68k.o bearssl/src/*.o) >> "$LOG" 2>&1; then
      echo "OK   ci/tlsmath" | tee -a "$ROOT/out/summary-$TARGET.txt"
    else
      echo "FAIL ci/tlsmath" | tee -a "$ROOT/out/summary-$TARGET.txt"
      status=1
    fi
    # Tests the floating point routines (m68k/jitmath.S)
    if gcc -O2 -Wall -noixemul -s -o "$ROOT/build/fpmath" "$ROOT/ci/fpmath.c" "$ROOT/src/jitmath.o" -lm >> "$LOG" 2>&1; then
      echo "OK   ci/fpmath" | tee -a "$ROOT/out/summary-$TARGET.txt"
    else
      echo "FAIL ci/fpmath" | tee -a "$ROOT/out/summary-$TARGET.txt"
      status=1
    fi ;;
esac
# jamint.library, javanet.library, javassl.library, javacrypto.library, javaprint.library and javasound.library must not use libnix's 32 bit multiply and divide: they call
# utility.library, which they do not open, and crash. They have their
# own for these five (math32.c).
if [ "${TARGET#m68k-}" != "$TARGET" ] &&
   "$TARGET-nm" "$ROOT"/jamiga/jamint/*.o "$ROOT"/java-net/*.o "$ROOT"/java-ssl/*.o "$ROOT"/java-ssl/picotls/*.o "$ROOT"/java-ssl/bearssl/src/*.o "$ROOT"/java-crypto/*.o "$ROOT"/java-print/*.o "$ROOT"/java-sound/*.o | grep -oE ' U ___[a-z]+[sd]i[34]$' | grep -vE '___((u?div|u?mod|mul)si|(mul|ashl|lshr|ashr)di)3$'; then
  echo "FAIL jamiga/jamint, java-net, java-ssl, java-crypto, java-print or java-sound: arithmetic of libnix" | tee -a "$ROOT/out/summary-$TARGET.txt"
  status=1
fi
# Symbol list of the VM for ci/vamos-prof.py: link once more without -s
case "$TARGET" in
  m68k-*)
    if (cd "$ROOT/src" && gcc -noixemul -o "$ROOT/out/java.sym" *.o -lm) >/dev/null 2>&1; then
      "$TARGET-nm" -n "$ROOT/out/java.sym" > "$ROOT/out/java.syms" 2>/dev/null
      "$TARGET-objdump" -d "$ROOT/out/java.sym" > "$ROOT/out/java.dis" 2>/dev/null
      "$TARGET-objdump" -h "$ROOT/out/java.sym" 2>/dev/null | head -12
    fi ;;
esac
echo "errors: $(grep -c ' error: ' "$LOG")  warnings: $(grep -c ' warning: ' "$LOG")" | tee -a "$ROOT/out/summary-$TARGET.txt"
exit $status
