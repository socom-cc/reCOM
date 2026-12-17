# Stage 2: network library area, list f (SOCOM 2 prototype lane, 2026-12-17)

List `build/apache-proto/wave11/net-f.md`: SOCOM 2 0x49cb90-0x4a3fb8, the sixth of seven
address-ordered lists of the network library area 0x450000-0x4b0000. 193 uncertain rows: 192 new
and 1 unsure (`0x4a1080`); no deviating `below-line` row and no sampled row. Pairing by
`python tools/release/compare.py --lane apache-proto` at HEAD d2c9d252; checked by
`apache-proto-check-g42`, who did not write the tool. "SOCOM 2" is `s2_proto.elf` (the tool's
"release"), "SOCOM 1" is `SCUS_971.34` (the tool's "prototype"); S2 and S1 below. Both images were
read with the checkers' decoder; Ghidra was not needed. Scratch scripts are in
`build/apache-proto/check-g42/` (`regs.py` extracts both registration sequences, `pairs.py` aligns
them, `asserts.py` lists the codec's assert files and lines, `block.py` builds the block).

## What the list covers

| S2 range | object | rows | result |
|---|---|---|---|
| 0x49cb90-0x49dc10 | Medius packet handlers, the second half of the handler block that starts at 0x49bed0 (list e) | 136 | 53 pairs (all missed by the tool), 83 new messages |
| 0x49dc40 | Medius `RegisterPackets` (13336 bytes; S1 0x3ca278, 20420 bytes) | 1 | missed pair |
| 0x4a1080-0x4a10b0 | Medius message-ID helpers, after `iTerminateString` 0x4a1058 (exact, not in the list) as in S1 | 2 | 1 unsure pair confirmed, 1 missed pair |
| 0x4a1160-0x4a3fb8 | SaseEncVad, a voice encoder new in SOCOM 2 (asserts cite `../../SaseEncVad/source/<file>.c` and test against `NellyNull`): `BitPackC.c`, `CodePv.c`, `Coder.c`, `DecVcFry.c`, `EncSC.c`, `LDPDA.c`, `libmath.c`, `libquan.c` | 54 | all new |

The SaseEncVad objects follow the case-insensitive alphabetical order of their file names, in the
code and in the data (file strings at 0x53fef0..0x542bc8: the eight above, then `libsigproc.c`,
`libsnd.c`, `libspeech.c`, `libtran.c`, `libvect.c`, `PackSC.c`, `PostFilt.c`, `PreProc.c`,
`PtchCand.c` ... in list g). Its API (0x4a81d8..0x4a8780, list g) is called by new game voice code at
0x395200..0x395530. S1 has no string of it (searched for "Nelly" and "SaseEnc"); none of the
36 libptt or other removed functions is a partner. It is not the LPC-10 codec, which sits at
0x48f1d8..0x494478 (settled by `apache-proto-check-snd`).

## How the Medius rows were settled

`RegisterPackets` registers each Medius message with its handler: S1 calls
`NetRegisterMessage(&id, 1, handler)` 161 times; S2 calls the message registry 0x478c18 254 times
with arguments of the same kind and then stores a name string (`"PacketTypeSendClanMessageResponse"` ...)
into a 256-entry table. The first 161 S2 registrations are S1's 161 in the same order: the S2 packet
names equal the S1 handler names (`MediusUniqueCallback<X>Handler`) for all 161, except spelling
(`CreateGameRequest0`, `JoinGameResponset`, `PolicyRequest` for `GetPolicyRequest`,
`ServerReassignGameMediusWorldID` for `ReassignGameMediusWorldID`), and the shapes agree in all 161
(8-byte length stub against 8-byte, callback stub against callback stub). So registration i pairs
S2 handler i with S1 handler i. All 53 pairs of this list return the same message length as S1; the
8-byte stubs are byte-identical, the callback stubs are S1's 48-byte ones recompiled to 44 bytes.
The two committed pairs in the range agree: 0x49cdb8 (exact, `...UpdateClanStatsRequestHandler`) is
registration 133 on both sides, and 0x49cb88 (exact, just below the list) registration 111.

The 93 registrations after the 161st are messages S1 does not have: the clan and player ladders
(`ClanLadderList`, `ClanLadderPosition`, `LadderPositionFast`, `UpdateLadderStats`,
`GetLadderStats`), the `_ExtraInfo` lists (game, channel, buddy, lobby players, ladder), the file
service (`File*`, 27 handlers), billing and tickets (`BillingLogin`, `Ticket*`), the universe
messages, `Util*` world administration, `GetTotalUsers`, `GetTotalRankings`,
`SetLocalizationParams`, `SetMessageAsRead`, `InvitePlayerToClan_ByName`, and in list e the ignore
list and `MachineSignaturePost`. 83 of their handlers are in this list.

## The line (0.70)

| similarity band | below-line pairs in the list | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 0 | - | - |
| 0.30 to 0.50 | 0 | - | - |
| 0.50 to 0.70 | 0 | - | - |
| 0.70 and above (sampled) | 0 | - | - |

The list has no below-line or sampled pair. Its one unsure pair, `0x4a1080` with
`iCreateAndAllocateMessageID` at 0.235, is right. The two exact pairs in the range (0x49cdb8,
0x4a1058) are right by the registration order and by callers: all 80 S1 callers of
`iTerminateString` map to S2 callers of 0x4a1058, and S2 has 22 more, all new request functions.

## Findings

1. **RegisterPackets settles every Medius handler.** 53 S1 handlers find their partners here. 27
   of them the tool had paired by position with small functions of other libraries: 7 in list c
   (settled there as new) and 20 in list d (see the hints). The other 26 were in the removed list.
2. **`RegisterPackets` is 0x49dc40**, as list b's hint expected: the same registration order, the
   same callers (`MediusInitialize`, `MediusInitializeBare`). It no longer describes message fields:
   S2 emptied `NetRegisterMessageStart` and `NetMessageField` and calls the new registry directly.
3. **`iGetMessageIDValues` 0x3d15ac is S2 0x4a10b0**: the same 172-byte body in the slot after
   `iCreateAndAllocateMessageID`, as in S1.
4. **The rest of the list is SaseEncVad**, a voice encoder that S1 does not have (it had libptt's
   LPC-10). 31 of its 54 rows carry an assert string with file and line, 2 more use a table of a
   named object; the other 21 are placed by their neighbours (see the block). The encoder's state is an 88-byte block
   (`pEncMemBlk`) with a 64-byte parameter block at +0x48; eleven `EncSC.c` setters (lines
   876..1003) change it, each through its own API wrapper.

## New and removed

Really new, with names where the image makes them plain:

- the 83 Medius handlers of new messages: `MediusUniqueCallback<X>Handler`, where
  `"PacketType<X>"` is the name `RegisterPackets` stores with the handler (S1's naming scheme on the
  image's own string). Two are flagged `guess`: 0x49d398 and 0x49d3a0 are registered with
  GetClanMemberList's name strings a second time, but their message-ID globals (0x618ca4, 0x618ca8)
  sit among the `_ExtraInfo` ones, so they are probably `GetClanMemberList_ExtraInfo`
  (the medius-interface check guessed `MediusGetClanMemberList_ExtraInfo` for the request 0x497540);
- the 54 SaseEncVad functions: unnamed (no public names in the image); object and role in the
  block.

Really removed: none from this list.

## Still unsure

No row. Open points:

- 17 SaseEncVad functions without a string lie between two objects, so their object is open:
  0x4a1290, 0x4a13d8, 0x4a13f8 (between `BitPackC.c` and `CodePv.c`), 0x4a16d8 (between `Coder.c`
  and `DecVcFry.c`), 0x4a1c20..0x4a2248 (5, between `DecVcFry.c` and the `EncSC.c` setters; the
  encoder create and destroy use `pEncMemBlk`, so `EncSC.c` is likely, a guess), 0x4a2818..0x4a2c28
  (7, between `EncSC.c` and `LDPDA.c`; four read the `EncSC.c` parameter fields), 0x4a3808 (between
  `LDPDA.c` and `libmath.c`). The other four without a string lie between two functions of one
  object (0x4a1940, 0x4a1a00, 0x4a1a98 in `DecVcFry.c`; 0x4a2668 in `EncSC.c`). Within a file the assert lines do not rise with the address (`LDPDA.c`: 144,
  574, 712, 811, 244 ... 480), so the order inside an object does not help;
- the two `guess` handler names above.

## Conflicts

None. No address of the block is in `docs/apache-proto/settled-pairs.tsv` or in the blocks of
net-a, net-b, net-c.

## Hints for other checkers

List d (0x47e540-0x48e908): the tool paired 20 of its rows with S1 Medius handlers whose
registration partners are in this list's block; those 20 rows are not Medius handlers (no S2
registration points to them):

| list d row | tool | S1 handler (its partner here) |
|---|---|---|
| 0x47e628 | deviating 0.50 | 0x3cffd8 ConfirmClanTeamChallengeRequest (0x49cd10) |
| 0x47e630 | deviating 0.50 | 0x3d0010 GetAllClanMessagesRequest (0x49cd48) |
| 0x47e638 | deviating 0.50 | 0x3d0048 GetClanTeamChallengeHistoryRequest (0x49cd80) |
| 0x47e640 | deviating 0.50 | 0x3d00b8 GetMyIPRequest (0x49cdf0) |
| 0x47e648 | deviating 0.50 | 0x3d00f0 VersionServerRequest (0x49ce28) |
| 0x47e650 | deviating 0.50 | 0x3d0128 GetWorldSecurityLevelRequest (0x49ce60) |
| 0x47e658 | deviating 0.50 | 0x3d0160 BanPlayerRequest (0x49ce98) |
| 0x47e660 | deviating 0.50 | 0x3d0198 AccountDeleteRequest (0x49ced0) |
| 0x47e668 | deviating 0.50 | 0x3d01d0 AccountGetIDRequest (0x49cf08) |
| 0x47e800 | unsure 0.364 | 0x3d01d8 AccountGetIDResponse (0x49cf10) |
| 0x47e8c0 | deviating 0.50 | 0x3d0208 GetLocationsRequest (0x49cf40) |
| 0x487e48 | unsure 0.50 | 0x3d0240 PickLocationRequest (0x49cf78) |
| 0x487e50 | unsure 0.50 | 0x3d0278 GetClanMemberListRequest (0x49cfb0) |
| 0x487e58 | unsure 0.50 | 0x3d02b0 LadderPositionRequest (0x49cfe8) |
| 0x487e60 | unsure 0.50 | 0x3d02e8 LadderListRequest (0x49d058) |
| 0x488610 | unsure 0.50 | 0x3d0320 ChatToggleRequest (0x49d090) |
| 0x488618 | unsure 0.50 | 0x3d0358 TextFilterRequest (0x49d0c8) |
| 0x488620 | unsure 0.50 | 0x3d03c0 GetTotalGamesRequest (0x49d130) |
| 0x4888c8 | unsure 0.50 | 0x3d03f8 GetTotalChannelsRequest (0x49d168) |
| 0x4890c8 | unsure 0.50 | 0x3d0430 GetLobbyPlayerNamesRequest (0x49d1a0) |

(Handler names shortened: each is `MediusUniqueCallback<...>Handler`.)

List e (0x48e9d0-0x49cb58):
- the same alignment settles the first half of the handler block (0x49bed0..0x49cb58): an S2
  registration numbered 161 or less pairs with S1's registration of the same number; the others
  there are new messages (the ignore list, registrations 193..198; `MachineSignaturePost`, 204).
  `python build/apache-proto/check-g42/pairs.py` prints the alignment for this list; `regs.py` gives
  both sequences. It confirms net-a's table except 0x49c550 (`...UpdateGameResponseHandler`
  0x3cf8c0), which neither side registers and which rests on its slot.
- S2 registers three request handlers twice: `"PacketTypeCreateGameRequest0"` 0x49c210 (S1's place,
  registration 30) and `"PacketTypeCreateGameRequest"` 0x49c218 (registration 245);
  `"...JoinGameRequest0"` 0x49c2c8 (exact with S1) and `"...JoinGameRequest"` 0x49c2d0 (244);
  `"...CreateChannelRequest0"` 0x49c288 (exact) and `"...CreateChannelRequest"` 0x49c290 (254, the
  only registration with a1 = 4). The S1 partner is the `...0` one; the other is new.
- the six 8-byte stubs 0x49bea0..0x49bec8 stand where S1 has `WriteAccessGranted` 0x3cf240 and the
  five `Remote*Callback` stubs 0x3cf248..0x3cf268 (removed), just before the `ErrorMessage` handler
  (0x49bed0, S1 0x3cf270) on both sides: probably those six in order.

List g (0x4a4220-0x4afc78): SaseEncVad continues (`libquan.c` from 0x4a4220, then `libsigproc.c`
... `PtchCand.c`); its API is 0x4a81d8..0x4a8780 (`EncSC` setter wrappers, the encode call 0x4a8548,
create 0x4a8650, destroy 0x4a86f0), and `PackSC.c` starts at 0x4a87a8. The codec allocator hooks
are the words at $gp-0x6e48 (allocate), -0x6e44 (free) and -0x6e40 (fill).

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| unsure | 1 | 1 (`iCreateAndAllocateMessageID`) | 0 |
| new | 192 | 137 (83 Medius handlers, 54 SaseEncVad) | 55 missed pairs (53 handlers, `RegisterPackets`, `iGetMessageIDValues`) |

- Sample: none in the list.
- Cross-check: the 3 committed pairs of the range (0x49cdb8, 0x4a1058, 0x4a1080) compared by
  registration order and callers; 0 wrong. Outside the range, 27 committed or unsure pairs of
  lists c and d are wrong by this list's evidence (above).

What misled it:

1. **Tiny stubs of one shape.** The 8-byte length stubs and 44-byte callback stubs repeat across
   the block and across libraries; the tool paired S1 stubs by position with S2 stubs of other
   libraries (lists c and d) and flagged the right ones `copy`. Only the registration decides.
2. **An unpaired registration function.** All handlers have one referrer, `RegisterPackets`, which
   the tool left unpaired (it shrank from 20420 to 13336 bytes when the field descriptions went),
   so nothing propagated to the handlers. Reading the registration calls in order would pair the
   whole block; the packet-name strings S2 stores would even name the new ones.
3. **A changed body.** `iCreateAndAllocateMessageID` lost an unused `strlen` call (88 to 48 bytes),
   which kept it at 0.235 although its slot, string and caller agree.

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1; owner empty,
library rows; flag `guess` on two rows). All 193 rows of the list, in address order: 56 pairs (53
handlers, `RegisterPackets`, `iCreateAndAllocateMessageID`, `iGetMessageIDValues`) and 137 new.

```tsv
0x49cb90	0x3cfe58	MediusUniqueCallbackSendClanMessageResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeSendClanMessageResponse" at S1's place (registration 112 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 28 as S1	apache-proto-check-g42	2026-12-17		
0x49cbc0	0x3cfe88	MediusUniqueCallbackModifyClanMessageRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeModifyClanMessageRequest" at S1's place (registration 113 of 161 on both sides, same order); 8-byte length stub, returns 244 as S1	apache-proto-check-g42	2026-12-17		
0x49cbc8	0x3cfe90	MediusUniqueCallbackModifyClanMessageResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeModifyClanMessageResponse" at S1's place (registration 114 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 28 as S1	apache-proto-check-g42	2026-12-17		
0x49cbf8	0x3cfec0	MediusUniqueCallbackDeleteClanMessageRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeDeleteClanMessageRequest" at S1's place (registration 115 of 161 on both sides, same order); 8-byte length stub, returns 44 as S1	apache-proto-check-g42	2026-12-17		
0x49cc00	0x3cfec8	MediusUniqueCallbackDeleteClanMessageResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeDeleteClanMessageResponse" at S1's place (registration 116 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 28 as S1	apache-proto-check-g42	2026-12-17		
0x49cc30	0x3cfef8	MediusUniqueCallbackRespondToClanTeamChallengeRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeRespondToClanTeamChallengeRequest" at S1's place (registration 117 of 161 on both sides, same order); 8-byte length stub, returns 248 as S1	apache-proto-check-g42	2026-12-17		
0x49cc38	0x3cff00	MediusUniqueCallbackRespondToClanTeamChallengeResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeRespondToClanTeamChallengeResponse" at S1's place (registration 118 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 28 as S1	apache-proto-check-g42	2026-12-17		
0x49cc68	0x3cff30	MediusUniqueCallbackRevokeClanTeamChallengeRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeRevokeClanTeamChallengeRequest" at S1's place (registration 119 of 161 on both sides, same order); 8-byte length stub, returns 44 as S1	apache-proto-check-g42	2026-12-17		
0x49cc70	0x3cff38	MediusUniqueCallbackRevokeClanTeamChallengeResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeRevokeClanTeamChallengeResponse" at S1's place (registration 120 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 28 as S1	apache-proto-check-g42	2026-12-17		
0x49cca0	0x3cff68	MediusUniqueCallbackGetMyClansRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetMyClansRequest" at S1's place (registration 125 of 161 on both sides, same order); 8-byte length stub, returns 48 as S1	apache-proto-check-g42	2026-12-17		
0x49cca8	0x3cff70	MediusUniqueCallbackGetMyClansResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetMyClansResponse" at S1's place (registration 126 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 368 as S1	apache-proto-check-g42	2026-12-17		
0x49ccd8	0x3cffa0	MediusUniqueCallbackGetClanTeamChallengesRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetClanTeamChallengesRequest" at S1's place (registration 131 of 161 on both sides, same order); 8-byte length stub, returns 60 as S1	apache-proto-check-g42	2026-12-17		
0x49cce0	0x3cffa8	MediusUniqueCallbackGetClanTeamChallengesResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetClanTeamChallengesResponse" at S1's place (registration 132 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 448 as S1	apache-proto-check-g42	2026-12-17		
0x49cd10	0x3cffd8	MediusUniqueCallbackConfirmClanTeamChallengeRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeConfirmClanTeamChallengeRequest" at S1's place (registration 129 of 161 on both sides, same order); 8-byte length stub, returns 44 as S1	apache-proto-check-g42	2026-12-17		
0x49cd18	0x3cffe0	MediusUniqueCallbackConfirmClanTeamChallengeResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeConfirmClanTeamChallengeResponse" at S1's place (registration 130 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 28 as S1	apache-proto-check-g42	2026-12-17		
0x49cd48	0x3d0010	MediusUniqueCallbackGetAllClanMessagesRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetAllClanMessagesRequest" at S1's place (registration 127 of 161 on both sides, same order); 8-byte length stub, returns 48 as S1	apache-proto-check-g42	2026-12-17		
0x49cd50	0x3d0018	MediusUniqueCallbackGetAllClanMessagesResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetAllClanMessagesResponse" at S1's place (registration 128 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 240 as S1	apache-proto-check-g42	2026-12-17		
0x49cd80	0x3d0048	MediusUniqueCallbackGetClanTeamChallengeHistoryRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetClanTeamChallengeHistoryRequest" at S1's place (registration 121 of 161 on both sides, same order); 8-byte length stub, returns 56 as S1	apache-proto-check-g42	2026-12-17		
0x49cd88	0x3d0050	MediusUniqueCallbackGetClanTeamChallengeHistoryResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetClanTeamChallengeHistoryResponse" at S1's place (registration 122 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 40 as S1	apache-proto-check-g42	2026-12-17		
0x49cdc0	0x3d0088	MediusUniqueCallbackUpdateClanStatsResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeUpdateClanStatsResponse" at S1's place (registration 134 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 28 as S1	apache-proto-check-g42	2026-12-17		
0x49cdf0	0x3d00b8	MediusUniqueCallbackGetMyIPRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetMyIPRequest" at S1's place (registration 28 of 161 on both sides, same order); 8-byte length stub, returns 38 as S1	apache-proto-check-g42	2026-12-17		
0x49cdf8	0x3d00c0	MediusUniqueCallbackGetMyIPResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetMyIPResponse" at S1's place (registration 29 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 48 as S1	apache-proto-check-g42	2026-12-17		
0x49ce28	0x3d00f0	MediusUniqueCallbackVersionServerRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeVersionServerRequest" at S1's place (registration 135 of 161 on both sides, same order); 8-byte length stub, returns 38 as S1	apache-proto-check-g42	2026-12-17		
0x49ce30	0x3d00f8	MediusUniqueCallbackVersionServerResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeVersionServerResponse" at S1's place (registration 136 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 77 as S1	apache-proto-check-g42	2026-12-17		
0x49ce60	0x3d0128	MediusUniqueCallbackGetWorldSecurityLevelRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetWorldSecurityLevelRequest" at S1's place (registration 137 of 161 on both sides, same order); 8-byte length stub, returns 48 as S1	apache-proto-check-g42	2026-12-17		
0x49ce68	0x3d0130	MediusUniqueCallbackGetWorldSecurityLevelResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetWorldSecurityLevelResponse" at S1's place (registration 138 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 40 as S1	apache-proto-check-g42	2026-12-17		
0x49ce98	0x3d0160	MediusUniqueCallbackBanPlayerRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeBanPlayerRequest" at S1's place (registration 139 of 161 on both sides, same order); 8-byte length stub, returns 56 as S1	apache-proto-check-g42	2026-12-17		
0x49cea0	0x3d0168	MediusUniqueCallbackBanPlayerResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeBanPlayerResponse" at S1's place (registration 140 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 28 as S1	apache-proto-check-g42	2026-12-17		
0x49ced0	0x3d0198	MediusUniqueCallbackAccountDeleteRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeAccountDeleteRequest" at S1's place (registration 20 of 161 on both sides, same order); 8-byte length stub, returns 70 as S1	apache-proto-check-g42	2026-12-17		
0x49ced8	0x3d01a0	MediusUniqueCallbackAccountDeleteResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeAccountDeleteResponse" at S1's place (registration 21 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 28 as S1	apache-proto-check-g42	2026-12-17		
0x49cf08	0x3d01d0	MediusUniqueCallbackAccountGetIDRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeAccountGetIDRequest" at S1's place (registration 24 of 161 on both sides, same order); 8-byte length stub, returns 70 as S1	apache-proto-check-g42	2026-12-17		
0x49cf10	0x3d01d8	MediusUniqueCallbackAccountGetIDResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeAccountGetIDResponse" at S1's place (registration 25 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 32 as S1	apache-proto-check-g42	2026-12-17		
0x49cf40	0x3d0208	MediusUniqueCallbackGetLocationsRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetLocationsRequest" at S1's place (registration 141 of 161 on both sides, same order); 8-byte length stub, returns 38 as S1	apache-proto-check-g42	2026-12-17		
0x49cf48	0x3d0210	MediusUniqueCallbackGetLocationsResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetLocationsResponse" at S1's place (registration 142 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 100 as S1	apache-proto-check-g42	2026-12-17		
0x49cf78	0x3d0240	MediusUniqueCallbackPickLocationRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypePickLocationRequest" at S1's place (registration 143 of 161 on both sides, same order); 8-byte length stub, returns 44 as S1	apache-proto-check-g42	2026-12-17		
0x49cf80	0x3d0248	MediusUniqueCallbackPickLocationResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypePickLocationResponse" at S1's place (registration 144 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 28 as S1	apache-proto-check-g42	2026-12-17		
0x49cfb0	0x3d0278	MediusUniqueCallbackGetClanMemberListRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetClanMemberListRequest" at S1's place (registration 145 of 161 on both sides, same order); 8-byte length stub, returns 44 as S1	apache-proto-check-g42	2026-12-17		
0x49cfb8	0x3d0280	MediusUniqueCallbackGetClanMemberListResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetClanMemberListResponse" at S1's place (registration 146 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 68 as S1	apache-proto-check-g42	2026-12-17		
0x49cfe8	0x3d02b0	MediusUniqueCallbackLadderPositionRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeLadderPositionRequest" at S1's place (registration 147 of 161 on both sides, same order); 8-byte length stub, returns 56 as S1	apache-proto-check-g42	2026-12-17		
0x49cff0	0x3d02b8	MediusUniqueCallbackLadderPositionResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeLadderPositionResponse" at S1's place (registration 148 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 32 as S1	apache-proto-check-g42	2026-12-17		
0x49d020	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeLadderPositionFastRequest" (registration 205 of 254; S1 registers no such message); returns 48 (the message length); name MediusUniqueCallbackLadderPositionFastRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d028	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeLadderPositionFastResponse" (registration 206 of 254; S1 registers no such message); calls the callback slot 0x512e2c if set, returns 32; name MediusUniqueCallbackLadderPositionFastResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d058	0x3d02e8	MediusUniqueCallbackLadderListRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeLadderListRequest" at S1's place (registration 149 of 161 on both sides, same order); 8-byte length stub, returns 60 as S1	apache-proto-check-g42	2026-12-17		
0x49d060	0x3d02f0	MediusUniqueCallbackLadderListResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeLadderListResponse" at S1's place (registration 150 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 72 as S1	apache-proto-check-g42	2026-12-17		
0x49d090	0x3d0320	MediusUniqueCallbackChatToggleRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeChatToggleRequest" at S1's place (registration 151 of 161 on both sides, same order); 8-byte length stub, returns 44 as S1	apache-proto-check-g42	2026-12-17		
0x49d098	0x3d0328	MediusUniqueCallbackChatToggleResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeChatToggleResponse" at S1's place (registration 152 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 28 as S1	apache-proto-check-g42	2026-12-17		
0x49d0c8	0x3d0358	MediusUniqueCallbackTextFilterRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeTextFilterRequest" at S1's place (registration 153 of 161 on both sides, same order); 8-byte length stub, returns 108 as S1	apache-proto-check-g42	2026-12-17		
0x49d0d0	0x3d0360	MediusUniqueCallbackTextFilterResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeTextFilterResponse" at S1's place (registration 154 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 92 as S1	apache-proto-check-g42	2026-12-17		
0x49d100	0x3d0390	MediusUniqueCallbackReassignGameMediusWorldIDHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeServerReassignGameMediusWorldID" at S1's place (registration 155 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 8 as S1	apache-proto-check-g42	2026-12-17		
0x49d130	0x3d03c0	MediusUniqueCallbackGetTotalGamesRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetTotalGamesRequest" at S1's place (registration 156 of 161 on both sides, same order); 8-byte length stub, returns 44 as S1	apache-proto-check-g42	2026-12-17		
0x49d138	0x3d03c8	MediusUniqueCallbackGetTotalGamesResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetTotalGamesResponse" at S1's place (registration 157 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 32 as S1	apache-proto-check-g42	2026-12-17		
0x49d168	0x3d03f8	MediusUniqueCallbackGetTotalChannelsRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetTotalChannelsRequest" at S1's place (registration 158 of 161 on both sides, same order); 8-byte length stub, returns 44 as S1	apache-proto-check-g42	2026-12-17		
0x49d170	0x3d0400	MediusUniqueCallbackGetTotalChannelsResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetTotalChannelsResponse" at S1's place (registration 159 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 32 as S1	apache-proto-check-g42	2026-12-17		
0x49d1a0	0x3d0430	MediusUniqueCallbackGetLobbyPlayerNamesRequestHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetLobbyPlayerNamesRequest" at S1's place (registration 160 of 161 on both sides, same order); 8-byte length stub, returns 44 as S1	apache-proto-check-g42	2026-12-17		
0x49d1a8	0x3d0438	MediusUniqueCallbackGetLobbyPlayerNamesResponseHandler: RegisterPackets 0x49dc40 registers it for "PacketTypeGetLobbyPlayerNamesResponse" at S1's place (registration 161 of 161 on both sides, same order); callback stub (44 bytes, S1 48), returns 68 as S1	apache-proto-check-g42	2026-12-17		
0x49d1d8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetTotalUsersRequest" (registration 162 of 254; S1 registers no such message); returns 44 (the message length); name MediusUniqueCallbackGetTotalUsersRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d1e0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetTotalUsersResponse" (registration 163 of 254; S1 registers no such message); calls the callback slot 0x512e4c if set, returns 36; name MediusUniqueCallbackGetTotalUsersResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d210	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeSetLocalizationParamsRequest" (registration 164 of 254; S1 registers no such message); returns 48 (the message length); name MediusUniqueCallbackSetLocalizationParamsRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d218	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeSetLocalizationParamsResponse" (registration 165 of 254; S1 registers no such message); calls the callback slot 0x512e50 if set, returns 28; name MediusUniqueCallbackSetLocalizationParamsResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d248	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeSetMessageAsReadRequest" (registration 199 of 254; S1 registers no such message); returns 48 (the message length); name MediusUniqueCallbackSetMessageAsReadRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d250	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeSetMessageAsReadResponse" (registration 200 of 254; S1 registers no such message); calls the callback slot 0x512e54 if set, returns 28; name MediusUniqueCallbackSetMessageAsReadResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d280	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeClanLadderListRequest" (registration 211 of 254; S1 registers no such message); returns 40 (the message length); name MediusUniqueCallbackClanLadderListRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d288	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeClanLadderListResponse" (registration 212 of 254; S1 registers no such message); calls the callback slot 0x618954 if set, returns 72; name MediusUniqueCallbackClanLadderListResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d2b8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeClanLadderPositionRequest" (registration 213 of 254; S1 registers no such message); returns 36 (the message length); name MediusUniqueCallbackClanLadderPositionRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d2c0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeClanLadderPositionResponse" (registration 214 of 254; S1 registers no such message); calls the callback slot 0x618958 if set, returns 36; name MediusUniqueCallbackClanLadderPositionResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d2f0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetBuddyList_ExtraInfoRequest" (registration 215 of 254; S1 registers no such message); returns 21 (the message length); name MediusUniqueCallbackGetBuddyList_ExtraInfoRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d2f8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetBuddyList_ExtraInfoResponse" (registration 216 of 254; S1 registers no such message); calls the callback slot 0x512e64 if set, returns 208; name MediusUniqueCallbackGetBuddyList_ExtraInfoResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d328	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetTotalRankingsRequest" (registration 217 of 254; S1 registers no such message); returns 28 (the message length); name MediusUniqueCallbackGetTotalRankingsRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d330	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetTotalRankingsResponse" (registration 218 of 254; S1 registers no such message); calls the callback slot 0x512e68 if set, returns 32; name MediusUniqueCallbackGetTotalRankingsResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d360	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetLobbyPlayerNames_ExtraInfoRequest" (registration 221 of 254; S1 registers no such message); returns 28 (the message length); name MediusUniqueCallbackGetLobbyPlayerNames_ExtraInfoRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d368	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetLobbyPlayerNames_ExtraInfoResponse" (registration 222 of 254; S1 registers no such message); calls the callback slot 0x512e6c if set, returns 208; name MediusUniqueCallbackGetLobbyPlayerNames_ExtraInfoResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d398	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetClanMemberListRequest" (the name string is GetClanMemberList's, reused; its message-ID global sits among the _ExtraInfo ones, so probably GetClanMemberList_ExtraInfoRequest) (registration 219 of 254; S1 registers no such message); returns 36 (the message length); name MediusUniqueCallbackGetClanMemberList_ExtraInfoRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		guess
0x49d3a0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetClanMemberListResponse" (the name string is GetClanMemberList's, reused; its message-ID global sits among the _ExtraInfo ones, so probably GetClanMemberList_ExtraInfoResponse) (registration 220 of 254; S1 registers no such message); calls the callback slot 0x61895c if set, returns 476; name MediusUniqueCallbackGetClanMemberList_ExtraInfoResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		guess
0x49d3d0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGameList_ExtraInfoRequest" (registration 235 of 254; S1 registers no such message); returns 26 (the message length); name MediusUniqueCallbackGameList_ExtraInfoRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d3d8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGameList_ExtraInfoResponse" (registration 236 of 254; S1 registers no such message); calls the callback slot 0x512e70 if set, returns 400; name MediusUniqueCallbackGameList_ExtraInfoResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d408	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeChannelList_ExtraInfoRequest" (registration 237 of 254; S1 registers no such message); returns 26 (the message length); name MediusUniqueCallbackChannelList_ExtraInfoRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d410	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeChannelList_ExtraInfoResponse" (registration 238 of 254; S1 registers no such message); calls the callback slot 0x512e74 if set, returns 112; name MediusUniqueCallbackChannelList_ExtraInfoResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d440	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeLadderList_ExtraInfoRequest" (registration 240 of 254; S1 registers no such message); returns 40 (the message length); name MediusUniqueCallbackLadderList_ExtraInfoRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d448	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeLadderList_ExtraInfoResponse" (registration 241 of 254; S1 registers no such message); calls the callback slot 0x512e78 if set, returns 328; name MediusUniqueCallbackLadderList_ExtraInfoResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d478	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeInvitePlayerToClan_ByNameRequest" (registration 239 of 254; S1 registers no such message); returns 253 (the message length); name MediusUniqueCallbackInvitePlayerToClan_ByNameRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d480	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeUpdateLadderStatsRequest" (registration 207 of 254; S1 registers no such message); returns 88 (the message length); name MediusUniqueCallbackUpdateLadderStatsRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d488	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeUpdateLadderStatsResponse" (registration 208 of 254; S1 registers no such message); calls the callback slot 0x512e80 if set, returns 28; name MediusUniqueCallbackUpdateLadderStatsResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d4b8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetLadderStatsRequest" (registration 209 of 254; S1 registers no such message); returns 28 (the message length); name MediusUniqueCallbackGetLadderStatsRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d4c0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetLadderStatsResponse" (registration 210 of 254; S1 registers no such message); calls the callback slot 0x512e84 if set, returns 88; name MediusUniqueCallbackGetLadderStatsResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d4f0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeLadderPosition_ExtraInfoRequest" (registration 242 of 254; S1 registers no such message); returns 36 (the message length); name MediusUniqueCallbackLadderPosition_ExtraInfoRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d4f8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeLadderPosition_ExtraInfoResponse" (registration 243 of 254; S1 registers no such message); calls the callback slot 0x512e7c if set, returns 36; name MediusUniqueCallbackLadderPosition_ExtraInfoResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d528	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeBillingLoginRequest" (registration 223 of 254; S1 registers no such message); returns 156 (the message length); name MediusUniqueCallbackBillingLoginRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d530	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeBillingLoginResponse" (registration 224 of 254; S1 registers no such message); calls the callback slot 0x512d1c if set, returns 46; name MediusUniqueCallbackBillingLoginResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d560	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeTicketTranslationRequest" (registration 225 of 254; S1 registers no such message); returns 141 (the message length); name MediusUniqueCallbackTicketTranslationRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d568	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeTicketTranslationResponse" (registration 226 of 254; S1 registers no such message); calls the callback slot 0x512d20 if set, returns 564; name MediusUniqueCallbackTicketTranslationResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d598	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeTicketListRequest" (registration 227 of 254; S1 registers no such message); returns 56 (the message length); name MediusUniqueCallbackTicketListRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d5a0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeTicketListResponse" (registration 228 of 254; S1 registers no such message); calls the callback slot 0x512d24 if set, returns 564; name MediusUniqueCallbackTicketListResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d5d0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeTicketItemRequest" (registration 229 of 254; S1 registers no such message); returns 56 (the message length); name MediusUniqueCallbackTicketItemRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d5d8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeTicketItemResponse" (registration 230 of 254; S1 registers no such message); calls the callback slot 0x512d28 if set, returns 1232; name MediusUniqueCallbackTicketItemResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d608	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeTicketAgreementRequest" (registration 231 of 254; S1 registers no such message); returns 141 (the message length); name MediusUniqueCallbackTicketAgreementRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d610	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeTicketAgreementResponse" (registration 232 of 254; S1 registers no such message); calls the callback slot 0x512d2c if set, returns the length stored at the start of the message; name MediusUniqueCallbackTicketAgreementResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d648	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeTicketEventRequest" (registration 233 of 254; S1 registers no such message); returns 141 (the message length); name MediusUniqueCallbackTicketEventRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d650	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeTicketEventResponse" (registration 234 of 254; S1 registers no such message); calls the callback slot 0x512d30 if set, returns 396; name MediusUniqueCallbackTicketEventResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d680	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileCreateRequest" (registration 166 of 254; S1 registers no such message); returns 472 (the message length); name MediusUniqueCallbackFileCreateRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d688	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileCreateResponse" (registration 167 of 254; S1 registers no such message); calls the callback slot 0x618960 if set, returns 200; name MediusUniqueCallbackFileCreateResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d6b8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileUploadRequest" (registration 168 of 254; S1 registers no such message); returns 204 (the message length); name MediusUniqueCallbackFileUploadRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d6c0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileUploadResponse" (registration 169 of 254; S1 registers no such message); returns 508 (the message length); name MediusUniqueCallbackFileUploadResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d6c8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileUploadServerReq" (registration 170 of 254; S1 registers no such message); answers the server's request for the next upload chunk: copies up to 464 bytes of the upload buffer into a reply, calls the callback slot 0x618964 if set, sends the reply through the DME send wrapper 0x464930, returns 40; name MediusUniqueCallbackFileUploadServerReqHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d818	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileCloseRequest" (registration 171 of 254; S1 registers no such message); returns 196 (the message length); name MediusUniqueCallbackFileCloseRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d820	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileCloseResponse" (registration 172 of 254; S1 registers no such message); calls the callback slot 0x618970 if set, returns 200; name MediusUniqueCallbackFileCloseResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d850	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileDownloadRequest" (registration 173 of 254; S1 registers no such message); returns 196 (the message length); name MediusUniqueCallbackFileDownloadRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d858	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileDownloadResponse" (registration 174 of 254; S1 registers no such message); calls the callback slot 0x618974 if set, returns 508; name MediusUniqueCallbackFileDownloadResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d888	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileDownloadStreamRequest" (registration 175 of 254; S1 registers no such message); returns 196 (the message length); name MediusUniqueCallbackFileDownloadStreamRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d890	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileDownloadStreamResponse" (registration 176 of 254; S1 registers no such message); calls the callback slot 0x618978 if set, returns 508; name MediusUniqueCallbackFileDownloadStreamResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d8c0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileDeleteRequest" (registration 177 of 254; S1 registers no such message); returns 196 (the message length); name MediusUniqueCallbackFileDeleteRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d8c8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileDeleteResponse" (registration 178 of 254; S1 registers no such message); calls the callback slot 0x61897c if set, returns 28; name MediusUniqueCallbackFileDeleteResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d8f8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileListFilesRequest" (registration 179 of 254; S1 registers no such message); returns 176 (the message length); name MediusUniqueCallbackFileListFilesRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d900	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileListFilesResponse" (registration 180 of 254; S1 registers no such message); calls the callback slot 0x618980 if set, returns 200; name MediusUniqueCallbackFileListFilesResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d930	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileUpdateAttributesRequest" (registration 181 of 254; S1 registers no such message); returns 472 (the message length); name MediusUniqueCallbackFileUpdateAttributesRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d938	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileUpdateAttributesResponse" (registration 182 of 254; S1 registers no such message); calls the callback slot 0x618984 if set, returns 200; name MediusUniqueCallbackFileUpdateAttributesResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d968	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileGetAttributesRequest" (registration 183 of 254; S1 registers no such message); returns 196 (the message length); name MediusUniqueCallbackFileGetAttributesRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d970	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileGetAttributesResponse" (registration 184 of 254; S1 registers no such message); calls the callback slot 0x618988 if set, returns 476; name MediusUniqueCallbackFileGetAttributesResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d9a0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileUpdateMetaDataRequest" (registration 185 of 254; S1 registers no such message); returns 508 (the message length); name MediusUniqueCallbackFileUpdateMetaDataRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d9a8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileUpdateMetaDataResponse" (registration 186 of 254; S1 registers no such message); calls the callback slot 0x61898c if set, returns 200; name MediusUniqueCallbackFileUpdateMetaDataResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d9d8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileGetMetaDataRequest" (registration 187 of 254; S1 registers no such message); returns 508 (the message length); name MediusUniqueCallbackFileGetMetaDataRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49d9e0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileGetMetaDataResponse" (registration 188 of 254; S1 registers no such message); calls the callback slot 0x618990 if set, returns 512; name MediusUniqueCallbackFileGetMetaDataResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49da10	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileSearchByMetaDataRequest" (registration 189 of 254; S1 registers no such message); returns 333 (the message length); name MediusUniqueCallbackFileSearchByMetaDataRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49da18	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileSearchByMetaDataResponse" (registration 190 of 254; S1 registers no such message); calls the callback slot 0x618994 if set, returns 512; name MediusUniqueCallbackFileSearchByMetaDataResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49da48	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileCancelOperationRequest" (registration 191 of 254; S1 registers no such message); returns 196 (the message length); name MediusUniqueCallbackFileCancelOperationRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49da50	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeFileCancelOperationResponse" (registration 192 of 254; S1 registers no such message); calls the callback slot 0x618998 if set, returns 28; name MediusUniqueCallbackFileCancelOperationResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49da80	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeGetUniverseInformationRequest" (registration 201 of 254; S1 registers no such message); calls the callback slot 0x512e58 if set, returns 36; name MediusUniqueCallbackGetUniverseInformationRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49dab0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeUniverseNewsResponse" (registration 202 of 254; S1 registers no such message); if the message's byte +0x11c (its end-of-list flag, it seems) is 1 sets bit 2 of the status word 0x512d60; calls the callback slot 0x512e5c if set, returns 288; name MediusUniqueCallbackUniverseNewsResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49db08	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeUniverseStatusListResponse" (registration 203 of 254; S1 registers no such message); if the message's byte +0x22c (its end-of-list flag, it seems) is 1 sets bit 1 of the status word 0x512d60; calls the callback slot 0x512e60 if set, returns 560; name MediusUniqueCallbackUniverseStatusListResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49db60	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeUtilAddLobbyWorldRequest" (registration 246 of 254; S1 registers no such message); returns 136 (the message length); name MediusUniqueCallbackUtilAddLobbyWorldRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49db68	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeUtilAddLobbyWorldResponse" (registration 247 of 254; S1 registers no such message); calls the callback slot 0x61899c if set, returns 32; name MediusUniqueCallbackUtilAddLobbyWorldResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49db98	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeUtilAddGameWorldRequest" (registration 248 of 254; S1 registers no such message); returns 456 (the message length); name MediusUniqueCallbackUtilAddGameWorldRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49dba0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeUtilAddGameWorldResponse" (registration 249 of 254; S1 registers no such message); calls the callback slot 0x6189a0 if set, returns 32; name MediusUniqueCallbackUtilAddGameWorldResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49dbd0	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeUtilUpdateLobbyWorldRequest" (registration 250 of 254; S1 registers no such message); returns 32 (the message length); name MediusUniqueCallbackUtilUpdateLobbyWorldRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49dbd8	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeUtilUpdateLobbyWorldResponse" (registration 251 of 254; S1 registers no such message); calls the callback slot 0x6189a4 if set, returns 28; name MediusUniqueCallbackUtilUpdateLobbyWorldResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49dc08	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeUtilUpdateGameWorldRequest" (registration 252 of 254; S1 registers no such message); returns 32 (the message length); name MediusUniqueCallbackUtilUpdateGameWorldRequestHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49dc10	new	Medius packet handler of a new message: RegisterPackets 0x49dc40 registers it for "PacketTypeUtilUpdateGameWorldResponse" (registration 253 of 254; S1 registers no such message); calls the callback slot 0x6189a8 if set, returns 28; name MediusUniqueCallbackUtilUpdateGameWorldResponseHandler (S1's scheme on the packet name)	apache-proto-check-g42	2026-12-17		
0x49dc40	0x3ca278	RegisterPackets: its first 161 registrations are S1's 161 in the same order, each with the partner of S1's handler (the packet-name strings it stores name every message); then 93 new messages; callers MediusInitialize and MediusInitializeBare on both sides; the field-descriptor calls (NetRegisterMessageStart, NetMessageField) are gone and it calls the message registry 0x478c18 directly, filling a 256-entry name table	apache-proto-check-g42	2026-12-17		
0x4a1080	0x3d1554	iCreateAndAllocateMessageID: sprintf with "%s.%d" as S1 (the unused strlen call dropped); caller MediusCreateMessageID on both sides; slot after iTerminateString (exact pair 0x4a1058) as S1	apache-proto-check-g42	2026-12-17		
0x4a10b0	0x3d15ac	iGetMessageIDValues: the same 172-byte body (copy up to the '.', atoi, split into 9 and 7 bits); slot after iCreateAndAllocateMessageID as S1; no direct caller on either side	apache-proto-check-g42	2026-12-17		
0x4a1160	new	SaseEncVad voice encoder, BitPackC.c (assert "cDataWidth<=8", line 110): writes a value of up to 8 bits into a byte stream at the current bit position; caller the packer 0x4a87a8 (PackSC.c)	apache-proto-check-g42	2026-12-17		
0x4a1290	new	SaseEncVad, between BitPackC.c and CodePv.c (no string): sums table-weighted spectrum magnitudes at fixed-point harmonic steps and returns a float score (pitch-candidate score, it seems); callers 0x4a8cb8, 0x4a96f8	apache-proto-check-g42	2026-12-17		
0x4a13d8	new	SaseEncVad, beside CodePv.c (no string): quantises a value to the nearest entry of the 64-entry float table 0x53ff28 (search 0x4a43e0); caller Coder.c 0x4a1560	apache-proto-check-g42	2026-12-17		
0x4a13f8	new	SaseEncVad, beside CodePv.c (no string): the inverse of 0x4a13d8, an index back to a value of the same 64-entry table (0x4a44a8); no caller	apache-proto-check-g42	2026-12-17		
0x4a1420	new	SaseEncVad, CodePv.c (its 8-entry table 0x540028): quantises the voicing value (PV) with that table, index corrected by a residual test; caller Coder.c 0x4a1560	apache-proto-check-g42	2026-12-17		
0x4a14a8	new	SaseEncVad, CodePv.c (lines 137, 138: "Pv != NellyNull", "Pv_Mid != NellyNull"): decodes a PV index into the end and mid voicing values; caller Coder.c 0x4a1560	apache-proto-check-g42	2026-12-17		
0x4a1560	new	SaseEncVad, Coder.c (lines 99, 100: piQuanIndex, pvEncMblk, pvParamMblk): the frame coder, quantises the frame parameters into the index array (CodePv 0x4a1420 and 0x4a14a8, 0x4a13d8, the split VQ 0x4a3ce8, 0x4a98a0, 0x4a9928, 0x4a9980); caller the encode call 0x4a8548	apache-proto-check-g42	2026-12-17		
0x4a16d8	new	SaseEncVad, between Coder.c and DecVcFry.c (no string): peak search, table-weighted sums over fixed-point frequency steps, keeps the best value and its position; caller 0x4a9998	apache-proto-check-g42	2026-12-17		
0x4a1790	new	SaseEncVad, DecVcFry.c (line 72, "hParamMblk != NellyNull"): the voiced/fricative decision of a frame (energy and spectral-distance thresholds, a double compare with 0.1); caller the frame analysis 0x4a1f60	apache-proto-check-g42	2026-12-17		
0x4a1940	new	SaseEncVad, DecVcFry.c by position: updates the decision state (thresholds, hold counters, a 1000.0 reset); caller the encoder frame 0x4a1c70	apache-proto-check-g42	2026-12-17		
0x4a1a00	new	SaseEncVad, DecVcFry.c by position: creates its state (12 bytes and a 52-byte buffer, initial 1000.0) through the codec's allocator hooks; caller the encoder create 0x4a1e50	apache-proto-check-g42	2026-12-17		
0x4a1a98	new	SaseEncVad, DecVcFry.c by position: frees that state; caller the encoder destroy 0x4a2248	apache-proto-check-g42	2026-12-17		
0x4a1af0	new	SaseEncVad, DecVcFry.c (its 13-entry lifter table 0x540110): 13 cepstral coefficients (0x4a6578), their liftered distance to a running mean, then the mean updated; caller the decision 0x4a1790	apache-proto-check-g42	2026-12-17		
0x4a1c20	new	SaseEncVad, between DecVcFry.c and EncSC.c (no string): dot product of two float vectors; callers 0x4a2668, 0x4a7f10, 0x4a8cb8	apache-proto-check-g42	2026-12-17		
0x4a1c70	new	SaseEncVad, before EncSC.c's setters (no string; EncSC.c by its state, a guess): the encoder's frame analysis, running its stages (0x4aa6e8, 0x4a8af8, 0x4a5380, 0x4a2668, 0x4a26f8, 0x4a1f60, 0x4a7cd0, the decision update 0x4a1940, 0x4ab280, 0x4a2818); caller the encode call 0x4a8548	apache-proto-check-g42	2026-12-17		
0x4a1e50	new	SaseEncVad, EncSC.c by its state (no string): encoder create, allocates the 88-byte encoder block (pEncMemBlk) and its 64-byte parameter block at +0x48, creates the sub-states (0x4a5290, 0x4a8c18, LDPDA 0x4a3500, 0x4a1a00, 0x4a2ba0), sets the defaults; caller 0x4a8650	apache-proto-check-g42	2026-12-17		
0x4a1f60	new	SaseEncVad, before EncSC.c's setters (no string): pitch and voicing analysis of a frame (12 callees, among them the decision 0x4a1790 and 0x4a3808); caller the frame analysis 0x4a1c70	apache-proto-check-g42	2026-12-17		
0x4a2248	new	SaseEncVad, EncSC.c by its state (no string): encoder destroy, frees the sub-states (0x4a5308, 0x4a8c78, LDPDA 0x4a3570, 0x4a1a98, 0x4a2c28) and both blocks; caller 0x4a86f0	apache-proto-check-g42	2026-12-17		
0x4a22c8	new	SaseEncVad, EncSC.c (line 876, "pEncMemBlk != NellyNull"): parameter setter, stores a float at +0x1c of the parameter block and its mode flag +0x28; reached through the API wrapper 0x4a81d8 from the game's voice code 0x395330	apache-proto-check-g42	2026-12-17		
0x4a2320	new	SaseEncVad, EncSC.c (line 895): parameter setter, stores x * 15.625 as a halfword at +0x20, flag +0x28; API wrapper 0x4a8228	apache-proto-check-g42	2026-12-17		
0x4a2398	new	SaseEncVad, EncSC.c (line 913): parameter setter, stores x * 15.625 as a halfword at +0x22, flag +0x28; API wrapper 0x4a8278	apache-proto-check-g42	2026-12-17		
0x4a2410	new	SaseEncVad, EncSC.c (line 932): parameter setter, float at +0x38, flag +0x2c; API wrapper 0x4a82c8	apache-proto-check-g42	2026-12-17		
0x4a2468	new	SaseEncVad, EncSC.c (line 950): parameter setter, floats at +0x34 and +0x30, flag +0x2a; API wrapper 0x4a8318	apache-proto-check-g42	2026-12-17		
0x4a24d0	new	SaseEncVad, EncSC.c (line 960): sets the enable word +0x44 of the encoder block; API wrapper 0x4a8368	apache-proto-check-g42	2026-12-17		
0x4a2518	new	SaseEncVad, EncSC.c (line 967): clears the enable word +0x44; API wrapper 0x4a83b8	apache-proto-check-g42	2026-12-17		
0x4a2558	new	SaseEncVad, EncSC.c (line 976): sets the flag halfword +0x2a; API wrapper 0x4a8408 (no caller)	apache-proto-check-g42	2026-12-17		
0x4a25a0	new	SaseEncVad, EncSC.c (line 985): clears the flag halfword +0x2a; API wrapper 0x4a8458	apache-proto-check-g42	2026-12-17		
0x4a25e0	new	SaseEncVad, EncSC.c (line 994): sets the flag halfword +0x2c; API wrapper 0x4a84a8 (no caller)	apache-proto-check-g42	2026-12-17		
0x4a2628	new	SaseEncVad, EncSC.c (line 1003): clears the flag halfword +0x2c; API wrapper 0x4a84f8	apache-proto-check-g42	2026-12-17		
0x4a2668	new	SaseEncVad, EncSC.c by position: windows 291 samples (0x4a5490, 0x4a5198 with the table 0x540188), stores the frame power (dot product 0x4a1c20), filters, then runs the LDPDA pitch detector 0x4a2c68; caller 0x4a1c70	apache-proto-check-g42	2026-12-17		
0x4a26f8	new	SaseEncVad, EncSC.c (line 586, "(iLength>>1) <= (ENC_DELAY_SIZE+*piWinShift)"): input framing with the encoder delay and window shift (0x4aa408, the filter 0x4a2948, 0x4a5490, 0x4a7b60, 0x4a5118, 0x4aa5a8, 0x4a7590); caller 0x4a1c70	apache-proto-check-g42	2026-12-17		
0x4a2818	new	SaseEncVad, after EncSC.c, before LDPDA.c (no string; EncSC.c by the parameter fields it reads, a guess): maps a value through one of the three mappings the setters store (scale +0x38, linear +0x34/+0x30, offset +0x1c; chosen by the flags +0x2c/+0x2a), clamps it to 50..1000 and converts it with 8000/x; caller 0x4a1c70	apache-proto-check-g42	2026-12-17		
0x4a2910	new	SaseEncVad, after EncSC.c, before LDPDA.c (no string; EncSC.c by the parameter fields it reads, a guess): returns x * [+0x38]; caller 0x4a2818	apache-proto-check-g42	2026-12-17		
0x4a2920	new	SaseEncVad, after EncSC.c, before LDPDA.c (no string; EncSC.c by the parameter fields it reads, a guess): returns x * [+0x34] + [+0x30]; caller 0x4a2818	apache-proto-check-g42	2026-12-17		
0x4a2938	new	SaseEncVad, after EncSC.c, before LDPDA.c (no string; EncSC.c by the parameter fields it reads, a guess): returns x + [+0x1c]; caller 0x4a2818	apache-proto-check-g42	2026-12-17		
0x4a2948	new	SaseEncVad, after EncSC.c, before LDPDA.c (no string; its caller is EncSC.c): a block filter over 161 samples with a four-entry ring state; caller 0x4a26f8	apache-proto-check-g42	2026-12-17		
0x4a2ba0	new	SaseEncVad, after EncSC.c, before LDPDA.c (no string): creates a zeroed 48-byte sub-state through the allocator hooks; caller the encoder create 0x4a1e50	apache-proto-check-g42	2026-12-17		
0x4a2c28	new	SaseEncVad, after EncSC.c, before LDPDA.c (no string): frees it; caller the encoder destroy 0x4a2248	apache-proto-check-g42	2026-12-17		
0x4a2c68	new	SaseEncVad, LDPDA.c (lines 144-154: pfSW, hLD_PDA_mblk, "fMaxPower >= 0.0F"): the pitch detector of a frame (0x4a35c8, the peak picking 0x4a2ed0, 0x4a36b0, 0x4a37a8, libmath 0x4a3a08 ...); caller 0x4a2668	apache-proto-check-g42	2026-12-17		
0x4a2ed0	new	SaseEncVad, LDPDA.c (lines 574, 575: pfPower, piPeakFreq): spectral peak picking (ceilf, 0x4a30f8, 0x4a3268); caller 0x4a2c68	apache-proto-check-g42	2026-12-17		
0x4a30f8	new	SaseEncVad, LDPDA.c (lines 712, 713: pfPower, pfRs): derives pfRs from the power spectrum; caller 0x4a2ed0	apache-proto-check-g42	2026-12-17		
0x4a3268	new	SaseEncVad, LDPDA.c (lines 811, 812: pfAlpc, pfMaskEnv): a masking envelope from the LPC coefficients; caller 0x4a2ed0	apache-proto-check-g42	2026-12-17		
0x4a3480	new	SaseEncVad, LDPDA.c (lines 244, 245: pfPitchTable, piSize): returns the pitch table and its size; caller 0x4a9998	apache-proto-check-g42	2026-12-17		
0x4a3500	new	SaseEncVad, LDPDA.c (line 276, hLD_PDA_mblk): creates the detector state; caller the encoder create 0x4a1e50	apache-proto-check-g42	2026-12-17		
0x4a3570	new	SaseEncVad, LDPDA.c (line 313): frees the detector state; caller the encoder destroy 0x4a2248	apache-proto-check-g42	2026-12-17		
0x4a35c8	new	SaseEncVad, LDPDA.c (line 357, pfPower): power-spectrum step of the detector; caller 0x4a2c68	apache-proto-check-g42	2026-12-17		
0x4a36b0	new	SaseEncVad, LDPDA.c (line 425, pfPv): computes the voicing value (PV); caller 0x4a2c68	apache-proto-check-g42	2026-12-17		
0x4a37a8	new	SaseEncVad, LDPDA.c (line 480, hLD_PDA_mblk): updates the detector state; caller 0x4a2c68	apache-proto-check-g42	2026-12-17		
0x4a3808	new	SaseEncVad, between LDPDA.c and libmath.c (no string): resamples up to 80 points of a curve through 0x4aa498; caller the analysis 0x4a1f60	apache-proto-check-g42	2026-12-17		
0x4a3a08	new	SaseEncVad, libmath.c (line 730, "union_x.l <= uiBoundary[0]"): a table-driven float function on the bit pattern of its argument; caller LDPDA 0x4a2c68	apache-proto-check-g42	2026-12-17		
0x4a3b70	new	SaseEncVad, libmath.c (line 78, "*plSeed != 0"): random-number generator on a seed, it seems; no caller	apache-proto-check-g42	2026-12-17		
0x4a3c10	new	SaseEncVad, libmath.c (lines 636, 637: "fXval >= 0.0F", "fXval <= 1.0F"): a function of x in [0, 1]; caller 0x4a7bf0	apache-proto-check-g42	2026-12-17		
0x4a3ce8	new	SaseEncVad, libquan.c (lines 100, 102: "iOrder == (SUB_VECTORS*SUB_DIMENSION)", pfCoef, piIndices): split-vector quantiser, coefficients to indices (0x4a4b30, 0x4a4708, 0x4a4570, 0x4a4650); caller Coder.c 0x4a1560	apache-proto-check-g42	2026-12-17		
0x4a3fb8	new	SaseEncVad, libquan.c (lines 245, 247): the inverse, indices to coefficients (0x4a49b0, 0x4a4650, 0x4a4b30); caller 0x4ac8c0	apache-proto-check-g42	2026-12-17		
```
