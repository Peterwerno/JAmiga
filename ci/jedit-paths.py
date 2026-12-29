#!/usr/bin/env python3
#
# File:    ci/jedit-paths.py
# Project: JAmiga
#
# Corrects jEdit 4.2 for the paths of AmigaDOS ("Work:Texts/a.txt"), for
# ci/big-apps.sh. jEdit knows volumes only on Windows: it took such a path for a
# relative one and put it behind the current directory, so that the file window
# could not go into any drawer.
#
# usage: ci/jedit-paths.py <drawer with the sources>   changes them, prints the names
#        ci/jedit-paths.py <jedit.jar> <drawer>        puts the classes into the JAR
#
# jEdit is under the GPL, so are these changes.

import os
import sys
import zipfile

CHANGES = {
    'MiscUtilities.java': [
        # isAbsolutePath(): the system counts as Unix because of the "/"
        ("""			if(path.length() > 0 && path.charAt(0) == '/')
				return true;
""", """			return new File(path).isAbsolute();
"""),
    ],
    'io/FileVFS.java': [
        # above a volume there is the list of volumes
        ("""				return path;
		}

		return super.getParentOfPath(path);
""", """				return path;
		}
		else if(path.length() > 1 && path.indexOf(':') == path.length() - 1)
			return FileRootsVFS.PROTOCOL + ":";

		return super.getParentOfPath(path);
"""),
        ("""			|| parent.endsWith("/"))
			return parent + path;
""", """			|| parent.endsWith("/") || parent.endsWith(":"))
			return parent + path;
"""),
        # no "ls" and "chmod" for each file that is saved
        ("""		if(OperatingSystem.isUnix())
		{
			String[] cmdarray = { "ls",""", """		if(OperatingSystem.isUnix() && path.startsWith("/"))
		{
			String[] cmdarray = { "ls","""),
        ("""			if(OperatingSystem.isUnix())
			{
				String[] cmdarray = { "chmod",""", """			if(OperatingSystem.isUnix() && path.startsWith("/"))
			{
				String[] cmdarray = { "chmod","""),
    ],
    'io/FileRootsVFS.java': [
        ("""			if(desktop == null)
				return roots;
""", """			if(desktop == null || !OperatingSystem.isWindows())
				return roots;
"""),
    ],
}

if len(sys.argv) == 2:
    for name, changes in CHANGES.items():
        name = os.path.join('org/gjt/sp/jedit', name)
        p = os.path.join(sys.argv[1], name)
        s = open(p, encoding='latin-1', newline='').read()
        for old, new in changes:
            assert s.count(old) == 1, (name, old)
            s = s.replace(old, new)
        open(p, 'w', encoding='latin-1', newline='').write(s)
        print(name)
else:
    jar, top = sys.argv[1:]
    new = {}
    for d, _, files in os.walk(top):
        for f in files:
            p = os.path.join(d, f)
            new[os.path.relpath(p, top)] = open(p, 'rb').read()
    with zipfile.ZipFile(jar) as z:
        entries = [(i, z.read(i)) for i in z.infolist()]
    assert set(new) <= set(i.filename for i, _ in entries), sorted(new)
    with zipfile.ZipFile(jar, 'w', zipfile.ZIP_DEFLATED) as z:
        for i, data in entries:
            z.writestr(i, new.get(i.filename, data), i.compress_type)
