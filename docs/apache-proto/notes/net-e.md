# Stage 2: network library area, list e (SOCOM 2 prototype lane, 2026-12-17)

List `build/apache-proto/wave11/net-e.md`: SOCOM 2 0x48e9d0-0x49cb58, the fifth of seven
address-ordered lists of the network library area 0x450000-0x4b0000. 193 uncertain rows: 159 new,
3 unsure, 31 deviating `below-line`. Pairing by `python tools/release/compare.py --lane
apache-proto` at HEAD d2c9d252; checked by `apache-proto-check-g41`, who did not write the tool.
"SOCOM 2" is `s2_proto.elf` (the tool's "release"), "SOCOM 1" is `SCUS_971.34` (the tool's
"prototype"). Both images were read with the checkers' decoder (callers, callees, code-address
loads, per-call constant arguments, strings, side-by-side bodies); Ghidra was not needed. Scratch
scripts are in this checker's folder under `build/apache-proto/`.

Evidence order per row: the packet type a handler is registered for (both executables register
every Medius handler in one function, `RegisterPackets`: SOCOM 1 0x3ca278 calls NetRegisterMessage
0x41f890 with a message-ID global and the handler, SOCOM 2 0x49dc40 does the same through
0x478c18 and stores the "PacketType..." name next to it); the message a request sends and its
length (the request template: `iTerminateString` per string field, then the NetSendMessage
wrapper 0x464930 with the message global in t0 and the length in t1); the callers and callees in
order; the slot between paired neighbours; the body and its constants.

## What the list covers

| SOCOM 2 | object | rows | result |
|---|---|---|---|
| 0x48e9d0-0x48edc0 | GSM 06.10 codec, `short_term.c` of the toast library (new library) | 9 | new |
| 0x48eef8-0x48efe8 | GSM 06.10 codec, hand-written MMI helpers | 3 | new |
| 0x48f188-0x48f1d0 | the 8-byte library stub run (siblings settled new by g19) | 5 | new |
| 0x4906a8-0x4912d8 | LPC-10 codec rt_lpc10 ("rt_lpc10 version: 1.00.0002"): frame functions, state init, codec entries | 9 | 4 pairs with libptt, 5 new |
| 0x4947b0-0x495ba0 | rt_lpc codec ("rt_lpc version: 1.00.0001", new) | 11 | new |
| 0x4964d0-0x49be10 | Medius client interface: requests, the request queue, callback setters, status strings (SOCOM 1 0x3d05b4..0x3d4ea0) | 47 | 34 pairs (31 `below-line`, 3 unsure, all confirmed), 13 new |
| 0x49bea0-0x49cb58 | Medius packet handlers, the first half of the table `RegisterPackets` registers | 109 | 99 pairs (all missed by the tool), 10 new |

The codec ID table 0x487918 (rt_audio `codec.c`, list d) dispatches on IDs 33..63 and gives each
codec create, free, reset, encode, decode and its frame sizes. Three codecs use it: GSM 06.10
(create 0x48c0e8, encode 0x48c188, decode 0x48c870; 320 bytes to 33, the encoder writes the 0xd
magic nibble), LPC-10 (create 0x4910b8, free 0x4910e0, reset 0x491108, encode 0x491148, decode
0x4912d8; 360 bytes to 7) and rt_lpc (create 0x4954b0, free 0x4954d8, reset 0x495500, encode
0x495588, decode 0x495ba0; 320 bytes to 8). Each codec's data sits next to its version pointer
(0x512bf0 for rt_lpc10, 0x512c58 for rt_lpc). The Nellymoser SASE codec ("SaseEncVad", "NellyNull")
follows at about 0x4a1160, outside this list.

## The line (0.70)

The 31 `below-line` rows (all deviating):

| similarity band | below-line pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 2 | 2 (`MediusSetQueuedRequest` 0.208, `MediusGetCallbackStatusString` 0.295) | 0 |
| 0.30 to 0.50 | 10 | 10 (the request-queue accessors 0.318-0.381, `MediusAccountDelete` 0.483, `MediusCreateMessageID` 0.480, the three `MediusReassignCallback...` 0.476) | 0 |
| 0.50 to 0.70 | 19 | 19 (18 requests at 0.633-0.682, `MediusGetQueuedRequestType` 0.500) | 0 |
| 0.70 and above, sampled (not in the list) | 12 | 12 | 0 |

The sample at 0.70 and above is every deviating row of the range above the line: the requests
0x498b40 `MediusAccountLogin` 0.725, 0x498d38 `MediusAccountRegistration` 0.725, 0x498df0
`MediusAccountUpdatePassword` 0.725, 0x498ea8 `MediusAccountUpdateStats` 0.706, 0x498f50
`MediusAccountUpdateProfile` 0.834, 0x4990f8 `MediusAnonymousLogin` 0.725, 0x499270
`MediusTextFilter` 0.706, 0x499600 `MediusJoinChannel` 0.706, 0x499b08 `MediusFindPlayer` 0.706
and 0x499bb0 `MediusFindWorldByName` 0.706 (each sends the same message with the same length on
both sides), 0x49b1d0 `MediusGetErrorCodeString` 0.75 (the same strings) and 0x49bfb0 the
SessionEnd response handler 0.824 (registered for the same packet).

The 3 unsure rows (0.658, `ambiguous`) are all right: 0x49b510 sends GetTotalGamesRequest and
0x49b5b0 GetTotalChannelsRequest as SOCOM 1's 0x3d4d60 and 0x3d4e00 do, and 0x49b650 sends
GetLobbyPlayerNamesRequest as SOCOM 1's unnamed 0x3d4ea0 does (44 bytes each).

The line separates nothing here: the requests all sit at 0.63-0.68 because SOCOM 2's template
calls the lock wrapper 0x464930 instead of `NetSendMessage` and its globals moved; the small
accessors fall to 0.33 on one changed global. All 34 pairs of the tool are right. Its misses
are all among its `new` rows (below).

## Findings

- **No libptt function survives as such, but its LPC-10 codec does.** The push-to-talk client
  and server (9 `PTTServer_*`, 14 `PTT_*`) are gone: SOCOM 2 loads neither `pttclnt.irx` nor
  `pttsrvr.irx`, has none of their strings ("unable to bind to pttclient IOP module",
  "PTT_Heartbeat: only %d/%d frames processed", "PTTServer_PermitWANAddress: ..."), and the
  SOCOM 2 callers of `sceSifBindRpc` all belong to other modules (file system, cdvd, memory card,
  sound, USB keyboard, libdbc, the IOP reboot, network setup). Voice now runs through rt_audio and
  the codec table. libptt's LPC-10 code is rt_lpc10: `lib-sound-rsa.md` paired its
  28 inner functions. This list holds the four top-level ones it left unsure, now settled.
  `lpc10_encode` is 0x491148: the prepro_ replacement 0x4906a8, then `analys_`, memset, `encode_`
  and `chanwr_0_`, in SOCOM 1's order. `lpc10_decode` is 0x4912d8: `chanwr_0_` mode 1, `decode_`
  and `synths_`. Both stand in the SOCOM 1 slot between `ivfilt_` and `lpfilt_`. The state inits
  are the other way round from `lib-sound-rsa.md`'s role-only guess.
  `init_lpc10_encoder_state` is 0x4908f8: the vwin/awin constants 307 and 462, which SOCOM 1's
  0x438f30 also stores, and the 540/696/312 buffer loops. `init_lpc10_decoder_state` is 0x4907b0:
  it zeroes the bsynz, decode_ and pitch arrays, and it is the reset's other init call (the reset
  calls it first, where `PTT_Heartbeat` called the encoder init first, so the call order is no
  help); SOCOM 1's constants and the random_ seeds are gone, so it carries `guess`. The other libptt functions have no
  counterpart: `chanrd_`, `chanwr_`, `i_nint`, `r_sign`, `pow_ii`, `prepro_`, `random_` and the
  two `create_lpc10_*_state`. They were found removed in `lib-sound-rsa.md` but never reached
  `settled-pairs.tsv`, so the block carries them as `removed` with the 23 PTT functions.
- **Two more codecs are new.** GSM 06.10 (the toast library: the short-term filter here, the
  rest of the codec in list d) and rt_lpc, a small 8-byte LPC codec with its own
  autocorrelation, Levinson recursion and pitch search. Neither has a SOCOM 1 counterpart. The
  GSM rows carry toast's names as `guess` (structure and call order match toast's
  `Gsm_Short_Term_Analysis_Filter`, which calls `Decoding_of_the_coded_Log_Area_Ratios` 0x48e908,
  the four `Coefficients_*` and `LARp_to_rp` in order). 0x494b68, an rt_lpc analysis routine, has
  no caller.
- **The tool missed the whole handler table.** Every 8-byte request handler (`jr ra; li v0,n`, n mostly
  the request length) has byte-identical twins, and every response handler shrank from 48 to 44
  bytes, so the tool left 99 of these 109 rows `new`. For 33 of them it put the SOCOM 1 handler on
  a small function elsewhere (game code, rt_audio, the DME, rt_upnp). The registration table
  decides each one. Paired by packet type, all 92 registered pairs return the same constant on
  both sides and keep SOCOM 1's order. 0x49c550 (`UpdateGameResponse`, `li v0,28`) is no longer
  registered but keeps its slot and body.
- **Six empty stubs keep their place.** SOCOM 1 has six `jr ra; nop` DME callbacks
  (`WriteAccessGranted` .. `RemoteObjectDeletionCallback`, 0x3cf240..0x3cf268) right before
  `ErrorMessageHandler`; SOCOM 2 has six right before its ErrorMessage handler 0x49bed0. Neither
  side references them. The pairs are by position, twins undecidable, in SOCOM 1's order.
- **SOCOM 2 adds new packet types.** It has an ignore list, MachineSignaturePost, LadderPositionFast,
  GetTotalUsers, SetLocalizationParams, SetMessageAsRead, GetUniverseInformation and
  GetBuddyList_ExtraInfo, InvitePlayerToClan_ByName and GetLadderStats. It also has new
  CreateGameRequest (208 bytes), JoinGameRequest (196) and CreateChannelRequest (148). SOCOM 1's
  versions of those three stay as CreateGameRequest0 (176, 0x49c210, missed pair),
  JoinGameRequest0 and CreateChannelRequest0 (exact in the map). Their requests and handlers are
  new. The packet names come from SOCOM 2's own strings; no function names are proposed.
- **The callback setters keep their slots.** MediusInitialize fills the ChatFwdMessage,
  AddToBuddyListFwdConfirmationRequest and ErrorMessage callback words from its parameters +4,
  +8 and +0xc. The three `MediusReassignCallback...` functions store into the same words that the
  handlers 0x49c560, 0x49c670 and 0x49bed0 read, as in SOCOM 1. The tool's order was right.
- **The new Medius helpers are small.** MediusInitialize stores a user callback through 0x497e40
  (reader 0x497e50) and passes the trampoline 0x497e00 into the DME parameters. 0x498858 is a
  timed variant of `MediusUpdate` with no caller.

## New and removed

New: 56 rows. These are 9 GSM `short_term.c` rows (`guess` names), 3 GSM MMI helpers, 5 library
stubs, 5 rt_lpc10 rows (the high-pass 0x4906a8 that replaces `prepro_`, the output re-blocker
0x490fd0, create, free, reset), 11 rt_lpc rows, 13 Medius client rows and 10 handlers of new
packet types.

Pairs the tool missed: 103 of its `new` rows. There are 99 Medius handlers (92 by registered
packet type, 0x49c550 and the six empty stubs by slot) and the four libptt LPC-10 functions
(`lpc10_encode`, `lpc10_decode`, `init_lpc10_encoder_state`, `init_lpc10_decoder_state`). 70 of
the partners are removed in the map. The other 33 sit on wrong rows:

- 5 in the game area: 0x4398d0, 0x445de0, 0x44f4b0, 0x44f640, 0x44fe40;
- 10 in list a: 0x454628, 0x454630, 0x454638, 0x4559d8, 0x455a38, 0x455a40, 0x455f50, 0x4564c0,
  0x4564c8, 0x458710;
- 14 in list b: 0x460b90, 0x460b98, 0x460ba0, 0x467e48, 0x467e50, 0x467eb0, 0x467eb8, 0x467ee8,
  0x467ef0, 0x469ef8, 0x46d7f0, 0x46d9a0, 0x46d9a8, 0x46eca0;
- 4 in list c: 0x4719a0, 0x4757c8, 0x4757e8, 0x475990.

Lists a, b and c already set theirs free.

Removed: the 23 libptt PTT client and server functions and the nine libptt LPC-10 functions named
above (32 rows, confirming `lib-sound-rsa.md`).

## Conflicts

None with `docs/apache-proto/settled-pairs.tsv` at HEAD d2c9d252: no address of the block, on
either side, is settled there, and none appears in the blocks of the other notes of this wave
(`net-a.md`, `net-b.md`, `net-c.md`). One disagreement with a note, not a settled row:
`lib-sound-rsa.md` guessed `init_lpc10_encoder_state` = 0x4907b0 and `init_lpc10_decoder_state` =
0x4908f8 by role only. The constants 307 and 462 put the encoder init on 0x4908f8 (Findings).

## Still unsure

None. One pair carries `guess`: 0x4907b0 `init_lpc10_decoder_state` (the zeroed decoder arrays
and elimination, since 0x4908f8 is the encoder init; the SOCOM 1 constants are gone). The six empty stubs are twins: their pairs
are certain as a run, but which stub takes which SOCOM 1 name is not.

## Hints for other checkers

List d (up to 0x48e908):

- These rows are wrong pairs with SOCOM 1 request handlers. Their partners sit in list f's
  handler block:

| list d row | map's SOCOM 1 handler | partner in list f |
|---|---|---|
| 0x487e48 | PickLocation 0x3d0240 | 0x49cf78 |
| 0x487e50 | GetClanMemberList 0x3d0278 | 0x49cfb0 |
| 0x487e58 | LadderPosition 0x3d02b0 | 0x49cfe8 |
| 0x487e60 | LadderList 0x3d02e8 | 0x49d058 |
| 0x488610 | ChatToggle 0x3d0320 | 0x49d090 |
| 0x488618 | TextFilter 0x3d0358 | 0x49d0c8 |
| 0x488620 | GetTotalGames 0x3d03c0 | 0x49d130 |
| 0x4888c8 | GetTotalChannels 0x3d03f8 | 0x49d168 |
| 0x4890c8 | GetLobbyPlayerNames 0x3d0430 | 0x49d1a0 |

- 0x487918 is the rt_audio codec ID table described above. The GSM 06.10 coder and decoder are
  0x48bd58 and 0x48bfb0, the codec entries 0x48c0e8..0x48c870. 0x48d0d8 is the long-term parameter
  search, the caller of the MMI helpers, and 0x48e908 is `Decoding_of_the_coded_Log_Area_Ratios`
  (toast names, guesses).

List f (0x49cb90-0x4a3fb8): 0x49dc40 is `RegisterPackets` 0x3ca278. Its registrations (message
global, handler, "PacketType..." string) pair the rest of the handler block. `net-f.md`, written
at the same time, settles the rows below the same way:

- **55 pairs**, all left `new` by the tool: 0x49cb90 0x3cfe58, 0x49cbc0 0x3cfe88, 0x49cbc8
  0x3cfe90, 0x49cbf8 0x3cfec0, 0x49cc00 0x3cfec8, 0x49cc30 0x3cfef8, 0x49cc38 0x3cff00, 0x49cc68
  0x3cff30, 0x49cc70 0x3cff38, 0x49cca0 0x3cff68, 0x49cca8 0x3cff70, 0x49ccd8 0x3cffa0, 0x49cce0
  0x3cffa8, 0x49cd10 0x3cffd8, 0x49cd18 0x3cffe0, 0x49cd48 0x3d0010, 0x49cd50 0x3d0018, 0x49cd80
  0x3d0048, 0x49cd88 0x3d0050, 0x49cdc0 0x3d0088, 0x49cdf0 0x3d00b8, 0x49cdf8 0x3d00c0, 0x49ce28
  0x3d00f0, 0x49ce30 0x3d00f8, 0x49ce60 0x3d0128, 0x49ce68 0x3d0130, 0x49ce98 0x3d0160, 0x49cea0
  0x3d0168, 0x49ced0 0x3d0198, 0x49ced8 0x3d01a0, 0x49cf08 0x3d01d0, 0x49cf10 0x3d01d8, 0x49cf40
  0x3d0208, 0x49cf48 0x3d0210, 0x49cf78 0x3d0240, 0x49cf80 0x3d0248, 0x49cfb0 0x3d0278, 0x49cfb8
  0x3d0280, 0x49cfe8 0x3d02b0, 0x49cff0 0x3d02b8, 0x49d058 0x3d02e8, 0x49d060 0x3d02f0, 0x49d090
  0x3d0320, 0x49d098 0x3d0328, 0x49d0c8 0x3d0358, 0x49d0d0 0x3d0360, 0x49d100 0x3d0390, 0x49d130
  0x3d03c0, 0x49d138 0x3d03c8, 0x49d168 0x3d03f8, 0x49d170 0x3d0400, 0x49d1a0 0x3d0430, 0x49d1a8
  0x3d0438.
- **New packet types** with no SOCOM 1 counterpart. They start at 0x49d020 (LadderPositionFast)
  and run from 0x49d1d8 to 0x49dc10: GetTotalUsers, SetLocalizationParams, SetMessageAsRead,
  ClanLadder*, the *_ExtraInfo requests, UpdateLadderStats and GetLadderStats, Billing, the
  Ticket* requests, the File* requests, Universe* and the Util* requests.
- **0x49d398 and 0x49d3a0 are new.** They are a second registration under the name
  "PacketTypeGetClanMemberListRequest", on the message 0x618ca4 that the new request 0x497540
  sends; the request handler returns 36. SOCOM 1's handlers 0x3d0278 / 0x3d0280 (returns 44) are
  0x49cfb0 / 0x49cfb8.

Game area (earlier waves, not settled): 0x4398d0, 0x445de0, 0x44f4b0, 0x44f640 and 0x44fe40 are
paired by the map with the handlers of AccountUpdatePasswordRequest, JoinChannelRequest,
JoinChannelFwdResponse, GameListRequest and GameListResponse. Those handlers are 0x49c168,
0x49c308, 0x49c348, 0x49c350 and 0x49c358 here, so the five game rows have no SOCOM 1 partner
there (`unowned-b.md` and `zFTS.md` say the same for four of them).

## How the tool did

The tool's 34 pairs are all right. It missed 103 pairs among its `new` rows, most of them
handlers:

- **Handlers:** the tool cannot tell 8-byte twins apart, and it does not read registration
  calls. One call (message global, handler) per handler decides all of them. Its fallback put 33
  SOCOM 1 handlers on unrelated small functions in five other areas.
- **LPC-10:** the four top-level LPC-10 functions were missed because their shapes changed (16-bit
  input, packing, a new allocator), although their callees are paired.
- **Requests:** below-line flags on the requests reflect only the changed send wrapper.

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1; owner
empty; flag `guess` on ten rows: the nine GSM names and `init_lpc10_decoder_state`). The block
holds the list's 193 rows (34 confirmed pairs, 103 found pairs, 56 new), then the 32 removed
libptt rows.

```tsv
0x48e9d0	new	GSM 06.10 codec (new library, codec id table 0x487918: 320 bytes to 33, the 0xd magic nibble), short_term.c: LARpp interpolation (a>>2)+(b>>2)+(a>>1) over 8 values; proposed name Coefficients_0_12 (guess)	apache-proto-check-g41	2026-12-17		guess
0x48ea20	new	GSM 06.10 codec (new library, codec id table 0x487918: 320 bytes to 33, the 0xd magic nibble), short_term.c: LARpp interpolation (a>>1)+(b>>1) over 8 values; proposed name Coefficients_13_26 (guess)	apache-proto-check-g41	2026-12-17		guess
0x48ea60	new	GSM 06.10 codec (new library, codec id table 0x487918: 320 bytes to 33, the 0xd magic nibble), short_term.c: LARpp interpolation (a>>2)+(b>>2)+(b>>1) over 8 values; proposed name Coefficients_27_39 (guess)	apache-proto-check-g41	2026-12-17		guess
0x48eab0	new	GSM 06.10 codec (new library, codec id table 0x487918: 320 bytes to 33, the 0xd magic nibble), short_term.c: copies the 8 LARpp values; proposed name Coefficients_40_159 (guess)	apache-proto-check-g41	2026-12-17		guess
0x48eae0	new	GSM 06.10 codec (new library, codec id table 0x487918: 320 bytes to 33, the 0xd magic nibble), short_term.c: LARp to reflection coefficients over 8 values; proposed name LARp_to_rp (guess)	apache-proto-check-g41	2026-12-17		guess
0x48eb78	new	GSM 06.10 codec (new library, codec id table 0x487918: 320 bytes to 33, the 0xd magic nibble), short_term.c: lattice analysis filter loop; proposed name Short_term_analysis_filtering (guess)	apache-proto-check-g41	2026-12-17		guess
0x48ec00	new	GSM 06.10 codec (new library, codec id table 0x487918: 320 bytes to 33, the 0xd magic nibble), short_term.c: lattice synthesis filter loop; proposed name Short_term_synthesis_filtering (guess)	apache-proto-check-g41	2026-12-17		guess
0x48eca8	new	GSM 06.10 codec (new library, codec id table 0x487918: 320 bytes to 33, the 0xd magic nibble), short_term.c: calls the decoder 0x48e908, the four interpolations and the analysis filter in toast order; caller the frame coder 0x48bd58; proposed name Gsm_Short_Term_Analysis_Filter (guess)	apache-proto-check-g41	2026-12-17		guess
0x48edc0	new	GSM 06.10 codec (new library, codec id table 0x487918: 320 bytes to 33, the 0xd magic nibble), short_term.c: the synthesis counterpart; caller the frame decoder 0x48bfb0; proposed name Gsm_Short_Term_Synthesis_Filter (guess)	apache-proto-check-g41	2026-12-17		guess
0x48eef8	new	GSM 06.10 codec, hand-written R5900 MMI helper (lq/sq/plzcw): leading-zero count (plzcw, & 0x1f), a gsm_norm-like normaliser; callers 0x48d0d8, 0x48d540, 0x48da98	apache-proto-check-g41	2026-12-17		
0x48ef08	new	GSM 06.10 codec, hand-written R5900 MMI helper (lq/sq/plzcw): multiply-accumulate block; caller the long-term parameter search 0x48d0d8	apache-proto-check-g41	2026-12-17		
0x48efe8	new	GSM 06.10 codec, hand-written R5900 MMI helper (lq/sq/plzcw): cross-correlation over the sample window; caller 0x48d0d8	apache-proto-check-g41	2026-12-17		
0x48f188	new	library stub in the run 0x48f188..0x48f1d0 (siblings 0x48f1a0..0x48f1c0 settled new); equal bytes elsewhere in the run, twins undecidable, no name; returns -1; caller rt_audio 0x454258	apache-proto-check-g41	2026-12-17		
0x48f190	new	library stub in the run 0x48f188..0x48f1d0 (siblings 0x48f1a0..0x48f1c0 settled new); equal bytes elsewhere in the run, twins undecidable, no name; returns -1; caller rt_audio 0x454308	apache-proto-check-g41	2026-12-17		
0x48f198	new	library stub in the run 0x48f188..0x48f1d0 (siblings 0x48f1a0..0x48f1c0 settled new); equal bytes elsewhere in the run, twins undecidable, no name; returns 0; caller rt_audio 0x454688	apache-proto-check-g41	2026-12-17		
0x48f1c8	new	library stub in the run 0x48f188..0x48f1d0 (siblings 0x48f1a0..0x48f1c0 settled new); equal bytes elsewhere in the run, twins undecidable, no name; empty; caller 0x46d6b0	apache-proto-check-g41	2026-12-17		
0x48f1d0	new	library stub in the run 0x48f188..0x48f1d0 (siblings 0x48f1a0..0x48f1c0 settled new); equal bytes elsewhere in the run, twins undecidable, no name; returns -1; caller rt_audio 0x454308	apache-proto-check-g41	2026-12-17		
0x4906a8	new	LPC-10 codec rt_lpc10 (version pointer 0x512bf0, data 0x512bd8..0x512bfc): fixed-point high-pass of 180 16-bit samples into floats; first call of the encode frame 0x491148, where SOCOM 1 called prepro_ (settled removed by snd)	apache-proto-check-g41	2026-12-17		
0x4907b0	0x438ce0	init_lpc10_decoder_state: zeroes the decoder state (bsynz 166-word exc/exc2, decode_'s 30-word drc, ...); the other state init of the codec reset 0x491108 (its first call; SOCOM 1's PTT_Heartbeat called the encoder init first), the encoder init being 0x4908f8 by its constants; SOCOM 1's 60/180 constants and random_ seeds are gone (random_ removed), so weaker than the encoder init	apache-proto-check-g41	2026-12-17		guess
0x4908f8	0x438f30	init_lpc10_encoder_state: loops of 540, 696 and 312 (inbuf/pebuf, lpbuf, ivbuf), vwin/awin constants 307 and 462 stored twice as in SOCOM 1; tail call of the codec reset 0x491108; the state layout moved	apache-proto-check-g41	2026-12-17		
0x490fd0	new	LPC-10 codec rt_lpc10 (version pointer 0x512bf0, data 0x512bd8..0x512bfc): re-blocks the variable synths_ output through a 600-float ring into 180-sample frames; caller the decode frame 0x4912d8, after synths_	apache-proto-check-g41	2026-12-17		
0x4910b8	new	LPC-10 codec rt_lpc10 (version pointer 0x512bf0, data 0x512bd8..0x512bfc): codec create (codec table 0x487918): one zeroed block (rt_memory_allocate_init_zero); create_lpc10_*_state stay removed	apache-proto-check-g41	2026-12-17		
0x4910e0	new	LPC-10 codec rt_lpc10 (version pointer 0x512bf0, data 0x512bd8..0x512bfc): codec free (rt_memory_free)	apache-proto-check-g41	2026-12-17		
0x491108	new	LPC-10 codec rt_lpc10 (version pointer 0x512bf0, data 0x512bd8..0x512bfc): codec reset: calls 0x4907b0 (decoder init) then 0x4908f8 (encoder init)	apache-proto-check-g41	2026-12-17		
0x491148	0x438c20	lpc10_encode: calls the prepro_ replacement 0x4906a8, analys_, memset, encode_, chanwr_0_ in SOCOM 1 order; now 16-bit input and packs 7 bytes (codec table encode entry); sits in the SOCOM 1 slot between ivfilt_ and lpfilt_	apache-proto-check-g41	2026-12-17		
0x4912d8	0x438b80	lpc10_decode: unpacks the bits, then chanwr_0_ mode 1 (the chanrd_ role), decode_, synths_ in SOCOM 1 order, then 0x490fd0 and float to 16-bit clamping (returns 180); codec table decode entry; same slot	apache-proto-check-g41	2026-12-17		
0x4947b0	new	rt_lpc codec (new; version pointer 0x512c58, codec id table 0x487918: 320 bytes to 8): normalisation shift count through the byte table 0x53cdf8 (norm_l-like)	apache-proto-check-g41	2026-12-17		
0x494868	new	rt_lpc codec (new; version pointer 0x512c58, codec id table 0x487918: 320 bytes to 8): autocorrelation; caller 0x494b68	apache-proto-check-g41	2026-12-17		
0x4948d0	new	rt_lpc codec (new; version pointer 0x512c58, codec id table 0x487918: 320 bytes to 8): Levinson-type recursion (1-k*k, sqrt of the final error); caller 0x494b68	apache-proto-check-g41	2026-12-17		
0x494a80	new	rt_lpc codec (new; version pointer 0x512c58, codec id table 0x487918: 320 bytes to 8): small float filter loop (orders 5 and 48); caller 0x494b68	apache-proto-check-g41	2026-12-17		
0x494b68	new	rt_lpc codec (new; version pointer 0x512c58, codec id table 0x487918: 320 bytes to 8): LPC analysis over 0x494868, 0x4948d0, 0x494a80; no caller (dead)	apache-proto-check-g41	2026-12-17		
0x494e18	new	rt_lpc codec (new; version pointer 0x512c58, codec id table 0x487918: 320 bytes to 8): pitch and voicing analysis using 0x4947b0; caller the encode frame 0x495588	apache-proto-check-g41	2026-12-17		
0x4954b0	new	rt_lpc codec (new; version pointer 0x512c58, codec id table 0x487918: 320 bytes to 8): codec create, one zeroed 3956-byte block	apache-proto-check-g41	2026-12-17		
0x4954d8	new	rt_lpc codec (new; version pointer 0x512c58, codec id table 0x487918: 320 bytes to 8): codec free	apache-proto-check-g41	2026-12-17		
0x495500	new	rt_lpc codec (new; version pointer 0x512c58, codec id table 0x487918: 320 bytes to 8): codec reset: copies the 240-float window table 0x53c4b8, zeroes the 11-coefficient buffers	apache-proto-check-g41	2026-12-17		
0x495588	new	rt_lpc codec (new; version pointer 0x512c58, codec id table 0x487918: 320 bytes to 8): encode frame (codec table entry)	apache-proto-check-g41	2026-12-17		
0x495ba0	new	rt_lpc codec (new; version pointer 0x512c58, codec id table 0x487918: 320 bytes to 8): decode frame (codec table entry, sqrtf)	apache-proto-check-g41	2026-12-17		
0x4964d0	0x3d05b4	MediusGetClanByName: sends PacketTypeGetClanByNameRequest, the message SOCOM 1 sends, request length 76 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x496578	0x3d0660	MediusGetClanByID: sends PacketTypeGetClanByIDRequest, the message SOCOM 1 sends, request length 48 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x496dc8	0x3d0ec8	MediusRequestClanTeamChallenge: sends PacketTypeRequestClanTeamChallengeRequest, the message SOCOM 1 sends, request length 244 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x496e70	0x3d0f74	MediusRespondToClanTeamChallenge: sends PacketTypeRespondToClanTeamChallengeRequest, the message SOCOM 1 sends, request length 248 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x496f18	0x3d1020	MediusRevokeClanTeamChallenge: sends PacketTypeRevokeClanTeamChallengeRequest, the message SOCOM 1 sends, request length 44 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x496fb8	0x3d10c0	MediusGetClanTeamChallenges: sends PacketTypeGetClanTeamChallengesRequest, the message SOCOM 1 sends, request length 60 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x4970f8	0x3d1200	MediusConfirmClanTeamChallenge: sends PacketTypeConfirmClanTeamChallengeRequest, the message SOCOM 1 sends, request length 44 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x497238	0x3d1340	MediusGetClanTeamChallengeHistory: sends PacketTypeGetClanTeamChallengeHistoryRequest, the message SOCOM 1 sends, request length 56 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x4975d0	new	Medius request for the new packet type PacketTypeInvitePlayerToClan_ByNameRequest (253 bytes; strings of 21 and 200); after the other new clan requests 0x497420..0x497540; no direct caller	apache-proto-check-g41	2026-12-17		
0x497740	0x3d1714	MediusGetProcessingState: reads the word MediusSetProcessingState 0x497730 writes (0x512e88); only caller MediusCheckRequestQueue, as in SOCOM 1	apache-proto-check-g41	2026-12-17		
0x497898	0x3d1860	MediusResolveAddrCallback: calls MediusSetProcessingState and MediusSetClientAddrList; callers MediusCreateGameOnSelf and MediusJoinGame, as in SOCOM 1	apache-proto-check-g41	2026-12-17		
0x4978f0	0x3d18ac	MediusSetQueuedRequest: callers MediusCreateGameOnSelf and MediusJoinGame, as in SOCOM 1; slot after MediusResolveAddrCallback	apache-proto-check-g41	2026-12-17		
0x497aa8	0x3d1a48	MediusGetQueuedRequestType: only caller MediusCheckRequestQueue; slot before MediusGetQueuedRequest	apache-proto-check-g41	2026-12-17		
0x497ab8	0x3d1a58	MediusGetQueuedRequest: only caller MediusCheckRequestQueue; slot before it, as in SOCOM 1	apache-proto-check-g41	2026-12-17		
0x497d80	0x3d1cf8	MediusLocalConnectCallback: calls MediusGetClientConnectCallback; caller MediusConnect, as in SOCOM 1 (NetSetTransportMode is gone)	apache-proto-check-g41	2026-12-17		
0x497de0	0x3d1d68	MediusGetClientConnectCallback: reads the word MediusSetClientConnectCallback 0x497dd0 writes (0x512e90); caller MediusLocalConnectCallback	apache-proto-check-g41	2026-12-17		
0x497e00	new	Medius: trampoline that MediusInitialize puts in the DME initialise parameters (+0x14); calls the user callback read by 0x497e50 if set	apache-proto-check-g41	2026-12-17		
0x497e40	new	Medius: stores the user callback (0x512e94); MediusInitialize sets it from its parameter +0x14 or clears it	apache-proto-check-g41	2026-12-17		
0x497e50	new	Medius: returns the callback 0x497e40 stores; caller 0x497e00	apache-proto-check-g41	2026-12-17		
0x498858	new	Medius: timed update variant between MediusUpdateBare and MediusUpdateClientState: reads the clock (0x4664d8), runs MediusCheckRequestQueue, and stores the time when the interval MediusInitialize set (+0x1c) has passed; no caller	apache-proto-check-g41	2026-12-17		
0x498ab8	new	Medius request for the new packet type PacketTypeMachineSignaturePost (166 bytes, the length its handler 0x49bff8 returns); between MediusSessionEnd and MediusAccountLogin	apache-proto-check-g41	2026-12-17		
0x498bf8	0x3d2820	MediusAccountLogout: sends PacketTypeAccountLogoutRequest, the message SOCOM 1 sends, request length 38 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x498c98	0x3d28c0	MediusAccountGetProfile: sends PacketTypeAccountGetProfileRequest, the message SOCOM 1 sends, request length 38 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x499080	0x3d2cac	MediusAccountDelete: sends PacketTypeAccountDeleteRequest, the message SOCOM 1 sends, request length 70 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x499318	0x3d2f3c	MediusCreateGameOnSelf: sends PacketTypeCreateGameOnSelfRequest, the message SOCOM 1 sends, request length 236 on both sides; SOCOM 1 order; calls MediusSetQueuedRequest, MediusSetProcessingState and NetResolveAddr as in SOCOM 1	apache-proto-check-g41	2026-12-17		
0x4997e8	0x3d3414	MediusGetLobbyPlayers: sends PacketTypeLobbyWorldPlayerListRequest, the message SOCOM 1 sends, request length 44 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x499cf0	0x3d3924	MediusGetBuddyList: sends PacketTypeGetBuddyListRequest, the message SOCOM 1 sends, request length 38 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x49a4b8	0x3d3f2c	MediusGetAllAnnouncements: sends PacketTypeGetAllAnnouncementsRequest, the message SOCOM 1 sends, request length 44 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x49a698	0x3d410c	MediusGetGameListFilter: sends PacketTypeGetGameListFilterRequest, the message SOCOM 1 sends, request length 38 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x49a738	0x3d41ac	MediusCreateMessageID: calls iTerminateString and iCreateAndAllocateMessageID as SOCOM 1 does; slot after MediusGetGameListFilter	apache-proto-check-g41	2026-12-17		
0x49a7c8	0x3d4248	MediusReassignCallbackChatFwdMessageCallback: stores the callback word 0x512dd8 that the ChatFwdMessage handler 0x49c560 reads (SOCOM 1: 0x44c2b4, read by 0x3cf8d0)	apache-proto-check-g41	2026-12-17		
0x49a7f0	0x3d4274	MediusReassignCallbackAddToBuddyListFwdConfirmationRequestCallback: stores the callback word 0x512de8 that the handler 0x49c670 reads (SOCOM 1: 0x44c2c4, read by 0x3cf9e0)	apache-proto-check-g41	2026-12-17		
0x49a818	0x3d42a0	MediusReassignCallbackErrorMessageCallback: stores the callback word 0x512d6c that the ErrorMessage handler 0x49bed0 reads (SOCOM 1: 0x44c248, read by 0x3cf270)	apache-proto-check-g41	2026-12-17		
0x49a840	0x3d42cc	MediusGetMyIP: sends PacketTypeGetMyIPRequest, the message SOCOM 1 sends, request length 38 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x49aac0	0x3d454c	MediusGetLocations: sends PacketTypeGetLocationsRequest, the message SOCOM 1 sends, request length 38 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x49ab60	0x3d45ec	MediusPickLocation: sends PacketTypePickLocationRequest, the message SOCOM 1 sends, request length 44 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x49acb0	new	Medius request for the new packet type PacketTypeLadderPositionFastRequest (48 bytes); between MediusLadderPosition and MediusLadderList; no direct caller	apache-proto-check-g41	2026-12-17		
0x49ae90	0x3d4878	MediusGetCallbackStatusString: the same 41 status-name strings in the same order; slot after MediusChatToggleFilter	apache-proto-check-g41	2026-12-17		
0x49b510	0x3d4d60	MediusGetTotalGames: sends PacketTypeGetTotalGamesRequest, the message SOCOM 1 sends, request length 44 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x49b5b0	0x3d4e00	MediusGetTotalChannels: sends PacketTypeGetTotalChannelsRequest, the message SOCOM 1 sends, request length 44 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x49b650	0x3d4ea0	sub_3d4ea0 (unnamed in SOCOM 1): sends PacketTypeGetLobbyPlayerNamesRequest, the message SOCOM 1 sends, request length 44 on both sides; SOCOM 1 order	apache-proto-check-g41	2026-12-17		
0x49b6f0	new	Medius request for the new packet type PacketTypeGetTotalUsersRequest (44 bytes), in the run of new requests after SOCOM 1's last (0x3d4ea0)	apache-proto-check-g41	2026-12-17		
0x49b790	new	Medius request for the new packet type PacketTypeSetLocalizationParamsRequest (48 bytes), in the run of new requests after SOCOM 1's last (0x3d4ea0)	apache-proto-check-g41	2026-12-17		
0x49b830	new	Medius request for the new packet type PacketTypeSetMessageAsReadRequest (48 bytes), in the run of new requests after SOCOM 1's last (0x3d4ea0)	apache-proto-check-g41	2026-12-17		
0x49b8d0	new	Medius request for the new packet type PacketTypeGetUniverseInformationRequest (36 bytes), in the run of new requests after SOCOM 1's last (0x3d4ea0); caller 0x449990	apache-proto-check-g41	2026-12-17		
0x49b990	new	Medius request for the new packet type PacketTypeGetBuddyList_ExtraInfoRequest (21 bytes), in the run of new requests after SOCOM 1's last (0x3d4ea0); caller the friends-list code 0x4509d0	apache-proto-check-g41	2026-12-17		
0x49be10	new	Medius request for the new packet type PacketTypeGetLadderStatsRequest (28 bytes), in the run of new requests after SOCOM 1's last (0x3d4ea0)	apache-proto-check-g41	2026-12-17		
0x49bea0	0x3cf240	WriteAccessGranted: missed pair by position: six empty `jr ra; nop` functions right before the ErrorMessage handler on both sides (SOCOM 1 0x3cf240..0x3cf268, SOCOM 2 0x49bea0..0x49bec8), referenced on neither side; twins undecidable, SOCOM 1 order kept	apache-proto-check-g41	2026-12-17		
0x49bea8	0x3cf248	RemoteClientJoinsCallback: missed pair by position: six empty `jr ra; nop` functions right before the ErrorMessage handler on both sides (SOCOM 1 0x3cf240..0x3cf268, SOCOM 2 0x49bea0..0x49bec8), referenced on neither side; twins undecidable, SOCOM 1 order kept	apache-proto-check-g41	2026-12-17		
0x49beb0	0x3cf250	RemoteClientLeavesCallback: missed pair by position: six empty `jr ra; nop` functions right before the ErrorMessage handler on both sides (SOCOM 1 0x3cf240..0x3cf268, SOCOM 2 0x49bea0..0x49bec8), referenced on neither side; twins undecidable, SOCOM 1 order kept	apache-proto-check-g41	2026-12-17		
0x49beb8	0x3cf258	RemoteObjectCreationCallback: missed pair by position: six empty `jr ra; nop` functions right before the ErrorMessage handler on both sides (SOCOM 1 0x3cf240..0x3cf268, SOCOM 2 0x49bea0..0x49bec8), referenced on neither side; twins undecidable, SOCOM 1 order kept	apache-proto-check-g41	2026-12-17		
0x49bec0	0x3cf260	RemoteObjectUpdateCallback: missed pair by position: six empty `jr ra; nop` functions right before the ErrorMessage handler on both sides (SOCOM 1 0x3cf240..0x3cf268, SOCOM 2 0x49bea0..0x49bec8), referenced on neither side; twins undecidable, SOCOM 1 order kept	apache-proto-check-g41	2026-12-17		
0x49bec8	0x3cf268	RemoteObjectDeletionCallback: missed pair by position: six empty `jr ra; nop` functions right before the ErrorMessage handler on both sides (SOCOM 1 0x3cf240..0x3cf268, SOCOM 2 0x49bea0..0x49bec8), referenced on neither side; twins undecidable, SOCOM 1 order kept	apache-proto-check-g41	2026-12-17		
0x49bed0	0x3cf270	MediusUniqueCallbackErrorMessageHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeErrorMessage, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49bf18	0x3cf2b8	MediusUniqueCallbackSessionBeginRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeSessionBeginRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,28` on both sides	apache-proto-check-g41	2026-12-17		
0x49bf20	0x3cf2c0	MediusUniqueCallbackSessionBeginResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeSessionBeginResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (132 bytes, 132 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49bfa8	0x3cf344	MediusUniqueCallbackSessionEndRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeSessionEndRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,38` on both sides	apache-proto-check-g41	2026-12-17		
0x49bff8	new	Medius packet handler for the new packet type PacketTypeMachineSignaturePost (registered by RegisterPackets 0x49dc40); `jr ra; li v0,166`, the request length; the request is 0x498ab8	apache-proto-check-g41	2026-12-17		
0x49c000	0x3cf390	MediusUniqueCallbackAccountLoginRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAccountLoginRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,102` on both sides	apache-proto-check-g41	2026-12-17		
0x49c008	0x3cf398	MediusUniqueCallbackAccountLoginResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAccountLoginResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (124 bytes, 120 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c088	0x3cf410	MediusUniqueCallbackAccountLogoutRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAccountLogoutRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,38` on both sides	apache-proto-check-g41	2026-12-17		
0x49c090	0x3cf418	MediusUniqueCallbackAccountLogoutResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAccountLogoutResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c0c0	0x3cf448	MediusUniqueCallbackAccountRegistrationRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAccountRegistrationRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,108` on both sides	apache-proto-check-g41	2026-12-17		
0x49c0c8	0x3cf450	MediusUniqueCallbackAccountRegistrationResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAccountRegistrationResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c0f8	0x3cf480	MediusUniqueCallbackAccountGetProfileRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAccountGetProfileRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,38` on both sides	apache-proto-check-g41	2026-12-17		
0x49c100	0x3cf488	MediusUniqueCallbackAccountGetProfileResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAccountGetProfileResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c138	0x3cf4c0	MediusUniqueCallbackAccountUpdateProfileResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAccountUpdateProfileResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c168	0x3cf4f0	MediusUniqueCallbackAccountUpdatePasswordRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAccountUpdatePasswordRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,102` on both sides; the map's pair with 0x4398d0 is wrong	apache-proto-check-g41	2026-12-17		
0x49c170	0x3cf4f8	MediusUniqueCallbackAccountUpdatePasswordResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAccountUpdatePasswordResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c1a8	0x3cf530	MediusUniqueCallbackAccountUpdateStatsResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAccountUpdateStatsResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c1e0	0x3cf568	MediusUniqueCallbackAnonymousLoginResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAnonymousLoginResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c210	0x3cf598	MediusUniqueCallbackCreateGameRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeCreateGameRequest0, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,176` on both sides; the old 176-byte request (the new 208-byte CreateGameRequest is 0x49c218)	apache-proto-check-g41	2026-12-17		
0x49c218	new	Medius packet handler for the new packet type PacketTypeCreateGameRequest (registered by RegisterPackets 0x49dc40); `jr ra; li v0,208`, the request length; SOCOM 1's 176-byte request is kept as CreateGameRequest0 (0x49c210)	apache-proto-check-g41	2026-12-17		
0x49c220	0x3cf5a0	MediusUniqueCallbackCreateGameResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeCreateGameResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c258	0x3cf5d8	MediusUniqueCallbackCreateGameOnSelfResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeCreateGameOnSelfResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c290	new	Medius packet handler for the new packet type PacketTypeCreateChannelRequest (registered by RegisterPackets 0x49dc40); `jr ra; li v0,148`, the request length; SOCOM 1's request stays as CreateChannelRequest0 (exact pair in the map)	apache-proto-check-g41	2026-12-17		
0x49c298	0x3cf610	MediusUniqueCallbackCreateChannelResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeCreateChannelResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c2d0	new	Medius packet handler for the new packet type PacketTypeJoinGameRequest (registered by RegisterPackets 0x49dc40); `jr ra; li v0,196`, the request length; SOCOM 1's request stays as JoinGameRequest0 (exact pair in the map)	apache-proto-check-g41	2026-12-17		
0x49c2d8	0x3cf648	MediusUniqueCallbackJoinGameResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeJoinGameResponset, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1); "JoinGameResponset" is SOCOM 2's own spelling	apache-proto-check-g41	2026-12-17		
0x49c308	0x3cf678	MediusUniqueCallbackJoinChannelRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeJoinChannelRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,76` on both sides; the map's pair with 0x445de0 is wrong	apache-proto-check-g41	2026-12-17		
0x49c310	0x3cf680	MediusUniqueCallbackJoinChannelResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeJoinChannelResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c340	0x3cf6b0	MediusUniqueCallbackJoinChannelFwdRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeJoinChannelFwdRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,38` on both sides	apache-proto-check-g41	2026-12-17		
0x49c348	0x3cf6b8	MediusUniqueCallbackJoinChannelFwdResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeJoinChannelFwdResponse, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,60` on both sides; the map's pair with 0x44f4b0 is wrong	apache-proto-check-g41	2026-12-17		
0x49c350	0x3cf6c0	MediusUniqueCallbackGameListRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGameListRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,48` on both sides; the map's pair with 0x44f640 is wrong	apache-proto-check-g41	2026-12-17		
0x49c358	0x3cf6c8	MediusUniqueCallbackGameListResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGameListResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1); the map's pair with 0x44fe40 is wrong	apache-proto-check-g41	2026-12-17		
0x49c390	0x3cf700	MediusUniqueCallbackChannelListResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeChannelListResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c3c0	0x3cf730	MediusUniqueCallbackLobbyWorldPlayerListRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeLobbyWorldPlayerListRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides	apache-proto-check-g41	2026-12-17		
0x49c3c8	0x3cf738	MediusUniqueCallbackLobbyWorldPlayerListResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeLobbyWorldPlayerListResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c3f8	0x3cf768	MediusUniqueCallbackGameWorldPlayerListRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGameWorldPlayerListRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides	apache-proto-check-g41	2026-12-17		
0x49c400	0x3cf770	MediusUniqueCallbackGameWorldPlayerListResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGameWorldPlayerListResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c430	0x3cf7a0	MediusUniqueCallbackPlayerInfoRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypePlayerInfoRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides; the map's pair with 0x454628 is wrong	apache-proto-check-g41	2026-12-17		
0x49c438	0x3cf7a8	MediusUniqueCallbackPlayerInfoResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypePlayerInfoResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c468	0x3cf7d8	MediusUniqueCallbackGameInfoRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGameInfoRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides; the map's pair with 0x454630 is wrong	apache-proto-check-g41	2026-12-17		
0x49c470	0x3cf7e0	MediusUniqueCallbackGameInfoResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGameInfoResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c4a0	0x3cf810	MediusUniqueCallbackChannelInfoRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeChannelInfoRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides; the map's pair with 0x454638 is wrong	apache-proto-check-g41	2026-12-17		
0x49c4a8	0x3cf818	MediusUniqueCallbackChannelInfoResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeChannelInfoResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1); the map's pair with 0x4559d8 is wrong	apache-proto-check-g41	2026-12-17		
0x49c4d8	0x3cf848	MediusUniqueCallbackFindWorldByNameRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeFindWorldByNameRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,108` on both sides; the map's pair with 0x455a38 is wrong	apache-proto-check-g41	2026-12-17		
0x49c4e0	0x3cf850	MediusUniqueCallbackFindWorldByNameResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeFindWorldByNameResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c518	0x3cf888	MediusUniqueCallbackFindPlayerResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeFindPlayerResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c550	0x3cf8c0	MediusUniqueCallbackUpdateGameResponseHandler: missed pair; `jr ra; li v0,28` on both sides, in the slot between the UpdateGameRequest handler 0x49c548 and the ChatMessage handler 0x49c558; SOCOM 2 no longer registers it; the map's pair with 0x455a40 is wrong	apache-proto-check-g41	2026-12-17		
0x49c560	0x3cf8d0	MediusUniqueCallbackChatFwdMessageHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeChatFwdMessage, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1); the map's pair with 0x455f50 is wrong	apache-proto-check-g41	2026-12-17		
0x49c590	0x3cf900	MediusUniqueCallbackGetBuddyListRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetBuddyListRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,38` on both sides; the map's pair with 0x4564c0 is wrong	apache-proto-check-g41	2026-12-17		
0x49c598	0x3cf908	MediusUniqueCallbackGetBuddyListResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetBuddyListResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c5c8	0x3cf938	MediusUniqueCallbackAddToBuddyListRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAddToBuddyListRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides; the map's pair with 0x4564c8 is wrong	apache-proto-check-g41	2026-12-17		
0x49c5d0	0x3cf940	MediusUniqueCallbackAddToBuddyListResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAddToBuddyListResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1); the map's pair with 0x458710 is wrong	apache-proto-check-g41	2026-12-17		
0x49c600	0x3cf970	MediusUniqueCallbackRemoveFromBuddyListRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeRemoveFromBuddyListRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides	apache-proto-check-g41	2026-12-17		
0x49c608	0x3cf978	MediusUniqueCallbackRemoveFromBuddyListResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeRemoveFromBuddyListResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c638	0x3cf9a8	MediusUniqueCallbackAddToBuddyListConfirmationRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAddToBuddyListConfirmationRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides	apache-proto-check-g41	2026-12-17		
0x49c640	0x3cf9b0	MediusUniqueCallbackAddToBuddyListConfirmationResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAddToBuddyListConfirmationResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c670	0x3cf9e0	MediusUniqueCallbackAddToBuddyListFwdConfirmationRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAddToBuddyListFwdConfirmationRequest, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c6a0	0x3cfa10	MediusUniqueCallbackAddToBuddyListFwdConfirmationResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAddToBuddyListFwdConfirmationResponse, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,52` on both sides; the map's pair with 0x460b90 is wrong	apache-proto-check-g41	2026-12-17		
0x49c6a8	new	Medius packet handler for the new packet type PacketTypeGetIgnoreListRequest (registered by RegisterPackets 0x49dc40); `jr ra; li v0,38`, the request length	apache-proto-check-g41	2026-12-17		
0x49c6b0	new	Medius packet handler for the new packet type PacketTypeGetIgnoreListResponse (registered by RegisterPackets 0x49dc40); calls the packet callback if set	apache-proto-check-g41	2026-12-17		
0x49c6e0	new	Medius packet handler for the new packet type PacketTypeAddToIgnoreListRequest (registered by RegisterPackets 0x49dc40); `jr ra; li v0,44`, the request length	apache-proto-check-g41	2026-12-17		
0x49c6e8	new	Medius packet handler for the new packet type PacketTypeAddToIgnoreListResponse (registered by RegisterPackets 0x49dc40); calls the packet callback if set	apache-proto-check-g41	2026-12-17		
0x49c718	new	Medius packet handler for the new packet type PacketTypeRemoveFromIgnoreListRequest (registered by RegisterPackets 0x49dc40); `jr ra; li v0,44`, the request length	apache-proto-check-g41	2026-12-17		
0x49c720	new	Medius packet handler for the new packet type PacketTypeRemoveFromIgnoreListResponse (registered by RegisterPackets 0x49dc40); calls the packet callback if set	apache-proto-check-g41	2026-12-17		
0x49c750	0x3cfa18	MediusUniqueCallbackGetPolicyRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypePolicyRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides; the map's pair with 0x460b98 is wrong	apache-proto-check-g41	2026-12-17		
0x49c758	0x3cfa20	MediusUniqueCallbackGetPolicyResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypePolicyResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c790	0x3cfa58	MediusUniqueCallbackGetAnnouncementsRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetAnnouncementsRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides; the map's pair with 0x460ba0 is wrong	apache-proto-check-g41	2026-12-17		
0x49c798	0x3cfa60	MediusUniqueCallbackGetAllAnnouncementsRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetAllAnnouncementsRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides	apache-proto-check-g41	2026-12-17		
0x49c7a0	0x3cfa68	MediusUniqueCallbackGetAnnouncementsResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetAnnouncementsResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c7d0	0x3cfa98	MediusUniqueCallbackSetGameListFilterRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeSetGameListFilterRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,52` on both sides	apache-proto-check-g41	2026-12-17		
0x49c7d8	0x3cfaa0	MediusUniqueCallbackSetGameListFilterResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeSetGameListFilterResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c808	0x3cfad0	MediusUniqueCallbackClearGameListFilterRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeClearGameListFilterRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides	apache-proto-check-g41	2026-12-17		
0x49c810	0x3cfad8	MediusUniqueCallbackClearGameListFilterResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeClearGameListFilterResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c840	0x3cfb08	MediusUniqueCallbackGetGameListFilterRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetGameListFilterRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,38` on both sides	apache-proto-check-g41	2026-12-17		
0x49c848	0x3cfb10	MediusUniqueCallbackGetGameListFilterResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetGameListFilterResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c878	0x3cfb40	MediusUniqueCallbackCreateClanRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeCreateClanRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,76` on both sides	apache-proto-check-g41	2026-12-17		
0x49c880	0x3cfb48	MediusUniqueCallbackCreateClanResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeCreateClanResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c8b0	0x3cfb78	MediusUniqueCallbackDisbandClanRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeDisbandClanRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides; the map's pair with 0x467e48 is wrong	apache-proto-check-g41	2026-12-17		
0x49c8b8	0x3cfb80	MediusUniqueCallbackDisbandClanResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeDisbandClanResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c8e8	0x3cfbb0	MediusUniqueCallbackGetClanByIDRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetClanByIDRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,48` on both sides; the map's pair with 0x467e50 is wrong	apache-proto-check-g41	2026-12-17		
0x49c8f0	0x3cfbb8	MediusUniqueCallbackGetClanByIDResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetClanByIDResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c920	0x3cfbe8	MediusUniqueCallbackGetClanByNameRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetClanByNameRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,76` on both sides; the map's pair with 0x467eb0 is wrong	apache-proto-check-g41	2026-12-17		
0x49c928	0x3cfbf0	MediusUniqueCallbackGetClanByNameResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetClanByNameResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1); the map's pair with 0x467eb8 is wrong	apache-proto-check-g41	2026-12-17		
0x49c958	0x3cfc20	MediusUniqueCallbackTransferClanLeadershipRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeTransferClanLeadershipRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,76` on both sides; the map's pair with 0x467ee8 is wrong	apache-proto-check-g41	2026-12-17		
0x49c960	0x3cfc28	MediusUniqueCallbackTransferClanLeadershipResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeTransferClanLeadershipResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49c990	0x3cfc58	MediusUniqueCallbackAddPlayerToClanRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAddPlayerToClanRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,244` on both sides; the map's pair with 0x467ef0 is wrong	apache-proto-check-g41	2026-12-17		
0x49c998	0x3cfc60	MediusUniqueCallbackAddPlayerToClanResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeAddPlayerToClanResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1); the map's pair with 0x469ef8 is wrong	apache-proto-check-g41	2026-12-17		
0x49c9c8	0x3cfc90	MediusUniqueCallbackRemovePlayerFromClanRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeRemovePlayerFromClanRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,48` on both sides; the map's pair with 0x46d7f0 is wrong	apache-proto-check-g41	2026-12-17		
0x49c9d0	0x3cfc98	MediusUniqueCallbackRemovePlayerFromClanResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeRemovePlayerFromClanResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49ca00	0x3cfcc8	MediusUniqueCallbackInvitePlayerToClanRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeInvitePlayerToClanRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,244` on both sides; the map's pair with 0x46d9a0 is wrong	apache-proto-check-g41	2026-12-17		
0x49ca08	0x3cfcd0	MediusUniqueCallbackInvitePlayerToClanResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeInvitePlayerToClanResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49ca38	0x3cfd00	MediusUniqueCallbackCheckMyClanInvitationsRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeCheckMyClanInvitationsRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,48` on both sides; the map's pair with 0x46d9a8 is wrong	apache-proto-check-g41	2026-12-17		
0x49ca40	0x3cfd08	MediusUniqueCallbackCheckMyClanInvitationsResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeCheckMyClanInvitationsResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1); the map's pair with 0x46eca0 is wrong	apache-proto-check-g41	2026-12-17		
0x49ca70	0x3cfd38	MediusUniqueCallbackGetClanInvitationsSentRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetClanInvitationsSentRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,48` on both sides; the map's pair with 0x4719a0 is wrong	apache-proto-check-g41	2026-12-17		
0x49ca78	0x3cfd40	MediusUniqueCallbackGetClanInvitationsSentResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetClanInvitationsSentResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49caa8	0x3cfd70	MediusUniqueCallbackRespondToClanInvitationRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeRespondToClanInvitationRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,248` on both sides	apache-proto-check-g41	2026-12-17		
0x49cab0	0x3cfd78	MediusUniqueCallbackRespondToClanInvitationResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeRespondToClanInvitationResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1)	apache-proto-check-g41	2026-12-17		
0x49cae0	0x3cfda8	MediusUniqueCallbackRevokeClanInvitationRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeRevokeClanInvitationRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,44` on both sides	apache-proto-check-g41	2026-12-17		
0x49cae8	0x3cfdb0	MediusUniqueCallbackRevokeClanInvitationResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeRevokeClanInvitationResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1); the map's pair with 0x4757c8 is wrong	apache-proto-check-g41	2026-12-17		
0x49cb18	0x3cfde0	MediusUniqueCallbackRequestClanTeamChallengeRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeRequestClanTeamChallengeRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,244` on both sides	apache-proto-check-g41	2026-12-17		
0x49cb20	0x3cfde8	MediusUniqueCallbackRequestClanTeamChallengeResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeRequestClanTeamChallengeResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1); the map's pair with 0x4757e8 is wrong	apache-proto-check-g41	2026-12-17		
0x49cb50	0x3cfe18	MediusUniqueCallbackGetMyClanMessagesRequestHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetMyClanMessagesRequest, the message SOCOM 1's RegisterPackets 0x3ca278 registers it on; `jr ra; li v0,52` on both sides	apache-proto-check-g41	2026-12-17		
0x49cb58	0x3cfe20	MediusUniqueCallbackGetMyClanMessagesResponseHandler: missed pair; RegisterPackets 0x49dc40 registers it for PacketTypeGetMyClanMessagesResponse, as SOCOM 1's RegisterPackets 0x3ca278 does; calls the packet callback if set (44 bytes, 48 in SOCOM 1); the map's pair with 0x475990 is wrong	apache-proto-check-g41	2026-12-17		
removed	0x432890	PTTServer_Init: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x432990	PTTServer_Shutdown: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x4329e0	PTTServer_IsNewCallOk: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x432a70	_PTTServer_SyncCallback: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x432ac0	PTTServer_Sync: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x432bb0	PTTServer_QueryWANAddress: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x432c80	PTTServer_Start: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x432d90	PTTServer_Stop: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x432e60	PTTServer_PermitWANAddress: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x434680	chanrd_: libptt LPC-10; wrapper inlined: the decode frame 0x4912d8 calls chanwr_0_ 0x48fd10 with mode 1 (as lib-sound-rsa.md found)	apache-proto-check-g41	2026-12-17		
removed	0x4346b0	chanwr_: libptt LPC-10; wrapper inlined: the encode frame 0x491148 calls chanwr_0_ 0x48fd10 with mode 0 (as lib-sound-rsa.md found)	apache-proto-check-g41	2026-12-17		
removed	0x436de0	i_nint: libptt LPC-10; f2c helper; no rt_lpc10 function calls one (rounding by cvt.w.s inline) (as lib-sound-rsa.md found)	apache-proto-check-g41	2026-12-17		
removed	0x436e70	r_sign: libptt LPC-10; f2c helper; no rt_lpc10 function calls one (rounding by cvt.w.s inline) (as lib-sound-rsa.md found)	apache-proto-check-g41	2026-12-17		
removed	0x436ed0	pow_ii: libptt LPC-10; f2c helper; no rt_lpc10 function calls one (rounding by cvt.w.s inline) (as lib-sound-rsa.md found)	apache-proto-check-g41	2026-12-17		
removed	0x437b10	PTT_ReleaseTalk: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x437bf0	PTT_PushToTalk: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x437cf0	PTT_SetChannel: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x437df0	PTT_LeaveGame: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x437ed0	PTT_JoinGame: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x438010	PTT_QueryWANAddress: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x4380f0	PTT_Status: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x4381d0	PTT_Sync: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x438280	_PTT_SyncCallback: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x4382c0	PTT_Heartbeat: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x4387e0	PTT_HeartbeatPrepare: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x438870	_PTT_HeartbeatCallback: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x438880	PTT_Destroy: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x4389a0	PTT_Init: libptt's IOP RPC client/server; SOCOM 2 has no pttclnt.irx/pttsrvr.irx, none of its strings ("unable to bind to pttclient IOP module", "PTT_Heartbeat: ..."), and no other sceSifBindRpc caller that could be it; voice now goes through rt_audio and the codec table 0x487918	apache-proto-check-g41	2026-12-17		
removed	0x438ef0	create_lpc10_decoder_state: libptt LPC-10; the codec create 0x4910b8 allocates one zeroed block for both states (as lib-sound-rsa.md found)	apache-proto-check-g41	2026-12-17		
removed	0x4392d0	create_lpc10_encoder_state: libptt LPC-10; the codec create 0x4910b8 allocates one zeroed block for both states (as lib-sound-rsa.md found)	apache-proto-check-g41	2026-12-17		
removed	0x43bb70	prepro_: libptt LPC-10; replaced by the fixed-point high-pass 0x4906a8 (as lib-sound-rsa.md found)	apache-proto-check-g41	2026-12-17		
removed	0x43bbb0	random_: libptt LPC-10; no counterpart; the decoder init 0x4907b0 no longer stores its seeds and bsynz_ 0x48f7b0 calls no function (as lib-sound-rsa.md found)	apache-proto-check-g41	2026-12-17		
```
