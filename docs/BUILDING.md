# Building and testing JAmiga today

JAmiga 0.0.5 was written in 2005 for gcc 2.95/3.x on AmigaOS 3.x, AmigaOS 4
and MorphOS. This page describes how to build it with current cross
compilers and how to test it.

## 1. Cross build in GitHub Actions

`.github/workflows/cross-build.yml` runs on every push and pull request. It
uses the prebuilt toolchain images from
[sacredbanana/amiga-compiler](https://hub.docker.com/r/sacredbanana/amiga-compiler):

| Image tag | Compiler | Target |
| --- | --- | --- |
| `m68k-amigaos` | bebbo's amiga-gcc (`m68k-amigaos-gcc`) | AmigaOS 3.x, 68000-68060 |
| `ppc-amigaos` | adtools (`ppc-amigaos-gcc`) with the OS4 SDK | AmigaOS 4 |

`ci/build.sh <target>` runs the original Makefiles. They call plain `gcc`,
so the script puts a `gcc` wrapper for the cross compiler first on `PATH`.
Each part (`src`, `java-lang`, `java-io`, `java-nio`, `java-util`,
`jamiga/jamint`, `jamiga/jammsg`) is reported as OK or FAIL, and the first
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
docker run --rm -v "$PWD":/work -w /work sacredbanana/amiga-compiler:ppc-amigaos ci/build.sh ppc-amigaos
```

Results go to `out/`, `src/java` and `build/libs/`.

For vamos: `pip3 install amitools greenlet machine68k`, then
`vamos -- src/java -version`. To run HelloWorld, build the class library
with `ci/classpath.sh classpath-0.12.tar.gz` (needs JDK 8, tarball from
<https://ftp.gnu.org/gnu/classpath/>), put `classpath-build` where the VM
looks for classes (`classpath/`), and run:

```sh
vamos -m 8192 -s 64 -V jam:$PWD -a libs:jam:build/libs \
  --set-var JAMIGALIBPATH=jam:build/libs/ -- src/java HelloWorld
```

## 3. Real tests with GUI and AWT: an emulator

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
- **Install:** run the `build/Install` script (Installer) or copy by hand.
  Set `CLASSPATH` and `JAMIGALIBPATH` as described in `README`.
- JAmiga needs **GNU Classpath 0.12** compiled to `.class` files, see
  `README` section 1.2.

## Known state (December 2026)

- **AmigaOS 3.x (68k):** the VM (`src/java`) and all six native libraries
  build with bebbo's gcc. Under vamos on an 8 MB machine the VM runs
  `classpath/HelloWorld.java` (reads a name from stdin, prints it).
- **Class library:** `ci/classpath.sh` builds a reduced GNU Classpath 0.12
  (java.lang, java.io, java.util and what they need: 772 classes, 4 MB)
  with JDK 8 for Java 1.4. AWT and the Intuition peers are not built yet.
- **AmigaOS 4:** does not build yet. The library code uses the early OS4
  interface style (`IDOS` in the library manager, one-argument `Open`,
  `mathieeedoub*` libraries that OS4 no longer has). The CI job runs but
  does not fail the workflow until this is ported.
- The build prints about 650 warnings, mostly signedness of string
  pointers and the `saveds` attribute; they are harmless but worth
  cleaning up.
