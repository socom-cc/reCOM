# Stage 2: the game module zNode (2026-12-14)

List `gamez/zNode`, unsplit (list a), made with
`python tools/release/compare.py --lane apache-proto --lists gamez/zNode` (sheet with
`--sheet gamez/zNode --list a`) at HEAD 1d6a45c0. The pairing is the lane's map
(`compare.py --lane apache-proto`, see `comparison-start.md`). Checked by `apache-proto-check-g6`,
who did not write the tool. Rows as the map has them:

| module | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| zNode | 35 | 177 (125 `below-line`) | 7 | 68 | 9 | 219 uncertain (9 of them unplaced new rows placed in the list), 15 sampled of 166 |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g6/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- call lists were compared through the map. For each pair, every paired caller's two call lists
  were aligned with the pair masked, to see whether SOCOM 1's call falls on the same call place;
- vtables were read slot by slot, with RTTI names (vtable +0 to typeinfo to name); 17 `zdb`
  vtables pair by name;
- the static initialisers' registered (object, destructor) pairs were traced.

Ghidra was not needed. Every committed pair of the module was cross-checked, not only the sample.

## What changed between SOCOM 1 and SOCOM 2

- **A new `CNode` virtual.** Slot +0x2c (0x25b240) is new in the nine vtables of the `CNode`
  family: `CNode`, `CCamera`, `CCell`, `CLensFlare`, `CLight`, `CLightMap`, `CModel`,
  `CRenderMap`, `CWorld`. The later slots shift by 4; all others pair one to one. It finds a child
  by name (+0x90) from an index.
- **The newer compiler's out-of-line helpers.**
  - Iterator, begin and end helpers of the child vector: 0x258b10..0x258c20, 0x259c50, 0x259c60,
    0x25f420, 0x25f430.
  - One-instruction stubs: 0x2562d0..0x256300, 0x25ad80, 0x25d760, 0x25e1a0.
  - Per-type vector constructors, clears, swaps and destructors (0x261d80..0x262050, 0x2621a0,
    0x2621e0) where SOCOM 1 called the shared `vector_pod<unsigned>` helpers.
  - Constructor wrappers: 0x264c80, 0x2666e0.

  Some library code went the other way: three `find<CModel**,CModel*>` copies,
  `compressed_pair::first` and the `__vector_deleter<CTickLight>` destructor are inlined.
- **Code split out of large functions.**
  - `CNode::Read`'s "children" loop (0x2568c0) and `_Copy`'s parameter copy (0x258140).
  - `~CNode`'s DI release loop (0x2593b0).
  - The models loop of `LoadAssetLib_PS2` (0x25eae0).
  - The remove loops of `CModel::Create` and `~CModel` (0x2571e0, 0x25e050).
  - `UpdateBBoxFromDI`'s box transform (0x25dc20), `LoadWorld`'s camera matrix (0x264630),
    `CRipple::Tick`'s vertex loop (0x267360).
  - Lookups in `AddTextureAssetCharacter`, `AddTexture` and `AddModel` (0x2628d0, 0x2661d0,
    0x266260).

  `FilterMissionFolder` is inlined into `CSaveLoad::Load`.
- **New behaviour.**
  - The zAnim command REMOVE_DECALS: register 0x2603a0, parse 0x260320, tick 0x260270. It is
    registered from `HUDRegisterCommands`, which now also calls `CWind::RegisterAnimCommands`.
  - A 2-bit node field in byte +0x5a, set over a subtree (0x258900, 0x259c70).
  - Passes over the asset list 0x590120:
    - library textures (0x2636f0, for `CMission::ReOpen_Load` and `testLoad`);
    - dynamic textures to a `CDynTexList` (0x265c10, 0x2664a0);
    - the menu's libraries (0x265d70).
  - A `GetIntersects` variant with a flag (0x2632f0).
  - A per-child record built in `AddChild` (0x2646f0, 0x264970).
  - A current-world getter (0x260440).
  - `EmptyAssetRecycleBin` (0x266fc0) is now `CAssetList::Clear` of the bin list 0x590100.
    `UnloadTheWorld` also calls a new archive closer, 0x205790.
- **Template code that moved.**
  - `CBBox::Normalize` is now emitted beside `CBBox::Build`, in the fts_mission range (0x2221e0).
  - `RTPool<CTextureFX>::GetNext` went to the zVisual range (0x37e010). The pooled `CTextureFX` is
    now 28 bytes (was 16), and `ScrollTexture` reaches it through the new 0x37db90.
  - `UnpackVertex` is gone: `CVisual::ApplyDecal` calls `CMatrix::Transform` at its places.

## The 0.70 line

The deviating pairs of the module, every one checked (call places, calls, vtable slots,
registrations):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 50 | 49 | 1 (0x25dc20 at 0.101, a box transform paired with `CBBox::Normalize`) |
| 0.30 to 0.50 | 44 | 44 | 0 |
| 0.50 to 0.70 | 31 | 31 | 0 |
| 0.70 and above, sampled | 5 | 5 | 0 |
| 0.70 and above, all (cross-check) | 52 | 52 | 0 |

Low similarity measured the compiler change, not identity. The lowest right pair is
`CNode::TransformToWorld` at 0.085 (16 of 20 call places agree), and 124 of the 125 pairs below the
line are right. The one wrong pair is a `weak` pair: one caller, no shared calls. Its SOCOM 2 side
is code split out of that caller, and the real `Normalize` moved to another unit.

The tool's errors gather outside the deviating class:

- `unsure`: 7 rows, 6 wrong. Each real partner was a `new` row nearby. Split-out code took the
  tool's pick.
- `new` and `removed`: 12 missed pairs. They are found by call places, registrations, or bodies
  that moved to another unit.

## Checked rows

Every uncertain row of the list has its verdict and reason in [Settled pairs](#settled-pairs).
Confirmed pairs give:

- the call places that agree ("k of m SOCOM 1 call places agree": SOCOM 1's call sits at the same
  place among the paired calls of the paired SOCOM 2 caller);
- the paired calls both sides share;
- or the vtable slot or registration.

"Missed pair" marks a new or removed row that pairs with another row. A wrong pair is written as a
`new` line for its SOCOM 2 side plus the line of the real pair.

The sampled deviating rows (15), all confirmed: 0x256080, 0x257930, 0x259a30, 0x25a590, 0x25a7c0,
0x25a9d0, 0x25b3b0, 0x25e220, 0x25f450, 0x262ff0, 0x263420, 0x263d50, 0x2662f0, 0x267090, 0x54b7b0.

The block also settles rows outside the module that settle rows of this list:

- 0x2221e0 (`CBBox::Normalize`);
- 0x37e010 (`RTPool<CTextureFX>::GetNext`);
- 0x54e930 (`__sinit_vis_main.cpp`);
- 0x265870 with 0x325820 (`~CProjectedMapVector`);
- the missed library pairs 0x25bd90 and 0x25cdd0.

## Settled pairs

```
release	prototype	basis	checker	date
0x205790	new	closes the archive pair 0x563380/0x56338c (CZAR::Close) and clears bit 2 of 0x563452; a new call in UnloadTheWorld, in the zArchive range; the tool's pair with EmptyAssetRecycleBin is wrong	apache-proto-check-g6	2026-12-14
0x256010	0x226a70	CNode::TransformToWorld: 16 of 20 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x256080	0x226b20	CNode::BuildMTW: sampled; 22 of 25 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g6	2026-12-14
0x2562d0	new	stub `j sceVu0UnitMatrix` (an inline matrix helper now out of line); caller BuildMTW	apache-proto-check-g6	2026-12-14
0x2562e0	new	returns a0 (an inline conversion now out of line); caller BuildMTW	apache-proto-check-g6	2026-12-14
0x2562f0	new	returns a0, as 0x2562e0; caller BuildMTW	apache-proto-check-g6	2026-12-14
0x256300	new	returns a0, as 0x2562e0; caller BuildMTW	apache-proto-check-g6	2026-12-14
0x256430	0x226da0	CNode::CreateInstance(CSaveLoad&): its SOCOM 1 call place agrees; 9 of 12 paired calls common	apache-proto-check-g6	2026-12-14
0x2565c0	0x226f40	CNode::Read(CSaveLoad&): 4 vtable slots; 24 of 29 paired calls common	apache-proto-check-g6	2026-12-14
0x2568c0	new	the "children" key loop split out of CNode::Read (OpenKey "children", Read(CSaveLoad&, CNode*) per child, CloseKey)	apache-proto-check-g6	2026-12-14
0x2569d0	0x227240	CNode::ReadDataBegin: 2 of 3 SOCOM 1 call places agree; 16 of 16 paired calls common	apache-proto-check-g6	2026-12-14
0x256bc0	0x2273d0	CNode::Read(CSaveLoad&, CNode*): 3 of 4 SOCOM 1 call places agree; 19 of 21 paired calls common	apache-proto-check-g6	2026-12-14
0x256f20	0x227720	CModel::Read: vtable slot; 8 of 10 paired calls common	apache-proto-check-g6	2026-12-14
0x257040	0x227850	CModel::Create: missed pair; called by the models loop 0x25eae0 of LoadAssetLib_PS2, its only SOCOM 1 caller; calls AddModel and the remove_copy path as before (find inlined); 292 bytes (was 296), operations 0.78	apache-proto-check-g6	2026-12-14
0x257170	new	stores a1 at +0xd8; caller CModel::Create 0x257040	apache-proto-check-g6	2026-12-14
0x257180	new	stores zero at +0xc; caller CModel::Create	apache-proto-check-g6	2026-12-14
0x257190	new	returns the asset list 0x590120; caller CModel::Create	apache-proto-check-g6	2026-12-14
0x2571a0	new	erase wrapper (vector_pod<unsigned>::erase); caller CModel::Create	apache-proto-check-g6	2026-12-14
0x2571e0	new	remove loop over the model vector (remove_copy 0x2572f0, find inlined); caller CModel::Create	apache-proto-check-g6	2026-12-14
0x2572c0	new	begin() of a vector (+8); caller CModel::Create	apache-proto-check-g6	2026-12-14
0x2572d0	new	end() of a vector (+8 plus 4 * size); caller CModel::Create	apache-proto-check-g6	2026-12-14
0x2572f0	0x2279b0	remove_copy<CModel**,CModel**,CModel*>: missed pair; called by the remove loops of CModel::Create (0x2571e0) and ~CModel (0x25e050), SOCOM 1's two places	apache-proto-check-g6	2026-12-14
0x257360	0x2279f0	CNodeVector::Remove: 4 of 6 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g6	2026-12-14
0x2574b0	0x227aa0	CNodeVector::Exists: 1 of 2 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x257540	new	element access through vector_pod<unsigned>::at; 7 new zVisual callers (0x37e870..0x380ab0)	apache-proto-check-g6	2026-12-14
0x257590	0x227ae0	CNodeVector::GetNode: its SOCOM 1 call place agrees; 1 of 1 paired calls common	apache-proto-check-g6	2026-12-14
0x2576a0	0x227bb0	CDIVector::Exists: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x257730	0x227bf0	CVisualVector::Exists: 4 of 4 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x2577c0	0x227c30	CModelVector::GetModel: 2 of 6 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x257930	0x227d50	CNodeUniverse::GetIndex: sampled; its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x2579a0	0x227da0	CNodeUniverse::RemoveNode: the only caller is ~CNode on both sides, and it is the one universe call in that block	apache-proto-check-g6	2026-12-14
0x257a00	0x227de0	CNodeUniverse::AddNode: its SOCOM 1 call place agrees; 3 of 3 paired calls common	apache-proto-check-g6	2026-12-14
0x257a90	0x227e90	CLightMapVector::Exists: 1 of 2 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x257d40	0x227f10	CNode::InheritRegionMasks: its SOCOM 1 call place agrees; 1 of 2 paired calls common	apache-proto-check-g6	2026-12-14
0x257f00	0x2280a0	CNode::SetBlendMode: its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x258110	0x228290	CLight::SetActive: 3 vtable slots	apache-proto-check-g6	2026-12-14
0x258140	new	the node-parameter copy split out of CNode::_Copy (InitNodeParams, two _strdup with "node_main.cpp", SetModel)	apache-proto-check-g6	2026-12-14
0x2583c0	0x2283b0	CNode::FindMeshTextures: its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x2585e0	0x228580	CNode::SetDescendantVisuals: 6 of 6 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x258770	0x2286c0	CNode::SetDescendantDI: 7 of 7 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x258900	new	sets the 2-bit field in byte +0x5a on a node and its children (child vector +0x68); callers CCharacterType::Acquire, CZKit::InitItemModel	apache-proto-check-g6	2026-12-14
0x258b10	new	iterator == (child-vector iterator helpers of the node walks 0x258900, 0x259c70, SetDynamic, SetDynamicLight, SetUseParentBBoxTree, SetNodeEx)	apache-proto-check-g6	2026-12-14
0x258b30	new	iterator pre-increment; same family as 0x258b10	apache-proto-check-g6	2026-12-14
0x258b50	new	iterator copy; same family	apache-proto-check-g6	2026-12-14
0x258b60	new	iterator !=; same family	apache-proto-check-g6	2026-12-14
0x258b80	new	end() of a vector (+8 plus 4 * size); same family	apache-proto-check-g6	2026-12-14
0x258ba0	new	iterator post-increment; same family	apache-proto-check-g6	2026-12-14
0x258bc0	new	iterator copy (second type); same family	apache-proto-check-g6	2026-12-14
0x258bd0	new	returns a0+0x68 (the child vector); callers 0x258900, find_node, 0x2d5310	apache-proto-check-g6	2026-12-14
0x258be0	new	returns a0 (iterator conversion); same family	apache-proto-check-g6	2026-12-14
0x258bf0	new	sets the 2-bit field in byte +0x5a on one node; caller 0x258900	apache-proto-check-g6	2026-12-14
0x258c10	new	iterator dereference; same family	apache-proto-check-g6	2026-12-14
0x258c20	new	begin() of a vector (+8); same family	apache-proto-check-g6	2026-12-14
0x258c30	0x228810	CNode::ScrollTexture: 1 of 2 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x258d90	0x228960	CNode::RemoveDecals: 2 of 2 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g6	2026-12-14
0x258ee0	new	CMesh::ApplyDecal helper: the node's world matrix by CStack::Multiply over GetMesh / GetSubMesh; a local static matrix registered with __register_global_object	apache-proto-check-g6	2026-12-14
0x2590f0	0x228a60	CNode::ApplyDecal: 3 of 3 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g6	2026-12-14
0x2593b0	new	~CNode's DI release loop put out of line (guess name DeleteDIs); the tool's pair with CModel::Release is wrong	apache-proto-check-g6	2026-12-14
0x259530	0x228d70	CNode::SetApplyClutterFlag: its SOCOM 1 call place agrees; 1 of 5 paired calls common	apache-proto-check-g6	2026-12-14
0x2595f0	0x228f30	CNode::SetApplyMultipassEffects: its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x259700	0x2290f0	CNode::SetApplyDecals: its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x259810	0x2292b0	CNode::SetUseParentBBoxTree: its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x259a30	0x229430	CNode::SetDynamicLight: sampled; 6 of 8 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x259c50	new	iterator from a pointer (stores *a2); node-walk helper	apache-proto-check-g6	2026-12-14
0x259c60	new	returns +8 (vector data); node-walk helper	apache-proto-check-g6	2026-12-14
0x259c70	new	recursive child walk like 0x258900, over the same iterator helpers; caller zAnim command 0x1e1fe0	apache-proto-check-g6	2026-12-14
0x259e90	0x229560	CNode::SetDynamic: 7 of 10 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x25a390	0x229950	CNode::~CNode: vtable slot; 5 of 9 SOCOM 1 call places agree; 3 of 14 paired calls common	apache-proto-check-g6	2026-12-14
0x25a610	0x229cd0	CLightMap::SetTexture: 3 of 4 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g6	2026-12-14
0x25a7c0	0x229e60	CLightMap::CLightMap: sampled; 3 of 3 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g6	2026-12-14
0x25a8a0	0x229fa0	CLight::UpdateBBox: 3 vtable slots; 1 of 1 paired calls common	apache-proto-check-g6	2026-12-14
0x25a9d0	0x22a120	CLightMap::_Copy: sampled; 2 vtable slots; 4 of 11 paired calls common	apache-proto-check-g6	2026-12-14
0x25ac20	0x22a4b0	CNode::Rendered: 5 of 6 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x25ac80	0x22a4d0	CNode::GetRadius: 1 of 3 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x25acf0	0x22a540	CNode::GetRadiusSq: its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x25ad80	new	stub `j CMatrix::ToQuat`; 5 zAnim callers	apache-proto-check-g6	2026-12-14
0x25af60	0x22a7a0	CNode::SetNodeEx: 5 of 6 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x25b130	0x22a8a0	CNode::FindChild(CNode*, bool): 9 vtable slots	apache-proto-check-g6	2026-12-14
0x25b240	new	new CNode virtual at +0x2c (in 9 vtables): finds a child by name (+0x90) from an index with strlen / strcmp; the later slots shift by 4	apache-proto-check-g6	2026-12-14
0x25b3b0	0x22a980	CNode::FindChild(const char*, bool): sampled; 9 vtable slots; 3 of 3 paired calls common	apache-proto-check-g6	2026-12-14
0x25b7b0	0x22ad30	CNode::DeleteVisuals: its SOCOM 1 call place agrees; 2 of 2 paired calls common	apache-proto-check-g6	2026-12-14
0x25b8d0	0x22ae10	CNode::DeleteVisual: its SOCOM 1 call place agrees; 3 of 3 paired calls common	apache-proto-check-g6	2026-12-14
removed	0x22b220	compressed_pair_imp<allocator<const void*>,...>::first: inlined; SetParentHasVisuals, its only caller, has no call at that place	apache-proto-check-g6	2026-12-14
0x25bc30	0x22b0a0	CNode::SetParentHasVisuals: 4 of 4 SOCOM 1 call places agree; 3 of 6 paired calls common	apache-proto-check-g6	2026-12-14
0x25bd90	0x178090	__list_deleter<const void*>::~__list_deleter: missed pair (outside the module); at its SOCOM 1 place in CZWeapon::DestroyMarkList; erase then delete; operations 0.90; its other SOCOM 1 callers now inline it to erase	apache-proto-check-g6	2026-12-14
0x25be40	0x22b260	CNode::_Copy: 6 vtable slots; 1 of 2 SOCOM 1 call places agree; 20 of 36 paired calls common	apache-proto-check-g6	2026-12-14
0x25c440	0x22b9b0	CNode::CNode: 21 of 24 SOCOM 1 call places agree; 3 of 6 paired calls common	apache-proto-check-g6	2026-12-14
0x37e010	0x22c250	RTPool<CTextureFX>::GetNext: missed pair (zVisual range); remove_if<binder2nd> then new, as before; ScrollTexture reaches it through the new 0x37db90; the pooled CTextureFX is 28 bytes (was 16), its constructor inlined	apache-proto-check-g6	2026-12-14
0x25ccb0	0x22c210	std::remove_copy<CVisual**,CVisual**,CVisual*>: its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x25cdd0	0x1722f0	__vector_imp<CTickLight>::~__vector_imp: missed pair (database.cpp's removed row); at its SOCOM 1 place in UnloadTheWorld's clear-by-swap, now inside 0x4afda0 (clear 0x25ce40, inline swap, then this with flag 0); the __vector_deleter destructor 0x1731b0 is inlined into it	apache-proto-check-g6	2026-12-14
0x25ce50	0x22c2d0	CTickLightList::~CTickLightList: the node_main static initialiser registers it for the tick-light list 0x590078 (SOCOM 1: 0x4f1aa8); the __vector_deleter destructor is now inlined	apache-proto-check-g6	2026-12-14
0x25cf80	0x22c3f0	CNode::Delete: 11 of 18 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g6	2026-12-14
0x25d200	0x22c650	CNode::CreateInstance(const char*, const CPnt3D*, const CQuat*): 3 of 3 SOCOM 1 call places agree; 6 of 7 paired calls common	apache-proto-check-g6	2026-12-14
0x25d330	0x22c780	CNode::CreateInstance(CModel*, const CPnt3D*, const CQuat*): 9 of 11 SOCOM 1 call places agree; 5 of 7 paired calls common	apache-proto-check-g6	2026-12-14
0x25d450	0x22c8b0	CNode::GetSubMesh: 4 of 5 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g6	2026-12-14
0x25d4d0	0x22c930	CNode::GetMesh: 6 of 6 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x25d520	0x22c9a0	CNode::ComputeFacadeMatrix: its SOCOM 1 call place agrees; 10 of 10 paired calls common	apache-proto-check-g6	2026-12-14
0x25d760	new	getter of +0x64; callers CZSealBody::GetReticuleAction, CNodeAction::GetAction, CZSealBody::CheckDIShoot, CTMap::Tick	apache-proto-check-g6	2026-12-14
0x25d770	0x22cc10	CNode::UpdateBBox: 5 vtable slots; 1 of 1 paired calls common	apache-proto-check-g6	2026-12-14
0x25d7a0	0x22cc90	CNode::UpdateBBoxFromDI: 9 vtable slots; 2 of 4 paired calls common	apache-proto-check-g6	2026-12-14
0x25dc20	new	box transform split out of CNode::UpdateBBoxFromDI: copies the 8 corners (PNT3D =), CBBox8::Build, CMatrix::Transform, then min/max; the tool's pair with CBBox::Normalize is wrong	apache-proto-check-g6	2026-12-14
0x2221e0	0x22d110	CBBox::Normalize: missed pair (fts_mission range); the same three-axis min/max swap, 104 bytes, the only such body on each side; now emitted beside CBBox::Build; callers CPipe::RenderNode, BuildNodeLocalLightList, HandleSmokeAndGas	apache-proto-check-g6	2026-12-14
0x25de40	0x22d180	CModel::Release: missed pair; called at Release's place by ~CNode and ~CZSealBody, the two SOCOM 1 callers; 96 bytes (was 92), operations 0.81	apache-proto-check-g6	2026-12-14
removed	0x22d3e0	find<CModel**,CModel*>, ~CModel's copy: inlined into ~CModel's remove loop 0x25e050	apache-proto-check-g6	2026-12-14
0x25dea0	0x22d1e0	CModel::~CModel: vtable slot; 5 of 11 paired calls common	apache-proto-check-g6	2026-12-14
0x25e050	new	~CModel's removal of the model from the list 0x59012c (remove_copy 0x2572f0, then erase)	apache-proto-check-g6	2026-12-14
0x25e1a0	new	stub `j CModelVector::GetModel` on a0+8; caller ~CModel	apache-proto-check-g6	2026-12-14
0x25e1b0	0x22d410	CModel::CModel: 3 of 3 paired calls common	apache-proto-check-g6	2026-12-14
0x25e220	0x22d4a0	CWorld::Read: sampled; vtable slot; 5 of 5 paired calls common	apache-proto-check-g6	2026-12-14
0x25e310	0x22d560	CSaveLoad::Load: its SOCOM 1 call place agrees; 45 of 51 paired calls common	apache-proto-check-g6	2026-12-14
removed	0x227980	find<CModel**,CModel*>, CModel::Create's copy: inlined into Create's remove loop 0x2571e0	apache-proto-check-g6	2026-12-14
0x25eae0	new	the "models" loop split out of CSaveLoad::LoadAssetLib_PS2; calls CModel::Create 0x257040 and AddModel 0x2667e0; the tool's pair with CModel::Create is wrong	apache-proto-check-g6	2026-12-14
0x25ebe0	0x22dcd0	CSaveLoad::LoadPalettes_PS2: its SOCOM 1 call place agrees; 8 of 8 paired calls common	apache-proto-check-g6	2026-12-14
0x25ed20	0x22dde0	CSaveLoad::LoadTextures_PS2: its SOCOM 1 call place agrees; 13 of 13 paired calls common	apache-proto-check-g6	2026-12-14
0x25ef00	0x22df80	CSaveLoad::LoadAssetLib_PS2: its SOCOM 1 call place agrees; 27 of 31 paired calls common	apache-proto-check-g6	2026-12-14
removed	0x22e400	FilterMissionFolder: inlined into CSaveLoad::Load, its only caller	apache-proto-check-g6	2026-12-14
0x25f1a0	0x22e2a0	find_node: the only caller CSaveLoad::Load agrees; recursive, compares the name at +0x90 with strcasecmp as before	apache-proto-check-g6	2026-12-14
0x25f420	new	getter of +0x90 (the node name); caller find_node	apache-proto-check-g6	2026-12-14
0x25f430	new	end() of a vector; caller find_node	apache-proto-check-g6	2026-12-14
0x25f4f0	0x22e630	CRenderMap::Update: the only caller CPipe::RenderWorld agrees (same block); 15 of 17 paired calls common	apache-proto-check-g6	2026-12-14
0x25fcc0	0x22ef10	CRenderMap::CRenderMap: 2 of 3 SOCOM 1 call places agree; 17 of 17 paired calls common	apache-proto-check-g6	2026-12-14
0x260130	0x22f430	SetMaterial: its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x260270	new	the REMOVE_DECALS command tick, registered by 0x2603a0	apache-proto-check-g6	2026-12-14
0x2603a0	new	registers the zAnim command REMOVE_DECALS (parse 0x260320, tick 0x260270); caller HUDRegisterCommands	apache-proto-check-g6	2026-12-14
0x2603d0	new	string copy (_strdup with "node_world.cpp"); caller CSaveLoad::Load	apache-proto-check-g6	2026-12-14
0x260440	new	returns the current CWorld (-0x650c(gp), set by the CWorld constructor); caller CSealCtrlAi::PrePostTick	apache-proto-check-g6	2026-12-14
0x2604d0	0x22f5e0	CWind::TickGoal: its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x260670	0x22f790	CWind::Tick: its SOCOM 1 call place agrees; 7 of 7 paired calls common	apache-proto-check-g6	2026-12-14
0x260cb0	0x22fdb0	CWind::CmdParseWind: RegisterAnimCommands registers it with "WIND" on both sides	apache-proto-check-g6	2026-12-14
0x261610	0x230710	CWind::RegisterAnimCommands: equal bytes; registers "WIND" with CmdParseWind and CmdTickWind; its caller is now HUDRegisterCommands 0x224a60	apache-proto-check-g6	2026-12-14
0x261640	0x230740	CTextureAssetCharacters::CTextureAssetCharacters: 2 of 2 SOCOM 1 call places agree; 6 of 9 paired calls common	apache-proto-check-g6	2026-12-14
0x261760	0x2308f0	CTextureAssetCharacters::TestFOV: the only caller is the list's TestFOV on both sides	apache-proto-check-g6	2026-12-14
0x261a90	0x230b60	CTextureAssetCharacterList::TestFOV: the only caller CPipe::RenderWorld agrees	apache-proto-check-g6	2026-12-14
0x261c50	0x230d70	CWorld::ClearShadowList: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x261d80	new	vector destructor of the shadow list, a per-type copy where SOCOM 1 used the shared vector_pod<unsigned> helpers; caller ClearShadowList	apache-proto-check-g6	2026-12-14
0x261df0	new	vector swap of the shadow list (same family); caller ClearShadowList	apache-proto-check-g6	2026-12-14
0x261e30	new	vector clear (size = 0) of the shadow list; caller ClearShadowList	apache-proto-check-g6	2026-12-14
0x261e40	new	vector constructor (three zero words) of the shadow list; caller ClearShadowList	apache-proto-check-g6	2026-12-14
0x261e60	0x230e50	CWorld::ClearLightMapList: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x261f90	new	vector destructor of the light-map list (same family); callers ClearLightMapList, 0x381880	apache-proto-check-g6	2026-12-14
0x262000	new	vector swap of the light-map list; callers ClearLightMapList, 0x381880	apache-proto-check-g6	2026-12-14
0x262040	new	vector clear of the light-map list; callers ClearLightMapList, 0x381880	apache-proto-check-g6	2026-12-14
0x262050	new	vector constructor of the light-map list; callers ClearLightMapList, 0x381880	apache-proto-check-g6	2026-12-14
0x262070	0x230f30	CWorld::WipeoutTextureAssetCharacters: its SOCOM 1 call place agrees; 4 of 8 paired calls common	apache-proto-check-g6	2026-12-14
0x2621a0	new	vector swap (three words), a per-type copy at the place of SOCOM 1's shared vector_pod<unsigned>::swap 0x1db080; callers WipeoutTextureAssetCharacters, GarbageCollect, Particle::FreeNodePool, CFlyoutMachine::ReleaseAllActive, CZProjectile::Cleanup, 0x380250	apache-proto-check-g6	2026-12-14
0x2621e0	new	vector clear (size = 0) used with 0x2621a0; same callers but GarbageCollect	apache-proto-check-g6	2026-12-14
0x2621f0	0x231050	CWorld::DeleteTextureAssetCharacter(CAssetLib*, CNode*): its SOCOM 1 call place agrees; 3 of 9 paired calls common	apache-proto-check-g6	2026-12-14
0x262340	0x2311c0	CWorld::DeleteTextureAssetCharacter(_RenderPhase, CNode*): 9 of 12 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g6	2026-12-14
0x2623d0	0x231280	CWorld::DeleteTextureAssetCharacter(char*, CNode*): 2 of 2 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g6	2026-12-14
0x2624c0	0x2313b0	CWorld::AddTextureAssetCharacterAll: 2 of 2 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g6	2026-12-14
0x262500	0x231400	CWorld::AddTextureAssetCharacter: 3 of 3 SOCOM 1 call places agree; 10 of 15 paired calls common	apache-proto-check-g6	2026-12-14
0x2628d0	new	CTexList::GetHandle(CTexture*) lookup split out of AddTextureAssetCharacter	apache-proto-check-g6	2026-12-14
0x262990	0x2316f0	CWorld::DismemberWorldModel: its SOCOM 1 call place agrees; 3 of 3 paired calls common	apache-proto-check-g6	2026-12-14
0x262be0	0x231930	CWorld::GetLightLevel: the same size (844 bytes) and four float constants; GetCell and Sub; the only SOCOM 1 caller GetConcealment is removed, the SOCOM 2 caller is the new zSeal 0x33c660	apache-proto-check-g6	2026-12-14
0x2630e0	0x231e30	CWorld::GetAltitudes: 2 of 3 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g6	2026-12-14
0x2632f0	new	a GetIntersects variant with a bool (sets and restores bit 0 of the intersect's +2 flags); caller CAppCamera::ClipCameraChord; GetIntersects itself is 0x2633b0	apache-proto-check-g6	2026-12-14
0x2634a0	0x2320d0	CWorld::GetIntersect, the other overload: its SOCOM 1 call place agrees; 2 of 4 paired calls common	apache-proto-check-g6	2026-12-14
0x2636f0	new	pass over the asset list 0x590120 with FindLib and AddTextureAssetCharacter (inner part 0x263790); callers CMission::ReOpen_Load and testLoad	apache-proto-check-g6	2026-12-14
0x263790	new	inner part of 0x2636f0	apache-proto-check-g6	2026-12-14
0x2638f0	0x232320	CWorld::GenerateLightList: its SOCOM 1 call place agrees; 8 of 13 paired calls common	apache-proto-check-g6	2026-12-14
0x263ad0	0x2324f0	LightList_Search: its SOCOM 1 call place agrees; 2 of 3 paired calls common	apache-proto-check-g6	2026-12-14
0x263d50	0x232630	CWorld::GenerateLandmarkList: sampled; its SOCOM 1 call place agrees; 2 of 4 paired calls common	apache-proto-check-g6	2026-12-14
0x263ea0	0x232740	CWorld::LandmarkList_Search: its SOCOM 1 call place agrees; 3 of 3 paired calls common	apache-proto-check-g6	2026-12-14
0x264090	0x232910	CWorld::DeleteChildren: vtable slot; 4 of 4 paired calls common	apache-proto-check-g6	2026-12-14
0x264310	0x232ad0	CWorld::DeleteChild: vtable slot; 6 of 7 paired calls common	apache-proto-check-g6	2026-12-14
0x264430	0x232c90	CWorld::AddChild: vtable slot; 9 of 14 paired calls common	apache-proto-check-g6	2026-12-14
0x264630	new	LoadWorld's camera matrix set-up (inner part 0x264760: sceVu0UnitMatrix, CameraMatrix, MulMatrix)	apache-proto-check-g6	2026-12-14
0x2646f0	new	allocates a record, builds it with 0x264970 and inserts it into a vector; callers CNode::AddChild and CWorld::AddChild	apache-proto-check-g6	2026-12-14
0x264760	new	inner part of 0x264630	apache-proto-check-g6	2026-12-14
0x264970	new	builds that record from the node's box (GetBBox, Sub, CBBox8::Build, Transform); caller 0x2646f0	apache-proto-check-g6	2026-12-14
0x264ba0	0x232ed0	CWorld::GarbageCollect: its SOCOM 1 call place agrees; 2 of 4 paired calls common	apache-proto-check-g6	2026-12-14
0x264c80	new	vector copy-constructor wrapper (vector_pod<unsigned>(const&)); caller GarbageCollect	apache-proto-check-g6	2026-12-14
0x264d40	0x233020	CWorld::DeleteLightMap: 5 of 6 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g6	2026-12-14
0x264f10	0x233160	CWorld::Initalize: its SOCOM 1 call place agrees; 6 of 6 paired calls common	apache-proto-check-g6	2026-12-14
0x264ff0	0x233240	CWorld::~CWorld: vtable slot; 18 of 26 paired calls common	apache-proto-check-g6	2026-12-14
0x265520	0x2335d0	CWorld::CWorld: its SOCOM 1 call place agrees; 19 of 24 paired calls common	apache-proto-check-g6	2026-12-14
0x265870	0x325820	CProjectedMapVector::~CProjectedMapVector: the vis_main static initialiser registers it once after three ~CLightMapVector registrations, as SOCOM 1 registers 0x325820; the tool's pair with ~CLightMapVector is wrong	apache-proto-check-g6	2026-12-14
0x2658f0	0x233a80	CLightMapVector::~CLightMapVector: missed pair; registered three times by the vis_main static initialiser, as SOCOM 1 registers 0x233a80	apache-proto-check-g6	2026-12-14
0x2659a0	0x233b20	std::remove_copy<CLightMap**,CLightMap**,CLightMap*>: its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x265a10	0x233b60	remove_if<CRenderMap**,delshadow>: the only caller CWorld::DeleteChild agrees (the one call in that block)	apache-proto-check-g6	2026-12-14
0x265b20	0x233c20	std::remove_copy_if<CRenderMap**,CRenderMap**,delshadow>: its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x265c10	new	adds dynamic textures found in the asset list 0x590120 (through 0x2664a0) to a CDynTexList; callers AddTextureAssetCharacter, LightList_Search	apache-proto-check-g6	2026-12-14
0x265cd0	0x233cd0	CAssetMgr::ReleaseLibRef: 3 of 3 SOCOM 1 callers agree (CMenuState::UnInit, CLoadState::UnInit, CGameMenu::Clear twice)	apache-proto-check-g6	2026-12-14
0x265d70	new	CGameMenu::LoadFromDesign's library loading (FindLib(const char*), list insert, remove_if on the lists 0x590100 / 0x590120)	apache-proto-check-g6	2026-12-14
0x265f80	0x233d70	CAssetMgr::GetLoadedLibRef: 5 of 7 SOCOM 1 call places agree; 8 of 21 paired calls common	apache-proto-check-g6	2026-12-14
0x2660b0	new	allocates a CAssetLib, constructs it (0x266e90) and inserts it into the list 0x590120; callers GetLoadedLibRef and 0x265d70; the tool's pair with the constructor is wrong	apache-proto-check-g6	2026-12-14
0x266120	0x234140	CAssetList::GetModel: 5 of 5 SOCOM 1 call places agree; 2 of 5 paired calls common	apache-proto-check-g6	2026-12-14
0x2661d0	new	CTexList::GetHandle(const char*) lookup split out of CAssetLib::AddTexture	apache-proto-check-g6	2026-12-14
0x266260	new	AddModel's lookup by name (CModelVector::GetModel)	apache-proto-check-g6	2026-12-14
0x2662f0	0x234210	CAssetList::FindLib(_RenderPhase): sampled; 4 of 4 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x266340	0x2342b0	CAssetList::FindLib(const char*): 5 of 5 SOCOM 1 call places agree; 3 of 9 paired calls common	apache-proto-check-g6	2026-12-14
0x2664a0	new	asset-list search by render phase (19 = any) for a texture handle (calls 0x356b90); caller 0x265c10	apache-proto-check-g6	2026-12-14
0x2665a0	0x234440	CAssetList::GetTexHandle: 96 of 115 SOCOM 1 call places agree; 1 of 4 paired calls common	apache-proto-check-g6	2026-12-14
0x266610	0x2344e0	CAssetList::Clear: 1 of 2 SOCOM 1 call places agree; 2 of 6 paired calls common	apache-proto-check-g6	2026-12-14
0x2666e0	new	list constructor wrapper (list_deleter<const void*> constructor, zero +0xc); caller CGameMenu::LoadFromDesign	apache-proto-check-g6	2026-12-14
removed	0x234900	find<CModel**,CModel*>, AddModel's copy: inlined into AddModel 0x2667e0	apache-proto-check-g6	2026-12-14
0x266710	0x2345d0	CAssetLib::AddPalette: its SOCOM 1 call place agrees; 1 of 1 paired calls common	apache-proto-check-g6	2026-12-14
0x2667e0	0x234680	CAssetLib::AddModel: missed pair; callers CModel::Create and the LoadAssetLib_PS2 models loop, as in SOCOM 1; GetAssetList, a name lookup (0x266260, find inlined), vector insert; the tool's pair with remove_copy is wrong	apache-proto-check-g6	2026-12-14
0x266880	0x234930	CAssetLib::AddTexture(CTexture*): 1 of 2 SOCOM 1 call places agree; 1 of 2 paired calls common	apache-proto-check-g6	2026-12-14
0x266910	0x234a50	CAssetLib::AddTexture(const char*): its SOCOM 1 call place agrees; 2 of 2 paired calls common	apache-proto-check-g6	2026-12-14
0x266b10	0x234ca0	CAssetLib::RootName: 3 of 4 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g6	2026-12-14
0x266ba0	0x234d20	CAssetLib::~CAssetLib: CAssetList::Clear calls it at SOCOM 1's place; 3 of 9 paired calls common	apache-proto-check-g6	2026-12-14
0x266e90	0x234f10	CAssetLib::CAssetLib(const char*): missed pair; at the constructor's place in GetLoadedLibRef (now through 0x2660b0); _strdup of the name with "zassetlib.h"	apache-proto-check-g6	2026-12-14
0x266f50	0x2340b0	vector<CModel*>::~vector: missed pair; the zwep_projectile static initialiser registers it for its vector 0x5d8c10 (SOCOM 1: 0x2340b0 for 0x52a440); same shape, operations 0.83	apache-proto-check-g6	2026-12-14
0x266fc0	0x234fe0	EmptyAssetRecycleBin: missed pair; at 5 of 5 SOCOM 1 call places; now CAssetList::Clear on the bin list 0x590100	apache-proto-check-g6	2026-12-14
0x266fd0	0x2350f0	CAssetList::~CAssetList: the node_assetlib static initialiser registers it twice, as in SOCOM 1	apache-proto-check-g6	2026-12-14
0x267040	0x235270	CLensFlare::CLensFlare: its SOCOM 1 call place agrees; 1 of 1 paired calls common	apache-proto-check-g6	2026-12-14
0x267090	0x2352d0	CLensFlare::~CLensFlare: sampled; vtable slot; 2 of 3 paired calls common	apache-proto-check-g6	2026-12-14
removed	0x235620	UnpackVertex (VU0 unpack and transform): CVisual::ApplyDecal, its only caller, now calls CMatrix::Transform at its three places	apache-proto-check-g6	2026-12-14
0x2671e0	0x2353a0	CRipple::Tick: its SOCOM 1 call place agrees; 2 of 13 paired calls common	apache-proto-check-g6	2026-12-14
0x267360	new	CRipple::Tick's vertex loop split out (CVisData Clear, SelectVertex, NextVertex)	apache-proto-check-g6	2026-12-14
0x267490	0x2356a0	RTPool<CRipple>::~RTPool: its SOCOM 1 call place agrees; 3 of 6 paired calls common	apache-proto-check-g6	2026-12-14
0x267520	0x235750	RTPool<CRipple>::Clear: its SOCOM 1 call place agrees; 1 of 5 paired calls common	apache-proto-check-g6	2026-12-14
0x267600	0x235810	list<CRipple*>::~list: the node_wave static initialiser registers it for 0x590140, as in SOCOM 1	apache-proto-check-g6	2026-12-14
0x378af0	0x22e5f0	CProjectedMap_Object::CProjectedMap_Object: its SOCOM 1 call place agrees	apache-proto-check-g6	2026-12-14
0x54b720	0x482a70	__sinit_node_main.cpp: static-initialiser table slot; registers ~CTickLightList 0x25ce50 for 0x590078 as SOCOM 1 registers 0x22c2d0 for 0x4f1aa8	apache-proto-check-g6	2026-12-14
0x54b760	0x482ab0	__sinit_node_shadow.cpp: static-initialiser table slot	apache-proto-check-g6	2026-12-14
0x54b810	0x482b80	__sinit_node_assetlib.cpp: static-initialiser table slot; registers ~CAssetList 0x266fd0 twice, as SOCOM 1 does	apache-proto-check-g6	2026-12-14
0x25a590	0x229c50	CNode::SetName: sampled; 35 of 44 SOCOM 1 call places agree; 1 of 2 paired calls common	apache-proto-check-g6	2026-12-14
0x25f450	0x22e4e0	CSaveLoad::~CSaveLoad: sampled; 3 of 3 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g6	2026-12-14
0x262ff0	0x231d40	CWorld::RegIntersectDelayed: sampled; 3 of 6 SOCOM 1 call places agree	apache-proto-check-g6	2026-12-14
0x263420	0x232050	CWorld::GetIntersect(const CPnt3D*, const CPnt3D*): sampled; 5 of 7 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g6	2026-12-14
0x54b7b0	0x482b20	__sinit_node_world.cpp: sampled; static-initialiser table slot; 4 of 4 paired calls common	apache-proto-check-g6	2026-12-14
0x54e930	0x4858d0	__sinit_vis_main.cpp: missed pair (outside the module); static-initialiser table slot; registers ~CLightMapVector three times and ~CProjectedMapVector once, as SOCOM 1 does	apache-proto-check-g6	2026-12-14
```

## New and removed

- **Really new (68, plus 5 SOCOM 2 sides of wrong pairs).**
  - The new `CNode` virtual 0x25b240.
  - Out-of-line library helpers and stubs (see What changed).
  - Split-out code: 0x2568c0, 0x258140, 0x2593b0, 0x25eae0, 0x2571e0 with its helpers
    0x257170..0x2572d0, 0x25e050, 0x25dc20, 0x264630 / 0x264760, 0x267360, 0x2628d0, 0x2661d0,
    0x266260.
  - REMOVE_DECALS: 0x2603a0, 0x260270.
  - The subtree field: 0x258900, 0x258bf0, 0x259c70.
  - Asset-list passes: 0x2636f0 / 0x263790, 0x265c10 / 0x2664a0, 0x265d70, 0x2660b0.
  - 0x2632f0, 0x2646f0 / 0x264970, 0x258ee0 (a `CMesh::ApplyDecal` helper), 0x257540, 0x2603d0,
    0x260440, and the archive closer 0x205790.
- **Really removed (6).**
  - Three `find<CModel**,CModel*>` copies and `compressed_pair::first`, inlined.
  - `FilterMissionFolder`, inlined.
  - `UnpackVertex`, replaced by `CMatrix::Transform`.

## Still unsure

- **0x25cdd0 / 0x1722f0** (`~__vector_imp<CTickLight>`). The call place in `UnloadTheWorld`'s
  clear-by-swap decides it. But the body fits `~__vector_deleter<CTickLight>` 0x1731b0 just as well:
  the `__vector_imp` destructor with its base destructor inlined looks the same.
- **0x2621a0** (new). One of several per-type copies of SOCOM 1's shared
  `vector_pod<unsigned>::swap` 0x1db080. It sits at that function's place in five paired callers,
  but the other call places now call other copies. So 0x1db080 stays removed, and the element type
  of 0x2621a0 (perhaps `CNode*`) is unknown.
- **Guessed names**: `DeleteDIs` for 0x2593b0. The meanings of the +0x5a field (0x258900) and of
  the +0x2c virtual (0x25b240) are guesses from the code.

## Findings outside these lists

- **zVisual: 0x3756f0 is not `~CProjectedMapVector`.**
  - The tool pairs 0x3756f0 with 0x325820 (deviating, 0.735).
  - `__sinit_vis_main.cpp` registers 0x3756f0 first, for 0x5d85c0, at the place of SOCOM 1's
    stack registration (0x529e90 with `~stack` 0x325890).
  - `~CProjectedMapVector` is 0x265870. vis_main registers it once, after three
    `~CLightMapVector` registrations, as SOCOM 1 registers 0x325820.
  - The zVisual note (`apache-proto-check-g8`) reached the same verdicts independently: 0x3756f0
    is `~stack`, and the vector destructors, `GetNext` and `__sinit_vis_main.cpp` are as here.
- **zVisual: `ScrollTexture`'s per-visual texfx work.** `ScrollTexture` (0x258c30) walks the
  visuals and children as before and calls 0x37db90 for each visual. 0x37db90 calls 0x37d930,
  then `GetNext` 0x37e010, then insert. 0x37d930 is `InTexfxpool` 0x32cdc0 (settled in the
  zVisual note), and `InitScrollTexture` 0x32cff0 looks inlined (fabsf).
- **database.cpp (Apps/FTS).**
  - 0x25ce40 is `__vector_deleter<CTickLight>::clear` (SOCOM 1 0x173160: stores zero at +4), not
    `swap<unsigned>` 0x1722d0. Exact `swap<unsigned>` bodies are at 0x203590, 0x2035b0 and
    0x2035d0.
  - 0x4afda0 is `UnloadTheWorld`'s clear-by-swap put out of line: clear, an inline swap, then
    `~__vector_imp`. It is not `swap<__vector_deleter<CTickLight>>` 0x172270, which is inlined.
  - 0x1731b0 (`~__vector_deleter<CTickLight>`) is inlined into `~CTickLightList` and 0x25cdd0.
- **zAnim / HUD.** 0x260320 is the REMOVE_DECALS parse callback, registered by 0x2603a0. The tool
  has it unsure with `zAnimLoadFail` 0x1b0c60.
- **zSeal.** `GetLightLevel`'s only SOCOM 2 caller is the new 0x33c660, called by `SensorTick`.
  SOCOM 1's `CZSealBody::GetConcealment` 0x2c0cc0 and `SampleCellCover` are removed. 0x33c660
  looks like the reworked visibility code; it is left to the zSeal checker.
- **Library.** SOCOM 1's shared `vector_pod<unsigned>::swap` 0x1db080 (36 callers) is split into
  per-type copies in SOCOM 2, among them 0x261df0, 0x262000, 0x2621a0, 0x224620, 0x251ef0,
  0x2c7670 and 0x23de40.
- **zArchive.** 0x205790 closes the archive pair 0x563380 / 0x56338c and clears bit 2 of
  0x563452. Its unit is left to stage 4.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 35 (1 in the list) | 35 | 0 |
| deviating | 177 (125 `below-line` in the list, 5 sampled above the line) | 176 | 1 (0x25dc20) |
| unsure | 7 | 1 (0x378af0) | 6 (0x205790, 0x2593b0, 0x25eae0, 0x265870, 0x2660b0, 0x2667e0) |
| new | 77 (68, plus 9 unplaced rows the list placed here) | 68 | 9 missed pairs (`CModel::Create`, `CModel::Release`, `remove_copy<CModel**>`, the `CAssetLib` constructor, `EmptyAssetRecycleBin`, `~CLightMapVector`, `vector<CModel*>`'s destructor, two library destructors) |
| removed | 9 | 6 | 3 missed pairs (`AddModel`, `vector<CModel*>`'s destructor, `RTPool<CTextureFX>::GetNext`) |

- Sample: 15 sampled rows, all confirmed.
- Cross-check: 219 committed pairs were compared by vtable slots, call places and calls through
  the map:
  - 166 agree, 41 agree in part, and 12 have no evidence of that kind; none differ.
  - Of the 7 wrong pairs, 0x205790 agrees and 0x265870 agrees in part. 0x205790 sits at one of
    five call places, in `UnloadTheWorld`, which also calls the real 0x266fc0. The other 5 have no
    evidence.
  - The right pairs without that kind of evidence were settled another way:
    - registrations (0x266fd0, 0x267600) or a static-initialiser table slot (0x54b760);
    - the WIND registration (0x260a90);
    - a single caller (0x2579a0, 0x261a90, 0x266ba0).
- What the tool missed most:
  - code split out of a function: the tool paired the new helper with a nearby SOCOM 1 function
    (the `unsure` class), while the real function sat among the new rows;
  - functions whose only evidence is a static-initialiser registration or a single call place;
  - template code that moved to another unit (`Normalize`, `GetNext`, the `__list_deleter` and
    `__vector_imp` destructors).
