# Stage 4: gamez/zSave

Files: `src/gamez/zSave/zsav_manager.cpp`, `zsav_module.cpp`, `zsave.h`. Map rows: 13 exact,
3 deviating, 0 removed, 0 new (`notes/small-3.md`). Worker `socom-release-stage4-w1`, 2026-11-28;
second agent `socom-release-stage4-check-k4`, 2026-11-28: matches the release.

Method: both programs' instructions side by side (Ghidra, read-only), every callee and data
address mapped through `function-map.tsv` and `data-map.tsv` (the strings `@913`, `@914`,
`@915`, `@1058`, `@1059` pair exact; `g_KeyToilet` is 0x575938, 0x57e7a0 (release), loaded as
`lui 0x58; -0x1860`). Addresses without a tag are the prototype's. All three deviations are
zArchive's changes seen from their callers; nothing in this module changed by itself.

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x3fde30 | 0x3f71f0 | `CSaveManager::GetHeader` | `CZAR::Open` gets a fifth argument, 0 in `t1` (0x3fde88 (release)); the stack `CZAR` is 16 bytes larger (frame 0x100 -> 0x110, `m_bSecure` at +0xa1 -> +0xb1). Calls, constants (mode 1, 16, Fetch size 0x10c, `_free` line 239) and branches the same | a comment at the `Open` call; the argument waits for zArchive's `zar.h` |
| 0x3fdf30 | 0x3f72f0 | `CSaveManager::Load` | the same `Open` argument (0x3fdfe0 (release)) and `CZAR` size (frame 0x250 -> 0x260); the two key walks go over a `CKey`'s children as an array (count +4, data +8, a pointer step of 4) where the prototype walks a list (`list_imp` begin/end, `node->next`). Names (+0xc), `strcmp`, `strstr(".rdr")`, `CRdrFile::Load`, `RemoveExtension`, the two `UnSerialize` slots (+0x10, +0x14), the `m_AbortLoad` tests, the early version return and `_free` line 212 the same | a comment at the `Open` call; the walks follow `zar::CKey::iterator` once zArchive makes the children a vector |
| 0x3fe2f0 | 0x3f7710 | `CSaveManager::Save` | the same `Open` argument (0x3fe364 (release)) and `CZAR` size (frame 0x260 -> 0x270); deleting the header, list and toilet keys runs the destructor of the key's new child array (0x1d9a70 (release), a new function) where the prototype runs `list_imp<PCv>`'s (0x178dc0). The flow, the 0x1a / 16 open mode, header size 0x10c, `TestFlags` (+0x18) and `Serialize` (+0xc) slots and the toilet handling the same | a comment at the `Open` call |

Sure: all three; each diff is complete (every other instruction is equal modulo addresses and
the stack offsets the larger `CZAR` shifts).

## Statics

Two data rows are `deviating` only by the data map's size arithmetic (size-only rows): the same
bytes in both executables, so no source change and no mark.

- `@1199` (0x467ab0; 0x47dbf0 (release)): the `""` that Save uses for a NULL description. The
  same byte (0) on both sides; only the zeros after it differ in length (the next unit's data
  starts at 0x47dc08 (release)).
- `__vt__11CSaveModule` (0x4748d0; 0x48c370 (release), size unconfirmed): the same seven words
  on both sides, every slot paired exact (destructor 0x3fdc70, the two `UnSerialize` 0x3fdc20 /
  0x3fdc10, `TestFlags` 0x1f3ef0 (release)).

## Other modules must follow

- **gamez/zArchive** (`zar.h`): `CZAR::Open` gains a fifth parameter (`$t1`; a flag that also
  opens `<name>_tmp.<ext>`, see `notes/zArchive.md`); GetHeader, Load and Save pass false, and
  once it is declared the three calls here become `zar.Open(name, version, 1, 16, false)` and
  `zar.Open(name, version, 0x1a, 16, false)`. `zar::CZAR` grows by 16 bytes and `zar::CKey`'s
  children become a vector (`changed-layouts.tsv`); this module's source needs nothing for those
  beyond the header.

## Corrected on the way, not release changes

None.

## Exact pairs and callers

- No exact pair needs a source change.

## Checks

- `python tools/release/srcmarks.py --check gamez/zSave`: 3 deviating marked; it still asks for
  a mark naming the two size-only data rows until the checker treats such rows as size-only.
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain): `units zSave` 2 of 2.

## Open points

- The three `Open` calls pass the fifth argument (false) and the `Load` walks follow the
  vector: done with zArchive, 2026-11-28 (`notes/stage4-zArchive.md`).
