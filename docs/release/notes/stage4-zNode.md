# Stage 4: gamez/zNode

Files: `src/gamez/zNode/znode.h`, `node_world.h`, `node_light.h`, `node_shadow.h`, `node_io.cpp`,
`node_main.cpp`, `node_saveload.cpp`, `node_shadow.cpp`, `node_util.cpp`, `node_world.cpp`,
`node_assetlib.cpp`, `node_wave.cpp` (the other files needed nothing). Map rows: 140 exact, 84
deviating, 4 new, 5 removed (`notes/zNode.md`). Worker `socom-release-stage4-w13`, 2026-11-29.

Second agent: `socom-release-stage4-check-k14`, 2026-11-29: matches the release; its comment and note corrections are in (the layouts, all 52 unchanged / compiler-only rows, the four new functions and 12 exact pairs were read).

Method: both executables' instructions side by side (the objdump listings of
`build/release/stage4-check-k8`, sliced and diffed per row, callees and data mapped through
`function-map.tsv` and `data-map.tsv`; gp-relative data with the prototype's gp 0x47cbf0 and the
release's 0x494670); data words read from both images. Ghidra was not needed. Addresses without
a tag are the prototype's.

## Layouts

`zdb::CWorld` is 27632 bytes in the release (27616; `operator new` before the constructor in
CSaveLoad::Load 0x22d560 (release), `changed-layouts.tsv`). One new member; every later member is
16 bytes further, which accounts for every CWorld offset change in this module and in the users
already worked (zCamera, zParticle, zRender, zVehicle, zEntity: all by name).

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +0xc0 .. +0xc8 | +0xc0 .. +0xc8 | `m_camera`, `m_default_soiltype`, `m_default_soiltype_name` | the constructor `sw zero,192` (0x233608 (release)); Load stores the soil name at +200 (0x22d820 (release)) |
| - | +0xcc .. +0xdb | `m_world_text_specs[4]` (new; guess: name and type) | Load fetches "WorldTextSpecs" (16 bytes, new string 0x4677d8 (release)) and copies four words to +204..+216 (0x22d71c.. (release)); the constructor stores 86, 63, 27, 128 last (0x233a24.. (release)); no reader found in a scan of the release's `m_world` loads |
| +0xcc | +0xdc | `m_diInt` and every member after it (+16) | the constructor (`sw zero,220`, 0x233610 (release)), GetAltitude / GetIntersect, the delayed DI list (+0xd0 -> +0xe0), the wind (+0x4d4 -> +0x4e4), lights, shadows, light maps, the band objects, the global light (+0x600 ..), the grid (+0x670 -> +0x680), landmarks (+0x6b8c -> +0x6b9c), the texture sets, the shadow textures (+0x6bc0 -> +0x6bd0) |

`zdb::CNodeEx` (vtable 0x4892a0 (release), `changed-layouts.tsv`): 3 slots, was 7. `OnWeaponHit`
(+0x8, returns -1) and `OnAction` (+0xc, returns 0) stay; +0x10 is a new virtual returning false
(0x1d0770 (release), overridden by CZAnimEx 0x1c9770 (release)); `OnMove`, `OnDelete`, `OnCopy`,
`OnDoubleClick`, `OnSelect` are gone (their rows are zAnim's, `zanim_anim.cpp` emits the inline
bodies; no fence). `znode.h` now declares the three; the new one as `bool IsAlive()` (guess: name
sheet row 26, no arguments since neither body reads one). The int returns are corrected on the
way (below).

`zdb::CLight`, `CLightMap`, `CRenderMap`: the `_Write` slot (+0x40) is gone from their tables
(64 bytes, were 68; data rows 0x489850, 0x489810, 0x4898d0 (release), marked at the classes).

`zdb::CNode`: no member moved in the executables (192 bytes in both). The flag word at +0x9a
(`m_flatten` .. `m_unused`, a u16 bitfield in the source) is read and written as a halfword by
the release (`lhu` / `ori` / `sh`), as a byte by the prototype: the source's u16 unit gives the
release's access, so those marks say "compiler only". `tag_NODE_PARAMS::m_NOTUSED` (bit 22 of
+0x5c) is now copied by InitNodeParams (below). GCC lays CNode out with the vtable pointer first
and the 16-aligned `tag_NODE_PARAMS` (it holds a `CMatrix`) after it at +0x10: 208 bytes against
the executables' 192, where Metrowerks puts the base first and the pointer at +0x60. Recorded, not
imitated; nothing in the port depends on the absolute offsets.

`zdb::CSaveLoad`: the CZAR at +4 is 180 bytes (zArchive), so `m_zed_filename` is at +184 (was
+168) and `m_version` at +1208 (was +1192); no source change.

The port's CWorld keeps `CGrid* m_grid` where both executables embed the grid (+1664 (release));
not changed (as zCamera noted).

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x22a710, 0x22a6c0, 0x22a680, 0x22a650, 0x22a630, 0x22a600 | 0x227270, 0x227200, 0x2271a0, 0x227140, 0x2270e0, 0x227070 | `CNode::SetMatrix`, `SetPosition`, both `SetRotation`, both `SetScale` | no `m_nodeEx->OnMove(this)` (slot +0x10 of the old table); the flag word as a halfword | the OnMove calls deleted |
| 0x229430 | 0x225d50 | `CNode::SetDynamicLight` | the children get `m_dynamic_light` (mask -5) and the grandchildren `SetDynamicLight` (was `m_dynamic_motion`, mask -3, and `SetDynamicMotion`) | a plain recursion into SetDynamicLight |
| 0x228960 | 0x2251d0 | `CNode::RemoveDecals` | a second argument (a1): an instance node (type 2) with visuals replaces it by its own m_vid unless it is -1; every visual's decals of that id go back; the children get the same id (the prototype inlined one child level, each node its own m_vid) | `RemoveDecals(int id)` (guess: name and type) |
| 0x22aac0 | 0x227650 | `CNode::DeleteChild` | a found child gets `RemoveDecals(0)` first (0x22aaf0 (release)) | the call added |
| 0x228a60 | 0x2253a0 | `CNode::ApplyDecal` | a sub-mesh visual (type 2) now calls the new mesh decal 0x3264b0 (release) with its mesh (+0x6c), the mesh matrix, its matrix id (+0x68), proj, opacity, dir, handle and the world-to-UV matrix; `CVisual::ApplyDecalRender` gets `pos` as a new third argument | as the release (done with zVisual, 2026-11-29: `CMesh::ApplyDecalRender`, guess: the name, by the callers' symmetry with CVisual::ApplyDecalRender; the name sheet's rows read it the other way) |
| 0x229950 | 0x2263a0 | `CNode::~CNode` | no `CWorld::FindTextureAssetCharacter` call; line tags 1311 / 990 / 967 (1310 / 989 / 963) | as the release |
| 0x22bc40 | 0x228850 | `InitNodeParams` | bit 22 of +0x5c (`m_NOTUSED`) copied right after the bit-23 copy (`m_hasVisuals`; 0x22c030..0x22c094 (release)), 0 without a source | the line added there |
| 0x22b260 | 0x227e40 | `CNode::_Copy` | the inline SetName / SetModelname tags 967 / 968, 2771 / 2774 | explicit tags (were `__LINE__` macros) |
| 0x2282c0, 0x229c50, 0x228030 | 0x224b30, 0x2266d0, 0x2248a0 | `CNode::Create`, `SetName`, `SetModelname` | line tags 967 / 968, 2771 / 2774 (963 / 964, 2759 / 2762) | tags |
| 0x229810, 0x229780, 0x229730 | 0x226260, 0x2261d0, 0x226180 | `AllocateAtomBasePtrs`, `ShrinkAtomBasePtrs`, `FreeAtom` | line tags +1 (1286 / 1291, 1301 / 1303, 1311) | tags |
| 0x22a4d0, 0x226c80 | 0x226f50, 0x223390 | `CNode::GetRadius`, `CLight::Read` | `sqrtf` inline as `sqrt.s` | compiler only |
| 0x228cb0, 0x22ab80, 0x22ad30, 0x22ae10, 0x22af70 | 0x2255c0, 0x227720, 0x2278e0, 0x2279d0, 0x227b40 | `AddDI`, `AddChild`, `DeleteVisuals`, `DeleteVisual`, `AddVisual` | the flag word as a halfword | compiler only |
| 0x22a750 | 0x2272e0 | `CNode::UpdateGrid` | the parent world's grid at +1664 | source unchanged |
| 0x226da0 | 0x2234c0 | `CNode::CreateInstance(CSaveLoad &)` | the model name's free tagged 976 (was 980) | tag |
| 0x226f40, 0x227240, 0x2273d0 | 0x223660, 0x223a30, 0x223c30 | `CNode::Read`, `ReadDataBegin`, `Read(CSaveLoad &, CNode *)` | a key's children are an array (zArchive's vector), so the walks are pointer loops; `m_version` +1208 | source unchanged |
| 0x22d4a0, 0x22dcd0, 0x22dde0, 0x22df80 | 0x22a080, 0x22a920, 0x22aa70, 0x22ac50 | `CWorld::Read`, `LoadPalettes_PS2`, `LoadTextures_PS2`, `LoadAssetLib_PS2` | the same array walks | source unchanged |
| 0x22e540 | 0x22b220 | `CSaveLoad::CSaveLoad` | `m_zed_filename` +184 | source unchanged |
| 0x233d70 | 0x2307a0 | `CAssetMgr::GetLoadedLibRef` | the stack CSaveLoad 16 bytes larger (frame 1376) | source unchanged |
| 0x22d560 | 0x22a170 | `CSaveLoad::Load` | the new "WorldTextSpecs" fetch (16 bytes into a stack buffer, copied to +0xcc only when found) after the starlight scope colour; the free's tag 1852 (1838); the strdup keeps "zworld.h" 376 | as the release |
| 0x22e630 | 0x22b310 | `CRenderMap::Update` | the box is new 0x2b1d10's (zSeal; guess `GetWorldBounds`): the bounds of the caster's first child's subtree, into a static box zeroed each call (0x4f1ad0 (release)); no boxAdjust; the centre is the box centre plus the caster's position (was through the whole caster matrix, ApplyMatrix); range 1.5 times the largest side (was 2); the corner transform inline VU0 code; an inline unit-initialised matrix with a never-set "pushed" flag that would pop CStack | the release's centre, range and static box; waiting for zSeal: the box (the caster's own box stands in). Done with zSeal (2026-12-10): node_shadow.cpp:CRenderMap::Update (GetWorldBounds). |
| 0x22ef10 | 0x22bc30 | `CRenderMap::CRenderMap` | the least axis with `fabsf` in float (was `fabs` in double, `fptodp` / `dptofp`, `_dpflt`); the shadow vector at +1652 | `fabsf` |
| 0x230cc0 | 0x22dc50 | `CWorld::RemoveDecals` | first `CMeshDecal::m_tempPool.RecycleTick()` and `CDecal::m_tempPool.RecycleTick()`, the children with id 0, then new 0x32bf00 (release) (zVisual; guess `CDecalPool::RemoveAll`) on `CDecal::m_tempPool` and `m_permPool` | as the release (done with zVisual, 2026-11-29) |
| 0x231050 | 0x22e070 | `CWorld::DeleteTextureAssetCharacter(CAssetLib *, CNode *)` | the `CNodeVector::Remove` is gone: only the empty sets are taken out, their buffers given back and deleted; called every frame by CPipe::RenderWorld | Remove deleted |
| 0x2311c0, 0x231280 | 0x22e1f0, 0x22e240 | the `_RenderPhase` / `char *` wrappers | when the library is found, the node is removed from the first set that holds it (the walk stops on success); no call of the CAssetLib overload | as the release |
| 0x2335d0 | 0x230030 | `CWorld::CWorld` | the four text-spec words last; members +16 | the four stores |
| 0x233240 | 0x22fca0 | `CWorld::~CWorld` | the soil name's free tagged 326 (321) | tag |
| 0x233160 | 0x22fbc0 | `CWorld::Initalize` | `new CCamera` gets 1376 bytes (zCamera's size) | source unchanged |
| 0x22fdb0 | 0x22cd40 | `CWind::CmdParseWind` | `_calloc` line tag 3029 (2850) | tag |
| 0x2353a0 | 0x231dd0 | `CRipple::Tick` | float to s16 inline (`cvt.w.s`, was `fptosi`) | compiler only |
| 0x235690 | 0x232080 | `CRipple::Init` | empty (`jr ra`): no ripple free pool | body emptied |
| the rest (0x22fba0 .. 0x2330c0) | | the other CWorld functions and CWind::CmdTickWind | CWorld's members 16 bytes further only (each mark names them) | source unchanged |

## New functions

| release | file | name | what |
|---|---|---|---|
| 0x231930 | node_world.cpp | `f32 CWorld::GetLightLevel(const CPnt3D *, u32 flags, f32 radius)` (name: the user's decision, row 72) | ambient (unless flag 2), the three directional colours times 0.999999 (unless flag 1), the active point lights of the grid cell under the point (unless flag 4; zGrid's new `CGrid::GetCell`) attenuated between min and max range, weighted 0.4901 / 0.4657 / 0.0441. Caller: the new seal concealment 0x2c0cc0 (release) |
| 0x231f00 | node_world.cpp | `CWorld::GetAltitude(const CPnt3D *, float, bool)` (name: the user's decision, row 73) | GetAltitude with `m_AltitudeCharacters = !b` for the call, restored after |
| 0x2320d0 | node_world.cpp | `CWorld::GetIntersect(const CPnt3D *, const CPnt3D *, bool)` (name: the user's decision, row 74) | GetIntersect with `m_IntersectCharacters = !b`, restored after |
| 0x235620 | node_wave.cpp | `UnpackVertex(const s16 *, const f32 *, f32 *)` (the user's name, approved-names.tsv row 71, 2026-12-03; was `fn_00235620`; declared in znode.h) | the VU0 / MMI vertex unpack CVisual::ApplyDecal calls three times: four s16 to float with 4 fraction bits, x / y / z plus the offset record; written in portable C. Owner by position only |

Names brought to the user's decisions on 2026-12-04 (rows 72 to 74).

## Removed functions

| prototype | function | source |
|---|---|---|
| 0x224210 | `CLight::_Write` | definition and declaration deleted, fence kept; the slot is gone from three tables |
| 0x225e80 | `CNode::SetDynamicMotion` | deleted; SetDynamicLight recurses into itself |
| 0x22c1a0 | `CNode::GetClosestNode` | deleted (and the libvu0 include it needed); its zSeal callers changed to compile (below) |
| 0x22dfa0 | `CWorld::FindTextureAssetCharacter` | deleted; the destructor's call too |
| 0x232170 | `RTPool<CRipple>::RTPool` | a template instance, no fence; Init no longer makes the pool |

## Statics

- 0x4f1ad4, 0x4f1ad8, 0x4f1adc, 0x4f1ae0, 0x4f1ae4 (release), `new`: the 24-byte static box of
  CRenderMap::Update at 0x4f1ad0 (release) (its first word falls inside the map's `@1598` row
  0x4f1ac0, `size-unconfirmed`); a function-local `static CBBox bounds` (guess: name).
- 0x4677d8 (release), `new`: the "WorldTextSpecs" literal (Load's mark).
- `boxAdjust` (exact row): the release's Update no longer reads it; only `__sinit_node_shadow.cpp`
  stores its zeros. Kept (no reader left in the port either).
- The three vtable rows: above. `__sinit_node_wave.cpp` (deviating, no fence) needs no source.

## Touched outside the module

- `src/gamez/zAnim/zanim.h`, `zanim_anim.cpp`: `CZAnimEx::OnWeaponHit` returns int (0 on every
  path, as 0x1d0330 (release)) to override the corrected CNodeEx slot. No mark.
- `src/gamez/zSeal/zseal.h`, `seal_ex.cpp`: `CSealEx::OnWeaponHit` returns int (the release's tail
  call returns CZSealBody::OnWeaponHit's 0; the port returns 0 after the call). No mark.
- `src/gamez/zFTS/fts_action.h`, `fts_action.cpp`: `CNodeAction::OnAction` returns int
  (`return ExecuteAction(...)`, the release's tail call). No mark.
- `src/gamez/zSeal/seal_ctrl.cpp` (`CSealCtrl::TickMPBomb`) and `seal_control.cpp`
  (`CSealCtrl::TickPickups`): the GetClosestNode searches are gone, and both now do what the
  release does with members that exist (no marks; zSeal owes them). TickMPBomb (0x28f160
  (release)) steps the timer when the engaged node is the reticle action's node, or else when
  it is `m_last_reticule.m_node` (seal +828, 0x28f1c4..0x28f1dc (release); +800 is
  `m_last_reticule`, as GetReticuleDi 0x2a7480 (release) returns); it no longer sets the
  defusal node. TickPickups (0x290a50..0x290b04 (release)) sets the defusal node to
  `m_last_reticule.m_node` when the dropped MP bomb's node lies within 10 of the hit point
  (x / z, `< 100`) and the hit point within 25 of the seal's `m_posW` (+28, `< 625`), else NULL.
  Network only. Done with zSeal (2026-12-10): seal_ctrl.cpp:TickMPBomb; seal_control.cpp:TickPickups (marked).
- Waiting lines this work finishes: `src/gamez/zRender/zrndr_pipe.cpp` (the RenderWorld comment),
  `notes/stage4-zRender.md` and `notes/stage4-zParticle.md` ("Done with zNode" lines); and the
  comment at `CRipple::m_ripplefreepool` in `src/gamez/zTexture/ztex.h` (prototype / release).

## Other modules must follow

- zVisual: `CVisual::ApplyDecalRender` takes `pos` as a new third argument and the new mesh decal
  0x3264b0 (release) is called by CNode::ApplyDecal for a sub-mesh (both wait here); the new
  `CDecalPool::RemoveAll` (0x32bf00 (release)) is called twice by CWorld::RemoveDecals (waits
  here); CVisual::ApplyDecal calls `UnpackVertex` (written here, `znode.h`; was `fn_00235620`). Done with zVisual,
  2026-11-29 (`stage4-zVisual.md`).
- zSeal: the new `GetWorldBounds` (0x2b1d10 (release), seal_env.cpp) for CRenderMap::Update (waits
  here); the new concealment 0x2c0cc0 (release) calls `CWorld::GetLightLevel` twice; the marks of
  TickPickups (the defusal test) and TickMPBomb (the second timer step), written here without
  marks (above). Done with zSeal (2026-12-10): node_shadow.cpp:CRenderMap::Update; seal_sensors.cpp:GetConcealment; seal_ctrl.cpp:TickMPBomb; seal_control.cpp:TickPickups.
- Callers of the new CNodeEx slot +0x10 (`IsAlive`, guess): zSeal `CZKit::HandleFireWeapon`
  (0x2b79d0 (release), on the extension of `m_last_reticule.m_node`, seal +828) and
  `CZKit::TickExplosives` (0x2b9ff0 (release), on the extension of an intersect hit's node,
  +28 of the hit); Apps/FTS/hud `BitmapReticule::UpdateColor` (0x3ef408 (release), on the
  +828 node's extension). The UpdateColor call: done (apps/fts/hud part b, 2026-12-04); the two zSeal callers wait
  for seal_kit.cpp's part. Done with zSeal (2026-12-10): seal_kit.cpp:HandleFireWeapon / TickExplosives (IsAlive).
- zAnim (`zAnimObjectMotionTick`) and zFTS (`ftsGetAltitudeApprox`): call the new bool overloads
  of `CWorld::GetAltitude` / `GetIntersect` where the release does; zAnim: `CZAnimEx`'s override of
  the new CNodeEx slot (0x1c9770 (release)), and the five removed CNodeEx rows have no source.
  The override and its mark: done by zAnim part A, 2026-12-04 (`stage4-zAnim.md`); the
  GetAltitude / GetIntersect calls in `zAnimObjectMotionTick` are zAnim part B's. Done (zAnim part
  B, 2026-12-04).
- Apps/FTS (`st_menu.cpp`): CMenuState::Init's call of `CCamera::GetLandmarkFarPlane` is zCamera's
  item for Apps/FTS; nothing of it depends on zNode.

## Mark check

`srcmarks.py --check gamez/zNode`: ok (8 compiler only, 9 data, 83 deviating, 4 new, 4 removed,
44 source unchanged; notes: `__sinit_node_wave.cpp` and the RTPool constructor without source, the
three vtables marked without a fence, `@1598` / `@1227` size-only). Two fences stand twice in a row
at the base (`Read__Q23zdb5CNodeFRQ23zdb9CSaveLoadPQ23zdb5CNode`,
`CreateInstance__Q23zdb5CNodeFRQ23zdb9CSaveLoad`): the marks sit between the copies.

## Behaviour risks for stage 5

- Character texture sets: a character's node now leaves only the first set that holds it, and
  empty sets are deleted every frame by RenderWorld (zRender already calls it).
- CRenderMap: the shadow range is 1.5 times the box (was 2) and the centre ignores the caster's
  rotation, while the box is still the caster's own until zSeal's GetWorldBounds exists: shadows
  of rotated or child-built casters may sit or scale differently from the release. Done with zSeal (2026-12-10): node_shadow.cpp:CRenderMap::Update.
- Decals: removal is per instance id now (0 from the world and DeleteChild); a deleted child loses
  its decals; the decal pools are emptied by RemoveAll (zVisual, 2026-11-29).
- No CNodeEx hears moves any more (no override did anything with OnMove).
- CRipple::Init makes no pool: a ripple that ever ended would push into NULL; neither executable
  starts one.
- TickMPBomb / TickPickups (network only): the defusal node now comes from the last reticle
  hit (TickPickups), as the release.

## Corrected on the way, not release changes

- `CNodeEx::OnWeaponHit` and `OnAction` return int in both executables (`li v0,-1` at 0x1cfea0 and
  0x1d0750 (release); `move v0,zero` at 0x1cfeb0 and 0x1d0760 (release)); they were declared void.
  The three overrides follow (above).
- `CNode::_Copy`, `CreateInstance`, `CSaveLoad::Load`: the allocation tags were the port's
  `__LINE__`; they are the release's numbers now.
