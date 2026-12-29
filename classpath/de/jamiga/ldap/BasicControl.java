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

package de.jamiga.ldap;

import javax.naming.ldap.Control;

/** A control whose value is known only as bytes: a ControlFactory of the program can make more of it */
class BasicControl implements Control
{
  private static final long serialVersionUID = -5914033725246428413L;

  private final String id;
  private final boolean critical;
  private final byte[] value;

  BasicControl(String id, boolean critical, byte[] value)
  {
    this.id = id;
    this.critical = critical;
    this.value = value;
  }

  public String getID()
  {
    return id;
  }

  public boolean isCritical()
  {
    return critical;
  }

  public byte[] getEncodedValue()
  {
    return value;
  }

  /** For the end of a message, or null */
  static byte[] encode(Control[] controls, boolean manageReferrals)
  {
    if ((controls == null || controls.length == 0) && ! manageReferrals)
      return null;
    Ber b = new Ber();
    int all = b.begin(0xa0);
    for (int i = 0; controls != null && i < controls.length; i++)
      encode(b, controls[i].getID(), controls[i].isCritical(), controls[i].getEncodedValue());
    if (manageReferrals)
      encode(b, "2.16.840.1.113730.3.4.2", false, null);
    b.finish(all);
    return b.toByteArray();
  }

  private static void encode(Ber b, String id, boolean critical, byte[] value)
  {
    int one = b.begin(Ber.SEQUENCE);
    b.string(id);
    if (critical)
      b.bool(Ber.BOOLEAN, true);
    if (value != null)
      b.octets(Ber.OCTETS, value);
    b.finish(one);
  }
}
