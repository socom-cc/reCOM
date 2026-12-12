# Stage 4: gamez/zSystem

Files: `src/gamez/zSystem/zsys.h`, `zsys_bench.h`, `zsys_bench.cpp`, `zsys_init.cpp`,
`zsys_memory.cpp`, `zsys_sched.cpp`, `zsys_spr.cpp`, `zsys_trc.cpp`. Map rows: 43 exact, 19
deviating, 3 new, 5 removed (`notes/small-1.md`). The two headset helpers 0x30ad00 / 0x30ad30
(release) that RebootIOP calls were written with this module but belong to Apps/FTS (below).
Also touched: `src/Apps/FTS/game/headset.cpp`, `src/gamez/zFTS/zfts.h`. Worker `socom-release-stage4-w5`, 2026-11-28. Second agent: `socom-release-stage4-check-k7`, 2026-11-28: matches the release.

Method: both executables' instructions side by side (Ghidra, read-only, `program` named on every
call; word diffs of equal-sized pairs from the loaded images), every callee and data address
mapped through `function-map.tsv` and `data-map.tsv`; strings and tables read from the images.
Addresses without a tag are the prototype's.

## Layouts

No type of the module changed its layout. `_zsys_public` (`zSys`, exact): `isCdBoot` +0x1d,
`cdSounds` +0x1e, `memIrxLoaded` +0x1f, `timerTicksPerSecond` +0x20, `timerScale` +0x24 in both
(RebootIOP, zSysReset, 0x30be90 (release)). `CBench` and `CTTY` lose every member (below).

## Deviating functions

| release | prototype | function | what changed | source now |
|---|---|---|---|---|
| 0x30bcf0 | 0x2f4830 | `_new` | zVid_Assert line tag 0x210 (was 0x20c) | the tag |
| 0x30bc40 | 0x2f4780 | `_new_vec` | 0x238 (was 0x231) | the tag |
| 0x30bbd0 | 0x2f4710 | `_malloc` | 0x24d (was 0x243) | the tag |
| 0x30bb60 | 0x2f46a0 | `_memalign` | 0x262 (was 0x255) | the tag |
| 0x30baf0 | 0x2f4630 | `_realloc` | 0x27b (was 0x26b) | the tag |
| 0x30ba70 | 0x2f45b0 | `_calloc` | 0x294 (was 0x281) | the tag |
| 0x30b9e0 | 0x2f4520 | `_strdup` | 0x2aa (was 0x294) | the tag |
| 0x30ad40 | 0x2f37d0 | `~CSched_Task` | `_free` line tag 0x180 (was 0x169) | the tag |
| 0x30b210 | 0x2f3b10 | `_task_cleanup` | the inlined destructor's tag only | source unchanged (mark says so) |
| 0x30b4f0 | 0x2f3e90 | `CSched_Manager::AddTask` | `_free` / `_strdup` tags 398 / 399 (were 375 / 376) | the tags |
| 0x30b280 | 0x2f3b80 | `CSched_Manager::Clear` | the running tasks deleted and erased as before, then `ClearFreeList(false)` (0x30b320 (release)) instead of the inline free-list walk | calls ClearFreeList(false) |
| 0x30af50 | 0x2f39e0 | `CSched_Manager::ClearFreeList` | with `emptyList`, after the `remove_if` erase, a second block (0x30afd4..0x30b15c (release)): a local `list<CSched_Task*>` (ctor 0x17bd90 (release)), every task pushed onto it, the task list erased, every pointer pushed back, the local list erased; then the free list as before | the same: the task list rebuilt in the same order on new nodes |
| 0x30bf10 | 0x2f49d0 | `zSysReset` | no `sceSifInitRpc(0)` (0x2f49e8); the rest equal | the call deleted |
| 0x30c360 | 0x2f4df0 | `zSysInit` | after `RebootIOP(FirstBoot)` only `recoGrabMemory` (0x353110 (release)): the BuildTOC test, `AddDmacHandler(15, InterruptDmacBusError)` and `EnableIntc(15)` gone | as the release |
| 0x30c3c0 | 0x2f4e90 | `CIOPManager::RebootIOP` | taken ahead of the module (stage4-zGame.md); read again whole against 0x30c3c0..0x30c920 (release): it matches with the parts finished here | `HeadsetAudioShutdown()` after the first `sceSifInitRpc(0)` (0x30c4b4 (release)); `HeadsetAudioInit()` after LGAUD.IRX in modes 1 and 2 (0x30c7f0, 0x30c87c (release)); `zVid_Swap(true, false)` (0x30c6a4 (release)); the 8-entry table, its first entry then 7 more (`sltiu s0, 7`, 0x30c6fc (release)); the mark lost its waiting words |
| 0x30cfb0 | 0x2f5900 | `zSysFifoKick` | after SADR / QWC: when the static 0x48e404 (release) is set and VIF1's channel runs (D1_CHCR STR, 0x30d0b8 (release)), wait until the drain TADR equals fromSPR's MADR (ring empty); set and not running: no wait; clear: the prototype's wait for room | the same (`fifoMenuMode`) |
| 0x30d130 | 0x2f5a20 | `zSysFifoEnd` | first calls 0x31eb20 (release) (`CVideo::ApplyBrightness`, zVideo); the kick is a call, no longer a tail jump | calls it first |
| 0x4046b0 | 0x402ca0 | `TRC_PreparePowerOff` | the two `printf`s gone (the semaphore id, the handler address); the thread stack at 0x580940 (release) | printfs deleted |
| 0x404800 | 0x402e10 | `TRC_PowerOffThread` | `TRC_PowerOffThread_Aux` (0x402e50) inline; no `printf` at all; `HeadsetAudioShutdown()` (0x4048a0 (release)) before the `sceCdPowerOff` loop | Aux's body inline, no messages, the call added |

The map's `imm-only` rows were word-diffed: only the line-tag immediates and the masked
addresses differ.

## New functions

| release | name | what it does | source |
|---|---|---|---|
| 0x30be90 | `zSysSetTimerRate` (guess: row 392, ok cell blank) | `zSys.timerTicksPerSecond = (u32)zVid.hblnkRate; zSys.timerScale = 1 / that`; caller zvid_SetVideoMode (last) | zsys_init.cpp, between zSysReset and SleepAlarmCB |
| 0x30c310 | `zSysShutdown` (guess: row 393) | `theIOPManager.RebootIOP(5)`, then `HeadsetAudioShutdown()`; callers 0x1416d0 (release) (`Reboot`, Apps/FTS) and CShutdownState / CRebootState Init | zsys_init.cpp, between zSysPostInit and zSysLoadIRX |
| 0x30d120 | `zSysFifoSetMenuMode(bool)` (guess: row 394) | stores the bool in 0x48e404 (release); callers CMenuState::Init (true) / UnInit (false) | zsys_spr.cpp, between zSysFifoEnd and zSysFifoKick |
| 0x30ad00 | `HeadsetAudioShutdown` (guess: row 465) | if the flag 0x48e3d0 (release) is set, `lgAudPrepareForReboot()` (0x3d6350 (release)); the flag cleared | Apps/FTS headset.cpp |
| 0x30ad30 | `HeadsetAudioInit` (guess: row 466) | flag set, tail call of `lgAudInit` (0x3d4f40 (release)) | Apps/FTS headset.cpp |

The first three are declared in `zsys.h`. The files `zsys_init.cpp` and `zsys_spr.cpp` run from
high addresses to low (the prototype's order), so the new functions sit by that order.

The two headset helpers are `src/Apps/FTS/game/headset.cpp`'s (the coordinator settled the owner
in `settled-pairs.tsv` after the second agent's finding; first written in zsys_bench.cpp, a wrong
guess, and moved). Checked: in .text they follow headset.cpp's last function `ftsGetHeadset`
(0x30ac30 (release)) and precede zsys_sched.cpp (0x30ad40 (release)); their flag 0x48e3d0
(release) lies between zsnd_jukebox.cpp's `m_queue` (0x48e3c8 (release)) and headset.cpp's first
.sbss object `theHeadsetState` (0x48e3d4 (release)), while the slot after headset.cpp's
`init$1364` (0x48e3e8 (release)) is zsys_memory.cpp's `__HeapSize` (0x48e3ec (release)): nothing
is left for zsys_bench.cpp. In headset.cpp (high to low as well) `HeadsetAudioInit` and then
`HeadsetAudioShutdown` stand before `ftsGetHeadset`, the flag before `theHeadsetState`, each
with its `release 0x...: new` mark (Apps/FTS is not listed as worked, so srcmarks does not check
it yet). `lgAudInit` / `lgAudPrepareForReboot` are lgAud library functions (provider), declared
`extern "C" int f(void)` in headset.cpp (guess: the signatures; neither reads an argument).
The helpers are declared in `gamez/zFTS/zfts.h`, beside `class Headset` (the engine's header for
the FTS layer, where `ftsGetHeadset` is declared): zsys_init.cpp and zsys_trc.cpp include it.

## Removed functions

| prototype | function | why |
|---|---|---|
| 0x2f3730 | `CBench::Reset` | CCoreState::Tick, its only caller, dropped the call; nothing of CBench is left |
| 0x2f4070 | `CSched_Manager::GetTask` | only caller CHUD::StatusLine, removed |
| 0x2f4490 | `zsys_MemoryReport` | RebootIOP dropped the call |
| 0x2f5280 | `InterruptDmacBusError` | zSysInit no longer installs it |
| 0x402e50 | `TRC_PowerOffThread_Aux` | inlined into TRC_PowerOffThread (0x404800 (release)) |

Definitions and declarations deleted, fences kept with their `release: removed` marks.

## Statics and data

| row | object | release | source |
|---|---|---|---|
| deviating 0x43a750 / 0x44b580 | `IrxFiles` | 8 entries: SIO2MAN, LIBSD, PADMAN, USBD (43 argument bytes, `usbdargs` 0x44b530 (release)), USBKB, DEV9, 989SND (19, `sndargs` 0x44b560 (release)), 989DSTRM; SDRDRV.IRX (string 0x458910) gone | `IrxFiles[8]`; no fence, so its mark is RebootIOP's |
| deviating 0x100000 | `mfifoBase` | still at 0x100000 (D_RBOR, 0x30d424 (release)); only the map's size bound differs | `deviating; source unchanged` mark |
| new 0x46f8d0, 0x46f8f0 | `"RUN\\IRX\\LGAUD.IRX"`, `"run/irx/headseto.irx"` | RebootIOP's literals | mark at the LGAUD load |
| new 0x46f880 | `"RUN\\LOADING.RAW"` | RebootIOP's literal (0x30c69c (release)); settled 2026-11-28 (main.cpp's @2749 removed) | mark at the RestoreImage call, added with Apps/FTS |
| new 0x48e3fc | guard byte of the headset id (0x48e3f8 (release)) | function-local static in RebootIOP | mark there (guess: function-local, as the zGame worker wrote) |
| new 0x580940 / removed 0x583fc0 | `g_stack` | the power-off thread's 8 KB stack, moved (the map cannot pair it) | one definition, a `new` mark naming both |
| - | 0x48e3d0 (release) | the headset-audio flag, no map row | `static bool headset_audio_up` in Apps/FTS headset.cpp (guess: the name) |
| - | 0x48e404 (release) | the FIFO menu-mode flag, within mfifoDrainTADR's row (size 4..8) | `static bool fifoMenuMode` in zsys_spr.cpp (guess: name) |
| removed 0x43a6d0, 0x4764c8..0x476518 | the 22 CBench statics (`drawTimeX[10]`, eleven stamps, six render counters, four particle counters) | gone | definitions and declarations deleted, each fence with a removed mark |
| removed 0x476520 | `__HeapSizePS2` | only zsys_MemoryReport wrote it | removed mark |
| removed 0x458840 / 0x458860 / 0x458880, 0x140000, 0x42af60, 0x5e7f00 | the memory report's strings and the linker symbols it read | gone with it | named in its removed mark |
| removed 0x4589d0 (@1236) | `"=== MEDIA IS A CD ===\n"` | RebootIOP prints nothing | named in RebootIOP's mark |
| removed 0x458a60, 0x458a90 | InterruptDmacBusError's messages | gone with it | its removed mark |
| removed 0x4684e0, 0x468530..0x4685f0 | the power-off messages (semaphore id; "power off requested", the HDD / adaptor / good-night lines) | gone | PreparePowerOff's, Thread's and Aux's marks |
| unsure 0x468510 / 0x527160 (@1185) | `"TRC_PowerOffHandler == 0x%08X\n"` | gone with PreparePowerOff's second printf; the map's release side (theIOPManager's address) is a witness clash | named in PreparePowerOff's mark |
| size-only | `m_last_id`, `mfifoDrainTADR`, `tid` | - | no mark |

## Touched outside the module

Compile fixes only, no marks:

- `src/Apps/FTS/hud/hud_devtext.cpp` (CHUD::StatusLine, removed in the release): every CBench read
  replaced by 0 (48 references, the stamps by `0.0f`, the counters by `0u`), and the three
  `zTaskScheduler.GetTask(n)` calls by a file-local `StatusLineTask(n)` (the prototype's walk,
  marked `port:`). The debug report now shows zero timings and counts. Gone since Apps/FTS/hud
  part B (2026-12-04): StatusLine is removed and the file holds only fences and marks.
- `src/Apps/FTS/state/st_core.cpp` (CCoreState::Tick): the eleven CBench stamps and `CBench::Reset()`
  deleted (the release has none); the boot trace no longer prints the counters.
- `src/gamez/zRender/zrndr_pipe.cpp`: the nine `CBench::drawTimeX[i]` stamps of CPipe::RenderWorld
  and its render functions' eight counter increments deleted, as small-1.md found in the release
  (the functions themselves are zRender's to rework).
- `src/gamez/zGrid/grid_clutter.cpp`: `CBench::countClutterNodes++` deleted.
- zVid_Swap's callers: see stage4-zVideo.md.
- `src/Apps/FTS/game/headset.cpp` and `src/gamez/zFTS/zfts.h`: the two headset helpers, their flag and
  the lgAud declarations (New functions), by the coordinator's owner decision.

## Other modules must follow

- **Apps/FTS**: `Reboot` (0x1416d0 (release), new, main.cpp) calls `zSysShutdown`; CShutdownState and
  CRebootState Init call it too (slot 2); CMenuState::Init / UnInit call `zSysFifoSetMenuMode(true /
  false)`; CHUD::StatusLine is removed (its remaining compile fix goes with it: done (apps/fts/hud part b, 2026-12-04)); CCoreState::Tick's
  other release changes (it is 1004 against 1496 bytes) are not done. Reboot: done with
  Apps/FTS, 2026-11-28 (main.cpp). CShutdownState / CRebootState are not main.cpp's (their
  functions are units of their own at 0x432760 and 0x43d460 (release); stage4-Apps-FTS.md): they
  still wait, with CMenuState and CHUD.
- **Leftovers of the CBench removal** (the second agent's list; not edited here): the now unused
  `#include "gamez/zSystem/zsys_bench.h"` in `grid_clutter.cpp:50` (zGrid; deleted with zGrid, 2026-11-29), `st_core.cpp:52` and
  `hud_devtext.cpp:73` (Apps/FTS) and `zrndr_pipe.cpp:93` (zRender); the dead helpers
  `CoreTickBenchTime` (`st_core.cpp:363`) and `RenderWorldBenchTime` (`zrndr_pipe.cpp:434`); the
  stale comment `hud_devtext.cpp:580` (`CBench::drawTimeX`) (the hud_devtext.cpp include and comment are gone
  with Apps/FTS/hud part B, 2026-12-04). In zSystem, `zsys_bench.cpp` keeps
  its own `zsys_bench.h` include: it is the prototype's include fence, and the empty class stays.
- **port**: `port/compat/libdev.c:5` and `port/compat/include/libdev.h:11` still name CTTY (its
  only user, gone in the release; zVideo).
- **gamez/zUtil**: `CIOPManager::RebootMode` 4 and 5 still have no names (RebootIOP and zSysShutdown
  cast 5). Done with zUtil, 2026-11-28: `MainMenu = 4`, `Shutdown = 5` (guess: the name); the two
  casts in zsys_init.cpp now use `CIOPManager::Shutdown`.
- **port**: `lgAudInit` and `lgAudPrepareForReboot` have no definition in the port (the lgAud
  library is a provider the port never had; port/compat/sce_iop.c already treats LGAUD.IRX and
  HEADSETO.IRX as offline modules). Done: offline stubs in `port/compat/lgaud_offline.c`, 2026-11-28
  ("Port stubs").

## Port stubs

`port/compat/lgaud_offline.c` (the coordinator's decision, 2026-11-28; picked up by the port's
`compat/*.c` glob, no build file changed): `int lgAudInit(void)` and `int
lgAudPrepareForReboot(void)`, C linkage, both doing nothing and answering 0x80000000.
Signatures from the release: neither body reads an argument, and `HeadsetAudioInit` tail-calls
`lgAudInit` without setting one; both return in v0. The real `lgAudInit` (0x3d4f40 (release))
binds the lgAud server, checks the module version and returns 0, halting on any failure;
`lgAudPrepareForReboot` (0x3d6350 (release)) returns the server's answer or 0x80000000 when the
RPC fails. No caller reads either result, so the stub answers the library's own failure value
(no server: LGAUD.IRX is offline in `sce_iop.c`). `guard provider` passes.

Other `lgAud*` entry points the release calls: outside the library and the SID voice-input
library (SidInit, openmic, getsamples ... reached from gsapi_EngineOpen, already offline in the
port), only `lgAudEnumerate` (0x3d5260 (release), exact pair with 0x3b5c78), called twice by
0x30ab10 (release), a new Apps/FTS headset.cpp function (`int lgAudEnumerate(int index, desc*)`,
0 while a device exists). It will need an offline stub (answering "no device", nonzero) when
Apps/FTS writes 0x30ab10. Not added.

Link (`port/tools/link.sh`, own build directory): library 0 errors, `link: exit=0 undefined=0
multiple=0`; `undefined.txt` and `multiple.txt` are empty.

## Behaviour risks for stage 5

- Video now starts inside zSysInit (RebootIOP's first boot: zVid_Init, zSysReset, zVid_Open, the
  loading screen and a swap without FIFO start or frame kick), before C2D, textures and the
  renderer exist. zSysReset no longer calls sceSifInitRpc.
- zSysFifoEnd now kicks the brightness sprite whenever the brightness is not neutral: the tuner
  becomes visible in the port for the first time.
- In menu mode the FIFO kick waits for the ring to drain completely; nothing sets the mode yet
  (CMenuState waits for Apps/FTS), so the port keeps the old wait.
- CSched_Manager::ClearFreeList(true) reallocates every node of the task list.
- The headset audio calls reach the offline `lgAud*` stubs (Port stubs); LGAUD.IRX loads as an
  offline module.
- The power-off thread no longer prints; the DMAC bus-error handler is gone (a chain error is no
  longer trapped).

## Corrected on the way, not release changes

None.

## Checks

- `python tools/release/srcmarks.py --check gamez/zSystem`: ok (45 data, 19 deviating, 3 new, 5
  removed, 3 size-only, 2 source unchanged); `--check gamez/zGame`: ok.
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain, whole tree): `units total 241 ok 241 fail 0`.
- Link (`port/tools/link.sh`, own build directory): with the port stubs, 0 undefined, 0 multiple ("Port stubs").
