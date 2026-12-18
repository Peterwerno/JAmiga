#!/bin/sh
# Fetches the latest AROS m68k nightly boot ISO from SourceForge and
# copies the disk-based libraries and fonts that the built-in AROS ROM of
# FS-UAE lacks (mathieee*, diskfont, fonts) into the given directory, and
# the matching AROS ROM files into <target-dir>/../aros-rom/.
# Usage: ci/fetch-aros-libs.sh <target-dir>
set -eu
DEST=$1
TMP=$(mktemp -d)
URL=$(curl -fsSL "https://sourceforge.net/projects/aros/rss?path=/nightly2" |
  grep -oE 'https://sourceforge.net/projects/aros/files/nightly2/[0-9]+/Binaries/AROS-[0-9]+-amiga-m68k-boot-iso\.zip/download' |
  sort -r | head -1)
echo "AROS: $URL"
curl -fsSL -o "$TMP/aros.zip" "$URL"
(cd "$TMP" && unzip -q aros.zip)
ISO=$(ls "$TMP"/*/aros-amiga-m68k.iso)
mkdir -p "$DEST/Libs" "$DEST/Fonts" "$DEST/C"
bsdtar -xf "$ISO" -C "$TMP" 'Libs/mathieee*' Libs/diskfont.library Fonts C/Assign C/List C/Version C/Run C/Wait C/Status C/Avail C/Execute C/Date boot/amiga/aros-rom.bin boot/amiga/aros-ext.bin
# Kickstart replacement from the same build, so ROM and libraries match
mkdir -p "$DEST/../aros-rom"
cp "$TMP"/boot/amiga/aros-rom.bin "$TMP"/boot/amiga/aros-ext.bin "$DEST/../aros-rom/"
cp "$TMP"/Libs/*.library "$DEST/Libs/"
cp -r "$TMP"/Fonts/. "$DEST/Fonts/"
cp "$TMP"/C/* "$DEST/C/"
# Files from the ISO are read-only; FS-UAE would map that to write-
# protected Amiga files that cannot be loaded or run, so make them normal.
chmod -R u+rwX,go+rX "$DEST" "$DEST/../aros-rom"
ls -l "$DEST/Libs" "$DEST/C"
