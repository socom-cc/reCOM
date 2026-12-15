# Stage 2: the game module zNetwork (2026-12-14)

List `gamez/zNetwork`, unsplit (list a), made with
`python tools/release/compare.py --lane apache-proto --lists gamez/zNetwork` (sheet with
`--sheet gamez/zNetwork --list a`) at HEAD b1d42dab. The pairing is the lane's map
(`compare.py --lane apache-proto`, see `comparison-start.md`). Checked by `apache-proto-check-g10`,
who did not write the tool. Rows as the map has them:

| module | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| zNetwork | 12 | 93 (59 `below-line`) | 58 | 239 | 144 | 525 uncertain (24 of them new rows without an owner, placed in the list), 15 sampled of 93 |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g10/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- call lists were compared through the map, with SOCOM 2's DME lock wrappers resolved to their
  bodies. For removed functions, every paired caller's two call lists were aligned to see what
  SOCOM 2 calls at SOCOM 1's call place;
- the code addresses a function loads were aligned in order: the LOBBY_STATE handler table
  (SOCOM 1 `Open`, SOCOM 2 0x43cfa0), the Medius callbacks of each request, and the static
  initialisers' registered (object, destructor) pairs;
- small functions were compared instruction by instruction; strings and Medius callback labels
  (the first argument of 0x442d20) name most callbacks.

Ghidra was not needed. Every committed pair of the module was cross-checked, not only the sample.

## What changed between SOCOM 1 and SOCOM 2

- **Lobby start-up.**
  - There is no network init thread. `Open` (0x430310) runs `AuxInitNetwork`'s steps itself:
    `zNetInitEx`, `MediusVersionClient`, `MediusSetDefaultConnectInfo`, `KM_GetServerKey`, the
    connect through 0x44fda0 with `cbConnect` (0x430710), the state pushes and `Tick`.
  - `MediusInitializeBare` moved to 0x44fe70. Its three callbacks are `cbChatMessage` (0x443a00),
    `cbBuddyGetPermission` (0x44ff10) and `cbErrorMessage` (0x44fed0).
  - The state-handler table is filled out of line: 0x43cfa0 makes 32 calls of the setter 0x4300f0.
    The handlers pair one to one by table slot, including the four empty ones (0x43e190..0x43e1c0).
  - The UI variable block of `Open` and `LobbyReadyToConnectStateHandler` is out of line (0x42fa50).
    Its new variables are MEDIUS_CLAN_MESSAGES, LADDER_LEADERS, CLAN_LADDER_LEADERS and
    CLAN_LADDER_RANKING.
  - `LobbyActiveStateHandler` (0x43e040) moved its player-info request out (0x449010).
  - States are pushed through 0x43f5c0, with 10 callers.
- **One file became several.** SOCOM 1's `__sinit_zNetMedius.cpp` registered every lobby object.
  SOCOM 2 has four static initialisers:
  - 0x54ff30: the lobby and its state deque;
  - 0x54ff70: the room DB;
  - 0x54ffb0: the four clan DBs;
  - 0x5500a0: the four ladder DBs.

  `~BriefingRoom` (0x434900) passes the file name "lobby_roomlist.cpp" to `_free`, where SOCOM 1
  passed "zNetMedius.cpp".
- **Rooms and games.**
  - `mp_rooms.rdr`, persistent games and room clones are gone (`Parse`, `PersistentGame`,
    `BriefingRoomClone`, `cbChannelInfo`).
  - The game list makes no more per-game info or security requests. The random join goes from
    `cbGetRandomGameList` (0x447e20) straight to `DoJoinRandomGame` (0x447fc0).
  - `FindRoom` (0x4344b0) and `FindGame` (0x4345b0) are now called out of line at 19 and 11
    places. Game and room lists sort by a column (0x434ae0, 0x435190).
  - Two new GAME_INFO_DETAILS builders: 0x4321c0 and 0x432660.
- **Clan and ladder.**
  - Clan messages: get all, send, modify and delete (0x4360c0..0x4367a0).
  - A clan ladder: list, leaders, ranking and totals (0x43a480..0x43aec0, 0x43c330).
  - The member list request 0x497540 replaces the per-member ladder and info requests.
  - The ladder gets leaders, ranking and totals requests.
  - `GetLadderRanking` is called from the ladder UI, no longer from the multiplayer exit screen.
  - Each record list has its own clear and DB destructor.
- **Chat.** `SendChat` (0x4432b0) looks the player up first (MediusFindPlayer, callback 0x443460).
  The chat line is added by a helper (0x443e30), where SOCOM 1 did it inline.
- **Voice.** `CZNetVoice` and the PTT library are gone. SOCOM 2 has a radio/voice system:
  - DME application messages "Radio" and "Channel Status" (0x394f20);
  - a USB headset through lgAud (0x394c10, "headset_controller");
  - record and receive loops (0x3946f0, 0x394560);
  - codec wrappers 0x3950e0..0x395530 over a library at 0x4a8000..0x4b0000.

  Five of the tool's `unsure` rows paired these wrappers with lobby functions.
- **DME.**
  - A network.rdr reader (0x392f10) and DME malloc/free callbacks.
  - A peer-to-peer host (0x391eb0).
  - Delayed-action and message queues emptied by `zNetUpdate` (0x3924a0, 0x3925d0).
  - Per-client flag accessors (0x393300, 0x393330). `zNetGetClient` and `GetDMEJoinedCount` are
    gone.
- **Template code.**
  - `deque<LOBBY_STATE>` has new internals (0x430b00..0x431e50). Only `push_back`, `pop_front`,
    `tear_down`, the constructor and the `cdeque` constructor pair.
  - There are three `std::sort` instances: ladder 0x43bdc0, clan members 0x439a10, clan ladder
    0x43c330. SOCOM 1 had one.
  - Vectors are released by swap helpers (0x42fdb0..0x430030), where SOCOM 1 had per-type vector
    destructors.

## The 0.70 line

The deviating pairs of the module, every one checked (call places, calls, handler table slots,
loaded callbacks, registrations):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 8 | 8 | 0 |
| 0.30 to 0.50 | 9 | 9 | 0 |
| 0.50 to 0.70 | 42 | 41 | 1 (0x449010 at 0.638, the player-info request split out of `LobbyActiveStateHandler`, paired with the handler) |
| 0.70 and above, sampled | 3 | 3 | 0 |
| 0.70 and above, all (cross-check) | 34 | 34 | 0 |

The 12 exact pairs are right. `IsTeamGame` (0x439a00) is kept on identical code, but SOCOM 2's
`UIIsTeamGame` calls the new 0x447bd0 instead, and its three SOCOM 2 callers are new places. No
member shift was found above the line. The `zNetGet*` accessor run pairs in order once
`zNetGetTime` is placed (see below).

Low similarity says little here. The callbacks that are pure pointer sites score 0.000 and are
right. The one wrong deviating pair is split-out code that took its caller's name.

The tool's errors gather outside the deviating class:

- `unsure`: 58 rows, 14 wrong (24 %):
  - four voice codec wrappers and the codec free callback;
  - 0x31f8e0, which is CSealUnit code;
  - 0x393170, 0x393220 (CZBroadcastSchedule's constructor) and 0x393270 (`~CZNetwork`), paired
    with vector destructors;
  - `FindRoom`, paired with `remove_if`;
  - the clan member sort instance;
  - the chat line helper;
  - two vector constructors.
- `new` and `removed`: 68 new and 72 removed rows of the list are pair sides. 67 missed pairs
  join a removed row to a new row (63) or to a SOCOM 2 row outside the list (4); 11 more are the
  real partners of wrong pairs. They are found by:
  - handler table slots;
  - callbacks loaded at the same request;
  - destructors registered by the static initialisers;
  - call places;
  - template instances and their callers.

## Checked rows

Every uncertain row of the list has its verdict and reason in [Settled pairs](#settled-pairs).
Confirmed pairs give:

- "k of m SOCOM 1 callers agree": the SOCOM 1 callers whose partners call the SOCOM 2 side;
- "c of n paired calls common": the calls both sides share through the map;
- or the strings, Medius label, handler table slot or loaded-callback place that decides it.

"Missed pair" marks a new or removed row that pairs with another row. A wrong pair is written as a
`new` line for its SOCOM 2 side, a `removed` line for its SOCOM 1 side, and the lines of the real
pairs.

The sampled deviating rows (15): 0x392070, 0x392310, 0x3926e0, 0x392b60, 0x436f00, 0x4374b0,
0x437e90, 0x4382c0, 0x438480, 0x43dea0, 0x43f230, 0x442c60, 0x4469a0 and 0x4471c0 are confirmed.
0x449010 is wrong (`LobbyActiveStateHandler` is 0x43e040, by handler table slot).

The block also settles five SOCOM 2 rows outside the list, because each one is the partner of a
SOCOM 1 row of this list:

- 0x392230 (`zNetGetTime`, see [Findings outside these lists](#findings-outside-these-lists));
- 0x444440 (`vector<MediusChatFwdMessage>::insert`);
- 0x44fed0 (`cbErrorMessage`);
- 0x44ff10 (`cbBuddyGetPermission`);
- 0x54ff30 (`__sinit_zNetMedius.cpp`).

The last four have no owner in the map.

## Settled pairs

```
release	prototype	basis	checker	date
0x31f8e0	new	returns the AI state (CSealCtrlAi::GetAiState) when its byte +0x30 is 17, else null; only caller CSealUnit::IssueCommand, so CSealUnit code, not zNetVoice; the tool's pair with CZNetVoice::Channel is wrong	apache-proto-check-g10	2026-12-14
0x391d00	new	wrapper (8 bytes) of the DME NetReleaseObjectPrivateOwnership wrapper; caller 0x23e550	apache-proto-check-g10	2026-12-14
0x391d10	new	wrapper (8 bytes) of the DME NetRequestObjectPrivateOwnership wrapper; caller 0x23e540	apache-proto-check-g10	2026-12-14
0x391d20	0x33c410	CZNetwork::zNetLeaveAndDisconnect: 1 of 1 SOCOM 1 callers agree; 2 of 2 paired calls common	apache-proto-check-g10	2026-12-14
0x391d60	0x33c470	CZNetwork::zNetJoin: 1 of 2 SOCOM 1 callers agree; 0 of 1 paired calls common	apache-proto-check-g10	2026-12-14
0x391e10	new	zNetJoin helper (only caller zNetJoin): reads MediusConnectionIndex and the connect block 0x5e8c40	apache-proto-check-g10	2026-12-14
0x391eb0	new	hosts a peer-to-peer DME session: NetSetDefaultHostPeerToPeerParams, SetConnectionInfo, NetHostPeerToPeer, then NetUpdate/NetGetConnectStatus polling; "PlayerGamePassword"; starts the voice threads 0x394990; caller 0x230530	apache-proto-check-g10	2026-12-14
0x392070	0x33c4f0	CZNetwork::zNetConnect: sampled; 1 of 1 SOCOM 1 callers agree; 4 of 7 paired calls common	apache-proto-check-g10	2026-12-14
0x392220	0x33c5c0	CZNetwork::zNetGetLocalTime: field +0xe0 became +0x104, as zNetGetTime +0xdc became +0x100 (0x392230); 4 of 5 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x392230	0x33c5d0	CZNetwork::zNetGetTime: missed pair; S2 calls 0x392230 at all 9 of SOCOM 1's call places of zNetGetTime; 8-byte getter of +0x100 beside zNetGetLocalTime (+0x104), as +0xdc beside +0xe0 in SOCOM 1; the map's exact pair with CZNetGame::GetE3ScoreTeam08 0x421190 (another module) is identical bytes only	apache-proto-check-g10	2026-12-14
0x392300	new	wrapper (8 bytes) of the DME NetSendObjectFullUpdate wrapper; caller 0x23e550	apache-proto-check-g10	2026-12-14
0x392310	0x33c6f0	CZNetwork::zNetGetObject: sampled; 29 of 41 SOCOM 1 callers agree; 1 of 1 paired calls common	apache-proto-check-g10	2026-12-14
0x392350	0x33c730	CZNetwork::zNetCreateObject: 5 of 6 SOCOM 1 callers agree; 3 of 3 paired calls common	apache-proto-check-g10	2026-12-14
0x392450	new	network shutdown: NetClose, 0x34ec70, CNetCnf::Close; callers UIUnInitNetwork, RecoverFromNetError, Bailout	apache-proto-check-g10	2026-12-14
0x3924a0	new	zNetUpdate helper: runs zRemoteDelayedAction over the delayed-action list, frees and erases each entry (_free 0x4fe630, "zNetDme.cpp")	apache-proto-check-g10	2026-12-14
0x392540	0x33c810	CZNetwork::AddToFixList: 2 of 2 SOCOM 1 callers agree; 2 of 3 paired calls common	apache-proto-check-g10	2026-12-14
0x3925d0	new	zNetUpdate helper: sends the queued application messages (NetSendApplicationMessage), frees and erases each entry ("zNetDme.cpp")	apache-proto-check-g10	2026-12-14
0x3926e0	0x33c910	CZNetwork::zNetUpdate: sampled; 1 of 1 SOCOM 1 callers agree; 8 of 19 paired calls common	apache-proto-check-g10	2026-12-14
0x392870	0x33cbd0	CZNetwork::zNetInitialize: SOCOM 1 caller zNetInitEx no longer calls it (S2 caller 0x1f2850); 0 of 1 SOCOM 1 callers agree; 6 of 6 paired calls common	apache-proto-check-g10	2026-12-14
0x392970	new	zNetInitialize helper: builds the server message line ("Server", or "[Server message too long]")	apache-proto-check-g10	2026-12-14
0x392ab0	0x33ccb0	CZNetwork::zNetInitEx: same sceInetName2Address/sceInetAddress2String path and globals; callers Open 0x430310 (AuxInitNetwork merged) and 0x44bc50; 0 of 1 SOCOM 1 callers agree; 3 of 8 paired calls common	apache-proto-check-g10	2026-12-14
0x392b60	0x33cda0	CZNetwork::zNetLoadIRX: sampled; SOCOM 1 caller zNetInitEx no longer calls it (S2 caller 0x3916f0); 0 of 1 SOCOM 1 callers agree; 23 of 25 paired calls common	apache-proto-check-g10	2026-12-14
0x392f10	new	reads network.rdr (medius_ip/port, muis_ip/port, server_ip/port, personal_id, connection_id, encryption enabled/disabled) and registers the DME malloc/free callbacks 0x393200/0x393210; caller 0x3916f0	apache-proto-check-g10	2026-12-14
0x393170	new	creates (a1 != 0) or deletes the 4316-byte object held at gp-0x5eec (constructor 0x394ff0) and stores the flag at +1; callers UIUnInitNetwork, RecoverFromNetError, Bailout, 0x1f2850, 0x44bc50; the tool's pair with ~vector<RoomGame*> is wrong	apache-proto-check-g10	2026-12-14
0x393200	new	DME malloc callback (calls 0x34e980); registered by 0x392f10	apache-proto-check-g10	2026-12-14
0x393210	new	DME free callback (calls 0x34eb20); registered by 0x392f10	apache-proto-check-g10	2026-12-14
0x393220	0x33d150	CZBroadcastSchedule::CZBroadcastSchedule: missed pair; only caller __sinit_fts_remote.cpp at SOCOM 1's place; stores a1, a2, the double argument (now float via dptofp) and a byte; the tool's pair with ~vector<ClanMemberItem*> is wrong	apache-proto-check-g10	2026-12-14
0x393270	0x33d170	CZNetwork::~CZNetwork: missed pair; the destructor __sinit_zNetDme.cpp registers on both sides; the tool's pair with ~vector<ClanInvitationItem*> is wrong	apache-proto-check-g10	2026-12-14
0x3932f0	new	returns field +0x24 != 11; callers 0x4ee120, 0x4f7060 (HUD)	apache-proto-check-g10	2026-12-14
0x393300	new	returns the per-client byte +0x10a4[i] for i in 0..23, else 1; callers 0x4edd60, 0x4eddc0	apache-proto-check-g10	2026-12-14
0x393330	new	stores the per-client byte +0x10a4[i] for i in 0..23; callers zRemoteClientConnectsCallback (where SOCOM 1 called zNetGetClient) and 0x4edd60	apache-proto-check-g10	2026-12-14
0x393350	new	voice codec control through the wrappers 0x3952d0, 0x395300, 0x395330, 0x395200, 0x395230, 0x395260, 0x395290; callers UISetMenuState, CLoadState::Init, CZPauseTest::HandleSelectionInput	apache-proto-check-g10	2026-12-14
0x393450	new	calls the codec wrapper 0x395330; caller UIChangeCharacterType	apache-proto-check-g10	2026-12-14
0x393490	new	sets byte +0x4a to a1 when field +0x24 is 11, else clears it; callers 0x1f9160, CZSealBody::OnDeath, CLoadState::Init, 0x4f3600, 0x4f3d70, 0x4f43e0	apache-proto-check-g10	2026-12-14
0x3934c0	new	updates the radio state halfword +4 of the object at +0x1074 and fires its valve callbacks; callers UICheckForcedLaunch, CZDynamicRadioBitmap::HudTick	apache-proto-check-g10	2026-12-14
0x393540	new	compares the radio slot entry (+0x70 + 8 * index) with zNetGetMyGameClientIndex; callers UICheckForcedLaunch, MapCompass::Tick and HUD code	apache-proto-check-g10	2026-12-14
0x3935a0	new	sends the radio channel-status application message (id 0x5d8de4) by zNetSendApplicationMessage; callers zDoClientLeavesCallback, CLoadState::Init	apache-proto-check-g10	2026-12-14
0x393690	new	handler of the "Radio" application message (registered by 0x394f20); answers with zNetSendApplicationMessage, timed by zNetGetTime	apache-proto-check-g10	2026-12-14
0x393900	new	handler of the "Channel Status" application message (registered by 0x394f20)	apache-proto-check-g10	2026-12-14
0x393990	new	voice tick (2520 bytes): headset enumeration (lgAudEnumHint, lgAudASync, lgAudClose, 0x394c10), push-to-talk recording start/stop, radio messages (0x393690, zNetSendApplicationMessage); caller 0x3946f0	apache-proto-check-g10	2026-12-14
0x394370	new	voice playback step (calls 0x394460); callers 0x393990, 0x394560	apache-proto-check-g10	2026-12-14
0x394460	new	voice playback write (lgAudStartPlayback, lgAudWrite); caller 0x394370	apache-proto-check-g10	2026-12-14
0x394560	new	voice receive loop: decodes packets (0x3953a0) and plays them (0x394370); started by 0x394990	apache-proto-check-g10	2026-12-14
0x3946f0	new	voice record loop: lgAudRead, encode (0x395450, 0x3950e0), lgAudSetRecordingVolume, the voice tick 0x393990; started by 0x394990	apache-proto-check-g10	2026-12-14
0x394990	new	starts the voice loops 0x3946f0 and 0x394560; callers 0x391eb0, zNetConnect	apache-proto-check-g10	2026-12-14
0x3949f0	new	adds the local client to the voice channel tables (0x5d8de4, 0x5d8cf0) through 0x47f5d0/0x47f360; caller 0x239a70	apache-proto-check-g10	2026-12-14
0x394ab0	new	as 0x3949f0 for a joined game; caller DMEJoinGameServer	apache-proto-check-g10	2026-12-14
0x394b60	new	voice shutdown: lgAudStopRecording, lgAudStopPlayback, lgAudClose, codec release 0x3954d0; caller DMEDisconnectFromGameServer	apache-proto-check-g10	2026-12-14
0x394c10	new	opens the USB headset (lgAudEnumerate, lgAudOpen) and sets playback/recording volume from the UI variable "headset_controller"	apache-proto-check-g10	2026-12-14
0x394d90	new	voice start for a game: valve "can_talk", codec create 0x395530, set-up 0x395120/0x395190, headset 0x394c10; caller DMEJoinGameServer	apache-proto-check-g10	2026-12-14
0x394f20	new	registers the radio application messages "Radio" (handler 0x393690) and "Channel Status" (handler 0x393900) through NetRegisterMessageStart/NetMessageField and 0x391cf0; caller DMERegister	apache-proto-check-g10	2026-12-14
0x394ff0	new	constructor of the 4316-byte object made by 0x393170 (word 0x50c140)	apache-proto-check-g10	2026-12-14
0x3950e0	new	voice codec wrapper (0x4ab680, 0x4ab860); caller the record loop 0x3946f0	apache-proto-check-g10	2026-12-14
0x395120	new	voice codec wrapper (0x4ab4b8, 0x4ab720, 0x4ab408, 0x4ab6d0); caller 0x394d90	apache-proto-check-g10	2026-12-14
0x395190	new	voice codec wrapper (0x4ab540, 0x4ab5e0, 0x4ab810, 0x4ab770); caller 0x394d90; the tool's pair with ~LadderItem is wrong	apache-proto-check-g10	2026-12-14
0x395200	new	voice codec wrapper (0x4a84f8); caller 0x393350; the tool's pair with NetInitThreadEntry is wrong	apache-proto-check-g10	2026-12-14
0x395230	new	voice codec wrapper (0x4a82c8); caller 0x393350	apache-proto-check-g10	2026-12-14
0x395260	new	voice codec wrapper (0x4a8458); caller 0x393350; the tool's pair with cbErrorMessage is wrong (that is 0x44fed0)	apache-proto-check-g10	2026-12-14
0x395290	new	voice codec wrapper (0x4a8318); caller 0x393350	apache-proto-check-g10	2026-12-14
0x3952d0	new	voice codec wrapper (0x4a83b8); callers 0x393350, 0x394b60	apache-proto-check-g10	2026-12-14
0x395300	new	voice codec wrapper (0x4a8368); caller 0x393350	apache-proto-check-g10	2026-12-14
0x395330	new	voice codec wrapper (0x4a81d8, 0x4a8228, 0x4a8278); callers 0x393350, 0x393450, 0x394d90; the tool's pair with ~vector_deleter<MediusChatFwdMessage> is wrong (that is 0x435790)	apache-proto-check-g10	2026-12-14
0x3953a0	new	voice decode (memcpy, 0x4ae828, memcpy, 0x4ae9b8); caller 0x394560	apache-proto-check-g10	2026-12-14
0x395450	new	voice encode (memcpy, 0x4a8548, memcpy); caller 0x3946f0	apache-proto-check-g10	2026-12-14
0x3954d0	new	codec release (0x4ae928, 0x4a86f0, five frees); caller 0x394b60	apache-proto-check-g10	2026-12-14
0x395530	new	codec create (0x4afc08, 0x4afc28, mallocs, 0x4ae728, 0x4ae890, 0x4a8650) with malloc/free callbacks 0x395670/0x395660; caller 0x394d90	apache-proto-check-g10	2026-12-14
0x395660	new	codec free callback (jumps to free); loaded by 0x395530; the tool's pair with CZNetVoice::Permit is wrong	apache-proto-check-g10	2026-12-14
0x420270	0x403e30	CNetCnf::GetInterfaceList: same sceInet calls; 1 of 1 SOCOM 1 callers agree; 5 of 5 paired calls common	apache-proto-check-g10	2026-12-14
0x4203b0	0x403f80	CNetCnf::PollStatus: 1 of 1 SOCOM 1 callers agree; 1 of 1 paired calls common	apache-proto-check-g10	2026-12-14
0x420500	0x404050	CNetCnf::InitFromCombo: 1 of 1 SOCOM 1 callers agree; 7 of 8 paired calls common	apache-proto-check-g10	2026-12-14
0x42f910	0x33d300	CZOnlineLobby::SyncGameClock: 1 of 1 SOCOM 1 callers agree; 3 of 3 paired calls common	apache-proto-check-g10	2026-12-14
0x42fa00	0x342280	CZOnlineLobby::UnInit: 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x42fa50	new	registers the lobby UI variables (GAMELISTVAR .. LADDER_RANKING plus MEDIUS_CLAN_MESSAGES, LADDER_LEADERS, CLAN_LADDER_LEADERS, CLAN_LADDER_RANKING) and gets the room list: the inline block of SOCOM 1's Open and LobbyReadyToConnectStateHandler	apache-proto-check-g10	2026-12-14
0x42fc80	0x342500	CZOnlineLobby::ReleaseUIResources: missed pair; callers UnInit, ~CZOnlineLobby, LobbyReadyToConnectStateHandler agree; clears the same lists in the same order (rooms, ladder x2, invitations, sent invitations, members, games), now through out-of-line clears	apache-proto-check-g10	2026-12-14
0x42fdb0	new	frees a vector's storage by swapping it with an empty one (SOCOM 1 did this inline in ReleaseUIResources); caller ReleaseUIResources 0x42fc80, after the clear of the game list	apache-proto-check-g10	2026-12-14
0x42fe30	new	frees a vector's storage by swapping it with an empty one (SOCOM 1 did this inline in ReleaseUIResources); caller ReleaseUIResources 0x42fc80, after the clear of the clan members	apache-proto-check-g10	2026-12-14
0x42feb0	new	frees a vector's storage by swapping it with an empty one (SOCOM 1 did this inline in ReleaseUIResources); caller ReleaseUIResources 0x42fc80, after the clear of the sent clan invitations	apache-proto-check-g10	2026-12-14
0x42ff30	new	frees a vector's storage by swapping it with an empty one (SOCOM 1 did this inline in ReleaseUIResources); caller ReleaseUIResources 0x42fc80, after the clear of the received clan invitations	apache-proto-check-g10	2026-12-14
0x42ffb0	new	frees a vector's storage by swapping it with an empty one (SOCOM 1 did this inline in ReleaseUIResources); caller ReleaseUIResources 0x42fc80, after the clear of the two clan ladder lists	apache-proto-check-g10	2026-12-14
0x430030	new	frees a vector's storage by swapping it with an empty one (SOCOM 1 did this inline in ReleaseUIResources); caller ReleaseUIResources 0x42fc80, after the clear of the two ladder lists	apache-proto-check-g10	2026-12-14
0x4300b0	0x33c7d0	CZNetwork::zNetClose: 2 of 3 SOCOM 1 callers agree; 0 of 2 paired calls common	apache-proto-check-g10	2026-12-14
0x4300f0	new	calls entry a1 of the LOBBY_STATE handler table with a2 (null-checked); called 32 times by 0x43cfa0	apache-proto-check-g10	2026-12-14
0x430130	0x342e10	CZOnlineLobby::Tick: 2 of 2 SOCOM 1 callers agree; 4 of 5 paired calls common	apache-proto-check-g10	2026-12-14
0x430310	0x342fc0	CZOnlineLobby::Open: missed pair; strings "Description Not Set", "zname_a", "zpass_a", pop_front, the handler table (0x43cfa0) and UI variables (0x42fa50); also runs AuxInitNetwork's steps (no init thread); caller 0x1f2360	apache-proto-check-g10	2026-12-14
0x430710	0x344150	cbConnect: missed pair; the connect callback loaded just before the MediusConnect call (through 0x44fda0) in Open, as in AuxInitNetwork; pushes a lobby state	apache-proto-check-g10	2026-12-14
0x430900	0x34b290	CZOnlineLobby::~CZOnlineLobby: registered by the static initialiser 0x54ff30 as SOCOM 1 registered it; 1 of 2 paired calls common	apache-proto-check-g10	2026-12-14
0x4309e0	new	static-init sequence for the lobby's LOBBY_STATE deque: cdeque constructor (0x431040), deque constructor 0x430a80, tear_down 0x431c80, inline in SOCOM 1's __sinit_zNetMedius.cpp; caller 0x54ff30	apache-proto-check-g10	2026-12-14
0x430a80	0x34caa0	deque<LOBBY_STATE> constructor: missed pair; second call of the static-init sequence (cdeque constructor, deque constructor, tear_down) that SOCOM 1 ran inline in __sinit_zNetMedius.cpp and SOCOM 2 runs in 0x4309e0; reaches "deque::construction length error" through 0x430b00/0x431340	apache-proto-check-g10	2026-12-14
0x430b00	new	deque<LOBBY_STATE> template code (new shape): construction step calling 0x431340; caller 0x430a80	apache-proto-check-g10	2026-12-14
0x430bb0	new	deque<LOBBY_STATE> template code (new shape) (calls 0x431b40); caller 0x430a80	apache-proto-check-g10	2026-12-14
0x430c10	new	deque<LOBBY_STATE> template code (new shape) (calls 0x431b40); caller 0x430a80	apache-proto-check-g10	2026-12-14
0x430c70	new	deque<LOBBY_STATE> template code (new shape) (0x431020, 0x431000, 0x430d50, 0x430ce0); caller 0x430a80	apache-proto-check-g10	2026-12-14
0x430ce0	new	deque<LOBBY_STATE> template code (new shape): frees two buffers; caller 0x430c70	apache-proto-check-g10	2026-12-14
0x430d50	new	deque<LOBBY_STATE> template code (new shape) (0x430ff0, 0x430d90); caller 0x430c70	apache-proto-check-g10	2026-12-14
0x430d90	new	deque<LOBBY_STATE> template code (new shape) (0x2411e0, 0x278e30, 0x242470, 0x430f80, 0x430ee0, 0x430e10); caller 0x430d50	apache-proto-check-g10	2026-12-14
0x430e10	new	deque<LOBBY_STATE> template code (new shape): reaches the cdeque construction 0x4310c0; caller 0x430d90	apache-proto-check-g10	2026-12-14
0x430ee0	new	deque<LOBBY_STATE> template code (new shape) (no calls); caller 0x430d90	apache-proto-check-g10	2026-12-14
0x430f80	new	deque<LOBBY_STATE> template code (new shape) (no calls); caller 0x430d90	apache-proto-check-g10	2026-12-14
0x430ff0	new	returns a0; caller 0x430d50 (deque<LOBBY_STATE> template code (new shape))	apache-proto-check-g10	2026-12-14
0x431000	new	zeroes four words (cdeque constructor shape); caller 0x430c70	apache-proto-check-g10	2026-12-14
0x431020	new	returns a0; caller 0x430c70 (deque<LOBBY_STATE> template code (new shape))	apache-proto-check-g10	2026-12-14
0x431030	new	returns a0; caller 0x430a80 (deque<LOBBY_STATE> template code (new shape))	apache-proto-check-g10	2026-12-14
0x431040	new	constructor wrapper calling 0x431070; caller 0x4309e0	apache-proto-check-g10	2026-12-14
0x431070	new	constructor: cdeque part 0x4310a0, then zeroes +0x10 and +0x14; caller 0x431040	apache-proto-check-g10	2026-12-14
0x4310a0	0x34f040	cdeque<const void*> constructor: missed pair; identical code (zeroes four words); reached from the static-init sequence (0x4309e0, 0x431040, 0x431070)	apache-proto-check-g10	2026-12-14
0x4310c0	new	cdeque<const void*> construction ("cdeque::construction length error", "Memory allocation failure"); caller 0x430e10	apache-proto-check-g10	2026-12-14
0x431340	new	deque construction ("deque::construction length error", "Memory allocation failure"); caller 0x430b00	apache-proto-check-g10	2026-12-14
0x4316c0	new	copies six words (deque iterator copy); caller 0x431340	apache-proto-check-g10	2026-12-14
0x431700	new	deque iterator inequality (field +0x10); caller 0x431340	apache-proto-check-g10	2026-12-14
0x431720	new	deque iterator step; caller 0x431340	apache-proto-check-g10	2026-12-14
0x431780	new	deque iterator step; caller 0x431340	apache-proto-check-g10	2026-12-14
0x4317e0	new	returns field +0x10 (deque iterator); caller 0x431340	apache-proto-check-g10	2026-12-14
0x4317f0	new	returns field +0x10 (deque iterator); caller 0x431340	apache-proto-check-g10	2026-12-14
0x431800	0x34c7c0	pop_front: callers Tick, Open 0x430310 and Init as in SOCOM 1; 2 of 2 SOCOM 1 callers agree; 1 of 2 paired calls common	apache-proto-check-g10	2026-12-14
0x4318b0	0x34c8a0	deque<LOBBY_STATE>::push_back: missed pair; "deque::push_back length error"; called by the same callbacks and state handlers (cbCreateRoom, cbJoinGame, cbSessionBegin, cbAccountLogin, ...)	apache-proto-check-g10	2026-12-14
0x431b40	new	deque<LOBBY_STATE> template code (new shape) (no calls); callers 0x430bb0, 0x430c10	apache-proto-check-g10	2026-12-14
0x431c80	0x34c610	deque<LOBBY_STATE>::tear_down: missed pair; called by ~CZOnlineLobby on both sides and third in the static-init sequence	apache-proto-check-g10	2026-12-14
0x431dc0	new	pop_front helper that frees a block (delete, 0x242730); caller pop_front 0x431800	apache-proto-check-g10	2026-12-14
0x431e50	new	deque<LOBBY_STATE> template code (new shape) (no calls); caller 0x431340	apache-proto-check-g10	2026-12-14
0x431f80	new	makes a RoomGame from a LAN game entry (0x431ff0) and copies its name; caller 0x4525d0	apache-proto-check-g10	2026-12-14
0x431ff0	new	RoomGame from a MediusGameListResponse (memset, operator= 0x4320b0, record copy 0x446d30, setter 0x4320a0); callers 0x431f80, cbGameList 0x432c70, cbGetRandomGameList 0x447e20	apache-proto-check-g10	2026-12-14
0x4320a0	new	stores a1 at +0x28 (RoomGame setter); callers 0x431ff0, cbGameList, 0x4525d0	apache-proto-check-g10	2026-12-14
0x4320b0	0x3422c0	MediusGameListResponse::operator=: assignment operator (no calls); callers cbGameList 0x432c70 and the RoomGame constructor 0x431ff0; 	apache-proto-check-g10	2026-12-14
0x4321c0	new	fills GAME_INFO_DETAILS for a listed game (game type MEDLEY..ESCORT, round count and time, friendly fire, respawn, weapon limits, "game_info_rank_restrictions"); caller 0x1f5250	apache-proto-check-g10	2026-12-14
0x432650	new	RoomGame virtual returning this+0x1a2 (its name); vtable words 0x5568b8, 0x5568c8, 0x5568d8	apache-proto-check-g10	2026-12-14
0x432660	new	fills GAME_INFO_DETAILS for the local game from the valves (mp_max_rounds, mp_max_round_time, mp_friendly_fire, mp_allow_respawn, EQlimit) and GetMissionSequence; caller 0x1f5250	apache-proto-check-g10	2026-12-14
0x432a60	0x341fa0	CZOnlineLobby::RefreshGameList: caller UIRefreshGameList; calls GetGameList; 1 of 1 SOCOM 1 callers agree; 1 of 2 paired calls common	apache-proto-check-g10	2026-12-14
0x432ab0	0x34a030	GetGameList: 1 of 1 SOCOM 1 callers agree; 9 of 15 paired calls common	apache-proto-check-g10	2026-12-14
0x432c70	0x34a490	cbGameList: missed pair; label "GameList Callback"; the callback GetGameList passes; makes RoomGames (operator= 0x4320b0) and calls UpdateGameListDisplay	apache-proto-check-g10	2026-12-14
0x432e50	0x34acc0	UpdateGameListDisplay: missed pair; called by cbGameList; CRdrEditor list with GamePassesFilters per game	apache-proto-check-g10	2026-12-14
0x433190	0x34b070	GamePassesFilters: callers UpdateGameListDisplay 0x432e50 and cbGetRandomGameList 0x447e20 (both missed pairs); calls the type filter 0x4332f0; 	apache-proto-check-g10	2026-12-14
0x4332f0	0x34b1b0	GamePassesTypeFilter: missed pair; the only callee of GamePassesFilters on both sides; now tests the filter valves	apache-proto-check-g10	2026-12-14
0x4334e0	new	RoomGame flag test (field +0x30 bit 1); callers JoinGame, 0x451ad0	apache-proto-check-g10	2026-12-14
0x4334f0	new	tests bit (a1 - 1) of RoomGame byte +0x1a1 (rank restriction); callers 0x447ab0, 0x447e20	apache-proto-check-g10	2026-12-14
0x433530	new	RoomGame flag test (field +0x30 bit 0); callers JoinGame, 0x451ad0	apache-proto-check-g10	2026-12-14
0x433540	new	player rank lookup over the room list (strcmp, 0x43ac80); caller 0x1f8860	apache-proto-check-g10	2026-12-14
0x433670	new	lookup by strcmp over the room list; caller the player info callback 0x43f7c0	apache-proto-check-g10	2026-12-14
0x433790	0x340060	CZOnlineLobby::RejoinRoom: callers UIDisconnectFromGameServer and UIConnectToGameServer; pushes a state (0x43f5c0); 2 of 2 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x4337e0	0x3400b0	CZOnlineLobby::JoinRoom: "RANDOM"; callers UIJoinMPRoom and DoJoinRandomGame 0x447fc0; 1 of 1 SOCOM 1 callers agree; 5 of 9 paired calls common	apache-proto-check-g10	2026-12-14
0x433a70	0x341d60	CZOnlineLobby::RefreshRoomList: caller UIRefreshRoomList; callback cbRoomList; 1 of 1 SOCOM 1 callers agree; 2 of 5 paired calls common	apache-proto-check-g10	2026-12-14
0x433b00	0x349620	GetRoomList: 2 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x433b60	0x3496b0	cbRoomList: label "RoomList"; callers RefreshRoomList and GetRoomList; calls the BriefingRoom constructor; 2 of 2 SOCOM 1 callers agree; 3 of 18 paired calls common	apache-proto-check-g10	2026-12-14
0x433d10	0x349ed0	UpdateRoomListDisplay: 2 of 2 SOCOM 1 callers agree; 13 of 18 paired calls common	apache-proto-check-g10	2026-12-14
0x433fd0	new	comparator of two objects by a virtual float (vtable +0x7c, slot 2); no direct callers	apache-proto-check-g10	2026-12-14
0x434030	new	virtual returning the float at +0x9c; vtable word 0x5568e8	apache-proto-check-g10	2026-12-14
0x434040	new	releases the room list: deletes the rooms (0x434170), clear 0x434140, swap 0x434100 with an empty vector 0x434150, its destructor 0x434090; caller ReleaseUIResources (its first step)	apache-proto-check-g10	2026-12-14
0x434090	0x342c40	vector<BriefingRoom*> destructor: missed pair; same vector destructor shape (operations 0.89); called by the room-list release 0x434040, ReleaseUIResources' first step	apache-proto-check-g10	2026-12-14
0x434100	new	swaps two three-word vectors; caller 0x434040	apache-proto-check-g10	2026-12-14
0x434140	new	clear(): stores a zero size; caller 0x434040	apache-proto-check-g10	2026-12-14
0x434150	new	zeroes a three-word vector; caller 0x434040	apache-proto-check-g10	2026-12-14
0x434170	new	deletes every BriefingRoom of the room list (0x434250 each); callers 0x434040 and ~BriefingRoomDB 0x436010	apache-proto-check-g10	2026-12-14
0x434250	new	calls ~BriefingRoom(this, 1) (0x434900); caller 0x434170	apache-proto-check-g10	2026-12-14
0x434270	0x342350	BriefingRoom::BriefingRoom: caller cbRoomList; 1 of 1 SOCOM 1 callers agree; 2 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x434340	new	BriefingRoom constructor helper (no calls); caller 0x434270	apache-proto-check-g10	2026-12-14
0x4343f0	0x343c10	__vector_deleter<MediusChatFwdMessage> constructor: identical code (zeroes three words) and, like it, also called from a static initialiser (0x550350); third vector constructor of the BriefingRoom constructor; the tool's pair with compressed_pair_imp<67> (stores a1) is wrong	apache-proto-check-g10	2026-12-14
0x434410	0x343c30	__vector_deleter<MediusLobbyWorldPlayerListResponse> constructor: identical code and also called from a static initialiser (0x550350); the tool's pair with compressed_pair_imp<81> (stores a1) is wrong	apache-proto-check-g10	2026-12-14
0x434430	new	zeroes a three-word vector: the first of the three vector constructors the BriefingRoom constructor calls; callers 0x434270, 0x452510, 0x550350	apache-proto-check-g10	2026-12-14
0x434450	new	room helper (no calls); caller DoJoinRandomGame 0x447fc0	apache-proto-check-g10	2026-12-14
0x4344b0	0x33fee0	BriefingRoomDB::FindRoom: missed pair; the same name loop (strcmp of the name at +56, was +72); 19 callers incl. cbFilterChat, cbChatMessage, the room player list and cbLobbyServerConnect (SOCOM 1 inlined most); the tool's pair with remove_if<RoomGame**> is wrong	apache-proto-check-g10	2026-12-14
0x434570	new	game-list sort pass (calls 0x434ae0); caller UpdateGameListDisplay 0x432e50	apache-proto-check-g10	2026-12-14
0x4345b0	0x3408e0	BriefingRoom::FindGame: missed pair; the same strcmp loop (operations 0.81); callers JoinGame, GameIsPasswordProtected, CreateGame and others (SOCOM 1 inlined most)	apache-proto-check-g10	2026-12-14
0x434670	new	erase(remove_if(..., delstale 0x434700)) on a room's game list; callers GetGameList, 0x4523b0	apache-proto-check-g10	2026-12-14
0x434700	0x34a3b0	BriefingRoom::delstale: missed pair; predicate (deletes the game) loaded by 0x434670, GetGameList's second remove_if	apache-proto-check-g10	2026-12-14
0x434740	new	erase(remove_if(..., deltrans 0x4347d0)) on a room's game list; callers GetGameList, 0x4523b0	apache-proto-check-g10	2026-12-14
0x4347d0	0x34a420	BriefingRoom::deltrans: missed pair; predicate loaded by 0x434740, GetGameList's first remove_if	apache-proto-check-g10	2026-12-14
0x434810	new	deletes every RoomGame of a room's game list; callers ReleaseUIResources, ~BriefingRoom 0x434900, JoinGame	apache-proto-check-g10	2026-12-14
0x4348f0	new	empty function; callers the BriefingRoom constructor, 0x452510, 0x550350	apache-proto-check-g10	2026-12-14
0x434900	0x342cb0	BriefingRoom::~BriefingRoom: missed pair; deletes the games, _free (0x4fe630) with the file name, the chat and player vectors (0x435790, 0x435720), delete; file name string now "lobby_roomlist.cpp" (was "zNetMedius.cpp")	apache-proto-check-g10	2026-12-14
0x4349f0	0x34b8d0	remove_if<RoomGame**>: missed pair; called by the two erase(remove_if) wrappers of GetGameList; calls remove_copy_if 0x435be0	apache-proto-check-g10	2026-12-14
0x434ae0	new	game-list sort by the chosen column (strcasecmp on names, 0x435e30, 0x435800); caller 0x434570	apache-proto-check-g10	2026-12-14
0x435190	new	room-list sort (0x435c90, 0x435a20); caller UpdateRoomListDisplay	apache-proto-check-g10	2026-12-14
0x435720	0x34d980	__vector_deleter<MediusLobbyWorldPlayerListResponse> destructor: missed pair; second vector destructor of ~BriefingRoom; also used by the room player list insert 0x441730	apache-proto-check-g10	2026-12-14
0x435790	0x34da30	__vector_deleter<MediusChatFwdMessage> destructor: missed pair; first vector destructor of ~BriefingRoom; same code (0.81); also used by the chat insert 0x444440	apache-proto-check-g10	2026-12-14
0x435800	new	game-list sort step (strcasecmp); caller 0x434ae0	apache-proto-check-g10	2026-12-14
0x435a20	new	room-list sort step (no calls); caller 0x435190	apache-proto-check-g10	2026-12-14
0x435be0	0x34e090	remove_copy_if<RoomGame**>: missed pair; called by remove_if 0x4349f0 (operations 0.71)	apache-proto-check-g10	2026-12-14
0x435c90	new	room-list sort step (no calls); caller 0x435190	apache-proto-check-g10	2026-12-14
0x435e30	new	game-list sort step (strcasecmp); caller 0x434ae0	apache-proto-check-g10	2026-12-14
0x435ff0	0x34d930	__vector_deleter<MediusLobbyWorldPlayerListResponse>::clear: missed pair; called by its destructor 0x435720 and the room player list request 0x440560 (RefreshRoomPlayerList's place); now just zeroes the size	apache-proto-check-g10	2026-12-14
0x436000	0x34daa0	__vector_deleter<MediusChatFwdMessage>::clear: missed pair; called by its destructor 0x435790; now just zeroes the size	apache-proto-check-g10	2026-12-14
0x436010	0x34ef70	BriefingRoomDB::~BriefingRoomDB: missed pair; destructor registered by the static initialiser 0x54ff70 for the room DB; deletes the rooms (0x434170)	apache-proto-check-g10	2026-12-14
0x436090	new	returns clan members + invitations < 16 (0x5e8fc4, 0x5e8fa4); caller 0x1f5ce0	apache-proto-check-g10	2026-12-14
0x4360b0	new	clan member lookup 0x439390 on the roster 0x5e8fc0; caller 0x1f4f20	apache-proto-check-g10	2026-12-14
0x4360c0	new	deletes a clan message (MediusDeleteClanMessage, callback 0x436130); caller 0x1f56c0	apache-proto-check-g10	2026-12-14
0x436130	new	callback of MediusDeleteClanMessage (label "DeleteClanMessage"); refreshes the messages 0x4363c0	apache-proto-check-g10	2026-12-14
0x436170	new	sends (MediusSendClanMessage, callback cbSendClanMessage) or edits (MediusModifyClanMessage, callback 0x436380) a clan message; "CLAN_MESSAGE_EMPTY", "CLAN_MESSAGE_ID_ERR"; caller 0x1f55e0	apache-proto-check-g10	2026-12-14
0x436380	new	callback of MediusModifyClanMessage (label "ModifyClanMessage"); refreshes the messages 0x4363c0	apache-proto-check-g10	2026-12-14
0x436440	new	callback of MediusGetAllClanMessages (label "GetLeaderMessages"): stores the messages (0x436660), fills the UI (0x4364b0)	apache-proto-check-g10	2026-12-14
0x4364b0	new	fills the "ClanLeaderMessages" UI variable ("Message %d:"); caller 0x436440	apache-proto-check-g10	2026-12-14
0x436660	new	adds a clan message record (new, vector insert); caller 0x436440	apache-proto-check-g10	2026-12-14
0x4367a0	new	deletes the clan message records; callers 0x4363c0 and the clan-message DB destructor 0x43a280	apache-proto-check-g10	2026-12-14
0x436880	0x33d880	CZOnlineLobby::IsLeaderOfClan: caller UIIsLeaderOfClan; 1 of 1 SOCOM 1 callers agree; 0 of 1 paired calls common	apache-proto-check-g10	2026-12-14
0x436980	0x33da10	cbDisbandClan: 1 of 1 SOCOM 1 callers agree; 8 of 11 paired calls common	apache-proto-check-g10	2026-12-14
0x436ab0	0x33dc10	CZOnlineLobby::GetClanRoster: caller UIGetClanRoster; 1 of 1 SOCOM 1 callers agree; 1 of 7 paired calls common	apache-proto-check-g10	2026-12-14
0x436b50	0x33dd20	cbGetClanMemberList: missed pair; the callback GetClanRoster passes; label "MemberListRequest"; adds the members (0x4394c0), calls UpdateClanMemberList	apache-proto-check-g10	2026-12-14
0x436bb0	0x33e250	UpdateClanMemberList: callers cbDisbandClan, GetClanRoster and cbGetClanMemberList 0x436b50; sorts the members; 1 of 1 SOCOM 1 callers agree; 15 of 27 paired calls common	apache-proto-check-g10	2026-12-14
0x436f00	0x33e3b0	CZOnlineLobby::GetInvitedPlayers: sampled; 1 of 1 SOCOM 1 callers agree; 3 of 7 paired calls common	apache-proto-check-g10	2026-12-14
0x436fb0	0x33e4b0	cbGetClanInvitationsSent: 1 of 3 SOCOM 1 callers agree; 11 of 17 paired calls common	apache-proto-check-g10	2026-12-14
0x4372d0	0x33e8b0	cbClanInviteRevokeHack: loaded as the callback at its SOCOM 1 place; 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x4372e0	0x33e8c0	cbAddPlayerToClan: missed pair; label "MediusAddPlayerToClan"; loaded by cbGetClanInvitationsSent as before	apache-proto-check-g10	2026-12-14
0x437300	0x33e8e0	CZOnlineLobby::RevokeInvite: 1 of 1 SOCOM 1 callers agree; 3 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x437480	0x33ea40	cbRevokePlayerInvitation: loaded as the callback at its SOCOM 1 place; 1 of 1 SOCOM 1 callers agree; 0 of 5 paired calls common	apache-proto-check-g10	2026-12-14
0x4374b0	0x33eb60	CZOnlineLobby::RemovePlayerFromClan: sampled; 1 of 1 SOCOM 1 callers agree; 3 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x4375d0	0x33ed00	cbRemovePlayerFromClan: strings "%s was dropped from the clan.", "MP_SUCCESS", "MP_PLAYER_NOT_FOUND"; 1 of 1 SOCOM 1 callers agree; 3 of 7 paired calls common	apache-proto-check-g10	2026-12-14
0x437770	0x33ef80	CZOnlineLobby::InvitePlayerToClan: 2 of 2 SOCOM 1 callers agree; 5 of 7 paired calls common	apache-proto-check-g10	2026-12-14
0x4379b0	0x33f230	cbInvitePlayerToClanGetID: 1 of 1 SOCOM 1 callers agree; 5 of 5 paired calls common	apache-proto-check-g10	2026-12-14
0x437ab0	0x33f300	cbInvitePlayerToClanInvitation: label "MediusInvitePlayerToClanInvitation", "MP_PLAYER_NOT_FOUND"; 1 of 1 SOCOM 1 callers agree; 0 of 5 paired calls common	apache-proto-check-g10	2026-12-14
0x437c90	0x33f580	cbCreateClan: strings "MP_CREATE_CLAN_SUCCESS", "MP_CREATE_CLAN_FAILURE", "Unaffiliated"; 1 of 1 SOCOM 1 callers agree; 3 of 11 paired calls common	apache-proto-check-g10	2026-12-14
0x437e90	0x33f680	CZOnlineLobby::UpdateClanStats: sampled; 1 of 1 SOCOM 1 callers agree; 7 of 7 paired calls common	apache-proto-check-g10	2026-12-14
0x437f90	0x33f760	cbUpdateClanStats: loaded as the callback at its SOCOM 1 place; 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x437fa0	new	clan ranking update: sorts the members (0x439a10), then the new 88-byte request 0x49bd80 (callback 0x4380e0); callers cbCreateClan, UpdateClanStats	apache-proto-check-g10	2026-12-14
0x4380e0	new	callback (label "MediusUpdateClanRanking") of 0x437fa0's request	apache-proto-check-g10	2026-12-14
0x4380f0	0x3402a0	CZOnlineLobby::OnCorrectClanTeam: caller UINotOnCorrectClanTeam; 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x4381c0	new	clears the global gp-0x5cd8; caller ReleaseUIResources	apache-proto-check-g10	2026-12-14
0x4381d0	0x345710	CZOnlineLobby::TransferLeadership: caller UITransferLeadership; MediusTransferClanLeadership, "MP_PLAYER_NOT_FOUND"; 1 of 1 SOCOM 1 callers agree; 4 of 5 paired calls common	apache-proto-check-g10	2026-12-14
0x4382c0	0x3458a0	cbTransferClanLeadership: sampled; loaded by TransferLeadership; 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x438330	0x345910	CZOnlineLobby::SendClanMessage: 1 of 1 SOCOM 1 callers agree; 2 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x438410	0x345a50	cbSendClanMessage: "Failed To Send Message. Error -> %s" with LookupMediusCallbackStatus; 0 of 1 SOCOM 1 callers agree; 2 of 6 paired calls common	apache-proto-check-g10	2026-12-14
0x438480	0x345b10	CZOnlineLobby::GetClanMessages: sampled; 1 of 1 SOCOM 1 callers agree; 4 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x438500	0x345b90	cbGetMyClanMessages: label "GetMyClanMessages"; callback of GetClanMessages; 1 of 3 SOCOM 1 callers agree; 8 of 12 paired calls common	apache-proto-check-g10	2026-12-14
0x438670	0x345e10	CZOnlineLobby::CheckClanInvitations: 2 of 3 SOCOM 1 callers agree; 13 of 17 paired calls common	apache-proto-check-g10	2026-12-14
0x438760	0x345f60	cbCheckMyClanInvitations: label "CheckMyClanInvitations", "MP_MEDIUS_HAS_INVITES"; 1 of 1 SOCOM 1 callers agree; 2 of 8 paired calls common	apache-proto-check-g10	2026-12-14
0x438810	0x346150	UpdateInvitations: 1 of 1 SOCOM 1 callers agree; 15 of 15 paired calls common	apache-proto-check-g10	2026-12-14
0x438a90	0x346390	cbRespondToClanInvitation: label "RespondToClanInvitation"; calls CheckClanInvitations; 2 of 2 SOCOM 1 callers agree; 1 of 1 paired calls common	apache-proto-check-g10	2026-12-14
0x438ac0	0x3463a0	CZOnlineLobby::GetClan: 1 of 1 SOCOM 1 callers agree; 5 of 5 paired calls common	apache-proto-check-g10	2026-12-14
0x438be0	0x3464a0	cbGetMyClans: 1 of 1 SOCOM 1 callers agree; 10 of 16 paired calls common	apache-proto-check-g10	2026-12-14
0x438ed0	0x349030	cbQuitClan: loaded as the callback at its SOCOM 1 place; 1 of 1 SOCOM 1 callers agree; 0 of 3 paired calls common	apache-proto-check-g10	2026-12-14
0x438f60	0x33e6a0	ClanInvitationItem::ClanInvitationItem: caller cbGetClanInvitationsSent; 1 of 1 SOCOM 1 callers agree; 2 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x439090	new	deletes the sent clan invitation records; callers ReleaseUIResources, GetInvitedPlayers, the DB destructor 0x43a380	apache-proto-check-g10	2026-12-14
0x439170	0x3460b0	InvitationItem::InvitationItem: caller cbCheckMyClanInvitations; 1 of 1 SOCOM 1 callers agree; 2 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x4392b0	new	deletes the received clan invitation records; callers ReleaseUIResources, CheckClanInvitations, the DB destructor 0x43a400	apache-proto-check-g10	2026-12-14
0x439390	new	clan member lookup by name (strcasecmp, atoi); callers 0x4360b0, IsLeaderOfClan, RemovePlayerFromClan, InvitePlayerToClan, TransferLeadership, 0x43f7c0 (SOCOM 1 inlined these loops)	apache-proto-check-g10	2026-12-14
0x4394c0	new	adds a clan member record (new, vector insert); caller cbGetClanMemberList 0x436b50	apache-proto-check-g10	2026-12-14
0x439670	new	deletes the clan member records; callers ReleaseUIResources, cbDisbandClan, GetClanRoster, cbGetMyClans, the DB destructor 0x43a300	apache-proto-check-g10	2026-12-14
0x439750	new	returns the team-game global gp-0x5ce0 == 0x5e8e1c; caller zNetConnect	apache-proto-check-g10	2026-12-14
0x439770	new	game-type helper reading 0x5e8e1c; caller CreateNewGameStateHandler 0x43d8b0	apache-proto-check-g10	2026-12-14
0x439820	new	clears the team-game globals gp-0x5ce0 and gp-0x5cdc; callers Open 0x430310, Init	apache-proto-check-g10	2026-12-14
0x439830	new	game-type test reading 0x5e8e1c; callers 0x447b50, cbGetRandomGameList	apache-proto-check-g10	2026-12-14
0x4398e0	new	game-type helper (no calls); callers CreateNewGameStateHandler, LobbyReadyToConnectStateHandler	apache-proto-check-g10	2026-12-14
0x439980	new	game-type helper (no calls); callers JoinGame, DoJoinRandomGame	apache-proto-check-g10	2026-12-14
0x439a00	0x340350	CZOnlineLobby::IsTeamGame: identical code (team-game global != 0); SOCOM 2 UIIsTeamGame calls new 0x447bd0 instead, the 3 SOCOM 2 callers are new places; 0 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x439a10	new	std::sort instance for the clan members (callers UpdateClanMemberList and the clan ranking 0x437fa0; steps 0x43a100, 0x439f80); SOCOM 1 sorted them with sort<LadderItem**>, which is 0x43bdc0; the tool's pair is wrong	apache-proto-check-g10	2026-12-14
0x439f80	new	sort step of 0x439a10 (__sort132 or __selection_sort shape)	apache-proto-check-g10	2026-12-14
0x43a100	new	sort step of 0x439a10 (__sort132 or __selection_sort shape)	apache-proto-check-g10	2026-12-14
0x43a280	new	destructor of the clan-message DB (0x4367a0, delete x2); registered by 0x54ffb0	apache-proto-check-g10	2026-12-14
0x43a300	0x34ec30	ClanMemberDB::~ClanMemberDB: missed pair; registered by 0x54ffb0; clears the member records (0x439670)	apache-proto-check-g10	2026-12-14
0x43a380	0x34ed00	ClanInvitationsDB::~ClanInvitationsDB: missed pair; registered by 0x54ffb0; clears the sent invitations (0x439090, GetInvitedPlayers' list)	apache-proto-check-g10	2026-12-14
0x43a400	0x34edd0	InvitationsDB::~InvitationsDB: missed pair; registered by 0x54ffb0; clears the received invitations (0x4392b0, CheckClanInvitations' list)	apache-proto-check-g10	2026-12-14
0x43a480	new	clan ladder list request ("ClanLadderList"; request 0x497420, callback 0x43a5f0); callers UIGetLadderInfo, 0x43aaf0	apache-proto-check-g10	2026-12-14
0x43a570	new	clan ladder leaders request ("ClanLadderLeaders"; request 0x497420, callback 0x43a5f0); caller UIGetLadderInfo	apache-proto-check-g10	2026-12-14
0x43a5f0	new	callback (label "GetClanLadderList") of the clan ladder requests: stores the records (0x43b8f0), fills the leaders (0x43a6b0) or the list (0x43a7e0)	apache-proto-check-g10	2026-12-14
0x43a6b0	new	fills the clan ladder leaders UI variable; caller 0x43a5f0	apache-proto-check-g10	2026-12-14
0x43a7e0	new	fills the clan ladder list UI variable (VALUE/COLOR nodes, "ON_LADDER_REFRESH"); caller 0x43a5f0	apache-proto-check-g10	2026-12-14
0x43aa30	new	clan ladder ranking and totals requests (0x4974b0 with callback 0x43aaf0, 0x49ba20 with callback 0x43aec0; "GetSurrounding", "ClanTotal"); callers UIGetLadderInfo, 0x1f5750	apache-proto-check-g10	2026-12-14
0x43aaf0	new	callback (label "GetClanLadderRanking") setting "ClanLadderRanking", then the surrounding list 0x43a480	apache-proto-check-g10	2026-12-14
0x43abe0	new	clan ladder helper (no calls); caller 0x43a7e0	apache-proto-check-g10	2026-12-14
0x43ac80	new	rank lookup from a ladder value (no calls); 9 callers incl. UpdateLocalPersona, UpdateClanMemberList, cbGetLadderPosition	apache-proto-check-g10	2026-12-14
0x43ad20	0x3447f0	CZOnlineLobby::GetLadderRanking: missed pair; its callback is labelled "GetLadderRanking"; ladder position request with the same "LadderRanking" result; caller now UIGetLadderInfo (was SetMpStatUiVars)	apache-proto-check-g10	2026-12-14
0x43ad80	0x344860	cbGetLadderRanking: missed pair; label "GetLadderRanking"; sets "LadderRanking" (and "LadderMedalOfMerit")	apache-proto-check-g10	2026-12-14
0x43aec0	new	callback (label "GetTotalRankings") setting "PlayerTotal" and "TotalClans"	apache-proto-check-g10	2026-12-14
0x43afc0	0x3448e0	CZOnlineLobby::GetLadderInfo: caller UIGetLadderInfo; same request shape, callback cbGetLadderPosition; 1 of 1 SOCOM 1 callers agree; 1 of 3 paired calls common	apache-proto-check-g10	2026-12-14
0x43b040	0x344970	cbGetLadderPosition: label "GetLadderPosition", "LadderRanking"; calls GetSurroundingLadderPosition 0x43b1a0 twice as before; 1 of 1 SOCOM 1 callers agree; 3 of 5 paired calls common	apache-proto-check-g10	2026-12-14
0x43b1a0	0x344a30	CZOnlineLobby::GetSurroundingLadderPosition: missed pair; called twice by cbGetLadderPosition as before; clears the ladder list and requests it (callback 0x43b290) plus the leaders (0x43b340)	apache-proto-check-g10	2026-12-14
0x43b290	0x344c40	cbGetLadderInfo: missed pair; label "GetLadderInfo"; adds the records and calls UpdateLadderRanking 0x43b5d0	apache-proto-check-g10	2026-12-14
0x43b340	new	ladder leaders request (request 0x49bc60, callback cbGetLadderTop10 0x43b3c0); callers UIGetLadderInfo, GetSurroundingLadderPosition, cbGetLadderInfo	apache-proto-check-g10	2026-12-14
0x43b3c0	0x344f80	cbGetLadderTop10: missed pair; label "GetLadderLeaders"; adds the records and calls UpdateLadderTop10 0x43b470	apache-proto-check-g10	2026-12-14
0x43b430	new	returns the clan ladder's current position 0x5e909c; caller UIGetLadderInfo	apache-proto-check-g10	2026-12-14
0x43b440	0x345400	CZOnlineLobby::GetLowestLadderPosition: missed pair; 12-byte getter of the ladder DB word after the current position (0x5e9010; SOCOM 1 0x52bb00)	apache-proto-check-g10	2026-12-14
0x43b450	new	returns the clan ladder's lowest position 0x5e90a0; caller UIGetLadderInfo	apache-proto-check-g10	2026-12-14
0x43b460	0x345410	CZOnlineLobby::GetCurrentLadderPosition: missed pair; 12-byte getter of the ladder DB word after the vector (0x5e900c; SOCOM 1 0x52bafc)	apache-proto-check-g10	2026-12-14
0x43b470	0x345420	UpdateLadderTop10: missed pair; called by cbGetLadderTop10; sorts (0x43bdc0) and fills the leaders list (3 string nodes per row as before; operations 0.73)	apache-proto-check-g10	2026-12-14
0x43b5d0	0x345540	UpdateLadderRanking: missed pair; called by cbGetLadderInfo; sorts and fills the ranking list with VALUE/COLOR nodes as before	apache-proto-check-g10	2026-12-14
0x43b8f0	new	adds a clan ladder record (new, vector insert); caller 0x43a5f0	apache-proto-check-g10	2026-12-14
0x43ba50	new	adds a ladder record (new; name "[%s]" with the clan tag); callers cbGetLadderInfo, cbGetLadderTop10	apache-proto-check-g10	2026-12-14
0x43bbd0	new	deletes the clan ladder records; callers ReleaseUIResources, 0x43a480, 0x43a570, the DB destructor 0x43cea0	apache-proto-check-g10	2026-12-14
0x43bcb0	new	deletes the ladder records (two basic_string members each: ~LadderItem inlined); callers ReleaseUIResources, GetSurroundingLadderPosition, 0x43b340, the DB destructor 0x43cf20	apache-proto-check-g10	2026-12-14
0x43bdc0	0x34b960	sort<LadderItem**, compare_ladder>: missed pair; called by UpdateLadderTop10 and UpdateLadderRanking, two of SOCOM 1's three callers (the third, UpdateClanMemberList, has its own instance 0x439a10); the tool paired 0x439a10	apache-proto-check-g10	2026-12-14
0x43c330	new	std::sort instance for the clan ladder records (callers 0x43a6b0, 0x43a7e0; steps 0x43cba0, 0x43ca20)	apache-proto-check-g10	2026-12-14
0x43c8a0	0x34daf0	__sort132<LadderItem**>: missed pair; second callee of sort<LadderItem**> 0x43bdc0 as in SOCOM 1	apache-proto-check-g10	2026-12-14
0x43ca20	new	sort step of 0x43c330	apache-proto-check-g10	2026-12-14
0x43cba0	new	sort step of 0x43c330	apache-proto-check-g10	2026-12-14
0x43cd20	0x34e2f0	__selection_sort<LadderItem**>: missed pair; first callee of sort<LadderItem**> 0x43bdc0 as in SOCOM 1	apache-proto-check-g10	2026-12-14
0x43cea0	new	destructor of the clan ladder DBs (0x43bbd0, delete x2); registered twice by 0x5500a0	apache-proto-check-g10	2026-12-14
0x43cf20	0x34eea0	LadderRankingDB::~LadderRankingDB: missed pair; registered by 0x5500a0 for both ladder lists; clears the LadderItem records (0x43bcb0)	apache-proto-check-g10	2026-12-14
0x43cfa0	new	fills the LOBBY_STATE handler table through 0x4300f0 (32 entries), inline in SOCOM 1's Open; caller Open 0x430310	apache-proto-check-g10	2026-12-14
0x43d280	0x346660	CreateRoomStateHandler: missed pair; handler table slot; MediusCreateChannel with callback cbCreateRoom	apache-proto-check-g10	2026-12-14
0x43d390	0x3467f0	cbCreateRoom: loaded by CreateRoomStateHandler 0x43d280; 4 of 5 paired calls common	apache-proto-check-g10	2026-12-14
0x43d500	0x3469e0	cbFindRoomByName: 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x43d5a0	0x346d20	JoinGameStateHandler: missed pair; handler table slot; MediusJoinGame with callback cbJoinGame, game password	apache-proto-check-g10	2026-12-14
0x43d8b0	0x346ff0	CreateNewGameStateHandler: missed pair; handler table slot; "PasswordValve", "testgame", "CreateClanAffiliation", MediusCreateGame with callback cbCreateGame	apache-proto-check-g10	2026-12-14
0x43dba0	0x347260	cbCreateGame: loaded by CreateNewGameStateHandler 0x43d8b0; 5 of 5 paired calls common	apache-proto-check-g10	2026-12-14
0x43dd10	0x3473c0	cbFindGameByName: label "FindGameByName"; caller cbCreateGame; 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x43dd90	0x346a70	JoinRoomStateHandler: handler table slot; 9 of 9 paired calls common	apache-proto-check-g10	2026-12-14
0x43dea0	0x346b60	cbJoinRoom: sampled; 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x43e040	0x347430	LobbyActiveStateHandler: missed pair; handler table slot; the same switch on the flag (0..4); its player-info request is split out as 0x449010; the tool paired 0x449010	apache-proto-check-g10	2026-12-14
0x43e110	0x3474d0	ConnectErrorStateHandler: handler table slot; 0 of 1 paired calls common	apache-proto-check-g10	2026-12-14
0x43e190	0x347550	CreateFailureStateHandler: missed pair; handler table slot; empty in both	apache-proto-check-g10	2026-12-14
0x43e1a0	0x347560	ConnectSuccessStateHandler: missed pair; handler table slot; empty in both	apache-proto-check-g10	2026-12-14
0x43e1b0	0x347570	LoginFailureStateHandler: missed pair; handler table slot; empty in both	apache-proto-check-g10	2026-12-14
0x43e1c0	0x347580	RegistrationFailureStateHandler: missed pair; handler table slot; empty in both	apache-proto-check-g10	2026-12-14
0x43e1d0	0x347590	EndSessionStateHandler: handler table slot; 3 of 6 paired calls common	apache-proto-check-g10	2026-12-14
0x43e2a0	0x347660	cbSessionEnd: label "SessionEnd"; caller EndSessionStateHandler; 1 of 1 SOCOM 1 callers agree; 0 of 1 paired calls common	apache-proto-check-g10	2026-12-14
0x43e320	0x3476c0	SessionBeginStateHandler: handler table slot; 5 of 5 paired calls common	apache-proto-check-g10	2026-12-14
0x43e400	0x3477e0	cbSessionBegin: label "SessionBegin"; caller SessionBeginStateHandler; 1 of 1 SOCOM 1 callers agree; 1 of 1 paired calls common	apache-proto-check-g10	2026-12-14
0x43e700	0x347a80	cbAccountLoginAfterRegister: label "AccountLoginAfterRegister"; caller cbAccountRegistration; 1 of 1 SOCOM 1 callers agree; 1 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x43e990	0x347d60	cbAccountLogin: 1 of 1 SOCOM 1 callers agree; 1 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x43ece0	0x348110	LobbyReadyToConnectStateHandler: missed pair; handler table slot; "mp_locked_game", "MP_MEDIUS_READY_TO_CONNECT", NetPing, MediusSendWorldReport, ReleaseUIResources	apache-proto-check-g10	2026-12-14
0x43f190	new	sets the mp_allow_respawn and mp_friendly_fire valves; caller 0x452040 (LAN game creation)	apache-proto-check-g10	2026-12-14
0x43f200	0x3488c0	cbDMENetPingCallback: missed pair; the same code (error 14 or the ping value into a gp global); loaded before NetPing in LobbyReadyToConnectStateHandler	apache-proto-check-g10	2026-12-14
0x43f230	0x3488f0	LobbyServerConnectStateHandler: sampled; handler table slot; 0 of 2 paired calls common	apache-proto-check-g10	2026-12-14
0x43f410	0x348b00	cbLobbyServerConnect: "MP_JOIN_ROOM"; caller LobbyServerConnectStateHandler; 1 of 1 SOCOM 1 callers agree; 8 of 15 paired calls common	apache-proto-check-g10	2026-12-14
0x43f5a0	0x348fa0	cbVersionServer: missed pair; identical empty callback loaded by SessionBeginStateHandler and cbLobbyServerConnect as before	apache-proto-check-g10	2026-12-14
0x43f5b0	0x348fb0	cbSetGameListFilter: loaded by cbLobbyServerConnect as the MediusSetGameListFilter callback; 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x43f5c0	new	pushes LOBBY_STATE a1 on the lobby's state deque (push_back 0x4318b0 on +100); 10 callers (Open, RejoinRoom, JoinRoom, JoinGame, CreateGame, Register, Logout, Login, ...) where SOCOM 1 called push_back	apache-proto-check-g10	2026-12-14
0x43f5f0	new	player info screen request (PLAYER_INFO_VAR1/2, PLAYER_INFO_DESCRIPTION, "Retrieving Player Info"; MediusGetPlayerInfo, callback 0x43f7c0); caller 0x1f5050	apache-proto-check-g10	2026-12-14
0x43f7c0	new	callback of 0x43f5f0: fills the player info screen (ladder position, score, games, rounds won/lost, hometown, kills, deaths, suicides, bombs planted, ...)	apache-proto-check-g10	2026-12-14
0x440510	0x341c80	CZOnlineLobby::RefreshRoomPlayerList: caller UIRefreshRoomPlayerList; 1 of 1 SOCOM 1 callers agree; 0 of 3 paired calls common	apache-proto-check-g10	2026-12-14
0x440560	new	room player list request ("Retrieving player list from server..."; request 0x49bab0, callback cbRoomPlayerList 0x440680); caller RefreshRoomPlayerList	apache-proto-check-g10	2026-12-14
0x440680	0x349320	cbRoomPlayerList: missed pair; the room player list callback; FindRoom, insert 0x441730, UpdateRoomPlayerListDisplay 0x440740	apache-proto-check-g10	2026-12-14
0x440740	0x349460	UpdateRoomPlayerListDisplay: missed pair; called twice by cbRoomPlayerList as before; FindRoom, sort 0x440980, CRdrEditor list	apache-proto-check-g10	2026-12-14
0x440980	0x34bcf0	sort<MediusLobbyWorldPlayerListResponse>: missed pair; called by UpdateRoomPlayerListDisplay; calls __selection_sort then __sort132 as before	apache-proto-check-g10	2026-12-14
0x441730	0x34ccf0	vector<MediusLobbyWorldPlayerListResponse>::insert: missed pair; called by cbRoomPlayerList; 1612 bytes (was 1540), operations 0.85	apache-proto-check-g10	2026-12-14
0x441d80	0x34dba0	__sort132<MediusLobbyWorldPlayerListResponse>: missed pair; second callee of 0x440980	apache-proto-check-g10	2026-12-14
0x442530	0x34e110	__selection_sort<MediusLobbyWorldPlayerListResponse>: missed pair; first callee of 0x440980	apache-proto-check-g10	2026-12-14
0x442880	new	empty function; callers 0x43f7c0, 0x4483f0, 0x4485b0, cbGetPlayerStats	apache-proto-check-g10	2026-12-14
0x442890	new	formats two number lists ("%d, ") into strings; callers 0x4429d0, 0x451ad0, 0x452040	apache-proto-check-g10	2026-12-14
0x442990	new	index (0 or 1) of the first of two 24-byte records with a zero word +4; callers LobbyServerConnectStateHandler, 0x44fda0, 0x451ad0, 0x452040	apache-proto-check-g10	2026-12-14
0x4429d0	new	calls 0x442890 on +140 for game types 32, 33 and 129; callers cbGameList, cbRefreshDMEJoinedCount, cbGameWorldPlayerListCallback, 0x44b7f0, 0x4525d0	apache-proto-check-g10	2026-12-14
0x442a20	new	empty function; callers GetGameList, 0x43a480, GetSurroundingLadderPosition, 0x43b340, JoinRoomStateHandler, RefreshDMEJoinedCount, RefreshGamePlayerList, cbClearGameListFilter	apache-proto-check-g10	2026-12-14
0x442a30	0x33d390	CZOnlineLobby::RecoverFromNetError: 3 of 3 SOCOM 1 callers agree; 5 of 7 paired calls common	apache-proto-check-g10	2026-12-14
0x442c60	0x3420c0	CZOnlineLobby::Bailout: sampled; 1 of 1 SOCOM 1 callers agree; 2 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x442d20	new	callback status check returning a1 == 0 (a0 is the request's label string); first call of 60+ Medius callbacks	apache-proto-check-g10	2026-12-14
0x442d50	0x34b4f0	LookupMediusCallbackStatus: same status-name strings; callers cbDisbandClan and cbSendClanMessage; 2 of 2 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x4432b0	0x33fac0	CZOnlineLobby::SendChat: missed pair; reached from UISendMediusChat (through 0x1f8420); MediusTextFilter with callbacks 0x4435e0 and cbCensor, as before; now also looks the player up first (MediusFindPlayer)	apache-proto-check-g10	2026-12-14
0x443460	new	callback (label "FindChatPlayerID") of the chat's MediusFindPlayer: sends the filtered text (MediusTextFilter, callbacks cbFilterChat 0x4435e0 and cbCensor) or reports "MP_PLAYER_NOT_FOUND"	apache-proto-check-g10	2026-12-14
0x4435e0	0x33fb80	cbFilterChat: missed pair; the text-filter callback of SendChat; MediusSendChatMessage, FindRoom, chat vector insert 0x444440, chat line 0x443e30	apache-proto-check-g10	2026-12-14
0x443890	new	sends a chat message (MediusSendChatMessage); caller cbInvitePlayerToClanGetID	apache-proto-check-g10	2026-12-14
0x443a00	0x3441f0	cbChatMessage: missed pair; the chat callback MediusInitializeBare gets (0x44fe70; SOCOM 1 AuxInitNetwork); FindRoom, chat vector insert, chat line	apache-proto-check-g10	2026-12-14
0x443dd0	0x3459e0	cbFilterClanMessage: 0 of 2 SOCOM 1 callers agree; 2 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x443e30	new	adds a chat line "%s: %s" to the room's chat UI variable (FindRoom, CRdrEditor); callers cbLobbyServerConnect, cbFilterChat, cbChatMessage, 0x4b8940 (SOCOM 1 did this inline); the tool's pair with cbGetAnnouncements is wrong (that is 0x446750)	apache-proto-check-g10	2026-12-14
0x444440	0x34d330	vector<MediusChatFwdMessage>::insert: missed pair; called by cbFilterChat and cbChatMessage; 1508 bytes (was 1500), operations 0.94	apache-proto-check-g10	2026-12-14
0x446190	0x348820	cbRefreshDMEJoinedCount: missed pair; label "MediusGetGamePlayers"; callback of RefreshDMEJoinedCount	apache-proto-check-g10	2026-12-14
0x446220	0x3419c0	CZOnlineLobby::RefreshGamePlayerList: 1 of 1 SOCOM 1 callers agree; 9 of 12 paired calls common	apache-proto-check-g10	2026-12-14
0x446360	0x341aa0	cbGameWorldPlayerListCallback: missed pair; callback of RefreshGamePlayerList; "BSEALLISTVAR", "BTERRLISTVAR" (and "BSPECLISTVAR")	apache-proto-check-g10	2026-12-14
0x446660	new	destroys three CRdrEditor objects; caller LobbyReadyToConnectStateHandler	apache-proto-check-g10	2026-12-14
0x4466c0	0x33f770	CZOnlineLobby::GetAnnouncements: callback 0x446750 is cbGetAnnouncements; 1 of 1 SOCOM 1 callers agree; 4 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x446750	0x33f800	cbGetAnnouncements: missed pair; callback of GetAnnouncements 0x4466c0; label "MediusGetAnnouncements"; the same CRdrEditor list (strlen x2, 3 string nodes); the tool paired 0x443e30	apache-proto-check-g10	2026-12-14
0x4469a0	0x349040	CZOnlineLobby::GetUsagePolicy: sampled; 1 of 1 SOCOM 1 callers agree; 7 of 7 paired calls common	apache-proto-check-g10	2026-12-14
0x446a70	0x349100	cbGetPolicyRequest: 1 of 1 SOCOM 1 callers agree; 10 of 10 paired calls common	apache-proto-check-g10	2026-12-14
0x446bf0	new	creates the game valves (mp_max_rounds, mp_max_round_time, MaxSpectatorsValve, EQlimit, mp_game_sort_order, mp_rank_restrictions); callers LobbyReadyToConnectStateHandler, 0x4518a0, 0x452040	apache-proto-check-g10	2026-12-14
0x446d30	new	copies a game record (eight memcpy); callers 0x431ff0, cbGameList, 0x4525d0	apache-proto-check-g10	2026-12-14
0x4470b0	0x33d5a0	CZOnlineLobby::AdvanceMissionSequence: caller UIAdvanceMPMission; 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x4471c0	0x33d700	CZOnlineLobby::ResetMissionSequence: sampled; 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x447200	0x33d740	CZOnlineLobby::SetMissionSequence: callers UISetMPMissionSeq and RemoteGameUpdateCallback; 2 of 2 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x447270	0x33d7e0	CZOnlineLobby::GetMissionSequence: caller UpdateLocalGame; 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x447330	0x340360	CZOnlineLobby::JoinGame: caller UIJoinMPGame; "RANDOM", "PlayerGamePassword", "mp%d"; 1 of 1 SOCOM 1 callers agree; 20 of 49 paired calls common	apache-proto-check-g10	2026-12-14
0x447ab0	new	rank check of a listed game (FindRoom, FindGame, 0x43ac80, 0x4334f0); caller 0x1f8610	apache-proto-check-g10	2026-12-14
0x447b50	new	game-type check of a listed game (FindRoom, FindGame, 0x439830); caller 0x1f8690	apache-proto-check-g10	2026-12-14
0x447bd0	new	returns true when the game type is 1, 2 or 4 (three calls to the function the map names CZNetGame::SetE3Index); caller UIIsTeamGame	apache-proto-check-g10	2026-12-14
0x447c40	new	game lookup (FindRoom, FindGame); caller 0x1f84e0	apache-proto-check-g10	2026-12-14
0x447cc0	0x3409a0	CZOnlineLobby::GameIsPasswordProtected: caller UIGameHasPassword; 1 of 1 SOCOM 1 callers agree; 0 of 2 paired calls common	apache-proto-check-g10	2026-12-14
0x447d40	0x340b40	cbClearGameListFilter: 1 of 1 SOCOM 1 callers agree; 6 of 8 paired calls common	apache-proto-check-g10	2026-12-14
0x447e20	0x340c30	cbGetRandomGameList: missed pair; callback of cbClearGameListFilter; label "GetRandomGame::GetGameList", "MP_MEDIUS_JOIN_GAME_FAILURE"; goes to DoJoinRandomGame	apache-proto-check-g10	2026-12-14
0x447fc0	0x341510	DoJoinRandomGame: missed pair; "MP_MEDIUS_JOIN_GAME_FAILURE", "PlayerGamePassword"; calls JoinRoom (SOCOM 1 JoinRoom's second caller)	apache-proto-check-g10	2026-12-14
0x448170	0x341720	CZOnlineLobby::CreateGame: caller UICreateMPGame; "MP_GAME_NAME_EXISTS"; 1 of 1 SOCOM 1 callers agree; 8 of 12 paired calls common	apache-proto-check-g10	2026-12-14
0x4483e0	0x349310	cbBanSelfFromGame: loaded as the callback at its SOCOM 1 place; 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x4483f0	new	end-of-game stats update: 0x442880, 0x448490, then the account and ladder update 0x449220; callers CMPExitState::UnInit, 0x4e5120	apache-proto-check-g10	2026-12-14
0x448490	new	fills the player stats record (0x5e8900, 0x5e89d0, 0x5e89e0) (no calls); callers 0x4483f0, 0x4485b0, 0x449310	apache-proto-check-g10	2026-12-14
0x4485b0	new	player stats refresh (0x448490, 0x442880); callers UpdateLocalPersona, CMPExitState::UnInit, 0x4e5120, 0x4e53c0	apache-proto-check-g10	2026-12-14
0x448630	new	decodes a player's account stats ("PLAYERGENDER", "No Description Set", valves); callers 0x43ba50, 0x43f7c0, cbRefreshDMEJoinedCount, cbGameWorldPlayerListCallback, cbGetPlayerStats	apache-proto-check-g10	2026-12-14
0x448ae0	0x342000	CZOnlineLobby::Register: caller UILobbyRegister; 1 of 1 SOCOM 1 callers agree; 3 of 9 paired calls common	apache-proto-check-g10	2026-12-14
0x448d10	0x342170	CZOnlineLobby::Logout: caller UILobbyLogout; 1 of 1 SOCOM 1 callers agree	apache-proto-check-g10	2026-12-14
0x448d50	0x3421b0	CZOnlineLobby::Login: caller UILobbyLogin; 1 of 1 SOCOM 1 callers agree; 3 of 9 paired calls common	apache-proto-check-g10	2026-12-14
0x448f80	new	returns 0x5e86c4 (the account name buffer); caller zNetJoin	apache-proto-check-g10	2026-12-14
0x448f90	0x3444c0	CZOnlineLobby::SetPlayerDescription: missed pair; caller UISetPlayerDescription; filters the text (now through Censor) with callback 0x448fa0	apache-proto-check-g10	2026-12-14
0x448fa0	0x344550	cbFilterPlayerDescription: missed pair; "PlayerDescription" UI variable, then the account update (0x449220)	apache-proto-check-g10	2026-12-14
0x449010	new	requests the player's info (MediusGetPlayerInfo, callback cbGetPlayerStats 0x449090) when byte +0x7d is set: case 1 of LobbyActiveStateHandler 0x43e040, split out; the tool's pair with LobbyActiveStateHandler is wrong	apache-proto-check-g10	2026-12-14
0x449090	0x348d40	cbGetPlayerStats: label "MediusGetPlayerStats", "LadderRating", "PlayerDescription"; callback of the LobbyActiveStateHandler request (0x449010); 1 of 1 SOCOM 1 callers agree; 5 of 17 paired calls common	apache-proto-check-g10	2026-12-14
0x449220	new	account and ladder update: MediusAccountUpdateStats (callback 0x449300) and the 88-byte request 0x49bd80 (callback 0x4492f0); callers LobbyActiveStateHandler, 0x4483f0, cbFilterPlayerDescription, cbGetPlayerStats	apache-proto-check-g10	2026-12-14
0x4492f0	new	callback (label "MediusUpdateLadderRanking") of 0x449220	apache-proto-check-g10	2026-12-14
0x449300	0x348f90	cbUpdateAccountStats: missed pair; label "MediusUpdateAccountStats"; the MediusAccountUpdateStats callback	apache-proto-check-g10	2026-12-14
0x449310	new	encodes the player's stats ("Clan_Description", "PLAYERHOMETOWN", 0x448490); callers LobbyReadyToConnectStateHandler, 0x449220	apache-proto-check-g10	2026-12-14
0x44fed0	0x3441b0	cbErrorMessage: missed pair; "MP_MEDIUS_ERROR"; error callback MediusInitializeBare gets (0x44fe70); the tool paired the codec wrapper 0x395260	apache-proto-check-g10	2026-12-14
0x44ff10	0x3441e0	cbBuddyGetPermission: missed pair; buddy callback MediusInitializeBare gets (0x44fe70, "has invited you to join their friends list.")	apache-proto-check-g10	2026-12-14
0x54f0a0	0x485fa0	__sinit_zNetDme.cpp: both construct two list_deleters and register ~CZNetwork (0x393270); 3 of 4 paired calls common	apache-proto-check-g10	2026-12-14
0x54ff30	0x4860a0	__sinit_zNetMedius.cpp: builds the LOBBY_STATE deque (0x4309e0) and registers ~CZOnlineLobby as before; SOCOM 1's other registrations moved to 0x54ff70 (room DB), 0x54ffb0 (clan DBs), 0x5500a0 (ladder DBs)	apache-proto-check-g10	2026-12-14
removed	0x33c660	CZNetwork::zNetGetClient: zRemoteClientConnectsCallback calls the per-client flag setter 0x393330 at its place; zRemoteClientJoinsCallback drops the call	apache-proto-check-g10	2026-12-14
removed	0x33d270	CZOnlineLobby::GetMediusWorldID: called only by the removed CZNetVoice code	apache-proto-check-g10	2026-12-14
removed	0x33d2d0	CZOnlineLobby::GetDMEJoinedCount: UICheckJoinMP calls zNetGetValidGameClientCount and 0x391ac0 at its place; CLoadState::Tick drops the call	apache-proto-check-g10	2026-12-14
removed	0x33db90	ClanMemberItem::~ClanMemberItem: SOCOM 2 member records have no strings; 0x439670 deletes them directly	apache-proto-check-g10	2026-12-14
removed	0x33df30	GetClanMemberRanking: the member list request 0x497540 replaces the per-member ladder requests	apache-proto-check-g10	2026-12-14
removed	0x33e000	cbGetClanMemberLadderPosition: the member list request 0x497540 replaces the per-member ladder requests	apache-proto-check-g10	2026-12-14
removed	0x33e0e0	cbGetClanMemberDescriptions: the member list request 0x497540 replaces the per-member info requests	apache-proto-check-g10	2026-12-14
removed	0x33eb30	vector<ClanInvitationItem*>::end: vector begin()/end() helper, inlined in SOCOM 2	apache-proto-check-g10	2026-12-14
removed	0x33eb50	vector<ClanInvitationItem*>::begin: vector begin()/end() helper, inlined in SOCOM 2	apache-proto-check-g10	2026-12-14
removed	0x33ef50	vector<ClanMemberItem*>::end: vector begin()/end() helper, inlined in SOCOM 2	apache-proto-check-g10	2026-12-14
removed	0x33ef70	vector<ClanMemberItem*>::begin: vector begin()/end() helper, inlined in SOCOM 2	apache-proto-check-g10	2026-12-14
removed	0x33ff70	Metrowerks::details::compressed_pair_imp::first: compressed_pair::first, inlined	apache-proto-check-g10	2026-12-14
removed	0x3408d0	RoomGame::IsPersistent: persistent games are gone; RoomGame's vtable words hold 0x432650 (returns this+0x1a2)	apache-proto-check-g10	2026-12-14
removed	0x340970	vector<RoomGame*>::end: vector begin()/end() helper, inlined in SOCOM 2	apache-proto-check-g10	2026-12-14
removed	0x340990	vector<RoomGame*>::begin: vector begin()/end() helper, inlined in SOCOM 2	apache-proto-check-g10	2026-12-14
removed	0x340fa0	RoomGame::UpdateInfo: the random-join path no longer asks for game info (cbGetRandomGameList 0x447e20 goes straight to DoJoinRandomGame)	apache-proto-check-g10	2026-12-14
removed	0x341040	cbRandomGameInfo: the random-join path no longer asks for game info	apache-proto-check-g10	2026-12-14
removed	0x341380	cbRandomGameSecurity: the random-join path no longer asks for game security levels	apache-proto-check-g10	2026-12-14
removed	0x341e40	CZOnlineLobby::RefreshGameInfo: no per-game info requests in SOCOM 2's game list	apache-proto-check-g10	2026-12-14
removed	0x342470	compressed_pair_imp<allocator<MediusChatFwdMessage>> constructor: the BriefingRoom constructor 0x434270 calls the vector constructors 0x434430/0x434410/0x4343f0, identical to SOCOM 1's __vector_deleter constructors 0x343c10/0x343c30; the tool's pair 0x4343f0 is wrong	apache-proto-check-g10	2026-12-14
removed	0x342480	compressed_pair_imp<allocator<MediusLobbyWorldPlayerListResponse>> constructor: as 0x342470; the tool's pair 0x434410 is wrong	apache-proto-check-g10	2026-12-14
removed	0x342490	vector<RoomGame*> destructor: released through the swap helper 0x42fdb0 in SOCOM 2; the tool's pair 0x393170 is wrong	apache-proto-check-g10	2026-12-14
removed	0x3429a0	vector<ClanMemberItem*> destructor: released through the swap helper 0x42fe30; the tool's pair 0x393220 is CZBroadcastSchedule's constructor	apache-proto-check-g10	2026-12-14
removed	0x342a10	vector<ClanInvitationItem*> destructor: released through the swap helper 0x42feb0; the tool's pair 0x393270 is ~CZNetwork	apache-proto-check-g10	2026-12-14
removed	0x342a80	vector<InvitationItem*> destructor: released through the swap helper 0x42ff30	apache-proto-check-g10	2026-12-14
removed	0x342af0	vector<InvitationItem*>::end: vector begin()/end() helper, inlined in SOCOM 2	apache-proto-check-g10	2026-12-14
removed	0x342b10	vector<InvitationItem*>::begin: vector begin()/end() helper, inlined in SOCOM 2	apache-proto-check-g10	2026-12-14
removed	0x342b20	vector<LadderItem*> destructor: released through the swap helper 0x430030	apache-proto-check-g10	2026-12-14
removed	0x342b90	LadderItem::~LadderItem: ~LadderItem is inlined in the ladder clear 0x43bcb0; the tool's pair 0x395190 is a codec wrapper	apache-proto-check-g10	2026-12-14
removed	0x342c10	vector<LadderItem*>::end: vector begin()/end() helper, inlined in SOCOM 2	apache-proto-check-g10	2026-12-14
removed	0x342c30	vector<LadderItem*>::begin: vector begin()/end() helper, inlined in SOCOM 2	apache-proto-check-g10	2026-12-14
removed	0x342dd0	vector<BriefingRoom*>::end: vector begin()/end() helper, inlined in SOCOM 2	apache-proto-check-g10	2026-12-14
removed	0x342df0	vector<BriefingRoom*>::begin: vector begin()/end() helper, inlined in SOCOM 2	apache-proto-check-g10	2026-12-14
removed	0x342e00	CZOnlineLobby::Close: UIUnInitNetwork calls zNetClose, 0x392450 and 0x393170 at its place	apache-proto-check-g10	2026-12-14
removed	0x343650	BriefingRoomDB::Parse: mp_rooms.rdr and the persistent games are gone; rooms come from the server	apache-proto-check-g10	2026-12-14
removed	0x343950	PersistentGame::Parse: persistent games are gone	apache-proto-check-g10	2026-12-14
removed	0x343b20	PersistentGame::PersistentGame: persistent games are gone	apache-proto-check-g10	2026-12-14
removed	0x343e30	NetInitThreadEntry: no network init thread; Open 0x430310 runs the steps directly; the tool's pair 0x395200 is a codec wrapper	apache-proto-check-g10	2026-12-14
removed	0x343e60	AuxInitNetwork: merged into Open 0x430310 (zNetInitEx, MediusVersionClient, MediusSetDefaultConnectInfo, KM_GetServerKey, connect through 0x44fda0, state pushes, Tick); MediusInitializeBare moved to 0x44fe70	apache-proto-check-g10	2026-12-14
removed	0x344680	CZOnlineLobby::UpdateLadderRating: SetMpStatUiVars no longer calls it; the end-of-game update 0x4483f0 may be its successor (see Still unsure)	apache-proto-check-g10	2026-12-14
removed	0x3451d0	cbGetLadderTop10Descriptions: no player info requests for the ladder leaders	apache-proto-check-g10	2026-12-14
removed	0x3488e0	cbChatToggle: SOCOM 2 makes no MediusChatToggleFilter call	apache-proto-check-g10	2026-12-14
removed	0x349af0	BriefingRoom::BaseSrc: room clones are gone	apache-proto-check-g10	2026-12-14
removed	0x349b00	BriefingRoomClone::BriefingRoomClone: room clones are gone	apache-proto-check-g10	2026-12-14
removed	0x349db0	BriefingRoom::CloneIndex: room clones are gone	apache-proto-check-g10	2026-12-14
removed	0x349dc0	cbChannelInfo: no channel info requests ("DoUpdate")	apache-proto-check-g10	2026-12-14
removed	0x34a7b0	RequestGameInfo: no per-game info requests in SOCOM 2's game list	apache-proto-check-g10	2026-12-14
removed	0x34a8c0	cbGameSecurityCheck: no per-game security requests in SOCOM 2's game list	apache-proto-check-g10	2026-12-14
removed	0x34aa50	cbGameInfo: no per-game info requests in SOCOM 2's game list	apache-proto-check-g10	2026-12-14
removed	0x34b350	MapToGameLevel: CreateNewGameStateHandler 0x43d8b0 no longer maps "mp1".."mp10"	apache-proto-check-g10	2026-12-14
removed	0x34b7a0	BriefingRoom::LastClone: room clones are gone	apache-proto-check-g10	2026-12-14
removed	0x34b810	PersistentGameClone::IsAClone: room clones and persistent games are gone	apache-proto-check-g10	2026-12-14
removed	0x34b820	PersistentGame::IsPersistent: persistent games are gone	apache-proto-check-g10	2026-12-14
removed	0x34b830	BriefingRoomClone::CloneIndex: room clones are gone	apache-proto-check-g10	2026-12-14
removed	0x34b840	BriefingRoomClone::IsAClone: room clones are gone	apache-proto-check-g10	2026-12-14
removed	0x34b850	BriefingRoomClone::BaseSrc: room clones are gone	apache-proto-check-g10	2026-12-14
removed	0x34b870	BriefingRoom::IsAClone: room clones are gone	apache-proto-check-g10	2026-12-14
removed	0x34b880	PersistentGame::IsAClone: persistent games are gone	apache-proto-check-g10	2026-12-14
removed	0x34b890	remove_copy<RoomGame**>: used only by the removed random-game callbacks	apache-proto-check-g10	2026-12-14
removed	0x34cc60	deque<LOBBY_STATE>::iterator::operator++: deque<LOBBY_STATE> internals; SOCOM 2's deque code is new (0x430b00..0x431e50)	apache-proto-check-g10	2026-12-14
removed	0x34d300	compressed_pair_imp<allocator<MediusLobbyWorldPlayerListResponse>>::first: inlined in the insert 0x441730	apache-proto-check-g10	2026-12-14
removed	0x34d310	compressed_pair_imp<allocator<MediusLobbyWorldPlayerListResponse>>::swap: inlined in the insert 0x441730	apache-proto-check-g10	2026-12-14
removed	0x34d910	compressed_pair_imp<allocator<MediusChatFwdMessage>>::swap: inlined in the insert 0x444440	apache-proto-check-g10	2026-12-14
removed	0x34e380	deque<LOBBY_STATE>::grow_buf_back: deque<LOBBY_STATE> internals; SOCOM 2's deque code is new	apache-proto-check-g10	2026-12-14
removed	0x34e5d0	deque<LOBBY_STATE>::make_iterator: deque<LOBBY_STATE> internals; SOCOM 2's deque code is new	apache-proto-check-g10	2026-12-14
removed	0x34e6d0	deque<LOBBY_STATE>::make_iterator: deque<LOBBY_STATE> internals; SOCOM 2's deque code is new	apache-proto-check-g10	2026-12-14
removed	0x34e7d0	deque<LOBBY_STATE>::destroy: deque<LOBBY_STATE> internals; SOCOM 2's deque code is new	apache-proto-check-g10	2026-12-14
removed	0x34ea20	deque<LOBBY_STATE>::do_assign: deque<LOBBY_STATE> internals; SOCOM 2's deque code is new	apache-proto-check-g10	2026-12-14
removed	0x34f060	CZNetVoice::HandleNewIPBuf: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530)	apache-proto-check-g10	2026-12-14
removed	0x34f160	CZNetVoice::ServerPermit: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530)	apache-proto-check-g10	2026-12-14
removed	0x34f1a0	CZNetVoice::Permit: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530); the tool's pair 0x395660 is a codec free callback	apache-proto-check-g10	2026-12-14
removed	0x34f1b0	CZNetVoice::Channel: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530); the tool's pair 0x31f8e0 is CSealUnit code	apache-proto-check-g10	2026-12-14
removed	0x34f1f0	CZNetVoice::IAmNewSessionMaster: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530)	apache-proto-check-g10	2026-12-14
removed	0x34f350	CZNetVoice::RemoteSMUpdateCallback: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530)	apache-proto-check-g10	2026-12-14
removed	0x34f3d0	CZNetVoice::WorkerThread: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530)	apache-proto-check-g10	2026-12-14
removed	0x34f990	CZNetVoice::Tick: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530)	apache-proto-check-g10	2026-12-14
removed	0x34fa20	CZNetVoice::PreTick: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530)	apache-proto-check-g10	2026-12-14
removed	0x34fa60	CZNetVoice::UnInit: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530)	apache-proto-check-g10	2026-12-14
removed	0x34fb50	CZNetVoice::Init: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530)	apache-proto-check-g10	2026-12-14
removed	0x34fe20	CZNetVoice::CZNetVoice: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530)	apache-proto-check-g10	2026-12-14
removed	0x4863a0	__sinit_zNetVoice.cpp: the PTT voice library and CZNetVoice are gone; SOCOM 2 voice uses DME messages and lgAud (0x393350..0x395530)	apache-proto-check-g10	2026-12-14
```

## New and removed

New in SOCOM 2 (202 rows), by group:

- Voice and radio, 0x393170..0x395660: radio messages, headset, record and receive loops, codec
  wrappers.
- DME helpers:
  - three object-ownership and update wrappers;
  - the peer-to-peer host;
  - the network.rdr reader;
  - the zNetUpdate queues;
  - per-client flags.
- Lobby core:
  - the handler table (0x43cfa0, 0x4300f0);
  - the UI variable block (0x42fa50);
  - the vector swap helpers;
  - the state push 0x43f5c0;
  - the static-init deque sequence 0x4309e0;
  - the new deque internals.
- Rooms: the "lobby_roomlist.cpp" block 0x433fd0..0x436010:
  - room-list release;
  - sort helpers;
  - erase(remove_if) wrappers;
  - vector constructors and clears.
- Games:
  - the RoomGame constructor 0x431ff0;
  - the GAME_INFO_DETAILS builders;
  - flag and rank tests;
  - game-type helpers 0x439750..0x439980;
  - the game valves 0x446bf0.
- Clan: messages, member records, invitation clears, ranking update 0x437fa0, the member lookup
  0x439390, and the clan ladder.
- Ladder: leaders request 0x43b340, record adders, clears, the clan-ladder position getters.
- Player info and stats:
  - the info screen 0x43f5f0/0x43f7c0;
  - the stats record 0x448490/0x448630/0x449310;
  - the account and ladder update 0x449220 with its two callbacks;
  - the end-of-game update 0x4483f0.
- Chat: `FindChatPlayerID` 0x443460, the chat line 0x443e30, a direct send 0x443890.

Removed from SOCOM 1 (81 rows):

- `CZNetVoice` and the PTT library (13 rows).
- Persistent games, room clones and mp_rooms.rdr (16).
- Per-game and random-game info requests, with `remove_copy` (8).
- Per-member clan requests (3).
- Inlined vector begin/end, compressed_pair and deque helpers (22).
- Per-type vector destructors (5).
- `Close`, `AuxInitNetwork`, `NetInitThreadEntry`, `zNetGetClient`, `GetDMEJoinedCount`,
  `GetMediusWorldID`.
- `UpdateLadderRating`, `cbGetLadderTop10Descriptions`, `cbChatToggle`, `MapToGameLevel`.
- `~ClanMemberItem` and `~LadderItem`, the second inlined in 0x43bcb0.
- The `compressed_pair_imp` constructors 0x342470 and 0x342480.

## Still unsure

These rows are settled, on weaker evidence:

- 0x430a80 = the `deque<LOBBY_STATE>` constructor, by its place in the static-init sequence (cdeque
  constructor, constructor, tear_down). Similarity is low, because the deque code is all new.
- 0x43cd20 / 0x43c8a0 = `__selection_sort` / `__sort132<LadderItem**>`, by call order in 0x43bdc0
  (operations 0.44 and 0.39). The steps of the other two sorts (0x439f80, 0x43a100, 0x43ca20,
  0x43cba0) are not told apart.
- 0x4343f0 / 0x434410 = the `__vector_deleter` constructors 0x343c10 / 0x343c30, on identical code
  and a static-initialiser caller. The tool's `compressed_pair_imp` constructors (12 bytes, store
  a1) are the other reading.
- 0x43ad20 / 0x43ad80 = `GetLadderRanking` and its callback, by the label "GetLadderRanking". The
  caller moved from `SetMpStatUiVars` to `UIGetLadderInfo`.
- 0x4332f0 = `GamePassesTypeFilter`, as the only callee of `GamePassesFilters` on both sides. The
  body is new (valve tests).

Not paired:

- 0x4483f0 may be `UpdateLadderRating`'s successor. It is an end-of-game stats update reaching
  `MediusAccountUpdateStats`, but its callers are `CMPExitState::UnInit` and 0x4e5120, not
  `SetMpStatUiVars`.
- 0x3935a0 has `IAmNewSessionMaster`'s caller (`zDoClientLeavesCallback`), but it sends a radio
  message. That is a different system, so it is left new.

Questions for the user:

- **Placement.** Which files do the new blocks go to?
  - The room block 0x433fd0..0x436010 goes to `lobby_roomlist.cpp` (file-name string).
  - The clan block 0x436090..0x43a400 and the ladder block 0x43a480..0x43cf20 each have their
    own static initialiser (0x54ffb0, 0x5500a0) but no file name.
  - The radio/voice block 0x393170..0x395660 has no file name. It replaces `zNetVoice.cpp`'s code.
- **Names.** No new function got a name. Callback labels such as "GetLeaderMessages",
  "FindChatPlayerID" and "GetClanLadderList" would allow `cb...` names; they are left to the user.

## Findings outside these lists

- **0x392230 is `CZNetwork::zNetGetTime`.** The map's exact pair 0x392230 with
  `CZNetGame::GetE3ScoreTeam08` (0x421190, hud_scorepopup) holds on identical bytes only.
  - SOCOM 2 calls 0x392230 at all 9 of SOCOM 1's `zNetGetTime` call places.
  - It sits beside `zNetGetLocalTime` with the same field step (+0x100/+0x104, was +0xdc/+0xe0).
  - The real `GetE3ScoreTeam00`/`08` are likely the new 0x4ec310/0x4ec300. They are 8-byte getters
    of +0x118/+0x11c, referenced in the same order from a member-pointer table (0x513298/0x5132a8;
    SOCOM 1 0x455488/0x455498).

  The hud_scorepopup rows are not settled here.
- **0x31f8e0 is CSealUnit code** (only caller `CSealUnit::IssueCommand`). It has a zNetVoice owner
  only through the wrong pair with `CZNetVoice::Channel`.
- 0x447bd0 compares the result of the function the map names `CZNetGame::SetE3Index` with 1, 2
  and 4. A setter name does not fit that use; worth a look in its own list.
- The static initialisers 0x54ff70, 0x54ffb0, 0x5500a0 and 0x550350 have no owner. They belong
  with the lobby files above.
- The earlier Medius interface note is consistent with these pairs: 0x44fe70's three callbacks,
  and 0x446750 as the GetAnnouncements callback.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 12 (1 in the list) | 12 | 0 |
| deviating | 93 (59 `below-line` in the list, 3 sampled above the line) | 92 | 1 (0x449010) |
| unsure | 58 | 44 | 14 (0x31f8e0, 0x393170, 0x393220, 0x393270, 0x395190, 0x395200, 0x395260, 0x395330, 0x395660, 0x4343f0, 0x434410, 0x4344b0, 0x439a10, 0x443e30) |
| new | 263 (239, plus 24 rows without an owner placed in the list; 3 already settled) | 192 | 68 missed pairs |
| removed | 144 | 72 | 72 missed pairs |

- **Sample:** 15 sampled deviating rows; 14 confirmed, 1 wrong (0x449010).
- **Cross-check:** all 105 committed pairs (93 deviating, 12 exact) were cross-checked by callers,
  calls and places. One is wrong, the same 0x449010; no member shift was found.
- The `unsure` class did better than in earlier modules (24 % wrong). Its errors are the voice
  codec wrappers, which sit where SOCOM 1's lobby code was, and code split out of a paired function.
- **Missed pairs are the main fault here:** 78 pairs settled in this check were not in the map. 67
  join a `new` row to a `removed` row; 11 are the real partners of wrong pairs. Most are callbacks,
  state handlers and template instances whose code changed but whose place (table slot, loaded
  callback, registration, call place) did not.

No rows are left.
