# Stage 1: intake of the SOCOM 2 prototype (2026-12-13)

Read-only facts about the executable, and a first scouting comparison with the SOCOM 1 release.
The disc's content had not been handed over when this note was written; its section is open.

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
  function found ends at `0x5531f4`.

## Ghidra

Program `s2_proto.elf`, project path `/s2_proto.elf`, language `r5900:LE:32:default`, image base
`00100000`, imported and analysed by the user: 11,320 functions. The comparison tool's own
discovery finds 12,678 (3,657,572 bytes of code). The difference of 1,358 is not reconciled
yet; it is the first task of stage 2.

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

Open: its file list, `SYSTEM.CNF` and the differences from the SOCOM 1 disc's layout are added
when the user hands the content over.
