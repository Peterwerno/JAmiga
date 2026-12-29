#!/usr/bin/env python3
# A serial port for FS-UAE whose output is its input, for "MidiTest port":
#   ci/midiloop.py <link>      and in the configuration serial_port = <link>
# Runs until it is killed.
# Peter Werno <pwerno@gmx.de>, LGPL 2.1 or later
import os
import sys
import tty

master, slave = os.openpty()
tty.setraw(master)
tty.setraw(slave)
if os.path.lexists(sys.argv[1]):
    os.remove(sys.argv[1])
os.symlink(os.ttyname(slave), sys.argv[1])
while True:
    data = os.read(master, 4096)
    while data:
        data = data[os.write(master, data):]
