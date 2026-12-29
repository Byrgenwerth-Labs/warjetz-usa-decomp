# World Destruction League: WarJetz (USA), SLUS-20007: what is known and what is open

## Status (2026-12-25)

All 256 source files that the debug info records for the game and 3DO's library are in `src/`. 5,623 of 5,631 functions match (1,748,640 of 1,752,540 bytes, 99.78%), 4 are assembly in the original and identical, 2 copies of a header's function
can't come out (below), and 2 functions are open. `compare.py` and `rules` end with exit code 0.

| | Different functions | Bytes | Match | Assembly | Open |
|---|---|---|---|---|---|
| `code/`: the game, not optimised | 2,031 | 1,094,384 | 2,031 | | |
| `tech/`: 3DO's library and renderer, `-O2` | 987 | 254,064 | 981 | 4 | 2 |
| functions of headers, each counted once | 115 | | 115 | | |
| together | 3,133 | | 3,127 | 4 | 2 |

The tools count each copy of a header's function: 5,631 functions with 1,752,540 bytes.

The game hasn't been run. What the notes and comments say about the program comes from its code and debug info. A comment that begins with "guess:" isn't proved by either.

**Checks of the tools:** 7,147 of 7,147 layout checks pass. `mutate -r 20251225` planted 6,082 mistakes in the functions that match; 1,053 of them didn't compile, 4,974 were noticed, and 55 weren't, at 35 places. None of the 55 changes the code: the size of an array
inside the stack's padding, `x[1]` for `x[0]` or a table of the same size inside `sizeof`, two `case` labels at one place, `while (2)`, `- 0x8000` for `+ 0x8000` in 16 bits, 641 / 16 for 640 / 16, and the name of a register that a piece of assembly says it changes.

## What is open

`notes/open/` has the best version of the two functions; its paragraph `OPEN:` says what differs and what was tried. For both a form that matches is known. It isn't in `src/`, because little more than the match speaks for it:

| Function | Differs | What it needs |
|---|---|---|
| aRenderModelInstancePlatform_BuildShadowStatic | 10 of 429 instructions | three to six first values that nothing reads, `int start = 0;`. Which variables have them isn't known |
| tModelInstance_TransformComplex | 28 of 491 | a new macro for vector unit 0, `VU0_TRANSFORM_NORMALS`, and seven or more first values that nothing reads. It also has the other two macros for that unit, and a last loop in assembly |

- **Two copies of tFloat_Mac2_I,** in float_t.c and scalar_t.c. The function is in `src/` and matches in 133 files of `code/`. In these two files the compiler emits it only because tFloat_Sqr2 and tScalar_Sqr2 use it, and the linker left those out: the debug info has them, the program doesn't.
  Functions that aren't in the program aren't made up here, so the two copies stay missing. Tested in a copy: with tFloat_Sqr2, _Sqr3 and _Sqr4 and tScalar_Sqr2, _Sqr3 and _Sqr4, which call the inline functions of odd form 15, both copies match, and the six functions get the sizes that the debug info has for them (36, 44 and
  52 bytes).
- **Constants and variables of functions that the linker left out** are in `config/lost_constants.csv` (odd form 23).

## Odd forms

Each stands only in the places named here, where the original's code or debug info shows it. Where a **limit** is given, `tools/rules.c` checks it; `include/library.h` has the macros. The names of all macros and stand-ins are ours, and so are those of the
inline functions in 14 to 16.

The forms that ordinary C could replace were tested with the compiler of SN Systems, one kind at a time, with ordinary code in their place. **All but 4 are needed:** no other can be replaced by ordinary code. "Without" says what differs then. Not tried in C: 1, 8, 12, 19, 22, the five matrix functions of 18, and in 16 the transpositions,
`pref` and vector unit 0. C has no expression for these instructions.

### In the game's own code

1. **3DO's macros for sine, cosine and matrices:** `tSin16`, `tCos16`, `tMatrix_RotateX`, `_RotateY`, `_RotateZ`, `_Identity` and `_Scale`, 211 places in 35 files. They are inline assembly in the original: the code has `sub`, which this compiler never writes, and the registers $8 to $10, and the debug info lists `__return` and
   `__arg1` to `__arg4` in a block of their own at each place. **Limit:** as many in a function as the debug info has variables named `__arg1` in it.
2. **Three functions that are mostly inline assembly:** S20F12_Mul (49 files), Fixed_Mul and Fixed_Mac3 (stubby.c and woidel.c). The original has `mult`, `mflo`, `mfhi` and shifts of the two halves, with locals named upper32 and c, or _a to _d. The parameters and the return are C.
   Without: a 64-bit multiplication in C gives other instructions, 13 of 23 in S20F12_Mul.
3. **Stand-ins for the callers of two functions of headers.** The compiler emits a `static inline` function in a file that doesn't use it only when another one above it calls it. In the original S20F12Vect3D_NormalizePrep and S4F12Vect2D_LengthQuickExplicit come out in 127 files, so something above each of them called it. That caller was never
   emitted itself, and nothing is known of it. `StandIn_NAME` does nothing but call the function. Without: 862 functions are missing.
4. **`tRandom_Get16()` and `tRandom_Range(from, to)`,** 199 places, and **`setlen`, `setcode`, `setSemiTrans`** for `P_TAG`, 454 places: macros for expressions that repeat. Written out, the bytes are the same. The names of the last three are those of Sony's libgpu.h, where `P_TAG` is from.
   The codes are constants of the recorded enumeration `aERENDER_PRIM_CMD_CODE_...`.
5. **`-fno-builtin` for all files.** The original calls `abs` in some places and has the inline form (`bltzl`, `negu`) in others. With the flag `abs(x)` is a call, and `ABS(x)`, a macro of ours, is the inline form. `memcpy`, `strcpy`, `memset` and `strlen` are always calls. Without: 29 functions differ.
6. **`READ16(x, p)` and `READ32(x, p)`,** fileloader.c only: a number copied byte by byte from a place that needn't be aligned. The original has `lbu; sb` for each byte, one number per line, and works out both addresses again each time. **Limit:** numbers of 2 or 4 bytes. With `memcpy` in its place, as an instruction sequence of the compiler or as a call, the five functions that use them differ.
7. **`setRotationAxis(prim, number, upX, upY, upZ, atX, atY, atZ)`:** a drawing command that the original has on one line, in a `do { } while (0)`; 20 places in 10 files. Without the loop 14 functions differ.
8. **`BREAKPOINT()`** for the instruction `break`: once in fastload.c and four times in 3DO's library.
9. **`do { } while (0)` outside a macro** in ful_AllocAndRead: its statements have lines of their own, and the original has both jumps of such a loop. Without: 7 of 82 instructions.
10. **`volatile` for the global variables** gStart, stream_status0, stream_status1 and agRenderError, **and for the members** `count` and `callbackCount` of tCALLBACK_CONTROL, `count` of tTIMER_CONTROL and of tTIMER_REGISTERS, and `asyncHandle` of tHOST. The evidence stands at each declaration. Without: 1 to 5 functions differ for each.
11. **Small forms that the instructions show:**
    - `if (0)` in dispCreate, Comm_EventQueue_CompareEvent_Callback, btbitmaps_ScanLine and Gfx2D_DisplayScaledTexturePart: a jump over code that nothing reaches. Without: 5 to 17 instructions.
    - `| 0x000`, twice in audio_UpdatePlaySounds. Without: 10.
    - endDisplay called with an argument in readMpeg, so without a prototype there. Without: 2.
    - a block of its own in btbitmap_Flare. Without: 3.
    - `teamDifficulty[i] = teamDifficulty[i]` in btmenus_startGame. Without: 15.
    - `mfc0 $9`, the processor's cycle counter, in audio_GetTime.
12. **`gte_SetRotMatrix`** in PipeScene (scene.c): ten instructions, `lw` and `ctc2`, as in Sony's macro for the first PlayStation. The name is from memory; no copy was at hand.
13. **`assert_line(e, line)`** in lobanchor.c and lobiter.c: `assert()` as it expands, with the original's line number. It uses `ORIGINAL_FILE`, which 17 files define, because the original's `__FILE__` has a backslash that ours doesn't.

Interrupts off and on (`DI`, `EI`, `ExitHandler`, `SYNC`), 15 places in 6 files, are single instructions that C can't give. They need no more evidence than the instruction itself.

### In 3DO's library and renderer

The debug info has the parameters, locals and source lines of an inline function at each place of use, but not its name.

14. **`tFrameBuffer_GetLogicalHeight`,** an inline function in framebuffer_t.h: the records of tSystemFont_SetDisplayFrameBuffer list `tFrameBuffer *pThis` a third time, with the header's lines 268 to 270. Written out there, that function differs.
15. **73 inline functions in plain C** in dma_t.h, draw_t.h, gs_t.h, texture_t.h, float_ti.h, vectorfloat_ti.h, fixed_ti.h, vector20_12_ti.h, lists_ti.h, vertexArray.h and vertexArray_ps2_3do.h. Each banner says "Our name", and gives the lines of the original's header where they are known.
    **Not proved by a match,** because only open functions use them: tDraw_GetModelMatrix_I, tVector4FAlign128_Sub_I and tVector4FAlign128_SubAccum_I, and tVector4FAlign128_NormalizeXYZ_VU0_I of 16. Their banners say so.
    Three of the 73, tFloat_Sqr2_I, _Sqr3_I and _Sqr4_I (float_ti.h, original lines 192, 200 and 208, with the parameters a, b; a, b, c; and a, b, c, d), are used by nothing in the program. The debug info has them in tFloat_Sqr2, _Sqr3 and _Sqr4 and tScalar_Sqr2, _Sqr3 and _Sqr4, which the linker left out. They call tFloat_Mac2_I, _Mac3_I and _Mac4_I and
    stand above them, and that is why these come out in 133 files of `code/`. Without: 399 functions are missing.
16. **27 inline functions with assembly:** copies, settings and transpositions with the processor's 128-bit instructions (vectorfloat_ti.h, matrixfloat_ti.h), `sqrt.s` and `cvt.w.s` (float_ti.h), the products of fixed-point numbers (fixed20_12_ti.h), `pref` (dma_t.h), vector unit 0 (vectorfloat_vu0_ti.h, and aRenderMath_MinXYZ and
    _MaxXYZ in core/inc/math.h). Also asRenderModelInstancePlatform_EmitMatrix in modelInstance_ps2_3do.c. **Limit:** one statement of assembly in each, two in tFixedX20_12_Sqrt_I. Tried in C: the settings, zeros, copies and identity, the fixed-point products, the shifts of the square root, the conversion to int (each loses 1 to 5 functions), and `__builtin_sqrtf` for `sqrt.s` (9 functions: it adds a test and a call of sqrtf, unless `-ffast-math` is set, with which more than 140 functions differ).
17. **Macros for vector unit 0:** `VU0_LOAD_MATRIX` (the five functions of fxMatrix.c, aRenderMath_RotateBounds), `VU0_TRANSFORM_POINTS` (aRenderPrimCmd_Draw, 13 times, and aRenderMath_RotateBounds) and `VU0_CLEAR_TRANSLATION` (aRenderPrimCmd_Draw).
    The original has lqc2, vmulax and qmtc2 there. That the second is a statement expression with a label whose address is taken shows in the code around it: no loop around it is optimised, and 4 bytes of the stack are unused at each place. As an inline function, or without the label, both functions that use it differ.
    As an inline function the first one would give the same code, but the debug info would list its parameter, and the original has none there. (The original's records have one nested block more at each place of the first two than ours, so they were probably `({ ({ ... }); })`. The code is the same.)
    **Limit:** as many `VU0_TRANSFORM_POINTS` as the original has `vmulax.xyzw ACC, vf16, vf1x` in the function.
18. **Assembly in the body of seven functions:** tMatrix44FAlign128_RotateX, _RotateY, _RotateZ, _Translate and _Scale (pextlw and pcpyld build the rows), tVUDraw_SetSurfaceColor and tVUDraw_SetModelMatrix (lq and sq with fixed registers). **Limit:** one statement in each. The last two, tried with 128-bit variables in C, have 18 and 28 instructions different.
19. **Four functions that are assembly throughout,** in `config/original_asm.csv`: tMatrix44FAlign128_Mul_VU0, tMatrix44FAlign128_Apply_VU0, tVector2FAlign128_Accum_VU0 and tVector4FAlign128_Accum_VU0. They have to be identical, and count neither as matched nor as different.
20. **`volatile`** for `busy` of tDMA_ModuleState: tDMA_INTC_VIF1_Handler clears it in an interrupt, and works out the address of the structure for this one store. Without: 6 of 79 instructions.
21. **`PAD_EMULATE_DIGITAL`,** a macro for pad_t.c: four tests of a stick on one source line, six times in padPlayback and tPad_Update. It gets the address of the buttons. With the variable itself both functions differ.
22. **`mfc0 $9`** in tTimer_GetCount, the processor's cycle counter, as in audio_GetTime.
23. **Lost constants:** `config/lost_constants.csv` has the constants of functions that the linker left out, with file, address, size and bytes: 32 bytes of draw_t.c at 0x30B5F0 (fixUpValues and rowValues of tDraw_EmitPrim), 8 of texture_t.c at 0x30C730, and the text "FNT2" of font_t.c at 0x311468; and 48 bytes among the variables of vudraw_t.c at 0x3027D0 (stmask, v4_32 and mscal of tVUDraw_Emit2AOS). The functions aren't made up.
    `compare.py` fails when an entry is wrong or missing. An entry needs evidence of this kind.

24. **`PATCH_COORDS(patchX, patchY, x, y)` and `PATCH_PLACE(x, y, patchX, patchY)`,** two macros with `do { } while (0)`: the number of the patch at a place (`* 0.5f`), and back (`* 2.0f`). Both assignments have one line number in the original, the compiler moves no other code into them, and what follows is aligned. An inline function would leave blocks in the
    debug info, and _HeightFieldAdd has none there. **Limit:** aRenderModelInstanceRegister_HeightFieldAdd and _HeightFieldRemove and aRenderHeightField_GetHeightAndNormal. With the assignments written out 29, 8 and 45 instructions differ.
25. **`zScale` in aRenderHeightFieldInstance_FindPVSBlocks,** a local with a name of ours that is set and never read. The original works out `12.0 / farPlane` in double, turns it into a float and throws it away; the debug info doesn't list the variable. Without: 69 of 733 instructions.

Not odd, but not in the debug info either: the parameters of `pRotateFn` and of the three callbacks tFILE_SEEK_CALLBACK, _READ_ and _WRITE_CALLBACK (`POINTER_ARGS` in `tools/extract.py`, each with its evidence; without them aRenderPrimCmd_Draw and tFile_AbortAsync differ), `isupper` and `tolower` of the C library,
and Sony's names of 14 hardware registers (`GIF_MODE`, `D1_CHCR` and so on) in `include/library.h`.

## The debug info

- **Source names.** The compiler was given preprocessed files, so the first record of each unit is a temporary name (`.i`). The real name comes from the first N_SOL record. 25 units have none; they are `unnamed/unitNNN.c`, NNN being the place in the link order.
- **Functions the linker left out.** 3DO's library has records of 1,026 functions that aren't in the program. Their addresses are other functions'. `tools/stabs.py` and `tools/statics.h` drop a record when no symbol of that name stands at its address. The mark that the linker puts on a dropped record isn't enough: it keeps equal
  strings of several files once, so the mark also hits copies that are in the program.
- **Pointers to `const`** have a type number of their own, though nothing says `const`. The users of the two numbers fall into 88 groups with two sides each that matter here. 48,264 links between users of all files, 36,893 of which could have contradicted an earlier one, agree without exception. `tools/consts.py` has the table: one user
  of the `const` side of each group and the evidence, mostly a store through a user of the other side, or an object in `.rodata`. `python tools/consts.py` lists the groups without evidence. They have no `const`: `tFILE_MANAGER.pAsyncFile` (`const` or `volatile`; the code is the same), and the `pModel` of
  aRenderModel_SimpleModelCacheGeometry and aRenderModel_SimpleModelCacheState. docs/idioms.md says what it does to the code. The C tools don't read it: the head of a draft has no `const`, so take it from `show.py`.
- **A global and a static of one name:** `file` of rom.c and of fullscreen.c. The records of globals have an address, and that decides which symbol is meant. `include/romfile.h` declares it, for rom.c and woidel.c only (`OWN_HEADER` in `tools/extract.py`).
- **Variables the linker left out** (`extract.py` lists them as "no address"): five tables of fixed_t.c, tgLight_DefaultAmbient, tTarget_Month and tTexture_SwizzleIndex8Table. `src/` doesn't have them.
- **Functions of headers** are recorded with the header's name in every file that emits them. They stand under `src/` once, in the header.
- **disp.c includes audio_t.c.** Its functions count as disp.c's, and are not optimised, unlike the rest of `tech/`.
- **zlib** 1.1, which 3DO's zipman_t.c uses, is public source and stands in `named/zlib/`: `game_source` in `tools/game.h` leaves its files out of `src/`.
- **Two enumerations** have constants with the same names, DONE and BAD. gcc warns about it in `build.py --types`. It does no harm there.
- **Alignment.** The types whose name has Align128 are aligned to 16 bytes. The records don't say so; the layouts and the 64-bit accesses do. For tMemCard it is one 64-bit load in tMemCard_ReadFile and in tMemCard_WriteFile; without the alignment 12 instructions differ in each.

## The compiler

**SN Systems' build of GCC, "2.9-ee-991111b/r4".** It is a Windows program that WSL runs as it is. decompme/compilers has it: `ee-gcc2.9-991111.tar.gz`, SHA-1 `bff7bd39ecec9d9c80f608461fc87e5757a3907c`; its `cc1.exe` has SHA-1 `401245d4d6e54dd8028ee7e799ca97e3d8de18a1`. `tools/cc.sh` preprocesses with Sony's 2.9-991111,
which is faster and gives the same, and assembles with its `as`.

Three things tell it from Sony's builds:

1. **The debug info.** The range of each integer type is written with 44 octal digits in all 266 units of the game and of zlib. SN's compiler writes 44. Sony's four builds (990721, 991111, 991111-01, 991111a) write 24, and so do the 80 units of Sony's own libraries in the same program.
2. **The number of the first free register** is 116, and 84 in Sony's builds. Common expressions are ordered by a value that has these numbers in it, so addresses that are kept on the stack get other places.
3. **A 128-bit constant takes one register** on its way to memory (`por $3; sq $3`), and in Sony's builds one that has a free one behind it (`por $5; sq $5`, when $4 is taken).

Which release the studio had isn't recorded. This one gives every function that Sony's gives, and five more, with the source as it stood: tDMA_FlushBuffer, tDMA2_FlushBuffer, aRenderWaterCache_Init, tRenderMath_ExtractFrustumPoints and tMemCard_CreateIconFile. The same source with each release and setting:

| | Functions that match | Lost | Gained |
|---|---|---|---|
| **SN's 2.9-ee-991111b, assembler of Sony's 2.9-991111** | **5,623** | | |
| Sony's 2.9-991111 or 2.9-991111a | 5,618 | 5 | 0 |
| Sony's 2.9-991111-01 | 5,440 | 183 | 0 |
| Sony's 2.9-990721 | 5,180 | 443 | 0 |
| SN's own assembler (`as.exe`): it leaves out fillers that the original has | 5,376 | 247 | 0 |
| `tech/` with `-O1` | 4,881 | 742 | 0 |
| `tech/` with `-O3` | 5,438 | 185 | 0 |

**A fault of the assembler.** `lhu $9, tSin16_Table($9)` in inline assembly is taken apart into `lui`, `addu` and `lhu`. This assembler now and then writes the third in place of the first, depending on where in the file it stands. The macro `SIN16` therefore has the three written out.

`docs/idioms.md`, first section, has what this game taught about the compiler.
