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

For vamos: `pip3 install amitools`, then `vamos src/java HelloWorld`.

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

Both toolchains are working, but the 2005 code does not compile yet with
gcc 6+/OS4 SDK 54. Main reasons:

- casts used as lvalues (`(type)x = ...`), a gcc extension removed in gcc 4
  (`src/jnienv.c`, `src/interpreter.c`);
- missing `#include <string.h>` / `<stdlib.h>` (now an error, not a warning);
- `static` redefinitions of `vmLibrary` in the library sources;
- generated headers such as `proto/nativelib.h` that the original build
  made with `fd2pragma` (see `include/Makefile`);
- OS4: the old interface style (`IDOS` in the library manager, one-argument
  `Open`, `mathieeedoub*` libraries that OS4 no longer has).
