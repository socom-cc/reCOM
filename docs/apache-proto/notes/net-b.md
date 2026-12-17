# Stage 2: the network library area, list b (SOCOM 2 prototype lane, 2026-12-17)

List `build/apache-proto/wave11/net-b.md`: SOCOM 2 0x460b90-0x471108, the second of seven
address-ordered lists of the network library area 0x450000-0x4b0000. 193 uncertain rows: 29 unsure,
7 deviating `below-line` (one of them `slot-only`), 157 new; no sampled rows (the list holds only
uncertain rows). Pairing by `python tools/release/compare.py --lane apache-proto` at HEAD d2c9d252;
checked by `apache-proto-check-g38`, who did not write the tool. "SOCOM 2" is `s2_proto.elf` (the
tool's "release"), "SOCOM 1" is `SCUS_971.34` (the tool's "prototype"); S2 and S1 in the tables.
Ghidra was not needed: both images were read with the tools' decoder; the scratch scripts are in
`build/apache-proto/check-g38/`. Every row was read, at least its calls, callers and loads.

## What the list covers

| S2 range | library object | rows |
|---|---|---|
| 0x460b90-0x463be0 | DME (the network engine) body tail: the rt_udp and rt_msg_client callbacks, the packet handlers and `RegisterDMEmessages`, the join code, `NetGetClientVersion` (S1 0x41d320-0x41ebb0, 0x417ec8) | 40 |
| 0x463fd0-0x467528 | DME lock wrappers (rt_mutex_lock, body, rt_mutex_unlock) not called by the game, the two remaining voice-channel wrappers, one wrapper with its body inlined (0x467470) | 40 |
| 0x467a00 | DME `NetRegisterDataStream` (the registration tail 0x467470-0x467ef8) | 1 |
| 0x467b78-0x46a100 | the rt_audio voice library (new): channel objects, member slots, packet building, the receive handlers | 37 |
| 0x46d110-0x46d3a0 | MD5 (new), used by rt_msg_client; sits between XMOD and lintPickTablePrime | 5 |
| 0x46d468-0x46da20 | rt_audio list helpers (new), in the same gap | 21 |
| 0x46ea70-0x46ef48 | rt_audio head: its version getter, IP-string helpers, the public forwarders the DME voice code calls, the millisecond clock, a thread sleep | 29 |
| 0x46ef80-0x46f660 | `rt_circ_buf.c` (S1 0x40c568-0x40d070, the same order) | 7 |
| 0x46f720-0x471108 | `rt_comm`, `rt_comm_platform2` (S1 0x405e50-0x407630, the same order) | 13 |

The RSA rows between 0x46a1d8 and 0x46e9d8 were settled by `apache-proto-check-snd` and are not in
the list. The rt_audio code continues outside the list at 0x4541c8-0x456cf0 (list a) and reaches
the codecs at 0x487918.. (lists d and e).

## Checked rows

| S2 | S1 | tool | verdict | reason |
|---|---|---|---|---|
| 0x4613e0, 0x461568, 0x4615b0, 0x461700, 0x461810, 0x461e28, 0x462010, 0x462708, 0x462a10 | `ClientConnects`, `ClientLeaves`, `ClientUpdate`, `RequestServers`, `ServerResponse`, `RequestOwnership`, `NetObjectFullUpdate`, `DataStreamUpdate`, `DataStreamEnd` `PacketHandler` | unsure 0.27-0.47 | confirmed | registered at the same position by `RegisterDMEmessages` on both sides (17, 19, 16, 20, 21, 12, 5, 15, 6), S1's calls |
| 0x463290 | 0x41ebb0 `RegisterDMEmessages` | unsure 0.250 | confirmed | caller NetInitialize; registers S1's handlers in S1's order (below) |
| 0x46f090, 0x46f138, 0x46f2f0, 0x46f5f0, 0x46f660 | `rt_circ_buf_free`, `_use`, `_copy`, `_get_start_used_ptr`, `_get_start_avail_ptr` | unsure 0.37-0.43 | confirmed | unbroken `rt_circ_buf.c` run in S1's order, the same calls and rt_msg_client callers; the assert prints are gone |
| 0x46f420 | 0x40cc40 `rt_circ_buf_normalize_with_buf` | deviating 0.392, below-line | confirmed | as above |
| 0x46f8e8, 0x46f930 | `rt_comm_shutdown`, `rt_comm_create` | deviating 0.579 below-line; unsure 0.336 | confirmed | rt_comm in S1's order, the same callees and callers |
| 0x4707a8, 0x470d70 | `rt_comm_platform2_create`, `rt_comm_platform2_receive` | unsure 0.403; deviating 0.426 below-line | confirmed | the same sce calls, slot, callers |
| 0x463bb0 | 0x417c90 `NetGetDataStream` | unsure 0.343 | **wrong**: is 0x417ec8 `NetGetClientVersion` | copies "1.32.0050" (S1 "1.17.S001"), NetInitialize's first DME call as in S1; `NetGetDataStream` is 0x458788 |
| 0x4651f0 | 0x41a760 `NetResolveAddr` | unsure 0.218 | **wrong**: the lock wrapper, new | its body 0x45bca8 is `NetResolveAddr` |
| 0x460b90, 0x460b98, 0x460ba0 | Medius size stubs (`...AddToBuddyListFwdConfirmationResponse`, `...GetPolicyRequest`, `...GetAnnouncementsRequest` handlers) | unsure 0.500 | **wrong**: new DME helpers | `a0 < 256`, `a0 & 0xff`, `a0 < 4`; the S1 stubs return a message size and are loaded by `RegisterPackets` |
| 0x467e48, 0x467e50, 0x467eb0, 0x467eb8 | Medius `...DisbandClanRequest`, `...GetClanByIDRequest`, `...GetClanByNameRequest`, `...GetClanByNameResponse` handlers | deviating 0.500 x3, 0.250 (slot-only), below-line | **wrong**: new rt_audio accessors | load word +0, +4, +0x54; copy a 64-byte name |
| 0x467ee8, 0x467ef0, 0x469ef8, 0x46d7f0, 0x46d9a0, 0x46d9a8, 0x46eca0 | Medius `...TransferClanLeadershipRequest`, `...AddPlayerToClanRequest`, `...AddPlayerToClanResponse`, `...RemovePlayerFromClanRequest`, `...InvitePlayerToClanRequest`, `...CheckMyClanInvitationsRequest`, `...CheckMyClanInvitationsResponse` handlers | unsure 0.444-0.545 | **wrong**: new rt_audio accessors and one public call | a0+16, word +0xc, a tail call on +80, word +0x850, word +4, word +0, a call of 0x456660 |
| 0x4614f8, 0x461878, 0x461a50, 0x461c68, 0x4624a0 | - | new | missed pairs: `ServerVersion`, `AcceptClient`, `Ping`, `PacketFragment`, `FieldUpdate` `PacketHandler` | registered 1st, 10th, 2nd, 3rd, 4th on both sides, with S1's calls |
| 0x4634e0 | - | new | missed pair: 0x41dbf0 `RequestClientJoinPacketHandler` | S1's calls in order; no longer registered, called by the new join handlers |
| 0x467a00 | - | new | missed pair: 0x41f7d8 `NetRegisterDataStream` | the same table stores; slot before `NetRegisterObjectFilter` |
| 0x46ef80 | - | new | missed pair: 0x40c568 `rt_circ_buf_create` | first of `rt_circ_buf.c`; memset 24, allocate, caller `rt_msg_client_create_new_connection_index` |
| 0x46f720 | - | new | missed pair: 0x405e50 `rt_comm_get_version_string_ptr` | returns "rt_comm version: 1.03.0024" |
| 148 other new rows | - | new | confirmed new | one line each in the block |

**RegisterDMEmessages, side by side** (the evidence for the DME handler rows). S1 registers 23
handlers, S2 25. Positions 1-21 correspond one for one: 1 ServerVersion 0x4614f8, 2 Ping 0x461a50,
3 PacketFragment 0x461c68, 4 FieldUpdate 0x4624a0, 5 NetObjectFullUpdate 0x462010, 6 DataStreamEnd
0x462a10, 7-9 SessionMaster, RequestClientJoin, RequestClientConnect: registered with no handler
(a dummy ID on the stack), 10 AcceptClient 0x461878, 11 DeleteNetObject 0x461e00, 12
RequestOwnership 0x461e28, 13 GrantOwnership 0x461f48, 14 ReleaseOwnership 0x461fb0, 15
DataStreamUpdate 0x462708, 16 ClientUpdate 0x4615b0, 17 ClientConnects 0x4613e0, 18
ClientDisconnects: no handler, 19 ClientLeaves 0x461568, 20 RequestServers 0x461700, 21
ServerResponse 0x461810. S1's 22 ReceiveEnable and 23 ClientJoinOrder are gone; S2 adds four new
handlers 0x462b68, 0x462c70, 0x462e78, 0x462f68. The three committed pairs among them outside the
list (11, 13, 14) agree.

## The line (0.70)

Every row was checked, so the figures are counts, not samples.

| similarity band | below-line pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 1 | 0 | 1 (0x467eb8 0.250, slot-only: an rt_audio name copy on a Medius callback) |
| 0.30 to 0.50 | 2 | 2 | 0 |
| 0.50 to 0.70 | 4 | 1 | 3 (0x467e48, 0x467e50, 0x467eb0 at 0.500: 8-byte rt_audio accessors on 8-byte Medius size stubs) |
| 0.70 and above | none in the list | - | - |

The tool's 29 unsure rows (no `below-line` flag): 17 right, 12 wrong.

| similarity band | unsure | right | wrong |
|---|---|---|---|
| below 0.30 | 5 | 4 | 1 (0x4651f0, a lock wrapper) |
| 0.30 to 0.50 | 15 | 13 | 2 (0x463bb0 NetGetClientVersion on NetGetDataStream; 0x469ef8 a tail call on a Medius callback) |
| 0.50 to 0.70 | 9 | 0 | 9 (tiny accessors on Medius size stubs, all `position` / `ambiguous`) |

The line separates nothing here. Every right pair below it is a library rebuilt without asserts
(rt_circ_buf, rt_comm) or a DME handler that grew; every wrong one is the tool's known fault of
tiny same-shaped functions paired by position across libraries (14 of the 16 wrong rows), plus
one lock wrapper and one moved version function (0x463bb0).

## Findings

- **The DME packet protocol was reworked.** S2 keeps S1's message registrations and handler
  order, drops the handlers of six messages (four registered with no handler: session master,
  client connect, client join, client disconnect; two no longer registered: receive-enable and
  join order), inlines `FieldUpdate` into its handler, and adds four handlers for a new join
  protocol; `RequestClientJoinPacketHandler`'s code survives as 0x4634e0, called from them, with
  the join-order functions replaced by a counter (0x4636d0).
- **The DME moved to rt_udp.** 0x45a4a8 hands six new callbacks (0x460c80..0x461108) to the rt_udp
  call 0x4759e0 (rt_udp version 01.02.0041); they stand where S1 had `IncomingUDPMessage` and
  `UdpTimeoutCallback` (both removed in the map) and the client-connect messages (a reading, not
  a pair). `NetConnect_ClientServerTCP` loads one
  callback more than in S1 (0x461148).
- **The DME version and build-time functions moved to the end of the DME body** (0x463bb0,
  0x463be0), after a new table reset 0x463b80.
- **The lock wrappers in this list** wrap 39 bodies: 13 already paired in the map, 3 paired by
  this block (0x45bca8, 0x458788, 0x467a00), 19 identified for list a by code or slot (see the
  hints; one of them, 0x458710, is paired with a Medius callback), 2 new
  (0x458a78, 0x45f848) and the voice-channel calls 0x47f418 and 0x47f848. One public call
  (0x467470) has its body inlined into the wrapper.
- **rt_audio is a new library** (version string "rt_audio version: 1.08.0003", returned by 0x46ea70).
  Its public forwarders 0x46ec08..0x46ee10 are called only by the DME voice-channel code
  0x47f360..0x4812a8; its internals sit in three pieces (0x4541c8..0x456cf0, 0x467b78..0x46a100,
  0x46d468..0x46da20) and use their own millisecond clock (COP0 Count / 294912) and a rand of the
  Microsoft LCG constants. The 14 wrong Medius-stub pairs fall on its accessors and on three
  tiny DME helpers. The RSA note calls the helpers at 0x46d468..0x46da20 Medius list helpers;
  their callers are rt_audio's (0x454410..0x456300, 0x468798..0x469e50), so they are named
  rt_audio here (both settle them new).
- **The network libraries were built without asserts.** No "RT_COMM ASSERT FAILED", no
  `rt_circ_buf.c` assert strings: `rt_comm_platform_assert` is gone, and the rt_circ_buf
  functions lost their prints (hence 0.37-0.43). rt_comm adds a 16-bit-port send/receive path
  (`sceBInetSendToU16`, `sceBInetRecvFromU16`) and three getters.
- **An exact pair outside the list is wrong.** 0x46f730 is exact with `rt_msg_client_get_build_timestamp`
  0x40ec58, but it is `rt_comm_get_build_timestamp` 0x405e60: it follows the rt_comm version getter
  0x46f720 and precedes `rt_comm_startup`, as in S1; the two timestamp functions are one code with
  different time strings. S2's `rt_msg_client` pair is 0x481908 / 0x481918 (list d), before
  `rt_msg_client_startup` 0x481a70. The three rows are in the block (outside the list).

## New and removed

New: the 148 rows confirmed `new` above plus the 15 wrong pairs split to `new`: one line each in
the block. Names are proposed only for `MD5Init`, `MD5Update`, `MD5Final` (the MD5 initial words; the
usual interface names, flagged `guess`) and `rt_audio_get_version_string_ptr` (its version string
and the getters of rt_comm and rt_msg_client; flagged `guess`). The lock wrappers take the public
name of their body and the body gets the suffix `_Unlocked` (the user's rule of 2026-12-14,
recorded in the medius-interface note); for the bodies known only by slot the name waits for
list a.

Removed (in the block): `FieldUpdate` (inlined), `SessionMasterPacketHandler`,
`RequestClientConnectPacketHandler`, `ClientDisconnectsPacketHandler` (their messages are registered
with no handler), `ReceiveEnablePacketHandler`, `ClientJoinOrderPacketHandler` (messages dropped),
`rt_comm_platform_assert` (no asserts).

## Conflicts

None with `docs/apache-proto/settled-pairs.tsv` at HEAD d2c9d252: no address of the block is settled
there. The block corrects one exact pair of the map (0x46f730), which is not a settled row.

## Still unsure

None of the 193 rows. Open points, not blocking:

- 0x4636d0 (new) takes `NetGetJoinOrderRange`'s call in the join code but computes only the next
  number; it could be called a reworked `NetGetJoinOrderRange`. Left as new.
- The bodies named by slot only in the wrapper lines (below) are list a's rows and were not read
  line by line.

## Hints for other checkers

List a (0x450090-0x460b18), by the wrappers of this list and the DME's S1 order:
- 0x457be0 is `NetGetAverageDelayToClient` 0x417458: the same median of stored delays (5 samples
  grown to 100); wrapper 0x463fd0.
- 0x459528 is `NetSendFilteredMessage` 0x418800 and 0x458c08 `FilterTargetClientBitmask` 0x417f68:
  0x459528 calls 0x458c08 then `NetSendTargetClientBitmask` as S1; 0x458c08 sits after
  `NetSetClientTargetActive` as in S1.
- 0x45bc18 is `NetSetNATServiceAddr` 0x41a718 (slot; `NetConnect_ClientServerTCP` calls it first as
  S1); 0x45c188 is `NetSetMyClientReceiveBroadcast` 0x41a940 (the same three calls; NetJoin calls
  it); 0x458b28 is `NetGetServerVersion` 0x417ef0 (copies the version the ServerVersion handler
  stores); 0x458710 is `NetGetCurrentUDPSourceBinaryIP` 0x417c20 (its wrapper stands at
  RequestServersPacketHandler's call; now paired unsure with a Medius callback).
- By slot and calls: 0x45cda0 `NetPingIP`, 0x45d588 `NetOpenDataStream`, 0x45d828
  `NetEndDataStream`, 0x45e380 `NetAddToDataStream`, 0x456da0 `NetGetClientStatus`, 0x458380
  `NetGetClientIpAddress`, 0x458090 `NetGetMyWorldID`, 0x45a420 `NetAssignLocalServer`, 0x45a5b0
  `NetRequestServersOnSubnet`, 0x45be70 `NetIncomingClient`, 0x45edf8 perhaps
  `NetDataStreamBytesFree`; 0x458218 holds `NetIpStringToBinary`'s slot although the map pairs that
  function with 0x45fd90.
- `NetConnect_ClientServerTCP` 0x45af70 loads 0x45aa60, 0x45ad50, 0x459f58, `IncomingMessageFunc`
  0x45a6e0 in S1's order: 0x45aa60 = `MsgClientConnectCallback` 0x419be8, 0x45ad50 =
  `MsgClientDisonnectCallback` 0x419da0, 0x459f58 = `RemoteClientEvent` 0x419140.
- 0x458450 stands at `RemoteClientConnects`' place (KM_GetLocalPublicKey, NetSendDmeMessage,
  rt_time_get_time_stamp), called from the connection events.

List c (0x471448-0x47e410): 0x4719a0 (unsure with a Medius stub) is `KM_GetVersionStringPtr`
0x40d3c8: it returns "rt_crypt version: 1.01.0023" (S1 "1.01.S007"). 0x479f98 (unsure with a Medius
stub) is rt_udp's version getter ("rt_udp version: 01.02.0041"), new.

List d (0x47e540-0x48e908): 0x481908 = `rt_msg_client_get_version_string_ptr` 0x40ec48, 0x481918 =
`rt_msg_client_get_build_timestamp` 0x40ec58 (in this block); 0x47e540 is rt_upnp's version getter.

List f (0x49cb90-0x4a3fb8): 0x49dc40 (13336 bytes, 254 code-address loads) is probably
`RegisterPackets` 0x3ca278 (removed; S1 20420 bytes, 161 loads). The S1 Medius stubs that this
list's wrong pairs set free (14 `MediusUniqueCallback...RequestHandler` / `ResponseHandler`
functions: 0x3cfa10, 0x3cfa18, 0x3cfa58, 0x3cfb78, 0x3cfbb0, 0x3cfbe8, 0x3cfbf0, 0x3cfc20,
0x3cfc58, 0x3cfc60, 0x3cfc90, 0x3cfcc8, 0x3cfd00, 0x3cfd08) are all loaded by `RegisterPackets`; the loads of 0x49dc40 should give their partners.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| deviating (below-line) | 7 | 3 | 4 (Medius stubs on rt_audio accessors) |
| unsure | 29 | 17 | 12 (10 Medius stubs, a lock wrapper, `NetGetClientVersion` on `NetGetDataStream`) |
| new | 157 | 148 | 9 missed pairs (5 DME handlers, `RequestClientJoinPacketHandler`, `NetRegisterDataStream`, `rt_circ_buf_create`, `rt_comm_get_version_string_ptr`) |

- Sample: none in the list.
- Cross-check: 95 committed pairs of the ranges compared (S2 callers mapped through the map
  against S1's); 45 differences looked at; 15 pairs wrong, all among the list's rows (the 14
  Medius stubs and 0x463bb0; 0x4651f0 is wrong by the wrapper convention, not by its callers). The other differences
  are new callers (the DME data streams now use rt_circ_buf; rt_audio and rt_udp call rt_comm),
  lock wrappers standing at the S1 call sites, and `GetFreeNetObjectBlock` and
  `FindFreeDataStreamBlock` called from 0x4634e0 where S1 calls them from
  `RequestClientJoinPacketHandler`, which supports that pair. Outside the cross-check, one exact
  pair was found wrong (0x46f730).

What misled it:

1. **Tiny functions across libraries.** 8-byte "jr ra; lw v0, n(a0)" accessors of rt_audio and
   8-byte "jr ra; li v0, size" Medius stubs share a shape; with both libraries rebuilt, position
   paired them across 0x3cf000 and 0x460000. A pair of 8-byte functions with no common caller and
   different opcodes should not be committed.
2. **Registration tables not read.** `RegisterDMEmessages` loads every handler in S1's order; the
   tool left five registered handlers unpaired although their slot in that table settles them.
3. **One code, two strings.** The rt_comm and rt_msg_client build-timestamp functions are equal
   except their time strings; the tool took the wrong one as exact (as with the DME and Medius
   build timestamps in the medius-if check).
4. **Lock wrappers and moved functions**: a wrapper paired in place of its body (`NetResolveAddr`),
   and `NetGetClientVersion` moved to the end of the DME body, where the tool put
   `NetGetDataStream` on it.

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1; owner empty,
library rows). Every row of the list (193), then the 7 removed rows, then 5 rows outside the list
that the list's corrections depend on (0x45bca8, 0x458788 list a; 0x46f730 an exact row; 0x481918,
0x481908 list d).

```tsv
0x460b90	new	DME helper: returns a0 < 256 (the client-index check; 17 DME callers); was paired with the Medius size stub MediusUniqueCallbackAddToBuddyListFwdConfirmationResponseHandler	apache-proto-check-g38	2026-12-17		
0x460b98	new	DME helper: returns a0 & 0xff (callers NetJoin, NetLeave, NetSendMyClientUpdate and six more DME functions); was paired with the Medius size stub MediusUniqueCallbackGetPolicyRequestHandler	apache-proto-check-g38	2026-12-17		
0x460ba0	new	DME helper: returns a0 < 4 (callers NetJoin and the DME voice code 0x480258..0x480f18); was paired with the Medius size stub MediusUniqueCallbackGetAnnouncementsRequestHandler	apache-proto-check-g38	2026-12-17		
0x460ba8	new	DME: stores the address of a static block (0x5f1120) through its argument, error 23 if null; caller the DME voice code 0x47faf8	apache-proto-check-g38	2026-12-17		
0x460bc8	new	DME: turns the bits 0x10, 0x40, 0x80 of a byte into a mode byte (2, |4, |1); caller 0x458ed8	apache-proto-check-g38	2026-12-17		
0x460c28	new	DME: picks one of two tail calls of 0x45a870 by its third argument; caller the UDP connect 0x45b488	apache-proto-check-g38	2026-12-17		
0x460c80	new	DME rt_udp callback, first of the six 0x45a4a8 hands to the rt_udp call 0x4759e0: on a lost connection, NetDisconnect and the user event callback with a 20-byte record (code 14 or 37)	apache-proto-check-g38	2026-12-17		
0x460d38	new	DME rt_udp callback, second of the six of 0x45a4a8: passes a 12-byte event record to the user event callback	apache-proto-check-g38	2026-12-17		
0x460da0	new	DME: address-resolution callback, loaded by the NetResolveAddr code 0x45bca8 and handed to the rt_udp call 0x475c98; copies the resolved name and address into the client entry	apache-proto-check-g38	2026-12-17		
0x460ef8	new	DME rt_udp callback, third of the six of 0x45a4a8: connection event, calls 0x458450 (in RemoteClientConnects' place: KM_GetLocalPublicKey, NetSendDmeMessage) or the disconnect event 0x459cf0; the UDP twin of RemoteClientEvent	apache-proto-check-g38	2026-12-17		
0x460fe8	new	DME rt_udp callback, fourth of the six of 0x45a4a8: incoming message, looked up through the rt_udp calls 0x475ce8 and 0x475d68 and passed to 0x459cc0	apache-proto-check-g38	2026-12-17		
0x461098	new	DME rt_udp callback, fifth of the six of 0x45a4a8: incoming named message, strncpy then 0x459cc0	apache-proto-check-g38	2026-12-17		
0x461108	new	DME rt_udp callback, sixth of the six of 0x45a4a8: if its byte argument and a DME flag are set, tail call NetSendMyClientUpdate	apache-proto-check-g38	2026-12-17		
0x461148	new	DME: fifth rt_msg_client callback that NetConnect_ClientServerTCP 0x45af70 loads, after IncomingMessageFunc (S1 loads four); maps the connection index (RtMsgToDmeConnectionIndex) and calls a user callback with a 28-byte record	apache-proto-check-g38	2026-12-17		
0x4613e0	0x41d5f0	ClientConnectsPacketHandler: RegisterDMEmessages registers it 17th on both sides; NetIpBinaryToString, strcmp, KM_SetPublicKey, DmeToRtMsgConnectionIndex as S1	apache-proto-check-g38	2026-12-17		
0x4614f8	0x41d768	ServerVersionPacketHandler: the first handler RegisterDMEmessages registers on both sides; copies the 16-byte server version (strncpy into the connection at +1048, S1 strcpy into a table) and returns 16	apache-proto-check-g38	2026-12-17		
0x461568	0x41d798	ClientLeavesPacketHandler: registered 19th on both sides; calls NetClientLeaves	apache-proto-check-g38	2026-12-17		
0x4615b0	0x41d7b8	ClientUpdatePacketHandler: registered 16th on both sides; NetGetClient, NetCreateClient, strcpy, NetClientJoins as S1	apache-proto-check-g38	2026-12-17		
0x461700	0x41d8c8	RequestServersPacketHandler: registered 20th on both sides; NetGetCurrentUDPSourceBinaryIP (through its wrapper 0x4662f0), NetIpBinaryToString, NetIpStringToBinary, NetSendMessageByUDPToIP as S1	apache-proto-check-g38	2026-12-17		
0x461810	0x41da28	ServerResponsePacketHandler: registered 21st on both sides; NetIpBinaryToString	apache-proto-check-g38	2026-12-17		
0x461878	0x41dd78	AcceptClientPacketHandler: registered 10th on both sides; NetGetClient, NetResetTime, NetSendMyClientUpdate as S1 (the printf is gone), now also NetCreateClient and MyClientJoins	apache-proto-check-g38	2026-12-17		
0x461a50	0x41de48	PingPacketHandler: registered 2nd on both sides; NetGetTime, NetSendMessage (0x459170), NetGetLocalTime x2, NetIpBinaryToString as S1	apache-proto-check-g38	2026-12-17		
0x461c68	0x41e070	PacketFragmentPacketHandler: registered 3rd on both sides; memcpy and DmeFree x2 as S1, the buffer allocation moved into the new helper 0x463798	apache-proto-check-g38	2026-12-17		
0x461e28	0x41e240	RequestOwnershipPacketHandler: registered 12th on both sides; NetGetObject, RemoteObjectUpdate, NetSendDmeMessage as S1	apache-proto-check-g38	2026-12-17		
0x462010	0x41e3b8	NetObjectFullUpdatePacketHandler: registered 5th on both sides; LocalObjectName2Index, FindFreeLocalObject, NetGetObject, DMEmalloc, strcpy, memcpy, RemoteObjectCreation, RemoteObjectUpdate as S1	apache-proto-check-g38	2026-12-17		
0x4624a0	0x41e830	FieldUpdatePacketHandler: registered 4th on both sides; FieldUpdate is inlined (its NetGetObject, memcpy x2, RemoteObjectUpdate)	apache-proto-check-g38	2026-12-17		
0x462708	0x41e860	DataStreamUpdatePacketHandler: registered 15th on both sides; DMEmalloc, DmeFree, rt_circ_buf calls	apache-proto-check-g38	2026-12-17		
0x462a10	0x41eaa8	DataStreamEndPacketHandler: registered 6th on both sides; DmeFree, rt_circ_buf_destroy	apache-proto-check-g38	2026-12-17		
0x462b68	new	new DME message handler, registered 22nd (S1 registers 23; its last two, ReceiveEnable and ClientJoinOrder, are gone): checks the sender, then runs the join code 0x4634e0 for a client in state 1	apache-proto-check-g38	2026-12-17		
0x462c70	new	new DME message handler, registered 23rd: calls 0x462fe8 and the join code 0x4634e0	apache-proto-check-g38	2026-12-17		
0x462e78	new	new DME message handler, registered 24th: session-master check (NetGetSessionMasterClientIndex), then 0x457908	apache-proto-check-g38	2026-12-17		
0x462f68	new	new DME message handler, registered 25th (28-byte message): index checks, then the DME voice code 0x480a98	apache-proto-check-g38	2026-12-17		
0x462fe8	new	DME: completes a client's acceptance (NetGetClient, NetCreateClient, MyClientJoins, the NetSetMyClientReceiveBroadcast code 0x45c188, then the join code 0x4634e0); callers 0x459cf0, 0x462c70	apache-proto-check-g38	2026-12-17		
0x463290	0x41ebb0	RegisterDMEmessages: called by NetInitialize; registers S1's handlers in S1's order (25 registrations against 23: four with no handler, S1's last two replaced by four new)	apache-proto-check-g38	2026-12-17		
0x4634e0	0x41dbf0	RequestClientJoinPacketHandler: S1's calls in order (NetGetSessionMasterClientIndex, NetGetClient, NetCreateClient, GetFreeNetObjectBlock, FindFreeDataStreamBlock, NetSendDmeMessage, SendTimebaseCorrection x3), the join-order calls replaced by 0x4636d0; its message is now registered with no handler, the new handlers 0x462b68, 0x462c70 and 0x462fe8 call it	apache-proto-check-g38	2026-12-17		
0x4636d0	new	DME: next join number, the highest +0x24 over the 256 clients plus one (wrapping); called by the join code 0x4634e0 where S1 called NetGetJoinOrderRange	apache-proto-check-g38	2026-12-17		
0x463798	new	DME: packet-fragment reassembly buffer (DMEmalloc, DmeFree); caller PacketFragmentPacketHandler 0x461c68	apache-proto-check-g38	2026-12-17		
0x463a90	new	DME: frees reassembly buffers past a timeout (rt_time_get_local, DmeFree x2); caller NetUpdate	apache-proto-check-g38	2026-12-17		
0x463b80	new	DME: clears an 11264-byte table at 0x5f3610; called by NetInitialize after NetInitializeClients	apache-proto-check-g38	2026-12-17		
0x463bb0	0x417ec8	NetGetClientVersion: copies the DME version "1.32.0050" (S1 "1.17.S001") and returns 0; NetInitialize's first DME call as in S1; was paired with NetGetDataStream	apache-proto-check-g38	2026-12-17		
0x463fd0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetAverageDelayToClient (body 0x457be0: S1's median of the stored delays, 5 samples grown to 100)	apache-proto-check-g38	2026-12-17		
0x464078	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetBufferStatus (body 0x457dd8)	apache-proto-check-g38	2026-12-17		
0x464150	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSetSendAggregationInterval (body 0x457ec8)	apache-proto-check-g38	2026-12-17		
0x464208	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetBandwidthInfo (body 0x457f88)	apache-proto-check-g38	2026-12-17		
0x4646e0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRegisterMessage (body 0x467ae0)	apache-proto-check-g38	2026-12-17		
0x464840	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSendMessageByUDPToIP (body 0x458dd0); callers the game's 0x391780, 0x391820	apache-proto-check-g38	2026-12-17		
0x464930	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSendMessage (body 0x459170, the code NetSendApplicationMessage calls); 107 callers, every Medius request among them	apache-proto-check-g38	2026-12-17		
0x464a28	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x459528, in NetSendFilteredMessage's S1 slot: it calls 0x458c08 then NetSendTargetClientBitmask as S1 calls FilterTargetClientBitmask then NetSendTargetClientBitmask	apache-proto-check-g38	2026-12-17		
0x464c10	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRegisterDataStream (body 0x467a00)	apache-proto-check-g38	2026-12-17		
0x464cd8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRegisterObjectFilter (body 0x467a88)	apache-proto-check-g38	2026-12-17		
0x464d98	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45a420, in NetAssignLocalServer's S1 slot after NetInitialize (strlen, 0x45a4a8, 0x458218)	apache-proto-check-g38	2026-12-17		
0x4650c0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45bc18, in NetSetNATServiceAddr's S1 slot; NetConnect_ClientServerTCP and the NetResolveAddr code call it where S1 calls NetSetNATServiceAddr	apache-proto-check-g38	2026-12-17		
0x465158	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSetDefaultResolveAddrParams (body 0x45bc68); callers MediusCreateGameOnSelf, MediusJoinGame	apache-proto-check-g38	2026-12-17		
0x465298	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSetDefaultIncomingClientParams (body 0x45be30)	apache-proto-check-g38	2026-12-17		
0x465330	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45be70, in NetIncomingClient's S1 slot	apache-proto-check-g38	2026-12-17		
0x4653d8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45c188, NetSetMyClientReceiveBroadcast by its calls (DmeToRtMsgConnectionIndex, rt_msg_client_receive_broadcasts, NetMapMsgClientError) and its caller NetJoin	apache-proto-check-g38	2026-12-17		
0x4655c0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45a5b0, in NetRequestServersOnSubnet's S1 slot (sends with NetSendMessageByUDPToIP); caller the game's LAN list refresh 0x4523b0	apache-proto-check-g38	2026-12-17		
0x465710	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45cda0, in NetPingIP's S1 slot after NetPing	apache-proto-check-g38	2026-12-17		
0x4658c8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetRequestCreateRemoteNamedObject (body 0x45cf60)	apache-proto-check-g38	2026-12-17		
0x4659e0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45d588, in NetOpenDataStream's S1 slot (NetGetClient, the data-stream lookup, DMEmalloc as S1)	apache-proto-check-g38	2026-12-17		
0x465af0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45e380, in NetAddToDataStream's S1 slot after NetSendObjectFullUpdate	apache-proto-check-g38	2026-12-17		
0x465ba8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45d828, in NetEndDataStream's S1 slot (calls the NetGetDataStream code 0x458788 as S1)	apache-proto-check-g38	2026-12-17		
0x465ce8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSendMyClientUpdate (body 0x457100)	apache-proto-check-g38	2026-12-17		
0x465d90	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x458218, in NetIpStringToBinary's S1 slot; caller the game's 0x452480	apache-proto-check-g38	2026-12-17		
0x465e38	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetIpBinaryToString (body 0x4582d8); caller the game's 0x4525d0	apache-proto-check-g38	2026-12-17		
0x465f88	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetGetDataStream (body 0x458788)	apache-proto-check-g38	2026-12-17		
0x466030	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x456da0, in NetGetClientStatus's S1 slot after NetGetClient	apache-proto-check-g38	2026-12-17		
0x466238	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x458380, in NetGetClientIpAddress's S1 slot after NetGetMyIpAddress	apache-proto-check-g38	2026-12-17		
0x4662f0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x458710, NetGetCurrentUDPSourceBinaryIP: RequestServersPacketHandler calls this wrapper where S1 calls it; also the game's 0x391780	apache-proto-check-g38	2026-12-17		
0x466430	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x458090, in NetGetMyWorldID's S1 slot after NetGetMyClientIndex	apache-proto-check-g38	2026-12-17		
0x466800	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x458a78 (new: fills a 12-byte record from NetGetConnectStatus and NetGetValidClientCount); caller the game's 0x391ac0	apache-proto-check-g38	2026-12-17		
0x4668a8	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45edf8 (data-stream lookup and rt_circ_buf_is_valid; perhaps NetDataStreamBytesFree)	apache-proto-check-g38	2026-12-17		
0x466950	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x458b28, NetGetServerVersion: copies the 16-byte server version that ServerVersionPacketHandler stores at +1048	apache-proto-check-g38	2026-12-17		
0x466aa0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetSetMyClientObject (body 0x4573d0); caller the game's 0x391ad0	apache-proto-check-g38	2026-12-17		
0x466bd0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetFreeAllObjects (body 0x45a670)	apache-proto-check-g38	2026-12-17		
0x466e10	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of 0x45f848 (new, between NetUpdate and NetDisconnect)	apache-proto-check-g38	2026-12-17		
0x4651f0	new	DME lock wrapper (rt_mutex_lock, body, rt_mutex_unlock): the public entry of NetResolveAddr (body 0x45bca8), at its sites in MediusCreateGameOnSelf and MediusJoinGame; was paired with NetResolveAddr	apache-proto-check-g38	2026-12-17		
0x467108	new	DME voice-channel call, lock wrapper of 0x47f418 (new; no S1 counterpart); no caller	apache-proto-check-g38	2026-12-17		
0x467470	new	DME lock wrapper with its body inlined (the wrappers' checks, errors 17 and 43, and mutex 0x5f6210): clears the caller's 16-byte record and stores a DME state byte in it; no caller	apache-proto-check-g38	2026-12-17		
0x467528	new	DME voice-channel call, lock wrapper of 0x47f848 (new); no caller	apache-proto-check-g38	2026-12-17		
0x467a00	0x41f7d8	NetRegisterDataStream: the same three table stores by count and error 17 when not initialised (S2 adds a limit of 16 and a null check); slot before NetRegisterObjectFilter as in S1; wrapper 0x464c10	apache-proto-check-g38	2026-12-17		
0x467b78	new	rt_audio voice library (new): rand: state x 0x343fd + 0x269ec3, returns bits 16..30; seeded from the millisecond clock 0x46ee38	apache-proto-check-g38	2026-12-17		
0x467bd8	new	rt_audio voice library (new): resets a 20-byte member slot (+0 = 0xffff, the rest 0)	apache-proto-check-g38	2026-12-17		
0x467bf8	new	rt_audio voice library (new): fills a member slot (ids, the lookup 0x455a48, a time stamp from 0x46ee38)	apache-proto-check-g38	2026-12-17		
0x467c38	new	rt_audio voice library (new): allocates and initialises a channel object (rt_memory_allocate_init_zero x2); caller 0x455998	apache-proto-check-g38	2026-12-17		
0x467df0	new	rt_audio voice library (new): frees a channel object (empties its list with 0x46da20, frees the buffer at +0x60 and the object); caller 0x454980	apache-proto-check-g38	2026-12-17		
0x467e48	new	rt_audio voice library (new): returns word +0 (byte-identical to 0x46d9a8); was paired with the Medius size stub MediusUniqueCallbackDisbandClanRequestHandler	apache-proto-check-g38	2026-12-17		
0x467e50	new	rt_audio voice library (new): returns word +4 (byte-identical to 0x46d9a0); was paired with the Medius size stub MediusUniqueCallbackGetClanByIDRequestHandler	apache-proto-check-g38	2026-12-17		
0x467e58	new	rt_audio voice library (new): finds a node by its key at +0xc in a circular list (next at +4); caller 0x4559d8	apache-proto-check-g38	2026-12-17		
0x467e90	new	rt_audio voice library (new): unlinks a node from a doubly linked list; caller 0x4559f0	apache-proto-check-g38	2026-12-17		
0x467eb0	new	rt_audio voice library (new): returns word +0x54; was paired with the Medius size stub MediusUniqueCallbackGetClanByNameRequestHandler	apache-proto-check-g38	2026-12-17		
0x467eb8	new	rt_audio voice library (new): copies a 64-byte name into +16 and terminates it; was paired with the Medius callback MediusUniqueCallbackGetClanByNameResponseHandler	apache-proto-check-g38	2026-12-17		
0x467ee8	new	rt_audio voice library (new): returns a0 + 16 (the name field); was paired with the Medius size stub MediusUniqueCallbackTransferClanLeadershipRequestHandler	apache-proto-check-g38	2026-12-17		
0x467ef0	new	rt_audio voice library (new): returns word +0xc; was paired with the Medius size stub MediusUniqueCallbackAddPlayerToClanRequestHandler	apache-proto-check-g38	2026-12-17		
0x467ef8	new	rt_audio voice library (new): builds and sends a channel packet (memcpy, the send 0x4557d0); eight callers in the library	apache-proto-check-g38	2026-12-17		
0x468200	new	rt_audio voice library (new): fills a 68-byte record (ids and a 60-byte name)	apache-proto-check-g38	2026-12-17		
0x468250	new	rt_audio voice library (new): fills a record with a 60-byte name and the id of the list at +80	apache-proto-check-g38	2026-12-17		
0x4682a8	new	rt_audio voice library (new): writes an 8-byte packet header (type | 0x80, ids, sequence); twelve callers in the library	apache-proto-check-g38	2026-12-17		
0x468328	new	rt_audio voice library (new): (re)allocates a channel's member table (rt_memory_allocate_init_zero, rt_memory_free, memset)	apache-proto-check-g38	2026-12-17		
0x468488	new	rt_audio voice library (new): membership message processing (headers, sends through 0x4555f0, member removal 0x469e50); caller the update 0x454df0	apache-proto-check-g38	2026-12-17		
0x468798	new	rt_audio voice library (new): handler of one received message type, dispatched by 0x455270 (calls the codec 0x488d00 and the list helpers)	apache-proto-check-g38	2026-12-17		
0x468a80	new	rt_audio voice library (new): handler of the received voice data, dispatched by 0x455270 (0x4813e8, 0x481488, 0x481578, rt_memory_allocate, memcpy)	apache-proto-check-g38	2026-12-17		
0x468d58	new	rt_audio voice library (new): handler of the received channel control messages, dispatched by 0x455270 (2684 bytes)	apache-proto-check-g38	2026-12-17		
0x4697d8	new	rt_audio voice library (new): calls 0x469808 and returns 0 or -1 by the word at +0x68; caller 0x455ee8	apache-proto-check-g38	2026-12-17		
0x469808	new	rt_audio voice library (new): codec set-up of a channel (calls the codec 0x4888b8); caller 0x4697d8	apache-proto-check-g38	2026-12-17		
0x469908	new	rt_audio voice library (new): builds and sends a message (0x4682a8, 0x4555f0); caller 0x468d58	apache-proto-check-g38	2026-12-17		
0x469a18	new	rt_audio voice library (new): finds a member slot by id (count +0x5c, 20-byte slots at +0x60)	apache-proto-check-g38	2026-12-17		
0x469a60	new	rt_audio voice library (new): sends a channel packet through 0x467ef8	apache-proto-check-g38	2026-12-17		
0x469ad8	new	rt_audio voice library (new): closes a channel: sends (0x467ef8), empties the list (0x46da20), resets the slots (0x467bd8); caller 0x454c00	apache-proto-check-g38	2026-12-17		
0x469b88	new	rt_audio voice library (new): channel state change (reads the flags at +0x850 through 0x46d7f0); caller 0x456430	apache-proto-check-g38	2026-12-17		
0x469cb8	new	rt_audio voice library (new): resets every member slot (0x467bd8 per slot); caller 0x456090	apache-proto-check-g38	2026-12-17		
0x469d20	new	rt_audio voice library (new): adds a member (0x46d8d8 add-unless-present, 0x468328, 0x467bf8); six callers	apache-proto-check-g38	2026-12-17		
0x469e50	new	rt_audio voice library (new): removes a member (0x469a18, 0x467bd8, 0x46a100, 0x469a60, 0x46a010, 0x46d9b0)	apache-proto-check-g38	2026-12-17		
0x469ef8	new	rt_audio voice library (new): tail call of 0x46d9a8 on a0 + 80 (the first word of the list head at +80); was paired with the Medius callback MediusUniqueCallbackAddPlayerToClanResponseHandler	apache-proto-check-g38	2026-12-17		
0x469f10	new	rt_audio voice library (new): rebuilds a channel's member table (0x468328, 0x467bf8); caller 0x455f88	apache-proto-check-g38	2026-12-17		
0x46a010	new	rt_audio voice library (new): clears an id from the four-entry arrays of every node of a circular list (head +0x54)	apache-proto-check-g38	2026-12-17		
0x46a070	new	rt_audio voice library (new): leaf helper of the control-message handler 0x468d58	apache-proto-check-g38	2026-12-17		
0x46a100	new	rt_audio voice library (new): sends a member message (0x4682a8 header, 0x4555f0)	apache-proto-check-g38	2026-12-17		
0x46d110	new	MD5 (new; between XMOD and lintPickTablePrime; used by rt_msg_client 0x4866b0): digest of one buffer (Init, Update, Final)	apache-proto-check-g38	2026-12-17		
0x46d170	new	MD5 (new; between XMOD and lintPickTablePrime; used by rt_msg_client 0x4866b0): digest of two buffers (Init, Update x2, Final)	apache-proto-check-g38	2026-12-17		
0x46d200	new	MD5 (new; between XMOD and lintPickTablePrime; used by rt_msg_client 0x4866b0): MD5Init: stores the four MD5 initial words (0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476) and clears the bit count	apache-proto-check-g38	2026-12-17		guess
0x46d240	new	MD5 (new; between XMOD and lintPickTablePrime; used by rt_msg_client 0x4866b0): MD5Update: buffers the input and runs the block transform 0x5365d0	apache-proto-check-g38	2026-12-17		guess
0x46d3a0	new	MD5 (new; between XMOD and lintPickTablePrime; used by rt_msg_client 0x4866b0): MD5Final: pads, appends the length (encoder 0x537380), clears the context	apache-proto-check-g38	2026-12-17		guess
0x46d468	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): allocates a 28-byte list node (rt_memory_allocate_init_zero), four ids set to 0xffff	apache-proto-check-g38	2026-12-17		
0x46d4e0	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): frees a list node	apache-proto-check-g38	2026-12-17		
0x46d508	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): unlinks an object by id, then destroys it (0x46d6b0)	apache-proto-check-g38	2026-12-17		
0x46d580	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): finds an object by id (+0x34) in a circular list	apache-proto-check-g38	2026-12-17		
0x46d5b0	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): counts the elements of a circular list	apache-proto-check-g38	2026-12-17		
0x46d5e8	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): allocates a 2144-byte object	apache-proto-check-g38	2026-12-17		
0x46d638	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): creates an object and copies a 32-byte key into +0x20	apache-proto-check-g38	2026-12-17		
0x46d6b0	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): releases the four handles at +0x840..+0x84c of the object and frees it	apache-proto-check-g38	2026-12-17		
0x46d768	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): changes a count at +0x30 and re-registers through 0x4559d8, 0x469e50, 0x469d20	apache-proto-check-g38	2026-12-17		
0x46d7f0	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): returns the flag word +0x850; was paired with the Medius size stub MediusUniqueCallbackRemovePlayerFromClanRequestHandler	apache-proto-check-g38	2026-12-17		
0x46d7f8	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): sets flag bits at +0x850	apache-proto-check-g38	2026-12-17		
0x46d808	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): clears flag bits at +0x850	apache-proto-check-g38	2026-12-17		
0x46d820	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): looks up or stores an 8-byte entry in a table at +0x40 keyed by a halfword	apache-proto-check-g38	2026-12-17		
0x46d868	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): creates an empty list head	apache-proto-check-g38	2026-12-17		
0x46d8a8	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): clears and frees a list head	apache-proto-check-g38	2026-12-17		
0x46d8d8	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): adds an object unless its id is present	apache-proto-check-g38	2026-12-17		
0x46d958	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): finds a node by id	apache-proto-check-g38	2026-12-17		
0x46d9a0	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): returns word +4 (byte-identical to 0x467e50); was paired with the Medius size stub MediusUniqueCallbackInvitePlayerToClanRequestHandler	apache-proto-check-g38	2026-12-17		
0x46d9a8	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): returns word +0 (byte-identical to 0x467e48); was paired with the Medius size stub MediusUniqueCallbackCheckMyClanInvitationsRequestHandler	apache-proto-check-g38	2026-12-17		
0x46d9b0	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): removes a node	apache-proto-check-g38	2026-12-17		
0x46da20	new	rt_audio list helper (new; between XMOD and lintPickTablePrime, called by rt_audio): removes all nodes	apache-proto-check-g38	2026-12-17		
0x46ea70	new	rt_audio_get_version_string_ptr: returns the pointer to "rt_audio version: 1.08.0003" (0x511ac0), the pattern of rt_comm's and rt_msg_client's getters; heads the rt_audio public forwarders 0x46ec08..0x46ee10	apache-proto-check-g38	2026-12-17		guess
0x46ea80	new	rt_audio voice library (new): parses a dotted IP string into a 32-bit value; callers 0x454688, 0x4558a0, 0x456ab0	apache-proto-check-g38	2026-12-17		
0x46eaf8	new	rt_audio voice library (new): formats a 32-bit IP value as a dotted string; callers 0x455728, the DME voice code 0x480808, 0x4812a8	apache-proto-check-g38	2026-12-17		
0x46ebb8	new	rt_audio voice library (new): public create: allocates (0x454578) and initialises (0x454688) a voice session, returns it through a0; caller the DME voice code 0x47faf8	apache-proto-check-g38	2026-12-17		
0x46ec08	new	rt_audio voice library (new): public forwarder, tail call of 0x454af0; caller the DME voice code 0x47faf8	apache-proto-check-g38	2026-12-17		
0x46ec20	new	rt_audio voice library (new): public forwarder, tail call of 0x4550f8; caller the DME voice code 0x47faf8	apache-proto-check-g38	2026-12-17		
0x46ec38	new	rt_audio voice library (new): public forwarder, tail call of 0x454c00; caller the DME voice code 0x480040	apache-proto-check-g38	2026-12-17		
0x46ec50	new	rt_audio voice library (new): public forwarder, tail call of 0x456498; caller the DME voice code 0x4800e8	apache-proto-check-g38	2026-12-17		
0x46ec88	new	rt_audio voice library (new): public forwarder, tail call of 0x4564d0; caller the DME voice code 0x47faf8, 0x4800e8, 0x480890, 0x4812a8	apache-proto-check-g38	2026-12-17		
0x46ecc8	new	rt_audio voice library (new): public forwarder, tail call of 0x456788; caller the DME voice code 0x4809b8	apache-proto-check-g38	2026-12-17		
0x46ece0	new	rt_audio voice library (new): public forwarder, tail call of 0x456558; caller the DME voice code 0x47f848	apache-proto-check-g38	2026-12-17		
0x46ecf8	new	rt_audio voice library (new): public forwarder, tail call of 0x455f88; caller the DME voice code 0x47f360	apache-proto-check-g38	2026-12-17		
0x46ed10	new	rt_audio voice library (new): public forwarder, tail call of 0x456090; caller the DME voice code 0x47f418, 0x47faf8	apache-proto-check-g38	2026-12-17		
0x46ed28	new	rt_audio voice library (new): public forwarder, tail call of 0x456860; caller the DME voice code 0x47f7b0	apache-proto-check-g38	2026-12-17		
0x46ed40	new	rt_audio voice library (new): public forwarder, tail call of 0x454df0; caller the DME voice code 0x47fa70	apache-proto-check-g38	2026-12-17		
0x46ed58	new	rt_audio voice library (new): public forwarder, tail call of 0x455c10; caller the DME voice code 0x47f728	apache-proto-check-g38	2026-12-17		
0x46ed98	new	rt_audio voice library (new): public forwarder, tail call of 0x456158; caller the DME voice code 0x47f4c0	apache-proto-check-g38	2026-12-17		
0x46edb0	new	rt_audio voice library (new): public forwarder, tail call of 0x4561f0; caller the DME voice code 0x47f5d0	apache-proto-check-g38	2026-12-17		
0x46edc8	new	rt_audio voice library (new): public forwarder, tail call of 0x456300; no caller	apache-proto-check-g38	2026-12-17		
0x46ede0	new	rt_audio voice library (new): public forwarder, tail call of 0x456430; no caller	apache-proto-check-g38	2026-12-17		
0x46edf8	new	rt_audio voice library (new): public forwarder, tail call of 0x456600; no caller	apache-proto-check-g38	2026-12-17		
0x46ee10	new	rt_audio voice library (new): public forwarder, tail call of 0x4568c0; no caller	apache-proto-check-g38	2026-12-17		
0x46ec68	new	rt_audio voice library (new): public forwarder: stores 0xffff through a1, then tail call of 0x4564b0; callers the DME voice code 0x47faf8, 0x4800e8, 0x480890, 0x4812a8	apache-proto-check-g38	2026-12-17		
0x46eca0	new	rt_audio voice library (new): public call: 0x456660, result 0 or -1; caller the DME voice code 0x480a98; was paired with the Medius callback MediusUniqueCallbackCheckMyClanInvitationsResponseHandler	apache-proto-check-g38	2026-12-17		
0x46ed70	new	rt_audio voice library (new): public forwarder: tail call of 0x4545e8 unless a0 is null; caller the DME voice code 0x480040	apache-proto-check-g38	2026-12-17		
0x46ee28	new	rt_audio voice library (new): reads the COP0 Count register (mfc0 $9) after a sync	apache-proto-check-g38	2026-12-17		
0x46ee38	new	rt_audio voice library (new): millisecond clock from the Count register (divides by 294912, keeps a running sum); thirteen callers in the library	apache-proto-check-g38	2026-12-17		
0x46ef30	new	rt_audio voice library (new): alarm handler: iWakeupThread of its thread argument; loaded by 0x46ef48	apache-proto-check-g38	2026-12-17		
0x46ef48	new	rt_audio voice library (new): sleeps the current thread for a number of ticks (SetAlarm with 0x46ef30, SleepThread); caller 0x454af0	apache-proto-check-g38	2026-12-17		
0x46ef80	0x40c568	rt_circ_buf_create: slot before rt_circ_buf_destroy (rt_circ_buf.c in S1 order); memset of 24 bytes and rt_memory_allocate_init_zero as S1, the assert print gone; caller rt_msg_client_create_new_connection_index on both sides, now also the DME data streams	apache-proto-check-g38	2026-12-17		
0x46f090	0x40c6a8	rt_circ_buf_free: slot in the unbroken rt_circ_buf run; rt_circ_buf_get_used, rt_circ_buf_normalize as S1 without the assert prints; callers rt_msg_client_process_recv_buf, rt_msg_client_send_circ_buf	apache-proto-check-g38	2026-12-17		
0x46f138	0x40c7e0	rt_circ_buf_use: slot; rt_circ_buf_is_valid, rt_circ_buf_normalize as S1 without the assert prints; callers rt_msg_client_recv_circ_buf, rt_msg_client_tcp_aggregate_msg	apache-proto-check-g38	2026-12-17		
0x46f2f0	0x40ca88	rt_circ_buf_copy: slot; get_used, get_used_nowrap, memcpy x3 as S1; callers rt_circ_buf_normalize_with_buf, rt_msg_client_idisconnect	apache-proto-check-g38	2026-12-17		
0x46f420	0x40cc40	rt_circ_buf_normalize_with_buf: slot; get_used, copy, clear, store as S1; caller rt_circ_buf_normalize and the rt_msg_client buffer functions	apache-proto-check-g38	2026-12-17		
0x46f5f0	0x40cec0	rt_circ_buf_get_start_used_ptr: slot; rt_circ_buf_get_used as S1 without the assert prints; callers rt_msg_client_process_recv_buf, rt_msg_client_send_circ_buf	apache-proto-check-g38	2026-12-17		
0x46f660	0x40cf98	rt_circ_buf_get_start_avail_ptr: slot; rt_circ_buf_is_valid as S1 without the assert prints; callers rt_msg_client_recv_circ_buf, rt_msg_client_tcp_aggregate_msg	apache-proto-check-g38	2026-12-17		
0x46f720	0x405e50	rt_comm_get_version_string_ptr: returns the pointer to "rt_comm version: 1.03.0024" (S1 "1.02.S007"); first of rt_comm's functions on both sides	apache-proto-check-g38	2026-12-17		
0x46f8e8	0x406018	rt_comm_shutdown: slot after rt_comm_startup; calls rt_comm_platform_shutdown; caller rt_msg_client_ishutdown	apache-proto-check-g38	2026-12-17		
0x46f930	0x406068	rt_comm_create: slot; rt_comm_get_new_channel_id, get_channel, set_default_options, rt_comm_platform_create as S1, now releasing the channel id on failure; caller rt_msg_client_iconnect	apache-proto-check-g38	2026-12-17		
0x46fc08	new	rt_comm: send_to variant on the 16-bit-port path (rt_comm_get_valid_channel, the platform call 0x4715f8 to 0x470cb0, rt_comm_metric_add_data), between rt_comm_send_to and rt_comm_receive; caller rt_msg_client 0x4835d0	apache-proto-check-g38	2026-12-17		
0x46fe20	new	rt_comm: receive_from variant on the 16-bit-port path (rt_comm_get_valid_channel, the platform call 0x471640 to 0x470f58, rt_comm_metric_add_data), after rt_comm_receive_from; caller rt_msg_client 0x4842f0	apache-proto-check-g38	2026-12-17		
0x46ff58	new	rt_comm: forwards to the platform call 0x471688 (to 0x471108, a second address string beside the local IP), between rt_comm_get_local_ip and rt_comm_get_host_by_name; caller rt_msg_client 0x4838a8	apache-proto-check-g38	2026-12-17		
0x4700c0	new	rt_comm: returns the address of a channel's field +4 through a1 (rt_comm_get_valid_channel); caller rt_msg_client 0x483cf8	apache-proto-check-g38	2026-12-17		
0x470120	new	rt_comm: returns a channel's halfword +0x10 through a1 (rt_comm_get_valid_channel); caller 0x47e070	apache-proto-check-g38	2026-12-17		
0x4707a8	0x406ea8	rt_comm_platform2_create: slot; memset, sceInetName2Address, sceBInetCreate, sceBInetOpen, sceBInetClose, sceBInetControl as S1; caller rt_comm_platform_create	apache-proto-check-g38	2026-12-17		
0x470cb0	new	rt_comm_platform2: send_to through sceBInetIP2Address and sceBInetSendToU16 (new in this library version); caller the platform call 0x4715f8	apache-proto-check-g38	2026-12-17		
0x470d70	0x4072e8	rt_comm_platform2_receive: slot; sceBInetRecv; caller rt_comm_platform_receive	apache-proto-check-g38	2026-12-17		
0x470f58	new	rt_comm_platform2: receive_from through sceBInetRecvFromU16 and sceBInetAddress2IP (new in this library version); caller the platform call 0x471640	apache-proto-check-g38	2026-12-17		
0x471108	new	rt_comm_platform2: copies a second address string kept 24 bytes after the local IP (0x511af8; the subnet or broadcast address, a guess), the twin of rt_comm_platform2_get_local_ip; caller the platform call 0x471688	apache-proto-check-g38	2026-12-17		
removed	0x41e718	FieldUpdate: inlined into FieldUpdatePacketHandler 0x4624a0 (its NetGetObject, memcpy x2, RemoteObjectUpdate stand there)	apache-proto-check-g38	2026-12-17		
removed	0x41d898	SessionMasterPacketHandler: S2's RegisterDMEmessages registers its message (7th) with no handler	apache-proto-check-g38	2026-12-17		
removed	0x41da80	RequestClientConnectPacketHandler: its message (9th) is registered with no handler; client connection now runs through the rt_udp callbacks 0x460c80..0x461108	apache-proto-check-g38	2026-12-17		
removed	0x41d6f8	ClientDisconnectsPacketHandler: its message (18th) is registered with no handler	apache-proto-check-g38	2026-12-17		
removed	0x41d540	ReceiveEnablePacketHandler: its message is no longer registered (SendMyReceiveEnableFlags is gone too)	apache-proto-check-g38	2026-12-17		
removed	0x41d5b8	ClientJoinOrderPacketHandler: its message is no longer registered (the join-order functions are gone; 0x4636d0 numbers joins)	apache-proto-check-g38	2026-12-17		
removed	0x406c78	rt_comm_platform_assert: S2's network libraries carry no asserts (no "RT_COMM ASSERT FAILED", no rt_circ_buf.c assert strings); no slot after rt_comm_platform_display_state	apache-proto-check-g38	2026-12-17		
0x45bca8	0x41a760	NetResolveAddr: slot after NetSetDefaultResolveAddrParams as S1; calls the NetSetNATServiceAddr slot 0x45bc18 as S1; wrapped by 0x4651f0, which the tool had paired	apache-proto-check-g38	2026-12-17		
0x458788	0x417c90	NetGetDataStream: slot after NetGetObject as S1; the stream lookup the data-stream functions use (ReserveNetObjectsAndDataStreamsForClient, NetClientLeaves, FindFreeDataStreamBlock, the NetEndDataStream slot); wrapper 0x465f88	apache-proto-check-g38	2026-12-17		
0x46f730	0x405e60	rt_comm_get_build_timestamp: second of rt_comm's functions after rt_comm_get_version_string_ptr 0x46f720, before rt_comm_startup, as S1; was exact with rt_msg_client_get_build_timestamp (the two are the same code, only the time strings differ)	apache-proto-check-g38	2026-12-17		
0x481918	0x40ec58	rt_msg_client_get_build_timestamp: after rt_msg_client_get_version_string_ptr 0x481908, before rt_msg_client_startup, as S1	apache-proto-check-g38	2026-12-17		
0x481908	0x40ec48	rt_msg_client_get_version_string_ptr: returns the pointer to "rt_msg_client version: 1.08.0201" (S1 "1.06.S026")	apache-proto-check-g38	2026-12-17		
```
