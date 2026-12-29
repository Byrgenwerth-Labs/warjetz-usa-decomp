# Source rules

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

The rules are those of the [Hard Hitter Tennis project](https://github.com/lemiur/hard-hitter-tennis-decomp/blob/main/AGENTS.md). The most important ones, and what is different here:

- **What counts:** every instruction and every address is the original's (`python tools/compare.py`), and `build/bin/rules` has no [match] finding. A function that differs, or that matches only with a guess, doesn't stand in `src/`:
  its best version goes to `notes/open/NAME.c`, with what differs, why it stays open and what was tried.
- **The compiler:** SN Systems' 2.9-ee-991111b with Sony's preprocessor and assembler, without any workaround: `-O0` for `src/code/`, `-O2` for `src/tech/`, both `-G0 -fno-builtin`. Compile only through `tools/build.py`, `tools/compare.py` or `match`:
  they apply the settings of `config/toolchain.json`. NOTES.md has the evidence.
- **C dialect:** gnu89, declarations at the top of a block; `//` comments are accepted. `long` is 64 bits, pointers and `int` are 32.
- **Drafts** (`build/bin/draft NAME`) are a start, not a finished function: read them against `show.py NAME`, and settle every `??` and every `structure:` note. There are none for `src/tech/`, which is optimised.
- **Names** are the recorded ones, odd spellings included: functions, parameters, locals, globals, structs and members. Enumerations are recorded as well: use their constants where the type is the enumeration.
  25 source files have no name in the debug info. They are `unnamed/unitNNN.c`; NNN is the file's place in the link order. Don't invent a better one without evidence.
- **Hardware registers** may have the names of Sony's manuals; the comment says where the names come from. The game's own numbers stay numbers.
- **Generated files:** `include/types.h`, `constants.h`, `functions.h`, `globals.h`, `romfile.h` and the lists in `config/`, but for `original_asm.csv` and `lost_constants.csv`. Change `tools/extract.py`, not the files.
- **`const`:** the debug info doesn't say it, but shows which pointers differ in it. `tools/consts.py` has the evidence for each; docs/idioms.md says what it does to the code.
- **Headers with functions:** a function whose record names a header stands in that header under `src/`, once. A change there touches every file that includes it: run `compare.py` afterwards, not only `match NAME`.
- **Evidence:** the debug info (`tools/show.py`), which marks every nested block and which variables belong to it, and the [European release](https://github.com/lemiur/warjetz-europe-decomp) (`near`). The recorded lines say in which order a header's functions stood.
- **Macros of our own** are in `include/library.h`, marked as ours, and used only where compiling confirms them: MIN, MAX, SIGN, ABS, DEG2RAD, RAD2DEG, DI, EI, SYNC; 3DO's `tSin16`, `tCos16` and `tMatrix_...`; `tRandom_Get16`, `tRandom_Range`;
  `setlen`, `setcode`, `setSemiTrans` for `P_TAG`; `READ16` and `READ32` in fileloader.c; `setRotationAxis`; `BREAKPOINT`; `gte_SetRotMatrix`; `PAD_EMULATE_DIGITAL`; `assert_line` in lobanchor.c and lobiter.c; `VU0_LOAD_MATRIX`, `VU0_TRANSFORM_POINTS` and `VU0_CLEAR_TRANSLATION` for vector unit 0;
  `PATCH_COORDS` and `PATCH_PLACE` for three functions of the height fields.
  Don't define one in a source file. `abs(x)` is a call here, `ABS(x)` the inline form.
- **Odd forms** stand only where the original's code shows them, and a comment never excuses one. NOTES.md, "Odd forms", has the places, the limits and the evidence; `tools/rules.c` knows them and reports what is outside of them. The rules they touch:
  - R17, unused locals: allowed when `show.py` lists them; say so in a comment.
  - R17, a local that is set and never read, and that the debug info doesn't list: only zScale in aRenderHeightFieldInstance_FindPVSBlocks. `our_unread` in `tools/rules.c` has the list.
  - R17, empty `if`: `src/code/` is unoptimised, and there this compiler keeps every test and jump, so the comparison proves it. Write `// nothing under this test in the release` in the braces. In `src/tech/` a match proves nothing of the kind.
  - R17, `do { } while (0)` outside a macro: only in ful_AllocAndRead. `is_once_loop` in `tools/rules.c` has the list.
  - R17, `volatile`: a global or a member needs a `// volatile: <evidence>` note and an entry in the tables of `tools/extract.py` or `tools/consts.py`. A `volatile` local is never allowed.
  - R18, inline assembly: only where the original has instructions that C can't give, and only for the stretch that has them. Single ones (`sync.l`, `di`, `ei`) go through the macros of `include/library.h`; `rules` lists them as advisory.
    The functions with a block of their own are S20F12_Mul, Fixed_Mul, Fixed_Mac3, the inline functions of `our_inline` and the eight functions of `assembly_body`, both in `tools/rules.c`.
- **Stand-in callers:** `StandIn_NAME` in a header, for S20F12Vect3D_NormalizePrep and S4F12Vect2D_LengthQuickExplicit, and for no other function. It does nothing but the call. NOTES.md says why they are needed.
- **Inline functions of ours in headers:** tFrameBuffer_GetLogicalHeight and 100 of 3DO's library, whose parameters, locals and lines are recorded, but not their names. `our_inline` in `tools/rules.c` lists them, with the number of assembly statements that each may have; the banner says "Our name".
- **A function written in assembly as a whole** isn't written in C. `config/original_asm.csv` lists the four; they must be identical and are counted apart.
- **Lost constants:** `config/lost_constants.csv` lists constants and variables of functions that the linker left out. Their code is lost, so don't make it up. `compare.py` fails when an entry is wrong or missing, or when a finished file lacks a variable that the debug info records.
- **Texts:** the game's are cp1252. `src/` is UTF-8, and the build converts it.
- **Layout:** four spaces, the function's brace on its own line, other braces on the same line, always braced, a banner above each function. The original's layout is unknown.
- **Tools:** new ones in C. `tools/stabs.py` and `tools/statics.h` both read the debug info: change both. `tools/` comes from the Hard Hitter and Go Go Golf projects, so parts of it speak of those games, or of `HH_GAME`, which isn't needed here.
