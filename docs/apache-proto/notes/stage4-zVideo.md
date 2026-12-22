# Stage 4: gamez/zVideo (SOCOM 2 prototype)

Files: `src/gamez/zVideo/` (`zvid_init.cpp`, `zvid_draw.cpp`, `zvid_main.cpp`, `zvid_video.cpp`, `zvid.h`).
Map rows: 19 deviating, 15 new, 2 removed, 7 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new function
in the instructions and found no difference in what they do. Corrected here after that reading: who
writes `mpegMode`, `displayOffset`, `clearOnSwap` and `finalBilinear`, and one more place owed by zAnim.

Method: every deviating and new function read in the instructions of `s2_proto.elf`, Ghidra read-only;
then the instructions run (see Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**Movies.** `doMpeg224` became a value of three, `mpegMode`: none, whole pictures, 224 lines (true before). For whole
pictures, and for any movie in 480p, `zVid_Swap` does not swap the buffers: `zvid_MpegReset` (0x36e970) copies the
render buffer into the shown one (`finalcode`), then sends `mpegcode`, which clears the render buffer.
`mpegcode224` is the release's packet, with one fixed offset: the half line per field is gone. The swap no longer
ends the FIFO; the callers do.

**`zvid_SetVideoMode` (0x36f590).** One argument. The exact H-blank rates (15734.25, 15549.999, 31468.5; were 15750,
15625, 31500). PAL has a vertical aspect of 8/7. The 18 lines of 480p stand in the new `displayOffset`, which
`zVid_Swap` adds. `zVid_Scissor` scales its lines by the aspect.

**`zVid_Swap` (0x36e180).** The clear of the render buffer (`framecode`'s second packet) goes out only with the new
`clearOnSwap`; `zVid_KickFramePacket` sends it alone.

**Reading the picture back (new).** `CVideo::ReadGsRect`, `zVid_ReadZBuffer` (is a point visible), and a thread that
measures how bright the picture is for `CCamIris`: `LuminanceThread` reads single pixels of the render buffer,
evenly or denser in the middle, and `zVid_GetAvgLuminance` gives the mean of the last passes.
`zVid_ExecStoreImage` is the library's `sceGsExecStoreImage` with the counts made once by `GetImageSize`.
`ReadGsMemory` uses zSystem's save and restore of VIF1's DMA.

**Drawing (new).** `blurcode` (0x50bac0) with `zVid_KickBlurPacket`, `zVid_SetBlurAlpha` and `zVid_SetBlurColor`; the
packet is sent as a copy (`zvid_KickPacket`'s fourth argument). `zVid_KickFinalPacket`; `zVid_SetOffset` and
`zVid_SetScissorRect` from a rectangle; `zVid_SyncV`.

**Other.** `CVideo::Clear` can clear all of GS memory. `RestoreImage` reads 64 rows at a time. `zVid_Open` clears to
black (was half green). `initcode`'s TEXA is TA0 0, TA1 0x80 (was the other way round). The packets
`zon_writeoff` and `zon_writeon` lost their TEST_1. `zVid_ZTestOff` and `zVid_ZTestOn` are gone; the packets and
their two pointers stay.

**Structures (`zvid.h`).** `_zvid_public` is 0xb0 bytes with its padding (was 0x80): `zBuf`, `dispPsm` and `drawPsm` (from `_zvid_private`),
the picture's edges, `minZInt`, `maxZInt`, `mpegMode`, `displayOffset`, `clearOnSwap`, `finalBilinear`.
`_zvid_private` has a 64-bit `bgcolor` and a store-image packet at the end.

**Compiler only.** `SetGSReg`, `zVid_Sync0`, `zVid_Assert`, `SetDynamicLOD`, `CVideo::Fade`, `CVideo::Brightness`.

## Guesses

- The names of the new members, of `_zvid_mpeg_mode` and its values, of `mpegcode224`, `blurcode`, `onePixel`, and of the
  file-level variables of the brightness code. The function names are the approved ones.
- The names of the new arguments (`fifo`, `copy`, `all`). That the code `zVid_KickFinalPacket` and `zvid_MpegReset`
  share was one inline.
- `minZInt` and `maxZInt`: made from their use in `zVid_Init` only.

## Quirks of the target kept in the source

- `zVid_Scissor` scales the upper line by the horizontal aspect (always 1), only the lower one by the vertical.
- `LuminanceThread`'s even grid runs over GS coordinates (from 1728, 1824) where the transfer wants pixels
  from 0, so it does not read the pixels it means. The weighted grid is right.
- `zVid_GetAvgLuminance` with a count other than 16 starts one past the newest value and walks down without going
  round, so it can read before the ring. `#ifdef SOCOM_PORT` goes round.
- The transfer packet for the brightness is made in `zvid_SetVideoMode` for the buffer that is the render buffer then.
  Later swaps do not change it.
- `RestoreImage` divides by 640 * 4 whatever the width is.

## Where the source stands apart from the map

- The map lists the release's `initcode`, `zon_writeon` and `mpegcode` as removed and SOCOM 2's as new, because the bytes
  differ. They are the same objects.
- 0x558a18 (`luminanceThreadId`) and 0x5599e0 (`luminanceWeighted`) are zRender's in the map. They stand in
  `zvid_draw.cpp`, declared in `zvid.h`, until zRender is done. 0x5599dc is left to zRender.
- `RestoreImage` names `zvid_capture.cpp`. The user placed the capture functions in `zvid_draw.cpp`; they stay there.
- Quadwords go to and from VIF1's FIFO by `move_quad`: the port's compiler would split them into two doublewords.
- Some decimal literals have a digit more than needed: the port's compiler cuts them off instead of rounding.

## Touched outside the module

- `Apps/FTS/state/st_core.cpp`: `mpegMode` for `doMpeg224`; `CCinematicState::Tick` ends the FIFO after the swap, as the
  swap did. `CCoreState::Tick` sends the two depth-test packets by `zvid_KickPacket`, with FLUSHA for FLUSH.
- `CCinematicState::Init` clears every buffer, `CVideo::Clear(true, ...)`, as in SOCOM 2 (0x4b2cb0).
- `CVideo::Clear(false, ...)`: `st_core.cpp`, `st_exit.cpp`, `zFTS/fts_mission.cpp`.
- `zSystem/zsys_init.cpp`: `RebootIOP` reads `zVid.dispPsm` and `drawPsm`.
- `port/compat`: `sceGsStoreImage` has the library's layout (112 bytes); `sceGsExecStoreImage` takes images that are not
  whole blocks (one pixel); `sceGsGetIMR`, `sceGsPutIMR`, `scePrintf` and five register addresses added.

## Owed by other modules

- zRender: wakes the brightness thread (`luminanceThreadId`), sets `luminanceWeighted`, calls the blur packets and
  `zVid_ReadZBuffer`.
- zMPEG: uses `zVid_SyncV`. No access of its own to `mpegMode` or `displayOffset` was found.
- zAnim: `OnCloseAndSwitch` calls `CVideo::RestoreImage` and `zVid_KickFinalPacket(true)` (0x1fc484, 0x1fc48c).
- Apps: `CCinematicState` sets `mpegMode` (2 or 1 in `Init`, 0x4b2dcc; 0 in `UnInit`, 0x4b2384) and
  `finalBilinear` (0x4b2df0, 0x4b237c); `clearOnSwap` is turned off by `CCoreState::Init` and on by its `UnInit`
  (0x4b1dec, 0x4b14a4), and the other way round by `CExitState` (0x4b5cac, 0x4b59a8) and `CMPExitState`
  (0x4e41bc, 0x4e344c); `CCoreState` calls `zVid_KickFramePacket`; `CCinematicState::Tick` ends the FIFO
  before the swap (0x4b24e0); `CVisual::AlphaEnable` where the two depth-test packets are sent.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zVideo`: ok; the modules worked before and the
  release lane's marks still ok.
- The 12 packets of `zvid_init.cpp` and `zvid_main.cpp` equal the target's bytes.
- An emulated R5900 (untracked): 800 random runs of 12 calls each over 23 functions and what they call, the target's instructions
  against our compiled source. Compared: every hardware register read and written in order with its width, the library calls with
  their arguments, the packets sent with their bytes, both structures and all packets after every call. The waits of
  `zVid_ExecStoreImage` were also made to fail. No difference. By reading only: `CVideo::Brightness`,
  `CVideo::Fade`, `CVideo::WriteGsMemory`, `SetGSReg`, `zVid_Assert`, `zVid_Sync0`.
- Every unit of `src/gamez` and `src/Apps` and every file of `port/compat` compiles; so do the test hooks, except
  `spawn`, which reads private members of `zTexture`.

## Open points

- Not run in PCSX2. Only a boot can show: the new pixel path of `port/compat`'s `sceGsExecStoreImage` (nothing calls it
  yet), PAL's and 480p's place on the screen, the movies (`mpegcode224` without the half line per field), and the
  black first clear.
