JAmiga @VERSION@ - ready-made Java programs
=====================================

These seven programs are not part of JAmiga, they were written by other
authors for PCs. They run on the Amiga without any change to their
program code.


Unpacking
---------
You need JAmiga @VERSION@ itself first (JAmiga-@VERSION@-68k.lha), an older
version is not enough. Unpack both archives in the same place, for example:

  lha x JAmiga-@VERSION@-68k.lha Work:
  lha x @ARCHIVE@ Work:

The programs are then in the drawer Work:JAmiga/Apps.


Starting
--------
  CD Work:JAmiga/Apps
  Execute LuaJ

With a window (6 MB of free memory and some patience):

  JIU           picture viewer; reads IFF, BMP, PNG, GIF and more.
                Execute JIU Work:Pictures/Test.iff  shows your own picture
  HSolitaire    peg solitaire (Swing)
  Jeppers       small spreadsheet (Swing). Formulas start with =, for
                example  =A0+B0*2  (rows count from 0)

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

The license texts are in the drawer Apps/Licenses. For Jeppers
several JAR files were put together into one, and some classes were changed
for JAmiga (2026-12-26): workbooks with formulas can be saved. The changed
sources are in the drawer jeppers-jamiga of the file named below. The other
JARs are the unchanged originals.

The sources of JIU, HSolitaire and Jeppers are in the file
@SOURCES@ with the same release on GitHub:
  https://github.com/Peterwerno/JAmiga/releases

All programs come without any warranty. Please report bugs that only
happen on the Amiga to JAmiga and not to the authors.
