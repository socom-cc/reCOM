# Stage 4: Apps/FTS/state

Files: `src/Apps/FTS/state/st_core.cpp`, `st_exit.cpp`, `st_load.cpp`, `st_menu.cpp`, `st_mpexit.cpp`,
`state.h`, and the two new units `st_shutdown.cpp`, `st_reboot.cpp`. Map rows: 57 exact, 42 deviating,
8 new, 10 removed (`notes/state.md`). Worker `socom-release-stage4-w16`, 2026-11-29 / 2026-12-03.

Second agent: `socom-release-stage4-check-k17`, 2026-12-03: matches the release; one data pair (`@3473`) settled, five names now the user's decisions.

Method: both executables' instructions side by side (the earlier checkers' objdump listings, sliced
and diffed with callees and data mapped through `function-map.tsv` / `data-map.tsv`; scratch
`build/release/stage4-w16/`), the release Ghidra program read-only for structure, strings and
tables read from the images. Addresses without a tag are the prototype's.

## Layouts

The state classes are declared in `gamez/zFTS/fts_state.h` (zFTS, not worked): the members below are
there as compile-only edits with `port:` comments, no `release:` marks; zFTS marks them.

### CCoreState (192 -> 208 bytes)

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0xc0 | `m_endFadeTime` (f32, guess: name) | constructor stores 1.0 (0x17cb74 (release)); Tick resets the fade left to it |
| - | +0xc4 | `m_endFadeScale` (f32) | constructor: 1 / +0xc0; Tick multiplies the fade left by it |
| - | +0xc8 | `m_endFadeLeft` (f32) | constructor: +0xc0; Tick counts it down by dT (0x17c2c8 (release)) |

theGame's members after `m_coreState` move by 16 (stage4-Apps-FTS.md).

### CCinematicState (32 -> 36 bytes)

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x20 | `m_fadeOnSkip` (bool, guess: name) | SetMovie's new 2nd argument stored there (0x17d224 (release)); Tick reads it (0x17cedc, 0x17cf18 (release)) |

### COurGame (zgame.h, zGame checked): the two new members

`m_shutdownState` (CShutdownState, +548 (release)) and `m_rebootState` (CRebootState, +556), names
guesses, with `release: new member` comments; the layout itself was settled in stage4-Apps-FTS.md.
CShutdownState / CRebootState (fts_state.h) gained a constructor and an out-of-line UnInit.

### CLoadMenu (state.h; 3520 -> 2192 bytes)

A bare CGameMenu in the release (CLoadState::Init news 2192 bytes and stores only the table at
+0x88c): `m_bitmaps` (+0x890), `m_text` (+0xbb0), `m_pulseTime` (+0xdb4) removed with MyTick and
PrepControls.

### Seen, not this module's

- CNetClock (zNetwork) has no `m_save_max_game_time` in the release: GetTimeInRoundSec reads +8
  (was +0xc), GetTimeInGameSec +0x10 (was +0x14), CLoadState::Tick stores only the first word,
  CMPExitState::Init's game-over clears end at +0x19. The source uses names, so nothing here
  breaks; CLoadState::Tick now stores `m_max_game_time` only.
- CZSealBody's `m_mp_stats` / `m_stats` are at +0x47c / +0x4d0 (were +0x46c / +0x4c0); CSealStats'
  own layout is unchanged.
- CDblBufTextureRelocator (zUI) is 32 bytes (was 28): a word at +0x1c (g_relocDblBuf's mark).

## Changed functions

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x17cae0 | 0x17d730 | `CCoreState::CCoreState` | the three end-fade floats | the same |
| 0x17c690 | 0x17d2e0 | `CCoreState::Init` | only CHUD's size (0x14ea0) | source unchanged |
| 0x17c270 | 0x17ccd0 | `CCoreState::Tick` | a single-player end fade: when the mission is not running, not held by m_DelayEndMission and not networked, the fade counts down, the frame's input-side work and tasks stop, CVideo::Fade(t); at its end 0x1f84f0 (release) (zFTS's new `CMission::EndMission`; name: the user's decision, row 58); else the fade resets. No CBench, StatusLine, GetAssetReport; blankDisplay cleared after a skipped swap; the flashes tick only when not recognising; the score pop-ups draw (0x421550 (release)) | written; EndMission's body (the prototype's nofade end of OnMissionComplete) stands in; the pop-up Draw waits for Apps/FTS/hud |
| 0x17c1f0 | 0x17cc70 | `CCoreState::UnInit` | then Fade(1) and 0x2b1750 (release) (zSeal, `FreeAltitudeBatch`; name: the user's decision, row 164) | Fade written; the call waits. Done with zSeal (2026-12-10): st_core.cpp:CCoreState::UnInit. |
| 0x17cbd0 | 0x17d7f0 | `CCoreState::OnPop` | a zVid_Sync0 before m_skip_swap = 2 | the same |
| 0x17cfc0 | 0x17db20 | `CCinematicState::Init` | sounds paused, the headset flushed (Headset::Flush), half a second of idle CD awaited (RCNT0 against zSys.timerTicksPerSecond / 2), the first-frame flag set; in DTV480P zVid_SetScissorRect(640x224) / zVid_SetOffset(640x448) instead of the buffer swap | the same |
| 0x17ce40 | 0x17d9d0 | `CCinematicState::Tick` | CROSS on KEY_RISING; without m_fadeOnSkip the movie ends at once; swap `(!firstFrame, true)`, flag cleared | the same |
| 0x17ccf0 | 0x17d900 | `CCinematicState::UnInit` | DTV480P: scissor and offset back to 640x448; otherwise blankDisplay set; line tag 326 (was 275); the player's controller's pad buttons cleared (0x28faa0 (release), zSeal, `CSealCtrl::ClearPadButtons`; name: the user's decision, row 149); sounds resumed | written; the pad call waits. Done with zSeal (2026-12-10): st_core.cpp:CCinematicState::UnInit. |
| 0x17d1d0 | 0x17dc60 | `CCinematicState::SetMovie` | a 2nd parameter into m_fadeOnSkip | the same |
| 0x33b370 | 0x320740 | `CExitState::Init` | no CSnd::UIOpen; objectives counted only when displayed and their new bit 4 is clear, totals counted too | the same (bit: `m_bUncounted` in zfts.h, compile-only) |
| 0x33b7e0 | 0x320b60 | `SetRoundStatUiVars` | 4 arguments; the eleven per-seal counters gone; StatStealthPct, StatAccuracyPct, StatTeamworkPct, StatOverallPct, TimeInGame; objectives 0.75 / 0.25 | rewritten from the release |
| 0x33b300 | 0x3206d0 | `CExitState::Tick` | CSnd::PostTick for CSndInstance::PostTick | the same |
| 0x33b1f0 | 0x3205c0 | `CExitState::UnInit` | no CSnd::Close | the same |
| 0x33b2a0, 0x3fb970, 0x395670 | | `~CExitMenu`, `~CMPExitMenu`, `~CMenuStateMenu` | CGameMenu's table +0x88c | source unchanged (marks above the inline definitions) |
| 0x395e10 | 0x3793e0 | `CMenuState::Init` | GetLandmarkFarPlane on the camera; no CSnd::Close; SetupSoundGroups for UIOpen; the typewriter sound (0x39fe90 (release), zUI); zSysFifoSetMenuMode(true) | written; the zUI call waits |
| 0x395580 | 0x378cd0 | `CMenuState::UnInit` | zSysFifoSetMenuMode(false) | the same |
| 0x395c60 | 0x379240 | `CMenuState::Tick` | 0x302a20 (release) (zSound, `CSnd::TickGroupVolTemp`; name: the user's decision, row 173); g_relocDblBuf +0x1c cleared after both Loads | the call written by zSound (2026-12-03); the stores wait (comment) |
| 0x3956d0 | 0x378e10 | `CMenuState::OnPop` | RestartBackgroundMPEG gets a new argument 0 | source unchanged (zUI's signature) |
| 0x395020 | 0x3788c0 | `CMenuState::RunEventAnim` | the inlined GetEvent knows 12 more events | the same (GetMenuEvent's table, numbers 33..44: zui.h has no names) |
| 0x396330 | 0x3798e0 | `IOPRebootHandler` | CMemCard::ReInit in both phases; before: UnloadAllSounds, Close only while streaming (a guarded local flag); after: SetupSoundGroups, UIOpen only when closed; the typewriter sound (waits) | the same |
| 0x39b750 | 0x37f550 | `CLoadState::Init` | the menu a bare CGameMenu; network: UpdateLocalPersona unless late, 0x206dd0 (release) (zFTS, `CZSealState::ClearRemoteGuyList`; name: the user's decision, row 61); the config from theMission's mpconfig.rdr reader (+0x5c0 (release), read by CMission::Init); a database mismatch aborts to dlgNetError.rdr | written; mpconfig.rdr read and freed here as a stand-in; the zFTS call made (zFTS part B, 2026-12-03) |
| 0x39ae80 | 0x37e940 | `CLoadState::Tick` | no bitmaps or text lines; host: one clock store; SetE3RoundCount(0) at the start; menus/no DME: abort to dlgNetError.rdr (the late joiner's return to the lobby is gone: @3473 0x4608c0 "dlgGameLobby.rdr" removed, settled pair); failed ghost join: dlgNetAbandoned.rdr (the string 0x4775c0 (release) is new; the map has no row for it: an address comment); a former late joiner aborts on game over / menus | the same |
| 0x39ace0, 0x39b990 | | `CLoadState::UnInit`, `~CLoadState` | CGameMenu's table offset | source unchanged |
| 0x39ae20 | 0x37e6e0 | `~CLoadMenu` | no members left | source (mark above) |
| 0x3fbc50 | 0x3dcee0 | `CMPExitState::Init` | hit share only with shots; UpdateLocalSeal; 0x2b1750 (release) | written; the zSeal call waits. Done with zSeal (2026-12-10): st_mpexit.cpp:CMPExitState::Init. |
| 0x3fb9d0 | 0x3dcc60 | `CMPExitState::Tick` | no TickMpStats; CEntity::ClearInvalid in play / new round | the same |
| 0x3fb7f0 | 0x3dca90 | `CMPExitState::UnInit` | CNodeAction::Reset before ResetDeathCam | the same |
| 0x3fc170 | 0x3dd3c0 | `TickMpStats` | the two team-total rows; its caller is zAnim's new 0x1d7490 (release) | the same; nothing calls it in the port until zAnim |
| 0x3fc610 | 0x3dd820 | `SetMpStatUiVars` | PointsEarned = the player's m_stats.m_sMvpScore; no team walk; no team totals | the same |
| 0x3fc370 | 0x3dd5a0 | `SetStatLbUiVar` | seals with m_left_game left out | the same |
| 0x3fcba0 | 0x3dded0 | `SetFinalTeamTotalsUiVar` | the hit percentage is the team mean (a static copy of GetHitPct's member pointer compared per entry) | the same |
| 0x3fce30 | 0x3de0d0 | `CSealStats::GetHitPct` | inline conversion | compiler only |
| 0x3fcb80, 0x3fcb90, 0x3fcae0, 0x3fcb30, 0x3fcdc0 | | GetGameStats, GetRoundStats, GetTimeInGameSec, GetTimeInRoundSec, CompareSeals | layouts (above) | source unchanged |

Compiler-made, no fence (srcmarks notes): ActionItem::GetEvent (the table above), `__sinit_st_menu.cpp`.

## New functions

| release | name | source |
|---|---|---|
| 0x432760, 0x432770, 0x432780, 0x432810 | `CShutdownState::UnInit`, `Tick`, `Init`, constructor (guess: names, rows 235-237, sheet 2 row 558) | `st_shutdown.cpp` (new unit): Init shuts down like Reboot and loads `cdrom0:\NTGUI.ELF;1` with {"cdrom0:\SCUS_971.34;1", "-m", "dlgReturnFromNTGUI2.rdr"} (host: ntguihost.elf with ftsd0.elf) |
| 0x43d460, 0x43d470, 0x43d480, 0x43d500 | `CRebootState::UnInit`, `Tick`, `Init`, constructor (rows 238-240, sheet 2 row 597) | `st_reboot.cpp` (new unit): Init reloads SCUS_971.34 (host: ftsd0.elf) with {"-m", "dlgAfterReboot.rdr"} |

The new units: the port's build lists are globs (`port/CMakeLists.txt` `file(GLOB_RECURSE ...
src/*.cpp)`, `port/tools/sweep.sh` `find src -name '*.cpp'`), so nothing was changed there; the
sweep counts 243 units.

Names brought to the user's decisions on 2026-12-04 (row 45): CMPExitState::Tick calls
`CEntity::ClearInvalid` (was `PurgeInvalid`).

## Removed functions

| prototype | function | source |
|---|---|---|
| 0x3793d0 | `CMenuState::SetSkipMenu` | definition and declaration deleted |
| 0x37f940, 0x37fa30 | `CLoadMenu::MyTick`, `PrepControls` | deleted with their members |
| 0x321260 .. 0x3212e0 (7) | CSealStats GetDeaths, NumCQBUsed, NumGrenadesUsed, NumSecondaryRoundsFired, NumTimesSeen, NumRestrained, NumStealthKills | definitions (st_exit.cpp, no fence) and declarations (zseal.h) deleted |

## Statics and data

| row | object | source |
|---|---|---|
| removed 0x474d1c, 0x474d20 | mpegWorkspaceSize, gsTexAddr | immediates in the release: enum constants, removed marks |
| new 0x48d2f4 | the cinematic first-frame flag | `static bool cinematic_first_frame` |
| removed 0x4756e4 | oddeven's guard | named in Tick's mark (the release's guard 0x48d2fc has no row) |
| st_exit: removed 0x43b548 .. 0x43b5e8, 0x43b600, 0x45aa08; new 0x44c068, 0x4712b8 .. 0x471300 | the old member-pointer table and format; "00:00:00" and the new names | SetRoundStatUiVars' mark |
| st_menu: new 0x477060 .. 0x477170 (12) | the new event names | a mark per table line |
| st_menu: new 0x48e7ac | IOPRebootHandler's flag guard | mark at the local static |
| st_menu: deviating 0x572960 | g_relocDblBuf, 32 bytes | mark |
| st_load: removed 0x460880, 0x460888, 0x460890, 0x4608c0 (@3473, "dlgGameLobby.rdr"), 0x4608f0, 0x460920 .. 0x4609d8 | the text lines, the lobby return, "e3config.rdr", PrepControls' names | Tick's, Init's and PrepControls' marks |
| st_load: 0x4775c0 (release) "dlgNetAbandoned.rdr" | new string, no map row | address comment at its AbortLoad |
| st_mpexit: new 0x44c430 | GetHitPct's record for the static | mark |
| st_shutdown / st_reboot: new 0x455ce0, 0x480198 .. 0x4801d8, 0x480478 .. 0x4804b8, 0x48d1a0, 0x48d1a8 | arrays and strings | the new functions' marks |
| size-only (10) | winit, oddeven, both animfiles, init$3390, @2414, @2557, @2571, @3471, c_arrStatFuncs | no mark |

## Touched outside the module

- `src/gamez/zFTS/fts_state.h` (zFTS): CCoreState's three floats, CCinematicState::m_fadeOnSkip,
  SetMovie's parameter, SetSkipMenu's declaration and the stale `friend int main` deleted,
  CShutdownState / CRebootState constructors and UnInit out of line. `port:` comments.
- `src/gamez/zFTS/zfts.h` (zFTS): `CMissionObjectiveCam::m_bUncounted` (bit 4 of +0x40; m_unused 27).
- `src/gamez/zGame/zgame.h` (zGame, checked): COurGame `m_shutdownState` / `m_rebootState` with
  `release: new member` comments; the stale `friend int main` deleted.
- `src/gamez/zSeal/zseal.h` (zSeal): the seven removed getters' declarations deleted.
- `src/gamez/zAnim/zanim_menu.cpp` (zAnim): UIPlayMPEG's SetMovie passes `true` (the release's 1).

## Other modules must follow

- **gamez/zFTS**: mark the layouts above; CMission's new `EndMission` (0x1f84f0 (release); the user's name, row 58; CCoreState
  stands in for it), its mpconfig.rdr reader at +0x5c0 (CMission::Init 0x1fb88c (release); then
  CLoadState::Init reads it instead of its own stand-in), `CZSealState::ClearRemoteGuyList`
  (0x206dd0 (release), CLoadState::Init), the writer of the objective bit 4.
- **gamez/zSeal**: `CZSealBody::FreeAltitudeBatch` 0x2b1750 (CCoreState::UnInit, CMPExitState::Init), the pad
  clear `CSealCtrl::ClearPadButtons` 0x28faa0 (CCinematicState::UnInit); both names the user's
  decisions (rows 164, 149). Done with zSeal (2026-12-10): st_core.cpp:UnInit / CCinematicState::UnInit; st_mpexit.cpp:Init.
- **Apps/FTS/hud**: `hudGetHudPopups` 0x421550 and the pop-ups' Draw in CCoreState::Tick. Done (Apps/FTS/hud part B, 2026-12-04):
  CCoreState::Tick calls `hudGetHudPopups()->Draw(camera)` (0x17c5e0 (release)), also where the table above says the Draw waits.
- **gamez/zUI**: `LoadTtySound` 0x39fe90 (CMenuState::Init, IOPRebootHandler); the 12 new
  ActionItem events by name; CGameMenu::RestartBackgroundMPEG's parameter (OnPop passes 0); the
  relocator's word +0x1c (CMenuState::Tick clears it after each Load). Done (zUI part B,
  stage4-zUI-b.md): the two LoadTtySound calls, OnPop's NULL, the two clears, GetMenuEvent by name.
- **gamez/zSound**: `CSnd::TickGroupVolTemp` 0x302a20 (CMenuState::Tick; the user's name, row 173). Done: zSound wrote it and the call.
- **gamez/zAnim**: 0x1d7490 calls TickMpStats (file-local here); the new zanim_menu.cpp command
  0x1d32d0 calls SetMovie(name, false). Done (zAnim part C, 2026-12-04: `stage4-zAnim-c.md`);
  TickMpStats now stands outside st_mpexit.cpp's unnamed namespace so zanim_menu.cpp can call it,
  and CMenuState::HaltBackgroundMPEG / RestartBackgroundMPEG (st_menu.cpp) answer the menu's
  bool and pass a movie name on.
- **gamez/zNetwork**: CNetClock without m_save_max_game_time (its users).
- **gamez/zUI / gamez/zNetwork**: theGame's m_shutdownState / m_rebootState users (CGameMenu::SwitchMenu,
  RecoverFromNetError). SwitchMenu done (zUI part B).

## Behaviour risks for stage 5

- A single-player mission whose state is not running (and not held by m_DelayEndMission) now fades
  out over a second, stops ticking and pushes the exit state through the EndMission stand-in; with
  the prototype's zFTS still in place this can also happen after an exit state pops back without a
  restart.
- Cinematics: CROSS on release, no fade unless the caller asked; the first movie frame is not
  shown; Init waits for half a second of idle CD (a CD that never idles in the emulator would
  hang it); blankDisplay is now set by UnInit and cleared by CCoreState::Tick after a skipped swap.
- The debrief has new ratings and no per-seal counters (dlgExitState.rdr of the release disc
  expects the new variables). SetRoundStatUiVars divides by zero without primary objectives, as the
  release does (with no secondary ones it is an integer division).
- The menu's FIFO menu mode is on in the menus (zSystem's zSysFifoSetMenuMode).
- IOP reboots: the memory card is re-initialised in both phases (port/compat/libmc.c unchanged: it
  still refuses sceMcFormat); the sound is closed only while streaming.
- The load state reads mpconfig.rdr (not e3config.rdr): the release disc must have it.
- New states CShutdownState / CRebootState call LoadExecPS2 for real when reached.
- The multiplayer debrief's MVP list and team totals stay empty until zAnim's 0x1d7490 (release)
  exists: it is TickMpStats' only caller.
- SetRoundStatUiVars with fewer than four seal places: the port-only early `break` at the entity
  list's end leaves `stats[]` slots unset, which the ratings then read (the release reads garbage
  there too). The port now points the unset slots at a zeroed `CSealStats` (`#ifdef SOCOM_PORT`,
  `port:` comment in st_exit.cpp), so the missing seals count as all zero.
- Voice recognition is now set up in single player (Apps/FTS/game's reco.cpp, see its note): the
  simulation (task scheduler, flashes) pauses from the orders button's press until the menu
  closes, as in the release.

## Corrected on the way, not release changes

None in this module's code. The k17 check's corrections here are the release's: the removed
@3473 and the new dlgNetAbandoned.rdr string named, the user's names for five called functions,
the port-only zeroed stats in SetRoundStatUiVars.

## Checks

- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- `srcmarks.py --check Apps/FTS/state`: ok (after the k17 corrections and the coordinator's
  settled maps; IOPRebootHandler's three fences are a note now, the owner file's is used).
  `--all`: every module ok.
- Sweep (pinned toolchain): `units total 243 ok 243 fail 0`. Link (own build directory): `link: exit=0 undefined=0 multiple=0`.
