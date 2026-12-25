# Stage 4: Apps/FTS, the program's start (SOCOM 2 prototype)

Files: `src/Apps/FTS/main.cpp`, `mem_overload.cpp` (new), `options.cpp`, and SOCOM 1's `getopt.cpp` (nothing left in it) and `aidemo.cpp` (unchanged, empty since the release). Map rows:
28 deviating, 17 new, 11 removed, 10 exact. Written 2026-12-24.

Second agent (2026-12-24): no fault. `main`, `StartEngine`, `process_arguments`, `DeleteOptions`, `mem_overload.cpp` and the static initialisers read beside the target, `main` and `StartEngine` run again; no block in `src` or
`port` is freed by the wrong partner. Not measured: the memory used now that list nodes come from `malloc` and the pools take 495 KB: to look at in the first boot.

Method: every deviating and new function read in the instructions of `s2_proto.elf`, then run against our compiled source (see "Checks"). Ghidra read-only. Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**Memory.** `operator new` and `delete` (0x181a00, 0x181580) are the library's: `malloc` and `free`, with the new handler. They ask no pool any more and give no file and line. SOCOM 1's four pools of
small blocks moved to `mem_overload.cpp` and got two sisters: 24, 20, 16, 12, 8 and 4 bytes with 1300, 4700, 13500, 7000, 3000 and 11350 records. `_zstrdup` (0x4fe590) takes a block of them for a
text of up to 24 bytes with its end, the next multiple of four; a longer text goes to `_strdup`. `_zfree` (0x4fe630) gives a block back to its pool, any other to `_free`. Each pool counts what it gave and took.

What differs from SOCOM 1 for a caller of `operator new`:
- alignment: 16 bytes for every size, in the target (its `malloc`) and here (newlib's); a pool's block of SOCOM 1 had 4 or 8. The blocks of `_zstrdup` still have 4 only;
- clearing: none in either. A block of a pool holds old data as well: only the pools' pages are cleared, once;
- size 0 is taken as 1;
- no memory: the new handler is called and `malloc` asked again. The handler is `std::__throw_bad_alloc` from the start, which ends the program with a message. The target can return NULL when the
  handler is taken away and the flag at 0x505b88 is off, which nothing in it does; ours ends the program in that case too.

**Options** (`options.cpp`, 0x4b0dc0). They are a `COptions` now: from the command line or from `ftsxp.rdr`, taken by `RebootIOP`'s first boot, given up by `main` (0x4b0e60). Only one is left,
`--menu_state <dialog>`, SOCOM 1's `-m`. `getopt` is gone, and with it the switches of `gopt` but `doHud`, a byte of its own (0x558c0c).

**`main`** (0x180d70). It keeps the program's name for the reboot, calls `recoGrabMemory` itself (was in `zSysInit`), and sets the UI variable `VERSION_STRING` to "SOCOM 2 v0001 17:30:02 Aug 18 2003".
No log file. The frame is called through `COurGame`'s table (its slot +0x1c, new).

**`StartEngine`** (0x180550). No random seed (`RebootIOP` sets it); `MAX_CHAT_TEXT_LENGTH` is 99 (was 31).

**Moved:** `Reboot` is `state/st_reboot.cpp`'s. **`COurGame`** has a constructor (0x180650) that builds the states one after another.

## Guesses

- `g` names: `gOptions` (0x559da8), `gProgramName` (0x559998). The pools' counts `m_allocs`, `m_frees`. The records' names `eight`, `sixteen`, `twenty`, `twentyfour` follow SOCOM 1's `four` and `twelve`.
- `_zmalloc::take` and `give`: SOCOM 1's `acquire` and `release`, which are in line in the target. They have other names here only because `srcmarks.py` reports a use of a removed function's name.

## Quirks of the target kept in the source

- `init_page`: the end of a page is counted in records of `count * size` where bytes are meant, so the mark `zmalloc_pool_top` stands far above the pools and `_zfree` looks into all six for nearly every block. Only slower.
- The states of `theGame` are built before the pools: their names find empty pools and come from the heap. `_zfree` gives them back there.

## Where the source stands apart from the map

- 0x4b0e60 is `COptions::~COptions` in `approved-names.tsv`. The function takes no object: it deletes `gOptions`. It is `DeleteOptions` here.
- `gOptions` (0x559da8) and `doHud` (0x558c0c) have no row in `data-map.tsv`: no mark, only comments. The map calls `main.cpp`'s string table removed; it is there (0x55a310) and stands in the source.
- `gopt` still exists, `interim`: `Apps/FTS/game` (`database.cpp`, `thezoom.cpp`), `hud_newhudmap.cpp` and `st_core.cpp` ask its switches.

## The port

- `-m` and `-f` are taken as before; `--menu_state` works too. Both are registered for both of `RebootIOP`'s calls: else the first one looks for a file of the value's name. `-f` does nothing (the
  status line is gone since the release). `ftsxp.rdr` is not on the disc: without it nothing happens.
- The program reloads itself as `cdrom0:\SCUS_971.34;1` with `-m`, as long as the disc is SOCOM 1's (`SCUS_973.68`, `--menu_state` in the target).

## Touched outside the module

- `zSystem/zsys.h`: `_zfree` and `_zstrdup` are declarations now, the pools' template and records are gone from it. `zNetwork/zNetDme.cpp`: file and line in one call of `_zfree`.
- Settled of other notes: `stage4-zSystem.md` (`operator new` and `delete`; the interim `_zfree`, `_zstrdup`), `stage4-zInput.md` (`scePadEnd` in the reboot).

## Checks

- Compile sweeps, fail 0: every directory of `src` with units, 280 units, after the last change of a header. The test hooks compile as before.
- `srcmarks.py --lane apache-proto --check Apps/FTS`: ok (with this module not in `stage4-modules.tsv`). `srcmarks.py --all`: SOCOM 2 lane 0 findings, also with both modules in the list; release lane two, `stage4-state.md` says why. `literals.py`: 1116 literals, 0 off.
- The target's instructions against our compiled source in the emulator, raw 32-bit words, no tolerance, 0 differences:
  - `operator new` and `delete`, `_zstrdup`, `_zfree`: 8 histories of 700 steps: `new` with 0, 1, 2, 8, 15, 16, 17, 100 and 65536 bytes, texts of 0 to 25, 40 and 300 characters (so every pool and both sides of each limit), blocks given back in any order, pools run dry, no memory left, the handler set and not set. Compared: which
    pool, the text, the counts, the alignment of the addresses.
  - `StartEngine`, `StopEngine`, `StartPlay`, `StopPlay`, `main` with command lines, the option's function; `COurGame`'s constructor with all states on memory filled with two patterns. The first thing of `main` is the program's name.
- Set for the target before a run of `main`: the word of `theGame`'s table (0x5534e0), as its start-up code does. The names of the option (`-m`, `--menu_state`) and of the program (`SCUS_971.34`, `SCUS_973.68`) were taken for equal.
- Only read: `process_arguments` and `DeleteOptions` (the map of the options is the library's), the static initialisers.
- Controls: single instructions of the target altered, the same seeds as the run. For the allocator all of its instructions; for the rest 135 in 7 functions. What nothing noticed: the address of an object of which only one exists,
  given to a stand-in; the thread's number, always 0 here; the table a base class stores before the derived one; an empty constructor's call; a limit of 64 that no name reaches; in the allocator registers saved and never read again, the mark
  that ends the pools as raised by a pool other than the largest, stores of 0 into cleared pages. One hole was closed: the program's name was not compared at first.
- Stand-ins on both sides, so not tested here: `malloc`, `free`, `_calloc`, `std::__throw_bad_alloc`, `zSysInit`, `recoGrabMemory`, `mwInit`, `zUtilInit`, `CGame`, `CValve`, `CUIVarManager`, `COptions`, `theLobby`, threads.
- Not run on the console or in PCSX2.
