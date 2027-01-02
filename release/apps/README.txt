JAmiga @VERSION@ - ready-made Java programs
=====================================

These twenty-five programs are not part of JAmiga, they were written by other
authors for other computers. Most of them run on the Amiga without any
change, the changed ones are named below.


Unpacking
---------
You need JAmiga @VERSION@ itself first, an older version is not enough:
JAmiga-@VERSION@-68k.lha for classic Amigas, for the PowerPC
JAmiga-@VERSION@-AmigaOS4.lha or JAmiga-@VERSION@-MorphOS.lha. The programs here
are the same for all. Unpack both archives in the same place, for example:

  lha x JAmiga-@VERSION@-68k.lha Work:
  lha x @ARCHIVE@ Work:

Under AmigaOS 4.1 the command is  xadUnFile  instead of  lha x .

The programs are then in the drawer Work:JAmiga/Apps.


Starting
--------
The programs with a window have an icon in the drawer Apps: double-click
it. All of them start in the Shell, too:

  CD Work:JAmiga/Apps
  Execute LuaJ

With a window (6 MB of free memory and some patience):

  JIU           picture viewer; reads IFF, BMP, PNG, GIF and more.
                Execute JIU Work:Pictures/Test.iff  shows your own picture
  HSolitaire    peg solitaire (Swing)
  Jeppers       small spreadsheet (Swing). Formulas start with =, for
                example  =A0+B0*2  (rows count from 0)
  JHotDraw      drawing program (Swing). The pictures on the left choose
                the tool, File > New opens a new drawing
  HexEdit       shows and changes files byte by byte (Swing), for example
                Execute HexEdit zork1.z3
  FindDup       finds duplicate files in a drawer (Swing)
  Checksum      checksums (CRC32, MD5, SHA1) of a file. With a file name
                after it, it prints to the Shell and opens no window
  Compare       compares two drawers (Swing). With two names after
                it, it prints to the Shell, for example
                Execute Compare Work:Old Work:New
  HSQLDB        database with SQL, in memory. Type the command at the top,
                then Execute, for example
                create table t (n int, s varchar)
                insert into t values (1, 'Hello')
                select * from t

Large programs (Swing). They need much memory and a lot of patience when they
start; an A1200 without an accelerator takes ten minutes:

  ImageJ        works on and measures pictures, about 3 MB; the only one
                without Swing and there much sooner. Its menus are at the
                top of the screen (right mouse button)
  GanttProject  project planning with a bar chart, about 10 MB
  FreeMind      mind maps, about 11 MB. Typing changes the chosen node,
                Return ends it; new nodes with the menu Edit
  Jext          text editor for programmers, about 12 MB
  jEdit         the largest text editor, about 16 MB

  NetBeans      a complete development environment. For reasons of its license
                it is not included, but  Execute NetBeansHolen  fetches it
                from the Internet and unpacks it, see NetBeans.txt

Games, with a window, too:

  Zork1 Zork2 Zork3   the three text adventures by Infocom. The mouse
                pointer must be in the window while you type. First
                commands:  open mailbox,  read leaflet,  north
  ZPlet         plays other Infocom files:
                Execute ZPlet Work:Game.z5
  Reversi       board game against the computer, you play black

With a network (needs a TCP/IP stack with bsdsocket.library):

  Telnet        for example  Execute Telnet 192.168.1.10 23
  Pooka         mail (Swing, about 16 MB): fetches mail with IMAP or POP3
                and sends it, encrypted with TLS. Asks for the account at
                the first start. Read Big/Pooka/README first, for example
                Outlook.com does not work

In the Shell:

  LuaJ          the script language Lua. Runs hallo.lua if you name no
                file,  Execute LuaJ -i  takes lines you type
  JScheme       the script language Scheme. Runs hallo.scm and then waits
                for your own expressions, (exit) ends it
  Hecl          small script language similar to Tcl. Runs hallo.hcl
  JTidy         repairs HTML files. Shows what it makes of hallo.html


Where the programs come from, licenses
--------------------------------------
  JIU 0.14.3       sourceforge.net/projects/jiu          GPL 2
  HSolitaire 0.9   sourceforge.net/projects/hsolitaire   GPL 2 or later
  Jeppers          sourceforge.net/projects/jeppers      GPL 2; its parts
                   JGrid and JExpression LGPL 2.1; icons by Sun Microsystems
  LuaJ 2.0.3       sourceforge.net/projects/luaj         MIT
  JScheme 7.2      sourceforge.net/projects/jscheme      zlib/libpng, Apache
  Hecl (Jan 2006)  sourceforge.net/projects/hecl         Apache 2.0
  JTidy r938       sourceforge.net/projects/jtidy        its own license
  JHotDraw 5.3     sourceforge.net/projects/jhotdraw     LGPL 2.1
  JTA 2.5 (Telnet) sourceforge.net/projects/jta          GPL 2
  HSQLDB 1.7.3     hsqldb.org                            BSD
  ZPlet            sourceforge.net/projects/zplet        Artistic License
  Zork I to III    github.com/historicalsource           MIT (Microsoft)
  HexEdit, FindDup, Checksum, Compare (Keith Fenske)
                   github.com/kwfenske                   Apache 2.0
  Reversi (Keith Fenske)  github.com/kwfenske            GPL 3 or later
  jEdit 4.2        sourceforge.net/projects/jedit        GPL 2 or later
  Jext 3.1         sourceforge.net/projects/jext         GPL 2; Jython in it
                   has its own license
  FreeMind 0.7.1   sourceforge.net/projects/freemind     GPL 2 or later
  GanttProject 1.10.3  sourceforge.net/projects/ganttproject   GPL 2
  ImageJ 1.24      sourceforge.net/projects/imagej       public domain
  Pooka 1.1        sourceforge.net/projects/pooka        GPL 2 or later; the
                   libraries in it: Big/Pooka/README

The license texts are in the drawer Apps/Licenses. For Jeppers
several JAR files were put together into one, and some classes were changed
for JAmiga (2026-12-26): workbooks with formulas can be saved. The changed
sources are in the drawer jeppers-jamiga of the file named below. ZPlet and
Reversi were compiled again for JAmiga (2026-12-27): ZPlet with one line
changed for Java 1.4, Reversi with other colours and narrower rows of
buttons; the changes are in the drawer zplet-reversi-jamiga there. jEdit,
Jext and FreeMind come without files for other computers, files with names
of more than 30 letters, the class documentation of jEdit and the Python
library of Jext; ImageJ was compiled from its source without QuickTime and
TWAIN (2026-12-28, drawer big-jamiga). In jEdit three classes were changed for
the paths of the Amiga (2026-12-29, jedit-paths.py in the same drawer). Their
license texts are with each program in Apps/Big, that of GanttProject is in
its JAR. Pooka was compiled from its source and changed for JAmiga (2027-01-02,
drawer pooka-jamiga). The other JARs are the unchanged originals. Zork is a
trademark of its owner.

The sources of JIU, HSolitaire, Jeppers, JHotDraw, JTA, ZPlet, Reversi,
jEdit, Jext, FreeMind, GanttProject and Pooka are in the file
@SOURCES@ with the same release on GitHub:
  https://github.com/Peterwerno/JAmiga/releases

All programs come without any warranty. Please report bugs that only
happen on the Amiga to JAmiga and not to the authors.
