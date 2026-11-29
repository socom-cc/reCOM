# Stage 4: gamez/zVideo

Files: `src/gamez/zVideo/zvid.h`, `zvid_init.cpp`, `zvid_draw.cpp`, `zvid_main.cpp`,
`zvid_video.cpp`. Map rows: 14 exact, 11 deviating, 3 new (0x31eb20 (release), `ApplyBrightness`,
owner-less at first, settled to zvid_video.cpp by the coordinator), 4 removed (`notes/small-1.md`).
Worker `socom-release-stage4-w5`, 2026-11-28. Second
agent: `socom-release-stage4-check-k7`, 2026-11-28: matches the release (every packet equal qword by qword).

Method: both executables' instructions side by side (Ghidra, read-only, `program` named on every
call; word diffs of equal-sized pairs from the loaded images), every callee and data address
mapped through `function-map.tsv` and `data-map.tsv`; the GIF packets read qword by qword from
both images. Addresses without a tag are the prototype's.

## Layouts

### _zvid_public (`zVid`, 128 bytes in both; data row 0x5112c0 / 0x5299c0 `offset-changed`)

Proven from zVid_Init 0x31fb20 (release), zVid_Swap, zVid_ZTestOn / Off and the CCoreState /
CCinematicState writers; every other member keeps its offset (zVid_Init's stores, zvid_SetVideoMode,
zVid_Swap).

| prototype | release | member | evidence |
|---|---|---|---|
| +0x5c | +0x5c | `pcrtcOffset` (two ints) | zvid_SetVideoMode, zVid_Swap |
| - | +0x64 | `blankDisplay` (new bool; guess: the name) | zVid_Init clears it (0x31fba8 (release)); zVid_Swap reads it when not swapping (0x31f2e0 (release)); CCinematicState::UnInit sets it (0x17cd98 (release)); CCoreState::Tick clears it after a skipped swap (0x17c40c (release)) |
| +0x64 | +0x68 | `ztest_on` (moved) | zVid_Init 0x31fb78, zVid_ZTestOn 0x31edb8 (release) |
| +0x68 | +0x6c | `ztest_off` (moved) | zVid_Init 0x31fb88, zVid_ZTestOff 0x31ee18 (release) |

`_zvid_private` (`zvid`) keeps its layout; only `frame_restore` points elsewhere (framecode +0xb0,
was +0x80, set by zVid_Open).

### The GIF packets

| object | prototype | release |
|---|---|---|
| `framecode` | 0x43ac40, one packet of 12 qwords | 0x44ba00, two packets: 8 qwords (DTHE, DIMX, FRAME_1, XYOFFSET_1, SCISSOR_1, TEST_1 0x5000d, ZBUF_1 new) and 7 at +0x80 (TEST_1 0x30000, PRIM, RGBAQ +0xb0, two XYZ2, TEST_1 0x5000d) |
| `brightnesscode` | 0x43ad00, 8 qwords | 0x44bb00 (the data map said 0x44bb10 at first; settled), 8 qwords: TEST_1, ZBUF_1 masked (new), ALPHA_1 +0x30, PRIM, RGBAQ +0x50, two XYZ2; the closing TEST_1 gone |
| `finalcode` | 0x43ad80, 16 qwords (map: removed) | 0x44bb80, 17 qwords: TEXFLUSH and a masked ZBUF_1 added, the closing TEST_1 gone; TEX0_1 +0x50, TEX1_1 +0x60, UV / XYZ2 at +0xd0..+0x100 (the map's new rows 0x44bbd0..0x44bc80) |
| `mpegcode` | 0x43ae80, 13 qwords, both contexts (map: removed) | 0x44bcc0, 10 qwords, context 1 only, a masked ZBUF_1 (new rows 0x44bcc0..0x44bce0) |
| `zon_writeon` | 0x43af80, 5 qwords (a copy of ztest_on_vif; map: removed) | two 3-qword packets: 0x44bd80 (TEST_1 0x5000d, ZBUF_1 masked: `zon_writeoff`, guess: name) and 0x44bdc0 (ZBUF_1 writing: `zon_writeon`) |
| DMA tags | `zon_writeon_dmaref` 0x43b0c0 (REF 5) | 0x44be00 (REF 3 -> 0x44bd80) and 0x44be40 (REF 3 -> 0x44bdc0), owner zvid_main.cpp; the port builds them at run time |
| `ztest_off_vif` | 0x43b100, 5 qwords: TEST_1/2 0, ZBUF_1/2 masked | 0x44bf40, 3 qwords: TEST_1 0x30000, ZBUF_1 masked |
| `ztest_on_vif` | 0x43b180, 5 qwords | 0x44bf80, 3 qwords: TEST_1 0x5000d, ZBUF_1 writing |
| `picframecode` | 0x43b280, 43 qwords | gone |
| `initcode`, `vramcode`, the four limit tables | | equal |

The packets are 64-byte aligned in both executables (the gaps are padding).

## Deviating functions

| release | prototype | function | what changed | source now |
|---|---|---|---|---|
| 0x31eed0 | 0x307bc0 | `zVid_Swap` | a second bool (a1): when clear, return after the CRTC part (0x31f2f8 (release)) - no FIFO enable, no packets; no `CTTY::Render`; the limiter and `SetDynamicLOD` read the stored `procTime` (the last frame's), which is measured after the mode change and `CMPEG::IdleTick` (0x31efe4..0x31f038 (release)); when not swapping and `blankDisplay` is set, PMODE = 0x60; the frame packet as two kicks (8, then 7 at framecode +0x80); with doMpeg224 the movie packet is prepared and kicked here (REF 10 mpegcode), after `zvid_MpegReset(true)` in DTV480P, then zSysFifoEnd and a path wait | all of it; `zVid_Swap(bool doSwap, bool kickFrame)` (guess: the name) |
| 0x31f730 | 0x308220 | `zvid_MpegReset` | takes a bool (a0): FRAME_1 FBP of finalcode = the display buffer, TEX0_1 TBP0 = renderBuf x 32, TEX1_1 = 96 with pcrtcDo, FlushCache, then REF 17 through the MFIFO when set, else `sceDmaSendN(GIF, finalcode, 17)` and `sceGsSyncPath`; no mpegcode | `zvid_MpegReset(bool fifo)` (guess: the name) |
| 0x31fb20 | 0x308690 | `zVid_Init` | no `new CTTY` / theTerminal store; `blankDisplay` cleared; ztest offsets | as the release |
| 0x31fb10 | 0x308660 | `zVid_Uninit` | a bare return (the terminal it deleted is gone) | empty |
| 0x31fc50 | 0x3087e0 | `zvid_SetVideoMode` | DTV480P H-blank rate 31500.0 (0x46f61800 (release); was 28800.0 0x46e10000); the DISPLAY.DY shift also tests `display_height == 448` (0x31fe1c (release)); `zSysSetTimerRate()` (0x30be90 (release), zSystem) called last | the same |
| 0x31ee50 | 0x307a40 | `zVid_Assert` | on failure only a call of 0x1416d0 (release) (`Reboot`, new, Apps/FTS main.cpp; new-function-names.md row 17); no FIFO end, no picframecode fill, no message, no terminal | the body is empty: the call is a comment until Apps/FTS writes Reboot. Done with Apps/FTS, 2026-11-28: it calls `Reboot()` (declared in zvid_init.cpp), the mark's words updated |
| 0x31ee70 | 0x307b60 | `zVid_FrameRestore` | REF / DIRECT 8 (was 12): framecode's first packet only | 8 |
| 0x31ed90 | 0x307980 | `zVid_ZTestOn` | REF / DIRECT 3 (was 5); `zVid.ztest_on` at +0x68 | the helper `zvid_kick_ref3` |
| 0x31edf0 | 0x3079e0 | `zVid_ZTestOff` | the same with `ztest_off` at +0x6c | the same |
| 0x31eb90 | 0x307790 | `CVideo::Brightness` | factor 204.8 (0x434ccccd (release); was 127.0); ALPHA_1 and RGBAQ written at brightnesscode +0x30 / +0x50 (were +0x20 / +0x40) | the same |
| 0x3200b0 | 0x308c20 | `CVideo::RestoreImage` | `_memalign` / `_free` line tags 450 / 478 (were 454 / 482); nothing else (word diff) | the tags |

Exact pairs whose source still had to follow the new data (no mark, the map links them; the second
agent's remark: their instructions are equal once addresses are masked, but the addresses moved
inside changed data, so the source had to follow the release's data):
`zVid_Open` (0x31fa40 (release)) sets `frame_restore` to framecode +0xb0 (was +0x80; the
addresses are masked in the pairing); `zVid_ZTestOnWriteSet` (0x31ed30 (release)) loads two
different tags by its bool (write: 0x44be40 -> zon_writeon, else 0x44be00 -> zon_writeoff),
where the prototype loaded the same tag in both branches: the source now picks the packet by
`write`.

Compiler only, commented at the line: `SetDynamicLOD((int)(1.0f / procTime))` and the frame rate
use an inline `cvt.w.s` in the release, a float-to-int helper call in the prototype.

## New functions

| release | name | what it does | source |
|---|---|---|---|
| 0x31f630 | `zVid_SetOffset(int, int, int, int)` (guess: row 401, ok blank) | the two XYZ2 values of finalcode's copy sprite (0x44bc60, 0x44bc80 (release)) through the uncached mirror: `(x0 * 16 + 0x6c00, y0 * 16 + 0x7200)` and `(0x9400 - (640 - x1) * 16, 0x8e00 - (448 - y1) * 16)`; callers CCinematicState::Init / UnInit | zvid_init.cpp, after zVid_SetScissorRect |
| 0x31f6c0 | `zVid_SetScissorRect(int, int, int, int)` (guess: row 402) | the two UV values (0x44bc50, 0x44bc70 (release)): `(a * 16, b * 16)`, `(c * 16, d * 16)`; same callers. The body sets the sprite's texture rectangle, not a scissor; the sheet's name is kept as the proposal | zvid_init.cpp, after zvid_MpegReset |
| 0x31eb20 | `CVideo::ApplyBrightness()` (static; guess: row 467) | unless `m_brightness` is 0x80, REF 8 brightnesscode / FLUSHA / DIRECT 8 through the MFIFO; caller zSysFifoEnd (zSystem) | zvid_video.cpp, after Brightness (high to low: just before Brightness 0x31eb90 (release)); the settled owner |

zvid_init.cpp and zvid_video.cpp run from high addresses to low, as in the prototype.

## Removed functions

| prototype | function | why |
|---|---|---|
| 0x309200 | `CTTY::CTTY` | zVid_Init no longer makes the terminal |
| 0x309180 | `CTTY::~CTTY` | zVid_Uninit is empty |
| 0x309030 | `CTTY::Print` | zVid_Assert no longer prints |
| 0x308f40 | `CTTY::Render` | zVid_Swap and zVid_Assert no longer draw it |

The class `CTTY` (zsys.h, zSystem) keeps only its declaration fence; `theTerminal` (0x4765c8) is
removed with it.

## Statics and data

Marked at their fences: framecode, brightnesscode, ztest_off_vif, ztest_on_vif (deviating); the
release's finalcode and mpegcode (new rows 0x44bbd0..0x44bc80, 0x44bcc0..0x44bce0) under the
prototype's removed fences; zon_writeon (removed; the two new packets below it); picframecode,
theTerminal, @1630 0x4597c0 ("A S S E R T: %s : %d", in zVid_Assert's mark) removed; `zVid`
deviating (layout). The DMA tags 0x44be00 / 0x44be40 are named in zvid_main.cpp. Size-only:
vramcode, ageRateLimits, `__msl_ios_base_winit`. Unsure rows left alone: `@1248` (the file name
string), `t0Count$1524`, `zon_writeon_dmaref`.

## Touched outside the module

Compile fixes only, no marks: every caller of `zVid_Swap` now passes the release's second
argument.

| file | function | call now | release site |
|---|---|---|---|
| `src/Apps/FTS/main.cpp` | COurGame::StartEngine | `zVid_Swap(false, true)` | 0x14062c (release) |
| `src/Apps/FTS/state/st_core.cpp` | CCoreState::Tick | `(false, true)` / `(true, true)` | 0x17c3fc / 0x17c410 (release) |
| `src/Apps/FTS/state/st_core.cpp` | CCinematicState::Tick | `(true, true)`; the release passes `(!flag, true)` with a new flag (gp-0x737c (release)) that it then clears | 0x17cf98 (release) |
| `src/Apps/FTS/state/st_menu.cpp` | CMenuState::Tick | `(false, true)` / `(true, true)` | 0x395dd8 / 0x395de8 (release) |
| `src/Apps/FTS/state/st_exit.cpp` | CExitState::Tick | `(true, true)` | 0x33b348 (release) |
| `src/Apps/FTS/state/st_load.cpp` | CLoadState::Tick | `(true, true)` | 0x39b668 (release) |
| `src/Apps/FTS/state/st_mpexit.cpp` | CMPExitState::Tick | `(true, true)` | 0x3fbc24 (release) |
| `src/gamez/zSystem/zsys_init.cpp` | RebootIOP | `(true, false)` | 0x30c6a4 (release) (zSystem) |

The port: `port/compat/libdev.c` (`sceDevFont`, the stand-in CTTY::Render used) has no caller left;
it still compiles and links, nothing to change. No other shim depends on zVideo's changes. Its
comments (`port/compat/libdev.c:5`, `port/compat/include/libdev.h:11`) still name CTTY, which the
release removed: for the port to follow (not edited here).

## Other modules must follow

- **Apps/FTS**: COurGame::StartEngine drops `CVideo::RestoreImage("RUN\\LOADING.RAW")` (RebootIOP
  shows it now); CCoreState::Tick clears `zVid.blankDisplay` after a skipped swap;
  CCinematicState::UnInit sets it, CCinematicState::Init / UnInit call `zVid_SetOffset` /
  `zVid_SetScissorRect`, CCinematicState::Tick's flag and first argument; `Reboot` (0x1416d0
  (release)), which zVid_Assert then calls. Done with Apps/FTS, 2026-11-28: StartEngine's
  RestoreImage deleted, Reboot written and called from zVid_Assert. The rest belongs to
  Apps/FTS/state (none of it is in the top-level Apps/FTS files).
- **Apps/FTS/state**: `CCinematicState::Tick` (0x17cf98 (release)) passes `(!flag, 1)`, the flag at
  gp-0x737c (release) cleared after, where the source passes `(true, true)`.

## Behaviour risks for stage 5

- Video starts inside zSysInit (RebootIOP's first boot), before C2D, textures and the renderer;
  its swap neither enables the FIFO nor kicks a frame. The port's first in-game swap is the first
  frame kick.
- Every frame packet now carries a ZBUF_1 and the clear sprite is sent separately; FrameRestore
  sends only the set-up part. The z-test packets have no context-2 registers: anything that drew
  with context 2 relied on the prototype's.
- The brightness sprite is drawn for the first time (from zSysFifoEnd), with the stronger 204.8
  factor.
- DTV480P runs on a 31500 H-blank clock; the movie path in DTV480P copies the render buffer with
  finalcode, whose sprite corners only the cinematic state sets (not written yet).
- `procTime` lags one frame for the limiter and the dynamic LOD.
- The first swap divides by a `procTime` of 0 (limiter and dynamic LOD), as the release does.
- The port still has COurGame::StartEngine's `RestoreImage`, so the loading screen is read twice
  until Apps/FTS is worked, and that swap no longer flips (`(false, true)`), so the second copy is
  never shown. (Gone with Apps/FTS, 2026-11-28: StartEngine no longer reads it.)
- `blankDisplay` is set only by CCinematicState::UnInit and cleared only by CCoreState::Tick (and
  zVid_Init): neither writer is in the source yet, so the blanking path is not reached.
- zSysFifoEnd also runs inside zVid_Swap's movie path, so the brightness sprite can be kicked twice
  on movie frames, as in the release.
- Until the cinematic state calls `zVid_SetOffset` / `zVid_SetScissorRect`, finalcode's copy
  sprite keeps its full-screen defaults.
- CCinematicState::Tick passes `true` where the release passes `!flag` (Other modules must follow).
- A failed zVid_Assert does nothing in the port until Reboot exists (the release reboots). Reboot
  exists since Apps/FTS, 2026-11-28: a failed assertion now reboots (stage4-Apps-FTS.md).

## Corrected on the way, not release changes

None. Noted, not changed: `zvid.frame_fbmsk` (framecode +0x44) is XYOFFSET_1's Y, not a frame
mask, in both executables. The data map's brightnesscode row first said 0x44bb10 (release), 16 bytes
into the packet (0x44bb00 (release), the only code reference, ApplyBrightness 0x31eb58 (release));
the coordinator settled it (`settled-data.tsv`) and the mark now names 0x44bb00.

## Checks

- `python tools/release/srcmarks.py --check gamez/zVideo`: ok (23 data, 11 deviating, 3 new, 4
  removed, 3 size-only); `--check gamez/zGame`: ok.
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain, whole tree): `units total 241 ok 241 fail 0`.
- Link (`port/tools/link.sh`, own build directory): the library builds (0 errors); the link stops at two undefined references, `lgAudInit` and `lgAudPrepareForReboot`, the lgAud provider functions zSystem's headset helpers call (stage4-zSystem.md, "Other modules must follow"). Nothing else is undefined or multiply defined.
