# Stage 4: gamez/zFTS (SOCOM 2 prototype)

| part | files | state |
| --- | --- | --- |
| 1 | `fts_mission.cpp`, `fts_main.cpp`, `fts_missioncam.cpp`, `fts_mpmission.cpp`, `fts_msgEditor.cpp`, `fts_objectivecam.cpp`, `fts_action.cpp` | written and checked 2026-12-24 |
| 2 | `fts_controller.cpp`, `fts_player.cpp`, `fts_remote.cpp`, `fts_patch.cpp`, `fts_network.cpp`, `fts_network_dme.cpp`, `fts_net_*.cpp` | written and checked 2026-12-24 |

`zfts.h`, `fts_state.h` and `fts_action.h` are shared: `CMission`, the node actions, the cameras, the mission list and the message line are part 1's, the network's
objects, the player's class and the message records part 2's.

The module's row in `stage4-modules.tsv` waits for `Apps/FTS/game`: SOCOM 1's orders menu still calls `CNodeAction::GetUIString` and `GetVUIString`, which SOCOM 2 does not have. They go with that menu; nothing
else of `srcmarks.py --check gamez/zFTS` is open.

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
- The readers of the message ring: `CMenuState::Tick` (0x4b82a0), `CHUD::Tick` (0x4bb3e0). `cbChatMessage` (0x443a00, in `zNetMedius.cpp`) fills it since the two parts are joined.
- `CMsgEditor`: `ftsTickKeyboard` and the HUD feed and draw it in the target. Nothing calls it here yet.
- The HUD draws the noise that `NVG_NOISE` sets (`CHUD::m_nvg_noise`, a member added to `hud.h`).
- The readers of `m_open_orders` (0x4f3e04, 0x4f3f7c), `m_goal_time` (0x4b6a94), `mpeg_subtitles.rdr` (0x4b3190), `motion.rdr` (0x4b005c), and of `CollectActions` (0x4f1160).
- The movement of "WhoIsTalking": `MapCompass::Tick` (0x4d1d38).
- `CLoadState::Init` clears `m_was_client` (0x4b9bec): not in our source.
- `CZGameState`'s callbacks and `CLoadState::Tick` (0x4b9324) call `SetRespawnValve`.
- `st_load.cpp` may still ask for a game of the football bomb, which `IsBombGame` does not know any more.
- In the target the list of the objectives is reached through a pointer in `CHUD` (+0x110e0).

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

# Part 2: the player, the button configurations, the network objects and messages

Files: `fts_player`, `fts_controller`, `fts_remote`, `fts_net_persona`, `fts_net_seal`, `fts_net_turret` (all new), `fts_net_bomb`, `fts_net_grenade`, `fts_net_game`,
`fts_network`, `fts_network_dme`, `fts_patch`; the net game's class (`CZNetGame`, `znet.h`) with them. Addresses are SOCOM 2's unless tagged.

Second agent (part 2, 2026-12-24): no fault in the behaviour. It read all functions beside the target but `CmdParseControls`, `InitalizeTeamValves`, `OpenVehicleRdr`, `CloseVehicleRdr`,
`CSpawners::Clear` (run only) and repeated the tests with fresh seeds. Corrected after it: `m_RemoteGuyList` reserves 30 places (0x54ae2c), `cbChatMessage` fills the mission's message ring, three
comments of other modules. Two alterations of the controls were noticed by nothing for reasons not named below: 0x235500 (the test's goal has equal neighbours) and 0x235530 (the count of received fields is
not compared); both are equal by reading.

## What SOCOM 2 changed (part 2)

**Loading the mission's characters** (`CMission::LoadVehicles` 0x22b610). An entry is a character or a vehicle by its type. The turrets come first; in a network game too, on the
session master, unless the list has turrets already; with seals in the list nothing else is made. That is what makes a second call harmless (`MasterStartGame` calls it again).
`CanLoadVehicle` (0x22b4f0) decides by `m_load_ai` and the entry's flags for the loader and for the entries that wait for a dead AI's place. The player is the first character while
there is no player. In a network game an AI's side goes with the swapped sides. `ftsPlayerCount` (0x559174) is read, and written nowhere: the split-screen branch is dead in both builds.

**The team valves** (`RefreshTeamValves` 0x22ab90) count by the persona's side in a network game. `DecrementTeamValves` is gone: a death counts them all again (`CZSealBody::OnDeath`, zSeal).

**The button configurations**: a thirteenth function `TACMAP`, the buttons `Select` and `Pause`, a second pointer to the configuration for the functions that change it (0x23d5d0, 0x23d5f0),
double clicks (0x23d620). With a USB keyboard a line for the other players can be typed during a network game (`ftsTickKeyboard` 0x23d740).

**The players** (`CZPersonaState`). A table of 24 places by the client's number takes the place of the list. A player may be a spectator (team bit 0x10000); the sides may be swapped
(`GetTerrTeam`, `GetSealTeam`). The persona has rank, rating and clan, and no texts and voice addresses: the quick messages and taunts are an object of their own, the "Blather" (0x239670).
There are votes about the spectators. A client gets his side and place from the session master (the game signal), so the join collision is gone.

**The messages** (`fts_remote.cpp`), sender and receiver together. Sizes in bytes, SOCOM 1's in brackets where they differ: game signal 20 (16), bomb 16, voter 4 (2), hit 8 (6), pushed anim 8, order 8 (5), action 10 (8),
team switch 4, E3 index 8, message 6, chat as long as its text (34), pickups 8, 24, 52 and 24. New: action points 4, ladder asked 6 and granted 4, names, vote about the spectators 4, its result ("Reject") 4, "All Switch" 4 (nobody sends it).
Seals, attackers and targets have 16-bit numbers. An action that comes before the mission runs waits (`ApplyPendingActionAnims` 0x232ac0, called by `OnMissionStart`; `ClearPendingActionAnims` 0x232bd0, called by `CLoadState::Init`).
The session master refuses clients (wrong password, too many players or spectators, closed clan game) by a game signal with team 4.

**The network objects**: seal 144 bytes, persona 72, game 92, bomb 20, grenade 28 (its name begins with K), turret 28 (new), blather 460 (new). The seal's object has six counters and the remote state and no packed statistics.
The game's object carries 32 maps, 24 late joiners, the limit of a round, the respawn, the equipment limit, the swapped sides, the version (2057) and a second number, the count of the world's nodes.

**Turrets in a network game** (`fts_net_turret.cpp`): `RequestTurret` asks for the turret's object, the answer mounts the seal (0x23e7e0). `UpdateLocalTurret` sends yaw and pitch while he mans it, and the rounds when he leaves it.

**Places** (`findAlign` 0x230140): where the dead come back each client has a 24th of the spores, and `findSpore` takes the one farthest away. A spectator starts at the map's cell "spectator".

**The connection**: the session master may change; who becomes it takes in the clients that came meanwhile (`g_pending_connects`). The voice starts and ends with the game. A LAN game can be hosted here (`DMEHostGameServer` 0x230530).

`fts_patch.cpp` came with zAnim; its two commands were read again and stay.

## Statements asked for

- **`GetVersion`** (0x237130) gives the node count that `UpdateLocalGame` writes into the game's object (0x237190). Both start-ups write it: `CLoadState::Tick` calls `ftsNetworkGameInit`, which creates and updates the object,
  and updates it again when all are ready, before `MasterStartGame` compares. Without an object it is 0. Only `OnMissionStart`'s network branch gets there; a single-player mission never compares.
- **`m_swap_sides`** (0x55933c) is a static and false from the start. Only `SetSwapSides` (0x2370e0) writes it, called by the game signal, the game's object and `NetSendSwapSides`. In single player it stays false.
- **The valves cannot change a single-player mission.** `CMission::Init` calls `CZNetGame::Initialize` at the program's start, so they exist in single player too, with 0; making one calls nobody. Three ways could make them matter, and each was looked at.
  *Writers and readers in `src`*: `mp_max_rounds`, `mp_max_round_time` and `mp_allow_respawn` are used by the game's object, `MasterStartGame`, the start of a network game (`CLoadState::Tick`), zLobby, zNetwork and one menu command; `mp_teams_too_big` by the team lists;
  `skip_effects` is only written, by a late joiner's action message. None of these runs without a network game.
  *The data*: a search of the data our build loads finds `mp_max_rounds` in the menus' archive only, and none of the others anywhere; the mission's own files name none of the five.
  *Their pointers*: the target takes the first three from its menus' data untested; the port makes one only when it is missing.
- **Nothing waits for signal 12.** Its only sender was `MasterStartGame` (0x1f5ab0 (release)), its only receiver `GameSignalPacketHandler`, which put the round's time into the net game's clock. The target's handler has no such case, and none of the calls of `SendGameSignalMessage` in `src` sends 12
  (they send the state to a client that connects, and 13 from the menus). The clock's `m_max_game_time` has its value from `MasterStartGame` on the session master, and from the game's object (`MaxGameTime`) on every client, late joiners included.

## Guesses (part 2)

`g_pEditConfig` (0x559404), `PacketTypeActionPoints` (0x559184) and seven names of packet numbers after their registered names, `g_pending_connects` and `g_pending_connect` (0x58d610, 0x58d670), `g_pending_action_anims` (0x58d690),
`g_action_anim_pending` (0x58d730), `ConnectPendingClients`, `ClearPendingClients`, `m_placed_clock` (0x5593a0), `m_password_flags` (`CZNetwork` +0xe8), members of `CZNetGame`: `m_unk_cb` (+0xcb, never accessed) and `m_unk_d3`.
In the hit packet the first number is taken as the attacker's: the second one is the seal that `RemoteWeaponDamageVictim` runs on.

## Quirks of the target kept (part 2)

- `findSpore` measures the seal's own distance for every seal of his side, and both functions count the spores of all groups.
- `findAlign`, a spectator's cell: whether there is a place is `GetCellCenter`'s answer; `GetDirVec`'s is not looked at (the test stands in its delay slot, 0x2302a4). A cell with a direction from 8 on leaves the facing unset.
- For "too many players" of a LAN game the spectators and terrorists are counted, not the SEALs. The spectators are voted out by three fifths of their own number.
- The refused client hears it twice (`MP_EJECT_SPECTATOR`); the second text hides the reason.
- Waiting actions go by the action's number: one from 16 on is lost.
- `NetObjectField` is called twice for the seal's weapons; some fields of the packets are not told to the library at all.
- Without a "Default" configuration the target makes "NoDefaultDummy", forgets it and reads address 0. The port uses the dummy, as SOCOM 1.
- `CZBombState::InitBomb` without a place "StartBomb" puts the bomb at an unset position; `SendBombStateRequest` reads a NULL position.
- A chat line longer than 143 characters runs over its buffer. A text of 46 characters in a persona's texts has no end.
- `ftsNetworkDeleteObjects` asks for every object and frees only the turrets'.
- Bytes that were never set are sent: byte 27 of the grenade's object, bytes 17 to 19 of the bomb's, the last bytes of five messages (named under Checks). In both builds.

## Where the source stands apart (part 2)

- Port guards (`SOCOM_PORT`), where the target reads or writes through a NULL or outside a table: `theVoice` NULL (connect, voice registration, joining, leaving, the radio channel), a client's number past 23 in the persona's callbacks,
  a turret's object without a turret, a seal without a character's name, a net game that is not there in the persona's update. For these inputs the target stops and ours goes on.
- `SetVote` for the own vote stands in `SendVoteMessage`, SOCOM 1's place, marked interim: SOCOM 2's caller `ActExecVote` (0x4edc70) does it, and that is Apps/FTS's.
- `m_max_round_count` stays beside the valve, marked interim, until `MasterStartGame` and the menus use the valve only.
- The fields' numbers, the packets' numbers and the three schedules are the same objects as SOCOM 1's; the data map does not pair them. The marks say so ("not paired in the data map, but the same object").
- An older mistake in SOCOM 1's reading is corrected: `ftsNetworkPlayerInit` writes the found position into the matrix's fourth row once more (0x2015d4, 0x22fe48 (s2)); it was described as an unused copy.
- Places missing in the data map: 0x5593a0, 0x55933c, 0x58d8b0 (the table's first word; the map has 0x58d8b4), 0x5593e8, 0x559178, 0x5591b0, 0x5591b4, 0x5591b8, 0x5591c0, 0x5591cc.

## Touched outside (part 2)

- `gamez/zNetwork/znet.h`: `CZNetGame`'s layout. `m_charType` is the net game's (31 characters, +0x124), `NetworkTeam`, `SetE3Index` and `SetCustomCharTypeName` are static, `m_join_collision` is gone. `zNetDme.cpp`: the callbacks' types.
- `gamez/zFTS/fts_mission.cpp` (part 1's), all edits by function:
  - `CMission::Close`: the character type's name goes back to "0" in the net game, not in `theNetwork`.
  - `CMission::OnMissionStart`: `ApplyPendingActionAnims` (0x220e48).
  - `CZNetGame::Initialize`: `m_join_collision` is gone; the name "0" in the net game's own member; the new valves, `BSPECLISTVAR` and `m_action_anims_ready` (part 1's text since).
  - `CZNetGame::UnInitialize`: `m_uiv_SpecList` dropped; `m_net_team`, a static now, is not cleared.
  - `CZNetGame::SetCustomCharTypeName` (0x220130, part 1's): writes the net game's member.
  - `CZNetGame::MasterStartGame`: `IsBombGame` for the bomb; signal 12's loop is out.
  - `CZNetGame::NetworkTeam` (0x23a140), `SetE3Index` (0x23a300), `OnSealTeam` (0x239fc0): this part's.
- Functions of `CZNetGame` whose contract changed, with their callers:
  - `NetworkTeam`: static, no result. No caller used the result: `CreateLocalPersona` three times, `SetSwapSides`, `NetSendE3Index`, `E3IndexPacketHandler`, `GameSignalPacketHandler` six times.
  - `SetE3Index`: static. `CreateLocalPersona`, `NetSendE3Index`, `E3IndexPacketHandler`, `GameSignalPacketHandler` twice.
  - `SetCustomCharTypeName`: static. `NetworkTeam`.
  - `OnSealTeam`, `OnTerrTeam`: results as before, the sides after the swap. Neither is true for a spectator; callers that take "not SEALs" for "terrorists" are `st_load.cpp` (the character's type) and `zNetMedius.cpp` (the statistics' team), as in the target.
  - `m_net_team`, `m_e3_index`: static members.
- Others whose contract changed: `CZSealState::UpdateLocalSeal` has a second argument, false for all callers but `ftsNetworkPlayerInit`; `CZPersonaState::RequestTeamSwitch` takes the client only; `SendGameSignalMessage` has lost its last argument (`zanim_menu.cpp`, the connection's callback);
  `CZNetwork::zNetConnect` and `zNetHost` take callbacks of one record. Gone: `DecrementTeamValves`, `PermitAllVoice`, `GetButtonSlot`, `CZSealBody::DMENetInit`, `DMEinit`.
- `gamez/zAnim/zanim_menu.cpp`: 24 late joiners, their state 1, `m_charType`; the declaration of `DMEinit`.
- `gamez/zCharacter/char_type.cpp`, `Apps/FTS/state/st_load.cpp`: `m_charType`. `st_load.cpp`: the waiting turrets and actions dropped at the start of loading; the waiting turrets made after the characters (0x4b9618, 0x4b9690); the maximum of rounds into its valve.
- `Apps/FTS/state/st_menu.cpp`: `DMEinit` is gone, its two calls stand in the menu state, as in the target.
- `gamez/zSeal/seal.cpp`: a turret in a network game goes through `RequestTurret` and `UpdateLocalTurret`; `seal_env.cpp`: the ladder through its messages; `seal_unit.cpp`: `SetRadioChannel`; `seal_ctrl.cpp`: the full-screen map's button; `seal_body.cpp`, `zseal.h`: `DMENetInit` is gone with its message.
- `gamez/zVehicle/veh_turret.cpp`: the manned turret tells its angles. `gamez/zLobby/lobby_game.cpp`: the number of spectators.
- `Apps/FTS/hud/hud_bombmapitem.cpp`, `gamez/zWeapon/zwep_weapon.cpp`: `IsBombGame`.
- `port/compat/lobby_offline.cpp` is deleted: its three stand-ins are written.

Test hooks: no use in `port/test-hooks` breaks or loses its aim (`ai`, `hudmp`, `spawn`, `vehicles`, `znet`, `zvehicle` were looked at; `CMission::LoadVehicle` and `LoadVehicles` keep their names, and both paths still go through them).

## What needs SOCOM 2's data (part 2)

`controller.rdr` with `TACMAP` on `Select` (with SOCOM 1's data the function has no button, and nothing else changes), the map cell "spectator", the menus' variables `BSPECLISTVAR`, `MPLOCALSOP`, the valves `MaxPlayersValve`, `MaxSpectatorsValve` (16 and 8 without them).

## Checks (part 2)

- **Compiled**: `sweep.sh` with fail 0 for `zFTS`, `zNetwork`, `zLobby`, `zAnim`, `zSeal`, `zWeapon`, `zVehicle`, `zCamera`, `zCharacter`, `zEntity`, `zGame`, `zInput`, `zSound`, `zAI` and `Apps/FTS`. No name of this part is undefined in the tree; what is undefined is `CAiGroup` (zSeal, part 8), the library and the SDK.
- **Layouts**: sizes and members of all network structures, `CZNetGame` and the packets against the target's instructions. Constructors and `Init` on two garbage patterns.
- **Emulator, the target against our compiled units**, the same world on both sides; compared are all members of the seals, controllers, turrets and the net game, the objects' bytes, the tables, the valves, the calls with their arguments and the bytes sent. Raw words, no tolerance.
  - `fts_player`: all 20 functions, 100 to 150 seeds, 0 different; the AI controller's flags and parameters, the entry's number and the places given to `TeleportTo` compared too. `CanLoadVehicle` over 9312 combinations of its flags. `LoadVehicles` with a list of neither, of seals, of turrets and of both, as master, client and in single player.
  - `fts_controller`: the getters on 1500 random configurations each; the real configurations of SOCOM 1 and of SOCOM 2's prototype and release, each function on each button, and 60 to 80 spoilt ones; all sticks with NaN, infinity and -0; all 256 keys with Shift, Caps Lock and Num Lock. 0 different; every configuration of the three gives every function a button, but `TACMAP` with SOCOM 1's data.
  - `fts_network`, `fts_network_dme`: 90 seeds, 0 different but one seed of `ftsNetworkSealInit` and `ftsNetworkPlayerInit`: the spectator's direction that nobody set. The 193 fields and 107 numbers registered are the same.
  - `fts_remote`: the senders 100 seeds, the receivers 120, the connection's callbacks 120 to 300 (a new session master with units, a bomb's place and clients that wait included). A receiver was given what our senders had sent (half of the runs), random bytes and messages cut short. 0 different but `SendVoteMessage` (the own vote, above).
  - `fts_net_*`: seals, turrets, grenades, bombs and games 60 to 200 seeds, personas 40, the remote seal's fields one at a time in 600 worlds (each of the 36 numbers, -1, unknown ones, with the counters), the bomb request in all 756 combinations, the counts of the sides and the free places in 1500 sequences with late joiners. 0 different, but: `m_max_round_count` (above) in the game's callbacks; the bytes never set, named above; a client past the table (port guard); a bomb whose place was never set.
  - Set by hand, because the start-up code is not run: the identity rotation (0x51d06c).
  - Where both sides stop, it is at the same instruction with the same missing object (a seal without a character's name, a net game that is not there).
  - The votes, `AllReadyToLoad`, `AllReadyToPlay` and `SetRadioChannel`: 1500 full tables each. They showed that our compiler rounds decimal constants towards zero: 0.8f and 0.6f were one bit too small, and with exactly 60 % of the votes (3 of 5) ours voted the player out and the target did not. Both now have enough digits. The same holds for four literals in part 1's files (below).
  - Of the messages every byte is compared but those that neither side sets: the last of a voter message, bytes 5 to 7 of the E3 index, the last one of `PU May I`, the last three of `Wep Ammo PU`, the last two of `Wep PU`.
  - **Controls**: single target instructions altered, with the seeds of the coverage run; those that noticed nothing got a second look with more seeds. Altered / still unnoticed:
    `LoadVehicles` 109 / 14 (after the test had got a real matrix and rotations), `LoadVehicle` 106 / 20, `CanLoadVehicle` 50 / 1; the controller's `Init` 144 / 5, `SelectConfig` 47 / 3, `ApplyConfig` 22 / 2, the getters and setters 168 / 16, the keyboard 87 / 3;
    `ftsNetworkSealInit` 75 / 8, `ftsNetworkPlayerInit` 62 / 7, `findSpore` 67 / 4, `findAlign` 89 / 4, connecting and joining 82 / 4; the turrets 214 / 10, the grenades 144 / 2, the game's object 115 / 11, the bomb request 69 / 0;
    the seal's object 62 / 8; `RequestTeamSwitch` 62 / 1, `SetRadioChannel` 43 / 3, the votes and the two `AllReady` 112 / 10, `CreateLocalPersona` 85 / 0, the persona's creation callback 80 / 8;
    the receivers: game signal 125 / 7, chat 102 / 14, waiting actions 226 / 16, hit 54 / 1, the others 128 / 1; the callback of a client that connects 134 / 8, of one that leaves 157 / 0. Of the counts and places (292) and the remote seal's update (233) only the list of the unnoticed ones was kept.
    Where a test stopped with an exception instead of a difference (between none and a third of a function's controls), it shows only that the instruction is needed.
  - The controls that noticed nothing were read one by one. They are: addresses of stack buffers and texts given to a stand-in that does not look at them; the clearing of a record that is written whole afterwards, or that is clear already; masks on a value that is in range already; a value that is loaded again although it is still in the register; loop bounds one past the table; the default for a UI variable that is no list; the type of a missing object. Compared by reading only: the two clearings of the model cache (0x5bcc24) and the count of the spawners' list (0x58d4ac).
- **Not run**: a second player in `LoadVehicles` (0x22b964): `ftsPlayerCount` is 1 and nobody writes it, in the target too; times from 2^31 on in the conversions of 10-bit and byte values.
- **Stand-ins on both sides, so not tested here**: the network library (`zNet*`), Medius and the lobby's questions, `CValve::MakeCallbacks`, `CZSealBody::Create` and `CreateRemoteSeal`, `TeleportTo`, `CEntity::CreateRecycler`, the kit, `CSealUnit::Create`, `CTurret::CreateFromNodeIndex` and `LoadTurrets`, `CZAnim::ActivateArg`,
  `CNodeAction::ExecuteAction`, the AI map (`GetLocation`, `GetCellCenter`, `GetSporeLocation`, `GetDirVec`), the spawn entry's place, the controllers' constructors, the UI's variables, `zrdr_*`, the voice, the message editor. For the vehicles' reader our vector takes the place of the target's.
- `srcmarks.py --check gamez/zFTS` (with a temporary row): no finding for the files of this part, data and inline functions included; `srcmarks.py --all`: 0 findings in both lanes. `literals.py`: 0 off. `strcmp.py`: every new or changed text is in the source. `diff4.py`: each constant of a function marked "compiler only" or "source unchanged" is an offset, a line number or an address, as its mark says.

## What part 2 leaves to others

- **Apps/FTS**: the own vote in `ActExecVote` (0x4edc70), then `SendVoteMessage`'s interim line goes; `ftsNetworkDeleteObjects` in `CMPExitState::Init` (0x4e41a8); `ftsTickKeyboard` in `CHUD::Tick` (0x4bc230); `CLoadState::Init` clears `m_was_client` (0x4b9bec);
  who came late once before is brought down after the load (`m_was_late_joiner` sets `m_bdown`, 0x4b96a4);
  the maximum of rounds, the round's 300 seconds and `mpconfig.rdr` (`CLoadState::Tick` 0x4b9230); the `TACMAP` button in the HUD; the compass types 10 and 11.
  Functions of part 2 that only Apps/FTS calls and that nothing in our tree calls yet: `SendSpecVoteMessage` (0x2319a0) and `SetVote`, both in `ActExecVoteAll` (0x4eda50; until then nobody can vote the
  spectators out); `GetJoinRound` (0x239c00) and `GetRating` (0x23a310) in `GetNewRating` (0x4e53c0); `GetClanDescription` (0x23a8b0) in `SetStatLbUiVar` (0x4e44fc), `SetMvpUiVars` (0x4e5848) and the
  score popup's `AddRow` (0x4e9ff8).
- **The callers of the turret and ladder messages** were run only through stand-ins of the network library: no two machines have played with this build.
- `HandleRemotePlaceExplosive`'s item 0x9e (from zEntity's list) is in `seal_kit.cpp` already.
- `CZPersonaState::GetPersonaName` (from zAnim's list): the 24 places are the clients' numbers, so the caller's index is right as it stands.
