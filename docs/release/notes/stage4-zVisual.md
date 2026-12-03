# Stage 4: gamez/zVisual

Files: `src/gamez/zVisual/zvis.h`, `vis_vector.h`, `vis_main.cpp`, `vis_mesh.cpp`, `vis_bands.cpp`,
`vis_decal.cpp`, `vis_texfx.cpp` (`vis_local.h` needed nothing). Map rows: 147 exact, 28
deviating, 21 new, 3 removed (`notes/zVisual.md`). Worker `socom-release-stage4-w15`, 2026-11-29.

Second agent: `socom-release-stage4-check-k16`, 2026-12-03: matches the release (the layouts, every changed function, CMeshDecal::AddDecal word by word, 19 unchanged / compiler-only and 13 exact rows sampled); its corrections are in, the two CMesh names swapped by the callers' symmetry.

Method: both executables' instructions side by side (the objdump listings of
`build/release/stage4-check-k8`, sliced and diffed per row, callees and data mapped through
`function-map.tsv` and `data-map.tsv`; gp-relative data with the prototype's gp 0x47cbf0 and the
release's 0x494670); vtables and strings read from both images. Ghidra was not needed. Addresses
without a tag are the prototype's.

## Layouts

`zdb::CVisual`, `CSubMesh`, `CMesh` (and `C2DVisual`): the `Write` slot (+0x1c) is gone from all
four tables; marked at the classes in `zvis.h` (data rows 0x48a910, 0x48a930, 0x48a950 (release)).

| table | prototype | release |
|---|---|---|
| `__vt__Q23zdb7CVisual` | 0x472e90, 36 bytes: ~, Render (+0x0c), ComputeBBox, UpdateCentroid, Read, Write, Get2DVisual | 0x48a910, 32 bytes: Write gone, Get2DVisual at +0x1c |
| `__vt__Q23zdb8CSubMesh` | 0x472ec0, 36 bytes | 0x48a930, 32 bytes |
| `__vt__Q23zdb5CMesh` | 0x472ef0, 40 bytes: InitMatrices at +0x24 | 0x48a950, 36 bytes and a zero pad word: InitMatrices at +0x20 (CMesh::Clone calls it there, 0x326cf8 (release)) |

`zdb::CDecal`: 288 bytes (was 272; RTArray<CDecal>'s constructor news 288, 0x32c494 (release)).

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| - | +0x110 | `CPnt3D m_pos` (new; guess: the name), then 4 pad bytes | CDecal::AddDecal's new argument copied there (0x32be54..0x32be68 (release)); no reader found in zNode, zRender or zVisual |

`zdb::CMeshDecal` (64 bytes in both): the prototype never fills one; the release does
(CMesh::AttachMeshDecal, CMeshDecal::AddDecal).

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +0 `u32 m_unk00` (only cleared) | +0 | `f32 m_life` (retyped) | `swc1 $f12,0(a0)` in AddDecal 0x32ab0c (release) |
| +0x10, +0x20, +0x30, +0x34 | same | `m_mem`, `m_select`, `m_qwc`, `m_chain` (named before) | AddDecal: `_malloc` (vis_decal.cpp:809), the texture's select qword, the tag count, the tags after the data |

`zdb::CVisData` (96 bytes in both): members the prototype only cleared are used by the release's
second (mesh) walk.

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +28 `u32 m_unk28` | +28 | `s16* m_mesh_vertex` | NextMeshVertex 0x327f98, SearchBatchVertex 0x327d48 (release) |
| +84 `u32 m_unk84` | +84 | `u32 m_matrix_id` | SelectMeshVertex 0x3282e8, SearchBatch 0x327e30 (release); matched with a type 9 packet's +0x18 word |
| +88 `u32 m_unk88` | +88 | `_word128* m_saved_pkt` | SearchMeshVertex 0x32814c, ResumeAfter 0x327eb0 (release) |
| +92 `u32 m_unk92` | +92 | `u32 m_saved_pkt_idx` | SearchMeshVertex 0x328154, ResumeAfter (release) |

New types (vis_decal.cpp, no symbols; guess: all names): the decal builder `DecalBuilder`, 11856
bytes (`operator new` in CreateDecalBuilder 0x32ba4c (release)): a `std::vector<u32>` of slots at
+0 (three a triangle), 296 groups of 40 bytes at +12, the group count at +0x2e4c; the group
`DecalBuilderGroup`: the uv `CPnt3D` +0, the vertex number s16 +12, the slot s16 +14 (-1 from the
constructor), the vertex record of each batch of the run `std::vector<u32>` +16, their matrix ids
`std::vector<u32>` +28. Its constructor 0x32bab0 and destructor 0x32b990 (release) are passed to
`__construct_array` / `__destroy_arr`. GCC gives the same 40 / 11856 bytes.

`locals` (vis_mesh.cpp, 0x476654): the 1184-byte block CMesh::Init allocates is 296 `u32` vertex
numbers in the release (CMesh::ApplyDecalRender, `localsI` their count); typed `u32*` (was
`void*`, unproven).

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x3204e0 | 0x3093c0 | `CVisual::AttachDecal` | a new argument (a CPnt3D*, the decal's position) passed to AddDecal; the instance's last decal is found before the pool is asked; m_next cleared before AddDecal | as the release; new signature |
| 0x320630 | 0x309500 | `CVisual::ApplyDecalRender` | a new argument after opacity (pos, a3), passed to ApplyDecal unrotated | as the release |
| 0x320820 | 0x3096e0 | `CVisual::ApplyDecal` | pos passed to AttachDecal; a corner with decompression scale 1 goes through UnpackVertex (three calls, 0x320998, 0x320a68, 0x320b40); each corner's vertex record and index pointer are kept, and normals, uv, triangle normal and index are written only for a taken triangle (the second corner's normal still lands in the third record) | as the release; UnpackVertex through an aligned local (its fourth word would land on m_color, which is written after) |
| 0x321030 | 0x30a040 | `hookupVisuals(CZAR*, CModel*)` | the inlined ~CVisBase's `_free` line 115 (was 116) | source unchanged (the tag is written in ~CVisBase) |
| 0x322850 | 0x30b860 | `CVisual::VuShadowMap` | CMatrix::operator() inline | compiler only |
| 0x3229f0 | 0x30ba40 | `CVisual::VuLightMap` | with m_applyScaleColor each light map's rgb becomes the scale colour (x 1.4 for a CMesh, x 0.33) times (r + g + b + its blue) (vmulax / vmadday / vmaddaz / vmaddz.xyz, 0x322c34), as the particles' lens tint; CMatrix::operator() inline | as the release |
| 0x322e30 | 0x30bda0 | `CVisual::VuBatchProgram` | the MULTIPASSING entry follows the detail-map entries (was before them), in both clip modes | as the release |
| 0x3233e0 | 0x30c350 | `CVisual::VuObjectSetup` | m_vtype read at the scale-colour test (was a bool kept from the entry) | written so; same result |
| 0x323850 | 0x30c7c0 | `CVisual::GetChainData` | the subface qwords are taken off m_dmaQwc | as the release |
| 0x324060 | 0x30cfd0 | `CVisual::AlphaEnable` | zVid_ZTestOnWriteSet gets !enable (was enable) | as the release |
| 0x3241a0 | 0x30d130 | `CVisual::Read` | `_free` / `_malloc` lines 942 / 955 (were 938 / 951) | tags |
| 0x324320 | 0x30d2b0 | `CVisual::CopyBuffer` | `_malloc` line 879 (was 875) | tag |
| 0x3244e0 | 0x30d470 | `CVisBase::CVisBase` | `_malloc` line 100 (was 101) | tag (the zmalloc macro replaced by the explicit call) |
| 0x324560 | 0x30d4f0 | `CVisual::SetBuffer` | `_malloc` line 746 (was 742) | tag |
| 0x324ad0 | 0x30da60 | `CVisual::GetTextureSelectBlock` | `_calloc` line 517 (was 519) | tag |
| 0x324c10 | 0x30dba0 | `CVisual::~CVisual` | `_free` lines 448 / 468 (were 450 / 470) | tags |
| 0x324e30 | 0x30ddc0 | `CVisBase::~CVisBase` | `_free` line 115 (was 116) | tag (zfree replaced) |
| 0x3268f0 | 0x30f150 | `CMesh::~CMesh` | `_free` line 240 (was 238) | tag |
| 0x326ad0 | 0x30f330 | `CMesh::Clone` | the copy's `_malloc` line 89 (was 87); InitMatrices through +0x20 | tag in CopyMeshLOD |
| 0x326f50 | 0x30f7b0 | `CMesh::AddLOD` | the copy's `_malloc` line 89 | as above |
| 0x3281c0 | 0x310560 | `CVisData::NextVertex` | the index list's flag byte is found by the pointer's low two bits being 3 (was the index number since the batch's first, modulo 3) | as the release |
| 0x328470 | 0x3107b0 | `CVisData::SearchVertex` | the same test in the skip loop (was i % 3 == 0) | as the release |
| 0x32b690 | 0x312e20 | `CMeshDecal::FreeMem` | `_free` line 534 (was 518) | tag |
| 0x32b6e0 | 0x313190 | `CMeshDecalPool::RecycleTick` | the inlined FreeMem's line 534 | tag |
| 0x32bb60 | 0x312e80 | `CDecal::AddDecal` | a new CPnt3D* argument copied to m_pos (+0x110); m_next no longer cleared here | as the release |
| 0x32c430 | 0x3137d0 | `RTArray<CDecal>::RTArray` | `new` of 288 (was 272) | template, no fence; follows sizeof(CDecal) |
| 0x32c8c0 | 0x313bc0 | `CTextureFX::ScrollTexture` | the two float-to-int conversions inline (cvt.w.s, were fptosi) | compiler only |
| 0x32d390 | 0x2322c0 | `std::__list_imp<const void*>::resize` | compiler-made (node_wave.cpp emits it) | nothing |

## New and removed

| release | function (guess: the name, unless said) | what it does |
|---|---|---|
| 0x3264b0 | `CMesh::ApplyDecalRender(CMatrix* mtw, u32 matrix_id, CPnt3D* proj, f32 opacity, CPnt3D* dir, CTexHandle*, CMatrix* worldToUV)` (by the callers' symmetry; name sheet -2 row 419 reads it ApplyDecal) | CNode::ApplyDecal's call for a sub-mesh: model-to-UV and inverse matrices, proj and dir into model space, then 0x325fb0 |
| 0x325fb0 | `CMesh::ApplyDecal(u32 matrix_id, f32 opacity, CPnt3D* proj, CPnt3D* dir, CMatrix* toUV, CTexHandle*)` (by the callers' symmetry; row 418 reads it ApplyDecalRender) | the mesh walk over matrix_id's batches (positions s16 / 32768 * 10); a triangle facing against dir (normal from the corners, . dir < -0.005) whose uvs touch the unit square within 2 goes into the builder (new vertices by `locals`); a batch is attached when the walk crosses a batch or 85 indices are in; returns the triangles |
| 0x325ea0 | `CMesh::AttachMeshDecal(f32 life, u32 tris, CTexHandle*)` (row 417) | a CMeshDecal from the perm (life < 0) or temp pool, cleared, built (AddDecal), appended to m_mesh_decals, FlushCache |
| 0x328290, 0x3280c0, 0x327fc0, 0x327ee0, 0x327eb0, 0x327df0, 0x327d00 | `CVisData::SelectMeshVertex`, `SearchMeshVertex`, `SearchMeshVertexInPacket`, `NextMeshVertex`, `ResumeAfter`, `SearchBatch`, `SearchBatchVertex` (rows 208, 406, 207, 405, 404, 403, 206) | the mesh walk: select the mesh's chain and a matrix id; a type 9 packet with that id opens a run, its mode 2 type 10 batch is searched (records at +16, index list in the type 11 packet); NextMeshVertex flags a crossed batch; ResumeAfter / SearchBatch / SearchBatchVertex find the same vertex (key halfword +6) in the run's later batches |
| 0x32aad0 | `CMeshDecal::AddDecal(f32 life, u32 tris, CTexHandle*, CMesh*, std::vector<CMatrix*>*)` (row 407) | the decal's block (`_malloc` vis_decal.cpp:809): per batch of the run with a vertex, REF type 9 (the batch's matrix) and REF type 10 (STCYCL, UNPACK V4-16, header {program 2 / 1, tris, matrix id, vertices}, the records with slot * 2 in halfword 3, MSCNT); REF type 11 with the slots, two GIF tags, the batch header, the uvs (V2-16, 4096 to the unit, clamped), MSCNT; the last batch's program 6 (one batch) or 5 |
| 0x32b4c0 | `DecalBuilderAddGroup` (row 408) | a group for a new vertex: uv, number, slot, record, matrix id, then the same vertex in the run's later batches |
| 0x32ba40, 0x32ba20, 0x32b910, 0x32b8c0 | `CreateDecalBuilder`, `ResetDecalBuilder`, `DestroyDecalBuilder`, `DecalBuilderPushIndex` (rows 414, 413, 411, 410) | new / clear / delete the builder (global 0x48e544 (release)), push a slot |
| 0x32bab0, 0x32b990 | `DecalBuilderGroup::DecalBuilderGroup`, `~DecalBuilderGroup` (rows 415, 412; the type has no name) | zero uv, 0 and -1; the destructor clears the matrix-id list's size |
| 0x32b7d0 | `CMeshDecalPool::Get(bool)` (row 409) | CDecalPool::Get on the CMeshDecal array |
| 0x32c600 | `RTArray<CMeshDecal>::GetNext` (row 209) | the template (rt/rtarray.h), compiler-made for Get; a comment mark in vis_decal.cpp |
| 0x32bf00 | `CDecalPool::RemoveAll()` (row 416) | RecycleTick's loop (inline in the release; its decals always from CDecal::m_tempPool), then DereferenceDecals for every decal still in use in this pool's array; CWorld::RemoveDecals calls it on both CDecal pools |

The names of 0x3264b0 and 0x325fb0 follow the callers' symmetry (the second agent's correction,
2026-12-03): CNode::ApplyDecal calls 0x3264b0 for a sub-mesh (0x228b80 (release)) where it calls
CVisual::ApplyDecalRender (0x320630 (release)) for other visuals (0x228bac (release)); both build
the matrices and call the walk (0x325fb0, CVisual::ApplyDecal 0x320820 (release)). So 0x3264b0 is
`CMesh::ApplyDecalRender` and 0x325fb0 `CMesh::ApplyDecal`, still guesses; the name sheet's rows
418 / 419 read them the other way.

Approved names (approved-names.tsv, 2026-12-03): SelectMeshVertex 0x328290, SearchMeshVertexInPacket
0x327fc0, SearchBatchVertex 0x327d00 and RTArray<CMeshDecal>::GetNext 0x32c600 (accepted), and
UnpackVertex 0x235620 (zNode, the user's name, was fn_00235620); the other new names stay guesses.

Removed: `CVisual::Write`, `CSubMesh::Write`, `CMesh::Write` (definitions and declarations deleted,
fences kept); their "vtype" string (@1537, 0x459a40) is named in the CSubMesh / CMesh marks.

## Statics

| release | prototype | static | source |
|---|---|---|---|
| 0x48e544 | - | the decal builder pointer (`s_decalBuilder`; guess: the name) | new, vis_decal.cpp |
| 0x48e548 | - | CMeshDecal::AddDecal's word cursor (`s_decalWord`; guess: the name) | new, vis_decal.cpp |
| 0x48a910, 0x48a930, 0x48a950 | 0x472e90, 0x472ec0, 0x472ef0 | the three vtables | marks at the classes (zvis.h) |
| 0x44c030, 0x48e540, 0x48e550 | decalps, init$1286, @1691 | size-only rows | nothing |

## Touched outside the module

- `src/gamez/zNode/node_main.cpp` (zNode, checked: its waiting line finished): CNode::ApplyDecal
  calls `CMesh::ApplyDecalRender` for a sub-mesh (with `m_mesh`, `m_matrix_id`) and passes pos to
  ApplyDecalRender; the mark no longer waits.
- `src/gamez/zNode/node_world.cpp` (zNode, checked): CWorld::RemoveDecals calls
  `CDecalPool::RemoveAll` on CDecal::m_tempPool and m_permPool; the mark no longer waits.
- `docs/release/notes/stage4-zNode.md`: the two rows and the follow lines say done with zVisual.

## Other modules must follow

- zUI (or wherever C2DVisual's table is owned): `__vt__9C2DVisual` (0x48ada0 (release)) lost the
  Write slot; the source needs nothing (C2DVisual inherits it).
- zRender: VuUpdate (exact) already draws CMesh::m_mesh_decals; with the release they are no
  longer empty.

## Behaviour risks for stage 5

- Mesh decals are new and untested: the decal block layout (VIF codes, the program numbers 1 / 2
  / 5 / 6 of the VU1 microcode) is written from the instructions only; a wrong word would draw
  garbage on skinned meshes hit by blood or bullet decals. The builder holds 296 groups and the
  `locals` table 296 vertex numbers; the 85-index limit keeps them within bounds as in the release.
- CVisual decals keep their position (CDecal::m_pos) without a known reader.
- AlphaEnable now turns the z-test-on-write off when alpha is on (the release's choice).
- GetChainData's shorter base chain changes what VuUpdate sends for visuals with subfaces.
- VuLightMap's scale colour changes light-map colours whenever m_applyScaleColor is set.

## Corrected on the way, not release changes

- `locals` is `u32*` (proven by the release's use; the prototype never read it).
- CVisBase's constructor and destructor now pass vis_main.cpp line tags explicitly (the zmalloc /
  zfree macros gave the port's own line numbers).
