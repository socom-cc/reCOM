# Stage 2: the rows left after the eleventh wave (2026-12-17)

`wave11-merge.md` left 11 SOCOM 2 functions and 23 SOCOM 1 library functions without a settled row.
The coordinator read each one (listing, callers, callees, the callers' partners). Every row of the
map now has a verdict.

## What was found

- **Three missed pairs.** SOCOM 2 0x498df0, 0x498f50 and 0x4990f8 are `MediusAccountUpdatePassword`,
  `MediusAccountUpdateProfile` and `MediusAnonymousLogin`. Nothing calls them on either side, which
  is why neither the tool nor a checker reached them. The bodies agree line for line: the same
  `iTerminateString` lengths in the same order, the same message sizes (432, 432,
  326), the same state tests and error values. Only the send differs: the DME lock wrapper 0x464930
  instead of `NetSendMessage`, as in every other Medius request.
- **A fourth pair by place, flagged a guess.** 0x4829e8 is the only SOCOM 2 function at the place of
  SOCOM 1's four `rt_msg_client_udp_*` stubs (each `return 3`), between
  `rt_msg_client_udp_set_default_options` and `rt_msg_client_display_comm_state`. It locks the
  client mutex and returns the address of a channel field through its second argument (0x483cf8,
  rt_comm 0x4700c0). `net-d.md` settled three of the stubs removed and left this function for
  `rt_msg_client_udp_get_public_address`; that is the one stub whose name fits a function that
  returns an address. Nothing calls it on either side.
- **The join orders are gone.** SOCOM 1 kept a join-order table per connection
  (`NetClearAllJoinOrders` .. `NetBroadcastClientJoinOrder`). SOCOM 2 keeps a join number in each
  client record (+0x24; `net-b.md`, 0x4636d0). The two functions `net-a.md` left unsure belong to
  that change and are new:
  - 0x4577a8, called by `NetClientLeaves` where SOCOM 1 called `NetGetJoinOrderRange`: among the
    clients in state 4 it takes the one with the lowest join number, sets its state to 5, stores
    it as the session master (0x4600e8) and calls the callback at 0x50d6c0. A new session master
    is chosen when the old one leaves.
  - 0x457908, called by `RemoteClientConnects`, `NetJoin`, `NetLeave`, `AcceptClientPacketHandler`
    and the acceptance code: sends DME message 80 (16 bytes: the local client's three state bytes,
    its index, its join number, a word of the connection) to one client, or to every connected
    client when the target is -1. It stands where SOCOM 1 called `SendMyReceiveEnableFlags`
    (message 64, one byte) in `RemoteClientConnects`, but the message and its contents differ, so
    it is not paired.
- **The other SOCOM 1 functions are removed.** For each one the partners of its callers were read;
  the SOCOM 2 code at the call places is already settled as something else (the rt_p2p.c layer
  replaced the DME's own UDP sending and its callbacks; the message registry replaced
  `NetGetMessage` and the client lookup by address; data streams use `rt_circ_buf`).
- **`__sinit_iostream.cpp`** (SOCOM 1 0x4814b0, one guard byte) is removed: 0x549cb0 is
  `__sinit_locale.cpp`'s partner and `unowned-b.md` showed 0x549ce0 is another initialiser.
- **Five small game functions** are new (a getter, an identity function, two one-store copies and
  a one-shot callback call).

## Settled rows

```tsv
0x4398d0	new	returns the signed byte at gp-0x5cdc (lobby or game-type byte); callers UI command ClanGameSwapSides 0x1f8710, zRemoteClientConnectsCallback, CZPersonaState::AllReadyToLoad and CreateLocalPersona, and 0x447bd0, which tests it against 1, 2 and 4 for UIIsTeamGame	coordinator	2026-12-17		
0x445de0	new	returns its argument (8 bytes); only caller the deque construction 0x445980 of lobby_chat.cpp: an emitted copy of a library inline	coordinator	2026-12-17		
0x44f4b0	new	stores 0 at +4 of its argument (8 bytes); callers the vector code 0x44bf20, 0x44c800, 0x44ca30, 0x44e870, 0x44ea20: an emitted copy of a library inline	coordinator	2026-12-17		
0x44f640	new	stores 0 at +4 of its argument (8 bytes); only caller 0x44f5d0 (destroys a range of universe entries): an emitted copy of a library inline	coordinator	2026-12-17		
0x44fe40	new	stores its argument at gp-0x6eb0, then calls the function pointer at gp-0x5c60 once and clears it; only caller 0x44fda0 (disconnect, then MediusConnect): the connect callback that hands the result to the game's one-shot callback	coordinator	2026-12-17		
0x4577a8	new	DME: chooses a new session master when the old one leaves: of the clients in state 4 the one with the lowest join number (+0x24), state set to 5, stored through 0x4600e8, callback 0x50d6c0 called; only caller NetClientLeaves, where S1 called NetGetJoinOrderRange (different arguments and body, so not paired)	coordinator	2026-12-17		
0x457908	new	DME: sends message 80 (16 bytes: the local client's state bytes +0x14, +0x18, +0x1c, its index, its join number +0x24, connection +0x448) to one client or to every connected client (target -1); callers RemoteClientConnects, NetJoin, NetLeave, AcceptClientPacketHandler, 0x462b68, 0x462e78, 0x462fe8; stands where S1 called SendMyReceiveEnableFlags in RemoteClientConnects, but another message with other contents	coordinator	2026-12-17		
0x4829e8	0x40fa98	rt_msg_client_udp_get_public_address: by place and name only; S1's is an 8-byte stub returning 3, S2's locks the client mutex and returns the address of a channel field (0x483cf8, rt_comm 0x4700c0) through a1; the only S2 function at the place of S1's four udp stubs (the other three are settled removed, net-d), as rt_msg_client_udp_set_default_options before it went from stub to body; no caller on either side	coordinator	2026-12-17		guess
0x498df0	0x3d2a18	MediusAccountUpdatePassword: missed pair, no caller on either side; four iTerminateString calls with the same offsets and lengths (0/21, 21/17, 38/32, 70/32), the same state tests and errors -15, -16, -5, message size 432; sends through the DME lock wrapper 0x464930 where S1 called NetSendMessage; the three requests stand in the same order on both sides	coordinator	2026-12-17		
0x498f50	0x3d2b7c	MediusAccountUpdateProfile: missed pair, no caller on either side; fourteen iTerminateString calls with the same offsets and lengths as S1, message size 432, between MediusAccountUpdatePassword and MediusAnonymousLogin on both sides; sends through 0x464930	coordinator	2026-12-17		
0x4990f8	0x3d2d20	MediusAnonymousLogin: missed pair, no caller on either side; four iTerminateString calls with the same offsets and lengths (0/21, 21/17, 38/32, 70/256), message size 326; sends through 0x464930	coordinator	2026-12-17		
removed	0x416f30	NetClearAllJoinOrders: its caller NetInitializeClients (S2 0x456cf0) now only allocates and clears; the join-order table is gone (a join number per client, +0x24)	coordinator	2026-12-17		
removed	0x417000	NetSetClientJoinOrder: its callers NetJoin (S2 0x45c2f8) and RequestClientJoinPacketHandler (S2 0x4634e0) write the join number into the client record (0x4636d0 gives the next one)	coordinator	2026-12-17		
removed	0x417038	NetGetClientJoinOrder: all three callers (NetGetJoinOrderRange, NetSendJoinOrdersToClient, NetBroadcastClientJoinOrder) are removed	coordinator	2026-12-17		
removed	0x417080	NetGetJoinOrderRange: NetClientLeaves calls the session-master choice 0x4577a8 at its place and RequestClientJoinPacketHandler the next-join-number function 0x4636d0; neither has its five arguments or its range search	coordinator	2026-12-17		
removed	0x4171c8	NetSendJoinOrdersToClient: its only caller RequestClientJoinPacketHandler (S2 0x4634e0) sends the client records with NetSendDmeMessage itself; no SOCOM 2 function at the call place	coordinator	2026-12-17		
removed	0x417280	NetBroadcastClientJoinOrder: its only caller RequestClientJoinPacketHandler (S2 0x4634e0) has no call at its place; the join number travels in message 80 (0x457908)	coordinator	2026-12-17		
removed	0x4173d0	NetFindClientByIpAddress: ParseMessageList (S2 0x459cc0) is now a call of the message registry 0x478cc8, TimeBasePingCallback (S2 0x45c900) uses the delay-sample records; its other callers are removed	coordinator	2026-12-17		
removed	0x417738	SendMyReceiveEnableFlags: NetSetMyClientReceiveBroadcast (S2 0x45c188) no longer calls it; RemoteClientConnects calls 0x457908 at its place, which sends another message (see that row)	coordinator	2026-12-17		
removed	0x417c40	NetGetMessage: its only caller PacketFragmentPacketHandler (S2 0x461c68) looks the entry up in the message registry (0x478ec0)	coordinator	2026-12-17		
removed	0x418108	FindFreeMultiPacket: its only caller NetSendMessageByTCP (S2 0x459058) has one memcpy and one SendPacket left; no multi-packet search	coordinator	2026-12-17		
removed	0x4181e0	NetSendMessageToAllByUDP: NetSendMessageByUDP (S2 0x458ed8) sends through rt_p2p.c (0x476a40, 0x476c60); RemoteClientDisconnectEvent and NetDisconnect have no call at its place	coordinator	2026-12-17		
removed	0x418ee0	IncomingUDPMessage: callback NetEnableUDP gave to rt_msg_client; NetEnableUDP (S2 0x45a4a8) creates the rt_p2p.c context 0x4759e0 with six other callbacks (net-b)	coordinator	2026-12-17		
removed	0x418fc8	NetSetTransportMode: MediusLocalConnectCallback (S2 0x497d80), MediusConnect (S2 0x498360) and NetInitialize (S2 0x45a030) have no call at its places	coordinator	2026-12-17		
removed	0x4191b8	UdpTimeoutCallback: second callback of NetEnableUDP, gone with IncomingUDPMessage	coordinator	2026-12-17		
removed	0x419ad8	NetConnectPeerToPeer: no caller in S1; no SOCOM 2 function calls NetSetDefaultHostPeerToPeerParams, NetHostPeerToPeer, NetSetDefaultConnectParams and NetConnect in a row	coordinator	2026-12-17		
removed	0x41c6e0	CloseDataStream: no caller in S1; the data-stream code was rebuilt on rt_circ_buf (net-a, 0x4587d0)	coordinator	2026-12-17		
removed	0x41c7d0	DataStreamBytesToSend: its callers NetDataStreamBytesFree (S2 0x45edf8) and SendClientDataStreams (S2 0x45ee90) call rt_circ_buf_is_valid and rt_circ_buf_get_used instead	coordinator	2026-12-17		
removed	0x41d320	FindNewClientIndex: its only caller RequestClientConnectPacketHandler is removed	coordinator	2026-12-17		
removed	0x4814b0	__sinit_iostream.cpp (sets one guard byte): 0x549cb0 is __sinit_locale.cpp's partner and 0x549ce0 fills MSL's ctype table (unowned-b); no SOCOM 2 initialiser of its shape is left	coordinator	2026-12-17		
```

Two statements above were not re-read instruction by instruction and rest on the call lists:
that `NetSendJoinOrdersToClient`'s work is done inside the join handler, and that
`NetConnectPeerToPeer` has no successor (searched by its call sequence only).
