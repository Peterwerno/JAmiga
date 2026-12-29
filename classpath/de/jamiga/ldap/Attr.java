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

import java.util.Arrays;
import java.util.HashSet;
import javax.naming.NamingException;
import javax.naming.OperationNotSupportedException;
import javax.naming.directory.BasicAttribute;
import javax.naming.directory.DirContext;

/** An attribute from a server, which can tell more about it */
final class Attr extends BasicAttribute
{
  private static final long serialVersionUID = 5868257383245726135L;

  /** Those whose values are bytes, and not text */
  private static final HashSet BINARY = new HashSet(Arrays.asList(new String[] {
    "photo", "personalsignature", "audio", "jpegphoto", "javaserializeddata", "thumbnailphoto", "thumbnaillogo",
    "userpassword", "usercertificate", "cacertificate", "authorityrevocationlist", "certificaterevocationlist",
    "crosscertificatepair", "x500uniqueidentifier"
  }));

  private final transient LdapCtx ctx;

  Attr(String id, LdapCtx ctx)
  {
    super(id);
    this.ctx = ctx;
  }

  static boolean isBinary(String lowerCaseId)
  {
    return BINARY.contains(lowerCaseId);
  }

  /** Without a search if it is there already: the server has no value twice */
  void append(Object value)
  {
    values.add(value);
  }

  public DirContext getAttributeDefinition() throws NamingException
  {
    return definition(false);
  }

  public DirContext getAttributeSyntaxDefinition() throws NamingException
  {
    return definition(true);
  }

  private DirContext definition(boolean syntax) throws NamingException
  {
    if (ctx == null)
      throw new OperationNotSupportedException("The connection is not known any more");
    return ctx.definition(getID(), syntax);
  }
}
