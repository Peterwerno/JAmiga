#!/bin/sh
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Builds ci/os4run, which runs programs for AmigaOS 4 under Linux:
#   ci/os4run/build.sh system    in the container of the compiler (ppc-amigaos-gcc)
#   ci/os4run/build.sh host      with powerpc-linux-gnu-gcc -> out/os4run
#   OS4RUN_ASSIGN=jam=$PWD qemu-ppc-static out/os4run out/ppc-amigaos/java -version
# OS4RUN_MEM=<MB> (128), OS4RUN_TICK=<microseconds between two tasks>,
# OS4RUN_PROF=<file>: where the time goes, see prof.py,
# OS4RUN_LEAKS=1 lists the memory that is not freed at the end,
# OS4RUN_DEBUG=1 names the libraries that are not there.
set -e
cd "$(dirname "$0")"
OUT=../../out/os4run.o
mkdir -p $OUT
case "$1" in
system)
  SDK=$(dirname "$(echo '#include <interfaces/exec.h>' | ppc-amigaos-gcc -E - | sed -n 's/^# 1 "\(.*\/interfaces\/exec.h\)".*/\1/p' | head -1)")
  # The names of the functions, for a message
  for i in exec.library:exec:Exec debug:exec:Debug dos.library:dos:DOS utility.library:utility:Utility timer.device:timer:Timer bsdsocket.library:bsdsocket:Socket \
      intuition.library:intuition:Intuition graphics.library:graphics:Graphics layers.library:layers:Layers gadtools.library:gadtools:GadTools \
      keymap.library:keymap:Keymap cybergraphics.library:cybergraphics:CyberGfx workbench.library:wb:Workbench; do
    file=${i#*:}
    echo "\"${i%%:*}\","
    sed -n "/^struct ${i##*:}IFace/,/^}/p" "$(ls "$SDK/${file%:*}.h" "$SDK/../../netinclude/interfaces/${file%:*}.h" 2>/dev/null | head -1)" |
      sed -n 's/^.*(\*\([A-Za-z0-9_]*\) *)(struct.*/"\1",/p; s/^\tAPTR \([A-Za-z0-9_]*\);.*/"\1",/p'
    echo '"",'
  done > $OUT/names.h
  ppc-amigaos-gcc -mcrt=clib2 -O2 -g -Wall -Wno-pointer-sign -Wno-deprecated-declarations -fno-strict-aliasing -D__USE_BASETYPE__ -I$OUT -idirafter "$SDK/../../netinclude" -c -o $OUT/system.o system.c ;;
host)
  powerpc-linux-gnu-gcc -O2 -g -Wall -static -no-pie -Wl,-Ttext-segment=0x40000000 -o ../../out/os4run host.c $OUT/system.o ;;
esac
