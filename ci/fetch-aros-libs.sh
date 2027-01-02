#!/bin/sh
# Fetches the latest AROS m68k nightly boot ISO from SourceForge and
# copies the disk-based libraries, clipboard.device and the fonts that the built-in AROS ROM of
# FS-UAE lacks (mathieee*, diskfont, fonts) into the given directory, and
# the matching AROS ROM files into <target-dir>/../aros-rom/.
# AROSTCP, the TCP/IP stack of AROS, goes to <target-dir>/../aros-net/, for
# the hard disk image (ci/make-hdf.sh).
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
# The TCP/IP stack without drivers, DHCP and services: only the Amiga itself
# (127.0.0.1) can be reached, which is enough to try network programs in an
# emulator without network hardware
NET=$DEST/../aros-net
STACK=System/Network/AROSTCP
mkdir -p "$TMP/net" "$NET/C" "$NET/Libs" "$NET/$STACK/C"
# Since the build of 2 January 2027 its settings are in Prefs/Env-Archive. The
# script of our image starts it without those variables, so it looks beside itself
DB=$STACK/db
bsdtar -tf "$ISO" > "$TMP/list"
grep -q "^$DB/" "$TMP/list" || DB=Prefs/Env-Archive/AROSTCP/db
bsdtar -xf "$ISO" -C "$TMP/net" "$STACK/C/AROSTCP" "$STACK/Libs/*.atcp" "$STACK/Libs/*.prot" "$DB/*" "$STACK/README" \
  Libs/stdc.library Libs/posixc.library Libs/stdcio.library Libs/rexxsyslib.library Libs/commodities.library \
  C/Run C/Wait C/WaitForPort C/Break C/NewShell C/ping C/netstat
chmod -R u+rwX "$TMP/net"
if [ "$DB" != "$STACK/db" ]; then
  mv "$TMP/net/$DB" "$TMP/net/$STACK/db"
  rm -rf "$TMP/net/Prefs"
fi
rm -rf "$TMP/net/$STACK/db/services.d"
cp -r "$TMP"/net/. "$NET/"
sed -i 's/^OPENGUI=YES/OPENGUI=NO/; s/^#PROTOCOLS=INET\r*$/PROTOCOLS=INET/' "$NET/$STACK/db/general.config"
grep -q '^PROTOCOLS=INET$' "$NET/$STACK/db/general.config"
# Files from the ISO are read-only; FS-UAE would map that to write-
# protected Amiga files that cannot be loaded or run, so make them normal.
chmod -R u+rwX,go+rX "$DEST" "$DEST/../aros-rom" "$NET"
ls -l "$DEST/Libs" "$DEST/C"
