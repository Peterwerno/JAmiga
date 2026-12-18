#!/bin/sh
# Downloads the GNU Classpath 0.12 source tarball and checks its SHA-256.
# ftp.gnu.org is sometimes unreachable from CI, so try mirrors in turn
# (Ubuntu's old-releases archive has the identical file).
# Usage: ci/fetch-classpath.sh <output-file>
set -u
OUT=$1
SHA256=582420469f983cd024682dd6fd7af64a1f0c8d92a213fc6e1bbe034b22ec811f
for url in \
  https://ftp.gnu.org/gnu/classpath/classpath-0.12.tar.gz \
  https://ftpmirror.gnu.org/classpath/classpath-0.12.tar.gz \
  http://old-releases.ubuntu.com/ubuntu/pool/universe/c/classpath/classpath_0.12.orig.tar.gz
do
  if curl -fsSL --connect-timeout 20 --retry 2 -o "$OUT" "$url" &&
     echo "$SHA256  $OUT" | sha256sum -c - >/dev/null 2>&1; then
    echo "GNU Classpath 0.12 from $url"
    exit 0
  fi
  echo "failed: $url" >&2
done
exit 1
