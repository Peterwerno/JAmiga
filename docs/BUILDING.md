# Building and testing JAmiga today

JAmiga 0.0.5 was written in 2005 for gcc 2.95/3.x on AmigaOS 3.x, AmigaOS 4
and MorphOS. This page describes how to build it with current cross
compilers and how to test it.

## 1. Cross build in GitHub Actions

`.github/workflows/cross-build.yml` runs for every pull request, on `main`
and on tags. To test a branch without a pull request, start it by hand
(Actions > Cross build > Run workflow). The tests are split into parts that
run at the same time on machines of their own (`matrix.part`): a new step gets
the `if:` of the part it belongs to, best one that is not the slowest. Within
a step, `ci/each.sh` runs the same test for several processors or settings at
the same time. The workflow uses the prebuilt toolchain images from
[sacredbanana/amiga-compiler](https://hub.docker.com/r/sacredbanana/amiga-compiler):

| Image tag | Compiler | Target |
| --- | --- | --- |
| `m68k-amigaos` | bebbo's amiga-gcc (`m68k-amigaos-gcc`) | AmigaOS 3.x, 68000-68060 |
| `ppc-amigaos` | adtools (`ppc-amigaos-gcc`) with the OS4 SDK | AmigaOS 4 |
| `ppc-morphos` | `ppc-morphos-gcc` with the MorphOS SDK | MorphOS |

The first one builds the 68k version (below), the other two the native
versions for PowerPC, see [The native versions](#the-native-versions-for-powerpc).

Code for one processor only has its own folder: `m68k/` has the 68k JIT
(`jit68k.c`, `jitemit.c`, `jitmath.S`), the assembler for https and
encryption, and arithmetic that does without `utility.library`; `ppc/` has
the PowerPC parts with their JIT (`jitppc.c`, `jitemit.c`, `jitstub.S`). What
both JITs share is in `src/jitvm.c`, `src/jitcode.h` and `src/jitops.h`. All other folders are for both. Short pieces for one
processor stay there behind `#ifdef`.

`ci/build.sh <target>` runs the original Makefiles. They call plain `gcc`,
so the script puts a `gcc` wrapper for the cross compiler first on `PATH`.
Each part (`src`, `java-lang`, `java-io`, `java-net`, `java-nio`,
`java-print`, `java-sound`, `java-util`, `jamiga/jamint`, `jamiga/jammsg`) is
reported as OK or FAIL, and the first
compiler errors appear as annotations on the commit. The build output
(`src/java`, `build/libs/*.library`, logs) is attached to the run as an
artifact.

A second job starts the 68k `java` executable under
[vamos](https://github.com/cnvogelg/amitools), which runs AmigaOS 68k
command line programs on Linux without an emulator. vamos has no Intuition
or graphics, so it is only good for the VM itself (class loading,
interpreter, `System.out`), not for AWT.

## 2. The same build on your Mac

Install Docker Desktop, then in the repository folder:

```sh
docker run --rm -v "$PWD":/work -w /work sacredbanana/amiga-compiler:m68k-amigaos ci/build.sh m68k-amigaos
```

Results go to `out/`, `src/java` and `build/libs/`.

For vamos: `pip3 install amitools greenlet machine68k`, then
`vamos -- src/java -version`. To run HelloWorld, build the class library
with `ci/classpath.sh classpath-0.12.tar.gz` (needs JDK 8, tarball from
<https://ftp.gnu.org/gnu/classpath/>). It writes the classes to
`classpath-build/` and, as one uncompressed ZIP, to `classes.zip` (Swing to
`swing.zip`, XML and other packages that few programs need to `extra.zip`, see
below) and their line numbers to `lines.dat`. The VM's
default classpath is `classes.zip,classpath/` (relative to the current
directory, or set the `CLASSPATH` variable); `swing.zip` and
`extra.zip` next to `classes.zip` are opened when a program uses what is in them. Use `classes.zip` on a real
Amiga: the classic FFS allows only 30 characters per file name, and about
230 class files have longer names. JARs can be
compressed as usual; `classes.zip` is not, because that loads faster. Then run:

```sh
vamos -m 8192 -s 64 -V jam:$PWD -a libs:jam:build/libs \
  --set-var JAMIGALIBPATH=jam:build/libs/ -- src/java HelloWorld
```

**Address 0:** AmigaOS 4.1 stops a program that reads or writes near
address 0 (a NULL pointer in the VM); classic systems and MorphOS let it
pass, so the other tests do not notice. `python3 ci/lowmem.py`, with the
arguments of vamos, reports each such access with its place in the program
and its callers; `out/java.syms` tells the functions.

**The `javac` command:** `tools/javac.c` translates the options of Sun's
`javac` and starts the Eclipse compiler ECJ 2.1 with `java`. `ci/ecj.sh`
builds `ecj.jar`: ECJ without its IDE parts plus the start class in
`tools/ecj`, which takes the library classes from the running VM instead of
reading `classes.zip`, `swing.zip` and `extra.zip` again (`JAMIGA.PKG` in `classes.zip`
lists the packages). `java`, `javac`, `ecj.jar`, `classes.zip`, `swing.zip`,
`extra.zip` and `lines.dat` belong in one drawer. Test: `ci/javac-test.sh`.

## 3. Real tests with GUI and AWT: an emulator

**Ready-made hard disk:** `ci/make-hdf.sh jamiga.hdf /tmp/aros-files` builds a
bootable FFS hard disk image (no RDB) with the VM, its libraries,
`classes.zip`, `swing.zip`, `extra.zip` and the AROS disk libraries from `ci/fetch-aros-libs.sh`
(needs `pip3 install amitools`). Boot it with the free AROS kickstart
(`aros-rom.bin` plus extension ROM `aros-ext.bin`), e.g. in vAmiga: ROMs under
Virtual Machine > Roms, the image as hard drive under Peripherals, at least
1 MB chip and 4 MB fast RAM. JAmiga is built for the plain 68000.
With `APPS=<folder with their JARs>` the image also gets the drawer `Apps` with
seven ready-made programs from the net (`examples/apps/LIESMICH.txt`).
`ci/jeppers.sh` puts corrected classes into the JAR of one of them, the
spreadsheet Jeppers (`examples/apps/jeppers/`): it could not save formulas,
with any Java. Its files differ from those of the original version.
`ci/more-apps.sh <the same folder>` fetches twelve more (Zork, Reversi,
JHotDraw, a hex editor, a database, telnet ...) and compiles two of them.
`ci/big-apps.sh <the same folder>` fetches five large ones (jEdit, Jext,
FreeMind, GanttProject, ImageJ), compiles ImageJ and corrects how jEdit
handles Amiga paths (`ci/jedit-paths.py`); all but ImageJ need about
10 to 16 MB of fast RAM. Each has a drawer in `Apps/Big` (`release/apps/big.txt`).
It also calls `ci/pooka.sh`, which builds the mail program Pooka 1.1 from its
sources: the package of 2006 has libraries of Sun that must not be passed on,
so it gets the later free versions (JavaMail 1.4.7, JAF 1.1.1, JavaHelp 2.0_05).
`examples/apps/pooka/pooka.patch` has all changes, most of them for TLS 1.2 and
1.3, umlauts and names on an Amiga disk. It needs about 16 MB.
`Pooka.sessionDebug=true` in `SYS:.pookarc` prints the whole dialogue with the
server.
`ci/netbeans.sh` adds the start script and the guide for NetBeans 3.5.1
(`release/netbeans/`). NetBeans itself has no license that allows passing it on;
`release/netbeans/NetBeansHolen.java` (in `nb.jar`) fetches its installer from
archive.org on the Amiga and unpacks it, `unpack.py` unpacks it on a PC or Mac.
Both must write the same files.
`Farben 256 Bilder` (`tools/Farben.c`) shows a program in 256 colours; for this
the emulator needs the AGA chips (A1200) and 2 MB chip RAM. The image starts
`tools/ChipRev.c` first: AROS switches AGA on late, which distorts screens
that are open already.

For Intuition, AWT and anything multithreaded you need a real AmigaOS:

- **Emulator:** [FS-UAE](https://fs-uae.net) or
  [Amiberry](https://amiberry.com) (both run on macOS). For AmigaOS 4 there is
  QEMU with the `pegasos2` or `amigaone` machine, or WinUAE with PPC on
  Windows.
- **Kickstart ROMs and Workbench:** legally from
  [Amiga Forever](https://www.amigaforever.com) (contains ROMs and
  Workbench 3.x), or AmigaOS 3.2 / AmigaOS 4.1 from Hyperion.
- **Sharing files:** in FS-UAE, add the repository folder (or `build/`) as a
  hard drive folder (`hard_drive_1 = /path/to/JAmiga/build`); it shows up
  as a volume in Workbench.
- **Install:** unpack the release archive (see below), no variables needed:
  `java` finds `classes.zip`, `swing.zip`, `extra.zip`, `lines.dat` and the drawer `Libs` next to itself and gets
  a 64 KB stack on its own. (`build/Install` is from 0.0.5 and expects
  the old layout.)
- JAmiga needs **GNU Classpath 0.12** compiled to `.class` files, see
  `README` section 1.2.

### The same in CI: FS-UAE with the AROS kickstart

The job "AWT in FS-UAE" in `.github/workflows/cross-build.yml` does this
without a screen and without Amiga Forever files:

- `ci/fetch-aros-libs.sh` takes the free AROS m68k kickstart
  (`aros-rom.bin`, `aros-ext.bin`), the IEEE math and diskfont libraries,
  fonts and a few C: commands from the newest AROS nightly boot ISO.
- `ci/classpath.sh` with `WITH_AWT=1` also builds `java.awt` and the
  Intuition peers, and Swing (about 2700 classes, 5.9 MB as ZIPs). It
  needs the sources of GNU Classpath 0.92 and 0.98 for that, which
  `ci/fetch-classpath.sh` puts next to that of 0.12.
- `ci/gui-test.sh` builds a DH0: folder (VM, libraries, classes,
  `ci/fs-uae/Startup-Sequence`), boots an emulated A1200 with 8 MB fast
  RAM in FS-UAE under Xvfb, runs `HelloWorld`, `TestThreads` and
  `TestFrame` and takes a screenshot every 5 seconds. The job checks the
  program output and reads the window title from the screenshots with
  tesseract; screenshots and outputs are in the `gui-screenshots-...`
  artifacts. `PART=vm` or `PART=windows` runs only that half.

`ci/DrawTest.java` measures how long the AWT controls take to draw (whole
window, each control, typical input). Compile it together with
`examples/Bedienelemente.java` against `classes.zip` and run it in an
emulated A1200 at real speed (no `uae_cpu_speed`, no `accuracy` line).

`ci/EventTest.java` measures how long a click, a key or a movement of the
mouse takes until the program has handled it, and the pauses of the garbage
collector; compile and run it the same way. The first events (byte code
still interpreted) and the later ones are listed separately.

`JAMIGAPROF=samples` shows where the time goes in an AWT program with all
its threads: a timer looks every 3 ms at the running task, while
`Runtime.traceMethodCalls(true)` is on (EventTest does that). Redirect the
output to a file and run `ci/samples.py <file> out/java.syms`.
`JAMIGAPROF=tree` looks every 10 ms and notes the whole chain of callers:
`ci/samples.py` then also lists each Java method with everything it calls,
and prints a tree (needs 1 MB more).
The version for Java 17 also takes `samples12` or `tree12`: it starts after
12 seconds, in any program.
`JAMIGAPROF=objects` prints which classes have the most bytes in objects
after a round of the garbage collector, each time they have grown by a
quarter.

You can run `ci/gui-test.sh` on Linux the same way; on a Mac use FS-UAE
with `ci/fs-uae/jamiga.fs-uae` and your own kickstart. `accuracy = -1`
in that file makes the emulation fast enough (HelloWorld in about 2
seconds instead of 2 minutes); FS-UAE's JIT does not work on 64-bit
hosts.

### Other processors: 68030, 68040, 68060

`CPU=68060 ci/gui-test.sh` runs the same tests with another processor (also
68030 and 68040), and so do `ci/ssl-test.sh` and `ci/sound-test.sh`; results
go to `gui-out-68060/` and so on. `ci/fs-uae/cpu.sh` makes the emulator strict
for that: it emulates the instruction cache, and instructions that the 68060
does not have (`mulu.l` with 64 bits, `movep`) end in an exception. CI runs
`ci/ssl-test.sh` that way. Checked in December 2026 with all three, also on an
A4000 with 256 MB of Zorro III memory (addresses from 0x40000000).

- **68060:** the JIT and `javassl.library` ask `AttnFlags` for the 68060
  (bit 7, set by `68060.library`) and then do without `mulu.l` with 64 bits.
- **Caches:** the JIT is the only part that writes code: `JitClearCache()`
  for a new method, `CacheClearU()` when `JitOpenLoops()` changes branches.
- **What this cannot show:** the copyback data cache of 68040 and 68060 is
  not emulated, so a missing `CacheClearE()` is not noticed here (tried: the
  JIT tests pass without it, too). The real `68040.library` and
  `68060.library`, and how fast such a machine is, need a real Amiga.

## 4. Release archive for real Amigas

`ci/make-release.sh <out-dir> classpath-0.12.tar.gz` packs
`JAmiga-<version>-68k.lha` from `src/java`, `build/libs`, `classes.zip`, `swing.zip`,
`extra.zip`, `lines.dat` (built with `WITH_AWT=1`) and `examples/jars/examples.jar`. The version
comes from `config.h`; the guides (German and English) and the test run
script `Testlauf` are in `release/`. Testers run `Execute Testlauf` and
send back `Testbericht.txt`. `jlha` writes level 2 headers, which
`ci/lha-level0.py` turns into level 0 for old LhA versions.

With `AmigaOS4` or `MorphOS` as a third argument it packs
`JAmiga-<version>-AmigaOS4.lha` or `JAmiga-<version>-MorphOS.lha` from the
programs of `ci/build-ppc.sh`. They have the same Java files and guides, but
neither the drawer `Libs` nor `Farben` (only for AGA). The other two archives
are the same for all systems.

`ci/make-apps.sh <out-dir> <dir with the JARs>` packs the second archive,
`JAmiga-Apps-<version>.lha`: programs by other authors with start scripts,
guides (`release/apps/`) and their license texts. The JARs are not in the
repository; `ci/more-apps.sh` fetches twelve of the 25 programs, `ci/big-apps.sh` six. The release must also carry `JAmiga-Apps-<version>-src.zip`
from the same script, the sources of the GPL and LGPL programs and of the
changed classes of Jeppers.

`ci/make-tomcat.sh <out-dir>` packs the third archive,
`JAmiga-Tomcat-<version>.lha`: Tomcat 5.0.30 from archive.apache.org with our
class for compiling JSP, a test page, guide and start script
(`release/tomcat/`). What is changed or left out, and the licenses of the
libraries in it, are listed in `release/tomcat/Licenses/README`. All of them
allow passing it on in binary form, so it needs no archive of sources.

The programs with a window have Workbench icons, `release/icons/*.info`.
They are made by `tools/icons/make.py` (needs `cairosvg` and `pillow`) from
the drawings in `tools/icons/draw.py`; both archive scripts copy the icon of
every start script that has one. Each file holds a picture with four colours
for AmigaOS 2.0 to 3.1 and one with up to 64 for AmigaOS 3.5 to 4.1, MorphOS and
AROS. The default tool is `C:IconX`, which runs the start script in its
drawer; if the program prints something, a console window opens and stays.
The hard disk image has no icons, because it has no Workbench.

Needs AmigaOS 3.0 (exec 39, memory pools) and about 3 MB of free memory
(4 MB with AWT). The GitHub release should also carry
`classpath-0.12.tar.gz`, `classpath-0.92.tar.gz` and (from 0.0.11 on) `classpath-0.98.tar.gz`, the sources of most of `classes.zip`,
`swing.zip` and `extra.zip`.

## The native versions for PowerPC

`ci/build-ppc.sh` builds `out/ppc-amigaos/java` and `out/ppc-morphos/java`
from the same sources as the 68k version, with `ppc/Makefile`. Both work
on the real systems in QEMU (AmigaOS 4.1 Final Edition, MorphOS 3.22).

- **One program:** all native methods are inside `java` (`JA_LINK_STATIC`,
  table at the end of `src/libs.c`). The drawer `Libs` and the
  `mathieeedoub*` libraries are not used. So a 68k `javaio.library` that is
  still in memory cannot get into a native program.
- **`ppc/native.h`** is included into every file first: the functions of the
  system for both, `malloc()` from the system, tags for new processes (native
  code, four times the stack). **`ppc/native.c`** has the libraries'
  bases, on AmigaOS 4 also the interfaces, and what the GC wants to know about
  other tasks. **`ppc/call.S`** calls a native method with arguments that are
  only known at run time.
- **`ci/os4run`** runs the version for AmigaOS 4 under Linux in
  `qemu-ppc-static`, as vamos does with 68k programs: `host.c` loads the
  program and has files, memory and task contexts, `system.c` has as much of
  Exec, DOS, `timer.device` and `bsdsocket.library` as JAmiga needs, with real
  tasks. No windows; names of computers only from `/etc/hosts`.
  `OS4RUN_NONET=1`: no TCP/IP stack. `ci/os4run/bin/vamos` takes the arguments of vamos, so the test
  scripts of the 68k version can run it. Ctrl-C or a time limit shows what
  every task does; the addresses are those in `java.map`.
  `OS4RUN_PROF=x.prof` writes down 100 times per second which function runs,
  `ci/os4run/prof.py` adds that up.
- **`ci/ppc-test.sh`** compares with the JDK and tests threads and the GC with
  a change of tasks every 0.3 ms. It also runs random programs of
  `ci/random-java.py`; `RANDOM_FROM=1000 RANDOM_TO=1200 ci/ppc-test.sh` takes
  others, for a change of the JIT.
- **The JIT** (`ppc/jitemit.c` makes the code, `ppc/jitstub.S` is the fixed
  code for calls, locks and new objects, `ppc/jitppc.c` connects it with the
  VM). It translates a method after 100 calls and loops: the interpreter is fast
  here, and most methods never run that often. The options of `JAMIGAJIT`
  are in `src/jit.h`; `t1` translates everything at once.
  - Local variables stay in registers during the whole method, the most used
    ones first: `r14` to `r27` and `f14` to `f31`. Operands are in `r3` to
    `r10` and `f1` to `f13`; `r28` to `r31` point to the operand stack, the
    locals, the frame and the thread.
  - Short methods without calls have two versions. The one for calls
    from translated code uses neither a frame nor the C stack; it builds the frame
    only when it has to go on in the interpreter (exceptions, classes that are not
    ready). It does not ask for room either, therefore `frameLimit` is 512
    bytes before the end of the memory for frames.
  - Loops look at `jitPoll` when they jump back. `JitOpenLoops()` sets it to
    stop them, so code never changes after it was written.
  - The code is in blocks of 256 KB, on AmigaOS 4 with `MEMF_EXECUTABLE`:
    other memory may not run code there, and `ci/os4run` crashes too in that case.
    The code depends on its address (branches to the stubs are relative).
  - `fmod()` of clib2 returns x for `x % 0.0`, `JA_FMOD` in
    `src/interpreter.c` corrects it.

## Java 17 (PowerPC and fast 68k Amigas, not finished)

`ci/build-ppc.sh` also builds `out/ppc-amigaos-17/java` and
`out/ppc-morphos-17/java` (`make JDK17=1` in `ppc/`): the same VM with the
class library of OpenJDK 17. `ci/java17-classes.sh OUT` makes it from a JDK 17
on the computer that builds: `lib/modules` has modules of OpenJDK in
the JDK's own format (big endian), unchanged except `java.desktop`, the rest
of `lib/` time zones, certificates and fonts, `conf/` settings. They belong next to `java`, and so does
`release`; `-Xbootclasspath:` names another file or drawer.
`ci/java17-test.sh` compares with the JDK. `ci/java17-report.sh` puts the same
tests into `Testlauf17.jar` for an Amiga.

For the 68k, `make -C m68k FPU=1 ../out/m68k-amigaos-17-fpu/java` builds one
program for the 68020 to 68060 with an FPU, with all native methods in it like
those for PowerPC. Without `FPU=1` it is `out/m68k-amigaos-17/java`, which needs
none (`ci/build.sh` still makes the version for Java 1.4 with its libraries).
The JIT uses an FPU in both, but C code without `FPU=1` calls the math libraries
of AmigaOS: converting colours takes three times as long. In the program for the
FPU, `JitEnterStub` keeps FP2 to FP7 for the C code, the entries of
`jitmath.S` for C give their results in FP0, and every thread sets the FPU to
double precision. `ci/java17-68k-test.sh` compares with the JDK, on a 68060 in
FS-UAE. It needs a system with real tasks, so vamos is not enough. Windows need
a graphics card.

`ci/make-release17.sh OUT` packs the release: one `.lha` for each system with
the drawer `JAmiga-17-68k` or `JAmiga-17-ppc`, and a ZIP file with the source of
the modules of OpenJDK, which the GPL asks for. `tools/javac17.c` is its `javac`,
which starts `java` with `ecj.jar` (ecj 3.32, without its signature). The guides
are in `release/java17/`, the examples in `examples/java17/`.
`ci/programs17.sh` puts the examples of Java 1.4 into it, and
`ci/make-apps17.sh OUT` packs the programs by other authors of release 1.4.2
with new guides, and Pooka (`ci/pooka.sh`).

- **`java17/`** has everything that OpenJDK writes in C, about 500 functions,
  written for JAmiga (nothing is copied from the C code of OpenJDK, which has another
  licence). In `src/` there are only small parts with `#ifdef JAMIGA_JDK17`. The
  version with our own library does not change by a single byte.
- **`java.lang.Class`** has 15 fields that the VM fills
  (`Java17ClassMade()`), so `struct ClassInfo` has more room at its start.
- **`Unsafe`:** small fields have 32 bits in an object. Their offset is that of the last
  byte, and `Unsafe` always writes all 32. Compare-and-swap runs with task
  switching off.
- **Paths:** Java 17 only knows `/`, so `Work:dir/x` is `/Work:dir/x` for it
  (`Java17Path()`).
- **`java.lang.invoke`** (`java17/invoke.c`): lambdas and `+` with strings. The
  first run of an `invokedynamic`, of `MethodHandle.invoke()` or of a method of
  `VarHandle` asks `MethodHandleNatives` for the method to call and keeps it
  in the entry of the constant pool. The JIT calls these through
  `JitInvoke()`. Classes made at run time that have no name of their own
  (hidden classes) are not found by name and are left out of stack traces.
- **`lib/modules`** (`java17/image.c`): the VM reads the classes of the boot
  modules itself, a class loader written in Java those of the others
  (`java.sql`, `java.compiler`, ...).
  The FFS follows the chain of blocks of a file for every `Seek()`, which is slow
  in a file of 68 MB. So `java17/order.txt` lists the classes that programs
  load first, and `jlink` puts them at the front: `HelloWorld` starts in 4
  instead of 26 seconds from an FFS partition of the emulated 68060. A VM built
  with `-DIMAGE_LIST` writes such a list. The second part of it is what the
  first drag and drop, copying text and printing need (the first drag took up to
  15 seconds on that partition before, now it takes half a second). The VM also reads on instead of going
  to another place when that is not far, and keeps what it has read (up to
  1/32 of the free memory, 256 KB to 16 MB).
- **Files that are only read** (`Java17ReadAt()` in `java17/files.c`) get a
  window of 8 KB once a program goes to another place in them, and `Seek()` is
  called as late as possible. With both, `SwingSet2` shows its window after 20
  instead of 45 seconds on that partition.
- **Methods in C instead of Java** (`java17/fast.c`): checksums (MD5, SHA), the
  multiplication of `BigInteger` and the names in `lib/modules` for the file
  system `jrt:/`. They become native when their class is loaded. `ci/java17/NumberTest.java`
  compares the results with those of the JDK.
- **`javac`** is ECJ. Call it with `-proc:none`, and without the signature in its
  JAR file (`META-INF/ECLIPSE_.*`): otherwise it goes through all classes of
  `lib/modules` to look for annotation processors, and checks every class of its
  own. That takes most of the time on a 68060 (231 instead of 30 seconds
  for a small file).
- **ZIP** (`java17/zip.c`) uses zlib 1.3 in `java17/zlib/`, so compressed data
  is that of the JDK byte for byte.
- **`java.nio`** (`java17/nio.c`): a mapped file is a copy in memory, written
  back by `force()` and at the end. AmigaDOS does not delete an open file or
  change its date; that waits until it is closed.
- **Weak references** (`src/gc.c`, parts with `JAMIGA_JDK17`): the garbage
  collector follows `referent` of a `java.lang.ref.Reference` only when nothing
  else has the object, and gives the reference to the thread `Reference
  Handler` of OpenJDK through its field `discovered`. Memory outside of the
  heap (`Unsafe`, direct buffers) counts too: enough of it starts the garbage
  collector, whose cleaners free it.
- **Network** (`java17/net.c`): the sockets are in the process of
  `java-net/netserver.c`, as in the version for Java 1.4. For OpenJDK they are
  numbers like those of files. Pipes, `eventfd` and `epoll` of Linux, which
  selectors and asynchronous channels need, are made here, without the TCP/IP
  stack; a thread that waits for them is woken with `CTRL_E`. No IPv6, no
  urgent data. On BSD, `shutdown()` ends the socket of a server: it is left out,
  as `accept()` would wait for ever on MorphOS.
  The live CD of MorphOS has no network until `ifconfig lo0 127.0.0.1 up`; then
  `NetworkTest` runs there.
- **Management** (`java17/manage.c`): `java.lang.management` and JMX, which
  Tomcat and NetBeans need. The lists of memory pools and garbage collectors are
  empty, and the stacks of threads in a `ThreadInfo`, too.
- **Tomcat 11** (`ci/make-tomcat11.sh`, `release/tomcat11/`): an archive of its
  own. It unpacks to `Tomcat-11` beside the drawer of JAmiga.
- **NetBeans 29** (`ci/make-netbeans29.sh`, `release/netbeans29/`): a small
  archive that fetches NetBeans, which is never in a release itself.
  `release/apps/NetBeans-29` starts it from the drawer Apps of JAmiga.
  `tools/netbeans29.py` chooses the modules for Java projects from the ZIP file of
  Apache (182 of about 1000) and writes `parts.txt`: which pieces to load
  (54 of 492 MB, each with its SHA-256) and the files in them. `Holen.java`
  loads them with HTTP ranges and goes on after a break. Then `Paths.java`
  changes two classes of Ant and NetBeans: they cut class paths at every colon,
  but `/Work:/x.jar` has one. `Start.java` sets the properties of NetBeans,
  gives Ant `ecj.jar` as its compiler and makes `bin/java` and `bin/javac`,
  because NetBeans looks for them (`ProcessImpl` starts the real ones).
  The options `--add-opens` are in the manifest of `start.jar`.
  NetBeans reads all classes of a new Java before it runs the first program, which
  takes minutes. `ci/netbeans29-index.sh` does it beforehand in `ci/os4run`, for
  exactly one `lib/modules`, and gives `index.zip` for `ci/make-netbeans29.sh`.
  `Index.java` unpacks it into the cache of NetBeans at the start, with the date of
  `lib/modules` on that Amiga. If it is for another library, NetBeans reads the
  classes itself.
- **Other programs** (`java17/base/java/lang/ProcessImpl.java`): `ProcessBuilder`
  starts commands of AmigaDOS with the natives of Java 1.4
  (`src/java_lang_VMProcess.c`). There is one output only, so the error stream is
  always empty. `ci/os4run` starts a second `os4run` for them.
- **Modules of a program:** `--module-path` and `-m` only add to the class path.
- **IFF ILBM** (`java17/desktop/sun/awt/amiga/Ilbm*.java`): OpenJDK does not
  know the pictures of the Amiga. `ci/java17-classes.sh` adds a line for them to
  two classes, for `Toolkit.getImage()` and for `ImageIO`. Test: `PictureTest`.
- **Windows** (`java17/window.c`, `java17/desktop/sun/awt/amiga`): the toolkit
  is that of OpenJDK for the Mac without its lower half (`sun.lwawt`: AWT with
  components of Swing); `ci/java17-classes.sh` gets it from GitHub. Below it
  is `AmigaWindow`, one Intuition window for each window of Java. Programs draw into a
  picture in memory (`WindowSurface`), and the thread of the toolkit copies
  what has changed to the screen about 10 ms later with
  `WritePixelArray()`. It needs a screen with 15 bits or more. The menus of `java.awt`
  are those of Intuition, `FileDialog` is that of `asl.library`.
- **Drawing** (`java17/draw.c`, `shape.c`, `blit.c`): the loops of Java 2D, with
  about a dozen formats of pixels. The results are those of the JDK except for
  rounding in smooth edges and transparent colours.
- **Fonts** (`java17/font.c`): FreeType 2.13.3 in `java17/freetype/` with the
  DejaVu fonts in `lib/fonts`. Letters and their widths are those of the JDK. No
  ligatures and no right-to-left scripts yet (`sun.font.AmigaLayout`).
- **Pictures** (`java17/picture.c`, `jpeg.c`): GIF, and JPEG with the library of
  the Independent JPEG Group (6b, as in the JDK) in `java17/jpeg/`.
- **Colour profiles** (`java17/cmm.c`): with Little CMS 2.16 in `java17/lcms/`.
- **Sound** (`classpath/de/jamiga/sound`, `java-sound/`): the classes and the C code
  of Java 1.4, see "Sound" and "MIDI" below. `ci/java17-classes.sh` puts the
  classes into `java.desktop`, where they take the place of those of OpenJDK that
  need C code, and changes the list of providers in its `module-info.class`
  (`ci/java17-provides.py`). `AudioSystem`, the converters and the readers and
  writers of files are those of OpenJDK, so their results are, too; only 8SVX
  is read by JAmiga. `MidiSystem` has four changed lines: the synthesizer and
  the sequencer of JAmiga are the usual ones, a receiver is never the serial
  port unless a property says so (`java17/desktop/de/jamiga/sound/Defaults.java`).
  "Gervill", the synthesizer of OpenJDK in Java, can be chosen by name and reads
  SF2 files, but it needs a fast processor. `AudioSystem.getAudioInputStream()`
  does not take MIDI files, as that would use it. Tests: `ci/java17/AudioTest.java`
  compares files with the JDK, `ci/java17-sound-test.sh` listens to a 68060.
  `ci/java17-alt-test.sh` types characters that need Alt (the at sign with the
  German keymap of AmigaOS 4.1) into text fields.
- **Open files** (`java17/files.c`): many programs never close a stream and open
  its file again. AmigaDOS refuses that ("object is in use"), so `Java17Open()`
  runs the garbage collector, and if the file is still open in this program,
  both share it, as on other systems: with `ChangeMode()`, or by closing and
  opening it again where the file system does not know that (the FFS of AROS).
  Test: `LeakTest`.
- **Printing** (`classpath/de/jamiga/print`, `java-print/`): the classes and the C
  code of Java 1.4, see "Printing" below, in `java.desktop`. Five classes are
  others in `java17/desktop/de/jamiga/print`, because texts are laid out and
  drawn with the fonts of the screen: `TextGraphics` takes the glyphs of OpenJDK
  (so attributes, `TextLayout` and turned texts are those of the JDK), `Outlines`
  gives their shapes, and `PdfFonts` and `PostScriptFonts` put the letters that a
  file needs into it as Type 3 fonts, with a table for searching and copying
  text in PDF files. The `String` that an `Output` gets has our own codes for
  these letters. `ci/java17-classes.sh` changes the lists of providers, and two
  classes of OpenJDK: `ServiceUI` shows our dialog, and `LWComponentPeer` prints
  what the controls of AWT look like. Test: `ci/java17-print-test.sh`, which reads
  the files with other programs.
- **Drag and drop** (`AmigaDrag`, `AmigaDrop` and `DropCursor` in
  `java17/desktop/sun/awt/amiga`): what a program sees comes from OpenJDK
  (`SunDragSourceContextPeer`, `SunDropTargetContextPeer`, and all of Swing), and the
  lower half works like `IntuiDrag` of Java 1.4, see "Drag and drop" below.
  Intuition tells the active window about the mouse also when that is outside of it.
  The thread of the toolkit only notes where it is, and the dispatch thread tells
  the source and the target, so a slow program gets fewer events, not later ones.
  Icons arrive as `text/uri-list`, which the `SystemFlavorMap` of OpenJDK makes a list
  of files. The same things are missing as in Java 1.4. When the window of
  the source closes, the drag ends without a drop (the JDK goes on).
  Test: `ci/java17-dnd-test.sh`, with the program and the results of Java 1.4.
- **Tests with windows:** with `OS4RUN_INPUT=file`, `ci/os4run` has a
  screen in memory; the file says what the user does and when to take a picture
  of the screen (`ci/os4run/windows.c`), or drops an icon on a window.
  `java.awt.Robot` works, too. SwingSet2 and J2Ddemo of OpenJDK run there.
- **What works:** the language with lambdas, collections, streams,
  `String.format()`, threads, files and channels, JAR files, reflection with
  annotations, serialization, `StackWalker`, logging, XML, SQL, date and time,
  network with `HttpClient`, `HttpServer` and https (TLS 1.3 of OpenJDK).
  The Eclipse compiler, JUnit 5, Rhino, H2, Guava, Gson and Swing run.
- **Not yet:** stack traces of other threads.

## Known state (December 2026)

- **AmigaOS 3.x (68k):** the VM (`src/java`) and all native libraries
  build with bebbo's gcc. Under vamos on an 8 MB machine the VM runs
  `classpath/HelloWorld.java` (reads a name from stdin, prints it).
- **Class library:** `ci/classpath.sh` builds a reduced GNU Classpath 0.12
  (java.lang, java.io, java.util and what they need: 772 classes, 4 MB)
  with JDK 8 for Java 1.4. With `WITH_AWT=1` it adds AWT and the
  Intuition peers.
- **AWT (68k, AROS kickstart in FS-UAE):** `TestFrame` opens a window,
  changes its title ten times and closes it. Every window has its own
  listener process that opens, reads and closes it; other threads only
  draw, under the window's lock. In the last nine CI runs it passed every
  time; once a method lookup in the event thread still failed without
  breaking the test. The CI job does not fail the workflow until it has
  been green for a while.
- **Garbage collection:** runs after at most 512 KB of new objects, less
  when memory is short, in the thread that asks for memory. An object is
  freed when two rounds in a row did not reach it (three with a
  `finalize()` method). The VM leaves the system 256 KB and throws an
  `OutOfMemoryError` instead. If not even that fits any more, a spare one
  from the start of the VM is thrown, without a stack trace
  (`MakeSpareNoMemory()`). `ci/GarbageTest.java` tests this, also with
  several threads (in FS-UAE; vamos has no threads).
- **References** (`classpath/java/lang/ref`, `src/gc.c`): the GC does not
  follow the object of a `SoftReference`, `WeakReference` or
  `PhantomReference`. An object that only a weak reference has goes in the
  second round that finds it so; until then `get()` may still return it, and
  all it refers to stays. The references become empty in the same round,
  before any `finalize()`, and go to their `ReferenceQueue` when the round is
  over (`RunFinalizers`), in the thread that did it: there is no thread for
  this. A soft reference keeps everything while 2 MB are free. With less, its
  object goes when nobody has asked for it for some rounds, one for every
  64 KB that are free, and all go before an `OutOfMemoryError`.
  `System.gc()` does two rounds. `ci/RefTest.java` tests this and prints the
  same as the JDK.
- **Pauses:** a round only marks and lists the garbage; each request for
  memory then frees four of the dead objects (`FreeDead` in `src/gc.c`). A
  thread that is about to wait runs a round early if nothing else wants the
  CPU (`IdleGC`), so an AWT program collects between two clicks.
- **New objects:** `FastHeapObject` in `src/gc.c` makes them under one
  `Forbid()` from lists of free blocks and handles; native code calls it
  directly (`JitNewStub` in `m68k/jit68k.c`). Blocks of up to 512 bytes are
  cut from chunks of up to 2 KB, those of up to 4 KB from chunks of up to
  8 KB. When that is not possible (GC due, list empty, another task in the
  heap) `RequestHeapMem` does it as before. `ci/ObjectTest.java` measures
  and tests this.
- **Layout and locks of objects:** an object is a handle (16 bytes, `struct
  JavaHeapEntry`) and a block with 12 bytes in front of the fields (16 for
  arrays: length). The handle's lock word is 0, or the number of the owner
  and a count, or, once a thread had to wait for the object or called
  `wait()`, the address of a semaphore (`src/monitor.c`). The stubs in
  `m68k/jit68k.c` handle the first two cases. `ObjectTest memory` counts the
  objects that fit into the free memory, `SyncTest threads` tests the locks
  (FS-UAE only).
- **Ctrl-C:** a small process looks five times per second whether the Shell's
  process got a CTRL-C (`src/ctrlc.c`). Running code never tests for it.
  Instead, `JaOpenLoops` changes the running code: the interpreter calls
  `JaPoll` before every byte code, and in all native code the branches
  backwards are exchanged for exits to the interpreter (`struct JitLoop` in
  `m68k/jitemit.h`), so an endless loop costs nothing until it is stopped.
  The same ends threads that are busy when the VM ends. Shutdown hooks run
  (a second Ctrl-C does not wait for them); the return code is 5.
  `ci/BreakTest.java`, started by `tools/BreakRun.c`, tests it in FS-UAE;
  `ci/jit-test.py` tests the exchanged branches.
- **Static initializers:** an exception in `static { ... }` gives an
  `ExceptionInInitializerError`, every later use of the class a
  `NoClassDefFoundError`. `ci/InitTest.java` must print the same as with
  the JDK.
- **Stack traces** (`src/lines.c`, `VMThrowable` in `ci/classpath.sh`): a new
  `Throwable` only notes the method and the pc of up to 256 frames (8 bytes
  each). File names and line numbers are looked up when somebody asks for them:
  - Classes of programs: the VM keeps their line numbers behind the byte code, in
    about one byte per line of source instead of the four of the class file
    (365 example classes: about 15 KB). Class files without line numbers
    (`javac -g:none`) take nothing more and show `Unknown Source`.
  - The class library: `classes.zip`, `swing.zip` and `extra.zip` have no line
    numbers, with them they would be 1.2 MB larger. `ci/classpath.sh` compiles the
    library twice, and `ci/lines.py` puts the line numbers of all 4200 classes into
    `lines.dat` (320 KB) next to `classes.zip`. Only a stack trace opens this
    file (it reads 1 KB, then about 1 KB per class). It may be missing. The numbers
    are those of the sources as `ci/classpath.sh` changes them, not of the
    original GNU Classpath.
  - Ten calls deep, throwing and catching takes 2.5 ms on an A1200 and 11 ms on
    an A500 (6.6 and 29 ms before, when each `Throwable` made a text). The first
    `getStackTrace()` takes about half a second on an A1200 and 2 s on an A500.
  - `ci/TraceTest.java` must print the same as with the JDK; `TraceTest time`
    measures.
- **Assertions:** `java -ea`, `-da`, `-esa`, `-dsa` with packages and classes as in
  the JDK (`AddAssertion()` in `src/main.c`, `VMClassLoader`). They are off without
  an option; up to 0.0.17 they were always on. `ci/AssertTest.java` must print the
  same as with the JDK.
- **Class files newer than Java 1.4:** the VM ignores the version of a class file.
  It knows constants that are classes (`Foo.class` since Java 5) and `default`,
  `static` and private methods of interfaces. When no class has a method,
  `FindDefaultMethod()` in `src/jnienv.c` looks for it in the interfaces
  (JVMS 5.4.6). The bit `CLASS_STATUS_DEFAULTS` says whether there can be any, so
  programs for Java 1.4 lose no time. `invokedynamic` (lambdas) throws a
  `LinkageError` when it is reached. The class library is still that of Java 1.4:
  `enum` and joined strings need classes it does not have. `ci/DefaultTest.java`
  must print the same as with the JDK.
- **Reflection:** `Field.get()`/`set()` box and unbox primitive values, the
  other `getXxx()`/`setXxx()` and the arguments of `Method.invoke()` widen
  them. `ci/FieldTest.java` must print the same as with the JDK.
- **Paths:** AmigaDOS knows no `.` and `..`; `src/amigapath.h` converts them
  for all file methods (`ci/PathTest.java`).
- **Native methods:** once a native method has got its C function,
  translated code calls it through `JitNativeStub` (JAmiga's own
  convention) or `JitJniStub` (JNI) in `m68k/jit68k.c`, which build the frame
  behind the arguments and pass these on as they are. First calls, the
  interpreter and synchronized native methods go through `RunMethod()`.
  With `JAMIGAPROF=methods` or `natives` all of them do, as the profiler
  counts there. `ci/NativeTest.java` measures and tests this.
- **Short methods:** translated code does not call them, it contains them
  ("inlining" in `m68k/jitemit.c`): methods without loops, up to five calls
  deep. Such code has no frame. Whatever would need one (an exception, a
  new object, an object of another class than so far) branches to a stub
  that makes the ordinary call from its start, so the method must not have
  written a field or an array before that. Methods that cannot be inlined
  are found by a quick scan (`ScanMethod`) and remembered. `JAMIGAJIT=noinl`
  switches inlining off. `ci/jit-test.py` tests it with random methods,
  `ci/InlineTest.java` must print the same as with the JDK, and
  `InlineTest time` measures some calls.
- **Local variables in loops** (68k; on PowerPC they are in registers during the
  whole method): up to five stay in D7 to D3 from the start to the end of a loop,
  the most used ones first, and the addresses of up to two arrays (or of
  `this`) in A1 and A5. See the comment above `struct Loop` in `m68k/jitemit.c`.
  - `int`, `float` and `long` are only written back to the frame where somebody
    else needs them: at exits to the interpreter, before calls, behind the
    loop. References are always in the frame as well, because of the GC.
  - Of nested loops the outer one gets the registers if its variables find room,
    too, otherwise the inner one.
  - Translating takes time as well, about a quarter of the run time of short
    programs. So long loops that gain little are left out (`MINGAIN`,
    `MAXLOOPLEN`), and long methods whose loops ran less than four rounds
    per call (`JitCompile()`). `ci/vamos-prof.py` with `Bibliothek` shows
    the total cycles, look at them after every change.
  - `JAMIGAJIT=noreg` switches it off. `ci/jit-test.py` tests it with random loops
    that are also entered in the middle; `ci/LoopTest.java` must print the
    same as with the JDK, and `LoopTest time` measures some loops.
- **Floating point:** native code calculates itself, only `sin`, `log` and
  the like go through the mathieee libraries (and `%`, `long` to and from
  floating point through the C part of the VM).
  - With an FPU (68020 or better, `AttnFlags`): values stay in FP0 to FP7
    within a basic block, see `EmitFpu` and `AllocFp` in `m68k/jitemit.c`. Only
    instructions that every FPU from 68881 to 68060 has in hardware. FPCR is
    set to double precision when native code is entered, each task has its
    own. `JitFpuTest()` compares some results at the start; an FPU (of an
    emulator) that rounds in another way is not used. Results between
    2^-1022 and 0 may be rounded twice, as Java allows without `strictfp`.
  - Without one: `m68k/jitmath.S`, exact IEEE arithmetic with integer
    instructions, for the 68000 and with 64 bit `mulu.l` and `divu.l` (not on
    the 68060). The interpreter uses it, too. So the errors of AROS'
    mathieee libraries on a 68000 no longer show in `+ - * /`.
  - `JAMIGAJIT=nofpu` works as if there was no FPU.
  - Microseconds per operation (FS-UAE with AROS, before and after): A1200
    without FPU double add 112/22, mul 192/40, div 240/52, float mul 120/27,
    `Math.sqrt` 880/150; A500 add 490/92, mul 1327/367, div 985/690. FS-UAE
    does not count the time of an FPU, so there is no number for that.
  - Tests: `ci/fpmath.c` compares `jitmath.S` with the arithmetic of the
    build machine, `ci/jit-test.py` runs random programs (the 68040 of
    machine68k ignores the precision in FPCR, so there only those with exact
    results), `ci/FloatTest.java` must print the same as with the JDK.
    `FloatTest threads` is for real task switches in FS-UAE.
  - Bugs of FS-UAE's 68882, not ours: Infinity is not equal to Infinity
    (`JitFpCompare` works around it), and an Infinity that is in a register
    at a task switch becomes 0. So `FloatTest check` differs there in one
    line once in a while.
- **Program start:** on an A1200 (68020, 14 MHz, FS-UAE with AROS) until the
  window is painted: `HelloWorld` 4 s, a small AWT window 10 s, a small Swing
  window 15 s, `Adressen` 40 s (before round 44: 4.5, 13, 22 and 64 s).
  - Class files: AmigaDOS walks the block list of a file from its start for
    every seek backwards (60 ms in `swing.zip`). So `ci/classpath.sh` puts the
    classes into the ZIPs in the order in which programs load them
    (`ci/class-order.txt`), with the data at multiples of four, and
    `src/zipfile.c` reads each ZIP through up to three file handles with a
    buffer of 16 KB each. The index in front (`JAMIGA.IDX`) also says where the
    ordered part ends. When the start of programs changes a lot, make a new
    order from the output with `JAMIGAPROF=classes`.
  - Most code runs only once or twice at the start and is never translated.
    `FastByteCodes` in `src/interpreter.c` runs the simple byte codes; calls,
    exceptions and first uses go through the large `switch` as before. Fields and
    methods are found by the number of their name and type (`EntityOf`).
  - Swing (last part of `ci/swing.py`): default values, borders and icons,
    table editors and renderers are made when they are needed; during one
    `validate()` or `pack()` containers remember their sizes.
  - To measure: `JAMIGAPROF=1` (where the time goes), `classes`, and `tree`
    with `ci/samples.py`. FS-UAE with `warp_mode = 1` shows the same times
    (within 5 %) in a fifth of the time, except for the network.
- **C stack:** calls from Java to Java do not use it, C functions that call
  Java methods (`Method.invoke()`, `<clinit>`) do. `RunMethod()` throws a
  `StackOverflowError` when less than `VMTHREAD_STACK_MINIMUM` bytes are
  left; with 64 KB that is after about 100 nested `Method.invoke()`.
- **Events:** the listener of a window reads messages with
  `WindowMessagePort.waitMsg()`, which makes no objects and merges
  movements of the mouse that pile up. Peers learn from `setEventMask()`
  which mouse events somebody wants; the others are not posted.
- **A new window size** (`WindowPortListener.layoutAgain()`): AmigaOS 4
  sends a message for each step while the user pulls at the size gadget.
  Those that arrive before the window is drawn become one. When drawing
  took longer than 100 ms the last time, it also waits until the size has
  not changed for 100 ms. The refresh message that follows a larger size is
  left out. Test: `ci/ResizeTest.java`.
- **AWT menus, dialogs and controls:** menus with shortcuts, check marks
  and one level of submenus are Intuition menus; items can be added and
  removed while the window is open (the strip is taken off, built again
  and set). Label, Button, Checkbox, Choice, List, Scrollbar, TextField,
  TextArea, Panel and Canvas are drawn by the peers in the Workbench's
  pens, not GadTools gadgets, which cannot be moved, resized or removed
  one by one. Try them with `examples/Bedienelemente.java`.
- **PopupMenu, ScrollPane, FileDialog:** a popup menu is a window without
  borders whose input goes to the port of the window it belongs to. Over a
  component with a popup menu the right button is taken away from the menu
  bar (`WFLG_RMBTRAP`). A ScrollPane moves what is in sight with the
  blitter and draws only the new strip. FileDialog is the requester of
  asl.library in a process of its own. A `FilenameFilter` is asked through
  the hook of asl.library; the one of AROS/68k (50.11) calls that hook with
  the wrong registers, so all files are shown there. Try them with
  `examples/Zeichenbrett.java`.
- **Images** (`IntuiImage`, `BitMap`, `jamiga/jamint/imgdecode.c`): GIF,
  PNG, JPEG (baseline and progressive) and IFF ILBM are
  decoded in C, row by row, and go straight into bitplanes in the colours
  of the default public screen (error diffusion). Only the planes and a
  mask stay in memory, in fast RAM; drawing copies the visible part
  through at most 32 KB of chip RAM and blits it. With four colours these
  are the pens of the Workbench; deeper screens get up to 125 shared pens.
  `createImage(w, h)` is a bitmap with its own layer. Files are loaded by
  a thread that ends after three idle seconds; `getSource()` reads the file
  again, except the first time if the image was not drawn yet and the
  pixels take less than an eighth of the free memory: then they are kept
  from loading, as programs such as JIU only want these. `java.awt.image` of Classpath 0.12 needed many corrections
  (`ci/classpath.sh`). Missing: CMYK JPEGs.
- **True colours** (`DrawTrue()` in `de_jamiga_int_BitMap.c`, `truecolour.c`): on a
  screen with more than 256 colours pictures keep their colours, 4 bytes for
  each pixel (0xAARRGGBB). `WritePixelArray()` of `cybergraphics.library` draws
  them (MorphOS and AmigaOS 4.1 have it, too), or `Picasso96API.library`; without
  both, they are reduced to 256 colours as before. If pixels are partly
  transparent, what is there is read, mixed and written again; into a
  `BufferedImage` with alpha a pixel is drawn or not, because its mask has one
  bit. Lines, rectangles and texts still use pens, of which such a screen has 256.
- **Animated GIFs** (`Animation`, `ImgGifNext()` in `imgdecode.c`): one
  thread for all images unpacks a frame into an array of colours, and what
  has changed goes into a copy of the bitplanes of the frame before. If a
  quarter of the free memory is enough for the bitplanes of all frames, they
  are kept, and from the second round on nothing is unpacked any more. The
  next frame waits until the one before has been drawn: out of sight an
  animation costs no time, and a slow Amiga is not flooded with
  `repaint()`. Background and picture appear at once, so nothing flickers:
  pictures of files go into the `DrawList` of a Swing repaint, and a
  component of the AWT that shows an animation is painted through a
  `Recorder` as well. On a graphics card with more than 8 bits
  `drawlist.c` draws such a list into a bitmap first. Offscreen images are
  still drawn at once, because a program can change them right after that.
  `getSource()` has only the first frame, so filtered images do not move;
  `getScaledInstance()` does.
- **Graphics2D** (`IntuiWindowGfx`, `Drawing2D`): shapes, thick and dashed
  lines, gradients, textures, XOR, and coordinates that are moved, scaled
  or turned, for text and pictures too. Lines and plain rectangles go to
  the blitter as before; `Drawing2D` is made only when a program uses more.
  The clip is always a rectangle. Missing: transparency other than on or
  off, smooth edges, `GlyphVector` and `TextLayout`. A `BufferedImage`
  (`ImageState`, `BufferedPicture`) has a bitmap in the colours of the
  screen besides its pixels, and only one of them is brought up to date when
  the other is asked for. Colours drawn with `createGraphics()` are
  therefore those of the screen.
- **`javax.imageio`** (`classpath/javax/imageio`, `classpath/de/jamiga/imageio`,
  `ci/extra.py`, in `extra.zip`): the whole API of Java 1.4. Readers for PNG,
  JPEG, GIF, BMP and IFF ILBM, writers for PNG, JPEG and BMP. A file is read
  into memory as a whole. PNG with 8 bit RGB(A), JPEG and ILBM are unpacked by
  `imgdecode.c` right into the array of the image
  (`BitMap.decodeBytes()`), the rest by Java, so in vamos only the last two
  are missing. `BufferedPicture.bytes()` draws such images quickly. The metadata
  trees (native and `javax_imageio_1.0`) are those of the JDK. Times on an
  A1200 (14 MHz): JPEG 240x160 read in 1.1 s; 320x240 written as BMP in 3 s, as
  JPEG in 9 s, as PNG in 17 s. Different from the JDK: 16 bits per colour
  become 8, a progressive JPEG is written as a plain one (with a warning), BMP
  is written without compression, `getMetadataFormat()` knows only the
  standard format. Missing: CMYK JPEGs, a writer for GIF (Java 1.4 has none
  either). `ci/ImageIOTest.java` prints the same as the JDK;
  `ImageIOTest compare` compares with the output of the JDK in `examples.jar`;
  `files` and `check` exchange files with it. `examples/Bildwandler.java`
  converts pictures.
- **`javax.crypto`, `java.security` and `KeyStore`** (`classpath/javax/crypto`,
  `classpath/de/jamiga/crypto`, in `extra.zip`; `java-crypto`,
  `ci/security.py`): the whole API of Java 1.4, with one provider called `GNU`.
  - *There is:* AES, DES, Triple DES, Blowfish, RC2 and RC4 with ECB, CBC, CFBn,
    OFBn and CTR; MD2, MD5, SHA-1, SHA-224 to SHA-512 and their HMACs;
    encryption with passwords (PKCS #5 and #12, PBKDF2); RSA (PKCS #1, OAEP),
    DSA and Diffie-Hellman with their key factories, generators and parameters;
    `SealedObject`, `CipherInputStream`, `EncryptedPrivateKeyInfo`.
  - *Who does what:* the loops over many bytes, and powers modulo a number, are
    in `javacrypto.library`, which keeps nothing between two calls: the state
    is in arrays of the Java object, so a `clone()` is simple and nothing has to
    be freed. Its big numbers (`java-ssl/bignum.c`) and the source of random
    numbers are those of https. The rest is Java. `ci/cryptotab.py` makes the
    tables of the ciphers.
  - *Random numbers:* `new SecureRandom()` starts with 32 bytes of
    `random.c`, and `setSeed()` only adds to them. `getInstance("SHA1PRNG")`
    followed by `setSeed()` gives the same numbers as Sun's, since some
    programs make keys that way.
  - *KeyStores:* JKS, JCEKS and PKCS #12 are read and written. A JKS store also
    takes a PKCS #12 file, as in new JDKs. PKCS #12 is read as the JDK, OpenSSL 1
    and OpenSSL 3 write it (RC2, Triple DES, AES; MACs up to SHA-512), and
    written with Triple DES and SHA-1, which all of them read.
  - *Different from the JDK:* keys of any length are allowed, as there are no
    policy files; `ISO10126Padding` is accepted with CTR. *Missing:* secret keys
    in PKCS #12, AESWrap, `keytool`, and what came after Java 1.4 (GCM, elliptic
    curves).
  - *Security:* the ciphers use tables and the powers take a time that depends
    on the key. On a computer without memory protection any other program could
    read the keys anyway.
  - `ci/security.py` corrects GNU Classpath 0.12: `KeyPairGenerator` made keys
    for DSA whatever was asked for, the dates in certificates lost their
    seconds, and `X500Principal` could not read a name; that one is JAmiga's
    own now.
  - *Times* (`CryptoTest time`, FS-UAE at real speed, A1200 with 14 MHz):
    50 KB take 0.6 s with MD5 or SHA-1, 1.1 s with SHA-256, 0.4 s with RC4,
    1.2 s with Blowfish, 1.6 s with AES, 2.4 s with DES, 6.5 s with Triple DES.
    A signature with RSA 1024 takes 3.3 s, checking one 0.2 s, a new pair of
    keys 34 s (once, it depends on luck), and a PKCS #12 file 4 s to read.
    On an A500: 2.9 s with MD5, 6.7 s with SHA-256, 8 s with AES, 36 s with
    Triple DES, 40 s for a signature, 2.7 s to check one, 20 s for the PKCS #12
    file, and 27 minutes for the new pair of keys.
    A JCEKS file of a new JDK takes minutes, as it asks for 200000 rounds of MD5
    for every key (`-J-Djdk.jceks.iterationCount=10000` for `keytool` helps).
  - *Tests:* `ci/CryptoTest.java` prints the same as JDK 8; `CryptoTest compare`
    compares with the lines of the JDK in `examples.jar`, `write` and `read`
    exchange KeyStores with it. `examples/Tresor.java` locks files with a
    password.
- **JAR files** (`src/zipfile.c`, `src/inflate.c`): stored and deflated
  entries, unpacked straight from the read-ahead buffer into the memory for
  the class: about 25 KB of classes per second on a 7 MHz 68000, 120 KB on a
  14 MHz 68020 (cycles counted in vamos). `ci/ziptest.py` compares the code
  with Python's `zipfile` on the host, also with damaged files.
  `ci/JarTest.java` tests resources, `java.util.zip`, `java.util.jar`,
  `URLClassLoader` and `RandomAccessFile` (same output as the JDK).
  `Class-Path` in a manifest adds JARs and directories right behind the JAR,
  in the class path of the VM (`AddManifestPath()` in `src/jnienv.c`) and in
  `URLClassLoader`, when the JAR is first used (`ci/classpath-test.sh`).
- **Threads** (`src/threads.c`, `src/ctrlc.c`): a Java thread is a process.
  Java's priorities have no effect, as with the JDK on Linux: with Exec the
  highest priority always wins, so a busy thread above the others stops the
  whole system, and with threads below them NetBeans took almost twice as
  long to start. `stop()`, `suspend()` and Ctrl-C reach a thread
  when it jumps back in a loop, calls a method or waits; to do so the JIT
  opens the loops of its code for as long as it takes. On MorphOS and
  AmigaOS 4, which translate 68k code themselves, the loops look at a flag
  instead (`JitTarget.pollFlag`; `JAMIGAJIT=poll` does the same elsewhere):
  MorphOS crashes now and then if the code of a running loop changes.
  No thread is stopped in the static initializer of a library class.
  `ci/ThreadTest.java` runs in FS-UAE.
- **`ArrayStoreException`** (`JaCanStore()` in `src/interpreter.c`, JIT:
  `m68k/jit68k.c`): an array class remembers which classes fitted last, so
  most checks are two comparisons. Measured in FS-UAE, one store in a loop
  before and after: A1200 `Object[]` 6 and 8 us, `String[]` 6 and 10.5 us;
  A500 33 and 42, 33 and 57 us. Sorting 200 strings takes 7 % longer, whole
  programs 1 %.
- **Text encodings** (`classpath/gnu/java/io/decode`, `encode`,
  `ci/classpath.sh`, `ci/extra.py`): UTF-8, ASCII and ISO 8859-1, 2, 4 and 5
  have small classes of their own, all others come from `java.nio.charset`
  in `extra.zip`. Tables, names, aliases and what happens with wrong input
  are those of the JDK (`ci/encoding-test.sh`).
- **Time zones** (`java.util.HistoricTimeZone`, `gnu.java.util.ZoneFiles`,
  `ci/timezones.py`): the zones of the tz database with all changes since 1900
  are in `gnu/java/util/zones`. For dates of today a zone is a
  `SimpleTimeZone`; the history is only read for a date that needs it.
  `ci/TimeZones.java` makes the files with a JDK 8 that has the newest tz
  database, then `ci/zone-test.sh jdk` the expected results for
  `ci/ZoneTest.java`.
- **Serialization** (`ObjectOutputStream`, `ObjectInputStream`): the classes
  of GNU Classpath 0.92, those of 0.12 looked up the methods and fields of a
  class again for each object and left out constructors. The computed
  `serialVersionUID` is that of the JDK, so files can be exchanged with it.
  `ci/SerialTest.java` prints the same as the JDK. `SHA`, needed for the
  `serialVersionUID`, comes straight from the provider `Gnu`, which is built
  in: `java.security.Security` reads no `.security` files. Up to version 1.4.3
  the number of an interface without methods and the fields of `Locale` were
  others than those of the JDK. Java 17 still reads these files
  (`ci/Java17Streams.java` changes `ObjectStreamClass`): jEdit keeps its printer
  settings in the same file with both versions of Java.
- **Network** (`java-net`, `de.jamiga.io.Net`, `classpath/gnu/java/net`,
  `ci/net.py`): `Socket`, `ServerSocket`, `DatagramSocket`, `InetAddress`,
  `http:`, `ftp:` (passive mode) and `mailto:` URLs on top of `bsdsocket.library` (AmiTCP, Miami, Roadshow,
  AROSTCP). The library and its sockets belong to the process that opened
  them, so one process, started with the first socket, owns all sockets of a
  program. They do not block; the threads send it messages, and it waits for
  all of them in one `WaitSelect()`. Closing a socket, a timeout and Ctrl-C
  therefore end a waiting `accept()` or `read()`. Names are looked up by the
  thread that asks. Without a TCP/IP stack there is a `SocketException`; a
  program that does not use the network does not load any of this.
  When a program ends, the process closes what the program has left open.
  Missing: IPv6.
  `ci/NetTest.java` needs no connection to the outside and prints the same as
  the JDK. In FS-UAE set `bsdsocket_library = 1`: programs then use the
  network of the host, with Internet. (FS-UAE 3.1.66 sometimes loses a signal of
  its bsdsocket.library, and the program waits for good. `ci/fs-uae/Pulse`,
  which runs beside the tests, brings it back; its comment tells the cause.)
  vAmiga has no network, but the hard disk
  image contains AROSTCP (`Programs/Netzwerk`), with which NetTest,
  `examples/WebServer.java` and `examples/Holen.java` talk to each other over
  127.0.0.1.
- **`java.nio`** (`classpath/java/nio`, `classpath/gnu/java/nio`, `ci/nio.py`,
  `java-nio`): of GNU Classpath only the abstract classes of the channels and
  `java.nio.charset` are left.
  - Buffers: all bytes are in Java arrays, those of direct and mapped buffers,
    too: native code can use the arrays of the VM without a copy, so there is
    nothing to win with memory of its own. `ByteBufferImpl` is the only class
    for bytes; `asIntBuffer()` and its friends give views (`IntViewBufferImpl`
    ...). `ci/nio.py` makes the classes for the other six types from one
    template each.
  - `FileChannel.map()`: AmigaOS has no virtual memory, so the part of the file
    is read into memory, and for `READ_WRITE` what was changed is written back
    by `force()`, before the channel reads, writes or is closed, when no buffer
    is left, and when the program ends (`MappedRegion`). A map of a large file
    needs as much memory. Another program sees changes only after that.
  - `FileLock` uses `LockRecord()`. File systems that do not know it give every
    lock; within a program locks are always checked.
  - `Pipe` is a ring of 8 KB in Java, without the network. A `Selector` with
    pipes only does not need a TCP/IP stack either.
  - Socket channels use the network process (above). Timeout -1 means: do not
    wait. `NET_SELECT` gives the process a list of sockets, it answers when one
    of them is ready, or with 0 after a timeout, `NET_WAKE` (`wakeup()`, or a
    pipe of the same selector gets data) or when one of them is closed. A wakeup
    that comes before the `NET_SELECT` is remembered.
  - `Thread.interrupt()` closes the channel in which the thread waits, or wakes
    its selector (`Interrupts`).
  - `ci/NioTest.java` prints the same as the JDK. `NioTest single` runs in vamos,
    all of it in FS-UAE; `NioTest check` compares with the output of the JDK
    itself (in `examples.jar`), `check offline` without the network.
- **https** (`java-ssl`, `de.jamiga.ssl`, `gnu.java.net.protocol.https`):
  `https:` URLs with `HttpsURLConnection`, `SSLSocket`, `SSLSocketFactory`,
  `SSLContext` and own `X509TrustManager`s. `javassl.library` contains a part
  of BearSSL 0.6 (`java-ssl/bearssl`), a TLS 1.2 client with ECDHE or RSA and
  ChaCha20-Poly1305 or AES, and the protocol of TLS 1.3 from picotls
  (`java-ssl/picotls`, `tls13.c`). It knows nothing about sockets: bytes go in
  and out (`tls.h`). Java does the rest, and none of it is loaded without
  https.
  - *Versions:* the first message offers TLS 1.3 and 1.2 at once. The answer
    of the server decides if picotls goes on or BearSSL, so nothing is sent
    twice. An answer with TLS 1.2 from a server that knows TLS 1.3 ends the
    connection, as somebody must have changed the message (RFC 8446, 4.1.3).
    TLS 1.3 has X25519, P-256 and P-384 (the last only in a second try, as
    with TLS 1.2), signatures with ECDSA and RSA-PSS, and further
    connections with a ticket of the server.
    `-Dhttps.protocols=TLSv1.2` or `TLSv1.3` chooses one, and
    `SSLSocket.setEnabledProtocols()` does the same.
  - *Speed:* the arithmetic for curves and RSA (`m68k/bignum68k.S`, `curves.c`)
    and the checksums Poly1305 and GHASH (`m68k/cipher68k.S`) are JAmiga's own,
    in assembler for the 68000 and the 68020, chosen at run time. An A1200
    (14 MHz) needs 0.9 s for X25519, 0.45 s to check a signature with RSA
    2048, 1.7 s with RSA 4096, 1.3 s with P-256 and 3.2 s with P-384; an A500
    10, 7, 26, 13 and 37 s. 16 KB with ChaCha20-Poly1305 take 0.25 and
    2.9 s. What a connection costs therefore depends on the certificates of
    the server: 6 to 13 s on an A1200, plus 3 s for the first one of a
    program. To save time the own key is made before the connection is
    opened, the certificates are checked after the handshake (but before a
    single byte of the program goes in or out), authorities that were
    checked once are remembered as long as the library is in memory,
    a further connection to the same server goes on with the old session,
    and `HttpsURLConnection` keeps up to three connections open for the next
    request (30 s; property `http.keepAlive`).
    TLS 1.3 takes as long as TLS 1.2 for the first connection (4 to 6 s on
    an A1200 and 39 s on an A500 with a server in the same network and a short
    chain of certificates), and as long for the data. Only a further
    connection to the same server is slower, since it needs new keys: 1.6
    instead of 0.45 s on an A1200, 17 instead of 1.8 s on an A500.
    `-Dhttps.protocols=TLSv1.2` helps there.
  - *Certificates:* signatures, dates, `CA` flags, key usage, RSA from 2048
    bits on, no SHA-1. `HttpsURLConnection` also checks the name (only
    `subjectAltName`), `SSLSocket` does not, as in the JDK. The roots are
    the list of Mozilla: `ci/cacerts.py` takes only names and keys from the
    package `certifi` (`ci/fetch-classpath.sh`) into 16 small files in
    `extra.zip`. The property `de.jamiga.ssl.roots` names a file (PEM or DER)
    with more of them. If the clock of the Amiga is not set, there is a clear
    message.
  - *Random numbers:* `random.c` collects the time of events (E-clock), the
    state of the system and of memory, and keeps a seed in
    `SYS:Prefs/JAmiga/random.seed` for the next time.
  - *Different from the JDK:* a redirection from `http:` to `https:` is
    followed, since most servers today have no other answer.
    `https.proxyHost` and `https.proxyPort` work as usual (`CONNECT`).
    `javax.net.ssl.trustStore` (with `trustStoreType` and
    `trustStorePassword`) names a `KeyStore` file whose certificates replace
    the usual roots, and `TrustManagerFactory` takes a `KeyStore`.
  - *Missing:* `SSLServerSocket`, certificates of the client, revocation
    lists.
  - *Tests:* `ci/tls-test.sh` (this computer) and `ci/ssl-test.sh` (FS-UAE,
    `ci/SslTest.java`) talk to the good and bad servers of
    `ci/tlsserver.py`; `ci/tls-test.sh math` compares the assembler routines
    in vamos.
- **Sound** (`java-sound`, `de.jamiga.sound`, `ci/extra.py`):
  `javax.sound.sampled` with `Clip` and `SourceDataLine`, their events and the
  controls Master Gain, Volume, Mute, Pan and Balance, and
  `java.applet.AudioClip`. Reads WAV, AU, AIFF, AIFF-C and 8SVX, writes WAV,
  AU and AIFF, converts between PCM (8 to 32 bits), u-law and A-law, mono and
  stereo, and sample rates. All of it is in `extra.zip` and
  `javasound.library`, so other programs do not load it.
  There is no mixing: a process of its own (`soundserver.c`, priority 10) owns
  the `audio.device`, and the hardware plays each sound with its own rate and
  volume, which costs nearly no time on a 68000 either. It plays 8 bits and at
  most 28 kHz; the samples are brought to that when a clip is opened or a
  stream is written, and rates above are halved. They stay in any memory, only
  two buffers of a tenth of a second for each sound that plays are in chip
  RAM. A mono sound takes a left and a right channel while there are enough.
  If there are more sounds than channels, the oldest one goes on unheard
  (streams and endless loops last) and gets a channel back when one is free.
  All running Java programs share the process; it forgets the sounds of a VM
  that ends (`JNI_OnUnload`, called by `src/libs.c`).
  On MorphOS and AmigaOS 4 the process uses `ahi.device` instead: the
  `audio.device` of MorphOS leaves a gap of 7 to 47 ms after each buffer, and
  AmigaOS 4 has none (`SoundFine()` knows it by its `petunia.library`). It
  gets 16 bit stereo samples with the volume in them, and AHI mixes, so no
  sound goes unheard. Unit 0 must be set in the AHI preferences; a new
  AmigaOS 4 has no mode there and the volume off.
  There the voices keep all 16 bits (`Voice.low`) and up to 48 kHz, and the
  synthesizer has a finer way to mix (`SynthRenderFine()`): 8 bits are a
  noise that the Paula hides better.
  **Recording** (`java-sound/de_jamiga_sound_Recorder.c`, `AmigaRecorder`):
  a `TargetDataLine` reads a sampler at the parallel port, 8 bits and one
  channel (of a stereo sampler the left one). A timer of the CIA B gives the
  rate. Its interrupt has a vector of its own before that of Exec, because
  the way through `cia.resource` alone takes all the time of a 68000 at 4000
  samples a second; the other interrupts of the CIA are handed on. `open()`
  measures how long the interrupt takes and chooses a rate that leaves about
  half of the processor: about 8000 Hz on an A500, 22050 Hz on an A1200. Other
  rates and formats are made of that. Nothing tells if there is a sampler.
  MorphOS and AmigaOS 4 have no line to record with: that would need AHI.
  Test: `SoundTest record`, with or without a sampler. The sampler of FS-UAE
  3 is empty; to hear a tone let `sampler_getsample()` in `od-fs/stubs.cpp`
  return one and set `win32_samplersoundcard` to 0. FS-UAE 5 records from the
  host. Example: `examples/Tonaufnahme.java`.
  Missing: MP3
  (a decoder as a plug-in is found through `META-INF/services`, but too slow
  for these processors).
  `ci/SoundTest.java files` prints the same as the JDK; `ci/sound-test.sh`
  plays in FS-UAE and looks at a recording (`ci/soundcheck.py`: pitch, volume,
  sides, gaps). Examples: `examples/Klavier.java`, `examples/Abspielen.java`.
  The AROS math libraries are wrong on a 68000: there Master Gain does
  nothing, use Volume.
- **MIDI** (`java-sound/synth.c`, `synthbank.c`, `de.jamiga.sound.Midi*`):
  `javax.sound.midi` with a synthesizer, a sequencer and a reader for `.mid`
  and `.rmi`. The synthesizer has the 128 instruments of General MIDI and its
  drums. Their sounds are not recordings: `synthbank.c` calculates them from
  small tables when a piece needs them, and keeps them until it is closed.
  Unlike other sounds, all notes are mixed in software into one stream for
  the `audio.device`. When it is opened it measures how fast the machine is,
  and chooses the rate and the number of notes at a time (6 to 32) so that
  they take no more than about half of the processor: an A500 gets 8000 Hz
  mono and about 7 notes, an A1200 stereo and about 25. The properties
  `de.jamiga.midi.rate` and `de.jamiga.midi.voices` set them. If there are
  too many notes, the least important one ends.
  The clock of the sequencer is the sound itself (`MidiEngine`): it renders up
  to three quarters of a second ahead, in a thread that goes before the other
  Java threads (`Synth.urgent()`), while
  notes that a program sends itself are heard after about a tenth of a
  second. Listeners and receivers of a program get a message when it is
  heard. After `start()` the sounds are calculated first, up to 3 seconds on
  an A1200 and 14 on an A500; until then the position does not move.
  Recording: the sequencer puts what its receiver gets into the tracks that
  are enabled for it. It goes on after the end of the sequence (an empty one
  does, too, other than with the JDK) by the clock of the machine.
  Missing: loading of sound banks (SF2, DLS), reverb and chorus.
  Tests of the synthesizer and the sequencer: `ci/synthtest.c` tests the
  sounds on the machine that builds,
  `ci/MidiTest.java` the rest: `read` and `order` print the same as the JDK,
  `check` tests the timing, `tones` is for `ci/soundcheck.py --midi`, `time`
  measures. Example: `examples/MidiSpieler.java`; `ci/music.py` wrote its
  pieces.
- **MIDI interface** (`java-sound/de_jamiga_sound_MidiPort.c`, `MidiPort`,
  `MidiInput`, `MidiOutput`): two devices, "Serial MIDI In" and "Serial MIDI
  Out", at 31250 baud. On classic Amigas they use the serial port of the
  Paula directly (`misc.resource`, interrupts RBF and TBE), so they need no
  `serial.device` (the ROM of AROS has none), and each byte gets the time of
  the E clock when it arrives. A thread cuts the bytes into messages and
  hands on how old they are, so a recording does not depend on how busy the
  machine is. MorphOS and AmigaOS 4 have no Paula: there, or if the property
  `de.jamiga.midi.device` names one (`de.jamiga.midi.unit` for the unit), they
  use a device like `serial.device`. That way is not tested yet.
  Test without an instrument: connect the output with the input. FS-UAE does
  it with `ci/midiloop.py`; `MidiTest port` sends and checks what comes back, `MidiTest record`
  checks the recording, `MidiTest monitor <s>` prints what comes in. vAmiga
  from 4.5 on can also connect the serial port with the MIDI of the Mac.
  Its "Loopback" cable does not work for this (5.1, and the sources of 7.0b1):
  `UART::serviceTxdEvent()` leaves TXD low after the stop bit, so the receiver
  gets zeros without an end and misses the next start bit. With the line high
  there, all of `MidiTest port` is OK in the core of vAmiga. A line that is
  held low can also come from an interface without power: `Receive()` drops
  zeros without a stop bit, else they were notes that kept a fast thread busy.
  Example: `examples/MidiAufnahme.java`.
  Missing: CAMD, so no USB interfaces.
- **Fonts** (`Face`): the names and sizes of Java are mapped to the bitmap
  fonts in `FONTS:`, bold and italic are made from the plain ones. Up to 13
  points the font of the Workbench is used.
- **Mouse pointers and wheel** (`IntuiCursor`, `IntuiWindowPeer`): all
  predefined pointers and own ones; the wheel comes as raw keys 0x7A and
  0x7B, as NewMouse and others send it.
- **Package names:** JAmiga's own classes are in `de.jamiga.*`. Up to release
  0.0.8 they were in `org.jamiga.*`; programs that use them directly must
  change their imports and be compiled again.
- **Swing** (`ci/swing.py`, `classpath/de/jamiga/swing`): javax.swing of
  GNU Classpath 0.92, the last one written for Java 1.4, on top of the AWT
  of 0.12, with a look and feel of its own that uses the colours and
  borders of the Workbench. All drawing of one repaint is collected
  (`Recorder`, `DrawList`) and done by `jamiga/jamint/drawlist.c` in one
  go, so there is no second buffer. Its classes are in `swing.zip`: a
  program without Swing does not open that file. Labels, buttons and tooltips know the simple tags (`HtmlText`).
  The section "speed" at the end of `ci/swing.py` takes out work that costs
  too much on a 68020 (key bindings, repaint regions, sizes).
  Needs about 4 MB of fast RAM, better 6. Try it with
  `examples/Adressen.java`.
  `MenuPreparation` makes, lays out and paints a small hidden menu in short
  steps after the first window with a menu bar is painted, so that the first
  real menu does not have to wait for classes, key bindings and the JIT.
  `JFrame` and `JDialog`: when `pack()` makes the window larger than the
  screen and the content cannot shrink, `JRootPane` puts it into a scroll
  pane. A window with a size set by the program is only limited to the screen.
- **XML, preferences and other packages** (`ci/extra.py`, `extra.zip`): the VM
  opens `extra.zip` only for names that begin as listed in `src/jnienv.c`
  (`extraNames`), so programs without these packages start as fast as before
  and need no memory for it. In it:
  - *XML* (`javax.xml`, `org.xml.sax`, `org.w3c.dom`): the parser AElfred2 and
    the DOM of GNU Classpath 0.92, with corrections. `de.jamiga.xml` builds the
    tree and writes it. XPath 1.0 (`de.jamiga.xpath`) and XSLT 1.0
    (`de.jamiga.xslt`, with `exsl:node-set`) are JAmiga's own. DTDs are used
    for entities and default values; validation, schemas and `javax.xml.stream`
    are missing. `javax.xml.xpath` is there although it came with Java 5.
  - *`java.util.prefs`* (`de.jamiga.prefs`): each tree is one text file in
    `SYS:Prefs/JAmiga` (`user.home`), written by `flush()` and at the end of
    the program.
  - *`java.beans`* with `XMLEncoder` and `XMLDecoder`, *`java.sql`* and
    `javax.sql` (the interfaces; a program brings its driver),
    *`java.util.logging`* with all handlers, `java.text.Collator` (a dictionary
    order for all languages with Latin letters) and `java.nio.charset`.

  Tests with the same output as the JDK: `ci/XmlTest.java`,
  `ci/PrefsTest.java`, `ci/ExtraTest.java`. `XmlTest time <file>` measures.
  Tried with JDOM 1.0, log4j 1.2.8 and the database HSQLDB 1.7.3 (which also
  showed what was wrong with the calendar of 0.12, now that of 0.92, and with
  `RandomAccessFile` on new files).
  Not included: CORBA.
- **Printing** (`java.awt.print`, `javax.print`, `Toolkit.getPrintJob`; the
  code is `classpath/de/jamiga/print`, in `extra.zip`, and `java-print`, the
  `javaprint.library`). The attributes and most classes of `javax.print` are
  those of Classpath 0.92.
  - *Pages:* a program draws with `PageGraphics`, which sends shapes, text and
    pictures in the coordinates of the paper to an `Output`: `PdfFile`,
    `PostScriptFile`, `Raster` (dots, in bands of up to 64 rows) or
    `Recording`, which keeps them to draw them again for each band. When a page
    is too much to keep, the program draws it once for each band.
  - *Fonts:* those of the Amiga have too few pixels. `fonts/` has the outlines
    of the Liberation fonts (made by `ci/printfonts.py`), as wide as Helvetica,
    Times and Courier, which PDF and PostScript files name. `TextLayout`,
    `GlyphVector` and `getStringBounds` get these widths through `PaperContext`.
    The same outlines are used on the screen when a `Graphics2D` is scaled or
    turned, for example in a print preview.
  - *Components:* `print()` draws controls as pictures. Texts of a component
    keep the width that they have on the screen (`PaperGraphics`).
  - *Printers:* unit 0 to 9 of `printer.device`, named after
    `ENV:Sys/printer.prefs` and so on. A driver with "PostScript" in its name:
    our PostScript goes directly to the device of its port, as `printer.device`
    would write commands of the driver around it. Others get dots: since
    version 44 with `PRD_DUMPRPORTTAGS` and a hook that asks for the rows (all
    24 bits of the colours), before that as strips of a bitmap with 256 colours,
    dithered. Text files (`javax.print`) are sent as text. Size, position and
    direction are ours, so these settings of the Preferences are switched off
    while we print; density, colour and dithering are those of the
    Preferences.
  - *Files:* the print dialog offers a PDF or PostScript file for every program,
    `StreamPrintServiceFactory` knows both, and `-Dde.jamiga.print.file=<file>`
    sends everything there. `-Dde.jamiga.print=bitmap` treats a PostScript
    printer like others, `strips` does it as for old versions.
  - *Tests:* `ci/PrintTest.java` prints the same as the JDK up to the line `OWN`
    and then checks our own part; it needs no printer. Tried in FS-UAE with
    `printer.device` and the driver PostScript of AROS, each way of printing;
    never with a real printer yet. The driver of AROS cannot join strips.
- **Drag and drop** (`java.awt.dnd`, `TransferHandler`; `ci/dnd.py` puts it into
  Classpath): the classes of Classpath 0.12 were empty shells.
  - *The engine* is `IntuiDrag`. A drag begins with `DragSource.startDrag()`.
    From then on the events of the mouse go to it and no longer to the
    component, and `IntuiWindowPeer` asks Intuition which window lies under the
    pointer (`Window.windowAt()`), as the window with the pressed button gets
    all of its messages. Source and target must be in the same program.
  - *Icons:* a window that has a `DropTarget` somewhere becomes an AppWindow
    (`nativeAcceptIcons` in `jamint.library`). Workbench tells about the icons
    only when they are dropped, so `dragEnter`, `dragOver` and `drop` come at
    once. The program gets them as `javaFileListFlavor`, and the action is always
    `ACTION_COPY`. A program without a
    `DropTarget` does not open `workbench.library`. Programs with a screen of
    their own get no icons.
  - *Swing:* `de.jamiga.swing.Transfers` has what the look and feel of the JDK
    gives to lists, tables, trees, texts, the file chooser and the colour
    chooser. As in Java 1.4 the selection shows where the drop goes, and comes
    back when nothing is dropped. `JList`, `JTable` and `JTree` had errors in
    their selections that this showed, and no `CaretListener` was ever called.
  - *Missing:* dragging out of Java, to the Workbench or to another Java
    program. The Workbench has no way for the first. `isDragImageSupported()`
    is false, the pointer shows the action.
  - *Tests:* `ci/DndTest.java`, run by `ci/dnd-test.sh` with `tools/MouseRun.c`
    at the mouse. `DndTest mouse` uses `java.awt.Robot`, also on a JDK. Try it with
    `examples/Ziehen.java`.
- **BufferStrategy** (`java.awt.image`; `ci/buffers.py` puts it into Classpath):
  `createBufferStrategy()` of `Canvas` and `Window` gives one buffer in chip
  memory, a bitmap that the blitter copies to the window in `show()`.
  - More than two buffers are accepted, but only one is made. Page flipping
    is not there: asking for it throws an `AWTException`, as the
    documentation of Java allows. The capabilities say so.
  - The buffer of a window has no room for the borders, which Intuition draws;
    points still count from the corner of the window, as in the JDK.
  - `setIgnoreRepaint(true)` is honoured: when Intuition asks for a new
    picture, the buffer is shown again. `repaint()` of the program itself still
    calls `paint()`, as in the JDK.
  - `VolatileImage` is the same bitmap and never lost.
    `setFullScreenWindow()` makes the window as large as the screen, there is no
    exclusive mode and no change of the display mode.
  - Transparent pictures are drawn into bitplanes by the CPU
    (`MaskPlanes()` in `de_jamiga_int_BitMap.c`, a hook for
    `DoHookClipRects()`). With the blitter, an A1200 in vAmiga 5.1 with the
    AROS ROM showed strips beside them up to the next word boundary, even out of
    the window; the cause was not found, FS-UAE never shows it, and `BlitTest`
    (`tools/BlitTest.c`), which tries all ways of the blitter, finds no error
    there. On a graphics card with up to 256 colours `BltMaskBitMapRastPort()`
    draws them.
- **Robot** (`java.awt.Robot`, `de.jamiga.intuition.Input`): moves the mouse and
  presses keys with `IND_WRITEEVENT` of `input.device`, so every program on the
  Amiga sees them, not only Java. `MapANSI()` finds the keys in the keymap of
  the user.
  - AmigaOS 4.1 keeps the press of the right button back until the next event,
    so there a motion by nothing follows it.
  - `getPixelColor()` and `createScreenCapture()` read the screen that the Java
    windows are on, through `ReadPixelLine8()`, or in true colour through
    `cybergraphics.library` or `Picasso96API.library`.
  - `waitForIdle()` waits for `input.device`, for the messages of the windows
    and then for the event queue.
  - *Tests:* `ci/RobotTest.java`, run by `ci/gui-test.sh`. It needs a mouse at
    port 1. Try both with `examples/Baelle.java` and
    `examples/Geisterhand.java`.
- **Keys** (`keyDown()`, `keyUp()` in `IntuiWindowPeer`): the windows ask for
  `IDCMP_RAWKEY` only, as `IDCMP_VANILLAKEY` does not tell when a key goes up.
  `nativeWaitIntuiMsg()` finds the characters with `MapRawKey()`, once with
  shift, alt and the others and once without: the second names the key
  (`VK_1` for `!` too). Shift, Ctrl, Alt, Amiga (`VK_META`) and Caps Lock have
  events of their own; Caps Lock comes and goes at once.
  - A key that is held gives `KEY_PRESSED` and `KEY_TYPED` again and again, and
    `KEY_RELEASED` once. A repeat is left out while the program has not handled
    the one before it, or a slow program would go on after the key is up.
  - A window that loses the focus releases all its keys, and gets no release
    without its press. (With the JDK such a key stays down.)
  - In windows of Swing, a key that gives another character with Alt (`@`, `{`)
    is named after that one, or has no code: otherwise typing it would open a
    menu.
  - *Tests:* `keys()` in `ci/RobotTest.java`; `examples/Klavier.java` plays an
    organ as long as keys are held, several at a time too.
- **javax.naming and LDAP** (`classpath/javax/naming`, `classpath/de/jamiga/ldap`,
  in `extra.zip`): programs ask for `com.sun.jndi.ldap.LdapCtxFactory` as with
  the JDK. Names, attributes, `InitialContext` and `NamingManager` are JAmiga's
  own where Classpath 0.92 differed from the JDK. The provider speaks LDAP 3
  (and 2, if a server knows only that):
  - *There is:* searching and changing, `ldap:` and `ldaps:` URLs, also as
    names, login with name and password, StartTLS, controls, referrals
    (`ignore`, `follow`, `throw`), Java objects in a directory (serialized or
    as a `Reference`) and reading the schema.
  - *No thread reads* the answers, as each costs a stack: one of the threads
    that wait reads for all of them. Contexts that came from the same one share
    a connection, which is opened again when it is lost. After StartTLS it is
    not: the password would go over the net for all to see. `reconnect()` does
    it on request.
  - *Missing:* SASL (also DIGEST-MD5; JAmiga has no JAAS), messages from the
    server about changes (`EventDirContext`), changing the schema, a pool of
    connections, and servers found by DNS. Classes are never loaded from where
    an entry says they are (`javaCodebase`).
  - *Careful with servers of others:* as in Java 1.4 serialized objects are read
    by `lookup()`. `-Dcom.sun.jndi.ldap.object.trustSerialData=false` turns that
    off.
  - *Times* of the example `LdapSuche` (FS-UAE at real speed, server on the same
    PC), from the connection to the last line: one entry 3.6 s on an A1200 and
    14 s on an A500, 50 entries 4.5 s and 17 s, with `ldaps:` one entry 8.5 s and
    49 s. Nearly all of the first number is loading classes.

  `ci/ldap-test.sh` runs `ci/NamingTest.java` and `ci/LdapTest.java` in FS-UAE
  against two OpenLDAP servers on the PC (`ci/ldapserver.py`, needs `slapd`) and
  compares with the output of JDK 8. `NamingTest 20000` tries that many random
  names. `examples/AdressServer.java` is a small server for the Amiga itself.
- **Remote calls** (`java.rmi`; `classpath/de/jamiga/rmi`, in `extra.zip`):
  JAmiga's own, nothing of GNU Classpath's RMI. It speaks the JRMP protocol of the
  JDK (tested with 8 and 21, in both directions), with registry, distributed
  garbage collection, `java.rmi.activation`, `javax.rmi.PortableRemoteObject`
  (JRMP only) and `rmi:` names for `javax.naming`.
  - *Stubs* are dynamic proxies as since Java 5, so `rmic` is not needed. A class
    `X_Stub` is used if there is one; a partner with Java 1.4 or older needs
    them. The command `rmic` (`tools/rmi.c`, `Rmic`) writes the class files
    itself, without a compiler, only for the protocol 1.2 (no skeletons). So
    the VM now keeps the `throws` clauses of methods (`Method.getExceptionTypes()`).
  - *Few calls of the TCP/IP stack:* each costs 3 to 8 ms, so a message is
    collected and goes out in one piece. Connections stay open for the next call.
  - *The addresses in stubs:* an Amiga often does not know its own name, or its
    stack names an address that is not its own (AROSTCP without a network card).
    So an address counts only if a socket can be bound to it. Then comes the
    one of the network interface, then the one through which the partner came.
    `-Djava.rmi.server.hostname=` overrides this.
  - *Memory:* a program with a window and RMI takes about 4 MB (`Plauderei`), one
    without a window 3 MB. Each thread costs about 90 KB, so those that only wait
    ask for a smaller stack (`Thread(group, target, name, stackSize)`, 32 KB
    to 1 MB, is now obeyed). A thread that cannot start for lack of memory is
    now an `OutOfMemoryError`, after a garbage collection; before it could vanish
    without a word.
  - *`rmid`* starts a VM for each group with `Runtime.exec()`, in the same
    computer and memory: it needs about 16 MB. It keeps its state in
    `log/Registered`. Only programs on the same computer may register something.
  - *Missing:* tunneling through HTTP, and `Naming` with SSL needs factories of
    the program. Classes come from the `codebase` of the partner only when
    there is a security manager, as with the JDK. As in Java 1.4 there is no
    filter for the objects that arrive: do not open a server to the Internet.
  - *Times* (FS-UAE at real speed, A1200, server and client in one VM): the first
    call 840 ms, a call without or with an `int` or a string 35 to 53 ms, with a small
    object there and back 300 ms, 20000 bytes 340 ms.

  `ci/rmi-test.sh` runs `ci/RmiTest.java` in FS-UAE alone, with the JDK as server
  and as client, and `ci/ActivationTest.java` with `rmid`; `ci/rmic-test.sh` lets
  the JDK check the stubs. `RmiTest check` compares with the JDK's output (in
  `examples.jar`), `RmiTest time [host]` measures. Example:
  `examples/Plauderei.java`.
- **Regular expressions** (`classpath/java/util/regex`): JAmiga's own. Those of
  GNU Classpath 0.12 (`gnu.regexp`) do not know `(?i)`, `\p{L}`, `\x41`,
  `\Q...\E`, look-behind, possessive quantifiers or `[a-z&&[^b]]`. `Pattern`
  translates an expression into an `int[]` of instructions, `Matcher.run()`
  carries them out in one loop, with its own stack for the other ways to try:
  a long text does not overflow the stack of the thread. Differences from
  Java: `CANON_EQ` has no effect, `(?<=x+)` is allowed, and groups inside of
  `(?!...)` are never set. As in Java 1.4 (not 8), `split("")` gives an empty
  first part. `ci/RegexTest.java` prints the same as JDK 8;
  `RegexTest time 1000` measures.
- **Events of Java 1.0:** programs that override `handleEvent()`, `action()`,
  `keyDown()` or `mouseDown()` get them again, also from their menus; an event
  that a component does not handle goes to its parent. `ci/OldEventTest.java`
  (FS-UAE) gives the same answers with the JDK.
- **Packages:** `Package` objects with the attributes of the manifest, and
  `java.class.path` (`de.jamiga.io.ClassPathPackages`). `ci/packagetest` must
  print the same as with the JDK.
- **Programs with their own class loader** (editors with plugins): a class keeps
  the loader that made it and finds its neighbours through it. `ci/loader-test.sh`
  must print the same as with the JDK, with and without the JIT.
- **Languages** (`src/language.c`, `classpath/gnu/java/locale`, `ci/i18n.py`):
  `java` takes `user.language` and `user.region` from the first language and
  the country of `locale.library`; the variable `Language` (names as in
  `LOCALE:Languages`, or codes such as `pl_PL`) and `-Duser.language` go first.
  Months, formats and currencies are in small files, one for each language
  (`data/<language>` in `classes.zip`, 2 KB each), the names of languages and
  countries in `extra.zip`. `ci/locales.py` makes them from the JSON files of
  the Unicode CLDR. `LocaleData` reads only the language that is asked for,
  instead of the many `ResourceBundle` classes of Classpath; `java.text`'s
  `DecimalFormat`, `SimpleDateFormat` and their symbols and `java.util.Currency`
  are own classes. `DictionaryCollator` knows the extra letters of each
  language. The library itself never uses `toLowerCase()` without a `Locale`:
  in Turkish, "TITLE" would not become "title". Test: `ci/LocaleTest.java`.
  - **Texts of the library** (Swing's dialogs, the dialogs for printing):
    `de.jamiga.io.Words` with the files `de/jamiga/io/words/<language>`,
    `English=translation`.
  - **Texts of the examples:** `examples/texte/<language>.properties`, all
    programs together, in UTF-8. `ci/texte.py` makes a bundle for each program
    and language from them and stops if a text is missing or left over. A
    new text needs a line in all ten files. A new language is a new file (and
    one for `Words`); nothing else has to be changed. Only the German texts
    were checked by a native speaker.
  - **Letters:** windows and the Shell show ISO 8859-1. `de.jamiga.io.Latin`
    maps other Latin letters to the plain ones (ł to l); the rest is "?".
- **HTML in Swing** (`ci/html.py`): `javax.swing.text.html` and the views for
  styled text come from GNU Classpath 0.98, where they are nearly complete;
  the script makes Java 1.4 of them again and repairs what was missing
  (images, links, anchors, titles, the old attributes for colours and
  fonts, list numbers). `JEditorPane.setPage()` loads in a thread and shows
  the page when it is complete. The parser is JAmiga's own (`HtmlParser`),
  because the one of Classpath sets up a whole DTD first; `HtmlFonts` keeps
  the fonts and their metrics. Not there: JavaScript, image maps, answers
  to POST forms, floating images; `a:hover` and `a:visited` have no effect.
  Try it with `examples/Browser.java`; `ci/HtmlTest.java` checks it in FS-UAE.
- **Clipboard** (`IntuiClipboard`, `Clip`): text goes to unit 0 of
  clipboard.device as IFF FTXT, everything else stays inside of the
  program. Text fields know right Amiga or Ctrl with X, C, V and A.
- **Tests for both:** `ci/imgtest.py` (decoders on the host, against
  Pillow, with damaged files), `ci/ImageClassTest.java` (same output as the
  JDK), `ci/ImageTest.java` (draws and reads back, in FS-UAE),
  `ci/AnimTest.java` (animated GIFs, in FS-UAE);
  `ci/KeyTest.java` types into text fields of Swing and opens windows larger
  than the screen;
  `ci/TreeTableTest.java` has a tree in a table (as the options of NetBeans),
  cell editors of the program and the directions of the scroll bars, same
  output as with the JDK;
  `examples/Bilder.java` to try them.
- **AmigaOS 4 and MorphOS:** a first native version builds, see
  [The native versions](#the-native-versions-for-powerpc). `ci/build.sh
  ppc-amigaos` with the old Makefiles does not work any more.
- The build prints about 650 warnings, mostly signedness of string
  pointers and the `saveds` attribute; they are harmless but worth
  cleaning up.
