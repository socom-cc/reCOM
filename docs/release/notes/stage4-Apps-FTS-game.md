# Stage 4: Apps/FTS/game

Files: `src/Apps/FTS/game/database.cpp`, `headset.cpp`, `orders.cpp`, `orders.h`, `reco.cpp`,
`thezoom.cpp` (`beachball.cpp` needed nothing). Map rows: 93 exact, 45 deviating, 7 new
(`notes/small-2.md`; the settled map). Worker `socom-release-stage4-w16`, 2026-11-29 / 2026-12-03; the reply table,
`SetupTuples`, `HandleRecoCmd`, reco.cpp's set-up and the check's corrections (k17) by
`socom-release-stage4-w17`, 2026-12-03.

Second agent: `socom-release-stage4-check-k17`, 2026-12-03: one gap (the recognition start-up in reco.cpp, which the release now reaches), written by w17 and rechecked line by line; with that, matches the release. The reply table was compared byte for byte (55 entries).

Method: as stage4-Apps-FTS-state.md (listings, normalised diffs, a call-sequence and constant
comparison to separate compiler-only diffs, the release Ghidra program read-only).

## Layouts

### Headset (56 bytes; class in `gamez/zFTS/zfts.h`, zFTS: compile-only, `port:` comments)

| prototype | release | member | evidence |
|---|---|---|---|
| +0x0 (unused bytes) | +0x0 | `m_device` (u32, guess) | ftsGetHeadset / DisconnectedTick store FindDevice's first result (0x30acbc (release)); OpenStream passes it |
| | +0x4 | `m_format` (u32) | the second result |
| | +0x8 | `m_channels` (u8) | the third; OpenStream passes `m_channels << 16 | 0x10` |
| +0x9, +0xa | +0x9, +0xa | m_state, m_stop | unchanged |
| - | +0xb | `m_allLines` (bool, guess) | constructor and Flush set it, StopCurrent clears it; Queue / the ticks test it |
| +0x30 | - | `m_irx` | removed: no IRX unload in the destructor, no store in the constructor |
| +0x34 | +0x30 | m_entries | moved |
| +0x38 | +0x34 | m_instance | moved |

CSnd (zSound): m_type is at +0x24 (was +0x20), m_headsetstreamname +0x30 (was +0x2c); the byte
+0x21 the headset tests was taken as `m_isOneShot` (guess); settled by zSound: it is the ST block's new PD flag, `m_playAfterDeath` (LoadCSnd 0x3047d4 (release)), and `m_isOneShot` is +0x1e.

### OrdersMenu (hud.h, Apps/FTS/hud): `Disable(bool)` (compile-only declaration change).

## Changed functions

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x172370 | 0x172b60 | `LoadWorld` | the ALPHA phase its own case: after the hookups both buffers ReserveChain(2048) (zTexture's new function) | the same |
| 0x172e60 | 0x173610 | `testLoad` | no AI flags (Open's a2 unset: 0 here); only m_infiniteammo from gopt | the same |
| 0x30ac30 | 0x2f36b0 | `Headset::ftsGetHeadset` | FindDevice first; found: connected (state 1) with the device words | the same |
| 0x30a9a0 | 0x2f3600 | constructor | clears the device words, state 3, m_allLines set, no m_irx | the same |
| 0x30a8a0 | 0x2f34e0 | destructor | instance released also when connected; no IRX | the same |
| 0x30a7c0 | 0x2f3400 | `ftsDeleteHeadset` | m_allLines set before the delete (Flush inline) | the same |
| 0x30a620 | 0x2f3290 | `Queue` | with m_allLines clear, a line that may not play is answered true, not queued | the same |
| 0x30a390 | 0x2f3040 | `SoundSysCallback` | a failed start also sends extern call 7 | the same |
| 0x30a050 | 0x2f2ea0 | `DisconnectedTick` | FindDevice again for each line: found, it connects (OpenStream, state 1) and starts the line as ConnectedTick does (its own buffer and factor); the m_allLines drop | the same |
| 0x309e50 | 0x2f2cf0 | `ConnectedTick` | the m_allLines drop; the volume's conversion inline (`cvt.w.s`, was `fptosi`) | the same; a line comment for the conversion |
| 0x30a480, 0x309c90, 0x309b20 | | DeQueue, Remove, StopSound | offsets only | source unchanged |
| 0x353110 | 0x3369e0 | `recoGrabMemory` | line tags 273 (were 271) | the same |
| 0x3534c0 | 0x336d90 | `recoInit` | recoShouldInit = (ftsGetHeadset() != NULL), i.e. always | the same (see risks) |
| 0x33a870 | 0x31fcf0 | `CameraZoom::Tick` | with the controller's menu state 5 the zoom only follows the camera | the same, written `stateFullScreenMapAnim` (zgame.h's 5; that the release's 5 still means it is unconfirmed, zSeal's to settle). Done with zSeal (2026-12-10): stage4-zSeal-e.md (menu state 5 unchanged in both executables; the comment in thezoom.cpp still says unconfirmed). |
| 0x33a9b0 | 0x31fde0 | `OnGoal` | a goal of 2 handled as 1.5 | the same |
| 0x33aad0 | 0x31fee0 | `HandleNewZoom` | night vision: SeeFarther(true, 200) (a guarded local static); no optics: the saved planes forgotten | the same |
| 0x33b1c0 | 0x3205a0 | `AttachHud` | the saved planes forgotten too | the same |
| 0x33b050 | 0x320430 | `HandleZoomIn` | kit offset | source unchanged |
| 0x17b1c0 | 0x17bbf0 | `C2DOrderItem::Tick` | the blink lasts 2 x m_speed, then the second leg; new state 3 (half speed) | the same |
| 0x174300 | 0x175420 | `ScrollForward` | only CMD_VOTE_OFF votes, as a toggle (!GetVote, zFTS 0x20b140) | written; the lookup `!CZPersonaState::GetVote(seal->m_ClientIndex)` (zFTS part B, 2026-12-03) |
| 0x17a4a0 | 0x17b000 | `RefreshContext` | the vote list only for VOTE_OFF, "<name> - OFF/ON" with vote / rescind explanations, the name cut to 9; line tags 289 | written; `CZPersonaState::GetVote(seal->m_ClientIndex)` (zFTS part B, 2026-12-03) |
| 0x174e70 | 0x175ff0 | `HandlePad` | push-to-talk through a file flag given to theVoice at the end; closing clears it every frame; collapse 5 x m_order_speed | the same |
| 0x178510 | 0x1792c0 | `SetupCommandDisplay` | the SOP rows show the explanation, their explanation is the persona message | the same |
| 0x176c50 | 0x177a20 | `Disable` | a bool: the close sound only when set (CHUD passes 0) | the same; `orders_close` takes it |
| 0x176bc0 | 0x177990 | `~CSubMenu` (orders.h) | line tags 288 | the same |
| 0x1790c0 | 0x179da0 | `SetupTuples` | in single player the column's reply entries follow as tuples (see "Reply table"); the surrender pair counts two subject numbers; team 32 needs the HUD owner to be the player | the same |
| 0x175d80 | 0x176e60 | `HandleRecoCmd` | reply tuples answered, not ordered; the recognizer restarts only with the menu on | the same; the unit's response left out (owed by zSeal). Done with zSeal (2026-12-10): orders.cpp:HandleRecoCmd (PlayUnitResponse(54)). |
| 0x1748e0, 0x174b60, 0x176a20, 0x177310, 0x17b5c0 | | AllCollapse, RefreshDisplay, Load, constructor, HandleMoving | conversions inline | compiler only |
| 0x173a10, 0x173d20, 0x176500, 0x176a60, 0x178100, 0x178be0, 0x17b550, 0x17b920 | | Tick, ScrollBack, LoadTextures, ClearText, SetupContextDisplay, SetupTeamDisplay, SetTrans, Draw | C2D's new slot (and conversions) | source unchanged |
| 0x173770, 0x173880, 0x17b5b0 | | C2DBitmap / C2D::GetAssetLibs, C2DString::SetTrans | inline header members of zTwoD (0x173880's mark is zTwoD's, at its fence in ztwod.h) | without source |

## New functions

| release | name | source |
|---|---|---|
| 0x173940 | `C2D::SetNode` (guess, row 4) | inline in ztwod.h (zTwoD); comment mark in orders.cpp |
| 0x309c50 | `Headset::StopCurrent` (guess) | headset.cpp: m_allLines cleared, the current line stopped unless it may play |
| 0x30aa90 | `Headset::OpenStream` (guess) | headset.cpp; caller CSnd::Open (zSound, written 2026-12-03) |
| 0x30ab10 | `Headset::FindDevice` (guess, static) | headset.cpp: lgAudEnumerate over the devices for a mono 16-bit 11025 Hz format |
| 0x309a60 | `Headset::Flush` (guess; not in approved-names.tsv) | headset.cpp, the map's settled owner |
| 0x30ad00, 0x30ad30 | HeadsetAudioShutdown / Init | headset.cpp (the map's settled owner), marks there |

None of the module's new functions is in `docs/release/approved-names.tsv`: the names stay guesses.

## Statics and data

| row | object | source |
|---|---|---|
| new 0x48d2e4 | HandlePad's push-to-talk flag | `static bool ptt_pushed` |
| new 0x460518, 0x460520, 0x460530, 0x460558, 0x460560; removed 0x448cc0 | the vote strings; "Cast vote on this player" | RefreshContext's mark |
| new 0x4a1e90, 0x4a1ed0 | the vote buffers' zeroed templates | marks at the two local arrays |
| new 0x446f00, 0x446f4c | the reply table (0x446f4c is entry 0's sound field) | `recoReplyTuples`, mark at the definition |
| new 0x48d2d0 | the reply flag | `static bool recoReplyActive`, mark |
| 0x48d2cc (release) | the first reply tuple's index: a new word (SetupTuples stores it at 0x179f70, HandleRecoCmd reads it at 0x175e74 (release)) | `static int recoReplyFirst`, address comment only: the settled map still counts it inside recoHack's size range (0x48d2c8, 4..12 bytes) and cannot split it yet, so a mark would be refused |
| deviating 0x460580 (@6670), 0x489140 | C2DOrderItem::Tick's jump table, the C2DOrderItem table | marks |
| headset: new 0x5270a0, 0x48e3e0 | DisconnectedTick's buffer and factor guard | marks at the statics |
| 0x48cf1c (exact, settled pair with 0x475398) | `CSnd::m_vagoffset` (zsnd_csnd.cpp), read by ConnectedTick and DisconnectedTick | zSound's object: no mark here (the earlier mark is removed) |
| thezoom: new 0x48e5ac | the NVG static's guard | mark |
| database: deviating 0x496660 | archive, 180 bytes (CZAR) | mark |
| size-only (9) | | no mark |

## Reply table, SetupTuples, HandleRecoCmd (w17)

The release adds a .data table at 0x446f00 (release) of 55 records of 176 bytes (0x2600 bytes, up
to team_table 0x4494d0 (release)); the prototype has no such table, type or strings (none of its
strings occur in the prototype image), so nothing is removed. Its readers: SetupTuples
(0x179fe0..0x17a084 (release)) and HandleRecoCmd (0x175f1c, 0x175f8c, 0x175fdc, 0x1760cc
(release)); a scan of every lui/addiu and lui/load-store pair of the release listing finds no
other (four `lb` hits at 0x43fdf0..0x4435c0 (release) are data decoded as code), and no relocation
falls in the range. The image holds only inline strings and zero words: no pointers, no floats.
The initialisers are generated from the image by `build/release/stage4-w17/gen_reply_table.py`
(scratch), which fails if a string field is not clean or an int is not zero.

`RecoReplyTuple` (orders.h; guess: all names):

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x0 | `char subject[32]` | SetupTuples passes the record as the subject (0x17a074); HandleRecoCmd tests its first letter (0x175fe4) |
| - | +0x20 | `int subjectID` | recoGetWordID(subject) stored (0x179ff8) and passed (0x17a068) |
| - | +0x24 | `char verb[32]` | +36 passed as the verb (0x179ff4, 0x17a02c) |
| - | +0x44 | `int verbID` | stored (0x17a008), passed (0x17a06c) |
| - | +0x48 | `int snum` | the subject number, stored after the tuple (0x17a084); HandleRecoCmd columns 0 / 1 compare it with the tuple's snum (0x175f50) |
| - | +0x4c | `char sound[60]` | HandleRecoCmd: non-empty first byte (0x175fa0, through 0x446f4c) then GetSoundByName(+76) (0x1760d8) |
| - | +0x88 | `char object[32]` | +136 passed as the object (0x17a00c, 0x17a030) |
| - | +0xa8 | `int objectID` | stored (0x17a020), passed (0x17a040); HandleRecoCmd column 2 compares it (0x175f68) |
| - | +0xac | `int unused` | no reader, zero in every entry; keeps the record at 176 bytes (guess: an int) |

Contents: entries 0..34 a team ("TEAM" 0..11, "ABLE" 12..22, "BRAVO" 23..34) with HOLD FIRE /
FIRE AT WILL / (HOLD POSITION) / FOLLOW, each with a sound (SND_TEAM_1_WILL_HOLDFIRE, ...), and
DEPLOY with an object (FRAG, SMOKE, BANG, H E, FRAG TWO, SMOKE TWO, H E TWO, SATCHEL) and no
sound; 35..46 the same orders without a team; 47..54 the deploy objects alone.

- `SetupTuples` 0x1790c0 (release) / 0x179da0: after the surrender pair (which now also advances
  the subject number by 2, 0x179f4c (release)), in single player the start index is stored
  (0x48d2cc (release)) and the flag 0x48d2d0 (release) set; the column's range (0: 0..34, 1:
  35..46, 2: 47..54, other: none) is registered: the three word IDs written into the entry, a
  tuple with the entry's words and IDs, the subject number, sent, no unit, CMD_UNKNOWN, no data;
  the entry keeps its subject number. In a network game the flag is cleared. Team 32 is
  commandable only when CHUD::GetHUDOwner() is the player (0x179d70 (release)); team 25
  unchanged. The rest differs only in stack slots and nops (no conversions: the callee lists
  agree but for the new calls).
- `HandleRecoCmd` 0x175d80 (release) / 0x176e60: an unknown triple rebuilds the tuples and
  restarts recognition only when the menu (m_list) is on; a found tuple at or after the start
  index, with the flag set, is looked up in the column's range (columns 0 / 1 by snum, 2 by
  objectID); the first match: its sound plays (PlaySound(true, NULL, 255)), or without one the
  unit answers (column 0: 'A' Alpha 2, 'B' Bravo 3, 'T' fire team 1; columns 1 / 2: the team whose
  index is m_selection[0]) through PlayUnitResponse(54) (left out, owed by zSeal); then with the
  menu on it collapses as after a complete order (m_shutdown, 4 x m_order_speed, AllCollapse(true),
  the complete sound) and returns. No match falls through to the prototype's handling. The menu
  path restarts recognition only when nothing was taken and the menu is on (0x1764b0 (release)).
  The AI event's position reads +0x1c of the player (CEntity::GetPosW is inline in the release:
  source unchanged). Done with zSeal (2026-12-10): orders.cpp:HandleRecoCmd (the unit response PlayUnitResponse(54)).
- ELF quirks kept: SetupTuple gives a tuple a subject number only in column 0, so in column 1 the
  comparison finds the entry whose number is 0 (or none); a chosen team missing from team_table
  reads team_table[-1] (the release has no test).
- Guesses: the names `RecoReplyTuple`, `recoReplyTuples`, `recoReplyFirst`, `recoReplyActive`,
  the members' names, `unused` as an int, the three objects as file statics; reading the
  sound-less replies as the unit saying no (CHRSND_NO).

## Touched outside the module

- `src/gamez/zFTS/zfts.h` (zFTS): the Headset layout and the four new methods' declarations.
- `src/Apps/FTS/hud/hud.h`, `hud_main.cpp` (Apps/FTS/hud): `OrdersMenu::Disable(bool)`, CHUD::ReInit_Uninit
  passes false.
- `port/compat/lgaud_offline.c`: `lgAudEnumerate` offline stub (no device), FindDevice's new provider call.
- `port/compat/include/gsapi.h` (new) and `port/compat/gsapi_offline.c`: the gsapi provider's
  prototypes in one header (reco.cpp includes it instead of declaring them) and offline stubs for
  the calls the set-up and release now make (gsapi_Init, gsapi_Close, gsapi_LanguageUnLoad,
  gsapi_EngineClose, gsapi_EngineSetParam, gsapi_EngineSetImmediateContext,
  gsapi_ContextUnLoad); see "reco.cpp" below for their answers.

## Other modules must follow

- **gamez/zFTS**: mark the Headset layout; CZPersonaState::GetVote 0x20b140 (ScrollForward, RefreshContext);
  CMission::Open's AI parameter (testLoad no longer passes one).
- **gamez/zSound**: CSnd::Open calls Headset::OpenStream; the CSnd layout (+0x21 byte's name);
  `CSnd::m_vagoffset` (0x48cf1c (release), pair of 0x475398) has a new reader, DisconnectedTick
  (0x30a2a0 (release)).
- **gamez/zSeal**: CZSealBody::OnDeath calls Headset::StopCurrent; confirm that the release's
  MENU_STATE 5 is still `stateFullScreenMapAnim` (CameraZoom::Tick uses the name);
  `CSealUnit::PlayUnitResponse` (0x2e5150 (release), new): HandleRecoCmd's reply calls it with
  CHARACTER_SOUND 54 (CHRSND_NO) on the unit it looks up (0x1760b8 (release)); the call is left out
  until zSeal writes it (a comment at the place). Done with zSeal (2026-12-10): seal.cpp:OnDeath (StopCurrent); orders.cpp:HandleRecoCmd (PlayUnitResponse(54)); menu state 5: stage4-zSeal-e.md.
- **Apps/FTS/hud**: mark Disable's parameter. Done (Apps/FTS/hud part A, 2026-12-04: the
  declaration's comment in hud.h, CHUD::ReInit_Uninit's mark).

## Behaviour risks for stage 5

- A real USB headset is never found in the port (lgAudEnumerate stub): lines play on the TV as before,
  but every queued line runs FindDevice first.
- After the player's death (StopCurrent, once zSeal calls it) only death-damage / +0x21 lines play
  until the next Flush. Done with zSeal (2026-12-10): seal.cpp:OnDeath calls StopCurrent.
- Voice recognition is now set up as in the release: recoInit requests it, the OrdersMenu
  constructor's recoInit2 sets recoInited and then fails at gsapi_Init (offline stub), and
  recoUnInit (the OrdersMenu destructor) now runs the release (stop, unload, close) and deletes
  the headset (Headset::ftsDeleteHeadset), which ftsGetHeadset makes again on the next use.
- **With recoInited set, the simulation pauses while the orders menu listens.**
  recoStartRecognizing sets recoRecognizing even when gsapi_EngineStart fails (0x352b54
  (release)), so recoIsRecognizing() is true from the orders button's press
  (DoOrdersMenuCalculations) on. CCoreState::Tick then skips the task scheduler (0x17c36c
  (release)) and the flash effects' tick (0x17c580 (release)), and the action bitmap shows the
  voice meter (0x3f64dc (release)). The release's only writers that clear recoRecognizing are
  recoStopRecognizing (and its inline copies in recoSetContextByCol and the four threshold
  setters, which restart at once), cbrecoResult (a recognition result, which a failed engine never
  sends) and recoUnInit. recoStopRecognizing's callers in the release: HandlePad (0x174fc8,
  0x1753dc, 0x175480: the button released after a long hold, the close paths), Disable (0x176c8c),
  Enable's no-team close (0x177070) and EnableTuples (0x17a3ac, which restarts). So with an engine
  that does not start, the scheduler stops from the press until the menu closes or the held button
  is released; the HUD's tick (CHUD::Tick, which runs HandlePad) is outside the scheduler, so input
  keeps working and closing the menu resumes the game: no hang. The same code runs in the release
  with any start result (a successful start also sets recoRecognizing, and only a result or a stop
  clears it), so a console whose recogniser cannot start behaves the same; whether the release's
  gsapi_Init or gsapi_EngineStart fails on a console without the headset is not decided from the
  instructions (provider internals).
- The `--nodie` / `--nosee` test switches lose their last effect (testLoad no longer applies them).
- NVG now extends the clip planes by 200.
- The reply tuples: registered only with word IDs, which the offline engine never gives
  (recoGetWordID answers -1: no word counts), so no reply is ever recognised in the port. Where it runs, a reply
  answers instead of ordering (no IssueCommand), a deploy reply has no answer until zSeal's
  PlayUnitResponse is called, and in column 1 only the entry whose subject number is 0 can answer
  (the ELF quirk below). Done with zSeal (2026-12-10): orders.cpp:HandleRecoCmd calls PlayUnitResponse(54).

## reco.cpp: the set-up written (k17, G1)

The release's recoInit sets recoShouldInit whenever ftsGetHeadset gives a headset (always), and
CLoadState::Init calls recoInit in single player (0x39b914 (release)); the OrdersMenu constructor
then calls recoInit2 (0x177460 (release)), so the set-up the source left out as unreachable runs
in the release. All the functions below are exact pairs: the prototype's instructions are the
same and the older source simply never wrote them. No stage-4 marks (see "Corrected on the way").

| release | prototype | function | now written |
|---|---|---|---|
| 0x353310 | 0x336be0 | `recoInit2` | from 0x336c18: AGCParams reset (max energy -4000, the check flag, the count, both adjusted flags: 0x568c90..0x568c9d (release)); recoInited = 1 before gsapi_Init(cbrecoResult, 0); recoSetupLanguage; recoSetContextByCol(0); gsapi_EngineSetParam (1, 0), (0, 1), (8, recoParams.gender, the word 0x44c080 (release)); gsapi_ExecServer(0); per column the word count (the word before result string 0, less 2) into recoNumWords; recoSetContextByCol(0); 1, or -1 after gsapi_ErrorGetString. ELF quirk kept: a failed engine parameter is printed and then treated as 1 |
| 0x353520 | 0x336dc0 | `recoUnInit` | after 0x336de8: the stop (inline), the three contexts unloaded and cleared, the engine closed, the language unloaded, gsapi_Close (its result returned), Headset::ftsDeleteHeadset, recoInited = 0 |
| 0x352f50 | 0x336820 | `recoSetContextByCol` | with recognition set up: a running one stopped, gsapi_EngineSetImmediateContext(engine, RecoCtxData, RecoGcdData, RecoWrdData of the column), recoActiveColumn, a stopped one restarted (ELF quirk kept: a failed switch is printed twice) |
| 0x3523f0 | 0x335cc0 | `recoGetWordID` | the case-insensitive search of the active column's result strings (-1 on a missing string or no match); the one-time prefetch while `once` is set; strlen called and unused |
| 0x352e60, 0x352d80 | 0x336730, 0x336650 | `recoSpeechThresholdUp` / `Down` | with recognition set up: a running one stopped and restarted (no engine parameter) |
| 0x352c90, 0x352ba0 | 0x336560, 0x336470 | `recoThresholdUp` / `Down` | with recognition set up: a running one stopped, engine parameter 9 = recoParams.threshold, a stopped one restarted when that worked |

The threshold setters' common tail is a file-local helper `reco_restart` (`port:` comment; the
ELF has it inline four times). Their ELF result without recognition (and, for the speech
thresholds, set up but not running) is an unset saved register: 0 in the source.

The gsapi provider is offline in the port (`port/compat/gsapi_offline.c`, prototypes in
`port/compat/include/gsapi.h`). The stubs answer as a library whose engine cannot start, through
the release's own failure paths: `gsapi_Init` -1 (recoInit2 prints and returns -1 at 0x35349c
(release); recoInited stays 1, no engine, contexts or word counts), `gsapi_EngineStart` -1
(recoStartRecognizing's failure path: recoRecognizing set, printed once), `gsapi_ExecServer` 0,
`gsapi_GetResultString` -1 with no string, `gsapi_ErrorGetString` a fixed text, every other call
-1 (`gsapi_Close`, `gsapi_LanguageUnLoad`, `gsapi_EngineClose`, `gsapi_EngineSetParam`,
`gsapi_EngineSetImmediateContext`, `gsapi_ContextUnLoad`, `gsapi_EngineStop`,
`gsapi_EngineEnableWords`, `gsapi_EngineDisableAllWords`, `gsapi_LanguageLoadBuffer`,
`gsapi_EngineOpen` (no engine), `gsapi_NotifySetCallback`, `gsapi_EngineSetMode`). The consequence
for the game is under "Behaviour risks".

## Corrected on the way, not release changes

- reco.cpp's `recoInit2` set-up, `recoUnInit`'s release, the inited paths of
  `recoSetContextByCol` and `recoGetWordID`, and the running paths of the four threshold setters
  (table above): the bodies were incomplete in the source of both versions (exact pairs); the
  release is what makes them reachable (its recoInit sets the request).
- `ConnectedTick`'s volume conversion now carries the compiler-only line comment.

## Checks

- Audits pass (see stage4-Apps-FTS-state.md). `srcmarks.py --check Apps/FTS/game`: ok. Sweep
  `units total 243 ok 243 fail 0`; link `exit=0 undefined=0 multiple=0` (after the k17
  corrections too; the gsapi stubs are in the existing unit port/compat/gsapi_offline.c).
