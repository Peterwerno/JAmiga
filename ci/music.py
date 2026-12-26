#!/usr/bin/env python3
"""Writes the pieces of music in examples/musik (Standard MIDI Files): two
well-known pieces for the piano, a melody for an orchestra (Bach and Beethoven,
long in the public domain) and a small band with drums, made for JAmiga.

Usage: ci/music.py <drawer>      ci/music.py --events <file.mid> <rate>
The second form prints the events of a file for ci/synthtest.c.

Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
"""
import re
import struct
import sys

PPQ = 96
NAMES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def pitch(name):
    """C4 is the middle C"""
    n = NAMES[name[0]] + 12 * (int(name[-1]) + 1)
    return n + name.count('#') - name.count('b')


class Part:
    """One track with one channel; times and lengths in quarter notes"""

    def __init__(self, name, channel, program, volume=100, pan=64):
        self.events = [(0, 0, b'\xff\x03' + bytes([len(name)]) + name.encode('latin-1')),
                       (0, 1, bytes([0xb0 | channel, 7, volume])), (0, 1, bytes([0xb0 | channel, 10, pan]))]
        if channel != 9:
            self.events.append((0, 1, bytes([0xc0 | channel, program])))
        self.channel = channel
        self.time = 0

    def note(self, at, name, length, velocity=90):
        n = name if isinstance(name, int) else pitch(name)
        self.events.append((round(at * PPQ), 3, bytes([0x90 | self.channel, n, velocity])))
        self.events.append((round((at + length) * PPQ) - 1, 2, bytes([0x80 | self.channel, n, 0])))

    def control(self, at, number, value):
        self.events.append((round(at * PPQ), 1, bytes([0xb0 | self.channel, number, value])))

    def play(self, text, velocity=90, legato=0.95):
        """'C4:1 E4+G4:0.5 -:1': notes, chords and rests one after the other"""
        for word in text.split():
            names, length = word.split(':')
            if names != '-':
                for name in names.split('+'):
                    self.note(self.time, name, float(length) * legato, velocity)
            self.time += float(length)


def number(n):
    b = [n & 127]
    while n > 127:
        n >>= 7
        b.insert(0, n & 127 | 128)
    return bytes(b)


def chunk(events):
    data, now = b'', 0
    for at, order, message in sorted(events, key=lambda e: (e[0], e[1])):
        data += number(at - now) + message
        now = at
    data += number(PPQ if now else 0) + b'\xff\x2f\x00'
    return b'MTrk' + struct.pack('>I', len(data)) + data


def write(name, title, signature, tempos, parts):
    first = [(0, 0, b'\xff\x03' + bytes([len(title)]) + title.encode('latin-1')),
             (0, 0, b'\xff\x58\x04' + bytes([signature[0], {2: 1, 4: 2, 8: 3}[signature[1]], 24, 8]))]
    for at, bpm in tempos:
        first.append((round(at * PPQ), 0, b'\xff\x51\x03' + struct.pack('>I', round(60000000 / bpm))[1:]))
    with open(name, 'wb') as f:
        f.write(b'MThd' + struct.pack('>IHHH', 6, 1, len(parts) + 1, PPQ) + chunk(first))
        for p in parts:
            f.write(chunk(p.events))


def prelude(name):
    """Bach, prelude in C major, BWV 846"""
    bars = """C4 E4 G4 C5 E5|C4 D4 A4 D5 F5|B3 D4 G4 D5 F5|C4 E4 G4 C5 E5|C4 E4 A4 E5 A5|C4 D4 F#4 A4 D5
        B3 D4 G4 D5 G5|B3 C4 E4 G4 C5|A3 C4 E4 G4 C5|D3 A3 D4 F#4 C5|G3 B3 D4 G4 B4|G3 Bb3 E4 G4 C#5
        F3 A3 D4 A4 D5|F3 Ab3 D4 F4 B4|E3 G3 C4 G4 C5|E3 F3 A3 C4 F4|D3 F3 A3 C4 F4|G2 D3 G3 B3 F4
        C3 E3 G3 C4 E4|C3 G3 Bb3 C4 E4|F2 F3 A3 C4 E4|F#2 C3 A3 C4 Eb4|Ab2 F3 B3 C4 D4|G2 F3 G3 B3 D4
        G2 E3 G3 C4 E4|G2 D3 G3 C4 F4|G2 D3 G3 B3 F4|G2 Eb3 A3 C4 F#4|G2 E3 G3 C4 G4|G2 D3 G3 C4 F4
        G2 D3 G3 B3 F4|C2 C3 G3 Bb3 E4"""
    p = Part('Klavier', 0, 0, 110)
    bars = [b.split() for line in bars.split('\n') for b in line.split('|')]
    t = 0
    for i, b in enumerate(bars):
        for half in (0, 2):
            loud = 66 + (i % 8) * 2 - half * 2
            p.note(t + half, b[0], 1.95, loud + 6)
            p.note(t + half + 0.25, b[1], 1.7, loud)
            for j, k in enumerate((2, 3, 4, 2, 3, 4)):
                p.note(t + half + 0.5 + j / 4, b[k], 0.27, loud)
        t += 4
    for low, rest in (('C2 C3', 'F3 A3 C4 F4 C4 A3 C4 A3 F3 A3 F3 D3 F3 D3'), ('C2 B2', 'G4 B4 D5 F5 D5 B4 D5 B4 G4 B4 D4 F4 E4 D4')):
        low = low.split()
        p.note(t, low[0], 3.95, 74)
        p.note(t + 0.25, low[1], 3.7, 68)
        for j, n in enumerate(rest.split()):
            p.note(t + 0.5 + j / 4, n, 0.27, 66)
        t += 4
    for n in 'C2 C3 E4 G4 C5'.split():
        p.note(t, n, 4, 72)
    write(name, 'Bach: Pr\xe4ludium C-Dur, BWV 846', (4, 4), [(0, 72), (t - 6, 62), (t - 2, 50)], [p])


def elise(name):
    """Beethoven, "Fuer Elise", the first part with its repeats"""
    right, left = Part('Rechte Hand', 0, 0, 110, 74), Part('Linke Hand', 1, 0, 100, 54)
    # sixteenths; '.' holds the note before, '-' is a rest
    a = 'E5 D#5|E5 D#5 E5 B4 D5 C5|A4 . - C4 E4 A4|B4 . - E4 G#4 B4|C5 . - E4 E5 D#5|E5 D#5 E5 B4 D5 C5|A4 . - C4 E4 A4|'
    la = '- -|- - - - - -|A2 E3 A3 - - -|E2 E3 G#3 - - -|A2 E3 A3 - - -|- - - - - -|A2 E3 A3 - - -|'
    end, lend = 'B4 . - E4 C5 B4|A4 . . . ', 'E2 E3 G#3 - - -|A2 E3 A3 . '
    b = '- B4 C5 D5|E5 . . G4 F5 E5|D5 . . F4 E5 D5|C5 . . E4 D5 C5|B4 . - E4 E5 -|- E5 E6 - - D#5|E5 - - D#5 E5 D#5|'
    lb = '- - - -|C3 G3 C4 - - -|G2 G3 B3 - - -|A2 E3 A3 - - -|E2 E3 E4 - - E4|E5 - - D#5 E5 -|- D#5 E5 - - -|'
    b = b.replace('- B4 C5 D5|', 'A4 B4 C5 D5|')
    first, second = a + end, a.replace('E5 D#5|', '', 1)
    for part, a1, e1, b1, up in ((right, a, end, b, 0), (left, la, lend, lb, 0)):
        again = a1.split('|', 1)[1]
        short = e1.rsplit('|', 1)[0] + '|' + ' '.join(e1.rsplit('|', 1)[1].split()[:2]) + ' '
        bridge = b1.split('|', 1)
        music = a1 + e1 + a1 + short + b1 + again + short + b1 + again + e1
        t, held = 0, None
        notes = []
        for w in music.replace('|', ' ').split():
            if w == '.':
                notes[-1][2] += 1
            elif w != '-':
                notes.append([t, w, 1])
            t += 1
        for at, n, length in notes:
            part.note(at / 4, n, max(length, 1.4) / 4, 70 if part is right else 56)
    write(name, 'Beethoven: F\xfcr Elise', (3, 8), [(0, 66), (t / 4 - 1, 50)], [right, left])


def joy(name):
    """Beethoven, "Freude, schoener Goetterfunken" for an orchestra"""
    a = 'F#4:1 F#4:1 G4:1 A4:1 A4:1 G4:1 F#4:1 E4:1 D4:1 D4:1 E4:1 F#4:1 '
    one, two = a + 'F#4:1.5 E4:0.5 E4:2 ', a + 'E4:1.5 D4:0.5 D4:2 '
    b = 'E4:1 E4:1 F#4:1 D4:1 E4:1 F#4:0.5 G4:0.5 F#4:1 D4:1 E4:1 F#4:0.5 G4:0.5 F#4:1 E4:1 D4:1 E4:1 A3:1 F#4:2 F#4:1 G4:1 A4:1 A4:1 G4:1 F#4:1 E4:1 D4:1 D4:1 E4:1 F#4:1 E4:1.5 D4:0.5 D4:2 '

    def move(text, steps):
        return re.sub(r'([A-G]#?)(\d)', lambda m: m.group(1) + str(int(m.group(2)) + steps), text)

    def rest(n):
        return '-:%d ' % n
    chords1 = 'F#3+A3:4 G3+C#4:3 G3+C#4:1 F#3+B3:4 '
    chords = chords1 + 'G3+A3:4 ' + chords1 + 'G3+A3:2 F#3+A3:2 '
    chords2 = 'G3+C#4:4 G3+C#4:2 F#3+A3:2 G3+C#4:2 A#3+C#4:2 B3+D4:1 G#3+B3:1 G3+C#4:1 A3+D4:1 ' + 'F#3+A3:3 ' + 'G3+C#4:3 G3+C#4:1 F#3+B3:4 G3+A3:2 F#3+A3:2 '
    chords2 = chords2.replace('F#3+A3:3 ', 'F#3+A3:4 ', 1)
    bass1 = 'D3:2 D3:2 A2:2 A2:2 B2:2 B2:2 '
    bass = bass1 + 'A2:2 A2:2 ' + bass1 + 'A2:2 D3:2 '
    bass2 = 'A2:2 D3:2 A2:2 D3:2 A2:2 F#2:2 B2:1 E3:1 A2:2 D3:2 D3:2 A2:2 A2:2 B2:2 B2:2 A2:2 D3:2 '
    cello, viola, violin, second = Part('Violoncello', 0, 42, 105, 90), Part('Bratsche', 1, 41, 80, 80), Part('Violinen', 2, 48, 100, 36), Part('Kontrabass', 3, 43, 100, 95)
    flute, horn, trumpet, trombone, drums = Part('Fl\xf6te', 4, 73, 85, 50), Part('H\xf6rner', 5, 60, 80, 40), Part('Trompeten', 6, 56, 88, 76), Part('Posaunen', 7, 57, 78, 84), Part('Pauken', 8, 47, 100, 64)
    cello.play(move(one + two, -1), 84)
    cello.play(bass2 + bass + bass2, 80)
    second.play(rest(32) + bass2 + move(bass + bass2, -1), 88)
    viola.play(rest(32) + move(b, 0), 80)
    viola.play(chords + chords2, 76)
    violin.play(rest(64) + move(one + two + b, 1), 92)
    flute.play(rest(64) + move(one + two + b, 1), 70)
    horn.play(rest(32) + chords2 + chords + chords2, 70)
    trumpet.play(rest(96) + b.replace('A3', 'A4'), 90)
    trombone.play(rest(96) + chords2, 78)
    for bar in range(16, 32):
        n = 'D2' if bar % 4 != 1 and bar % 4 != 3 else 'A2'
        drums.note(bar * 4, n, 1, 74 if bar < 24 else 92)
        if bar >= 24:
            drums.note(bar * 4 + 2, n, 1, 70)
    for i in range(16):
        drums.note(126 + i / 8, 'D2', 0.125, 60 + 3 * i)
    end = 128
    for p, n in ((violin, 'D5+F#5+A5'), (viola, 'F#3+A3'), (cello, 'D3'), (second, 'D2'), (flute, 'D6'), (horn, 'A3+D4'), (trumpet, 'D5'), (trombone, 'F#3+D3'), (drums, 'D2')):
        for x in n.split('+'):
            p.note(end, x, 3.5, 96)
    write(name, 'Beethoven: Freude, sch\xf6ner G\xf6tterfunken', (4, 4), [(0, 126), (124, 112), (127, 84)],
          [cello, viola, violin, second, flute, horn, trumpet, trombone, drums])


def band(name):
    """A small band: drums, bass, electric piano, guitar, strings and a lead"""
    chords = [('A', 'A3 C4 E4'), ('F', 'A3 C4 F4'), ('C', 'G3 C4 E4'), ('G', 'G3 B3 D4')] * 2 + \
             [('D', 'A3 D4 F4'), ('A', 'A3 C4 E4'), ('F', 'A3 C4 F4'), ('E', 'G#3 B3 E4')]
    drums, bass, piano = Part('Schlagzeug', 9, 0, 104), Part('Bass', 1, 33, 104), Part('E-Piano', 2, 4, 88, 40)
    guitar, strings, lead, bells = Part('Gitarre', 3, 27, 74, 96), Part('Streicher', 4, 48, 66, 64), Part('Melodie', 5, 80, 84, 64), Part('Vibraphon', 6, 11, 90, 30)
    bars = 4 + 12 + 12 + 4
    for bar in range(bars):
        t = bar * 4
        root, notes = chords[(bar - 4) % 12] if bar < 28 and bar >= 4 else chords[bar % 4]
        notes = notes.split()
        last = bar % 4 == 3
        # drums
        if bar >= 2:
            for at in (0, 1.75, 2, 3.25) if not last else (0, 1.75, 2):
                drums.note(t + at, 36, 0.2, 100 if at in (0, 2) else 80)
            for at in (1, 3):
                drums.note(t + at, 38, 0.2, 98)
        for i in range(8):
            drums.note(t + i / 2, 46 if i == 7 and not last else 42, 0.2, 84 if i % 2 == 0 else 58)
        if bar in (4, 16, 28):
            drums.note(t, 49, 1, 96)
        if last and bar >= 3:
            for i, n in enumerate((50, 50, 47, 47, 43, 43)):
                drums.note(t + 2.5 + i / 4, n, 0.2, 80 + 4 * i)
        # bass
        low = root + ('2' if root in 'ABCDE' and root != 'A' and root != 'B' else '1')
        for at, n, length in ((0, 0, 0.7), (0.75, 0, 0.2), (1.5, 12, 0.4), (2, 0, 0.7), (2.75, 0, 0.2), (3.25, 12, 0.2), (3.5, 7, 0.4)):
            bass.note(t + at, pitch(low) + n, length, 96)
        # chords on the off-beats, arpeggios, long notes
        for at, length in ((0, 1.3), (1.5, 0.4), (2.5, 1.3)):
            for n in notes:
                piano.note(t + at, n, length, 72)
        if bar >= 8:
            for i in range(8):
                guitar.note(t + i / 2, pitch(notes[(0, 1, 2, 1, 0, 2, 1, 2)[i]]) + 12, 0.45, 66)
        if bar >= 16:
            for n in notes:
                strings.note(t, pitch(n) + 12, 3.9, 70)
    lead.time = 16
    tune = """A4:1.5 C5:0.5 E5:1 D5:0.5 C5:0.5|C5:1.5 A4:0.5 A4:2|G4:1 C5:1 E5:1.5 D5:0.5|D5:3 -:1
        A4:1.5 C5:0.5 E5:1 G5:0.5 E5:0.5|F5:1.5 E5:0.5 C5:2|E5:1 D5:1 C5:1 E5:1|D5:2.5 -:1.5
        F5:1.5 E5:0.5 D5:1 F5:1|E5:1.5 D5:0.5 C5:1 A4:1|C5:1 A4:1 F5:1 E5:0.5 D5:0.5|E5:2 G#4:1 B4:1"""
    tune = tune.replace('|', ' ')
    lead.play(tune, 88)
    lead.play(tune, 92)
    lead.note(112, 'A4', 3.5, 90)
    for bar in range(4, 28):
        for at in (0.5, 1.5, 2.5, 3.5):
            lead.control(bar * 4 + at, 1, 40 if at in (1.5, 3.5) else 0)
    bells.time = 64
    bells.play(re.sub(r'([A-G]#?)(\d)', lambda m: m.group(1) + str(int(m.group(2)) + 1), tune), 60)
    t = bars * 4
    for p, n in ((bass, 'A1'), (piano, 'A3+C4+E4'), (guitar, 'A4'), (strings, 'A4+C5+E5'), (bells, 'A5+E6')):
        for x in n.split('+'):
            p.note(t, x, 3.5, 84)
    drums.note(t, 36, 0.2, 100)
    drums.note(t, 49, 1, 100)
    write(name, 'Die kleine Band', (4, 4), [(0, 112), (t, 80)], [drums, bass, piano, guitar, strings, lead, bells])


def events(name, rate):
    """All tracks in one list, with the times in frames"""
    data = open(name, 'rb').read()
    tracks, division = struct.unpack('>HH', data[10:14])
    p, found = 14, []
    for track in range(tracks):
        end = p + 8 + struct.unpack('>I', data[p + 4:p + 8])[0]
        p += 8
        tick = status = 0

        def value():
            nonlocal p
            n = 0
            while True:
                b = data[p]
                p += 1
                n = n << 7 | b & 127
                if b < 128:
                    return n
        while p < end:
            tick += value()
            if data[p] & 128:
                status = data[p]
                p += 1
            if status >= 0xf0:
                kind = data[p] if status == 0xff else 0
                p += status == 0xff
                n = value()
                if kind == 0x51:
                    found.append((tick, track, 'tempo', int.from_bytes(data[p:p + n], 'big')))
                p += n
            else:
                n = 1 if status & 0xe0 == 0xc0 else 2
                found.append((tick, track, 'send', status | data[p] << 8 | (data[p + 1] << 16 if n == 2 else 0)))
                p += n
    time, last, tempo = 0.0, 0, 500000
    for tick, track, what, x in sorted(found, key=lambda e: e[0]):
        time += (tick - last) * tempo / 1e6 / division
        last = tick
        if what == 'tempo':
            tempo = x
        else:
            print(int(time * rate), '%x' % x)


if __name__ == '__main__':
    if sys.argv[1] == '--events':
        events(sys.argv[2], int(sys.argv[3]))
    else:
        d = sys.argv[1].rstrip('/') + '/'
        prelude(d + 'Praeludium.mid')
        elise(d + 'Elise.mid')
        joy(d + 'Freude.mid')
        band(d + 'Band.mid')
