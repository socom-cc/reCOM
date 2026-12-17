# Stage 2: merge of the eleventh wave (2026-12-17)

The eleventh wave checked the network library area, SOCOM 2 0x450000-0x4b0000, which earlier waves
had deferred: 1,345 uncertain rows in seven address-ordered lists, with one shared file of the 229
SOCOM 1 library functions that had no partner. The lists were made by address, not by
`compare.py --lists`.

| Checker | List | Range | Note | What it holds |
|---|---|---|---|---|
| apache-proto-check-g37 | a | 0x450090-0x460b18 | `net-a.md` | game code (friends list, ignore list, LAN play), rt_audio `audio.c`, DME client bodies |
| apache-proto-check-g38 | b | 0x460b90-0x471108 | `net-b.md` | DME tail and handlers, DME lock wrappers, rt_audio, MD5, rt_circ_buf, rt_comm |
| apache-proto-check-g39 | c | 0x471448-0x47e410 | `net-c.md` | rt_comm_platform, rt_crypt, rt_msg utilities, Mersenne twister, rt_mutex, `rt_p2p.c`, thread helpers, rt_time, `rt_udp.c` |
| apache-proto-check-g40 | d | 0x47e540-0x48e908 | `net-d.md` | `rt_upnp.c`, packet buffer, `SHA1.c`, `StreamMedia.c`, `rt_msg_client.c`, `codec.c`, a GSM 06.10 codec |
| apache-proto-check-g41 | e | 0x48e9d0-0x49cb58 | `net-e.md` | GSM 06.10 short-term filter, library stubs, rt_lpc10 (libptt's LPC-10), a new rt_lpc codec, Medius requests and handlers |
| apache-proto-check-g42 | f | 0x49cb90-0x4a3fb8 | `net-f.md` | Medius packet handlers, `RegisterPackets`, message-ID helpers, the SaseEncVad voice encoder |
| apache-proto-check-g43 | g | 0x4a4220-0x4afc78 | `net-g.md` | SaseEncVad, a shared FFT library, the encoder's voice-activity detector, the SaseDec decoder |

Findings that cross the lists:

- **Medius packet handlers pair by registration order.** `RegisterPackets` (SOCOM 2 0x49dc40,
  SOCOM 1 0x3ca278) registers its first 161 messages in SOCOM 1's order with the same packet names;
  93 new messages follow. Lists e and f paired 152 handlers this way. Where the tool had put one of
  those SOCOM 1 handlers on another row, that row is now new (20 such rows in list d; lists a and b
  each split 14 wrong pairs with Medius stubs as well, see their notes for which).
- **The DME lock wrappers hid their bodies.** The tool had paired the wrappers; list a found the 40
  wrapped bodies as missed pairs.
- **libptt is gone except for its LPC-10 codec**, which lives on as rt_lpc10: 32 of its functions are
  removed, 4 are paired.
- **New libraries without a SOCOM 1 counterpart:** rt_audio, a GSM 06.10 codec, a second LPC codec,
  the SaseEncVad encoder and SaseDec decoder with their FFT library, UPnP.
- **The start of the area is game code**, not library (list a): it needs owner files and goes to the
  placement discussion.

## The merge

No SOCOM 2 or SOCOM 1 address ended in two rows. Five rows were given by two lists with the same
pair and are kept once (0x45bca8, 0x458788, removed 0x406c78 `rt_comm_platform_assert`, 0x481908,
0x481918). No checker listed a conflict with an earlier settled row.

One wording to read with care: `net-b.md`'s row for the wrapper 0x466430 says its body 0x458090
stands in `NetGetMyWorldID`'s slot. `NetGetMyWorldID` is 0x458118 (`net-a.md`); 0x458090 is new.
Both rows are settled that way; only the basis text of 0x466430 is loose.

## Left open

The first three points were closed the same day: see `stage2-cleanup.md`.

- Still unsure, no settled row: 0x4577a8 and 0x457908 (list a), 0x4829e8 (list d, perhaps
  `udp_get_public_address`).
- Eight more SOCOM 2 rows the map calls new have no settled row: 0x4398d0, 0x445de0, 0x44f4b0,
  0x44f640, 0x44fe40 (game and lobby code below the area) and 0x498df0, 0x498f50, 0x4990f8.
- 23 SOCOM 1 library functions remain without a partner and without a `removed` row (Medius account
  and join-order functions among them).
- 0x4907b0 / 0x4908f8: by their constants the decoder-state and encoder initialisers are the reverse
  of `lib-sound-rsa.md`'s guess (`net-e.md`, flagged `guess`).
- The libgsm names of list d, two handler names of list f, three rows of list a and the name "VAD"
  in list g are guesses, flagged or said so in the notes.
