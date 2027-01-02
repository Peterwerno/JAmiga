#!/usr/bin/env python3
"""Checks a recording of "java SoundTest tones" (WAV, 16 bit stereo, made in an
emulator, see ci/gui-test.sh): pitch, volume and side of each sound, and that
loops and streams have no gaps.

With --midi one of "java MidiTest tones": pitch and side of five notes and the
time between sixteen beats.

soundcheck.py recording.wav [-v] [--from <byte in the file>] [--to <byte>] [--midi]
"""
import array
import math
import sys
import wave

# What SoundTest.tones() plays: seconds, tones on the left and on the right side
A = 'all'
EXPECTED = [
    ('mono', 1, [440], [440]),
    ('stereo', 1, [500], [800]),
    ('44100 Hz', 1, [1000], [700]),
    ('-12 dB', 1, [600], [600]),
    ('right only', 1, [], [650]),
    ('8 loops', 2, [400], [400]),
    ('stream', 4, [900], [900]),
] + 8 * [
    ('six at once', 1, A, A),
]

w = wave.open(sys.argv[1])
verbose = '-v' in sys.argv
rate = w.getframerate()
assert w.getnchannels() == 2 and w.getsampwidth() == 2
if '--from' in sys.argv:
    w.setpos(max(0, int(sys.argv[sys.argv.index('--from') + 1]) - 100) // 4)
# (the emulator was stopped, so the length in the header may be wrong)
raw = w.readframes(1 << 30 if '--to' not in sys.argv else int(sys.argv[sys.argv.index('--to') + 1]) // 4 - w.tell())
data = array.array('h', raw[:len(raw) // 4 * 4])
if sys.byteorder == 'big':
    data.byteswap()
sides = [data[0::2], data[1::2]]
BLOCK = rate // 200     # 5 ms


def loudness(side):
    result = []
    for i in range(0, len(side) - BLOCK + 1, BLOCK):
        b = side[i:i + BLOCK]
        mean = sum(b) / BLOCK
        result.append(math.sqrt(sum((x - mean) ** 2 for x in b) / BLOCK))
    return result


def strength(b, hz):
    """Amplitude of one frequency (Goertzel)"""
    k = 2 * math.cos(2 * math.pi * hz / rate)
    s1 = s2 = 0.0
    for x in b:
        s1, s2 = x + k * s1 - s2, s1
    return 2 * math.sqrt(max(0, s1 * s1 + s2 * s2 - k * s1 * s2)) / len(b)


levels = [loudness(s) for s in sides]
QUIET = 60
loud = [max(a, b) > QUIET for a, b in zip(*levels)]
# Sounds are apart when there is nothing for 150 ms
parts = []
last = -100
for i, on in enumerate(loud):
    if on:
        if i - last > 30:
            parts.append([i, i])
        parts[-1][1] = i
        last = i
parts = [p for p in parts if p[1] - p[0] > (5 if '--midi' in sys.argv else 10)]

failed = 0


def check(ok, text):
    global failed
    if not ok:
        failed += 1
    if verbose or not ok:
        print('  ' + ('ok      ' if ok else 'FAILED  ') + text)


# What MidiTest.tones() plays: Hz, left compared to right
NOTES = [(440, 1), (880, 4), (587.3, 1 / 4), (261.6, 1), (220, 1)]


def midi():
    check(len(parts) == 21, '%d sounds, expected 21' % len(parts))
    for (hz, balance), (start, end) in zip(NOTES, parts):
        # a second and what sounds after it
        length = (end - start + 1) * BLOCK / rate
        check(1 < length < 1.5, '%.1f Hz: %.2f s long' % (hz, length))
        at = (start + 60) * BLOCK
        # FS-UAE changes the speed of its output a little all the time (up to 0.2 %),
        # and over half a second that is enough to miss the note at its exact pitch
        both = [max(strength(side[at:at + rate // 2], hz * (1 + x / 1000)) for x in range(-4, 5)) for side in sides]
        for side, found, label in zip(sides, both, ('left', 'right')):
            piece = side[at:at + rate // 2]
            # half a semitone beside it there must be nothing
            others = max(strength(piece, hz * x) for x in (0.5, 0.97, 1.03, 1.5))
            check(found > 200 and others < found / 5, '%s: strength %d, others %d' % (label, found, others))
        check(0.7 < both[0] / max(1, both[1]) / balance < 1.4, 'left/right %.2f' % (both[0] / max(1, both[1])))
    beats = [start * BLOCK / rate for start, _ in parts[5:]]
    for i in range(1, len(beats)):
        check(abs(beats[i] - beats[0] - i / 4) < 0.03, 'beat %d after %.3f s' % (i, beats[i] - beats[0]))
    print('FAILED: %d' % failed if failed else 'DONE')
    sys.exit(1 if failed else 0)


if '--midi' in sys.argv:
    midi()
check(len(parts) == len(EXPECTED), '%d sounds, expected %d' % (len(parts), len(EXPECTED)))
FREQUENCIES = [400, 440, 500, 600, 650, 700, 800, 900, 1000, 1100, 1300, 1500]
reference = None
for (name, seconds, left, right), (start, end) in zip(EXPECTED, parts):
    length = (end - start + 1) * BLOCK / rate
    print('%-12s at %6.2f s, %.2f s long' % (name, start * BLOCK / rate, length))
    check(abs(length - seconds) < 0.07, 'length %.3f s' % length)
    for side, tones, label in ((0, left, 'left'), (1, right, 'right')):
        middle = (start + end) // 2 * BLOCK
        piece = sides[side][middle - rate // 10:middle + rate // 10]
        found = {hz: strength(piece, hz) for hz in FREQUENCIES}
        level = levels[side][start + 4:end - 3]
        average = sum(level) / len(level)
        if tones == A:
            heard = [hz for hz in found if found[hz] > 300]
            check(len(heard) >= 1, '%s: hears %s' % (label, heard))
            continue
        if not tones:
            check(max(found.values()) < 60, '%s: silent, %d' % (label, average))
            continue
        most = max(found, key=found.get)
        others = sorted(found.values())[-2]
        check(most in tones and others < found[most] / 8, '%s: %d Hz, strength %d, others %d' % (label, most, found[most], others))
        check(min(level) > average * 0.6, '%s: no gaps, quietest %d, average %d' % (label, min(level), average))
        if name == 'mono':
            reference = average
        if name == '-12 dB':
            check(0.18 < average / reference < 0.33, '%s: volume %.2f' % (label, average / reference))
print('FAILED: %d' % failed if failed else 'DONE')
sys.exit(1 if failed else 0)
