# Example and test programs

Small Java programs to try JAmiga with, plus four open source programs
from Maven Central. `ci/examples.sh` builds `examples.jar` and fetches the
others into `examples/jars/` (compressed, as they are). `ci/make-hdf.sh` copies them to `Programs/` on
the hard disk image.

On the image each program also has a one-word start script: `CD SYS:Programs`,
then e.g. `TicTacToe` (list in `SYS:Programs/LIESMICH`, German); arguments after the name are
passed on. The full
commands, from `SYS:`:

| Command | What it does |
|---|---|
| `java -cp Programs/examples.jar Sprachtest` | language features: strings, exceptions, inner classes, threads, ... (prints ok/FEHLER per check) |
| `java -cp Programs/examples.jar Bibliothek` | class library cross section: BigInteger, collections, regex, Locale, files, ... |
| `java -cp Programs/examples.jar Rechner` | calculator, one expression per line (`2*(3+4)^2`, `x = sqrt(2)`, `sin(pi/6)*x`), empty line ends |
| `java -cp Programs/examples.jar Woerter Programs/lizenz.txt` | word statistics with HashMap/TreeMap, writes `lizenz.txt.woerter` |
| `java -cp Programs/examples.jar,Programs/junit-3.8.1.jar junit.textui.TestRunner RechnerTest` | JUnit 3.8.1 runs the calculator tests |
| `java -cp Programs/examples.jar TicTacToe` | AWT: click a field, the Amiga answers (minimax) |
| `java -cp Programs/examples.jar MineSweeper [1-3]` | AWT: MineSweeper in three levels; left button opens, right button (or Shift + left) flags, keys 1 2 3 = level, N = new game |
| `java -cp Programs/examples.jar Mandelbrot` | AWT: integer Mandelbrot, click zooms in, any key zooms out; prints the time for the picture without drawing |
| `java -cp Programs/examples.jar MandelbrotFPU` | AWT: the same picture with `double`, to compare the times, and with much more zoom; for an FPU or a PowerPC |
| `java -cp Programs/examples.jar Bedienelemente [file]` | AWT: menus (shortcuts, check marks, submenus, items added and removed while the window is open), modal and other dialogs, all controls; logs every action |
| `java -cp Programs/examples.jar Zeichenbrett [file]` | AWT: drawing board; the sheet is in a ScrollPane, the right button opens a PopupMenu (colour, pen, grid, undo), the menu loads and saves with a FileDialog |
| `java -cp Programs/examples.jar Bilder [drawer or picture]` | AWT: shows GIF (animated, too), PNG, JPEG and IFF pictures in several sizes, a transparent ball flies over them (double buffer), text goes to and from the clipboard |
| `java -cp Programs/examples.jar Bildwandler picture [new file] [quality] [klein n]` | `javax.imageio`: tells what is in a picture (GIF, PNG, JPEG, BMP, IFF) or saves it as .png, .jpg or .bmp |
| `java -cp Programs/examples.jar Tresor zu\|auf file new-file [password]` | `javax.crypto`: locks a file with a password (`zu`) and opens it (`auf`); `Tresor zeige file [password]` lists what is in a `KeyStore` |
| `java -cp Programs/examples.jar Ziehen` | Drag and drop: rows between two windows, text, colours, and icons of the Workbench |
| `java -cp Programs/examples.jar Baelle` | `BufferStrategy`: bouncing balls, with and without a buffer, in a window or over the whole screen |
| `java -cp Programs/examples.jar Geisterhand` | `Robot`: the Amiga moves its own mouse, types, draws a house and saves a picture of the window |
| `java -cp Programs/examples.jar Adressen [file]` | Swing: address book with a table, a form, search, menus and file chooser |
| `java -cp Programs/examples.jar Browser [file or address]` | Swing: shows HTML pages (`seiten/`) with a JEditorPane, follows links, loads over http too |
| `java -cp Programs/examples.jar Uhr` | Graphics2D: a clock with turned shapes, thick lines and a gradient, drawn through a BufferedImage |
| `java -cp Programs/examples.jar Schlange` | AWT: snake, cursor keys or W A S D, space starts again |
| `java -cp Programs/examples.jar Klavier` | AWT and `javax.sound.sampled`: a piano for the mouse and the keys A to K, three instruments, plays a song |
| `java -cp Programs/examples.jar Abspielen [files or drawers]` | plays sound files (WAV, AU, AIFF, 8SVX) piece by piece with a SourceDataLine, and MIDI files |
| `java -cp Programs/examples.jar MidiSpieler [files or drawers]` | AWT and `javax.sound.midi`: plays the pieces of a list, a keyboard shows the notes. The pieces in `musik` are made by `ci/music.py` |
| `java -cp Programs/examples.jar MidiAufnahme [file]` | AWT and `javax.sound.midi`: records what is played on its keys or on an instrument at the serial port, plays it and saves it as a MIDI file |
| `java -cp Programs/examples.jar Tonaufnahme` | AWT and `javax.sound.sampled`: records from a sampler at the parallel port with a TargetDataLine, shows how loud it is, plays it and saves it as a WAV file |
| `java -cp Programs/scimark-2.0.jar jnt.scimark2.commandline` | SciMark 2.0 benchmark (NIST, public domain), takes minutes |
| `java -cp Programs/bsh-1.3.0.jar bsh.Interpreter Programs/hallo.bsh` | BeanShell 1.3.0 script |
| `java -cp Programs/js-1.5R4.1.jar org.mozilla.javascript.tools.shell.Main Programs/hallo.js` | Rhino 1.5R4.1 JavaScript |

Without `-cp` the VM searches the current directory; the class path
separator is a comma. The AWT programs end with the window's close gadget.

On the hard disk image `Farben 256 Bilder` runs a program on a screen of its
own with 256 colours (AGA chips needed, otherwise it takes 16); see
`tools/Farben.c`.

Licences: SciMark 2.0 is public domain, JUnit 3.8.1 CPL 1.0, BeanShell
1.3.0 LGPL/SPL, Rhino 1.5R4.1 NPL 1.1/GPL. They are downloaded, not part of
this repository. The pictures in `bilder/` and the sounds in
`klaenge/` were made for JAmiga.
