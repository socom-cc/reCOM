# Stage 4: gamez/zGrid

Files: `src/gamez/zGrid/grid_cell.cpp`, `grid_clutter.cpp`, `grid_clutter.h`, `grid_di.cpp`,
`grid_main.cpp`, `zgrid.h`. Map rows: 30 deviating, 2 new, 47 exact (`notes/small-2.md`, section
gamez/zGrid). Worker `socom-release-stage4-w14`, 2026-11-29.

Second agent: `socom-release-stage4-check-k15`, 2026-11-29: matches the release.

Method: objdump listings of both executables side by side (`build/release/stage4-check-k8/`),
calls and data mapped through the function and data maps, a register-blind diff per row; the
CCell vtable read from both images. Addresses without a tag are the prototype's.

## Layouts

`zdb::CCell` (constructor 0x21b030, destructor 0x21ad80 (release)):

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +204 | +204 | `m_clutterList` (now the clutter whose model has no DI) | CCell::AddClutter 0x21ad30 (release) |
| - | +224 | `m_clutterListDI` (new; the clutter whose model has DI; guess: the name) | constructed 0x21b084, freed and destroyed 0x21add4 / 0x21ae3c, added 0x21ad20 (release) |
| +224 | +244 | `m_dyntexlist` (moved) | ~CCell 0x21addc..0x21ae18 (release) |
| size 256 | size 272 | | `new 272` in CGrid::Create 0x2191c0 (release) |

`zdb::CGrid`: unchanged. The statics `m_BBoxHitNodes`, `m_BBoxIntersectNodeCnt`, `m_doAltitude`,
`m_doBBoxIntersectNodes`, `m_doIntersect` are gone (declarations deleted in `zgrid.h`).
`zdb::CClutter` / `CClutterAnimManager`: unchanged; both hold `CMatrix` members, 16-aligned in the
port since e3c8dae3, and `Rotation()` / `AnimRotation()` take rows of that 16-aligned matrix; no
change needed. In the port GCC's CCell layout differs from the executables' anyway (vtable
pointer first, the vectors' sizes); not imitated.

## Deviating

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x214c10 | 0x211070 | `CGrid::NodeGetAltitude` | no NULL test; the node's matrix tested for the identity and stored in `m_mtx_is_identity`, pushed and popped only otherwise; the ray transformed as two points; a floor DI is tested only while `m_Cnt < m_BufCnt` (was: tested, then kept while `m_Cnt < m_BufCnt - 1`) | as the release (`PushNodeMatrix` / `PopNodeMatrix`, file-local) |
| 0x215230 | 0x2115f0 | `CGrid::NodeGetIntersect` | as above; the ray goes into node space and the bbox reject runs before everything, also without DIs; then the character root's bbox test (miss: pop, return); no `m_BBoxHitNodes` record; the hit test only while there is room | as the release |
| 0x215ab0 / 0x215bb0 | 0x212110 / 0x212210 | `InitDescendantsVisuals` / `InitDescendantsDI` | walk `m_clutterListDI` (+224) only | as the release |
| 0x215cb0 | 0x212310 | `CGrid::NodeGetIntersectBatch` | no NULL test; identity push; the inverse once; the first pass only marks a DI done at its own node; with any DI left, per DI: chords done under a character unless they take characters, then reject and root-bbox tests; probes the same with their character flag; spheres: done under a character unless they take characters, done at an `m_NOTUSED` node, centre test on `GetBBox()` (the parent's when flagged; the release inlines it three parent levels deep in NodeGetIntersect and NodeGetIntersectBatch, 0x2156a8..0x2156e8, 0x2162a8..0x2162e8, 0x216478..0x2164b8 (release), two in gridAddNodeToGrids) through the new `CPnt3D::operator-`, recorded while there is room, unless `m_NodeExOnly` and no `m_nodeEx` (0x216678 (release)); no `m_di.size()` gate | as the release |
| 0x2170e0 | 0x213830 | `CGrid::GetIntersectBatch` | no `m_doIntersect`; the DI clutter list only, an identity clutter matrix not pushed | as the release |
| 0x217bb0 | 0x2141f0 | `CGrid::GetIntersect` | as GetIntersectBatch | as the release |
| 0x217e70 | 0x2143b0 | `CGrid::GetAltitude` | no `m_doAltitude`; the ray +-50000 (was 500000); clutter as GetIntersect | as the release |
| 0x218500 | 0x214940 | `CGrid::ReadClutter` | the key children are a vector (zArchive's CKeyRing), CZAR 16 bytes larger, `Open` passes 0 | source unchanged |
| 0x218a10 | 0x214ed0 | `CGrid::AddClutter` | `cvt.w.s` / `sqrt.s` for `fptosi` / `sqrtf` | compiler only |
| 0x218c50 | 0x215120 | `CGrid::Destroy` | `_free` tags 1174 - 1176 (were 1160 - 1162) | the release's tags |
| 0x218f30 | 0x2152d0 | `CGrid::Create` | `_calloc` for the three tables (tags 1057 / 1060 / 1069, were `_malloc` 1010 / 1014 / 1024), the slot table 4 bytes a cell (was 12); the cells at `x * dim, 0, z * dim` (no origin); named by slot index; each cell put in its slot as its first atom (AllocateAtomBasePtrs(1, 1), a free atom, InsertAtom) | as the release |
| 0x2192f0 | 0x215670 | `CGrid::Update` | nothing for NULL or a cell (`IsCell`, slot +0x2c) | as the release |
| 0x219b10 / 0x219c20 | 0x215e80 / 0x215fb0 | `SetTraversalBoundary` / `...Ordered` | `sqrt.s` for `sqrtf` | compiler only |
| 0x219da0 / 0x219fb0 | 0x216140 / 0x2163a0 | `SetTraversalExtents` / `buildOrderedCellAtomList` | `cvt.w.s` for `fptosi` | compiler only |
| 0x21a6b0 | 0x216a90 | `CGrid::gridAddNodeToGrids` | not for a cell; the box is the min/max of the bbox's 8 corners in world space (CBBox8::Build, an 8-point Transform, the new `CBBox::Build(const CPnt3D*)` 0x1f7fc0 (release)); no empty-slot case (Create put the cell there) | as the release |
| 0x21ac90 | 0x2170d0 | `CCell::RenderClutter` | renders both lists | as the release |
| 0x21acd0 | 0x2170e0 | `CCell::AddClutter` | `SetDescendantDI(true)` on a model without `m_hasDI`, then the list by `m_hasDI` | as the release |
| 0x21ad50 | 0x2170f0 | `CCell::DeleteClutter` | frees both | as the release |
| 0x21ad80 | 0x217100 | `CCell::~CCell` | frees and destroys both | as the release |
| 0x21b030 | 0x217380 | `CCell::CCell` | constructs the second list | source unchanged |
| 0x21b4d0, 0x21bc20, 0x21caa0, 0x21cd70 | 0x217810, 0x217f50, 0x218df0, 0x2190c0 | `CClutterAnimManager::Tick`, `TestCellMid`, `CClutter::GetMatrix`, `CClutterList::Render` | CWorld's grid 16 bytes further (zNode's CWorld) | source unchanged |
| 0x21b860, 0x21c2d0 | 0x217ba0, 0x218600 | `ClutterTick`, `CClutterAnim::TickForce` | `sqrt.s` | compiler only |
| 0x21c6d0 | 0x218a10 | `CClutter::Render` | no `CBench::countClutterNodes` (deleted with zSystem); CWorld's grid | mark; the `zsys_bench.h` include deleted |

## New

| release | function | name |
|---|---|---|
| 0x217090 | `CPnt3D::operator-` by value (the bytes of `operator+` with Sub), compiler-made in grid_di.cpp | the user's decision (row 64); defined inline in `zmath.h`, mark in `grid_di.cpp` |
| 0x218e00 | `CGrid::GetCell(float x, float z)`: the cell under a point (SetTraversalExtents' index, clamped), NULL for a non-cell | the user's decision (row 65); caller the new CWorld light level (zNode) |

Names brought to the user's decisions on 2026-12-04 (rows 64, 65).

## Statics

Removed, marked at their fences in `grid_di.cpp`: `m_BBoxHitNodes` 0x43a100, `m_doIntersect`
0x474e28, `m_doAltitude` 0x474e2c, `m_doBBoxIntersectNodes` 0x475b34, `m_BBoxIntersectNodeCnt`
0x475b38. Size-only: `NodeCheck`, `@1347`.

## Touched outside the module

- `src/gamez/zMath/zmath.h`: `CPnt3D::operator-` (inline, the release's 0x217090) and
  `CBBox::Build(const CPnt3D*)` (inline, the release's 0x1f7fc0, emitted in fts_mission.cpp;
  guess: the name, row 296 of sheet 2); the "port: operator- removed" comment updated.
- `src/gamez/zSeal/seal_env.cpp` (compile only): `CheckDIShoot` no longer sets or clears the
  bbox-hit switch and count; `GetCharacterHit`'s loop runs over an empty list (comment) until
  zSeal writes the release's version, which walks another list (0x2a8268 (release)). Done with zSeal (2026-12-10): seal_env.cpp:GetCharacterHit.

## Other modules must follow

- **gamez/zSeal**: `GetCharacterHit` (0x2a8200 (release), 1244 bytes) finds its candidates in a
  list of its own; `CheckDIShoot`'s release changes. Done with zSeal (2026-12-10): seal_env.cpp:GetCharacterHit / CheckDIShoot.
- **gamez/zNode**: the new CWorld light level calls `CGrid::GetCell(x, z)` (declared in `zgrid.h`).
- **gamez/zFTS**: `CBBox::Build(const CPnt3D*)` (0x1f7fc0 (release)) is defined inline in
  `zmath.h`; its new mark is zFTS's (fts_mission.cpp), and CreateLadderTable's call.

## Behaviour risks for stage 5

- The cells are placed from 0, not from the world's origin; nodes are still inserted relative to
  `m_origin` (as the release does).
- Clutter without DI (models with no DI in their tree) no longer collides, and the DI walks skip
  it; only the DI list is set up by InitDescendants*.
- The altitude ray is +-50000; nothing above 50000 is found.
- Character bbox hits are no longer recorded: the auto aim finds no character (zSeal follows). Done with zSeal (2026-12-10): seal_env.cpp:GetCharacterHit (the seal's target list).
- A sphere at an `m_NOTUSED` node is done there; GetBBox now gives a flagged node's parent box.

## Corrected on the way, not release changes

None.

## Checks

`srcmarks.py --check gamez/zGrid`: ok (30 deviating: 7 compiler only, 6 source unchanged; 2 new;
5 data; 2 size-only). Audits, the whole sweep (241 of 241) and the link: see stage4-zInput.md.
