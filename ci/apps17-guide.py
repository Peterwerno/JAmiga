# Written by Peter Werno <pwerno@gmx.de>, part of JAmiga (LGPL).
# The guides of the archive with the programs by other authors (release/apps)
# for Java 17. Usage: apps17-guide.py RELEASE/APPS OUT VERSION ARCHIVE SOURCES
import re, sys
texts, out, version, archive, sources = sys.argv[1:]

UNPACK = {"LIESMICH": ("""Auspacken
---------
Du brauchst zuerst JAmiga @VERSION@ selbst, mit Java 17. Packe dieses Archiv in
der Schublade von JAmiga aus. Für den PowerPC (AmigaOS 4.1 und MorphOS):

  lha x @ARCHIVE@ Work:JAmiga-17-ppc/

und für den 68k:

  lha x @ARCHIVE@ Work:JAmiga-17-68k/

Unter AmigaOS 4.1 heißt der Befehl  xadUnFile  statt  lha x .
Danach gibt es dort die Schublade Apps. Die Programme sind dieselben wie bei
JAmiga 1.4.2, neu sind NetBeans 29 und das Mailprogramm Pooka.


""", "Starten\n-------\n"), "README": ("""Unpacking
---------
You need JAmiga @VERSION@ itself first, with Java 17. Unpack this archive in
the drawer of JAmiga. For the PowerPC (AmigaOS 4.1 and MorphOS):

  lha x @ARCHIVE@ Work:JAmiga-17-ppc/

and for the 68k:

  lha x @ARCHIVE@ Work:JAmiga-17-68k/

Under AmigaOS 4.1 the command is  xadUnFile  instead of  lha x .
After that the drawer Apps is there. The programs are those of JAmiga 1.4.2.
New are NetBeans 29 and the mail program Pooka.


""", "Starting\n--------\n")}
# (expression, new text), each must fit once
CHANGES = {"LIESMICH": [
    (r"CD Work:JAmiga/Apps", "CD Work:JAmiga-17-ppc/Apps"),
    (r"Mit Fenster \(6 MB freier Speicher und etwas Geduld\):", "Mit Fenster (auf dem 68k mit 64 MB Speicher oder mehr und einer Grafikkarte):"),
    (r"Große Programme \(Swing\)\. .*?:\n", "Große Programme (Swing). Auf einem 68060 brauchen sie beim Start ein bis vier\nMinuten:\n"),
    (r"E-Mail \(Swing, etwa \d+ MB\)", "E-Mail (Swing)"),
    (r"\n  NetBeans  .*?\n\n", """
  NetBeans-29   Entwicklungsumgebung für Java (2026). Dafür muss die Schublade
                NetBeans-29 aus JAmiga-NetBeans-@VERSION@.lha neben der von
                JAmiga liegen. Dort steht in NetBeans.txt, wie JAmiga
                NetBeans einmal aus dem Internet holt

"""),
], "README": [
    (r"CD Work:JAmiga/Apps", "CD Work:JAmiga-17-ppc/Apps"),
    (r"With a window \(6 MB of free memory and some patience\):", "With a window (on a 68k with 64 MB of memory or more and a graphics card):"),
    (r"Large programs \(Swing\)\. .*?:\n", "Large programs (Swing). On a 68060 they take one to four minutes to start:\n"),
    (r"mail \(Swing, about \d+ MB\)", "mail (Swing)"),
    (r"\n  NetBeans  .*?\n\n", """
  NetBeans-29   development environment for Java (2026). The drawer
                NetBeans-29 of JAmiga-NetBeans-@VERSION@.lha must lie beside
                the one of JAmiga. NetBeans.txt in it tells how JAmiga
                fetches NetBeans from the Internet once

"""),
]}
for name, (new, start) in UNPACK.items():
    text = open(f"{texts}/{name}.txt", encoding="utf-8").read()
    first = text.index(new.split("\n")[0] + "\n---")
    text = text[:first] + new + text[text.index(start):]
    for old, to in CHANGES[name]:
        text, n = re.subn(old, lambda m: to, text, flags=re.S)
        if n != 1: sys.exit(f"{name}: {old}: {n}")
    for key, value in ("VERSION", version), ("ARCHIVE", archive), ("SOURCES", sources): text = text.replace(f"@{key}@", value)
    open(f"{out}/{name}", "w", encoding="iso-8859-1").write(text)
