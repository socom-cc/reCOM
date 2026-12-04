# Stage 4: gamez/zMPEG

Files: `src/gamez/zMPEG/zmpeg.cpp`, `playpss.cpp`, `audiodec.cpp`, `strfile.cpp`, `zmpeg.h`. Map
rows: 25 deviating, 2 new, 1 removed, 13 exact (`notes/zMPEG.md`). Worker
`socom-release-stage4-w14`, 2026-11-29.

Second agent: `socom-release-stage4-check-k15`, 2026-11-29: matches the release; one wrong data pair (`@858`) settled and marked.

Method: as stage4-zGrid.md. Addresses without a tag are the prototype's.

## Layouts

No class layout changes (`playPssRsrcs`, `AudioDec` as before). The module's data changed:
`doAudio` and `OKtoFillBuff` are gone, `disp` became a `jmp_buf`, and new statics hold the stop
flag, the read-ahead budget, the frame ticks, the black macroblock and IdleTick's periods (below).

## Deviating

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x34ffd0 | 0x333bf0 | `CMPEG::Done` | no blocking test | `testdonePss(p_mp)` |
| 0x34fff0 | 0x333c30 | `CMPEG::End` | `CVideo::MaxFrameRate(m_defaultFrameRate)` first; stop and free whatever the mode (tag 287, was 257); tags 165 - 173 (were 166 - 174); clears `CFileCD::m_streamingActive` (0x48e47c (release), settled exact) | as the release |
| 0x350110 | 0x333d50 | `CMPEG::IdleTick` | period / limit from `zVid.vidMode`, NTSC tested first, then DTV480P: 525 / 500 and 1050 / 910 (were 525 / 480); other modes (PAL) load neither (uninitialised registers) | as the release, in its test order; port: other modes take the NTSC pair |
| 0x3501b0 | 0x333db0 | `CMPEG::Tick` | blocking: `playPss(p_mp, ...)`, `stopPss`, free (tag 230), `p_mp = 0` | as the release |
| 0x350230 | 0x333de0 | `CMPEG::Run` | streaming flag set (cleared when the open fails); `strstr(name, "socom.pss")` (the new literal 0x472820 (release), marked) forces blocking; always `_malloc(72, 209)` (was 210, no memset) and startPss; `MaxFrameRate(30)` | as the release |
| 0x350320 | 0x333ec0 | `CMPEG::Uninit` | tags 165 - 173 | the release's tags |
| 0x3503f0 | 0x333f90 | `CMPEG::Init` | no initPssAudio; `_memalign` tag 63 (the prototype passed the alignment 64) | as the release |
| 0x350d00 | 0x3347c0 | `audioDecSendToIOP` | the playing state's areas from the new 0x350c20 | as the release |
| 0x351150 | 0x334c40 | `fillBuff` | no `sceMpegIsEnd` and no fill-allowed exits | as the release |
| 0x3511f0 | 0x334d10 | `errorCallback` | `longjmp(jmpbuf, 1)` | as the release |
| 0x351220 | 0x334d20 | `backgroundCallback` | blocking: read ahead until T0 at entry + the budget; else sets the fill byte | as the release |
| 0x3512f0 | 0x334d80 | `nodataCallback` | `fillBuff(mp, 1)` inline | source unchanged |
| 0x351480 | 0x334ec0 | `audioCallback` | no doAudio test | as the release |
| 0x351560 | 0x334fb0 | `videoCallback` | an empty ring (Present == Past == Future) has the whole ring as room | as the release |
| 0x351680 | 0x3350b0 | `playPss` | takes the decoder (read unused; no `_malloc` / `_free`, so their file string `@858` "playpss.cpp" 0x45bc18 is removed, named in the mark); its own display 640 x 448, FBW 10, DTV480P DISPLAY.DY + 18; per picture FBP 140 / 0 alternately, tickPss, IdleTick, the vsync wait (DTV480P: until T0 >= ticks per frame), T0 = 0, PutDispEnv, `CInput::Tick(1/30)`, pad 0 `m_Data & 0x40` (cross) stops; until stopped or the end | as the release (`playPss(sceMpeg*, read, rsrcs)`, guess: the mangled name) |
| 0x351920 | 0x3351b0 | `stopPss` | sets the stop flag; no doAudio test | as the release |
| 0x351970 | 0x335200 | `testdonePss` | stop flag or end | as the release |
| 0x3519b0 | 0x335220 | `tickPss` | `setjmp` first (error: stop flag, PCM reset, decoder reset and delete, return 0); the budget `(int)(0.000151 * w * h)` on the first picture; the second tags whenever `fbp != dbp[0]`; no doAudio test | as the release |
| 0x351c30 | 0x335440 | `startPss` | no GS reset or display (playPss's); stop flag cleared; initPssAudio inline; 256 words 0x80000000 written uncached and loaded over 640 x 2 `_Max_Height` (0x3520d0, loadImage, `sceGsSyncPath`) before `sceMpegCreate`; the first fill loop inline | as the release |
| 0x351e50 | 0x335640 | `uninitPssAudio` | no doAudio test | as the release |
| 0x351e90 | 0x3356e0 | `setLoadImageTagsYX` | no `_Display_Height` clip; EOP on the last row of the last column | as the release (the clip's block braces removed) |
| 0x352110 / 0x3521b0 / 0x352200 / 0x352270 | 0x335960 / 0x335a10 / 0x335a80 / 0x335b10 | `strFileRead` / `Close` / `Rewind` / `Open` | the disc stream through SCE libcdvd (`sceCdStRead` mode 0, `sceCdStStop`, `sceCdStSeek`, `sceCdStInit(80, 5, buf)` + `sceCdStStart`; were 989dstrm's extern calls 5 / 4 / 2 / 0 + 1); `sceCdDiskReady(0)` for `snd_StreamSafeCdSync(0)`; no streaming-flag writes; the read count a signed shift | as the release; ps2sdk's libcdvd has all six calls, no stub needed |

## New and removed

| release | function | name |
|---|---|---|
| 0x350c20 | the IOP areas of the next transfer while playing; nothing while the play position is within 1 KB past the last write | `iopGetArea` (row 316, not decided; guess), static |
| 0x3520d0 | `setLoadImageTagsYX(tags, image, 0, w, h, dbp)`: one macroblock over the area | `setFillImageTags` (the user's decision, row 317; was `fn_003520d0`) |

Removed: `initPssAudio` (0x335670), inlined into startPss; its declaration and the Init call
deleted.

Names brought to the user's decisions on 2026-12-04 (row 317): `fn_003520d0` is now
`setFillImageTags` (definition, declaration, startPss's call).

## Statics

| release | prototype | what | source |
|---|---|---|---|
| 0x48cfe8 / 0x48cfec / 0x48cff0 / 0x48cff4 | - | IdleTick's DTV480P period 1050, limit 910, NTSC period 525, limit 500 (new) | `idleTickPeriodDTV` ... (guess: the names), zmpeg.cpp |
| - | 0x475464 | `doAudio` (removed) | mark at its fence |
| - | 0x476800 | `OKtoFillBuff` (removed) | mark; the byte its writers now set is new 0x48e70c (`fillAllowed`, unread; guess: the name) |
| 0x48e708 | - | tickPss's read-ahead budget (inside fileRead's data-map row: an address comment, no `new` mark) | `readAheadTicks` (guess) |
| 0x48e730 | - | the PSS stop byte (inside demuxBuffFuture's row; comment, no mark) | `stopRequested` (guess) |
| 0x48e740 | - | playPss's ticks per frame, `timerTicksPerSecond / 30` (inside dbp's row; comment, no mark) | `ticksPerFrame` (guess) |
| 0x568740 | 0x530c40 | `disp` -> a `jmp_buf` (deviating; the map calls it size-only) | `jmpbuf`, mark |
| 0x568840 | - | the black macroblock, 1024 bytes (new) | `blackBlock`, 64-aligned in the port |
| 0x48e47c | 0x4765a8 | `CFileCD::m_streamingActive`, which Run sets and End clears (settled exact) | written as that member |
| 0x472820 | - | the literal "socom.pss" of Run's strstr (0x350244 (release); new, settled) | mark in zmpeg.cpp |
| - | 0x45bc18 | `@858` "playpss.cpp", the prototype playPss's `_malloc` / `_free` file string (removed, settled; the earlier order-only pair with 0x472820 was wrong) | named in playPss's mark |

## Touched outside the module

- `zmpeg.h` lost `initPssAudio` and `OKtoFillBuff` (no other user), `playPss` takes the
  decoder, `setFillImageTags` is declared.
- `src/gamez/zVideo/zvid.h` (a waiting line of checked zVideo that zMPEG finishes): the stale
  `extern bool doAudio;` deleted (removed in the release, no user left).
- `port/test-hooks/mpegbg/hook_mpegbg.cpp`: its comment on playPss updated. It wraps Run, Loop,
  End, IdleTick, tickPss, strFileOpen / strFileRead, whose signatures are unchanged, and calls no
  playPss; checked by reading, the hook build was not run.

## Other modules must follow

None (0x48e47c is settled as `CFileCD::m_streamingActive`, which zUtil defines).

## Behaviour risks for stage 5

- A blocking movie now plays inside `CMPEG::Tick` with its own display loop, pad polling
  (CInput::Tick) and vsync pacing; "socom.pss" is always blocking.
- A decoder error longjmps out of the libmpeg callback into tickPss; the port's libmpeg
  (port/compat) must tolerate being left mid-call.
- The disc stream now needs the IOP's CD stream support (libcdvd `sceCdSt*`), not 989dstrm.
- fillBuff no longer waits for the background callback: IdleTick reads ahead every frame.
- The frame buffer is cleared to black (both pages) at every start.
- Other video modes (PAL) take NTSC's IdleTick pair in the port (the release reads uninitialised registers).

## Corrected on the way, not release changes

None.

## Checks

`srcmarks.py --check gamez/zMPEG`: ok (25 deviating, 1 source unchanged; 2 new; 1 removed; 10
data; 4 size-only). Audits, sweep and link: see stage4-zInput.md.
