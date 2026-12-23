#!/bin/sh
# Fetches the latest AROS m68k nightly boot ISO from SourceForge and
# copies the disk-based libraries, clipboard.device and the fonts that the built-in AROS ROM of
# FS-UAE lacks (mathieee*, diskfont, fonts) into the given directory, and
# the matching AROS ROM files into <target-dir>/../aros-rom/.
# Usage: ci/fetch-aros-libs.sh <target-dir>
set -eu
DEST=$1
TMP=$(mktemp -d)
# SourceForge mirrors sometimes answer 503 or cut the download short:
# retry (and resume) instead of failing the CI job
CURL="curl -fsSL --retry 5 --retry-delay 10 --retry-all-errors"
URL=$($CURL "https://sourceforge.net/projects/aros/rss?path=/nightly2" |
  grep -oE 'https://sourceforge.net/projects/aros/files/nightly2/[0-9]+/Binaries/AROS-[0-9]+-amiga-m68k-boot-iso\.zip/download' |
  sort -r | head -1)
echo "AROS: $URL"
$CURL -C - -o "$TMP/aros.zip" "$URL"
(cd "$TMP" && unzip -q aros.zip)
ISO=$(ls "$TMP"/*/aros-amiga-m68k.iso)
mkdir -p "$DEST/Libs" "$DEST/Fonts" "$DEST/C" "$DEST/Devs"
# asl.library (file dialog) needs coolimages, cybergraphics, iffparse and locale
bsdtar -xf "$ISO" -C "$TMP" 'Libs/mathieee*' Libs/diskfont.library Libs/asl.library Libs/coolimages.library Libs/cybergraphics.library Libs/iffparse.library Libs/locale.library Fonts C/AddBuffers C/Assign C/Copy C/Delete C/List C/Version C/Status C/Avail C/Type C/Execute C/Dir C/Rename C/MakeDir Devs/clipboard.device boot/amiga/aros-rom.bin boot/amiga/aros-ext.bin
# Kickstart replacement from the same build, so ROM and libraries match
mkdir -p "$DEST/../aros-rom"
cp "$TMP"/boot/amiga/aros-rom.bin "$TMP"/boot/amiga/aros-ext.bin "$DEST/../aros-rom/"
cp "$TMP"/Libs/*.library "$DEST/Libs/"
# Bitmap fonts only (one drawer per font): the outline and TrueType fonts
# (.otag, TrueType/) are 46 MB that nothing in JAmiga needs
for f in "$TMP"/Fonts/*; do
  if [ -d "$f" ] && [ "$(basename "$f")" != TrueType ]; then cp -r "$f" "$DEST/Fonts/"; fi
done
"$(dirname "$0")/font-contents.py" "$DEST/Fonts"
cp "$TMP"/C/* "$DEST/C/"
cp "$TMP"/Devs/* "$DEST/Devs/"
# Files from the ISO are read-only; FS-UAE would map that to write-
# protected Amiga files that cannot be loaded or run, so make them normal.
chmod -R u+rwX,go+rX "$DEST" "$DEST/../aros-rom"
ls -l "$DEST/Libs" "$DEST/C"
