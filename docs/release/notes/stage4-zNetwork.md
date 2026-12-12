# Stage 4: gamez/zNetwork, part A

Files: `src/gamez/zNetwork/zNetMedius.cpp` and the module's header `znet.h`. Map rows of
zNetMedius.cpp: 138 exact, 113 deviating, 8 new, 3 removed (`notes/zNetwork-a.md`, `-c.md`).
Part B (`stage4-zNetwork-b.md`) works zNetCnf.cpp, zNetDme.cpp and zNetVoice.cpp. Worker
`socom-release-stage4-w24`, 2026-12-04.

Second agent: `socom-release-stage4-check-k24`, 2026-12-04: matches the release (about fifty functions read whole, the 33 message-id rows by callee lists, all 138 exact pairs, 576 literal references); cbGetPlayerStats now calls LobbySendStats; MediusVersionClient re-paired (0x3d2068) and rsaKeyPair settled as the same object.

Method: both executables' instructions side by side (the objdump listings of
`build/release/stage4-check-k8/`), callees and data through `function-map.tsv` and `data-map.tsv`;
a normalised diff of every deviating pair (the dropped MediusCreateMessageID blocks filtered out),
then every differing place read in full; the new functions from the release alone. Ghidra was not
needed. Addresses without a tag are the prototype's.

## The change that runs through the file

The release never calls MediusCreateMessageID (0x3d41ac (release) has no caller): every lobby
request is cleared and given the session key, its message id left empty. The source's inline
`LobbyPrepareRequest` drops the call (the type argument stays, as evidence). 33 functions differ
by that alone (their marks say "no message id"): DisbandClan, GetClanRoster, GetInvitedPlayers,
cbGetClanInvitationsSent, RevokeInvite, cbRevokePlayerInvitation, RemovePlayerFromClan,
cbRemovePlayerFromClan, cbInvitePlayerToClanGetID, cbInvitePlayerToClanInvitation, CreateClan,
SendChat, Censor, RefreshGamePlayerList, SetPlayerDescription, GetLadderRanking, GetLadderInfo,
cbGetLadderTop10, TransferLeadership, SendClanMessage, cbFilterClanMessage, CheckClanInvitations,
DeclineClanInvitation, AcceptClanInvitation, GetClan, JoinGameStateHandler, EndSessionStateHandler,
SessionBeginStateHandler, AccountRegistrationStateHandler, cbAccountRegistration,
AccountLoginStateHandler, QuitClan, BanSelfFromGame. Three requests name their id by hand with a
21-byte memcpy: "GetRandomInfo" (0x471b80 (release), cbGetRandomGameList, cbRandomGameInfo) and
"DoUpdate" (cbRoomList; was a strcpy); the port copies with strncpy (`LobbySetMessageID`).

The application id is 97134 (0x17b6e, the release's own product number; was 10020) in
CreateRoomStateHandler, CreateNewGameStateHandler, cbClearGameListFilter, GetGameList, the
GetAnnouncements request (new there) and zNetDme.cpp's zNetInitialize (part B):
`LOBBY_APPLICATION_ID`.

## Layouts

### CZOnlineLobby (152 -> 160 bytes, znet.h)

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x98 | `bool m_encryption` (new; guess: name and type) | switches on the lobby connection's encryption keys: Init 0x343c6c and GetKeyPair 0x343df4 make the client RSA key pair once (guard 0x48e65c), AuxInitNetwork 0x343f38 fills the connect info's 64-byte ServerKey from 0x432590, or zeros when the byte is clear; only `__sinit_zNetMedius.cpp` 0x486130 sets it (true); theLobby 0x52b960 is followed by 0x52ba00 (release) |

GCC's layout differs (not imitated): CZOnlineLobby is 168 bytes there with `m_encryption` at
+0xa4, because GCC's `std::queue` / `deque` at +0x64 is 12 bytes larger than MSL's (the
executables: 160 bytes, +0x98).

New methods declared there: GetMediusWorldID, RefreshGameInfo, GetClanMessages, GetUsagePolicy.

### CZNetGame (248 -> 264) and CNetClock (32 -> 28), znet.h

zFTS entered these compile-only; their `port:` comments are now `release:` marks. No zNetwork
function reads or writes the new bytes, so the names stay zFTS part B's guesses.

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x50, +0x54, +0x58 | `m_pTeamUnbalanceValve`, `m_pAiTeam00Valve`, `m_pAiTeam08Valve` (guess: names) | Initialize stores the valves "mp_team_unbalance", "aiteam_00", "aiteam_08" at 0x1f6708, 0x1f6724, 0x1f6738 (release) |
| +0x50..+0x6f | +0x5c..+0x7b | the four UI list variables, the two radio PNT2D | +12 |
| - | +0x7c | `m_allow_unbalanced` (guess) | cleared by Initialize 0x1f671c, read by CheckStateSwitch 0x20b5ac (release) |
| +0x70..+0x9f | +0x80..+0xaf | the counters and the twelve flags | +16; RefreshDMEJoinedCount reads m_my_major_game_state at +0xec (was +0xdc), LobbyReadyToConnectStateHandler m_mp_major_game_state at +0xeb |
| - | +0xb0, +0xb1 | `m_join_checked`, `m_join_collision` (guess) | Initialize 0x1f6310 / 0x1f6314, UnInitialize 0x1f6238 (release) |
| +0xa0 | +0xb4 | `m_clock` (CNetClock, 28 bytes) | CMission::Init's inline constructor |
| CNetClock +0x4 | - | `m_save_max_game_time` removed | SetInitialRead 0x1f5950, Tick 0x1f58b0 (release) |
| +0xc0.. | +0xd0.. | the rest (`m_game_type` +0xe9) | +16 |

### RoomGame family (zNetMedius.cpp's own classes)

| prototype | release | member | evidence |
|---|---|---|---|
| - | RoomGame +0x204 | `float m_infoTime` (new; guess) | the constructor clears it (0x340de8, 0x343b4c); RequestGameInfo 0x34a89c and cbGameInfo 0x34ac9c store zVid.runTime (release) |
| - | RoomGame +0x208 | `bool m_stale` (new; guess) | GetGameList sets it on every game 0x34a35c, cbGameList clears it 0x34a768, delstale reads it 0x34a3e8 (release) |
| (size) 516 | 524 | RoomGame / TransientGame | `operator new(524)` in cbGetRandomGameList 0x340d1c, cbGameList 0x34a6c4 (release) |
| PersistentGame +0x204 | +0x20c | `m_missionSequence[12]` (moved) | Parse 0x343a9c, JoinGame 0x34063c, BriefingRoomClone 0x349cac (release) |
| - | PersistentGame +0x218 | `int m_friendlyFire` (new; guess) | Parse reads FRIENDLYFIRE into it 0x3439cc; the constructor clears it 0x343b94 (release) |
| (size) 528 | 540 | PersistentGame / PersistentGameClone | `operator new(540)` 0x34383c, 0x349c44 (release) |

The PersistentGame constructor is out of line in the release (0x343b20, below). GCC keeps
RoomGame's vtable pointer first (the executables: +0x70) and puts `m_missionSequence` at +0x209,
in RoomGame's tail padding (the executables: +0x20c); `m_friendlyFire` +0x218 and the size 540
agree; not imitated. Every other offset above agrees with the port compiler (the checker's probe,
`build/release/stage4-check-k24/probe.txt`).

### The Medius records (port header `port/compat/include/medius.h`)

- `MediusLobbyWorldPlayerListResponse` is the 68-byte answer of the release's new
  MediusGetLobbyPlayerNames: MessageID, StatusCode, AccountID +0x1c, AccountName +0x20, EndOfList
  +0x40 (was 332 bytes: PlayerStatus, AccountID +0x20, AccountName +0x24, Stats, ConnectionClass,
  EndOfList +0x148). The vector stride is 68 in cbRoomPlayerList, UpdateRoomPlayerListDisplay and
  the MSL templates (`_roomplayer_sort_aux` compares +0x20).
- `MediusGetPolicyResponse` gains `EndOfList` +0x11c (read by cbGetPolicyRequest 0x349224 (release)).

## Deviating functions

Beyond the 33 message-id rows above:

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x33d2d0 | 0x322470 | GetDMEJoinedCount | a negative count answers 0 | `std::max(count, 0)` |
| 0x33d390 | 0x322510 | RecoverFromNetError | the error kept in the valve "mp_net_errno"; error >= 32: theGame.Switch(&m_rebootState) once (a guarded static), nothing else; READY_TO_CONNECT: "Disconnected from Game"; LOBBY_ACTIVE: tells only; other states tell, then bail out | the same |
| 0x33dd20 | 0x322eb0 | cbGetClanMemberList | g_iLastMemberRanked = -1 before the ranks are asked for | the same |
| 0x33df30 | 0x3230d0 | GetClanMemberRanking | one request, for the first unranked member's own account (the prototype asked for every member and with this player's account) | the same |
| 0x33e250 | 0x323410 | UpdateClanMemberList | the leader's entry gets a "DISABLED" node | the same |
| 0x33ef80 | 0x3241c0 | InvitePlayerToClan | a name already invited: MP_PLAYER_ALREADY_INVITED, no request | the same |
| 0x33f4c0 | 0x3246a0 | cbFilterClanName | a refused name: MP_FILTER_FAILURE (was MP_CREATE_CLAN_FAILURE) | the same |
| 0x33f680 | 0x324880 | UpdateClanStats | no clan_badge valve (badge 0), no clan_badge_image | the same |
| 0x33f770 | 0x3249c0 | GetAnnouncements | "Retrieving messages from server..."; application id | the same |
| 0x33f800 | 0x324a50 | cbGetAnnouncements | a "\n" node after each line (the inline MOTD append) | `LobbyAppendMOTD` |
| 0x33fb80 | 0x324de0 | cbFilterChat | at most ten lines (the oldest erased before the insert); no stdout dump | `LobbyTrimRoomChat`, `LobbyShowRoomChat` |
| 0x3400b0 | 0x325240 | JoinRoom | compiler only: inline cvt.w.s for fptosi | unchanged |
| 0x3402a0 | 0x325430 | OnCorrectClanTeam | source unchanged: theMission +0xa0 (CMission's layout) | unchanged |
| 0x340360 | 0x3254f0 | JoinGame | a persistent game: mp_friendly_fire = its FRIENDLYFIRE, mp_persistent = 1 here (no longer for a game being made), clan side 0 | the same |
| 0x340b40 | 0x325ce0 | cbClearGameListFilter | application id | the same |
| 0x340c30 | 0x325de0 | cbGetRandomGameList | 524-byte games; "GetRandomInfo" | the same |
| 0x341040 | 0x326200 | cbRandomGameInfo | "GetRandomInfo" | the same |
| 0x341720 | 0x3268f0 | CreateGame | the name becomes "<game>$~<room>" in GAMENAMEVAR; no room or a taken name: MP_GAME_NAME_EXISTS, false | the same |
| 0x341aa0 | 0x326a80 | cbGameWorldPlayerListCallback | a missing list is a failure; a failure deletes without the pops | the same |
| 0x341c80 | 0x326c40 | RefreshRoomPlayerList | MediusGetLobbyPlayerNames (0x3d4ea0 (release)); dynamic_cast<CUIListBox *> made, unused | the same |
| 0x341d60 | 0x326d20 | RefreshRoomList | page 1; the cast unused | the same |
| 0x341fa0 | 0x326e00 | RefreshGameList | GetGameList(dynamic_cast<CUIListBox *>(c2d)) | the same |
| 0x342cb0 | 0x327af0 | BriefingRoom::~BriefingRoom | `_free` line 168 (was 146) | the same |
| 0x342fc0 | 0x327e00 | Open | no page resets; MEDIUS_MOTD ""; GetRoomList(0) | the same |
| 0x343650 | 0x328490 | BriefingRoomDB::Parse | games through PersistentGame(NULL) | the same |
| 0x343950 | 0x328830 | PersistentGame::Parse | security level 0; FRIENDLYFIRE into m_friendlyFire and GameLevel; at most 12 sequence entries (`std::min` with a .sdata constant 12); RulesSet = the first mission | the same |
| 0x343c50 | 0x3289f0 | Init | the key pair made first (GetKeyPair's inline) | `LobbyMakeKeyPair` |
| 0x343de0 | 0x328b50 | GetKeyPair | KM_GenerateRSAKeyPair(rsaKeyPair, rsaKeyPair + 64) once, when m_encryption | the same |
| 0x343e60 | 0x328b90 | AuxInitNetwork | zNetInitEx failing: CONNECT_ERROR, Tick, return; the server key from the KM library's new 0x432590 (KM_GetServerKey; name: the user's decision, row 628) when m_encryption, else 0 (was always 0); MediusVersionClient is 0x3d2068 | the same |
| 0x3441f0 | 0x328ea0 | cbChatMessage | ten lines; no stdout | the same |
| 0x344550, 0x348d40 | 0x329120, 0x32d8b0 | cbFilterPlayerDescription, cbGetPlayerStats | the rating sent within 100..999999999 | `LobbySendStats` |
| 0x344680 | 0x329240 | UpdateLadderRating | not below 100 after the change; the clamp when sent | the same |
| 0x344970 | 0x329530 | cbGetLadderPosition | LadderRanking set first; the ladder from max(position - 2, 0) | the same |
| 0x344a30 | 0x3295e0 | GetSurroundingLadderPosition | positions from 0 (`>= 0`, start not raised to 1); top ten from 0 | the same, `LobbyRequestTop10` |
| 0x344c40 | 0x329820 | cbGetLadderInfo | top ten from 0 | `LobbyRequestTop10` |
| 0x345420, 0x345540 | 0x32a040, 0x32a160 | UpdateLadderTop10, UpdateLadderRanking | the position shown + 1 | the same |
| 0x345a50 | 0x32a6c0 | cbSendClanMessage | sent: the clan's messages asked for again (GetClanMessages(true) inline), whatever the state; was the announcements while active | the same |
| 0x345b90 | 0x32a790 | cbGetMyClanMessages | the "\n" node | `LobbyAppendMOTD` |
| 0x3464a0 | 0x32b0d0 | cbGetMyClans | no clan_badge valve, no clan_badge_image | the same |
| 0x346660 | 0x32b300 | CreateRoomStateHandler | application id | the same |
| 0x3467f0 | 0x32b4a0 | cbCreateRoom | only -974 looks the room up by name; other failures: LOBBY_ACTIVE + MP_MEDIUS_JOIN_ROOM_FAILURE "Cannot join this room. Please try another." | the same |
| 0x3469e0 | 0x32b660 | cbFindRoomByName | a failure also tells "Cannot join this room right now. Please try again in a few minutes." | the same |
| 0x346a70 | 0x32b6d0 | JoinRoomStateHandler | zVid.runTime kept in a new static (0x48e68c (release); nothing reads it) | the same |
| 0x346b60 | 0x32b7c0 | cbJoinRoom | failure text "Cannot join room. It may be full. Please try another." | the same |
| 0x346e20 | 0x32ba60 | cbJoinGame | -972: MP_BANNED_FROM_GAME | the same |
| 0x346ff0 | 0x32bbf0 | CreateNewGameStateHandler | the password is PlayerGamePassword itself (GAMEPASSWORD gone), cleared without the password valve; application id | the same |
| 0x347260 | 0x32be70 | cbCreateGame | -975: MP_GAME_NAME_EXISTS | the same |
| 0x347430 | 0x32c020 | LobbyActiveStateHandler | the policy request moved to GetUsagePolicy | the same |
| 0x3474d0 | 0x32c140 | ConnectErrorStateHandler | was empty: on entry MediusDisconnect, connection -1, MP_MEDIUS_ERROR "Unable to connect to server." | the same |
| 0x347900 | 0x32c540 | cbFilterAcctName | MP_FILTER_FAILURE before REGISTRATION_FAILURE | the same |
| 0x347a80 | 0x32c6e0 | cbAccountLoginAfterRegister | source unchanged: an unused scan of the connection info's two 24-byte entries (also in AuxInitNetwork, cbJoinRoom, cbAccountLogin, LobbyServerConnectStateHandler) | unchanged |
| 0x347d60 | 0x32c9a0 | cbAccountLogin | -978: MP_INVALID_PASSWORD, -997: MP_PLAYER_LOGGED_IN, no state queued | the same |
| 0x348110 | 0x32ccc0 | LobbyReadyToConnectStateHandler | entry: the game player lists deleted; the clamp; NetPing on theNetwork.m_GameConnectionIndex (was myConnectionIndex); exit: MOTD "", GetRoomList(0) | the same |
| 0x348770 | 0x32d2d0 | RefreshDMEJoinedCount | CZNetGame layout | unchanged |
| 0x348870 | 0x32d3e0 | ForceStatusReport | a networked session master also calls theMission.UpdateNetGame(m_pNetGame) (0x1f88b0 (release), zFTS) | the same |
| 0x3488f0 | 0x32d420 | LobbyServerConnectStateHandler | no client callbacks; zVid.runTime into a new static (0x48e674 (release)); MediusConnect refused: CONNECT_ERROR | the same |
| 0x348b00 | 0x32d630 | cbLobbyServerConnect | -1: CONNECT_ERROR (was LOGIN_FAILURE); no stdout | the same |
| 0x349100 | 0x32dbb0 | cbGetPolicyRequest | the parts gathered in TempUsagePolicy; the last sets UsagePolicy to the list | the same |
| 0x349320 | 0x32dcb0 | cbRoomPlayerList | a failure shows the list and frees the request; 68-byte records | the same |
| 0x349460, 0x3495f0 | 0x32dde0, 0x32df70 | UpdateRoomPlayerListDisplay, _roomplayer_sort_aux | source unchanged: the 68-byte record | unchanged |
| 0x349620 | 0x32dfa0 | GetRoomList | always page 1 | the same |
| 0x3496b0 | 0x32e050 | cbRoomList | info interval 5000 (was 30000); "DoUpdate" by memcpy; no page reset | the same |
| 0x349b00 | 0x32e4c0 | BriefingRoomClone | clones through PersistentGame(NULL); security level 0; RulesSet = first mission | the same |
| 0x34a030 | 0x32ea80 | GetGameList | takes the list box (was the page); deltrans deletes; GamePasswordFilter; application id, page 1, 256 a page; delstale, then RequestGameInfo and m_stale for every game | the same |
| 0x34a420 | 0x32ecb0 | BriefingRoom::deltrans | transient and empty (PlayerCount 0), deleted | the same |
| 0x34a490 | 0x32ece0 | cbGameList | requests through RequestGameInfo (a known game only when its world changed); m_stale cleared; no page | the same |
| 0x34aa50 | 0x32f200 | cbGameInfo | m_infoTime after the display | the same |
| 0x34acc0 | 0x32f460 | UpdateGameListDisplay | the speed icons reversed and none for an empty game; font icons for friendly fire / lock / password; a mission-group icon column | the same |
| 0x34b070 | 0x32f720 | GamePassesFilters | the password filter first | the same |
| 0x34b1b0 | 0x32f800 | GamePassesTypeFilter | 101 + 8, 102 + 12, 103 + 10, 11 | the same |

Without a fence (compiler-made; nothing to write): `sort`, `insert`, `clear`, the
`__vector_deleter` destructor, `__sort132`, `__selection_sort` of MediusLobbyWorldPlayerListResponse
(the 68-byte element; `__as__` inlined), and `__sinit_zNetMedius.cpp` (theLobby's constructor sets
m_encryption: the class's).

Flag tests: every function above was read whole in the release; the added tests are the ones
listed (theNetwork m_bNetwork / m_bSessionMaster in ForceStatusReport, the lobby state in
RecoverFromNetError, m_encryption in Init / GetKeyPair / AuxInitNetwork, the status codes -972,
-974, -975, -978, -997).

## New and removed functions

| release | function | name |
|---|---|---|
| 0x33d270 | `CZOnlineLobby::GetMediusWorldID()` | guess: the second name sheet's row 321 |
| 0x33ff70 | `compressed_pair_imp<allocator<MediusChatFwdMessage>,...>::first()` (MSL, out of line; no source: the erase in `LobbyTrimRoomChat` calls it) | guess: row 322 |
| 0x341e40 | `CZOnlineLobby::RefreshGameInfo(C2D *)` | the user's decision, row 69 |
| 0x343b20 | `PersistentGame::PersistentGame(MediusGameListResponse *)` | the user's decision, row 70 |
| 0x345b10 | `CZOnlineLobby::GetClanMessages(bool)` | guess: row 323 |
| 0x349040 | `CZOnlineLobby::GetUsagePolicy()` | guess: row 324 |
| 0x34a3b0 | `BriefingRoom::delstale(RoomGame *)` | guess: row 325 |
| 0x34a7b0 | `RequestGameInfo(CUIListBox *, RoomGame *, int)` | guess: row 326 |

Removed: `cbClientConnect`, `cbClientDisconnect` (no longer registered; ON_CLIENT_CONNECT's
string @9018 gone); `__as__34MediusLobbyWorldPlayerListResponse` (inlined into the templates; no
source).

## Statics

- Removed: GameListPage 0x47543c, RoomListPage 0x475440 (the lists are always asked for from page
  1); the strings @5081 "clan_badge", @5083 "clan_badge_image", @8550 "GAMEPASSWORD", @9018
  "ON_CLIENT_CONNECT", @9952, @9953 (the icons).
- rsaKeyPair is the same object in both (settled: 0x513ab0 / 0x52c190 (release), 128 bytes, 64
  after AccountPubKey); KM_GenerateRSAKeyPair fills rsaKeyPair and rsaKeyPair + 0x40. Unchanged.
- New: RecoverFromNetError's guarded static (0x48e6a8, guard 0x48e6ac (release)); GlobalPasswordFilter
  0x48e608 (no row: inside GlobalSpeedFilter's 4..8; stored by GetGameList 0x34a1c8, read by
  GamePassesFilters 0x34b090 (release)); ServerConnectTime 0x48e674 and JoinRoomTime 0x48e68c
  (write-only clocks); the key-pair guard 0x48e65c (no row: inside uiv_ClanDescription's 4..8);
  the last two are address comments, no `new` mark;
  c_iMissionSequenceMax 0x48cfc4 (12, for std::min); the RTTI records of CUIListBox 0x471730 and C2D
  0x471658 (the dynamic casts); the strings and icon bytes, each named in its function's mark.
- @5104 0x471a60: "No Message" -> "Retrieving messages from server..." (GetAnnouncements).

String literals and tables: every literal load of every zNetMedius.cpp function (138 exact
included; 576 references; `build/release/stage4-w24/strcmp.py`) and every pointer word of the
module's data rows (152; `datastr.py`) compared by bytes. All differences are in deviating
functions and are listed above; the exact rows (LookupMediusCallbackStatus's 40 status names
included) load the same bytes. No jump tables in the file. No exact pair needed an edit.

## Touched outside the module

- `port/compat/include/medius.h`: MediusLobbyWorldPlayerListResponse at the release's 68 bytes;
  MediusGetPolicyResponse's EndOfList; declarations MediusGetLobbyPlayerNames, KM_GetServerKey
  (guess: the name), KM_GenerateRSAKeyPair.
- `port/compat/medius_offline.cpp`: offline stubs for the three calls the release newly makes:
  MediusGetLobbyPlayerNames answers an error and no callback (as MediusGetLobbyPlayers);
  KM_GetServerKey clears the 64-byte key and answers 0 (-1 for NULL, as the release);
  KM_GenerateRSAKeyPair clears both 64-byte halves and answers 0.

## Other modules must follow

- **gamez/zAnim** (`zanim_menu.cpp`): the UI commands UIRefreshGameListInfo 0x1d1050 ->
  `theLobby.RefreshGameInfo(c2d)`, UIGetClanMessages 0x1d2ab0 -> `GetClanMessages(true)`,
  UIGetUsagePolicy 0x1d2ae0 -> `GetUsagePolicy()` (all release). Done (zAnim part C,
  2026-12-04: `stage4-zAnim-c.md`).
- **gamez/zUI**: RequestGameInfo calls `CUIListBox::IsItemVisible(const char *)` (0x3aaa20
  (release)), which the zUI worker declared and defines in `zui_2d.cpp` at the same time (its low
  byte tested: 0 skips the game).
- **gamez/zNetwork part B**: zNetVoice's IAmNewSessionMaster, WorkerThread, Init call
  `theLobby.GetMediusWorldID()`; zNetInitialize's application id is `LOBBY_APPLICATION_ID`'s 97134
  (the macro is zNetMedius.cpp's; part B writes the number).

## Behaviour risks for stage 5

- Offline (the port): AuxInitNetwork still queues CONNECT_ERROR, but the release's
  ConnectErrorStateHandler now disconnects and raises MP_MEDIUS_ERROR "Unable to connect to
  server." on entry: the online menu shows that error instead of only "Connect Failure".
- The lobby encrypts (m_encryption): the key pair and the server key come from the offline stubs
  (zeros).
- RecoverFromNetError with an error of 32 or more reboots through theGame's CRebootState (once).
- The ladder positions count from 0 and show + 1; the clan ranks are asked for one member at a time.
- MediusLobbyWorldPlayerListResponse changed size: anything that still assumed 332 bytes is gone.
- The offline stub of the lobby player names request leaves `PlayerListRequestPending` set,
  exactly as the real library's failure returns do and as the prototype's stub did.

## Corrected on the way, not release changes

None.

## Doubts for the coordinator

- Settled by the coordinator: 0x3d2068 (release) is MediusVersionClient (the prototype's 0x3b2b00:
  a 40-byte copy of the version string, "...1.40.PRE8" at 0x47a800 (release)); 0x432590 (release)
  is a new function of the KM library, directly before KM_GetSoftwareID 0x432630 /
  KM_GetSoftwareKeyPair 0x43263c (release): it copies a 64-byte constant key (0x455c08 (release))
  into the caller's buffer and returns -1 for NULL; its only caller is AuxInitNetwork 0x343f44,
  when theLobby +0x98 is set. Name `KM_GetServerKey`: the user's decision, row 628.
- Settled: rsaKeyPair is the same object in both (above).
- 0x341e40's name (row 69) and the PersistentGame constructor (row 70) are the user's; the other
  names are proposals.

## For part B

- `znet.h` is part A's: the CZOnlineLobby / CZNetGame / CNetClock marks are written; CNetCnf's
  removed members and `zNetInit`'s declaration (line 210) go with part B's rows.
- `LobbyPrepareRequest` no longer calls MediusCreateMessageID; the application id is 97134.
- `CZOnlineLobby::GetMediusWorldID()` (0x33d270 (release)) exists for zNetVoice.
- srcmarks' remaining findings in `gamez/zNetwork` are all part B's (zNetCnf.cpp, zNetDme.cpp,
  zNetVoice.cpp rows and data, `zNetInit`); none is zNetMedius.cpp's or znet.h's own.
