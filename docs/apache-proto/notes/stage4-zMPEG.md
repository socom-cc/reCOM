# Stage 4: gamez/zMPEG (SOCOM 2 prototype)

Files: `src/gamez/zMPEG/` (`zmpeg.cpp`, `playpss.cpp`, `audiodec.cpp`, `strfile.cpp`, `zmpeg.h`).
Map rows: 30 deviating, 1 new, 2 removed, 8 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new authored function
in the instructions and found no difference in what they do. Corrected after that reading: the kept reverb depth
is cleared in `CSnd::Close` and `IOPRebootHandler` too; a quirk, the interim reverb and what `CCinematicState::Init` does
with the height added here.

Method: every deviating and new function read in the instructions of `s2_proto.elf`, Ghidra read-only;
then the instructions run (see Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**Sound channels (new).** `CMPEG::Run` (0x3959b0) has a fourth argument, the number of the PCM channel to play;
`startPss` (0x397400) registers `audioCallback` for it and, when it is above 0, for channel 0 as well. `audioCallback`
(0x396c70) plays channel 0 only until a packet of another channel has come. `Loop` uses the same number again.

**Pages, not blocks.** `startPss` and `tickPss` take frame buffer pages. `playPss` (0x396ed0) shows the two pages it was
started with (was always 0 and 140), takes its size from `zVid`, and waits with `zVid_SyncV` everywhere.

**Placing the picture.** `tickPss` (0x397140) rounds to the nearest page row (32 lines); the release rounded up the screen.

**Work areas.** `CMPEG::Init` creates the PCM decoder again (`initPssAudio`, 0x3975e0, a function again); `startPss` only
resets it. The areas are not cleared. `Uninit` clears every pointer and flag, and `End` calls it. Without a prior `Init`
the areas are made for `zVid.renderHeight` lines (was 480). The frame buffer is no longer painted black.

**PAL.** `IdleTick` has a period and a limit for it, 625 and 600 lines.

**Reverb.** `audioDecCreate` puts the reverb depth aside and switches the reverb off; `audioDecDelete` puts it back.
`snd_InitMovieSound` takes six arguments, `snd_StartMovieSound` five.

**Smaller.** `fillBuff` and `videoCallback` look at the IPU's channel first. `strFileOpen` closes the stream again when
the disc does not have the movie. One height setter is left. `setFillImageTags` is gone.

**Compiler only.** `testdonePss`, `audioDecBeginPut`, `audioDecEndPut`, `audioDecSendToIOP`, `iopGetArea`,
`sendToIOP2area`, `strFileRewind`, `strFileClose`, `strFileRead`, `setLoadImageTagsYX`.

## Guesses

- The names `audioChannel`, `savedReverbDepth`, `otherPcmSeen`, and `g_iCurReverbDepth` in zSound.
- That the five places with the look at the IPU's channel share an inline (`WaitIpuDma`).

## Quirks of the target kept in the source

- `Loop` still passes blocks where pages are wanted (0x3957ac, 0x3957b8). From the second time round the picture goes to
  a wrong place in GS memory unless the page is 0.
- `WaitIpuDma` asks whether `CHCR & 0x100` is 1, so it never waits.
- `tickPss` tests the rest unsigned: a picture up to 63 lines higher than the display goes one page row down instead of
  to the top.
- A movie that is not on the disc: `strFileOpen` stops the stream and frees the IOP buffer (0x397abc), and `strFileClose`, by way
  of `CCinematicState::Tick` and `CMPEG::End`, does both again (0x397978). The menu calls `End` only while a movie runs.
- The old ones stay: the header taken off a PCM packet before the room test, a blocking read at the end of the file,
  `strFileRewind`'s close.

## Where the source stands apart from the map

- **0x395680 is `SetMaxHeight` by what it does**: it writes 0x558a90, which `Init`, `Loop` and `tickPss` size the areas
  with; nothing writes the display height (0x558a94, 448) any more. The two setters of the release are the same two
  instructions, and the map paired 0x395680 with the first of them, `SetDisplayHeight`. The source keeps the map's name
  and does what the target does. Owed, if agreed: the pair in `settled-pairs.tsv`, the name in Ghidra, and here.
- The five "allocated" flags, `gFrameCount` and the literal "socom.pss" are removed and new in the map: the same objects
  at new places.
- `CMPEG::Run` with three arguments is not in the ELF: it passes channel 0 for zUI and Apps/FTS/state, which are still
  the release's. The test hook `mpegbg` wraps it.

## Touched outside the module

- `zSound`: `CSnd::SetAutoReverb` (0x3432e0) and `CSnd::GetReverbDepth` (0x343300), new. `CSnd::Init`, `PostTick`, `Close` and
  `IOPRebootHandler` keep the depth for them; nothing else changed there.
- `Apps/FTS/state/st_core.cpp`: `CCinematicState::Init` calls the one setter and sets the display height itself; `UnInit`
  sets it back to 448, as `Run` did.
- `port/compat`: the two calls of the movie sound send SOCOM 2's six and five words. `sceMpegAddStrCallback` keeps a callback per
  PCM channel, and packets of a channel without one are passed over, as in Sony's library (`_type2id`, 0x195d60); before,
  every PCM packet went to the one callback.

## Owed by other modules

- zUI and Apps/FTS/state: the fourth argument of `Run` (0 in the menu, 0x3ea600 and 0x3ebea8; `CCinematicState`'s word at
  +0x2c, 0x4b30cc). The three-argument `Run` then goes, and the hook `mpegbg` wraps the new one.
- Apps: `CCinematicState::Init` sets the height from `zVid.renderHeight`, halved for the flag +0x29 and, for the
  setter only, once more for +0x2a. After `CMPEG::Init` the height with +0x29's half goes back into `zVid.renderHeight`
  (0x4b2ed8), which `Run`, `playPss` and `tickPss` read. It does not touch the display height (0x4b2e7c on).
- zSound: the release's `Init` and `PostTick` still set the reverb of both cores with the time `g_iReverbTime`; `SetAutoReverb`
  sets the second core with 240. Until zSound is worked a movie leaves the first core's reverb on. `CSnd::Close` turns
  the reverb off in SOCOM 2 (0x346644).

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zMPEG`: ok; the modules worked before and the
  release lane's marks still ok.
- An emulated R5900 (untracked): 500 random runs, each up to three movies from `Init` or `Run` to `End` and `Uninit`, the target's
  instructions against our compiled source. The SDK, the files and the sound library were stand-ins that called the five
  callbacks at random, with full rings, unreadable files, decoder errors and refused packets. Compared: every library call
  with its arguments, every hardware register read and written, all variables, both structures and the DMA chains.
  No difference.
- Every unit of `src/` and every file of `port/compat` compiles; so do the test hooks, except `spawn` (private members of
  `zTexture`) and `sp` (`CGNode::m_name`, gone with zGraph).

## Open points

- Not run in PCSX2. Only a boot can show whether SOCOM 2's `989SND.IRX` plays with the new arguments, and the second time
  round of a looping menu movie (`Loop`'s quirk).
