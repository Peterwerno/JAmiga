#!/bin/bash
# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# Sound with the version for Java 17, on a 68060 in FS-UAE: ci/SoundTest.java,
# ci/SoundTest17.java and ci/MidiTest.java play, ci/soundcheck.py looks at the recording, as
# ci/sound-test.sh does for Java 1.4. Needs what ci/java17-68k-test.sh needs, and
# CLASSES, a drawer of ci/java17-classes.sh, if that is there already.
# Two Amigas run at the same time. Results go to sound-out-17/.
#   ci/java17-sound-test.sh
set -u
ROOT=$(cd "$(dirname "$0")/.." && pwd)
JDK17=${JDK17:-${JAVA_HOME_17_X64:-/usr/lib/jvm/java-17-openjdk-amd64}}
export JDK17 ROOT AROS_FILES=${AROS_FILES:?} OUT=${OUT:-$ROOT/sound-out-17} TIMEOUT=${TIMEOUT:-240}
export WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS
mkdir -p "$OUT" "$WORK/java17"
if [ -n "${CLASSES:-}" ]; then cp -rs "$(cd "$CLASSES" && pwd)/." "$WORK/java17/"
else "$ROOT/ci/java17-classes.sh" "$WORK/java17" || exit 1; fi
rm -rf "$WORK/java17/test" "$WORK/java17/java"
"$JDK17/bin/javac" -nowarn -Xlint:none -d "$WORK/java17/test" "$ROOT"/ci/{SoundTest,SoundTest17,MidiTest}.java 2>/dev/null || exit 1
cp "${JAVA17:-$ROOT/out/m68k-amigaos-17-fpu/java}" "$WORK/java17/java" || exit 1

# name, screen, then lines "file class argument"
amiga() {
  w=$WORK/$1
  mkdir -p "$w/dh0/S" "$w/out" "$w/dh0/Java17"
  cp -r "$AROS_FILES"/. "$w/dh0/"
  cp -rs "$WORK/java17/." "$w/dh0/Java17/"
  { printf 'Stack 100000\nFailAt 30\nC:MakeDir RAM:T\nC:Assign T: RAM:T\nCD SYS:Java17\n'
    while read -r file args; do echo "java -cp test $args >OUT:$file.txt"; echo "Echo done >OUT:$file.done"; done
    echo 'Echo done >OUT:all.done'; } > "$w/dh0/S/Startup-Sequence"
  printf '[general]\ndrivers = wave\nsample-type = int16\nchannels = stereo\n[wave]\nfile = %s\n' "$w/sound.wav" > "$w/alsoft.conf"
  python3 "$ROOT/ci/midiloop.py" "$w/serial" >/dev/null 2>&1 &
  loop=$!
  cat > "$w/a.fs-uae" <<C
[fs-uae]
amiga_model = A4000/040
cpu = 68060
uae_cpu_speed = max
kickstart_file = $AROS_FILES/../aros-rom/aros-rom.bin
kickstart_ext_file = $AROS_FILES/../aros-rom/aros-ext.bin
fast_memory = 0
zorro_iii_memory = 131072
hard_drive_0 = $w/dh0
hard_drive_1 = $w/out
hard_drive_1_label = OUT
hard_drive_1_priority = -128
floppy_drive_count = 0
joystick_port_1 = none
serial_port = $w/serial
uae_sound_stereo_separation = 10
C
  Xvfb ":$2" -screen 0 1024x768x24 >/dev/null 2>&1 &
  xvfb=$!
  sleep 2
  (cd "$w" && HOME=$w DISPLAY=:$2 ALSOFT_CONF=$w/alsoft.conf ALSOFT_DRIVERS=wave SDL_AUDIODRIVER=dummy \
    exec fs-uae a.fs-uae >"$OUT/fs-uae-$1.log" 2>&1) &
  uae=$!
  begin=$SECONDS
  # Where in the recording each program ends (it goes on in real time)
  while [ $((SECONDS - begin)) -lt "$TIMEOUT" ] && [ ! -f "$w/out/all.done" ]; do
    sleep 0.5
    for f in "$w"/out/*.done; do
      [ ! -f "$f" ] || [ -f "$f.at" ] || stat -c %s "$w/sound.wav" > "$f.at"
    done
  done
  kill $uae; sleep 1; kill $xvfb $loop
  cp "$w"/out/*.txt "$OUT/"
  echo "$1: $((SECONDS - begin)) s"
}

amiga sampled 311 2>/dev/null <<T &
play SoundTest play
tones SoundTest tones
java17 SoundTest17
T
amiga midi 312 2>/dev/null <<T &
order MidiTest order
miditones MidiTest tones
midicheck MidiTest check
midirecord MidiTest record
midiport MidiTest port
T
wait
"$JDK17/bin/java" -cp "$WORK/java17/test" MidiTest order > "$OUT/jdk-order.txt" 2>/dev/null
at() { cat "$WORK/$1/out/$2.done.at" 2>/dev/null || echo 0; }
python3 "$ROOT/ci/soundcheck.py" "$WORK/sampled/sound.wav" --from "$(at sampled play)" --to "$(at sampled tones)" -v > "$OUT/check.txt" 2>&1
python3 "$ROOT/ci/soundcheck.py" "$WORK/midi/sound.wav" --from "$(at midi order)" --to "$(at midi miditones)" --midi -v > "$OUT/midi.txt" 2>&1
[ -z "${KEEP:-}" ] || for a in sampled midi; do cp "$WORK/$a/sound.wav" "$OUT/$a.wav"; done
errors=0
ok() {
  if grep -q "^$2" "$OUT/$1.txt" 2>/dev/null; then echo "ok    $1"
  else echo "WRONG $1"; grep -v '^ok ' "$OUT/$1.txt" | tail -20; errors=$((errors + 1)); fi
}
ok java17 DONE; ok play DONE; ok tones DONE; ok check DONE; ok midi DONE
ok midicheck 'ALL OK'; ok midirecord 'ALL OK'; ok midiport 'ALL OK'
if cmp "$OUT/jdk-order.txt" "$OUT/order.txt"; then echo "ok    order: like the JDK"; else echo "WRONG order"; errors=$((errors + 1)); fi
echo "$errors errors"
[ $errors = 0 ]
