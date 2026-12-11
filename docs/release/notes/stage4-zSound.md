# Stage 4: gamez/zSound

Files: `src/gamez/zSound/zsnd.h`, `zsnd_csnd.cpp`, `zsnd_csndinstance.cpp`, `zsnd_csndgroup.cpp`,
`zsnd_jukebox.cpp`, `zsnd_csndsequence.cpp`. Map rows: 80 exact, 58 deviating, 6 new (`notes/small-1.md`),
plus two owner-less new rows written here (0x302820, 0x302870). Worker `socom-release-stage4-w18`, 2026-12-03.
Second agent: `socom-release-stage4-check-k18`, 2026-12-03: matches the release; both vtables word for word (the new slot is the last), the fade, the priority streams and the jukebox read in full; five statics re-paired; InitInstancePool's last clear moved (shape) and zAnim's 0x400 site passes MODE_1 (0x1bf288 (release)).

Method: both executables' instructions side by side (the objdump listings of
`build/release/stage4-check-k8`, a normalised diff per pair and a comparison of every pair's
immediates, which the normalised diff hides: the jukebox's fade time 5.5 -> 3.0 was found that
way), every callee and data address mapped through `function-map.tsv` and `data-map.tsv`, the
vtables read word for word (0x48a4a0, 0x48a4d0 (release)), the reader tags read from the release's
.rodata. Addresses without a tag are the prototype's.

## Layouts

### CSnd (68 bytes, 72 in the release)

Proven by `operator new(72)` in LoadSounds (0x304dc4 (release)), the constructor 0x305500
(release), LoadCSnd 0x304260 (release) (every tag's store) and every member access. GCC lays it
out as both executables (the vtable pointer first).

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x1c | `m_isLooping` (new; guess: the name) | LoadCSnd: cleared 0x304320, set by the ST block's `LOOP` 0x30479c (release); StreamSoundVolPan passes stream flag 4 for it (0x3035bc (release)) |
| +0x1c | +0x1d | `m_isStreamed` | constructor `sb zero,29` (0x305564 (release)), LoadCSnd 0x304438 (release) |
| +0x1d | +0x1e | `m_isOneShot` | PlaySound(bool, ...) `lbu/sb 30` (0x3039d4 (release)), LoadCSnd 0x304348 (release) |
| +0x1e | +0x1f | `m_isHeadsetStream` | constructor 0x305574, LoadCSnd `HN` 0x304668 (release) |
| - | +0x20 | `m_isHQ` (new; guess) | cleared by the constructor 0x305598, set by `HQ` 0x3047b8; StreamSoundVolPan: volume group 6 and the ducking (0x303590, 0x3035d0), ReleaseSoundInstance 0x306ed8 (release) |
| - | +0x21 | `m_playAfterDeath` (new; guess) | cleared by the constructor 0x30559c, set by `PD` 0x3047d4 (release); Headset::StopCurrent's lines that still play (headset.cpp's `PlaysAfterStop`) |
| - | +0x22 | `m_isPriority` (new; guess) | LoadCSnd: cleared 0x3042a0, set by `PRIORITY` 0x30464c (release); PlaySound3D / PlaySoundVolPanPitch 0x303d34 / 0x30407c (release) |
| +0x1f | +0x23 | `m_soundmode` | LoadCSnd `sb v1,35` (0x304298 (release)), StopAllSounds(mode) 0x3062b0 (release) |
| +0x20 | +0x24 | `m_type` | LoadCSnd's TYPE_* stores 0x304364.. (release), EnableDialog 0x24bcf0 (release) |
| +0x24 .. +0x40 | +0x28 .. +0x44 | `m_stream1name` .. `m_offset2` | +4 each: the destructor 0x305460.. and LoadCSnd (release) |

The vtable (0x48a4a0 (release)) has a tenth slot at +0x2c, `EnableDialog` (0x24bcf0 (release),
written in zCharacter); it is the last: no other slot moved (word-for-word compare of both
tables). The data map's row for the table still gives 44 bytes (48 in the release).

### CSndGroup (96 bytes, 100 in the release)

`operator new(100)` in LoadSoundGroups (0x307854 (release)). Its members move with CSnd's four
bytes: `m_sounds` +0x44 -> +0x48, `m_weights` +0x50 -> +0x54, `m_dynamic_weights` +0x5c -> +0x60
(the destructor 0x3072f0 / 0x3072d0, LoadSoundGroups 0x307898 (release)). Its table (0x48a4d0
(release)) gains the override of slot +0x2c (0x307350 (release)).

### CSndInstance (40 bytes in both)

| prototype | release | member | evidence |
|---|---|---|---|
| +0x19 | +0x1e | `m_forcedLoop` (guess: the same member) | InitInstance clears +0x1e last (0x306dec (release)); IsPlaying returns true while it is set (0x3064e0 (release)); nothing in the release sets it, and PostTick's replay of a forced loop is gone |
| +0x1a | +0x19 | `m_paused` | InitInstance 0x306d3c (release) |
| +0x1b | +0x1a | `m_terminateOnFinish` | TerminateOnFinish 0x3064c8 (release) |
| +0x1c | +0x1b | `m_terminateASAP` | Stop 0x306ce4 (release) |
| +0x1d | +0x1c | `m_pauseASAP` | Tick 0x306674 (release) |
| +0x1e | +0x1d | `m_continueASAP` | Tick 0x306694 (release) |

## Deviating

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x3028d0 | 0x2ebd20 | `CSnd::ResetGroupVolTemp` | a float argument (dT): m_fadeRestore += dT / 5 (to 1 at most); each faded group set to (old - new) x restore + new; the groups freed, time and percentage 0 once restore reaches 1 | `ResetGroupVolTemp(float)` as the release |
| 0x302ab0 | 0x2ebdb0 | `CSnd::SetGroupVolTemp` | a fade still being restored is finished first (restore 1, ResetGroupVolTemp(0)); restore 0; the faded volume kept in the new 0x526f80 | the same |
| 0x302c60, 0x302c90, 0x302cc0, 0x3036a0 | | SetGroupVol, SetReverbSeconds, SetReverbDepth, CalcVol | `fptosi` inline (`cvt.w.s`) | compiler only |
| 0x303720 | 0x2ec7f0 | `CSnd::CalcVolPan` | `sqrtf` and `fptosi` inline | compiler only |
| 0x302dc0 | 0x2ec050 | `CSnd::OnListenerDeath` | then clears the new byte 0x48cf18 (release) | `g_bDialogEnabled = false` |
| 0x302df0 | 0x2ec080 | `CSnd::PostTick` | the listener's first valid tick sets 0x48cf18 (release); the fade is TickGroupVolTemp's code inline; after the jukebox a waiting PRIORITY stream (0x48e380..0x48e388 (release)) is played through slot +20 (PlaySound3D at its position) or +24 (PlaySoundVolPanPitch) with volume 1, entity 255, when a stream is free | the same; `TickGroupVolTemp(dT)` called |
| 0x3032b0 | 0x2ec470 | `CSnd::vagReadOffset` | offset = the archive's `m_data_start` (+0x2c, 0x526d9c (release)) + the key's offset | the same |
| 0x303340 | 0x2ec4f0 | `CSnd::StreamSoundVolPan` | a fourth argument ($t0, kept at 203(sp)); offline no DIALOG stream while 0x48cf18 is clear; offsets from `m_data_start`; group 6 for HQ (music 1 first, dialog 2 after); flags (the call's ninth argument, was 0): 4 for LOOP, 2 for the new argument; an HQ stream ducks groups 0-5 to 0.6 with time 1e9, once (0x48e37c) | the same; argument `is3D` (guess) |
| 0x3038d0, 0x303920, 0x303970, 0x3039c0 | | the four PlaySound*(bool, ...) | `m_isOneShot` at +0x1e | source unchanged |
| 0x303a10 | 0x2ecaf0 | `CSnd::PlaySound3D` | Remove's new fourth argument false; streams busy and PRIORITY: the sound, instance and position wait in 0x48e380..0x48e388 and the instance is returned; StreamSoundVolPan(..., true); `fptosi` inline | the same |
| 0x303e50 | 0x2ecef0 | `CSnd::PlaySoundVolPanPitch` | as PlaySound3D without a position; StreamSoundVolPan(..., false) | the same |
| 0x304260 | 0x2ed2d0 | `CSnd::LoadCSnd` | PRIORITY (between N2 and HN), LOOP, HQ, PD (after OFFSET2) in the ST block; PRIORITY and LOOP cleared first; line tags 670 / 723, 724 / 753, 754 / 789, 790 / 824 (were 620 / 672, 673 / 702, 703 / 732, 733 / 760) | the same |
| 0x304920 | 0x2ed910 | `CSnd::LoadBank` | the bank's offset from `m_data_start` | the same |
| 0x304bc0 | 0x2edba0 | `CSnd::LoadSounds` | `operator new(72)` | source unchanged |
| 0x305070 | 0x2ee050 | `CSnd::Close` | after ftsDeleteHeadset: `snd_DoExternCall(0x12c4e67a, 6, 0, ...)` (the headset IRX's stop) and `snd_StopAllStreams` | the same |
| 0x3050d0 | 0x2ee080 | `CSnd::Open` | then `Headset::OpenStream` when `ftsGetHeadset()` is not NULL | the same |
| 0x3051b0 | 0x2ee140 | `CSnd::NetOpen` | streaming always (no m_vagEnabled test), 2 streams of 0xa000 (were 4 of 0xf000) | the same |
| 0x305230 | 0x2ee1d0 | `CSnd::Init` | BNKSTORE.ZAR opened before VAGSTORE.ZAR | the same |
| 0x3053c0 | 0x2ee360 | `IOPRebootHandler` (zsnd_csnd.cpp's) | before the reboot 989snd command 80 (3, 0, 0, 0, 0) (0x300d10 (release)), then the release's snd_StopSoundSystem (0x302220 (release)) | `snd_SetReverbEx(3, 0, 0, 0, 0)` (guess: the name) first |
| 0x305410 | 0x2ee3a0 | `CSnd::~CSnd` | `_free` tags 186, 188, 189, 190, 191 (were 163, 165..168) | the tags |
| 0x305500 | 0x2ee490 | `CSnd::CSnd` | HQ and PD cleared | the same |
| 0x306200 | 0x2ef190 | `CSndInstance::ResumeAllSounds` | one 989snd command 23 (-1) instead of the walk (0x301ad0 (release)) | `snd_ContinueAllSoundsInGroup(0xffffffff)` (guess: the name) |
| 0x306230 | 0x2ef260 | `CSndInstance::PauseAllSounds` | command 22 (-1) (0x301b00 (release)), then m_allpaused | `snd_PauseAllSoundsInGroup` (guess) |
| 0x306260 | 0x2ef330 | `StopAllSounds(SOUND_MODE)` | offsets only | source unchanged |
| 0x306330 | 0x2ef400 | `CSndInstance::StopAllSounds()` | StopGroupVolTemp, command 24 (0x301b30 (release)); every instance (also a waiting one) gets handle 0 and goes to the removal list; RemoveFromList, PostTick(0); no first clear, no final erase | the same |
| 0x306400 | 0x2ef540 | `CSndInstance::UIStopAllSounds` | command 24 only | `snd_StopAllSounds()` (guess) |
| 0x3064c0, 0x306cc0 | | TerminateOnFinish, Stop | flag offsets | source unchanged |
| 0x3064e0 | 0x2ef610 | `CSndInstance::IsPlaying` | true while +0x1e is set | the same |
| 0x306540, 0x306b40 | 0x2ef650, 0x2efdb0 | FadeOut, SetVol | at most 500 waits for the handle; nothing sent after the 500th | the same |
| 0x306600 | 0x2ef700 | `CSndInstance::Tick` | snd_SetSoundParams_CB mask 5 (was 1) | the mask |
| 0x306790 | 0x2ef890 | `CSndInstance::PostTick` | the forced-loop replay is gone | removed from the body |
| 0x3068b0 | 0x2efa80 | `CSndInstance::AwarenessUpgrade` | `Remove(entity, true, false, false)` | the same |
| 0x3068e0 | 0x2efb60 | `CSndInstance::Remove` | a fourth argument: every sound of the entity; the inverted type test (snd_parent_is) is still there | the same |
| 0x306d10 | 0x2efeb0 | `CSndInstance::InitInstance` | +0x1e cleared last | the same |
| 0x306e00 | 0x2effa0 | `CSndInstance::ReleaseSoundInstance` | a released stream: when no other instance's parent is HQ, ReleaseStreamGroupVolTemp | the same |
| 0x3072b0, 0x3073c0, 0x307570, 0x307800, 0x3079e0, 0x307b60, 0x307ce0, 0x307e40 | | CSndGroup's functions | the members 4 bytes further; operator new(100) | source unchanged (the destructor's mark stands above its fenceless definition) |
| 0x308010 | 0x2f1040 | `CSndJukebox::NormalizeWeights` | the mode's index zero-extended (`andi 0xff`, was sign-extended) | `(unsigned char)mode` |
| 0x3081f0 | 0x2f1220 | `CSndJukebox::PlayRandom` | the index as above; m_currentmode 2 for playlist 1 (fight), 0 for playlist 0 (was the index) | the same |
| 0x308370 | 0x2f1380 | `CSndJukebox::Play` | the first fade only for a mode above m_currentmode; fades 3.0 s (were 5.5); mode 1 plays the given sound (while m_currentmode <= 0), mode 2 the fight music (PlayRandom(1) while m_currentmode < 2) (were the other way round) | the same |
| 0x3085d0, 0x308e80 | 0x2f15d0, 0x2f1e20 | CSndJukebox::FadeOut, CSndSequenceEntry::FadeOut | 3.0 s (was 5.5) | the constant |
| 0x3087a0 | 0x2f1640 | `CSndJukebox::Tick` | each step is ProcessQueue; a mode 1 sound gives way to the fight; out of the fight modes 2 / -1 fade out (3 s) before ProcessQueue | the same; the port's helper `snd_jukebox_next` is replaced by ProcessQueue |
| 0x308920 | 0x2f18b0 | `CSndJukebox::LoadMusicLists` | the bound test in $v1 (was $at) | compiler only |

## New

| release | name | what it does | placed |
|---|---|---|---|
| 0x302a20 | `CSnd::TickGroupVolTemp(float)` (the user's decision, row 173) | fade time > 0 and not 1e9: time -= dT; else, restore < 1 and time <= 0: ResetGroupVolTemp(dT). Callers CMenuState::Tick (0x395c94 (release)); PostTick has it inline | zsnd_csnd.cpp, between SetGroupVolTemp and ResetGroupVolTemp |
| 0x302870 | `CSnd::StopGroupVolTemp()` (guess: name sheet row 231, not decided) | time > 0: restore 1, ResetGroupVolTemp(0.01) (a 1e9 hold is > 0 too). The release also tests the time against 1e9, but only when it is <= 0 (0x30288c (release)), so that test never fires; the source keeps it. Caller CSndInstance::StopAllSounds | after ResetGroupVolTemp (an owner-less map row) |
| 0x302820 | `CSnd::ReleaseStreamGroupVolTemp()` (the user's decision, row 464) | 0x48e37c set: clear it, and a time of 1e9 becomes 0.01. Caller ReleaseSoundInstance | after StopGroupVolTemp (an owner-less map row) |
| 0x306430 | `CSndInstance::FadeSounds()` (the user's decision, row 175) | every instance: fade time 1.5, FadeTo(0, 1.5). Caller the UI command 0x1d1840 (release) (zAnim) | between TerminateOnFinish and UIStopAllSounds |
| 0x306bf0 | `CSndInstance::FadeTo(float, float)` (row 176, accepted) | at most 500 waits for the handle, m_vol = vol, snd_AutoVol(handle, m_vol x 1024 x vol x master, 240 x time, 2) | between Stop and SetVol |
| 0x307140 | `CSndInstance::CleanupInstances()` (the user's decision, row 177) | a walk over m_instancelist that never advances (empty body). Caller CMission::Close (zFTS) | between Cleanup and AcquireSoundInstance |
| 0x307350 | `CSndGroup::EnableDialog()` (the user's decision, row 174) | slot +0x2c on every member of m_sounds | end of zsnd_csndgroup.cpp |
| 0x308640 | `CSndJukebox::ProcessQueue()` (row 178, accepted) | queued mode >= 3: Play it, clear; in a fight: Play(2); queued mode <= 0: FadeOut, Play(0) (queue kept); mode 2: clear; mode 1: FadeOut, Play(1, sound), clear | between Tick and FadeOut |

`CSnd::EnableDialog` (0x24bcf0 (release), row 41, the user's name) stays in zCharacter's
`char_type.cpp`; the provisional `SetDialogMode` is renamed there (definition, calls, marks).

Names brought to the user's decisions on 2026-12-04 (row 464).

## Statics and data

| release | object | mark |
|---|---|---|
| 0x48cf14 deviating (4..8) | `g_iReverbTime`: the same word (240); the row's size takes in the new byte after it | source unchanged |
| 0x48cf18 (no row; inside g_iReverbTime's 4..8) | new byte, 1: dialog streams allowed (`g_bDialogEnabled`, guess) | a comment at its definition |
| 0x48cf28 new | `CSnd::m_fadeRestore` (100.0) | new |
| 0x48e374 exact (settled), 0x48e38c exact (settled), 0x526fa0 exact (settled) | `m_fadetime`, `vagArchiveIsOpen`, `soundname$1876`: moved by the new statics, paired by the coordinator | none |
| 0x48e378 deviating (0..20, settled) | `m_fadepct`; the row's size takes in `m_streamDucked` 0x48e37c (no row of its own) | source unchanged; 0x48e37c named in a comment at `m_streamDucked` |
| 0x48e380, 0x48e384, 0x48e388 new | `m_pendingSound`, `m_pendingInstance`, `m_pendingPos` | new |
| 0x526f60 deviating (0..64, settled) | `m_fade_oldvol`; the row's size takes in the new `m_fade_newvol` | source unchanged |
| 0x526f80 new | `m_fade_newvol[7]` | new |
| 0x47644c, 0x476450 removed | `m_DisplaySounds`, `m_debugMusic` (never read) | removed; deleted |
| 0x526e40 deviating | `m_bnkArchive`: CZAR 180 bytes (zArchive) | source unchanged |
| 0x48a4a0, 0x48a4d0 exact (settled) | `__vt__4CSnd`, `__vt__9CSndGroup`: the same tables with the new slot +0x2c (48 bytes; the map prints 44) | none (the class comments in `zsnd.h` say it) |
| 0x46f4e0, 0x46f510, 0x46f518 new | "PRIORITY", "HQ", "PD"; "LOOP" (0x46f508 (release)) has no row | new (at the tag tests) |
| six deviating rows | size-only (srcmarks) | none |

## Touched outside the module

- `src/gamez/zCharacter/char_type.cpp` (checked): `SetDialogMode` -> `EnableDialog` (the user's
  name, row 41) in the definition, its three calls and two marks; `stage4-zCharacter.md` follows.
- `src/Apps/FTS/game/headset.cpp` (checked): `PlaysAfterStop` reads `m_playAfterDeath` (CSnd
  +0x21, settled: the PD flag, not `m_isOneShot`); the StreamSoundVolPan call passes the new
  argument false (0x30a22c (release)); `stage4-Apps-FTS-game.md` follows.
- `src/Apps/FTS/state/st_menu.cpp` (checked): CMenuState::Tick's waiting `CSnd::TickGroupVolTemp(dT)`
  written, its mark and `stage4-Apps-FTS-state.md` updated.
- `src/gamez/zSeal/seal_ai.cpp` (not worked; compile-only, no marks): Remove's fourth argument,
  `true` in CSealCtrlAi::OnDeath (0x273980 (release)), `false` in OnSetHealth (0x273c2c (release)). Done with zSeal (2026-12-10): seal_ai.cpp:OnDeath / OnSetHealth (marked).
- `port/compat/snd989.c`, `port/compat/include/989snd.h`: four functions the release's 989snd adds
  and zSound calls: `snd_PauseAllSoundsInGroup` (command 22), `snd_ContinueAllSoundsInGroup` (23),
  `snd_StopAllSounds` (24), `snd_SetReverbEx` (80, five words); names guessed from the SDK's API.
  `snd_StopSoundSystem` follows the release's (0x302220 (release); the map's pair is settled): the
  queued commands flushed first (FlushCache(0) between the tries), and after the stop command the
  loader and command RPC clients waited for.
- `src/gamez/zAnim/zanim_cmd_tick.cpp` (not worked; forced edit approved by the coordinator, no
  mark): the command flag 0x400 plays its sound with `CSndJukebox::Play(MODE_1, ...)`, as the release
  (`li a0,1` at 0x1bf288 (release); the prototype passed 2 at 0x1be378); the 0x800 site passes 3 in both.
- `CSndInstance::InitInstancePool` (0x305f00 (release), an exact pair; this module, no mark): the
  release clears +0x18..+0x1e in offset order, `m_forcedLoop` (+0x1e) last (0x306000 (release)): the
  source's store moved last.

## Other modules must follow

- **gamez/zAnim**: the UI command 0x1d1840 (release) ("FadeAllSounds") calls `CSndInstance::FadeSounds`. Done (zAnim part C, 2026-12-04).
- **gamez/zFTS**: CMission::Close calls `CSndInstance::CleanupInstances` (the map's caller).
- Data map (settled by the coordinator): snd_StopSoundSystem is 0x302220 (release), 0x300d10 is the new
  command 80; the moved objects are paired; the vtables print 44 bytes (48 in the release); "LOOP"
  0x46f508 (release) and 0x48cf18 / 0x48e37c (release) still have no rows of their own.

## Behaviour risks for stage 5

- `CleanupInstances` hangs on a non-empty list (as the release would); nothing calls it yet.
- The four new 989snd commands go to the disc's 989SND.IRX; whether the prototype disc's module
  knows commands 22-24 and 80 is not checked. Pause / resume / stop-all now depend on them.
- A waiting PRIORITY stream keeps the caller's position pointer until the next PostTick.
- NetOpen now always streams (2 streams); HQ streams duck groups 0-5 until released.

## Corrected on the way, not release changes

None.

## Checks

- `srcmarks.py --check gamez/zSound`: ok (58 deviating, 8 new, 14 data, 6 compiler only, 20 source
  unchanged, 6 size-only) after the coordinator's settled map rows; `--all`: ok.
- `audit docblocks`, `audit source-trace`, `audit docs --strict`, `guard provider`,
  `audit source-baseline --strict`, `progress audit --strict`: pass.
- Sweep `units total 243 ok 243 fail 0`; `link: exit=0 undefined=0 multiple=0`.
