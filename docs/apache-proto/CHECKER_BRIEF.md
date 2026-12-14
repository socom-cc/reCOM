# Stage 2 checker brief (SOCOM 2 prototype lane)

Standing instructions for an agent that checks one list of this lane's comparison. Read
[the release lane's brief](../release/CHECKER_BRIEF.md) first: its method, its limits and the
shape of its note hold here. This file states only what differs. Read `RULES.md`, the top of
`COMPARISON.md` and `notes/comparison-start.md` of this folder too.

## The two sides and the words

- The side under study is the SOCOM 2 prototype, `support/s2_proto.elf`. The known side is the
  SOCOM 1 release, `support/SCUS_971.34`. Both are stripped.
- The tool keeps the release lane's words: in the lists, sheets and map, **release** is the
  SOCOM 2 prototype and **prototype** is the SOCOM 1 release. In your note write "SOCOM 2" and
  "SOCOM 1" (or give the address with its side) so that nobody has to translate.
- Every command takes `--lane apache-proto`:
  `python tools/release/compare.py --lane apache-proto --lists "<module>" --split <n>` and
  `... --sheet "<module>" --list <letter>`. Lists and sheets land under `build/apache-proto/`.
- The names on the SOCOM 1 side come from `docs/release/function-map.tsv` and
  `docs/release/approved-names.tsv`. For more about a SOCOM 1 function, read the release lane's
  notes and the source under `src/`; the SOCOM 1 prototype (`support/socom.elf`, with symbols)
  may be consulted where the release has no counterpart.

## What is different about the rows

- The game was reworked between the two executables, so far fewer pairs are equal, and the
  tool's pairs are less reliable than they were in the release lane. Do not start from its
  record there.
- **The line is 0.70.** A deviating pair below it is flagged `below-line` and is an uncertain
  row of your list: confirm it (same function, changed) or split it into a new and a removed
  row. It carries no name until you have. This line is a first baseline the user wants
  measured: your note must say how many `below-line` pairs you confirmed and how many were
  wrong, by band (below 0.30, 0.30 to 0.50, 0.50 to 0.70), and the same for the sampled pairs
  at 0.70 and above.
- A library may be a later version on the SOCOM 2 side (the I/O-processor image is 2.7.1
  against 2.5.0). A function that changed with the version is a deviating pair, not a new one.
- New functions are many. For a library, name a new function only where the library's public
  interface or a string makes the name plain; otherwise one line on what it does is enough.

## Limits

As in the release brief, with these programs: Ghidra is read-only, and a call names
`s2_proto.elf` (SOCOM 2 prototype), `SCUS_971.34` (SOCOM 1 release) or `socom.elf`. You write
one tracked file, your note under `docs/apache-proto/notes/`, and scratch only in the folder
you were given under `build/apache-proto/`. No commit, no sub-agents.

## The note

`docs/apache-proto/notes/<name the coordinator gave>.md`, in the release brief's shape, plus
the table of the line's accuracy described above. Settled rows go into a block the coordinator
can copy into `docs/apache-proto/settled-pairs.tsv`: release = SOCOM 2 address or `removed`,
prototype = SOCOM 1 address or `new`, basis, checker, date.
