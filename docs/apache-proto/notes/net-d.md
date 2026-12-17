# Stage 2: network library area, list d (SOCOM 2 prototype lane, 2026-12-17)

List `net-d` of the eleventh wave: the 193 unsettled uncertain rows of SOCOM 2 `0x47e540..0x48e908`,
one of seven address-ordered lists of the network library area `0x450000..0x4b0000`. Classes as
listed: 22 deviating `below-line`, 23 unsure, 148 new; no removed row and no sampled row (the
shared list of 229 unpaired SOCOM 1 library functions was searched for partners of the new rows).
Pairing by `python tools/release/compare.py --lane apache-proto` at HEAD `d2c9d252`; checked by
`apache-proto-check-g40`, who did not write the tool. "SOCOM 2" is `s2_proto.elf` (the tool's
"release"), "SOCOM 1" is `SCUS_971.34` (the tool's "prototype"); S2 and S1 in the tables. Ghidra
was not needed: both images were read with the tools' decoder (scratch scripts in this checker's
folder under `build/apache-proto/`).

Evidence, in this order: version strings and the CVS `$Header` strings of each object (their order
in the read-only data follows the code); link order (the run of paired neighbours on both sides);
the ordered list of paired callees and the callers through the map, address loads and jump tables;
constants and the data each function touches; the body side by side where those did not decide.

## What the list covers

The read-only data holds, in this order: "rt_upnp version: 1.01.0007" and the `$Header` of
`rt_upnp/src/rt_upnp.c`; the headers of `rt_crypt/src/SHA1.c`, `SHA1.h`, `SHA1_platform.c` and
`.h` (the SHA1_platform code itself lies outside `.text`, 0x537ca0..0x539cc0); the header of
`dme_client/src/StreamMedia.c` and the rodata its functions use (0x539d88..0x539db0); the header of
`rt_msg_client.c`, "rt_msg_client version: 1.08.0201" and its jump table 0x539fc0; the header of
`rt_audio/src/codec.c` and its jump tables 0x53a160, 0x53a1e0. The code follows the same order.

| S2 range | object | evidence | rows of the list |
|---|---|---|---|
| `0x47e540..0x47eb74` | `rt_upnp.c` (new library rt_upnp 1.01.0007) | version string, `$Header`; created, driven and destroyed by rt_udp.c | 21 |
| `0x47eb78..0x47ef9c` | a packet buffer, no name | no string; between rt_upnp.c and SHA1.c; used by codec.c and rt_audio | 6 |
| `0x47efa0..0x47f35c` | `SHA1.c` (rt_crypt) | `$Header`; `SHAInit`'s constants; callers `SHA` | 4 |
| `0x47f360..0x4813e4` | `StreamMedia.c` (dme_client: the DME voice streams) | `$Header` and its rodata; behind seven DME lock wrappers; drives rt_audio | 40 |
| `0x4813e8..0x4818ac` | a message reassembly buffer, no name | no string; between StreamMedia.c and rt_msg_client.c; used by rt_audio | 5 |
| `0x4818b0..0x487914` | `rt_msg_client.c` (1.08.0201, S1 1.06.S026) | version string, `$Header`; S1's order 0x40ebf0..0x412a9c kept | 63 |
| `0x487918..0x489114` | `codec.c` (rt_audio), then three interrupt helpers without a string | `$Header`; the codec jump tables | 27 |
| `0x489118..0x48bd54` | libnet and libnetb (Sony) | exact pairs; the three new RPC wrappers were settled by `apache-proto-check-sce` | 0 |
| `0x48bd58..0x48e908..` | a GSM 06.10 full-rate codec (libgsm layout), no string | codec.c type 34: 33-byte frames of 160 samples; libgsm's call tree and constants | 27 |

The GSM code continues in list e (short-term filters, arithmetic helpers), followed by the LPC-10
codec ("rt_lpc10 version: 1.00.0002") and a third codec ("rt_lpc version: 1.00.0001", it seems).

## Checked rows

| S2 | S1 | tool | verdict | reason |
|---|---|---|---|---|
| 12 rows | `rt_msg_client_idisconnect`, `iupdate_all`, `isend_target`, `iset_send_aggregation_time`, `iset_default_connect_options`, `is_valid_connection`, `send_disconnect`, `store_msg_in_send_buf`, `process_connect_result`, `recv_circ_buf`, `is_wait_state`, `tcp_aggregate_msg` | deviating below-line, 0.113 to 0.680 | confirmed | an unbroken run in S1's order between exact pairs; S1's calls in S1's order, with additions (a pointer test 0x484a38, the UDP channel, the send moved into 0x487688) |
| 13 rows | `SHAUpdate`, `SHAFinal`, `rt_msg_client_iconnect`, `iget_buffer_status`, `update_connection`, `create_new_connection_index`, `free_connection_index`, `process_message`, `send_buffer`, `send_circ_buf`, `is_valid_outgoing_msg`, `map_reject_reason`, `map_fdisconnect_reason` | unsure, 0.094 to 0.496 | confirmed | same callers, S1's calls in order with additions; `update_connection` split its body into a send half 0x483f78 and a receive half 0x484218, in S1's order |
| 0x47e628 .. 0x47e668 (9), 0x47e8c0 | Medius request stubs 0x3cffd8 .. 0x3d01d0, 0x3d0208 | deviating 0.500 | **wrong**: new | rt_upnp.c functions that return 1 (0 for 0x47e8c0); S1's stubs return a message length and are loaded by `RegisterPackets`; their partners are in net-f's block |
| 0x47e800 | 0x3d01d8 `...AccountGetIDResponseHandler` | unsure 0.364 | **wrong**: new | rt_upnp.c: starts a request with a completion callback; caller rt_udp.c |
| 0x487e48 .. 0x487e60 (4), 0x488610 .. 0x488620 (3), 0x4888c8, 0x4890c8 | Medius request stubs 0x3d0240 .. 0x3d0430 | unsure 0.500 | **wrong**: new | codec.c accessors, the null codec's empty slots, a manager accessor, a dummy interrupt handler |
| 0x47efa0 | - | new | corrected to 0x413660 `SHAInit` | the same five initial words, tail call to `endianTest`; caller `SHA` |
| 0x47f338 | - | new | corrected to 0x416554 `endianTest` | the same byte-order test; the only callee of `SHAInit` on both sides |
| 0x481908, 0x481918 | - | new | corrected to 0x40ec48 `rt_msg_client_get_version_string_ptr`, 0x40ec58 `rt_msg_client_get_build_timestamp` | version string; build time; slot before `rt_msg_client_startup` (as net-b) |
| 0x481c50, 0x4821f0, 0x4828e0 | - | new | corrected to 0x40efa0 `rt_msg_client_enable_udp`, 0x40f440 `rt_msg_client_send_udp`, 0x40fa08 `rt_msg_client_udp_set_default_options` | S1's are 8-byte stubs returning 3; S2 implements them (below) |
| 0x484a60, 0x484c10, 0x484f38 | - | new | corrected to 0x410fb0 `rt_msg_client_store_pkey_msg_in_send_buf`, 0x411070 `rt_msg_client_store_connect_msg_in_send_buf`, 0x4113a8 `rt_msg_client_store_flush_msg_in_send_buf` | S1's calls in S1's order; slots; `store_connect` follows its code (below) |
| 0x4829e8 | - | new | still unsure | below |
| 137 rows | - | new | confirmed new | one line each in the block |

Sampled rows at 0.70 and above: the list holds none. All committed pairs of the range were
cross-checked instead (below); none outside the list is wrong.

## The line (0.70)

| similarity band | below-line pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 2 | 2 | 0 |
| 0.30 to 0.50 | 3 | 3 | 0 |
| 0.50 to 0.70 | 17 | 7 | 10 |

| sampled pairs, 0.70 and above | sampled | confirmed | wrong |
|---|---|---|---|
| 0.70 and above | 0 (the list holds none) | - | - |

The tool's 23 unsure rows (no `below-line` flag): below 0.30, 6 right and 0 wrong; 0.30 to 0.50, 7
right and 1 wrong (0x47e800, 0.364); 0.50 to 0.70, 0 right and 9 wrong. As in list c, the line
separates nothing here: every pair whose S1 side is in the same library is right whatever its
similarity (down to 0.094), and all 20 wrong pairs are S2 functions of 8 bytes (one of 84) paired
"by position" with S1's 8-byte Medius request stubs, at exactly 0.500 (0.364).

## Findings

- **rt_upnp is a new library** (1.01.0007). rt_udp.c creates its context (0x47e550, 96 bytes,
  with the local address), starts a request with a completion callback (0x47e800), polls it each
  frame (0x47e858: resend on timeout 0x47e8f8, receive and parse 0x47e978, which prints an address
  with "%u.%u.%u.%u") and reads the result (0x47e770). Nine 8-byte functions that return 1 sit
  after the destroy with no caller, and 0x47e8c0 returns 0 for rt_udp.c: the stubs the tool paired.
- **SHA1.c moved behind rt_upnp** and was optimised: S1's `endianTest` (unoptimised, 84 bytes) is
  40 bytes; `SHAUpdate` and `SHAFinal` lost a `memcpy` and a `memset`. The SHA1_platform code
  (`SHSTransform` 0x537ca0, `longReverse` 0x539c10, `SHAtoByte` 0x539c40) lies outside `.text`.
- **StreamMedia.c is the DME's voice-stream layer** (the "DME voice-channel code" of net-a and
  net-b). Four stream slots (table 0x5fa638, flag 0x5125b0, count 0x5125b2), opened on connect
  and host (0x47faf8: an rt_audio object, its codecs and channels, five callbacks), closed on
  disconnect; seven public calls behind the DME lock wrappers 0x467060 .. 0x467528, each a checked
  forwarder to an rt_audio public call; remote-client join and leave events from
  `RemoteClientConnects` and `RemoteClientDisconnectEvent`; a stream message of its own through
  `NetSendDmeMessage` and a new DME message handler. Default voice parameters: 16 and 8000 (bits
  and sample rate, it seems).
  Codec indices 0..4 map to the codec types 33, 63, 34, 36, 35 (0x480bb8, inverse 0x480c50).
- **codec.c** builds a 2592-byte codec object with a create call and four function slots by type: 34 GSM
  (0x48c0e8 ..; 160 samples to 33 bytes), 35 LPC-10 (0x4910b8 ..; 180 samples to 7 bytes), 36 a
  third codec (0x4954b0 ..; 160 samples to 8 bytes), 33 and 63 a null codec (0x4885f8 ..). A
  48-byte manager keeps an encoder, per-client decoders and packet buffers (0x47eb78: 64 slots of
  256 bytes by sequence number modulo 64).
- **The GSM codec** is libgsm's full-rate coder in structure: coder and decoder, pre- and
  post-processing, LPC analysis (autocorrelation, reflection coefficients, log-area ratios with
  libgsm's constants 22118, 31130, 26112, 11059), long-term prediction (lag 40..120) and the RPE
  functions, with libgsm's exact call tree. No string names any of it, so the libgsm names in the
  block are flagged `guess`.
- **rt_msg_client 1.08 implements the UDP calls that 1.06 left as stubs.** In S1 the public layer
  holds 8-byte stubs returning 3 (`enable_udp`, `send_udp`, `udp_*`). In S2 three of their slots
  hold lock wrappers over a second rt_comm channel that sends and receives datagrams
  (`sceBInetSendToU16`, `sceBInetRecvFromU16` below rt_comm): 0x481c50 opens it at `enable_udp`'s
  slot (with a new close 0x481bd8 before it), 0x4821f0 sends to an address at `send_udp`'s slot (the
  only function between `send_client_set` and `get_buffer_status` on both sides), 0x4828e0 clears a
  one-word options record at `udp_set_default_options`' slot (the only function between
  `set_default_connect_options` and `display_comm_state` on both sides). The DME agrees: S2's
  `NetPingIP` calls 0x4828e0, `NetMapMsgClientError`, 0x481c50, `NetMapMsgClientError`, the exact
  sequence of S1's `NetEnableUDP` (`udp_set_default_options`, `NetMapMsgClientError`, `enable_udp`,
  `NetMapMsgClientError`), and then sends through 0x4821f0. Their bodies 0x482c10, 0x482c58 sit
  after `rt_msg_client_ishutdown` and before `rt_msg_client_iconnect`, in the public layer's order.
  The other stubs are gone (`udp_get_buffer_status`, `udp_set_send_aggregation_time` and
  `udp_clear_target`: their DME callers call rt_p2p.c now) or open (0x4829e8 below).
- **The connect message was reorganised.** S1: `store_connect_msg_in_send_buf` allocates, builds,
  signs and copies, then `store_pending_connect_msg_in_send_buf` re-signs, stores and frees, and
  `update_connection` resends the pending message. S2: a new front 0x484ae0 (length, allocation,
  store, free) calls 0x484c10, which holds S1's build-and-sign in S1's order. By this lane's rule
  (a pair follows the code) 0x484c10 is `store_connect_msg_in_send_buf` and the front is new; no
  function keeps the pending message, so `store_pending_connect_msg_in_send_buf` is removed.
- **New message types** 19 and 24..30 (handlers 0x4863d0 .. 0x486998); type 29 answers with an
  integrity record built from MD5, SHA-1, thread counts, a count of installed interrupt handlers
  (0x488f28, after codec.c) and a timed loop.
- **Removed** (slot in this range, no code left): `rt_msg_client_IPStringToBinary` (the DME keeps
  its own `NetIpStringToBinary`) and the UDP stubs named above. In the block, marked as outside the
  list's rows.
- No row is data: every row is reached by a call, a jump table or a stored address, or is a whole
  function without a caller.

## New and removed

The block gives every new row one line with its object. Names are given only where a string or
the public interface makes them plain; the version getter 0x47e540 would be
`rt_upnp_get_version_string_ptr` by rt_comm's pattern and the GSM rows carry libgsm's names: all
flagged `guess`. The descriptions of the StreamMedia, codec and buffer rows are readings from
calls, constants and field offsets, not checked line by line.

Removed, outside the list's rows: `rt_msg_client_IPStringToBinary` 0x40edb0,
`rt_msg_client_udp_get_buffer_status` 0x40f518, `rt_msg_client_udp_set_send_aggregation_time`
0x40f970, `rt_msg_client_udp_clear_target` 0x40fa88, `rt_msg_client_udp_resolve_public_address`
0x40fa90, `rt_msg_client_udp_disable_heartbeat` 0x40faa0,
`rt_msg_client_store_pending_connect_msg_in_send_buf` 0x411240.

## Conflicts

None with `docs/apache-proto/settled-pairs.tsv` at HEAD `d2c9d252`: no S2 address of the block
and no S1 address of its pairs is settled there (the settled rows of the range, 0x489210 ..
0x48aac8, are libnet rows outside this list). Overlaps with the other notes of this wave agree:
net-b's block holds 0x481908 and 0x481918 with the same partners, and net-f's block pairs the 20 S1
Medius stubs this list frees; none of them is reused here.

## Still unsure

- **0x4829e8**: a lock wrapper of 0x483cf8 (`rt_msg_client_get_valid_connection`, then the address
  of a field of the connection's channel through rt_comm 0x4700c0), no caller. It is the only S2
  function where S1 has four UDP stubs (`udp_clear_target`, `udp_resolve_public_address`,
  `udp_get_public_address`, `udp_disable_heartbeat`, between `display_comm_state` and
  `ishutdown`). By what it returns it may be `udp_get_public_address` 0x40fa98; slot and name only,
  the S1 side has no code. The block removes the other three and leaves this pair open.

Open points: the store-connect reading above (by slot and call site the front 0x484ae0 would be
`store_connect_msg_in_send_buf` and 0x484c10 `store_pending_connect_msg_in_send_buf`; the block
follows the code instead); the object of the two buffers and of the interrupt helpers (no string).

## Hints for other checkers

- **List e** (0x48e9d0 ..): the GSM codec continues with libgsm's short-term filters, 0x48eca8
  (analysis, called by the coder 0x48bd58) and 0x48edc0 (synthesis, called by the decoder
  0x48bfb0), both calling 0x48e908; 0x48eef8 (called by the autocorrelation, the reflection
  coefficients and the LTP parameters, as libgsm's `gsm_norm`, a guess), 0x48ef08 and 0x48efe8
  (called by the LTP parameters; libgsm's arithmetic helpers, a guess). Then codec.c's other
  codecs: type 35 LPC-10 ("rt_lpc10 version: 1.00.0002") create 0x4910b8, destroy 0x4910e0, reset
  0x491108, encode 0x491148, decode 0x4912d8; type 36 create 0x4954b0, destroy 0x4954d8, reset
  0x495500, encode 0x495588, decode 0x495ba0 ("rt_lpc version: 1.00.0001" follows, it seems its
  object). Their addresses are stored by codec.c 0x487918.
- **Lists a and b**: the DME voice code 0x47f360 .. 0x4813d8 is `StreamMedia.c` (its `$Header`
  and rodata). Its public calls sit behind the lock wrappers 0x467060 (0x47f360), 0x467108
  (0x47f418), 0x4671b0 (0x47f4c0), 0x467268 (0x47f5d0), 0x467320 (0x47f728), 0x4673c8 (0x47f7b0),
  0x467528 (0x47f848). `NetPingIP` 0x45cda0 does what S1's `NetEnableUDP` did through the
  rt_msg_client UDP calls (above).
- **rt_audio**: the packet buffer 0x47eb78 .. 0x47ee48 and the reassembly buffer 0x4813e8 ..
  0x481718 are used only by rt_audio code (0x454308, 0x454410, 0x468798, 0x468a80, 0x46d6b0) and
  codec.c; they may belong to rt_audio's objects.
- **The 20 S1 Medius stubs** the tool paired here are paired in net-f's block (registration order
  of `RegisterPackets`); this note agrees and does not repeat them.
- `SHA1_platform.c`'s code lies in S2 at 0x537ca0 .. 0x539cc0, outside `.text` and outside the
  seven lists.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| deviating (below-line) | 22 | 12 | 10 (rt_upnp stubs paired with Medius request stubs) |
| unsure | 23 | 13 | 10 (rt_upnp, codec.c and an interrupt helper paired with Medius stubs) |
| new | 148 | 137 (1 still unsure) | 10 missed pairs (`SHAInit`, `endianTest`, `rt_msg_client_get_version_string_ptr`, `rt_msg_client_get_build_timestamp`, `rt_msg_client_enable_udp`, `rt_msg_client_send_udp`, `rt_msg_client_udp_set_default_options`, `rt_msg_client_store_pkey_msg_in_send_buf`, `rt_msg_client_store_connect_msg_in_send_buf`, `rt_msg_client_store_flush_msg_in_send_buf`) |

- Sample: none in the list.
- Cross-check: the 161 pairs of the map in `0x47e540..0x48e910` (45 of the list, the rest exact
  or deviating at 0.70 and above) compared by callers and ordered calls through the map; 106
  without a difference, 55 looked at; 20 pairs wrong (the 20 above, all in the list). The other 35
  are new callers (rt_msg_client's UDP channel, the DME bodies, rt_comm_platform2, the new libnet
  RPC wrappers), added calls (the pointer test 0x484a38, `rt_msg_client_startup`'s `memset`), a
  call moved (`rt_comm_send` into 0x487688), or `libnet_init`'s unbind replaced by a print.

What misled it:

1. **Tiny stubs of another library, again.** S1's 8-byte Medius request stubs (return a length)
   were paired by position with S2's 8-byte functions of rt_upnp and codec.c (return 1, 0, or a
   field). Only the registration order (net-f) or the caller decides.
2. **Unpaired callers.** The ten missed pairs call only paired functions or sit in S1's order
   between paired neighbours, but their callers are new or unpaired (the new connect front, the
   DME's `NetPingIP`) or there is no caller at all (the version getters).
3. **Stubs that became code.** Three S1 functions were 8-byte stubs; S2's are lock wrappers of
   real bodies. Nothing in the code compares; the slot and the DME's call sequence decide.
4. **A body split across functions.** `update_connection` and the connect message were cut into
   new pieces; the tool kept the pair with the larger remainder (`update_connection`) and found
   none for the others.

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1; owner
empty, library rows; flag `guess` on rows that carry a guessed name). The 25 confirmed below-line
and unsure pairs are listed so that their flag is lifted; then 10 corrected pairs (missed pairs),
157 new rows (137 confirmed new, 20 split from wrong pairs) and 7 removed rows outside the list's
rows. 0x4829e8 is not in the block (still unsure).

```tsv
0x47e540	new	rt_upnp.c: returns the pointer to "rt_upnp version: 1.01.0007" (by the pattern of rt_comm_get_version_string_ptr: rt_upnp_get_version_string_ptr, a guess); no caller	apache-proto-check-g40	2026-12-17		guess
0x47e550	new	rt_upnp.c: creates the UPnP context (96 bytes, rt_memory_allocate_init_zero, rt_comm_get_local_ip; freed again on failure); caller rt_udp.c 0x47a4c0	apache-proto-check-g40	2026-12-17		
0x47e5f0	new	rt_upnp.c: destroys the context (rt_memory_free); caller the rt_udp.c socket close 0x47e308	apache-proto-check-g40	2026-12-17		
0x47e628	new	rt_upnp.c: returns 1 (8 bytes), no caller and no stored address; was paired by position with the Medius size stub MediusUniqueCallbackConfirmClanTeamChallengeRequestHandler 0x3cffd8, which returns a message length and is loaded by RegisterPackets	apache-proto-check-g40	2026-12-17		
0x47e630	new	rt_upnp.c: returns 1 (8 bytes), no caller and no stored address; was paired by position with the Medius size stub MediusUniqueCallbackGetAllClanMessagesRequestHandler 0x3d0010, which returns a message length and is loaded by RegisterPackets	apache-proto-check-g40	2026-12-17		
0x47e638	new	rt_upnp.c: returns 1 (8 bytes), no caller and no stored address; was paired by position with the Medius size stub MediusUniqueCallbackGetClanTeamChallengeHistoryRequestHandler 0x3d0048, which returns a message length and is loaded by RegisterPackets	apache-proto-check-g40	2026-12-17		
0x47e640	new	rt_upnp.c: returns 1 (8 bytes), no caller and no stored address; was paired by position with the Medius size stub MediusUniqueCallbackGetMyIPRequestHandler 0x3d00b8, which returns a message length and is loaded by RegisterPackets	apache-proto-check-g40	2026-12-17		
0x47e648	new	rt_upnp.c: returns 1 (8 bytes), no caller and no stored address; was paired by position with the Medius size stub MediusUniqueCallbackVersionServerRequestHandler 0x3d00f0, which returns a message length and is loaded by RegisterPackets	apache-proto-check-g40	2026-12-17		
0x47e650	new	rt_upnp.c: returns 1 (8 bytes), no caller and no stored address; was paired by position with the Medius size stub MediusUniqueCallbackGetWorldSecurityLevelRequestHandler 0x3d0128, which returns a message length and is loaded by RegisterPackets	apache-proto-check-g40	2026-12-17		
0x47e658	new	rt_upnp.c: returns 1 (8 bytes), no caller and no stored address; was paired by position with the Medius size stub MediusUniqueCallbackBanPlayerRequestHandler 0x3d0160, which returns a message length and is loaded by RegisterPackets	apache-proto-check-g40	2026-12-17		
0x47e660	new	rt_upnp.c: returns 1 (8 bytes), no caller and no stored address; was paired by position with the Medius size stub MediusUniqueCallbackAccountDeleteRequestHandler 0x3d0198, which returns a message length and is loaded by RegisterPackets	apache-proto-check-g40	2026-12-17		
0x47e668	new	rt_upnp.c: returns 1 (8 bytes), no caller and no stored address; was paired by position with the Medius size stub MediusUniqueCallbackAccountGetIDRequestHandler 0x3d01d0, which returns a message length and is loaded by RegisterPackets	apache-proto-check-g40	2026-12-17		
0x47e670	new	rt_upnp.c: builds and sends a request datagram (memset, strncpy of the address, rt_comm_send_to, rt_time_get_time_stamp; state +0x50 set to 1); caller 0x47e800	apache-proto-check-g40	2026-12-17		
0x47e770	new	rt_upnp.c: copies out the address string (strncpy, 16 bytes) and the port; caller rt_udp.c 0x47a620	apache-proto-check-g40	2026-12-17		
0x47e7d8	new	rt_upnp.c: sets the flag +0x4c unless a request is pending (error 7; error 2 without a context); caller the rt_udp.c forwarder 0x47a808	apache-proto-check-g40	2026-12-17		
0x47e800	new	rt_upnp.c: starts a request: stores the callback and its argument (+0x58, +0x5c), then 0x47e670 with the completion 0x47e8c8; caller rt_udp.c 0x47a4c0; was paired by position with the Medius callback MediusUniqueCallbackAccountGetIDResponseHandler 0x3d01d8	apache-proto-check-g40	2026-12-17		
0x47e858	new	rt_upnp.c: per-frame update: by the state word +0x50 calls 0x47e8f8 or 0x47e978; caller the rt_udp.c update 0x47b700	apache-proto-check-g40	2026-12-17		
0x47e8c0	new	rt_upnp.c: returns 0 (8 bytes); caller rt_udp.c 0x47a4c0; was paired by position with the Medius size stub MediusUniqueCallbackGetLocationsRequestHandler 0x3d0208, which returns a message length and is loaded by RegisterPackets	apache-proto-check-g40	2026-12-17		
0x47e8c8	new	rt_upnp.c: the request completion: calls the stored callback (+0x58) with its argument (+0x5c); address loaded by 0x47e800	apache-proto-check-g40	2026-12-17		
0x47e8f8	new	rt_upnp.c: resends the request after a timeout (rt_time_elapsed, rt_comm_send_to, rt_time_get_time_stamp); caller 0x47e858	apache-proto-check-g40	2026-12-17		
0x47e978	new	rt_upnp.c: receives and parses the answers (rt_comm_receive_from, strncmp, sprintf "%u.%u.%u.%u", rt_time_*, rt_comm_send_to); caller 0x47e858	apache-proto-check-g40	2026-12-17		
0x47eb78	new	packet buffer, no name (between rt_upnp.c and SHA1.c, no string; used by rt_audio): creates it (16400 bytes: 64 slots of 256 bytes and a 16-byte head); caller codec.c 0x488d00	apache-proto-check-g40	2026-12-17		
0x47ebf8	new	packet buffer, no name (between rt_upnp.c and SHA1.c, no string; used by rt_audio): destroys it (rt_memory_free); caller codec.c 0x488688	apache-proto-check-g40	2026-12-17		
0x47ec20	new	packet buffer, no name (between rt_upnp.c and SHA1.c, no string; used by rt_audio): resets the head; caller codec.c 0x488d00	apache-proto-check-g40	2026-12-17		
0x47ec68	new	packet buffer, no name (between rt_upnp.c and SHA1.c, no string; used by rt_audio): stores a packet by its sequence number modulo 64 (at most 248 bytes, memcpy); caller rt_audio 0x468798	apache-proto-check-g40	2026-12-17		
0x47ee00	new	packet buffer, no name (between rt_upnp.c and SHA1.c, no string; used by rt_audio): sums the bytes queued; no caller	apache-proto-check-g40	2026-12-17		
0x47ee48	new	packet buffer, no name (between rt_upnp.c and SHA1.c, no string; used by rt_audio): takes the queued data out in sequence order (memcpy); caller rt_audio 0x454410	apache-proto-check-g40	2026-12-17		
0x47efa0	0x413660	SHAInit: copies the context template 0x512550 (0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0, the words S1 stores) and tail-calls endianTest; callers SHA as on S1, plus the new 0x471a20; the first function after SHA1.c starts, before SHAUpdate	apache-proto-check-g40	2026-12-17		
0x47f068	0x416080	SHAUpdate: S1's calls in S1's order (memcpy, longReverse, SHSTransform, memcpy), one memcpy fewer; caller SHA on both sides, plus the new 0x471a20	apache-proto-check-g40	2026-12-17		
0x47f210	0x416284	SHAFinal: S1's calls in S1's order (memset, longReverse, SHSTransform, memset, longReverse, SHSTransform, memset, SHAtoByte), one memset fewer; caller SHA on both sides, plus the new 0x471a20	apache-proto-check-g40	2026-12-17		
0x47f338	0x416554	endianTest: the same test (the halfword 0x5323 read back as a byte, stores 1 or 0); the only callee of SHAInit on both sides; S1's is unoptimised (84 bytes against 40)	apache-proto-check-g40	2026-12-17		
0x47f360	new	StreamMedia.c: voice-stream call behind the DME lock wrapper 0x467060: checks the stream (0x4805d0), forwards to rt_audio 0x46ecf8, maps the result (0x4813d8)	apache-proto-check-g40	2026-12-17		
0x47f418	new	StreamMedia.c: voice-stream call behind the DME lock wrapper 0x467108: checks the stream, forwards to rt_audio 0x46ed10	apache-proto-check-g40	2026-12-17		
0x47f4c0	new	StreamMedia.c: voice-stream call behind the DME lock wrapper 0x4671b0: checks the stream, forwards to rt_audio 0x46ed98 with the callback 0x480e88	apache-proto-check-g40	2026-12-17		
0x47f5d0	new	StreamMedia.c: voice-stream call behind the DME lock wrapper 0x467268: checks the stream, looks up the DME client (0x45fe78), forwards to rt_audio 0x46edb0 with the callback 0x480f18	apache-proto-check-g40	2026-12-17		
0x47f728	new	StreamMedia.c: voice-stream call behind the DME lock wrapper 0x467320: maps a codec index to its type (0x480bb8), forwards to rt_audio 0x46ed58	apache-proto-check-g40	2026-12-17		
0x47f7b0	new	StreamMedia.c: voice-stream call behind the DME lock wrapper 0x4673c8: checks the stream, forwards to rt_audio 0x46ed28	apache-proto-check-g40	2026-12-17		
0x47f848	new	StreamMedia.c: voice-stream call behind the DME lock wrapper 0x467528: checks the stream, forwards to rt_audio 0x46ece0	apache-proto-check-g40	2026-12-17		
0x47f928	new	StreamMedia.c: initialises the stream table (clears the four slots at 0x5fa638, sets the flag 0x5125b0, counts up 0x5125b2); caller the NetInitialize body 0x45a030	apache-proto-check-g40	2026-12-17		
0x47f988	new	StreamMedia.c: closes it (counts down 0x5125b2, clears the flag); caller the NetClose body 0x45fa48	apache-proto-check-g40	2026-12-17		
0x47f9d8	new	StreamMedia.c: fills a default voice parameter block (84 bytes; 16 and 8000, bits and sample rate it seems); callers the NetSetDefaultConnectParams and NetSetDefaultHostPeerToPeerParams bodies 0x45ae00, 0x45b918	apache-proto-check-g40	2026-12-17		
0x47fa70	new	StreamMedia.c: per-frame update of a stream (rt_audio 0x46ed40); caller the DME receive pump 0x45f420	apache-proto-check-g40	2026-12-17		
0x47faf8	new	StreamMedia.c: opens the voice session on connect: a stream entry (0x4802f8), the rt_audio object (0x46ebb8), codecs and channels (sprintf, rt_audio forwarders), the callbacks 0x480fd8 .. 0x4812a8; callers NetConnect_ClientServerTCP 0x45af70, NetConnect_PeerToPeerUDP 0x45b488, NetHostPeerToPeer 0x45b978	apache-proto-check-g40	2026-12-17		
0x480040	new	StreamMedia.c: closes the session (rt_audio 0x46ec38, 0x46ed70; frees the entry 0x480450); callers NetDisconnect 0x45f8a8, MyClientConnectsPeerToPeer 0x45a870, MsgClientConnectCallback 0x45aa60, 0x45b488, 0x45b978	apache-proto-check-g40	2026-12-17		
0x4800e8	new	StreamMedia.c: the local client joined: adds it to the rt_audio channels (0x46ec50, 0x46ec88, 0x46ec68); callers MyClientConnectsPeerToPeer 0x45a870, MsgClientConnectCallback 0x45aa60	apache-proto-check-g40	2026-12-17		
0x480258	new	StreamMedia.c: tells whether a voice stream is open for a DME index (0x460ba0, 0x480500); six DME callers	apache-proto-check-g40	2026-12-17		
0x4802f8	new	StreamMedia.c: allocates a stream entry and its client array (rt_memory_allocate_init_zero twice); caller 0x47faf8	apache-proto-check-g40	2026-12-17		
0x480450	new	StreamMedia.c: frees a stream entry (rt_memory_free twice); caller 0x480040	apache-proto-check-g40	2026-12-17		
0x480500	new	StreamMedia.c: gets a stream from the table 0x5fa638 by index (error 17 not initialised, 23 bad index)	apache-proto-check-g40	2026-12-17		
0x480588	new	StreamMedia.c: validates a stream record (byte +8 is 1, index below the count)	apache-proto-check-g40	2026-12-17		
0x4805d0	new	StreamMedia.c: lookup and validation of a stream (errors 17, 23, 41); 14 callers in this object	apache-proto-check-g40	2026-12-17		
0x480678	new	StreamMedia.c: finds the stream of an rt_audio object (+0xa4) over the four slots; called by the rt_audio callbacks 0x480e88 .. 0x4812a8	apache-proto-check-g40	2026-12-17		
0x480738	new	StreamMedia.c: returns a stream's rt_audio object (+0xa4); no caller	apache-proto-check-g40	2026-12-17		
0x480780	new	StreamMedia.c: gets a client record (8 bytes each, array at +0x204) of a stream by index	apache-proto-check-g40	2026-12-17		
0x480808	new	StreamMedia.c: formats two IP addresses (rt_audio 0x46eaf8) into a record (memset); callers 0x47faf8, 0x480a98	apache-proto-check-g40	2026-12-17		
0x480890	new	StreamMedia.c: a remote client connects: adds it to the channels and sends it a stream message (0x480dc8); caller RemoteClientConnects 0x458450	apache-proto-check-g40	2026-12-17		
0x4809b8	new	StreamMedia.c: a remote client disconnects (rt_audio 0x46ecc8); caller RemoteClientDisconnectEvent 0x459cf0	apache-proto-check-g40	2026-12-17		
0x480a98	new	StreamMedia.c: handles the new DME stream message (fills a record through 0x480808, rt_audio); caller the DME message handler 0x462f68	apache-proto-check-g40	2026-12-17		
0x480bb8	new	StreamMedia.c: maps a codec index 0..4 to the codec type 33, 63, 34, 36, 35 (jump table 0x539d90)	apache-proto-check-g40	2026-12-17		
0x480c50	new	StreamMedia.c: the inverse map, codec type 33..63 to index 0..4 (jump table 0x539db0)	apache-proto-check-g40	2026-12-17		
0x480ce0	new	StreamMedia.c: maps a mode 0 or 1 to 3 or 0 (error 23 otherwise)	apache-proto-check-g40	2026-12-17		
0x480d18	new	StreamMedia.c: helper of the callback 0x480f18 (validates the stream through 0x480588)	apache-proto-check-g40	2026-12-17		
0x480dc8	new	StreamMedia.c: sends a stream message to a client through NetSendDmeMessage (buffer 0x6188e8); callers 0x480890, 0x4812a8	apache-proto-check-g40	2026-12-17		
0x480e88	new	StreamMedia.c: rt_audio callback (finds its stream, 0x480678); passed by 0x47f4c0	apache-proto-check-g40	2026-12-17		
0x480f18	new	StreamMedia.c: rt_audio callback (0x480678, 0x480d18); passed by 0x47f5d0	apache-proto-check-g40	2026-12-17		
0x480fd8	new	StreamMedia.c: rt_audio callback: codec index to type (0x480bb8); registered by 0x47faf8	apache-proto-check-g40	2026-12-17		
0x481098	new	StreamMedia.c: rt_audio callback: codec type to index (0x480c50); registered by 0x47faf8	apache-proto-check-g40	2026-12-17		
0x481160	new	StreamMedia.c: rt_audio callback (0x480678); registered by 0x47faf8	apache-proto-check-g40	2026-12-17		
0x481210	new	StreamMedia.c: rt_audio callback (0x480678); registered by 0x47faf8	apache-proto-check-g40	2026-12-17		
0x4812a8	new	StreamMedia.c: rt_audio callback: a peer joins: its address (0x46eaf8), the channels, the stream message (0x480dc8); registered by 0x47faf8	apache-proto-check-g40	2026-12-17		
0x4813d8	new	StreamMedia.c: error filter (returns its second argument when the first is non-zero, else 0); eleven callers in this object	apache-proto-check-g40	2026-12-17		
0x4813e8	new	reassembly buffer, no name (between StreamMedia.c and rt_msg_client.c, no string; used by rt_audio): creates it (0x800c bytes: 64 slots of 512 bytes and a head); caller rt_audio 0x468a80	apache-proto-check-g40	2026-12-17		
0x481460	new	reassembly buffer, no name (between StreamMedia.c and rt_msg_client.c, no string; used by rt_audio): destroys it; caller rt_audio 0x46d6b0	apache-proto-check-g40	2026-12-17		
0x481488	new	reassembly buffer, no name (between StreamMedia.c and rt_msg_client.c, no string; used by rt_audio): stores a fragment by its 29-bit sequence (flags 0x40000000 first, 0x20000000 last; at most 504 bytes, memcpy); caller rt_audio 0x468a80	apache-proto-check-g40	2026-12-17		
0x481578	new	reassembly buffer, no name (between StreamMedia.c and rt_msg_client.c, no string; used by rt_audio): size of the next complete message; callers rt_audio 0x468a80 and 0x481718	apache-proto-check-g40	2026-12-17		
0x481718	new	reassembly buffer, no name (between StreamMedia.c and rt_msg_client.c, no string; used by rt_audio): copies out the next complete message (memcpy); caller rt_audio 0x454308	apache-proto-check-g40	2026-12-17		
0x481908	0x40ec48	rt_msg_client_get_version_string_ptr: returns the pointer to "rt_msg_client version: 1.08.0201" (S1 "1.06.S026"); slot before the build-time getter and rt_msg_client_startup; as net-b	apache-proto-check-g40	2026-12-17		
0x481918	0x40ec58	rt_msg_client_get_build_timestamp: parses the build time "Jul 28 2003 12:33:46" as S1's (strstr, atoi); slot after the version getter, before rt_msg_client_startup 0x481a70; the map's exact partner 0x46f730 is rt_comm_get_build_timestamp (net-b); as net-b	apache-proto-check-g40	2026-12-17		
0x481bd8	new	rt_msg_client.c: lock wrapper (rt_mutex_lock, 0x482c10, rt_mutex_unlock): closes the UDP channel (the counterpart of rt_msg_client_enable_udp 0x481c50, before it); caller DME 0x460740 (NetClose, NetPingIP)	apache-proto-check-g40	2026-12-17		
0x481c50	0x40efa0	rt_msg_client_enable_udp: S1's is an 8-byte stub returning 3, S2 implements it as a lock wrapper of 0x482c58, which opens a second rt_comm channel; slot between rt_msg_client_shutdown and rt_msg_client_connect (with the new 0x481bd8); NetPingIP 0x45cda0 calls 0x4828e0, NetMapMsgClientError, this, NetMapMsgClientError, the order of S1's NetEnableUDP (udp_set_default_options, NetMapMsgClientError, enable_udp, NetMapMsgClientError)	apache-proto-check-g40	2026-12-17		
0x481f28	new	rt_msg_client.c: lock wrapper of 0x4842f0 (receives on the UDP channel); caller DME 0x4603f8	apache-proto-check-g40	2026-12-17		
0x4821f0	0x40f440	rt_msg_client_send_udp: S1's is an 8-byte stub returning 3, S2 implements it as a lock wrapper of 0x4835d0 (sends to an address string on the UDP channel); the only function between rt_msg_client_send_client_set and rt_msg_client_get_buffer_status on both sides; S1 reached it through NetSendMessageByUDPToIP, S2's NetPingIP 0x45cda0 and DME 0x4603f8 call it directly	apache-proto-check-g40	2026-12-17		
0x482400	new	rt_msg_client.c: lock wrapper of 0x4838a8 (an address string through rt_comm 0x46ff58); caller NetRequestServersOnSubnet 0x45a5b0	apache-proto-check-g40	2026-12-17		
0x4828e0	0x40fa08	rt_msg_client_udp_set_default_options: S1's is an 8-byte stub returning 3, S2 implements it as a lock wrapper of 0x483ca8 (clears a one-word options record, error 2 without one); the only function between rt_msg_client_set_default_connect_options and rt_msg_client_display_comm_state on both sides; NetPingIP 0x45cda0 calls it before enable_udp, as S1's NetEnableUDP did	apache-proto-check-g40	2026-12-17		
0x482c10	new	rt_msg_client.c: closes the UDP channel (flag 0x5fa668, rt_comm_destroy; error 5); callers 0x481bd8 and the shutdown	apache-proto-check-g40	2026-12-17		
0x482c58	new	rt_msg_client.c: body of rt_msg_client_enable_udp: opens the UDP channel (rt_comm_create, rt_msg_client_map_comm_error; flag 0x5fa668); caller 0x481c50	apache-proto-check-g40	2026-12-17		
0x482cf8	0x40fc18	rt_msg_client_iconnect: S1's 16 calls in S1's order plus an allocation, memcpy, a second rt_comm_create and strncpy; ends with the store-pkey and connect-message calls at S1's places; in the run of S1-ordered pairs	apache-proto-check-g40	2026-12-17		
0x4831d0	0x40ff40	rt_msg_client_idisconnect: S1's calls and callers through the map; slot in the run of S1-ordered pairs	apache-proto-check-g40	2026-12-17		
0x4833f0	0x410118	rt_msg_client_iupdate_all: S1's calls in order plus the receive on the UDP channel 0x4842f0; slot	apache-proto-check-g40	2026-12-17		
0x4834c8	0x4101c8	rt_msg_client_isend_target: S1's calls and caller through the map; slot	apache-proto-check-g40	2026-12-17		
0x4835d0	new	rt_msg_client.c: body of rt_msg_client_send_udp: sends to an address string on the UDP channel (strlen, rt_comm 0x46fc08); caller 0x4821f0	apache-proto-check-g40	2026-12-17		
0x483680	0x4102e8	rt_msg_client_iget_buffer_status: rt_msg_client_get_valid_connection, rt_circ_buf_get_used as S1; slot	apache-proto-check-g40	2026-12-17		
0x4838a8	new	rt_msg_client.c: gets an address string through rt_comm 0x46ff58; caller 0x482400	apache-proto-check-g40	2026-12-17		
0x483b20	0x4106a8	rt_msg_client_iset_send_aggregation_time: S1's calls; slot	apache-proto-check-g40	2026-12-17		
0x483c30	0x410780	rt_msg_client_iset_default_connect_options: the memset of the options as S1; slot	apache-proto-check-g40	2026-12-17		
0x483ca8	new	rt_msg_client.c: body of rt_msg_client_udp_set_default_options: clears a one-word options record (error 2 without one); caller 0x4828e0	apache-proto-check-g40	2026-12-17		
0x483cf8	new	rt_msg_client.c: rt_msg_client_get_valid_connection, then the address of a channel field (rt_comm 0x4700c0); caller 0x4829e8	apache-proto-check-g40	2026-12-17		
0x483e28	0x4108f0	rt_msg_client_update_connection: rt_msg_client_is_valid_connection, then a send half (0x483f78) and a receive half (0x484218) holding S1's calls in S1's order; slot	apache-proto-check-g40	2026-12-17		
0x483f78	new	rt_msg_client.c: the send half of rt_msg_client_update_connection (rt_time_elapsed, store_msg_in_send_buf, rt_time_start, the new message 0x485000, the flush message 0x484f38, tcp_aggregate_msg, send_circ_buf, normalize, as S1's order); caller 0x483e28	apache-proto-check-g40	2026-12-17		
0x484218	new	rt_msg_client.c: the receive half of rt_msg_client_update_connection (recv_circ_buf, process_recv_buf); caller 0x483e28	apache-proto-check-g40	2026-12-17		
0x4842f0	new	rt_msg_client.c: receives on the UDP channel (rt_comm 0x46fe20); callers rt_msg_client_iupdate_all, 0x481f28	apache-proto-check-g40	2026-12-17		
0x4843c8	0x410b88	rt_msg_client_create_new_connection_index: S1's calls, four rt_circ_buf_create where S1 has two; slot	apache-proto-check-g40	2026-12-17		
0x484730	0x410db8	rt_msg_client_free_connection_index: S1's calls; slot	apache-proto-check-g40	2026-12-17		
0x4848a8	0x410e88	rt_msg_client_is_valid_connection: S1's callers through the map plus new ones; three of S1's callers now use the pointer test 0x484a38 instead; slot	apache-proto-check-g40	2026-12-17		
0x484a38	new	rt_msg_client.c: pointer test (1 unless the pointer is 0, -80 or -104); 17 callers	apache-proto-check-g40	2026-12-17		
0x484a60	0x410fb0	rt_msg_client_store_pkey_msg_in_send_buf: KM_GetLocalPublicKey, rt_msg_client_store_msg_in_send_buf as S1 (memcpy gone, the pointer test 0x484a38 added); caller rt_msg_client_iconnect at S1's place; slot after rt_msg_client_get_valid_connection	apache-proto-check-g40	2026-12-17		
0x484ae0	new	rt_msg_client.c: front of the connect message: length (0x484e70), allocation, build and signature (0x484c10), rt_msg_client_store_msg_in_send_buf, free; callers rt_msg_client_iconnect (where S1 called store_connect_msg_in_send_buf) and the handler 0x4863d0	apache-proto-check-g40	2026-12-17		
0x484c10	0x411070	rt_msg_client_store_connect_msg_in_send_buf: S1's build in S1's order (init check 0x5125bc, rt_msg_set_ubyte x3, rt_msg_set_u2byte, KM_GetSoftwareID, rt_msg_set_u4byte, KM_Encrypt through 0x4877d8, KM_GetSoftwareKeyPair, KM_DigiSign, memset, memcpy of the user data); allocation and store moved to the new front 0x484ae0; the pair follows the code	apache-proto-check-g40	2026-12-17		
0x484e70	new	rt_msg_client.c: connect-message length n + 73 (S1's constant; error 2 without an out pointer); callers 0x484ae0, 0x484c10	apache-proto-check-g40	2026-12-17		
0x484e90	new	rt_msg_client.c: stores the length 29; caller 0x485000	apache-proto-check-g40	2026-12-17		
0x484eb0	0x411338	rt_msg_client_send_disconnect: S1's calls; slot before store_flush	apache-proto-check-g40	2026-12-17		
0x484f38	0x4113a8	rt_msg_client_store_flush_msg_in_send_buf: rt_msg_set_u2byte, rt_msg_client_store_msg_in_send_buf as S1 (plus the pointer test); slot after send_disconnect; called by the update's send half 0x483f78 at S1's place	apache-proto-check-g40	2026-12-17		
0x485000	new	rt_msg_client.c: builds and stores a new unsigned connect-type message (0x487878, rt_msg_set_*, KM_GetSoftwareID, rt_time_start); callers the update's send half 0x483f78 and the handler 0x4864b8	apache-proto-check-g40	2026-12-17		
0x4851e0	0x411448	rt_msg_client_store_msg_in_send_buf: S1's calls, rt_msg_client_is_valid_connection replaced by the pointer test 0x484a38; slot	apache-proto-check-g40	2026-12-17		
0x485660	0x411830	rt_msg_client_process_message: S1's calls in S1's order plus the handlers of the new message types (jump table 0x539fc0, types 2..30); slot	apache-proto-check-g40	2026-12-17		
0x4859f0	0x411ab0	rt_msg_client_process_connect_result: S1's calls and global, plus the check 0x487830; slot	apache-proto-check-g40	2026-12-17		
0x485cd0	new	rt_msg_client.c: handler of message type 25 (state 6, answers through rt_msg_client_store_msg_in_send_buf); from process_message's jump table	apache-proto-check-g40	2026-12-17		
0x485ef8	new	rt_msg_client.c: handler of message type 26; from process_message's jump table	apache-proto-check-g40	2026-12-17		
0x4863d0	new	rt_msg_client.c: handler of message types 19 and 27 (KM_AddSymmetricKey, then the connect message 0x484ae0; S1 called KM_AddSymmetricKey inline)	apache-proto-check-g40	2026-12-17		
0x4864b8	new	rt_msg_client.c: handler of message type 24 (answers with 0x485000, rt_msg_client_change_state)	apache-proto-check-g40	2026-12-17		
0x4865d8	new	rt_msg_client.c: handler of message type 28; from process_message's jump table	apache-proto-check-g40	2026-12-17		
0x4866b0	new	rt_msg_client.c: handler of message type 29: an integrity answer (MD5 0x46d110/0x46d170, SHA, 0x471a20, the thread counts 0x479090/0x479118, the interrupt-handler count 0x488f28, the timed loop 0x4878c0)	apache-proto-check-g40	2026-12-17		
0x486998	new	rt_msg_client.c: handler of message type 30 (copies a block)	apache-proto-check-g40	2026-12-17		
0x486b68	0x412250	rt_msg_client_send_buffer: S1's calls with rt_comm_send moved into 0x487688; slot	apache-proto-check-g40	2026-12-17		
0x486c58	0x412358	rt_msg_client_send_circ_buf: S1's calls with rt_comm_send moved into 0x487688; slot	apache-proto-check-g40	2026-12-17		
0x486de8	0x412490	rt_msg_client_recv_circ_buf: S1's calls plus rt_comm_receive_from and strcmp; slot	apache-proto-check-g40	2026-12-17		
0x487000	0x4125f8	rt_msg_client_is_valid_outgoing_msg: caller rt_msg_client_store_msg_in_send_buf as S1; slot	apache-proto-check-g40	2026-12-17		
0x4870e0	0x4126a0	rt_msg_client_is_wait_state: caller as S1; slot	apache-proto-check-g40	2026-12-17		
0x487158	0x4126f8	rt_msg_client_map_reject_reason: caller rt_msg_client_process_connect_result as S1; table 0x53a070; slot	apache-proto-check-g40	2026-12-17		
0x487210	0x412770	rt_msg_client_map_fdisconnect_reason: caller rt_msg_client_process_disconnect_message as S1; table 0x53a090; slot	apache-proto-check-g40	2026-12-17		
0x487330	0x412868	rt_msg_client_tcp_aggregate_msg: S1's calls, the first KM_Encrypt now through 0x487790; S1's last function of the object, slot	apache-proto-check-g40	2026-12-17		
0x487598	new	rt_msg_client.c: walks a buffer of messages by their headers (rt_msg_client_get_header) and returns how much fits in 584 bytes; caller 0x487688	apache-proto-check-g40	2026-12-17		
0x487688	new	rt_msg_client.c: sends a buffer: rt_comm_send (at most 4096 bytes) or, on the UDP channel, rt_comm_send_to of what 0x487598 allows; callers send_buffer, send_circ_buf	apache-proto-check-g40	2026-12-17		
0x487790	new	rt_msg_client.c: KM_Encrypt wrapper returning the result through a pointer; caller rt_msg_client_tcp_aggregate_msg	apache-proto-check-g40	2026-12-17		
0x4877d8	new	rt_msg_client.c: sets a flag when encryption works; callers rt_msg_client_iconnect, 0x484c10	apache-proto-check-g40	2026-12-17		
0x487830	new	rt_msg_client.c: checks connect-result fields (index below 2, byte below 7) into a flag; callers rt_msg_client_process_connect_result, 0x485cd0	apache-proto-check-g40	2026-12-17		
0x487878	new	rt_msg_client.c: fills the three message bytes 1, 8, 0x81; callers 0x484c10, 0x485000	apache-proto-check-g40	2026-12-17		
0x4878c0	new	rt_msg_client.c: a timed nop loop; caller 0x4866b0	apache-proto-check-g40	2026-12-17		
0x487918	new	codec.c: creates a codec object (2592 bytes; type, encode or decode) and fills its function slots by type: 34 GSM (0x48c0e8 ..), 35 LPC-10 (0x4910b8 ..), 36 a third codec (0x4954b0 ..), 33 and 63 the null codec (0x4885f8 ..); jump tables 0x53a160, 0x53a1e0; callers 0x4888d0, 0x4889a0	apache-proto-check-g40	2026-12-17		
0x487db0	new	codec.c: frees a codec object (its destroy slot +0x24, rt_memory_free)	apache-proto-check-g40	2026-12-17		
0x487df0	new	codec.c: resets a codec object (its reset slot +0x20; clears +0x30, +0x34)	apache-proto-check-g40	2026-12-17		
0x487e48	new	codec.c: returns the codec type (+0); callers rt_audio 0x455a88, 0x4888d0, 0x4889a0; was paired by position with the Medius size stub MediusUniqueCallbackPickLocationRequestHandler 0x3d0240	apache-proto-check-g40	2026-12-17		
0x487e50	new	codec.c: returns the mode (+4); caller 0x488bd0; was paired by position with the Medius size stub MediusUniqueCallbackGetClanMemberListRequestHandler 0x3d0278	apache-proto-check-g40	2026-12-17		
0x487e58	new	codec.c: returns the coded frame size (+0xc, 33 for GSM); caller rt_audio 0x455c10; was paired by position with the Medius size stub MediusUniqueCallbackLadderPositionRequestHandler 0x3d02b0	apache-proto-check-g40	2026-12-17		
0x487e60	new	codec.c: returns the sample frame size (+8, 320 bytes for GSM); no caller; was paired by position with the Medius size stub MediusUniqueCallbackLadderListRequestHandler 0x3d02e8	apache-proto-check-g40	2026-12-17		
0x487e68	new	codec.c: encodes samples frame by frame through the codec (memcpy, memmove, rt_audio 0x4541c8, 0x4541f0, 0x454218); caller rt_audio 0x455c10	apache-proto-check-g40	2026-12-17		
0x4881e0	new	codec.c: decodes coded frames into samples (memcpy, memmove, rt_audio 0x4541c8, 0x4541f0, 0x454238); caller rt_audio 0x455a88	apache-proto-check-g40	2026-12-17		
0x4885f8	new	codec.c: null codec create (counts up 0x5125e0 and returns it); address loaded by 0x487918	apache-proto-check-g40	2026-12-17		
0x488610	new	codec.c: null codec destroy (empty); address loaded by 0x487918; was paired by position with the Medius size stub MediusUniqueCallbackChatToggleRequestHandler 0x3d0320	apache-proto-check-g40	2026-12-17		
0x488618	new	codec.c: null codec reset (empty); address loaded by 0x487918; was paired by position with the Medius size stub MediusUniqueCallbackTextFilterRequestHandler 0x3d0358	apache-proto-check-g40	2026-12-17		
0x488620	new	codec.c: null codec encode (returns 0); address loaded by 0x487918; was paired by position with the Medius size stub MediusUniqueCallbackGetTotalGamesRequestHandler 0x3d03c0	apache-proto-check-g40	2026-12-17		
0x488628	new	codec.c: null codec decode (returns 0, the same code as 0x488620); address loaded by 0x487918	apache-proto-check-g40	2026-12-17		
0x488630	new	codec.c: allocates the 48-byte codec manager (keeps both arguments); caller rt_audio 0x454688	apache-proto-check-g40	2026-12-17		
0x488688	new	codec.c: frees the manager with its codecs (0x487db0) and packet buffers (0x47ebf8); caller rt_audio 0x454980	apache-proto-check-g40	2026-12-17		
0x4888b8	new	codec.c: returns the manager word +4; caller rt_audio 0x469808	apache-proto-check-g40	2026-12-17		
0x4888c0	new	codec.c: returns the manager word +0x18; no caller	apache-proto-check-g40	2026-12-17		
0x4888c8	new	codec.c: returns the manager word +8; caller rt_audio 0x469808; was paired by position with the Medius size stub MediusUniqueCallbackGetTotalChannelsRequestHandler 0x3d03f8	apache-proto-check-g40	2026-12-17		
0x4888d0	new	codec.c: (re)creates the encoder when the codec type changes (0x487e48, 0x487db0, 0x487918, 0x487df0); caller rt_audio 0x455c10	apache-proto-check-g40	2026-12-17		
0x4889a0	new	codec.c: the same for a decoder; caller rt_audio 0x455a88	apache-proto-check-g40	2026-12-17		
0x488bd0	new	codec.c: removes an entry from the manager's list (uses 0x487e50); six rt_audio callers	apache-proto-check-g40	2026-12-17		
0x488d00	new	codec.c: allocates and sets up a packet buffer (0x47eb78, 0x47ec20); caller rt_audio 0x468798	apache-proto-check-g40	2026-12-17		
0x488e50	new	codec.c: unlinks and moves a list node; four rt_audio callers	apache-proto-check-g40	2026-12-17		
0x488f28	new	after codec.c, no string: counts the installed interrupt handlers: for causes 0..10, AddIntcHandler with the dummy 0x4890c8, then 0x4890d0 removes it and adds up the ids; caller the rt_msg_client.c integrity answer 0x4866b0	apache-proto-check-g40	2026-12-17		
0x4890c8	new	after codec.c, no string: the dummy interrupt handler (returns 0); address loaded by 0x488f28; was paired by position with the Medius size stub MediusUniqueCallbackGetLobbyPlayerNamesRequestHandler 0x3d0430	apache-proto-check-g40	2026-12-17		
0x4890d0	new	after codec.c, no string: RemoveIntcHandler and adds the id to the sum; caller 0x488f28	apache-proto-check-g40	2026-12-17		
0x48bd58	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): the frame coder: pre-processing 0x48dff0, LPC analysis 0x48dfa8, short-term analysis 0x48eca8, then per sub-frame the long-term predictor 0x48d410 and RPE encoding 0x48e7f8 (as libgsm's Gsm_Coder, a guess); caller 0x48c188	apache-proto-check-g40	2026-12-17		guess
0x48bf50	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): the decoder's post-processing (as libgsm's Postprocessing, a guess); caller 0x48bfb0	apache-proto-check-g40	2026-12-17		guess
0x48bfb0	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): the frame decoder: RPE decoding 0x48e8a0, long-term synthesis 0x48d490, short-term synthesis 0x48edc0, post-processing 0x48bf50 (as libgsm's Gsm_Decoder, a guess); caller 0x48c870	apache-proto-check-g40	2026-12-17		guess
0x48c0e8	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): creates the codec state (rt_memory_allocate_init_zero, reset 0x48c150); codec.c's create for type 34	apache-proto-check-g40	2026-12-17		
0x48c128	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): destroys the codec state (rt_memory_free); codec.c's destroy slot	apache-proto-check-g40	2026-12-17		
0x48c150	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): resets the codec state (memset); codec.c's reset slot	apache-proto-check-g40	2026-12-17		
0x48c188	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): encodes 160 samples into a 33-byte frame (the coder 0x48bd58, then the bit packing; as libgsm's gsm_encode, a guess); codec.c's encode slot	apache-proto-check-g40	2026-12-17		guess
0x48c870	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): decodes a 33-byte frame into 160 samples (the unpacking, then 0x48bfb0; as libgsm's gsm_decode, a guess); codec.c's decode slot	apache-proto-check-g40	2026-12-17		guess
0x48d0d8	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): long-term prediction: lag (40..120) and gain (calls 0x48eef8, 0x48ef08, 0x48efe8; as libgsm's Calculation_of_the_LTP_parameters, a guess); caller 0x48d410	apache-proto-check-g40	2026-12-17		guess
0x48d270	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): long-term analysis filtering by the gain (as libgsm's Long_term_analysis_filtering, a guess); caller 0x48d410	apache-proto-check-g40	2026-12-17		guess
0x48d410	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): the long-term predictor (0x48d0d8, 0x48d270; as libgsm's Gsm_Long_Term_Predictor, a guess); caller the coder 0x48bd58	apache-proto-check-g40	2026-12-17		guess
0x48d490	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): long-term synthesis filtering (as libgsm's Gsm_Long_Term_Synthesis_Filtering, a guess); caller the decoder 0x48bfb0	apache-proto-check-g40	2026-12-17		guess
0x48d540	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): autocorrelation of the 160 samples (calls 0x48eef8; as libgsm's Autocorrelation, a guess); caller 0x48dfa8	apache-proto-check-g40	2026-12-17		guess
0x48da98	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): reflection coefficients (calls 0x48eef8; as libgsm's Reflection_coefficients, a guess); caller 0x48dfa8	apache-proto-check-g40	2026-12-17		guess
0x48dcd8	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): reflection coefficients to log-area ratios (constants 22118, 31130, 26112, 11059; as libgsm's Transformation_to_Log_Area_Ratios, a guess); caller 0x48dfa8	apache-proto-check-g40	2026-12-17		guess
0x48dd68	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): quantisation and coding of the log-area ratios (as libgsm's Quantization_and_coding, a guess); caller 0x48dfa8	apache-proto-check-g40	2026-12-17		guess
0x48dfa8	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): LPC analysis (0x48d540, 0x48da98, 0x48dcd8, 0x48dd68; as libgsm's Gsm_LPC_Analysis, a guess); caller the coder 0x48bd58	apache-proto-check-g40	2026-12-17		guess
0x48dff0	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): pre-processing, offset compensation and pre-emphasis (as libgsm's Gsm_Preprocess, a guess); caller the coder 0x48bd58	apache-proto-check-g40	2026-12-17		guess
0x48e098	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): RPE weighting filter (as libgsm's Weighting_filter, a guess); caller 0x48e7f8	apache-proto-check-g40	2026-12-17		guess
0x48e1a0	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): RPE grid selection (as libgsm's RPE_grid_selection, a guess); caller 0x48e7f8	apache-proto-check-g40	2026-12-17		guess
0x48e4b0	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): RPE maximum to exponent and mantissa (as libgsm's APCM_quantization_xmaxc_to_exp_mant, a guess); callers 0x48e528, 0x48e8a0	apache-proto-check-g40	2026-12-17		guess
0x48e528	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): RPE APCM quantisation (calls 0x48e4b0; as libgsm's APCM_quantization, a guess); caller 0x48e7f8	apache-proto-check-g40	2026-12-17		guess
0x48e6c0	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): RPE APCM inverse quantisation (as libgsm's APCM_inverse_quantization, a guess); callers 0x48e7f8, 0x48e8a0	apache-proto-check-g40	2026-12-17		guess
0x48e750	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): RPE grid positioning (as libgsm's RPE_grid_positioning, a guess); callers 0x48e7f8, 0x48e8a0	apache-proto-check-g40	2026-12-17		guess
0x48e7f8	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): RPE encoding (0x48e098, 0x48e1a0, 0x48e528, 0x48e6c0, 0x48e750; as libgsm's Gsm_RPE_Encoding, a guess); caller the coder 0x48bd58	apache-proto-check-g40	2026-12-17		guess
0x48e8a0	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): RPE decoding (0x48e4b0, 0x48e6c0, 0x48e750; as libgsm's Gsm_RPE_Decoding, a guess); caller the decoder 0x48bfb0	apache-proto-check-g40	2026-12-17		guess
0x48e908	new	GSM 06.10 codec (no string; after libnetb, before the LPC-10 codec; codec.c type 34): decodes the coded log-area ratios (tables from 0x5125f0; as libgsm's Decoding_of_the_coded_Log_Area_Ratios, a guess); callers the short-term filters 0x48eca8, 0x48edc0	apache-proto-check-g40	2026-12-17		guess
removed	0x40edb0	rt_msg_client_IPStringToBinary: outside the list's rows; no function between the build-time getter 0x481918 and rt_msg_client_startup 0x481a70 (its S1 slot); no S1 caller; the DME keeps its own NetIpStringToBinary (0x458218, net-a)	apache-proto-check-g40	2026-12-17		
removed	0x40f518	rt_msg_client_udp_get_buffer_status: outside the list's rows; 8-byte stub returning 3 on S1; no function between rt_msg_client_get_buffer_status and rt_msg_client_get_local_ip in S2; its caller NetGetBufferStatus (S2 0x457dd8) calls rt_p2p.c 0x475f30 instead	apache-proto-check-g40	2026-12-17		
removed	0x40f970	rt_msg_client_udp_set_send_aggregation_time: outside the list's rows; 8-byte stub returning 3 on S1; no function between rt_msg_client_set_server_send_aggregation_time and rt_msg_client_set_default_connect_options in S2; its caller NetSetSendAggregationInterval (S2 0x457ec8) calls rt_p2p.c 0x4763b0 instead	apache-proto-check-g40	2026-12-17		
removed	0x40fa88	rt_msg_client_udp_clear_target: outside the list's rows; 8-byte stub returning 3 on S1; its caller NetDisconnect (S2 0x45f8a8) calls rt_p2p.c 0x4768c8, 0x4769b8 instead; the only S2 function at its slot, 0x4829e8, has no caller	apache-proto-check-g40	2026-12-17		
removed	0x40fa90	rt_msg_client_udp_resolve_public_address: outside the list's rows; 8-byte stub returning 3 on S1, no caller; the only S2 function at the slot of the four udp stubs, 0x4829e8, returns an address and is left for udp_get_public_address (still unsure)	apache-proto-check-g40	2026-12-17		
removed	0x40faa0	rt_msg_client_udp_disable_heartbeat: outside the list's rows; 8-byte stub returning 3 on S1, no caller; nothing in S2 at its slot but 0x4829e8 (see udp_resolve_public_address)	apache-proto-check-g40	2026-12-17		
removed	0x411240	rt_msg_client_store_pending_connect_msg_in_send_buf: outside the list's rows; S1 kept the signed connect message pending and rt_msg_client_update_connection resent it first; S2's update no longer does; its signing is in 0x484c10, its store and free in 0x484ae0 (a reading)	apache-proto-check-g40	2026-12-17		
```
