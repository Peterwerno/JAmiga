#!/bin/sh
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Builds the native versions for AmigaOS 4 and MorphOS (ppc/Makefile) with the
# compilers in the Docker images of sacredbanana/amiga-compiler, and ci/os4run,
# which runs the first one under Linux (needs powerpc-linux-gnu-gcc).
#   ci/build-ppc.sh            -> out/ppc-amigaos/, out/ppc-morphos/, out/os4run,
#                                 with the classes of Java 17: out/ppc-...-17/
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
in_image() {
  image=$1; shift
  docker run --rm -v "$ROOT:/w" -w /w "sacredbanana/amiga-compiler:$image" sh -c "$*; rc=\$?; chown -R $(id -u):$(id -g) out; exit \$rc"
}
mkdir -p "$ROOT/out"
for out in ppc-amigaos ppc-morphos ppc-amigaos-17 ppc-morphos-17; do
  target=${out%-17}
  case $out in *-17) more="JDK17=1 ../out/$out/java ../out/$out/javac";; *) more=;; esac
  echo "== $out"
  LOG="$ROOT/out/build-$out.log"
  if ! in_image $target "make -k -j4 -C ppc CC=$target-gcc $more" > "$LOG" 2>&1; then
    grep -E 'error|\*\*\*|undefined reference|multiple definition|ld: ' "$LOG" | head -40
    exit 1
  fi
  echo "warnings: $(grep -c 'warning:' "$LOG" || true)"
  ls -l "$ROOT/out/$out/java"
done
in_image ppc-amigaos ci/os4run/build.sh system
"$ROOT/ci/os4run/build.sh" host
