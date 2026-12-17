# Stage 2: network library area, list a (SOCOM 2 prototype lane, 2026-12-17)

List `build/apache-proto/wave11/net-a.md`: SOCOM 2 0x450090-0x460b18, the first of seven
address-ordered lists of the network library area 0x450000-0x4b0000. 193 uncertain rows: 150 new,
35 unsure, 8 deviating `below-line`. Pairing by `python tools/release/compare.py --lane
apache-proto` at HEAD d2c9d252; checked by `apache-proto-check-g37`, who did not write the tool.
"SOCOM 2" is `s2_proto.elf` (the tool's "release"), "SOCOM 1" is `SCUS_971.34` (the tool's
"prototype"). Both images were read with the checkers' decoder (callers, callees, code-address
loads, strings, side-by-side bodies); Ghidra was not needed. Scratch scripts are in this checker's
folder under `build/apache-proto/`.

Evidence order per row: the lock wrapper that names a DME body (every public DME call in SOCOM 2
is `rt_mutex_lock`, body, `rt_mutex_unlock`; the wrappers stand at 0x463d70..0x467470, list b);
the call site inside an already paired caller; the paired callees in order; the slot between
paired neighbours; the body.

## What the list covers

| SOCOM 2 | object | rows | result |
|---|---|---|---|
| 0x450090-0x4525d0 | game code: the online friends list, ignore list and LAN play, between the rows the medius-interface check settled on 2026-12-14 | 25 | all new (no SOCOM 1 counterpart in the map or among the removed functions) |
| 0x452768-0x4541c8 | libdbc and libpad (settled 2026-12-13 by the SCE check, or exact) | 0 | - |
| 0x4541c8-0x456cf0 | rt_audio, `audio.c` (new library, "rt_audio version: 1.08.0003") | 64 | all new; the 9 Medius pairs of the tool here are wrong |
| 0x456cf0-0x460b18 | DME client 1.32.0050 (SOCOM 1 1.17.S001), bodies of SOCOM 1 0x4165a8-0x41d2c8 and the new connection helpers; by the `$Header` order (`audio.c`, `DmeLocal.c`, `DmeMessage.c`, `Dme.c`, `grid.c`) probably `DmeLocal.c` (a guess) | 104 | 70 pairs (29 of the tool confirmed, 41 corrected or found), 32 new, 2 still unsure |

The `$Header` strings in `.data` give the link order of the network objects, and the code
agrees: `audio.c` 0x4541c8..0x456cf0, the DME bodies from 0x456cf0, `grid.c` 0x467ef8..0x46a100,
`LargeInt.c` from 0x46a1d8, the `rt_audio.c` entry points 0x46ea70..0x46ef80 (each a 20-byte
forwarder into `audio.c`, called only by the DME voice-channel code 0x47f360..0x4812a8).

## The line (0.70)

The 8 `below-line` rows (all deviating):

| similarity band | below-line pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 1 | 1 (`NetMapMsgClientError` 0.088) | 0 |
| 0.30 to 0.50 | 1 | 1 (`NetSendDmeMessage` 0.412) | 0 |
| 0.50 to 0.70 | 6 | 6 (`NetFreeRemoteObject` 0.500, `IncomingMessageFunc` 0.559, `RemoteObjectUpdate` 0.588, `DmeFree` 0.643, `RemoteObjectCreation` 0.655, `RemoteObjectDelete` 0.655) | 0 |
| 0.70 and above, sampled (not in the list) | 7 | 7 | 0 |

The sample at 0.70 and above, each checked by callers and callees: 0x456fa0 `NetFreeAllClients`
0.947, 0x457020 `ReserveNetObjectsAndDataStreamsForClient` 0.844, 0x457dd8 `NetGetBufferStatus`
0.817, 0x457ec8 `NetSetSendAggregationInterval` 0.875, 0x459ad8 `LocalObjectName2Index` 0.871,
0x45be30 `NetSetDefaultIncomingClientParams` 0.938, 0x45c8b8 `FindFreePingSlot` 0.778.

The 35 unsure rows (no `below-line` flag):

| similarity band | unsure pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 14 | 10 | 4: 0x45fd58 on `NetClearClientJoinOrder` 0.286, 0x45fd90 on `NetIpStringToBinary` 0.077, 0x45fe78 on `NetClearJoinOrders` 0.107, 0x4600e8 on `NetCreateClient` 0.222 |
| 0.30 to 0.50 | 13 | 10 | 3 Medius callbacks by position: 0x4559d8 0.444, 0x455f50 0.480, 0x458710 0.435 |
| 0.50 to 0.70 | 7 | 0 | 7 Medius 8-byte stubs by position, all 0.500 |
| 0.70 and above | 1 | 1 (`MapMsgClientFailureReason` 0.714) | 0 |

The line separates nothing in the DME: right pairs fall to 0.08 because almost every body gained
the connection and client lookups (below). All 14 wrong pairs are of one of two kinds: a tiny
rt_audio accessor paired by size and position with a SOCOM 1 Medius stub, or a new DME helper
put on a SOCOM 1 function whose own partner the tool had left `new`.

## Findings

- **The game rows are the online friends and ignore lists and LAN play.** The callbacks of the
  Medius buddy and ignore-list requests (their labels "BuddyListConfirmation", "AddToBuddyList",
  "FindIgnoreListPlayerID", "GetIgnoreList", "FindBuddyListPlayerID", ...), the builders of the
  UI variables "FriendListVar", "IgnoreListVar" and "FriendConfirmationListVar", the three
  entry vectors with their clear and destroy functions (registered by the static initialiser
  0x550510), and two LAN helpers (0x452480 sends to an address string; 0x4525d0 is the LAN
  game-list callback). All new; owner left empty as in the medius-interface rows.
- **rt_audio is new.** SOCOM 1 has no rt_audio (its version strings are dme, rt_comm, rt_crypt,
  rt_msg_client and libnetb only). `audio.c` holds the object create, init and destroy (0x454578,
  0x454688, 0x4545e8), the per-frame update 0x454df0 and its helpers, a timing pair over a
  millisecond clock (0x4541c8, 0x4541f0) around the codec calls, accessors, and the bodies of the
  `rt_audio.c` forwarders (0x46ec08 -> 0x454af0, 0x46ec50 -> 0x456498, 0x46ed40 -> 0x454df0, ...;
  each row of the block names its forwarder). Names wait for strings or an interface; none are
  proposed.
- **The DME was reworked for several connections.** 0x45fd58 looks a connection up (index below
  4, about 70 callers) and 0x45fe78 a client (connection, index below 256, about 30 callers);
  per-connection records are allocated and freed by new helpers (0x45fd90, 0x45ff00, 0x45fcf8,
  0x45fe20, 0x45ffb8). Values that SOCOM 1 kept in global tables now sit in the connection
  record (the world ID +0x43c, the server version +0x418 and, it seems, the session master
  +0x404). The
  public entry is the lock wrapper; the bodies keep SOCOM 1's identity and, by the user's rule of
  2026-12-14, take the name with the suffix `_Unlocked`.
- **SOCOM 1's order holds.** All 115 DME pairs of 0x456cf0-0x460b18 (the 70 of this list, the 27
  settled before and the exact and deviating rows of the map) follow SOCOM 1's address order. The
  new functions sit next to related ones, and the new connection helpers are gathered at the end
  (0x45fc68..0x460b18) after `NetMapMsgClientError`.
- **The join-order table is gone.** SOCOM 1's eight join-order functions 0x416f30..0x417280 have
  no counterpart; in their slot after `NetClientLeaves` SOCOM 2 has 0x4577a8 (picks the client
  that joined first, by its join time +0x24, as the new session master), 0x457908 (broadcasts a
  16-byte client-state record) and 0x457aa0 (counts a client's objects). The two the tool had
  paired, `NetClearClientJoinOrder` 0x416fc8 and `NetClearJoinOrders` 0x416f70, are settled
  removed.
- **UDP moved to rt_udp.** `NetEnableUDP` 0x45a4a8 now opens the rt_udp layer (0x4759e0) with six
  callbacks (0x460c80..0x461108, list b) instead of `rt_msg_client_enable_udp`;
  `NetSendMessageByUDP` and `NetSendMessageByUDPToIP` send through 0x476c60; `ParseMessageList`
  0x459cc0 is a 48-byte front over 0x478cc8 that the rt_udp receive callbacks also call.
- **Delay samples grew.** `NetGetAverageDelayToClient` 0x457be0 keeps the median of the stored
  delays (copy, bubble sort, middle element) over 100 samples instead of 5, kept in a per-client
  record (0x45fc68); a percentile variant 0x457cb8 serves `TimeBasePingCallback` 0x45c900.
- **SOCOM 1 DME functions with no partner in this list** (left as the map has them, not settled
  here): `endianTest` 0x416554, the six other join-order functions (`NetClearAllJoinOrders`,
  `NetSetClientJoinOrder`, `NetGetClientJoinOrder`, `NetGetJoinOrderRange`,
  `NetSendJoinOrdersToClient`, `NetBroadcastClientJoinOrder`), `NetFindClientByIpAddress`
  0x4173d0, `SendMyReceiveEnableFlags` 0x417738, `NetGetMessage` 0x417c40, `FindFreeMultiPacket`
  0x418108, `NetSendMessageToAllByUDP` 0x4181e0, `IncomingUDPMessage` 0x418ee0,
  `NetSetTransportMode` 0x418fc8, `UdpTimeoutCallback` 0x4191b8, `NetConnectPeerToPeer`
  0x419ad8, `CloseDataStream` 0x41c6e0, `DataStreamBytesToSend` 0x41c7d0. Their slots in SOCOM 2
  are empty or hold only the new functions named above.

## New and removed

New: 108 rows (25 game, 55 rt_audio, 28 DME), plus the 13 wrong tool pairs split to `new` (9
rt_audio accessors, 4 DME helpers): one line each in the block. One name is proposed with a
`guess` flag in the basis text only: 0x45c218 looks like `NetSetDefaultJoinParams` (the join
defaults; `zNetJoin` calls its wrapper 0x465480 before `NetJoin`).

Pairs the tool missed: 40 of its `new` rows have a SOCOM 1 partner. 35 partners are removed in the
map; 5 the tool had put on a wrong row (`NetCreateClient` on 0x4600e8 and `NetIpStringToBinary`
on 0x45fd90 in this list, `NetGetDataStream` on 0x463bb0 and `NetResolveAddr` on its wrapper
0x4651f0 in list b, `NetEnableUDP` on 0x4763e0 in list c). One wrong pair is re-paired:
0x458710 is `NetGetCurrentUDPSourceBinaryIP` 0x417c20, not a Medius callback. Two pairs carry
`guess`: `ParseMessageList` 0x459cc0 (slot and callers, but now a thin front) and `NetPingIP`
0x45cda0 (slot after `NetPing`, a public entry with no caller as in SOCOM 1, takes an address
string and time-stamps a ping, but through new message-client calls).

Removed: `NetClearClientJoinOrder` 0x416fc8 and `NetClearJoinOrders` 0x416f70 (no join-order
table).

## Conflicts

None with `docs/apache-proto/settled-pairs.tsv` at HEAD d2c9d252: no address of the block, on
either side, is settled there.

Two rows of the block, 0x458788 `NetGetDataStream` and 0x45bca8 `NetResolveAddr`, are also in
list b's block (`docs/apache-proto/notes/net-b.md`) with the same pairs; keep one of each at the
merge. One disagreement with list b's note, not with a settled row: its wrapper row 0x466430
says the body 0x458090 stands in `NetGetMyWorldID`'s slot. `NetGetMyWorldID` is 0x458118: it
takes no argument and returns the current connection's world ID (+0x43c) as SOCOM 1's returns
its table entry for the current connection, and `IncomingMessageFunc` calls it as in SOCOM 1.
0x458090 takes (0, out), stores 256, and asks rt_udp (0x475eb8) for a count: new.

## Still unsure

2 rows.

- 0x4577a8 (new, 352 bytes): called by `NetClientLeaves`; picks the remaining client with status
  4 and the lowest join time as the new session master, sets its status 5, stores it (0x4600e8)
  and calls the user callback. It does the work for which SOCOM 1's `NetClientLeaves` called
  `NetGetJoinOrderRange` 0x417080, and sits in the join-order slot; list b's 0x4636d0 takes
  `NetGetJoinOrderRange`'s call in the join code. Either a rewritten `NetGetJoinOrderRange` or
  new.
- 0x457908 (new, 404 bytes): broadcasts a 16-byte client-state record through
  `NetSendDmeMessage` (callers `NetJoin`, `NetLeave`, `RemoteClientConnects` and four functions
  of list b's packet-handler block, 0x461878, 0x462b68, 0x462e78, 0x462fe8); in the join-order
  slot, like SOCOM 1's `NetBroadcastClientJoinOrder` 0x417280, but
  the record has no join order. Either a rewritten `NetBroadcastClientJoinOrder` or new.

## Hints for other checkers

List b (0x460b90-0x471108):
- 0x466430 wraps 0x458090, which is new, not `NetGetMyWorldID` (see Conflicts).
- 0x465480 wraps 0x45c218, the join defaults (perhaps `NetSetDefaultJoinParams`).
- 0x460fe8 and 0x461098 are the two callers of `ParseMessageList` 0x459cc0 besides
  `IncomingMessageFunc`, where SOCOM 1 had `IncomingUDPMessage`.
- The bodies of list b's wrappers, as settled here: 0x463fd0 -> 0x457be0, 0x464840 -> 0x458dd0,
  0x464930 -> 0x459170, 0x464a28 -> 0x459528, 0x464d98 -> 0x45a420, 0x4650c0 -> 0x45bc18,
  0x4651f0 -> 0x45bca8, 0x465330 -> 0x45be70, 0x4655c0 -> 0x45a5b0, 0x465710 -> 0x45cda0,
  0x4658c8 -> 0x45cf60, 0x4659e0 -> 0x45d588, 0x465af0 -> 0x45e380, 0x465ba8 -> 0x45d828,
  0x465d90 -> 0x458218, 0x465f88 -> 0x458788, 0x466030 -> 0x456da0, 0x466238 -> 0x458380,
  0x4662f0 -> 0x458710, 0x466430 -> 0x458090, 0x466800 -> 0x458a78, 0x4668a8 -> 0x45edf8,
  0x466950 -> 0x458b28, 0x466c58 -> 0x45d8c8, 0x466e10 -> 0x45f848.

List c (0x471448-0x47e410): 0x478cc8 is the message-list parser behind the `ParseMessageList`
front 0x459cc0. `NetEnableUDP` is 0x45a4a8, as list c's note says.

List e (0x48e9d0-0x49cb58): the 10 SOCOM 1 Medius callbacks this list's wrong pairs set free
match the new rows of the Medius callback table by return constant and order (the 8-byte ones
word for word; the three 48-byte handlers are 44 bytes in SOCOM 2):

| SOCOM 1 | SOCOM 2 |
|---|---|
| 0x3cf7a0 `MediusUniqueCallbackPlayerInfoRequestHandler` | 0x49c430 |
| 0x3cf7d8 `MediusUniqueCallbackGameInfoRequestHandler` | 0x49c468 |
| 0x3cf810 `MediusUniqueCallbackChannelInfoRequestHandler` | 0x49c4a0 |
| 0x3cf818 `MediusUniqueCallbackChannelInfoResponseHandler` | 0x49c4a8 |
| 0x3cf848 `MediusUniqueCallbackFindWorldByNameRequestHandler` | 0x49c4d8 |
| 0x3cf8c0 `MediusUniqueCallbackUpdateGameResponseHandler` | 0x49c550 |
| 0x3cf8d0 `MediusUniqueCallbackChatFwdMessageHandler` | 0x49c560 |
| 0x3cf900 `MediusUniqueCallbackGetBuddyListRequestHandler` | 0x49c590 |
| 0x3cf938 `MediusUniqueCallbackAddToBuddyListRequestHandler` | 0x49c5c8 |
| 0x3cf940 `MediusUniqueCallbackAddToBuddyListResponseHandler` | 0x49c5d0 |

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1; owner
empty; flags `guess` on three rows). 191 of the list's 193 rows (29 confirmed pairs, 41 corrected
or found pairs, 121 new), then the 2 removed rows.

```tsv
0x450090	new	game, friends list: callback of the buddy-permission request (label "BuddyListConfirmation"): on success adds the player through MediusAddToBuddyList 0x499d90 with the callback 0x450120; registered by 0x450850	apache-proto-check-g37	2026-12-17		
0x450120	new	game, friends list: callback of the add-to-buddy-list request (label "AddToBuddyList"): checks the result and refreshes the friend list (0x4509d0)	apache-proto-check-g37	2026-12-17		
0x4501e0	new	game, ignore list: callback of the account-ID lookup (labels "FindIgnoreListPlayerID", "MP_PLAYER_NOT_FOUND"): adds the player through the ignore-list request 0x49a098 with the callback 0x450290	apache-proto-check-g37	2026-12-17		
0x450290	new	game, ignore list: callback of the add-to-ignore-list request (label "AddToIgnoreList"): refreshes the ignore list (0x4502d0)	apache-proto-check-g37	2026-12-17		
0x450340	new	game, ignore list: callback of the get-ignore-list request (label "GetIgnoreList"): stores each entry (0x451160) and rebuilds the UI variable IgnoreListVar (0x450bb0)	apache-proto-check-g37	2026-12-17		
0x450490	new	game, ignore list: callback of the remove-from-ignore-list request (label "RemoveFromIgnoreList"): refreshes the ignore list (0x4502d0)	apache-proto-check-g37	2026-12-17		
0x450850	new	game, friends list: callback of the player lookup (label "FindBuddyListPlayerID"): asks for the player's permission through MediusBuddyGetPermission 0x499ed0 ("MP_FRIEND_CONFIRMATION_REQUESTED", "MP_PLAYER_NOT_FOUND"); registered by 0x450640	apache-proto-check-g37	2026-12-17		
0x450990	new	game, friends list: callback of the remove-from-buddy-list request (label "RemoveFromBuddyList"): refreshes the friend list (0x4509d0)	apache-proto-check-g37	2026-12-17		
0x450a20	new	game, friends list: callback of the get-buddy-list request (label "GetBuddyList"): stores each entry (0x4512a0) and rebuilds FriendListVar (0x450d00)	apache-proto-check-g37	2026-12-17		
0x450a90	new	game, friends list: rebuilds the UI variable "FriendConfirmationListVar" from the pending friend requests (CRdrEditor, CUIVarManager::Add)	apache-proto-check-g37	2026-12-17		
0x450bb0	new	game, ignore list: rebuilds the UI variable "IgnoreListVar" from the stored ignore list (CRdrEditor, CUIVarManager::Add)	apache-proto-check-g37	2026-12-17		
0x450d00	new	game, friends list: rebuilds the UI variable "FriendListVar" from the stored friend list (CRdrEditor, CUIVarManager::Add)	apache-proto-check-g37	2026-12-17		
0x450f40	new	game, friends list: drops an entry of the pending friend-request list (vector erase, delete) and rebuilds FriendConfirmationListVar; callers 0x44ffa0, 0x450010	apache-proto-check-g37	2026-12-17		
0x451020	new	game, friends list: adds an incoming friend request to the pending list (new, vector insert) and rebuilds FriendConfirmationListVar; caller the pair of cbBuddyGetPermission	apache-proto-check-g37	2026-12-17		
0x451160	new	game, ignore list: appends one ignore-list entry (new, vector insert); caller 0x450340	apache-proto-check-g37	2026-12-17		
0x4512a0	new	game, friends list: appends one friend-list entry (new, vector insert); caller 0x450a20	apache-proto-check-g37	2026-12-17		
0x451410	new	game, friends list: clears the pending friend-request list (deletes each entry); callers 0x4516b0 and the static initialiser 0x550510	apache-proto-check-g37	2026-12-17		
0x4514f0	new	game, ignore list: clears the ignore list (deletes each entry); callers 0x4502d0, 0x451750	apache-proto-check-g37	2026-12-17		
0x4515d0	new	game, friends list: clears the friend list (deletes each entry); callers 0x4509d0, 0x4517d0	apache-proto-check-g37	2026-12-17		
0x4516b0	new	game, friends list: destroys the pending friend-request list (clear, free the storage); registered by the static initialiser 0x550510	apache-proto-check-g37	2026-12-17		
0x451730	new	game: zeroes a 12-byte list header (three words) and returns it; called by the static initialiser 0x550510 (identical copies exist elsewhere)	apache-proto-check-g37	2026-12-17		
0x451750	new	game, ignore list: destroys the ignore list (clear, free the storage); registered by the static initialiser 0x550510	apache-proto-check-g37	2026-12-17		
0x4517d0	new	game, friends list: destroys the friend list (clear, free the storage); registered by the static initialiser 0x550510	apache-proto-check-g37	2026-12-17		
0x452480	new	game, LAN play: converts an address string through the NetIpStringToBinary lock wrapper 0x465d90 and sends to it through 0x391820; caller the LAN list refresh 0x4523b0	apache-proto-check-g37	2026-12-17		
0x4525d0	new	game, LAN play: the game-list callback 0x452510 registers: fills MediusGameListResponse entries from network addresses (FindGame, vector insert) and refreshes the display (UpdateGameListDisplay)	apache-proto-check-g37	2026-12-17		
0x4541c8	new	rt_audio (audio.c): stores the current time (0x46ee38) in a global, the start of a timing; callers 0x454258, 0x454308 and the voice codec 0x487e68, 0x4881e0	apache-proto-check-g37	2026-12-17		
0x4541f0	new	rt_audio (audio.c): returns the time elapsed since 0x4541c8 (0x46ee38 minus the stored time); same callers	apache-proto-check-g37	2026-12-17		
0x454218	new	rt_audio (audio.c): adds two counts to the statistics words +0x28 and +0x30 of an object; caller the voice codec 0x487e68	apache-proto-check-g37	2026-12-17		
0x454238	new	rt_audio (audio.c): adds two counts to the statistics words +0x2c and +0x34 of an object; caller the voice codec 0x4881e0	apache-proto-check-g37	2026-12-17		
0x454258	new	rt_audio (audio.c): times one call of 0x48f188 between 0x4541c8 and 0x4541f0; caller 0x454530	apache-proto-check-g37	2026-12-17		
0x454308	new	rt_audio (audio.c): timed codec step (0x481718, 0x48f1c0, 0x48f190, 0x48f1d0 between 0x4541c8 and 0x4541f0); caller the update 0x454df0	apache-proto-check-g37	2026-12-17		
0x454410	new	rt_audio (audio.c): helper of the update 0x454df0 (0x47ee48, 0x455a88, 0x488e50, 0x46d7f8, 0x46d808)	apache-proto-check-g37	2026-12-17		
0x454530	new	rt_audio (audio.c): helper of the update 0x454df0 (0x454258, then 0x455e40)	apache-proto-check-g37	2026-12-17		
0x454578	new	rt_audio (audio.c): allocates and clears the audio object (rt_memory_allocate_init_zero, memset); caller the rt_audio entry 0x46ebb8	apache-proto-check-g37	2026-12-17		
0x4545e8	new	rt_audio (audio.c): destroys the audio object (0x488bd0, then 0x454980); caller the rt_audio entry 0x46ed70	apache-proto-check-g37	2026-12-17		
0x454628	new	rt_audio (audio.c): 8-byte getter (returns +0x5c); seven callers in the rt_audio code; was paired by position with the S1 Medius stub MediusUniqueCallbackPlayerInfoRequestHandler	apache-proto-check-g37	2026-12-17		
0x454630	new	rt_audio (audio.c): 8-byte setter (clears +4); caller 0x455c10; was paired by position with an S1 Medius callback stub	apache-proto-check-g37	2026-12-17		
0x454638	new	rt_audio (audio.c): 8-byte setter (clears +8); caller 0x455e40; was paired by position with an S1 Medius callback stub	apache-proto-check-g37	2026-12-17		
0x454640	new	rt_audio (audio.c): post-increments the counter +4 and returns the old value; caller 0x467ef8	apache-proto-check-g37	2026-12-17		
0x454658	new	rt_audio (audio.c): post-increments the counter +8 and returns the old value; caller 0x467ef8	apache-proto-check-g37	2026-12-17		
0x454670	new	rt_audio (audio.c): post-increments the counter +0 and returns the old value; five callers in the rt_audio code	apache-proto-check-g37	2026-12-17		
0x454688	new	rt_audio (audio.c): initialises the audio object (0x455998, 0x488630, 0x48f198, 0x479fa8, 0x47a680, 0x46ea80, 0x46d638, 0x469d20); caller the rt_audio entry 0x46ebb8	apache-proto-check-g37	2026-12-17		
0x454980	new	rt_audio (audio.c): releases the audio object's parts and frees it (rt_memory_free); caller 0x4545e8	apache-proto-check-g37	2026-12-17		
0x454af0	new	rt_audio (audio.c): body of the rt_audio entry 0x46ec08: copies a name (strlen, strncpy), then 0x47a4c0, 0x46ef48 and the update 0x454df0	apache-proto-check-g37	2026-12-17		
0x454c00	new	rt_audio (audio.c): body of the rt_audio entry 0x46ec38 (0x456090, 0x469ad8)	apache-proto-check-g37	2026-12-17		
0x454c58	new	rt_audio (audio.c): helper of the update 0x454df0 (0x4558a0, 0x455270)	apache-proto-check-g37	2026-12-17		
0x454cd0	new	rt_audio (audio.c): helper of the update 0x454df0 (0x455c10)	apache-proto-check-g37	2026-12-17		
0x454df0	new	rt_audio (audio.c): the update: calls the helpers 0x454c58, 0x454fa0, 0x454cd0, 0x454530, 0x454308, 0x454410 and 0x468488; callers 0x454af0 and the rt_audio entry 0x46ed40	apache-proto-check-g37	2026-12-17		
0x454fa0	new	rt_audio (audio.c): helper of the update 0x454df0 (0x456c80, 0x469e50, 0x456788)	apache-proto-check-g37	2026-12-17		
0x4550f8	new	rt_audio (audio.c): body of the rt_audio entry 0x46ec20 (strcmp over entries; 0x468200, 0x4682a8, 0x467ef8)	apache-proto-check-g37	2026-12-17		
0x455270	new	rt_audio (audio.c): 892-byte helper of 0x454c58 (0x468798, 0x468a80, 0x468d58)	apache-proto-check-g37	2026-12-17		
0x4555f0	new	rt_audio (audio.c): copies a block (memcpy) and passes it to 0x455728; eight callers in the rt_audio code	apache-proto-check-g37	2026-12-17		
0x455728	new	rt_audio (audio.c): hands a block to 0x46eaf8 and 0x47add8; callers 0x4555f0, 0x4557d0	apache-proto-check-g37	2026-12-17		
0x4557d0	new	rt_audio (audio.c): wrapper of 0x455728; callers 0x467ef8, 0x468798, 0x468a80, 0x468d58	apache-proto-check-g37	2026-12-17		
0x4558a0	new	rt_audio (audio.c): helper of 0x454c58 (0x47b700, 0x47a6e8, 0x47af00, strcmp, 0x46ea80)	apache-proto-check-g37	2026-12-17		
0x455998	new	rt_audio (audio.c): wrapper of 0x467c38; four callers	apache-proto-check-g37	2026-12-17		
0x4559d8	new	rt_audio (audio.c): tail call to 0x467e58 with the object's +0x64; 16 callers; was paired by position with an S1 Medius callback	apache-proto-check-g37	2026-12-17		
0x4559f0	new	rt_audio (audio.c): wrapper of 0x467e90; caller 0x454980	apache-proto-check-g37	2026-12-17		
0x455a38	new	rt_audio (audio.c): 8-byte getter (returns +0x68); caller 0x467ef8; was paired by position with an S1 Medius callback stub	apache-proto-check-g37	2026-12-17		
0x455a40	new	rt_audio (audio.c): 8-byte getter (returns +0x6c); caller 0x467ef8; was paired by position with an S1 Medius callback stub	apache-proto-check-g37	2026-12-17		
0x455a48	new	rt_audio (audio.c): tail call to 0x46d580 with the object's +0x6c; six callers	apache-proto-check-g37	2026-12-17		
0x455a60	new	rt_audio (audio.c): sets flag bits in +0x70; caller 0x468488	apache-proto-check-g37	2026-12-17		
0x455a70	new	rt_audio (audio.c): clears flag bits in +0x70; callers 0x456090, 0x468488	apache-proto-check-g37	2026-12-17		
0x455a88	new	rt_audio (audio.c): helper of 0x454410 (0x488bd0, 0x4889a0, 0x4881e0)	apache-proto-check-g37	2026-12-17		
0x455c10	new	rt_audio (audio.c): body of the rt_audio entry 0x46ed58, also called by 0x454cd0 (0x455ee8, 0x488bd0, 0x4888d0, 0x467ef8, the voice codec 0x487e68)	apache-proto-check-g37	2026-12-17		
0x455e40	new	rt_audio (audio.c): helper of 0x454530 (0x455f50, 0x467ef8)	apache-proto-check-g37	2026-12-17		
0x455ee8	new	rt_audio (audio.c): helper (0x4559d8, 0x4697d8); callers 0x455c10, 0x456860	apache-proto-check-g37	2026-12-17		
0x455f50	new	rt_audio (audio.c): calls 0x4559d8 when the count at +0x98 is positive; caller 0x455e40; was paired by position with an S1 Medius callback	apache-proto-check-g37	2026-12-17		
0x455f88	new	rt_audio (audio.c): body of the rt_audio entry 0x46ecf8, also called by 0x468488	apache-proto-check-g37	2026-12-17		
0x456090	new	rt_audio (audio.c): body of the rt_audio entry 0x46ed10, also called by 0x454c00, 0x4550f8, 0x455f88	apache-proto-check-g37	2026-12-17		
0x456158	new	rt_audio (audio.c): body of the rt_audio entry 0x46ed98 (0x468250)	apache-proto-check-g37	2026-12-17		
0x4561f0	new	rt_audio (audio.c): body of the rt_audio entry 0x46edb0	apache-proto-check-g37	2026-12-17		
0x456300	new	rt_audio (audio.c): body of the rt_audio entry 0x46edc8	apache-proto-check-g37	2026-12-17		
0x456430	new	rt_audio (audio.c): body of the rt_audio entry 0x46ede0 (0x469b88)	apache-proto-check-g37	2026-12-17		
0x456498	new	rt_audio (audio.c): body of the rt_audio entry 0x46ec50: stores a value at +0x78 and in the sub-object (+0x68)->+0x34	apache-proto-check-g37	2026-12-17		
0x4564b0	new	rt_audio (audio.c): body of the rt_audio entry 0x46ec68: returns the value at +0x78 through a pointer	apache-proto-check-g37	2026-12-17		
0x4564c0	new	rt_audio (audio.c): 8-byte getter (returns +0x98); five callers in the rt_audio code; was paired by position with an S1 Medius callback stub	apache-proto-check-g37	2026-12-17		
0x4564c8	new	rt_audio (audio.c): 8-byte getter (returns +0x64); caller 0x46a100; was paired by position with an S1 Medius callback stub	apache-proto-check-g37	2026-12-17		
0x4564d0	new	rt_audio (audio.c): body of the rt_audio entry 0x46ec88 (0x455a48)	apache-proto-check-g37	2026-12-17		
0x456558	new	rt_audio (audio.c): body of the rt_audio entry 0x46ece0 (0x455a48, 0x4682a8, 0x4555f0)	apache-proto-check-g37	2026-12-17		
0x456600	new	rt_audio (audio.c): body of the rt_audio entry 0x46edf8 (0x46a100)	apache-proto-check-g37	2026-12-17		
0x456660	new	rt_audio (audio.c): body of the rt_audio entry 0x46eca0	apache-proto-check-g37	2026-12-17		
0x456788	new	rt_audio (audio.c): body of the rt_audio entry 0x46ecc8, also called by 0x454980, 0x454fa0, 0x468488, 0x468d58	apache-proto-check-g37	2026-12-17		
0x456860	new	rt_audio (audio.c): body of the rt_audio entry 0x46ed28 (0x455ee8)	apache-proto-check-g37	2026-12-17		
0x4568c0	new	rt_audio (audio.c): body of the rt_audio entry 0x46ee10 (496 bytes, no calls)	apache-proto-check-g37	2026-12-17		
0x456ab0	new	rt_audio (audio.c): helper of 0x456b68 (0x47a620, 0x46ea80)	apache-proto-check-g37	2026-12-17		
0x456b68	new	rt_audio (audio.c): helper of the initialiser 0x454688 (0x47b4a8, 0x47aa78, 0x456ab0)	apache-proto-check-g37	2026-12-17		
0x456c20	new	rt_audio (audio.c): helper of 0x455270 (0x4682a8, 0x4555f0)	apache-proto-check-g37	2026-12-17		
0x456c80	new	rt_audio (audio.c): helper (0x454670, 0x4555f0); callers 0x454fa0, 0x455270, 0x468d58	apache-proto-check-g37	2026-12-17		
0x456cf0	0x4165a8	NetInitializeClients: first DME body in S1's order; DMEmalloc, memset as S1 (the NetClearAllJoinOrders call is gone); caller NetInitialize on both sides	apache-proto-check-g37	2026-12-17		
0x456da0	0x416680	NetGetClientStatus: slot between NetGetClient and NetCreateClient; the same (out status, connection, index) contract and range checks, the status read from the client record; public through the lock wrapper 0x466030	apache-proto-check-g37	2026-12-17		
0x456e20	0x416720	NetCreateClient: 172 bytes on both sides, DMEmalloc; callers the pairs of S1's (NetJoin, MyClientJoins, NetClientJoins, ClientUpdatePacketHandler) and 0x4634e0; slot after NetGetClientStatus; the map had 0x4600e8	apache-proto-check-g37	2026-12-17		
0x456ed0	0x4167d0	NetFreeClient: DmeFree; callers NetClientLeaves and NetFreeClients as in S1; slot	apache-proto-check-g37	2026-12-17		
0x456f38	0x416830	NetFreeClients: calls NetFreeClient 0x456ed0; callers NetFreeAllClients and NetLeave as in S1; slot	apache-proto-check-g37	2026-12-17		
0x457100	0x416a00	NetSendMyClientUpdate: NetGetClient, strcpy, NetSendDmeMessage as S1 (plus the connection lookups); callers NetClientJoins, NetSetMyClientObject, MyClientJoins as in S1; slot	apache-proto-check-g37	2026-12-17		
0x457238	0x416ac8	MyClientJoins: NetGetClient, NetCreateClient, NetSendMyClientUpdate, ReserveNetObjectsAndDataStreamsForClient as S1; caller NetJoin; slot between NetSendMyClientUpdate and NetClientJoins	apache-proto-check-g37	2026-12-17		
0x4572d0	0x416b50	NetClientJoins: NetGetClient, NetCreateClient, ReserveNetObjectsAndDataStreamsForClient, NetSendMyClientUpdate as S1; caller ClientUpdatePacketHandler; slot	apache-proto-check-g37	2026-12-17		
0x457498	0x416c88	NetClientLeaves: NetGetClient, NetGetObject, RemoteObjectUpdate, NetFreeRemoteObject, NetGetDataStream, DmeFree, NetFreeClient as S1 (the join-order calls replaced by 0x4577a8); callers ClientLeavesPacketHandler, RemoteClientDisconnectEvent; slot	apache-proto-check-g37	2026-12-17		
0x457aa0	new	DME: counts the objects of a connection owned by a client (NetGetObject over 4096 slots); caller 0x457908	apache-proto-check-g37	2026-12-17		
0x457be0	0x417458	NetGetAverageDelayToClient: the same median of a client's delay samples (copy, bubble sort, middle element), now over 100 samples instead of 5; public through the lock wrapper 0x463fd0; slot before NetGetBufferStatus	apache-proto-check-g37	2026-12-17		
0x457cb8	new	DME: a percentile of a client's delay samples (sorted copy of the 0x45fc68 record, index count/20); caller TimeBasePingCallback 0x45c900; companion of NetGetAverageDelayToClient 0x457be0	apache-proto-check-g37	2026-12-17		
0x458090	new	DME: reads a count from the UDP layer (0x475eb8 on a global handle); public through the lock wrapper 0x466430	apache-proto-check-g37	2026-12-17		
0x458100	new	DME: stores two values in globals; caller NetConnect_PeerToPeerUDP	apache-proto-check-g37	2026-12-17		
0x458118	0x417808	NetGetMyWorldID: now read from the current connection (+0x43c) through the connection lookup; caller IncomingMessageFunc as in S1 (and the UDP receive callbacks 0x460fe8, 0x461098); slot before NetResetTime	apache-proto-check-g37	2026-12-17		
0x4581c0	0x417878	DmeFree: rt_memory_free (the failure message is gone); S1's callers at their pairs (NetClose, NetFreeClient, NetFreeRemoteObject, NetFreeClientPointers, the data-stream handlers); slot after DMEmalloc	apache-proto-check-g37	2026-12-17		
0x458218	0x4178e8	NetIpStringToBinary: strncpy/strlen, strstr, atoi as S1's strcpy, strstr, atoi; slot between NetRegisterMallocFreeCallbacks and NetIpBinaryToString; lock wrapper 0x465d90; the map had 0x45fd90	apache-proto-check-g37	2026-12-17		
0x458380	0x417a10	NetGetClientIpAddress: the same (out string, connection, index) contract, copies the client's address string; slot after NetGetMyIpAddress; public through the lock wrapper 0x466238	apache-proto-check-g37	2026-12-17		
0x458450	0x417a70	RemoteClientConnects: NetIpStringToBinary, KM_GetLocalPublicKey, NetSendDmeMessage, rt_time_get_time_stamp as S1; callers ClientConnectsPacketHandler and RemoteClientEvent as in S1; slot	apache-proto-check-g37	2026-12-17		
0x458680	0x417be8	RemoteClientDisconnects: clears the client's record (connection, index); caller RemoteClientDisconnectEvent as in S1; slot after RemoteClientConnects	apache-proto-check-g37	2026-12-17		
0x458710	0x417c20	NetGetCurrentUDPSourceBinaryIP: slot between RemoteClientDisconnects and NetGetObject; the same (out) contract returning 0, now converting a global address string with NetIpStringToBinary into the caller's 4 bytes where S1 copied 4 stored bytes; RequestServersPacketHandler calls it through the lock wrapper 0x4662f0 where S1's calls it; the map had the Medius callback MediusUniqueCallbackAddToBuddyListResponseHandler	apache-proto-check-g37	2026-12-17		
0x458788	0x417c90	NetGetDataStream: slot after NetGetObject; callers the pairs of S1's (ReserveNetObjectsAndDataStreamsForClient, NetClientLeaves, NetEndDataStream, FindFreeDataStreamBlock, SendCloseDataStream); the lookup moved into the helper 0x4587d0; public through the lock wrapper 0x465f88; the map had 0x463bb0	apache-proto-check-g37	2026-12-17		
0x4587d0	new	DME: data-stream lookup by index that allocates the stream record on first use (DMEmalloc); worker of NetGetDataStream 0x458788 and of the data-stream functions	apache-proto-check-g37	2026-12-17		
0x458a78	new	DME: fills a 12-byte connection status (NetGetConnectStatus, NetGetValidClientCount and a count at +0x440); public through the lock wrapper 0x466800	apache-proto-check-g37	2026-12-17		
0x458b28	0x417ef0	NetGetServerVersion: copies a 16-byte version string (now per connection, +0x418) as S1 copies its table entry; public through the lock wrapper 0x466950; slot after NetGetValidClientCount and the new 0x458a78	apache-proto-check-g37	2026-12-17		
0x458ba8	0x417f20	NetSetClientTargetActive: the same min/max update and bit set (range checks added); callers NetGetFilteredObjectTargetClients and FilterTargetClientBitmask as in S1	apache-proto-check-g37	2026-12-17		
0x458c08	0x417f68	FilterTargetClientBitmask: NetGetClient, NetSetClientTargetActive as S1; caller NetSendFilteredMessage 0x459528; slot before SendPacket	apache-proto-check-g37	2026-12-17		
0x458dd0	0x418130	NetSendMessageByUDPToIP: memcpy, NetIpBinaryToString as S1, the send now through the new UDP layer (0x476c60) after NetEnableUDP; callers RequestServersPacketHandler and NetRequestServersOnSubnet as in S1; lock wrapper 0x464840; slot after SendPacket	apache-proto-check-g37	2026-12-17		
0x458ed8	0x418328	NetSendMessageByUDP: the first of NetSendMessage's two send paths as in S1, through the UDP send 0x476c60 that NetSendMessageByUDPToIP uses; slot	apache-proto-check-g37	2026-12-17		
0x459058	0x418450	NetSendMessageByTCP: the second send path of NetSendMessage, ending in SendPacket as S1; slot before NetSendMessage	apache-proto-check-g37	2026-12-17		
0x459170	0x418640	NetSendMessage: the UDP and TCP paths 0x458ed8, 0x459058 as S1; callers NetSendApplicationMessage, NetSendDmeMessage, NetSendTargetClientBitmask, NetLeave as in S1; lock wrapper 0x464930; slot	apache-proto-check-g37	2026-12-17		
0x4593b0	0x4186d0	NetSendTargetClientBitmask: NetGetClient, NetSendMessage; callers NetSendObjectFullUpdate, NetSendFilteredMessage, SendFieldUpdate as in S1; slot	apache-proto-check-g37	2026-12-17		
0x459528	0x418800	NetSendFilteredMessage: FilterTargetClientBitmask then NetSendTargetClientBitmask as S1; public through the lock wrapper 0x464a28; slot	apache-proto-check-g37	2026-12-17		
0x459638	0x4188c8	NetSendDmeMessage: calls NetSendMessage; S1's callers at their pairs; slot after NetSendApplicationMessage	apache-proto-check-g37	2026-12-17		
0x459690	0x418900	RemoteObjectCreation: NetGetObject; caller NetObjectFullUpdatePacketHandler as in S1; slot	apache-proto-check-g37	2026-12-17		
0x459708	0x418968	RemoteObjectUpdate: NetGetObject; S1's callers at their pairs; slot	apache-proto-check-g37	2026-12-17		
0x4597a8	0x4189e0	RemoteObjectDelete: NetGetObject; caller NetFreeRemoteObject as in S1; slot	apache-proto-check-g37	2026-12-17		
0x459820	0x418a48	NetFreeRemoteObject: NetGetObject, RemoteObjectDelete, NetGetClient, DmeFree as S1; S1's five callers at their pairs	apache-proto-check-g37	2026-12-17		
0x459998	0x418b40	NetFreeLocalObject: NetFreeRemoteObject, NetSendDmeMessage; caller NetFreeObject as in S1; slot	apache-proto-check-g37	2026-12-17		
0x459be8	0x418cf8	FindFreeLocalObject: NetGetClient; caller NetObjectFullUpdatePacketHandler as in S1; slot after LocalObjectName2Index	apache-proto-check-g37	2026-12-17		
0x459cc0	0x418d80	ParseMessageList: slot after FindFreeLocalObject; callers IncomingMessageFunc and the UDP receive callbacks 0x460fe8, 0x461098, as S1's are IncomingMessageFunc and IncomingUDPMessage; now a 48-byte front that hands the list to 0x478cc8	apache-proto-check-g37	2026-12-17		guess
0x459cf0	0x419028	RemoteClientDisconnectEvent: NetGetClient, NetClientLeaves, RemoteClientDisconnects as S1; callers RemoteClientEvent and the UDP callback 0x460ef8; slot	apache-proto-check-g37	2026-12-17		
0x459f58	0x419140	RemoteClientEvent: RtMsgToDmeConnectionIndex, RemoteClientConnects, RemoteClientDisconnectEvent as S1; caller NetConnect_ClientServerTCP; slot before NetInitialize	apache-proto-check-g37	2026-12-17		
0x45a420	0x419708	NetAssignLocalServer: an address string through NetIpStringToBinary as S1 (after NetEnableUDP); public through the lock wrapper 0x464d98; slot after NetInitialize	apache-proto-check-g37	2026-12-17		
0x45a4a8	0x419748	NetEnableUDP: once only, fills the UDP options (sizes, the receive and timeout callbacks 0x460c80 ... 0x461108) and opens the UDP layer (0x4759e0); callers NetHostPeerToPeer and NetConnect_PeerToPeerUDP as in S1, now also the other UDP users (NetSendMessageByUDPToIP, NetAssignLocalServer, NetRequestServersOnSubnet, NetResolveAddr); slot between NetAssignLocalServer and NetRequestServersOnSubnet; the map had 0x4763e0	apache-proto-check-g37	2026-12-17		
0x45a5b0	0x419800	NetRequestServersOnSubnet: sends through NetSendMessageByUDPToIP as S1 ("0.0.0.0"); public through the lock wrapper 0x4655c0; slot before NetFreeAllObjects	apache-proto-check-g37	2026-12-17		
0x45a6e0	0x4198e8	IncomingMessageFunc: RtMsgToDmeConnectionIndex, NetGetMyWorldID, ParseMessageList as S1; caller NetConnect_ClientServerTCP; slot	apache-proto-check-g37	2026-12-17		
0x45a790	0x419950	MapMsgClientFailureReason: caller MsgClientConnectCallback 0x45aa60 as in S1; slot after IncomingMessageFunc	apache-proto-check-g37	2026-12-17		
0x45a870	0x419a00	MyClientConnectsPeerToPeer: KM_SetLocalClientID as S1; callers NetHostPeerToPeer and the UDP callback 0x460c28; slot	apache-proto-check-g37	2026-12-17		
0x45aa60	0x419be8	MsgClientConnectCallback: RtMsgToDmeConnectionIndex, rt_msg_client_get_connection_ip, MapMsgClientFailureReason as S1; caller NetConnect_ClientServerTCP; slot	apache-proto-check-g37	2026-12-17		
0x45ad50	0x419da0	MsgClientDisonnectCallback: RtMsgToDmeConnectionIndex, then the disconnect callback with (connection, ..., 1, 0) as S1; caller NetConnect_ClientServerTCP; slot before NetSetDefaultConnectParams	apache-proto-check-g37	2026-12-17		
0x45af70	0x41a020	NetConnect_ClientServerTCP: S1's callee sequence (NetSetNATServiceAddr, strlen, memset, strncpy, rt_msg_client_set_default_connect_options ... rt_msg_client_connect ... rt_time_elapsed); caller NetConnect	apache-proto-check-g37	2026-12-17		
0x45b488	0x41a390	NetConnect_PeerToPeerUDP: NetEnableUDP, NetIpStringToBinary, NetGetLocalTime, NetUpdate as S1; caller NetConnect (its UDP branch); slot after NetConnect_ClientServerTCP	apache-proto-check-g37	2026-12-17		
0x45bc18	0x41a718	NetSetNATServiceAddr: slot between NetHostPeerToPeer and NetSetDefaultResolveAddrParams; callers NetConnect_ClientServerTCP and NetResolveAddr as in S1; S1's 8-byte stub now stores a 24-byte address; lock wrapper 0x4650c0	apache-proto-check-g37	2026-12-17		
0x45bca8	0x41a760	NetResolveAddr: the body (NetSetNATServiceAddr as S1, NetEnableUDP, 0x475c98); slot after NetSetDefaultResolveAddrParams; the map had its lock wrapper 0x4651f0	apache-proto-check-g37	2026-12-17		
0x45be70	0x41a8d8	NetIncomingClient: the same checks and result codes (1 and 30; 23; 17), then the new accept step 0x45bf60; public through the lock wrapper 0x465330; slot after NetSetDefaultIncomingClientParams	apache-proto-check-g37	2026-12-17		
0x45bf60	new	DME: the accept step of NetIncomingClient 0x45be70 (fills a record: memset, strncpy, then 0x476460)	apache-proto-check-g37	2026-12-17		
0x45c188	0x41a940	NetSetMyClientReceiveBroadcast: DmeToRtMsgConnectionIndex, rt_msg_client_receive_broadcasts, NetMapMsgClientError as S1; caller NetJoin; slot	apache-proto-check-g37	2026-12-17		
0x45c218	new	DME: fills the join defaults (memset and fields); public through the lock wrapper 0x465480 that zNetJoin calls before NetJoin (guess NetSetDefaultJoinParams)	apache-proto-check-g37	2026-12-17		guess
0x45c900	0x41adc8	TimeBasePingCallback: SendTimebaseCorrection stores it in the ping slot as S1's stores TimeBasePingCallback; rt_time_get_time_stamp; slot between FindFreePingSlot and SendTimebaseCorrection	apache-proto-check-g37	2026-12-17		
0x45ca60	0x41aef8	SendTimebaseCorrection: FindFreePingSlot, the send, NetGetLocalTime as S1, and stores the callback 0x45c900; callers NetUpdate and 0x4634e0; slot	apache-proto-check-g37	2026-12-17		
0x45cda0	0x41b0e0	NetPingIP: slot between NetPing and NetRequestCreateRemoteNamedObject, public through the lock wrapper 0x465710 with no caller (as S1's has none); takes an address string (strlen, strncpy, lookup 0x460640) and pings with time stamps, but through new message-client calls (0x481c50, 0x4821f0, 0x4828e0) instead of FindFreePingSlot and NetSendMessageByUDPToIP	apache-proto-check-g37	2026-12-17		guess
0x45cf60	0x41b1d8	NetRequestCreateRemoteNamedObject:LocalObjectName2Index, strcpy, memcpy, NetSendDmeMessage as S1; public through the lock wrapper 0x4658c8; slot before NetCreateObject	apache-proto-check-g37	2026-12-17		
0x45d588	0x41b640	NetOpenDataStream: NetGetClient, the data-stream lookup, DMEmalloc as S1; public through the lock wrapper 0x4659e0; slot after NetCreateObject	apache-proto-check-g37	2026-12-17		
0x45d828	0x41b848	NetEndDataStream: NetGetDataStream 0x458788 as S1; public through the lock wrapper 0x465ba8; slot	apache-proto-check-g37	2026-12-17		
0x45d8c8	0x41b8a8	NetRequestObjectPrivateOwnership: NetGetObject, NetSendDmeMessage, RemoteObjectUpdate as S1; public through the lock wrapper 0x466c58; slot	apache-proto-check-g37	2026-12-17		
0x45dad8	0x41ba40	NetGetFilteredObjectTargetClients: NetGetObject, NetGetClient, NetSetClientTargetActive as S1; callers NetSendObjectFullUpdate and SendFieldUpdate 0x45de88 as in S1	apache-proto-check-g37	2026-12-17		
0x45dc38	new	DME: packs an object's changed fields for SendFieldUpdate 0x45de88 (GlobalFieldErrorExceedsThreshold 0x45ea48, memcpy)	apache-proto-check-g37	2026-12-17		
0x45de88	0x41bb70	SendFieldUpdate: NetGetObject, NetGetFilteredObjectTargetClients, NetSendTargetClientBitmask, NetSendDmeMessage as S1 (the field packing moved into 0x45dc38); caller SendClientNetObjectUpdates; slot before NetSendObjectFullUpdate	apache-proto-check-g37	2026-12-17		
0x45dfb0	0x41bd40	NetSendObjectFullUpdate: S1's callees in order (NetGetObject, NetGetFilteredObjectTargetClients, strcpy, memcpy, NetGetClient, NetSendTargetClientBitmask, NetSendDmeMessage); caller SendClientNetObjectUpdates	apache-proto-check-g37	2026-12-17		
0x45e380	0x41c078	NetAddToDataStream: the data-stream lookup and memcpy as S1, now into an rt_circ_buf; public through the lock wrapper 0x465af0; slot after NetSendObjectFullUpdate	apache-proto-check-g37	2026-12-17		
0x45e498	0x41c1a0	ElementErrorExceedsThreshold: double-precision compare of field errors (fptodp, dpsub, dpmul, dpadd, dpcmp) as S1; caller GlobalFieldErrorExceedsThreshold 0x45ea48; slot	apache-proto-check-g37	2026-12-17		
0x45ea48	0x41c4b8	GlobalFieldErrorExceedsThreshold: calls ElementErrorExceedsThreshold as S1; slot before NetGetDataStreamPacket; now called from the field packer 0x45dc38	apache-proto-check-g37	2026-12-17		
0x45eb88	0x41c580	NetGetDataStreamPacket: the data-stream lookup and memcpy as S1 (over rt_circ_buf); caller SendClientDataStreams; slot	apache-proto-check-g37	2026-12-17		
0x45ece0	0x41c710	SendCloseDataStream: NetGetDataStream, NetGetSessionMasterClientIndex, NetSendDmeMessage as S1; caller SendClientDataStreams; slot	apache-proto-check-g37	2026-12-17		
0x45edf8	0x41c808	NetDataStreamBytesFree: (out, stream index) through the data-stream lookup as S1; public through the lock wrapper 0x4668a8; slot before SendClientDataStreams	apache-proto-check-g37	2026-12-17		
0x45ee90	0x41c868	SendClientDataStreams: S1's callees (NetGetSessionMasterClientIndex, NetGetClient, the stream lookup, litodp, dpmul, dpcmp, NetGetDataStreamPacket, NetSendDmeMessage, DmeFree, SendCloseDataStream); caller NetUpdate	apache-proto-check-g37	2026-12-17		
0x45f1c8	0x41ca98	SendClientNetObjectUpdates: NetGetObject, NetSendObjectFullUpdate, NetGetClient, SendFieldUpdate as S1; caller NetUpdate; slot	apache-proto-check-g37	2026-12-17		
0x45f420	new	DME: per-connection receive pump: rt_msg_client_update on each connection and the UDP layer (0x47fa70, 0x4769e8, 0x4769b8), errors through NetMapMsgClientError; callers NetTick, NetUpdate	apache-proto-check-g37	2026-12-17		
0x45f848	new	DME: copies a 24-byte address record from a global into the caller's size-checked struct; public through the lock wrapper 0x466e10	apache-proto-check-g37	2026-12-17		
0x45fba8	0x41d2c8	NetMapMsgClientError: the same message-client error mapping (0 to 0, 2 to 23, 8 to 22, 25 to 2 ...) widened to a 29-case table; S1's callers at their pairs; slot after NetClose	apache-proto-check-g37	2026-12-17		
0x45fc68	new	DME: gets or allocates a client's delay-sample record (416 bytes, DMEmalloc); callers NetGetAverageDelayToClient 0x457be0, 0x457cb8, RemoteClientConnects, TimeBasePingCallback	apache-proto-check-g37	2026-12-17		
0x45fcf8	new	DME: frees the records of a global table (DmeFree, slots cleared); caller NetClose	apache-proto-check-g37	2026-12-17		
0x45fd58	new	DME: connection lookup (index below 4 into the connection table), called by about 70 DME functions; was paired with NetClearClientJoinOrder	apache-proto-check-g37	2026-12-17		
0x45fd90	new	DME: gets or allocates a 1100-byte global record (DMEmalloc); callers NetConnect_ClientServerTCP, NetHostPeerToPeer, NetConnect_PeerToPeerUDP; was paired with NetIpStringToBinary	apache-proto-check-g37	2026-12-17		
0x45fe20	new	DME: frees one global record (DmeFree); caller NetClose	apache-proto-check-g37	2026-12-17		
0x45fe78	new	DME: client lookup (connection, index below 256) through the connection lookup; about 30 callers; was paired with NetClearJoinOrders	apache-proto-check-g37	2026-12-17		
0x45ff00	new	DME: allocates a per-connection record (DMEmalloc) after the connection lookup; callers NetHostPeerToPeer, RemoteClientConnects, MyClientConnectsPeerToPeer, MsgClientConnectCallback	apache-proto-check-g37	2026-12-17		
0x45ffb8	new	DME: frees a connection's record (DmeFree); caller NetClose	apache-proto-check-g37	2026-12-17		
0x460038	new	DME: reads a field of a connection record; callers NetPing, NetSendMessageByUDP	apache-proto-check-g37	2026-12-17		
0x460080	new	DME: copies a 16-byte string into a connection record; caller NetConnect_ClientServerTCP	apache-proto-check-g37	2026-12-17		
0x4600e8	new	DME: stores a client index at connection +0x404 (the session master, a guess from its callers NetJoin, NetLeave, the connects and 0x4577a8); was paired with NetCreateClient	apache-proto-check-g37	2026-12-17		
0x460138	new	DME: per-update pass over a connection's clients with the local time and NetIpBinaryToString; caller NetUpdate	apache-proto-check-g37	2026-12-17		
0x460268	new	DME: queries the UDP layer (0x475eb8) for a connection; callers RequestServersPacketHandler, NetIncomingClient	apache-proto-check-g37	2026-12-17		
0x460308	new	DME: compares an address string (strncmp) and checks the elapsed time; helper of 0x45cda0	apache-proto-check-g37	2026-12-17		
0x4603f8	new	DME: per-tick pass over the new message-client calls (0x481f28, 0x4821f0) with timeouts (rt_time_elapsed); callers NetTick, NetUpdate	apache-proto-check-g37	2026-12-17		
0x460640	new	DME: finds an entry by address string (strncmp); helper of 0x45cda0	apache-proto-check-g37	2026-12-17		
0x460740	new	DME: closes a message-client handle (0x481bd8) and clears its record; callers NetClose, 0x45cda0	apache-proto-check-g37	2026-12-17		
0x460858	new	DME: client-lookup helper with no caller in the image	apache-proto-check-g37	2026-12-17		
0x460900	new	DME: per-update pass over a connection's clients; caller NetUpdate	apache-proto-check-g37	2026-12-17		
0x460a70	new	DME: frees all data streams (DmeFree, rt_circ_buf_destroy); callers NetClose, NetLeave	apache-proto-check-g37	2026-12-17		
0x460b18	new	DME: disconnects a connection (NetDisconnect with its handle +0x438); callers NetConnect, NetHostPeerToPeer, NetUpdate	apache-proto-check-g37	2026-12-17		
removed	0x416fc8	NetClearClientJoinOrder: S2 keeps no join-order table (its clients carry a join time); the map's partner 0x45fd58 is the new connection lookup	apache-proto-check-g37	2026-12-17		
removed	0x416f70	NetClearJoinOrders: no join-order table in S2; S1's callers (NetFreeClients, NetJoin) no longer clear one; the map's partner 0x45fe78 is the new client lookup	apache-proto-check-g37	2026-12-17		
```
