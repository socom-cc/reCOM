# Stage 2: the game modules zVisual, zTexture and zEntity (2026-12-14)

Lists `gamez/zVisual`, `gamez/zTexture` and `gamez/zEntity`, each unsplit (list a), made with
`python tools/release/compare.py --lane apache-proto --lists <module> --split 1` (sheets with
`--sheet <module> --list a`) at HEAD 1d6a45c0. The pairing is the lane's map (see
`comparison-start.md`). Checked by `apache-proto-check-g8`, who did not write the tool. "S2" is
the SOCOM 2 prototype, "S1" the SOCOM 1 release; similarity is the tool's. Rows as the map has
them:

| module | exact | deviating | unsure | new | removed | list (uncertain + sampled) |
|---|---|---|---|---|---|---|
| zVisual | 18 | 120 | 14 | 50 | 44 | 198 + 15 of 116 |
| zTexture | 8 | 47 | 1 | 10 | 10 | 59 + 15 of 42 |
| zEntity | 29 | 69 | 1 | 11 | 12 | 81 + 15 of 63 |

Every uncertain and every sampled row was read. Evidence, in this order:

- call places in already paired callers (both images scanned for `jal`/`j` and loaded code
  addresses; the ordered call lists of each paired caller aligned through the map), and for
  container templates the step of the sequence and the member offset (`this` + n) of the call;
- vtable slots (CEntity, CTurret, CBatchRelocator on both sides);
- the (object, destructor) pairs that the static initialisers register, and their order;
- constants, element sizes (the multiplier of the clear loops), member offsets; code shape last.

Disassembly came from the tools' decoder on both executables. Ghidra was not needed.

## What changed between SOCOM 1 and SOCOM 2

- **zVisual.**
  - `CVisual::VuBatchProgram` (0x373bd0) keeps its tests and constants, but its map passes moved
    to a new dispatcher 0x3738c0. That dispatcher calls the old detail, light and shadow passes
    (0x3737b0, 0x373270, 0x3734b0), `SaveTextureSelect` (0x374a30) and two new passes (0x373120,
    0x373630). A new render pass 0x3746a0 is called from the alpha, visual, mesh-shadow and
    node-shadow renderers. VuUpdate gained small packet helpers (0x373010 to 0x373070).
  - `CWorld` holds five band objects instead of six. `CProjectedMap_Object` is gone, so LOD,
    Material, SubSurf, PreLight and ScrollingTexture sit at +1420, +1436, +1452, +1468 and +1484
    (S1: six objects from +1400).
  - `CMaterial_band` grew from 28 to 60 bytes and owns a string at +0x38 (strdup in its new
    out-of-line `operator=` 0x378e70; freed through 0x4fe630). `CLOD_band::operator=` is inlined.
    Clears of bands with trivial destructors shrank to `sw zero,4(a0)` (0x37b1b0, 0x37b1c0,
    0x37b1d0, and 0x377c70 for `CMeshLOD`).
  - `CMesh::Clone` calls the `CMesh` constructor out of line. Its member copy is one larger
    assignment 0x376d10 (S1 `tag_VIS_PARAMS::operator=` plus the five vector_pods).
    `vector<CMeshLOD>::operator=` (0x376cb0) is out of line.
  - The deque/stack code of `vis_main` is the newer library's (seven new layers, six S1 helpers
    gone). `CVisBase`'s constructor and destructor and `ResolveTextureName(word128*, unsigned)`
    are inlined into their callers. `CVisual::Flush` is still a function (0x381880), called from
    `CPipe::Flush`.
  - Texture effects: S1 `CNode::ScrollTexture`'s body moved into the new 0x37db90 next to
    `CTextureFX`; `InitScrollTexture` is inlined there. New `CVisData` search helpers are used by
    `ScrollTexture`. `SetBilinear` lost its callers.
  - The `RTArray` constructors call new out-of-line array helpers (0x37ce20, 0x37ce70,
    0x37d140, 0x37d2d0). A mesh-decal put-back helper 0x37c060 is new.
  - About 30 new functions (0x37e420 to 0x380bd0) sit between `vis_texfx` and `CVisual::Read`.
    They are unplaced; see Still unsure.
- **zTexture.** Mostly the same functions.
  - Small accessors (size, capacity, find, end, first, constructors) are inlined. The "clear, swap
    with an empty temporary, destroy" resets are out of line (0x3556e0, 0x356220).
  - `SetDynTexList` shrank to a call of `CDynTexList::Add` (52 against 416 bytes).
  - `CBatchRelocator`'s vtable is slot for slot the same.
  - The frees of `~CTexPalette` go through 0x4fe630, S2's replacement for `_free` at these call
    places.
  - New: helpers of `BitmapReticule::Init`, `CreateVisuals` and `CCinematicState::Init`, and a new
    static initialiser 0x54e7f0 with its callee 0x356040.
- **zEntity.**
  - The `CEntity` vtable gained one slot after the destructor (S2 0x212530; `CTurret` 0x23e6d0)
    and lost `PostPreTick`. Four new 8-byte virtual stubs sit at +0x5c to +0x68. The tick stubs
    therefore pair one slot off from what the bytes suggest (below).
  - `UpdateTargetList` put its insert and removal steps out of line (0x21ad50, 0x21ae60).
    `CTarget::operator=` and `CRobin::setup` are inlined.
  - Pickups:
    - `NetworkCreate`, `IsNetIdUsed`, `FindPickup` and `GetPickupNetEntityID` are gone; the
      seal's current-pickup helpers call `FindNetPickup`.
    - New: network pickup creation 0x287db0, the pickup message sender 0x286d50 (called by
      `Create`), and the type tests 0x2870d0 (type 8) and 0x2870f0 (type 9).
    - `GetVisibleByUnit` (0x286d00) is kept and is now reached from `SensorPreTick` through new
      AI helpers.

## Checked rows

Every row is in the settled block with its basis. These needed more than their callers.

| S2 | S1 | tool | verdict | reason |
|---|---|---|---|---|
| 0x373bd0, 0x373270, 0x3734b0, 0x3737b0, 0x374a30 | 0x322e30 `VuBatchProgram`, 0x3229f0 `VuLightMap`, 0x322850 `VuShadowMap`, 0x322c90 `VuDetailMap`, 0x322d60 `SaveTextureSelect` | new / removed | **missed pairs** | VuBatchProgram's place in VuUpdate, same tests and constants; the passes are called by the split-out dispatcher 0x3738c0 with S1's callees (CopyTextureSelect, SaveTextureSelect, sceVu0MulMatrix); SaveTextureSelect has the same four GS constants (operations 0.882). VuDetailMap is "likely" (CopyTextureSelect only, 0.706) |
| 0x54e930 | 0x4858d0 `__sinit_vis_main.cpp` | new / removed | **missed pair** | the same construct_array, register, unit-matrix and constant sequence |
| 0x375630 | 0x324e30 `~CVisBase` | deviating 0.618 | **wrong**: new and removed | 0x375630 destroys a deque (cdeque destructor, then delete); `~CVisBase` is inlined in `~CVisual` at +0x120 |
| 0x375750 | 0x325890 `~stack<unsigned>` | unsure 0.433 | **wrong**: S1 0x325520 | the deque copy constructor: called with (0x5d85c0, temporary) at S1's place in the static initialiser |
| 0x3756f0 | 0x325820 `~CProjectedMapVector` | deviating 0.735 (outside the lists) | **wrong**: S1 0x325890 `~stack` | registered for the stack object in both static initialisers |
| 0x265870, 0x2658f0 (zNode rows) | 0x233a80 `~CLightMapVector`, 0x325820 `~CProjectedMapVector` | unsure (0x265870 with 0x233a80) / new | **wrong**: crossed | both initialisers register three vectors with one destructor and a fourth with another, in the same order: 0x2658f0 is `~CLightMapVector`, 0x265870 `~CProjectedMapVector` |
| 0x381880 | 0x324bd0 `CVisual::Flush` | new / removed | **missed pair** | 0.79; called by `CPipe::Flush` at its place; it empties the first vector those initialisers register (S1 0x52a058, S2 0x5d8890) |
| 0x378af0, 0x378ba0, 0x378f90, 0x378de0, 0x3790c0 | `CProjectedMap_Object` constructor and the destructors of ProjectedMap, PreLight, SubSurf, Material | unsure 0.182, deviating 0.745 (0x378f90 sampled) | **wrong**: each one place off | `CWorld`'s constructor and destructor pass `this` + 1420 to + 1484. The object at +1484 is filled by the ScrollingTexture `Read` chain; the one at +1468 is cleared by the PreLight band clear (48-byte band, FILTER_PLANE list at +36). So 0x378af0 is the ScrollingTexture constructor (S1 0x328860) and the four destructors are PreLight, SubSurf, Material and LOD |
| 0x37a680, 0x37a6f0, 0x37a760; 0x37a7d0 | `~vector_deleter` of Material, PreLight, SubSurf; - | deviating 0.808 / new | **wrong**: one place off; missed pair | the vector destructor of each object's destructor, as above: LOD, SubSurf, Material, PreLight |
| 0x37b1b0, 0x37b1c0, 0x37b1d0, 0x37b1e0 | clears of ScrollingTexture, LOD, SubSurf, Material bands | new, new, new / weak 0.19 (with the SubSurf clear) | **missed pairs; 0x37b1e0 wrong** | the same callers (insert and vector destructor); 0x37b1e0 has 60-byte elements and frees +0x38, which is the Material band (S1's Material clear has 28-byte elements) |
| 0x37a450, 0x37ad20, 0x37b030 | `resize<CMaterial_band>`, `erase<CLOD_band>`, `erase<CMaterial_band>` | new, new / unsure 0.443 (with `erase<CLOD_band>`) | **missed pairs; 0x37b030 wrong** | `Read` of the Material object calls 0x37a450, which calls insert and 0x37b030; LOD's resize 0x379f20 calls insert and 0x37ad20 |
| 0x378e70 | 0x329b40 `CLOD_band::operator=` | unsure 0.299 | **wrong**: new and removed | it strdups; its callers are the Material band's insert and erase. The LOD band's assignment is inlined |
| 0x376cb0 | 0x326e00 `vector<CTexHandle*>::operator=` | deviating 0.452 | **wrong**: new and removed | it calls `do_assign<CMeshLOD>` with count x 12 on member +120: `vector<CMeshLOD>::operator=` |
| 0x376d10 | 0x326e30 `tag_VIS_PARAMS::operator=` | new / removed | **missed pair** (likely) | the first assignment in `Clone`, the same copies of +0x0 to +0x14; S2's also copies the vectors |
| 0x377c70 | 0x327990 compressed_pair `swap` | unsure 0.286 | **wrong**: S1 0x327bb0 `clear<CMeshLOD>` | its four callers are the clear's four S1 callers; body `sw zero,4(a0)` |
| 0x37d930, 0x37e010 | 0x32cdc0 `InTexfxpool`, 0x22c250 `RTPool<CTextureFX>::GetNext` (zNode row) | new / removed | **missed pairs** | called by 0x37db90, which holds S1 `CNode::ScrollTexture`'s body, at S1's places; the same list search (the list now a parameter, "likely"); the same calls `remove_if` and `new` |
| 0x3556e0 | 0x311580 `swap` of `vector_deleter<1>` | deviating 0.233 | **wrong**: new and removed | a reset (empty temporary, clear, inlined swap, destroy) |
| 0x356f40 | 0x313710 `SetDynTexList` | new / removed | **missed pair** | the same two callers, in `RenderWorld` between `Load` and `Add` |
| 0x24b430, 0x24b560 | 0x21b190 `~CDynTexList`, 0x21b2b0 `~vector<CTexHandle*>` | unsure (0x24b430 with 0x21b2b0) / new | **wrong; missed pairs** | `__sinit_zparticle.cpp` registers 0x24b430 fourth on both sides (as the zGrid-zParticle note found). In 0x27fff0 the CTexHandle* temporary is destroyed by 0x24b560 and the CTexPalette* one by 0x24b4f0 (with 0x21b220, confirmed) |
| 0x355070 to 0x355140 | `CBatchRelocator` | 0.083 to 0.606 | confirmed | vtable slots +0x8 to +0x1c the same on both sides |
| 0x21d1a0, 0x21d1b0 | 0x1f3920 `PostPreTick`, 0x1f3930 `Tick` | exact (empty bodies) | **wrong** | `CTurret` overrides S2 slots +0x14 and +0x18 of the CEntity layout with its `PreTick` and `Tick`, so 0x21d1b0 is `PreTick` (S1 0x1f3940) and 0x21d1a0 `Tick`. `PostPreTick` has no S2 slot (as the zVehicle-zReader note found) |
| 0x286d00 | 0x250450 `GetPickupNetEntityID` | weak 0.25 | **wrong**: S1 0x251400 `GetVisibleByUnit` | the same body (+0x1c & mask, as bool); `SensorPreTick` reaches it, next to `SetVisibleByUnit`. S1 `GetPickupNetEntityID`'s body occurs nowhere in S2 |
| 0x21bd20, 0x21c4c0 | `remove_copy`, `erase` of CTarget | 0.074, 0.093 | confirmed | called by 0x21ae60, which holds S1 `UpdateTargetList`'s removal, and by resize |

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1). The
confirmed below-line, weak, unsure and exact-but-checked pairs are listed so that their flag is
lifted. The new and removed rows are listed with what they do or where their work went. The owner
column places unplaced functions that sit in or next to these modules; `guess` marks a placement by
neighbour and caller only.

```tsv
release	prototype	basis	checker	date	owner	flags
0x2541e0	new	unplaced; builds a basis matrix (unit matrices, outer product, normalize); its only caller is the vis_main map pass 0x373120 and it sits just before CalcWorldToUV	apache-proto-check-g8	2026-12-14	src/gamez/zVisual/vis_main.cpp	guess
0x2542f0	0x323ce0	CalcWorldToUV (two points): caller agrees; 11 of 11 paired calls common	apache-proto-check-g8	2026-12-14		
0x2544a0	0x323eb0	CalcWorldToUV (three points): caller agrees; 8 of 8 paired calls common	apache-proto-check-g8	2026-12-14		
0x370cc0	0x321030	hookupVisuals(CZAR*, CModel*): caller agrees; 9 of 13 paired calls common	apache-proto-check-g8	2026-12-14		
0x370e90	0x3211e0	hookupMesh: sampled; caller agrees; 11 of 13 paired calls common	apache-proto-check-g8	2026-12-14		
0x370fe0	0x321320	hookupVisuals(CZAR*, CKey*, CNode*, CModel*): caller agrees; 29 of 41 paired calls common	apache-proto-check-g8	2026-12-14		
0x371680	0x3203d0	CVisual::DereferenceDecals: both callers and both calls agree	apache-proto-check-g8	2026-12-14		
0x371730	0x320480	CVisual::RemoveDecal: both callers agree	apache-proto-check-g8	2026-12-14		
0x3718e0	0x320630	CVisual::ApplyDecalRender: caller agrees; 6 of 6 calls	apache-proto-check-g8	2026-12-14		
0x371a40	0x320820	CVisual::ApplyDecal: caller agrees; 11 of 14 calls	apache-proto-check-g8	2026-12-14		
0x3721a0	0x323a50	CVisual::VuBatchProgram_Decals: unsure, confirmed; same place in VuUpdate; same constants 82, 102, 70, 6	apache-proto-check-g8	2026-12-14		
removed	0x322720	cdeque<unsigned*>::operator[] thunk: S2's VuUpdate tail reads the back of the global stack through the new 0x373070	apache-proto-check-g8	2026-12-14		
0x3724c0	0x3218f0	CVisual::VuUpdate: both callers agree; 39 of 61 paired calls common	apache-proto-check-g8	2026-12-14		
0x373010	new	VuUpdate helper: returns the first word of its argument	apache-proto-check-g8	2026-12-14		
0x373020	new	VuUpdate helper: qword copy	apache-proto-check-g8	2026-12-14		
0x373030	new	VuUpdate helper: packet qword count	apache-proto-check-g8	2026-12-14		
0x373050	new	VuUpdate helper: pointer plus 16	apache-proto-check-g8	2026-12-14		
0x373060	new	VuUpdate helper: array element address	apache-proto-check-g8	2026-12-14		
0x373070	new	back of the global stack<unsigned> 0x5d85c0, used by VuUpdate where S1 called cdeque operator[]	apache-proto-check-g8	2026-12-14		
0x373120	new	new map pass called by 0x3738c0; builds a camera matrix through the new 0x2541e0	apache-proto-check-g8	2026-12-14		
0x373270	0x3229f0	CVisual::VuLightMap: missed pair; a pass of the split dispatcher 0x3738c0; calls CopyTextureSelect and SaveTextureSelect as S1; ops 0.513	apache-proto-check-g8	2026-12-14		
0x3734b0	0x322850	CVisual::VuShadowMap: missed pair; a pass of 0x3738c0; CopyTextureSelect and sceVu0MulMatrix as S1; ops 0.595	apache-proto-check-g8	2026-12-14		
0x373630	new	new map pass called by 0x3738c0	apache-proto-check-g8	2026-12-14		
0x373720	new	particle draw helper	apache-proto-check-g8	2026-12-14		
0x373790	new	called by RenderWorld	apache-proto-check-g8	2026-12-14		
0x3737b0	0x322c90	CVisual::VuDetailMap: likely; first pass of 0x3738c0; CopyTextureSelect only, as S1; ops 0.706	apache-proto-check-g8	2026-12-14		
0x3738c0	new	map-pass dispatcher split out of VuBatchProgram (calls 0x3737b0, CopyTextureSelect, SaveTextureSelect, 0x373120, 0x373630, 0x3734b0, 0x373270)	apache-proto-check-g8	2026-12-14		
0x373bd0	0x322e30	CVisual::VuBatchProgram: missed pair; at its place in VuUpdate; same tests (+0x1c == 3, +0x4 == 1) and constants 82, 102, 112, 104, 6, 100, 8; the map passes moved to 0x3738c0	apache-proto-check-g8	2026-12-14		
0x374130	0x322730	CVisual::VuExecuteState0: S1's caller agrees; S2 adds the new passes as callers	apache-proto-check-g8	2026-12-14		
0x374250	0x3233e0	CVisual::VuObjectSetup: caller agrees	apache-proto-check-g8	2026-12-14		
0x3743d0	new	gets the SPR packet and sets the packet globals	apache-proto-check-g8	2026-12-14		
0x374410	new	helper of 0x3746a0 (camera GetZ, vector maths)	apache-proto-check-g8	2026-12-14		
0x3746a0	new	new render pass: callers CAlpha::Render, RenderVisual, RenderMeshShadow, RenderNodeShadow; calls SprGetPacket, 0x374410, VuExecuteState0	apache-proto-check-g8	2026-12-14		
0x374860	0x323760	CVisual::NodeSetup: sampled; 4 of 4 callers agree	apache-proto-check-g8	2026-12-14		
0x374940	0x323850	CVisual::GetChainData: caller agrees	apache-proto-check-g8	2026-12-14		
0x374a30	0x322d60	CVisual::SaveTextureSelect: missed pair; same GS constants 0x30000001, 0x1000101, 0x6c018000, 0x10000001; ops 0.882; called by VuLightMap	apache-proto-check-g8	2026-12-14		
0x374be0	new	called by RenderWorld (vector maths)	apache-proto-check-g8	2026-12-14		
0x374fe0	new	particle draw helper	apache-proto-check-g8	2026-12-14		
0x375070	new	callers zAnimLoadWhile and Apply_LensEffects (vector maths)	apache-proto-check-g8	2026-12-14		
0x375280	new	same callers as 0x375070	apache-proto-check-g8	2026-12-14		
0x375530	0x324080	CVisual::DrawLOD: both callers agree	apache-proto-check-g8	2026-12-14		
0x375630	new	deque<unsigned> destructor wrapper (cdeque destructor 0x2425f0, then delete); not ~CVisBase	apache-proto-check-g8	2026-12-14		
removed	0x324e30	~CVisBase: inlined into ~CVisual 0x3815d0 at +0x120 (free, counter decrement, delete)	apache-proto-check-g8	2026-12-14		
0x375750	0x325520	deque<unsigned> copy constructor: called with (0x5d85c0, temporary) in __sinit_vis_main.cpp at S1's place; not ~stack	apache-proto-check-g8	2026-12-14		
0x3756f0	0x325890	~stack<unsigned>: registered for the stack object in both static initialisers (S2 0x5d85c0, S1 0x529e90); not ~CProjectedMapVector	apache-proto-check-g8	2026-12-14		
0x3757d0	new	newer library: deque copy-construction layer	apache-proto-check-g8	2026-12-14		
0x375880	new	newer library: deque copy-construction layer	apache-proto-check-g8	2026-12-14		
0x3758e0	new	newer library: deque copy-construction layer	apache-proto-check-g8	2026-12-14		
0x375940	new	temporary deque constructor used by __sinit_vis_main.cpp	apache-proto-check-g8	2026-12-14		
removed	0x325940	deque<unsigned>::make_iterator const: newer library	apache-proto-check-g8	2026-12-14		
removed	0x325a50	deque<unsigned>::make_iterator: newer library	apache-proto-check-g8	2026-12-14		
removed	0x325b60	deque<unsigned>::destroy: newer library	apache-proto-check-g8	2026-12-14		
0x3759a0	new	newer library: deque layer	apache-proto-check-g8	2026-12-14	src/gamez/zVisual/vis_main.cpp	
0x375d40	new	newer library: deque layer	apache-proto-check-g8	2026-12-14	src/gamez/zVisual/vis_main.cpp	
0x375d60	new	newer library: deque layer	apache-proto-check-g8	2026-12-14	src/gamez/zVisual/vis_main.cpp	
0x375dc0	new	newer library: deque layer	apache-proto-check-g8	2026-12-14	src/gamez/zVisual/vis_main.cpp	
0x375dd0	0x325dd0	CMesh::DereferenceDecals: caller agrees	apache-proto-check-g8	2026-12-14		
0x375e80	0x325e50	CMesh::RemoveMeshDecal: caller agrees	apache-proto-check-g8	2026-12-14		
removed	0x3264b0	CMesh::ApplyDecalRender: inlined into CNode::ApplyDecal 0x2590f0	apache-proto-check-g8	2026-12-14		
0x376010	0x325fb0	CMesh::ApplyDecal: unsure, confirmed; all 19 paired S1 calls common	apache-proto-check-g8	2026-12-14		
0x376760	0x326840	CMesh::SetMeshBuffer: both callers agree; S2 calls three library helpers	apache-proto-check-g8	2026-12-14		
removed	0x326aa0	compressed_pair<allocator<CMeshLOD>>::first: inlined	apache-proto-check-g8	2026-12-14		
0x3768c0	0x3268f0	~CMesh: 7 of 10 paired calls common	apache-proto-check-g8	2026-12-14		
0x376ae0	new	16-byte helper called by RenderMesh where S1 has no call	apache-proto-check-g8	2026-12-14		
removed	0x326dc0	vector_deleter<CMeshLOD>::data: inlined	apache-proto-check-g8	2026-12-14		
0x376af0	0x326ad0	CMesh::Clone: caller agrees; S2 calls the CMesh constructor out of line	apache-proto-check-g8	2026-12-14		
0x376d10	0x326e30	tag_VIS_PARAMS::operator=: likely; first assignment in Clone in both; same field copies +0x0..+0x14; S2's also assigns +0x18..+0x64 with the five vector_pods	apache-proto-check-g8	2026-12-14		
removed	0x326e80	vector_deleter<CMeshLOD>::data: inlined	apache-proto-check-g8	2026-12-14		
removed	0x326e90	vector_deleter<CMeshLOD> constructor: inlined	apache-proto-check-g8	2026-12-14		
0x376cb0	new	vector<CMeshLOD>::operator=: calls do_assign<CMeshLOD> 0x3771d0 with count*12 on member +120; S1 inlined it into Clone	apache-proto-check-g8	2026-12-14		
removed	0x326e00	vector<CTexHandle*>::operator=: inlined; S2 assigns that member in 0x376d10 through vector_pod operator=	apache-proto-check-g8	2026-12-14		
0x376df0	new	element +8 of a 12-byte array at +0x80; callers VuUpdate and SelectMeshVertex	apache-proto-check-g8	2026-12-14		
0x376e10	0x326eb0	CMesh::SetLOD(unsigned, unsigned): caller agrees	apache-proto-check-g8	2026-12-14		
0x376e60	0x326ee0	CMesh::SetLOD(unsigned, float): sampled; caller agrees	apache-proto-check-g8	2026-12-14		
removed	0x327220	compressed_pair<allocator<CMeshLOD>> constructor: inlined	apache-proto-check-g8	2026-12-14		
0x3770e0	0x327130	CMesh::CMesh: sampled; callers agree, S2 also from Clone	apache-proto-check-g8	2026-12-14		
0x3771d0	0x327260	do_assign<CMeshLOD>: 12-byte elements; S1 caller Clone (operator= inlined), S2 caller 0x376cb0	apache-proto-check-g8	2026-12-14		
0x377550	0x3274e0	insert<CMeshLOD>: 2 of 3 callers, 7 of 8 calls	apache-proto-check-g8	2026-12-14		
0x377c70	0x327bb0	clear<CMeshLOD>: missed pair; S1's four callers (do_assign, insert, reserve, ~vector_deleter) are its four callers; the trivial destructor loop is gone (`sw zero,4(a0)`)	apache-proto-check-g8	2026-12-14		
removed	0x327990	compressed_pair<allocator<CMeshLOD>>::swap: inlined; 0x377c70 is clear, not swap	apache-proto-check-g8	2026-12-14		
0x377d60	0x327d00	CVisData::SearchBatchVertex: caller and call agree	apache-proto-check-g8	2026-12-14		
0x377e50	0x327df0	CVisData::SearchBatch: caller and call agree	apache-proto-check-g8	2026-12-14		
0x377f10	0x327eb0	CVisData::ResumeAfter: caller agrees	apache-proto-check-g8	2026-12-14		
0x377f30	0x327ee0	CVisData::NextMeshVertex: caller and call agree	apache-proto-check-g8	2026-12-14		
0x378010	0x327fc0	CVisData::SearchMeshVertexInPacket: caller and call agree	apache-proto-check-g8	2026-12-14		
0x378110	0x3280c0	CVisData::SearchMeshVertex: both callers and both calls agree	apache-proto-check-g8	2026-12-14		
0x378290	new	CVisData helper (calls SearchVertex); callers are the new texture-effect functions 0x37e420 and 0x3803e0	apache-proto-check-g8	2026-12-14		
0x378310	0x3281c0	CVisData::NextVertex: 3 of 4 callers agree	apache-proto-check-g8	2026-12-14		
removed	0x328310	CVisData::SetBilinear: no S2 call at its places in CAlpha::Render and RenderVisual	apache-proto-check-g8	2026-12-14		
0x3783e0	0x328290	CVisData::SelectMeshVertex: caller agrees; 2 of 3 calls	apache-proto-check-g8	2026-12-14		
0x378460	0x3283c0	CVisData::ReplaceTextureData: caller agrees	apache-proto-check-g8	2026-12-14		
0x378500	0x328470	CVisData::SearchVertex: S1's two callers agree; the new helpers add callers	apache-proto-check-g8	2026-12-14		
0x378710	new	CVisData helper (Clear, SearchVertex); first call of CTextureFX::ScrollTexture	apache-proto-check-g8	2026-12-14		
0x3787b0	new	CVisData helper (Clear, SearchVertex); second call of CTextureFX::ScrollTexture	apache-proto-check-g8	2026-12-14		
0x378850	new	CVisData helper (Clear, SearchVertex); callers the new 0x37e420, 0x37f170, 0x3803e0	apache-proto-check-g8	2026-12-14		
0x3788e0	0x328650	CVisData::SelectVertex: 3 of 4 callers agree	apache-proto-check-g8	2026-12-14		
0x378970	0x3286e0	CVisData::Clear: 11 of 14 callers agree	apache-proto-check-g8	2026-12-14		
0x3789c0	0x328730	CScrollingTexture_Object::Read: third Read in CSaveLoad::Load in both	apache-proto-check-g8	2026-12-14		
0x378af0	0x328860	CScrollingTexture_Object constructor: missed pair; S2's CWorld builds five band objects at +1420..+1484 and the one at +1484 is destroyed by ~CScrollingTexture_Object 0x378a80; not CProjectedMap_Object	apache-proto-check-g8	2026-12-14		
removed	0x22e5f0	CProjectedMap_Object constructor: S2's CWorld has no projected-map band object (five objects, LOD, Material, SubSurf, PreLight, ScrollingTexture)	apache-proto-check-g8	2026-12-14		
removed	0x22e580	~CProjectedMap_Object: same; 0x378ba0 is ~CPreLight_Object	apache-proto-check-g8	2026-12-14		
0x378a80	0x3287f0	~CScrollingTexture_Object: destroys CWorld +1484; its vector clear 0x37b1b0 is the one insert<CScrollingTexture_band> uses	apache-proto-check-g8	2026-12-14		
removed	0x3288a0	compressed_pair constructor (ScrollingTexture band): inlined	apache-proto-check-g8	2026-12-14		
0x378b10	0x3288b0	list<FILTER_PLANE*> destructor: caller agrees	apache-proto-check-g8	2026-12-14		
removed	0x3289f0	compressed_pair constructor (PreLight band): inlined	apache-proto-check-g8	2026-12-14		
0x378c10	0x3289b0	CPreLight_Object constructor: fourth band object (+1468) in both constructor orders	apache-proto-check-g8	2026-12-14		
0x378ba0	0x328940	~CPreLight_Object: destroys CWorld +1468; its vector destructor 0x37a7d0 calls clear<CPreLight_band> 0x37b290 (48-byte band, FILTER_PLANE list at +36); the tool had ~CProjectedMap_Object	apache-proto-check-g8	2026-12-14		
0x378c30	0x328a00	CMaterial_Object::Read: unsure, confirmed; second Read in CSaveLoad::Load	apache-proto-check-g8	2026-12-14		
removed	0x328b80	compressed_pair constructor (Material band): inlined	apache-proto-check-g8	2026-12-14		
0x378e50	0x328b40	CMaterial_Object constructor: unsure, confirmed; second band object (+1436)	apache-proto-check-g8	2026-12-14		
0x378de0	0x328ad0	~CMaterial_Object: destroys CWorld +1436; its vector destructor 0x37a760 calls clear<CMaterial_band> 0x37b1e0; the tool had ~CSubSurf_Object	apache-proto-check-g8	2026-12-14		
0x378e70	new	CMaterial_band::operator=: strdup of the band's new string; callers insert and erase<CMaterial_band>	apache-proto-check-g8	2026-12-14		
removed	0x329b40	CLOD_band::operator=: inlined into S2's insert and erase<CLOD_band>	apache-proto-check-g8	2026-12-14		
removed	0x328c40	compressed_pair constructor (SubSurf band): inlined	apache-proto-check-g8	2026-12-14		
0x379000	0x328c00	CSubSurf_Object constructor: third band object (+1452)	apache-proto-check-g8	2026-12-14		
0x378f90	0x328b90	~CSubSurf_Object: sampled; destroys CWorld +1452; its vector clear 0x37b1d0 is a trivial clear like S1's SubSurf clear; the tool had ~CPreLight_Object	apache-proto-check-g8	2026-12-14		
0x3790c0	0x328cf0	~CLOD_Object: destroys CWorld +1420; its vector clear 0x37b1c0 is the one insert<CLOD_band> uses; the tool had ~CMaterial_Object	apache-proto-check-g8	2026-12-14		
0x379020	0x328c50	CLOD_Object::Read: first Read in CSaveLoad::Load	apache-proto-check-g8	2026-12-14		
removed	0x328da0	compressed_pair constructor (LOD band): inlined	apache-proto-check-g8	2026-12-14		
0x379130	0x328d60	CLOD_Object constructor: first band object (+1420)	apache-proto-check-g8	2026-12-14		
removed	0x3294f0	compressed_pair swap (ScrollingTexture band): inlined; 0x37b1b0 at its place is clear	apache-proto-check-g8	2026-12-14		
0x379150	0x328db0	insert<CScrollingTexture_band>: caller resize agrees; 6 of 8 calls	apache-proto-check-g8	2026-12-14		
0x3798b0	0x329510	resize<CScrollingTexture_band>: caller Read agrees; insert and erase	apache-proto-check-g8	2026-12-14		
removed	0x329b20	compressed_pair swap (LOD band): inlined	apache-proto-check-g8	2026-12-14		
0x379950	0x3295a0	insert<CLOD_band>: caller resize agrees; 6 of 9 calls	apache-proto-check-g8	2026-12-14		
removed	0x32a1e0	compressed_pair swap (Material band): inlined	apache-proto-check-g8	2026-12-14		
0x37a450	0x32a200	resize<CMaterial_band>: missed pair; called by CMaterial_Object::Read; calls insert and erase<CMaterial_band>	apache-proto-check-g8	2026-12-14		
0x379ff0	0x329c50	insert<CMaterial_band>: unsure, confirmed; Read, resize, insert chain; S2's band is 60 bytes (S1 28) and owns a string	apache-proto-check-g8	2026-12-14		
0x37a610	0x32a2a0	~vector_deleter<CScrollingTexture_band>: called by ~CScrollingTexture_Object; clear 0x37b1b0	apache-proto-check-g8	2026-12-14		
0x37a680	0x32a310	~vector_deleter<CLOD_band>: called by ~CLOD_Object 0x3790c0; clear 0x37b1c0; the tool had the Material one	apache-proto-check-g8	2026-12-14		
0x37a6f0	0x32a380	~vector_deleter<CSubSurf_band>: called by ~CSubSurf_Object 0x378f90; clear 0x37b1d0; the tool had the PreLight one	apache-proto-check-g8	2026-12-14		
0x37a760	0x32a3f0	~vector_deleter<CMaterial_band>: called by ~CMaterial_Object 0x378de0; clear 0x37b1e0; the tool had the SubSurf one	apache-proto-check-g8	2026-12-14		
0x37a7d0	0x32a460	~vector_deleter<CPreLight_band>: missed pair; called by ~CPreLight_Object 0x378ba0; calls clear<CPreLight_band>	apache-proto-check-g8	2026-12-14		
0x37a840	0x32a4d0	erase<CScrollingTexture_band>: caller resize agrees (weak shape)	apache-proto-check-g8	2026-12-14		
0x37ad20	0x32a630	erase<CLOD_band>: missed pair; called by resize<CLOD_band> 0x379f20 after insert, at S1's place	apache-proto-check-g8	2026-12-14		
0x37b030	0x32a750	erase<CMaterial_band>: called by resize<CMaterial_band> 0x37a450; calls CMaterial_band::operator=; not erase<CLOD_band>	apache-proto-check-g8	2026-12-14		
0x37b1b0	0x32a8c0	clear<CScrollingTexture_band>: missed pair; S1's two callers (insert, ~vector_deleter); trivial loop gone	apache-proto-check-g8	2026-12-14		
0x37b1c0	0x32a910	clear<CLOD_band>: missed pair; S1's callers (insert, ~vector_deleter); trivial loop gone	apache-proto-check-g8	2026-12-14		
0x37b1d0	0x32a960	clear<CSubSurf_band>: missed pair; called by ~vector_deleter<CSubSurf_band>; S1's empty loop gone	apache-proto-check-g8	2026-12-14		
0x37b1e0	0x32a9b0	clear<CMaterial_band>: callers insert<CMaterial_band> and its vector destructor; band grew 28 -> 60 bytes, string at +0x38 freed; not the SubSurf clear	apache-proto-check-g8	2026-12-14		
0x37b290	0x32aa00	clear<CPreLight_band>: same 48-byte band and list destructor	apache-proto-check-g8	2026-12-14		
0x37b350	0x32aad0	CMeshDecal::AddDecal: sampled; caller and call agree	apache-proto-check-g8	2026-12-14		
0x37bda0	0x32b4c0	DecalBuilderAddGroup: caller agrees; 7 of 11 calls	apache-proto-check-g8	2026-12-14		
0x37c060	new	puts a mesh decal back (calls RTArray<CMeshDecal>::PutBack); callers CMesh::DereferenceDecals and ~CMesh, at places where S1 has no call	apache-proto-check-g8	2026-12-14		
0x37c1c0	0x32b8c0	DecalBuilderPushIndex: caller agrees	apache-proto-check-g8	2026-12-14		
0x37c290	0x32b990	DecalBuilderGroup::~DecalBuilderGroup: both callers agree	apache-proto-check-g8	2026-12-14		
0x37c360	0x32ba40	CreateDecalBuilder: caller agrees; 3 of 4 calls	apache-proto-check-g8	2026-12-14		
0x37c3d0	0x32bab0	DecalBuilderGroup::DecalBuilderGroup: caller agrees; compressed_pair constructors inlined	apache-proto-check-g8	2026-12-14		
0x37c430	0x32bb60	CDecal::AddDecal: caller agrees	apache-proto-check-g8	2026-12-14		
0x37c7e0	0x32bf00	CDecalPool::RemoveAll: caller agrees; 6 of 6 calls	apache-proto-check-g8	2026-12-14		
0x37c8a0	0x32bfc0	CDecalPool::RecycleTick: sampled; both callers and 3 calls agree	apache-proto-check-g8	2026-12-14		
0x37ca20	0x32c130	UVCompare: both callers agree	apache-proto-check-g8	2026-12-14		
0x37cb60	0x32c2c0	RTArray<CDecal>::GetOldestUsed: both callers and the call agree	apache-proto-check-g8	2026-12-14		
0x37cbd0	0x32c320	RTArray<CDecal>::PutBack: 4 of 4 callers agree	apache-proto-check-g8	2026-12-14		
0x37cc50	0x32c390	RTArray<CDecal>::GetNext: caller agrees	apache-proto-check-g8	2026-12-14		
0x37cce0	0x32c430	RTArray<CDecal>::RTArray: caller agrees	apache-proto-check-g8	2026-12-14		
0x37ce20	new	array-delete helper of RTArray<CDecal> (constructor and destructor)	apache-proto-check-g8	2026-12-14		
0x37ce70	new	8-byte helper of the RTArray<CDecal> constructor	apache-proto-check-g8	2026-12-14		
0x37ce80	0x32c530	RTArray<CMeshDecal>::GetOldestUsed: caller and call agree	apache-proto-check-g8	2026-12-14		
0x37cef0	0x32c590	RTArray<CMeshDecal>::PutBack: 2 of 2 S1 callers agree	apache-proto-check-g8	2026-12-14		
0x37cf70	0x32c600	RTArray<CMeshDecal>::GetNext: caller agrees	apache-proto-check-g8	2026-12-14		
0x37d000	0x32c6a0	RTArray<CMeshDecal>::~RTArray: caller agrees	apache-proto-check-g8	2026-12-14		
0x37d140	new	array-delete helper of RTArray<CMeshDecal> (constructor and destructor)	apache-proto-check-g8	2026-12-14		
0x37d190	0x32c7a0	RTArray<CMeshDecal>::RTArray: caller agrees	apache-proto-check-g8	2026-12-14		
0x37d2d0	new	32-byte helper of the RTArray<CMeshDecal> constructor	apache-proto-check-g8	2026-12-14	src/gamez/zVisual/vis_decal.cpp	
0x37d2f0	0x32ca30	LimitUVs: caller agrees	apache-proto-check-g8	2026-12-14		
0x37d610	0x32c8c0	CTextureFX::ScrollTexture: unsure, confirmed; caller agrees; 5 of 5 S1 calls common	apache-proto-check-g8	2026-12-14		
0x37d930	0x32cdc0	CTextureFX::InTexfxpool: likely; first call of 0x37db90, which holds S1 CNode::ScrollTexture's body; same list search, the list now a parameter	apache-proto-check-g8	2026-12-14		
0x37d850	0x32cd10	CTextureFX::Tick: caller agrees; S1's list walk inlined, ScrollTexture call kept	apache-proto-check-g8	2026-12-14		
0x37d9b0	new	called by the new 0x1dd4f0; calls CTextureFX::ScrollTexture	apache-proto-check-g8	2026-12-14		
0x37da70	new	called by the new 0x1dd960 (fabsf)	apache-proto-check-g8	2026-12-14		
0x37db90	new	S1 CNode::ScrollTexture's body moved out (S2 CNode::ScrollTexture 0x258c30 only calls it); calls InTexfxpool, RTPool::GetNext, list insert	apache-proto-check-g8	2026-12-14		
0x37dd50	0x32cf80	CTextureFX::Uninit: caller and call agree	apache-proto-check-g8	2026-12-14		
0x37dd90	0x32ce70	CTextureFX::Clear: unsure, confirmed; caller agrees; 3 of 3 S2 calls common	apache-proto-check-g8	2026-12-14		
removed	0x32cff0	CTextureFX::InitScrollTexture: inlined into 0x37db90	apache-proto-check-g8	2026-12-14		
0x37de70	0x32cfb0	CTextureFX::Init: sampled; caller and 2 calls agree	apache-proto-check-g8	2026-12-14		
0x37ded0	0x32d0f0	RTPool<CTextureFX>::~RTPool: caller agrees	apache-proto-check-g8	2026-12-14		
0x37df60	0x32d030	RTPool<CTextureFX>::Clear: unsure, confirmed; caller agrees	apache-proto-check-g8	2026-12-14		
0x37e010	0x22c250	RTPool<CTextureFX>::GetNext: missed pair (S1 row in zNode); same calls remove_if and new; called by 0x37db90 where S1 CNode::ScrollTexture called it	apache-proto-check-g8	2026-12-14		
0x37e0f0	0x32d240	RTPool<CTextureFX>::RTPool: caller agrees	apache-proto-check-g8	2026-12-14		
0x37e1f0	0x32d390	list_imp<const void*>::resize: sampled; caller agrees; 3 of 4 calls	apache-proto-check-g8	2026-12-14		
0x37e2c0	0x32d470	list_imp<const void*>::insert: caller agrees	apache-proto-check-g8	2026-12-14		
0x37e350	0x32d530	list_imp<const void*>::init: caller agrees	apache-proto-check-g8	2026-12-14		
0x37e3c0	0x32d300	list<CTextureFX*> destructor: caller agrees	apache-proto-check-g8	2026-12-14		
0x380c90	0x3241a0	CVisual::Read: both callers agree; 5 of 6 calls	apache-proto-check-g8	2026-12-14		
removed	0x3244e0	CVisBase::CVisBase: inlined into CopyBuffer 0x380e00 (new, malloc, malloc)	apache-proto-check-g8	2026-12-14		
0x380e00	0x324320	CVisual::CopyBuffer: unsure, confirmed; caller agrees	apache-proto-check-g8	2026-12-14		
removed	0x324900	CVisual::ResolveTextureName(word128*, unsigned): inlined into SetBuffer 0x380ff0 (GetTexHandle and Add twice)	apache-proto-check-g8	2026-12-14		
0x380ff0	0x324560	CVisual::SetBuffer: unsure, confirmed; both callers agree; 6 of 8 calls	apache-proto-check-g8	2026-12-14		
0x381880	0x324bd0	CVisual::Flush: missed pair; sim 0.79; called by CPipe::Flush at its place; empties the first vector that __sinit_vis_main.cpp registers (S1 0x52a058, S2 0x5d8890) by a swap with an empty temporary, through out-of-line helpers in S2	apache-proto-check-g8	2026-12-14		
0x3815d0	0x324c10	~CVisual: 3 of 3 callers agree; ~CVisBase inlined at +0x120	apache-proto-check-g8	2026-12-14		
removed	0x325370	deque<unsigned>::tear_down: newer library	apache-proto-check-g8	2026-12-14		
removed	0x3256f0	deque<unsigned>::const_iterator::operator++: newer library	apache-proto-check-g8	2026-12-14		
removed	0x325790	deque<unsigned>::deque(const allocator&): newer library	apache-proto-check-g8	2026-12-14		
0x381ac0	0x324eb0	CVisual::CVisual: 5 of 6 callers agree	apache-proto-check-g8	2026-12-14		
0x54e930	0x4858d0	__sinit_vis_main.cpp: missed pair; same sequence (construct_array 128x4 with tag_GlobalLight's constructor, the stack, construct_array 16x20, four registered vectors, sceVu0UnitMatrix, 0xccbebc20, construct_array 48x6)	apache-proto-check-g8	2026-12-14	src/gamez/zVisual/vis_main.cpp	
0x54edd0	0x485bb0	__sinit_vis_decal.cpp: the same four pool objects zeroed; follows __sinit_vis_main.cpp in both	apache-proto-check-g8	2026-12-14		
0x54ee60	0x485c20	__sinit_vis_texfx.cpp: 3 of 8 calls common	apache-proto-check-g8	2026-12-14		
0x265870	0x325820	~CProjectedMapVector: registered for the fourth vector in both __sinit_vis_main.cpp (S1 0x325820, S2 0x265870); the tool had ~CLightMapVector (zNode row)	apache-proto-check-g8	2026-12-14		
0x2658f0	0x233a80	~CLightMapVector: registered for the first three vectors in both static initialisers; the tool had it as new (zNode row)	apache-proto-check-g8	2026-12-14		
0x375ee0	0x325ea0	CMesh::AttachMeshDecal: sampled; caller and 4 of 4 calls agree	apache-proto-check-g8	2026-12-14		
0x376f00	0x326f50	CMesh::AddLOD: sampled; caller and 5 of 5 calls agree	apache-proto-check-g8	2026-12-14		
0x377040	0x327090	CMesh::InitMatrices: sampled; vtable slot; 3 of 4 calls	apache-proto-check-g8	2026-12-14		
0x37c0d0	0x32b7d0	CMeshDecalPool::Get: sampled; caller and call agree	apache-proto-check-g8	2026-12-14		
0x37c150	0x32b850	CMeshDecalPool::Init: sampled; caller and 2 calls agree	apache-proto-check-g8	2026-12-14		
0x381370	0x324980	CVisual::ResolveTextureName(word128*, word128*): sampled; caller and 4 of 4 calls agree	apache-proto-check-g8	2026-12-14		
0x24b430	0x21b190	~CDynTexList: missed pair; __sinit_zparticle.cpp registers it fourth on both sides, for the dyn-tex list global (agrees with the zGrid-zParticle note); not ~vector<CTexHandle*>	apache-proto-check-g8	2026-12-14	src/gamez/zTexture/ztex_dyn.cpp	
0x24b560	0x21b2b0	~vector<CTexHandle*>: missed pair; 0x27fff0 destroys its CTexHandle* temporary with it, as 0x24b4f0 does the CTexPalette* one	apache-proto-check-g8	2026-12-14	src/gamez/zTexture/ztex_dyn.cpp	guess
0x24b4f0	0x21b220	~vector<CTexPalette*>: unsure, confirmed; destroys the CTexPalette* temporary in 0x27fff0 after the CTexPalette* swap	apache-proto-check-g8	2026-12-14	src/gamez/zTexture/ztex_dyn.cpp	guess
0x353bd0	0x30fc70	CTexList::Free: caller agrees; the vector_pod data calls inlined, Destroy kept	apache-proto-check-g8	2026-12-14		
0x353cb0	0x30fd00	CTexList::Append: sampled; caller agrees	apache-proto-check-g8	2026-12-14		
0x353d30	0x30fe00	CTexList::GetHandle(const char*): 2 of 3 callers, the call agree	apache-proto-check-g8	2026-12-14		
0x353e50	0x30fed0	CTexList::GetHandle(CTexture*): sampled; 2 of 3 callers agree	apache-proto-check-g8	2026-12-14		
0x353f20	0x30ff40	CTexture::SetGifPtrs: both callers agree	apache-proto-check-g8	2026-12-14		
0x3540c0	new	called by BitmapReticule::Init	apache-proto-check-g8	2026-12-14		
0x354150	new	called by BitmapReticule::Init	apache-proto-check-g8	2026-12-14		
0x354160	0x3100d0	CTexture::Compute64WordMemoryUsage: both callers agree	apache-proto-check-g8	2026-12-14		
0x354270	new	called by CreateVisuals	apache-proto-check-g8	2026-12-14		
0x354340	0x310250	~CTexture: 3 of 3 callers agree	apache-proto-check-g8	2026-12-14		
0x354450	0x310330	CTexture::CTexture(const char*): both callers agree	apache-proto-check-g8	2026-12-14		
0x354630	0x310580	CTexture::Read: sampled; caller and 7 of 7 calls agree	apache-proto-check-g8	2026-12-14		
0x354800	0x310740	CTexture::SetupSpecialTextures: sampled; caller and 6 of 7 calls agree	apache-proto-check-g8	2026-12-14		
0x354b50	0x310aa0	po2: caller agrees	apache-proto-check-g8	2026-12-14		
0x354d80	0x310c80	CTexHandle::Create: both callers agree; 3 of 4 calls	apache-proto-check-g8	2026-12-14		
0x354f20	0x310e10	~CTexPalette: sampled; caller agrees; the three _free calls go to 0x4fe630	apache-proto-check-g8	2026-12-14		
0x355070	0x310f50	CBatchRelocator::ClearAll: vtable slot +0x1c in both (S2 0x555080, S1 0x48a520)	apache-proto-check-g8	2026-12-14		
0x3550d0	0x310fc0	CBatchRelocator::AddToBatch: sampled; vtable slot +0x8 in both	apache-proto-check-g8	2026-12-14		
0x355110	0x3129a0	vector_imp<CTexPalette*>::begin: sampled; 3 of 5 callers agree	apache-proto-check-g8	2026-12-14		
0x355120	0x311010	CBatchRelocator::EndBatchReloc: vtable slot +0xc in both	apache-proto-check-g8	2026-12-14		
0x355140	0x311050	CBatchRelocator::StartBatchReloc: vtable slot +0x14 in both	apache-proto-check-g8	2026-12-14		
0x355170	0x3110b0	CTexture::MIPUpdateTextureSelects: sampled; caller agrees	apache-proto-check-g8	2026-12-14		
0x3554e0	0x3113e0	CGSTexBuffer::UpdateTextureSelects: both callers and the call agree	apache-proto-check-g8	2026-12-14		
0x355620	0x3114c0	CTexManager::ClearPktBufs: caller agrees	apache-proto-check-g8	2026-12-14		
removed	0x3115e0	vector_deleter<1> constructor: inlined	apache-proto-check-g8	2026-12-14		
0x3556e0	new	resets a vector_deleter<1> (empty temporary, clear, swap inlined, destroy); called by ClearPktBufs; not swap	apache-proto-check-g8	2026-12-14		
removed	0x311580	vector_deleter<1>::swap: inlined into 0x3556e0 and 0x356220	apache-proto-check-g8	2026-12-14		
0x355780	0x311600	CTexManager::DestroyBuffers: both callers agree	apache-proto-check-g8	2026-12-14		
removed	0x312320	vector_imp<CGSTexBuffer*>::size: inlined	apache-proto-check-g8	2026-12-14		
removed	0x312330	vector_pod<unsigned>::capacity: inlined	apache-proto-check-g8	2026-12-14		
0x355830	0x311760	CTexManager::doSetupBuffers: 3 of 3 callers agree	apache-proto-check-g8	2026-12-14		
0x355bf0	0x312340	CTexManager::WipePktBuf: sampled; caller agrees; the reset is now 0x356220	apache-proto-check-g8	2026-12-14		
0x355c70	0x3123f0	CTexManager::doDelBuffer: 3 of 3 callers agree	apache-proto-check-g8	2026-12-14		
0x355dc0	0x312530	CTexManager::doAddBuffer: sampled; 2 of 3 callers agree; calls the CGSTexBuffer constructor out of line	apache-proto-check-g8	2026-12-14		
0x356040	new	called by the new static initialiser 0x54e7f0	apache-proto-check-g8	2026-12-14		
removed	0x312940	vector_imp<CTexPalette*>::size: inlined	apache-proto-check-g8	2026-12-14		
removed	0x312950	find<CTexPalette**>: inlined	apache-proto-check-g8	2026-12-14		
removed	0x312980	vector_imp<CTexPalette*>::end: inlined	apache-proto-check-g8	2026-12-14		
0x3560e0	0x3127c0	CGSTexBuffer::Add(CAsset*): both callers agree	apache-proto-check-g8	2026-12-14		
0x356220	new	the vector<1> reset of a packet buffer (as settled by the zTwoD-zRender check)	apache-proto-check-g8	2026-12-14		
0x3562d0	0x312a00	CGSTexBuffer::Load: 7 of 7 callers agree	apache-proto-check-g8	2026-12-14		
0x356440	0x312c60	refLoadImage: caller agrees	apache-proto-check-g8	2026-12-14		
0x3565b0	0x312dc0	CGSTexBuffer::MakeChain: caller and 3 calls agree	apache-proto-check-g8	2026-12-14		
0x3567e0	new	called by Load where S1 called vector_pod::data; 264 bytes, no calls	apache-proto-check-g8	2026-12-14		
0x3568f0	0x312fb0	CGSTexBuffer::Hookup: 3 of 3 callers agree	apache-proto-check-g8	2026-12-14		
0x356b90	new	called by the new 0x2664a0	apache-proto-check-g8	2026-12-14		
0x356be0	new	string compare helper of Hookup	apache-proto-check-g8	2026-12-14		
0x356cc0	new	called by CCinematicState::Init	apache-proto-check-g8	2026-12-14		
0x356ce0	0x313460	CGSTexBuffer::Setup: sampled; caller agrees	apache-proto-check-g8	2026-12-14		
0x356e70	0x3135c0	CGSTexBuffer::Add(CTexList*): sampled; caller agrees	apache-proto-check-g8	2026-12-14		
0x356f40	0x313710	CGSTexBuffer::SetDynTexList: missed pair; same two callers (CTextureAssetCharacters constructor, RenderWorld between Load and Add); calls CDynTexList::Add	apache-proto-check-g8	2026-12-14		
0x356f80	0x3138b0	CDynTexList::Add(CTexPalette*): sampled; 5 of 6 callers agree	apache-proto-check-g8	2026-12-14		
0x357070	0x313970	CDynTexList::Add(CTexHandle*): sampled; 12 of 14 callers agree	apache-proto-check-g8	2026-12-14		
0x357120	0x313ac0	CDynTexList::Add(CDynTexList*): 3 of 4 callers agree	apache-proto-check-g8	2026-12-14		
0x357220	0x313cf0	~CGSTexBuffer: caller agrees; 5 of 6 calls	apache-proto-check-g8	2026-12-14		
removed	0x313e90	compressed_pair<allocator<1>> constructor: inlined	apache-proto-check-g8	2026-12-14		
0x3572e0	0x313dd0	CGSTexBuffer::CGSTexBuffer: S2 doAddBuffer calls it at S1's place	apache-proto-check-g8	2026-12-14		
0x357340	0x313eb0	remove_copy<CGSTexBuffer**>: caller agrees	apache-proto-check-g8	2026-12-14		
removed	0x314090	compressed_pair<allocator<1>>::first: inlined	apache-proto-check-g8	2026-12-14		
0x3642c0	0x3140a0	~CTexManager: sampled; registered by __sinit_ztex_manager.cpp on both sides	apache-proto-check-g8	2026-12-14		
0x54e830	0x4857b0	__sinit_ztex_manager.cpp: unsure, confirmed; registers ~CTexManager (0x3642c0 / 0x3140a0)	apache-proto-check-g8	2026-12-14		
0x219240	0x1ef9d0	CEntityList::GetEntityByIndex: both S2 callers are S1 callers; vector accessors inlined	apache-proto-check-g8	2026-12-14		
0x2192b0	0x1efa70	CEntityList::GetEntityById: 19 of 34 S1 callers agree	apache-proto-check-g8	2026-12-14		
0x219360	0x1efb70	CEntityList::GetEntity(const char*): 10 of 11 S1 callers agree	apache-proto-check-g8	2026-12-14		
0x219440	new	8-byte virtual stub, CEntity vtable slot +0x5c (also in two derived vtables)	apache-proto-check-g8	2026-12-14		
0x219450	new	8-byte virtual stub, CEntity vtable slot +0x60	apache-proto-check-g8	2026-12-14		
0x219460	new	8-byte virtual stub, CEntity vtable slot +0x64	apache-proto-check-g8	2026-12-14		
0x219470	new	8-byte virtual stub, CEntity vtable slot +0x68	apache-proto-check-g8	2026-12-14		
0x219480	0x1efc70	CEntity::OnDeath: sampled; vtable slot +0x58 in both CEntity vtables	apache-proto-check-g8	2026-12-14		
0x2194d0	0x1efcc0	CEntity::UpdateAiMapLoc: vtable slot +0x48 in both CEntity vtables	apache-proto-check-g8	2026-12-14		
removed	0x1f0550	CSaferStr::CSaferStr: inlined (no S2 call at its place in the CEntity constructor)	apache-proto-check-g8	2026-12-14		
removed	0x1f0580	vector_deleter<CTarget> constructor: inlined	apache-proto-check-g8	2026-12-14		
0x2199c0	0x1f0190	CEntity::CEntity: 4 of 4 S1 callers agree	apache-proto-check-g8	2026-12-14		
0x219d10	0x1f05c0	CEntity::PostTickAll: sampled; caller agrees	apache-proto-check-g8	2026-12-14		
0x219ec0	new	called by CCoreState::Init; 224 bytes, no calls	apache-proto-check-g8	2026-12-14		
0x219fa0	0x1f07d0	CEntity::TickAll: caller agrees	apache-proto-check-g8	2026-12-14		
0x21a080	0x1f08f0	CEntity::PreTickAll: caller agrees; 2 of 8 calls	apache-proto-check-g8	2026-12-14		
0x21a3c0	0x1f0c40	CEntity::DoRecycleEntity: sampled; caller agrees; 7 of 15 calls	apache-proto-check-g8	2026-12-14		
0x21a560	0x1f0e30	CEntity::CreateRecycler: caller agrees; 7 of 9 calls	apache-proto-check-g8	2026-12-14		
0x21a680	0x1f0f40	CEntity::RecycleEntity: sampled; caller agrees	apache-proto-check-g8	2026-12-14		
0x21a780	0x1f1070	CEntity::CreateEntity: 2 of 3 S1 callers agree	apache-proto-check-g8	2026-12-14		
0x21a820	0x1f1100	CEntity::ClearInvalid: caller agrees	apache-proto-check-g8	2026-12-14		
0x21a940	0x1f1250	CEntity::EntityIsValid: caller agrees	apache-proto-check-g8	2026-12-14		
0x21a9e0	0x1f1310	remove_if: caller and call agree	apache-proto-check-g8	2026-12-14		
0x21aad0	0x1f1400	vector_deleter<CTarget>::~vector_deleter: sampled; both callers and 3 calls agree	apache-proto-check-g8	2026-12-14		
0x21ac00	0x1f1520	vector_deleter<CTarget>::clear: both callers agree; S2's is the trivial clear	apache-proto-check-g8	2026-12-14		
0x21ac10	0x1f1570	CEntityList::~CEntityList: both callers agree	apache-proto-check-g8	2026-12-14		
0x21ac70	0x1f1610	CTarget::GetRange: 4 of 6 S1 callers agree	apache-proto-check-g8	2026-12-14		
0x21acb0	0x1f1650	CTarget::CTarget: caller agrees	apache-proto-check-g8	2026-12-14		
0x21ace0	0x1f1720	CTargetList::FindTarget: sampled; 9 of 14 S1 callers agree	apache-proto-check-g8	2026-12-14		
0x21ad50	new	UpdateTargetList helper: inserts a CTarget (insert<CTarget>, CPnt3D::Sub)	apache-proto-check-g8	2026-12-14		
0x21ae60	new	UpdateTargetList helper: removes an entity's target (find, remove_copy, erase), S1's sequence at the start of UpdateTargetList	apache-proto-check-g8	2026-12-14		
removed	0x1f1d70	CRobin::setup: inlined into UpdateTargetList	apache-proto-check-g8	2026-12-14		
removed	0x1f1dd0	vector_deleter<CTarget>::data: inlined	apache-proto-check-g8	2026-12-14		
removed	0x1f1de0	find<CTarget*, CEntity*>: inlined into 0x21ae60	apache-proto-check-g8	2026-12-14		
0x21afa0	0x1f1770	CEntity::UpdateTargetList: 3 of 3 callers agree	apache-proto-check-g8	2026-12-14		
0x21b3d0	0x1f1e10	CEntity::RefreshAwareCounters: caller agrees	apache-proto-check-g8	2026-12-14		
0x21b520	0x1f1f70	CEntity::OnUpdateTargetList: caller agrees; 5 of 9 calls	apache-proto-check-g8	2026-12-14		
0x21b8f0	0x1f2350	CEntity::ReplaceTargetList: sampled; caller agrees	apache-proto-check-g8	2026-12-14		
0x21ba80	0x1f24d0	CEntity::SetIncludeInTargetList: 11 of 11 S1 callers agree	apache-proto-check-g8	2026-12-14		
0x21bbd0	0x1f2670	CEntity::SetUpdateTargetList: sampled; 6 of 6 callers agree	apache-proto-check-g8	2026-12-14		
0x21bc70	0x1f2710	vector_imp<CTarget>::resize: caller and both calls agree	apache-proto-check-g8	2026-12-14		
0x21bd20	0x1f2860	remove_copy<CTarget*, CEntity*>: called by 0x21ae60, which holds S1 UpdateTargetList's removal; ops 0.716	apache-proto-check-g8	2026-12-14		
removed	0x1f2d20	CTarget::operator=: inlined into sort, erase, insert and the sort helpers	apache-proto-check-g8	2026-12-14		
0x21bdf0	0x1f28e0	sort<CTarget*>: caller agrees	apache-proto-check-g8	2026-12-14		
0x21c380	0x1f2d80	CTarget::CTarget(const CTarget&): 3 of 3 callers agree	apache-proto-check-g8	2026-12-14		
0x21c4b0	new	8-byte helper (returns the first word) called by the three sort functions	apache-proto-check-g8	2026-12-14		
0x21c4c0	0x1f2de0	vector_imp<CTarget>::erase: sampled; callers resize and 0x21ae60 (S1: resize and UpdateTargetList)	apache-proto-check-g8	2026-12-14		
removed	0x1f3540	compressed_pair<allocator<CTarget>>::swap: inlined	apache-proto-check-g8	2026-12-14		
0x21c5d0	0x1f2f30	vector_imp<CTarget>::insert: S1's caller resize agrees	apache-proto-check-g8	2026-12-14		
0x21ccd0	0x1f3560	__sort132<CTarget*>: caller agrees	apache-proto-check-g8	2026-12-14		
0x21ce70	0x1f36b0	__selection_sort<CTarget*>: caller agrees	apache-proto-check-g8	2026-12-14		
0x21d010	0x1f3790	CEntity::UpdateNextPosition: vtable slot +0x2c in both	apache-proto-check-g8	2026-12-14		
0x21d060	0x1f37e0	CEntity::ComputeNextPosition: sampled; vtable slot +0x28 in both	apache-proto-check-g8	2026-12-14		
0x21d190	0x1f3910	CEntity::PrePostTick: exact; vtable slot +0x1c in both CEntity vtables, the slot before PostTick, and CTurret inherits it in both	apache-proto-check-g8	2026-12-14		
0x21d1a0	0x1f3930	CEntity::Tick: CTurret overrides this slot with CTurret::Tick (0x3e33a0, S1 0x397a20); the tool had PostPreTick (identical empty stubs)	apache-proto-check-g8	2026-12-14		
0x21d1b0	0x1f3940	CEntity::PreTick: CTurret overrides this slot with CTurret::PreTick (0x3e3560, S1 0x397e60); the tool had Tick	apache-proto-check-g8	2026-12-14		
removed	0x1f3920	CEntity::PostPreTick: S2's CEntity and CTurret vtables have no slot for it (one slot added after the destructor, this one dropped)	apache-proto-check-g8	2026-12-14		
0x286d00	0x251400	CPickup::GetVisibleByUnit: missed pair; same body (+0x1c & mask, as bool); called through 0x302100 / 0x3017b0 from SensorPreTick, next to SetVisibleByUnit; not GetPickupNetEntityID	apache-proto-check-g8	2026-12-14		
removed	0x250450	CPickup::GetPickupNetEntityID: its body (lhu +0x10, sra 8) occurs nowhere in S2; its callers no longer call it	apache-proto-check-g8	2026-12-14		
removed	0x251420	CPickup::NetworkCreate: no S2 call at its places in DropItem and DropAmmo	apache-proto-check-g8	2026-12-14		
0x286d50	new	called by Create after the list insert; sends the ammo or weapon pickup message	apache-proto-check-g8	2026-12-14	src/gamez/zEntity/pickup_main.cpp	
0x286ef0	new	called by the new 0x287db0	apache-proto-check-g8	2026-12-14	src/gamez/zEntity/pickup_main.cpp	
0x287000	new	called by CTRegion::Tick	apache-proto-check-g8	2026-12-14	src/gamez/zEntity/pickup_main.cpp	
0x287060	new	called by CTRegion::Tick	apache-proto-check-g8	2026-12-14	src/gamez/zEntity/pickup_main.cpp	
0x2870d0	new	returns +8 when the type byte +0xc is 8, else 0; five callers in the seal and pickup code	apache-proto-check-g8	2026-12-14	src/gamez/zEntity/pickup_main.cpp	
0x2870f0	new	returns +8 when the type byte +0xc is 9, else 0	apache-proto-check-g8	2026-12-14	src/gamez/zEntity/pickup_main.cpp	
0x2871f0	0x250520	CPickup::CleanupAmmoPickup: caller and 4 of 4 calls agree	apache-proto-check-g8	2026-12-14		
0x2872a0	0x250480	CPickup::GetMPBomb: unsure, confirmed; caller agrees	apache-proto-check-g8	2026-12-14		
removed	0x250660	CPickup::IsNetIdUsed: its only caller NetworkCreate is gone	apache-proto-check-g8	2026-12-14		
removed	0x250740	CPickup::FindPickup: S2's CurrentPickup-style helpers (0x28a090, 0x28a0a0) tail-call FindNetPickup instead	apache-proto-check-g8	2026-12-14		
0x287300	0x250650	CPickup::GetEntityIDFromNetID: 3 of 3 callers agree	apache-proto-check-g8	2026-12-14		
0x287310	0x2505b0	CPickup::FindNetPickup: sampled; 3 of 3 S1 callers agree	apache-proto-check-g8	2026-12-14		
0x287380	0x2507e0	CPickup::GetClosest: 3 of 3 callers agree	apache-proto-check-g8	2026-12-14		
0x287500	0x250990	CPickup::GetNext (first form): S2's caller is an S1 caller	apache-proto-check-g8	2026-12-14		
0x287620	0x250ac0	CPickup::GetNext (second form): both callers agree	apache-proto-check-g8	2026-12-14		
0x287720	0x250be0	CPickup::DestroyNetPickups: caller agrees	apache-proto-check-g8	2026-12-14		
0x2877c0	0x250c90	CPickup::TickPickups: sampled; caller agrees	apache-proto-check-g8	2026-12-14		
0x287980	0x250ea0	CPickup::Destroy: 16 of 18 S1 callers agree	apache-proto-check-g8	2026-12-14		
0x287cd0	new	vector destructor called by Destroy, CreateNetAmmoPickup and DropAmmo where S1 called ~vector_pod	apache-proto-check-g8	2026-12-14		
0x287d40	new	same, the second vector at those places	apache-proto-check-g8	2026-12-14		
0x287db0	new	called by CreateNetAmmoPickup and CreateNetWeaponPickup (new, CBits::Resize, list insert)	apache-proto-check-g8	2026-12-14		
0x287f70	0x2511f0	CPickup::Create: 6 of 9 S1 callers agree	apache-proto-check-g8	2026-12-14		
0x288130	0x2514d0	CPickup::DebugPickups: caller agrees	apache-proto-check-g8	2026-12-14		
0x288190	0x251550	CPickup::Close: 3 of 3 callers agree	apache-proto-check-g8	2026-12-14		
0x288300	0x2516d0	CPickupList::~CPickupList: sampled; caller agrees	apache-proto-check-g8	2026-12-14		
```

## New and removed

- **zVisual.** Of 55 new rows in the list, 40 are new and 15 are missed pairs. Of 44 removed rows,
  25 are removed and 19 are missed pairs (new side, removed side):
  - the VuBatchProgram family (5, 5);
  - `CVisual::Flush` (1, 1); the static initialiser and the deque copy constructor (0, 2: their
    S2 partners are outside the list or in a wrong pair);
  - the CWorld band chain (6, 8): 0x37a450, 0x37a7d0, 0x37ad20, 0x37b1b0, 0x37b1c0, 0x37b1d0;
    S1 the ScrollingTexture constructor, `~CLOD_Object` and six band helpers;
  - `tag_VIS_PARAMS::operator=` (1, 1) and `clear<CMeshLOD>` (0, 1);
  - `InTexfxpool` (1, 1) and `RTPool::GetNext` (1, 0: its S1 row is zNode's).

  The removals are library helpers the newer compiler inlines, the old deque internals,
  `CVisBase`'s constructor and destructor, `ResolveTextureName(word128*, unsigned)`,
  `ApplyDecalRender` of CMesh (inlined into `CNode::ApplyDecal`), `SetBilinear`,
  `InitScrollTexture`, `CLOD_band::operator=` and the `CProjectedMap_Object` constructor and
  destructor.
- **zTexture.** Of 10 new rows, 9 are new and one is a missed pair (`SetDynTexList`). Of 10 removed
  rows, 8 are removed (inlined accessors and constructors) and 2 are missed pairs (`SetDynTexList`,
  `~CDynTexList`).
- **zEntity.** The 17 new rows are new: the four virtual stubs, the target-list helpers and the
  pickup network code. Of 12 removed rows, 10 are removed and 2 are missed pairs (`PreTick`,
  `GetVisibleByUnit`). The removals are inlined helpers and the old pickup network functions.
  S1 `PostPreTick` and `GetPickupNetEntityID` join them from wrong pairs.

## Still unsure

- **The block 0x37e420 to 0x380bd0** (about 30 new functions, unplaced) sits between `vis_texfx`
  and the `CVisual` functions 0x380c90 to 0x381ac0.
  - It uses the new `CVisData` helpers 0x378290 and 0x378850.
  - It is called from new code near 0x1e0720 and 0x1e0890 and from `CCoreState::Tick`.
  - Its static initialiser is probably 0x54eee0, which calls 0x380b40 from the block. The tool
    pairs 0x54eee0 with `__sinit_zwep_explosive.cpp` (unsure).
  - 0x3803b0, in the middle of the block, is paired with `CZAnimMain::FreeNetworkPacketBuffer`
    (0.667, zAnim's list), but it only calls two functions of the block.
  - It looks like a new S2 file. The `CVisual` functions after it (`Read`, `CopyBuffer`,
    `SetBuffer`, `Flush`, the destructor, the constructor) are kept in `vis_main.cpp` by the tool
    although S2 links them away from vis_main's main range. The owner is for the user.
- **0x54e7f0**, a new static initialiser just before `__sinit_ztex_manager.cpp`, calls 0x356040,
  which lies inside ztex_manager's range. Both are left new and their owner is open.
- **Row conflict:** the zTwoD-zRender check settled 0x24b560 as new. This check pairs it with
  0x21b2b0 (by the call place in 0x27fff0 that that note itself pointed to). The merge keeps both
  keys, so the coordinator should drop the older `0x24b560 new` row.
- **Likely pairs, not certain:** 0x3737b0 `VuDetailMap`, 0x376d10 `tag_VIS_PARAMS::operator=`
  (grown), 0x37d930 `InTexfxpool` (reworked).

## Findings outside these lists

- **The CWorld band chain** also fixes rows outside these lists, all in the settled block:
  - six deviating pairs at 0.745 to 0.808 (0x378ba0, 0x378de0, 0x3790c0, 0x37a680, 0x37a6f0,
    0x37a760);
  - 0x378af0 (unsure, placed with `CProjectedMap_Object`'s S1 file);
  - 0x3756f0 (0.735).
- **zNode:** 0x265870 and 0x2658f0 are crossed, as given in the checked rows. `RTPool::GetNext`
  (S1 0x22c250, zNode) is S2 0x37e010.
- **zSeal (hint, not settled):** the new 0x28a090 and 0x28a0a0 are `CZSealBody::CurrentPickup` and
  `CurrentPickupSecondary` (S1 0x252650, 0x252620). Each loads +0xc0, then a net ID at +0x150 or
  +0x14c (S1 +0x150, +0x154), and tail-calls `FindNetPickup` where S1 called `FindPickup`. Their
  call places in `OnActionButton` and `PerformProximityActions` are S1's `FindPickup` places.
- **zRender:** the zTwoD-zRender note reads S1 `CVisual::Flush`'s work as moved into the end of
  `CPipe::Flush` (the vector at 0x5bc3f0). The function itself survives as 0x381880, called from
  `CPipe::Flush`, and it empties another vector (0x5d8890, the first light-map vector of
  `__sinit_vis_main.cpp`). The two readings may both hold, but the removed row 0x324bd0 is a pair.
- **0x4fe630** takes `_free`'s place in S2 game code (`~CTexPalette`, the Material band clear,
  `CSaveLoad::Load`).
- **zWeapon:** 0x54eee0's pairing with `__sinit_zwep_explosive.cpp` looks wrong (see above). In S1
  zwep_weaponlist follows vis_texfx directly; in S2 it follows 0x381ac0.

## How the tool did

| class | list rows | right | wrong |
|---|---|---|---|
| exact (listed in zEntity) | 3 | 1 | 2 (the tick stubs) |
| deviating, below 0.70 | 171 | 166 | 5 |
| deviating, sampled at 0.70 and above | 14 | 13 | 1 (0x378f90) |
| unsure | 16 | 12 | 4 (0x375750, 0x37b030, 0x377c70, 0x378e70) |
| new | 82 | 66 | 16 missed pairs |
| removed | 66 | 43 | 23 missed pairs |

The line of 0.70 on the deviating pairs (every row below the line read):

| band | pairs (zVisual, zTexture, zEntity) | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 68 (29, 16, 23) | 65 | 3 (0x37b1e0 0.19, 0x3556e0 0.233, 0x286d00 0.25) |
| 0.30 to 0.50 | 57 (26, 13, 18) | 56 | 1 (0x376cb0 0.452) |
| 0.50 to 0.70 | 46 (30, 9, 7) | 45 | 1 (0x375630 0.618) |
| sampled, 0.70 and above | 14 (7, 3, 4) | 13 | 1 (0x378f90 0.745) |

The unsure pairs are not on the line. Below 0.30: 7 right and 2 wrong. From 0.30 to 0.50: 5 right
and 2 wrong. Outside the sample, seven more deviating pairs at 0.70 and above are wrong: the CWorld
band chain and 0x3756f0, from 0.735 to 0.808.

What misled it in game code:

- **A dropped member of a family of same-shaped functions shifts the whole family.** S2's `CWorld`
  lost `CProjectedMap_Object`. The tool paired the five object destructors and their vector
  destructors by order, each one place off. Every pair shares the single caller (CWorld's
  destructor), so the caller check agreed. Only `this` + n and the element sizes of the clears
  separate them. The same fault paired the empty tick stubs of CEntity by bytes, and crossed the
  two vector destructors that `__sinit_vis_main.cpp` registers.
- **A split function loses its callees.** `VuBatchProgram`'s passes moved behind a new
  dispatcher, and `CNode::ScrollTexture`'s body moved into a new function. The callees then have
  no paired caller at S1's place, and seven of them stayed new plus removed.
- **Trivial container bodies.** The newer library's 8-byte clears (`sw zero,4(a0)`) and its
  out-of-line resets were paired with inlined swaps or left new.
- **Static initialisers have no callers.** `__sinit_vis_main.cpp` was left unpaired although its
  sequence is the same; the registered (object, destructor) pairs settle such rows.
- **Below the line means recompiled.** 166 of 171 below-line deviating pairs were right, 65 of
  them below 0.30 (`StartBatchReloc` at 0.083 by its vtable slot). The wrong ones are container
  helpers and a one-word pickup getter.

## Layout notes (for stage 3, shown plainly)

- `CWorld`: band objects at +1420 (LOD), +1436 (Material), +1452 (SubSurf), +1468 (PreLight) and
  +1484 (ScrollingTexture), 16 bytes each. S1 had six from +1400, ProjectedMap at +1464 and
  ScrollingTexture at +1480.
- `CMaterial_band`: 60 bytes in S2 (S1 28), with an owned string at +0x38 and a flag bit at +0x1c.
- `CEntity` vtable (S2 0x553aa0): destructor +0x8, new +0xc, `GetPosW` +0x10, `PreTick` +0x14,
  `Tick` +0x18, `PrePostTick` +0x1c, `PostTick` +0x20, `PostPostTick` +0x24, then as S1 from
  `ComputeNextPosition` +0x28; four new stubs at +0x5c to +0x68.
- `CMesh` (S2): `vector<CMeshLOD>` at +120, a pointer vector at +136.
