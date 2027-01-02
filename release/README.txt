JAmiga @VERSION@ - Java for the Amiga
==============================

JAmiga runs Java programs (Java 1.4) on classic Amigas, under AmigaOS 4.1 and
under MorphOS, including programs with windows (AWT and Swing). Java 1.4 is
finished, except for what "Known limits" lists.
So far JAmiga has only run in emulators, with the free AROS Kickstart and
under MorphOS 3.22 and AmigaOS 4.1 (both in QEMU). It has NOT been tried on
real Amigas with AmigaOS or on real PowerPC machines yet. A report from there
helps a lot, see "Test run".
Please save your work first, a crash is possible.


New since 1.4.2
---------------
  - Scroll bars in Swing programs: the upper and the left arrow scroll back
    again, and so does a click above or to the left of the thumb.
  - Ctrl-C got lost sometimes if not the main program but another thread had
    written to the Shell last.
  - New example MandelbrotFPU. Together with Mandelbrot it measures how fast
    the FPU is, see "How fast is the FPU?". Numbers from real Amigas are very
    welcome.
  - java -cp program.jar without the name of a class ended without a word.
    Now a message says what is missing.
  - A LinkedHashMap with removeEldestEntry() now removes its oldest entry,
    many programs build a cache this way. Methods without public, protected
    or private are no longer overridden by those with the same name in
    another package.
  - JAmiga-Tomcat-@VERSION@.lha: two pages of the examples and the manual had
    names too long for hard disks with FFS.


New since 1.4.1
---------------
  - MorphOS: JAmiga could clear away objects that a thread was still using.
    Programs with several threads, so also those with windows, could get
    wrong results, report exceptions or crash. This is fixed.
  - Classic Amigas: loops run faster, as the JIT compiler now keeps their
    local variables in registers. Simple loops with whole numbers often take
    only a third to half of the time on an A1200.
  - AmigaOS 4.1: no changes that you would notice.


New since 1.4.0
---------------
  - AmigaOS 4.1 and MorphOS now have a JAmiga of their own for the PowerPC,
    with its own JIT compiler. It runs without the 68k emulation and is much
    faster: in QEMU on a Mac, NetBeans opens in 5 to 6 seconds, and Tomcat
    starts in 5 to 6 instead of 30 to more than 80 seconds. It has not been
    tried on real PowerPC machines yet.
  - There are three archives, see "Which archive". The Java programs are the
    same for all three.
  - Fixed: Ctrl-C could very rarely stop the system ("Memory freed twice")
    while a program was changing the title of its window. The test run
    reported an error on German systems that was none.


New since 0.0.18
----------------
  - Text encodings: texts can be read and written in 55 encodings, for example
    windows-1252, ISO-8859-15, UTF-16 and Cp850, also in XML and with
    java -Dfile.encoding=...
  - Threads: yield(), stop(), suspend() and resume() work.
  - Reflection finds inner classes (getDeclaredClasses, getClasses,
    getDeclaringClass).
  - An object of the wrong class in an array now gives an
    ArrayStoreException. Programs take about 1 % longer because of it.
    Exceptions for arrays and casts say what was wrong.
  - ftp: and mailto: addresses
  - JAR files load the libraries that their manifest names under
    Class-Path.
  - 632 time zones with all changes since 1900.


New since 0.0.17
----------------
  - Icons: all programs with a window start from the Workbench, the
    examples and those in the archive JAmiga-Apps-@VERSION@.lha.
  - Printing: java.awt.print and javax.print, on the printer that is set up
    or into PDF and PostScript files. With the example program Drucken.
    Not tried with a real printer yet.
  - Drag and drop: java.awt.dnd and Swing. Icons of the Workbench can be
    dropped on Java windows; dragging out of Java does not work. With the
    example program Ziehen
  - Pictures in true colours under MorphOS, AmigaOS 4.1 and with graphics
    cards. Amigas with 256 colours or less dither them as before.
  - Languages: JAmiga speaks the language of the Amiga, see "Language".
  - Error messages name the file and the line, java -ea checks assertions.
    Until now JAmiga always checked them; to keep that, use -ea. With the
    example program Fehlersuche
  - Keys: a program is told when each key goes up, also Shift, Ctrl and
    Alt. Klavier plays as long as you hold the keys, chords too.
  - java.awt.Robot and BufferStrategy, with the example programs
    Geisterhand and Baelle
  - Windows are drawn only once for a new size instead of for each step.
  - The web server Tomcat 5.0.30 runs. It has its own archive,
    JAmiga-Tomcat-@VERSION@.lha; the guide is Apps/Tomcat.txt.
  - NetBeans: "Tools" > "Options" opens. An error in our Swing stopped it.
  - Fixed: JAR files in drawers with a space in the name could not be
    opened through URLs, File.canWrite() took drawers on Amiga disks for
    write protected, and under AmigaOS 4.1 the first start of java
    after switching on could crash.


New since 0.0.16
----------------
  - MorphOS: windows with pictures are complete again. In 0.0.16 parts of
    them were missing, for example in NetBeans and jEdit. JAmiga also got
    a wrong result under MorphOS now and then when it compared two
    numbers of type long, so jEdit reported errors in its macros.
  - Encryption: javax.crypto and KeyStore with the algorithms of Java 1.4
    (AES, DES, Blowfish, RSA and others), with the example program Tresor
  - Directories on the net: javax.naming with LDAP, with the example
    programs LdapSuche and AdressServer
  - Calling methods in other programs and on other computers: java.rmi,
    also together with Java on a PC, with the commands rmic, rmiregistry
    and rmid and the example program Plauderei
  - If JAmiga is started from a write protected disk or CD, programs save
    their settings in RAM: instead of stopping with an error.
  - jEdit: the dialog for opening files shows all volumes and changes into
    drawers. The letters after the Tab key arrive.
  - GanttProject: the tab "Resources" shows the people. Renaming a task or
    clicking beside it no longer leads to error messages.


New since 0.0.15
----------------
  - Getting NetBeans 3.5.1: the script NetBeansHolen in the archive
    JAmiga-Apps-@VERSION@.lha loads the development environment from the
    network and unpacks it on the Amiga, see Apps/NetBeans.txt. It still
    needs 64 MB of fast RAM and a fast processor.
  - Floating point: JAmiga now calculates itself and uses an FPU if there
    is one. Without an FPU, + - * / and square roots are four to six times
    as fast on an A1200 (measured in an emulator).
  - https with TLS 1.3. Servers that do not know it are still reached with
    TLS 1.2.
  - Animated GIFs run, in AWT, in Swing and in Browser.
  - Reading and saving pictures with javax.imageio: PNG, JPEG and BMP in
    both directions, GIF and IFF only for reading. With the example program
    Bildwandler
  - MIDI interface at the serial port: play and record, with the example
    program MidiAufnahme. Not tried with a real instrument yet.
  - Sound recording from a sampler at the parallel port (classic Amigas
    only), with the example program Tonaufnahme. Not tried with a real
    sampler yet.
  - java.nio is complete for Java 1.4, with Selector, ServerSocketChannel,
    Pipe and FileChannel.map.
  - Fixed: under AmigaOS 4.1 looking up the name of a computer often failed
    with an UnknownHostException.


New since 0.0.14
----------------
  - Five large programs in the archive JAmiga-Apps-@VERSION@.lha: the text
    editors jEdit and Jext, FreeMind (mind maps), GanttProject (project
    planning) and ImageJ (works on pictures). ImageJ needs about 3 MB of
    free memory, the others 10 to 16 MB and a lot of patience at the start.
  - Even the development environment NetBeans 3.5.1 runs, with 64 MB of fast
    RAM and a fast processor. It is not included; Apps/NetBeans.txt tells
    how to get it and how to set it up.
  - Regular expressions (java.util.regex) are written anew and know
    almost everything that Java 1.4 has (not CANON_EQ).
  - Weak, soft and phantom references give their memory back when nobody
    needs it any more. WeakHashMap loses unused entries.
  - Runtime.exec() starts AmigaDOS commands. Programs with class loaders of
    their own (plugins) run.
  - File dialogs show the volumes, Return and Tab work in Swing as on other
    computers. javac reports errors in the usual format.
  - Fixed: a task switch could, very rarely, call a wrong method (in all
    earlier versions). Dialogs could stay empty. More than 262144
    objects were not possible. Also many faults in Swing with trees, menus,
    scroll bars, tool tips and tabs.
  - Tested with 68030, 68040 and 68060 in an emulator.


New since 0.0.13
----------------
  - MorphOS: JAmiga now runs under MorphOS, too, as a 68k program with the
    built-in 68k emulator of MorphOS. Sound comes out clean there through
    AHI, with 16 bits, and programs start much faster (Adressen in 5 to 6
    instead of 35 seconds, measured in QEMU on a Mac).
  - AmigaOS 4.1: JAmiga runs there as a 68k program, too, with sound through
    AHI and with https. Tested in QEMU (Pegasos II). What you have to set
    once is in the section "AmigaOS 4.1".
  - Twelve more programs in the archive JAmiga-Apps-@VERSION@.lha: the three
    Zork adventures, the drawing program JHotDraw, the database HSQLDB, a
    telnet, a hex editor and others
  - Programs from the time of Java 1.0 react to the mouse and the keys.
  - Fixed: Browser showed pictures only on the first page, in the file
    dialog of Swing drawers did not open properly and names could not be
    typed, and disabled buttons in Swing were not grey.


New since 0.0.12
----------------
  - https: Java programs open encrypted addresses and connections
    (HttpsURLConnection, SSLSocket) with TLS 1.2 and check the certificate
    of the server. The example programs Holen and Browser can do it, too.
  - Programs start faster, above all with Swing: on an A1200 at 14 MHz
    Adressen is ready after about 40 instead of 64 seconds, a simple window
    after 10 instead of 13 (measured in an emulator).
  - JAmiga now closes network connections that a program has left open when
    the program ends.


New since 0.0.11
----------------
  - Sound: javax.sound.sampled and AudioClip play WAV, AU, AIFF and 8SVX
    with the audio.device, on every Amiga and without additional software.
    With the example programs Klavier and Abspielen
  - MIDI: javax.sound.midi with a synthesizer and a sequencer, with the
    example program MidiSpieler and four pieces of music
  - The JIT compiler puts short methods directly into their callers. With
    this and a faster picture reader JIU loads JPEG pictures in about half
    the time.
  - Saving and loading objects (ObjectOutputStream, ObjectInputStream) is
    faster and more correct.
  - Jeppers in the archive of ready-made programs now also saves workbooks
    with formulas. It cannot read files that an older version of Jeppers
    has saved.


New since 0.0.10
----------------
  - The command javac: compile Java programs on the Amiga itself, without
    a second archive, see "Your own programs"
  - Network: sockets, UDP and http addresses on a TCP/IP stack with
    bsdsocket.library, with the example programs Holen and WebServer
  - HTML in Swing (JEditorPane): text, lists, tables, pictures, links and
    simple stylesheets, with the example program Browser
  - XML: SAX, DOM, XPath and XSLT, with the example program Umwandeln
  - java.util.prefs, java.beans, java.sql (only the interfaces, a database
    brings its own driver), all parts of java.util.logging and
    java.nio.charset
  - java -Dname=value sets a system property.
  - Fixed: Calendar was wrong after set() and at the turn of the year,
    RandomAccessFile did not create new files on some file systems,
    JTextArea drew wrapped lines over each other, JIU cut off small
    pictures, menu commands ran twice in some programs, and JAmiga could
    crash while ending after Ctrl-C.


New since 0.0.9
---------------
  - Larger ready-made Java programs run: a Java compiler, a spreadsheet, a
    picture viewer, Lua and others. Some of them are in an archive of
    their own, JAmiga-Apps-@VERSION@.lha.
  - JAR files can be compressed as usual, java.util.zip and java.util.jar
    are complete.
  - Ctrl-C stops a running program.
  - Swing: umlauts and characters like + and = arrive only once, table
    cells can be edited, and windows larger than the screen get scroll
    bars.
  - java.math.BigDecimal is new.
  - Fixed: FileOutputStream.write lost single bytes, RandomAccessFile and
    ZipFile read wrong data, Field.get and Field.set failed with numbers,
    "." and ".." in file names did not work, and an error while loading a
    class is now an ExceptionInInitializerError.


New since 0.0.8
---------------
  - Swing: tables, menus, dialogs and the other controls in the look of
    the Workbench, with the example program Adressen
  - Graphics2D (turned and scaled shapes, thick lines, gradients), fonts
    in several sizes, bold and italic, with the example program Uhr
  - More colours: the command Farben starts a program on a screen of its
    own with 256 colours (AGA), otherwise with up to 16.
  - Less memory: each object needs 70 bytes less for its management. The
    examples Bedienelemente, Zeichenbrett and Bilder now run with 4 MB
    instead of 6 MB.
  - New objects and calls of C functions are two to four times as fast.
    Whole programs gain less.
  - Fixed: Class.forName and Method.invoke throw the right exceptions, and
    a missing classes.zip gives a message instead of a crash.
  - Please note: JAmiga's own classes are now called de.jamiga.* instead of
    org.jamiga.*. Programs that use them directly must be changed and
    compiled again. All other programs run as before.


New since 0.0.7
---------------
  - Pictures: GIF, PNG, JPEG and IFF, with the example program Bilder
  - Text through the clipboard of the Amiga; text fields know right Amiga
    or Ctrl with X, C, V and A.
  - File dialog, popup menus and scrolling areas (ScrollPane), with the
    example program Zeichenbrett
  - Windows react faster to the mouse and the keyboard, and the pauses
    for cleaning up memory are shorter.
  - synchronized methods (StringBuffer, Hashtable ...) run faster.


New since 0.0.6
---------------
  - No more freeze after running for a while: 0.0.6 could use up all
    memory, for example after a few games of MineSweeper.
  - The JIT compiler now translates method calls directly as well.
    Programs that compute a lot run about three times as fast in the
    emulator.
  - Menus, dialogs and controls (buttons, lists, text fields, scroll
    bars ...), with the example program Bedienelemente


Which archive
-------------
  JAmiga-@VERSION@-68k.lha       classic Amigas with a 68000 to 68060
  JAmiga-@VERSION@-AmigaOS4.lha  AmigaOS 4.1 (PowerPC)
  JAmiga-@VERSION@-MorphOS.lha   MorphOS 3 (PowerPC)

This guide is in all three archives, this one is @ARCHIVE@.
The 68k version runs under AmigaOS 4.1 and MorphOS, too, but much slower.


Requirements
------------
  - 68k: 68000 or better and AmigaOS 3.0 or newer (Kickstart 39 or higher).
    An FPU (68881, 68882, 68040, 68060) is used if there is one, but not
    needed
  - PowerPC: AmigaOS 4.1 or MorphOS 3. AltiVec is not needed. Tested with
    AmigaOS 4.1 Final Edition and MorphOS 3.22
  - 3 MB of free memory for programs in the Shell, 4 MB for programs with
    a window, 6 MB for Swing (example Adressen), more is better. With too
    little memory the window does not open or stays empty. An A1200 without
    a memory expansion is not enough.
  - about 15 MB of hard disk space

An A1200 at 14 MHz takes about 4 seconds for HelloWorld and about 10
seconds for a program with a window (measured in an emulator). A 68000 at
7 MHz is much slower, so please be patient.


Unpacking
---------
In the Shell, for example to Work:

  lha x @ARCHIVE@ Work:

AmigaOS 4.1 does not come with a command lha. There it works like this:

  xadUnFile @ARCHIVE@ Work:

This creates the drawer Work:JAmiga. There is nothing to install: JAmiga
does not change your system. To remove it, delete the drawer and JAmiga.info.

Do you have the 68k version under AmigaOS 4.1 or MorphOS already? Then rename
or delete the old drawer JAmiga first. Save your own files in it before.

"java", "javac", "ecj.jar", "classes.zip", "swing.zip", "extra.zip",
"lines.dat" and "Libs" must stay together in one drawer. (Only the 68k version
has "Libs". Without "lines.dat" everything runs, but error messages show no
line numbers of the class library.)


First start
-----------
  CD Work:JAmiga
  java -version
  java HelloWorld

HelloWorld asks for your name and greets you. You do not need to set a
larger stack, JAmiga does that itself.


Test run
--------
  CD Work:JAmiga
  Execute Testlauf

The test run takes about 2 minutes on an A1200 and about 5 minutes on a
68000 at 7 MHz. At the end it opens a window for a short time. Everything
goes to the file Testbericht.txt. Please send that file back and add:

  - which Amiga, which accelerator, how much memory
  - AmigaOS version and any add-ons (MUI, Picasso96, ...)
  - what did not work, with the exact text of the message
    (the number, if it was a Guru)

If the test run hangs or the machine crashes, the unfinished
Testbericht.txt is still useful.

To test more: Test14 compares what is new in 1.4.0 with the JDK on a PC. It
takes about 3 minutes on an A1200 and must end with "ALL OK".

  java -cp Programs/examples.jar Test14


Example programs
----------------
The programs with a window have an icon: open the drawers JAmiga and
Programs and double-click it. Or in the Shell:

  CD Work:JAmiga/Programs
  Execute TicTacToe

  TicTacToe     click a field, the Amiga answers with O
  MineSweeper   left button opens, right button sets a flag
                keys 1 2 3 = level, N = new game
  Bedienelemente  menus, dialogs and all controls in one window
  Zeichenbrett  draw, load and save; the right button opens a popup menu
  Bilder        shows pictures (GIF, PNG, JPEG, IFF) and uses the clipboard
  Bildwandler   saves a picture in another format, for example
                Execute Bildwandler Galerie/Plasma.iff RAM:Plasma.png
  Drucken       shows three pages and prints them, or saves them as a PDF
                file; also without a printer, see "Printing"
  Ziehen        drag and drop: rows between two windows, text, colours and
                icons of the Workbench
  Baelle        bouncing balls without flicker, also on the whole screen
  Geisterhand   the Amiga moves its own mouse, types and draws a house;
                please touch nothing meanwhile
  Browser       shows HTML pages (Swing), from a disk or over http(s)
  Adressen      address book with Swing: table, form, search, load and save
  Uhr           a clock, drawn with Graphics2D
  Mandelbrot    click to zoom in, any key zooms out
  MandelbrotFPU the same picture with floating point, for Amigas with an
                FPU; see "How fast is the FPU?"
  Schlange      snake: cursor keys or W A S D, space = new game
  Klavier       a piano for the mouse and the keys, three instruments
  Abspielen     plays sound files (WAV, AU, AIFF, 8SVX), for example
                Execute Abspielen Klaenge/Glocke.wav
  MidiSpieler   plays MIDI files, those in Musik if you name none. It
                calculates the sounds of the instruments first: on an A500
                that can take a quarter of a minute
  MidiAufnahme  records what you play on its keys or on an instrument with
                a MIDI interface at the serial port, and saves MIDI files
  Tonaufnahme   records sound from a sampler at the parallel port and saves
                WAV files (classic Amigas only)
  Rechner       calculator in the Shell, an empty line ends it
  Umwandeln     turns XML into something else with a stylesheet (XSLT)
  Tresor        locks a file with a password (AES) and opens it again:
                Execute Tresor zu letter.txt RAM:letter.lock password
                Execute Tresor auf RAM:letter.lock RAM:letter.txt password
                "Tresor zeige" lists the certificates and keys in a KeyStore
                file.
  Holen         gets a page or a file over http or https, for example
                Execute Holen http://aminet.net/ RAM:page.html
  WebServer     shows a drawer as web pages, for example
                Execute WebServer RAM: 8080  . It only reads, but everybody
                in the network can reach it. Ctrl-C ends it.
  LdapSuche     looks for people in a directory on the net (LDAP), such as
                the address book of a company:
                Execute LdapSuche ldap://server/dc=company,dc=com Smith
                Without an address it looks in those of freunde.txt
  AdressServer  gives the addresses of freunde.txt to other programs and
                computers with LDAP (read only, but everybody in the network
                can read them). Ctrl-C ends it.

  Plauderei     people write to each other in windows. The first program
                opens the room, the others come in, also from another
                computer and from a PC with Java:
                Execute Plauderei Anna
                Execute Plauderei Bert 192.168.0.5   (address of the first)

These five programs need a running TCP/IP stack, for example AmiTCP, Miami
or Roadshow. JAmiga has not been tried with these yet, only with the stack
of AROS and that of the emulator FS-UAE.

Close the window to end a program with a window.

To start a program with more colours (only the 68k version):

  Farben 256 Execute Bilder

For this the Amiga needs the AGA chips (A1200, A4000) and preferably 2 MB
of chip RAM. Other Amigas show 16 colours at most.


How fast is the FPU?
--------------------
We only know it from emulators, and they measure it wrong. With a real
Amiga it goes like this, in the drawer Programs:
    Execute Mandelbrot
    Execute MandelbrotFPU
Both calculate the same picture, the first with whole numbers, the second
with floating point (double). Please start one after the other, not both at
once, leave the window alone and wait until the Shell shows a line like
this:
    Mandelbrot 160x120, max 32: 217188 steps, 142 ms, 657 ns per step
Close the window only then. Drawing is not counted. Compare the last
number, the billionths of a second for one step. Without an FPU
MandelbrotFPU takes much longer, about three minutes on an A1200.
"Execute Mandelbrot 320 240" makes the picture larger, and the same goes
for MandelbrotFPU.
Please send us both lines, and which processor and FPU your Amiga has, with
how many MHz.


Printing
--------
Java programs print on the printer that is set up in the Preferences of the
Amiga (SYS:Prefs/Printer). Nothing has to be set up in JAmiga.
  - The print dialog of every Java program offers "PDF file" and "PostScript
    file" under "Printer", too. So it also works without a printer.
  - With the printer driver PostScript, JAmiga sends PostScript, which is
    fast and sharp. All other drivers get the page as a picture; choose
    colour or grey scales in the Preferences for that.
  - java -Dde.jamiga.print.file=RAM:Page.pdf ...  sends all that a program
    prints to a file (.pdf or .ps).
  - java -Dde.jamiga.print=bitmap ...  sends pictures of the pages to a
    PostScript printer, too, in case it does not like our PostScript.
This has NOT been tried with a real printer yet, only in emulators with the
printer.device of AROS.


AmigaOS 4.1
-----------
Take the archive JAmiga-@VERSION@-AmigaOS4.lha.
  - Sound: JAmiga plays through AHI. On a newly installed system AHI has
    no mode yet and is silent. In SYS:Prefs/AHI switch to "Unit 0", choose
    a mode with 16 bit stereo (in QEMU "VIA-AC97:HiFi 16 bit stereo++"),
    48000 Hz, about 20 channels and the volume +0.0 dB, then save.
  - https: the date must be right. The command Date in the Shell shows it
    and sets it. In QEMU it can be wrong after each restart.


MorphOS
-------
Take the archive JAmiga-@VERSION@-MorphOS.lha.
  - Network: on the live CD it is switched off after each start. In the
    settings for the network switch on eth1 with DHCP and click on "Use".
    Without this step even programs that only talk to each other on the
    same computer fail, for example Plauderei and LdapSuche ("Cannot
    assign requested address").
  - The live CD is write protected. What programs save in RAM: is gone
    after switching off.


Your own programs
-----------------
On the Amiga the command javac compiles them, for Java up to 1.4:

  CD Work:JAmiga/Programs
  /javac Hallo.java
  /java Hallo

javac knows the usual options (-d, -classpath, -source, -target, -g,
javac -help  lists them) and patterns like  javac #?.java . A small program
takes just under a minute on an A1200 at 14 MHz (measured in an emulator).
The compiler needs 4 MB of fast RAM, with 2 MB it reports too little memory.
With  Assign C: Work:JAmiga ADD  the Shell finds java and javac in every
drawer.

The compiler inside is ECJ 2.1 from the Eclipse project (JDT Core 2.1.0,
Common Public License, see Licenses/ECJ-CPL), without the parts for the
Eclipse user interface. It comes without any warranty. Its source is there in
the file eclipse-sourceBuild-srcIncluded-2.1.zip:
  https://archive.eclipse.org/eclipse/downloads/drops/R-2.1-200303272130/

For programs that call methods in other programs (java.rmi) there are
rmiregistry, rmid and rmic with the options of the JDK. You need rmic only if
a computer with Java 1.4 or older takes part: JAmiga and Java since 1.5 make
the stubs themselves. rmid starts further programs and needs 16 MB for that.

A PC or Mac with JDK 8 is faster:

  javac -source 1.4 -target 1.4 -bootclasspath classes.zip Hello.java

Programs with windows need  -bootclasspath classes.zip:swing.zip  (on
Windows a semicolon instead of the colon). Add extra.zip for XML,
java.util.prefs, java.beans, java.sql, java.rmi, javax.sound, javax.crypto,
javax.naming and javax.net.ssl.

Copy Hello.class to the Amiga and start it in the Shell:

  Work:JAmiga/java Hello

Ctrl-C in the Shell stops a running program.

JAR files can be compressed as usual.  java -jar prog.jar  works, too.
Entries of the class path are separated by commas:

  java -cp prog.jar,lib.jar Main

An uncaught exception shows the file and the line of each call, for example
"at Hello.main(Hello.java:7)", unless the program was compiled with -g:none.

java -ea Hello  checks the assertions (assert) of the program,
java -ea:my.package... Hello  those of one package,  java -ea:Name Hello  those
of one class. -da switches them off again.


Language
--------
JAmiga speaks the language that comes first in the Preferences of the Amiga
(Prefs/Locale). It knows months, numbers, currencies and the order of words
in 45 languages. The example programs and the buttons of the dialogs come in
English, German, French, Italian, Spanish, Dutch, Polish, Swedish, Danish and
Norwegian, and are in English for all other languages. No native speaker has
checked the translations yet, except for German; corrections are welcome.

Another language for all programs, or for one only:

  Execute Sprache français    (in the drawer Programs)
  java -Duser.language=fr Main

"Execute Sprache" without a name takes the language of the Amiga again. To
keep it after a reboot:  Copy ENV:Language ENVARC:


If something does not work
--------------------------
  - Crashes or wrong results: please try once without the JIT compiler
    and tell us whether that helps:
      SetEnv JAMIGAJIT off
    To switch it on again:  UnSetEnv JAMIGAJIT
  - After changing to another JAmiga version please reboot, so that no
    old libraries stay in memory.
  - Did you install JAmiga years ago? Then remove the old variables:
    UnSetEnv CLASSPATH  and  UnSetEnv JAMIGALIBPATH


Known limits
------------
  - Of Java 1.4, CORBA, JAAS (javax.security.auth) and JGSS
    (org.ietf.jgss) are missing, and about 40 classes that are hardly used
  - Thread.setPriority() has no effect, as with Java on Linux
  - The built-in SecurityManager allows everything, so only run programs
    that you trust
  - Network (sockets, http, https) needs a TCP/IP stack with
    bsdsocket.library. https: no SSLServerSocket, no
    certificates of the client; the clock of the Amiga must be right. The
    first connection to a server takes about 10 to 25 seconds on an A1200
    and two to three minutes on an A500
  - Encryption (javax.crypto): a new pair of keys with RSA 1024 takes about
    half a minute on an A1200, up to half an hour on an A500; no keytool
  - Printing: three kinds of letters (like Helvetica, Times and Courier),
    only the characters of Western languages
  - Windows and the Shell show only characters of ISO 8859-1. Polish and
    similar letters appear without their marks, Greek, Russian
    and Asian ones as question marks
  - XML: no validation, no schemas
  - Sound: 8 bits (16 under MorphOS and AmigaOS 4), at most 28 kHz and
    four sounds heard at a time; no MP3.
    Recording only from a sampler at the parallel port, 8 bits, mono, about
    8000 Hz on an A500 and 22050 Hz on an A1200
  - MIDI: calculated sounds; interfaces only at the serial port, no CAMD
  - https with TLS 1.3: each further connection to the same server takes
    longer than with TLS 1.2, on an A500 about 17 instead of 2 seconds.
    java -Dhttps.protocols=TLSv1.2  keeps JAmiga at TLS 1.2. Not tried
    under MorphOS yet
  - Floating point stays much slower than whole numbers without an FPU
  - AWT uses the colours of the Workbench screen; pictures are dithered
    if it has 256 colours or less
  - Swing: HTML without JavaScript
  - Graphics2D: no smooth edges, no partial transparency
  - The 68k version under AmigaOS 4.1: some programs sometimes take several
    times as long as usual, for example NetBeans at about one start in five
    (measured in QEMU). It does not hang then, the 68k emulation of AmigaOS is
    busy.


Source code and license
-----------------------
JAmiga: Peter Werno <pwerno@gmx.de>, GNU LGPL 2.1 or later
  https://github.com/Peterwerno/JAmiga
classes.zip contains parts of GNU Classpath 0.12, swing.zip those of GNU
Classpath 0.92 and 0.98, extra.zip those of 0.92 (GNU GPL with a linking
exception), adapted for JAmiga by ci/classpath.sh, swing.py, html.py and
extra.py in the source code.
The interfaces org.xml.sax are in the public domain, org.w3c.dom comes from
the W3C (W3C Software Notice, see Licenses/W3C-SAX). https uses BearSSL
by Thomas Pornin (MIT license, see Licenses/BearSSL), picotls by Kazuho
Oku and others (MIT license, see Licenses/picotls) and the list of root
certificates of Mozilla (Mozilla Public License 2.0, taken from
https://pypi.org/project/certifi/2026.11.20/ ). The
outlines of the letters for printing come from the Liberation Fonts (SIL
Open Font License, see Licenses/Liberation-OFL). The data of the languages
come from the Unicode CLDR (Unicode License, see Licenses/Unicode-CLDR).
The license texts are in the drawer Licenses, the sources of all parts are
with the release on GitHub.
