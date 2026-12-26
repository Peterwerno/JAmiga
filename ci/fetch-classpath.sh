#!/bin/sh
# Downloads the GNU Classpath source tarballs and checks their SHA-256:
# 0.12 for the class library, 0.92 for Swing (ci/swing.py) and 0.98 for HTML
# in Swing (ci/html.py). These two go next to the first one, as
# classpath-0.92.tar.gz and classpath-0.98.tar.gz.
# ftp.gnu.org is sometimes unreachable from CI, so try mirrors in turn
# (Ubuntu's old-releases archive has the identical files).
# Usage: ci/fetch-classpath.sh <output-file for 0.12>
set -u
fetch() { # version, sha256, output file
  for url in \
    https://ftp.gnu.org/gnu/classpath/classpath-$1.tar.gz \
    https://ftpmirror.gnu.org/classpath/classpath-$1.tar.gz \
    http://old-releases.ubuntu.com/ubuntu/pool/universe/c/classpath/classpath_$1.orig.tar.gz
  do
    if curl -fsSL --connect-timeout 20 --retry 2 -o "$3" "$url" &&
       echo "$2  $3" | sha256sum -c - >/dev/null 2>&1; then
      echo "GNU Classpath $1 from $url"
      return 0
    fi
    echo "failed: $url" >&2
  done
  return 1
}
fetch 0.12 582420469f983cd024682dd6fd7af64a1f0c8d92a213fc6e1bbe034b22ec811f "$1" || exit 1
fetch 0.92 8bc678263b40635623995826a3c1f0ea177dba9cc29bfe6572cc8acdb182b0d0 "$(dirname "$1")/classpath-0.92.tar.gz" || exit 1
fetch 0.98 501b5acd4dff79b6100da22cef15080f31071821ce3cea6f1b739bc1b56fac3f "$(dirname "$1")/classpath-0.98.tar.gz"
