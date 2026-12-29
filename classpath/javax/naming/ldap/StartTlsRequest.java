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

package javax.naming.ldap;

import javax.naming.ConfigurationException;
import javax.naming.NamingException;

/** Asks the server to go on with TLS on the same connection */
public class StartTlsRequest implements ExtendedRequest
{
  private static final long serialVersionUID = 4441679576360753397L;

  public static final String OID = "1.3.6.1.4.1.1466.20037";

  public StartTlsRequest()
  {
  }

  public String getID()
  {
    return OID;
  }

  public byte[] getEncodedValue()
  {
    return null;
  }

  public ExtendedResponse createExtendedResponse(String id, byte[] berValue, int offset, int length)
    throws NamingException
  {
    if (id != null && ! id.equals(OID))
      throw new ConfigurationException("Start TLS received the following response instead of " + OID + ": " + id);
    return new de.jamiga.ldap.StartTls();
  }
}
