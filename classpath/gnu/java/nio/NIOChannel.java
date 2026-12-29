/*
 * File:    classpath/gnu/java/nio/NIOChannel.java
 * Project: JAmiga
 *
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
 *
 */

package gnu.java.nio;

/**
 * What the selector needs from a channel
 */
interface NIOChannel
{
  /** For ops of socket(): the numbers of de.jamiga.io.Net.select() */
  int READ = 1;
  int WRITE = 2;
  int CONNECT = 4;

  /** The number of the socket for de.jamiga.io.Net, or -1 */
  int getSocket();

  /** What to wait for, if the program is interested in these operations of SelectionKey */
  int waitFor(int interest);

  /** The operations of SelectionKey for the result of Net.select() */
  int translate(int ready);

  /** Operations that are possible now, known without the network (pipes) */
  int readyNow();

  /** A selector wants to know when readyNow() changes */
  void addSelector(SelectorImpl selector);

  void removeSelector(SelectorImpl selector);
}
