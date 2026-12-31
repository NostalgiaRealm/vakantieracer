# The compilers

| Program | Compiler | Status |
|---|---|---|
| `spel.dat`, `VRacer.exe` | Visual C++ 6.0 with Service Pack 3 | CONFIRMED: functions match |
| `Menu.exe` | Borland Delphi 5, without the update pack | CONFIRMED: functions match, and Borland's units are the same |

None of them is included here.

## Visual C++ 6.0 SP3

The Rich header of a program lists the build number of the compiler behind each object. In both programs the game's C++ has 8447, the runtime 8168, the assembler 7299 and the linker 8034. A test program built with SP3 has the same four numbers. The release version gives 8168 for C++, and Service Pack 4 gives 8799.

### Set-up

You need the Visual C++ 6.0 Professional or Enterprise CD (the Standard edition cannot optimize) and the Visual Studio 6.0 Service Pack 3 CD, the English one. No installation is needed:

1. Copy `VC98` and `COMMON` from the Visual C++ CD to `toolchain/vs6sp3/`.
2. Copy the service pack's `VC98` over it: `python3 -I tools/build/overlay.py <SP3>/enu/vc98 toolchain/vs6sp3/VC98`.
3. Copy the service pack's `enu/os/system/msvcep.dll` to `toolchain/vs6sp3/VC98/BIN/C2.DLL`. That is the optimizing back end.
4. The CD stores six C++ standard library headers under 8.3 short names (which the installer normally copies to their long names). In `toolchain/vs6sp3/VC98/INCLUDE/`, copy them to their long names (the short names may be lowercase on your copy):
   ```sh
   cp ALGRITHM algorithm
   cp XCEPTION exception
   cp FCTIONAL functional
   cp STDXCEPT stdexcept
   cp STREAMBF streambuf
   cp STRSTREM strstream
   ```

`tools/setup.sh` checks the result. `tools/build/msvc.sh CL ...` runs the compiler under Wine.

### Options

`cl /O2 /ML /GX /GR`

| Option | Evidence |
|---|---|
| `/O2` | CONFIRMED for the functions that match. `/O1`, `/Od` and `/O2 /Oy-` give other code for them; `/Ox` gives the same, so it is not ruled out |
| `/Ox /Gy` for `src/spel/game` | CONFIRMED that `D:\Work\RED\Game\prog` was compiled without `/GF`, the part of `/O2` that keeps one copy of equal strings: `spel.dat` has the path of `Gm_ini.cpp` 25 times and that of `Ev_main.cpp` 24 times, as often as our source uses them, and `LoadRecords` (0x436550) uses four copies of `BEST TIMES`. The paths of the libraries (`dx3d`, `dxdraw`, `sound_lib`, `InputLib`, `Engine`) are there once per file, or twice. The option also changes code: five functions match only this way. SPECULATIVE: that the option was `/Ox`, and whether it had `/Gy`. We use `/Gy` because reccmp needs it to pair the start-up functions. `OPTIMIZE` in `tools/build/build.py` has the folders |
| `/Ob2` for `RED\Engine\prog` and `davi_script` | STRONGLY SUPPORTED: a start-up function there has the constructor, the call of `atexit` and the guard of a template's static member in one piece (0x476980, 0x4a0f20), and in `src/spel/game` each is a function. Of the options we tried only `/Ob2` does that; it copies functions into a caller without `inline`. `Object3d.cpp` and what follows it are from another library, without `/Ob2`. OPEN: `obj_main.cpp`, `bbox.cpp`, `stack.cpp` and `binary_instruction.cpp` have such start-up functions too, but with `/Ob2` seven of their other functions no longer match, mostly because the original calls a small function that the compiler then copies. They keep `/O2` for now, and so do `calculate.cpp` and `function.cpp`, only because reccmp pairs start-up functions of the game (0x460780, 0x412af0) with theirs |
| no `/G6` | CONFIRMED: `/G6` breaks `ChunkDistance` (`spel.dat` 0x4773c0) and `Road::GetRecord` (0x47b9f0) |
| `/ML` | CONFIRMED: 342 blocks of `LIBC.LIB` are in `spel.dat` and 90 in `VRacer.exe`; of the multithreaded `LIBCMT.LIB` 253 and 59 |
| `/GX`, `/GR` | LIKELY: `spel.dat` has exception handling code and run-time type information. No function that needs them matches yet |

### What we learned about its output

- **The order of globals.** Globals that are explicitly set to zero lie in memory in the order of the source. Without the initializer the compiler picks another order. `VRacer.exe` has the order of the source, including 856 bytes that nothing uses (`src/vracer/main.cpp`).
- **`return` in an `else`.** `if (x) { ... } else return 0;` followed by other `return 0;` lines makes them share one exit. With `if (!x) return 0;` at the top each gets its own (`WinMain`, `VRacer.exe` 0x401250).
- **`break` or `return 0` in a `switch`.** When every case ends in `break` and `return 0` follows the `switch`, the zero is loaded after the registers are restored (`WndProc`, 0x401440).
- **Packed classes.** `Road::GetRecord` reads 4-byte members at 0x8a and 0x8e, so part of the engine was compiled with a packing of 2 or 1.

## Delphi 5

`Menu.exe` contains the text `Portions Copyright (c) 1983,99 Borland` and lists 129 units by name. `Contnrs` is among them, which Delphi 4 does not have, and `DsgnIntf`, which Delphi 6 replaced.

A program that uses the same Borland units was compiled with Delphi 5 and its functions were looked up in `Menu.exe`, with every address left open:

| Units | Found |
|---|---|
| Release version, `Lib` | 291 of 1,644 |
| **Release version, `Lib\Debug`** | **2,003 of 2,004** |
| Update Pack 1, `Lib\Debug` | 1,996 of 2,006 |

So Davilex linked Borland's debug units, and had not installed the update. The one function that is missing, `System.@VarFromWStr`, differs in every version we tried: OPEN.

### Options

`dcc32 -$O- -$W+ -$R+ -$Q+ -$C+`: no optimizer, stack frames, and checks of ranges, overflow and assertions.

CONFIRMED for the units in `src/menu` that match with them, such as `DisplayModeUtils` (0x47ad6c). Its code has the calls to `@BoundErr`, `@IntOver` and `@Assert`, and keeps every variable in memory. For the other units it is STRONGLY SUPPORTED: they come from the same project, and their code looks the same, but a unit can set its own options.

The source was in `D:\aVak\source`: assertions store the path. Davilex's own components were in `d:\entertainmentlib`. `tools/delphi/dcc.sh` gives the compiler the same paths.

### The borders of the units

The program starts with a table that has two routines for each of its 129 units, initialization and finalization. Delphi puts them last in the unit, so each function belongs to exactly one unit (`Image.units` in `tools/delphi/image.py`).

### DelphiX

DelphiX is a free DirectX library by Hiroyuki Hori. Version 2000.07.17, his own release, was compiled with `-$O- -$W+` and compared with `Menu.exe`:

| Unit in `Menu.exe` | Result |
|---|---|
| `DIB` | CONFIRMED: 49 of 82 functions, 6,200 bytes, are the same apart from addresses |
| `DXClass` | CONFIRMED: `FreeLibList` (0x465e8c) and `InitCosinTable` (0x465e38) are the same. The unit also has 110 names of DirectDraw errors, which 2000.07.17 keeps in `DXETable` |
| `DXSounds` | STRONGLY SUPPORTED: only its end is in the program (0x465f78), which frees two objects as `DXSounds.pas` does |

So these units do not count. No code of `Wave` was found. The names of `DXClass` and `DXSounds` follow from the order in which the program starts its units.

**The game has another version of `DIB`.** `TDIB` is 8 bytes larger, `TDIB.Create` sets a member at 0x84 to 0x20000000, and functions such as 0x45ea24, 0x45eaf8, 0x45ec9c and 0x45ef40 have no counterpart. `Menu.exe` is dated 30 March 2000, so it is an earlier release, or Davilex changed it: OPEN. An older DelphiX would tell. If Davilex wrote those functions, they should count.

The later [unDelphiX](https://github.com/danielmarschall/unDelphiX) is further away: 42 of 84 functions.

### Set-up

Copy `Runimage/Delphi50` from the Delphi 5 Professional or Enterprise CD to `toolchain/delphi5/`. `tools/delphi/dcc.sh` runs the compiler under Wine. It needs source files with Windows line endings; `.gitattributes` takes care of that.
