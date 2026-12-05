# Stage 4: Apps/FTS (the top level)

Files: `src/Apps/FTS/main.cpp`, `options.cpp`, `aidemo.cpp` (`getopt.cpp` needed nothing; the
headers these files use belong to other modules: `zgame.h`, `zsys.h`, `fts_state.h`). Map rows: 19
exact, 22 deviating, 9 new, 3 removed (`notes/small-1.md`; 0x142e10 was unsure, settled by the coordinator on 2026-11-28). Worker
`socom-release-stage4-w6`, 2026-11-28.

Second agent: `socom-release-stage4-check-k8`, 2026-11-28: one fault (main must call zUtilInit; DumpLog is the removed one), corrected by the worker; with that, matches the release.

Method: both executables' instructions side by side (objdump of the pinned toolchain over the
module's ranges, read-only; callees and data mapped through `function-map.tsv` and
`data-map.tsv`; gp-relative and absolute data references scanned over the whole release image);
strings and tables read from the images. Addresses without a tag are the prototype's.

## Layouts

### COurGame (`theGame`, 0x48eeb0 (release), data row `deviating`; class in zgame.h)

From `__sinit_main.cpp` 0x481300 (release) and `~COurGame` 0x1401e0 (release):

| prototype | release | member | evidence |
|---|---|---|---|
| +0 | +0 | CGame | the same constructor call, the COurGame table stored at +0 |
| +124 | +124 | `m_menuState` (CMenuState, 100 bytes) | `__ct__10CMenuStateFv` at +124; the memory-card error events use theGame+0x7c (0x48ef2c (release)) |
| +224 | +224 | `m_loadState` | constructor at +224 |
| +256 | +256 | `m_coreState` (CCoreState: 192 bytes, now 208) | constructor at +256; the next member moved by 16 |
| +448 | +464 | `m_exitState` (moved) | `__ct__10CExitStateFv` at +464 (0x481404 (release)) |
| +472 | +488 | `m_MPexitState` (moved) | `__ct__12CMPExitStateFv` at +488 |
| +496 | +512 | `m_cinematicSubState` (moved; CCinematicState: 32 bytes, now 36) | the inline constructor at +512 (same stores, last at +28); `__dt__15CCinematicStateFv` at +512 |
| - | +548 | a CShutdownState (new; no member name known) | constructor 0x432810 (release) at +548; the destructor resets its table at +548 and frees +552 |
| - | +556 | a CRebootState (new) | constructor 0x43d500 (release) at +556; freed +560 |

Size 564 (was 528). The two new members are not written: their classes are another unit's
(below), and a member of an undeclared class cannot be. zgame.h is unchanged; the growth of
CCoreState and CCinematicState belongs to Apps/FTS/state. The mark at `theGame` (main.cpp) names
the layout.

### The pools (main.cpp; the template in zsys.h)

| prototype | release | object | records |
|---|---|---|---|
| - | 0x48ee20 | `twenty_pool` (new, `_zmalloc<twenty>`) | 4700 of 20 bytes |
| - | 0x48ee40 | `sixteen_pool` (new, `_zmalloc<sixteen>`) | 12500 of 16 bytes |
| 0x476f10 | 0x48ee60 | `twelve_pool` | 8000 (was 0x10000) |
| 0x476f30 | 0x48ee80 | `four_pool` | 11350 (was 8192) |

Constructed in that order by `__sinit_main.cpp` (0x481380..0x4813b0 (release)), the order of
their definitions. `sixteen` and `twenty` (16 and 20 bytes, a `next` link first) are defined in
main.cpp (guess: the names, after four / twelve, and the words past the link). The 32-byte
`_zmalloc` layout is unchanged (`m_page` +0, `m_head` +4, `m_tail` +8, `m_bytes` +0xc, `m_size`
+0x10, `m_count` +0x14, `m_peak` +0x18, `m_overflow` +0x1c: operator new / delete 0x141930 /
0x141780 (release)); its members are now public (`port: unproven access`: operator delete reads
them).

## Deviating functions

| release | prototype | function | what changed | source now |
|---|---|---|---|---|
| 0x140610 | 0x140550 | `COurGame::StartEngine` | no `CVideo::RestoreImage("RUN\\LOADING.RAW")` (RebootIOP shows it, with this string @2749 0x46f880 (release)); `zVid_Swap(false, true)`; after the clock seed two `CValve::Create(name, 31, VTYPE_PERM)`: "R_NAME_SIZE" (0x45ce78 (release): the literal's bytes really start there, after "default") and "MAX_CHAT_TEXT_LENGTH" (0x45ce90 (release)) | the same; the earlier compile-only swap edit is now marked |
| 0x141630 | 0x140d00 | `main` | no `if (m_menuState.m_skip) { CSnd::Close(); zSysPostInit(); CSnd::UIOpen(); }`; no `if (gopt.dumpLog) COutput::DumpLog("ftslog.txt")` (0x140d6c..0x140d80); `zUtilInit(gopt.doLog ? "ftslog.txt" : NULL)` as before (0x141674..0x14168c (release); zUtilInit is now empty, zUtil) | the same |
| 0x141930 | 0x140ef0 | `operator new` | the pool picked by the size (20, 16, 12, 4, in that order), its acquire inline; another size or an empty pool goes to `_new` | a switch on the size |
| 0x141780 | 0x140e10 | `operator delete` | the pools only for an address below `zmalloc_pool_top` (0x48d208 (release)); twelve, sixteen, four, twenty in turn, each `release` inline; else `_delete` | the same; `_zmalloc::release`'s body written out per pool |
| 0x1735e0 | 0x173e30 | `process_arguments` (options.cpp) | the defaults, then a getopt loop over "m:" (@2877 0x460170 (release)) whose `-m` copies its argument into `theGame.m_menuState.m_DefaultMenu` (64 bytes, `strncpy`, 0x173654 (release)); then `SetAiEnabled(gopt.enableAi, true)` and Medius on; every other switch, every long option and the messages are gone | the same |

Compiler-made, no fence (srcmarks: "without source"), nothing to write: `~COurGame` (the new
members' destruction, operator delete inline), the five state / CSaferStr destructors (operator
delete now inline in the deleting destructors: the four pool range checks), the basic_string
instances and `allocator<char>::allocate` (operator new is called, no longer inlined, in the
string code; `allocate<char>` dispatches to the four acquires by size itself), the two
`init_page` and the four acquire (line tags, below), `__sinit_main.cpp`.

The `_zmalloc` template (zsys.h, the instances are main.cpp's): `init_page` takes the line tag 106
(was 0x4c) and raises `zmalloc_pool_top` to `end + 4` records when it is below `end = m_page +
m_size * sizeof(T)` (records, not bytes: 0x142338 (release) shifts m_size by 4 for four, by 8 for
sixteen; guess: the spelling); `acquire` takes 136 (was 0x5f); `release` is removed (inlined,
the map's two removed rows), its body in operator delete.

## New functions

| release | name | what it does | source |
|---|---|---|---|
| 0x1416d0 | `Reboot()` (guess: row 17, ok cell blank) | `zSysShutdown()`, `thePipe.Uninit()`, `scePadEnd()`, `sceCdInit(SCECdEXIT)`, `sceSifExitCmd()`, then `LoadExecPS2("cdrom0:\\SCUS_971.34;1", 2, {"-m", "dlgAfterErrorReboot.rdr"})` when `zSys.isCdBoot`, else the same with "host0:./ftsd0.elf"; callers zVid_Assert (0x31ee5c (release)) and CGameMenu::SwitchMenu (0x39ca10 (release), zUI) | main.cpp, between `operator delete[]` and `main` (the file runs high to low); the two argument arrays (0x48c680 / 0x48c688 (release), .sdata) as function-local statics (guess) |
| 0x140980 | `~CShutdownState` (guess: row 16) | compiler-made deleting destructor of theGame's member | comment-only mark in main.cpp above StartEngine |
| 0x140760 | `~CRebootState` (guess: row 15) | the same | the same |
| 0x142480, 0x1424c0, 0x142d80 | `_zmalloc<sixteen>` constructor, init_page, acquire (guess: the type name, rows 255, 256, 260) | the template's instances | comment-only marks at `sixteen_pool` |
| 0x142560, 0x1425a0, 0x142cf0 | `_zmalloc<twenty>` constructor, init_page, acquire (rows 257, 258, 259) | the same | at `twenty_pool` |

zvid_init.cpp declares `void Reboot();` locally (zVideo's waiting call, finished).

### CShutdownState and CRebootState

Not main.cpp's, and not any file of this module: their Init, Tick, UnInit and constructors are
units of their own in the release, CShutdownState at 0x432760..0x432888 (release) between the
Medius key functions (KM_GetSoftwareKeyPair 0x43263c (release)) and libptt (PTTServer_Init
0x432890 (release)), CRebootState at 0x43d460..0x43d578 (release) after the LPC voice code
(vparms 0x43cef0 (release)); their argument arrays 0x455cd0 / 0x455ce0 (release) lie among that
region's data. Only their deleting destructors are emitted in main.cpp (theGame's members), as
for the other states. Their tables are 0x48c5d0 and 0x48c600 (release), named in the destructor
marks. They wait for Apps/FTS/state (a file each, names unknown).

## Removed functions

| prototype | function | why |
|---|---|---|
| 0x17de80 | `ai::plot_tick` (aidemo.cpp) | its only caller CHUD::StatusLine is removed; it was a bare return |
| 0x140460, 0x1404b0 | `_zmalloc<four>::release`, `_zmalloc<twelve>::release` (compiler-made) | inlined into operator delete and the deleting destructors; deleted from the template |

## The unsure row (settled by the coordinator, 2026-11-28: deviating)

0x142e10 / 0x1417a0 `acquire__17_zmalloc<6twelve>FUi`: the same function, deviating by the line
tag only (95 -> 136, `imm-only`): `_malloc(12, "main.cpp", 136)` when the 12-byte page is empty;
called by `allocator<char>::allocate`'s size-12 branch (0x142c50 (release)) with twelve_pool
(0x48ee60 (release), which `__ct__17_zmalloc<6twelve>` builds with 8000 in `__sinit_main.cpp`
0x4813a0 (release)), as the prototype's is by allocate's first call with twelve_pool; the other
three acquires are malloc(4) 0x142ea0, malloc(16) 0x142d80 and malloc(20) 0x142cf0 (release).
Now a deviating compiler-made row (without source).

## Statics and data

| row | object | source |
|---|---|---|
| deviating 0x476f60 / 0x48eeb0 | `theGame` | layout above; mark at its fence |
| exact 0x476f50 / 0x48eea0 (@2613) | theGame's destructor registration link | no mark |
| new 0x48d204, 0x48ee00, 0x48ee10 | the unit's second `<iostream>` init object (std::__wInit; __nInit is 0x48d200) and the two objects' destructor links | the mark at `#include <iostream>` (below) |
| new 0x48d208 | `zmalloc_pool_top` | `void* zmalloc_pool_top;` (guess: the name and type) after that include, with a new mark; declared in zsys.h |
| new 0x48ee20 .. 0x48ee3c, 0x48ee40 .. 0x48ee5c | twenty_pool and sixteen_pool with their words | a new mark at each definition |
| exact 0x476f10 / 0x48ee60 `twelve_pool`, 0x476f30 / 0x48ee80 `four_pool` | the record counts change in `__sinit_main.cpp` only | no mark; a trailing comment names the count |
| new 0x48c5d0, 0x48c600 | the CShutdownState / CRebootState tables | the destructor marks |
| new 0x48c680, 0x48c688 | Reboot's argument arrays | Reboot's mark |
| new 0x45cf20, 0x45cf40 | Reboot's executables | Reboot's mark |
| new 0x45ce90 | "MAX_CHAT_TEXT_LENGTH" | StartEngine's mark (and "R_NAME_SIZE" 0x45ce78, no row) |
| removed 0x4444d0 (@2749) | "RUN\\LOADING.RAW" | StartEngine's mark; the release's 0x46f880 is zsys_init.cpp's new literal (RebootIOP, 0x30c69c (release)), marked there |
| deviating 0x448620 / 0x460170 (@2877) | the option string | process_arguments' mark |
| removed 0x448640 .. 0x4488f0 (@2878 .. @2924, 47 rows) | the long options, "Invalid video rate", the DI messages | process_arguments' mark |
| removed 0x4756e8 | `ai::visinfo` | definition (aidemo.cpp) and declaration (zseal.h) deleted; removed mark at its fence |
| size-only | `gopt`, the four_pool row | no mark |

The data-map findings of the first version (the pools' pairs, @2613, @2749) were settled by the
coordinator on 2026-11-28 and the marks follow the new rows. Still open, for the coordinator: the
new rows 0x48f0d4 (owner zui.cpp) and 0x48f0dc (owner zNetMedius.cpp) are theGame+548 and +556,
its two new state members (theGame is 564 bytes from 0x48eeb0); the pair of 0x48d200 (release)
with seal_ai.cpp's `init$localstatic4$next__7CAiPathFv` 0x475600 is wrong: 0x48d200 is this
unit's std::__nInit object (`__sinit_main.cpp` 0x48133c (release)).

### `<iostream>` (from the second agent)

The release's `__sinit_main.cpp` builds `std::__nInit` (0x48d200) and `std::__wInit` (0x48d204)
right after MultiplayerMsgStrings and before the pools (0x481338..0x481374 (release)), so the
release's main.cpp includes `<iostream>` there; the prototype's builds neither. main.cpp now has
`#include <iostream>` after MultiplayerMsgStrings' definition, so that the static-init order is the
release's: in the port it is a no-op (zutil.h already brings `<iostream>` in through
util_systemio.h), and the sweep and the link pass. `zmalloc_pool_top` moved after it, the .sbss
order (0x48d208 follows the two objects).

### What other code reaches inside theGame (from the second agent)

zgame.h is unchanged, and every source use of COurGame goes by member name, so the moved members
are sound for now: CCoreState::Load (exact, st_core.cpp, Apps/FTS/state) reads theGame +0x1e8
(`m_MPexitState`, was +0x1d8, 0x17c13c (release)); FadeToEndMissionTick (0x1f84b4.. (release))
+0x1d0 / +0x1e8; zAnim 0x1d3320 (release) +0x200; CGameMenu::SwitchMenu +0x224 (0x39c9e8
(release), the CShutdownState); RecoverFromNetError +0x22c (0x33d448 (release), the CRebootState).
This holds until Apps/FTS/state writes the two classes and COurGame's members.

### What the two new states do (from the second agent)

CShutdownState::Init (0x432780 (release)) does not shut down: after the same IOP / pipe / pad / CD
/ SIF teardown as Reboot it launches "cdrom0:\NTGUI.ELF;1". CRebootState::Init (0x43d480
(release)) launches the game's own executable with `{"-m", "dlgAfterReboot.rdr"}`.
## Touched outside the module

- `src/gamez/zSystem/zsys.h` (zSystem, checked): the `_zmalloc` template's line tags, the
  `zmalloc_pool_top` raise in `init_page`, `release` deleted, the members public; `extern void*
  zmalloc_pool_top`. Comments, no marks (the instances are main.cpp's compiler-made rows).
- `src/gamez/zVideo/zvid_init.cpp` (zVideo, checked): zVid_Assert calls `Reboot()` (its waiting
  comment), the mark's "not written yet" words dropped, a local declaration of Reboot.
- `src/gamez/zSeal/zseal.h` (zSeal, not worked): the declarations of `ai::plot_tick` and
  `ai::visinfo` deleted (removed functions' and data's declarations).
- `src/Apps/FTS/hud/hud_devtext.cpp` (Apps/FTS/hud, not worked; CHUD::StatusLine, removed in the
  release): the `ai::plot_tick` call deleted, `if (ai::visinfo)` now `if (0)`: compile fixes,
  `port:` comments, no marks. Out of date since Apps/FTS/hud part B (2026-12-04): the file now
  holds only its fences and removed marks.
- `port/test-hooks/sp/hook_sp.cpp`: `-DSP_VISINFO` no longer sets `ai::visinfo` (gone); the trace
  drops it.
- `src/gamez/zSystem/zsys_init.cpp` (zSystem, checked): a `release 0x46f880: new` mark at RebootIOP's
  `RestoreImage("RUN\\LOADING.RAW")`, the literal's new row (the coordinator moved it there from main.cpp's
  removed @2749).
- The notes of zGame, zSystem and zVideo: their waiting lines for this module marked done.

## Other modules must follow

- **Apps/FTS/state**: CShutdownState and CRebootState (above), then COurGame's two members at
  +548 / +556 (zgame.h); CCoreState 208 bytes, CCinematicState 36; CMenuState::Init / UnInit call
  `zSysFifoSetMenuMode(true / false)`; CCoreState::Tick clears `zVid.blankDisplay`,
  CCinematicState sets it and calls `zVid_SetOffset` / `zVid_SetScissorRect`, its Tick's flag
  (stage4-zVideo.md); the menu state's IOP reboot handler calls `CMemCard::ReInit()`; the
  `friend int main` / "main reads m_skip" comments in zgame.h and fts_state.h are stale (main no
  longer reads it).
- **gamez/zUI** (`zui.cpp`): CGameMenu::SwitchMenu calls Reboot (0x39ca10 (release)); something
  there uses theGame's CShutdownState (0x48f0d4 (release)). Done (zUI part B: REBOOT and SHUTDOWN).
- **gamez/zNetwork** (`zNetMedius.cpp`): uses theGame's CRebootState (0x48f0dc (release)).
- **Apps/FTS/hud**: CHUD::StatusLine is removed (its compile fixes go with it). Done (Apps/FTS/hud part B, 2026-12-04).

None of the zSysFifoSetMenuMode, zSysShutdown, zVid_SetOffset / zVid_SetScissorRect or
blankDisplay sites is in this module's files except Reboot's zSysShutdown (done).

## Behaviour risks for stage 5

- A failed zVid_Assert (the seven debug allocators' out-of-memory checks) now tears down the IOP
  side, the pads, the CD and the SIF and calls the real LoadExecPS2 ("cdrom0:\SCUS_971.34;1" on a disc
  boot, else "host0:./ftsd0.elf"): the emulated machine leaves the port.
- The loading screen is no longer drawn by StartEngine (RebootIOP does it, zSystem).
- The pools changed: 16- and 20-byte allocations now come from pools; twelve_pool shrinks from
  65536 to 8000 records, four_pool grows; the pool mark makes every heap address below it try the four
  page ranges first.
- Only `-m` is read from the command line (below).
- The main menu's skip path no longer restarts the sound after zSysInit.
- Two permanent valves R_NAME_SIZE and MAX_CHAT_TEXT_LENGTH hold 31 from the start.

## What the port's run and test flow loses

Only `-m` is parsed now, as in the release; getopt prints "option not found" for anything else and
goes on. So:

- the port's `-f` status-line switch does nothing (`gopt.doStatusLine` stays off; CHUD::StatusLine
  itself is removed in the release and, since Apps/FTS/hud part B (2026-12-04), in the source);
- the test hooks' game arguments `--nodie --nosee` (`port/test-hooks/README.md` line 40, the
  `lightspot` hook booted with `-GameArgs '--nodie --nosee'`) are no longer honoured: the player
  can die and be seen;
- every other long option (`--nomenu`, `--ammo`, `--noenemy` ...) is gone too;
- only `-DSP_GOPT` in `hook_sp.cpp` still sets `gopt.doStatusLine` (and `-DSP_VISINFO` does nothing).

Both are used in the user's workflow: a test that relied on them needs another switch (a hook or a
port-only option) before stage 5.

## Corrected on the way, not release changes

None.

## Checks

- `python tools/release/srcmarks.py --check Apps/FTS`: ok (76 data, 5 deviating, 9 new, 1
  removed, 2 size-only, 19 without source); `--check gamez/zSystem`: ok; `--all`: every listed module ok.
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain, whole tree): `units total 241 ok 241 fail 0`.
- Link (`port/tools/link.sh`, own build directory): `link: exit=0 undefined=0 multiple=0`.
