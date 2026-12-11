# Stage 4: gamez/zFTS

Worked in two parts. Part A: `fts_mission.cpp`, `fts_main.cpp`, `fts_objectivecam.cpp`,
`fts_missioncam.cpp` and the module's headers as far as their classes go (`zfts.h`,
`fts_state.h`). Part B: `fts_player.cpp`, `fts_action.cpp`, `fts_network*.cpp`, `fts_remote.cpp`,
`fts_net_*.cpp`, `fts_controller.cpp` (appended below). Map rows of the module: 171 deviating, 37
new, 5 removed (`notes/zFTS.md`).

Second agent: part A `socom-release-stage4-check-k21`, 2026-12-04: one divergence (CMission::Tick cleared the timer valve on every client; the release on the session master only), corrected and rechecked with the network-flag tests of all 78 pairs: matches the release. Part B `socom-release-stage4-check-k22`, 2026-12-04: one changed literal in an exact pair (GetActionType's "ACT_BREACH"), corrected and rechecked; every network record layout confirmed from the registration calls and the port compiler; the seal and game field ids re-paired: matches the release.

## Part A

Files: `src/gamez/zFTS/fts_mission.cpp` (73 deviating, 13 new, 1 removed, 48 exact rows),
`fts_main.cpp` (1 deviating), `fts_objectivecam.cpp` (3 deviating, 1 new), `fts_missioncam.cpp`
(1 deviating), `zfts.h`, `fts_state.h`. Worker `socom-release-stage4-w20`, 2026-12-03.

Method: both executables' instructions side by side (the objdump listings of
`build/release/stage4-check-k8/`), a normalised diff per pair, callees and data through
`function-map.tsv` and `data-map.tsv`, the reader tags and valve names read from the release's
.rodata, the users of new members found by scanning the release listing. Ghidra was not needed.
Addresses without a tag are the prototype's.

### Layouts

#### CMission (1648 -> 1664 bytes; theMission 0x4d4880 (release))

Proven by the constructor 0x1fba70, the destructor 0x1fb930, Init 0x1fb4f0, Read 0x1f94c0 and the
accesses of every paired method (release). The offsets below are the executables'. The port's
CMission is not that layout: the port-only `netGame` member at +0x18 (the executables have
`m_state` there; it moves `m_state` to +0x1c and everything after it by 4), and the port's
`C2DMessage_Q` is 376 bytes and 4-aligned (384 and 16-aligned in the executables), so in the port
`m_ai_params` is at +0xb8 (+0xb4), `m_ladders` at +0x574 (+0x590) and `sizeof(CMission)` is 1648
(1664); measured with the pinned GCC. No pads are added for it (the brief); the source uses the
members by name.

| prototype | release | member | evidence |
|---|---|---|---|
| +0xb4 (36) | +0xb4 (56) | `m_ai_params` (AI_PARAMS, below) | InitAiParams(this + 0xb4) fills twelve words, the constructor the last two at +0xe4 / +0xe8 (0x1fbb08..0x1fbb20) |
| +0xd8, +0xdc | +0xec, +0xf0 | `m_seefarther_binocs`, `_weapzoom` | constructor 0x1fbca4 / 0x1fbcac; Read 0x1f96c8 / 0x1f96dc |
| +0xe0..+0xf0 | +0xf4..+0x104 | the five end valves | Init 0x1fb784..0x1fb7d4, OnMissionStart, Tick |
| +0x100, +0x280, +0x400 | +0x110, +0x290, +0x410 | the three C2DMessage_Q (16-aligned) | constructor and destructor |
| +0x580 | +0x590 | `m_ladders` | CreateLadderTable, Close, ReOpen_Load |
| +0x584 | +0x594 | `m_pNetGame` | Init 0x1fb700 and every net game user |
| +0x588, +0x58c | +0x598, +0x59c | `m_chars_loaded`, `m_CharLoadSem` | Init 0x1fb5ec / 0x1fb618 |
| +0x590..+0x5ac | +0x5a0..+0x5bc | `m_vehicleRdr` .. `m_smallmessagesRdr` | Init |
| - | +0x5c0 | `m_mpconfigRdr` (new; guess: name) | Init `zrdr_read("mpconfig.rdr")` 0x1fb88c / 0x1fb898; CLoadState::Init reads it 0x39b88c |
| +0x5b0 | +0x5c4 | `m_strLoadingScrLib` | constructor, PreOpen |
| +0x5b4, +0x5c0 | +0x5c8, +0x5d4 | `m_missioncams`, `m_objectivecams` | constructor, the cam loaders, Close |
| +0x5cc, +0x5d0 | +0x5e0, +0x5e4 | `m_fighttimer`, `m_satcheltimer` | TickInFirefight, Read |
| +0x5d4, +0x654 | +0x5e8, +0x668 | `m_teamValve[32]`, `m_player_valve` | constructor memset 0x1fbc2c |
| +0x658, +0x65c, +0x660 | +0x66c, +0x670, +0x674 | the bomb shacks, `m_e3_team` | Open 0x1fac50, constructor 0x1fbba4 |

#### CMission::AI_PARAMS (36 -> 56 bytes)

| prototype | release | member | evidence |
|---|---|---|---|
| +0x0..+0x18 | +0x0..+0x18 | weather_factor .. respawn_range | unchanged; respawn_time's default 10.0 (0x48c870), was 5.0 |
| - | +0x1c | `light_scale` (f32) | Read: `zrdr_findreal("light_scale")` 0x1f95f4; default 2.0 |
| - | +0x20 | `light_inside` (f32) | "light_inside" 0x1f960c; default 1.0 |
| - | +0x24 | `shadow_scale` (f32) | "shadow_scale" 0x1f9624; default 0.25 |
| - | +0x28 | `active_limit` (s32) | `zrdr_findint("active_limit")` 0x1f963c; default 9 |
| - | +0x2c | `nosnooze_limit` (s32) | `zrdr_findint("nosnooze_limit")` 0x1f9654; default 5 |
| +0x1c, +0x20 | +0x30, +0x34 | `player_grid_spacing`, `player_grid_count` | constructor 0x1fbb18 / 0x1fbb20 |

The names of the five new members are their reader tags. Nothing in part A reads them.

#### CLadderData (40 -> 36 bytes)

| prototype | release | member | evidence |
|---|---|---|---|
| +0x0 | - | `m_norm` removed | CreateLadderTable no longer rotates the DI's normal; 36-byte strides everywhere |
| +0xc | +0x0 | `m_bbox` | GetClosestLadder reads +0x4 / +0x10 (min.y, max.y) |
| +0x24 | +0x18 | `m_node` | GetLadderByNode 0x1f7c9c |
| - | +0x1c | `m_users` (new; guess: name): the count of seals on the ladder | cleared by CreateLadderTable (0x1f7f08) and ReOpen_Load (0x1fa114); CZSealBody::ImpactFront increments it (0x2ae6f4, through GetLadderByNode with the parent flag); 0x297dbc decrements it (through GetLadderByIndex); CanTraverse lets a seal on only while it is <= 0 (0x2afa14) |
| - | +0x20 | `m_index` (new; guess: name): the entry's index in the list | set to the list's size when made (0x1f7efc); ImpactFront copies it into the seal's halfword +0xf8a (0x2ae6f8 / 0x2ae700), which 0x297dac passes to GetLadderByIndex |

#### CMissionObjectiveCam (80 -> 84 bytes)

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x40 bit 4 | `m_isBonus` (new; guess: name; was the app-state worker's `m_bUncounted`) | LoadObjectiveCams sets it from ISBONUS (0x1f49a8); the constructor clears it (0x20e884); CExitState::Init leaves it out of the debrief counts |
| +0x40 bits 4-31 | bits 5-31 | `m_unused` (27 bits) | constructor 0x20e8d0 |
| - | +0x50 | `m_navFlags` (new; guess: name) | `operator new(84)` 0x1f4884; constructor 0x20e8bc; AddFlag ORs a letter's bit |

#### CCoreState (192 -> 208) and CCinematicState (32 -> 36), fts_state.h

The app-state worker's compile-only members, now marked (`stage4-Apps-FTS-state.md` has their
tables): `m_endFadeTime` +0xc0, `m_endFadeScale` +0xc4, `m_endFadeLeft` +0xc8 (constructor
0x17cb74 (release)); `m_fadeOnSkip` +0x20 (SetMovie 0x17d224 (release)).

#### Headset (60 -> 56 bytes), zfts.h

The app-game worker's compile-only members, now marked (`stage4-Apps-FTS-game.md` has the
table): `m_device` +0x0, `m_format` +0x4, `m_channels` +0x8, `m_allLines` +0xb new; `m_irx` (+0x30)
removed; `m_entries` +0x34 -> +0x30, `m_instance` +0x38 -> +0x34.

#### CZNetGame (248 -> 264) and CNetClock (32 -> 28), znet.h: compile-only, zNetwork's to mark

Both classes are declared in zNetwork's header; their methods are part A's. Entered with `port:`
comments only.

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x50, +0x54, +0x58 | `m_pTeamUnbalanceValve`, `m_pAiTeam00Valve`, `m_pAiTeam08Valve` (guess: names) | Initialize creates "mp_team_unbalance", "aiteam_00", "aiteam_08" (0x1f66ec..0x1f6738) |
| +0x50..+0x6f | +0x5c..+0x7b | the four UI list variables, the two radio PNT2D | Initialize 0x1f632c; CMission::Init 0x1fb740 |
| - | +0x7c | `m_allow_unbalanced` (bool; guess; part B's name) | cleared by Initialize 0x1f671c, read by CZPersonaState::CheckStateSwitch 0x20b5ac; nothing sets it (the store at 0x2e341c is CSealUnit's own +0x7c) |
| +0x70..+0x9f | +0x80..+0xaf | the counters and the twelve flags | +16 |
| - | +0xb0, +0xb1 | `m_join_checked`, `m_join_collision` (bool; guess; part B's names) | cleared by Initialize 0x1f6310 / 0x1f6314 (+0xb0 also by UnInitialize 0x1f6238); +0xb0 set by UICheckJoinMP 0x1d5b14; +0xb1 set by GameSignalPacketHandler 0x204728 and by zAnim's new 0x1d10f0 (a client that is not the session master while +0xa0 is 0), read by CreateLocalPersona 0x20c778 and RemotePersonaCreationCallback 0x20cad0 |
| +0xa0 | +0xb4 | `m_clock` (CNetClock, 28 bytes) | CMission::Init's inline constructor 0x1fb6d8..0x1fb6fc |
| +0xc0.. | +0xd0.. | the rest | +16 (MasterStartGame, TenSecondLaunch, ...) |
| CNetClock +0x4 | - | `m_save_max_game_time` removed | SetInitialRead 0x1f5950, Tick 0x1f58b0; DecrementRoundClockSec and MasterStartGame no longer write a saved limit |

### Deviating functions

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x1f3a70 | 0x1f20f0 | ftsGetAltitudeApprox | the flat altitude is min.y + the map's altitude step (`m_alt_quant`, +0xb4) x cell altitude; the world's new `GetAltitude(pos, h, true)` | the same |
| 0x1f3f30 | 0x1f25c0 | Sample_ExtractionLoc | the inline CAiMap::GetCellPos uses `m_alt_quant` | source unchanged (zAI's GetCellPos) |
| 0x1f4600 | 0x1f2ca0 | LoadObjectiveCams | 84-byte objectives listed before Set; ISBONUS -> bit 4; NAV_POINTS strings -> AddFlag | the same |
| 0x1f4eb0 | 0x1f3460 | UnSerialize | then fifteen valves from the save: key "difficulty" -> GameComplete, incr_miss_6/8/5/9/11/12/17/19/21/13/15/16, ForGameCompleteScreen, and "difficulty" again -> ai_difficulty | the same (quirk kept) |
| 0x1f54e0 | 0x1f3520 | Serialize | the same fifteen valves written (GameComplete under "difficulty", ai_difficulty under its own name) | the same |
| 0x1f57b0 | 0x1f35d0 | CZNetGame::DecrementRoundClockSec | no saved limit | the same |
| 0x1f5ab0 | 0x1f3910 | CZNetGame::MasterStartGame | start time set by the session master only, at the end; the chat list emptied (an empty CRdrEditor set on +0x68); the limit a fixed 360000 ms | the same |
| 0x1f61e0 | 0x1f4000 | CZNetGame::UnInitialize | +0xb0 cleared | the same |
| 0x1f6270 | 0x1f4090 | CZNetGame::Initialize | the clock reset (its constructor's stores); +0xb0 / +0xb1 cleared; three new valves; +0x7c cleared | the same |
| 0x1f6a20 | 0x1f47d0 | ftsFixupAiMap | the ammo box built by CZAmmoPickupInstance's constructor and filled by AddEntry (zWeapon); heights from `m_alt_quant` | the same |
| 0x1f7b30 | 0x1f5a90 | CLadderList::GetClosestLadder | height threshold 15 (was 10); `index | LADDER_MASK` kept as found; 36-byte entries; an inline sqrt.s (compiler) | the same |
| 0x1f7cf0 | 0x1f5bf0 | CLadderList::GetLadderByIndex | 36-byte entries | source unchanged |
| 0x1f7d40 | 0x1f5c40 | CMission::CreateLadderTable | the ladder is the DI node's parent: its 8 bbox corners (CBBox8) to world space, their min/max box (new CBBox::Build); no normal; a parent already listed is skipped (GetLadderByNode), the table searched again after the insert (unused); user count 0, index | the same |
| 0x1f8580 | 0x1f6200 | OnMissionComplete | single player: no fade task (only m_DelayEndMission cleared; CCoreState::Tick fades and calls EndMission); network abort: _OnMissionComplete after the switch; the master no longer sends the game object | the same |
| 0x1f8900 | 0x1f6610 | TickObjectives | without an available picked objective the anchors are dropped every second (and m_prev_selected_objcam cleared) and made again by the search; a picked objective that is available, or closed and not for the compass, skips the search | the same |
| 0x1f8eb0 | 0x1f6b40 | CMission::Tick | the win / loss timer runs only while the player's controller is outside menu states 2-5 (0x1f9210's test inline); the game timer valve cleared by the session master only (0x1f900c (release)); after the firefight: single player CPickup::TickPickups(player pos, dT), network CPickup::CleanupMPBomb (with the same unread arguments) | the same |
| 0x1f92a0 | 0x1f6dd0 | _OnMissionComplete | the anim sets stopped first; CSnd::m_listenerIsValid cleared; network: CZSealBody::ResetGear (0x279bc0) on the player, then the projectiles cleared, pickups closed, CZProjectileList::FreezeAll; ZAnim.FreeNetworkPacketBuffer after the entities | the same; ResetGear waits for zSeal. Done with zSeal (2026-12-10): fts_mission.cpp:_OnMissionComplete. |
| 0x1f94c0 | 0x1f6fc0 | CMission::Read | InitAiParams inline; the five new parameters; respawn time >= 10 s; recycle_time / recycle_range copied from respawn_time / respawn_range (no longer read) | the same |
| 0x1f9780 | 0x1f7180 | CMission::Close | CPickup::Close early; ZAnim.FreeNetworkPacketBuffer; CSndInstance::CleanupInstances; CCharacterType::ResetAll after RemoveAll; at the end CleanupTemporary, CZProjectileList::Dump, theUIVarManager.CollectGarbage | the same |
| 0x1f9d70 | 0x1f7730 | ZAnimLoad | no SaveNodeStates | the same |
| 0x1f9fa0 | 0x1f79a0 | ReOpen_Load | AI database handles before LoadVehicles; LoadHeartbeatSounds; the ladders' user counts cleared; each queue emptied (Clear_Messages) before its scroll; single player m_winlosstimer = -1 | the same |
| 0x1fa2a0 | 0x1f7c10 | ReOpen_Unload2 | m_timer reset here; then ClearFreeList(true), ftsDeleteHeadset, CSndInstance::PostTick(0, NULL) | the same |
| 0x1fa310 | 0x1f7c60 | ReOpen_Unload1 | ClearFreeList(true); no m_timer reset; StopHeartbeat and CZWeapon::Close after Uninit_ReInitDatabaseHandles; zSeal's FreeAltitudeBatch (0x2b1750) after CSealUnit::UnInit | the same; FreeAltitudeBatch waits for zSeal. Done with zSeal (2026-12-10): fts_mission.cpp:ReOpen_Unload1. |
| 0x1fa610 | 0x1f7f50 | CMission::Open | no AI argument (`Open(const char *)`), m_load_ai not stored; AI database handles before LoadVehicles (a1 unset there); LoadHeartbeatSounds after InitDatabaseHandles | the same; LoadVehicles(m_load_ai) |
| 0x1fadc0 | 0x1f8700 | FilterNavPointString | the types 10..33 (were 9..32) | the same |
| 0x1fb4f0 | 0x1f8e30 | CMission::Init | HUDRegisterCommands (new) for the HUD commands; the block Init allocates and frees itself around the archives' opening is 0x75e000 (`_malloc` 0x1fb62c, line 1259; `_free` 0x1fb68c, line 1272; was 0x619000, 1149 / 1162); no CSnd::UIOpen; mpconfig.rdr kept in +0x5c0; 264-byte CZNetGame | the same |
| 0x1fba70 | 0x1f94a0 | CMission::CMission | InitAiParams(&m_ai_params) for twelve parameters | the same |
| 0x1fc080 | 0x1f9740 | HUDStartDefuseTimerTick | time from +8, the count-up flag (+4 bit 0) passed to hudStartDefuseTimer | the same |
| 0x1fc0b0 | 0x1f9760 | HUDStartDefuseTimerParse | 12-byte record (time +8, COUNT_UP flag); no list or an empty one gives time 0; NULL only when the first value is no number; line tag 1055 (was 1021) | the same |
| 0x1fcc40 | 0x1fa2b0 | UpdateCharWeaponUiVars | no "---" after a double ammo load or a satchel | the same |
| 0x1fce10 | 0x1fa500 | LoadMissionMapVisibilities | 32 maps of up to 31 (were 10 of 9); the count read once, cut to 32 | the same |
| 0x1fd080, 0x1fd0f0, 0x1fd140 | 0x1fa7c0, 0x1fa830, 0x1fa880 | ftsIsMapInVisibleList, ftsGetVisibleMap, ftsGetNumVisibleMaps | 32 maps, rows of 31 | the same |
| 0x20e370 | 0x20a960 | CMissionObjectiveCam::Set | line tags 78-81, 111, 114, 117 (were 52-55, 83, 86, 89) | the same |
| 0x20e710 | 0x20ab90 | ~CMissionObjectiveCam | line tags 78-81 | the same |
| 0x20e830 | 0x20acb0 | CMissionObjectiveCam() | bit 4 and +0x50 cleared | the same |
| 0x20e990 | 0x20adf0 | CMissionCam::Set | without an identifier the animation's name is copied as identifier ("default" only without either); line tags 52/56/60/62/64/66/68 (were 49/51/53/55/57/59) | the same |

Line tags only: StartImageRecorderParse 0x1fc810 (725), StopImageRecorderParse 0x1fc790 (806),
HUDCmdParseOn / Off 0x1fc6f0 / 0x1fc670 (854 / 870), HUDLetterBoxCmdParseOn / Off 0x1fc570 /
0x1fc4f0 (910 / 926), HUDTriggerMissionCamParse 0x1fc310 (972): each +11.

Source unchanged (layouts of other classes or of CMission, CZNetGame, CNetClock): _RecoverFromNetError
0x1f4380, TickInFirefight 0x1f4490, GetMissionCamByIdentifier 0x1f4550, LoadMissionCams 0x1f4c00,
OnSealTeam 0x1f5790, CNetClock::Tick 0x1f58b0 / SetInitialRead 0x1f5950, SetE3Index 0x1f5960,
GetGameTime 0x1f5970 (also an inline cvt.w.s: compiler), TenSecondLaunch 0x1f5a00, ResetScores
0x1f5f10, LateJoiner 0x1f5f30, MyMinor / MyMajor / MPMajorGameState 0x1f5fa0 / 0x1f6000 / 0x1f6060,
NetworkTeam 0x1f6070, SetE3RoundCount 0x1f6190, OnMissionStart 0x1f6760 (CEntity::OnMissionStart in
slot +0x4c), FadeToEndMissionTick 0x1f8390 (CHUD), CreateNetGame / DestroyNetGame 0x1f88d0 /
0x1f88c0, PreOpen 0x1fae10, HUDLetterBoxCmdTick 0x1fc480, HUDTriggerMissionCamBegin / Tick
0x1fc2c0 / 0x1fc260 (CHUD +0x147b0 / +0x14ac0), the destructor 0x1fb930, both
CreateCustomCharTypes 0x1fd170 / 0x1fd2e0 (relocated addresses only).

Without source (compiler-made, no fence; nothing written): insert / clear / ~ of
`vector<CLadderData>` 0x1fdbc0, 0x1fe2d0, 0x1fe320 (the 36-byte element), resize / insert of
`vector<CUIVariable>` 0x1fe3d0, 0x1fe950 (insert now builds with the out-of-line CUIVariable copy
constructor 0x3bd630, zUI: written in the follow-up pass, `stage4-followup-no-owner.md`).

### New functions

| release | function | name | file |
|---|---|---|---|
| 0x1f7c80 | `CLadderList::GetLadderByNode(zdb::CNode *, bool)`: the entry of that node, or with the flag its parent's | the user's decision, row 57 | fts_mission.cpp |
| 0x1f7fa0, 0x1f7fb0 | `__vector_deleter<CLadderData>::data`, `__vector_imp<CLadderData>::size`: out-of-line MSL accessors for CreateLadderTable | the user's decisions, rows 294 / 295; marks only, no source | fts_mission.cpp |
| 0x1f7fc0 | `CBBox::Build(const CPnt3D *)`: inline in zmath.h (zGrid's definition), emitted here | guess (sheet 2 row 296); mark only | fts_mission.cpp |
| 0x1f84f0 | `CMission::EndMission()`: unless held, _OnMissionComplete, black screen, flashes reset, flags cleared, death camera reset, the exit state pushed | the user's decision, row 58 | fts_mission.cpp; CCoreState::Tick calls it |
| 0x1f88b0 | `CMission::UpdateNetGame(CZNetGame *)`: tail jump to CZGameState::UpdateLocalGame | the user's decision, row 59 | fts_mission.cpp |
| 0x1f9210 | `ftsReticuleAllowed()`: false without a controller or in menu states 2-5 | guess (sheet 2 row 297) | fts_mission.cpp, declared in zfts.h |
| 0x1f9710 | `CMission::InitAiParams(AI_PARAMS *)` (static: a0 is this + 0xb4): the twelve defaults | the user's decision, row 60 | fts_mission.cpp |
| 0x1fbcd0 | `HUDRegisterCommands()`: the eight HUD zAnim commands | guess (sheet 2 row 298) | fts_mission.cpp |
| 0x1fbe50, 0x1fbe80 | `HUDTriggerPopupTick`, `HUDTriggerPopupParse`: HUD_TRIGGER_POPUP ('name'), 8-byte record | guess (sheet 2 rows 299 / 300) | fts_mission.cpp; the tick calls Apps/FTS/hud's new 0x420c20 (`hudHelpPopupAnimCmd`). Done (Apps/FTS/hud part B, 2026-12-04) |
| 0x1fbff0, 0x1fc010 | `HUDStopDefuseTimerTick` (CZWeapon::ClearTimer(NULL)), `HUDStopDefuseTimerParse` (4-byte header, line 1091) | guess (sheet 2 rows 301 / 302) | fts_mission.cpp |
| 0x20e6a0 | `CMissionObjectiveCam::AddFlag(const char *)`: the bit of the first letter in m_navFlags | the user's decision, row 63 | fts_objectivecam.cpp |

Names brought to the user's decisions on 2026-12-04 (rows 294, 295).

### Removed

`Metrowerks::compile_assert<1>` copy constructor 0x1fc770: compiler-made, no source (the CUIVariable
vector insert no longer calls it).

### Statics and data

- theMission 0x4d4880 (1664 bytes), g_arrMapVis 0x4dd7b0 (992 = 32 x 31), g_arrMapVisCounts
  0x4ddb90 (32 ints): marks at their definitions.
- New strings, marked where used: "ISBONUS" 0x465520, "NAV_POINTS" 0x465538, "difficulty"
  0x4655a0, "GameComplete" 0x4655b0, "ForGameCompleteScreen" 0x465680, "ai_difficulty" 0x465698,
  "mp_team_unbalance" 0x465900, "aiteam_00" 0x465918, "aiteam_08" 0x465928, "light_scale"
  0x465a40, "light_inside" 0x465a50, "shadow_scale" 0x465a60, "active_limit" 0x465a70,
  "nosnooze_limit" 0x465a80, "HUD_STOP_DEFUSE_TIMER" 0x465d00, "HUD_TRIGGER_POPUP" 0x465d20,
  "mpconfig.rdr" 0x466068. "COUNT_UP" 0x4660d0 has no map row.
- Removed: "recycle_time" @6670 0x44dc70, "recycle_range" @6671 0x44dc80 (named in Read's mark);
  "---" @8120 0x44e2c8 (named in UpdateCharWeaponUiVars' mark).
- yThreshold$3625 (GetClosestLadder) starts 15: a guarded local static; its data row (0x48d53c
  (release), .sbss) is exact (the value is stored at run time).

### Touched outside the module

- `src/gamez/zNetwork/znet.h` (compile-only, `port:` comments): CNetClock without
  `m_save_max_game_time`; CZNetGame's three new valves and the bytes +0x7c, +0xb0, +0xb1 (named by
  part B: `m_allow_unbalanced`, `m_join_checked`, `m_join_collision`).
- `src/Apps/FTS/state/st_core.cpp` (checked module, its waiting line): CCoreState::Tick calls
  `theMission.EndMission()` instead of the stand-in body; its mark's "stood in" wording.
- `src/Apps/FTS/state/st_load.cpp` (checked module, its waiting line): CLoadState::Init parses
  `theMission.m_mpconfigRdr` (not freed) instead of reading mpconfig.rdr itself.
- `src/Apps/FTS/state/st_exit.cpp` (checked module): `m_bUncounted` -> `m_isBonus`.
- `src/Apps/FTS/game/database.cpp` (checked module, its waiting line): `theMission.Open(db)`.
- `src/Apps/FTS/hud/hud_bitmapreticule.cpp` (compile-only, not worked): `hudStartDefuseTimer(float,
  bool count_up)`, the flag unused. Out of date: the flag is used since Apps/FTS/hud part B (2026-12-04).
- `src/gamez/zSeal/seal_ai.cpp` (compile-only): the dead negation of CLadderData::m_norm dropped
  (GetDirVec overwrote it at once).
- `src/gamez/zFTS/fts_net_bomb.cpp` (UpdateLocalBomb) and `fts_net_game.cpp`
  (RemoteGameUpdateCallback), part B's files (compile-only): the saved-limit stores dropped, as the
  release (0x20a800, 0x209354 (release)); part B has marked them.
- `port/test-hooks/ai/hook_ai.cpp`: wraps `CMission::Open(const char *)` and sets `m_load_ai`
  itself.

### Other modules must follow

- **gamez/zAI**: `CAiMap::Read` sets `m_alt_quant` = (max.y - min.y) / 1024 (0x1894f4 (release))
  and the constructor no longer sets 1.0; GetCellPos reads it. The zAI worker working in parallel
  has written this (`ai_mapio.cpp`, `ai_map.cpp`); part A relies on it.
- **gamez/zNetwork**: mark the CZNetGame / CNetClock layouts entered above (names guesses).
- **gamez/zSeal**: `CZSealBody::ResetGear` 0x279bc0 (_OnMissionComplete calls it at 0x1f9364
  (release) on the player, before the projectile Clear, inside `if (player)`), `FreeAltitudeBatch`
  0x2b1750 (ReOpen_Unload1), `CSealCtrl::MenuStateIs` 0x28f120 (ftsReticuleAllowed and Tick use
  `GetMenuState() == state` meanwhile). The ladder code: ImpactFront (0x2ae6dc) and CanTraverse
  (0x2afa00) call `GetLadderByNode` with the parent flag 1 and use `m_users`; ImpactFront keeps
  `m_index` in the seal's halfword +0xf8a, which 0x297d50 (release) passes to GetLadderByIndex to
  decrement `m_users`. Done with zSeal (2026-12-10): fts_mission.cpp (ResetGear, FreeAltitudeBatch, MenuStateIs); seal_env.cpp:ImpactFront / CanTraverse / ReleaseLadder.
- **Apps/FTS/hud**: `hudStartDefuseTimer(float, bool)` 0x3f1780 (release) stores the time in
  g_fDefuseTime and, unless `CZWeapon::m_timer_pCurval` already points at it, passes the flag as
  `CZWeapon::RegisterTimer`'s third argument (0x337430) and then creates the defusing valve;
  `hudHelpPopupAnimCmd` 0x420c20 looks the name up among the "AnimCmd" popups with strcasecmp and
  opens the popup (0x4206b0) unless it is already active: HUDTriggerPopupTick should call it (its
  call waits); BitmapReticule::HudTick calls
  `ftsReticuleAllowed()`; the objective map may read `m_navFlags`. Done (Apps/FTS/hud part B, 2026-12-04): the defuse timer, the
  popup call and the reticule test; the objective map's `m_navFlags` was part A's.
- **gamez/zAnim**: zanim_menu's users of CZNetGame +0xb0 / +0xb1 (`m_join_checked`,
  `m_join_collision`: UICheckJoinMP, 0x1d10f0 (release)). Done (zAnim part C, 2026-12-04:
  `stage4-zAnim-c.md`; 0x1d10f0's +0xa0 is m_net_team).

### Behaviour risks for stage 5

- The single-player end: OnMissionComplete no longer starts the fade task; CCoreState::Tick's
  1-second fade and EndMission end the mission. A death (the camera's FadeToEndMission) still
  uses the old task.
- Init allocates a 7.4 MB block (0x75e000, was 6.4 MB) and frees it itself right after the reader
  archives open (`_malloc` 0x1fb62c, `_free` 0x1fb68c (release)): the port's heap must have that
  much free at that moment.
- The AI parameters: respawn at least 10 s; recycle time / range equal the respawn values; the
  new light / limit parameters are read but nothing uses them yet.
- AI-map heights (ftsGetAltitudeApprox, ftsFixupAiMap) depend on zAI's `m_alt_quant` (set by
  CAiMap::Read): a map not read whole leaves it unset.
- Ladders: one per parent node, no normal; the demo's m8 has none.
- Nav point compass types +1 (10..33): the compass images must follow.
- m_load_ai is never set by Open any more; 0 is the release's own state, and with it the release's
  LoadVehicle loads every AI character (part B's behaviour risks).
- The win / loss timer stops while the player's controller is in a menu state 2-5 (CMission::Tick).
- Network: CMission::Tick clears the game timer valve on the session master only (0x1f900c
  (release)); the clients follow it through the game object.
- Save data: missions saved by the release carry the campaign valves; ai_difficulty is
  restored from "difficulty" (GameComplete), as the release does.

### Corrected on the way, not release changes

None.

### For part B

- Shared headers changed: `zfts.h` (CMission layout, AI_PARAMS, three new methods, `Open(const
  char *)`; CLadderData 36 bytes with `m_users` / `m_index`, `GetLadderByNode`; the objective cam's
  `m_isBonus` / `m_navFlags` / `AddFlag`; Headset and `ftsReticuleAllowed` marked / declared),
  `fts_state.h` (marks only), zNetwork's `znet.h` (CZNetGame +0x50..+0x58 valves, +0x7c, +0xb0,
  +0xb1, named by part B; CNetClock without the saved limit).
- Left in part B's files: `fts_net_bomb.cpp` UpdateLocalBomb and `fts_net_game.cpp`
  RemoteGameUpdateCallback lost their saved-limit stores (compile-only, `port:` comments, no
  marks).
- Part B must know: `LoadVehicles` (fts_player.cpp) is called without an argument in the release
  (Open and ReOpen_Load pass `m_load_ai` for now) and reads `m_load_ai` (|= 8 at 0x1ffac8
  (release)); `ftsSetSquirm`, `NumActiveSeals` and `NumActiveTerrorists` are part B's removed
  rows (their `zfts.h` declarations go with them); the users of
  CZNetGame +0x7c / +0xb0 / +0xb1 (CheckStateSwitch, GameSignalPacketHandler, CreateLocalPersona,
  RemotePersonaCreationCallback) are part B's; `CZSealState::ClearRemoteGuyList` 0x206dd0 and
  `CZPersonaState::GetVote` 0x20b140 are part B's new functions (CLoadState::Init and the orders
  menu wait for them); `ftsNetworkGameUninit` calls CPickup::CleanupMPBomb (zEntity's note).
- All of these are done in part B (below).

### Checks

- `srcmarks.py --check gamez/zFTS`: ok for the whole module (163 deviating, 37 new, 73 data, 4
  removed, 4 compiler only, 69 source unchanged, 8 size-only, 9 without source); `--check
  gamez/zEntity` (after the TickPickups rename, `CPickup::TickPickups`: the user's name, row 49):
  ok.
- `audit docblocks`, `audit source-trace`, `audit docs --strict`, `guard provider`,
  `audit source-baseline --strict`, `progress audit --strict`: pass.
- Sweep and link after the checker's corrections: `units total 243 ok 243 fail 0`; `link: exit=0
  undefined=0 multiple=0`.

## Part B

Files: `fts_player.cpp` (13 deviating, 2 removed), `fts_action.cpp` / `fts_action.h` (6 deviating,
3 new, the vtable), `fts_network.cpp` (5), `fts_network_dme.cpp` (2), `fts_remote.cpp` (24
deviating, 1 new), `fts_net_seal.cpp` (12 deviating, 8 new), `fts_net_game.cpp` (4),
`fts_net_grenade.cpp` (2), `fts_net_bomb.cpp` (9), `fts_net_persona.cpp` (9 deviating, 6 new, 2
removed), `fts_controller.cpp` (7 deviating, 5 new), `zfts.h`. Worker `socom-release-stage4-w22`,
2026-12-03.

Method as part A: the objdump listings of `build/release/stage4-check-k8/`, a normalised diff per
pair, the registration calls (NetObjectField, NetMessageField) decoded argument by argument, the
users of new members found by scanning the release listing. Ghidra was not needed.

### Layouts

#### CCtrlrConfig (fts_controller.cpp's unnamed-namespace record, `CtrlrConfig` in the source; 24 bytes in both)

The table and evidence are in `new-function-names-guesses.md` ("CCtrlrConfigs (release layout)");
the source follows it.

| prototype | release | member | evidence |
|---|---|---|---|
| +0x7 | +0x6 | `m_rotate` | Init 0x20d8d4, GetRotateStickPosDilated 0x20dd5c (release) |
| - | +0x7 | `m_pitchAim` (new; guess: name): the Pitch stick while AimMode is held | Init 0x20d83c (tag absent or not "Off"); GetPitchStickPosDilated, ApplyConfig |
| +0x6 | +0x8 | `m_pitch` | Init 0x20d818 (tag absent or "Off") |
| +0x8 | +0x9 | `m_moveAimOff` | Init 0x20d748, GetFwdBackStickPos 0x20dec0 |
| +0x9 | - | `m_pitchAimMode` removed | replaced by the two pitch sticks |

#### CNodeAction (48 bytes in both; fts_action.h)

| prototype | release | member | evidence |
|---|---|---|---|
| bits 1-15 of +0x2e: `m_unused : 15` | bits 1-8 | `m_done_count : 8` (new; guess: name) | OnActionDone 0x200f50 (+1), constructor 0x201408 and Reset 0x201c24 (0); CAiSAction::Tick 0x267244, CAiSRush::Tick 0x2faf90 (release) wait for it to change |
| | bits 9-15 | `m_unused : 7` | |

The vtable (0x4895e0 (release)) has 3 slots (zNode's CNodeEx); marked in fts_action.cpp.

#### CZPersonaState::TypePersonaState (724 -> 728 bytes)

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x2d3 | `VotedAgainstMe` (new; guess) | SetVotedAgainst 0x20b2c0, NumVotesAgainst 0x20b090 |
| - | +0x2d4 | `MyVote` (new; guess) | SetVote 0x20b200, GetVote 0x20b140 |
| | | size 728 | NetRegisterStructure 0x20ce80, the copies in UpdateLocalPersona / CreateLocalPersona (release) |

#### CZSealState::TypeSealState (152 bytes in both)

Read from the registered offsets (zNetRegisterSeal 0x208180) and the stores of UpdateLocalSeal
0x206de0 (state at sp+48) and the loads of IncrementalUpdateRemoteSeal (release).

| prototype | release | member | evidence |
|---|---|---|---|
| +0x78 (u8) | +0x68 (u16) | `UnitID` (the "2-byte member inserted at 136" of `data-pairing.md`: 136 is the stack template's offset) | UpdateLocalSeal sh 0x206f18; UpdateRollandsUnitStuff lhu 0x207348; registered 2 bytes, type 3, 0x2084a0 |
| +0x68..+0x75 | +0x6a..+0x77 | ThrottleFB .. RArmHealth (+2) | UpdateLocalSeal 0x206fc0..0x2070cc; IncrementalUpdateRemoteSeal lb 106 0x2076d0 .. lbu 119 0x207964 |
| +0x76 | +0x78 | `KillerIndex` (sent clamped 0..255) | UpdateLocalSeal 0x2070f8; IncrementalUpdate lbu 120 0x207990; registered 0x208410 (flash) |
| - | +0x79 | `KillerWeaponIndex` (new; guess: name): CZSealBody::m_killer_weapon_index, clamped 0..255 | UpdateLocalSeal 0x20711c; IncrementalUpdate 0x2079cc / 0x2079d8; registered 0x208434 (flash) |
| +0x77 | +0x7a | `FireModeSelect` | UpdateLocalSeal 0x2071f4; IncrementalUpdate lbu 122 0x2079fc; registered 0x208458 |
| +0x79, +0x7a | +0x7b, +0x7c | FireTriggerCount, VehicleIndex | UpdateLocalSeal 0x2071c4 / 0x20715c; registered 0x208530 / 0x208554 |
| +0x7b [12] | +0x7d [10] | `RoundStats` | UpdateLocalSeal memcpy 10 bytes 0x207128; IncrementalUpdate from +125 0x207c74; registered 1x10 0x2085c0 |
| +0x87 [12] | +0x87 [10] | `GameStats` | UpdateLocalSeal 0x207148 (GetMPStats(true) 0x207138); IncrementalUpdate from +135 0x207cb4; registered 1x10 0x2085e4 |

Registration changes: KillerIndex and the new field on the flash schedule, AimElevation on the
flags schedule, UnitID (2 bytes, type 3) after WeaponSelect, the stats on a new schedule
0x4dddd0 (release). Field ids by the registered offsets (the data map now settled so):
0x48d5f4 is the new +0x79 field's (`m_KillerWeaponIndexFieldID`; no row of its own: it lies in
m_KillerIndexFieldID's bounded size, whose mark names it), 0x48d5f8 is m_FireModeSelectFieldID
(+0x7a), 0x48d608 m_UnitIDFieldID (+0x68, 2 bytes).

`CZSealState::m_RemoteGuyList`: an MSL vector of the 8-byte TypeRemoteGuy records (class
`CRemoteGuyList`, size +4, data +8), reserved for 20 by `__sinit_fts_net_seal.cpp`; was a list of
pointers to new'ed records.

#### CZGameState::TypeGameState (64 bytes in both)

Read from zNetRegisterGame 0x209880, UpdateLocalGame 0x208dc0 (state at sp+64) and
RemoteGameUpdateCallback 0x2092c0 (release).

| prototype | release | member | evidence |
|---|---|---|---|
| +0x18, 8 bytes | +0x18, 4 bytes | the flag word (`m_flags_1c` removed) | registered 4 bytes 0x209960 |
| bits 7-10, 11-14 | - | RoundCount, MaxRounds (now bytes) | no longer in the flag word (UpdateLocalGame 0x208f18..0x209020) |
| - | bit 7 | `GameOver` (new; CZNetGame::m_game_over) | UpdateLocalGame 0x208fa0..0x208fbc; RemoteGameUpdateCallback 0x2094c0 |
| bits 15-17 | bits 8-10 | GameType | UpdateLocalGame 0x208fc0..0x208fd8; RemoteGameUpdateCallback 0x2094c4 |
| bits 20-22 | bits 13-15 | FriendlyFire, LockedGame, Persistent | UpdateLocalGame 0x209050 / 0x209094 / 0x2090c4; RemoteGameUpdateCallback 0x209528 / 0x209594 / 0x2095d8 |
| - | bits 16-19, 20-23 | `AiTeam00`, `AiTeam08` (new; the two new valves' values) | UpdateLocalGame 0x208ff8 / 0x209020; RemoteGameUpdateCallback 0x20963c / 0x20967c |
| - | +0x1c, +0x1d | `RoundCount`, `MaxRounds` | UpdateLocalGame 0x2090dc / 0x2090e4 (sp+92 / +93); RemoteGameUpdateCallback 0x2096c8 / 0x2096f4; registered 0x209984 / 0x2099a8 |
| +0x20..+0x23 | +0x1e..+0x21 | RoundWinner, Score00, Score08, RoundIndex | UpdateLocalGame sp+94..+97; RemoteGameUpdateCallback lbu 30..33 0x20971c..0x209794; registered 0x2099cc..0x209a38 |
| +0x24, +0x30 | +0x22, +0x2e | RoundBlock[12], LJBlock[16] | GetMissionSequence(sp+97, sp+98) 0x2090fc; the LJ copy to sp+110 0x209128; registered 0x209a5c / 0x209a80 |

#### Packets (fts_remote.cpp, port structs)

- ChatPacket 33 -> 34 bytes: a new team byte +1 (0 all, 1 SEALs, 2 terrorists), the text at +2.
- MessagePacket: the sender's index a halfword (sh / lh).
- DMENetInitPacket (new, 7 bytes): short +0, object index +2, byte +3, three signed bytes +4..+6.

#### CZNetGame bytes (znet.h, compile-only, zNetwork's to mark): names given

| release | name (guess) | evidence |
|---|---|---|
| +0x7c | `m_allow_unbalanced` | cleared by Initialize; CheckStateSwitch 0x20b5ac (release): while set, an empty side does not raise mp_team_unbalance. Nothing sets it: part A's "set by CSealUnit::IssueCommand 0x2e341c" is CSealUnit's own +0x7c (s3 is the unit there) |
| +0xb0 | `m_join_checked` | set by UICheckJoinMP 0x1d5b14 after it puts the join valve to 10 (release) |
| +0xb1 | `m_join_collision` | set by GameSignalPacketHandler 0x204728 when a late-join signal comes while +0xb0 is set (with MP_MEDIUS_ERROR "Client Collision Error"), and by zAnim's new 0x1d10f0 (release) for a client that is not the session master while CZNetGame +0xa0 is 0; CreateLocalPersona returns -1 and RemotePersonaCreationCallback ignores personas while it is set |

### Deviating functions

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x1fef40 | 0x1fcb40 | CSpawners::Tick | nothing while CSealCtrlAi::aiEnabled (0x48ca18 (release), the same object in both, zSeal's settled row) is clear; OnMissionStart slot | the same |
| 0x1ff1a0 | 0x1fcd90 | RefreshTeamValves | a network client returns at once | the same |
| 0x1ff580 | 0x1fd160 | CMission::LoadVehicle | the AI choice rewritten: m_load_ai 0 loads everyone, bit 0 none, bit 1 / 2 by the player's teams (a guarded local static 0x48d550, guard 0x48d554), bits 3 / 5 not team bit 3, bits 3 / 4 not team bit 2; the player gets team bit 26 and m_invincible / m_invisible from bits 12 / 13; the AI's m_debug cleared (SetDebug removed) | the same |
| 0x1ffa40 | 0x1fd570 | CMission::LoadVehicles | no argument; two players or more set m_load_ai bit 3 (never: nothing sets the count); sqrtf / int conversion inline | `LoadVehicles()`; part A's two calls follow |
| 0x1fff10 | 0x1fda10 | ParseTeamBlock | compiler only (cvt.w.s) | mark |
| 0x200de0 | 0x1fe850 | CNodeAction::ExecuteAction | the seal's desired state no longer cleared; the running copy gets OnActionDone and the action as end callback (CZAnim +0x1c / +0x20 (release)) | the same, without the two stores (they wait for zAnim's CZAnim); the stores written by zAnim part A, 2026-12-04 |
| 0x2012f0, 0x201b90 | | constructor, Reset | the done count cleared | the same |
| 0x201250 | | destructor | line tag 398 | the same |
| 0x201430 | | GetClosestAction | the height test in float | fabsf |
| 0x201710 | | CNodeAction::Open | CValve::GetByName before Create (dropped); line tag 174 | the same |
| 0x203780 | 0x201290 | ftsNetworkGameUninit | then CPickup::CleanupMPBomb | the same |
| 0x2039d0, 0x203830 | | ftsNetworkPlayerInit / SealInit | no CZKit::PostSetupItems; the player's unit 24 gets CMD_RADIO_CHANNEL_ZERO in place of theVoice.Channel, before the ghost test | the same |
| 0x203d00 | 0x201800 | DMEDisconnectFromGameServer | theUIVarManager.CollectGarbage after the disconnect | the same |
| 0x203e30 | 0x201920 | DMERegister | the DMENetInit packet registered between PushBlend and ActionAnim; message field 0 two bytes; chat text at +2 | the same |
| 0x2045a0 | 0x202000 | GameSignalPacketHandler | signal 13 outside the menus no SetDatabase; signals 0 / 1 take the team; the join collision | the same |
| 0x204a70 | 0x202490 | VoterPacketHandler | the client's persona records the vote; the tally from NumVotesAgainst, announced on every vote; IsVotedOut (result dropped) | the same |
| 0x204b20 | 0x202660 | SendVoteMessage | SetVote on the target's client in place of the seal's flag | the same |
| 0x205370, 0x205470 | | AuxSendChatMsg, ChatPacketHandler | team chat by the valve "ChatRecipient"; "(Team)" / "(All)" formats; 34 bytes | the same |
| 0x2056d0, 0x2057d0 | | Message handler / sender | 16-bit index | the same |
| 0x205ae0 | 0x203510 | ActionAnimPacketHandler | the action tested for NULL | the same |
| 0x205fd0 | 0x203950 | HitPacketHandler | nothing while theMission's abort valve is 1 or 2 | the same |
| 0x206480 | 0x203de0 | zDoClientLeavesCallback | the new master: ForceStatusReport, PermitAllVoice, RefreshTeamValves in states 3..5 | the same |
| 0x206d30, 0x207d80 | | UnloadRemoteGuyList, RemoteSealUpdateCallback | the vector walked by value and cleared | the same (by index) |
| 0x206de0 | 0x204740 | UpdateLocalSeal | the release layout; killer index and killer weapon clamped; GetMPStats(true) for the game stats | the same |
| 0x2074d0 | 0x204e10 | IncrementalUpdateRemoteSeal | per-field update counters; the killer weapon field; AnnounceKill after both killer fields; GameStats from GameStats | the same; AnnounceKill waits for zSeal. Done with zSeal (2026-12-10): fts_net_seal.cpp:IncrementalUpdateRemoteSeal. |
| 0x207f90 | 0x205760 | RemoteSealCreationCallback | waiting records by value; a vehicle seal named after its entry's name; teleport to the goal after the team valves; the team block passed to CreateRemoteSeal | the same; the sixth argument (zSeal's parameter, unsigned char) stays the unit. Done with zSeal (2026-12-10): fts_net_seal.cpp:RemoteSealCreationCallback passes TeamBlock. |
| 0x208180 | 0x205930 | zNetRegisterSeal | the layout and schedules above | the same |
| 0x208dc0 | 0x205e70 | UpdateLocalGame | version 106 / 2106; the flag word; the new bytes | the same |
| 0x2092c0 | 0x206320 | RemoteGameUpdateCallback | per-field counters; no saved limit; version 106 / 2106; game over; the AI team valves; a new round out of game over goes to RecoverFromNetError(754) | the same |
| 0x209880 | 0x206770 | zNetRegisterGame | flag word 4 bytes, six byte fields | the same |
| 0x209ae0 | 0x206990 | UpdateLocalGrenade | the object tested for NULL | the same |
| 0x209f70 | 0x206e20 | UninitBomb | mp_bomb and bomb_owner back to 0 | the same |
| 0x20a070, 0x20a890 | | InitBomb, CreateLocalBomb | the new state takes the current, the current becomes unknown | the same |
| 0x20a2c0 | 0x2070f0 | ChangeBombState | placed without a holder: a pickup; detonated: CSealStats::Bomb (waits), the node set inactive; bomb_owner kept in states 3-5 without a seal | the same |
| 0x20a700 | 0x2074c0 | UpdateLocalBomb | no saved limit (part A's compile edit, now marked) | the same |
| 0x20a970 | 0x207730 | RemoteBombDeletionCallback | tail call of CZSealBody::DeleteMPBombPickup | the call waits for zSeal. Done with zSeal (2026-12-10): fts_net_bomb.cpp:RemoteBombDeletionCallback. |
| 0x20b560 | 0x207d70 | CheckStateSwitch | mp_team_unbalance kept; loading starts only while it is 0; game over taken by a player out of the menus | the same |
| 0x20c120 | 0x208970 | UpdatePersonaLists | only in the menus; ready marks "\xa7 %s" / "\xaa %s"; no stdout | the same |
| 0x20c760, 0x20ca90 | | CreateLocalPersona, RemotePersonaCreationCallback | the join collision; vote bytes cleared; a full update, the lists and the local persona at the end | the same |
| 0x20ccb0 | 0x209500 | zNetRegisterPersona | 728 bytes | the same |
| 0x20d2e0, 0x20d3c0 | | SelectConfig, Init | pad 0's response curves from the config; Init's pitch sticks | the same |
| 0x20dda0, 0x20dea0 | | GetPitchStickPosDilated, GetFwdBackStickPos | the two pitch sticks; the out-of-line helpers | the same |

Source unchanged (layouts of CMission, CZNetGame, CZSealBody, CSealCtrl, CEntity, CPad, CZProjectile):
DecrementTeamValves, InitalizeTeamValves, Open/CloseVehicleRdr, CmdTickControls,
CmdTickIndoorsTest, IsInside, ftsCreateSeal, findAlign, ftsNetworkGameInit, SendGameSignalMessage,
SendMayIPickupMessage, ReadyPacketHandler, ZAnim / AiOrders / PushBlend handlers, SaveFireMessage,
zRemoteDelayedAction, zRemoteClient(Dis)ConnectsCallback, RemoveNetSeal, CreateLocalSeal,
UpdateRollandsUnitStuff, RemoteSealDeletionCallback, RemoteGameCreationCallback,
RemoteGrenadeCreationCallback, the bomb's three remote callbacks, GetSOUPString, ToggleReady,
AllReadyToLoad, UpdateLocalPersona, GetStrafeStickPos, GetRotateStickPosDilated,
GetFireButtonPressure. Compiler only: ParseTeamBlock, SendHitMessage, NetSendAiOrders,
SendWeaponPUMessage. Without source: `~CRemoteGuyList` 0x208d30, `__sinit_fts_remote.cpp` (the new
schedule), `__sinit_fts_net_seal.cpp` (the vector).

### New functions

| release | function | name |
|---|---|---|
| 0x200c30 | `CNodeAction::PauseActions(bool)` | guess (sheet 2 row 292) |
| 0x200f50 | `CNodeAction::OnActionDone(CZAnim *, void *)` | the user's decision, row 51 |
| 0x200f80 | `CNodeAction::IsReady()` | the user's decision, row 52 |
| 0x205e10 | `DMENetInitPacketHandler` | the user's decision, row 315 |
| 0x206dd0 | `CZSealState::ClearRemoteGuyList()` | the user's decision, row 61; CLoadState::Init calls it |
| 0x208640, 0x208a60, 0x208a80, 0x208b70, 0x208d20, 0x208da0 | the MSL vector members behind m_RemoteGuyList (insert, swap, clear, reserve, first, constructor) | guesses (sheet 2 rows 309-314); marks only (GCC's std::vector) |
| 0x208ad0 | `~__vector_deleter` | the user's decision, row 62; mark only |
| 0x20adc0 | `CZPersonaState::PermitAllVoice()` | guess (row 303) |
| 0x20ae80 | `CZPersonaState::IsVotedOut()`: more than half of the player's side voted (was >= half) | guess (row 304) |
| 0x20b090 | `CZPersonaState::NumVotesAgainst()` | guess (row 305) |
| 0x20b140 | `CZPersonaState::GetVote(int)` | guess (row 306); the orders menu calls it |
| 0x20b200, 0x20b2c0 | `SetVote(int, bool)`, `SetVotedAgainst(int, bool)` | guesses (rows 307, 308) |
| 0x20d220 | `CCtrlrConfigs::ApplyConfig(CPad *)`: on the AimMode edges the pad's pitch response curve follows the stick | guess (row 293; the argument is the pad) |
| 0x20de70 | `CPad::GetButtonState(PAD_BUTTON) const`: an inline now in zInput's `zinput.h` (layout neutral); its emitted copy's mark stays in fts_controller.cpp, the map's owner | the user's decision, row 53 |
| 0x20de80, 0x20de90 | `CCtrlrConfigs::ReadButtonSlot`, `GetButtonSlot` | the user's decisions, rows 54, 55 |
| 0x20e060 | `CCtrlrConfigs::GetBtnPressure` | the user's decision, row 56 (the task named it GetButtonPressure; `approved-names.tsv` has GetBtnPressure) |

### Removed

ftsSetPlayerCount, ftsSetSquirm (their caller process_arguments is gone; ftsPlayerCount and
doSquirm stay, never set), NumActiveTerrorists, NumActiveSeals (inline in IsVotedOut); their
declarations deleted from `zfts.h`.

### Exact pairs edited

- 0x201e30 / 0x1ff840 `CNodeAction::GetActionType`: the jump table 0x4664d0 (release), slot 5
  (ACT_BREACH), goes to 0x201ea0, which returns "ACT_BREACH" (0x4664b8 (release)); the prototype
  returned "BREACH" (pooled @2438 0x44e5b8). A changed literal, the instructions equal: the source
  returns "ACT_BREACH" (no mark). So `CNodeAction::Open` matches an actions.rdr `type` of
  "ACT_BREACH" (case ignored) for a breach action; a "BREACH" type now falls through to
  ACT_UNKNOWN (UISTR_ACT_BREACH, the HUD text, is still "BREACH" at 0x4663d8 (release)).
- Every other string literal of part B's files compared, with a script
  (`build/release/stage4-w22/strcmp.py`, `datastr.py`): each paired function's (every class,
  exact included) lui / addiu and $gp references that land on a C string, in both executables,
  compared as lists (263 references in 214 paired and 23 new functions), and every pointer word of the files' data
  objects that points to a string (122). Equal apart from GetActionType's: GameSignalPacketHandler,
  AuxSendChatMsg, ChatPacketHandler and UpdatePersonaLists (their new or replaced strings, above),
  the vector strings of the new functions; ReadBtnName's nine button names, CCtrlrConfigs::Init's
  29 tags (controller.rdr, ControllerConfigs, Name, Mappings, Result, Input, Control, MoveLong,
  LeftStickVert, RightStickVert, AimMode, Off, Pitch, Rotate, LeftStickHoriz, RightStickHoriz,
  Strafe, Default, NoDefaultDummy), c_arrFuncNames' twelve names, CNodeAction::Open's tags,
  GetActionType's eight, the seven UISTR_ACT_* texts, the persona strings (PLAYERNAMEVAR, PlayerN,
  MPLOCALSOP1-5, the two IP debug formats, PersonaObject, PersonaState), SealObject, GameObject,
  BombObject, the valve names (mp_friendly_fire, mp_locked_game, mp_bomb, bomb_owner), ON_FORCE_NEW_DB,
  MP_VERSION_NUMBER_ERROR, "Voting: You have %d votes against you.", base_explosion1, StartBomb,
  fts_action.cpp, the file names: equal.

### Statics and data

- New: the LoadVehicle local static (guard 0x48d554, the value 0x48d550 without a row); CZGameState's
  maximum-rounds id 0x48d6c0 (the round count's 0x48d6bc lies in m_FlagsFieldID's bounded size)
  and the fourteen update counters 0x48d6e0..0x48d714; CZSealState's killer weapon id 0x48d5f4
  (in m_KillerIndexFieldID's bounded size) and its 31 update counters 0x48d628..0x48d6a0 (in
  m_GameStatsFieldID's bounded size); the stats schedule 0x4dddd0; the chat template 0x4dde10; the
  clamp bounds 0x48c8c8, 0x48c8cc, 0x48c8d0 (0x48c8c4 without a row); strings 0x466720, 0x466778,
  0x466788, 0x466798, 0x4667f0, 0x466810, 0x466830, 0x466948, 0x466950; PacketTypeDMENetInit
  0x48d568 (no row).
- The stats schedule 0x4dddd0 is fts_remote.cpp's: its `__sinit_fts_remote.cpp` builds it
  (0x482394 (release)) and it lies among that file's .bss objects 0x4ddd10..0x4dde10; the data map
  still names fts_net_seal.cpp (its user), because it cannot take an owner for new data yet.
- `__sinit_fts_remote.cpp` (0x482290 (release)) also builds two schedules with other periods:
  Position 30 -> 100 (0x4822d4), Flags 50 -> 100 (0x482310 (release)). The port builds no
  schedules (byte arrays), so the source cannot follow: comments at both definitions.
- Moved, not removed: the four CZGameState ids 0x475a68..0x475a74 are 0x48d6c4..0x48d6d0 (exact);
  the seal float constants @2331 / @2332 (the throttle bounds -1 / 1) are 0x48c8b4 / 0x48c8b8,
  @2483 / @2484 (the aim elevation bounds) 0x48c8bc / 0x48c8c0 (@2484 deviating: its bounded size
  holds the new clamp bounds).
- Removed: m_VotedOff 0x475aac; "%s: %s" @3347, "%s -- READY" @3348; "---" @8120 0x44e2c8 (part
  A's UpdateCharWeaponUiVars, its mark names it now).
- Deviating: m_KillerIndexFieldID, m_GameStatsFieldID, m_FlagsFieldID, @2484, @3349 "%s", the
  CNodeAction vtable. m_AIStateFieldID is exact.

### Touched outside the module

- `src/gamez/zNetwork/znet.h` (compile-only block): the three bytes named (`m_allow_unbalanced`,
  `m_join_checked`, `m_join_collision`); part A's three users in fts_mission.cpp follow.
- `src/gamez/zInput/zinput.h`: `CPad::GetButtonState(PAD_BUTTON) const` (inline, layout neutral);
  a line in `stage4-zInput.md`.
- `src/gamez/zAnim/zanim_menu.cpp` (compile-only, no mark): UIHaveBeenBannedFromGame returns
  `CZPersonaState::IsVotedOut()` (m_VotedOff is removed); the release's UIHaveBeenBannedFromGame
  (0x1d2780) is itself `j IsVotedOut`.
- `src/Apps/FTS/state/st_load.cpp` (checked; its waiting line): CLoadState::Init calls
  `CZSealState::ClearRemoteGuyList()`; its mark and the note line.
- `src/Apps/FTS/game/orders.cpp` (checked; its waiting lines): RefreshContext and ScrollForward
  call `CZPersonaState::GetVote(seal->m_ClientIndex)` (0x17afd0, 0x174674 (release)); marks and
  note lines.
- `src/Apps/FTS/options.cpp`: a stale include comment naming ftsSetSquirm.
- `src/gamez/zFTS/fts_mission.cpp` (part A's file): `LoadVehicles()` without argument; the
  UpdateCharWeaponUiVars mark names the removed "---" @8120.
- `port/test-hooks/vehicles/hook_vehicles.c`: the wrap symbol follows `LoadVehicles()`.

### Other modules must follow

- **gamez/zSeal**: call `CCtrlrConfigs::ApplyConfig(pad)` and `GetBtnPressure` from
  CSealCtrl::PreTick (0x291220 (release)); `CZSealBody::AnnounceKill` (0x254020; IncrementalUpdate
  calls it twice), `DMENetInit` (0x287500; DMENetInitPacketHandler), `DeleteMPBombPickup`
  (0x298220; RemoteBombDeletionCallback), `CSealStats::Bomb` (0x2530e0; ChangeBombState): each
  call is a comment until declared; CreateRemoteSeal's sixth parameter is the team block (tests
  team & 0x10020000); SetDebug is removed; CAiSAction / CAiSRush::Tick read
  `CNodeAction::m_done_count`, CSealCtrlAi::AllowCommand calls `IsReady`; the seal's
  m_voted_against / m_local_voted_against / m_vote_tally are unused by zFTS now. Done with zSeal (2026-12-10): seal_control.cpp:PreTick; fts_net_seal.cpp; fts_remote.cpp; fts_net_bomb.cpp; seal_ai.cpp:CAiSAction::Tick; seal_command.cpp:AllowCommand (CAiSRush::Tick's 0x2faf90 reads the state's own +0x2e, not the done count).
- **gamez/zAnim**: CZAnim's two new members +0x1c / +0x20 (end callback and its data);
  ExecuteAction's stores of OnActionDone wait for them (done by zAnim part A, 2026-12-04:
  `stage4-zAnim.md`); `UIHaveBeenBannedFromGame` (above); the
  new 0x1d10f0 sets CZNetGame +0xb1. Done (zAnim part C, 2026-12-04: `stage4-zAnim-c.md`); so is
  CMenuState's HaltBackgroundMPEG (bool) / RestartBackgroundMPEG(name) in fts_state.h.
- **Apps/FTS/hud**: CZNewHudMap::SwitchToCompassMap / SwitchMapToFullScreen call
  `CNodeAction::PauseActions` (0x3e4b70, 0x3e4e6c (release)). Done (Apps/FTS/hud part A,
  2026-12-04); so is the objective map's use of `m_navFlags` (CZLineMap::TickAnchors).
- **gamez/zNetwork**: mark the CZNetGame bytes with the names above.

### Behaviour risks for stage 5

- m_load_ai 0 is the release's own state: only LoadVehicles writes it (`|= 8` when ftsPlayerCount
  >= 2, which never happens since nothing sets the count), so on a normal mission start the
  release loads every AI character, filtered only by `ai::isolate_character`. The port does the
  same (in the prototype 0 meant "player only"); the cheat bits 12 / 13 are never set.
- Breach actions: actions.rdr types are matched against "ACT_BREACH" now (see "Exact pairs
  edited").
- The controller: the pitch stick depends on AimMode's state; Init / SelectConfig write pad 0's
  response curves (pad 0 not tested for NULL, as the release).
- An action's IsReady stays false after its first run until zAnim calls OnActionDone (the
  callback is not hung on the anim yet); nothing in the port calls IsReady yet. Since zAnim
  part A (2026-12-04) the callback is hung and CZAnim::State calls it when the copy stops.
- Network only (not run): the vote rule (more than half), team chat, the join collision, the
  team unbalance valve gating the load, the per-field counters, the remote guy vector, the
  release's broadcast periods (the port builds no schedules).

### Corrected on the way, not release changes

None.

### Checks

- `srcmarks.py --check gamez/zFTS`: ok (163 deviating, 37 new, 4 removed, 59 data, 69 source
  unchanged, 4 compiler only); `--check gamez/zInput`: ok; `--all`: every module ok.
- `audit docblocks`, `audit source-trace`, `audit docs --strict`, `guard provider`: pass.
- Sweep `units total 243 ok 243 fail 0`; `link: exit=0 undefined=0 multiple=0`.
