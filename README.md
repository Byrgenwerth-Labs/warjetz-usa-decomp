<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/banner-dark.svg">
  <img src="docs/readme/banner-light.svg" alt="WarJetz. USA, 2001. The last of them hold the line. With the share of its functions and code matched so far." width="100%">
</picture>

<div align="center">

*A byte-matching decompilation of World Destruction League: WarJetz*<br>
*(PlayStation 2, USA): C that the original compiler turns back*<br>
*into the game's own instructions, function by function.*

</div>

<div align="center">

<sub>[status](docs/status.svg) &nbsp;·&nbsp; [what the code revealed](NOTES.md) &nbsp;·&nbsp; [which C gives which code](docs/idioms.md) &nbsp;·&nbsp; [the source rules](AGENTS.md)</sub>

</div>

<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-how-it-works-dark.svg">
  <img src="docs/readme/heading-how-it-works-light.svg" alt="How it works" width="100%">
</picture>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/how-it-works-dark.svg">
  <img src="docs/readme/how-it-works-light.svg" alt="The source in src/ is compiled again with the original compiler and options, and compared with the original, function by function." width="100%">
</picture>

A byte-matching decompilation of **World Destruction League: WarJetz** (3DO, 2001), PlayStation 2, SLUS-20007. The executable has debug info in stabs, so types, names, source files and lines are the originals.
The game's own code (`src/code/`) was built unoptimised. 3DO's library and renderer (`src/tech/`), which are part of the program, were built with `-O2`.
The [European release](https://github.com/Byrgenwerth-Labs/warjetz-europe-decomp) is decompiled as well. It has the same library, and differs in 84 of the game's functions.

**Progress: 5,623 of 5,631 functions** compile to the original's bytes (1,748,640 of 1,752,540 bytes, 99.78%), each copy of a header's function counted. All 256 source files are here, and the game's own code is complete, constants and variables included.
4 more functions are assembly in the original and identical. Two functions of 3DO's library and renderer are open: `notes/open/` has the best version of each, with what differs. Two copies of a header's function can't come out; NOTES.md, "What is open", says why.

NOTES.md says how the compiler was found, which odd forms the source has and why, and what is still open.

<a id="setup"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-setup-dark.svg">
  <img src="docs/readme/heading-setup-light.svg" alt="Setup" width="100%">
</picture>

1. Put the disc's `SLUS_200.07` in `orig/`. SHA-1: `5044fa3e5b4020baf73748d34f89e1d1a644f2aa`. With the European release's `SLES_502.62` beside it (SHA-1 `ebd7b4eb70746555200912ed1c0d336e6169ffd1`), `near` can compare the two; nothing else needs it.
2. Get two compilers from the release "compilers" of [decompme/compilers](https://github.com/decompme/compilers) and unpack each into a folder of its own under `~/ps2-compilers` in WSL:

   | Archive | Folder | |
   |---|---|---|
   | `ee-gcc2.9-991111.tar.gz` | `ee-gcc2.9-991111b` | SN Systems' GCC, for Windows: the compiler |
   | `ee-gcc2.9-991111.tar.xz` | `ee-gcc2.9-991111` | Sony's GCC, for Linux: its preprocessor and its assembler |

   **Mind the names.** The names of the two archives differ only at the end, and SN's (`.tar.gz`, SHA-1 `bff7bd39ecec9d9c80f608461fc87e5757a3907c`) doesn't have the `b`. Both unpack their folders `bin`, `ee` and `lib` without a folder around them. For example:
   `cd ~/ps2-compilers && mkdir ee-gcc2.9-991111b ee-gcc2.9-991111 && tar xf ee-gcc2.9-991111.tar.gz -C ee-gcc2.9-991111b && tar xf ee-gcc2.9-991111.tar.xz -C ee-gcc2.9-991111`, with the archives in `~/ps2-compilers`.
   Afterwards there must be `~/ps2-compilers/ee-gcc2.9-991111b/lib/gcc-lib/ee/2.9-ee-991111/cc1.exe`, `~/ps2-compilers/ee-gcc2.9-991111/bin/ee-gcc` and `~/ps2-compilers/ee-gcc2.9-991111/ee/bin/as`.
   For another place, change "compilers" in `config/toolchain.json`, or set `HH_COMPILERS` in both Windows and WSL. The scripts are written for Windows and run the compilers in WSL, which starts SN's Windows programs as they are; plain Linux isn't tested.
3. `python tools/extract.py`, then `python tools/build.py --types`: all 7,147 layout checks must pass.
4. Build the C tools with the host `gcc` in WSL: `wsl.exe -e make -C tools`. They go to `build/bin/`.
5. `python tools/compare.py` (about a minute) must say `5623 of 5631 functions match` and end with exit code 0, and `wsl.exe -e build/bin/rules` must report 0 [match] findings. `rules` compiles some of the files itself: about 70 findings on empty `if`s mean that it didn't find the compilers in WSL.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

<a id="working-on-a-function"></a>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/readme/heading-working-dark.svg">
  <img src="docs/readme/heading-working-light.svg" alt="Working on a function" width="100%">
</picture>

```
python tools/show.py Pilot_Bomb                         # prototype, locals, original source lines and instructions with names
python tools/show.py code/game/ai/pilot.c               # a file's variables and functions, in order
python tools/compare.py --todo 20                       # the functions that aren't in src/
python tools/compare.py                                 # the gate: build what changed and compare everything
```

The C tools run in WSL. From PowerShell or Git Bash, put `wsl.exe -e` in front:

```
build/bin/draft Pilot_Bomb                              # a first draft in C, for code/ only; also FILE.c, or all -o DIR
build/bin/match Pilot_Bomb                              # compile, compare, and show what differs by statement (-a: every instruction)
build/bin/match code/game/ai/pilot.c                    # one line for each function in the file
build/bin/near Pilot_Bomb                               # near-twins in this game and in the European release
build/bin/rules                                         # check src/ against the source rules (exit code 1: a [match] rule is broken)
```

- To try something, copy `src/` to another folder, for example `build/try`, change it there, and use `match -s build/try NAME`. The function of a file in `notes/open/` goes into the source file that its first line names, with the headers that it lists.
- Below a MATCH, `structure:` means that the bytes are right but the original was written in another form. Missing braces and line breaks are layout.
- `DECLARE` lines are about variables: size, contents, static or not. `CONSTANTS` lines, only from `compare.py`, are about the constants of a file as a whole, and about variables that it lacks.
- In a draft, `??` marks something it doesn't express. `bash tools/draft_measure.sh`, from Git Bash, drafts and compares everything: 3,429 functions match as they come out.
- To use another source folder: `match -s DIR`; `HH_SRC` for `near` and `rules`; `HH_SRC` and `HH_BUILD` for `compare.py`. `HH_JOBS` is the number of files that are compiled at once.

A function counts as matched when its length and every instruction are identical, every address points at the same function, variable or constant as in the original, and it declares the same static variables.
It must also pass the [match] rules (`rules`); until then it stands in `notes/open/`, not in `src/`.

**Functions of headers:** a `static inline` function of a header is in the program once for each file that emits it. The tools count every copy, so the totals of `compare.py` (5,631) are larger than the number of different functions (3,133).

<table>
<tr>
<td>
<details>
<summary><b>The progress map</b></summary>

<img src="docs/status.svg" alt="Progress map" width="780">

<sub>Left: every function in address order; green is matched, yellow-green is open. Right: every source file, sized by its functions, filled from the bottom with its matched share. Grey is assembly in the original, which is counted apart. `python tools/status_chart.py` redraws it from `config/functions.csv` and `notes/open/`. `python tools/progress_report.py FILE` writes an objdiff report for [ByteMatch](https://bytematch.dev); it counts every function, the libraries included.</sub>

<!-- status:figures -->5,623 of 5,631 functions matched (99.86%), 1,748,640 of 1,752,540 bytes (99.78%).

<!-- whole:figures -->With the libraries that the program contains: 6,087 of 6,270 functions (97.08%), 1,838,544 of 1,880,324 bytes (97.78%). [ByteMatch](https://bytematch.dev/Byrgenwerth-Labs/warjetz-usa-decomp) shows these.

<!-- linked:figures -->Linked: 66 of 244 files, 184,208 of 1,752,540 bytes (10.51%), come out of the linker as they are in the original, with their constants and variables. [`config/linked.csv`](config/linked.csv) says why the others don't yet: a function is open, or variables stand in another order. `python tools/link.py --write` repeats it, after `tools/compare.py`. What this project doesn't have is known to the linker only by its address.

</details>
<details>
<summary><b>What is missing</b></summary>

The map and the first line of figures count the code of `src/`: 1,752,540 of the 1,945,736 bytes of code in the executable (90%). The rest isn't here:

| What | Functions | Bytes | |
|---|---|---|---|
| **The studio's own:** assembly for the processor's registers and interrupts | 9 | 464 | **not decompiled** |
| Libraries that come with the tools: Sony's, the C library, GCC's | 133 | 24,944 | part of every PS2 game |
| Without a name: the space between functions, and small pieces of the libraries |  | 9,164 |  |

The programs for the vector units, 55,744 bytes, are here: 4 files in [`vu/`](vu), in the language of Sony's assembler. `python tools/vu.py check orig/SLUS_200.07 vu` compares them with the original, and all are identical. The figures don't count them.

More of the program's code is in [`named/`](named), compared by the functions' names alone, because it has no debug info or isn't the studio's: those parts of Sony's libraries, of the C library (newlib) and of GCC's own functions that are solved in one of these projects and have exactly the same instructions here (`named/shared/`). Of its 497 functions 464 match (89,904 bytes), with everything they refer to; 33 still differ. `python tools/named.py` compiles and compares them, and [`config/named.csv`](config/named.csv) lists each with its state. These are first versions; the names of types, members, parameters and of some files are ours. The map doesn't count them; the figures with the libraries do. zlib is other people's work under its own licence, which stands in its files. newlib and GCC's library are other people's work under their own licences: `named/shared/newlib/COPYING.NEWLIB`, `named/shared/newlib/COPYING.GCC` and the heads of the files.

[`config/left_out.csv`](config/left_out.csv) names every function of it.

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

</details>
<details>
<summary><b>Compiler</b></summary>

| | |
|---|---|
| Compiler | SN Systems' `2.9-ee-991111b/r4`, C, without any workaround |
| Preprocessor and assembler | those of Sony's `ee-gcc 2.9-991111` |
| Flags | `-O0 -g -G0 -fno-builtin`; assembler `-g -G0` |
| `-O2` in place of `-O0` | everything in `src/tech/` |
| Include folders | `code`, `tech/3DOLibrary`, `tech/render` |

NOTES.md, "The compiler", has the evidence.

</details>
<details>
<summary><b>Layout</b></summary>

| Path | |
|---|---|
| `src/code/`, `src/tech/` | the decompiled C, in the original's folders: the game, and 3DO's library and renderer. The headers that have functions stand there, too. 25 files have no name in the debug info; they are `unnamed/unitNNN.c` |
| `include/types.h`, `constants.h`, `functions.h`, `globals.h`, `romfile.h` | generated from the debug info; don't edit |
| `include/library.h` | the library functions that the game calls, and macros. Written by hand |
| `config/toolchain.json`, `config/game.json` | the compiler settings; the executable |
| `config/original_asm.csv`, `config/lost_constants.csv` | written by hand: functions that are assembly in the original, and constants and variables of functions that the linker left out |
| `config/`, the other files | generated lists of functions, headers, variables and symbols |
| `tools/` | extraction, build, comparison, drafts and the rule checker. `tools/game.h` and the top of `tools/stabs.py` have what is particular to this game |
| `docs/idioms.md` | which C gives which instructions |
| `notes/open/` | the two functions that aren't in `src/`: each in its best form, with what is open and what was tried |
| `NOTES.md` | what is known about the game's source and what is open |
| `AGENTS.md` | the source rules |

**In `named/`:** zlib 1.1.3, which 3DO's library uses. **Left out:** Sony's libraries, which have no debug info of this kind.

</details>
<details>
<summary><b>Is the comparison to be trusted?</b></summary>

`build/bin/mutate` plants a mistake in the matching functions and compares again. A round on the finished source (2026-12-25, `mutate -s src -r 20251225`) planted 6,082 mistakes, and 5,029 of them compiled. 4,974 were noticed. The other 55, at 35 places, were read, and none is a hole:
they compile to the same code, or change the size of a local array within its padding. NOTES.md, "Status", lists the kinds.

The self-tests of the tools are in [Hard Hitter Tennis](https://github.com/Byrgenwerth-Labs/hard-hitter-tennis-decomp), where the tools come from.

</details>
<details>
<summary><b>Not done yet</b></summary>

- Two functions of `src/tech/` are open.
- The game was never run for this project. What the comments say about it comes from reading the code. A comment that begins with `guess:` isn't proved by the code either.
- There is no link step: functions are compared one by one, and no complete executable is built.
- The debug info doesn't name the inline functions of 3DO's headers or any macro. About 100 names of them are ours, and the comments say so.

</details>
<details>
<summary><b>Licence</b></summary>

The project's own work is dedicated to the public domain under [CC0 1.0](LICENSE). That isn't every file: [LICENSE](LICENSE) names what it doesn't cover, among it code and libraries by others, which keep their own licences (some the GNU General Public License), the pictures of this page, and the game itself.

</details>
<details>
<summary><b>Disclaimer</b></summary>

No executable, picture, sound or other file of the game is in this repository, and neither is a compiler. You need your own copy of the game. The texts that stand in its code are here, because the source doesn't match without them: what the commentators say, the messages of the memory card, names of planes, levels and files,
and messages for the developers. So are the numbers of its tables. They belong to their owners, and so does 3DO's library. This is an unofficial project, not connected with the game's developer or publisher.

Rights holders who have a concern about this repository can write to the e-mail address on
[the organization's GitHub profile](https://github.com/Byrgenwerth-Labs).

</details>
</td>
</tr>
</table>
