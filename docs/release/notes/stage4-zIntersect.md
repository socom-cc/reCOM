# Stage 4: gamez/zIntersect

Files: `src/gamez/zIntersect/int_main.cpp`, `int_bbox.cpp`, `int_material.cpp`, `zintersect.h`.
Map rows: 53 exact, 10 deviating, 0 removed, 0 new (`notes/small-3.md`, section gamez/zIntersect).
Worker `socom-release-stage4-w2`, 2026-11-28.
Second agent: `socom-release-stage4-check-k4`, 2026-11-28: matches the release.

Method: both programs' instructions side by side (Ghidra, read-only), every callee and data
address mapped through `function-map.tsv` and `data-map.tsv` (the file string `@1552`
0x44f248, `__vt__Q23zdb3CDI` 0x471e50, `m_backface_mask__Q23zdb3CDI` 0x474e68 and the material
list pair exactly). Readers and writers of the two new bits were found by scanning every paired
and new function of both images for a load of the byte, half or word holding the bit followed by
an isolating shift or mask, and for a clearing mask stored back to it; hits on one side only are
listed below. Addresses without a tag are the prototype's.

This is the first module where a class layout changes: two flag bits, each taken from the lowest
bit of a reserved field, so no other member moves.

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x21fd80 | 0x21c310 | `IntersectStruct::GetMaterial` | after the material is read, `bne v0,zero` / `lw v0,-0x6e58(gp)` (0x21fda0..0x21fda8 (release)): material 0 becomes the new .sbss word 0x48d818 (release) | material 0 returns `CMaterialExArray::m_default_material`; mark |
| 0x21ff30 | 0x21c4b0 | `CDI::Free` | imm-only: the `_free` line tag 0x71 -> 0x72 (113 -> 114); its file string pairs | literal 114; mark |
| 0x21ffb0 | 0x21c530 | `CDI::Allocate` | imm-only: the `_malloc` line tag 0x64 -> 0x65 (100 -> 101) | literal 101; mark |
| 0x220080 | 0x21c600 | `CDI::CDI` | one more bit store: byte +0x1b `and -5; or 4` (0x220148..0x220154 (release)), after `m_inside` (+0x1a bit 7) and before `m_shadow` (+0x1b bits 0..1); with one more temporary the release saves s0 and s1 (frame 0x20) | `m_setinside = true` between `m_inside` and `m_shadow`; mark |
| 0x220190 | 0x21c6e0 | `DiIntersect::~DiIntersect` | imm-only: the `_free` line tag 0x35 -> 0x36 (53 -> 54) | literal 0x36; mark |
| 0x220200 | 0x21c750 | `DiIntersect::DiIntersect(int)` | two empty constructor loops before the body (0x220210..0x220258 (release), 12-byte steps over +0x04..+0x1c and +0x1c..+0x34); then the same body (the `_malloc` tag 41 unchanged) and a fourth flag store, byte +2 `and -9; or 0` (0x2202dc..0x2202e8 (release)) after the other three | `m_NodeExOnly = false` after the three flags; the loops are commented (see Layouts); mark |
| 0x221090 | 0x21d580 | `CDIBBox::GetIntersect` | the VU0 block loses its leading and trailing `qmtc2.i` and the two `vnop` after `vcallms`; the `qmtc2.i` after `vcallms` stays; branch layout around the result test only rescheduled | the inline asm as the release has it; mark |
| 0x221480 | 0x21d980 | `CDIPoly::GetIntersect` | both VU0 blocks: the same three interlocks and two `vnop` pairs dropped | the two inline asm blocks as the release has them; mark |
| 0x2215a0 | 0x21dac0 | `DiIntersect::LoadTipAndTail` | both `qmtc2.i` (0x21db4c, 0x21db9c) dropped; the stores to VU0 data memory and the `sync.l` (0x221674 (release)) stay | the leading asm deleted, the trailing one is `sync.l` alone; mark |
| 0x221fa0 | 0x21e4d0 | `CMaterialExArray::SetDefaultMaterial` | new `sw a0,-0x6e58(gp)` in the delay slot of the range test (0x221fc8 (release)): the index as given, before it is clamped to 0, goes to 0x48d818 (release); the rest pairs | `m_default_material = index;` first; mark |

Sure: all ten; each diff is complete (every other instruction is equal modulo addresses and
register choice). The line tags: `~DiIntersect`, `Allocate` and `Free` are each one line later
(53, 100, 113 -> 54, 101, 114), the `DiIntersect` constructor's `_malloc` tag 41 is unchanged.
The `CDI` constructor sits between lines 53 and 100, so its `m_setinside` store added no net line
there; the one added line is before line 53/54, which the `m_NodeExOnly` clear in the
`DiIntersect` constructor explains (guess: that is the line).

## Layouts

### `zdb::DiIntersect`: `m_NodeExOnly`, bit 3 of byte +2

`changed-layouts.tsv` (`changed-accepted`): the release constructor writes bit 3 of byte +2,
which the prototype type gives to `m_Unused` (uint:13). The constructor clears it (0). Its users,
all outside this module:

- read: `CGrid::NodeGetIntersectBatch` (0x212310 / 0x215cb0, zGrid, `grid_di.cpp`), in the
  proximity-sphere branch (`lbu 0x2; dsll32 0x1c; dsrl32 0x1f` at 0x216678 (release)): with the
  bit set a node is recorded only when its `m_nodeEx` (CNode +0x94) is not NULL;
- set (1): `PlacedExplosive::PreTick` (0x315420 / 0x32e440, zWeapon, `zwep_explosive.cpp`, store
  at 0x32e4b0 (release)) and `CZProjectile::PreTick` (0x319850 / 0x333540, `zwep_projectile.cpp`,
  store at 0x3338c0 (release)), each on its DI at +0x20 just before
  `CWorld::RegProximityDelayed` (0x231c80 (release));
- cleared (0): the constructor (0x2202e8 (release)), and `CZProjectileList::GetNextIndirectFireDI`
  (0x31a690 / 0x334a00, zWeapon, `zwep_projectilelist.cpp`, store at 0x334a6c (release)) and
  `CZProjectileList::GetNextDirectFireDI` (0x31a770 / 0x334b00, store at 0x334b6c (release)) on
  the DI they hand out; the prototype's two have no such store.

The full list (also the second agent's): read only at 0x216678; set at 0x32e4b0 and 0x3338c0;
cleared at 0x2202e8, 0x334a6c and 0x334b6c (all release). So the explosive's and the
projectile's proximity tests only collect nodes that have a CNodeEx (the hook with
`OnWeaponHit`), and a DI taken from the projectile list starts without the restriction. Header: `u32 m_NodeExOnly : 1` after `m_ProximityCharacters`,
`m_Unused : 12`; the name is a guess (flagged at the member).

### `zdb::CDI` (`DI_PARAMS`): `m_setinside`, bit 2 of byte +0x1b

`changed-layouts.tsv`: the release constructor sets bit 2 of byte +27 (+0x1b), which the type
gives to `m_reserved` (bits 2..7). The bitfields belong to `DI_PARAMS`, the base CDI reads from
the `params` key (28 bytes, unchanged), so the bit also comes from the level data. The
constructor sets it (1). Its one reader, outside this module:

- `CZSealBody::ApplyFall` (0x2abe70 (release), new, the user's name, row 158; owner `zSeal/seal_env.cpp`, called from
  `CZSealBody::PostCheckDIDown` 0x29eb00 / 0x2ac150): after the downward hit it copies the hit
  normal, then, when the hit DI has the bit (`lbu 0x1b; dsll32 0x1d; dsrl32 0x1f` at 0x2ac0f0
  (release)), copies that DI's `m_inside` (+0x1a bit 7) into bit 2 of the seal's byte +0xf88. In
  the prototype nothing but `IntersectStruct::IsInside` (the cameras) reads `m_inside`.

That is its only reader (0x2ac0f0 (release)); the only code that writes it is the `CDI`
constructor; it can also come from level data through `CDI::Read`.

Header: `u32 m_setinside : 1` after `m_shadow`, `m_reserved : 5`; the name is a guess (flagged
at the member). Other offsets of `DI_PARAMS` and `CDI` are unchanged.

### Not modelled: two CPnt3D arrays in `DiIntersect`?

The release constructor runs two empty constructor loops of two 12-byte elements over +0x04..+0x1c
and +0x1c..+0x34; the prototype's runs none. Both compilers emit such loops for CPnt3D arrays
(`CGrid::CGrid`, `CCamera::CCamera` in both images), never for single members, so in the release
`m_Tail`/`m_Tip` and `m_MTail`/`m_MTip` look like two `CPnt3D[2]` arrays (guess). The offsets are
the same and every user names the four members (zGrid, zNode, zCamera, zSeal, zWeapon), so the
header keeps them and says so in a comment. A decision for the coordinator.

## Statics

- `CMaterialExArray::m_default_material` (0x48d818 (release), data map `new`, .sbss right after
  `initCDIBBoxOnce`): declared in `zintersect.h` (a release mark at the member), defined in
  `int_material.cpp` under `/* release 0x48d818: new */`. The data map's owner_file
  (`int_main.cpp`) was taken from a reader (GetMaterial); the section order decides: in every
  section of both images the unit order is int_main -> int_bbox -> int_material (.rodata strings,
  the CDI / CDIBBox / CDIPoly tables, .bss `bbox_poly` then the material map and list), and in
  .sbss 0x48d818 follows int_bbox's `initCDIBBoxOnce` (0x48d814) and precedes zMath's
  `tableInit` (0x48d81c), so it is int_material's. That it is a static of this class, its name
  and its type (`int`, as SetDefaultMaterial's argument) are guesses.
- `initCDIBBoxOnce` (0x475bac, 0x48d814 (release), `deviating`, `size-unconfirmed`): one byte of
  uninitialised data, read and written by `CDIBBox::SetCDIBBox` (an exact pair); only its size is
  unconfirmed. `srcmarks.py` now calls it size-only (no release change), so it has no mark.

## Other modules

- zGrid (`grid_di.cpp`): `NodeGetIntersectBatch` must test `di->m_NodeExOnly` and skip a node
  without `m_nodeEx` (0x216678..0x216698 (release)). Done with zGrid, 2026-11-29
  (stage4-zGrid.md).
- zWeapon (`zwep_explosive.cpp`, `zwep_projectile.cpp`): `PlacedExplosive::PreTick` and
  `CZProjectile::PreTick` set `m_di->m_NodeExOnly = true` before `RegProximityDelayed`. Done with zWeapon,
  2026-12-03 (stage4-zWeapon.md).
- zWeapon (`zwep_projectilelist.cpp`): `CZProjectileList::GetNextIndirectFireDI` and
  `GetNextDirectFireDI` set `m_NodeExOnly = false` on the DI they return (0x334a6c, 0x334b6c
  (release)). Done with zWeapon, 2026-12-03 (stage4-zWeapon.md).
- zSeal (`seal_env.cpp`): the new 0x2abe70 (release) reads `m_poly->m_setinside` and
  `m_poly->m_inside`. Done with zSeal (2026-12-10): seal_env.cpp:ApplyFall.
- The exact pairs of this module need no change: `CDI::Read` still fetches 28 bytes, and
  `CMaterialEx::m_reserved` (SetDefaultMaterial's copy) is another class.

## Corrected on the way, not release changes

- `int_bbox.cpp`, the interlock kept after each `vcallms` (CDIPoly::GetIntersect twice,
  CDIBBox::GetIntersect): the word is 0x48a40001 in both executables (COP2 QMTC2, rt = 4, rd = 0,
  I = 1), so `qmtc2.i $a0, $vf0` (0x21d7c4, 0x21d7dc, 0x21d9f0, 0x21da3c ...; 0x2212e0, 0x2214e4,
  0x221520 (release)); the source wrote `$0`. Now `$a0`; the port's assembler takes it and the
  object holds 0x48a40001 three times.

## Checks

- `python tools/release/srcmarks.py --check gamez/zIntersect`: ok; 10 deviating (1 source
  unchanged), 1 data row named (0x48d818), 1 size-only (`initCDIBBoxOnce`).
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain): `units zIntersect` 3 of 3, `headers zIntersect` 1 of 1;
  `zintersect.h` changed, so the whole `units` sweep was run: 241 of 241.

## Open points

- Not run in an emulator: the VU0 blocks without the extra interlocks, and the projectile and
  explosive proximity tests (zGrid and zWeapon follow now).
