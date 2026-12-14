# The online library where the game calls it (SOCOM 2 prototype lane, stage 2)

The list: the rows of the group `(provider: Medius)` that game code reaches directly on either
side, 181 rows cut from the map by `build/apache-proto/interface/interface.py` (2 exact, 38
deviating of which 33 below the 0.70 line, 12 unsure, 90 new, 39 removed). Pairing by
`tools/release/compare.py --lane apache-proto`; checked by `apache-proto-check-medius-if` on
commit `6a6c07ab`, 2026-12-14. "SOCOM 2" is the tool's release side (`s2_proto.elf`), "SOCOM 1"
its prototype side (`SCUS_971.34`); S2 and S1 in the tables. Every row was read; there is no
separate sample, because all 38 deviating rows were checked one by one.

## The three layers, and how they were settled

- **Medius** (the lobby client; its request functions lie at S2 `0x496300..0x49be50`, S1
  `0x3d0400..0x3d4d00`). SOCOM 2 has "Medius Client Library Version 1.50.0010" (S1: 1.40.PRE8).
  Every request function has one template: terminate the string fields, check the connection,
  store the callback, send the request through the DME send call with the request's length and
  message type. The request length and the `(offset, length)` list of its string fields identify
  the request. Aligned in address order on that signature, the S2 library keeps S1's order
  exactly, with insertions (scripts `reqsig.py` and `align.py` in
  `build/apache-proto/check-medius-if/`). The game's callbacks pass a label string to a report
  function ("ModifyClanMessage", "GetIgnoreList" ...), which confirms most rows.
- **DME** (the network engine; S1 around `0x416600..0x41fa00`), client version 1.32.0050 (S1:
  1.17.S001). In SOCOM 2 every public DME call is a **lock wrapper**: `rt_mutex_lock` on one
  mutex, the old function, `rt_mutex_unlock`. There are 79 of them (136 to 356 bytes) at
  `0x463d70..0x467470`, plus one plain tail call (`0x464d80`). The game and Medius call the
  wrapper; the old code sits behind it, in S1's order, at `0x456cf0..0x463be0` and
  `0x467470..0x467ef8`. Many bodies were reworked: 68 functions now call a connection lookup
  (`0x45fd58`).
- **Game code that the map put in the group**: the map gives a new function its neighbour's
  group. 22 new rows are game code between the lobby and the libraries (`0x44fd40..0x452710`:
  Medius helpers, the friends and ignore lists, LAN play), and 12 are libdbc and libpad2, already
  settled by `apache-proto-check-sce`. The unsure and deviating rows `0x391cf0`, `0x4363c0`,
  `0x442d30` and `0x44fd00` are game functions too.

**The convention used for the DME pairs.** A pair follows the code: the SOCOM 1 function is paired
with the S2 body that carries its code, and the wrapper is new, even where the tool had paired the
wrapper. Where a body is byte-identical to the SOCOM 1 function (`NetSetBufferSize`,
`NetRegisterObjectStart`) no other reading is possible. For the names this means a
question for the review: the game calls the wrapper, so the public name belongs on it. I propose
that each wrapper takes the SOCOM 1 public name and its body an internal name chosen in the review
(the image holds no DME function names); until then the body carries the name through its pair.

**Decided by the user, 2026-12-14.** Each lock wrapper takes the SOCOM 1 public name
(`NetGetClient` = `0x4660e8`), and its wrapped body takes that name with the suffix `_Unlocked`
(`NetGetClient_Unlocked` = `0x456d38`). The suffix is invented: it marks the code that runs under
the caller's lock. The pairs stay as they are (SOCOM 1 function with the body); the naming step
applies the rule.

## Checked rows

Tool's class and similarity as in the list; "missed pair" = a new or removed row whose partner was
found.

| S2 | S1 | S1 name | tool | verdict | reason |
|---|---|---|---|---|---|
| 0x391cf0 | 0x41f958 | NetRegisterApplicationMessage | unsure 0.200 | wrong | new game method in the CZNetwork code (this, id, handler, name) forwarding to the NetRegisterApplicationMessage lock wrapper 0x464798; S1 NetRegisterApplicationMessage is 0x467b08 (0.80, same body) |
| 0x42e310 | 0x432590 | KM_GetServerKey | exact 1.000 | not checked | exact |
| 0x4363c0 | 0x3d0cd0 | MediusSendClanMessage | unsure 0.139 | wrong | game function: refreshes the clan message list through MediusGetAllClanMessages 0x497198 (callback label "GetLeaderMessages"); S1 MediusSendClanMessage is 0x496bd8 |
| 0x442d30 | 0x3d21b8 | MediusCloseBare | unsure 0.375 | wrong | game helper "return a0 == 0", the result check after every Medius request (60+ callers); S1 MediusCloseBare is 0x498318 |
| 0x44fd00 | 0x3d23e0 | MediusDisconnect | deviating 0.293 | wrong | game wrapper: MediusDisconnect 0x498638 if connected, then clears the connection flag and handle; S1 MediusDisconnect is 0x498638 (100 bytes both, calls the NetDisconnect wrapper) |
| 0x44fd40 | - |  | new  | new (game code) | game: MediusUpdate 0x4986a0 or MediusUpdateBare 0x498740 by connection state, else the NetUpdate wrapper; zNetUpdate calls it where S1 called MediusUpdate |
| 0x44fda0 | - |  | new  | new (game code) | game: disconnects if connected, then MediusConnect 0x498360 with the caller's callback; stands at S1's MediusConnect sites (AuxInitNetwork, LobbyServerConnectStateHandler) |
| 0x44fe70 | - |  | new  | new (game code) | game: MediusInitializeBare 0x497f98 with the chat, buddy-invitation ("has invited you to join their friends list.") and error ("MP_MEDIUS_ERROR") callbacks; S1 did this inside AuxInitNetwork |
| 0x44ffa0 | - |  | new  | new (game code) | game: answers a friend request through MediusBuddyAddConfirmation 0x499f70 |
| 0x450010 | - |  | new  | new (game code) | game: 12-byte tail call to 0x450f40 (drops an entry of the friend-confirmation list) |
| 0x450020 | - |  | new  | new (game code) | game: adds a friend through MediusAddToBuddyList 0x499d90 (label "AddToBuddyList") |
| 0x450160 | - |  | new  | new (game code) | game: looks up an account ID for the ignore list through MediusAccountGetID (label "FindIgnoreListPlayerID") |
| 0x4502d0 | - |  | new  | new (game code) | game: refreshes the ignore list through 0x499ff8 (label "GetIgnoreList") |
| 0x4503b0 | - |  | new  | new (game code) | game: removes a player from the ignore list through 0x49a138 (label "RemoveFromIgnoreList") |
| 0x4504d0 | - |  | new  | new (game code) | game: sets the UI variables FriendInfoName, FriendInfoGame, FriendInfoLobby |
| 0x450640 | - |  | new  | new (game code) | game: add-friend by name: checks "MP_PLAYER_IS_FRIEND", then MediusFindPlayer 0x499b08 (label "FindBuddyListPlayerID") |
| 0x450920 | - |  | new  | new (game code) | game: removes a friend through MediusRemoveFromBuddyList 0x499e30 (label "RemoveFromBuddyList") |
| 0x4509d0 | - |  | new  | new (game code) | game: refreshes the friend list through 0x49b990 (label "GetBuddyList") |
| 0x450e90 | - |  | new  | new (game code) | game: name lookup by strcmp over a list (caller 0x43f7c0, the player-info callback) |
| 0x451850 | - |  | new  | new (game code) | game, LAN play: the LAN path of UIGameHasPassword after the "ComeFromLan" test (calls 0x4345b0) |
| 0x4518a0 | - |  | new  | new (game code) | game, LAN play: valves of a LAN session ("mp_locked_game", client count) |
| 0x451ad0 | - |  | new  | new (game code) | game, LAN play: joins a LAN game, sets the game valves ("MaxPlayersValve", "mp_friendly_fire" ...); caller UIJoinMPGame |
| 0x452040 | - |  | new  | new (game code) | game, LAN play: creates a LAN game from the valves ("PasswordValve", "testgame"); caller UICreateMPGame |
| 0x4523b0 | - |  | new  | new (game code) | game, LAN play: refreshes the LAN game list; caller UIRefreshGameList |
| 0x4524d0 | - |  | new  | new (game code) | game, LAN play: small helper of the online/LAN UI (calls 0x42fc80, 0x434900) |
| 0x452510 | - |  | new  | new (game code) | game, LAN play, it seems: allocates a game list and registers the callback 0x4525d0, which fills MediusGameListResponse entries from network addresses |
| 0x452710 | - |  | new  | new (game code) | game: "ComeFromLan" valve test (LAN or online menus); 19 UI callers |
| 0x4527c0 | - |  | new  | not this library | libdbc (sceDbcInit); settled by apache-proto-check-sce |
| 0x452a00 | - |  | new  | not this library | libdbc; settled by apache-proto-check-sce |
| 0x453678 | - |  | new  | not this library | libpad2; settled by apache-proto-check-sce |
| 0x4536f8 | - |  | new  | not this library | libpad2; settled by apache-proto-check-sce |
| 0x4537e8 | - |  | new  | not this library | libpad2; settled by apache-proto-check-sce |
| 0x453828 | - |  | new  | not this library | libpad2; settled by apache-proto-check-sce |
| 0x453890 | - |  | new  | not this library | libpad2; settled by apache-proto-check-sce |
| 0x453998 | - |  | new  | not this library | libpad2; settled by apache-proto-check-sce |
| 0x4539f0 | - |  | new  | not this library | libpad2; settled by apache-proto-check-sce |
| 0x453ac8 | - |  | new  | not this library | libpad2; settled by apache-proto-check-sce |
| 0x453b98 | - |  | new  | not this library | libpad2; settled by apache-proto-check-sce |
| 0x453cd8 | - |  | new  | not this library | libpad2; settled by apache-proto-check-sce |
| 0x456d38 | 0x416608 | NetGetClient | deviating 0.222 | confirmed | DME body; slot after NetInitializeClients; its lock wrapper 0x4660e8 is called at zNetGetGameClient's NetGetClient site |
| 0x4573d0 | 0x416be8 | NetSetMyClientObject | unsure 0.404 | confirmed | DME body; slot between NetClientJoins and NetClientLeaves; same callees in order (NetGetClient, NetGetObject, NetSendMyClientUpdate); wrapper 0x466aa0 |
| 0x458740 | 0x417c60 | NetGetObject | deviating 0.276 | confirmed | DME body; its wrapper 0x465ee0 stands at every S1 NetGetObject call site (zNetGetObject, zNetUpdate, zNetRemoteObjectUpdateCallback, CZSealState) |
| 0x45a030 | 0x419278 | NetInitialize | unsure 0.294 | confirmed | DME body; callee order (NetGetClientVersion, NetResetTime, RegisterDMEmessages, NetInitializeClients, rt_msg_client_startup ...); wrapper 0x463d70 at zNetInitialize's site |
| 0x463d10 | 0x419228 | NetSetDefaultInitializeParams | deviating 0.558 | confirmed | same call site in zNetInitialize, KM_GetSoftwareID; not wrapped (0.605 / ops 0.837) |
| 0x463d70 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetInitialize (body 0x45a030); also creates the DME mutex |
| 0x463ed8 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetClose (body 0x45fa48) |
| 0x4642a0 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRegisterMessageStart (body 0x4675c0, now an empty stub) |
| 0x464328 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetMessageField (body 0x4675c8, now an empty stub) |
| 0x4643f0 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRegisterObjectStart (body 0x4675d0) |
| 0x464478 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetObjectField (body 0x4675f8) |
| 0x464560 | 0x41f650 | NetRegisterStructure | deviating 0.210 | wrong | the lock wrapper; S1 NetRegisterStructure's code is 0x467848 (0.709 / ops 0.854), and RegisterChildStructure is 0x467738 (0.815 / 0.969), not 0x467848 |
| 0x464618 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRegisterRemoteObjectCallback (body 0x467b28) |
| 0x464b20 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSendApplicationMessage (body 0x4595e0) |
| 0x464d80 | - |  | new  | new (library) | public NetRegisterMallocFreeCallbacks entry: a tail call to the exact body 0x4581f0, no lock |
| 0x464e40 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSetDefaultConnectParams (body 0x45ae00) |
| 0x464ed8 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetConnect (body 0x45ae80) |
| 0x464f80 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSetDefaultHostPeerToPeerParams (body 0x45b918); the game now hosts peer-to-peer (caller 0x391eb0) |
| 0x465018 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetHostPeerToPeer (body 0x45b978) |
| 0x465480 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45c218, a new defaults call before NetJoin (zNetJoin calls it first, like NetSetDefaultConnectParams before NetConnect; guess NetSetDefaultJoinParams) |
| 0x465518 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetJoin (0x45c290, a new front that calls the S1 NetJoin code 0x45c2f8) |
| 0x465658 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetPing (body 0x45cbb8); at the NetPing site of the LobbyReadyToConnect handler |
| 0x4657b8 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetCreateObject (body 0x45d190) |
| 0x465c40 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSendObjectFullUpdate (body 0x45dfb0, paired by the tool) |
| 0x465ee0 | 0x417cf0 | NetGetLocalTime | unsure 0.259 | wrong | lock wrapper of NetGetObject 0x458740, called at the S1 NetGetObject sites; S1 NetGetLocalTime is 0x4588a0 (0.759), wrapper 0x4664d8 at zNetUpdate's NetGetLocalTime site |
| 0x4660e8 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetClient (body 0x456d38) |
| 0x4661a0 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetMyIpAddress (body 0x458320) |
| 0x466388 | 0x4177d8 | NetGetMyClientIndex | unsure 0.113 | wrong | the lock wrapper (at the NetGetMyClientIndex sites); the S1 code is 0x458010 |
| 0x4664d8 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetLocalTime (body 0x4588a0) |
| 0x466570 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetTime (body 0x4588e0) |
| 0x466608 | 0x417d40 | NetGetSessionMasterClientIndex | unsure 0.042 | wrong | the lock wrapper (at the NetGetSessionMasterClientIndex site); the S1 code is 0x458908 |
| 0x4666b0 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetConnectStatus (body 0x458970); new use by the game (0x391eb0) |
| 0x466758 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetValidClientCount (body 0x4589d8) |
| 0x4669f8 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSetBufferSize (body 0x457bc8) |
| 0x466b38 | 0x418b90 | NetFreeObject | deviating 0.261 | wrong | the lock wrapper (at RemoveNetSeal's NetFreeObject site); the S1 code is 0x459a18 (0.430 / 0.658; NetGetObject, NetFreeRemoteObject) |
| 0x466c58 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRequestObjectPrivateOwnership (body 0x45d8c8, paired by the tool); reached through the 8-byte game forwarder 0x391d10 |
| 0x466cf0 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetReleaseObjectPrivateOwnership (body 0x45d9f0); reached through the game forwarder 0x391d00 |
| 0x466d88 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetUpdate (body 0x45f640) |
| 0x466ea8 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetTick (body 0x45f610) |
| 0x466f30 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetLeave (body 0x45c738) |
| 0x466fc8 | - |  | new  | new (library) | DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetDisconnect (body 0x45f8a8) |
| 0x467060 | - |  | new  | new (library) | DME voice-channel call, lock wrapper of 0x47f360 (new; no S1 counterpart); callers the new headset code 0x3949f0, 0x394ab0 |
| 0x4671b0 | - |  | new  | new (library) | DME voice-channel call, lock wrapper of 0x47f4c0 (new); caller the headset controller 0x393990 |
| 0x467268 | - |  | new  | new (library) | DME voice-channel call, lock wrapper of 0x47f5d0 (new); callers 0x394560, 0x3949f0, 0x394ab0 |
| 0x467320 | - |  | new  | new (library) | DME voice-channel call, lock wrapper of 0x47f728 (new); caller 0x393990 |
| 0x4673c8 | - |  | new  | new (library) | DME voice-channel call, lock wrapper of 0x47f7b0 (new); caller 0x393990 |
| 0x4730b8 | 0x40e6e0 | KM_GenerateRSAKeyPair | deviating 0.690 | confirmed | InitializePRNG, RSAGenerateKeyPair; caller GetKeyPair (exact pair) |
| 0x496388 | 0x3d0468 | MediusCreateClan | deviating 0.682 | confirmed | Medius request: 76-byte message, same string fields, S1 order; callback label "MediusCreateClan" |
| 0x496430 | 0x3d0514 | MediusDisbandClan | deviating 0.633 | confirmed | request 44 bytes, order, caller DisbandClan |
| 0x496618 | 0x3d0700 | MediusTransferClanLeadership | deviating 0.682 | confirmed | request 76 bytes, order, label "TransferClanLeadership" |
| 0x4966c0 | 0x3d07ac | MediusAddPlayerToClan | deviating 0.682 | confirmed | request 244 bytes, order, label "MediusAddPlayerToClan" |
| 0x496768 | 0x3d0858 | MediusRemovePlayerFromClan | deviating 0.633 | confirmed | request 48 bytes, order, label "MediusRemovePlayerFromClan" |
| 0x496808 | 0x3d08f8 | MediusInvitePlayerToClan | deviating 0.682 | confirmed | request 244 bytes, order, label "MediusInvitePlayerToClanInvitation" |
| 0x4968b0 | 0x3d09a4 | MediusCheckMyClanInvitations | deviating 0.633 | confirmed | request 48 bytes, order, label "CheckMyClanInvitations" |
| 0x496950 | 0x3d0a44 | MediusGetClanInvitationsSent | deviating 0.633 | confirmed | request 48 bytes, order, label "MediusGetClanInvitationsSent" |
| 0x4969f0 | 0x3d0ae4 | MediusRespondToClanInvitation | deviating 0.682 | confirmed | request 248 bytes, order, label "RespondToClanInvitation" |
| 0x496a98 | 0x3d0b90 | MediusRevokeClanInvitation | deviating 0.633 | confirmed | request 44 bytes, order, label "MediusRevokePlayerInvitation" |
| 0x496b38 | 0x3d0c30 | MediusGetMyClanMessages | deviating 0.633 | confirmed | request 52 bytes, order, label "GetMyClanMessages" |
| 0x496bd8 | 0x3d148c | MediusGetClanMemberList | deviating 0.585 | wrong | it is MediusSendClanMessage (S1 0x3d0cd0): 238-byte request with a 200-byte text at +38, S1 order, label "SendClanMessage"; S1 MediusGetClanMemberList is 0x497380 (44 bytes) |
| 0x496c80 | - |  | new  | missed pair with 0x3d0d7c | MediusModifyClanMessage: 244-byte request in S1 order, label "ModifyClanMessage" |
| 0x496d28 | - |  | new  | missed pair with 0x3d0e28 | MediusDeleteClanMessage: 44-byte request in S1 order, label "DeleteClanMessage" |
| 0x497058 | 0x3d1160 | MediusGetMyClans | deviating 0.633 | confirmed | request 48 bytes, order, label "GetMyClans" |
| 0x4972d8 | 0x3d13e0 | MediusUpdateClanStats | deviating 0.682 | confirmed | request 300 bytes, order, label "MediusUpdateClanStats" |
| 0x497420 | - |  | new  | new (library) | new request (40 bytes, message ID only) after the clan block; labels "GetClanLadderList", "ClanLadderLeaders" (guess MediusClanLadderList) |
| 0x4974b0 | - |  | new  | new (library) | new request (36 bytes); labels "GetClanLadderRanking", "ClanLadderRanking" (guess MediusClanLadderPosition) |
| 0x497540 | - |  | new  | new (library) | new request (36 bytes) that GetClanRoster now makes instead of MediusGetClanMemberList; label "MemberListRequest" (guess MediusGetClanMemberList_ExtraInfo) |
| 0x498070 | 0x417da0 | NetGetBuildTimeStamp | exact 1.000 | wrong | it is MediusGetBuildTimeStamp (S1 0x3d1f44): format without "Time of build:", between MediusInitializeBare and MediusVersionClient as in S1, called at AuxInitNetwork's MediusGetBuildTimeStamp site; S1 NetGetBuildTimeStamp is 0x463be0 ("Time of build:") |
| 0x498198 | - |  | new  | missed pair with 0x3d2068 | MediusVersionClient: copies the version string ("Medius Client Library Version 1.50.0010"), S1 order, AuxInitNetwork's site |
| 0x4981c8 | 0x3d2090 | MediusVersionServer | unsure 0.483 | confirmed | request 38 bytes, S1 order, SessionBegin handler and cbLobbyServerConnect on both sides |
| 0x4988e0 | 0x3d25a8 | MediusUpdateClientState | unsure 0.388 | confirmed | request 24 bytes, S1 order, LobbyReadyToConnect handler and cbLobbyServerConnect on both sides |
| 0x498968 | - |  | new  | missed pair with 0x3d262c | MediusSessionBegin: 28-byte request, S1 order, at the SessionBegin handler's MediusSessionBegin site (label "SessionBegin") |
| 0x498a08 | 0x3d26c4 | MediusSessionEnd | deviating 0.524 | confirmed | request 38 bytes, order, label "SessionEnd" |
| 0x498b40 | 0x3d2768 | MediusAccountLogin | deviating 0.725 | confirmed | request 102 bytes, order, label "AccountLogin" |
| 0x498d38 | 0x3d2960 | MediusAccountRegistration | deviating 0.725 | confirmed | request 108 bytes, order, label "AccountRegistration" |
| 0x498ea8 | - |  | new  | missed pair with 0x3d2ad0 | MediusAccountUpdateStats: 294-byte request (256-byte stats at +38), S1 order, label "MediusUpdateAccountStats" |
| 0x4991b0 | - |  | new  | missed pair with 0x3d2dd8 | MediusCreateGame: S1 slot, at the CreateNewGame handler's site (label "CreateGame"); the request grew from 176 to 208 bytes (one more 32-byte string) |
| 0x499270 | 0x3d2e90 | MediusTextFilter | deviating 0.706 | confirmed | request 108 bytes, order, Censor and CreateClan on both sides |
| 0x499438 | - |  | new  | missed pair with 0x3d305c | MediusCreateChannel: S1 slot, label "CreateRoom"; request 144 to 148 bytes |
| 0x4994f0 | - |  | new  | missed pair with 0x3d3114 | MediusJoinGame: S1 slot, label "JoinGame"; request 128 to 196 bytes |
| 0x499600 | 0x3d3228 | MediusJoinChannel | deviating 0.706 | confirmed | request 76 bytes, order, label "JoinRoom" |
| 0x499888 | 0x3d34b4 | MediusGetGamePlayers | deviating 0.658 | confirmed | request 44 bytes, order, label "MediusGetGamePlayers" |
| 0x499928 | - |  | new  | missed pair with 0x3d3554 | MediusGetPlayerInfo: 44-byte request in S1 order; labels "MediusGetPlayerStats" (S1's cbGetPlayerStats took a MediusPlayerInfoResponse) |
| 0x499b08 | - |  | new  | missed pair with 0x3d3734 | MediusFindPlayer: 80-byte request in S1 order; labels "FindChatPlayerID", "FindBuddyListPlayerID" |
| 0x499bb0 | 0x3d37e0 | MediusFindWorldByName | deviating 0.706 | confirmed | request 108 bytes, order, labels "FindRoomByName", "FindGameByName" |
| 0x499c58 | - |  | new  | missed pair with 0x3d388c | MediusSendChatMessage: 112-byte request (64-byte text at +48) in S1 order |
| 0x49a1d8 | 0x3d3c30 | MediusGetPolicy | deviating 0.658 | confirmed | request 44 bytes, order after three new ignore-list requests, label "GetPolicyRequest" |
| 0x49a278 | - |  | new  | missed pair with 0x3d3cd0 | MediusSendPlayerReport: 280-byte request, at the LobbyReadyToConnect handler's site (256-byte argument) |
| 0x49a2f8 | - |  | new  | missed pair with 0x3d3d5c | MediusSendWorldReport: 384-byte request, the next site of the same handler |
| 0x49a380 | 0x3d3df4 | MediusSendEndGameReport | deviating 0.667 | confirmed | request 124 bytes, order, caller SendEndGameReport |
| 0x49a418 | 0x3d3e8c | MediusGetAnnouncements | deviating 0.658 | confirmed | request 44 bytes, order, label "MediusGetAnnouncements" |
| 0x49a558 | 0x3d3fcc | MediusSetGameListFilter | deviating 0.658 | confirmed | request 52 bytes, order, label "SetGameListFilter" |
| 0x49a5f8 | 0x3d406c | MediusClearGameListFilter | deviating 0.658 | confirmed | request 44 bytes, order, label "GetRandomGame::ClearGameListFilter" |
| 0x49a980 | 0x3d440c | MediusBanPlayer | deviating 0.658 | confirmed | request 56 bytes, order, label "BanSelfFromGame" |
| 0x49aa20 | 0x3d44ac | MediusAccountGetID | deviating 0.658 | confirmed | request 70 bytes, order, InvitePlayerToClan on both sides |
| 0x49ac00 | 0x3d468c | MediusGetLastNetUpdateError | unsure 0.333 | confirmed | 12 bytes, operations 1.000, S1 order, zNetUpdate on both sides |
| 0x49b348 | 0x3d4ca4 | MediusSetDefaultConnectInfo | unsure 0.250 | confirmed | S1 order (after MediusGetErrorCodeString), AuxInitNetwork's call with the same arguments; now also sets the DME connect defaults |
| 0x49ba20 | - |  | new  | new (library) | new request (28 bytes); labels "GetTotalRankings", "PlayerTotal", "TotalClans" (guess MediusGetTotalRankings) |
| 0x49bab0 | - |  | new  | new (library) | new request (28 bytes) for the lobby player list ("Retrieving player list from server..."); unnamed |
| 0x49bb40 | 0x3d32d4 | MediusGetGames | deviating 0.553 | wrong | a new request (26 bytes, message ID only) at GetGameList's place; S1 MediusGetGames is 0x4996a8 (48 bytes, 0.658) |
| 0x49bbd0 | 0x3d3374 | MediusGetChannels | deviating 0.553 | wrong | a new request (26 bytes) at GetRoomList's place; S1 MediusGetChannels is 0x499748 (42 bytes) |
| 0x49bc60 | - |  | new  | new (library) | new request (40 bytes); labels "GetLadderInfo", "GetLadderLeaders" (guess MediusLadderList_ExtraInfo) |
| 0x49bcf0 | 0x3d4698 | MediusLadderPosition | deviating 0.553 | wrong | a new request (36 bytes) at GetLadderInfo's place; S1 MediusLadderPosition is 0x49ac10 (56 bytes, 0.658) |
| 0x49bd80 | - |  | new  | new (library) | new request (88 bytes); labels "MediusUpdateClanRanking", "MediusUpdateLadderRanking" (guess MediusUpdateLadderStatsWide) |
| - | 0x3d1e7c | MediusInitializeBare | removed  | missed pair with 0x497f98 | MediusInitializeBare: same callees (processing state, NetGetLocalTime, RegisterPackets); called by the game helper 0x44fe70 with the S1 callbacks' counterparts |
| - | 0x3d1f44 | MediusGetBuildTimeStamp | removed  | missed pair with 0x498070 | MediusGetBuildTimeStamp: masked-equal to NetGetBuildTimeStamp but with this function's format string, slot and call site (the map had paired it exact with NetGetBuildTimeStamp) |
| - | 0x3d2068 | MediusVersionClient | removed  | missed pair with 0x498198 | MediusVersionClient: version string, slot, AuxInitNetwork's site |
| - | 0x3d21e0 | MediusConnect | removed  | missed pair with 0x498360 | MediusConnect: same callee order (NetSetDefaultConnectParams, Set/ClearClientConnectCallback, MediusLocalConnectCallback, NetConnect), reached through the game helper 0x44fda0 |
| - | 0x3d2444 | MediusUpdate | removed  | missed pair with 0x4986a0 | MediusUpdate: NetGetLocalTime, MediusCheckRequestQueue, NetUpdate (ops 0.786); reached through the game helper 0x44fd40 |
| - | 0x3d262c | MediusSessionBegin | removed  | missed pair with 0x498968 | MediusSessionBegin: see the new row |
| - | 0x3d2ad0 | MediusAccountUpdateStats | removed  | missed pair with 0x498ea8 | MediusAccountUpdateStats: see the new row |
| - | 0x3d2dd8 | MediusCreateGame | removed  | missed pair with 0x4991b0 | MediusCreateGame: see the new row |
| - | 0x3d305c | MediusCreateChannel | removed  | missed pair with 0x499438 | MediusCreateChannel: see the new row |
| - | 0x3d3114 | MediusJoinGame | removed  | missed pair with 0x4994f0 | MediusJoinGame: see the new row |
| - | 0x3d3554 | MediusGetPlayerInfo | removed  | missed pair with 0x499928 | MediusGetPlayerInfo: see the new row |
| - | 0x3d35f4 | MediusGetGameInfo | removed  | missed pair with 0x4999c8 | MediusGetGameInfo: 44-byte request in S1 order between GetPlayerInfo and GetChannelInfo; no S2 game caller |
| - | 0x3d3694 | MediusGetChannelInfo | removed  | missed pair with 0x499a68 | MediusGetChannelInfo: 44-byte request in S1 order; no S2 game caller |
| - | 0x3d388c | MediusSendChatMessage | removed  | missed pair with 0x499c58 | MediusSendChatMessage: see the new row |
| - | 0x3d3cd0 | MediusSendPlayerReport | removed  | missed pair with 0x49a278 | MediusSendPlayerReport: see the new row |
| - | 0x3d3d5c | MediusSendWorldReport | removed  | missed pair with 0x49a2f8 | MediusSendWorldReport: see the new row |
| - | 0x3d436c | MediusGetWorldSecurityLevel | removed  | missed pair with 0x49a8e0 | MediusGetWorldSecurityLevel: 48-byte request in S1 order (after GetMyIP); no S2 game caller |
| - | 0x3d4738 | MediusLadderList | removed  | missed pair with 0x49ad50 | MediusLadderList: 60-byte request in S1 order; no S2 game caller (the game uses 0x49bc60) |
| - | 0x3d47d8 | MediusChatToggleFilter | removed  | missed pair with 0x49adf0 | MediusChatToggleFilter: 44-byte request in S1 order; the LobbyReadyToConnect handler no longer calls it |
| - | 0x4173b8 | NetSetBufferSize | removed  | missed pair with 0x457bc8 | NetSetBufferSize: identical (24 bytes), same slot; wrapper 0x4669f8 at zNetInitialize's site (8192, 0x8000) |
| - | 0x4179d8 | NetGetMyIpAddress | removed  | missed pair with 0x458320 | NetGetMyIpAddress: slot after NetIpBinaryToString; wrapper 0x4661a0 at zNetInitialize's site |
| - | 0x417d28 | NetGetTime | removed  | missed pair with 0x4588e0 | NetGetTime: slot; wrapper 0x466570 at zNetUpdate's NetGetTime site |
| - | 0x417d80 | NetGetValidClientCount | removed  | missed pair with 0x4589d8 | NetGetValidClientCount: rewritten (counts valid entries of a 256-slot table); slot; wrapper 0x466758 at zNetGetValidGameClientCount's site |
| - | 0x418890 | NetSendApplicationMessage | removed  | missed pair with 0x4595e0 | NetSendApplicationMessage: calls the NetSendMessage code 0x459170 as S1 calls NetSendMessage; wrapper 0x464b20 at zNetSendApplicationMessage's site |
| - | 0x419df0 | NetSetDefaultConnectParams | removed  | missed pair with 0x45ae00 | NetSetDefaultConnectParams: 0.542 / ops 0.780; wrapper 0x464e40 at zNetConnect's first site |
| - | 0x419e60 | NetConnect | removed  | missed pair with 0x45ae80 | NetConnect: dispatches to the TCP (0x45af70) and UDP (0x45b488) connects like S1; wrapper 0x464ed8 at zNetConnect's site |
| - | 0x41aa18 | NetJoin | removed  | missed pair with 0x45c2f8 | NetJoin: callee order (NetCreateClient, strncpy, NetSendDmeMessage, MyClientJoins, NetGetLocalTime x2, NetUpdate); reached through the new front 0x45c290 and wrapper 0x465518 |
| - | 0x41acd0 | NetLeave | removed  | missed pair with 0x45c738 | NetLeave: NetFreeAllObjects, NetFreeClients as in S1; slot; wrapper 0x466f30 at zNetLeaveAndDisconnect's NetLeave site |
| - | 0x41aff8 | NetPing | removed  | missed pair with 0x45cbb8 | NetPing: FindFreePingSlot, NetSendMessage, NetGetLocalTime; slot; wrapper 0x465658 at the LobbyReadyToConnect handler's NetPing site |
| - | 0x41b3a0 | NetCreateObject | removed  | missed pair with 0x45d190 | NetCreateObject: NetGetClient, DMEmalloc, strncpy, memcpy; slot after NetRequestCreateRemoteNamedObject; wrapper 0x4657b8 at zNetCreateObject's site |
| - | 0x41ccf8 | NetTick | removed  | missed pair with 0x45f610 | NetTick: 0.762 / 0.857; wrapper 0x466ea8 at zNetTick's site |
| - | 0x41cd20 | NetUpdate | removed  | missed pair with 0x45f640 | NetUpdate: ops 0.582, SendClientNetObjectUpdates; wrapper 0x466d88 at zNetUpdate's NetUpdate site |
| - | 0x41cf80 | NetDisconnect | removed  | missed pair with 0x45f8a8 | NetDisconnect: rt_time_start, NetMapMsgClientError, rt_time_elapsed, DmeToRtMsgConnectionIndex, rt_msg_client_disconnect; wrapper 0x466fc8 |
| - | 0x41d1c8 | NetClose | removed  | missed pair with 0x45fa48 | NetClose: NetDisconnect, NetFreeAllObjects, NetFreeAllClients, NetFreeClientPointers, DmeFree, rt_msg_client_shutdown; wrapper 0x463ed8 at zNetInitialize's NetClose site |
| - | 0x41f408 | NetRegisterMessageStart | removed  | missed pair with 0x4675c0 | NetRegisterMessageStart: emptied to "return 0"; slot; wrapper 0x4642a0 at every DMERegister site (twin of 0x4675c8, told apart by the wrappers) |
| - | 0x41f430 | NetMessageField | removed  | missed pair with 0x4675c8 | NetMessageField: emptied to "return 0"; slot; wrapper 0x464328 at every NetMessageField site |
| - | 0x41f480 | NetRegisterObjectStart | removed  | missed pair with 0x4675d0 | NetRegisterObjectStart: identical (36 bytes); wrapper 0x4643f0 at the zNetRegister* sites |
| - | 0x41f4a8 | NetObjectField | removed  | missed pair with 0x4675f8 | NetObjectField: slot; wrapper 0x464478 at the same zNetRegister* sites with the same arguments |
| - | 0x41f978 | NetRegisterRemoteObjectCallback | removed  | missed pair with 0x467b28 | NetRegisterRemoteObjectCallback: 0.541 / ops 0.811; wrapper 0x464618 at zNetRegisterRemoteObjectCallback's site |

## Settled pairs

For `docs/apache-proto/settled-pairs.tsv`. The rows marked "(outside the list)" are partners
that the list's rows depend on or that the same alignment settles; none of the addresses was
settled before (checked against the file).

```tsv
release	prototype	basis	checker	date
0x44fd40	new	game: MediusUpdate 0x4986a0 or MediusUpdateBare 0x498740 by connection state, else the NetUpdate wrapper; zNetUpdate calls it where S1 called MediusUpdate	apache-proto-check-medius-if	2026-12-14
0x44fda0	new	game: disconnects if connected, then MediusConnect 0x498360 with the caller's callback; stands at S1's MediusConnect sites (AuxInitNetwork, LobbyServerConnectStateHandler)	apache-proto-check-medius-if	2026-12-14
0x44fe70	new	game: MediusInitializeBare 0x497f98 with the chat, buddy-invitation ("has invited you to join their friends list.") and error ("MP_MEDIUS_ERROR") callbacks; S1 did this inside AuxInitNetwork	apache-proto-check-medius-if	2026-12-14
0x44ffa0	new	game: answers a friend request through MediusBuddyAddConfirmation 0x499f70	apache-proto-check-medius-if	2026-12-14
0x450010	new	game: 12-byte tail call to 0x450f40 (drops an entry of the friend-confirmation list)	apache-proto-check-medius-if	2026-12-14
0x450020	new	game: adds a friend through MediusAddToBuddyList 0x499d90 (label "AddToBuddyList")	apache-proto-check-medius-if	2026-12-14
0x450160	new	game: looks up an account ID for the ignore list through MediusAccountGetID (label "FindIgnoreListPlayerID")	apache-proto-check-medius-if	2026-12-14
0x4502d0	new	game: refreshes the ignore list through 0x499ff8 (label "GetIgnoreList")	apache-proto-check-medius-if	2026-12-14
0x4503b0	new	game: removes a player from the ignore list through 0x49a138 (label "RemoveFromIgnoreList")	apache-proto-check-medius-if	2026-12-14
0x4504d0	new	game: sets the UI variables FriendInfoName, FriendInfoGame, FriendInfoLobby	apache-proto-check-medius-if	2026-12-14
0x450640	new	game: add-friend by name: checks "MP_PLAYER_IS_FRIEND", then MediusFindPlayer 0x499b08 (label "FindBuddyListPlayerID")	apache-proto-check-medius-if	2026-12-14
0x450920	new	game: removes a friend through MediusRemoveFromBuddyList 0x499e30 (label "RemoveFromBuddyList")	apache-proto-check-medius-if	2026-12-14
0x4509d0	new	game: refreshes the friend list through 0x49b990 (label "GetBuddyList")	apache-proto-check-medius-if	2026-12-14
0x450e90	new	game: name lookup by strcmp over a list (caller 0x43f7c0, the player-info callback)	apache-proto-check-medius-if	2026-12-14
0x451850	new	game, LAN play: the LAN path of UIGameHasPassword after the "ComeFromLan" test (calls 0x4345b0)	apache-proto-check-medius-if	2026-12-14
0x4518a0	new	game, LAN play: valves of a LAN session ("mp_locked_game", client count)	apache-proto-check-medius-if	2026-12-14
0x451ad0	new	game, LAN play: joins a LAN game, sets the game valves ("MaxPlayersValve", "mp_friendly_fire" ...); caller UIJoinMPGame	apache-proto-check-medius-if	2026-12-14
0x452040	new	game, LAN play: creates a LAN game from the valves ("PasswordValve", "testgame"); caller UICreateMPGame	apache-proto-check-medius-if	2026-12-14
0x4523b0	new	game, LAN play: refreshes the LAN game list; caller UIRefreshGameList	apache-proto-check-medius-if	2026-12-14
0x4524d0	new	game, LAN play: small helper of the online/LAN UI (calls 0x42fc80, 0x434900)	apache-proto-check-medius-if	2026-12-14
0x452510	new	game, LAN play, it seems: allocates a game list and registers the callback 0x4525d0, which fills MediusGameListResponse entries from network addresses	apache-proto-check-medius-if	2026-12-14
0x452710	new	game: "ComeFromLan" valve test (LAN or online menus); 19 UI callers	apache-proto-check-medius-if	2026-12-14
0x456d38	0x416608	NetGetClient: DME body; slot after NetInitializeClients; its lock wrapper 0x4660e8 is called at zNetGetGameClient's NetGetClient site	apache-proto-check-medius-if	2026-12-14
0x4573d0	0x416be8	NetSetMyClientObject: DME body; slot between NetClientJoins and NetClientLeaves; same callees in order (NetGetClient, NetGetObject, NetSendMyClientUpdate); wrapper 0x466aa0	apache-proto-check-medius-if	2026-12-14
0x458740	0x417c60	NetGetObject: DME body; its wrapper 0x465ee0 stands at every S1 NetGetObject call site (zNetGetObject, zNetUpdate, zNetRemoteObjectUpdateCallback, CZSealState)	apache-proto-check-medius-if	2026-12-14
0x45a030	0x419278	NetInitialize: DME body; callee order (NetGetClientVersion, NetResetTime, RegisterDMEmessages, NetInitializeClients, rt_msg_client_startup ...); wrapper 0x463d70 at zNetInitialize's site	apache-proto-check-medius-if	2026-12-14
0x463d10	0x419228	NetSetDefaultInitializeParams: same call site in zNetInitialize, KM_GetSoftwareID; not wrapped (0.605 / ops 0.837)	apache-proto-check-medius-if	2026-12-14
0x463d70	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetInitialize (body 0x45a030); also creates the DME mutex	apache-proto-check-medius-if	2026-12-14
0x463ed8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetClose (body 0x45fa48)	apache-proto-check-medius-if	2026-12-14
0x4642a0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRegisterMessageStart (body 0x4675c0, now an empty stub)	apache-proto-check-medius-if	2026-12-14
0x464328	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetMessageField (body 0x4675c8, now an empty stub)	apache-proto-check-medius-if	2026-12-14
0x4643f0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRegisterObjectStart (body 0x4675d0)	apache-proto-check-medius-if	2026-12-14
0x464478	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetObjectField (body 0x4675f8)	apache-proto-check-medius-if	2026-12-14
0x464618	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRegisterRemoteObjectCallback (body 0x467b28)	apache-proto-check-medius-if	2026-12-14
0x464b20	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSendApplicationMessage (body 0x4595e0)	apache-proto-check-medius-if	2026-12-14
0x464d80	new	public NetRegisterMallocFreeCallbacks entry: a tail call to the exact body 0x4581f0, no lock	apache-proto-check-medius-if	2026-12-14
0x464e40	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSetDefaultConnectParams (body 0x45ae00)	apache-proto-check-medius-if	2026-12-14
0x464ed8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetConnect (body 0x45ae80)	apache-proto-check-medius-if	2026-12-14
0x464f80	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSetDefaultHostPeerToPeerParams (body 0x45b918); the game now hosts peer-to-peer (caller 0x391eb0)	apache-proto-check-medius-if	2026-12-14
0x465018	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetHostPeerToPeer (body 0x45b978)	apache-proto-check-medius-if	2026-12-14
0x465480	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45c218, a new defaults call before NetJoin (zNetJoin calls it first, like NetSetDefaultConnectParams before NetConnect; guess NetSetDefaultJoinParams)	apache-proto-check-medius-if	2026-12-14
0x465518	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetJoin (0x45c290, a new front that calls the S1 NetJoin code 0x45c2f8)	apache-proto-check-medius-if	2026-12-14
0x465658	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetPing (body 0x45cbb8); at the NetPing site of the LobbyReadyToConnect handler	apache-proto-check-medius-if	2026-12-14
0x4657b8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetCreateObject (body 0x45d190)	apache-proto-check-medius-if	2026-12-14
0x465c40	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSendObjectFullUpdate (body 0x45dfb0, paired by the tool)	apache-proto-check-medius-if	2026-12-14
0x4660e8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetClient (body 0x456d38)	apache-proto-check-medius-if	2026-12-14
0x4661a0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetMyIpAddress (body 0x458320)	apache-proto-check-medius-if	2026-12-14
0x4664d8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetLocalTime (body 0x4588a0)	apache-proto-check-medius-if	2026-12-14
0x466570	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetTime (body 0x4588e0)	apache-proto-check-medius-if	2026-12-14
0x4666b0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetConnectStatus (body 0x458970); new use by the game (0x391eb0)	apache-proto-check-medius-if	2026-12-14
0x466758	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetValidClientCount (body 0x4589d8)	apache-proto-check-medius-if	2026-12-14
0x4669f8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSetBufferSize (body 0x457bc8)	apache-proto-check-medius-if	2026-12-14
0x466c58	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRequestObjectPrivateOwnership (body 0x45d8c8, paired by the tool); reached through the 8-byte game forwarder 0x391d10	apache-proto-check-medius-if	2026-12-14
0x466cf0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetReleaseObjectPrivateOwnership (body 0x45d9f0); reached through the game forwarder 0x391d00	apache-proto-check-medius-if	2026-12-14
0x466d88	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetUpdate (body 0x45f640)	apache-proto-check-medius-if	2026-12-14
0x466ea8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetTick (body 0x45f610)	apache-proto-check-medius-if	2026-12-14
0x466f30	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetLeave (body 0x45c738)	apache-proto-check-medius-if	2026-12-14
0x466fc8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetDisconnect (body 0x45f8a8)	apache-proto-check-medius-if	2026-12-14
0x467060	new	DME voice-channel call, lock wrapper of 0x47f360 (new; no S1 counterpart); callers the new headset code 0x3949f0, 0x394ab0	apache-proto-check-medius-if	2026-12-14
0x4671b0	new	DME voice-channel call, lock wrapper of 0x47f4c0 (new); caller the headset controller 0x393990	apache-proto-check-medius-if	2026-12-14
0x467268	new	DME voice-channel call, lock wrapper of 0x47f5d0 (new); callers 0x394560, 0x3949f0, 0x394ab0	apache-proto-check-medius-if	2026-12-14
0x467320	new	DME voice-channel call, lock wrapper of 0x47f728 (new); caller 0x393990	apache-proto-check-medius-if	2026-12-14
0x4673c8	new	DME voice-channel call, lock wrapper of 0x47f7b0 (new); caller 0x393990	apache-proto-check-medius-if	2026-12-14
0x4730b8	0x40e6e0	KM_GenerateRSAKeyPair: InitializePRNG, RSAGenerateKeyPair; caller GetKeyPair (exact pair)	apache-proto-check-medius-if	2026-12-14
0x496388	0x3d0468	MediusCreateClan: Medius request: 76-byte message, same string fields, S1 order; callback label "MediusCreateClan"	apache-proto-check-medius-if	2026-12-14
0x496430	0x3d0514	MediusDisbandClan: request 44 bytes, order, caller DisbandClan	apache-proto-check-medius-if	2026-12-14
0x496618	0x3d0700	MediusTransferClanLeadership: request 76 bytes, order, label "TransferClanLeadership"	apache-proto-check-medius-if	2026-12-14
0x4966c0	0x3d07ac	MediusAddPlayerToClan: request 244 bytes, order, label "MediusAddPlayerToClan"	apache-proto-check-medius-if	2026-12-14
0x496768	0x3d0858	MediusRemovePlayerFromClan: request 48 bytes, order, label "MediusRemovePlayerFromClan"	apache-proto-check-medius-if	2026-12-14
0x496808	0x3d08f8	MediusInvitePlayerToClan: request 244 bytes, order, label "MediusInvitePlayerToClanInvitation"	apache-proto-check-medius-if	2026-12-14
0x4968b0	0x3d09a4	MediusCheckMyClanInvitations: request 48 bytes, order, label "CheckMyClanInvitations"	apache-proto-check-medius-if	2026-12-14
0x496950	0x3d0a44	MediusGetClanInvitationsSent: request 48 bytes, order, label "MediusGetClanInvitationsSent"	apache-proto-check-medius-if	2026-12-14
0x4969f0	0x3d0ae4	MediusRespondToClanInvitation: request 248 bytes, order, label "RespondToClanInvitation"	apache-proto-check-medius-if	2026-12-14
0x496a98	0x3d0b90	MediusRevokeClanInvitation: request 44 bytes, order, label "MediusRevokePlayerInvitation"	apache-proto-check-medius-if	2026-12-14
0x496b38	0x3d0c30	MediusGetMyClanMessages: request 52 bytes, order, label "GetMyClanMessages"	apache-proto-check-medius-if	2026-12-14
0x496c80	0x3d0d7c	MediusModifyClanMessage: 244-byte request in S1 order, label "ModifyClanMessage"	apache-proto-check-medius-if	2026-12-14
0x496d28	0x3d0e28	MediusDeleteClanMessage: 44-byte request in S1 order, label "DeleteClanMessage"	apache-proto-check-medius-if	2026-12-14
0x497058	0x3d1160	MediusGetMyClans: request 48 bytes, order, label "GetMyClans"	apache-proto-check-medius-if	2026-12-14
0x4972d8	0x3d13e0	MediusUpdateClanStats: request 300 bytes, order, label "MediusUpdateClanStats"	apache-proto-check-medius-if	2026-12-14
0x497420	new	new request (40 bytes, message ID only) after the clan block; labels "GetClanLadderList", "ClanLadderLeaders" (guess MediusClanLadderList)	apache-proto-check-medius-if	2026-12-14
0x4974b0	new	new request (36 bytes); labels "GetClanLadderRanking", "ClanLadderRanking" (guess MediusClanLadderPosition)	apache-proto-check-medius-if	2026-12-14
0x497540	new	new request (36 bytes) that GetClanRoster now makes instead of MediusGetClanMemberList; label "MemberListRequest" (guess MediusGetClanMemberList_ExtraInfo)	apache-proto-check-medius-if	2026-12-14
0x498198	0x3d2068	MediusVersionClient: copies the version string ("Medius Client Library Version 1.50.0010"), S1 order, AuxInitNetwork's site	apache-proto-check-medius-if	2026-12-14
0x4981c8	0x3d2090	MediusVersionServer: request 38 bytes, S1 order, SessionBegin handler and cbLobbyServerConnect on both sides	apache-proto-check-medius-if	2026-12-14
0x4988e0	0x3d25a8	MediusUpdateClientState: request 24 bytes, S1 order, LobbyReadyToConnect handler and cbLobbyServerConnect on both sides	apache-proto-check-medius-if	2026-12-14
0x498968	0x3d262c	MediusSessionBegin: 28-byte request, S1 order, at the SessionBegin handler's MediusSessionBegin site (label "SessionBegin")	apache-proto-check-medius-if	2026-12-14
0x498a08	0x3d26c4	MediusSessionEnd: request 38 bytes, order, label "SessionEnd"	apache-proto-check-medius-if	2026-12-14
0x498b40	0x3d2768	MediusAccountLogin: request 102 bytes, order, label "AccountLogin"	apache-proto-check-medius-if	2026-12-14
0x498d38	0x3d2960	MediusAccountRegistration: request 108 bytes, order, label "AccountRegistration"	apache-proto-check-medius-if	2026-12-14
0x498ea8	0x3d2ad0	MediusAccountUpdateStats: 294-byte request (256-byte stats at +38), S1 order, label "MediusUpdateAccountStats"	apache-proto-check-medius-if	2026-12-14
0x4991b0	0x3d2dd8	MediusCreateGame: S1 slot, at the CreateNewGame handler's site (label "CreateGame"); the request grew from 176 to 208 bytes (one more 32-byte string)	apache-proto-check-medius-if	2026-12-14
0x499270	0x3d2e90	MediusTextFilter: request 108 bytes, order, Censor and CreateClan on both sides	apache-proto-check-medius-if	2026-12-14
0x499438	0x3d305c	MediusCreateChannel: S1 slot, label "CreateRoom"; request 144 to 148 bytes	apache-proto-check-medius-if	2026-12-14
0x4994f0	0x3d3114	MediusJoinGame: S1 slot, label "JoinGame"; request 128 to 196 bytes	apache-proto-check-medius-if	2026-12-14
0x499600	0x3d3228	MediusJoinChannel: request 76 bytes, order, label "JoinRoom"	apache-proto-check-medius-if	2026-12-14
0x499888	0x3d34b4	MediusGetGamePlayers: request 44 bytes, order, label "MediusGetGamePlayers"	apache-proto-check-medius-if	2026-12-14
0x499928	0x3d3554	MediusGetPlayerInfo: 44-byte request in S1 order; labels "MediusGetPlayerStats" (S1's cbGetPlayerStats took a MediusPlayerInfoResponse)	apache-proto-check-medius-if	2026-12-14
0x499b08	0x3d3734	MediusFindPlayer: 80-byte request in S1 order; labels "FindChatPlayerID", "FindBuddyListPlayerID"	apache-proto-check-medius-if	2026-12-14
0x499bb0	0x3d37e0	MediusFindWorldByName: request 108 bytes, order, labels "FindRoomByName", "FindGameByName"	apache-proto-check-medius-if	2026-12-14
0x499c58	0x3d388c	MediusSendChatMessage: 112-byte request (64-byte text at +48) in S1 order	apache-proto-check-medius-if	2026-12-14
0x49a1d8	0x3d3c30	MediusGetPolicy: request 44 bytes, order after three new ignore-list requests, label "GetPolicyRequest"	apache-proto-check-medius-if	2026-12-14
0x49a278	0x3d3cd0	MediusSendPlayerReport: 280-byte request, at the LobbyReadyToConnect handler's site (256-byte argument)	apache-proto-check-medius-if	2026-12-14
0x49a2f8	0x3d3d5c	MediusSendWorldReport: 384-byte request, the next site of the same handler	apache-proto-check-medius-if	2026-12-14
0x49a380	0x3d3df4	MediusSendEndGameReport: request 124 bytes, order, caller SendEndGameReport	apache-proto-check-medius-if	2026-12-14
0x49a418	0x3d3e8c	MediusGetAnnouncements: request 44 bytes, order, label "MediusGetAnnouncements"	apache-proto-check-medius-if	2026-12-14
0x49a558	0x3d3fcc	MediusSetGameListFilter: request 52 bytes, order, label "SetGameListFilter"	apache-proto-check-medius-if	2026-12-14
0x49a5f8	0x3d406c	MediusClearGameListFilter: request 44 bytes, order, label "GetRandomGame::ClearGameListFilter"	apache-proto-check-medius-if	2026-12-14
0x49a980	0x3d440c	MediusBanPlayer: request 56 bytes, order, label "BanSelfFromGame"	apache-proto-check-medius-if	2026-12-14
0x49aa20	0x3d44ac	MediusAccountGetID: request 70 bytes, order, InvitePlayerToClan on both sides	apache-proto-check-medius-if	2026-12-14
0x49ac00	0x3d468c	MediusGetLastNetUpdateError: 12 bytes, operations 1.000, S1 order, zNetUpdate on both sides	apache-proto-check-medius-if	2026-12-14
0x49b348	0x3d4ca4	MediusSetDefaultConnectInfo: S1 order (after MediusGetErrorCodeString), AuxInitNetwork's call with the same arguments; now also sets the DME connect defaults	apache-proto-check-medius-if	2026-12-14
0x49ba20	new	new request (28 bytes); labels "GetTotalRankings", "PlayerTotal", "TotalClans" (guess MediusGetTotalRankings)	apache-proto-check-medius-if	2026-12-14
0x49bab0	new	new request (28 bytes) for the lobby player list ("Retrieving player list from server..."); unnamed	apache-proto-check-medius-if	2026-12-14
0x49bc60	new	new request (40 bytes); labels "GetLadderInfo", "GetLadderLeaders" (guess MediusLadderList_ExtraInfo)	apache-proto-check-medius-if	2026-12-14
0x49bd80	new	new request (88 bytes); labels "MediusUpdateClanRanking", "MediusUpdateLadderRanking" (guess MediusUpdateLadderStatsWide)	apache-proto-check-medius-if	2026-12-14
0x497f98	0x3d1e7c	MediusInitializeBare: same callees (processing state, NetGetLocalTime, RegisterPackets); called by the game helper 0x44fe70 with the S1 callbacks' counterparts	apache-proto-check-medius-if	2026-12-14
0x498360	0x3d21e0	MediusConnect: same callee order (NetSetDefaultConnectParams, Set/ClearClientConnectCallback, MediusLocalConnectCallback, NetConnect), reached through the game helper 0x44fda0	apache-proto-check-medius-if	2026-12-14
0x4986a0	0x3d2444	MediusUpdate: NetGetLocalTime, MediusCheckRequestQueue, NetUpdate (ops 0.786); reached through the game helper 0x44fd40	apache-proto-check-medius-if	2026-12-14
0x4999c8	0x3d35f4	MediusGetGameInfo: 44-byte request in S1 order between GetPlayerInfo and GetChannelInfo; no S2 game caller	apache-proto-check-medius-if	2026-12-14
0x499a68	0x3d3694	MediusGetChannelInfo: 44-byte request in S1 order; no S2 game caller	apache-proto-check-medius-if	2026-12-14
0x49a8e0	0x3d436c	MediusGetWorldSecurityLevel: 48-byte request in S1 order (after GetMyIP); no S2 game caller	apache-proto-check-medius-if	2026-12-14
0x49ad50	0x3d4738	MediusLadderList: 60-byte request in S1 order; no S2 game caller (the game uses 0x49bc60)	apache-proto-check-medius-if	2026-12-14
0x49adf0	0x3d47d8	MediusChatToggleFilter: 44-byte request in S1 order; the LobbyReadyToConnect handler no longer calls it	apache-proto-check-medius-if	2026-12-14
0x457bc8	0x4173b8	NetSetBufferSize: identical (24 bytes), same slot; wrapper 0x4669f8 at zNetInitialize's site (8192, 0x8000)	apache-proto-check-medius-if	2026-12-14
0x458320	0x4179d8	NetGetMyIpAddress: slot after NetIpBinaryToString; wrapper 0x4661a0 at zNetInitialize's site	apache-proto-check-medius-if	2026-12-14
0x4588e0	0x417d28	NetGetTime: slot; wrapper 0x466570 at zNetUpdate's NetGetTime site	apache-proto-check-medius-if	2026-12-14
0x4589d8	0x417d80	NetGetValidClientCount: rewritten (counts valid entries of a 256-slot table); slot; wrapper 0x466758 at zNetGetValidGameClientCount's site	apache-proto-check-medius-if	2026-12-14
0x4595e0	0x418890	NetSendApplicationMessage: calls the NetSendMessage code 0x459170 as S1 calls NetSendMessage; wrapper 0x464b20 at zNetSendApplicationMessage's site	apache-proto-check-medius-if	2026-12-14
0x45ae00	0x419df0	NetSetDefaultConnectParams: 0.542 / ops 0.780; wrapper 0x464e40 at zNetConnect's first site	apache-proto-check-medius-if	2026-12-14
0x45ae80	0x419e60	NetConnect: dispatches to the TCP (0x45af70) and UDP (0x45b488) connects like S1; wrapper 0x464ed8 at zNetConnect's site	apache-proto-check-medius-if	2026-12-14
0x45c2f8	0x41aa18	NetJoin: callee order (NetCreateClient, strncpy, NetSendDmeMessage, MyClientJoins, NetGetLocalTime x2, NetUpdate); reached through the new front 0x45c290 and wrapper 0x465518	apache-proto-check-medius-if	2026-12-14
0x45c738	0x41acd0	NetLeave: NetFreeAllObjects, NetFreeClients as in S1; slot; wrapper 0x466f30 at zNetLeaveAndDisconnect's NetLeave site	apache-proto-check-medius-if	2026-12-14
0x45cbb8	0x41aff8	NetPing: FindFreePingSlot, NetSendMessage, NetGetLocalTime; slot; wrapper 0x465658 at the LobbyReadyToConnect handler's NetPing site	apache-proto-check-medius-if	2026-12-14
0x45d190	0x41b3a0	NetCreateObject: NetGetClient, DMEmalloc, strncpy, memcpy; slot after NetRequestCreateRemoteNamedObject; wrapper 0x4657b8 at zNetCreateObject's site	apache-proto-check-medius-if	2026-12-14
0x45f610	0x41ccf8	NetTick: 0.762 / 0.857; wrapper 0x466ea8 at zNetTick's site	apache-proto-check-medius-if	2026-12-14
0x45f640	0x41cd20	NetUpdate: ops 0.582, SendClientNetObjectUpdates; wrapper 0x466d88 at zNetUpdate's NetUpdate site	apache-proto-check-medius-if	2026-12-14
0x45f8a8	0x41cf80	NetDisconnect: rt_time_start, NetMapMsgClientError, rt_time_elapsed, DmeToRtMsgConnectionIndex, rt_msg_client_disconnect; wrapper 0x466fc8	apache-proto-check-medius-if	2026-12-14
0x45fa48	0x41d1c8	NetClose: NetDisconnect, NetFreeAllObjects, NetFreeAllClients, NetFreeClientPointers, DmeFree, rt_msg_client_shutdown; wrapper 0x463ed8 at zNetInitialize's NetClose site	apache-proto-check-medius-if	2026-12-14
0x4675c0	0x41f408	NetRegisterMessageStart: emptied to "return 0"; slot; wrapper 0x4642a0 at every DMERegister site (twin of 0x4675c8, told apart by the wrappers)	apache-proto-check-medius-if	2026-12-14
0x4675c8	0x41f430	NetMessageField: emptied to "return 0"; slot; wrapper 0x464328 at every NetMessageField site	apache-proto-check-medius-if	2026-12-14
0x4675d0	0x41f480	NetRegisterObjectStart: identical (36 bytes); wrapper 0x4643f0 at the zNetRegister* sites	apache-proto-check-medius-if	2026-12-14
0x4675f8	0x41f4a8	NetObjectField: slot; wrapper 0x464478 at the same zNetRegister* sites with the same arguments	apache-proto-check-medius-if	2026-12-14
0x467b28	0x41f978	NetRegisterRemoteObjectCallback: 0.541 / ops 0.811; wrapper 0x464618 at zNetRegisterRemoteObjectCallback's site	apache-proto-check-medius-if	2026-12-14
0x467b08	0x41f958	NetRegisterApplicationMessage: 0.800, same body (a2 = a1, a1 = 2, call NetRegisterMessage); was paired unsure with the game method 0x391cf0	apache-proto-check-medius-if	2026-12-14
0x391cf0	new	game method of the network code (this, message-ID pointer, handler, name) that forwards to the NetRegisterApplicationMessage wrapper 0x464798; called by DMERegister and the radio code 0x394f20	apache-proto-check-medius-if	2026-12-14
0x467848	0x41f650	NetRegisterStructure: 0.709 / ops 0.854, strncpy then RegisterChildStructure; was paired with RegisterChildStructure	apache-proto-check-medius-if	2026-12-14
0x467738	0x41f550	RegisterChildStructure: 0.815 / ops 0.969, recursive like S1	apache-proto-check-medius-if	2026-12-14
0x464560	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRegisterStructure (body 0x467848)	apache-proto-check-medius-if	2026-12-14
0x459a18	0x418b90	NetFreeObject: 0.430 / ops 0.658, NetGetObject and NetFreeRemoteObject as in S1; reached through the wrapper 0x466b38	apache-proto-check-medius-if	2026-12-14
0x466b38	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetFreeObject (body 0x459a18)	apache-proto-check-medius-if	2026-12-14
0x4588a0	0x417cf0	NetGetLocalTime: 0.759; wrapper 0x4664d8 at zNetUpdate's NetGetLocalTime site	apache-proto-check-medius-if	2026-12-14
0x465ee0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetObject (body 0x458740); at every S1 NetGetObject site	apache-proto-check-medius-if	2026-12-14
0x458010	0x4177d8	NetGetMyClientIndex: reworked (connection lookup 0x45fd58); wrapper 0x466388 at the zNetGetMyGameClientIndex and zNetCreateObject sites	apache-proto-check-medius-if	2026-12-14
0x466388	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetMyClientIndex (body 0x458010)	apache-proto-check-medius-if	2026-12-14
0x458908	0x417d40	NetGetSessionMasterClientIndex: reworked (connection lookup 0x45fd58); wrapper 0x466608 at zNetGetGameSessionMasterClientIndex's site	apache-proto-check-medius-if	2026-12-14
0x466608	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetSessionMasterClientIndex (body 0x458908)	apache-proto-check-medius-if	2026-12-14
0x463be0	0x417da0	NetGetBuildTimeStamp: "Time of build: ..." format and the DME build date; uncalled on both sides	apache-proto-check-medius-if	2026-12-14
0x498070	0x3d1f44	MediusGetBuildTimeStamp (see the removed row); was exact with NetGetBuildTimeStamp 0x417da0	apache-proto-check-medius-if	2026-12-14
0x498318	0x3d21b8	MediusCloseBare: clears the connection flag if it is 1 (else -15) as S1, now also clears the session key; S1 order (between MediusClose and MediusConnect)	apache-proto-check-medius-if	2026-12-14
0x442d30	new	game helper "return a0 == 0": the result check after Medius requests (60+ callers); was paired unsure with MediusCloseBare	apache-proto-check-medius-if	2026-12-14
0x498638	0x3d23e0	MediusDisconnect: 100 bytes both, the NetDisconnect wrapper at S1's NetDisconnect place, S1 order; reached through the game helper 0x44fd00	apache-proto-check-medius-if	2026-12-14
0x44fd00	new	game helper: MediusDisconnect 0x498638 if connected, then clears the flag and handle; was paired with MediusDisconnect	apache-proto-check-medius-if	2026-12-14
0x496bd8	0x3d0cd0	MediusSendClanMessage: 238-byte request with the 200-byte text at +38, S1 order, label "SendClanMessage"; was paired with MediusGetClanMemberList	apache-proto-check-medius-if	2026-12-14
0x4363c0	new	game: refreshes the clan message list through MediusGetAllClanMessages 0x497198 (callback 0x436440, label "GetLeaderMessages"); was paired unsure with MediusSendClanMessage	apache-proto-check-medius-if	2026-12-14
0x497380	0x3d148c	MediusGetClanMemberList: 44-byte request, last of the clan block as in S1; no S2 game caller	apache-proto-check-medius-if	2026-12-14
0x497198	0x3d12a0	MediusGetAllClanMessages: 48-byte request in S1 order; label "GetLeaderMessages"	apache-proto-check-medius-if	2026-12-14
0x4996a8	0x3d32d4	MediusGetGames: 48-byte request in S1 order, 0.658 like its confirmed neighbours; no S2 game caller	apache-proto-check-medius-if	2026-12-14
0x49bb40	new	new request (26 bytes, message ID only) the game list now uses; label "GameList Callback"; the game keeps MediusGameList_ExtraInfoResponse objects (guess MediusGameList_ExtraInfo); was paired with MediusGetGames	apache-proto-check-medius-if	2026-12-14
0x499748	0x3d3374	MediusGetChannels: 42-byte request in S1 order; no S2 game caller	apache-proto-check-medius-if	2026-12-14
0x49bbd0	new	new request (26 bytes) the room list now uses; label "RoomList"; the game keeps MediusChannelList_ExtraInfoResponse objects (guess MediusChannelList_ExtraInfo); was paired with MediusGetChannels	apache-proto-check-medius-if	2026-12-14
0x49ac10	0x3d4698	MediusLadderPosition: 56-byte request in S1 order, 0.658; no S2 game caller	apache-proto-check-medius-if	2026-12-14
0x49bcf0	new	new request (36 bytes) for the player's ladder position; labels "GetLadderPosition", "GetLadderRanking" (guess MediusLadderPosition_ExtraInfo); was paired with MediusLadderPosition	apache-proto-check-medius-if	2026-12-14
0x4982a0	0x3d215c	MediusClose (outside the list): MediusDisconnect then the NetClose wrapper, as S1; S1 order	apache-proto-check-medius-if	2026-12-14
0x498240	0x3d2104	MediusGetMySessionKey (outside the list): the same strlen/strncpy of the session key; S1 order	apache-proto-check-medius-if	2026-12-14
0x497e60	0x3d1d80	MediusInitialize (outside the list): NetSetDefaultInitializeParams, NetInitialize wrapper, NetGetLocalTime, RegisterPackets as in S1	apache-proto-check-medius-if	2026-12-14
0x498740	0x3d24f4	MediusUpdateBare (outside the list): NetGetLocalTime, MediusCheckRequestQueue; called by 0x44fd40 when not connected	apache-proto-check-medius-if	2026-12-14
0x497c68	0x3d1bf4	MediusCheckRequestQueue (outside the list): 236-byte send without string fields as in S1; called by MediusUpdate and MediusUpdateBare	apache-proto-check-medius-if	2026-12-14
0x499d90	0x3d39c4	MediusAddToBuddyList (outside the list): 44-byte request in S1 order; label "AddToBuddyList"	apache-proto-check-medius-if	2026-12-14
0x499e30	0x3d3a64	MediusRemoveFromBuddyList (outside the list): S1 order; label "RemoveFromBuddyList"	apache-proto-check-medius-if	2026-12-14
0x499ed0	0x3d3b04	MediusBuddyGetPermission (outside the list): S1 order; its answer leads to AddToBuddyList (label "BuddyListConfirmation")	apache-proto-check-medius-if	2026-12-14
0x499f70	0x3d3ba4	MediusBuddyAddConfirmation (outside the list): 52 bytes with the session key at +28 as in S1	apache-proto-check-medius-if	2026-12-14
0x458970	0x417d60	NetGetConnectStatus (outside the list): slot between NetGetSessionMasterClientIndex and NetGetValidClientCount, the same (out, connection) contract; wrapper 0x4666b0	apache-proto-check-medius-if	2026-12-14
0x45b918	0x41a5b0	NetSetDefaultHostPeerToPeerParams (outside the list): 0.605 / ops 0.837, S1 order; wrapper 0x464f80	apache-proto-check-medius-if	2026-12-14
0x45b978	0x41a600	NetHostPeerToPeer (outside the list): S1 order after its defaults call; reworked; wrapper 0x465018	apache-proto-check-medius-if	2026-12-14
0x45d9f0	0x41b998	NetReleaseObjectPrivateOwnership (outside the list): 0.420 / 0.620, NetGetObject, RemoteObjectUpdate, NetSendDmeMessage as in S1; S1 order; wrapper 0x466cf0	apache-proto-check-medius-if	2026-12-14
0x45c290	new	front of NetJoin: checks and calls the NetJoin code 0x45c2f8; wrapped by 0x465518	apache-proto-check-medius-if	2026-12-14
0x467ae0	0x41f890	NetRegisterMessage (outside the list): NetRegisterApplicationMessage 0x467b08 calls it with type 2 as in S1; slot; rewritten (calls 0x478c18)	apache-proto-check-medius-if	2026-12-14
0x464798	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRegisterApplicationMessage (body 0x467b08); was paired unsure with NetRegisterMessage	apache-proto-check-medius-if	2026-12-14
0x499ff8	new	new request (38 bytes) after MediusBuddyAddConfirmation; label "GetIgnoreList" (proposed MediusGetIgnoreList)	apache-proto-check-medius-if	2026-12-14
0x49a098	new	new request (44 bytes); label "AddToIgnoreList" (proposed MediusAddToIgnoreList)	apache-proto-check-medius-if	2026-12-14
0x49a138	new	new request (44 bytes); label "RemoveFromIgnoreList" (proposed MediusRemoveFromIgnoreList)	apache-proto-check-medius-if	2026-12-14
```

191 rows: 109 pairs, 82 new, none removed. The block has the five columns asked for; the file's
owner and flags columns are left empty.

## New and removed

**Really removed: none.** All 39 removed rows have an S2 counterpart (19 Medius requests and
connection calls, 20 DME functions, now behind wrappers).

**Really new, library (43 rows of the list).** Proposed names, with the basis; "guess" where the
public Medius interface fits the label but nothing in the image states it.

| S2 | what it does | proposed name |
|---|---|---|
| 0x463d70 ... 0x466fc8 (29 rows) | DME lock wrappers of S1 functions (table above) | the S1 public name (see the convention) |
| 0x464d80 | tail call to `NetRegisterMallocFreeCallbacks`, no lock | `NetRegisterMallocFreeCallbacks` (public entry) |
| 0x465480 | lock wrapper of `0x45c218`, a defaults call zNetJoin makes before NetJoin | guess `NetSetDefaultJoinParams` |
| 0x467060, 0x4671b0, 0x467268, 0x467320, 0x4673c8 | DME voice-channel calls (lock wrappers of `0x47f360`, `0x47f4c0`, `0x47f5d0`, `0x47f728`, `0x47f7b0`), used only by the new headset code `0x393990..0x394ab0` | unnamed |
| 0x497420 | clan ladder list request ("GetClanLadderList") | guess `MediusClanLadderList` |
| 0x4974b0 | clan ladder position request ("GetClanLadderRanking") | guess `MediusClanLadderPosition` |
| 0x497540 | clan member list request that GetClanRoster now makes ("MemberListRequest") | guess `MediusGetClanMemberList_ExtraInfo` |
| 0x49ba20 | total rankings request ("GetTotalRankings") | guess `MediusGetTotalRankings` |
| 0x49bab0 | lobby player list request ("Retrieving player list from server...") | unnamed |
| 0x49bc60 | ladder list request ("GetLadderInfo", "GetLadderLeaders") | guess `MediusLadderList_ExtraInfo` |
| 0x49bd80 | player and clan ladder update ("MediusUpdateLadderRanking", "MediusUpdateClanRanking") | guess `MediusUpdateLadderStatsWide` |

Also new, settled in place of a wrong pair: `0x49bb40` (guess `MediusGameList_ExtraInfo`; the
image has the type name `MediusGameList_ExtraInfoResponse`), `0x49bbd0` (guess
`MediusChannelList_ExtraInfo`; `MediusChannelList_ExtraInfoResponse`), `0x49bcf0` (guess
`MediusLadderPosition_ExtraInfo`), and the wrappers and game functions of the wrong DME and
helper pairs. Outside the list: the ignore-list requests `0x499ff8`, `0x49a098`, `0x49a138`
(`MediusGetIgnoreList`, `MediusAddToIgnoreList`, `MediusRemoveFromIgnoreList`: the game's labels
"GetIgnoreList", "AddToIgnoreList", "RemoveFromIgnoreList" name them).

**Really new, game code (22 rows)** and **SCE (12 rows)**: one line each in the table above. The
game rows belong to a game module (the online lobby and its LAN path), not to this group; the SCE
rows were settled by `apache-proto-check-sce`.

## Still unsure

No row of the list. Open points:

- the guessed request names above;
- `0x45c290` and `0x45c2f8`: NetJoin's code is `0x45c2f8` by its callees; `0x45c290` is a new front
  (settled as new);
- `0x4675c0` and `0x4675c8` are byte-identical empty stubs; only their wrappers tell
  `NetRegisterMessageStart` from `NetMessageField`;
- `KM_GetServerKey` (exact) was not read.

## The line (0.70)

Every deviating row of the list was checked (38, of which 33 below the line), so the figures are
counts, not samples.

| similarity band | deviating pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 5 | 2 | 3: a game helper (`0x44fd00`) and two lock wrappers whose body is the pair (`0x464560`, `0x466b38`) |
| 0.30 to 0.50 | 0 | - | - |
| 0.50 to 0.70 | 28 | 24 | 4: Medius requests one place off or replaced (`0x496bd8` 0.585, `0x49bb40`, `0x49bbd0`, `0x49bcf0` 0.553) |
| 0.70 and above | 5 | 5 | 0 |

The tool's own unsure rows, which carry no `below-line` flag, went worse: 12 rows, 6 right and 6
wrong (below 0.30: 2 right, 5 wrong; 0.30 to 0.50: 4 right, 1 wrong). Of the 2 exact rows, one is
wrong (`0x498070`) and `KM_GetServerKey` was not read.

The confirmed Medius requests score 0.633 to 0.682 whatever their identity (one template, a new
compiler), so similarity cannot tell two requests apart; the wrong ones sat at 0.553 and 0.585,
inside the same band. In this library a below-line pair was right when its request signature and
its place in the order agreed, and wrong when only the callers did.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 2 | 1 not checked | 1 (`0x498070`) |
| deviating | 38 | 31 | 7 |
| unsure | 12 | 6 | 6 |
| new | 90 | 77 (43 library, 22 game, 12 SCE) | 13 missed pairs |
| removed | 39 | 0 | 39 missed pairs |

- Sample: none drawn; all 38 deviating rows checked, 7 wrong.
- Cross-check: 52 committed pairs compared (S2 callers and loaders mapped through the map against
  S1's); 25 differences looked at; 14 pairs wrong (the 14 above). The other differences are S2
  callers the map left unpaired (the lobby state handlers and `AuxInitNetwork`, below), callers
  that are now wrappers or game helpers, and S1 callers whose paired S2 function no longer makes
  the call directly (`cbRevokePlayerInvitation` and `cbInvitePlayerToClanInvitation` with
  `MediusGetClanInvitationsSent`; `SendChat`, `SetPlayerDescription` and `SendClanMessage` with
  `MediusTextFilter`, which S2 reaches from the unpaired `0x4432b0` and `0x443460`).

What misled it:

1. **The lock wrappers.** 79 near-identical wrappers stand between the game and the DME. The
   tool paired some S1 functions with their body (right), two with their wrapper
   (`NetRegisterStructure`, `NetFreeObject`), two unsure with their wrapper
   (`NetGetMyClientIndex`, `NetGetSessionMasterClientIndex`), and `NetGetLocalTime` with the wrapper
   of `NetGetObject`. It also put `NetRegisterStructure`'s body on `RegisterChildStructure`.
2. **A replaced call at a paired call site**, the libpad fault of the SCE check again: GetGameList,
   GetRoomList and GetLadderInfo now make new `_ExtraInfo`-style requests, and the tool paired them
   with the old requests because the callers are paired.
3. **One template for all requests.** The Medius requests differ only in length, string fields and
   their slot globals, so similarity cannot place them: the tool put S2's `MediusSendClanMessage`
   on `MediusGetClanMemberList` at 0.585 although the callers disagreed (S2's `SendClanMessage`
   calls it; S1's caller of `MediusGetClanMemberList` is `GetClanRoster`). The ordered alignment on
   the request signature settles the whole library and would make a good pass for the tool.
4. **Game helpers in the library's place.** S2 wraps Medius calls in small game helpers
   (`0x44fd00` disconnect, `0x44fd40` update, `0x44fda0` connect, `0x44fe70` initialize, `0x442d30`
   the result check); at the paired call sites they took the S1 library functions' places.
5. **An exact pair between two copies of one function.** In S1, `NetGetBuildTimeStamp` and
   `MediusGetBuildTimeStamp` are both 292 bytes, the same code scheduled differently, with the
   formats "Time of build: %.2d.%.2d.%.4s..." and "%.2d.%.2d.%.4s...". S2's
   `MediusGetBuildTimeStamp` has the DME copy's schedule, so its masked words equal S1's
   `NetGetBuildTimeStamp`; the format string, which the mask ignores, is Medius's. A string check
   would have caught it.
6. **The group label.** 34 of the 90 new rows are not the online library; the list inherits the
   map's neighbour-group labels.

## Hints for the lobby checker (game rows, not settled here)

The map leaves these game functions unpaired; the call sites of this check pair them:
S2 `0x430310` = `AuxInitNetwork` (S1 `0x343e60`, which calls zNetInitEx, MediusInitializeBare,
MediusVersionClient, MediusGetBuildTimeStamp, MediusSetDefaultConnectInfo, KM_GetServerKey and
MediusConnect in order; S2 makes the same calls, initialize and connect through its helpers);
`0x43e320` = `SessionBeginStateHandler` (`0x3476c0`); `0x43ece0` = `LobbyReadyToConnectStateHandler`
(`0x348110`: MediusUpdateClientState, MediusSendPlayerReport, NetPing, MediusSendWorldReport in
order); `0x43d280` = `CreateRoomStateHandler` (`0x346660`: MediusCreateChannel, callback label
"CreateRoom"); `0x43d5a0` = `JoinGameStateHandler` (`0x346d20`: MediusJoinGame, "JoinGame");
`0x43d8b0` = `CreateNewGameStateHandler` (`0x346ff0`: MediusCreateGame, "CreateGame").

## What changed in how the game uses the online library

SOCOM 2 links a newer Medius client and a reworked DME whose public calls are thread-safe lock
wrappers; the game calls Medius initialize, connect, update and disconnect through its own small
helpers and checks request results with one common helper. It uses many new requests (friends and
ignore lists, clan ladders and total rankings, clan message editing, `_ExtraInfo` game, room,
ladder and clan-member lists) and no longer toggles the chat filter. It also hosts peer-to-peer
sessions and has a LAN path in its menus, and talks over a new DME voice-channel API from the
headset code, where SOCOM 1 had the push-to-talk library.
