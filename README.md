# JAmiga

JAmiga is a Java runtime (JVM plus native class library glue for GNU Classpath)
for AmigaOS, written by Peter Werno between 2003 and 2005. It targeted
AmigaOS 3.x (68k), AmigaOS 4 (PPC), MorphOS, AROS and, for development,
Mac OS X.

This repository was migrated from SourceForge
(<https://sourceforge.net/projects/jamiga/>) in December 2026.

## History in this repository

| Period | Source | What is in git |
| --- | --- | --- |
| Feb 2003 – Sep 2003 | SourceForge CVS (`jamiga/src`) | 147 commits with full history, converted with `cvs-fast-export`; CVS tags `Alpha0_0_0_0_0_1` … `Alpha0_0_0_0_1` |
| Jun 2004 | Source tarball `jamiga0.0.3-src.tar.gz` | One snapshot commit, tag `v0.0.3` (C++ VM with JIT) |
| Jun 2005 | Source tarball `JAmiga0.0.5-SRC.tar.gz` | One snapshot commit, tag `v0.0.5` (rewrite in C, AWT via Intuition) |

CVS was no longer used after September 2003, so the steps between the
releases are not recorded. Compiled `.class` files from the tarballs were
not imported. The original binary release archives are attached to the
GitHub releases.

CVS author mapping: `peterwerno` → Peter Werno,
`stricq` → Douglas McLaughlin.

## Building

See `README` (from the 0.0.5 release) for the original build instructions.
JAmiga 0.0.5 needs GNU Classpath 0.12.

## Roadmap

First Java 1.4 on classic Amigas, MorphOS and AmigaOS 4.1, then a native PPC
version and newer Java versions: see [docs/ROADMAP.md](docs/ROADMAP.md).

## License

GNU Lesser General Public License, version 2.1 or (at your option) any
later version. See `LICENSE`.

Releases up to and including 0.0.5, and the history in this repository up
to that point, were published under the GNU General Public License,
version 2 or later. The bundled SDI headers in `include/SDI/` keep their
own license terms.
