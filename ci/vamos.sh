#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Runs java in vamos: ci/vamos.sh <arguments of java>
# The current directory needs classes.zip (and extra.zip). CPU=68000 or 68020,
# MEM=<KB> (vamos hardly gets back freed memory, so long tests need much; the
# 68000 can have 15000), JIT=<value of JAMIGAJIT>.
ROOT=$(cd "$(dirname "$0")/.." && pwd)
timeout "${TIME:-300}" vamos -C "${CPU:-68020}" -m "${MEM:-131072}" -H disable -s 128 -V "jam:$ROOT" -a libs:jam:build/libs \
  --set-var JAMIGALIBPATH=jam:build/libs/ --set-var "JAMIGAJIT=${JIT:-on}" -- "$ROOT/src/java" "$@" 2>&1 | grep -v 'mem_alloc\|WARNING'
