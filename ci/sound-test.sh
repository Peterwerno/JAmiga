#!/bin/sh
# Runs ci/SoundTest.java and ci/MidiTest.java in FS-UAE (like ci/gui-test.sh), records what the
# emulated Amiga plays and looks at it with ci/soundcheck.py: pitch, volume,
# sides, gaps, time. Expects src/java, build/libs and classes.zip, extra.zip.
# Usage: AROS_FILES=<dir> ci/sound-test.sh   Results go to sound-out/.
# CPU=68030, 68040 or 68060: with that processor, results in sound-out-<CPU>/ (see ci/fs-uae/cpu.sh).
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=$(mktemp -d)
OUT=$ROOT/sound-out${CPU:+-$CPU}
SCREEN=${SCREEN:-98}
mkdir -p "$OUT" "$WORK/dh0/Libs" "$WORK/dh0/S" "$WORK/dh0/out" "$WORK/dh0/test"
rm -f "$OUT"/*
cp "$ROOT/src/java" "$ROOT/classes.zip" "$ROOT/extra.zip" "$WORK/dh0/"
cp "$ROOT"/build/libs/*.library "$WORK/dh0/Libs/"
cp -r "$AROS_FILES"/. "$WORK/dh0/"
chmod -R u+rwX,go+rX "$WORK/dh0"
javac -nowarn -source 1.4 -target 1.4 -bootclasspath "$ROOT/classes.zip:$ROOT/extra.zip" -d "$WORK/dh0/test" "$ROOT/ci/SoundTest.java" "$ROOT/ci/MidiTest.java"
cat > "$WORK/dh0/S/Startup-Sequence" <<'SEQ'
Stack 65536
FailAt 30
CD DH0:
C:Assign LIBS: DH0:Libs
C:Assign DEVS: DH0:Devs
java >DH0:out/play.txt -cp DH0:test/ SoundTest play
Echo "played" >DH0:out/played.txt
java >DH0:out/tones.txt -cp DH0:test/ SoundTest tones
Echo "toned" >DH0:out/toned.txt
java >DH0:out/miditones.txt -cp DH0:test/ MidiTest tones
Echo "done" >DH0:out/midi.txt
java >DH0:out/order.txt -cp DH0:test/ MidiTest order
java >DH0:out/midicheck.txt -cp DH0:test/ MidiTest check
java >DH0:out/record.txt -cp DH0:test/ SoundTest record
java >DH0:out/midirecord.txt -cp DH0:test/ MidiTest record
java >DH0:out/midiport.txt -cp DH0:test/ MidiTest port
Echo "all done" >DH0:out/done.txt
SEQ
# OpenAL Soft writes what it plays into a file; left and right apart
cat > "$WORK/alsoft.conf" <<CONF
[general]
drivers = wave
sample-type = int16
channels = stereo
[wave]
file = $WORK/sound.wav
CONF
sed "s|^kickstart_file = .*|kickstart_file = $AROS_FILES/../aros-rom/aros-rom.bin\nkickstart_ext_file = $AROS_FILES/../aros-rom/aros-ext.bin|" \
  "$ROOT/ci/fs-uae/jamiga.fs-uae" | grep -v '^sound_card' > "$WORK/jamiga.fs-uae"
echo "uae_sound_stereo_separation = 10" >> "$WORK/jamiga.fs-uae"

# What goes out at the serial port comes back in
python3 "$ROOT/ci/midiloop.py" "$WORK/serial" &
LOOP=$!
echo "serial_port = $WORK/serial" >> "$WORK/jamiga.fs-uae"

[ -z "${CPU:-}" ] || "$ROOT/ci/fs-uae/cpu.sh" "$CPU" "$WORK/jamiga.fs-uae"

Xvfb :$SCREEN -screen 0 1024x768x24 >/dev/null 2>&1 &
XVFB=$!
sleep 2
(cd "$WORK" && DISPLAY=:$SCREEN ALSOFT_CONF="$WORK/alsoft.conf" ALSOFT_DRIVERS=wave SDL_AUDIODRIVER=dummy \
  exec fs-uae jamiga.fs-uae >"$OUT/fs-uae.log" 2>&1) &
UAE=$!
t=0
start=0
midi=0
end=0
while [ $t -lt "${SOUND_TIMEOUT:-240}" ]; do
  sleep 1; t=$((t+1))
  # The recording from here on has the tones (it goes on in real time)
  if [ $start = 0 ] && [ -f "$WORK/dh0/out/played.txt" ]; then start=$(stat -c %s "$WORK/sound.wav"); fi
  if [ $midi = 0 ] && [ -f "$WORK/dh0/out/toned.txt" ]; then midi=$(stat -c %s "$WORK/sound.wav"); fi
  if [ $end = 0 ] && [ -f "$WORK/dh0/out/midi.txt" ]; then end=$(stat -c %s "$WORK/sound.wav"); fi
  [ -f "$WORK/dh0/out/done.txt" ] && break
done
kill $UAE 2>/dev/null; sleep 1; kill $XVFB $LOOP 2>/dev/null
cp "$WORK"/dh0/out/*.txt "$OUT/" 2>/dev/null
cat "$OUT/play.txt" "$OUT/tones.txt" "$OUT/midicheck.txt" "$OUT/record.txt" "$OUT/midirecord.txt" "$OUT/midiport.txt"
# The sequencer sends the same as the one of the JDK
java -cp "$WORK/dh0/test" MidiTest order > "$OUT/jdk-order.txt" 2>/dev/null
diff "$OUT/jdk-order.txt" "$OUT/order.txt" && echo "MidiTest order: like the JDK"
python3 "$ROOT/ci/soundcheck.py" "$WORK/sound.wav" --from "$start" --to "$midi" -v | tee "$OUT/check.txt"
python3 "$ROOT/ci/soundcheck.py" "$WORK/sound.wav" --from "$midi" --to "$end" --midi -v | tee "$OUT/midi.txt"
rm -rf "$WORK"
grep -q '^DONE' "$OUT/midi.txt" && grep -q '^ALL OK' "$OUT/midicheck.txt" &&
  grep -q '^DONE' "$OUT/record.txt" && grep -q '^ALL OK' "$OUT/midirecord.txt" && grep -q '^ALL OK' "$OUT/midiport.txt" && cmp "$OUT/jdk-order.txt" "$OUT/order.txt" && grep -q '^DONE' "$OUT/order.txt" &&
  grep -q '^DONE' "$OUT/play.txt" && grep -q '^DONE' "$OUT/tones.txt" && grep -q '^DONE' "$OUT/check.txt"
