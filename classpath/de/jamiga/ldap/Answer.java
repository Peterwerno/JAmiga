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

import java.io.IOException;
import java.util.ArrayList;
import javax.naming.AuthenticationException;
import javax.naming.AuthenticationNotSupportedException;
import javax.naming.CommunicationException;
import javax.naming.ContextNotEmptyException;
import javax.naming.InvalidNameException;
import javax.naming.LimitExceededException;
import javax.naming.NameAlreadyBoundException;
import javax.naming.NameNotFoundException;
import javax.naming.NamingException;
import javax.naming.NoPermissionException;
import javax.naming.OperationNotSupportedException;
import javax.naming.ServiceUnavailableException;
import javax.naming.SizeLimitExceededException;
import javax.naming.TimeLimitExceededException;
import javax.naming.directory.AttributeInUseException;
import javax.naming.directory.InvalidAttributeIdentifierException;
import javax.naming.directory.InvalidAttributeValueException;
import javax.naming.directory.InvalidSearchFilterException;
import javax.naming.directory.NoSuchAttributeException;
import javax.naming.directory.SchemaViolationException;
import javax.naming.ldap.Control;

/** How the server says that an operation is finished: LDAPResult (RFC 2251, 4.1.10) */
final class Answer
{
  static final int OK = 0, PROTOCOL_ERROR = 2, REFERRAL = 10, NO_SUCH_OBJECT = 32;

  final int code;
  /** How far the server knows the name */
  final String matched;
  private final String text;
  /** The URLs of a server that knows more, or null */
  final ArrayList referrals;
  /** Of an ExtendedResponse */
  String id;
  byte[] value;
  final Control[] controls;

  Answer(Ber message) throws IOException
  {
    Ber b = message.open();
    code = b.integer(Ber.ENUMERATED);
    matched = b.string();
    text = b.string();
    ArrayList urls = null;
    if (b.peek() == 0xa3)
      {
        urls = new ArrayList();
        for (Ber r = b.open(); r.more();)
          urls.add(r.string());
      }
    if (b.peek() == 0x87)
      b.octets(0x87);                                   // SASL
    if (b.peek() == 0x8a)
      id = b.string(0x8a);
    if (b.peek() == 0x8b)
      value = b.octets(0x8b);
    referrals = urls;
    controls = controls(message);
  }

  /** The controls at the end of a message, or null */
  static Control[] controls(Ber message) throws IOException
  {
    if (message.peek() != 0xa0)
      return null;
    ArrayList list = new ArrayList();
    for (Ber b = message.open(); b.more();)
      {
        Ber c = b.open(Ber.SEQUENCE);
        String id = c.string();
        boolean critical = c.peek() == Ber.BOOLEAN && c.bool();
        list.add(new BasicControl(id, critical, c.more() ? c.octets(Ber.OCTETS) : null));
      }
    return (Control[]) list.toArray(new Control[list.size()]);
  }

  private static final String[] TEXTS = {
    "Success", "Operations Error", "Protocol Error", "Timelimit Exceeded", "Sizelimit Exceeded", "Compare False",
    "Compare True", "Authentication Method Not Supported", "Strong Authentication Required", null,
    "Referral", "Administrative Limit Exceeded", "Unavailable Critical Extension", "Confidentiality Required",
    "SASL Bind In Progress", null, "No Such Attribute", "Undefined Attribute Type", "Inappropriate Matching",
    "Constraint Violation", "Attribute Or Value Exists", "Invalid Attribute Syntax",
    null, null, null, null, null, null, null, null, null, null,
    "No Such Object", "Alias Problem", "Invalid DN Syntax", null, "Alias Dereferencing Problem",
    null, null, null, null, null, null, null, null, null, null, null,
    "Inappropriate Authentication", "Invalid Credentials", "Insufficient Access Rights", "Busy", "Unavailable",
    "Unwilling To Perform", "Loop Detect", null, null, null, null, null, null, null, null, null,
    "Naming Violation", "Object Class Violation", "Not Allowed On Non-leaf", "Not Allowed On RDN",
    "Entry Already Exists", "Object Class Modifications Prohibited", null, "Affects Multiple DSAs"
  };

  String message()
  {
    String s = text;
    if (s.length() == 0 && code >= 0 && code < TEXTS.length)
      s = TEXTS[code];
    if (s == null || s.length() == 0)
      s = code == 80 ? "Other" : "Unknown error";
    // (some servers send a 0 at the end)
    return "[LDAP: error code " + code + " - " + s.replace('\0', ' ') + "]";
  }

  /** The exceptions are laid down in the documents of JNDI. "name" is what the program asked for */
  NamingException exception(javax.naming.Name name)
  {
    String s = message();
    switch (code)
      {
      case PROTOCOL_ERROR:
        return new CommunicationException(s);
      case 3:
        return new TimeLimitExceededException(s);
      case 4:
        return new SizeLimitExceededException(s);
      case 7:
      case 8:
      case 13:
      case 48:
        return new AuthenticationNotSupportedException(s);
      case 11:
        return new LimitExceededException(s);
      case 12:
      case 53:
        return new OperationNotSupportedException(s);
      case 16:
        return new NoSuchAttributeException(s);
      case 17:
        return new InvalidAttributeIdentifierException(s);
      case 18:
        return new InvalidSearchFilterException(s);
      case 19:
      case 21:
        return new InvalidAttributeValueException(s);
      case 20:
        return new AttributeInUseException(s);
      case NO_SUCH_OBJECT:
        return new NameNotFoundException(s);
      case 34:
      case 64:
        return new InvalidNameException(name == null ? s : name + ": " + s);
      case 49:
        return new AuthenticationException(s);
      case 50:
        return new NoPermissionException(s);
      case 51:
      case 52:
        return new ServiceUnavailableException(s);
      case 65:
      case 67:
      case 69:
        return new SchemaViolationException(s);
      case 66:
        return new ContextNotEmptyException(s);
      case 68:
        return new NameAlreadyBoundException(s);
      default:
        return new NamingException(s);
      }
  }
}
