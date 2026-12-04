# Stage 4: gamez/zRender

Files: `src/gamez/zRender/zrndr_pipe.cpp`, `zrender.h`, the VU microcode `zrndr_vu0.vsm` and
`zrndr_vu1.vsm` (both changed in the release: see "VU microcode"; `zrndr_init.cpp` unchanged).
Map rows: 36 exact, 21 deviating, 1 new, 2 removed (`notes/small-3.md`). Worker
`socom-release-stage4-w9`, 2026-11-28; the microcode, the marks and notes after the check
`socom-release-stage4-w10`, 2026-11-29.

Second agent: `socom-release-stage4-check-k11`, 2026-11-29: the pipe and its header match; the two microcode sources had not followed. Done by `socom-release-stage4-w10`: both assemble to the release's microcode word for word (VU0 1004 of 1004, VU1 3824 of 3824), which the coordinator confirmed in its own linked build.

Method: both executables' instructions side by side (objdump listings of 0x235800-0x24a200 and
0x482c00-0x483200 (release), 0x232600-0x246700 and 0x46b700-0x46bc00 (prototype)), callees and
data mapped through `function-map.tsv` and `data-map.tsv`; Ghidra read-only for the prototype
types (CPipe, CCamera, CGSTexBuffer, `__vector_pod`) and release decompilations. Addresses
without a tag are the prototype's.

## Layouts

### CPipe (1684 bytes, 1680 in the release)

The release's destructor (0x249f20), the inline constructor in `__sinit_zrndr_pipe.cpp`
(0x482fb0) and every member access agree: up to `m_doUI` (+0x640) nothing moved; three debug flags
are gone; `m_LODFilter` is read at +0x641 (RenderVisual 0x2460bc, RenderNode 0x247998, both
release); the members from the opacity stack on are 4 bytes nearer. Nothing reads +0x642/+0x643 in
either executable, so whether `m_reticuleDraw` survives is open (kept: guess).

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +0x624 | +0x624 | `m_world` | `sw s7,1572(s1)` RenderWorld 0x248804 (release) |
| +0x628 | +0x628 | `m_camera` | `lw 1576` everywhere |
| +0x641..+0x643 | - | `m_drawDI`, `m_drawNormal`, `m_drawBBox` (removed) | written only by the prototype constructor (0x2464f8..0x246508); the release's inline constructor writes none of +0x641..+0x645 |
| +0x644 | +0x641 | `m_LODFilter` (moved) | `lbu 1601` in RenderVisual and RenderNode (release), was `lbu 1604` |
| +0x645 | +0x642? | `m_reticuleDraw` | guess: kept; no access in either executable but the prototype constructor's zero store |
| +0x648 | +0x644 | `m_opacity_stack` | `sw v0,1604(a2)` in the sinit (0x4830ac (release)) |
| +0x64c / +0x650 | +0x648 / +0x64c | `m_opacity_stack_size` / `_index` | the sinit, RenderNode |
| +0x654 | +0x650 | `m_alpha` | `addiu 1616` (the list constructor at +12 of it) |
| +0x684 | +0x680 | `m_DelayedNodes` | `addiu a0,v0,1664` (the vector_deleter constructor) |
| +0x690 | +0x68c | `m_delayedNodeNum` | `sw zero,1676(a0)` RenderWorld |

`zrender.h` carries the marks at the moved members. The data row `thePipe` (0x505c10 /
0x51e150 (release), offset- and size-changed) is marked at its definition.

### The CPipe constructor (removed row 0x246440)

The release has no out-of-line constructor: `__sinit_zrndr_pipe.cpp` runs its body for `thePipe`
after the members' constructors (m_wireframe 0, m_terrain 1, the alpha list and texture vectors,
`_malloc(0x36b00, 2262)` for the 2000 alpha records, the delayed-node vector, `_calloc(4, 32, 128)`
for the opacity stack with 1.0 in it, size 32, index 0, `resize(48)`, the two texture indices 0).
The constructor `compressed_pair_imp<allocator<tag_DelayedNode>>(unsigned)` (0x246580, removed) it
called is gone with it (the vector_deleter constructor is called directly). The source: the
fence keeps its removed mark; the body is now an inline constructor inside the class in
`zrender.h`, with the release's line tags (the prototype's 2270 and 110 in comments). See "Mark
check" for the one finding this leaves.

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x248710 | 0x244780 | `CPipe::RenderWorld` | no bench stamps (the nine RCNT0 reads) and no `numCharactersRendered = 0` or `_AlphaBufUsed` store; a call of `CWorld::DeleteTextureAssetCharacter(CAssetLib*, CNode*)` (0x231050 (release)) after the decal pools' RecycleTick, with a1/a2 left as they are (the function reads neither); the bilinear range is the literal 10000 (the guarded static gone); the first walk runs while `m_ring < 3` (was 2); the far pass's mid-plane test also needs `m_far_plane != m_mid_plane`; after Particle::Render the particle texture list is no longer added to the alpha list but to the alpha buffer (`CGSTexBuffer::Add(&Particle::GetDynTexList()->m_tex_list, true)` after the decals, 0x2491e0); in the character loop the next set's buffer is loaded once when chosen (was before each in-view node while `m_assetCommon` was NULL), and `m_assetCharacter[0] = m_assetCharacter[1]` comes before the nodes; the texture-load records get no wait-time pointer; fog colour by inline `cvt.w.s` | as the release; the call passes NULL, NULL (see "zNode"); the compiler difference is a comment |
| 0x247b40 | 0x243c10 | `BuildNodeLocalLightList` | one argument, the node (a0; the prototype's a0 was the unread atom); a model-to-world matrix with a unit diagonal transforms the box's two corners (`CMatrix::Transform(&box->m_min, ends, 2)`, 0x247c28) and orders each axis, instead of the eight corners | as the release (`UnitDiagonal`, `TransformBoxEnds` helpers, inline in the ELF) |
| 0x247310 | 0x243730 | `CPipe::RenderNode` | the node matrix is tested (translation 0, unit diagonal; 0x2473a0) and the result stored in `m_mtx_is_identity` (bit 5 of +0x5f); an identity node pushes nothing (the stack top serves) and every pop tests the flag; a stack matrix with a unit diagonal FOV-tests the box from its two transformed corners (0x2475d4), the eight corners built from them as they are; no node counter; line tag 2836 | as the release (`PushNodeMatrix` / `PopNodeMatrix`) |
| 0x246620 | 0x242b70 | `CPipe::RenderNodeShadow` | the same identity test and conditional push / pop | as the release |
| 0x2463e0 | 0x242920 | `CPipe::RenderMeshShadow` | `SetLOD(0, 1)` with the literal (the guarded static `shadowLOD$2090` gone) | as the release |
| 0x246d90 | 0x2431a0 | `CPipe::RenderMesh` | no node counter; line tag 2836 (was 2840); members 4 bytes nearer; the character flag read as a halfword (zNode) | as the release |
| 0x246940 | 0x242d40 | `CPipe::RenderDelayedNodes` | line tag 2836; offsets; the character flag as a halfword | the tag |
| 0x246b40 | 0x242f50 | `CPipe::SaveDelayedNode` | offsets only | source unchanged |
| 0x245fd0 | 0x2424f0 | `CPipe::RenderVisual` | no render-node / visual counters; `BuildNodeLocalLightList(node)`; `m_LODFilter` at +0x641; the world's LOD bands 16 bytes further (CWorld) | as the release |
| 0x245ae0 | 0x241ff0 | `CPipe::CAlpha::Add` | no alpha-node counter; the sort depth is `GetScaledRangeSquared` (0x245cc8), was `GetScaledZSquared` | as the release |
| 0x245840 | 0x241d30 | `CPipe::CAlpha::Render` | no `__doParticles` tests (DrawRange, DrawFlush unconditional); `BuildNodeLocalLightList(entry->m_node)`; no alpha-visual counter | as the release |
| 0x2455d0 | 0x241ab0 | `CPipe::RenderUiNodeRecursive` | no node counter; offsets; `_realloc` line 2836 | the tag written out (see "Corrected on the way") |
| 0x248280 | 0x2442f0 | `CPipe::BuildLightMapList` | `sqrtf` inline as `sqrt.s` (twice); the light maps 16 bytes further (CWorld) | compiler only (mark) |
| 0x249470 | 0x245810 | `CPipe::RenderAtom` | the camera's `m_fovMask` at +0x554 (was +0x514; CCamera) | source unchanged |
| 0x249670 | 0x245a10 | `CPipe::Flush` | offsets | source unchanged |
| 0x249db0 | 0x246160 | `FIFO_Insert` | the marker packet's VIF code is FLUSHA (0x13000000), was FLUSH (0x11000000) | as the release |
| 0x249c70 | 0x246010 | `CPipe::FIFO_Signal(CGSTexBuffer*)` | the inlined FIFO_Insert's FLUSHA | source unchanged |
| 0x249d00 | 0x2460a0 | `CPipe::FIFO_Signal(CGSTexBuffer*, unsigned*)` | the wait-time pointer is not stored; FLUSHA | the store deleted; the argument stays (the mangled pair is unchanged) |
| 0x249e20 | 0x2461d0 | `InterruptFromVIF1` | no upload timing (the two RCNT0 reads and the `*pWaitTime` stores); the chain starts when the word at buffer +0x1c, through 0x249f10, is non-zero: the packet vector's capacity (`__vector_pod`: capacity +0, size +4, data +8); the prototype read the size (+0x20) | as the release (`m_pktbuf.capacity()`) |
| 0x249f20 | 0x2462e0 | `CPipe::~CPipe` | line tags 146 and 2268 (were 128 and 2276); offsets | the tags |
| 0x482fb0 | 0x46bae0 | `__sinit_zrndr_pipe.cpp` | the constructor inlined (above) | compiler-made, no fence |

## VU microcode

Both segments are the port's own assembly (`port/CMakeLists.txt`: `dvp-as -o <obj> <file>.vsm`,
section `.vutext`, archived with the game units). Each file was assembled that way and its
`.vutext` compared word for word with the executables (DMA tag, VIF codes, MPG addresses and
counts, the lower and upper word of every pair, the data segment): before any change both files
equalled the PROTOTYPE exactly (VU0 457/457 pairs, VU1 1903/1903, `vu1_DataSegment1` 48/48
words: the sources were faithful); against the release they gave VU0 82/499 pairs (587 of 1004
words differing, almost all from the shift) and VU1 1419/1902 (560 of 3824 words). Now both
equal the RELEASE in every word: VU0 499/499 pairs and 1004/1004 words (0x43ea80..0x43fa2f
(release)), VU1 1902/1902 pairs and 3824/3824 words (0x43fa30..0x4435ef (release)), the data
segment 48/48 (0x4435f0 (release)). No assembler difference was left over.

The changes, marked in the `.vsm` files' own comment syntax at the routine's label
(`; release 0x<EE address of the routine's first pair>: deviating; ...` / `...: new; guess:
name (...)`; the address is the release's, the label's `_$NAME` place; `srcmarks.py` does not
read `.vsm` files):

| release | VU address (release / prototype) | routine | change |
|---|---|---|---|
| 0x43ea90 | 0x0 / 0x0 | slot table | two slots added (14, 16): every routine 0x20 further on (DMA END tag 229 -> 250 qwords; second MPG chunk 201 -> 243 pairs) |
| 0x43ed50 | 0x2c0 / 0x2a0 | `vu0IntersectBBox` (slot 8) | vf10.w cleared at entry (`loi -1`, `addi.w vf10w,vf00w,i`: 1 - 1 = 0), so it is 1 on a hit and 0 on a miss, the value CDIBBox / CBBox::GetIntersect test against 1.0; the prototype added the hit's 1 to whatever vf10.w held. The `loi 1` moved down 5 pairs |
| 0x43f690 | 0xbf8 / 0xbd8 | `vu0IntersectPlaneTest` (slot 2) | `loi -1e-05` one pair earlier, `addi.xyz vf29` one pair earlier, and a new `addi.w vf29w,vf00w,i` (I = -1.00001: vf29.w about -1e-05, as vu0GetIntersect has it) before the `sub.zw` test |
| 0x43f820 | 0xd88 / 0xd68 | `vu0IntersectWithEdges` (slot 4) | the edge epsilon is +1e-05 (`loi 0x3727c5ac`), was -1e-05 |
| 0x43f900 | 0xe68 / - | `vu0ApplyMatrix4` (slot 14, new; guess: name) | vf08..vf11 through the matrix vf04..vf07 into vf12..vf15; no EE code of the release calls it |
| 0x43f9a8 | 0xf10 / - | `vu0ParticleFog` (slot 16, new; guess: name) | the particle fog: vf14.x = ftoi4(clamp(itof4(vf20.w) * vf18.w + vf17.w, 0, 255) * clamp((vf20.xyz - vf17.xyz) . vf18.xyz, 0, 1)); vf20 = the element's position with the screen w word, vf17 / vf18 = CCamera +0x510 / +0x520 (release); `vcallms 0x80` in the four BufferElement draws (zParticle) |
| 0x442470 | 0x2a08 / 0x2a08 | `vuFirstShadowMap` / `NextShadowVertex` (VU1, commands 60 / 62) | the vertex alpha is also scaled by clamp((vf27.z - d) * vf27.w, 0, 1) (vf31.w; d the dot product in vf30.w): the prototype clamped d by vf27.z first and computed that factor in vf31.z without using it; the vertex store moved into the loop branch's delay slot (`sq -2(vi04)`); the branch back to vuNextShadowMap for a further shadow map is gone (one per command); 1903 -> 1902 pairs, so every branch after it is one pair nearer |

One operand followed the shift by hand: vu0GetIntersect's `iaddiu vi04,vi00,0x159` is the
address of NextEdgeList / 8 for its `jr vi04` (0x155 in the prototype); the instruction is the
same, so it has no mark (a comment at it). dvp-as cannot compute it from the label (the label
lives in the MPG overlay section; `NextEdgeList/8` assembled to 0x2b).

Labels are the prototype's local symbols (the release is stripped); the two new names are
guesses. `vu1_DataSegment1` is unchanged.

The maps (the data map cannot see this: the three labels have size 0 there):

- `vu0_CodeSegment` (0x426480 / 0x43ea80): `deviating` is right; its sizes are 3680 / 4016
  bytes; its source is `src/gamez/zRender/zrndr_vu0.vsm` (owner column now `zmath_main.cpp`,
  which only reads the label in zMath_Init; that file's mark now says where the change is done).
- `vu1_CodeSegment1` (0x4272e0 / 0x43fa30): `exact` is wrong: deviating (15296 bytes in both, the
  shadow-map pass); source `src/gamez/zRender/zrndr_vu1.vsm` (owner column `zrndr_init.cpp`, the
  uploader).
- `vu1_DataSegment1` (0x42aea0 / 0x4435f0): exact, right (192 bytes equal); source
  `zrndr_vu1.vsm`.

No pair changes, so no settled-data row is needed for the pairing itself; the class and owner of
these three rows are for the coordinator (or for the tool: symbol sizes 0).

## New and removed

- New 0x249f10 (`compressed_pair_imp<...>::second`, the user's decision, row 330): `jr ra; move v0,a0`, an
  out-of-line `Metrowerks::details::compressed_pair_imp<allocator<T>,unsigned,1>::second()`:
  it returns the ADDRESS of the vector's capacity word (the pair's unsigned; the empty allocator
  is compressed away), and InterruptFromVIF1 and `CTexManager::DestroyBuffers` load the word
  from it, on `CGSTexBuffer::m_pktbuf` (+0x1c). Compiler-made: the mark carries no definition;
  the port's std::vector needs none. The mark now stands between `~CPipe` (0x249f20 (release))
  and InterruptFromVIF1 (0x249e20 (release)): the file runs in descending address order, so
  that is where the release's address order puts it (it stood after InterruptFromVIF1). Owner
  settled (`settled-pairs.tsv`, socom-release-stage4-check-k11).
- New 0x24b260 and 0x24b210 (release, 52 bytes each; name sheet rows 222 / 221, proposed
  `__vector_deleter`, not decided): unowned compiler-made copies that only
  `__sinit_zrndr_pipe.cpp` calls (0x48303c / 0x483048 (release)), for thePipe.m_alpha +24 and
  +36 (m_dyntexlist's texture-handle and palette vectors). Each calls `allocator<unsigned>()`
  0x24b250 (release) and zeroes three words, where the prototype's CPipe::CPipe called the
  20-byte `vector_imp<CTexHandle*>()` 0x245f00 and `vector_imp<CTexPalette*>()` 0x245e70 (both
  still in the release as exact pairs, 0x249b60 / 0x249ad0). They follow zrndr_pipe.cpp's last
  compiler-made function (0x24b000 (release)). Marks without definitions at the top of the
  file's functions (the highest addresses). Rows for `settled-pairs.tsv`:

  | release | prototype | basis | checker | date | owner | flags |
  |---|---|---|---|---|---|---|
  | 0x24b260 | new | 52 bytes: allocator<unsigned>() 0x24b250, then three words zeroed, returns this: a 12-byte MSL vector base default constructor; only caller __sinit_zrndr_pipe.cpp 0x48303c (release), for thePipe.m_alpha +24 (m_dyntexlist's handle vector; the prototype ctor called 0x245f00 there); after zrndr_pipe.cpp's last copy do_assign 0x24b000 (release) | socom-release-stage4-w10 | 2026-11-29 | src/gamez/zRender/zrndr_pipe.cpp | copy |
  | 0x24b210 | new | the byte twin of 0x24b260 (release); only caller __sinit_zrndr_pipe.cpp 0x483048 (release), for thePipe.m_alpha +36 (the palette vector; the prototype ctor called 0x245e70 there); between 0x24b000 and 0x24b250 (release) | socom-release-stage4-w10 | 2026-11-29 | src/gamez/zRender/zrndr_pipe.cpp | copy |

- Removed: `CPipe::CPipe` (0x246440, inlined into the sinit) and the compressed_pair_imp
  constructor (0x246580, compiler-made, no fence; its `@socom-artifact` line stays).

Names brought to the user's decisions on 2026-12-04 (row 330; a mark only, no source).

## Statics and data

| data | release | mark |
|---|---|---|
| `__doParticles` (0x474ef0) | removed | at its fence: CAlpha::Render, its only reader, no longer tests it |
| `_AlphaBufUsed` (0x475c88) | removed | at its fence: RenderWorld no longer stores it (nothing read it) |
| `numCharactersRendered` (0x475c8c / 0x48d8ec (release)) | an exact pair, the counter moved (`settled-data.tsv`, socom-release-stage4-check-k11): RenderWorld increments it per character atom (0x2490c8 (release)); nothing resets or reads it | no mark (the reset's removal is in RenderWorld's); a plain comment under its fence |
| `bilinearDistance$1749`, `init$1750` (0x475c90, 0x475c94) | removed | named in RenderWorld's mark |
| `shadowLOD$2090`, `init$2091` (0x475c98, 0x475c9c) | removed | at the static's fence in RenderMeshShadow |
| `thePipe` (0x505c10 / 0x51e150) | deviating (1680 bytes) | at its definition |

## Touched outside the module

- `src/gamez/zAnim/zanim_cmd_tick.cpp`: see `stage4-zParticle.md` (its particle-source
  command).

No other file needed a change for zRender: every CPipe member is used by name
(`st_core.cpp`, `st_menu.cpp`, `grid_clutter.cpp`, `zui.cpp`, `zui_2d.cpp`, the particle
draws); the removed debug flags had no user outside the constructor; `BuildNodeLocalLightList`
has no caller outside the file. `hud_devtext.cpp` (Apps/FTS, CHUD::StatusLine, removed in the
release) and `port/test-hooks/spawn/hook_spawn.cpp` still read `numCharactersRendered`, which
now counts up without a reset (the hook's per-frame figure becomes a running total).

## Owed by other modules, finished here

- `stage4-zSystem.md` / `stage4-zVideo.md`: the deleted CBench stamps of RenderWorld and the
  counters of RenderNode, RenderMesh, RenderVisual (two), RenderUiNodeRecursive, CAlpha::Add
  and CAlpha::Render now carry their marks; the dead `RenderWorldBenchTime` helper and the
  `zsys_bench.h` include are deleted. (CClutter::Render's counter is zGrid's; marked with zGrid, 2026-11-29.)
- `stage4-zVideo.md` (frame packets write the depth buffer; z-test packets set no context-2
  registers): the pipe sends no such packets itself. Its only GS register write is FOGCOL
  (`SetGSReg(0x3d, ...)`, the same in both) and `zVid_ClearColor`, `zVid_FrameRestore` are
  zVideo's; nothing to follow here.
- `stage4-zMath.md` (`vu0_CodeSegment`: "the change belongs to zRender's microcode"): done in
  `zrndr_vu0.vsm` (above); the mark at the label's declaration in `zmath_main.cpp` and that
  note's waiting line now say where.

## Other modules must follow

- zNode: `CWorld::DeleteTextureAssetCharacter(CAssetLib*, CNode*)` (0x231050 (release)) no
  longer removes the node from the sets: it only deletes the sets left empty, and RenderWorld
  calls it every frame; the node's removal moved into the two wrapper overloads
  (`notes/zNode.md`). Until then the port's call with NULL, NULL removes nothing and deletes
  the empty sets, as the release does. Also zNode: the character flag at +0x9a is read as a
  halfword in the release (RenderMesh, RenderDelayedNodes); CWorld is 16 bytes larger (the
  LOD bands, light maps, landmarks, wind: used by name here). Done with zNode, 2026-11-29:
  the CAssetLib overload only deletes the empty sets and the `_RenderPhase` / `char *`
  wrappers remove the node from the first set that holds it (0x231050 / 0x2311c0 / 0x231280
  (release)); the +0x9a flag word is the u16 bitfield the source already declares (the
  halfword access is the release compiler's, marked "compiler only" there); CWorld's new
  member is `m_world_text_specs` at +0xcc (`stage4-zNode.md`).
- zCamera: CCamera grew 64 bytes, four new qwords at +0x510..+0x54f (release) (`m_fovMask` at
  +0x554 (release), was +0x514), written by CCamera::Update (0x1e9ad0.. (release)) and the new
  0x1e9370 (release); the particle fog (zParticle) reads the first two, +0x510 / +0x520, into
  the new VU0 routine `vu0ParticleFog` (in place now); `ParticleFogWord` waits for them. Done
  with zCamera, 2026-11-29: `CCamera::m_vu_fog[2]` / `m_vu_fog_b[2]`, `m_type` +0x550 and
  `m_fovMask` +0x554 (release) in `zcam.h`; `ParticleFogWord` has the release's body. The
  far-clip test's +236 / +240 are `m_mid_plane` / `m_far_plane` in the header (checked: the
  constructor's inline SetFarClip writes +240 and the guard band's far limit, its mid plane
  +236).
- zNode (CNodeEx, through CParticleEx): the third slot of the release's 3-slot table is a new
  function that returns 0; `OnWeaponHit` and `OnAction` return int (-1 and 0) in both
  executables while the source declares them void (an older inaccuracy, to correct there).
  Done with zNode, 2026-11-29: `znode.h` declares the 3 slots, `int OnWeaponHit` (-1),
  `int OnAction` (0) and the new `bool IsAlive()` (guess: the name) at +0x10; the overrides in
  zAnim, zSeal and zFTS return int.
- zVisual / zNode (`changed-layouts.tsv`): CVisual, CSubMesh, CMesh lose `Write`, CLight /
  CLightMap / CRenderMap lose `_Write`, the CNodeEx family's tables shrink to the release's
  slots. The pipe calls `CVisual::Render` (+0xc) and `VuUpdate`, `CMesh::Render`, the node's
  `SetActive` by name; none of those slots moved in front of the removed ones, so nothing here
  depends on the order, but those modules' headers must give the release's slots. Done with
  zNode, 2026-11-29: `CLight::_Write` is removed, so the CLight / CLightMap / CRenderMap
  tables have the release's slots (64 bytes), and CNodeEx has its 3 (above); zVisual's part
  is still open.
- zTexture: `CTexManager::DestroyBuffers` calls the new 0x249f10 too (the capacity of
  `m_pktbuf`).

## Mark check

`srcmarks.py --check gamez/zRender`: ok. The inline constructor in `zrender.h` (the release's
inlining of CPipe::CPipe into the sinit) is reported as a note, "removed as a function,
inlined". The two findings the corrected maps raised (the `numCharactersRendered` pair is
exact: the removed and new marks went) are gone. The `.vsm` marks are outside the tool.

## Behaviour risks for stage 5

- `InterruptFromVIF1` now starts the GIF chain whenever the packet buffer has capacity; after
  `Flush` the swap leaves capacity 0, but a buffer emptied by `clear()` alone keeps its
  capacity with no chain: the port's `m_chainp != NULL` guard stays for that case.
- The texture-set deletion now runs every frame from RenderWorld (zNode not yet adapted: the
  wrappers still remove the node, so the behaviour is the release's). Done with zNode,
  2026-11-29: the CAssetLib overload no longer removes the node and the wrappers remove it
  from the first set that holds it, as the release.
- The first grid walk takes ring 2 before the character textures are loaded; RenderNode no
  longer pushes identity node matrices (`m_mtx_is_identity` is now written every frame).
- The sort depth of transparent visuals is the scaled range squared (was z squared): the
  alpha order and its interleaving with the particles (whose depth is now the squared camera
  distance, zParticle) change.
- `numCharactersRendered` counts without reset (only the port's spawn hook prints it).
- The port runs the release's microcode now (it is uploaded and executed on the real VU0 /
  VU1): box hits no longer depend on a stale vf10.w (CDIBBox / CBBox::GetIntersect see exactly
  1.0 on a hit), the polygon edge test's epsilon has the other sign (points on an edge count
  differently), the plane test's w threshold is set; the shadow-map pass no longer loops over a command's
  further shadow maps (whether the release's EE side still asks for more than one is
  zVisual's) and fades by the new factor. Slot 16 is not called yet (the fog stand-in).

## Corrected on the way, not release changes

- CPipe's member order: `m_camera` sits after `m_world` (+0x628), as DWARF and every access in
  both executables have it; the source had it first.
- `RenderUiNodeRecursive` reallocated the opacity stack with `zrealloc` (`__LINE__`); both
  executables pass the explicit line (2840 / 2836), now written out.
