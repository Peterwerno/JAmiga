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

package javax.naming.spi;

import java.util.Hashtable;
import javax.naming.CannotProceedException;
import javax.naming.Context;
import javax.naming.Name;
import javax.naming.NamingException;
import javax.naming.directory.Attributes;
import javax.naming.directory.DirContext;

/** NamingManager for directories, where objects have attributes */
public class DirectoryManager extends NamingManager
{
  DirectoryManager()
  {
  }

  public static DirContext getContinuationDirContext(CannotProceedException cpe) throws NamingException
  {
    Context c = getContinuationContext(cpe);
    if (c instanceof DirContext)
      return (DirContext) c;
    cpe.fillInStackTrace();
    throw cpe;
  }

  public static Object getObjectInstance(Object refInfo, Name name, Context nameCtx, Hashtable environment,
                                         Attributes attrs) throws Exception
  {
    return object(refInfo, name, nameCtx, environment, attrs, true);
  }

  public static DirStateFactory.Result getStateToBind(Object obj, Name name, Context nameCtx, Hashtable environment,
                                                      Attributes attrs) throws NamingException
  {
    return state(obj, name, nameCtx, environment, attrs);
  }
}
