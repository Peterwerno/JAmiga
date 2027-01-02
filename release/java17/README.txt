JAmiga @VERSION@ with the classes of OpenJDK 17 - preview
==========================================================

This is a preview to try out. For everyday use, and for Amigas without a fast
processor, there still is JAmiga 1.4 (Java 1.4):
https://github.com/Peterwerno/JAmiga/releases

What you need
-------------

  AmigaOS 4.1 or MorphOS 3        JAmiga-@VERSION@-AmigaOS4.lha, -MorphOS.lha
  Amiga with 68020 or better      JAmiga-@VERSION@-68k.lha
  Hard disk                       about 100 MB free

The version for 68k is meant for fast Amigas: 68060, PiStorm or an emulator.
Small programs run with 8 MB of fast memory, programs with windows need 64 MB
or more. "java" needs an FPU (68881, 68882, 68040, 68060). If you have none:
delete java and rename java.nofpu to java.

Windows need a screen with a depth of at least 15 bits, so a graphics card on
a classic Amiga. The network needs a running TCP/IP stack (bsdsocket.library).

Unpack and start
----------------

  lha x JAmiga-@VERSION@-68k.lha Work:

On AmigaOS 4.1 use  xadUnFile JAmiga-@VERSION@-AmigaOS4.lha Work:
This creates the drawer @DRAWER@. There is nothing to install, and JAmiga 1.4
can stay beside it.

  CD Work:@DRAWER@
  java -version
  java -cp Programs HelloWorld
  java -cp Programs Fenster17

With  Path Work:@DRAWER@ ADD  the Shell finds java and javac everywhere.

Compiling
---------

  javac -d RAM: Programs/Selbst17.java
  java -cp RAM: Selbst17

javac is the compiler of Eclipse (ecj.jar), it runs on JAmiga itself. It does
not look for annotation processors, because that takes minutes on a 68060. If
you need one, add -processor or -processorpath. It reads the files as
ISO-8859-1; -encoding UTF-8 changes that.

A comma divides the parts of the class path: java -cp a.jar,b.jar Class
Paths are written as in AmigaDOS: a / at the start is the parent drawer.

Programs
--------

Programs has examples with their source, Demos the programs of OpenJDK:

  java -cp Programs Neues17                   (what Java learned since 1.4)
  java -cp Programs Lambdas17
  java -cp Programs Holen17 https://jamiga.de/
  java -cp Programs Webserver17               (Ctrl-C ends it)
  java -cp Programs Mandelbrot                (measures how fast it computes)
  java -jar Demos/SwingSet2.jar               (all that Swing can do)
  java -jar Demos/J2Ddemo.jar                 (drawing)
  java -jar Demos/Notepad.jar
  java -jar Demos/Metalworks.jar

These demos start with -jar. After -cp there always has to be the name of a
class, or java says: the name of the class is missing.

The examples of JAmiga 1.4 are here, too, now compiled with Java 17. Those
with a window have an icon; in the Shell all start with Execute:

  CD Work:@DRAWER@/Programs
  Execute MineSweeper

  Games:      TicTacToe, MineSweeper, Schlange (snake)
  Windows:    Uhr (clock), Baelle (balls), Mandelbrot, MandelbrotFPU,
              Bedienelemente (buttons and lists), Ziehen (drag and drop)
  Pictures:   Bilder (viewer, with Galerie), Zeichenbrett (drawing),
              Geisterhand (robot), Bildwandler (converter)
  Sound:      Klavier (piano), Abspielen (plays Klaenge), MidiSpieler (plays
              Musik), MidiAufnahme (records MIDI), Tonaufnahme (sampler at
              the parallel port, classic Amigas only)
  Data:       Adressen (addresses), Umwandeln (XML), Tresor (encrypts files)
  Network:    Browser, Holen (download), WebServer, Plauderei (chat),
              AdressServer and LdapSuche (LDAP)
  Printing:   Drucken (preview, printer, PDF and PostScript)
  Shell:      Rechner (calculator), Fehlersuche (debugging)

Larger programs by other authors are in the archive
JAmiga-Apps-@VERSION@.lha, for example jEdit, ImageJ, FreeMind, GanttProject
and Zork. Unpack it in this drawer, it creates the drawer Apps here:

  lha x JAmiga-Apps-@VERSION@.lha Work:@DRAWER@/

The web server Tomcat 11 is in the archive JAmiga-Tomcat-@VERSION@.lha. It
goes beside this drawer, so to Work:

The development environment NetBeans 29 runs, too, with 512 MB of memory. The
archive JAmiga-NetBeans-@VERSION@.lha also goes beside this drawer. NetBeans
itself is not in it, "Execute NetBeansHolen" loads it from the Internet
(54 MB). All the rest is in NetBeans.txt there.

How fast is the FPU?
--------------------

We know it only from emulators, and they measure it wrong. On a real machine
it goes like this:

  java -cp Programs Mandelbrot
  java -cp Programs MandelbrotFPU

Both compute the same picture, the first with whole numbers, the second with
floating point numbers (double). Please start them one after the other, leave
the window alone and wait for a line like this in the Shell:

  Mandelbrot 160x120, max 32: 217188 steps, 142 ms, 657 ns per step

Compare the last number, the nanoseconds for one step. We would like to get
both lines, with the processor and the FPU of your machine and their MHz.

What works, what does not
-------------------------

Works:      the language and the classes of Java 17: lambdas, streams,
            records, threads, files (also java.nio), JAR and ZIP files,
            annotations, serialization, XML, logging, SQL (with a database
            in Java), cryptography, network (sockets, http, https, web
            server, RMI), windows with AWT and Swing, drawing, pictures
            (GIF, PNG, JPEG, IFF ILBM also with HAM), fonts (TrueType), sound
            (WAV, AU, AIFF, 8SVX) and MIDI with a synthesizer of its own. On
            MorphOS and AmigaOS 4.1 it goes through AHI, where "Unit 0" needs
            a mode in the AHI preferences. Printing on the printer of the
            Preferences and to PDF and PostScript files. With
            -Dde.jamiga.print.file=file.pdf all goes to this file, without
            a question. Drag and drop inside a program, and icons of the
            Workbench can be dropped on windows of Java.
Does not:   IPv6, dragging out of Java to the Workbench or to another
            program, text from right to left.

Known problem: in two emulators (A4000 in FS-UAE, AmigaOS 4.1 in QEMU) the
whole machine stood still once, after many Java programs had run one after
the other. We could not make it happen again and do not know the cause yet.
Please save open work in other programs first. If you see it, too: what ran
last, on which machine? That helps us to find it.

Help
----

So far JAmiga @VERSION@ has only run in emulators. Reports from real machines
are very welcome:

  java -jar Testlauf17.jar -o Testbericht.txt

compares more than 500 results with those of the JDK. It takes half a minute
to ten minutes. Please send Testbericht.txt to pwerno@gmx.de, with a line that
says which machine it is. In FS-UAE and WinUAE, NetworkTest reports one error
(options: true 0), which comes from the emulator.

Who owns what
-------------

The program java is JAmiga (LGPL), https://github.com/Peterwerno/JAmiga.
lib/modules has modules of OpenJDK @JAVA@ (GPL version 2 with Classpath
Exception). Only java.desktop is changed: java17/desktop and
ci/java17-classes.sh in the source of JAmiga. The source of OpenJDK is part of
the release: JAmiga-@VERSION@-openjdk-src.zip. The demos come from OpenJDK
(licence in each JAR file), the fonts in lib/fonts are DejaVu. ecj.jar is the
compiler of Eclipse 3.32 (Eclipse Public License 2.0, source:
https://github.com/eclipse-jdt). All licences are in Licenses.

lib, conf and release belong to Java and must be beside java.
