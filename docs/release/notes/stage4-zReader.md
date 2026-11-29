# Stage 4: gamez/zReader

Files: `src/gamez/zReader/zrdr_archive.cpp`, `zrdr_edit.cpp`, `zrdr_file.cpp`, `zrdr_main.cpp`.
Map rows: 94 exact, 8 deviating, 0 removed, 0 new (`notes/small-3.md`, section gamez/zReader).
Worker `socom-release-stage4-w2`, 2026-11-28.
Second agent: `socom-release-stage4-check-k4`, 2026-11-28: matches the release.

Method: both programs' instructions side by side (Ghidra, read-only), every callee and data
address mapped through `function-map.tsv` and `data-map.tsv`. All callees pair; the strings
`@960` (0x44ff38), `@1600` (0x450080), `@2305` (0x450090), `m_list__11CRdrArchive` (0x5056a0) and
`__vt__11CRdrArchive` (0x4720f8) are exact data pairs. Addresses without a tag are the
prototype's.

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x23f6f0 | 0x23bb80 | `CRdrArchive::AddArchive` | imm-only: `lw a0,0x90(s0)` -> `0xa0` (the archive's `m_filename`), `li a0,0xa4` -> `0xb4` (operator new's size), the rest data addresses that pair | source unchanged: both follow from `zar::CZAR`'s release layout (zArchive); mark |
| 0x23f840 | 0x23bcd0 | `CRdrArchive::RemoveArchive` | imm-only: `m_filename` at +0xa0 (was +0x90), data addresses that pair | source unchanged (zArchive's CZAR layout); mark |
| 0x240be0 | 0x23d070 | `zrdr_findIPNT2D` | a real is converted inline (`cvt.w.s`, 0x240c54 (release)) where the prototype calls `fptosi` (0x23d0f4); without the call the release saves one register instead of five; the tests and the loop are the same | compiler only; mark |
| 0x240fc0 | 0x23d470 | `zrdr_toINT` | the same `fptosi` -> `cvt.w.s` (0x24102c (release)); the release is a leaf without a frame | compiler only; mark |
| 0x2413e0 | 0x23d8c0 | `zrdr_findint` | the same `fptosi` (0x23d958) -> `cvt.w.s` (0x241468 (release)); fewer saved registers | compiler only; mark |
| 0x244480 | 0x240980 | `CRdrEditor::addrdrnode` | imm-only: the `_calloc` line tag `li a3,0x86` -> `0x8b` (134 -> 139); its file string pairs | the literal tag is 139 (the prototype's 134 in a comment); mark |
| 0x244720 | 0x240c20 | `CRdrEditor::pop` | imm-only: the two `_free` line tags 0x44 -> 0x49 and 0x52 -> 0x57 (68 -> 73, 82 -> 87); the `zrdr_local.h` 84 tags are unchanged | the literal tags are 73 and 87; mark |
| 0x244b70 | 0x241070 | `CRdrEditor::~CRdrEditor` | new at the start (0x244b8c..0x244bb0 (release)): `while (stack count (+0x44) != 0) pop();`, then the same stack and `~CRdrFile` destruction | the destructor pops until `m_stack` is empty; mark |

Sure: all eight; each diff is complete (every other instruction is equal modulo addresses and
register choice). The line tags: zrdr_edit.cpp is 5 lines longer above line 68 in the release;
guess: the destructor's new loop, which is above pop in the original file.

## Statics

- `_ctype_` (0x466cc0, 0x47f018 (release); data map `deviating`, `size-unconfirmed`, owner
  `zrdr_parse.cpp`, taken from a reader): newlib's character table (257 bytes, equal in both
  images; the release's "0..264" is the gap to the next row), read by the reader's tokenizer and
  by the C library. No release change and nothing in `src/` defines it: `srcmarks.py` reports it
  as provider data (source graph: provider, newlib), or as size-only without that cache, and asks
  for no mark. It is in no mark.
- No other static of the module is new, removed or deviating.

## Other modules

- zArchive: `zar::CZAR` must give `m_filename` the offset 0xa0 (was 0x90) and grow from 164 to
  180 bytes (`changed-layouts.tsv`, `zar::CZAR`); `CRdrArchive` adds no member, so AddArchive's
  `new CRdrArchive` and both functions' `m_filename` follow without a zReader change. Done with
  zArchive, 2026-11-28 (`notes/stage4-zArchive.md`).
- No exact pair of zReader needs a source change.

## Corrected on the way, not release changes

- None.

## Checks

- `python tools/release/srcmarks.py --check gamez/zReader`: ok; 8 deviating (2 source
  unchanged, 3 compiler only), 1 provider data row (`_ctype_`).
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain): `units zReader` 6 of 6, `headers zReader` 2 of 2; the
  whole `units` sweep 241 of 241 (run for the zIntersect header).

## Open points

- Not run in an emulator: the editor's destructor loop only acts when an editor is destroyed with
  arrays still open.
- Decision for the user: the line tags in the port's `_calloc`/`_free` calls are literals; they
  now carry the release's numbers (the prototype's in a comment).
