# Stage 4: gamez/zUtil

Files: `src/gamez/zUtil/zutil.h`, `util_output.cpp`, `util_memcard.cpp` (`util_bufio.cpp`,
`util_sonyio.cpp`, `util_stable.cpp` and the other headers needed nothing). Map rows: 63 exact,
22 deviating, 2 new, 3 removed (`notes/small-2.md`; after the coordinator's settlement of 2026-11-28 below). Worker `socom-release-stage4-w6`, 2026-11-28.

Second agent: `socom-release-stage4-check-k8`, 2026-11-28: one fault (the empty 0x31b3a0 is zUtilInit, not DumpLog), corrected by the worker; with that, matches the release.

Method: both executables' instructions side by side (objdump of the pinned toolchain over the
module's ranges, read-only; callees and data mapped through `function-map.tsv` and
`data-map.tsv`; gp-relative statics scanned over the whole release image); strings read from the
images. Addresses without a tag are the prototype's.

## Layouts

No layout changed. `CMemCard` (40 bytes): `m_card_port` +0x20 and `m_card_slot` +0x24 in both
(every card call). Its three statics keep their order (`m_initcount`, `m_mod_mcman`,
`m_mod_mcserv` at gp-25064 / -25060 / -25056 (release), 0x48e488..0x48e490 (release)).
`theGame.m_menuState` stays at theGame+0x7c (0x48ef2c (release), 0x476fdc), the object every
new error event goes to.

`CIOPManager::RebootMode` gains two values (zutil.h, a `release:` comment at each):

| value | name | evidence |
|---|---|---|
| 4 | `MainMenu` | UIRebootIOP 0x1d1740 (release) compares its argument with "Singleplayer", "Multiplayer", "NetConfig" (1 to 3, the existing names) and "MainMenu" (0x463978 (release)) for 4 |
| 5 | `Shutdown` (guess: the name) | passed only by zSysShutdown 0x30c310 (release); RebootIOP returns after the PreReboot callbacks for it (0x30c480 (release)) |

## Deviating functions

| release | prototype | function | what changed | source now |
|---|---|---|---|---|
| 0x31b390 | 0x3044e0 | `zUtilUninit` | `jr ra; nop`: no log object to delete | empty |
| 0x31b3a0 | 0x304510 | `zUtilInit` | `jr ra; nop`: no COutput made, `debug` not set; main still calls it with `gopt.doLog ? "ftslog.txt" : NULL` (0x141674..0x14168c (release), the prototype's 0x140d88..0x140da0) | empty |
| 0x31d6c0 | 0x306870 | `CMemCardIO::fflush` | a refused `sceMcFlush` calls `theGame.m_menuState.RunEventAnim("MEMCARD_ERROR", NULL)` (0x4704a8 (release)) | the event, then return |
| 0x31d710 | 0x3068a0 | `CMemCardIO::fwrite` | the same after `sceMcWrite` | the same, returns 0 |
| 0x31d780 | 0x306900 | `CMemCardIO::fread` | after `sceMcRead` | the same |
| 0x31d800 | 0x306970 | `CMemCardIO::fseek` | after `sceMcSeek` | the same |
| 0x31d8a0 | 0x3069f0 | `CMemCardIO::ftell` | after `sceMcSeek` | the same |
| 0x31d940 | 0x306a70 | `CMemCardIO::Close` | after `sceMcClose` (the descriptor stays) | the same |
| 0x31d9c0 | 0x306ad0 | `CMemCardIO::Open` | after `sceMcOpen` and `sceMcGetDir` (the delete is not tested) | the same |
| 0x31db60 | 0x306c40 | `CMemCard::chdir` | after a refused `sceMcChdir` (false); after the sync it answers true whatever the result, and raises the event when the result is not 0 (was `result == 0`) | the same |
| 0x31dbf0 | 0x306ca0 | `CMemCard::mkdir` | as chdir, but no event for -4 (the directory exists) | the same |
| 0x31dc80 | 0x306cf0 | `CMemCard::Exists` | after `sceMcGetDir` | the same |
| 0x31dd10 | 0x306d60 | `CMemCard::CreateIconFiles` | title "SOCOM: U.S. Navy SEALs" (@1518 0x4704c0 (release), was "SOCOM:2002 Public Beta"), the second title line at byte 12 (was 20, 0x31de0c (release)); the event after each refused `sceMcOpen` / `sceMcWrite` / `sceMcClose` (six places; not after a failed descriptor, a failed sync result or a missing disc file) | the same |
| 0x31e2a0 | 0x307260 | `CMemCard::GetFreeSpace` | after `sceMcGetInfo` | the same |
| 0x31e310 | 0x3072c0 | `CMemCard::Format` | after `sceMcFormat` | the same |
| 0x31e500 | 0x307310 | `CMemCard::IsFormatted` | after `sceMcGetInfo` (returns the value so far) | the same |
| 0x31e5b0 | 0x3073a0 | `CMemCard::IsInserted` | the same | the same |
| 0x31e680 | 0x307450 | `CMemCard::LoadConfig` | a successful load raises "LOADED_FROM_MEMCARD" (0x470520 (release), new data row); the failure path as before | the same; still returns the load's bool (the release returns RunEventAnim's v0 on both paths; no caller reads it) |
| 0x31e750 | 0x307500 | `CMemCard::LoadGame` | no tail call: a failed load raises the error event | the same |
| 0x31e7a0 | 0x307520 | `CMemCard::SaveGame` | the same for Save | the same |
| 0x31e800 | 0x307550 | `CMemCard::Uninit` | `sceMcEnd()` (0x170a38 (release), Sony libmc, exact pair) before each of the two unloads | the same |
| 0x31e960 | 0x3075c0 | `CMemCard::Init` | the first Init still loads MCMAN / MCSERV (unless `zSys.memIrxLoaded`) and calls `sceMcInit`; the two-try `sceMcGetInfo` format loop and the early return for later calls are gone: every Init calls `theMemCard.CheckCard(false)` four times, then `sceMcSync(0, ...)` | the same |

The error event is written out at each call, as the release repeats it inline (no helper exists
in either executable).

## New functions

| release | name | what it does | source |
|---|---|---|---|
| 0x31e370 | `CMemCard::CheckCard(bool)` (name: the user's decision, row 204) | asks for the type of the card in this card's slot (+0x24) on a port that a static flips between 0 and 1 after every answer; true when the sync result is -1 or -2 (a new card) and the type is 2. With `false` (Init, ReInit) it waits for the answer; with `true` (UIMC_Changed 0x1d36b0 (release), zAnim) it polls: `sceMcSync(1)` 0 answers false, 1 reads the answer, -1 starts the next ask. A refused `sceMcGetInfo` raises the error event. The port flag flips by `^= 1` after a polled answer and by `!` after a waited one (0x31e444 / 0x31e4dc (release)) | util_memcard.cpp, between IsFormatted and Format (the file runs high to low) |
| 0x31e880 | `CMemCard::ReInit()` (static; name: the user's decision, row 205) | when an Init is open (`m_initcount > 0`): the count set to 0, Init's body (inline), the count restored; caller the menu state's IOP reboot handler (0x39635c (release), st_menu.cpp), which passes no object | util_memcard.cpp, between Init and Uninit; written as a call of `theMemCard.Init()` |

Both are declared in zutil.h.

Names brought to the user's decisions on 2026-12-04 (rows 204, 205).

## Removed functions

| prototype | function | why |
|---|---|---|
| 0x304390 | `COutput::DumpLog` | main's call, guarded by gopt.dumpLog (0x140d6c..0x140d80), is gone; it was empty |
| 0x3043a0 | `COutput::COutput` | its only caller zUtilInit no longer makes the log object |
| 0x304320 | `COutput::~COutput` | its only caller zUtilUninit is empty |

Definitions and declarations deleted; the fences stay with their `release: removed` marks.
`COutput` keeps only the prototype's two members (nothing reads them); zutil.h declares zUtilInit, no longer DumpLog.

**Corrected after the second agent (socom-release-stage4-check-k8):** the first version took the empty 0x31b3a0 (release) for `DumpLog` (the map's old exact pair, resting on two empty bodies) and removed `zUtilInit`. It is `zUtilInit`: main calls it unconditionally with the doLog argument at the prototype's place, the guarded DumpLog call is gone, and the address order agrees (zUtilUninit 0x31b390, 0x31b3a0, remove_if 0x31b3b0 (release); the prototype's 0x3044e0, 0x304510, 0x304560; nothing where DumpLog stood before the COutput constructor). The coordinator settled the pair (deviating) and DumpLog (removed); the source and marks follow.

## Statics and data

| row | object | source |
|---|---|---|
| removed 0x47659c | `debug`, the log object pointer | definition and declaration deleted; removed mark at its fence |
| deviating 0x459710 / 0x4704c0 (@1518) | the icon title | CreateIconFiles' mark |
| new 0x470520 | "LOADED_FROM_MEMCARD" | LoadConfig's mark |
| new 0x48e498, 0x48e49c, 0x48e4a0 | CheckCard's `cmd`, `result`, `type` | function-local statics of CheckCard (guess: local, each used only there), named in its mark |
| - (inside the row of `m_mod_mcserv`, size 4..20) 0x48e494 | CheckCard's `port` | the same |
| size-only | `@1255` (the icon names), `m_mod_mcserv` | no mark |

## Touched outside the module

- `src/gamez/zSystem/zsys_init.cpp` (zSystem, checked): its two waiting casts `(CIOPManager::RebootMode)5`
  now `CIOPManager::Shutdown`; the comments say so; the zSystem and zGame notes' waiting lines
  marked done.
- `port/compat/libmc.c`, `port/compat/include/libmc.h`: `int sceMcEnd(void)`, which the release's
  Uninit newly calls. Sony's (0x170a38 (release)) deletes the library's semaphore when it has one
  and answers 1; the layer has none and answers 1.

## Other modules must follow

- **gamez/zAnim** (`zanim_menu.cpp`): `UIRebootIOP` (0x1d1740 (release)) picks the mode from its
  string argument ("Singleplayer" 1, "Multiplayer" 2, "NetConfig" 3, "MainMenu" 4, else 1); the
  source passes 2. `UIMC_Changed` (0x1d36b0 (release), new) is `theMemCard.CheckCard(true)`.
  Done (zAnim part C, 2026-12-04: `stage4-zAnim-c.md`).
- **Apps/FTS/state** (`st_menu.cpp`): the IOP reboot handler (0x396330 (release)) calls
  `CMemCard::ReInit()` (0x39635c (release)).
- The UI callers of Init / Uninit: CGameMenu::LoadFromDesign also calls them in the release
  (small-2.md; zUI). Done (zUI part B: USES_MEMCARD).

## Behaviour risks for stage 5

- Every refused card call now runs the menus' MEMCARD_ERROR animation; in the port the layer
  answers -100 for every call before a bound client (libmc.c), so a card call made before Init
  binds would show the error; a failed bind shows it four times on every Init (the four CheckCard
  asks).
- Init now polls the card four times on every call (not only the first) and waits once; CheckCard
  alternates the port between 0 and 1, so it asks slot `m_card_slot` of both ports in turn.
- mkdir and chdir answer true even when the card refused the result (the caller sees success,
  the error animation runs): a menu script that branches on chdir can write a save into the card's
  current directory (the release's own behaviour).
- A successful options load runs the LOADED_FROM_MEMCARD animation.
- The icon title reads "SOCOM: U.S. Navy SEALs" in the card browser.

## Corrected on the way, not release changes

None.

## Checks

- `python tools/release/srcmarks.py --check gamez/zUtil`: ok (6 data, 22 deviating, 2 new, 3
  removed, 2 size-only); `--all`: every listed module ok.
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain, whole tree): `units total 241 ok 241 fail 0`.
- Link (`port/tools/link.sh`, own build directory): `link: exit=0 undefined=0 multiple=0`.
