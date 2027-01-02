# Roadmap

As of December 2026; the newest release is 1.4.2. The steps come one after
the other. There are no dates, and points marked **open** are not decided.

| Step | Result | Runs on |
| --- | --- | --- |
| 1 | Releases 0.0.15 to 0.0.18 (done) | classic Amiga, MorphOS, AmigaOS 4.1 (68k version) |
| 2 | **JAmiga 1.4** (done, release 1.4.0): Java 1.4 is finished | the same three (68k version) |
| 3 | Native PPC version with its own JIT (done, release 1.4.1) | MorphOS, AmigaOS 4.1 |
| 4 | Java 17, later 21, with the class library of OpenJDK | PowerPC first, then fast 68k Amigas |

## 1. Releases 0.0.15 to 0.0.18 (done)

0.0.15:

- Larger programs: jEdit, Jext, FreeMind, GanttProject and ImageJ.
- The corrections found with NetBeans 3.5.1, among them `Runtime.exec()` and
  a rare error in the VM's method cache. NetBeans itself is not part of the
  release.
- The faults found in testing on 28 December 2026: the menus of Jext, an empty
  dialog in the address book example and messages from jEdit.

0.0.16:

- The first four points of JAmiga 1.4 below are done with it: `java.nio` and
  `javax.imageio` are new, regular expressions and weak references came with
  0.0.15.
- Fast floating point, https with TLS 1.3, animated GIFs, recording from a MIDI
  interface and from a sampler.
- A script that lets the Amiga download NetBeans 3.5.1 itself.

0.0.17:

- `javax.crypto` with `KeyStore`, RMI and LDAP, points 5 and 7 of JAmiga 1.4.
- Corrections for MorphOS: 0.0.16 drew windows with pictures incompletely
  there, and compared `long` values wrongly now and then.

0.0.18:

- Printing, drag and drop, line numbers, `java -ea`, `Robot`,
  `BufferStrategy` and more languages, points 6 and 8 of JAmiga 1.4.
- True-colour pictures, Workbench icons, and key events as with the JDK.
- The web server Tomcat 5.0.30 as an archive of its own.

## 2. JAmiga 1.4 (done)

Released as 1.4.0 on 31 December 2026.

The version number then says which Java it is. JAmiga 1.4 is one 68k version,
tested on all three systems: classic Amiga, MorphOS and AmigaOS 4.1. It must
still run on Amigas without an accelerator.

A comparison with the public classes of Java 1.4 on 28 December 2026 found
2253 of 2542 classes (CORBA not counted). On 30 December, with points 1 to 8
done, it found 2452. Of the 90 that are missing, 50 belong to what JAmiga
leaves out (see below), and programs hardly need the other 40. In the classes
that exist, 42 of about 23500 methods and fields are missing.

1. **Regular expressions:** done, `java.util.regex` is JAmiga's own now (see
   [BUILDING.md](BUILDING.md)).
2. **Weak references:** done, the garbage collector knows weak, soft and
   phantom references (see [BUILDING.md](BUILDING.md)).
3. **`java.nio`:** done, with `Selector`, `ServerSocketChannel`, `Pipe` and
   `FileChannel.map` nothing of Java 1.4 is missing there (see
   [BUILDING.md](BUILDING.md)).
4. **`javax.imageio`:** done: readers for PNG, JPEG, GIF, BMP and IFF ILBM,
   writers for PNG, JPEG and BMP, streams, registry and metadata (see
   [BUILDING.md](BUILDING.md)).
5. **`javax.crypto`** and **`KeyStore`:** done, with all algorithms that Sun's
   Java 1.4 had, and the formats JKS, JCEKS and PKCS #12 (see
   [BUILDING.md](BUILDING.md)).
6. **Printing** (`java.awt.print`, `javax.print`): done, on the printer of the
   Preferences and into PDF and PostScript files. **Drag and drop**
   (`java.awt.dnd` and Swing): done, also for icons of the Workbench (see
   [BUILDING.md](BUILDING.md)).
7. **RMI** (`java.rmi`) and **LDAP** (`javax.naming.ldap`): done, RMI also
   works together with a JDK on a PC (see [BUILDING.md](BUILDING.md)).
8. **Smaller gaps:** line numbers in stack traces and `java -ea` are done (see
   [BUILDING.md](BUILDING.md)), and so are `Robot`, `BufferStrategy` and more
   languages than English and German.

Tests against the JDK on 30 December 2026 showed more gaps. They were closed
in one round after release 0.0.18, and with it the version is called 1.4
(decided on 30 December 2026; see [BUILDING.md](BUILDING.md)):

9. **Text encodings:** done, `String.getBytes()`, `InputStreamReader`,
   `OutputStreamWriter`, the XML parser and `-Dfile.encoding` know the same 55
   encodings as `java.nio.charset`.
10. **Threads:** done, `yield()`, `stop()`, `suspend()` and `resume()` work.
    `setPriority()` is only remembered, as with the JDK on Linux: real
    priorities made programs such as NetBeans much slower.
11. **Reflection:** done, `getDeclaredClasses()`, `getClasses()`,
    `getDeclaringClass()` and the modifiers of inner classes.
12. **`ArrayStoreException`:** done. Storing an object in an array takes about
    a third longer, whole programs about 1 %.
13. **Small things:** done: `ftp:` and `mailto:` URLs, the `Class-Path` line of
    a JAR's manifest, messages of the exceptions for arrays and casts, and all
    time zones with their history.

Not planned for 1.4: partly transparent areas, smooth edges and clips that are
not rectangles in `Graphics2D`, `SSLServerSocket` and certificates of the
client, and the security checks for programs of others (the default
`SecurityManager` allows everything).

JAmiga 1.4 leaves out CORBA, JAAS and JGSS, which programs on an Amiga hardly
need (decided on 29 December 2026).

True-colour pictures on MorphOS, AmigaOS 4.1 and graphics cards are done, too
(see [BUILDING.md](BUILDING.md)).

## 3. Native PPC version (done)

Released as 1.4.1 on 31 December 2026. Release 1.4.2 corrects the garbage
collector on MorphOS, which did not see the registers and stacks of waiting
threads. Corrections for Java 1.4 are made on the branch `1.4`.

A native version for MorphOS and AmigaOS 4.1, with a JIT compiler that
produces PPC code. Up to release 1.4.0 JAmiga ran there through the 68k
emulation of both systems.

- **Done:** the native version and its JIT compiler. The test run and larger
  programs, NetBeans among them, work on both systems in QEMU.
- **Done:** the packages for AmigaOS 4.1 and MorphOS.
- **Not done yet:** a test on real PowerPC machines.

**Decided:** no fork. Everything stays in this repository on `main`, divided
into folders: `m68k/` for the JIT and the assembler of the 68k, `ppc/` for the
same of the PowerPC, everything else for both. So a correction helps every
version at once. The packages for 68k, AmigaOS 4.1 and MorphOS are separate.
The 68k version for classic Amigas stays. When the work on newer Java
versions starts, 1.4 gets a branch of its own for corrections.

## 4. Newer Java versions

The goal is Java 17 and later 21 (Peter, 31 December 2026). JAmiga takes the
class library of OpenJDK for it. GNU Classpath ends at about Java 5.

**Decided** on 31 December 2026:

- The normal A1200 and other classic Amigas stay at Java 1.4, with the class
  library JAmiga has now. That version still gets corrections.
- OpenJDK starts on MorphOS and AmigaOS 4.1. After that it is tried on fast 68k
  Amigas (68060 with much memory, PiStorm).
- Straight to 17, without a stop at 8.

**Version numbers** (decided on 1 January 2027): `main` is 0.17.x as long as
the version with Java 17 is not finished, and 17.0.x after that. Releases with
0.17.x are marked as "Pre-release" on GitHub, so that the newest 1.4.x stays
the latest finished one. The branch `1.4` stays at 1.4.x.

Measured with OpenJDK on Linux, without its archive of prepared classes:

| `HelloWorld` | JAmiga 1.4.1 | OpenJDK 8 | OpenJDK 17 | OpenJDK 21 |
| --- | --- | --- | --- | --- |
| Classes loaded | about 95 | 432 | 430 | 489 |
| Size of these classes | 372 KB | 1711 KB | 2627 KB | 2907 KB |
| Native methods bound | | 76 | 58 | 61 |

Of the 146 functions of the VM that the libraries of OpenJDK 8 call, 100 are
still there in 17; of the 146 of 17, 143 are still there in 21.

1. Java 1.4 gets its own branch.
2. **VM, first part:** done: constants that are classes, methods with code in
   interfaces and the new entries of class files (see [BUILDING.md](BUILDING.md)).
3. **`HelloWorld` with OpenJDK 17 on PowerPC:** done, also files, threads and
   most of the language (see [BUILDING.md](BUILDING.md), "Java 17"), JAR
   files and finished programs such as the Eclipse compiler, weak references and
   the network with https. Then start time and memory are measured.
4. **VM, second part:** done: `invokedynamic` with `java.lang.invoke`, for
   lambdas, streams and for joining strings.
5. **Windows and Swing:** done, also sound and MIDI (0.17.1) and printing. Drag
   and drop are still missing.
6. **Fast 68k Amigas:** started. The tests of `ci/java17` run on an emulated
   68060. `HelloWorld` needs about 4 seconds there and starts with 8 MB of
   fast memory. Swing windows open. Next are speed and a test on real hardware.
7. OpenJDK 21.
