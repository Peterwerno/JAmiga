#!/bin/sh
# Changes a configuration for FS-UAE to another processor, as strict as the
# emulator can be:
# - cpu_compatible: the instruction cache is emulated, so code that was
#   changed without CacheClearE() runs in its old form, as on a real one.
#   (The copyback data cache of 68040 and 68060 is not emulated.)
# - cpu_no_unimplemented: instructions that the 68060 does not have (mulu.l
#   with 64 bits, movep, ...) end in an exception. A real Amiga does them in
#   software in its 68060.library, slowly; AROS has none.
# fsin and others that the FPU of 68040 and 68060 lacks are left alone: AROS
# uses them in its mathieeedoubtrans.library. JAmiga uses only instructions
# that every FPU has.
# Usage: ci/fs-uae/cpu.sh <68020|68030|68040|68060> <file.fs-uae>
set -eu
sed -i '/^accuracy = /d; /^cpu = /d' "$2"
cat >> "$2" <<CFG
cpu = $1
uae_cpu_compatible = true
uae_cpu_no_unimplemented = true
CFG
