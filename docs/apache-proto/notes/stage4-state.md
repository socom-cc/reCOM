# Stage 4: Apps/FTS/state (SOCOM 2 prototype)

Files: `src/Apps/FTS/state/` (`st_core.cpp`, `st_exit.cpp`, `st_load.cpp`, `st_menu.cpp`, `st_mpexit.cpp`, `st_reboot.cpp`, `st_shutdown.cpp`, `state.h`), and the states' classes in
`src/gamez/zFTS/fts_state.h`. Map rows: 67 deviating, 41 new, 24 removed, 17 exact. Written 2026-12-24.

Second agent (2026-12-24): no fault. All of the states read beside the target, but `PauseGame` and most of the order of `RunEventAnim`'s table; the author's tests run again with other seeds (all functions, 25 sequences of
loads, 8 of menus, 8 of debriefs, 8 of movies, 6 of missions, 4 of rounds), 0 differences. Little is proven by three of the four cases of `OnMenuStateOption` (both sides stop at a bad address) and by the functions that end in
`LoadExecPS2`. Not looked for member by member: first values. Not read: the way from the menu to quitting.
After it: without the reboot's empty third argument in our build (`COptions::Parse` opens it as a file, the first time before the IOP is connected).

Method: every deviating and new function read in the instructions of `s2_proto.elf`, then run against our compiled source (see "Checks"). Ghidra read-only. Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**All states.** `CGameState`'s constructor takes the name. A new virtual, `OnChatMessage` (+0x28), gets the network's texts.

**Mission** (`CCoreState`).
- The loader thread's stack, 69632 bytes, comes from the heap when a load starts (0x4b12f0) and is given back when the load state ends (0x4b12b0). It was a static array.
- Six tasks more or renamed (0x4b19e0): `body_collide_tick`, `entity_preposttick`, `target_pretick`, `target_post_tick`, `ai_posttick`, `appCamera_tick`. The camera is one of them.
- The frame (0x4b14f0): the FIFO ends and the buffers are swapped before the camera's update; the occlusion test, the ripples, the iris and the blur; the clear is sent here, not with the swap; the HUD's phase
  `HUDSET2` is drawn, from the buffer that `RenderWorld`'s answer names; the HUD stands still while the end fade runs.
- A chat line during a mission goes into the HUD's messages (0x4b2110).

**Movie** (`CCinematicState`).
- A movie is an entry of `mpeg_subtitles.rdr` (0x4b3120): its file, its subtitles (`AT` seconds, `PRINT` a text's id) and their look (`SCALE`, `POS`, `COLOR`, `SPACING`, `WIDTH`, three justifications).
- Three lines stand on the screen: the last text below, the two before it above. A text wider than the width is cut in two (0x4b24e0).
- `UIPlayMPEG`'s new tags: a movie in the game, in fields or whole, a part of the picture, a place on the screen, the audio stream.

**Loading** (`CLoadState`). The network game's type comes from the mission list, its time and rounds from the menus' valves (300 s and 9 rounds without any); `mpconfig.rdr` and `e3config.rdr` are gone. The seals are made
only once the game's object is there, then the turrets that waited. A late joiner joins as soon as he has loaded and is a ghost unless he watches. The loader thread stands still while the frame is drawn.

**Menus** (`CMenuState`). The skipped menu goes straight to the load state. The messages that wait for the player are shown (0x4b82a0): in the lobby in the rooms' chat lists, else in the net game's (0x4b8940). Seven more event names.
`SuspendMenuInput` (0x4b79b0). The bank `UIVOICE`. The whole sound system is ticked.

**Debrief of a mission** (`CExitState`). The four parts are functions of their own: objectives (70, 23 and 7 of a hundred), stealth, accuracy, teamwork; together 0.45, 0.2, 0.1 and 0.25. The four seals are those of the player's team. A
won mission goes into the career (0x4b5f20). Times from a thousand hours on show 999:59:59.

**Debrief of the net game** (`CMPExitState`). The lists show points, kills and deaths, without the spectators, the clan in brackets. The living and the round's result bring points (0x4e4db0). After the last round:
the player's own row (0x4e5990), his record sent (0x4e5120), a new rating (0x4e53c0). The turrets get their shots back for a new round.

**Reboot and shutdown.** Neither ends the renderer nor the pad any more. A build from the host starts itself again by its own name.

**Texts of the set language:** `UIMn` (menus), `UILd` (loading), `UIX` (debrief), `UIMPX` (the net game's) are loaded and given back by their states.

## What a state takes and gives back

| state | taken in `Init` | given back |
| --- | --- | --- |
| menu | texts `UIMn`, three texture buffers, the relocator, banks, anims, the reboot handler | `UnInit` |
| load | texts `UILd` (only while the menu is made), the menu, the loader's stack (with `Load`) | `Init` itself; `UnInit` |
| mission | tasks, HUD, the frame's clear off | `auxUnload` (tasks, HUD); `UnInit` (clear on) |
| movie | buffers, three strings, video mode, PCM channel, clear | `UnInit`; the entry's texts at the next `SetMovie` or `~CCinematicState` |
| both debriefs | texts, menu, anims, the picture cleared with each swap | `UnInit` |

Who ends each wait in our tree: `CLoadState` waits for the loader thread (`LoadThreadEntry` clears `m_loading` at its end), for the network's object index and the start flag (zNetwork's callbacks and, for the host,
`Tick` itself), for the end of the fades (its own clock). The movie waits for the movie's end or CROSS. The debriefs wait for the player's button; in the net game the host's timer ends them.

## Guesses

- Members: `m_new_rating`; `CCinematicState`'s `m_savedRenderHeight`, `m_savedBilinear`, `m_interlace`, `m_in_game`, `m_audio_stream`, `m_subtitles`, `m_has_dest_rect`, `m_bilinear`, `m_source_rect`, `m_dest_rect`, `m_time_elapsed`.
- The subtitles' file-level variables; the two records of the debrief (`ObjectiveCounts` and the career's); the helpers `SetUiInt` and the player's hit share.
- The header `Apps/FTS/game/rating.h` and the names of `CRating`'s two members read here (below, "Interim").
- Team bit 0x20000 marks the ones to be saved in the teamwork part.

## Quirks of the target kept in the source

- Movie: the list takes a copy of each text's record and the new one stays behind (8 bytes each time). No bound on the text that is cut in two. The saved buffers are used only at 448 lines. In a movie's entry
  `LEFT_JUSTIFIED` counts less than the other two tags. A word at 0x559970 is cleared and read by nothing (not in the source).
- `CCoreState::OnChatMessage` puts the sender and ": " in front of the text, then shows the text alone.
- `CMenuState::Tick` ticks the fade of the sound groups twice. `ONSTART` as an event name runs nothing.
- `CMPExitState`: the first of the list is the first candidate for the best player whatever his side, also when he has left. In the game's record one number is the last game's, not the sum. Without a net game the
  calculator of the rating is lost. The hit share of the list compares a number with itself and is always written.
- `CLoadState::m_tick_alarm_id`, `m_ghost_ok`: written or never used, read by nothing.

## Where the source stands apart from the target

- A movie that is not in the list is taken as a file's name, as SOCOM 1's data needs it. The height of the movie's work area is SOCOM 1's picture's (twice the target's). `zVid.renderHeight` is also kept and set back in 480p, where
  the target leaves half the height behind.
- Tests for NULL where the target reads through it: the HUD's font, the voice, the player in the debrief, the net game and its list in `CMenuState::OnChatMessage`, an empty list in the search for the best player.
- The clan's buffer has 24 bytes (8 in the target, enough for the clans' four letters).
- `newlib`'s heap lock is taken while the loader thread is stopped, which the target's library does not need: else the frame could wait for a lock that the stopped thread holds.
- SOCOM 1's `GetKills` of `st_exit.cpp` and SOCOM 2's of `st_mpexit.cpp` are one name with two rows in the map.
- The map lists `KM_GetSoftwareKeyPair`'s key (0x50d638) under `st_shutdown.cpp`; it is the network library's.

## Interim: what other modules end

| where | what is missing | who |
| --- | --- | --- |
| `st_mpexit.cpp`, `GetNewRating` (0x4e53c0) | `CRating` (0x4f7350 to 0x4f7ea0). The function is written and compiled as soon as `Apps/FTS/game/rating.h` exists (it does on `s4-hud3`, compiled against it); until then `m_new_rating` is 0 and no rating is sent | Apps/FTS/game (`rating.cpp`) |
| `CMPExitState::UnInit` (0x4e3420) | `SetLensEffectInstance(NULL)` (0x4b4940), written the same way under `thezoom.h` | Apps/FTS/game (`thezoom.cpp`) |
| `CLoadState::Init` (0x4b99f0) | our `recoInit2` still wants `recoInit`'s request; SOCOM 2 has no `recoInit`. On `s4-hud3` it is gone and the call with it: take that side at the merge, as for `recoTick(&theReco)` and `m_running` in `st_core.cpp`, `recoGrabMemory(&theReco)` in `main.cpp` | Apps/FTS/game (`reco_ver2.cpp`, 0x4f8700) |

## What other parts owe, or can take out now

- The network: `CMenuState::Init` (0x4b84b0) starts none in SOCOM 2. `zNetInitialize` is called by `UIDMEInit` (0x1f2850) only, `zNetLoadIRX` by the network's thread (0x3916f0) only. `DMEInit` is a command of SOCOM 2's menus: with
  SOCOM 1's data nobody calls it, so a net game does not start; single player asks nothing of it. `CZNetGame::m_max_round_count` is still written by `fts_net_game.cpp` and read by nothing.
- zNetwork / zLobby: `CZOnlineLobby::GetDMEJoinedCount` and `LobbyDMEJoinedCount` have no user left.
- Apps/FTS/hud: `GetTeamMembers` (0x4ecf80, `hud_scorepopup.cpp`) goes through the list by `CEntityItr::Advance`, which no longer skips team bit 0x20000 (0x4b5ea0); the target asks `IsSeal` first.
- `motion.rdr`'s reader (0x4b005c) is `database.cpp`'s.

## The HUD's calls

`CCoreState::Tick` calls the HUD in another order than SOCOM 1: `PreDITick`, `PauseGame`; after the camera's update `PostDITick` and `PauseGame` again; `Tick` only when the end fade is not running, before
`AlphaEnable(true)`; `DrawPhase` for `HUDSET1`, `HUDSET2` (new), `HUDSETSMALL`. SOCOM 1's data has no library for `HUDSET2`; the HUD then puts its elements into the release's phases (`hud_middle_phase`, `hud_main.cpp`). None of the members that change in SOCOM 2's `CHUD` is used.

## What needs SOCOM 2's data

With SOCOM 1's archives missions, menus, movies and debriefs should run as before: read and tested in parts (below), nothing was booted. Without effect until SOCOM 2's data is there: the movie list and its subtitles, the four text archives, the bank `UIVOICE`, the three
scoring valves (no action sets them, so nothing is taken off for alarms, radio calls and cameras), the mission list's game types and the menus' valves (300 s and 9 rounds then), the debriefs' new variables. Missing
archives and banks are looked for and passed over. Neither of SOCOM 2's two data folders has a movie file.

## Touched outside the module

- `zFTS/fts_state.h`: the states' classes. `zFTS/zfts.h`, `fts_mission.cpp`: `m_mpconfigRdr` and the two interim start values of the round valves are gone. `zSeal/zseal.h`: the getters of `CSealStats`.
  `zNode/znode.h`: a mark (`CNode::SetActive`, which the map gives to `st_core.cpp`).
- `m_unk_34` in `CSealStats` is the actions done and bonus objectives in the record that is sent; the name is left to zSeal.

Settled of other notes: `stage4-zUI.md` (`st_menu.cpp`: event names, the message queue, `UIMn`, the skipped menu, `PreGetSprPacket`; `CMPEG::Run`; integer variables of the debriefs), `stage4-zSound.md` (its three points of
`st_menu.cpp`), `stage4-zLobby.md` (`OnChatMessage`, `GetLadderRanking`, `GetDMEJoinedCount`, `SetPlayerStats`), `stage4-zFTS.md` (the message ring's first reader, the round valves, `mpconfig.rdr`, `SetRespawnValve`),
`stage4-zEntity.md` (the tasks), `stage4-zCamera.md` (the camera's task), `stage4-zRender.md` (occlusion, iris, blur), `stage4-zAnim.md` (the movie's members), `stage4-zMPEG.md` (`Run`'s fourth argument), `stage4-zSeal.md`
(the second loop of `CMPExitState::Init`).

## Checks

- Compile sweeps, fail 0: every directory of `src` with units, 280 units. The test hooks (`port/test-hooks`): 40 compile; `hook_spawn.cpp` does not (it reads private members of `CDynTexList`, also before).
- `srcmarks.py --lane apache-proto --check Apps/FTS/state`: ok (with this module not in `stage4-modules.tsv`). In the release lane two findings, both `GetDeaths__10CSealStatsCFv`: gone in the release, back in SOCOM 2. The tool knows that
  case for a mark, not for a row without source.
- `literals.py`: 1116 literals, 0 off. No literal of these files stands without its word where the port's compiler would cut it.
- The target's instructions against our compiled source in the emulator, raw 32-bit words, no tolerance, 0 differences, 4 to 4000 cases each: every new and every deviating function of the seven files but those named below. Among the cases:
  no player, no net game, not the master, late joiners, empty lists, NULL, times below 0 and above a thousand hours, missing texts and archives. The constructors on memory filled with two patterns.
- Sequences in the real order, everything compared after each step, 0 differences: 200 pairs of loads (alone, host, client, late joiner; 5005 steps), 6 runs of three missions (372), 60 runs of three menus with a debrief or a reboot
  between (2136), 60 of three movies (1016), 100 of three debriefs (1500), 24 of three rounds' debriefs (288).
- Members that neither side sets and that the first `Init`, `Load` or `SetMovie` writes before a read: `CMenuState` `m_menu`, `m_iopregh`; `CLoadState` `m_fadeup`, `m_fadedown`, `m_voiceover_started`, `m_time_elapsed`, `m_waiting_for_x`, `m_abort` (`m_tick_alarm_id` is used by nothing); `CCoreState` `m_world`, `m_hud`, `skyColor`; `CCinematicState` the
  saved values, the two rectangles, `m_fadeOnSkip`, `m_time_elapsed`. `theGame` is static, so all are 0 at the start.
- Faults found and corrected on the way: three literals one unit low, the string that takes the second half of a cut text, the order of the three justifications.
- Set for the tests: `CRdrArchive::version` 1 and `CVideo::m_defaultFrameRate` 30 in ours, as start-up does. The player's character type empty on our side only, in a third of the cases of `CLoadState::Tick`. The height given to the movie,
  halved for ours. The cues of a movie always had different times (the order of equal ones is the sort's).
- Not compared: the three bytes behind the name in a room's chat line (no member); what a list frees.
- Never reached: a time of 2^31 ms and more; the two NOPs behind some jumps; the sign correction of a halfword above 32767 in `CMPExitState::Init`.
- Only read: `~CCinematicState`, the static initialisers, the library's templates.
- Controls: single instructions of the target altered, first with a part of the seeds of the run, then what nothing had noticed again with all or most of them: about 4970 in 55 functions, all of their instructions that can be altered.
  About 450 were noticed by nothing and were read in the instructions. Seven holes in the tests were found that way, closed and run again without a difference: `m_loading` and `m_loadstarted` before `Load`; the pad's two motors at
  `OnPush`; `m_world` before `Init`; more than eight seals in `SetAccuracyStatUiVars`; right-justified subtitles; a line that does not begin at the string's first letter; rounds in which nothing was planted and nobody rescued. The rest:
  - the address of an object of which only one exists (`zTaskScheduler`, `theUIVarManager`, `ZAnim`, the texture manager, a local list), given to a stand-in; what a base class's constructor stores before the derived one
  - values that the stack still holds from the run before: cleared local records, the copies of the member pointers, a static table that is filled once
  - stores that repeat a value or are overwritten: the relocator's three words, the two sound names read twice in `CMenuState::Init`
  - work without a result: the target looks for the subtitles three times and drops what it finds; the count of the players in the team's totals, whose only user is a comparison that is never true
  - limits where both sides give the same: 30 and 100 as the largest value, unrolled loops, 2 as the smallest number to sort; the lowest bit of a weight, gone with the rounding to an integer; an address of an empty text altered to one of cleared memory
  An alteration that ended only in a crash was not counted as noticed.
- Stand-ins on both sides, so not tested here:
  - Apps/FTS: `CHUD`, `CRating`, `recoIsRecognizing`, `CGame`, `CGameMenu`
  - zFTS: `ftsGetPlayer`, `OnSealTeam`, `OnTerrTeam`, `CZPersonaState`'s questions, `CZGameState`, `CZSealState`, `ftsNetwork*`, `CMission`'s loads, `OnMissionStart`, `RemoteRespawn`
  - zSeal, zVehicle: `UpdateMvpScore`, `SecondMvp`, `UpdateTeamScores`, `RefillAmmo`; zLobby: `Get`- and `SetPlayerStats`, `theLobby`, `ComeFromLan`
  - zUI, zTwoD, zReader, zValve, zAnim: `CRdrEditor`, `CUIVarManager`, `CUIVariable`, `C2DString`, `CLocale`, `CRdrArchive`, `zrdr_*`, `CValve::Create`, `CZAnimMain`
  - zMPEG, zVideo, zRender, zSound: `CMPEG`, `CVideo`, `zVid_*`, `CPipe`, `CTexManager`, `CSnd`, `snd_*`, `sceGs*`
  - threads, `_memalign`, `new`, `sprintf`, `strcmp`
- Not run on the console or in PCSX2.
