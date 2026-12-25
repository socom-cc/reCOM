# Stage 4: gamez/zVisual (SOCOM 2 prototype)

Files: `src/gamez/zVisual/` (`vis_main.cpp`, `vis_mesh.cpp`, `vis_bands.cpp`, `vis_decal.cpp`, `vis_texfx.cpp`, new
`vis_ripplefx.cpp` and `.h`, `vis_local.h`, `zvis.h`). Map rows: 149 deviating, 73 new, 29 removed, 18 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every authored deviating and new function with the target,
also what the emulator had not reached, and the functions of zRender that send the packets. Three small differences without an effect
on the picture, corrected: which world `RenderVisual` asks for the material, the start value of `m_rangeSqdToCamera`, `CVisData`'s constructor.

Method: every deviating and new authored function read in the instructions of `s2_proto.elf`, then most of them run against
our compiled source (see Checks). Ghidra read-only. Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**A node has a packet of its own.** `VuUpdateNode` (0x3746a0) sends once per node what was in every visual's packet: the matrix, the
camera's clip vectors in model space, the added colour with the opacity, the lens tint, the local lights. `VuObjectSetup`
(0x374250) is left with 4 qwords: clip word and light scales, the true-colour scale, the fog. The FOV status and the opacity
are `VuUpdateNode`'s arguments now, so `NodeSetup` and `VuUpdate` lost theirs. The header is one qword (was two). Both layouts
stand at the head of `zrndr_vu1.vsm`.

**The map passes stand inside the command list** (`VuMapPasses`, 0x3738c0), each with its data right behind its command; the
separate list of multipass entries is gone. New passes: the material's environment map (`VuEnvMap`, 0x373120) and a projected map
(`VuProjectedMap`, 0x373630).

**Materials.** `CMaterial_Object::Read` (0x378c30) reads "Material_Palette", one key a material with a record of 60 bytes and perhaps a
texture name; one with a name is an environment map. A visual names its material in a byte (1-based).

**Lens tints** take the place of `m_applyScaleColor` (written with zParticle). A node's two bits `m_render_group` choose one of the
four. A visual's new bit 19 lets the camera's altitude fog act on it.

**Meshes.** `Clone` (0x376af0) keeps the copy's root node. `ApplyDecal` (0x376010) makes the matrices for each batch below that node
and first brings a mesh that was not drawn in this frame up to date (zNode's `UpdateMeshMatrices`); `ApplyDecalRender` is gone.
A permanent mesh decal goes back to its own pool (was always the temporary one). A detail level past the last is the last.

**Decals** may lie 0.2 outside the unit square (`UVCompare`, 0x37ca20).

**Buffers.** A visual without a chain for each instance has one that all share (`hookupVisuals`, 0x370fe0). Batch data are copied
only when their tag asks for it (`SetBuffer`, 0x380ff0).

**Texture effects** have ids (`CTextureFX`, 28 bytes): `Add` (0x37db90) joins effects under one, `SetScrollSpeed` and `AddScroll` work on
all of an id. A move too small for the UVs is kept for the next one.

**Ripples** (`vis_ripplefx.cpp`, new). `CRippleFX` moves the vertices and tilts the normals of the nodes around a centre by a
cosine of the distance, for a time; nodes can form named groups. zAnim's RIPPLE commands and `CCoreState::Tick` will call it.

**The walk over the triangles** (`CVisData`) compares packet pointers instead of numbers; walks over the vertex records, over the
packets before the subfaces and over the subfaces are new.

**Files.** The functions from 0x380c90 to 0x381ac0 name "vis_init.cpp" in their allocations. They stay in `vis_main.cpp`, under their
fences; the marks say so. `CVisBase`'s constructor and destructor are inline in its class (line tags of `vis_local.h`). Ours are
`inline` in `vis_main.cpp`, their only user, because the release's marks stand there.

**Gone.** `m_adjustBilinearRange`; the `visData` object (a local now); `_StartingMatrix` (the release sets it and reads it nowhere; SOCOM 2
does not have it, and nothing there looks like a reader).

## Guesses

Names made up here:
- `zvis.h`: `m_fog_altitude`, `m_material_band`, `m_projectedMapCnt`, `CMesh::m_node`, `SelectBaseVertex`, `SelectSubfaceVertex`,
  `m_pkt_last`; `vis_main.cpp`: `_Header`, `_Packet`, `_ListIndex`, `_ProjectedMapColor`, `_SharedChain`; `vis_mesh.cpp`:
  `_MeshDecalDepth`, `_MeshDecalTestDepth`; `vis_decal.cpp`: `_UVMargin`, `_UVMax`, `_UVMin`; `vis_bands.cpp`: `_MaterialDirection`,
  `_ColorScale`.
- `CMaterial_band`: `m_type`, `m_unk18`, `m_owns_name`, `m_direction`, `m_ramp`, `m_inv_ramp`, `m_name`, `m_texture`.
- `CTextureFX`: `m_u`, `m_v`, `m_id`, `m_still`, `m_base`, `m_subface`, `m_texfxcount`.
- `CRippleFX`: all members; `CRippleGroup` and `CRippleFXMgr` with theirs.

## Quirks of the target kept in the source

- `hookupVisuals`: a visual that falls back to the older key sets the instance counter itself to 0, so the next instance is 1.
- `UVCompare`'s lower bound is -1.2, not -0.2.
- `CalcBasisMatrix` and the shorter `CalcWorldToUV` set one component of a vector and use the rest as the stack has it. Ours
  starts it at 0.
- A material number past the table is read at address 0 and up. Guarded in the port (`SOCOM_PORT`).
- `VuDetailMap` tests every entry's range with the same record.
- `m_projectedMapCnt` keeps the last visual's count when the maps are off.
- A command space test asks for 3 qwords where 4 are written. The space has room beyond, so nothing is overwritten.
- `RecycleTick` always takes the decals of the temporary pool; on the permanent pool, with none in use there, both read address 4.
- `CMaterial_band`'s assignment does not free a name it holds; `CRippleFX`'s names from `SetName` are never freed.
- `CTextureFX::Tick` moves a vertex once for each index entry that names it. Ids are counted up and never given back.
- `m_lensTintByDistance` (0x559a14) is written by `BitmapReticule::HudTick` (0x4d6bf0 (s2)): set with the night vision.

## Where the source stands apart from the map

- "Removed" and "new" rows that are one object: the marks say so. Without a row at their new place: `m_AmbientLightScale`
  (0x558a40), `m_ModelToWorld` (0x559a78), `m_customGlobalLight` (0x5d83b0), `_UVMax` (0x559a98), `m_projectedMapCnt` (0x559a68),
  `_ListIndex` (0x559a48).
- The map pairs `m_opacity`, `m_rangeSqdToCamera` and `m_basefog_near` with 0x559a3c, 0x559a40 and 0x559a44 (unsure). These are
  `_Header`, `_Packet` and `m_sprEndOfMP`; the first two are at 0x559a24 and 0x559a28.
- 0x559a6c and 0x559a70, `m_envFrontMapTexture` and `m_envBackMapTexture`, are given to `Apps/FTS/game/database.cpp`, which writes them.
- The running effects, the free pool and the id counter are one object in the target (0x5d8b10), passed as `this`; here they are
  statics. `CRippleFX::m_mgr` (0x5d8bb0) is likewise its functions' first argument.
- The words of the lens tint tables have one mark a table, which names them all.

## Touched outside the module

- `zRender/zrndr_pipe.cpp`: the four calls of `VuUpdateNode` and the material's texture (`RenderVisual`); `zrender.h`: `CMaterial_band`;
  `zrndr_vu1.vsm`: comments. `stage4-zRender.md` corrected.
- `zTexture/ztex.h`: `CTextureFX`.
- `zNode/znode.h`: four lines of `tag_NODE_PARAMS`, copied from zNode's branch; `CNode::UpdateMeshMatrices` and `CNodeVector::GetNode(u32)`
  declared. zNode writes both bodies: this branch alone does not link.
- `zNode/node_main.cpp`, call lines only: `Clone(other)`; the width for the texture (2); `CMesh::ApplyDecal`; `ApplyDecalRender` without the
  projection; `CTextureFX::Add`.

No mark, behaviour as before:
- `zGame/game_engine.cpp`: `CTextureFX::Init(20)`.
- `zSeal/seal_kit.cpp`: the writes of `m_applyScaleColor` and `m_scaleColor` are gone with these; the calls of
  `CVisual::SetLensTint` beside them tint the picture. zSeal still owes the fade of 0.25 s when the effect goes off (0x2f8fe8) and the
  argument of `Particle::SetLensTint`: 1 off, 0 on (0x2f900c, 0x2f9084).

## Checks

- **The packets.** An emulated R5900 with VU0 and the scratchpad (untracked), the target's instructions against our compiled source, on random
  scenes with every switch varied: `AddLocalLight`, `NodeSetup`, `VuUpdateNode`, `VuUpdate` with the render-map pass, detail maps, subfaces, all
  map passes, decals, and full packets. 2000 runs, 11,447 packets, 531,470 qwords: the same to the byte, the words nobody wrote included.
- **The microcode.** Our packets run through an interpreter of the VU1 program (0x5001b0): 1650 runs with 1500 node, 1500 object and
  3171 program packets in the last 1500, 5724 batches, 21,936 kicks. No address, branch or kicked word depends on a word that was not
  written, and each pass reads its data right behind its command. Not run there: `vuCMesh` (82) and `vuBuildNormals` (102); their
  commands were compared with the target's only.
- It found one fault, corrected: a float constant one bit low.
- The other functions, both sides, random runs, no difference:
  - the walks 200, the texture effects 100, the ripples 120;
  - `CalcBasisMatrix` and both `CalcWorldToUV` 200; `CVisual::ApplyDecalRender` and `ApplyDecal` 300; `CMesh::ApplyDecal` 1050, 300 of them with the
    true bounds of `UVCompare`;
  - `SetBuffer`, `CopyBuffer` 120; `CMesh::Clone`, `SetLOD` 150; `CMaterial_band`'s assignment 150; `hookupVisuals` 100;
  - decals from the pool to the chain and back, 300 runs (the quirk of `RecycleTick` stops 5 of them at the same step on both sides); mesh
    decals with builder, chain and pools 250 (488 decals);
  - the static initialisers and start values of 22 objects: 19 the same, 3 are constants in our code.
- zRender's functions that call `VuUpdateNode`, with zRender's own test: `RenderVisual`, `RenderNode`, `RenderAtom`, `RenderUiNode`, the shadow
  functions 150 runs each, `RenderWorld` 60. No difference.
- Replaced by stand-ins on both sides: the heap, strings, texture lists, `CZAR`, `UpdateMeshMatrices`.
- By reading only: the constructors and destructors of `CVisual` and `CMesh`, `Release`, `DrawLOD`, `hookupMesh`, the `Read` functions of the
  bands and materials, `GetTextureSelectBlock`, `ResolveTextureName`, `ColConvTo3D`.
- `diff4.py` before each "compiler only".
- `zrndr_vu1.vsm` assembled again: no word differs.
- `srcmarks.py --lane apache-proto --check` of every other listed module: ok. `--all`: exit 0. Of this module: ok.
- All 250 units of `src/` compiled with the port's compiler on the final source: no failure. `zrndr_pipe.cpp` and `seal_kit.cpp` once more with
  the trace on: no error.
- `literals.py`: 998 literals, 0 off. `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.

## Open points

- Callers not written yet: zAnim's RIPPLE (0x1e0890), RIPPLE_NODE_GROUP (0x1e0720) and scroll commands (0x1dd4f0, 0x1dd960);
  `CCoreState::Tick` (0x4b14f0) calls `CRippleFX::Tick` after the interpolated tick when not paused; `CMission` calls `CRippleFX::Uninit`
  twice (0x225294 in `ReOpen_Unload1`, 0x2240fc in `Close`).
- `_SharedChain` (0x559a90) stays set after the hookup when the last visual shared its chain; `SetBuffer` then does not count the chains
  of a particle's fragments, and their buffers are never freed. A quirk of the target; ours clears it at the end (`SOCOM_PORT`).
- `CPipe::RenderCellClutter` (0x27e580) draws a reflecting cell's visual with the node packet of the node before it, as the target does.
- SOCOM 1's data never set the bit `m_fog_altitude`; the constructor does.
- `port/test/vu1_test.cpp` sends the node's packet now (`VuUpdateNode`) before it draws; it and `port/test-hooks/kit/hook_kit.cpp` compile
  again. The picture of the first was not looked at.
- Not run in PCSX2.
