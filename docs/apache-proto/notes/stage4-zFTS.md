# Stage 4: gamez/zFTS (SOCOM 2 prototype)

| part | files | state |
| --- | --- | --- |
| 1 | `fts_mission.cpp`, `fts_main.cpp`, `fts_missioncam.cpp`, `fts_mpmission.cpp`, `fts_msgEditor.cpp`, `fts_objectivecam.cpp`, `fts_action.cpp` | written and checked 2026-12-24 |
| 2 | `fts_controller.cpp`, `fts_player.cpp`, `fts_remote.cpp`, `fts_patch.cpp`, `fts_network.cpp`, `fts_network_dme.cpp`, `fts_net_*.cpp` | see "Part 2" |

`zfts.h`, `fts_state.h` and `fts_action.h` are shared: `CMission`, the node actions, the cameras, the mission list and the message line are part 1's, the network's
objects, the player's class and the message records part 2's.

# Part 1

Map rows of the seven files: 127 functions deviating, 74 new, 27 removed, 22 exact. Written 2026-12-24.

Second agent (part 1, 2026-12-24): no fault in the part's own functions, all of which it read but `~CMission`, the static initialisers, 0x23e350, 0x23e430 and the library instances; the author's tests
repeated with fresh seeds. One fault at the seam: `CMission::LoadVehicles` (0x22b610, part 2's) did not set `m_was_client` (0x22b6b4) nor look whether the AI seals and turrets are there already, so a
session master loaded them again in every round; part 2 has both. `CLoadState::Init` may clear the flag (0x4b9bec) only together with that. With both round valves at 0 `MasterStartGame`'s interim path
gives the rounds of the load state and 360 s. Alterations that no test noticed, equal by reading: the anchors' types in `TickObjectives` (0x222d8c, 0x222dc8, 0x222f68, 0x223038), the 0.001 of `Tick`
(0x2232f8), the depth in `GetLadderByNode` (0x221ed4).

Method: every function of the seven files read in the instructions of `s2_proto.elf`, then nearly all of them run against our compiled source (see "Checks"). Ghidra read-only.
Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The mission's reader** (`CMission::Read`, 0x2237f0). New words of `mission.rdr`: `goal_completion_time`, `description`, which weapon keeps the night vision on (`weapon_overrides`:
`primary`, `secondary`), the word of the orders in the node actions (`Tcm`: `NODEACTION_ROOTNAME`), the bounds of the free camera (`Free_Fly_Camera_Extents`) and the spectators' views (`Scenic_Views`).
The AI's default light values are 0.85, 0.65 and 0.5 (were 2, 1 and 0.25).

**Loading.** `Init` (0x226160) loads the text list "HudC", keeps `mpeg_subtitles.rdr` and `motion.rdr` and does not read `mpconfig.rdr` any more; `PreOpen` (0x225b60) makes the valves
`scoring_alarm`, `scoring_radio` and `scoring_camera` outside a network game. `Open` (0x2253f0) loads the mission's own text list and makes a compass mark "WhoIsTalking". The scripts are read
from text files or from the archives, not from both.

**The general script commands** are registered in one place (`HUDRegisterCommands`, 0x224a60), in the order of their numbers. New: `NVG_NOISE` (a noise in the night vision's picture, with a
fixed weight or a sequence of them) and `EXECUTE_ACTION` (the player does a node action). `HUD_ON` and `HUD_OFF` switch only the HUD's own flag, not every part of it.

**Cameras and objectives.** A mission camera without a name is called " " (0x21e6b0; SOCOM 1 left it out). A network game has no objective picked on the map (0x222c10). `fts_missioncam.cpp`
and `fts_objectivecam.cpp` changed in the way memory is given back only.

**Messages.** Texts for the player wait in a ring of ten (`CMsgQueue`, `CMission` +0x760). The line in which a player types to the others is new (`fts_msgEditor.cpp`): `/w name text` goes to
that player alone.

**The mission list** (`fts_mpmission.cpp`). `missionlist.rdr` names the missions, their type and their side; the next one or one at random is taken from it.

**Career.** Thirteen results of all single player missions are kept, saved under `CAREER_STATS`, and shown through the UI variable `SPCareerStats`. The missions' own valves in a save are 51 to 53, 61 to 63,
71 to 73 and 81 to 83.

**Network games.** The number of rounds and their length come from the valves `mp_max_rounds` and `mp_max_round_time`. In a game of type 5 the dead come back (`SetRespawnValve`, 0x2201f0).
The bomb belongs to the types 1 and 2. The two sides can change places. A spectator is a team of his own (16). A new session master puts the map's characters and turrets on the network at the round's
start (`MasterStartGame`, 0x21f8d0). The master sends the game object where SOCOM 1 sent signal 12 to each late joiner. After a network error this machine's own state says what to do (0x21de6c; was: the game's).

**Ladders** (0x221f80, 0x221e10). A ladder is the node that has the ladder's DI, not its parent; the search takes a depth.

**Node actions** (`fts_action.cpp`). `Open` (0x22d510) reads `elevation`, `one_shot`, `points`, `team` and `tcm`. An action can be done once only, belong to one team, give points, stand for an
order in the orders menu (`CollectActions`, 0x22d2a0), and be reserved for the seal who is on his way to it. The state is three bits of a shared byte. SOCOM 1's table of order names
(`GetUIString`, `GetVUIString`) is gone.

**Gone:** the voice names of the node actions. The other removed functions are inlined (`InitAiParams`, the clock's tick, `CNodeAction`'s small ones) or instances of the library; each has a mark
that says where its work is.

## Guesses

- Members of `CMission`: `m_tcm_rootname`, `m_description`, `m_goal_time`, `m_open_orders`, `m_talking_anchor`, `m_msg_editor`, `m_msg_queue`, `m_mpegSubtitlesRdr`, `m_motionRdr`,
  `m_unused_stats`, and the career's sums, which have the names of the keys they are saved under.
- Members of `CNodeAction`: `m_elevation`, `m_team_mask`, `m_reserved_by`, `m_points`, `m_points_given`, `m_orders_menu`, `m_once`. The record of `EXECUTE_ACTION`.
- The members of `CMsgQueue`, its message, `CMsgEditor`, the career's record, and `fts_msgEditor.cpp`'s file-level values (`g_fMsgEdit...`).
- `CMissionList::DeleteEntries` (0x23f940). The approved name is `~CMissionEntry`, but the function takes the list and empties its three vectors.
- `CMissionList`'s object (0x58da70): its name.

## Quirks of the target kept in the source

- `CMsgQueue::Push` (0x21d9d0): of a text of 128 characters or more only the kind is taken; the entry keeps its old text.
- `CMsgEditor`: `/w` alone is no command. The box gets its right and bottom edge where `Load` takes a width and a height (0x240600).
- `ftsWriteSPCareerStats` (0x21d660) and its reset change the places of two counters.
- `NextMission` (0x23f750): the only mission of its side is its own next one when it stands last in the list, else it has none. `RandomMission` (0x23f210) never gives the same one twice running; of an empty side it divides by 0 (ours: no mission).
- `GetClosestAction` (0x22d110) starts from the distance 0x56b5e61f, so an action further away is none.
- `LoadObjectiveCams` (0x21e150): an objective without a `LOCATION` takes the one of the entry before; for the first entry the target's value is undefined (ours: 0, 0).
- The goal's time is added to its start value -1. The career's sums are loaded through one local that keeps its value when a key is missing (ours starts at 0).
- `MasterStartGame`: the test before a turret goes on the network looks at the second letter of the object's name (0x21fe68). `m_was_client` is set there by who is not the master.
- `CMission::Close` writes the character type through a NULL net game when a network game ends without one (ours keeps the name in `theNetwork`).
- `ftsGetAltitudeApprox`, `OnMissionComplete`: no test for a missing cell or player, as in the target.
- `CSpectatorCamList::GetCam` (0x223eb0) stops the program for an index past the end.
- `UpdateCharWeaponUiVars` copies a weapon's ending from address 0 when the entry has the number 0.
- `CMsgEditor::SendToPlayer` (0x23fcf0) writes past its 128 bytes when name and text are too long together.

## Interim: what other modules end

Each stands in the source as `interim`.

| where | what is missing | who |
| --- | --- | --- |
| `MasterStartGame` | the two valves of the rounds have no value until a menu or `CLoadState::Tick` (0x4b9230) sets them; as long as they are 0, `m_max_round_count` and 360 s are taken | Apps/FTS (`st_load.cpp`) |
| `CZNetGame::Initialize` | `mp_allow_respawn`, `mp_max_rounds`, `mp_max_round_time` are made here, where the target finds the menus' | Apps/FTS, SOCOM 2's data |
| `Init` | `OrdersMenu::Init` (0x4f5340, called at 0x226498) | Apps/FTS |
| `Init` | `mpconfig.rdr` is still read, for `st_load.cpp` (`m_mpconfigRdr`) | Apps/FTS |
| `OnMissionStart`, `UnloadAnimSets` | `LoadLensEffects` (0x4b4b40), `UnloadLensEffects` (0x4b4ac0) | Apps/FTS |
| `ReOpen_Unload1` (0x2252f4) | `Headset::ftsResetHeadset` (0x34c360) | Apps/FTS |
| `CreateCompassNavPoints` | the letters' marks start at type 10 (12 in the target); "WhoIsTalking" has type 0 and is hidden (8). All types from 8 on move together with the compass's pictures (`stage4-zSeal.md`) | Apps/FTS |
| `GetUIString`, `GetVUIString` | `orders.cpp` calls them yet | Apps/FTS |

## What the later parts owe

Apps/FTS:
- The readers of the message ring: `CMenuState::Tick` (0x4b82a0), `CHUD::Tick` (0x4bb3e0). `cbChatMessage` (0x443a00, zLobby) fills it. Until then it stays empty.
- `CMsgEditor`: `ftsTickKeyboard` and the HUD feed and draw it in the target. Nothing calls it here yet.
- The HUD draws the noise that `NVG_NOISE` sets (`CHUD::m_nvg_noise`, a member added to `hud.h`).
- The readers of `m_open_orders` (0x4f3e04, 0x4f3f7c), `m_goal_time` (0x4b6a94), `mpeg_subtitles.rdr` (0x4b3190), `motion.rdr` (0x4b005c), and of `CollectActions` (0x4f1160).
- The movement of "WhoIsTalking": `MapCompass::Tick` (0x4d1d38).
- `CLoadState::Init` clears `m_was_client` (0x4b9bec): not in our source.
- `CZGameState`'s callbacks and `CLoadState::Tick` (0x4b9324) call `SetRespawnValve`.
- `st_load.cpp` may still ask for a game of the football bomb, which `IsBombGame` does not know any more.
- In the target the list of the objectives is reached through a pointer in `CHUD` (+0x110e0).

Part 2: `LoadVehicles` (0x22b610) and `RefreshTeamValves` (0x22ab90) are in `fts_player.cpp`, `findAlign` (0x230140) in `fts_network.cpp`; `NetworkTeam`, `SetE3Index` and `OnSealTeam` stand
in `fts_mission.cpp` but are the persona's. `m_max_round_count` is still written in `fts_net_game.cpp`.

## Where the source stands apart from the map

- `data-map.tsv` has no rows for SOCOM 2's `compare` (0x559150) and `g_iNumUiVehicles` (0x559168). The two objects are used. `srcmarks.py` therefore reports SOCOM 1's two (0x48d518, 0x48d534).
- `NetworkTeam`, `SetE3Index` and `OnSealTeam` belong to `fts_net_persona.cpp` in the map.
- `CZNetGame`'s character type is kept once.

## What needs SOCOM 2's data

With SOCOM 1's archives the game is played as before. Without effect until SOCOM 2's are loaded: the new words of `mission.rdr` and of the node actions, the mission list, the text lists, the
subtitles, `motion.rdr`, the two new script commands, the career's names in the menus. SOCOM 1's compiled scripts do not run (`stage4-zAnim.md`). A save keeps, in the port only, the twelve
mission valves of SOCOM 1 as well; without them its missions would not be unlocked after loading.

## Touched outside the module

- `zSeal/seal_tasks.cpp`: `CNodeAction::GetActionByName` in place of a stand-in. `zSeal/seal_env.cpp`: the second argument of `GetLadderByNode` in two calls.
- `zNetwork/znet.h`: a comment; `SetCustomCharTypeName` is static. `zValve/zvalve.h`: a mark. `Apps/FTS/hud/hud.h`: `m_nvg_noise`.

Settled of what other notes list for zFTS: `stage4-zAnim.md` (the command numbers; "(unknown)" in `UpdateCharWeaponUiVars`), `stage4-zValve.md` (the order of the registrations),
`stage4-zCamera.md` (`Read`'s free camera and views), `stage4-zCharacter.md` (`FillSlots` in `CreateCustomCharTypes`), `stage4-zTwoD.md` (`InitColorTable`, "HudC"), `stage4-zSeal.md`
(`NVG_NOISE`, `EXECUTE_ACTION`, `CNodeAction::Open`, `GetActionByName`, the four words of the night vision, `SetRespawnValve`).

## Checks

- Compile sweeps, fail 0: all of `src`, 278 units. The test hooks (`port/test-hooks`, 44 sources): 40 compile, as before this part; the other four lack their settings or read a private
  member, also before. No hook wraps a function that is gone. `hook_win.cpp` still reads `incr_miss_8`, which the port keeps.
- `srcmarks.py --lane apache-proto --check gamez/zFTS`: six findings for the seven files. Four are interim (`GetUIString`, `GetVUIString`, called by `orders.cpp`), two are the rows the data map does not have (above).
- `literals.py`: 1102 literals, 0 off.
- `srcmarks.py --all` for both lanes: exit 0, no findings (with this module not in `stage4-modules.tsv`).
- The target's instructions against our compiled source in the emulator, raw words, no tolerance: nearly every function of this part, 10 to 600 cases each, among them NULL, empty lists, no player, no
  network game, not the master, values out of range; `Tick` also over 40 frames in a row with the functions it calls; the constructors on memory filled with two or three patterns.
  Five faults were found and corrected: four float literals one unit low (76.8, 0.8, 0.99, 0.85); `GetCam` read past the list's end; `_RecoverFromNetError` asked the game's state; `Open` loaded the text list
  by the database's name, not by its argument; an objective without a `LOCATION`.
- The differences left are all named: ours tests where the target reads or writes through NULL (`RandomMission`, `CMissionList::Load`, `Close`, `NVGNoiseTick`) or past its buffer (`SendToPlayer`); the same crash
  at another address (`OnMissionComplete` without a player, `ftsGetAltitudeApprox` without a cell); the interim places above; SOCOM 1's twelve mission valves.
- For `LoadObjectiveCams` the stack below the call was set to 0 on both sides before each run, because the first entry's place is undefined in the target.
- Controls: single instructions of the target altered, the same seeds as the run; about 7800 in 146 functions, 74 of them (in the
  constructor and `CNodeAction::Open`) not tried. About 850 were noticed by nothing and were read in the instructions. Eight showed a hole
  in a test, which was closed and run again without a difference: the end of a network round, the radio's two places in `Init`, a ladder reached from its top, an empty universe, the flags of a placed
  pickup, objectives loaded over old ones, the character type and the word of the orders at `Close`, the start values of `Read`. The rest falls into these kinds:
  - the address of an object of which only one exists (`ZAnim`, `theUIVarManager`, `theGame`, a stack buffer), given to a stand-in; the return value of a constructor; the delete flag
  - a store that is overwritten later, or that repeats the value (`OnMissionComplete` 0x222b44, `MasterStartGame` 0x21f920 to 0x21f93c, `Init` 0x22627c to 0x226298, whose object is new and zero)
  - masks and tests that decide nothing: a bit set right after it is cleared (0x221288), an empty constructor (0x1b6ce0, 0x18fc18), the size asked only for zero, how much a vector reserves (0x23f628)
  - a constant that the stack still held from the run before (`ftsFixupAiMap` 0x221310 to 0x22132c, the ammunition box's 90 degrees; the place itself is compared)
  - what is freed, by `delete` or a list's destructor: not compared, only read
  - limits that no text or list of the tests reaches with another result: `CMsgQueue::Pop`'s 0x80, `SetMaxLength`'s 100, 32 visible maps, times of 2^31 ms and more
  An alteration that ended only in a crash was not counted as noticed.
- Not run, only read: `~CMission`, the static initialisers, the instances of the library's templates, the small functions of one or two instructions, and what the stand-ins replace (below). Not run on the
  console or in PCSX2.
- Never reached by a test: `MasterStartGame` with the two round valves at 0 (interim); times of 2^31 ms and more; the flags `useaimap` and `compare` of `ftsGetAltitudeApprox` with another value than at the start.

Stand-ins on both sides, so not tested here:
- memory and library: `_malloc`, `_calloc`, `_zfree`, `_zstrdup`, `new`, `delete` (what a list frees is not compared), `sprintf`, `rand`, `strcmp`, `CreateSema`, `SignalSema`, `__dynamic_cast`
- zReader, zSave, zUI, zTwoD: `zrdr_read`, `zrdr_free`, `zrdr_find*`, `CRdrArchive`, `CRdrEditor`, `CSaveModule`, `CUIVarManager`, `CUIVariable`, `CUIVariableSpec`, `C2DString`, `CLocale`, `C2DBitmap`,
  `C2DMessage_Q`
- zValve, zAnim, zSound: `CValve::Create`, `GetByName`, `MakeCallbacks`, `Open`, `Close`, `Reset`; `CZAnimMain`, `CZAnim`, `CZAnimSet`, `zAnimCmdAddData`; `CSnd`, `CSndJukebox`, `CSndInstance`
- zNode, zVisual, zRender, zCamera: `CNode`, `CWorld`, `CBBox8::Build`, `Particle`, `CMaterialExArray`, `CTextureFX`, `CVideo::Clear`, `CAppCamera`, `CFlashFXVector::Reset`
- zAI, zSeal, zEntity, zWeapon, zVehicle, zCharacter: `CAiMap`, `CAiMaps`, `CEntityList`, `CSealCtrl`, `CZSealBody`'s statics, `CSealUnit`, `CZWeapon`, `CZWeaponList`, `CZAmmoList`, `CZAmmoPickupInstance`,
  `CZProjectileList`, `CPickup`, `CTurret`, `CVehicle`, `CVehicleRdr`, `CCharacterType`, `CCharacterWeapList::FillSlots`, `ParseTeamBlock`
- zNetwork, zLobby and part 2: `CZNetwork`, `CZOnlineLobby::SendChat`, `CZGameState`, `CZBombState`, `CZSealState::GetBodyFromObjectIndex`, `CZPersonaState::IsSpectator`, `ftsNetworkLocalSealInit`, `ftsNetworkTurretInit`,
  `NetSendActionAnim`, `LoadVehicles`, `RefreshTeamValves`, `InitalizeTeamValves`, `CSpawners`, `ApplyPendingActionAnims`, `ftsGetPlayer`
- Apps/FTS: `CHUD`, `CGame`, `CLoadState`, `CCompass`, `CZHudMissionCams`, `CZObjectiveList`, the defuse timer and the pop-up

## Open points

- Nothing adds to the career's sums here: `AccumulateMissionStats` (0x4b5f20).
- Members that neither constructor sets: `m_delay`, `m_goal_time`, `m_fade_counter`, `m_next_fade_time`, `m_wait_before_falling`, `m_load_ai`, the four of the night vision, the five end valves, `m_CharLoadSem`, the two
  bomb shacks, the free camera's bounds. `theMission` is a static object, so they start at 0 on both sides.
- `CMission::Init` makes the net game with all members 0; in the target they are garbage until `Initialize` or a later call sets them.
- `CZNetGame::NetworkTeam` could take `SetCustomCharTypeName` now (part 2).
