# Stage 2: network library area, list c (SOCOM 2 prototype lane, 2026-12-17)

List `net-c` of the eleventh wave: the 193 unsettled uncertain rows of SOCOM 2 `0x471448..0x47e410`,
one of seven address-ordered lists of the network library area `0x450000..0x4b0000`. Classes as
listed: 16 deviating `below-line`, 23 unsure, 154 new; no removed row and no sampled row (the
shared list of 229 unpaired SOCOM 1 library functions was searched for partners of the new rows).
Pairing by `python tools/release/compare.py --lane apache-proto` at HEAD `d2c9d252`; checked by
`apache-proto-check-g39`, who did not write the tool. "SOCOM 2" is `s2_proto.elf` (the tool's
"release"), "SOCOM 1" is `SCUS_971.34` (the tool's "prototype"); S2 and S1 in the tables. Ghidra
was not needed: both images were read with the tools' decoder (scratch scripts in this checker's
folder under `build/apache-proto/`).

Evidence, in this order: version strings and the CVS `$Header` strings of each object (their order
in the read-only data follows the code); link order (the run of paired neighbours on both sides);
the ordered list of paired callees and the callers through the map; the data and bss addresses each
function touches (each object keeps its own block); the body side by side where those did not
decide.

## What the list covers

The objects keep SOCOM 1's order, but the link order is now alphabetical by file name, so the
library sits in a different order around them (SOCOM 1: rt_comm, rt_memory, rt_time, LargeInt, RSA,
rt_circ_buf, rt_crypt, rt_msg_client, rt_msg utilities, the twister, rt_mutex, SHA-1, DME).

| S2 range | object | evidence | rows of the list |
|---|---|---|---|
| `0x471448..0x4714c8` | rt_comm_platform2 (end) | paired neighbours | 2 |
| `0x471560..0x4716d0` | rt_comm_platform | 13 pairs (12 exact), three new forwarders between them | 3 |
| `0x4716e8..0x473958` | rt_crypt.c (the key master, `KM_*`) | "rt_crypt version: 1.01.0023"; S1's order kept | 29 |
| `0x473bf0..0x474aa8` | a record ring buffer, no name | no string; its own run between rt_crypt and rt_memory; used by rt_udp | 23 |
| `0x474ba8..0x474e50` | rt_memory | 8 exact pairs | 0 |
| `0x474e98..0x4750b8` | rt_msg utilities (`rt_msg_set_*`, `rt_msg_get_*`) | exact pairs, two missed twins | 2 |
| `0x475118..0x475480` | the Mersenne twister (`seedMT` .. `setNewSeed_platform`) | S1's order; state block `0x511b20` | 8 |
| `0x475518..0x4757e8` | rt_mutex | paired neighbours | 4 |
| `0x475808..0x4759b8` | rt_mutex_platform | paired neighbours; two new interrupt helpers | 3 |
| `0x4759e0..0x478878` | rt_p2p.c (new library rt_udp) | `$Header` of rt_udp/src/rt_p2p.c; its two jump tables follow that header in the read-only data | 52 |
| `0x478a78..0x478fd8` | a message registry, no name | own data `0x5124e8..0x5124f8` and bss `0x5fa5c0..0x5fa5c8`, before rt_time's | 7 |
| `0x479090..0x479118` | two thread-count helpers, no name | between the registry and rt_time | 2 |
| `0x4791b0..0x479f08` | rt_time and rt_time_platform | 26 exact or deviating pairs, 5 new; "%02d:%02d:%02d" | 7 |
| `0x479f20..0x47e410` | rt_udp.c (new library rt_udp) | "rt_udp version: 01.02.0041"; `$Header` of rt_udp/src/rt_udp.c before its two jump tables | 70 |

`0x47e540`, just after the list, returns "rt_upnp version: 1.01.0007": rt_upnp.c starts there.
`0x47e410`, the last row, is the UPnP completion callback of rt_udp.c (`0x47a4c0` passes it to
rt_upnp), so rt_udp.c ends with it. SOCOM 1 has neither rt_p2p, rt_udp nor rt_upnp: there the UDP
side was a set of 8-byte stubs in rt_msg_client (`rt_msg_client_enable_udp`, `rt_msg_client_send_udp`,
`rt_msg_client_udp_*`) and peer-to-peer lived in Dme.c.

## Checked rows

| S2 | S1 | tool | verdict | reason |
|---|---|---|---|---|
| 16 rows | `IsNullRSAKey`, `IsNullRCKey`, `NewKeyChain`, `SHA`, `KM_Create`, `KM_GetLocalPublicKey`, `KM_SetGameSessionKey`, `KM_AddSymmetricKey`, `KM_CopyKeys`, `KM_DigiSign`, `KM_DigiVerify`, `KM_DeleteKeys`, `KM_Destroy`, `setNewSeed`, `rt_mutex_create`, `rt_mutex_destroy` | deviating below-line, 0.312 to 0.667 | confirmed | S1's calls in S1's order (`KM_Create` one more), S1's callers wherever those are paired; the extra callers are new rt_p2p, rt_udp and DME code |
| 11 rows | `rt_comm_platform2_get_local_ip_from_stack`, `InitializePRNG`, `KM_Initialize`, `KM_SetLocalKeyPair`, `KM_Encrypt`, `KM_Decrypt`, `seedMTUsingArray`, `randomMT`, `setNewSeed_platform`, `rt_mutex_platform_lock_no_block`, `rt_time_platform_get_time_string` | unsure, 0.181 to 0.452 | confirmed | same callers, S1's calls in order with additions (key checks and a `KM_GetSoftwareKeyPair` fallback in `KM_Encrypt`/`KM_Decrypt`; the clock reading split out of `rt_time_platform_get_time_string`) |
| 0x4719a0 | `MediusUniqueCallbackGetClanInvitationsSentRequestHandler` | unsure 0.400 | **wrong**: is 0x40d3c8 `KM_GetVersionStringPtr` | returns "rt_crypt version: 1.01.0023"; S1's returns "rt_crypt version: 1.01.S007"; slot between `InitializePRNG` and `KM_Initialize` |
| 0x4757c8, 0x4757e8 | Medius response handlers 0x3cfdb0, 0x3cfde8 | unsure 0.632 | **wrong**: new | rt_mutex forwarders to the interrupt helper 0x475990; paired by shape only |
| 0x475990, 0x4759b8 | Medius response handlers 0x3cfe20, 0x3cfe58 | unsure 0.455 | **wrong**: new | rt_mutex_platform: `DisableIntc`/`EnableIntc` of interrupts 2 and 3 |
| 0x4763e0 | 0x419748 `NetEnableUDP` | unsure 0.130 | **wrong**: new | an rt_p2p.c function that the DME `NetHostPeerToPeer` body calls where S1's called `NetEnableUDP`; S1's `NetEnableUDP` is a Dme.c function (partner in the hints) |
| 0x4770c0, 0x4776b8, 0x4776d8, 0x4776f8 | Medius handlers 0x3cfe88, 0x3cfe90, 0x3cfec8, 0x3cff00 | unsure 0.500 / 0.632 | **wrong**: new | handlers of p2p message types 3, 7, 8, 9 in rt_p2p's dispatcher 0x476ce8 |
| 0x479f78, 0x479f98 | Medius handlers 0x3cff38, 0x3cff68 | unsure 0.600 / 0.400 | **wrong**: new | rt_udp.c: non-zero random number; the rt_udp version string |
| 0x4730f0 | - | new | corrected to 0x40e71c `KM_GenerateRSAKeyPairFromTable` | `InitializePRNG`, `RSAGenerateKeyPairFromTable` as S1; slot after `KM_GenerateRSAKeyPair` |
| 0x473128 | - | new | corrected to 0x40e758 `KM_CreateRandomRCKey` | `InitializePRNG`, `randomMT` as S1; slot |
| 0x474eb8, 0x474f50 | - | new (copy) | corrected to 0x412ac0 `rt_msg_get_byte`, 0x412b58 `rt_msg_get_2byte` | byte-identical to S1; twins of `rt_msg_get_ubyte`/`rt_msg_get_u2byte`, told apart by the slot |
| 0x475118 | - | new | corrected to 0x412e28 `seedMT` | the same seeding loop (623 words, 69069); slot |
| 0x4751d0 | - | new | corrected to 0x412ed4 `reloadMT` | the same reload (625, 227, 0x9908b0df); caller `randomMT`; reseeds through `setNewSeed` now |
| 0x4753d0 | - | new | corrected to 0x4130d8 `randomMTSetCharArray` | the same buffer fill through `randomMT`, now from the table A-Za-z0-9+/; slot |
| 147 rows | - | new | confirmed new | one line each in the block |

Sampled rows at 0.70 and above: the list holds none. All 75 committed pairs of the range at 0.70
and above (17 deviating, 58 exact) were cross-checked instead (below); none is wrong.

## The line (0.70)

| similarity band | below-line pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 0 | - | - |
| 0.30 to 0.50 | 3 | 3 | 0 |
| 0.50 to 0.70 | 13 | 13 | 0 |

| sampled pairs, 0.70 and above | sampled | confirmed | wrong |
|---|---|---|---|
| 0.70 and above | 0 (the list holds none) | - | - |

The tool's 23 unsure rows (no `below-line` flag) went worse: below 0.30, 4 right and 1 wrong
(`NetEnableUDP` 0.130); 0.30 to 0.50, 7 right and 4 wrong; 0.50 to 0.70, 0 right and 7 wrong. All
12 wrong rows are pairs with a SOCOM 1 function of another library: 11 with the 8- and 48-byte Medius
callback handlers (evidence "position", flag `ambiguous`), one with a DME function. In these
libraries the line separates nothing: every pair below it whose S1 side is in the same library is
right, and every wrong pair sits in the "unsure, ambiguous" rows whatever their similarity.

## Findings

- **The library is the same family, newer.** rt_crypt 1.01.S007 became 1.01.0023, rt_comm 1.02.S007
  became 1.03.0024, rt_msg_client 1.06.S026 became 1.08.0201. rt_memory, the rt_msg utilities and
  almost all of rt_time pair exactly (masked); the key master and the twister keep S1's order and
  calls.
- **New libraries for peer-to-peer.** rt_udp (`rt_p2p.c`, `rt_udp.c`, 01.02.0041) and rt_upnp
  (1.01.0007) are new. rt_udp keeps connections in 144-byte records with two record ring buffers
  each, encrypts with the key master (`KM_Encrypt`, `KM_Decrypt`, `KM_AddSymmetricKey`) and sends
  through `rt_comm_send_to`; rt_p2p keeps a client table (40-byte entries at +0x64, count +0x68),
  dispatches ten p2p message types and is created and driven by the DME (`NetHostPeerToPeer`, the
  UDP connect, `NetDisconnect`, `NetClose`, `NetGetBufferStatus`). This is where S1's DME
  peer-to-peer code went.
- **The key master grew per-client calls**: read, compare and clear one client's keys (0x4727c8,
  0x4728c8, 0x472970) and variants of `KM_Encrypt`/`KM_Decrypt` with the keys passed in (0x473428,
  0x473958, no caller). `KM_GetVersionStringPtr` now returns the string itself.
- **A message registry** (0x478a78..0x478fd8) replaces part of the DME's message parsing: the DME
  creates it in `NetInitialize`, registers into it in `NetRegisterMessage`, and the 48-byte
  function at `ParseMessageList`'s place hands buffers to it. Medius registers its packets in it
  too (0x49dc40).
- **Twister**: `seedMT` has no caller left (`reloadMT` reseeds through `setNewSeed`), and
  `randomMTSetCharArray` draws from a 64-character table.
- **rt_mutex**: two new forwarders (0x4757c8, 0x4757e8) both call the interrupt-disable helper
  0x475990; the enable helper 0x4759b8 is called by nothing. Read as the image has it.
- **rt_time_platform** reads the real-time clock once into a cache (0x4798d8) and serves a date and
  time from it plus the elapsed milliseconds (0x479b78, public forwarder 0x479758).
- **Removed** (slot in this range, no string left): `rt_msg_util_assert` and
  `rt_comm_platform_assert`; their "RT_MSG_UTIL ASSERT FAILED" and "RT_COMM ASSERT FAILED"
  strings are not in S2. In the block, marked as outside the list's rows.
- No row is data: every row is reached by a call, a jump table or a stored address, or is a whole
  function without a caller.

## New and removed

The block gives every new row one line with its object. Names are given only where the string or
the public interface makes them plain: none of the 147 new rows has one (the version getter
0x479f98 returns "rt_udp version: 01.02.0041"; by the pattern of `rt_comm_get_version_string_ptr`
it would be `rt_udp_get_version_string_ptr`, a guess). The descriptions of the rt_p2p, rt_udp,
ring-buffer and registry rows are readings from calls, constants and field offsets, not checked
line by line; "it seems" marks the weaker ones.

Removed: `rt_msg_util_assert` 0x412d20 and `rt_comm_platform_assert` 0x406c78 (above).

## Conflicts

None with `docs/apache-proto/settled-pairs.tsv` at HEAD `d2c9d252`: no S2 address of the block and
no S1 address of its pairs is settled there (the only settled row in the range, `0x4730b8`
`KM_GenerateRSAKeyPair`, agrees and is not repeated). The sibling note `net-b` was still
being written and was not compared; the coordinator resolves overlaps (see the first hint).

## Still unsure

None of the rows. Open points: the names of the new functions (none proposed); whether the two
rt_mutex forwarders are meant as disable and enable (both call the disable helper).

## Hints for other checkers

Partners found on the way, outside this list (not in the block):

- **A wrong exact pair (list b or d):** S2 0x46f730 is exact-paired with
  `rt_msg_client_get_build_timestamp` 0x40ec58, but it follows rt_comm's version getter 0x46f720
  and opens rt_comm (build "Jul 28 2003 12:32:16"): it is `rt_comm_get_build_timestamp` 0x405e60.
  `rt_msg_client_get_build_timestamp` is S2 0x481918 (new; after rt_msg_client's version getter
  0x481908, before `rt_msg_client_startup` 0x481a70; build "12:33:46"). The two are twins of 344
  bytes, so only the slot tells them apart: the fault of `MediusGetBuildTimeStamp` again.
- Version getters: S2 0x46f720 is `rt_comm_get_version_string_ptr` 0x405e50 (loads the pointer to
  "rt_comm version: 1.03.0024"); 0x481908 is `rt_msg_client_get_version_string_ptr` 0x40ec48
  ("rt_msg_client version: 1.08.0201"); 0x47e540 returns "rt_upnp version: 1.01.0007" (new).
- `SHAInit` 0x413660 is S2 0x47efa0: `SHA` (0x4719b0) calls it first, then `SHAUpdate` and
  `SHAFinal`, as S1; the new 0x471a20 does the same. Its only callee 0x47f338 (40 bytes against 84) may be
  `endianTest` 0x416554, the only callee of S1's `SHAInit`.
- `NetEnableUDP` 0x419748 looks like S2 0x45a4a8: the slot between `NetInitialize` and
  `NetFreeAllObjects` (with 0x45a420 and 0x45a5b0 where S1 has `NetAssignLocalServer` and
  `NetRequestServersOnSubnet`); called by the `NetHostPeerToPeer` body and the UDP connect 0x45b488,
  as S1's was by `NetHostPeerToPeer` and `NetConnect_PeerToPeerUDP`; it now creates the rt_p2p
  context (0x4759e0).
- `ParseMessageList` 0x418d80 looks like S2 0x459cc0: its slot after `FindFreeLocalObject`, called
  by `IncomingMessageFunc` as on S1; a 48-byte front to the message registry 0x478cc8.
- `TimeBasePingCallback` 0x41adc8 looks like S2 0x45c900: slot between `FindFreePingSlot` and
  `SendTimebaseCorrection`, caller `SendTimebaseCorrection` on both, `rt_time_get_time_stamp`.
- `rt_circ_buf_create` 0x40c568 looks like S2 0x46ef80: slot before `rt_circ_buf_destroy`,
  memset and `rt_memory_allocate_init_zero`, caller `rt_msg_client_create_new_connection_index` on
  both.
- `rt_msg_client_store_pkey_msg_in_send_buf` 0x410fb0 looks like S2 0x484a60 (`KM_GetLocalPublicKey`,
  `rt_msg_client_store_msg_in_send_buf`; caller `rt_msg_client_iconnect`), and
  `rt_msg_client_store_connect_msg_in_send_buf` 0x411070 like S2 0x484c10 (the same `rt_msg_set_*`
  sequence, `KM_GetSoftwareID`, `KM_GetSoftwareKeyPair`, `KM_DigiSign`; allocation moved into the
  new front 0x484ae0).
- `MyClientConnectsPeerToPeer` 0x419a00 may be S2 0x45a870 (after `MapMsgClientFailureReason` as
  on S1, `KM_SetLocalClientID`, caller `NetHostPeerToPeer`), but it is more than twice the size: a
  weak lead.
- **The 11 Medius handlers freed by this list** (0x3cfd38, 0x3cfdb0, 0x3cfde8, 0x3cfe20, 0x3cfe58,
  0x3cfe88, 0x3cfe90, 0x3cfec8, 0x3cff00, 0x3cff38, 0x3cff68) are not removed: their partners sit
  in S2's handler block from 0x49c600 (8-byte request handlers that return the message
  length, 44-byte response handlers that call one callback slot), almost all new there, with
  S1's order around the exact 0x49cb88 (`MediusUniqueCallbackSendClanMessageRequestHandler`).
  The same tool fault (pairs "by position", flag `ambiguous`) shows in the next list: 0x47e628 ..
  0x47e668, 0x47e800 and 0x47e8c0 are rt_upnp code paired with Medius handlers.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| deviating (below-line) | 16 | 16 | 0 |
| unsure | 23 | 11 | 12 (11 Medius handlers by shape, `NetEnableUDP`) |
| new | 154 | 147 | 7 missed pairs (`KM_GenerateRSAKeyPairFromTable`, `KM_CreateRandomRCKey`, `rt_msg_get_byte`, `rt_msg_get_2byte`, `seedMT`, `reloadMT`, `randomMTSetCharArray`) |

- Sample: none in the list.
- Cross-check: 115 committed pairs of `0x471448..0x47e540` compared by callers and ordered calls
  through the map; 57 differences looked at; 12 pairs wrong (the 12 above, all in the list). The
  other 45 are callers or calls that are new code (rt_p2p, rt_udp, DME, rt_msg_client), S1 code
  without a settled partner (`rt_msg_client_store_*`, DME peer-to-peer), or added calls (key
  checks).

What misled it:

1. **Tiny handlers of another library.** S1's Medius callback handlers are 8 bytes (`jr ra`, load
   the length) and 48 bytes (call a callback if set); the tool paired 11 of them "by position" with
   small S2 functions of rt_crypt, rt_mutex, rt_p2p and rt_udp whose shape fits. A string (the
   version getters) or the caller decides each.
2. **A replaced call at a paired call site.** S2's `NetHostPeerToPeer` calls rt_p2p 0x4763e0 where
   S1's called `NetEnableUDP`; the tool followed the call site.
3. **Unpaired callers, again.** The seven missed pairs call only paired functions or are
   byte-identical, and sit in S1's order between paired neighbours, but their callers are new or
   unpaired. The slot between paired neighbours settles all seven.

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1; owner and
flags empty, library rows). The 27 confirmed below-line and unsure pairs are listed so that their
flag is lifted; then 8 corrected pairs (one re-paired unsure row, seven missed pairs), 158 new rows
(147 confirmed new, 11 split from wrong pairs) and 2 removed rows outside the list's rows.

```tsv
0x471448	0x407878	rt_comm_platform2_get_local_ip_from_stack: caller rt_comm_platform2_startup on both; memset, sceLibnetWaitGetAddress, then the address made binary (sceBInetAddress2IP) where S1 made a string (sceInetAddress2String)	apache-proto-check-g39	2026-12-17		
0x4714c8	new	rt_comm_platform2: a second local-address query after get_local_ip_from_stack, through sceInetInterfaceControl and sceBInetAddress2IP; caller rt_comm_platform2_startup	apache-proto-check-g39	2026-12-17		
0x4715f8	new	rt_comm_platform: forwarder (port masked to 16 bits) to the new rt_comm_platform2 send-to-address-and-port 0x470cb0 (sceBInetSendToU16); caller the new rt_comm call 0x46fc08; slot after rt_comm_platform_send_to	apache-proto-check-g39	2026-12-17		
0x471640	new	rt_comm_platform: forwarder to the new rt_comm_platform2 receive-from 0x470f58 (sceBInetRecvFromU16, 16-bit port); caller the new rt_comm call 0x46fe20; slot after rt_comm_platform_receive_from	apache-proto-check-g39	2026-12-17		
0x471688	new	rt_comm_platform: forwarder to the new rt_comm_platform2 0x471108 (a strcpy of a stored address string, it seems); caller the new rt_comm call 0x46ff58; slot after rt_comm_platform_get_local_ip	apache-proto-check-g39	2026-12-17		
0x4716e8	0x40d0c0	IsNullRSAKey: same 64 bytes in outline; S1's eight callers (KM_SetPublicKey, KM_GetPublicKey, KM_SetLocalKeyPair, KM_GetLocalPublicKey, KM_CopyKeys, KM_DigiSign, KM_DigiVerify, KM_Encrypt) through their pairs, plus the new 0x473428	apache-proto-check-g39	2026-12-17		
0x471728	0x40d100	IsNullRCKey: S1's six callers through their pairs, plus KM_Encrypt, KM_Decrypt and the new key-chain helpers 0x4727c8, 0x4728c8	apache-proto-check-g39	2026-12-17		
0x4717b8	0x40d188	NewKeyChain: rt_memory_allocate; the same three callers (KM_SetPublicKey, KM_AddSymmetricKey, KM_CopyKeys)	apache-proto-check-g39	2026-12-17		
0x471960	0x40d320	InitializePRNG: calls setNewSeed; callers KM_GenerateRSAKeyPair, KM_GenerateRSAKeyPairFromTable (0x4730f0) and KM_CreateRandomRCKey (0x473128), as on S1	apache-proto-check-g39	2026-12-17		
0x4719a0	0x40d3c8	KM_GetVersionStringPtr: returns "rt_crypt version: 1.01.0023" (S1: "rt_crypt version: 1.01.S007" through a pointer); slot between InitializePRNG and KM_Initialize; the tool's pair with a Medius request handler was by shape only	apache-proto-check-g39	2026-12-17		
0x4719b0	0x40d35c	SHA: SHAInit (S2 0x47efa0), SHAUpdate, SHAFinal in order; S1's four callers (KM_Encrypt, KM_Decrypt, KM_DigiSign, KM_DigiVerify) through their pairs	apache-proto-check-g39	2026-12-17		
0x471a20	new	rt_crypt.c: SHA-1 digest of up to two buffers (SHAInit 0x47efa0, SHAUpdate twice, SHAFinal), a two-part form of SHA; caller rt_msg_client 0x4866b0	apache-proto-check-g39	2026-12-17		
0x471ac0	0x40d3d4	KM_Initialize: caller rt_msg_client_startup on both (and the new rt_p2p create 0x4759e0); clears its tables with memset (three blocks against two)	apache-proto-check-g39	2026-12-17		
0x471d68	0x40d590	KM_Create: GetKeyMaster, rt_memory_allocate, memset, KM_SetLocalKeyPair (three calls against two), KM_SetPublicKey; caller rt_msg_client_iconnect on both	apache-proto-check-g39	2026-12-17		
0x472130	0x40d944	KM_SetLocalKeyPair: the same seven calls in order; caller KM_Create on both	apache-proto-check-g39	2026-12-17		
0x472308	0x40db04	KM_GetLocalPublicKey: IsNullRSAKey, memset; caller KM_GetLocalKeyState on both; its other S1 callers are DME and rt_msg_client functions without a settled partner	apache-proto-check-g39	2026-12-17		
0x472428	0x40dc9c	KM_SetGameSessionKey: the same seven calls in order (RCInitialize twice); caller rt_msg_client_process_message on both	apache-proto-check-g39	2026-12-17		
0x472650	0x40dee4	KM_AddSymmetricKey: the same ten calls in order; caller KM_CopyKeys on both, plus the new rt_p2p and rt_udp code	apache-proto-check-g39	2026-12-17		
0x4727c8	new	rt_crypt.c: copies the 64-byte symmetric (RC) key of one client's key chain (GetKeyMaster, GetKeyChain, IsNullRCKey), the per-client form of KM_GetGameSessionKey; callers rt_udp and 0x4728c8	apache-proto-check-g39	2026-12-17		
0x4728c8	new	rt_crypt.c: compares a given 64-byte RC key with a client's stored key read through 0x4727c8 (returns 0, 1 or -1); caller rt_udp 0x47cb80	apache-proto-check-g39	2026-12-17		
0x472970	new	rt_crypt.c: clears the key material of one client's key chain (memset of the 64-byte RC key and two 268-byte RSA key blocks); caller rt_udp 0x47c2e8	apache-proto-check-g39	2026-12-17		
0x472a00	0x40e05c	KM_CopyKeys: the same ten calls in order	apache-proto-check-g39	2026-12-17		
0x472c78	0x40e2c4	KM_DigiSign: the same seven calls in order (SHA, RSADecrypt)	apache-proto-check-g39	2026-12-17		
0x472d68	0x40e3a4	KM_DigiVerify: the same six calls in order (SHA, RSAEncrypt); no caller on either side	apache-proto-check-g39	2026-12-17		
0x472e60	0x40e498	KM_DeleteKeys: GetKeyMaster, GetKeyChain, RemoveKeyChain, DeleteKeyChain in order	apache-proto-check-g39	2026-12-17		
0x472ed0	0x40e4f4	KM_Destroy: the same nine calls in order; callers KM_Cleanup, rt_msg_client_iconnect, rt_msg_client_free_connection_index as on S1	apache-proto-check-g39	2026-12-17		
0x4730f0	0x40e71c	KM_GenerateRSAKeyPairFromTable: InitializePRNG then RSAGenerateKeyPairFromTable, as S1 (56 against 60 bytes); slot after KM_GenerateRSAKeyPair; no caller on either side	apache-proto-check-g39	2026-12-17		
0x473128	0x40e758	KM_CreateRandomRCKey: InitializePRNG then randomMT, as S1 (88 against 84 bytes); slot after KM_GenerateRSAKeyPairFromTable; callers now rt_p2p	apache-proto-check-g39	2026-12-17		
0x473180	0x40e7ac	KM_Encrypt: S1's calls in order (GetKeyMaster, SHA, GetKeyChain, RCSaltyInitialize, RCEncrypt, RSAEncrypt) with key checks and a KM_GetSoftwareKeyPair fallback added; caller rt_msg_client_tcp_aggregate_msg on both	apache-proto-check-g39	2026-12-17		
0x473428	new	rt_crypt.c: KM_Encrypt variant taking the keys as arguments (no GetKeyMaster or GetKeyChain): SHA, RCSaltyInitialize, RCEncrypt, RSAEncrypt, KM_GetSoftwareKeyPair; no caller	apache-proto-check-g39	2026-12-17		
0x473680	0x40e9b0	KM_Decrypt: S1's 14 calls in order with key checks and a KM_GetSoftwareKeyPair fallback added; caller rt_msg_client_process_message on both	apache-proto-check-g39	2026-12-17		
0x473958	new	rt_crypt.c: KM_Decrypt variant taking the keys as arguments (RSADecrypt, RCSaltyInitialize, RCDecrypt, SHA, lintAddIP as KM_Decrypt); no caller	apache-proto-check-g39	2026-12-17		
0x473bf0	new	record ring buffer (no name; object between rt_crypt and rt_memory): creates a buffer (rt_memory_allocate, memset, initialise 0x4747a0)	apache-proto-check-g39	2026-12-17		
0x473c78	new	record ring buffer: destroys a buffer (validity test 0x474770, rt_memory_free, memset)	apache-proto-check-g39	2026-12-17		
0x473cd8	new	record ring buffer: empties a buffer (validity test, re-initialise 0x4747a0)	apache-proto-check-g39	2026-12-17		
0x473d20	new	record ring buffer: appends a record of n bytes (memcpy), growing the buffer through 0x4748c8 when short	apache-proto-check-g39	2026-12-17		
0x473ee8	new	record ring buffer: appends every record of one buffer to another (first 0x4743c0, append 0x473d20, next 0x474748); caller rt_udp 0x47d6d0	apache-proto-check-g39	2026-12-17		
0x474000	new	record ring buffer: removes a record, by its place (first, last or middle: 0x474998, 0x474a30, 0x474aa8)	apache-proto-check-g39	2026-12-17		
0x474128	new	record ring buffer: inserts or moves a record (memcpy, grow 0x4748c8, append 0x473d20, remove 0x474000)	apache-proto-check-g39	2026-12-17		
0x4743c0	new	record ring buffer: returns the first record	apache-proto-check-g39	2026-12-17		
0x474410	new	record ring buffer: returns the last record (follows the next links from the first)	apache-proto-check-g39	2026-12-17		
0x474470	new	record ring buffer: grows a buffer: creates a larger one, copies the records over, destroys the old; caller 0x4748c8	apache-proto-check-g39	2026-12-17		
0x4745c8	new	record ring buffer: resizes a buffer to a given capacity, the same copy as 0x474470; caller rt_udp 0x47a220	apache-proto-check-g39	2026-12-17		
0x474708	new	record ring buffer: payload pointer of a record (record + 8, or 0)	apache-proto-check-g39	2026-12-17		
0x474720	new	record ring buffer: first word of a record header (its size)	apache-proto-check-g39	2026-12-17		
0x474748	new	record ring buffer: second word of a record header (the next link)	apache-proto-check-g39	2026-12-17		
0x474770	new	record ring buffer: validity test of a buffer (storage, current record and size set)	apache-proto-check-g39	2026-12-17		
0x4747a0	new	record ring buffer: (re)initialises a buffer with an empty 8-byte head record	apache-proto-check-g39	2026-12-17		
0x4747f8	new	record ring buffer: bytes in use	apache-proto-check-g39	2026-12-17		
0x474820	new	record ring buffer: free bytes up to the end of the storage	apache-proto-check-g39	2026-12-17		
0x474870	new	record ring buffer: free bytes in all, with wrap-around	apache-proto-check-g39	2026-12-17		
0x4748c8	new	record ring buffer: makes room for n bytes (the three free-space queries, then grow 0x474470)	apache-proto-check-g39	2026-12-17		
0x474998	new	record ring buffer: removal case of 0x474000 (first record)	apache-proto-check-g39	2026-12-17		
0x474a30	new	record ring buffer: removal case of 0x474000 (last record)	apache-proto-check-g39	2026-12-17		
0x474aa8	new	record ring buffer: removal case of 0x474000 (a middle record, relinking its neighbours)	apache-proto-check-g39	2026-12-17		
0x474eb8	0x412ac0	rt_msg_get_byte: byte-identical (36 bytes); slot between rt_msg_set_byte and rt_msg_set_ubyte as on S1; twin of rt_msg_get_ubyte, told apart by the slot; no caller on either side	apache-proto-check-g39	2026-12-17		
0x474f50	0x412b58	rt_msg_get_2byte: byte-identical (56 bytes); slot between rt_msg_set_2byte and rt_msg_set_u2byte as on S1; twin of rt_msg_get_u2byte, told apart by the slot	apache-proto-check-g39	2026-12-17		
0x475118	0x412e28	seedMT: the same Mersenne-twister seeding loop (623 words, multiplier 69069, count at +0x9c4; 76 against 72 bytes); slot after rt_msg_get_u4byte; no caller now (reloadMT reseeds through setNewSeed)	apache-proto-check-g39	2026-12-17		
0x475168	0x412e70	seedMTUsingArray: caller setNewSeed_platform on both; the same twister state block	apache-proto-check-g39	2026-12-17		
0x4751d0	0x412ed4	reloadMT: the same reload (625 test, 227-step loop, 0x9908b0df) over the same state; caller randomMT on both; reseeds through setNewSeed(0x3579abcd) where S1 called seedMT(4357)	apache-proto-check-g39	2026-12-17		
0x475348	0x413050	randomMT: calls reloadMT (0x4751d0); callers lintRandomize, lintPickTablePrime, KM_CreateRandomRCKey, randomMTSetCharArray as on S1, plus DME 0x459170 and rt_udp 0x479f78	apache-proto-check-g39	2026-12-17		
0x4753d0	0x4130d8	randomMTSetCharArray: fills a buffer with n-1 random characters, one randomMT call each, and terminates it; now drawn from the 64-character table A-Za-z0-9+/ (S1: the printable range); slot after randomMT	apache-proto-check-g39	2026-12-17		
0x475460	0x413178	setNewSeed: calls setNewSeed_platform; callers InitializePRNG, lintRandomize, lintPickTablePrime as on S1 (plus NetInitialize and reloadMT)	apache-proto-check-g39	2026-12-17		
0x475480	0x413198	setNewSeed_platform: the same three calls in order (rt_time_platform_get_time_stamp, rt_time_platform_get_time_string, seedMTUsingArray); caller setNewSeed	apache-proto-check-g39	2026-12-17		
0x475518	0x413230	rt_mutex_create: calls rt_mutex_platform_create; caller rt_msg_client_startup on both (and the DME NetInitialize wrapper)	apache-proto-check-g39	2026-12-17		
0x475560	0x41327c	rt_mutex_destroy: calls rt_mutex_platform_destroy; caller rt_msg_client_shutdown on both (and DME wrappers)	apache-proto-check-g39	2026-12-17		
0x4757c8	new	rt_mutex: forwarder to the platform interrupt helper 0x475990 (DisableIntc 2 and 3); no caller; split from the tool's pair with a Medius response handler (shape only)	apache-proto-check-g39	2026-12-17		
0x4757e8	new	rt_mutex: second forwarder, also to 0x475990 (the enable helper 0x4759b8 is called by nothing); no caller; split from the tool's pair with a Medius response handler (shape only)	apache-proto-check-g39	2026-12-17		
0x4758c0	0x413598	rt_mutex_platform_lock_no_block: PollSema; caller rt_mutex_lock_no_block on both; slot between rt_mutex_platform_lock and rt_mutex_platform_unlock	apache-proto-check-g39	2026-12-17		
0x475990	new	rt_mutex_platform: DisableIntc(2) and DisableIntc(3) (vblank start and end), returns 0; callers 0x4757c8, 0x4757e8; split from the tool's pair with a Medius response handler	apache-proto-check-g39	2026-12-17		
0x4759b8	new	rt_mutex_platform: EnableIntc(2) and EnableIntc(3), returns 0; no caller; split from the tool's pair with a Medius response handler	apache-proto-check-g39	2026-12-17		
0x4759e0	new	rt_p2p.c: creates the peer-to-peer context: allocates it, creates the rt_udp endpoint 0x479fa8, sets up a key master (KM_Initialize, KM_Create), registers the message callback 0x476ce8; caller DME 0x45a4a8	apache-proto-check-g39	2026-12-17		
0x475c30	new	rt_p2p.c: destroys the context (KM_Destroy, KM_Cleanup, rt_udp destroy 0x47a130, rt_memory_free); caller the DME NetClose body	apache-proto-check-g39	2026-12-17		
0x475c98	new	rt_p2p.c: starts the UPnP port mapping through rt_udp 0x47a4c0; caller DME 0x45bca8	apache-proto-check-g39	2026-12-17		
0x475ce8	new	rt_p2p.c: tells whether a client slot is in use (client table at +0x64, 40-byte entries, count +0x68); callers DME 0x460ef8, 0x460fe8	apache-proto-check-g39	2026-12-17		
0x475d68	new	rt_p2p.c: copies a client's address record (rt_udp lookup 0x47a6e8, strncpy); callers DME 0x460ef8, 0x460fe8 and rt_p2p	apache-proto-check-g39	2026-12-17		
0x475e58	new	rt_p2p.c: local address query through rt_udp 0x47a680 (rt_comm_get_local_ip) and 0x47a620; callers DME 0x45a870, rt_p2p 0x4779f8	apache-proto-check-g39	2026-12-17		
0x475eb8	new	rt_p2p.c: finds the first client entry in state 4 or 7; callers DME 0x458090, 0x460268	apache-proto-check-g39	2026-12-17		
0x475f30	new	rt_p2p.c: buffer status of the UDP connections through rt_udp 0x47a380; caller the S2 counterpart of NetGetBufferStatus	apache-proto-check-g39	2026-12-17		
0x476198	new	rt_p2p.c: a second buffer-status query of the same shape as 0x475f30; no caller	apache-proto-check-g39	2026-12-17		
0x4763b0	new	rt_p2p.c: sets the send aggregation interval of the rt_udp endpoint (0x47a2c0); caller the S2 counterpart of NetSetSendAggregationInterval	apache-proto-check-g39	2026-12-17		
0x4763e0	new	rt_p2p.c: host setup: finds the host entry (0x4778a8) and sets its state to 7; caller the DME NetHostPeerToPeer body, where S1's called NetEnableUDP; split from NetEnableUDP (a Dme.c function; see the hints)	apache-proto-check-g39	2026-12-17		
0x476460	new	rt_p2p.c: joins a host: client lookup, key exchange (KM_SetPublicKey, KM_CreateRandomRCKey, KM_AddSymmetricKey), connects through rt_udp 0x47b510; caller DME 0x45bf60	apache-proto-check-g39	2026-12-17		
0x476678	new	rt_p2p.c: connects to a peer: the same key setup, connects through rt_udp 0x47a830; caller the DME UDP connect 0x45b488	apache-proto-check-g39	2026-12-17		
0x4768c8	new	rt_p2p.c: disconnects a client (rt_udp 0x47aa78, 0x47b4a8); callers the DME NetDisconnect body and 0x478528	apache-proto-check-g39	2026-12-17		
0x4769b8	new	rt_p2p.c: services the endpoint once (rt_udp 0x47b5e0); callers the DME NetDisconnect body and 0x45f420	apache-proto-check-g39	2026-12-17		
0x4769e8	new	rt_p2p.c: per-frame update: rt_udp update 0x47b700, then 0x477b30 and 0x478288; caller DME 0x45f420	apache-proto-check-g39	2026-12-17		
0x476a40	new	rt_p2p.c: sends a DME message to clients through 0x478430; caller DME 0x458ed8	apache-proto-check-g39	2026-12-17		
0x476b88	new	rt_p2p.c: sends a DME message through 0x478430; caller DME 0x45c188	apache-proto-check-g39	2026-12-17		
0x476c60	new	rt_p2p.c: sends a raw datagram to an address through rt_udp 0x47add8; callers DME 0x458ed8 and the S2 counterpart of NetSendMessageByUDPToIP	apache-proto-check-g39	2026-12-17		
0x476c98	new	rt_p2p.c: returns the client-table size (+0x68); no caller	apache-proto-check-g39	2026-12-17		
0x476cc0	new	rt_p2p.c: sets the client-table size (+0x68, at most 256); callers the DME NetHostPeerToPeer body and the UDP connect 0x45b488	apache-proto-check-g39	2026-12-17		
0x476ce8	new	rt_p2p.c: message callback: dispatches p2p message types 0 to 9 to ten handlers through a jump table; registered by 0x4759e0	apache-proto-check-g39	2026-12-17		
0x476dd0	new	rt_p2p.c: handler of p2p message type 0 (client lookup 0x477838, rt_udp 0x47aa78)	apache-proto-check-g39	2026-12-17		
0x476e60	new	rt_p2p.c: handler of p2p message type 1 (client lookup 0x477838, rt_udp 0x47aa78)	apache-proto-check-g39	2026-12-17		
0x476ee8	new	rt_p2p.c: handler of p2p message type 2: key exchange (KM_CreateRandomRCKey, KM_AddSymmetricKey), rt_udp 0x47b3a0 and 0x47b4a8, a timer	apache-proto-check-g39	2026-12-17		
0x4770c0	new	rt_p2p.c: empty handler of p2p message type 3 (jr ra); split from the tool's pair with a Medius request handler (shape only)	apache-proto-check-g39	2026-12-17		
0x4770c8	new	rt_p2p.c: handler of p2p message type 4 (client table, key message 0x4779f8, sends through 0x478430 and 0x4784f0)	apache-proto-check-g39	2026-12-17		
0x477470	new	rt_p2p.c: handler of p2p message type 5 (rt_udp 0x47a620)	apache-proto-check-g39	2026-12-17		
0x4774e0	new	rt_p2p.c: handler of p2p message type 6 (copies a client record with strncpy, then 0x478528)	apache-proto-check-g39	2026-12-17		
0x4776b8	new	rt_p2p.c: handler of p2p message type 7, forwards to 0x478528; split from the tool's pair with a Medius response handler (shape only)	apache-proto-check-g39	2026-12-17		
0x4776d8	new	rt_p2p.c: handler of p2p message type 8, forwards to 0x478528; split from the tool's pair with a Medius response handler (shape only)	apache-proto-check-g39	2026-12-17		
0x4776f8	new	rt_p2p.c: handler of p2p message type 9, forwards to 0x478528; split from the tool's pair with a Medius response handler (shape only)	apache-proto-check-g39	2026-12-17		
0x477718	new	rt_p2p.c: finds a client record by name (0x475d68, strncmp); caller 0x476460	apache-proto-check-g39	2026-12-17		
0x477838	new	rt_p2p.c: finds a client slot by id (ids at +4 and +8 of the 40-byte entries)	apache-proto-check-g39	2026-12-17		
0x4778a8	new	rt_p2p.c: finds the client entry in state 5, 6 or 7; many callers in rt_p2p	apache-proto-check-g39	2026-12-17		
0x477948	new	rt_p2p.c: initialises a client entry (memset); callers 0x476460, 0x476ee8	apache-proto-check-g39	2026-12-17		
0x4779f8	new	rt_p2p.c: builds a key message for a client (KM_GetLocalPublicKey, KM_GetPublicKey, the address through 0x475e58)	apache-proto-check-g39	2026-12-17		
0x477b30	new	rt_p2p.c: takes received messages from rt_udp (0x47af00) and processes connects (0x477db0); caller the update 0x4769e8	apache-proto-check-g39	2026-12-17		
0x477db0	new	rt_p2p.c: processes a client's connect message: keys (KM_CopyKeys, KM_DeleteKeys, KM_SetLocalClientID, KM_SetPublicKey, KM_CreateRandomRCKey, KM_AddSymmetricKey), connects through rt_udp 0x47a830 and 0x47b510	apache-proto-check-g39	2026-12-17		
0x478288	new	rt_p2p.c: per-client state step (jump table), sends through 0x478430; caller the update 0x4769e8	apache-proto-check-g39	2026-12-17		
0x478430	new	rt_p2p.c: sends a message to one client through rt_udp 0x47ab70	apache-proto-check-g39	2026-12-17		
0x4784f0	new	rt_p2p.c: small send helper over 0x478430; caller 0x4770c8	apache-proto-check-g39	2026-12-17		
0x478528	new	rt_p2p.c: removes a client (disconnect 0x4768c8, clears the entry, tells the others through 0x478758); callers the type 6 to 9 handlers	apache-proto-check-g39	2026-12-17		
0x4786b0	new	rt_p2p.c: moves the client table on after a removal (first entry in state 3 becomes 4, an entry in state 6 becomes 7: a host change, it seems); caller 0x478528	apache-proto-check-g39	2026-12-17		
0x478758	new	rt_p2p.c: sends a message to the other clients through 0x478430; caller 0x478528	apache-proto-check-g39	2026-12-17		
0x478878	new	rt_p2p.c: sets up the encrypted link to a client (KM_CreateRandomRCKey, KM_AddSymmetricKey, rt_udp 0x47b3a0, 0x47a6e8); caller 0x477db0	apache-proto-check-g39	2026-12-17		
0x478a78	new	message registry (no name; own data, linked between rt_p2p and rt_time): creates a class-by-id table of up to 256 by 256 entries (four rt_memory_allocate_init_zero blocks); caller the DME NetInitialize body	apache-proto-check-g39	2026-12-17		
0x478b88	new	message registry: frees the four tables; caller the DME NetClose body	apache-proto-check-g39	2026-12-17		
0x478c18	new	message registry: registers an entry for a (class, id) pair; callers the S2 counterpart of NetRegisterMessage and the Medius packet registration 0x49dc40	apache-proto-check-g39	2026-12-17		
0x478cc8	new	message registry: parses a received buffer and hands each message to its registered entry (lookup 0x478ec0, memcpy); caller DME 0x459cc0, at ParseMessageList's place	apache-proto-check-g39	2026-12-17		
0x478ec0	new	message registry: looks up the entry of a (class, id) pair; callers 0x478cc8 and DME 0x461c68	apache-proto-check-g39	2026-12-17		
0x478f48	new	message registry: clears the entries (memset); no caller	apache-proto-check-g39	2026-12-17		
0x478fd8	new	message registry: copies out the entries of one class; no caller	apache-proto-check-g39	2026-12-17		
0x479090	new	thread helper (no name; between the message registry and rt_time): counts the existing threads (ReferThreadStatus over ids 0 to 255); caller rt_msg_client 0x4866b0	apache-proto-check-g39	2026-12-17		
0x479118	new	thread helper: counts the threads in a given state (ReferThreadStatus over ids 0 to 255); caller rt_msg_client 0x4866b0	apache-proto-check-g39	2026-12-17		
0x479758	new	rt_time.c: forwarder to the new rt_time_platform date-and-time call 0x479b78; slot after rt_time_get_time_string_ptr; no caller	apache-proto-check-g39	2026-12-17		
0x4798d8	new	rt_time_platform: reads the real-time clock (sceCdReadClock, sceScfGetLocalTimefromRTC), decodes its BCD fields into a cached time with an rt_time_get_msecs stamp; callers rt_time_platform_get_time_string, 0x479b78	apache-proto-check-g39	2026-12-17		
0x479a08	0x408318	rt_time_platform_get_time_string: callers rt_time_get_time_string and setNewSeed_platform on both; "%02d:%02d:%02d" and sprintf; the clock reading moved into the new 0x4798d8	apache-proto-check-g39	2026-12-17		
0x479b78	new	rt_time_platform: fills a caller's date-and-time record from the cached clock plus the milliseconds elapsed since (carries seconds, minutes, hours); caller 0x479758	apache-proto-check-g39	2026-12-17		
0x479d58	new	rt_time_platform: tail call to rt_time_elapsed_secs; no caller	apache-proto-check-g39	2026-12-17		
0x479d70	new	rt_time_platform: tail call to rt_time_elapsed_msecs; no caller	apache-proto-check-g39	2026-12-17		
0x479f20	new	rt_udp.c: tests once whether the local key pair is set (KM_GetLocalPublicKey) and caches the answer; callers rt_udp 0x47a830, 0x47b3a0, 0x47c2e8, 0x47c718	apache-proto-check-g39	2026-12-17		
0x479f78	new	rt_udp.c: returns a non-zero random number (randomMT until non-zero); callers rt_udp 0x47a830, 0x47d0e0; split from the tool's pair with a Medius response handler (shape only)	apache-proto-check-g39	2026-12-17		
0x479f98	new	rt_udp.c: returns the version string "rt_udp version: 01.02.0041"; no caller; split from the tool's pair with a Medius request handler (shape only)	apache-proto-check-g39	2026-12-17		
0x479fa8	new	rt_udp.c: creates an endpoint (rt_memory_allocate_init_zero, a record ring buffer 0x473bf0, the socket 0x47e070; destroy 0x47a130 on failure); callers rt_p2p 0x4759e0, 0x454688	apache-proto-check-g39	2026-12-17		
0x47a130	new	rt_udp.c: destroys an endpoint (socket 0x47e308, ring buffer 0x473c78, rt_memory_free); callers rt_p2p 0x475c30, 0x454980	apache-proto-check-g39	2026-12-17		
0x47a220	new	rt_udp.c: resizes one of a connection's two record buffers (+28 or +52 of its 144-byte record) through 0x4745c8; no caller	apache-proto-check-g39	2026-12-17		
0x47a2c0	new	rt_udp.c: stores the send aggregation interval (+0x3c); caller rt_p2p 0x4763b0	apache-proto-check-g39	2026-12-17		
0x47a2d8	new	rt_udp.c: reads a value of one of a connection's two buffers (connected state 12 only); no caller	apache-proto-check-g39	2026-12-17		
0x47a358	new	rt_udp.c: reads the send aggregation interval (+0x3c); no caller	apache-proto-check-g39	2026-12-17		
0x47a380	new	rt_udp.c: buffer status of one connection; callers rt_p2p 0x475f30, 0x476198	apache-proto-check-g39	2026-12-17		
0x47a4c0	new	rt_udp.c: starts the UPnP port mapping (rt_upnp 0x47e550, 0x47e8c0, 0x47e800 with the callback 0x47e410); callers rt_p2p 0x475c98, 0x454af0	apache-proto-check-g39	2026-12-17		
0x47a620	new	rt_udp.c: address query through rt_upnp 0x47e770 and 0x47a680	apache-proto-check-g39	2026-12-17		
0x47a680	new	rt_udp.c: local IP address through rt_comm_get_local_ip	apache-proto-check-g39	2026-12-17		
0x47a6e8	new	rt_udp.c: finds a connection by address and copies its address text (strncpy)	apache-proto-check-g39	2026-12-17		
0x47a808	new	rt_udp.c: forwarder to rt_upnp 0x47e7d8; no caller	apache-proto-check-g39	2026-12-17		
0x47a830	new	rt_udp.c: opens a connection to a peer: address check (strcmp), record set-up (0x47bae0, ring buffer 0x473bf0), random id, key check 0x479f20 and the peer's RC key 0x4727c8, then 0x47cdb0	apache-proto-check-g39	2026-12-17		
0x47aa78	new	rt_udp.c: closes a connection (0x47bb88, 0x47bc68)	apache-proto-check-g39	2026-12-17		
0x47ab30	new	rt_udp.c: stores a value in a connection record (+0x8c); callers rt_p2p	apache-proto-check-g39	2026-12-17		
0x47ab70	new	rt_udp.c: queues a message to a connection and sends what is due (record queues, 0x47be48, 0x47c2e8); caller rt_p2p 0x478430	apache-proto-check-g39	2026-12-17		
0x47add8	new	rt_udp.c: sends a raw datagram (memset, memcpy, rt_comm_send_to); callers rt_p2p 0x476c60, 0x455728	apache-proto-check-g39	2026-12-17		
0x47af00	new	rt_udp.c: takes the next received message of a connection (record walk, memcpy); callers rt_p2p 0x477b30, 0x4558a0	apache-proto-check-g39	2026-12-17		
0x47b170	new	rt_udp.c: the same walk as 0x47af00 without a caller (a peek, it seems)	apache-proto-check-g39	2026-12-17		
0x47b380	new	rt_udp.c: stores a byte flag in the endpoint (+0x44); no caller	apache-proto-check-g39	2026-12-17		
0x47b3a0	new	rt_udp.c: re-keys a connection (0x479f20, the peer's RC key 0x4727c8, 0x47cdb0)	apache-proto-check-g39	2026-12-17		
0x47b4a8	new	rt_udp.c: a connection in state 7 goes to state 4 and a control packet is sent (0x47dc28); callers rt_p2p	apache-proto-check-g39	2026-12-17		
0x47b510	new	rt_udp.c: opens a connection through 0x47a830 and sets its queues; callers rt_p2p 0x476460, 0x477db0	apache-proto-check-g39	2026-12-17		
0x47b5e0	new	rt_udp.c: services the socket once: sends what is due (0x47c2e8), keep-alive by timer (rt_comm_send_to), receives (0x47c648)	apache-proto-check-g39	2026-12-17		
0x47b700	new	rt_udp.c: endpoint update: per-connection state step (jump table), rt_upnp update 0x47e858, service 0x47b5e0, timers; callers rt_p2p 0x4769e8, 0x4558a0	apache-proto-check-g39	2026-12-17		
0x47bae0	new	rt_udp.c: initialises a connection record (memset)	apache-proto-check-g39	2026-12-17		
0x47bb88	new	rt_udp.c: resets a connection's state (memset)	apache-proto-check-g39	2026-12-17		
0x47bc68	new	rt_udp.c: empties a connection's queues (ring-buffer calls)	apache-proto-check-g39	2026-12-17		
0x47be48	new	rt_udp.c: queues a message record (memcmp, memcpy, ring-buffer calls); caller 0x47ab70	apache-proto-check-g39	2026-12-17		
0x47bfa8	new	rt_udp.c: copies the first 12-byte header out of a queued record's payload	apache-proto-check-g39	2026-12-17		
0x47c028	new	rt_udp.c: writes the first 12-byte header of a queued record's payload; caller 0x47c2e8	apache-proto-check-g39	2026-12-17		
0x47c088	new	rt_udp.c: copies the second 12-byte header (payload +12) out of a queued record; many callers in rt_udp	apache-proto-check-g39	2026-12-17		
0x47c0e8	new	rt_udp.c: writes the second 12-byte header (payload +12) of a queued record	apache-proto-check-g39	2026-12-17		
0x47c148	new	rt_udp.c: reads the last word of a queued record longer than 24 bytes; caller 0x47c2e8	apache-proto-check-g39	2026-12-17		
0x47c1d8	new	rt_udp.c: accessor of a queued record's trailing fields (it seems); callers 0x47c2e8, 0x47cdb0	apache-proto-check-g39	2026-12-17		
0x47c250	new	rt_udp.c: accessor of a queued record's trailing fields (it seems); callers 0x47c2e8, 0x47cdb0	apache-proto-check-g39	2026-12-17		
0x47c2e8	new	rt_udp.c: sends a connection's due records: packs them, KM_Encrypt, KM_AddSymmetricKey, rt_comm_send_to, timers	apache-proto-check-g39	2026-12-17		
0x47c648	new	rt_udp.c: receives datagrams (rt_comm_receive_from) and hands each to 0x47c718	apache-proto-check-g39	2026-12-17		
0x47c718	new	rt_udp.c: processes a received datagram: header check 0x47dae0, KM_Decrypt, then per packet type 0x47cb80, 0x47cf78, 0x47d0e0, 0x47d320, 0x47d408, 0x47d470, 0x47d548, 0x47d6d0, 0x47d988	apache-proto-check-g39	2026-12-17		
0x47cb80	new	rt_udp.c: packet handler: key and connection checks (0x4728c8, KM_AddSymmetricKey, 0x4727c8), reply 0x47dc28	apache-proto-check-g39	2026-12-17		
0x47cdb0	new	rt_udp.c: sends a connection's handshake (record reads, 0x47bb88, 0x47bc68)	apache-proto-check-g39	2026-12-17		
0x47cf78	new	rt_udp.c: packet handler, replies through 0x47dc28 or closes through 0x47dd48	apache-proto-check-g39	2026-12-17		
0x47d0e0	new	rt_udp.c: packet handler for incoming connects (jump table; 0x47bae0, ring buffer 0x473bf0, random id 0x479f78)	apache-proto-check-g39	2026-12-17		
0x47d320	new	rt_udp.c: packet handler (acknowledgements 0x47dde0, close 0x47dd48, reply 0x47dc28)	apache-proto-check-g39	2026-12-17		
0x47d408	new	rt_udp.c: packet handler: resets a connection (state 1 unless 4) and empties its two record buffers (0x473cd8)	apache-proto-check-g39	2026-12-17		
0x47d470	new	rt_udp.c: packet handler: compares and stores a 16-byte value with a time stamp (memcmp, rt_time_get_time_stamp)	apache-proto-check-g39	2026-12-17		
0x47d548	new	rt_udp.c: packet handler: data with a time-out check (0x47df90), record queue	apache-proto-check-g39	2026-12-17		
0x47d6d0	new	rt_udp.c: packet handler: data, acknowledgements (0x47dde0), appends records (0x473d20, 0x473ee8)	apache-proto-check-g39	2026-12-17		
0x47d988	new	rt_udp.c: packet handler: copies records to the receive queue (strncpy, 0x474128, 0x473d20)	apache-proto-check-g39	2026-12-17		
0x47dae0	new	rt_udp.c: checks a received datagram's header and finds its connection (strncmp)	apache-proto-check-g39	2026-12-17		
0x47dc28	new	rt_udp.c: builds and sends a control packet (memset, rt_comm_send_to)	apache-proto-check-g39	2026-12-17		
0x47dcb0	new	rt_udp.c: builds and sends a control packet to a sender address (memset, rt_comm_send_to); caller 0x47c718	apache-proto-check-g39	2026-12-17		
0x47dd48	new	rt_udp.c: closes a connection on the far side's request (memset, 0x47bc68)	apache-proto-check-g39	2026-12-17		
0x47dde0	new	rt_udp.c: removes acknowledged records from a send queue (record walk)	apache-proto-check-g39	2026-12-17		
0x47df90	new	rt_udp.c: connection time-out test (rt_time_elapsed)	apache-proto-check-g39	2026-12-17		
0x47e070	new	rt_udp.c: opens the socket (rt_memory_allocate_init_zero, rt_comm_create, rt_comm_startup, 0x470120)	apache-proto-check-g39	2026-12-17		
0x47e308	new	rt_udp.c: closes the socket (rt_comm_destroy, rt_upnp 0x47e5f0, rt_memory_free)	apache-proto-check-g39	2026-12-17		
0x47e410	new	rt_udp.c: UPnP completion callback (address passed to rt_upnp 0x47e800 by 0x47a4c0): marks the endpoints done and calls their callbacks (+0x4c) with the result; last function before rt_upnp.c	apache-proto-check-g39	2026-12-17		
removed	0x412d20	rt_msg_util_assert: no "RT_MSG_UTIL ASSERT FAILED" string in S2 and no code between rt_msg_get_u4byte (0x4750b8) and seedMT (0x475118); outside the list's rows, slot in its range	apache-proto-check-g39	2026-12-17		
removed	0x406c78	rt_comm_platform_assert: no "RT_COMM ASSERT FAILED" string in S2 and no code between rt_comm_platform_display_state (0x4716d0) and IsNullRSAKey (0x4716e8); outside the list's rows, slot in its range	apache-proto-check-g39	2026-12-17		
```
