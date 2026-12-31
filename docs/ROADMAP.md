# Roadmap

As of December 2026; the newest release is 1.4.2. The steps come one after
the other. There are no dates, and points marked **open** are not decided.

| Step | Result | Runs on |
| --- | --- | --- |
| 1 | Releases 0.0.15 to 0.0.18 (done) | classic Amiga, MorphOS, AmigaOS 4.1 (68k version) |
| 2 | **JAmiga 1.4** (done, release 1.4.0): Java 1.4 is finished | the same three (68k version) |
| 3 | Native PPC version with its own JIT (done, release 1.4.1) | MorphOS, AmigaOS 4.1 |
| 4 | Newer Java, for example Java 8 | open, see below |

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
The 68k version for classic Amigas stays. When the work on Java 8 starts, 1.4
gets a branch of its own for corrections.

## 4. Newer Java versions

The goal is a newer Java, for example Java 8. It needs above all:

- **In the VM:** the newer class file format, `invokedynamic` for lambdas, and
  default methods in interfaces.
- **A newer class library:** GNU Classpath ends at about Java 5/6. For Java 8
  the library of OpenJDK 8 is the likely choice. It is much larger and needs
  more memory and speed than a classic Amiga without an accelerator has.

**Open:** where Java 8 comes first. Proposal: in the PPC version, where speed and
memory are most likely to be sufficient.
