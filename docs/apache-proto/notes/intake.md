# Stage 1: intake of the SOCOM 2 prototype (2026-12-13)

Read-only facts about the executable, and a first scouting comparison with the SOCOM 1 release.
The disc's content arrived later the same day; its section is at the end.

## The executable

- `support/s2_proto.elf`: 4,559,408 bytes, SHA-256
  `2ef31ae1184dcf9d01f1b1fe000c9bdd39111c843018dec4e19e18ac45d0e34b`.
- ELF32, little-endian MIPS, executable. Entry `0x180008`. One loaded segment at `0x100000`:
  `0x459000` bytes in the file, `0x519200` in memory (the rest is zero-initialised data).
- Stripped: the symbol and string tables are empty, and the two content sections carry no
  names. There is no debug data.
- Build line in the data: `SOCOM 2 v0001 17:30:02 Aug 18 2003`. Other dates among the strings:
  `Jul  1 2003`, `Jul 28 2003`.
- It names its own boot file `cdrom0:\SCUS_973.68;1`; the string `SCUS-97275` is also present.
- The I/O-processor image it asks for is `RUN\IRX\IOPRP271.IMG` (SOCOM 1: `IOPRP250.IMG`).
- 90 strings end in `.cpp` (source file names kept by the build), 56 in `.rdr`, 45 in `.zar`,
  36 in `.irx`.
- Code starts at the entry point, `0x180008` (SOCOM 1 release: `0x140008`), and the last
  function found ends at `0x5531f4`. The main run of code ends at `0x4ff474`; the static
  initialisers sit apart, among read-only data, from `0x5365d0`.

## Ghidra

Program `s2_proto.elf`, project path `/s2_proto.elf`, language `r5900:LE:32:default`, image base
`00100000`, imported and analysed by the user: 11,320 functions. The comparison tool's own
discovery finds 12,678 (3,657,572 bytes of code). The difference is reconciled in
[comparison-start.md](comparison-start.md): 1,368 functions Ghidra's analysis did not reach, and
10 in the data that only Ghidra has.

## Scouting comparison with the SOCOM 1 release

A scratch run of the release lane's pairing (unchanged thresholds, no settled pairs, nothing
checked by a second agent) with `SCUS_971.34` as the known side:

| | Functions |
|---|---|
| SOCOM 1 release | 9,860 |
| SOCOM 2 prototype | 12,678 |
| Paired | 7,791 |
| ... equal once address operands are masked | 2,159 |
| ... similarity 0.90 and above | 281 |
| ... 0.70 to 0.90 | 1,134 |
| ... 0.50 to 0.70 | 1,394 |
| ... below 0.50 | 2,823 |
| SOCOM 2 functions without a partner | 4,887 (1,207,748 bytes of code) |
| SOCOM 1 functions without a partner | 2,069 |

What the run shows:

- The equal pairs are mostly library code: 606 of the 721 functions of Sony's SDK, 185 of the
  192 of the C library. The SDK is a later version all the same (the I/O-processor image
  differs), so the remaining library functions are not expected to be equal.
- The game's modules pair by structure (calls, virtual tables, registration), not by code:
  `zSeal` pairs 1,135 of 1,367 functions, 114 of them equal; `zAnim` 461 of 604, 92 equal;
  `zAI` 311 of 461, 31 equal.
- Some code has no counterpart at all: the 64 functions of the push-to-talk library pair with
  nothing, and the online library with 348 of 708.
- About a third of the target's code is new.

The pairs below 0.70 are candidates, not evidence. The tool's thresholds were set for two
builds of one game a few months apart; they have to be looked at again for this pair before
stage 2 uses them. For comparison, the SOCOM 1 prototype and release had 6,324 equal pairs.

## The disc

Handed over by the user on 2026-12-13 as a disc in a drive; its location is user-local and not
recorded.

- `SYSTEM.CNF`: `BOOT2 = cdrom0:\SCUS_973.68;1`, `VER = 1.00`, `VMODE = NTSC`.
- The disc's `SCUS_973.68` has the SHA-256 of `support/s2_proto.elf`: the executable under
  study is the one the disc boots.
- 146 files, 491 MB: 78 `.zed`, 37 `.zar` (161 MB, of which `RUN\SOUNDS\VAGSTORE.ZAR` is
  144 MB), 6 `.pss` movies (306 MB), 19 `.irx` modules, `IOPRP271.IMG`, 1 `.mps`. File dates run
  to 2003-08-18, the executable's build day.
- Top level: the executable, `ENDER` (1,146,880 bytes, the same size as on the SOCOM 1 disc),
  `SYSTEM.CNF` and the folder `RUN`. There is no `ntgui.elf`, no network configuration file and
  no `cnf` or `netgui` folder.
- `RUN` holds `COMMON`, `IRX`, `LOCALE`, `MOVIES`, `SOUNDS`, `SP`, `UI`, the archives
  `CZANIM.ZAR`, `EXTZANIM.ZAR`, `LDZANIM.ZAR`, `MOTION_P.ZAR`, `MPZANIM.ZAR`, `READERC.ZAR`,
  `SOUNDRDR.ZAR`, `UIZANIM.ZAR`, `ZWEAPON.ZAR`, and `LOADING.RAW` (1,146,880 bytes).

Differences from the SOCOM 1 release disc (674 files, 3.49 GB):

- **One mission.** `RUN\SP` holds only `M51`, with five movies under `RUN\MOVIES\M51` and the
  interface's per-mission art (`BF51`, `EQ51`, `LD51`, `MM51`). There is no `MP` folder, though
  `RUN\LOCALE\STATES\MP51LOC.ZAR` and `MPZANIM.ZAR` exist. Behaviour checks in stage 5 are
  limited to this mission and the menus.
- New at the top of `RUN`: `SOUNDRDR.ZAR`, `LOADING.RAW`; `MOTION.ZAR` is now `MOTION_P.ZAR`,
  and the mission has its own `MOTION_S.ZAR`. No `Icons` or `reco` folder.
- New folder `RUN\LOCALE\STATES` with seven `*LOC.ZAR` archives (localised text, by the names).
- `RUN\IRX`: 19 modules against 49. `IOPRP271.IMG` as the executable asks; `989SND.IRX`,
  `989DSTRM.IRX`, `LGAUD.IRX`, `HEADSETO.IRX`, `USBD.IRX`, `USBKB.IRX`, `DEV9.IRX`, `SMAP.IRX`,
  the memory-card and pad modules. No network stack modules beyond `DEV9` and `SMAP`.
- Not read yet: the archive format. The archives begin with a small header (a zero word, two
  counts, one more word, then `0x10`), not obviously the release's 100-byte `HEAD`; the
  archive module's stage-2 note settles it from the code.
