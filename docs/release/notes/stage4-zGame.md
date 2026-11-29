# Stage 4: gamez/zGame

Files: `src/gamez/zGame/game_engine.cpp`, `game_main.cpp`, `game_state.cpp`, `zgame.h`. Map rows:
54 exact, 1 deviating, 0 removed, 0 new (`notes/small-3.md`). Worker `socom-release-stage4-w1`,
2026-11-28; second agent `socom-release-stage4-check-k4`, 2026-11-28: matches the release.

Method: both programs' instructions side by side (Ghidra, read-only), every callee and data
address mapped through `function-map.tsv` and `data-map.tsv`. Addresses without a tag are the
prototype's.

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x212280 | 0x20e6b0 | `CGame::StartEngine` | the calls of `zVid_Init(0)` (0x20e6dc), `zSysReset` (0x20e6fc) and `zVid_Open` (0x20e704) are gone; the other 17 calls, their arguments (`zTaskScheduler`, `thePipe`, 0x30, 0, 1, 4, 0x10), the `m_sealanim` store and the `true` return are the same. The three calls are now made, in the same order, by `CIOPManager::RebootIOP` on its first boot (0x30c67c, 0x30c684, 0x30c68c (release)), the only release caller of each | the three calls deleted; a comment names where they went |

Sure: the diff is complete (every other instruction is equal modulo addresses).

## Statics

No deviating, new or removed data rows in the module's owner files.

## Taken ahead of its module: `CIOPManager::RebootIOP` (gamez/zSystem)

So that the three calls StartEngine lost exist at the same commit, this one function of
`src/gamez/zSystem/zsys_init.cpp` was reconstructed ahead of its module (the coordinator's
decision). Release 0x30c3c0 / prototype 0x2f4e90, deviating (1380 against 940 bytes). Both read
whole; callees and strings mapped through the maps.

| what | prototype | release |
|---|---|---|
| after the PreReboot callbacks (mode != 0) | goes on | returns for mode 5 (0x30c480 (release)); 5 is passed by 0x30c310 (release), proposed `zSysShutdown` |
| after the first `sceSifInitRpc(0)` | - | calls 0x30ad00 (release), new: proposed `HeadsetAudioShutdown` (`new-function-names-2.md` row 465, low): `lgAudPrepareForReboot` (0x3d6350 (release)) when the flag 0x48e3d0 (release) is set, then clears it |
| the two disk-type tests | print "=== MEDIA IS A CD ===" for a CD (0x2f4fa8, 0x2f5090) | no print (the string @1236 is a removed data row) |
| module loading | one loop over 9 entries | the first entry (SIO2MAN), the first-boot block below, then the 7 others (0x30c5f8, 0x30c6b4 (release)); the table at 0x44b580 (release) has 8 entries: SDRDRV.IRX gone, LIBSD before PADMAN |
| first boot, after the first module | - | `if (zSys.isCdBoot \|\| zSys.cdSounds) CFileCD::BuildTOC()` (0x31be60 (release), paired exact with 0x305010), then `zVid_Init(ZVID_MODE_NTSC)`, `zSysReset()`, `zVid_Open()` (from StartEngine), `CVideo::RestoreImage("RUN\\LOADING.RAW")` (0x3200b0 (release), paired with 0x308c20; the string 0x46f880 (release) is the prototype's @2749 of `main.cpp`), `zVid_Swap(1, 0)` (0x31eed0 (release), paired with 0x307bc0) |
| MCMAN / MCSERV and `memIrxLoaded` | as now | the same |
| after that | `zsys_MemoryReport()` (0x2f519c) | no call (0x2f4490 is removed; so is `__HeapSizePS2`, which only it wrote) |
| modes 1 and 2 | - | load `RUN\IRX\LGAUD.IRX` (0x46f8d0 (release), new data row), then call 0x30ad30 (release), new: proposed `HeadsetAudioInit` (row 466, low): sets the flag 0x48e3d0, tail-calls lgAudInit 0x3d4f40 (release) |
| mode 1 only | - | the word 0x48e3f8 (release) set to -1 the first time under the guard byte 0x48e3fc (release, new data row), then `run/irx/headseto.irx` (0x46f8f0 (release), new) loaded with 13 argument bytes at 0x44b600 (release, "priority=22") and its id stored in 0x48e3f8 |
| modes 3, 4, 0 | - | nothing more |
| PostReboot callbacks, `TRC_PreparePowerOff(2)`, `postinited = false` | as now | the same |

`zSys` (0x527170 (release), 40 bytes, exact): `isCdBoot` +0x1d (0x52718d), `cdSounds` +0x1e
(0x52718e), `memIrxLoaded` +0x1f (0x52718f): the source's `_zsys_public` has them at the same
offsets, so the members are used.

The source now does all of the above in the release's order, except what has no declaration:

- the calls of 0x30ad00 and 0x30ad30 (release) are comments at their places;
- `zVid_Swap` is called as `zVid_Swap(true)`: the release passes a second argument, false, that
  zvid.h does not declare; the port's (prototype) zVid_Swap therefore still kicks the frame packet
  and renders the terminal there, which the release does not (behaviour unchecked);
- mode 5 is written `(CIOPManager::RebootMode)5`, as zutil.h's enum stops at NetConfig = 3;
- the second load loop runs to the table's size, so it loads 8 with the prototype's 9-entry table
  still in place and 7 once the table is the release's;
- guess: the headset id and its argument bytes are function-local statics in the mode-1 block
  (the guard byte points to a local static; the arguments sit right after the module table in the
  release, maybe a file static beside `usbdargs` and `sndargs`).

Mark: `/* release 0x30c3c0: deviating; ... */` under its fence. zSystem is not in
`stage4-modules.tsv`, so `srcmarks.py` does not check it yet.

## Other modules must follow

- **gamez/zSystem**, when worked:
  - `IrxFiles` (0x44b580 (release), `content-changed`): drop SDRDRV.IRX, LIBSD before PADMAN.
    Done with zSystem, 2026-11-28.
  - `zSysInit` (0x30c360 (release), deviating): after `RebootIOP(FirstBoot)` it calls only
    `recoGrabMemory` (0x353110 (release)); the `CFileCD::BuildTOC` test, `AddDmacHandler` and
    `EnableIntc` are gone. Done with zSystem, 2026-11-28.
  - `zsys_MemoryReport` (0x2f4490) and `__HeapSizePS2`: removed in the release. Done with
    zSystem, 2026-11-28.
  - declare 0x30ad00 and 0x30ad30 (release) (names proposed in `new-function-names-2.md`) and call
    them where RebootIOP's comments say. Done with zSystem, 2026-11-28 (written in
    zsys_bench.cpp; the lgAud functions they call wait for a port stub, stage4-zSystem.md).
- **gamez/zUtil** (`zutil.h`, `CIOPManager::RebootMode`): values 4 and 5 (names unknown; 5 is
  the shut-down's, passed by 0x30c310 (release)). Done with zUtil, 2026-11-28: `MainMenu = 4`
  (UIRebootIOP's argument string), `Shutdown = 5` (guess: the name); RebootIOP and zSysShutdown
  use the name.
- **gamez/zVideo** (`zvid.h`, `zvid_init.cpp`): `zVid_Swap` gains a second bool (when set, the
  FIFO enable and frame-packet kick at the end; the terminal render is gone); RebootIOP passes
  (true, false), COurGame::StartEngine (0x140610 (release)) passes (false, true). Done with
  zVideo, 2026-11-28.
- **Apps/FTS** (`main.cpp`, `COurGame::StartEngine`, 0x140610 (release), deviating): the
  `RestoreImage("RUN\\LOADING.RAW")` call is gone (moved into RebootIOP) and `zVid_Swap(true)` is
  now `zVid_Swap(false, true)`. The call's arguments: done with zVideo, 2026-11-28 (a compile
  fix); the RestoreImage call still waits for Apps/FTS. Done with Apps/FTS, 2026-11-28: the call
  deleted, the function marked (stage4-Apps-FTS.md).

## Corrected on the way, not release changes

None.

## Exact pairs and callers

- No exact pair needs a source change; StartEngine's only caller is slot 3 of the CGame table.

## Checks

- `python tools/release/srcmarks.py --check gamez/zGame`: ok, 1 deviating.
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain): `units zGame` 3 of 3; with RebootIOP, `units zSystem`
  6 of 6 and `units zGame` 3 of 3.

## Open points

- Not run in an emulator: video now starts inside `zSysInit` (RebootIOP's first boot), as in the
  release, with the prototype's `zVid_Swap` (frame kick) at that point; stage 5 covers behaviour.
