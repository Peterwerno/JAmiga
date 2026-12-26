/*
 * Copyright (C) 2026 Peter Werno
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 *
 * Peter Werno <pwerno@gmx.de>
 */

package javax.sound.midi;

/**
 * The events of a track in the order of their times. The last one is always
 * "end of track". An array of its own, because the usual way to fill a track,
 * thousands of events one after the other, should take little time.
 */
public class Track
{
  private MidiEvent[] events = new MidiEvent[16];
  private int size;
  private MidiEvent end;

  Track()
  {
    MetaMessage message = new MetaMessage();
    try
      {
        message.setMessage(0x2f, new byte[0], 0);
      }
    catch (InvalidMidiDataException e)
      {
      }
    events[0] = end = new MidiEvent(message, 0);
    size = 1;
  }

  /** Returns false if the event is in this track already */
  public synchronized boolean add(MidiEvent event)
  {
    long tick = event.getTick();
    if (tick > end.getTick())
      end.setTick(tick);
    MidiMessage message = event.getMessage();
    if (message instanceof MetaMessage && ((MetaMessage) message).getType() == 0x2f)
      return false;
    MidiEvent[] e = events;
    int i = size - 1;
    while (i > 0 && e[i - 1].getTick() > tick)
      i--;
    for (int j = i - 1; j >= 0 && e[j].getTick() == tick; j--)
      if (e[j] == event)
        return false;
    if (size == e.length)
      {
        events = new MidiEvent[size * 2];
        System.arraycopy(e, 0, events, 0, size);
        e = events;
      }
    if (i == size - 1)
      e[size] = end;
    else
      System.arraycopy(e, i, e, i + 1, size - i);
    e[i] = event;
    size++;
    return true;
  }

  public synchronized boolean remove(MidiEvent event)
  {
    for (int i = 0; i < size - 1; i++)
      if (events[i] == event)
        {
          System.arraycopy(events, i + 1, events, i, size - i - 1);
          events[--size] = null;
          // (the end does not move)
          return true;
        }
    return false;
  }

  public MidiEvent get(int index) throws ArrayIndexOutOfBoundsException
  {
    if (index >= size)
      throw new ArrayIndexOutOfBoundsException("Index: " + index + ", Size: " + size);
    return events[index];
  }

  public int size()
  {
    return size;
  }

  public long ticks()
  {
    return end.getTick();
  }
}
