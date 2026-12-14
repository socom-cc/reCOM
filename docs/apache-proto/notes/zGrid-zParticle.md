# Stage 2: the game modules zGrid and zParticle (2026-12-14)

Lists `gamez/zGrid` and `gamez/zParticle`, each unsplit (list a), made with
`python tools/release/compare.py --lane apache-proto --lists <module> --split 1` and checked from
their sheets (`--sheet <module> --list a`) at HEAD 6a6c07ab. The pairing is the lane's map
(`compare.py --lane apache-proto`, see `comparison-start.md`); checked by `apache-proto-check-g1`,
who did not write the tool. Rows as the map has them:

| module | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| zGrid | 12 | 63 (45 `below-line`) | 1 | 3 | 3 | 55 uncertain, 15 sampled |
| zParticle | 9 | 79 (54 `below-line`) | 2 | 8 (3 of them unowned copies placed in the list) | 27 | 94 uncertain, 15 sampled |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release"), "SOCOM 1" the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"); rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/` (scratch scripts in `build/apache-proto/check-g1/`):
callers and loaded code addresses found by a scan of both images (`jal`/`j`, `lui` pairs, data
words), call lists compared through the map, vtables read slot by slot, member offsets read at the
call sites, `$gp` globals traced to their readers. Ghidra was not needed. Every pair of the two
modules was cross-checked, not only the sample; exact rows were counted and cross-checked, not read.

## What changed between SOCOM 1 and SOCOM 2

- **zGrid.** The same grid, cell and clutter classes, recompiled; one function was lost by merging
  and four are new. `NodeGetAltitude` and `NodeGetIntersect` became one node query (0x245e30) that
  both `GetAltitude` and `GetIntersect` call; `AddClutter` now enters a clutter object in every cell
  its rectangle covers (new traversal set-up 0x249f40); a new per-cell flag on both clutter lists
  (0x24af80) is set around clutter rendering; `RenderWorld`'s per-cell fog test and `RenderClutter`
  call, inline twice in SOCOM 1, became a function of its own (0x27e580). `~CClutterAnim` is
  inlined. Classes grown: `CClutterList` from 20 to 28 bytes (`CCell`'s second list at +232, was
  +224; its texture and palette vectors at +260/+272, were +244/+256), and `CNode`'s vtable has one
  more virtual (0x25b240) just before `CCell::IsCell`'s slot.
- **zParticle.** The same classes and almost every function; nearly all of the 27 removed rows are
  standard-library template helpers (vector `begin`/`end`/`alloc`/`swap`, the `vector_deleter`
  constructors and destructors) that the newer compiler inlines, while it outlines three vector copy
  constructors that SOCOM 1 had inline in `Props::Branch`. `DrawOne` and `Flush` are inlined into
  `Draw`; `SetLensTint` keeps only its flag store (the tint went to a new screen-filter group,
  0x373270..0x375280, and nothing reads the flag any more); the dyn-tex lists are emptied through two
  new helpers. `Props` stays 104 bytes; `Branch` now also copies a `CPnt4D` at +48 and `Create` sets
  fields to FLT_MAX through a new helper.

## The 0.70 line

The deviating pairs of the two modules, every one checked (callers, calls, vtable slots, member
offsets):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 20 (zGrid 10, zParticle 10) | 20 | 0 |
| 0.30 to 0.50 | 37 (zGrid 13, zParticle 24) | 37 | 0 |
| 0.50 to 0.70 | 42 (zGrid 22, zParticle 20) | 42 | 0 |
| 0.70 and above, sampled | 14 (zGrid 9, zParticle 5) | 14 | 0 |
| 0.70 and above, all (cross-check) | 43 (zGrid 18, zParticle 25) | 43 | 0 |

As in the libraries, similarity measured the compiler change, not identity: the lowest right pair is
`Props::Branch` at 0.122. The errors were all outside the deviating class: the `unsure` class (3
rows, 3 wrong) and one exact pair of equal bytes that is another function.

## Checked rows

"SE<T>" is `Particle::SequenceEntry<T>`, "tex" is `CTexHandle*`. Similarity is the tool's. For the
confirmed rows the reason gives the callers that agree through the map and the paired calls both
sides share; "others moved or inlined" marks a caller set that differs only by callers which now
inline the function or are new.

### zGrid

| SOCOM 2 | SOCOM 1 | symbol | tool | verdict | reason |
|---|---|---|---|---|---|
| - | 0x214c10 | `CGrid::NodeGetAltitude` | removed | really removed | merged into 0x245e30 (NodeGetIntersect): GetAltitude's three call places now call 0x245e30 with the same arguments |
| - | 0x215230 | `CGrid::NodeGetIntersect` | removed | corrected to 0x245e30 | new in the map; GetIntersect and GetAltitude call it at the three places where SOCOM 1 calls NodeGetIntersect / NodeGetAltitude; GetBBox, CBBox::GetIntersect, LoadTipAndTail, size in SOCOM 1's order; the slot before InitDescendantsVisuals |
| 0x246350 | 0x215ab0 | `CGrid::InitDescendantsVisuals` | deviating 0.662, position (below-line) | confirmed | caller CWorld::InitDescendantsVisuals; 6 of 6 paired calls common |
| 0x246470 | 0x215bb0 | `CGrid::InitDescendantsDI` | deviating 0.662, position (below-line) | confirmed | caller CWorld::InitDescendantsDI; 6 of 6 paired calls common |
| 0x246590 | 0x215cb0 | `CGrid::NodeGetIntersectBatch` | deviating 0.253, call-deviating (below-line) | confirmed | caller CGrid::GetIntersectBatch; 13 of 19 paired calls common |
| 0x247190 | 0x2170e0 | `CGrid::GetIntersectBatch` | deviating 0.473, call (below-line) | confirmed | callers CWorld::diTick, CWorld::GetIntersectBatch; 17 of 17 paired calls common |
| 0x247ba0 | 0x217bb0 | `CGrid::GetIntersect` | deviating 0.596, call-deviating (below-line) | confirmed | callers CWorld::GetIntersects, CWorld::GetIntersect, zdb::CWorld::GetIntersect; 8 of 8 paired calls common |
| 0x247da0 | 0x217e70 | `CGrid::GetAltitude` | deviating 0.606, call-deviating (below-line) | confirmed | callers CWorld::GetAltitudes, CWorld::GetAltitude, zdb::CWorld::GetAltitude; 8 of 8 paired calls common |
| 0x247fb0 | 0x218140 | `DiIntersect::GetHighestAltitude` | deviating 0.364, call-deviating (below-line) | confirmed | callers CWorld::GetAltitude, zdb::CWorld::GetAltitude |
| 0x248050 | 0x2181e0 | `DiIntersect::GetNearestIntersect` | deviating 0.365, call-deviating (below-line) | confirmed | callers CAppCamera::ClipCameraChord, CWorld::GetIntersect, zdb::CWorld::GetIntersect (others moved or inlined); 2 of 2 paired calls common |
| 0x2481a0 | 0x218310 | `DiIntersect::SortNearToFar` | deviating (weak) 0.371, position,slot-only (below-line) | confirmed | the only function passing _cmpdi to qsort on each side; Sub, qsort, _cmpdi in order (its callers are unpaired: SOCOM 1 0x2bfe90, SOCOM 2 new 0x33cc40) |
| 0x2482f0 | 0x218420 | `_cmpdi` | deviating 0.667, position (below-line) | confirmed | caller DiIntersect::SortNearToFar |
| 0x2483d0 | 0x218500 | `CGrid::ReadClutter` | deviating 0.150, call-deviating (below-line) | confirmed | caller CSaveLoad::Load; 24 of 35 paired calls common |
| 0x248790 | 0x218890 | `CGrid::Read` | deviating 0.538, call-deviating (below-line) | confirmed | caller CSaveLoad::Load; 2 of 2 paired calls common |
| 0x248930 | 0x218a10 | `CGrid::AddClutter` | deviating (weak) 0.171, slot-only (below-line) | confirmed | the only caller of CCell::AddClutter on both sides; called by ReadClutter at the same place; now walks cells (0x249f40, GetNextAtom) |
| 0x248c20 | 0x218c50 | `CGrid::Destroy` | deviating 0.228, call-deviating (below-line) | confirmed | caller CGrid::~CGrid; 3 of 13 paired calls common |
| 0x248f20 | 0x218e00 | `zdb::CGrid::GetCell` | deviating 0.609, position (below-line) | confirmed | caller zdb::CWorld::GetLightLevel (others moved or inlined) |
| 0x249050 | 0x218f30 | `CGrid::Create` | deviating 0.663, call-deviating (below-line) | confirmed | caller CGrid::Read; 10 of 10 paired calls common |
| 0x249640 | 0x2194f0 | `CGrid::GetNextAtomOrdered` | deviating 0.627, call (below-line) | confirmed | callers CGrid::StartTraversalOrdered, CPipe::RenderWorld |
| 0x249b40 | 0x2199d0 | `CGrid::gridCellOut` | deviating 0.390, call-deviating (below-line) | confirmed | callers CGrid::GetIntersectBatch, CGrid::GetNextAtom, CGrid::addOrderedCellAtom |
| 0x249c90 | 0x219b10 | `CGrid::SetTraversalBoundary` | deviating 0.576, call-deviating (below-line) | confirmed | callers CGrid::InitDescendantsVisuals, CGrid::InitDescendantsDI, CGrid::GetIntersectBatch +3; 1 of 1 paired calls common |
| 0x249db0 | 0x219c20 | `CGrid::SetTraversalBoundaryOrdered` | deviating 0.656, call-deviating (below-line) | confirmed | caller CPipe::RenderWorld; 4 of 4 paired calls common |
| 0x249f40 | - | - | new | really new | SetTraversalExtents on a rectangle of four floats, then SetTraversalBoundary's cell loop; only caller AddClutter, which now walks every cell the clutter covers |
| 0x24a0d0 | 0x219da0 | `CGrid::SetTraversalExtents` | deviating 0.586, call-deviating (below-line) | confirmed | callers CGrid::GetIntersectBatch, CGrid::SetTraversalBoundary, CGrid::SetTraversalBoundaryOrdered |
| 0x24a2d0 | 0x219fb0 | `CGrid::buildOrderedCellAtomList` | deviating 0.658, call-deviating (below-line) | confirmed | caller CGrid::SetTraversalBoundaryOrdered; 5 of 5 paired calls common |
| 0x24a650 | 0x21a320 | `CGrid::GetNextCell` | deviating 0.639, call-deviating (below-line) | confirmed | caller BuildNodeLocalLightList |
| 0x24a9f0 | 0x21a6b0 | `CGrid::gridAddNodeToGrids` | deviating 0.445, call (below-line) | confirmed | callers CGrid::Update, CGrid::Insert; 4 of 6 paired calls common |
| 0x24adf0 | 0x21ab00 | `CGrid::CGrid` | deviating 0.696, call-deviating (below-line) | confirmed | caller CWorld::CWorld; 1 of 1 paired calls common |
| 0x24ae70 | 0x21abc0 | `CCell::IsCell` | exact, exact-position (identical-copy) | confirmed | CCell vtable: the slot after FindChild(CNode*), followed by Read, SetActive, UpdateBBox on both sides |
| 0x24ae80 | 0x21abd0 | `CCell::GetMidPoint` | deviating 0.609, position (below-line) | confirmed | caller CClutterList::Render; 3 of 5 paired calls common |
| 0x24af40 | - | - | new | corrected to 0x21ac90 | RenderClutter: the same 64 bytes (two CClutterList::Render calls), second list at +232 (was +224) |
| 0x24af80 | - | - | new | really new | stores one byte at +0x19 of both clutter lists (+0xe5, +0x101); RenderWorld calls it with 1 before and 0 after rendering a cell's clutter |
| 0x24b050 | 0x21ad80 | `CCell::~CCell` | deviating 0.270, vtable-slot (below-line) | confirmed | same vtable slot; 7 of 10 paired calls common |
| 0x24b2d0 | 0x21afb0 | `CCell::UpdateBBox` | deviating 0.476, vtable-slot (below-line) | confirmed | same vtable slot; 1 of 1 paired calls common |
| 0x24b300 | 0x21b030 | `CCell::CCell` | deviating 0.160, vtable-store (below-line) | confirmed | caller CGrid::Create; 4 of 11 paired calls common |
| 0x24b5d0 | 0x21b340 | `CClutterAnimManager::UnRegisterEffector` | deviating 0.390, call-deviating (below-line) | confirmed | caller CZSealBody::~CZSealBody; 2 of 5 paired calls common |
| 0x24b770 | 0x21b500 | `CClutterAnimManager::l_Tick` | deviating 0.504, call (below-line) | confirmed | caller CClutterAnimManager::Tick; 8 of 14 paired calls common |
| 0x24ba60 | 0x21b860 | `CClutterAnimManager::ClutterTick` | deviating 0.578, position (below-line) | confirmed | caller CClutter::Render; 9 of 16 paired calls common |
| 0x24be70 | 0x21bc20 | `CClutterAnimManager::TestCellMid` | deviating 0.238, call-deviating (below-line) | confirmed | caller CClutterList::Render; 4 of 9 paired calls common |
| 0x24bfc0 | 0x21bde0 | `CClutterAnimManager::ClearEffectors` | deviating 0.410, call-deviating (below-line) | confirmed | caller CMission::ReOpen_Unload1; 2 of 5 paired calls common |
| 0x24c050 | 0x21be90 | `CClutterAnimManager::ClearAnimations` | deviating 0.507, call-deviating (below-line) | confirmed | caller CMission::ReOpen_Unload1 (others moved or inlined); 3 of 6 paired calls common |
| 0x24c170 | 0x21bfd0 | `CClutterAnimManager::~CClutterAnimManager` | deviating 0.310, call-deviating (below-line) | confirmed | caller CGrid::~CGrid; 6 of 17 paired calls common |
| 0x24c2c0 | 0x21c230 | `CClutterAnimManager::CClutterAnimManager` | deviating 0.405, call-deviating (below-line) | confirmed | caller CGrid::ReadClutter; 6 of 6 paired calls common |
| - | 0x21c640 | `CClutterAnim::~CClutterAnim` | removed | really removed | inlined: ~CClutterAnimManager now calls ClearAnimations, which already holds the same MakeYXZRot + delete code on both sides |
| 0x24c360 | 0x21c2d0 | `CClutterAnim::TickForce` | deviating 0.676, position (below-line) | confirmed | caller CClutterAnimManager::ClutterTick; 7 of 7 paired calls common |
| 0x24c6e0 | 0x21c6d0 | `CClutter::Render` | deviating 0.571, position (below-line) | confirmed | caller CClutterList::Render; 11 of 12 paired calls common |
| 0x24cb00 | 0x21caa0 | `CClutter::GetMatrix` | deviating 0.418, call-deviating (below-line) | confirmed | callers CGrid::GetIntersectBatch, CGrid::GetIntersect, CGrid::GetAltitude (others moved or inlined); 5 of 5 paired calls common |
| 0x24cbe0 | 0x21cb70 | `CClutter::Read` | deviating 0.633, call-deviating (below-line) | confirmed | caller CGrid::ReadClutter; 5 of 5 paired calls common |
| 0x24cc90 | 0x21cc00 | `CClutter::CClutter` | deviating 0.254, call-deviating (below-line) | confirmed | caller CGrid::ReadClutter; 1 of 1 paired calls common |
| 0x24cde0 | 0x21ccf0 | `CClutterList::Free` | deviating (weak) 0.194, slot-only (below-line) | confirmed | callers CCell::DeleteClutter x2 and ~CCell x2 on both sides |
| 0x24cee0 | 0x21cd70 | `CClutterList::Render` | deviating (weak) 0.402, position,slot-only (below-line) | confirmed | called twice by RenderClutter (0x24af40) on both sides; GetMidPoint, TestCellMid, CClutter::Render in order |
| 0x24d1c0 | 0x21cff0 | `CClutterList::Add` | deviating 0.218, call-deviating (below-line) | confirmed | caller CCell::AddClutter; 2 of 5 paired calls common |
| 0x2562c0 | 0x21ca90 | `CMatrix::Multiply` | exact, exact (caller-mismatch,moved) | confirmed (owner moves) | the only function of these bytes on each side; SOCOM 2's CClutter::Render calls sceVu0MulMatrix inline; the SOCOM 2 copy sits in zNode code (caller BuildMTW) |
| 0x27e580 | 0x21ac90 | `CCell::RenderClutter` | unsure 0.333, call-deviating (moved) | wrong: split | SOCOM 2 0x27e580 is new: RenderWorld's fog test (GetBBox, Interp, TestFOG, GetFirstVisual) then RenderClutter (0x24af40), inline twice in SOCOM 1's RenderWorld |
| 0x2e4d10 | 0x217090 | `CPnt3D::operator-` | exact, exact-callee (caller-mismatch,moved) | confirmed (owner moves) | the only copy on each side; SOCOM 2's NodeGetIntersectBatch inlines it, the copy sits with zSeal code (caller CheckDIShoot) |

Sampled rows (15): 0x248050 DiIntersect::GetNearestIntersect, 0x248360 CStack::~CStack, 0x248890 CGrid::DeleteClutter, 0x248f20 zdb::CGrid::GetCell, 0x249050 CGrid::Create, 0x249530 CGrid::Remove, 0x249810 CGrid::gridGetGridXandZIndex, 0x24a7d0 CGrid::SetCellBoundary, 0x24b020 CCell::DeleteClutter, 0x24b1d0 vector_imp<CTexHandle*>::~vector_imp, 0x24b250 vector_imp<CTexPalette*>::~vector_imp, 0x24b300 CCell::CCell, 0x24c6e0 CClutter::Render, 0x24cc90 CClutter::CClutter, 0x54b3e0 __sinit_grid_clutter.cpp: all confirmed (same function on both sides).

### zParticle

| SOCOM 2 | SOCOM 1 | symbol | tool | verdict | reason |
|---|---|---|---|---|---|
| - | 0x235960 | `__vector_pod<unsigned>::cap` | removed | really removed | inlined in its five callers (ReleaseInstance, GetFreeInstance, Init, CDynTexList::Add x2) |
| 0x267660 | 0x2358a0 | `Particle::ReleaseInstance` | deviating 0.659, call-deviating (below-line) | confirmed | callers Particle::Instance::Expire, Particle::Instance::~Instance (others moved or inlined); 3 of 4 paired calls common |
| 0x267800 | 0x235a90 | `Particle::DestructionManager` | deviating 0.566, call-deviating (below-line) | confirmed | caller zAnimDestructorTick; 8 of 13 paired calls common |
| 0x267a80 | 0x235cc0 | `Particle::Create3Sided` | deviating 0.277, call-deviating (below-line) | confirmed | caller Particle::DestructionManager; 16 of 19 paired calls common |
| 0x268060 | 0x2363b0 | `Particle::CreateVisuals` | deviating 0.330, call-deviating (below-line) | confirmed | caller Particle::Create3Sided; 61 of 63 paired calls common |
| 0x2697f0 | 0x237870 | `Particle::PullVisuals` | deviating 0.694, call-deviating (below-line) | confirmed | caller Particle::DestructionManager; 1 of 2 paired calls common |
| 0x269930 | 0x237980 | `Particle::FlushDynTexList` | deviating 0.318, call-deviating (below-line) | confirmed | caller CMission::ReOpen_Unload1 on both sides; the same two vectors of the dyn-tex list (+0, +12), each emptied through the new helpers 0x2699e0 / 0x269960 instead of inline vector_pod calls |
| 0x269960 | - | - | new | really new | empties a pointer vector and frees its buffer (swap with an empty vector); FlushDynTexList and Close call it for the dyn-tex list's vector at +12 (SOCOM 1 did this inline) |
| 0x2699e0 | - | - | new | really new | the same for the vector at +0 |
| 0x269a60 | 0x237a10 | `Particle::Close` | deviating 0.451, call-deviating (below-line) | confirmed | caller CMission::Close; 4 of 18 paired calls common |
| 0x269b10 | 0x237ba0 | `Particle::FreeNodePool` | deviating 0.257, call-deviating (below-line) | confirmed | caller CMission::ReOpen_Unload1 (others moved or inlined); 1 of 5 paired calls common |
| 0x269ca0 | 0x237cf0 | `Particle::Tick` | deviating 0.527, call-deviating (below-line) | confirmed | caller Particle::Open; 2 of 2 paired calls common |
| 0x269fa0 | 0x237ff0 | `Particle::Draw` | deviating 0.258, call-deviating (below-line) | confirmed | caller CPipe::CAlpha::Render; 3 of 9 paired calls common |
| 0x26a240 | 0x238160 | `Particle::bufferPtrCompare` | deviating 0.476, call-deviating (below-line) | confirmed | callers Particle::Draw, Particle::DrawPrep |
| - | 0x238260 | `Particle::DrawOne` | removed | really removed | inlined into Draw (SOCOM 2 Draw calls the four BufferElement draws itself) |
| 0x26a270 | 0x238190 | `Particle::DrawFlush` | deviating 0.660, call-deviating (below-line) | confirmed | caller CPipe::CAlpha::Render; 4 of 4 paired calls common |
| 0x26a350 | 0x238330 | `Particle::BufferElement::Draw` | deviating 0.319, call-deviating (below-line) | confirmed | callers Particle::DrawRange, Particle::DrawFlush (others moved or inlined); 7 of 7 paired calls common |
| 0x26a700 | 0x238710 | `Particle::BufferElement::DrawRotated` | deviating 0.226, call-deviating (below-line) | confirmed | callers Particle::DrawRange, Particle::DrawFlush (others moved or inlined); 6 of 11 paired calls common |
| 0x26ae20 | 0x238bf0 | `Particle::BufferElement::DrawXZ` | deviating 0.275, call-deviating (below-line) | confirmed | callers Particle::DrawRange, Particle::DrawFlush (others moved or inlined); 13 of 17 paired calls common |
| 0x26b490 | 0x2390d0 | `Particle::BufferElement::DrawStreaked` | deviating 0.397, call-deviating (below-line) | confirmed | callers Particle::DrawRange, Particle::DrawFlush (others moved or inlined); 10 of 10 paired calls common |
| - | 0x2399f0 | `Particle::Flush` | removed | really removed | inlined into Draw (Draw calls zSysSprGetPacket and zSysFifoKick itself) |
| - | 0x239b10 | `Particle::SetLensTint` | removed | corrected to 0x26bd20 | see 0x26bd20 |
| 0x26bb20 | 0x239790 | `Particle::DrawPrep` | deviating 0.344, call-deviating (below-line) | confirmed | caller CPipe::CAlpha::Render; 5 of 5 paired calls common |
| 0x26bd20 | - | - | new (copy) | corrected to 0x239b10 | SetLensTint: Apply_LensEffects calls it at SOCOM 1's two places; the slot after DrawPrep; keeps only the flag store (`sb a0` to a byte global, now read by nothing); the tint colour (0.33 scale) moved to new 0x375280 |
| 0x26bd30 | 0x239b90 | `zqsort<Particle::BufferElement*>` | deviating 0.323, call-deviating (below-line) | confirmed | callers Particle::Draw, Particle::DrawPrep |
| 0x26c0f0 | 0x239f20 | `Particle::Destruction_Instance::Tick` | deviating 0.618, vtable-slot (below-line) | confirmed | same vtable slot; 13 of 14 paired calls common |
| 0x26c5b0 | 0x23a430 | `Particle::Destruction_Instance::Destruction_Instance` | deviating 0.310, vtable-store (below-line) | confirmed | caller Particle::Destruction_Instance::Create; 1 of 1 paired calls common |
| 0x26c6c0 | 0x23a5a0 | `Particle::Instance::Render` | deviating 0.576, vtable-slot (below-line) | confirmed | same vtable slot; 9 of 9 paired calls common |
| 0x26cd70 | 0x23ac50 | `Particle::Render` | deviating 0.382, call-deviating (below-line) | confirmed | caller CPipe::RenderWorld on both sides; the two list-iterator calls of SOCOM 1 are inlined |
| 0x26ce20 | 0x23ad10 | `Particle::Instance::List::Tick` | deviating 0.363, call-deviating (below-line) | confirmed | caller Particle::Tick; 1 of 5 paired calls common |
| 0x26d360 | 0x23b240 | `Particle::Instance::List::Uninit` | deviating 0.306, call-deviating (below-line) | confirmed | caller Particle::Close (others moved or inlined); 2 of 6 paired calls common |
| 0x26d460 | 0x23b310 | `Particle::Instance::List::~List` | deviating 0.324, position (below-line) | confirmed | caller __sinit_zparticle_instance.cpp; 1 of 10 paired calls common |
| 0x26d4d0 | 0x23b450 | `Particle::Props::GetOpacity` | deviating 0.576, call-deviating (below-line) | confirmed | caller Particle::Instance::Render |
| 0x26d550 | 0x23b4e0 | `Particle::Props::GetScale` | deviating 0.387, call-deviating (below-line) | confirmed | caller Particle::Instance::Render |
| 0x26d660 | 0x23b5d0 | `Particle::Props::GetColor` | deviating 0.557, call-deviating (below-line) | confirmed | caller Particle::Instance::Render; 1 of 1 paired calls common |
| 0x26d850 | 0x23b7a0 | `Particle::Props::GetTexture` | deviating 0.420, call-deviating (below-line) | confirmed | caller Particle::Instance::Render |
| 0x26d910 | 0x23b830 | `Particle::Props::DecRefCount` | deviating 0.699, call-deviating (below-line) | confirmed | callers Particle::Instance::Expire, Particle::Instance::~Instance, Particle::Source::Tick +1 (others moved or inlined); 4 of 4 paired calls common |
| - | 0x23bc50 | `vector_imp<SE<float>>::end` | removed | really removed | inlined: SOCOM 2 Branch and the new copy constructors compute begin/end/size inline |
| - | 0x23bc70 | `vector_imp<SE<float>>::begin` | removed | really removed | inlined: SOCOM 2 Branch and the new copy constructors compute begin/end/size inline |
| - | 0x23bc80 | `vector_deleter<SE<float>>::ctor` | removed | really removed | inlined: SOCOM 2 Branch and the new copy constructors compute begin/end/size inline |
| - | 0x23bca0 | `vector_deleter<SE<float>>::alloc` | removed | really removed | inlined: SOCOM 2 Branch and the new copy constructors compute begin/end/size inline |
| 0x26d9d0 | 0x23b9f0 | `Particle::Props::Branch` | deviating 0.122, call-deviating (below-line) | confirmed | callers zAnimParticleSourceTick, Particle::Source::ScaleSequenceAdd, Particle::Source::ScaleSequenceClear +4; 4 of 8 paired calls common |
| - | 0x23a2c0 | `CPnt4D::Sub` | removed | really removed | inlined: Destruction_Instance::Tick calls sceVu0SubVector itself |
| - | 0x23a2e0 | `CPnt4D::CPnt4D()` | removed | removed (twins undecidable) | trivial 8-byte constructor, 115 functions of these bytes in SOCOM 1; SOCOM 2 0x22f980 (zTwoD range) of the same bytes is called by Props::Create for the CPnt4D at +48, but also by array constructors of other classes |
| 0x26db60 | 0x23a290 | `CPnt4D::CPnt4D(const CPnt4D&)` | exact, exact (caller-mismatch,moved) | confirmed | the only copy on each side, in the same file range; SOCOM 2 Branch calls it for the CPnt4D at +48, SOCOM 1's callers inline it in SOCOM 2 |
| - | 0x23bd00 | `vector_deleter<SE<CPnt4D>>::alloc` | removed | really removed | inlined: SOCOM 2 Branch and the new copy constructors compute begin/end/size inline |
| - | 0x23bd10 | `vector_imp<SE<tex>>::end` | removed | really removed | inlined: SOCOM 2 Branch and the new copy constructors compute begin/end/size inline |
| - | 0x23bd30 | `vector_imp<SE<tex>>::begin` | removed | really removed | inlined: SOCOM 2 Branch and the new copy constructors compute begin/end/size inline |
| 0x26db90 | 0x23bce0 | `vector_deleter<SE<CPnt4D>>::ctor` | unsure 0.250, call-deviating | wrong: split | SOCOM 2 0x26db90 is new: the copy constructor of vector<SequenceEntry<float>> (zero, then init<float> over the source range; element 8 bytes); Branch copies Props +28 with it. SOCOM 1 0x23bce0 (vector_deleter<CPnt4D> ctor) is inlined into 0x26dbe0 |
| 0x26dbe0 | - | - | new | really new | the copy constructor of vector<SequenceEntry<CPnt4D>> (element 20 bytes, init<CPnt4D>); Branch copies Props +16 |
| - | 0x23bd60 | `vector_deleter<SE<tex>>::alloc` | removed | really removed | inlined: SOCOM 2 Branch and the new copy constructors compute begin/end/size inline |
| - | 0x23bd70 | `vector<SE<tex>>::dtor` | removed | really removed | inlined: SOCOM 2 Branch calls the vector_imp destructors directly |
| - | 0x23bdd0 | `vector<SE<CPnt4D>>::dtor` | removed | really removed | inlined: SOCOM 2 Branch calls the vector_imp destructors directly |
| - | 0x23be30 | `vector<SE<float>>::dtor` | removed | really removed | inlined: SOCOM 2 Branch calls the vector_imp destructors directly |
| 0x26dc40 | 0x23bd40 | `vector_deleter<SE<tex>>::ctor` | unsure 0.250, call-deviating | wrong: split | SOCOM 2 0x26dc40 is new: the copy constructor of vector<SequenceEntry<CTexHandle*>> (init<CTexHandle*>); Branch copies Props +4. SOCOM 1 0x23bd40 (a 20-byte vector_deleter ctor) is inlined into it |
| 0x26dc90 | 0x23be90 | `Particle::Props::Create` | deviating (weak) 0.141, slot-only (below-line) | confirmed | callers DestructionManager, Source::Default on both sides; new(104), then the three vector_deleter ctors at +4, +16, +28 on both sides |
| 0x26dd40 | - | - | new | really new | returns FLT_MAX (0x7f7fffff) in $f0; Props::Create calls it twice |
| 0x26ddc0 | 0x23bfe0 | `vector_imp<SE<tex>>::init` | deviating 0.940, position (caller-mismatch) | confirmed | init<CTexHandle*>: the new copy constructor of Props +4 (0x26dc40) calls it; SOCOM 1 Branch called it for +4 |
| - | 0x23c350 | `vector_deleter<SE<tex>>::dtor` | removed | really removed | inlined: the vector_imp destructors and insert call clear and delete themselves |
| - | 0x23c3c0 | `vector_deleter<SE<CPnt4D>>::dtor` | removed | really removed | inlined: the vector_imp destructors and insert call clear and delete themselves |
| - | 0x23c430 | `vector_deleter<SE<float>>::dtor` | removed | really removed | inlined: the vector_imp destructors and insert call clear and delete themselves |
| - | 0x23c4a0 | `vector_deleter<SE<tex>>::clear` | removed | corrected | see 0x26e280..0x26e2a0 |
| - | 0x23c4f0 | `vector_deleter<SE<CPnt4D>>::clear` | removed | corrected | see 0x26e280..0x26e2a0 |
| - | 0x23c540 | `vector_deleter<SE<float>>::clear` | removed | corrected | see 0x26e280..0x26e2a0 |
| 0x26e020 | 0x23c240 | `vector_imp<SE<float>>::init` | deviating 0.940, position (caller-mismatch) | confirmed | init<float>: the new copy constructor of Props +28 (0x26db90) calls it; SOCOM 1 Branch called it for +28 |
| 0x26e130 | 0x23b8d0 | `vector_imp<SE<tex>>::dtor` | deviating 0.681, call-deviating (below-line,moved) | confirmed | caller Particle::Props::DecRefCount (others moved or inlined); 1 of 2 paired calls common |
| 0x26e1a0 | 0x23b930 | `vector_imp<SE<CPnt4D>>::dtor` | deviating 0.681, call-deviating (below-line,moved) | confirmed | caller Particle::Props::DecRefCount (others moved or inlined); 1 of 2 paired calls common |
| 0x26e210 | 0x23b990 | `vector_imp<SE<float>>::dtor` | deviating 0.681, call-deviating (below-line,moved) | confirmed | caller Particle::Props::DecRefCount (others moved or inlined); 1 of 2 paired calls common |
| 0x26e280 | - | - | new (copy) | corrected to 0x23c4a0 | clear of the CTexHandle* sequence: called by TextureSequenceClear and that vector's destructor 0x26e130; body now only `size = 0`; the three copies told apart by callers |
| 0x26e290 | - | - | new (copy) | corrected to 0x23c4f0 | clear of the CPnt4D sequence: ColorSequenceClear, destructor 0x26e1a0 |
| 0x26e2a0 | - | - | new (copy) | corrected to 0x23c540 | clear of the float sequence: ScaleSequenceClear, destructor 0x26e210 |
| 0x26e2b0 | 0x23c590 | `Particle::Source::RenderBBox` | deviating 0.308, call-deviating (below-line) | confirmed | callers Particle::Draw, Particle::DrawPrep; 1 of 4 paired calls common |
| 0x26e310 | 0x23c610 | `Particle::Source::GetBBox` | deviating 0.260, call-deviating (below-line) | confirmed | caller Particle::Source::RenderBBox; 33 of 49 paired calls common |
| 0x26e720 | 0x23ce00 | `Particle::Source::CheckExtents` | deviating 0.538, call-deviating (below-line) | confirmed | caller Particle::Instance::Render |
| 0x26e8a0 | 0x23cf90 | `Particle::Source::Reset` | deviating 0.667, call-deviating (below-line) | confirmed | caller CZAnim::State |
| 0x26e8b0 | 0x23cfa0 | `Particle::Source::SetActive` | deviating 0.656, call-deviating (below-line) | confirmed | caller zAnimParticleSourceTick |
| 0x26e930 | 0x23d020 | `Particle::Source::Tick` | deviating 0.469, call-deviating (below-line) | confirmed | caller Particle::Tick; 22 of 26 paired calls common |
| 0x26f480 | 0x23da50 | `Particle::Source::~Source` | deviating 0.362, call-deviating (below-line) | confirmed | callers CZAnim::Unload, CZAnim::DeleteParticleSources, Particle::Source::List::Uninit (others moved or inlined); 6 of 13 paired calls common |
| 0x26f690 | 0x23dc90 | `Particle::Source::Source` | deviating 0.207, call-deviating (below-line) | confirmed | caller Particle::Source::Create; 1 of 1 paired calls common |
| 0x26f970 | 0x23dfa0 | `Particle::Source::TexturesAdd` | deviating 0.270, call-deviating (below-line) | confirmed | caller zAnimParticleSourceTick; 2 of 3 paired calls common |
| 0x26f9b0 | 0x23e000 | `Particle::Source::Default` | deviating 0.679, call-deviating (below-line) | confirmed | callers Particle::Source::Tick, Particle::Source::Source; 1 of 1 paired calls common |
| 0x26fb60 | 0x23e1a0 | `Particle::Source::BuildDI` | deviating 0.568, vtable-store (below-line) | confirmed | caller Particle::Source::EnableBBox; 23 of 23 paired calls common |
| 0x26ff50 | 0x23e570 | `Particle::Source::TexturesClear` | deviating 0.500, call-deviating (below-line) | confirmed | caller zAnimParticleSourceTick |
| 0x26ff60 | 0x23e580 | `Particle::Source::Create` | deviating 0.400, call-deviating (below-line) | confirmed | caller CZAnim::GetParticleSource; 3 of 4 paired calls common |
| 0x26ffc0 | 0x23e5e0 | `Particle::Source::List::Uninit` | deviating 0.456, call-deviating (below-line) | confirmed | caller Particle::Close (others moved or inlined); 2 of 5 paired calls common |
| - | 0x23eab0 | `compressed_pair<SE<tex>>::swap` | removed | really removed | inlined into the matching insert |
| 0x270050 | 0x23e690 | `vector_imp<SE<tex>>::insert` | deviating 0.457, call-deviating (below-line) | confirmed | caller Particle::Source::TextureSequenceAdd; 5 of 6 paired calls common |
| - | 0x23efc0 | `compressed_pair<SE<CPnt4D>>::swap` | removed | really removed | inlined into the matching insert |
| 0x270490 | 0x23ead0 | `vector_imp<SE<CPnt4D>>::insert` | deviating 0.425, call-deviating (below-line) | confirmed | caller Particle::Source::ColorSequenceAdd; 5 of 6 paired calls common |
| - | 0x23f400 | `compressed_pair<SE<float>>::swap` | removed | really removed | inlined into the matching insert |
| 0x2709d0 | 0x23efe0 | `vector_imp<SE<float>>::insert` | deviating 0.547, call-deviating (below-line) | confirmed | caller Particle::Source::ScaleSequenceAdd; 5 of 6 paired calls common |
| 0x270e10 | 0x23f420 | `Particle::Source::List::~List` | deviating 0.324, position (below-line) | confirmed | caller __sinit_zparticle_source.cpp; 1 of 10 paired calls common |
| - | 0x23bcd0 | `vector_imp<SE<CPnt4D>>::begin` | removed | really removed | inlined: SOCOM 2 Branch and the new copy constructors compute begin/end/size inline |
| 0x54b8e0 | 0x482c40 | `__sinit_zparticle.cpp` | deviating (weak) 0.362, position,slot-only (below-line) | confirmed | between the zGrid and zparticle_buf initialisers on both sides; initialises the dyn-tex list global that FlushDynTexList and Close use (SOCOM 1 0x4f1bd0, SOCOM 2 0x5901a0) |
| 0x35d730 | 0x23bcb0 | `vector_imp<SE<CPnt4D>>::end` | exact, exact (moved) | wrong: split | SOCOM 1 0x23bcb0 is removed (its only caller Branch inlines end()); SOCOM 2 0x35d730 is end() of another vector of 20-byte elements in new code (family 0x35d300..0x35d790, reached from 0x359460), whose init 0x35d370 differs from init<SequenceEntry<CPnt4D>> 0x26ded0 (356 against 332 bytes) |
| 0x364a20 | 0x237860 | `CMatrix::GetTranslate` | exact, exact (moved) | confirmed (owner moves) | the only function of these bytes on each side; SOCOM 1's three callers inline it in SOCOM 2; the SOCOM 2 copy's caller is new 0x4fd700 |

Sampled rows (15): 0x267a80 Particle::Create3Sided, 0x269e40 Particle::Init, 0x26a240 Particle::bufferPtrCompare, 0x26a700 Particle::BufferElement::DrawRotated, 0x26c5b0 Particle::Destruction_Instance::Destruction_Instance, 0x26ca30 Particle::Instance::Expire, 0x26cb50 Particle::Instance::Instance, 0x26cd70 Particle::Render, 0x26d460 Particle::Instance::List::~List, 0x26d550 Particle::Props::GetScale, 0x26e2b0 Particle::Source::RenderBBox, 0x26e840 Particle::Source::EnableBBox, 0x26f6f0 Particle::Source::ScaleSequenceAdd, 0x26fb60 Particle::Source::BuildDI, 0x270e10 Particle::Source::List::~List: all confirmed (same function on both sides).

## Settled pairs

For `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1). The confirmed
`below-line` pairs (all 99), the confirmed flagged exact and `caller-mismatch` rows, the corrected
pairs, the splits and the new rows with what they do are listed; of the really removed rows, whose
class does not change, only `NodeGetAltitude` is (its basis records the merge).

```text
release	prototype	basis	checker	date
0x245e30	0x215230	CGrid::NodeGetIntersect: the three call places in CGrid::GetIntersect (same arguments); calls GetBBox, CBBox::GetIntersect, LoadTipAndTail, size in order; slot before InitDescendantsVisuals; also absorbs NodeGetAltitude (GetAltitude calls it)	apache-proto-check-g1	2026-12-14
0x246350	0x215ab0	CGrid::InitDescendantsVisuals: caller CWorld::InitDescendantsVisuals agrees; 6 of 6 paired calls common	apache-proto-check-g1	2026-12-14
0x246470	0x215bb0	CGrid::InitDescendantsDI: caller CWorld::InitDescendantsDI agrees; 6 of 6 paired calls common	apache-proto-check-g1	2026-12-14
0x246590	0x215cb0	CGrid::NodeGetIntersectBatch: caller CGrid::GetIntersectBatch agrees; 13 of 19 paired calls common	apache-proto-check-g1	2026-12-14
0x247190	0x2170e0	CGrid::GetIntersectBatch: callers CWorld::diTick, CWorld::GetIntersectBatch agree; 17 of 17 paired calls common	apache-proto-check-g1	2026-12-14
0x247ba0	0x217bb0	CGrid::GetIntersect: callers CWorld::GetIntersects, CWorld::GetIntersect, zdb::CWorld::GetIntersect agree; 8 of 8 paired calls common	apache-proto-check-g1	2026-12-14
0x247da0	0x217e70	CGrid::GetAltitude: callers CWorld::GetAltitudes, CWorld::GetAltitude, zdb::CWorld::GetAltitude agree; 8 of 8 paired calls common	apache-proto-check-g1	2026-12-14
0x247fb0	0x218140	DiIntersect::GetHighestAltitude: callers CWorld::GetAltitude, zdb::CWorld::GetAltitude agree	apache-proto-check-g1	2026-12-14
0x248050	0x2181e0	DiIntersect::GetNearestIntersect: callers CAppCamera::ClipCameraChord, CWorld::GetIntersect, zdb::CWorld::GetIntersect agree (others moved or inlined); 2 of 2 paired calls common	apache-proto-check-g1	2026-12-14
0x2481a0	0x218310	DiIntersect::SortNearToFar: the only function passing _cmpdi to qsort on each side; Sub, qsort, _cmpdi in order	apache-proto-check-g1	2026-12-14
0x2482f0	0x218420	_cmpdi: caller DiIntersect::SortNearToFar agrees	apache-proto-check-g1	2026-12-14
0x2483d0	0x218500	CGrid::ReadClutter: caller CSaveLoad::Load agrees; 24 of 35 paired calls common	apache-proto-check-g1	2026-12-14
0x248790	0x218890	CGrid::Read: caller CSaveLoad::Load agrees; 2 of 2 paired calls common	apache-proto-check-g1	2026-12-14
0x248930	0x218a10	CGrid::AddClutter: the only caller of CCell::AddClutter on both sides; same place in ReadClutter	apache-proto-check-g1	2026-12-14
0x248c20	0x218c50	CGrid::Destroy: caller CGrid::~CGrid agrees; 3 of 13 paired calls common	apache-proto-check-g1	2026-12-14
0x248f20	0x218e00	zdb::CGrid::GetCell: caller zdb::CWorld::GetLightLevel agrees (others moved or inlined)	apache-proto-check-g1	2026-12-14
0x249050	0x218f30	CGrid::Create: caller CGrid::Read agrees; 10 of 10 paired calls common	apache-proto-check-g1	2026-12-14
0x249640	0x2194f0	CGrid::GetNextAtomOrdered: callers CGrid::StartTraversalOrdered, CPipe::RenderWorld agree	apache-proto-check-g1	2026-12-14
0x249b40	0x2199d0	CGrid::gridCellOut: callers CGrid::GetIntersectBatch, CGrid::GetNextAtom, CGrid::addOrderedCellAtom agree	apache-proto-check-g1	2026-12-14
0x249c90	0x219b10	CGrid::SetTraversalBoundary: callers CGrid::InitDescendantsVisuals, CGrid::InitDescendantsDI, CGrid::GetIntersectBatch +3 agree; 1 of 1 paired calls common	apache-proto-check-g1	2026-12-14
0x249db0	0x219c20	CGrid::SetTraversalBoundaryOrdered: caller CPipe::RenderWorld agrees; 4 of 4 paired calls common	apache-proto-check-g1	2026-12-14
0x249f40	new	new CGrid traversal set-up from a four-float rectangle (SetTraversalExtents, then the SetTraversalBoundary loop); only caller CGrid::AddClutter	apache-proto-check-g1	2026-12-14
0x24a0d0	0x219da0	CGrid::SetTraversalExtents: callers CGrid::GetIntersectBatch, CGrid::SetTraversalBoundary, CGrid::SetTraversalBoundaryOrdered agree	apache-proto-check-g1	2026-12-14
0x24a2d0	0x219fb0	CGrid::buildOrderedCellAtomList: caller CGrid::SetTraversalBoundaryOrdered agrees; 5 of 5 paired calls common	apache-proto-check-g1	2026-12-14
0x24a650	0x21a320	CGrid::GetNextCell: caller BuildNodeLocalLightList agrees	apache-proto-check-g1	2026-12-14
0x24a9f0	0x21a6b0	CGrid::gridAddNodeToGrids: callers CGrid::Update, CGrid::Insert agree; 4 of 6 paired calls common	apache-proto-check-g1	2026-12-14
0x24adf0	0x21ab00	CGrid::CGrid: caller CWorld::CWorld agrees; 1 of 1 paired calls common	apache-proto-check-g1	2026-12-14
0x24ae70	0x21abc0	CCell::IsCell: CCell vtable slot after FindChild(CNode*), same neighbours on both sides	apache-proto-check-g1	2026-12-14
0x24ae80	0x21abd0	CCell::GetMidPoint: caller CClutterList::Render agrees; 3 of 5 paired calls common	apache-proto-check-g1	2026-12-14
0x24af40	0x21ac90	CCell::RenderClutter: same 64-byte body, CClutterList::Render twice; second list at +232 (was +224); the slot after GetMidPoint	apache-proto-check-g1	2026-12-14
0x24af80	new	new CCell setter: a byte flag at +0x19 of both clutter lists; RenderWorld sets it 1 before, 0 after a cell's clutter	apache-proto-check-g1	2026-12-14
0x24b050	0x21ad80	CCell::~CCell: same vtable slot; 7 of 10 paired calls common	apache-proto-check-g1	2026-12-14
0x24b2d0	0x21afb0	CCell::UpdateBBox: same vtable slot; 1 of 1 paired calls common	apache-proto-check-g1	2026-12-14
0x24b300	0x21b030	CCell::CCell: caller CGrid::Create agrees; 4 of 11 paired calls common	apache-proto-check-g1	2026-12-14
0x24b5d0	0x21b340	CClutterAnimManager::UnRegisterEffector: caller CZSealBody::~CZSealBody agrees; 2 of 5 paired calls common	apache-proto-check-g1	2026-12-14
0x24b770	0x21b500	CClutterAnimManager::l_Tick: caller CClutterAnimManager::Tick agrees; 8 of 14 paired calls common	apache-proto-check-g1	2026-12-14
0x24ba60	0x21b860	CClutterAnimManager::ClutterTick: caller CClutter::Render agrees; 9 of 16 paired calls common	apache-proto-check-g1	2026-12-14
0x24be70	0x21bc20	CClutterAnimManager::TestCellMid: caller CClutterList::Render agrees; 4 of 9 paired calls common	apache-proto-check-g1	2026-12-14
0x24bfc0	0x21bde0	CClutterAnimManager::ClearEffectors: caller CMission::ReOpen_Unload1 agrees; 2 of 5 paired calls common	apache-proto-check-g1	2026-12-14
0x24c050	0x21be90	CClutterAnimManager::ClearAnimations: caller CMission::ReOpen_Unload1 agrees (others moved or inlined); 3 of 6 paired calls common	apache-proto-check-g1	2026-12-14
0x24c170	0x21bfd0	CClutterAnimManager::~CClutterAnimManager: caller CGrid::~CGrid agrees; 6 of 17 paired calls common	apache-proto-check-g1	2026-12-14
0x24c2c0	0x21c230	CClutterAnimManager::CClutterAnimManager: caller CGrid::ReadClutter agrees; 6 of 6 paired calls common	apache-proto-check-g1	2026-12-14
0x24c360	0x21c2d0	CClutterAnim::TickForce: caller CClutterAnimManager::ClutterTick agrees; 7 of 7 paired calls common	apache-proto-check-g1	2026-12-14
0x24c6e0	0x21c6d0	CClutter::Render: caller CClutterList::Render agrees; 11 of 12 paired calls common	apache-proto-check-g1	2026-12-14
0x24cb00	0x21caa0	CClutter::GetMatrix: callers CGrid::GetIntersectBatch, CGrid::GetIntersect, CGrid::GetAltitude agree (others moved or inlined); 5 of 5 paired calls common	apache-proto-check-g1	2026-12-14
0x24cbe0	0x21cb70	CClutter::Read: caller CGrid::ReadClutter agrees; 5 of 5 paired calls common	apache-proto-check-g1	2026-12-14
0x24cc90	0x21cc00	CClutter::CClutter: caller CGrid::ReadClutter agrees; 1 of 1 paired calls common	apache-proto-check-g1	2026-12-14
0x24cde0	0x21ccf0	CClutterList::Free: callers CCell::DeleteClutter x2 and ~CCell x2 on both sides	apache-proto-check-g1	2026-12-14
0x24cee0	0x21cd70	CClutterList::Render: called twice by CCell::RenderClutter (0x24af40) on both sides; GetMidPoint, TestCellMid, CClutter::Render in order	apache-proto-check-g1	2026-12-14
0x24d1c0	0x21cff0	CClutterList::Add: caller CCell::AddClutter agrees; 2 of 5 paired calls common	apache-proto-check-g1	2026-12-14
0x2562c0	0x21ca90	CMatrix::Multiply: the only copy of these bytes on each side; SOCOM 2 copy emitted with zNode code (caller BuildMTW), CClutter::Render inlines it	apache-proto-check-g1	2026-12-14
0x27e580	new	new CPipe helper: the fog test and RenderClutter call that SOCOM 1 RenderWorld had inline twice; calls 0x24af40 (RenderClutter)	apache-proto-check-g1	2026-12-14
0x2e4d10	0x217090	CPnt3D::operator-: the only copy of these bytes on each side; SOCOM 2 copy emitted with zSeal code (caller CheckDIShoot)	apache-proto-check-g1	2026-12-14
0x267660	0x2358a0	Particle::ReleaseInstance: callers Particle::Instance::Expire, Particle::Instance::~Instance agree (others moved or inlined); 3 of 4 paired calls common	apache-proto-check-g1	2026-12-14
0x267800	0x235a90	Particle::DestructionManager: caller zAnimDestructorTick agrees; 8 of 13 paired calls common	apache-proto-check-g1	2026-12-14
0x267a80	0x235cc0	Particle::Create3Sided: caller Particle::DestructionManager agrees; 16 of 19 paired calls common	apache-proto-check-g1	2026-12-14
0x268060	0x2363b0	Particle::CreateVisuals: caller Particle::Create3Sided agrees; 61 of 63 paired calls common	apache-proto-check-g1	2026-12-14
0x2697f0	0x237870	Particle::PullVisuals: caller Particle::DestructionManager agrees; 1 of 2 paired calls common	apache-proto-check-g1	2026-12-14
0x269930	0x237980	Particle::FlushDynTexList: caller CMission::ReOpen_Unload1 agrees; empties the same dyn-tex list vectors (+0, +12), now through the new helpers 0x2699e0 / 0x269960	apache-proto-check-g1	2026-12-14
0x269960	new	new helper: empty a pointer vector and free its buffer; FlushDynTexList and Close call it for the dyn-tex list's second vector (+12)	apache-proto-check-g1	2026-12-14
0x2699e0	new	new helper: empty a pointer vector and free its buffer; FlushDynTexList and Close call it for the dyn-tex list's first vector (+0)	apache-proto-check-g1	2026-12-14
0x269a60	0x237a10	Particle::Close: caller CMission::Close agrees; 4 of 18 paired calls common	apache-proto-check-g1	2026-12-14
0x269b10	0x237ba0	Particle::FreeNodePool: caller CMission::ReOpen_Unload1 agrees (others moved or inlined); 1 of 5 paired calls common	apache-proto-check-g1	2026-12-14
0x269ca0	0x237cf0	Particle::Tick: caller Particle::Open agrees; 2 of 2 paired calls common	apache-proto-check-g1	2026-12-14
0x269fa0	0x237ff0	Particle::Draw: caller CPipe::CAlpha::Render agrees; 3 of 9 paired calls common	apache-proto-check-g1	2026-12-14
0x26a240	0x238160	Particle::bufferPtrCompare: callers Particle::Draw, Particle::DrawPrep agree	apache-proto-check-g1	2026-12-14
0x26a270	0x238190	Particle::DrawFlush: caller CPipe::CAlpha::Render agrees; 4 of 4 paired calls common	apache-proto-check-g1	2026-12-14
0x26a350	0x238330	Particle::BufferElement::Draw: callers Particle::DrawRange, Particle::DrawFlush agree (others moved or inlined); 7 of 7 paired calls common	apache-proto-check-g1	2026-12-14
0x26a700	0x238710	Particle::BufferElement::DrawRotated: callers Particle::DrawRange, Particle::DrawFlush agree (others moved or inlined); 6 of 11 paired calls common	apache-proto-check-g1	2026-12-14
0x26ae20	0x238bf0	Particle::BufferElement::DrawXZ: callers Particle::DrawRange, Particle::DrawFlush agree (others moved or inlined); 13 of 17 paired calls common	apache-proto-check-g1	2026-12-14
0x26b490	0x2390d0	Particle::BufferElement::DrawStreaked: callers Particle::DrawRange, Particle::DrawFlush agree (others moved or inlined); 10 of 10 paired calls common	apache-proto-check-g1	2026-12-14
0x26bb20	0x239790	Particle::DrawPrep: caller CPipe::CAlpha::Render agrees; 5 of 5 paired calls common	apache-proto-check-g1	2026-12-14
0x26bd20	0x239b10	Particle::SetLensTint: called by Apply_LensEffects at the two places of SOCOM 1; slot after DrawPrep; only the flag store is left, the tint computation went to new 0x375280	apache-proto-check-g1	2026-12-14
0x26bd30	0x239b90	zqsort<PQ28Particle13BufferElement>: callers Particle::Draw, Particle::DrawPrep agree	apache-proto-check-g1	2026-12-14
0x26c0f0	0x239f20	Particle::Destruction_Instance::Tick: same vtable slot; 13 of 14 paired calls common	apache-proto-check-g1	2026-12-14
0x26c5b0	0x23a430	Particle::Destruction_Instance::Destruction_Instance: caller Particle::Destruction_Instance::Create agrees; 1 of 1 paired calls common	apache-proto-check-g1	2026-12-14
0x26c6c0	0x23a5a0	Particle::Instance::Render: same vtable slot; 9 of 9 paired calls common	apache-proto-check-g1	2026-12-14
0x26cd70	0x23ac50	Particle::Render: caller CPipe::RenderWorld agrees; SOCOM 1 list-iterator calls inlined	apache-proto-check-g1	2026-12-14
0x26ce20	0x23ad10	Particle::Instance::List::Tick: caller Particle::Tick agrees; 1 of 5 paired calls common	apache-proto-check-g1	2026-12-14
0x26d360	0x23b240	Particle::Instance::List::Uninit: caller Particle::Close agrees (others moved or inlined); 2 of 6 paired calls common	apache-proto-check-g1	2026-12-14
0x26d460	0x23b310	Particle::Instance::List::~List: caller __sinit_zparticle_instance.cpp agrees; 1 of 10 paired calls common	apache-proto-check-g1	2026-12-14
0x26d4d0	0x23b450	Particle::Props::GetOpacity: caller Particle::Instance::Render agrees	apache-proto-check-g1	2026-12-14
0x26d550	0x23b4e0	Particle::Props::GetScale: caller Particle::Instance::Render agrees	apache-proto-check-g1	2026-12-14
0x26d660	0x23b5d0	Particle::Props::GetColor: caller Particle::Instance::Render agrees; 1 of 1 paired calls common	apache-proto-check-g1	2026-12-14
0x26d850	0x23b7a0	Particle::Props::GetTexture: caller Particle::Instance::Render agrees	apache-proto-check-g1	2026-12-14
0x26d910	0x23b830	Particle::Props::DecRefCount: callers Particle::Instance::Expire, Particle::Instance::~Instance, Particle::Source::Tick +1 agree (others moved or inlined); 4 of 4 paired calls common	apache-proto-check-g1	2026-12-14
0x26d9d0	0x23b9f0	Particle::Props::Branch: callers zAnimParticleSourceTick, Particle::Source::ScaleSequenceAdd, Particle::Source::ScaleSequenceClear +4 agree; 4 of 8 paired calls common	apache-proto-check-g1	2026-12-14
0x26db60	0x23a290	CPnt4D copy constructor: the only copy of these bytes on each side, same file range; SOCOM 2 Branch calls it for Props +48	apache-proto-check-g1	2026-12-14
0x26db90	new	new vector<Particle::SequenceEntry<float>> copy constructor (zero, init<float> over the source range); Branch copies Props +28 with it	apache-proto-check-g1	2026-12-14
0x26dbe0	new	new vector<Particle::SequenceEntry<CPnt4D>> copy constructor (element 20 bytes, init<CPnt4D>); Branch copies Props +16 with it	apache-proto-check-g1	2026-12-14
0x26dc40	new	new vector<Particle::SequenceEntry<CTexHandle*>> copy constructor (zero, init<CTexHandle*>); Branch copies Props +4 with it	apache-proto-check-g1	2026-12-14
0x26dc90	0x23be90	Particle::Props::Create: callers DestructionManager, Source::Default on both sides; new(104), then the three vector_deleter ctors at +4, +16, +28	apache-proto-check-g1	2026-12-14
0x26dd40	new	returns FLT_MAX in $f0 (guess: std::numeric_limits<float>::max(), outlined); Props::Create calls it twice	apache-proto-check-g1	2026-12-14
0x26ddc0	0x23bfe0	vector_imp<SequenceEntry<CTexHandle*>>::init: called by the copy constructor of Props +4 (0x26dc40); SOCOM 1 Branch called it for +4	apache-proto-check-g1	2026-12-14
0x26e020	0x23c240	vector_imp<SequenceEntry<float>>::init: called by the copy constructor of Props +28 (0x26db90); SOCOM 1 Branch called it for +28	apache-proto-check-g1	2026-12-14
0x26e130	0x23b8d0	vector_imp<SE<tex>>::dtor: caller Particle::Props::DecRefCount agrees (others moved or inlined); 1 of 2 paired calls common	apache-proto-check-g1	2026-12-14
0x26e1a0	0x23b930	vector_imp<SE<CPnt4D>>::dtor: caller Particle::Props::DecRefCount agrees (others moved or inlined); 1 of 2 paired calls common	apache-proto-check-g1	2026-12-14
0x26e210	0x23b990	vector_imp<SE<float>>::dtor: caller Particle::Props::DecRefCount agrees (others moved or inlined); 1 of 2 paired calls common	apache-proto-check-g1	2026-12-14
0x26e280	0x23c4a0	vector_deleter<SequenceEntry<CTexHandle*>>::clear: callers TextureSequenceClear and the matching vector_imp destructor 0x26e130; now only size = 0 (copies told apart by callers)	apache-proto-check-g1	2026-12-14
0x26e290	0x23c4f0	vector_deleter<SequenceEntry<CPnt4D>>::clear: callers ColorSequenceClear and the matching vector_imp destructor 0x26e1a0; now only size = 0	apache-proto-check-g1	2026-12-14
0x26e2a0	0x23c540	vector_deleter<SequenceEntry<float>>::clear: callers ScaleSequenceClear and the matching vector_imp destructor 0x26e210; now only size = 0	apache-proto-check-g1	2026-12-14
0x26e2b0	0x23c590	Particle::Source::RenderBBox: callers Particle::Draw, Particle::DrawPrep agree; 1 of 4 paired calls common	apache-proto-check-g1	2026-12-14
0x26e310	0x23c610	Particle::Source::GetBBox: caller Particle::Source::RenderBBox agrees; 33 of 49 paired calls common	apache-proto-check-g1	2026-12-14
0x26e720	0x23ce00	Particle::Source::CheckExtents: caller Particle::Instance::Render agrees	apache-proto-check-g1	2026-12-14
0x26e8a0	0x23cf90	Particle::Source::Reset: caller CZAnim::State agrees	apache-proto-check-g1	2026-12-14
0x26e8b0	0x23cfa0	Particle::Source::SetActive: caller zAnimParticleSourceTick agrees	apache-proto-check-g1	2026-12-14
0x26e930	0x23d020	Particle::Source::Tick: caller Particle::Tick agrees; 22 of 26 paired calls common	apache-proto-check-g1	2026-12-14
0x26f480	0x23da50	Particle::Source::~Source: callers CZAnim::Unload, CZAnim::DeleteParticleSources, Particle::Source::List::Uninit agree (others moved or inlined); 6 of 13 paired calls common	apache-proto-check-g1	2026-12-14
0x26f690	0x23dc90	Particle::Source::Source: caller Particle::Source::Create agrees; 1 of 1 paired calls common	apache-proto-check-g1	2026-12-14
0x26f970	0x23dfa0	Particle::Source::TexturesAdd: caller zAnimParticleSourceTick agrees; 2 of 3 paired calls common	apache-proto-check-g1	2026-12-14
0x26f9b0	0x23e000	Particle::Source::Default: callers Particle::Source::Tick, Particle::Source::Source agree; 1 of 1 paired calls common	apache-proto-check-g1	2026-12-14
0x26fb60	0x23e1a0	Particle::Source::BuildDI: caller Particle::Source::EnableBBox agrees; 23 of 23 paired calls common	apache-proto-check-g1	2026-12-14
0x26ff50	0x23e570	Particle::Source::TexturesClear: caller zAnimParticleSourceTick agrees	apache-proto-check-g1	2026-12-14
0x26ff60	0x23e580	Particle::Source::Create: caller CZAnim::GetParticleSource agrees; 3 of 4 paired calls common	apache-proto-check-g1	2026-12-14
0x26ffc0	0x23e5e0	Particle::Source::List::Uninit: caller Particle::Close agrees (others moved or inlined); 2 of 5 paired calls common	apache-proto-check-g1	2026-12-14
0x270050	0x23e690	vector_imp<SE<tex>>::insert: caller Particle::Source::TextureSequenceAdd agrees; 5 of 6 paired calls common	apache-proto-check-g1	2026-12-14
0x270490	0x23ead0	vector_imp<SE<CPnt4D>>::insert: caller Particle::Source::ColorSequenceAdd agrees; 5 of 6 paired calls common	apache-proto-check-g1	2026-12-14
0x2709d0	0x23efe0	vector_imp<SE<float>>::insert: caller Particle::Source::ScaleSequenceAdd agrees; 5 of 6 paired calls common	apache-proto-check-g1	2026-12-14
0x270e10	0x23f420	Particle::Source::List::~List: caller __sinit_zparticle_source.cpp agrees; 1 of 10 paired calls common	apache-proto-check-g1	2026-12-14
0x54b8e0	0x482c40	__sinit_zparticle.cpp: between the grid and zparticle_buf initialisers on both sides; sets up the dyn-tex list global that FlushDynTexList and Close use	apache-proto-check-g1	2026-12-14
0x35d730	new	end() of a vector of 20-byte elements in new code (0x35d300..0x35d790); not zParticle's end<SequenceEntry<CPnt4D>> (whose only caller, Branch, inlines it)	apache-proto-check-g1	2026-12-14
0x364a20	0x237860	CMatrix::GetTranslate: the only copy of these bytes on each side; SOCOM 2 copy emitted elsewhere (caller new 0x4fd700)	apache-proto-check-g1	2026-12-14
removed	0x214c10	CGrid::NodeGetAltitude: merged into NodeGetIntersect 0x245e30 (GetAltitude calls it at the same three places)	apache-proto-check-g1	2026-12-14
removed	0x23bce0	vector_deleter<SequenceEntry<CPnt4D>> ctor: inlined into the new copy constructor 0x26dbe0 (the unsure pair with 0x26db90 is wrong: that is the float vector's copy constructor)	apache-proto-check-g1	2026-12-14
removed	0x23bd40	vector_deleter<SequenceEntry<CTexHandle*>> ctor: inlined into the new copy constructor 0x26dc40	apache-proto-check-g1	2026-12-14
removed	0x23bcb0	vector_imp<SequenceEntry<CPnt4D>>::end: its only caller Branch inlines it; the exact pair with 0x35d730 (equal bytes, other code) is dropped	apache-proto-check-g1	2026-12-14
```

## New and removed

New in these lists, with what they do and a proposed name where one is plain (all names are guesses
for the user's review):

| SOCOM 2 | what it does | proposed name (basis) |
|---|---|---|
| 0x249f40 | builds two points from a four-float rectangle, calls `SetTraversalExtents`, then runs `SetTraversalBoundary`'s cell loop; only caller `CGrid::AddClutter` | `CGrid::SetTraversalBoundary` overload for a rectangle (guess, by its body and neighbours) |
| 0x24af80 | stores its byte argument at +0x19 of both clutter lists of a cell | none (a `CCell` setter; guess `SetClutterFlag`) |
| 0x27e580 | for one cell: fog test of its midpoint (`GetBBox`, `Interp`, `TestFOG`), first-visual check, then `RenderClutter`; called once by `RenderWorld` | none (a `CPipe` helper; guess `RenderCellClutter`) |
| 0x269960, 0x2699e0 | empty a pointer vector and free its buffer (swap with an empty vector); `FlushDynTexList` and `Close` call one for each vector of the dyn-tex list | none (an inline helper, outlined) |
| 0x26db90, 0x26dbe0, 0x26dc40 | the copy constructors of the three sequence vectors (float, `CPnt4D`, `CTexHandle*`): zero the vector, then `init` over the source's range; `Branch` calls them for `Props` +28, +16, +4 | `std::vector<SE<T>>::vector(const vector&)` (by body and member offsets) |
| 0x26dd40 | returns FLT_MAX in `$f0`; `Props::Create` calls it twice | `std::numeric_limits<float>::max()` (guess, by the constant) |
| 0x35d730 | `end()` of a vector of 20-byte elements, inside a vector family of new code (0x35d300..0x35d790, reached from 0x359460) | for whoever owns that code |

Really removed: `CGrid::NodeGetAltitude` (merged into 0x245e30), `CClutterAnim::~CClutterAnim`
(inlined into `ClearAnimations`, which `~CClutterAnimManager` now calls), `__vector_pod::cap`,
`Particle::DrawOne` and `Particle::Flush` (inlined into `Draw`), `CPnt4D::Sub` (inlined into
`Destruction_Instance::Tick`), `CPnt4D::CPnt4D()` (see below), and the sequence-vector helpers:
`begin`/`end`/`alloc` of the three types, the three `vector_deleter(const allocator&)` constructors
(inlined into the new copy constructors; two of them were the `unsure` partners of 0x26db90 and
0x26dc40), the three `vector` and three `vector_deleter` destructors (inlined into the
`vector_imp` destructors and `insert`), the three `swap`s (inlined into `insert`) and
`end<SE<CPnt4D>>` 0x23bcb0 (its only caller `Branch` inlines it).

`CPnt4D::CPnt4D()` (SOCOM 1 0x23a2e0) is an 8-byte trivial constructor with 115 functions of the same
bytes in SOCOM 1; SOCOM 2's 0x22f980 has the same bytes and is called by `Props::Create` for the
`CPnt4D` at +48, but also by array constructors of other classes in five static initialisers. Twins
undecidable: it stays removed, only the name of 0x22f980 is in doubt.

## Still unsure

None.

## Findings outside these lists

- **SOCOM 2 0x24b430 is `zdb::CDynTexList::~CDynTexList`** (SOCOM 1 0x21b190, `ztex_dyn.cpp`):
  `__sinit_zparticle.cpp` registers it for the dyn-tex list global on both sides (SOCOM 1 0x21b190
  for 0x4f1bd0, SOCOM 2 0x24b430 for 0x5901a0), and it destroys two vectors at +0 and +12, then
  `this`, as SOCOM 1's does. The tool pairs 0x21b190 with 0x24b4f0 (deviating 0.625,
  `caller-mismatch`), which destroys a single vector and is called only by 0x27fff0: wrong. For the
  zTexture check, together with its two `unsure` vector destructors (0x21b220 with 0x357220,
  0x21b2b0 with 0x27fff0), whose callers do not fit either.
- **0x245e30** (new in the map, the slot before zGrid's first function) is settled above as
  `NodeGetIntersect`. It calls two more new functions, 0x254fb0 and 0x257b90, not checked here.
- Hint for the zSeal check: SOCOM 1 `CSealCtrl::ComputeVisibility` (0x2bfe90, removed) and SOCOM 2
  new 0x33cc40 both open with `SortNearToFar`, then `GetMaterial` and `_saturate<f>`; 0x33cc40 may
  be its successor (396 against 1752 bytes, not checked).

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 21 | 20 (5 flagged ones confirmed: `IsCell` by its vtable slot; `CMatrix::Multiply`, `CPnt3D::operator-`, `CMatrix::GetTranslate` and the `CPnt4D` copy constructor are each the only function of their bytes on each side, emitted by another file in SOCOM 2) | 1 (0x35d730 with `end<SE<CPnt4D>>`: equal bytes, another vector's code) |
| deviating | 142 | 142 | 0 |
| unsure | 3 | 0 | 3 (0x27e580, 0x26db90, 0x26dc40, all split) |
| new | 11 | 6 | 5 (missed pairs: `RenderClutter`, `SetLensTint`, the three sequence `clear`s) |
| removed | 30 | 25 | 5 (missed pairs: `NodeGetIntersect`, `SetLensTint`, the three `clear`s) |

- Sample: 30 sampled rows (zGrid 15, zParticle 15), 0 wrong.
- Cross-check: 166 committed pairs compared (every paired row of the two modules) by callers,
  loaded addresses and calls through the map; 78 differences looked at; 4 pairs wrong inside the
  modules (the 3 `unsure` rows and the exact 0x35d730), 1 outside (`~CDynTexList`, above). The
  differences are callers that now inline the function or call a new outlined copy, SOCOM 1 helper
  calls (list iterators, `vector_pod::data`, `compile_assert`) that SOCOM 2 inlines, and new callers
  (`AddClutter` walking cells, `PostComputeNextPosition` calling `GetNearestIntersect`).

What misled it:

- **Inlining moved both ways.** The newer compiler inlines the small template helpers and some game
  functions (`DrawOne`, `Flush`, `~CClutterAnim`) and outlines others (the vector copy constructors,
  `RenderWorld`'s per-cell code). The tool then gave a new outlined function the name of the small
  helper called at the same place: two of the three `unsure` rows (a 76-byte copy constructor named
  after a 20-byte `vector_deleter` constructor, one of them of the wrong element type) and 0x27e580
  (named `RenderClutter`, which it calls).
- **Merged and shrunk functions.** `NodeGetIntersect` absorbed `NodeGetAltitude`; `SetLensTint` and
  the three `clear`s shrank to one or two instructions. The tool left them new and removed, although
  the call places in paired callers (three in `GetIntersect`, two in `Apply_LensEffects`, one in each
  `*SequenceClear`) decide them; the `clear`s are byte-identical copies told apart only by callers.
- **Equal bytes, other template instance.** An `end()` of 20-byte elements exists once on each side,
  but SOCOM 2's belongs to new code; with no caller in common the exact class was taken on bytes alone.
- Similarity: every `below-line` pair was right, down to 0.122; structure (callers, call order,
  vtable slots, member offsets) carried all of them.
