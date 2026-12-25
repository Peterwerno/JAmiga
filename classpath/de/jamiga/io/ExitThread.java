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

package de.jamiga.io;

/**
 * Ends the VM after a Ctrl-C if the program has shutdown hooks. The hooks
 * run in this thread, while the main thread goes on as usual.
 */
final class ExitThread extends Thread
{
  private final int code;

  private ExitThread(int code)
  {
    super("Ctrl-C");
    this.code = code;
  }

  public void run()
  {
    Runtime.getRuntime().exit(code);
  }

  /** Called by the VM (src/ctrlc.c) in the main thread */
  static void exit(int code)
  {
    new ExitThread(code).start();
  }
}
