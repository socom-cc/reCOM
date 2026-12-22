# Stage 4: gamez/zRender (SOCOM 2 prototype)

Files: `src/gamez/zRender/` (`zrndr_pipe.cpp`, `zrndr_init.cpp`, `zrndr_iris.cpp` (new), `zrndr_vu1.vsm`, `zrender.h`);
`zrndr_vu0.vsm` was finished with zMath. Map rows: 38 deviating, 42 new, 13 removed, 10 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new authored function
with the target, assembled the microcode again and read the edits outside the module. Corrected: `RenderWorld` left the light
maps' texture out of the alpha buffer; "character" was asked of `m_character` alone; one float constant was a bit low;
several wordings here.

**The microcode is SOCOM 2's, but `src/gamez/zVisual/` still sends it SOCOM 1's packets. Until zVisual is done, nothing with
a mesh is drawn right.** The six lens tint functions of zVisual were written with zParticle.

Method: every deviating and new authored function read in the instructions of `s2_proto.elf`, then the instructions run
(see Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The iris.** `CCamIris` (`zrndr_iris.cpp`; 0x2816e0, 0x281680, 0x2812f0) brightens a dark picture. It asks for the mean brightness
of the last pictures, eases a value toward the goal that follows from it, and takes the mean of the last three values,
through a cosine curve if one is set, as the strength of a sprite over the whole screen. `CPipe::RenderIris` (0x27fb70) draws it with
zVideo's blur packet, and `CPipe::RenderBlur` (0x27fb30) draws a second blend the same way.

**The occlusion test.** `COcclusionTest` (0x27afc0 to 0x27b3e0, the object `theOcclusionTest`) keeps world points and, once a
frame, looks up in the depth buffer whether each can be seen (`CPipe::IsPointVisible`, 0x27b5a0).

**The brightness thread is woken by the interrupt.** A record of the texture-load chain has a flag word;
`FIFO_WakeupThread` (0x280330) sets it, and the VIF1 handler (0x2805b0) then wakes the thread and leaves VIF1 stopped: the
thread starts it again. The handler is put back after a reboot of the IOP (`InstallVif1Handler`, 0x2802d0). The marker
packets have a third quadword.

**`CPipe::RenderWorld`** (0x27e660):
- The fog colour goes through the lens tint, whose fades step here.
- A cell's visual and clutter are `RenderCellClutter` (0x27e580). Every cell drawn is listed and gets a second call after
  the walk, for the reflective half of its clutter. A cell's own visual is drawn only if the cell is reflective.
- Shadow maps are drawn with alpha on.
- The bilinear range is gone here and in the node functions.
- After the landmarks the FOV mask is 0x3f3f (was: the old one back).

**Nodes.** An atom may be a landmark: no maps, a fog of its own (`SetupAtom`, 0x27f9f0). Nodes and meshes under 1/128 opacity
are left out. A node may take projected maps (`BuildProjectedMapList`, 0x27ddc0) and collect the light maps near it for its
specular pass (`CollectLightMaps`, 0x27e360). `BuildLightMapList` (0x27dfb0) stops at six maps. A visual waits for the alpha
pass when it is transparent and not bump-mapped (was: `m_alpha_blend`). `SaveDelayedNode` (0x27cbf0) adds the textures of a
transparent node too.

**The microcode** (0x5001b0, 977 quadwords): a node's matrices, colours and lights come in a packet of their own, once per
node; an object packet is shorter and carries a factor and a sum for the vertex colours. Multipass data follow their
command. Projected maps are a new pass (0x502b68). The environment map is laid out as a disc. The marks are in the file,
with both packet layouts at its head.

**`CPipe`** is 1808 bytes: the iris and two screen blends are new and the flags stand behind them (`zrender.h`).

**Compiler only.** `CAlpha::Add` (0x27bc70), `CBBox8::Build` (0x250290), `RenderLineWorld` (0x27fbb0),
`zRndrInit` (0x27ad60).

## Guesses

- Names made up here: `CScreenBlend`, `COcclusionPoint`, the members of these two, of `CCamIris`, `COcclusionTest` and
  `CProjectedMap`; `SpecularFadeNear`, `CellsRendered`, `CellsRenderedNum`, `ApplyProjectedMap`; `irisEnabled`, `history`,
  `historyIndex`, `curveScale`; the phases `CHARSETCUSTOMNS` and `SUBTITLES`; `m_wakeup`, `m_projectedMaps`,
  `m_projectedmap`, `m_collect_lightmaps`, `m_frame_rendered`; in the microcode `vuMPProjectedMap0`, `vuMPProjectedMap1`,
  `vuFirstProjectedMap`, `NextProjectedMapVertex`, `EnvMapFacing`.
- `_decay<T>` stands in `zmath.h` because zRender and zSeal both use it.

## Quirks of the target kept in the source

- `CCamIris::Tick` leaves its goal unset when the average equals the middle level, or is above it with `m_two_sided` off;
  the target then uses what the stack holds. The port starts it at 0 (`SOCOM_PORT`, a guess).
- With `m_two_sided` on and `m_level_low` 0, the constructor's value, the goal above the middle level is negative.
- A disabled iris clears the blend of `thePipe`, not its own.
- `ApplyProjectedMap` (0x559a1c) is written and never read; `SpecularFadeNear` (0x557f08) is read and never written.
- `COcclusionTest::Add` leaves `m_visible` and `m_enabled` of a reused point as the last user left them.
- The microcode's quirk at 0x500530 is described there.

## Where the source stands apart from the map

- `InsertMarker` and the two `RenderWorldTex...` helpers are inline code of the target written once. `FIFO_Insert` has the
  `removed` mark.
- `FirstVisDrawn`, `AppliedToNodeNum` and `m_last_alpha_insert` are "removed" in the data map, but the objects are there, at
  0x557f10, 0x557f0c and 0x559568.
- `luminanceThreadId` (0x558a18) and `luminanceWeighted` (0x5599e0) are zRender's in the map and stand in
  `zVideo/zvid_draw.cpp`; `CVisual::m_rangeSqdToCamera` (0x559a28) stands in `zVisual/vis_main.cpp`.
- 0x5c7748 and 0x5c77c4 are places inside `CTexManager::TexPhase`, not objects.
- 0x5bcb40 is `theOcclusionTest`; the map gives it to `hud_lensflare.cpp`.
- The library functions `CellsRendered` needs have the approved names of a vector of `CLightMap *`: the compiler made one of
  both.

## Touched outside the module

With a `new` mark:
- `zCamera/zcam_main.cpp`, `zcam.h`: `CCamera::Project` (0x20cee0).
- `zVisual/vis_mesh.cpp`, `zvis.h`: `CMesh::MarkRendered` (0x376ae0) and its member.

No mark, behaviour as before:
- `zVisual/zvis.h`: the declarations of `GetLensTint`, `ApplyLensTint` (2), `SetLensTint` (2) and `TickLensTint`, copied from
  zParticle's branch, which has the bodies. `m_projectedMapList` has its real type (also `vis_main.cpp`).
- `zTexture/ztex.h`: the chain record's flag word instead of the time pointer; `CGSTexBuffer::Clear`, `ClearChain` and
  `CDynTexList::Clear` declared (they stand in `zrndr_pipe.cpp`).
- `zNode/znode.h`, `node_main.cpp`: two flags, 0 from the constructor. `node_assetlib.h`, `node_world.h`: the data of
  `CProjectedMap` and the world's list of them, which stays empty.
- `zMath/zmath.h`: `_decay<T>`, `CBBox::Normalize`.
- `Apps/FTS/state/st_core.cpp`, `st_menu.cpp`: NULL where they passed `assetWait`, which is gone.
- `port/compat/libvu0.c`, `include/libvu0.h`: `sceVu0ITOF4Vector`.

## Owed by other modules

- **zVisual:** the packets for the new microcode: `VuUpdateNode` (0x3746a0), `VuNodeSetup` (0x374410), `VuObjectSetup`
  (0x374940), `VuUpdate`. zRender has a comment at each place that must call `VuUpdateNode`. `NodeSetup` without its status
  argument, `VuUpdate` (0x3724c0) without its opacity (that goes to `VuUpdateNode`); ours passes both until then.
  `CMaterial_band` with a texture handle at +0x38, which `RenderVisual` adds to the dynamic list.
  `m_adjustBilinearRange` has no writer any more. `CMesh::Clone`.
- **zNode:** the parameter flags SOCOM 2 tests: "character" is bit 3 of +0x5d (our `m_bumpmap`), set
  wherever `m_character` is set (zNode, zSeal, zFTS) and by a node's own data; `IsCharacterNode` asks both until then;
  `m_shadow` moved to bit 5 of
  the halfword +0x9a; bit 2 of +0x5a, no landmark mode. The projected maps: 0x264970, 0x264760, 0x2646f0, 0x264630.
  `LightList_Search` (0x263ad0) sets `m_collect_lightmaps`.
- **zSeal:** `SealProcessAltitude` (0x2ee820) sets `m_projectedmap`.
- **zAnim:** the commands IRIS_EFFECT (0x1e0f10) and BLUR3D (0x1e1340).
- **Apps/FTS:** `CCoreState::Tick` calls `COcclusionTest::Tick` (0x4b167c), `CCamIris::Tick` (0x4b1768), `RenderIris` and
  `RenderBlur`. The lens flare uses `theOcclusionTest`.

So the iris, the blur, the occlusion test and the projected maps are written, and nothing turns them on yet.

## Checks

- `zrndr_vu1.vsm` assembled (`as.sh`, `vsmcheck.py`, untracked): 15,856 bytes, no word differs from 0x5001b0 to 0x503fa0.
- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zRender`: ok; the modules worked before and the release
  lane's marks still ok.
- An emulated R5900 with VU0 (untracked), the target's instructions against our compiled source, on random scenes. Compared:
  answers, lists, `CPipe`, the visuals' statics, packets, heap calls and the calls out of the module in order.
  - 120 runs each: the occlusion test; the iris with `RenderIris`, `RenderBlur`, `FIFO_WakeupThread`; both `FIFO_Signal` and
    `PushAlpha`; the three map lists; `BuildNodeLocalLightList`; `RenderCellClutter`.
  - 150 runs each: `RenderVisual`, `RenderDelayedNodes`, `CAlpha::Add` and `Render`; `RenderNode`, `RenderMesh`,
    `SaveDelayedNode`; `RenderAtom`, `SetupAtom`; `RenderUiNode`; `RenderNodeShadow`, `RenderMeshShadow`; `RenderWorld`, two
    frames each.
  - 40 runs each: `Flush` with the three `Clear` functions and `~CPipe`; `InterruptFromVIF1`, `Init`, `Uninit`,
    `InstallVif1Handler`.
  - After the last edits all of them again, 40 runs each. No difference in any. It found one mistake, corrected: alpha in the shadow pass.
  - Left out of the comparison: the calls of `VuUpdateNode` and the status argument of `NodeSetup` (zVisual). The specular fade
    is compared to 3 decimals: its last bit differs in some runs (madd there, mul and add here).
- Replaced by stand-ins in these runs: everything outside the module, among it the heap, the texture buffers, the visuals'
  drawing, the depth buffer and the lens tint.
- After the second agent's corrections, with the texture at 0x559a5c set in some scenes and nodes that have bit 3 of +0x5d
  without `m_character`: `RenderWorld` 30 runs, `RenderNode`, `RenderMesh`, `RenderAtom`, `SetupAtom`, `RenderVisual` 40, the rest
  20. No difference; the source as it was before differs in both.
- Never reached in these runs, read by the second agent: bit 2 of +0x5a, the material's own texture in `RenderVisual`, `CCamera::Project`, `CMesh::MarkRendered`. The iris goal
  the target leaves unset was 0 in the runs; in the target that stack word last held a cell pointer, as a float nearly 0.
- By reading only: `RenderLineWorld`, `zRndrInit`.
- Every unit of `src` compiles.

## Open points

- `port/test-hooks/spawn/hook_spawn.cpp` does not compile, and did not before this work: it reads the private lists of
  `CDynTexList`. New: it also uses `numCharactersRendered`, which is gone, so once it compiles it will not link.
- `data-map.tsv` has 0x559a5c as new and 0x48e4fc (prototype), `CVisual::m_lightMapTexture`, without a target: they are one
  object (`LoadWorld` stores it at 0x4b0814 after `strstr(name, "light_map")`).
- The microcode was compared as words, not run. Not run in PCSX2.
