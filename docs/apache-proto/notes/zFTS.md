# Stage 2: the game module zFTS (2026-12-14)

List `gamez/zFTS`, unsplit (list a), made with
`python tools/release/compare.py --lane apache-proto --lists gamez/zFTS --split 1` (sheet with
`--sheet gamez/zFTS --list a`) at HEAD b1d42dab. The pairing is the lane's map
(`compare.py --lane apache-proto`, see `comparison-start.md`). Checked by `apache-proto-check-g9`,
who did not write the tool. Rows as the map has them:

| module | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| zFTS | 46 | 270 (185 `below-line`) | 20 | 75 | 58 | 387 uncertain (42 of them unplaced new rows placed in the list), 15 sampled |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g9/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- call lists were compared through the map. For each pair, every paired caller's two call lists
  were aligned with the pair masked, to see whether SOCOM 1's call falls on the same call place;
- vtables were read slot by slot, with RTTI names;
- registrations were traced: the static initialisers' (object, destructor) pairs, the zAnim
  commands by their name strings, the net-object callbacks by slot, and `DMERegister`'s network
  messages by order, field sizes and name. Each message's id variable was followed to its sender.

Ghidra was not needed. Every committed pair of the module was cross-checked, not only the sample.

## What changed between SOCOM 1 and SOCOM 2

- **Network messages.** `DMERegister` now registers 23 messages, with names (SOCOM 1: 18, unnamed).
  - Kept in order: Hit, Anim, Push Blend, Action Anim, AI Orders, E3 Index, Message, Chat, Wep PU,
    Wep Ammo PU, PU May I, PU OK, Voter, Team Switch, Bomb, Game Signal.
  - New: Action Points (0x233170), Reject (0x2319f0), ClimbAsk and ClimbOK (handlers 0x231b20,
    0x231a30; senders 0x231b70, 0x231a60), Names (0x231830, sender 0x231750, built by 0x23b870,
    read by 0x23bb10), Spec Vote (0x231870, sender 0x2319a0), All Switch (0x2328e0).
  - Gone: Ready (0x205830) and DMENetInit (0x205e10).
  - A new net object, "BlatherState" (0x239670..0x239980), carries five SOP and five taunt strings
    per player (the UI variables MPLOCALSOP1-5 and MPTAUNTMSG1-5).
- **The persona list became a table.** SOCOM 1's `list<int>` and its 10 helpers are gone. SOCOM 2
  keeps a 24-slot table (index, pointer), reset by the static initialiser 0x54af60 and by
  `ClearPersonaList` 0x239a00. `GetPersonaName` (0x23a860) and `GetSOUPString` (0x23a9d0) read it,
  a second set of five strings has its own getter (0x23a900), and accessors 0x23a770..0x23a8b0 are
  new.
- **Team code.** `CZNetGame::OnSealTeam` (a team mask in the game object) is replaced by global team
  tests on the word gp-0x65fc (0x239eb0, 0x239fc0) and team helpers 0x239dd0..0x23a110.
  `NetworkTeam` (0x23a140) and `SetE3Index` (0x23a300) now sit in the persona range (SOCOM 1:
  fts_mission).
- **`CSealCtrl`.** Four new virtuals (slots +0x90, +0x94, +0x98: CPnt3D setters 0x22c3e0, 0x22c400,
  0x22c420; +0xa4: 0x22c440). The AI net-state field moved from +0xe4 to +0x110.
- **`CUIVariable` is now virtual**: vtables 0x553b90 / 0x553b98 (RTTI "CUIVariable"), a new virtual
  0x22a240, thunks 0x22a9a0 and 0x22a9b0.
- **Mission features.**
  - A 10-entry message ring (0x21d8b0, 0x21d9d0, 0x21dac0, 0x21dae0, 0x21daf0) and the SP career
    stats (0x21d660, 0x21d870).
  - The zAnim commands NVG_NOISE (0x226cc0, 0x226b80) and EXECUTE_ACTION (0x22c950, 0x22c980,
    0x22c9f0; its parser's calloc names "fts_action.cpp"). The image recorder commands moved from
    `CMission::Init` to `HUDRegisterCommands`.
  - A "Respawn" valve (0x2201f0), called from the game post-update callback 0x237820, which was
    empty in SOCOM 1; a game-type test (0x21ff30).
  - Ladder box helpers (0x222380, 0x2223b0).
- **The newer compiler's library code.**
  - Out of line: per-type vector constructors, clears and helpers (0x224540, 0x2245e0..0x224630,
    0x229b40, 0x229b50, 0x229e30..0x22a010, 0x229310, 0x23de00..0x23de50), `vector::at`
    (0x228610), `return a0` helpers (0x22dd10, 0x22dd20), string clears (0x23d1e0, 0x23d1f0).
  - Inlined: `compressed_pair` first, second, constructor and swap, `compile_assert::operator=`,
    list iterator and tail helpers, several `__vector_deleter` destructors and constructors.
- **Code put out of line**: the `vector_imp<SObjectiveCam_Anchor>` destructor (0x2244a0), the spawn
  list teardown (0x22c6e0), `CMissionObjectiveCam`'s member teardown (0x23dcc0).
- **Inlined game code**: `InitAiParams`, `FilterNavPointString`, `ReadBtnName`, `GetButtonSlot`,
  `CPad::GetButtonState`, `~CNodeAction`, `GetActionType`, `CValve::Set`, `CNodeAction::IsReady`,
  `NumVotesAgainst`. `DecrementTeamValves` and `CNetClock::Tick` are no longer called.
- **`DMEinit` is gone.** Its network start runs in a network thread in the zNetwork range.
- **New static initialisers**: 0x54ac80 (the `C2DMessage_Q` file) and four after
  fts_missioncam's code (0x54b0f0, 0x54b180, 0x54b1e0, 0x54b250), for new files at
  0x23e460..0x2400a0 ("TurretObject", "PlatformState", "NumMultiMissions", "fts_msgEditor.cpp").

## The 0.70 line

The deviating pairs of the module, every one checked (call places, calls, vtable slots,
registrations, bodies). The 15 sampled rows are counted in their bands as well.

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 34 | 33 | 1 (0x228610 at 0.125, `vector::at` paired with `clear<SObjectiveCam_Anchor>`) |
| 0.30 to 0.50 | 82 | 82 | 0 |
| 0.50 to 0.70 | 70 | 66 | 4 (0x2244a0 at 0.531, 0x228600, 0x23a300 and 0x4398d0 at 0.500) |
| 0.70 and above, sampled | 4 | 4 | 0 |
| 0.70 and above, all (cross-check) | 84 | 80 | 4 (0x21dae0 at 0.800, 0x54b0a0 at 0.757, 0x54b1e0 at 0.732, 0x54b250 at 0.909) |

Low similarity measured the compiler change, not identity: the lowest right pairs are
`basic_string::append` at 0.000 (it now forwards to 0x18c920) and `CZNetGame::UnInitialize` at
0.046, and 181 of the 186 pairs below the line are right. The wrong pairs below the line are all
small (8 to 120 bytes): library helpers and accessors, where similarity says little. Two of them are one crossed pair: `SetE3Index` 0x1f5960 is 0x23a300, and 0x4398d0 is a
lobby byte getter.

Above the line, the four wrong pairs are:

- 0x21dae0, two instructions (`sb zero,0(a0)`), paired with `compressed_pair::first`;
- three static initialisers, one place off. Two new initialisers sit among fts_net_persona's,
  fts_controller's and the camera files', and the run of CSTable-only bodies shifted (the
  member-shift fault). The initialiser of fts_controller is 0x54b010: it registers the destructor of
  the vector `CCtrlrConfigs::Init` fills, as SOCOM 1's does. The camera files' initialisers are the
  next two (0x54b050, 0x54b0a0): fts_objectivecam's and fts_missioncam's code follows
  fts_controller's, and the first new file's initialiser (0x54b0f0) builds a vector used by code
  after fts_missioncam.

The tool's other errors:

- `unsure`: 20 rows, 12 wrong. The real partners were `new` or `removed` rows nearby, or the pair
  was crossed.
- `exact`: 46 rows, 2 wrong. 0x1b2f50 (`lw v0,0xe4(a0)`, called by AI map code) is not
  `GetAiNetState`; the `CSealCtrl` vtables hold 0x2ad730, which reads the moved field +0x110.
  0x229fd0 is an identical copy used by another caller.
- `new` and `removed`: 13 missed pairs, found by registrations, call places and bodies.

The member-shift check of accessor and destructor runs above the line: the `CSealCtrl` accessors
(`IsPlayer`, `IsAi`, `IsRemote`, `OnStateChange`, `SetAiNetState`) agree slot by slot in all
`CSealCtrl` vtables except `GetAiNetState` (above). The `CMissionObjectiveCam` accessors, the
remote-object callbacks (by registration slot) and the zAnim tick and parse functions (by command
name) agree.

## Checked rows

Every uncertain row of the list has its verdict and reason in [Settled pairs](#settled-pairs).
Confirmed pairs give:

- the call places that agree ("k of m SOCOM 1 call places agree": SOCOM 1's call sits at the same
  place among the paired calls of the paired SOCOM 2 caller);
- the paired calls both sides share;
- or the vtable slot, the registration, or the message id a sender uses.

"Missed pair" marks a new or removed row that pairs with another row. A wrong pair is written as a
`new` line for its SOCOM 2 side plus the line of the real pair, or a `removed` line.

The sampled deviating rows (15), all confirmed: 0x21e6b0, 0x21f750, 0x222be0, 0x227210, 0x228b40,
0x22a400, 0x22aa00, 0x2323d0, 0x2329c0, 0x2331f0, 0x2378c0, 0x23bd00, 0x23ca60, 0x23d570, 0x2cdc70.

The block also settles rows outside the list that settle rows of this list:

- 0x221f30 with 0x1f7cf0 (`GetLadderByIndex`); the tool has 0x221f30 unsure with
  `AnimSet::BaseAnim` 0x2d9580, in zAnim's list;
- 0x2ad730 with 0x200680 (`GetAiNetState`), replacing the committed exact pair with 0x1b2f50;
- the camera and controller static initialisers 0x54b010 / 0x482560, 0x54b050 / 0x4825b0,
  0x54b0a0 / 0x4825f0, and 0x54b1e0 and 0x54b250 as new, replacing three committed pairs.

Four SOCOM 2 addresses of wrong pairs are not settled here; they belong to other modules: 0x1b2f50
(zAI), 0x2e4230 (zSeal), 0x3915d0 (zNetwork), 0x4398d0 (online lobby).

## Settled pairs

```
release	prototype	basis	checker	date
0x21d2e0	0x1f3a70	ftsGetAltitudeApprox: 3 of 3 SOCOM 1 call places agree; 6 of 8 paired calls common	apache-proto-check-g9	2026-12-14
0x21d630	0x1f3ef0	CSaveModule::TestFlags: 3 vtable slots	apache-proto-check-g9	2026-12-14
0x21d660	new	writes the SP career stats ("SPCareerStats") through a CRdrEditor, a dozen sprintf'd string nodes; caller the zAnim menu command 0x1f5eb0; the string sits in fts_mission's pool	apache-proto-check-g9	2026-12-14
0x21d870	new	zeroes a 13-word record (the career stats reset, guess); caller the zAnim menu command 0x1f5ee0	apache-proto-check-g9	2026-12-14
0x21d8b0	new	pops the next entry of a 10-slot message ring (type byte plus 128-char text, strcpy; "QHEAD RETRIEVED (strdup)"); callers CMenuState::Tick and 0x4bb3e0	apache-proto-check-g9	2026-12-14
0x21d9d0	new	pushes an entry into the same message ring (strlen, strcpy); caller 0x443a00	apache-proto-check-g9	2026-12-14
0x21dac0	new	the ring's not-empty test (head != tail); callers CMenuState::Tick and 0x4bb3e0	apache-proto-check-g9	2026-12-14
0x21dae0	new	clears a ring entry's type byte and returns it (sb zero,0(a0)); callers CMenuState::Tick and 0x4bb3e0; the tool's pair with compressed_pair::first (returns a0) is wrong	apache-proto-check-g9	2026-12-14
0x21daf0	new	returns this+0xa0 (the ring inside the mission object, guess); caller CZPauseTest::OpenPauseMenu	apache-proto-check-g9	2026-12-14
0x21db00	0x1f3f30	CMission::Sample_ExtractionLoc: 2 of 2 SOCOM 1 call places agree; 7 of 9 paired calls common	apache-proto-check-g9	2026-12-14
0x21de50	0x1f4380	CMission::_RecoverFromNetError: 1 of 1 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g9	2026-12-14
0x21e000	0x1f4490	CMission::TickInFirefight: 1 of 1 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g9	2026-12-14
0x21e0c0	0x1f4550	CMission::GetMissionCamByIdentifier: 1 of 1 SOCOM 1 call places agree; 1 of 3 paired calls common	apache-proto-check-g9	2026-12-14
0x21e150	0x1f4600	CMission::LoadObjectiveCams: 1 of 1 SOCOM 1 call places agree; 27 of 32 paired calls common	apache-proto-check-g9	2026-12-14
0x21e6b0	0x1f4c00	CMission::LoadMissionCams: 1 of 1 SOCOM 1 call places agree; 14 of 18 paired calls common	apache-proto-check-g9	2026-12-14
0x21f5e0	0x1f57b0	CZNetGame::DecrementRoundClockSec: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x21f740	0x1f5950	CNetClock::SetInitialRead: 2 of 3 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x21f750	0x1f5970	CMission::GetGameTime: sampled; same body (the game clock times 0.001, fptoui now inline); both SOCOM 1 callers (zRemoteClientConnectsCallback, CHUD::UpdateClockText) call it	apache-proto-check-g9	2026-12-14
0x21f810	0x1f5a00	CZNetGame::TenSecondLaunch: 3 of 3 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x21f8d0	0x1f5ab0	CZNetGame::MasterStartGame: OnMissionStart calls it in the paired block; 25 of 27 paired calls common	apache-proto-check-g9	2026-12-14
0x21ff30	new	tests the netgame's game-type byte +0x109 for 1 or 2 (a bomb-game test, guess); callers the bomb state code, zDoClientLeavesCallback, RemoteSealDeletionCallback, CZWeapon::PreTick, CZMPBombMapItem::Tick	apache-proto-check-g9	2026-12-14
0x21ff60	0x1f5f10	CZNetGame::ResetScores: the only caller CLoadState::Tick calls it at its place; the same score stores (three zeros, 64, a byte) plus a valve reset	apache-proto-check-g9	2026-12-14
0x21ffd0	0x1f5f30	CZNetGame::LateJoiner: its three SOCOM 1 callers (GameSignalPacketHandler, zRemoteDelayedAction, CLoadState::Tick) call it; two MakeCallbacks as before	apache-proto-check-g9	2026-12-14
0x220120	0x1f6060	CZNetGame::MPMajorGameState: 7 of 9 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x220130	new	copies a team name (strncpy) chosen by the team test 0x23a110; caller NetworkTeam	apache-proto-check-g9	2026-12-14
0x2201f0	new	sets the "Respawn" valve from the netgame state (+0x109 == 5, flag +0xd4) through MakeCallbacks; callers RemoteGameCreationCallback, 0x237820, CLoadState::Tick	apache-proto-check-g9	2026-12-14
0x2202e0	0x1f61e0	CZNetGame::UnInitialize: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x2203c0	0x1f6270	CZNetGame::Initialize: 2 of 2 SOCOM 1 call places agree; 40 of 40 paired calls common	apache-proto-check-g9	2026-12-14
0x220a30	0x1f6760	CMission::OnMissionStart: 2 of 3 SOCOM 1 call places agree; 18 of 18 paired calls common	apache-proto-check-g9	2026-12-14
0x220e70	0x1f6a20	ftsFixupAiMap: called in the paired blocks of its two callers; 38 of 43 paired calls common	apache-proto-check-g9	2026-12-14
0x2219b0	0x1f77d0	aiMapPlaceItem: 2 of 2 SOCOM 1 call places agree; 9 of 11 paired calls common	apache-proto-check-g9	2026-12-14
0x221c70	0x1f7b30	CLadderList::GetClosestLadder: 1 of 1 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g9	2026-12-14
0x221e10	0x1f7c80	CLadderList::GetLadderByNode: its 3 SOCOM 1 callers (CreateLadderTable twice, ImpactFront, CanTraverse) call it; CanTraverse at another place	apache-proto-check-g9	2026-12-14
0x221f30	0x1f7cf0	CLadderList::GetLadderByIndex: missed pair; its 3 SOCOM 1 callers (LadderClimbTick, IsOnLadder, ReleaseLadder) call 0x221f30; similarity 0.821; between GetLadderByNode and CreateLadderTable as in SOCOM 1; the tool's unsure pair with AnimSet::BaseAnim 0x2d9580 is wrong	apache-proto-check-g9	2026-12-14
0x221f80	0x1f7d40	CMission::CreateLadderTable: 1 of 1 SOCOM 1 call places agree; 9 of 13 paired calls common	apache-proto-check-g9	2026-12-14
0x222250	0x1f7fc0	CBBox::Build: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x222380	new	transforms the 8 corners of a box through CMatrix::Transform (wrapper); callers CreateLadderTable and gridAddNodeToGrids	apache-proto-check-g9	2026-12-14
0x2223b0	new	builds 8 corner points of a box with CPnt3D(x,y,z) (a second CBBox8 builder, guess); callers CreateLadderTable and gridAddNodeToGrids	apache-proto-check-g9	2026-12-14
0x2224c0	0x1f82e0	CMission::FadeToEndMission: 3 of 3 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g9	2026-12-14
0x2225b0	0x1f8390	CMission::FadeToEndMissionTick: 1 of 1 SOCOM 1 call places agree; 7 of 7 paired calls common	apache-proto-check-g9	2026-12-14
0x222760	0x1f84f0	CMission::EndMission: 1 of 1 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g9	2026-12-14
0x222820	0x1f8580	CMission::OnMissionComplete: 6 of 6 SOCOM 1 call places agree; 17 of 17 paired calls common	apache-proto-check-g9	2026-12-14
0x222bd0	0x1f88c0	CMission::DestroyNetGame: 2 of 2 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g9	2026-12-14
0x222be0	0x1f88d0	CMission::CreateNetGame: 1 of 3 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g9	2026-12-14
0x222c10	0x1f8900	CMission::TickObjectives: 19 of 24 paired calls common; 3 of its call places agree, the others sit in callers SOCOM 2 rewrote	apache-proto-check-g9	2026-12-14
0x223170	0x1f8eb0	CMission::Tick: 1 of 1 SOCOM 1 call places agree; 17 of 17 paired calls common	apache-proto-check-g9	2026-12-14
0x223570	0x1f9210	ftsReticuleAllowed: the same test of menu states 2 to 5 on the player's controller, CSealCtrl::MenuStateIs now inline (byte +0x221); its SOCOM 1 caller BitmapReticule::HudTick is gone	apache-proto-check-g9	2026-12-14
0x2235f0	0x1f92a0	_OnMissionComplete: 6 of 6 SOCOM 1 call places agree; 15 of 17 paired calls common	apache-proto-check-g9	2026-12-14
0x2237f0	0x1f94c0	CMission::Read: called in the paired block; 15 of 15 paired calls common	apache-proto-check-g9	2026-12-14
0x223eb0	new	reads three entries through the vector::at 0x228610; caller 0x2118f0	apache-proto-check-g9	2026-12-14
0x223fb0	0x1f9780	CMission::Close: 1 of 1 SOCOM 1 call places agree; 52 of 74 paired calls common	apache-proto-check-g9	2026-12-14
0x2244a0	new	vector_imp<SObjectiveCam_Anchor> destructor put out of line: calls 0x229a50 then deletes; caller Close; the tool's pair with ~__vector_deleter<SObjectiveCam_Anchor> is wrong	apache-proto-check-g9	2026-12-14
0x224500	0x1f9cf0	std::swap<SObjectiveCam_Anchor>: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x224540	new	stub `j 0x228600` (clear) at Close's clear place	apache-proto-check-g9	2026-12-14
0x2245e0	new	per-type vector helper at the place of SOCOM 1's vector_pod<unsigned> calls in Close's two clear-by-swap blocks; callers Close and CCompass::Close	apache-proto-check-g9	2026-12-14
0x224620	new	per-type vector clear (sw zero,4(a0)) at the place of SOCOM 1's shared vector_pod<unsigned>::swap in Close's clear-by-swap; callers Close and CCompass::Close	apache-proto-check-g9	2026-12-14
0x224630	new	per-type empty vector constructor (three zero words) at the place of SOCOM 1's shared vector_pod<unsigned> constructor; callers Close and CCompass::Close	apache-proto-check-g9	2026-12-14
0x2247f0	0x1f9d70	CMission::ZAnimLoad: 1 of 1 SOCOM 1 call places agree; 23 of 23 paired calls common	apache-proto-check-g9	2026-12-14
0x224cf0	0x1f9fa0	CMission::ReOpen_Load: 1 of 1 SOCOM 1 call places agree; 34 of 34 paired calls common	apache-proto-check-g9	2026-12-14
0x2253f0	0x1fa610	CMission::Open: 1 of 1 SOCOM 1 call places agree; 63 of 76 paired calls common	apache-proto-check-g9	2026-12-14
0x225a20	0x1facb0	CMission::CreateCompassNavPoints: 1 of 1 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g9	2026-12-14
0x225b60	0x1fae10	CMission::PreOpen: 3 of 4 SOCOM 1 call places agree; 27 of 31 paired calls common	apache-proto-check-g9	2026-12-14
0x226160	0x1fb4f0	CMission::Init: 1 of 1 SOCOM 1 call places agree; 41 of 59 paired calls common	apache-proto-check-g9	2026-12-14
0x2265c0	0x1fb930	CMission::~CMission: 1 vtable slot; 6 of 11 paired calls common	apache-proto-check-g9	2026-12-14
0x226810	0x1fba70	CMission::CMission: 1 of 1 SOCOM 1 call places agree; 10 of 12 paired calls common	apache-proto-check-g9	2026-12-14
0x226b80	new	the zAnim command NVG_NOISE's tick, registered by HUDRegisterCommands	apache-proto-check-g9	2026-12-14
0x226cc0	new	the zAnim command NVG_NOISE's parser (WEIGHT_SEQUENCE, WEIGHT; calloc with "fts_mission.cpp"), registered by HUDRegisterCommands	apache-proto-check-g9	2026-12-14
0x226ff0	0x1fbe80	HUDTriggerPopupParse: HUDRegisterCommands registers it with "HUD_TRIGGER_POPUP" on both sides	apache-proto-check-g9	2026-12-14
0x227210	0x1fc0b0	HUDStartDefuseTimerParse: sampled; registered with "HUD_START_DEFUSE_TIMER" on both sides	apache-proto-check-g9	2026-12-14
0x2273b0	0x1fc260	HUDTriggerMissionCamTick: registered with "HUD_TRIGGER_MISSION_CAM" on both sides	apache-proto-check-g9	2026-12-14
0x227470	0x1fc310	HUDTriggerMissionCamParse: registered with "HUD_TRIGGER_MISSION_CAM" on both sides	apache-proto-check-g9	2026-12-14
0x2275c0	0x1fc480	HUDLetterBoxCmdTick: registered with "HUD_LETTERBOX_ON" and "HUD_LETTERBOX_OFF" on both sides	apache-proto-check-g9	2026-12-14
0x227760	0x1fc600	HUDCmdTickControlSwitch: registered with "HUD_ON" and "HUD_OFF" on both sides	apache-proto-check-g9	2026-12-14
0x227920	0x1fc780	StopImageRecorderTick: equal bytes; registered with "STOP_IMAGE_RECORDER", now by HUDRegisterCommands (SOCOM 1: CMission::Init)	apache-proto-check-g9	2026-12-14
0x227930	0x1fc790	StopImageRecorderParse: registered with "STOP_IMAGE_RECORDER", now by HUDRegisterCommands	apache-proto-check-g9	2026-12-14
0x2279b0	0x1fc800	StartImageRecorderTick: equal bytes; registered with "START_IMAGE_RECORDER", now by HUDRegisterCommands (SOCOM 1: CMission::Init)	apache-proto-check-g9	2026-12-14
0x2279c0	0x1fc810	StartImageRecorderParse: registered with "START_IMAGE_RECORDER", now by HUDRegisterCommands; TOP_LINE, BOTTOM_LINE, RATE, ANTIALIAS, INTENSITY as before	apache-proto-check-g9	2026-12-14
0x227c20	0x1fca20	@unnamed@fts_mission_cpp@::UpdateMissionArchive: 2 of 2 SOCOM 1 call places agree; 16 of 22 paired calls common	apache-proto-check-g9	2026-12-14
0x227e00	0x1fcc40	UpdateCharWeaponUiVars: 4 of 6 SOCOM 1 call places agree; 7 of 7 paired calls common	apache-proto-check-g9	2026-12-14
0x227fd0	0x1fce10	@unnamed@fts_mission_cpp@::LoadMissionMapVisibilities: 1 of 1 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g9	2026-12-14
0x228230	0x1fd080	ftsIsMapInVisibleList: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x228340	0x1fd170	@unnamed@fts_mission_cpp@::CreateCustomCharTypes: 1 of 1 SOCOM 1 call places agree; 7 of 7 paired calls common	apache-proto-check-g9	2026-12-14
0x228480	0x1fd2e0	@unnamed@fts_mission_cpp@::CreateCustomCharTypes: 1 of 1 SOCOM 1 call places agree; 8 of 8 paired calls common	apache-proto-check-g9	2026-12-14
0x228600	0x1fd480	__vector_deleter<SObjectiveCam_Anchor>::clear: missed pair; `sw zero,4(a0)` (the trivial element loop is gone); called by TickObjectives and, through the stub 0x224540, by Close, SOCOM 1's two callers; the tool's pair with compressed_pair::second is wrong	apache-proto-check-g9	2026-12-14
0x228610	new	vector::at with a range check ("vector::at index out of range"), 152-byte elements; caller 0x223eb0; the tool's pair with clear<SObjectiveCam_Anchor> is wrong	apache-proto-check-g9	2026-12-14
0x2286c0	0x1fd500	basic_string::append(const char*): SOCOM 1's callers UpdateMissionArchive and CZOnlineLobby::CreateGame call it at their places; the body now forwards to 0x18c920	apache-proto-check-g9	2026-12-14
0x2286f0	0x1fd580	__vector_imp<SObjectiveCam_Anchor>::insert: called inside TickObjectives' paired call blocks; 6 of 7 paired calls common	apache-proto-check-g9	2026-12-14
0x228b40	0x1fda10	__vector_imp<SObjectiveCam_Anchor>::reserve: 1 of 1 SOCOM 1 call places agree; 6 of 7 paired calls common	apache-proto-check-g9	2026-12-14
0x228cc0	0x1fdbc0	__vector_imp<CLadderData>::insert: CreateLadderTable's paired call block; 6 of 9 paired calls common	apache-proto-check-g9	2026-12-14
0x229310	new	vector insert ("Memory allocation failure", new/delete) for a vector read by CMission::Read (its only caller)	apache-proto-check-g9	2026-12-14
0x229a50	0x1fe230	~__vector_deleter<SObjectiveCam_Anchor>: missed pair; at its place in ~CMission and called by 0x2244a0 from Close; size to 0, frees +8, then itself	apache-proto-check-g9	2026-12-14
0x229ac0	0x1fe2d0	__vector_deleter<CLadderData>::clear: missed pair; `sw zero,4(a0)`; called by Close right before ~vector_imp<CLadderData> 0x229ad0 and delete, as SOCOM 1 calls 0x1fe2d0; the tool's unsure pair with compressed_pair::first 0x1fe200 is wrong	apache-proto-check-g9	2026-12-14
0x229ad0	0x1f8260	~__vector_imp<CLadderData>: Close calls clear, it and delete in the same order (moved later in Close); the inner ~__vector_deleter is inlined	apache-proto-check-g9	2026-12-14
0x229b40	new	vector clear (sw zero,4(a0)); reached from Close through the stub 0x2246f0	apache-proto-check-g9	2026-12-14
0x229b50	new	vector destructor (size 0, frees +8, then itself); callers ~CMission and the vector destructor 0x224650; the tool's unsure pair with ~CUIVariable is wrong (that is 0x229d60)	apache-proto-check-g9	2026-12-14
0x229bc0	0x1fe3d0	__vector_imp<CUIVariable>::resize: called by fts_mission's static initialiser at SOCOM 1's place (after __construct_array); insert, Destroy, ~_zrdr, erase in order	apache-proto-check-g9	2026-12-14
0x229d60	0x1fe510	CUIVariable::~CUIVariable: missed pair (crossed with ~__vector_imp<UIVarMixin*>); Destroy, the UIVarMixin vector teardown, ~_zrdr, delete as in SOCOM 1; now virtual: it stores CUIVariable's vtables 0x553b90/0x553b98 (RTTI "CUIVariable") and is reached through the thunk 0x22a9b0; also calls DetachUIVar	apache-proto-check-g9	2026-12-14
0x229e30	new	vector allocation ("Memory allocation failure"); caller resize<CUIVariable>, at the place of SOCOM 1's vector_pod<unsigned>::reserve for the temporary	apache-proto-check-g9	2026-12-14
0x229fd0	new	empty vector constructor called by resize<CUIVariable> for its temporary (SOCOM 1 called the shared vector_pod<unsigned> constructor there); bytes equal to vector_deleter<CUIVariable>'s constructor, but that one is called only by SOCOM 1's static initialiser, which now inlines it	apache-proto-check-g9	2026-12-14
0x229ff0	new	UIVarMixin constructor out of line (stores UIVarMixin's vtable 0x553980, zeroes +4); caller resize<CUIVariable>	apache-proto-check-g9	2026-12-14
0x22a010	new	initialises a packed flags word (bitfield inserts at +0); caller resize<CUIVariable>	apache-proto-check-g9	2026-12-14
0x22a240	new	CUIVariable's new virtual (second slot, through the thunk 0x22a9a0): calls the callback at +0x28 with +0x2c	apache-proto-check-g9	2026-12-14
0x22a270	0x1fe790	__vector_imp<CUIVariable>::erase: 1 of 1 SOCOM 1 call places agree; 0 of 3 paired calls common	apache-proto-check-g9	2026-12-14
0x22a400	0x1fe950	__vector_imp<CUIVariable>::insert: sampled; resize<CUIVariable> calls it in the paired block; 13 of 14 paired calls common	apache-proto-check-g9	2026-12-14
0x22a910	0x1fee50	__vector_deleter<CUIVariable>::clear: 2 of 2 SOCOM 1 call places agree; 0 of 3 paired calls common	apache-proto-check-g9	2026-12-14
0x22a9a0	new	thunk (this-8) to 0x22a240 in CUIVariable's vtable 0x553b98	apache-proto-check-g9	2026-12-14
0x22a9b0	new	thunk (this-8) to ~CUIVariable 0x229d60 in CUIVariable's vtable 0x553b98	apache-proto-check-g9	2026-12-14
0x22aa00	0x1fef40	CSpawners::Tick: 1 of 1 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g9	2026-12-14
0x22ab90	0x1ff1a0	CMission::RefreshTeamValves: 8 of 15 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g9	2026-12-14
0x22b0c0	0x1ff580	CMission::LoadVehicle: 2 of 4 SOCOM 1 call places agree; 12 of 13 paired calls common	apache-proto-check-g9	2026-12-14
0x22b4f0	new	looks a name up with strcasecmp; callers LoadVehicle and LoadVehicles	apache-proto-check-g9	2026-12-14
0x22b610	0x1ffa40	CMission::LoadVehicles: 2 of 2 SOCOM 1 call places agree; 8 of 9 paired calls common	apache-proto-check-g9	2026-12-14
0x22bc50	0x1fff10	ParseTeamBlock: 1 of 3 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x22c050	0x200300	CftsPlayer::CmdTickIndoorsTest: RegisterAnimCommands registers it with "PLAYER_INDOORS" on both sides	apache-proto-check-g9	2026-12-14
0x22c100	0x2003a0	CftsPlayer::RegisterAnimCommands: equal bytes; registers PLAYER_INDOORS, PLAYER_CONTROLS and IS_PLAYER_NODE with the paired parse and tick functions	apache-proto-check-g9	2026-12-14
0x22c1a0	0x200440	CftsPlayer::IsInside: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x22c1d0	0x200470	ftsCreateSeal: 1 of 1 SOCOM 1 call places agree; 9 of 9 paired calls common	apache-proto-check-g9	2026-12-14
0x22c3d0	0x200690	CSealCtrl::SetAiNetState: the same vtable slot (+0x70) in all four CSealCtrl vtables; the field moved from +0xe4 to +0x110	apache-proto-check-g9	2026-12-14
0x22c3e0	new	CSealCtrl's new virtual at slot +0x90 (all four vtables): stores a CPnt3D at +0x198	apache-proto-check-g9	2026-12-14
0x22c400	new	CSealCtrl's new virtual at slot +0x94: stores a CPnt3D at +0x18c	apache-proto-check-g9	2026-12-14
0x22c420	new	CSealCtrl's new virtual at slot +0x98: stores a CPnt3D at +0x1a4	apache-proto-check-g9	2026-12-14
0x22c440	new	CSealCtrl's new virtual at slot +0xa4 (CSealCtrl, Copy and Squirm vtables): returns 0	apache-proto-check-g9	2026-12-14
0x22c590	0x2007d0	__list_deleter<CSpawners::spawn_map>::insert: LoadVehicles calls it in the paired block; 4 of 4 paired calls common	apache-proto-check-g9	2026-12-14
0x22c6e0	new	spawn_map list teardown out of line (its destructor and delete); caller ~CSpawners	apache-proto-check-g9	2026-12-14
0x22c7f0	0x200990	CSpawners::~CSpawners: fts_player's static initialiser registers it in the same place after CSTable's destructor; Clear and erase as before	apache-proto-check-g9	2026-12-14
0x22c950	new	registers the zAnim command "EXECUTE_ACTION" (parse 0x22c9f0, tick 0x22c980); caller HUDRegisterCommands	apache-proto-check-g9	2026-12-14
0x22c980	new	EXECUTE_ACTION's tick (GetName, the action lookup 0x22d450, ftsGetPlayer, CNodeAction::ExecuteAction)	apache-proto-check-g9	2026-12-14
0x22c9f0	new	EXECUTE_ACTION's parser ("NAME"; calloc with "fts_action.cpp")	apache-proto-check-g9	2026-12-14
0x22cb40	0x200c30	CNodeAction::PauseActions: 1 of 2 SOCOM 1 call places agree; 3 of 5 paired calls common	apache-proto-check-g9	2026-12-14
0x22cc00	0x200d20	CNodeAction::SyncActionsMP: 1 of 1 SOCOM 1 call places agree; 0 of 2 paired calls common	apache-proto-check-g9	2026-12-14
0x22cca0	0x200de0	CNodeAction::ExecuteAction: 5 of 6 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g9	2026-12-14
0x22ce40	0x200f50	CNodeAction::OnActionDone: same work (clears +0x10 and counts one more finished action; the count is now a byte at +0x3e, was a bitfield); referenced by ExecuteAction on both sides	apache-proto-check-g9	2026-12-14
0x22ce60	new	callers 0x2cc810, CSealCtrl::OnActionButton and 0x4ed8d0	apache-proto-check-g9	2026-12-14
0x22cec0	0x201020	CNodeAction::GetUIString: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x22cf70	new	caller 0x324a10	apache-proto-check-g9	2026-12-14
0x22cfa0	new	caller CAiSAction::OnSignal	apache-proto-check-g9	2026-12-14
0x22cfc0	0x2012f0	CNodeAction::CNodeAction: missed pair; Open calls it at its place; same stores (+0x10 zero, node and valve at +0x14/+0x18, a flag byte, a vector_pod<unsigned> insert, the counters), the object four bytes longer	apache-proto-check-g9	2026-12-14
0x22d110	0x201430	CNodeAction::GetClosestAction: 1 of 1 SOCOM 1 call places agree; 5 of 7 paired calls common	apache-proto-check-g9	2026-12-14
0x22d2a0	new	vector_pod<unsigned> insert user; caller 0x4f4530	apache-proto-check-g9	2026-12-14
0x22d350	0x2015a0	CNodeAction::GetActionById: 1 of 3 SOCOM 1 call places agree; 0 of 2 paired calls common	apache-proto-check-g9	2026-12-14
0x22d3d0	0x201650	CNodeAction::FindActionByValve: 1 of 2 SOCOM 1 call places agree; 0 of 2 paired calls common	apache-proto-check-g9	2026-12-14
0x22d450	new	finds an action by name (strcmp); callers EXECUTE_ACTION's tick 0x22c980 and CTState::Tick	apache-proto-check-g9	2026-12-14
0x22d510	0x201710	CNodeAction::Open: 1 of 1 SOCOM 1 call places agree; 24 of 25 paired calls common	apache-proto-check-g9	2026-12-14
0x22dae0	0x201b90	CNodeAction::Reset: 2 of 2 SOCOM 1 call places agree; 0 of 2 paired calls common	apache-proto-check-g9	2026-12-14
0x22dbb0	0x201ca0	CNodeAction::Close: 1 of 1 SOCOM 1 call places agree; 2 of 5 paired calls common	apache-proto-check-g9	2026-12-14
0x22dd10	new	`return a0` helper; callers Close, 0x414b20, 0x415930	apache-proto-check-g9	2026-12-14
0x22dd20	new	`return a0` helper (equal bytes to 0x22dd10); same callers	apache-proto-check-g9	2026-12-14
0x22dda0	0x201ec0	CNodeAction::Container::~Container: fts_action's static initialiser registers it in the same place after CSTable's destructor	apache-proto-check-g9	2026-12-14
0x22fad0	0x203830	ftsNetworkSealInit: 2 of 2 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g9	2026-12-14
0x22fcd0	new	caller MasterStartGame; calls 0x23e6e0 ("TurretObject")	apache-proto-check-g9	2026-12-14
0x22fd30	new	creates and updates the local seal net object for a body (CreateLocalSeal, UpdateLocalSeal); caller MasterStartGame at the place SendGameSignalMessage had; the tool's unsure pair with SendGameSignalMessage is wrong	apache-proto-check-g9	2026-12-14
0x22fda0	0x2039d0	ftsNetworkPlayerInit: 1 of 1 SOCOM 1 call places agree; 7 of 11 paired calls common	apache-proto-check-g9	2026-12-14
0x22ff20	new	caller findAlign; GetSporeLocation and CPnt3D::Sub	apache-proto-check-g9	2026-12-14
0x230140	0x203bf0	findAlign: 1 of 2 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g9	2026-12-14
0x230400	0x203d40	DMEJoinGameServer: passes the same two callbacks (zRemoteClientJoinsCallback, zRemoteClientLeavesCallback); zNetJoin and the client index calls as before	apache-proto-check-g9	2026-12-14
0x230530	new	caller 0x1f94a0; calls 0x391eb0 (zNetwork range)	apache-proto-check-g9	2026-12-14
0x230570	0x203df0	DMEConnectToGameServer: 1 of 3 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g9	2026-12-14
0x2305f0	0x203e30	DMERegister: registers the same handlers in the same order, with new message types between them	apache-proto-check-g9	2026-12-14
0x231010	0x2045a0	GameSignalPacketHandler: registered last by DMERegister on both sides with the same fields (1,1,1,1,4,1); 22 of 25 paired calls common	apache-proto-check-g9	2026-12-14
0x231560	0x2048a0	SendGameSignalMessage: missed pair; sends with the "Game Signal" message id as SOCOM 1's does; GetDatabase, strcpy, zNetSendApplicationMessage as before; UISetMenuState calls it at its place	apache-proto-check-g9	2026-12-14
0x231620	0x204950	SendBombStateRequest: 1 of 1 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g9	2026-12-14
0x231710	0x204a30	BombStatePacketHandler: registered for "Bomb" in the place of SOCOM 1's bomb message	apache-proto-check-g9	2026-12-14
0x231750	new	"Names" sender (the Names message id; malloc with "fts_remote.cpp"); caller 0x23b870	apache-proto-check-g9	2026-12-14
0x231830	new	"Names" handler registered by DMERegister; calls 0x23bb10	apache-proto-check-g9	2026-12-14
0x231870	new	"Spec Vote" handler (spectator vote lines; sends with the Reject id)	apache-proto-check-g9	2026-12-14
0x2319a0	new	"Spec Vote" sender (its id); caller 0x4eda50	apache-proto-check-g9	2026-12-14
0x2319f0	new	"Reject" handler ("Spectators EJECTED from this game.")	apache-proto-check-g9	2026-12-14
0x231a30	new	"ClimbOK" handler; calls 0x2ea1d0	apache-proto-check-g9	2026-12-14
0x231a60	new	"ClimbOK" sender; caller 0x2ea3d0	apache-proto-check-g9	2026-12-14
0x231b20	new	"ClimbAsk" handler	apache-proto-check-g9	2026-12-14
0x231b70	new	"ClimbAsk" sender; caller CZSealBody::ImpactFront	apache-proto-check-g9	2026-12-14
0x231c50	0x204a70	VoterPacketHandler: registered for "Voter" in the place of SOCOM 1's; SetVotedAgainst and IsVotedOut as before	apache-proto-check-g9	2026-12-14
0x231cc0	0x204b20	SendVoteMessage: sends with the Voter message id, as SOCOM 1's	apache-proto-check-g9	2026-12-14
0x231d20	0x204bb0	PickupAckPacketHandler: registered for "PU OK" in the place of SOCOM 1's pickup ack	apache-proto-check-g9	2026-12-14
0x231dd0	0x204ca0	PickupMayIPacketHandler: registered for "PU May I" in its place	apache-proto-check-g9	2026-12-14
0x231e30	0x204d30	SendMayIPickupMessage: sends with the PU May I id, as SOCOM 1's	apache-proto-check-g9	2026-12-14
0x231ee0	0x204e00	AmmoPUPacketHandler: registered for "Wep Ammo PU" in its place	apache-proto-check-g9	2026-12-14
0x231f60	0x204eb0	SendAmmoPUMessage: sends with the Wep Ammo PU id	apache-proto-check-g9	2026-12-14
0x2321d0	0x205150	SendWeaponPUMessage: sends with the Wep PU id	apache-proto-check-g9	2026-12-14
0x2323d0	0x205370	AuxSendChatMsg: sampled; sends with the Chat id; SendChatMsg calls it	apache-proto-check-g9	2026-12-14
0x232530	0x205470	ChatPacketHandler: registered for "Chat" in its place; 9 of 10 paired calls common	apache-proto-check-g9	2026-12-14
0x232770	0x2056d0	MessagePacketHandler: registered for "Message" in its place, same fields (2,2)	apache-proto-check-g9	2026-12-14
0x2328d0	new	stub `j 0x2370e0` with a team flag (gp-0x66b4); caller 0x1f8710	apache-proto-check-g9	2026-12-14
0x2328e0	new	"All Switch" handler (returns 4)	apache-proto-check-g9	2026-12-14
0x2329c0	0x2059d0	NetSendE3Index: 2 of 3 SOCOM 1 call places agree; 5 of 6 paired calls common	apache-proto-check-g9	2026-12-14
0x232a70	0x205a80	E3IndexPacketHandler: registered for "E3 Index" in the place of SOCOM 1's E3Index message, same fields (4,1); calls NetworkTeam, SetE3Index and UpdateLocalPersona; the tool's unsure pair with ReadyPacketHandler is wrong	apache-proto-check-g9	2026-12-14
0x232ac0	new	caller CMission::OnMissionStart; calls the Action Anim handler 0x232d10	apache-proto-check-g9	2026-12-14
0x232bd0	new	caller CLoadState::Init	apache-proto-check-g9	2026-12-14
0x232d10	0x205ae0	ActionAnimPacketHandler: missed pair; registered for "Action Anim" right after Push Blend; GetActionById and ExecuteAction for the body as before	apache-proto-check-g9	2026-12-14
0x232fb0	0x205b50	NetSendActionAnim: missed pair; sends with the Action Anim id; its SOCOM 1 callers SyncActionsMP and ExecuteAction call it	apache-proto-check-g9	2026-12-14
0x233170	new	"Action Points" handler; the tool's unsure pair with E3IndexPacketHandler is wrong	apache-proto-check-g9	2026-12-14
0x2331f0	0x205bb0	ZAnimNetworkPacketHandler: sampled; registered for "Anim" in its place, same fields (4,2,2)	apache-proto-check-g9	2026-12-14
0x2332b0	0x205c70	AiOrdersPacketHandler: registered for "AI Orders" in its place	apache-proto-check-g9	2026-12-14
0x233340	0x205d50	NetSendAiOrders: 1 of 1 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g9	2026-12-14
0x233440	0x205eb0	PushBlendAnimPacketHandler: registered for "Push Blend" in its place	apache-proto-check-g9	2026-12-14
0x2334b0	0x205f20	NetSendPushBlend: sends with the Push Blend id	apache-proto-check-g9	2026-12-14
0x233580	0x205fd0	HitPacketHandler: registered first, for "Hit", as SOCOM 1's	apache-proto-check-g9	2026-12-14
0x233750	0x206190	SendHitMessage: 1 of 1 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g9	2026-12-14
0x2338f0	0x206330	zRemoteDelayedAction: same call sequence (zDoClientLeavesCallback, LateJoiner, CreateLocalGame, UpdateLocalGame, CreateLocalPersona, UpdateLocalPersona); zNetJoin now through DMEJoinGameServer	apache-proto-check-g9	2026-12-14
0x2339d0	0x206480	zDoClientLeavesCallback: 1 of 1 SOCOM 1 call places agree; 16 of 20 paired calls common	apache-proto-check-g9	2026-12-14
0x233d50	0x206810	zRemoteClientLeavesCallback: DMEJoinGameServer passes it in its place on both sides	apache-proto-check-g9	2026-12-14
0x233e80	0x206930	zRemoteClientDisconnectsCallback: DMEConnectToGameServer passes it in its place	apache-proto-check-g9	2026-12-14
0x233f20	0x2069a0	zRemoteClientConnectsCallback: DMEConnectToGameServer passes it in its place; it uses the Game Signal id as SOCOM 1's does	apache-proto-check-g9	2026-12-14
0x2349d0	0x206d30	CZSealState::UnloadRemoteGuyList: 2 of 2 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g9	2026-12-14
0x234ab0	0x206de0	CZSealState::UpdateLocalSeal: 5 of 8 SOCOM 1 call places agree; 19 of 23 paired calls common	apache-proto-check-g9	2026-12-14
0x2351a0	0x207240	CZSealState::CreateLocalSeal: 1 of 2 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g9	2026-12-14
0x235470	0x2074d0	CZSealState::IncrementalUpdateRemoteSeal: 2 of 2 SOCOM 1 call places agree; 20 of 23 paired calls common	apache-proto-check-g9	2026-12-14
0x236170	0x207e90	CZSealState::RemoteSealDeletionCallback: zNetRegisterSeal registers it in the deletion slot on both sides	apache-proto-check-g9	2026-12-14
0x236280	0x207f90	CZSealState::RemoteSealCreationCallback: 3 of 4 SOCOM 1 call places agree; 8 of 10 paired calls common	apache-proto-check-g9	2026-12-14
0x236a20	0x208640	std::__vector_imp::insert: 1 of 1 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g9	2026-12-14
0x236e60	0x208a80	std::__vector_deleter::clear: 3 of 3 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x236e70	0x208ad0	~__vector_deleter (remote guy vector): insert calls it in the paired block; the CRemoteGuyList destructor now inlines it	apache-proto-check-g9	2026-12-14
0x237060	0x208d30	CZSealState::CRemoteGuyList::~CRemoteGuyList: fts_net_seal's static initialiser registers it in the same place (array of 30, SOCOM 1: 20)	apache-proto-check-g9	2026-12-14
0x2370e0	new	applies a team switch (NetworkTeam, UpdateLocalGame, UpdateLocalPersona); callers GameSignalPacketHandler and the stub 0x2328d0	apache-proto-check-g9	2026-12-14
0x237130	new	caller MasterStartGame; zNetGetObject	apache-proto-check-g9	2026-12-14
0x237190	0x208dc0	CZGameState::UpdateLocalGame: 19 of 21 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x237710	0x209250	CZGameState::RemoteGameCreationCallback: zNetRegisterGame registers it in the creation slot on both sides	apache-proto-check-g9	2026-12-14
0x237820	0x2092b0	CZGameState::RemoteGamePostUpdateCallback: missed pair; zNetRegisterGame registers it in the post-update slot on both sides and it sits between the creation and update callbacks as in SOCOM 1; SOCOM 1's was empty, SOCOM 2's sets the "Respawn" valve through 0x2201f0	apache-proto-check-g9	2026-12-14
0x2378c0	0x2092c0	CZGameState::RemoteGameUpdateCallback: 1 of 2 SOCOM 1 call places agree; 18 of 18 paired calls common	apache-proto-check-g9	2026-12-14
0x2382e0	0x209ae0	CZGrenadeState::UpdateLocalGrenade: 4 of 5 SOCOM 1 call places agree; 2 of 3 paired calls common	apache-proto-check-g9	2026-12-14
0x238560	0x209d30	CZGrenadeState::RemoteGrenadeUpdateCallback: zNetRegisterGrenade registers it in the update slot on both sides	apache-proto-check-g9	2026-12-14
0x238670	0x209dd0	CZGrenadeState::RemoteGrenadeCreationCallback: zNetRegisterGrenade registers it in the creation slot	apache-proto-check-g9	2026-12-14
0x238810	0x209f70	CZBombState::UninitBomb: 2 of 2 SOCOM 1 call places agree; 2 of 3 paired calls common	apache-proto-check-g9	2026-12-14
0x238920	0x20a070	CZBombState::InitBomb: 1 of 1 SOCOM 1 call places agree; 7 of 11 paired calls common	apache-proto-check-g9	2026-12-14
0x238ad0	0x20a2c0	CZBombState::ChangeBombState: 2 of 2 SOCOM 1 call places agree; 16 of 16 paired calls common	apache-proto-check-g9	2026-12-14
0x238f60	0x20a700	CZBombState::UpdateLocalBomb: 3 of 4 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g9	2026-12-14
0x239240	0x20a980	CZBombState::RemoteBombPostUpdateCallback: 1 of 2 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g9	2026-12-14
0x2392e0	0x20aa10	CZBombState::RemoteBombUpdateCallback: 1 of 2 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g9	2026-12-14
0x239420	0x20ab20	CZBombState::RemoteBombCreationCallback: zNetRegisterBomb registers it in the creation slot	apache-proto-check-g9	2026-12-14
0x239670	new	creates the local "BlatherObject" net object and fills it from the UI variables MPLOCALSOP1-5 and MPTAUNTMSG1-5; caller CreateLocalPersona	apache-proto-check-g9	2026-12-14
0x2398c0	new	"BlatherState" remote-object callback (zNetGetObject), registered by 0x239980	apache-proto-check-g9	2026-12-14
0x2398f0	new	"BlatherState" remote-object callback, registered by 0x239980	apache-proto-check-g9	2026-12-14
0x239920	new	"BlatherState" remote-object callback, registered by 0x239980	apache-proto-check-g9	2026-12-14
0x239950	new	"BlatherState" remote-object callback, registered by 0x239980	apache-proto-check-g9	2026-12-14
0x239980	new	registers the "BlatherState" net object with the four callbacks 0x2398c0..0x239950; caller DMERegister	apache-proto-check-g9	2026-12-14
0x239a00	0x20ad70	CZPersonaState::ClearPersonaList: missed pair; ftsNetworkGameUninit calls it at its place; the persona list became a 24-slot table and it resets every slot (index -1, pointer 0), as fts_net_persona's static initialiser 0x54af60 does	apache-proto-check-g9	2026-12-14
0x239a70	new	callers UISetMenuState, CreateLocalPersona, CLoadState::Init, 0x31bd30, 0x4ee170; ftsGetPlayer and the valve test 0x446080	apache-proto-check-g9	2026-12-14
0x239b90	new	sets byte +0x3f of the local client's persona slot; callers UISetMenuState and RemoteGameCreationCallback; the tool's unsure pair with PermitAllVoice is wrong	apache-proto-check-g9	2026-12-14
0x239c00	new	caller 0x4e53c0	apache-proto-check-g9	2026-12-14
0x239c70	new	spectator vote helper on the persona table; caller the Spec Vote handler 0x231870	apache-proto-check-g9	2026-12-14
0x239d20	new	spectator vote helper on the persona table; caller the Spec Vote handler 0x231870	apache-proto-check-g9	2026-12-14
0x239d80	new	spectator vote helper; caller the Spec Vote handler 0x231870	apache-proto-check-g9	2026-12-14
0x239dd0	new	valve flag test through 0x446080	apache-proto-check-g9	2026-12-14
0x239e00	new	player team query; caller RefreshTeamValves	apache-proto-check-g9	2026-12-14
0x239eb0	new	global team test (word gp-0x65fc against 0x40000001 or 0x80000100, chosen by the flag gp-0x66b4); called where SOCOM 1 called CZNetGame::OnSealTeam	apache-proto-check-g9	2026-12-14
0x239ee0	new	player team query; caller RefreshTeamValves	apache-proto-check-g9	2026-12-14
0x239fc0	new	global team test for the other team; called where SOCOM 1 called CZNetGame::OnSealTeam	apache-proto-check-g9	2026-12-14
0x239ff0	new	player team query; caller RefreshTeamValves	apache-proto-check-g9	2026-12-14
0x23a0d0	new	team mask for GameSignalPacketHandler	apache-proto-check-g9	2026-12-14
0x23a0f0	new	team mask for GameSignalPacketHandler	apache-proto-check-g9	2026-12-14
0x23a110	new	team-word compare; caller 0x220130	apache-proto-check-g9	2026-12-14
0x23a140	0x1f6070	CZNetGame::NetworkTeam: its four SOCOM 1 callers (GameSignalPacketHandler, NetSendE3Index, E3IndexPacketHandler, CreateLocalPersona) call it; MakeCallbacks as before	apache-proto-check-g9	2026-12-14
0x23a300	0x1f5960	CZNetGame::SetE3Index: missed pair; `sw a0,-0x6600(gp)`; NetSendE3Index calls it at its place, E3IndexPacketHandler and GameSignalPacketHandler too (3 of 4 SOCOM 1 callers); the tool's pairs (0x23a300 with compressed_pair::second, SetE3Index with 0x4398d0, a lobby byte getter) are wrong	apache-proto-check-g9	2026-12-14
0x23a310	new	caller 0x4e53c0	apache-proto-check-g9	2026-12-14
0x23a360	0x20ae80	CZPersonaState::IsVotedOut: 1 of 2 SOCOM 1 call places agree; 1 of 5 paired calls common	apache-proto-check-g9	2026-12-14
0x23a710	0x20b2c0	CZPersonaState::SetVotedAgainst: VoterPacketHandler calls it at its place	apache-proto-check-g9	2026-12-14
0x23a770	new	persona table accessor; callers 0x4eda50, 0x4edc70, 0x4edcf0	apache-proto-check-g9	2026-12-14
0x23a7c0	new	persona table accessor; callers 0x4eda50, 0x4edc70	apache-proto-check-g9	2026-12-14
0x23a810	new	persona table accessor; caller VoterPacketHandler (just before SetVotedAgainst)	apache-proto-check-g9	2026-12-14
0x23a860	0x20b380	CZPersonaState::GetPersonaName: missed pair; RemoteSealCreationCallback calls it at both of SOCOM 1's places; returns the name (+10) of persona slot i in the 24-slot table	apache-proto-check-g9	2026-12-14
0x23a8b0	new	persona table accessor; callers SetStatLbUiVar, 0x4e56d0, 0x4e9e20	apache-proto-check-g9	2026-12-14
0x23a900	new	returns string i of a second set of five 46-byte strings in a body's persona entry (+230 + i*46; the taunt messages, guess); callers PlayRemoteMsg and 0x4ee270; the tool's unsure pair with NumVotesAgainst is wrong	apache-proto-check-g9	2026-12-14
0x23a9d0	0x20b430	CZPersonaState::GetSOUPString: PlayRemoteMsg calls it at its place; returns string i (i < 5) of the body's persona entry as SOCOM 1's returned one of five strings; the tool's unsure pair with GetPersonaName is wrong	apache-proto-check-g9	2026-12-14
0x23aa90	0x20b560	CZPersonaState::CheckStateSwitch: 2 of 2 SOCOM 1 call places agree; 15 of 15 paired calls common	apache-proto-check-g9	2026-12-14
0x23adc0	0x20b830	CZPersonaState::AllReadyToPlay: the only caller CLoadState::Tick calls it in the paired block	apache-proto-check-g9	2026-12-14
0x23ae60	0x20b8f0	CZPersonaState::AllReadyToLoad: 1 of 1 SOCOM 1 call places agree; 1 of 5 paired calls common	apache-proto-check-g9	2026-12-14
0x23b030	0x20ba30	CZPersonaState::RequestTeamSwitch: 2 of 2 SOCOM 1 call places agree; 5 of 7 paired calls common	apache-proto-check-g9	2026-12-14
0x23b1b0	0x20bb70	CZPersonaState::UpdateTeamNumsEx: 1 of 1 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g9	2026-12-14
0x23b260	0x20bbf0	CZPersonaState::UpdateTeamNums: 2 of 4 SOCOM 1 call places agree; 0 of 4 paired calls common	apache-proto-check-g9	2026-12-14
0x23b450	0x20bce0	CZPersonaState::FindNextTerrIndexEx: zRemoteClientConnectsCallback calls it; it calls FindNextTerrIndex as before	apache-proto-check-g9	2026-12-14
0x23b530	0x20bdb0	CZPersonaState::FindNextTerrIndex: 3 of 3 SOCOM 1 call places agree; 0 of 4 paired calls common	apache-proto-check-g9	2026-12-14
0x23b660	0x20bf00	CZPersonaState::FindNextSealIndexEx: zRemoteClientConnectsCallback calls it; it calls FindNextSealIndex as before	apache-proto-check-g9	2026-12-14
0x23b740	0x20bfd0	CZPersonaState::FindNextSealIndex: its three SOCOM 1 callers (RequestTeamSwitch, FindNextSealIndexEx, RemotePersonaCreationCallback) call it	apache-proto-check-g9	2026-12-14
0x23b870	new	builds the Names message (three sprintf/strlen) and sends it with 0x231750; caller zRemoteClientConnectsCallback	apache-proto-check-g9	2026-12-14
0x23bb10	new	reads a Names message into CRdrEditor nodes; caller the Names handler 0x231830	apache-proto-check-g9	2026-12-14
0x23bd00	0x20c120	CZPersonaState::UpdatePersonaLists: 3 of 5 SOCOM 1 call places agree; 19 of 23 paired calls common	apache-proto-check-g9	2026-12-14
0x23bfc0	0x20c300	CZPersonaState::UpdateLocalPersona: 13 of 15 SOCOM 1 call places agree; 13 of 19 paired calls common	apache-proto-check-g9	2026-12-14
0x23c220	0x20c760	CZPersonaState::CreateLocalPersona: 3 of 3 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g9	2026-12-14
0x23c3f0	0x20c8b0	CZPersonaState::RemotePersonaDeletionCallback: zNetRegisterPersona registers it in the deletion slot on both sides	apache-proto-check-g9	2026-12-14
0x23c4a0	0x20c9a0	CZPersonaState::RemotePersonaUpdateCallback: zNetRegisterPersona registers it in the update slot	apache-proto-check-g9	2026-12-14
0x23c4d0	0x20ca90	CZPersonaState::RemotePersonaCreationCallback: zNetRegisterPersona registers it in the creation slot	apache-proto-check-g9	2026-12-14
0x23c6a0	0x20ccb0	CZPersonaState::zNetRegisterPersona: 1 of 1 SOCOM 1 call places agree; 1 of 15 paired calls common	apache-proto-check-g9	2026-12-14
0x23c890	0x20d220	CCtrlrConfigs::ApplyConfig: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x23c910	0x20d2a0	CCtrlrConfigs::SetButtonState: the one CCtrlrConfigs function that calls CPad::SetButtonState, as before; its SOCOM 1 caller OrdersMenu::HandlePad is gone	apache-proto-check-g9	2026-12-14
0x23c960	0x20d2e0	CCtrlrConfigs::SelectConfig: 6 of 6 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g9	2026-12-14
0x23ca60	0x20d3c0	CCtrlrConfigs::Init: 1 of 1 SOCOM 1 call places agree; 32 of 32 paired calls common	apache-proto-check-g9	2026-12-14
0x23d1a0	new	caller CCtrlrConfigs::Init	apache-proto-check-g9	2026-12-14
0x23d1e0	new	string clear (`sb zero,0(a0)`, returns a0); caller Init	apache-proto-check-g9	2026-12-14
0x23d1f0	new	string clear (equal bytes to 0x23d1e0); caller Init	apache-proto-check-g9	2026-12-14
0x23d200	0x20dc20	basic_string::assign(const char*): Init calls it at the first of SOCOM 1's places; length then the inner assign as before (now 0x18c8d0 / 0x18ca30)	apache-proto-check-g9	2026-12-14
0x23d260	0x20dc70	CCtrlrConfigs::GetStrafeStickPos: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x23d320	new	caller GetStrafeStickPos	apache-proto-check-g9	2026-12-14
0x23d360	0x20de80	CCtrlrConfigs::ReadButtonSlot: equal bytes (`lb v0,0(a0)`), between the stick readers as in SOCOM 1; its caller is now GetStrafeStickPos	apache-proto-check-g9	2026-12-14
0x23d370	0x20dd50	CCtrlrConfigs::GetRotateStickPosDilated: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x23d3b0	0x20dda0	CCtrlrConfigs::GetPitchStickPosDilated: 3 of 3 SOCOM 1 call places agree; 0 of 2 paired calls common	apache-proto-check-g9	2026-12-14
0x23d440	0x20dea0	CCtrlrConfigs::GetFwdBackStickPos: 1 of 1 SOCOM 1 call places agree; 0 of 2 paired calls common	apache-proto-check-g9	2026-12-14
0x23d4f0	0x20dfa0	CCtrlrConfigs::GetFireButtonPressure: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x23d570	0x20e040	CCtrlrConfigs::IsJumpAndActionShared: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x23d590	0x20e060	CCtrlrConfigs::GetBtnPressure: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x23d5d0	new	callers 0x2cd830 and 0x4bc970	apache-proto-check-g9	2026-12-14
0x23d5f0	new	caller 0x2cd830	apache-proto-check-g9	2026-12-14
0x23d620	new	CPad::GetDoubleClick wrapper; caller 0x2d0040	apache-proto-check-g9	2026-12-14
0x23d670	0x20e0a0	CCtrlrConfigs::GetButtonState: 7 of 14 SOCOM 1 call places agree	apache-proto-check-g9	2026-12-14
0x23d6b0	new	caller GetStrafeStickPos	apache-proto-check-g9	2026-12-14
0x23d740	new	on-screen keyboard text input (character rows "1234567890." and others); caller 0x4bb3e0	apache-proto-check-g9	2026-12-14
0x23d9a0	0x20e0d0	vector destructor (fts_controller's unnamed pointer vector): fts_controller's static initialiser registers it for the same object, the one CCtrlrConfigs::Init fills	apache-proto-check-g9	2026-12-14
0x23da10	0x20e160	CMissionObjectiveCamList::Reset: 1 of 1 SOCOM 1 call places agree; 3 of 5 paired calls common	apache-proto-check-g9	2026-12-14
0x23dad0	0x20e240	CMissionObjectiveCamList::ClearValves: 1 of 1 SOCOM 1 call places agree; 0 of 2 paired calls common	apache-proto-check-g9	2026-12-14
0x23dbd0	0x20e370	CMissionObjectiveCam::Set: 1 of 1 SOCOM 1 call places agree; 7 of 14 paired calls common	apache-proto-check-g9	2026-12-14
0x23dcc0	new	CMissionObjectiveCam member teardown out of line (four frees with "fts_objectivecam.cpp", the vector<int> clear and destructor); callers Set and ~CMissionObjectiveCam	apache-proto-check-g9	2026-12-14
0x23de00	new	per-type vector helper at the place of SOCOM 1's vector_pod<unsigned> calls; callers 0x23dcc0 and Headset::Flush	apache-proto-check-g9	2026-12-14
0x23de40	new	per-type vector clear (`sw zero,4(a0)`); callers 0x23dcc0 and Headset::Flush	apache-proto-check-g9	2026-12-14
0x23de50	new	per-type empty vector constructor; callers 0x23dcc0 and Headset::Flush	apache-proto-check-g9	2026-12-14
0x23df90	0x20e710	CMissionObjectiveCam::~CMissionObjectiveCam: its callers LoadObjectiveCams and Close agree; ~CMissionCam and delete as before, the member teardown moved into 0x23dcc0	apache-proto-check-g9	2026-12-14
0x23e030	0x20e830	CMissionObjectiveCam::CMissionObjectiveCam: 1 of 1 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g9	2026-12-14
0x23e140	0x20e990	CMissionCam::Set: 2 of 2 SOCOM 1 call places agree; 9 of 12 paired calls common	apache-proto-check-g9	2026-12-14
0x23e350	0x20eb90	CMissionCam::~CMissionCam: all four SOCOM 1 callers agree; three frees with "fts_missioncam.cpp" as before	apache-proto-check-g9	2026-12-14
0x2ad730	0x200680	CSealCtrl::GetAiNetState: vtable slot +0x6c in all four CSealCtrl vtables, `lw v0,0x110(a0)`, the field SetAiNetState writes; corrects the committed exact pair with 0x1b2f50 (an AI-map accessor of +0xe4)	apache-proto-check-g9	2026-12-14
0x2cdc70	0x203b50	CPnt3D::Cross: sampled; same body (sceVu0OuterProduct, Normalize); PerturbAimVector and CheckDIShoot call it; it now sits in zSeal's range	apache-proto-check-g9	2026-12-14
0x54a9c0	0x481fe0	__sinit_fts_mission.cpp: registers the same destructors; 16 of 17 paired calls common	apache-proto-check-g9	2026-12-14
0x54ab80	0x482190	__sinit_fts_player.cpp: the same registrations (CSTable, ~CSpawners)	apache-proto-check-g9	2026-12-14
0x54ac80	new	static initialiser of the C2DMessage_Q file (an array constructed with 0x22f980)	apache-proto-check-g9	2026-12-14
0x54ade0	0x4823b0	__sinit_fts_net_seal.cpp: the same registrations (CSTable, ~CRemoteGuyList)	apache-proto-check-g9	2026-12-14
0x54af60	0x4824f0	__sinit_fts_net_persona.cpp: missed pair; CSTable then the 24-slot persona table reset where SOCOM 1 built and registered the list<int>; the table's users are persona functions (IsVotedOut, SetVotedAgainst, AllReadyToPlay)	apache-proto-check-g9	2026-12-14
0x54b010	0x482560	__sinit_fts_controller.cpp: missed pair; registers the vector destructor 0x23d9a0 for the object CCtrlrConfigs::Init fills, as SOCOM 1's registers 0x20e0d0; no CSTable on either side	apache-proto-check-g9	2026-12-14
0x54b050	0x4825b0	__sinit_fts_objectivecam.cpp: CSTable only, the first initialiser after fts_controller's; in file order fts_objectivecam's code follows fts_controller's; the tool's unsure pair with net_persona is wrong	apache-proto-check-g9	2026-12-14
0x54b0a0	0x4825f0	__sinit_fts_missioncam.cpp: CSTable only, the second after fts_controller's; corrects the committed pair with fts_controller's (0.757)	apache-proto-check-g9	2026-12-14
0x54b0f0	new	static initialiser of the first new file after fts_missioncam: CSTable and a vector used by the new code at 0x23e460; registers 0x23f190	apache-proto-check-g9	2026-12-14
0x54b180	new	static initialiser of a new file after fts_missioncam: registers 0x23fc00 for the object at 0x58da70 (users 0x1f0840, 0x226160, 0x4321c0, CLoadState::Tick)	apache-proto-check-g9	2026-12-14
0x54b1e0	new	static initialiser of a new file after fts_missioncam (CSTable plus two float sums); corrects the committed pair with fts_objectivecam's (0.732)	apache-proto-check-g9	2026-12-14
0x54b250	new	static initialiser of a new file after fts_missioncam (CSTable only, the last before game_main's); corrects the committed pair with fts_missioncam's (0.909)	apache-proto-check-g9	2026-12-14
removed	0x1f3f20	compressed_pair_imp<allocator<SObjectiveCam_Anchor>>::first: inlined; none of its 4 paired callers (Close, ReOpen_Unload1, insert, reserve) calls anything at its place	apache-proto-check-g9	2026-12-14
removed	0x1f5790	CZNetGame::OnSealTeam (team mask at +0xa0 & 0x40000001): at its places in ChatPacketHandler and CLoadState::Tick SOCOM 2 calls the new global team tests 0x239eb0 / 0x239fc0 (word gp-0x65fc compared with 0x40000001 or 0x80000100)	apache-proto-check-g9	2026-12-14
removed	0x1f58b0	CNetClock::Tick: its only caller CMission::Tick has no call at its place; zNetGetTime is not called there any more	apache-proto-check-g9	2026-12-14
removed	0x1f7fa0	__vector_deleter<CLadderData>::data: inlined (no call at its place in CreateLadderTable)	apache-proto-check-g9	2026-12-14
removed	0x1f7fb0	__vector_imp<CLadderData>::size: inlined (no call at its place in CreateLadderTable)	apache-proto-check-g9	2026-12-14
removed	0x1f82c0	__vector_deleter<CLadderData> constructor: inlined (no call at its place in CreateLadderTable)	apache-proto-check-g9	2026-12-14
removed	0x1f8e80	__vector_deleter<SObjectiveCam_Anchor>::alloc: inlined into TickObjectives	apache-proto-check-g9	2026-12-14
removed	0x1f8e90	__vector_deleter<SObjectiveCam_Anchor>::data: inlined into TickObjectives	apache-proto-check-g9	2026-12-14
removed	0x1f8ea0	compressed_pair_imp<allocator<SObjectiveCam_Anchor>>::second: inlined into TickObjectives	apache-proto-check-g9	2026-12-14
removed	0x1f9710	CMission::InitAiParams: no call at its place in the CMission constructor (inlined)	apache-proto-check-g9	2026-12-14
removed	0x1fadc0	FilterNavPointString: inlined into CreateCompassNavPoints (its tolower call sits at its place)	apache-proto-check-g9	2026-12-14
removed	0x1fd9f0	compressed_pair swap (SObjectiveCam_Anchor vector): inlined into insert and reserve	apache-proto-check-g9	2026-12-14
removed	0x1fe200	compressed_pair_imp<allocator<CLadderData>>::first: inlined into insert<CLadderData>	apache-proto-check-g9	2026-12-14
removed	0x1fe210	compressed_pair swap (CLadderData vector): inlined into insert<CLadderData>	apache-proto-check-g9	2026-12-14
removed	0x1fe320	~__vector_deleter<CLadderData>: inlined into ~__vector_imp<CLadderData> 0x229ad0	apache-proto-check-g9	2026-12-14
removed	0x1fe590	~__vector_imp<UIVarMixin*>: inlined into ~CUIVariable 0x229d60, erase and clear<CUIVariable>	apache-proto-check-g9	2026-12-14
removed	0x1fe760	compressed_pair_imp<allocator<CUIVariable>>::first: inlined into insert<CUIVariable>	apache-proto-check-g9	2026-12-14
removed	0x1fe770	__vector_deleter<CUIVariable> constructor: inlined into fts_mission's static initialiser (no call at its place)	apache-proto-check-g9	2026-12-14
removed	0x1fe920	__vector_imp<UIVarMixin*>::operator=: erase now calls vector_pod's operator= 0x1c6ff0 at its place; inlined into insert	apache-proto-check-g9	2026-12-14
removed	0x1fee20	compressed_pair swap (CUIVariable vector): inlined into insert<CUIVariable>	apache-proto-check-g9	2026-12-14
removed	0x1fee40	compile_assert<1>::operator=: inlined (insert<CUIVariable> and CMesh::Clone)	apache-proto-check-g9	2026-12-14
removed	0x1ff0c0	CMission::DecrementTeamValves: CZSealBody::OnDeath has no call at its place	apache-proto-check-g9	2026-12-14
removed	0x1ff4e0	__list_deleter<CSpawners::spawn_map>::tail: inlined into RefreshTeamValves	apache-proto-check-g9	2026-12-14
removed	0x1ff9b0	AI_PARAMS::operator=: inlined into LoadVehicle (no call at its place)	apache-proto-check-g9	2026-12-14
removed	0x1ffe90	compressed_pair::second (spawn_map list allocator): inlined into LoadVehicles and ~CSpawners	apache-proto-check-g9	2026-12-14
removed	0x200920	compressed_pair::first (spawn_map list): inlined into insert	apache-proto-check-g9	2026-12-14
removed	0x200930	compressed_pair::second (spawn_map list): inlined into insert	apache-proto-check-g9	2026-12-14
removed	0x200940	compressed_pair constructor (spawn_map list): inlined into insert	apache-proto-check-g9	2026-12-14
removed	0x200a90	__list_deleter<unsigned> iterator constructor: inlined into ~CSpawners	apache-proto-check-g9	2026-12-14
removed	0x200aa0	__list_deleter<unsigned> iterator constructor (const): inlined into ~CSpawners	apache-proto-check-g9	2026-12-14
removed	0x200ab0	__list_deleter<unsigned>::tail: inlined into ~CSpawners	apache-proto-check-g9	2026-12-14
removed	0x200f80	CNodeAction::IsReady: inline now; the tool's unsure pair 0x2e4230 is wrong (`addiu v0,a0,1008`, callers OnCommand, AllowCommand, HandleFireWeapon, DoRangeText), left to zSeal	apache-proto-check-g9	2026-12-14
removed	0x200fa0	CNodeAction::GetVUIString: its only caller OrdersMenu::SetupTuples is gone	apache-proto-check-g9	2026-12-14
removed	0x2010d0	CNodeAction::GetUIString(string&): its callers OrdersMenu::SetupCommandDisplay and GetVUIString are gone	apache-proto-check-g9	2026-12-14
removed	0x201250	CNodeAction::~CNodeAction: inlined into Close (CValve::Destroy at its place)	apache-proto-check-g9	2026-12-14
removed	0x201c50	CValve::Set: inlined (Reset and InitAiBrain call MakeCallbacks directly)	apache-proto-check-g9	2026-12-14
removed	0x201e30	CNodeAction::GetActionType: inlined into Open	apache-proto-check-g9	2026-12-14
removed	0x204570	DMEinit: its zNetInitEx work runs in the network thread (0x391640 / 0x3916f0, zNetwork range) that UIInitNetwork starts; the tool's unsure pair 0x3915d0 (the thread stop, "zNetDme.cpp") is wrong and is left to zNetwork	apache-proto-check-g9	2026-12-14
removed	0x205830	ReadyPacketHandler: no Ready message is registered ("Reject" sits there and only adds a message line)	apache-proto-check-g9	2026-12-14
removed	0x205e10	DMENetInitPacketHandler: no longer registered	apache-proto-check-g9	2026-12-14
removed	0x208a60	compressed_pair::swap (remote guy vector): inlined into insert and reserve	apache-proto-check-g9	2026-12-14
removed	0x208d20	compressed_pair::first (remote guy vector): inlined into reserve	apache-proto-check-g9	2026-12-14
removed	0x208da0	vector constructor (remote guy vector): inlined into fts_net_seal's static initialiser	apache-proto-check-g9	2026-12-14
removed	0x20adc0	CZPersonaState::PermitAllVoice: zDoClientLeavesCallback no longer calls it; 0x3935a0 (zNetwork range) sits in that block	apache-proto-check-g9	2026-12-14
removed	0x20ae70	compressed_pair::second (persona list allocator): the list is gone; no call at any of its 15 places	apache-proto-check-g9	2026-12-14
removed	0x20b080	__list_deleter<int>::tail (persona list): the list is gone	apache-proto-check-g9	2026-12-14
removed	0x20b090	CZPersonaState::NumVotesAgainst: inlined in VoterPacketHandler and IsVotedOut (no call at its places)	apache-proto-check-g9	2026-12-14
removed	0x20b140	CZPersonaState::GetVote: its callers (OrdersMenu) are gone	apache-proto-check-g9	2026-12-14
removed	0x20b200	CZPersonaState::SetVote: SendVoteMessage no longer calls it	apache-proto-check-g9	2026-12-14
removed	0x20ced0	__list_deleter<int>::erase (persona list): the list is gone	apache-proto-check-g9	2026-12-14
removed	0x20cf80	__list_deleter<int>::erase, the other overload: the list is gone	apache-proto-check-g9	2026-12-14
removed	0x20d000	__list_deleter<int>::insert: the list is gone	apache-proto-check-g9	2026-12-14
removed	0x20d140	compressed_pair::first (persona list): the list is gone	apache-proto-check-g9	2026-12-14
removed	0x20d150	compressed_pair::second (persona list node allocator): the list is gone	apache-proto-check-g9	2026-12-14
removed	0x20d160	compressed_pair constructor (persona list): the list is gone	apache-proto-check-g9	2026-12-14
removed	0x20d170	__list_deleter<int> constructor: fts_net_persona's static initialiser no longer builds the list	apache-proto-check-g9	2026-12-14
removed	0x20d190	list<int>::~list: fts_net_persona's static initialiser no longer registers it	apache-proto-check-g9	2026-12-14
removed	0x20db00	CCtrlrConfigs::ReadBtnName: inlined into Init (its strcasecmp chain sits at its place)	apache-proto-check-g9	2026-12-14
removed	0x20de70	CPad::GetButtonState: inlined into GetPitchStickPosDilated and GetFwdBackStickPos	apache-proto-check-g9	2026-12-14
removed	0x20de90	CCtrlrConfigs::GetButtonSlot: inlined into GetPitchStickPosDilated and GetFwdBackStickPos	apache-proto-check-g9	2026-12-14
removed	0x20e580	~__vector_imp<int>: inlined into ~vector<int> 0x23dd90 and 0x23dcc0	apache-proto-check-g9	2026-12-14
```

## New and removed

- **Really new (114, among them 11 SOCOM 2 sides of wrong pairs).**
  - Mission: the message ring 0x21d8b0..0x21daf0, career stats 0x21d660 / 0x21d870, NVG_NOISE
    0x226cc0 / 0x226b80, the game-type test 0x21ff30, 0x220130, the Respawn valve 0x2201f0, ladder
    box helpers 0x222380 / 0x2223b0, 0x223eb0, 0x22b4f0.
  - Library and split-out code (see What changed), the `CUIVariable` virtual and thunks.
  - `CSealCtrl`'s new virtuals 0x22c3e0, 0x22c400, 0x22c420, 0x22c440.
  - fts_action: EXECUTE_ACTION 0x22c950 / 0x22c980 / 0x22c9f0, 0x22ce60, 0x22cf70, 0x22cfa0,
    0x22d2a0, the action lookup by name 0x22d450.
  - fts_remote: the new messages' handlers and senders, 0x22fcd0, 0x22fd30, 0x22ff20, 0x230530,
    0x2328d0, 0x232ac0, 0x232bd0.
  - Net objects: 0x2370e0 (team switch), 0x237130, BlatherState 0x239670..0x239980, 0x239a70,
    0x239b90, the team helpers 0x239c00..0x23a110, the persona table accessors 0x23a310,
    0x23a770..0x23a8b0, 0x23a900, 0x23b870, 0x23bb10.
  - Controller: 0x23d1a0, 0x23d320, 0x23d5d0, 0x23d5f0, 0x23d620, 0x23d6b0, the on-screen keyboard
    input 0x23d740.
  - Static initialisers 0x54ac80, 0x54b0f0, 0x54b180, 0x54b1e0, 0x54b250.
- **Really removed (61, among them 11 SOCOM 1 sides of wrong pairs).**
  - Library helpers, inlined (compressed_pair, list and vector helpers, `compile_assert`).
  - The persona `list<int>` and its helpers (0x20ced0..0x20d190, 0x20b080, 0x20ae70).
  - Game code inlined or no longer called (see What changed), the OrdersMenu-only functions
    `GetVUIString`, `GetUIString(string&)`, `GetVote`, and `SetVote`, `PermitAllVoice`,
    `OnSealTeam`, `CNetClock::Tick`, `DMEinit`, `ReadyPacketHandler`, `DMENetInitPacketHandler`.

## Still unsure

- **The camera files' static initialisers** (0x54b050, 0x54b0a0 against 0x54b1e0, 0x54b250). All
  four CSTable-only bodies look alike; the verdict rests on file order (code and initialisers in the
  same order, as for every other file of the module) and on 0x54b1e0's extra float sums.
- **0x239b90 / `PermitAllVoice` 0x20adc0.** Settled as new and removed: 0x239b90 sets a byte of the
  local player's persona slot, and `PermitAllVoice` called `CZNetVoice::ServerPermit` for every
  persona. At its place in `zDoClientLeavesCallback` SOCOM 2 calls 0x3935a0, which the zNetwork
  note settles as the radio channel-status sender; the voice permit may have moved there.
- **`FindNextTerrIndex` / `FindNextSealIndex`** and their `Ex` forms are symmetric; the pairs rest
  on the call chain and address order, not on the bodies.
- **Single-evidence pairs**: `basic_string::assign` 0x23d200 (one call place), `ReadButtonSlot`
  0x23d360 (equal one-instruction body, its place among the stick readers), `SetButtonState`
  0x23c910 (the only `CCtrlrConfigs` caller of `CPad::SetButtonState`).
- **Guessed meanings**: 0x21d870 (career stats reset), 0x21daf0 (the ring getter), 0x21ff30 (a
  bomb-game test), 0x2223b0 (a second box builder), 0x23a900 (the taunt strings).
- **Placement for stage 4**:
  - BlatherState (0x239670..0x239980) sits between fts_net_bomb's last function and
    `ClearPersonaList`. No file-name string; the five-string sets it fills are read by persona code.
  - The team helpers 0x239c00..0x23a110, with `NetworkTeam` and `SetE3Index`, sit inside the persona
    range; there is no static initialiser for an extra file between fts_net_persona's and
    fts_controller's.
  - EXECUTE_ACTION (0x22c950..0x22c9f0) belongs to fts_action.cpp by its calloc string.

## Findings outside these lists

- **zAnim**: 0x221f30 is `CLadderList::GetLadderByIndex` (its three SOCOM 1 callers call it,
  similarity 0.821), not `AnimSet::BaseAnim` 0x2d9580.
- **zAI**: 0x1b2f50 (`lw v0,0xe4(a0)`, callers in the A* and AI map code) is not `GetAiNetState`.
- **zSeal**:
  - 0x2ad730 is `CSealCtrl::GetAiNetState` (settled here).
  - 0x2e4230 (`addiu v0,a0,1008`; callers `OnCommand`, `AllowCommand`, `HandleFireWeapon`,
    `DoRangeText`) is not `CNodeAction::IsReady`.
  - `CPnt3D::Cross` moved into zSeal's range (0x2cdc70, settled here).
- **zNetwork**:
  - 0x3915d0 stops the network thread ("zNetDme.cpp"); it is not `DMEinit`.
  - `DMEinit`'s work runs in the thread 0x391640 / 0x3916f0, started by `UIInitNetwork`.
  - 0x3924a0 now calls `zRemoteDelayedAction` and 0x3935a0 sits at `PermitAllVoice`'s place
    (both settled in the zNetwork note); 0x230530 calls 0x391eb0.
- **Online lobby**: 0x4398d0 (`lb v0,-0x5cdc(gp)`) is a byte getter, not `SetE3Index`.
- **Files after fts_missioncam**: the code 0x23e460..0x2400a0 and its four static initialisers
  (settled here as new) belong to new files ("TurretObject", "PlatformState", "NumMultiMissions",
  "fts_msgEditor.cpp"). The code is not in this list.
- **Earlier settled rows**: check-g4's rows 0x224650, 0x2246b0, 0x2246f0, 0x224700 (new) agree with
  this check, as do the zNode note's per-type copies 0x224620 and 0x23de40.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 46 (5 in the list) | 44 | 2 (0x1b2f50, 0x229fd0) |
| deviating | 270 (185 `below-line`, 15 sampled) | 261 | 9 (0x21dae0, 0x2244a0, 0x228600, 0x228610, 0x23a300, 0x4398d0, 0x54b0a0, 0x54b1e0, 0x54b250) |
| unsure | 20 | 8 | 12 (0x229ac0, 0x229b50, 0x229d60, 0x22fd30, 0x232a70, 0x233170, 0x239b90, 0x23a900, 0x23a9d0, 0x2e4230, 0x3915d0, 0x54b050) |
| new | 117 (75, plus 42 unplaced rows the list placed here) | 107 | 10 missed pairs |
| removed | 58 | 50 | 8 missed pairs |

The missed pairs: `CNodeAction`'s constructor, `SendGameSignalMessage`,
`ActionAnimPacketHandler`, `NetSendActionAnim`, `RemoteGamePostUpdateCallback`,
`ClearPersonaList`, `GetPersonaName`, `GetSOUPString`, `GetLadderByIndex`,
`clear<CLadderData>`, `~__vector_deleter<SObjectiveCam_Anchor>`, and the static initialisers of
fts_net_persona and fts_controller.

- Sample: 15 sampled rows, all confirmed.
- Cross-check: all 336 pairs of the module were compared by call places, calls and vtable slots:
  182 agree, 15 agree in part, 107 share calls only, 32 have no evidence of that kind. The pairs
  without call-place evidence were settled by registrations (messages, zAnim commands, net-object
  callback slots, static initialisers), by the message id a sender uses, or by their bodies. Four
  committed pairs are wrong (0x1b2f50 and the three static initialisers); each had only position or
  equal-bytes evidence.
- What the tool missed most:
  - functions whose evidence is a registration: messages and initialisers were inserted between
    old ones, and the tool paired by position;
  - code whose data changed shape (the persona list became a table), so neither bytes nor calls
    match;
  - tiny accessors and library helpers, paired crosswise.
