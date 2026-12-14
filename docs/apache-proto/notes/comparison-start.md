# Stage 2 opening: the first map, function starts, thresholds (2026-12-13)

State of the comparison before any module is checked. Nothing here is settled by a second
checker yet.

## The tool

`python tools/release/compare.py --lane apache-proto` writes `docs/apache-proto/function-map.tsv`
and `docs/apache-proto/COMPARISON.md`. The lane is described in `tools/release/lane.py`:

- The known side is the SOCOM 1 release. It has no symbols, so its functions are the rows of
  `docs/release/function-map.tsv`; a name is the symbol of the SOCOM 1 prototype function it was
  paired with, else the name approved in the release lane's review, else none.
- The tool keeps its words. In the map's columns, the report and the sheets, `release_*` is the
  SOCOM 2 prototype (the side under study) and `prototype_*` is the SOCOM 1 release (the known
  side). The report says so at its top.
- The release lane's own output is unchanged byte for byte, and its tests pass.

Not converted yet: the stage 3 steps (`names.py`, `starts.py`, `signatures.py` and the data
steps) still address the release lane only. `ghidra_bridge.py` can read `s2_proto.elf` and
refuses every write to it.

## First map

| class | functions | bytes |
|---|---|---|
| exact | 2,149 | 233,872 |
| deviating | 5,087 | 2,015,588 |
| unsure | 555 | 200,364 |
| new | 4,887 | 1,207,748 |
| removed (SOCOM 1 release functions without a partner) | 2,069 | 697,584 |

The deviating pairs by similarity: 268 at 0.90 and above, 1,114 from 0.70, 1,345 from 0.50,
1,330 from 0.30, 1,030 below 0.30. The 2,360 below 0.50 are held by structure alone, mostly a
call from a caller that is itself only a deviating pair (1,362), a virtual-table slot (310),
the only free place between two anchors (241) or position (216).

## Function starts against Ghidra

| | Functions |
|---|---|
| The tool's list | 12,678 |
| Ghidra (`s2_proto.elf`, the user's analysis) | 11,320 |
| In both | 11,310 |
| Only the tool | 1,368 (84,388 bytes) |
| Only Ghidra | 10 |

- The 1,368 are code Ghidra's analysis did not reach: 1,316 were found by the sweep between
  known functions (nothing calls them directly), the rest by a pointer table, a code reference,
  a data pointer or a call. The SOCOM 1 release had the same gap (8,772 against 9,846); the
  functions were created in Ghidra in stage 3, by `starts.py`. The same step is due here.
- The 10 that only Ghidra has lie in the data, between `0x506550` and `0x51a3a0`, outside the
  two code ranges the tool reads. Settled by the SDK check ([lib-sce.md](lib-sce.md)): none of
  them is a function of the image. Nine are code the kernel library copies into kernel memory,
  byte-identical to the blobs the release lane treats as data; `0x51a3a0` is a string that
  Ghidra took for the target of a computed call. (An earlier version of this note called
  `0x51a3a0` real; that was wrong.) The tool's list stands.
- The code ends at `0x4ff474`. The static initialisers (220 functions, 14 exact) sit apart at
  `0x5365d0` to `0x5531f4`, mixed with read-only data. The 58,656 bytes the report lists as
  unexplained there are data (strings, tables of code addresses), not missed code: no stack
  set-up and no return among them.

## Thresholds

The release lane's rule: a pair made by position or by a deviating caller is deviating from
0.50 and unsure from 0.30; a pair with independent evidence needs less. For this pair of
executables, on functions of 16 instructions or more:

- 87.8% of unrelated neighbours score below 0.50 (the release lane measured the same kind of
  figure and chose 0.50 on it), 6% reach 0.70;
- only 51.9% of the counterparts found by call structure reach 0.50: real partners are often
  far apart, because the code was reworked.

So the thresholds separate less well here than they did for two builds of one game. Proposal,
not applied: leave the pairing as it is, and treat **0.70** as the lane's line for carrying a
name over without a check (1,382 deviating pairs and the 2,149 exact ones); every pair below it
is a candidate that the module's checker confirms or drops before anything is carried over.
`RULES.md` leaves the line to be settled; this is the figure to settle.

Decided by the user the same day: 0.70, as a baseline whose accuracy the checks will show. The
tool flags the 3,705 deviating pairs under it `below-line`; each module's note reports how many
of them were right.

## Order of work

Libraries first, as the rules of the lane say: Sony's SDK (605 exact of 758), the C library,
then the middleware (the speech library is 124 exact and 520 deviating; the online library has
923 new functions; the push-to-talk library of SOCOM 1 pairs with nothing). Then the game's
modules, `zSeal` (947 deviating, 520 new) the largest. 1,584 new functions have no module yet.
