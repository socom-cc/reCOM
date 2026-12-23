# Stage 4: gamez/zNode (SOCOM 2 prototype)

Files: `src/gamez/zNode/` (twelve units and their headers). Map rows: 187 deviating, 76 new, 8 removed, 35 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared the units with the target, first what the emulator had not
reached, and every bit of the node's parameters. Two faults, corrected. `CLightMap::SetTexture` had the position and the up vector of
its camera changed round, since SOCOM 1's source: the matrix lost u and v, so a light map (the flashlight's, an animation's) was one
colour over a surface; run in the emulator, 40 of 40 matrices were wrong before and none after. The buffer of a character's textures
has the bare name (0x51d668 is `"%s"`; the data map pairs it with `"Tex%s"`). `UpdateMeshMatrices` writes past the cache now, as the target.
None of the 28345 nodes on SOCOM 1's disc has one of the bits that changed their meaning set.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then the parts named under Checks
compared by an emulated R5900. Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**A node's parameters.** `m_type` is a halfword. The halfword after it holds the render group (two bits, `SetDescendantRenderGroup`
0x258900) and the no-landmark-mode bit. Two flags have new meanings: "is a character" (was the bump map's) and "is a projected
map" (was the shadow's). The shadow flag moved to the node's own halfword at +0x9a, with four new ones. The constructor clears them all.

**Copying.** `CopyNodeParams` (0x258140) copies parameters, names, opacity, model and flags. So a copy now keeps the shadow flag, the
character flag and `m_vid`.

**Projected maps** (`CProjectedMap`, 0x70 bytes). A child with the flag joins the world's list when it is added, to a node or to
the world. `UpdateProjectedMaps` (0x264630) hides these nodes once the world is loaded and sets texture and matrix.
SOCOM 1's class `CProjectedMap_Object` is gone.

**Characters of the asset libraries.** `AddAssetLibCharacters` (0x2636f0) walks the world for nodes with the character flag that are
no game characters and joins them to the texture sets of the new phase `CHARSETCUSTOMNS`. `AddLandmark` leaves a landmark with the flag
where it is.

**Texture sets.** `AddTextureAssetCharacter` (0x262500) lists the textures of the node's visuals with their smaller mip levels.
The node joins every set of the library's phase that holds them all; without one a new set is made.

**Asset libraries.** Searches by model and by texture; names are compared without case. `AddModel` leaves a model alone when any loaded
library has one of its name: no resolver and no moving between libraries any more. `LoadDesignLibs` (0x265d70) gets the libraries
a menu design names. A missing palette file no longer ends the load of a library.

**The world's file.** The key `FoliageSound`; lens colours with four components. Without the key `ShadowVector` the vector is zero
(SOCOM 1: the last lens colour read). A file without `world_tree` is accepted.

**Boxes.** `UpdateBBoxFromDI` counts every point (SOCOM 1 left out the first) and brings a child's box up by `CMatrix::TransformBBox`.

**Rays.** `GetAltitudes` leaves the characters out. `GetIntersects` has a second form that says whether they count.

**Others.** `Rendered` counts the frame before too. `FindMeshTextures` fills a list it is given. `ScrollTexture` takes and returns an id.
`FindChild` has a virtual form that starts at an index. The animation command `REMOVE_DECALS`. A child already in the world goes
through `CWorld::AddChild` again.

## Guesses

- Names made up here. Flags and members: `m_render_group`, `m_no_landmark_mode`, `m_is_character`, `m_is_projected_map`,
  `m_flatten`, `m_placed_explosive`, `m_projectedmap`, `m_collect_lightmaps`, `CAssetLib::m_filename` (NULL and freed; nothing found
  that sets it), `CWorld::m_projectedMaps`, the members of `CProjectedMap`, `g_LandmarkCharacterCnt`. Function: `DecompressVertex`.
- `LoadDesignLibs` and `SetDescendantRenderGroup` are static: neither reads an object.
- "Characters of the asset libraries": from the names of the functions and the flag they ask.

## Quirks of the target kept in the source

- `GetAltitude` with `characters` sets a member that the grid's walk no longer asks (0x263210): the argument does nothing.
- `AddAssetLibCharacters` collects landmarks in an array of 32 without a test.
- `BuildMatrix` asks only the width of the texture and divides by 1.414.
- `CreateInstance` tests neither the world nor the model's name.
- The array `boxAdjust` (5, 5, 5) of `CRenderMap` is read by nothing.
- `DismemberWorldModel` deletes the emptied "worldmodel". Our source had left that out ("not done"); both executables do it.

## Where the source stands apart from the map

- `SetDynamicMotion` is "removed" for SOCOM 1's release and "new" here: it stands above its old fence.
- `numNodes`, `last_mesh`, `method1` and `CLightMap`'s type information are "removed" rows, but the same objects at new places.
- `UnpackVertex` and `FilterMissionFolder` are gone, being in line in their only callers. For the first there is an inline
  `DecompressVertex` in `znode.h`, called by `vis_main.cpp`.
- The function rows without a mark (`std::remove_copy`, `__sinit`, destructors of vectors) are made by the compiler.

## Touched outside the module

No marks, behaviour kept but for what is listed.

- `m_is_character = 1` beside each `m_character = 1`: `fts_mission.cpp`, `seal_create.cpp`, `seal_env.cpp`, `seal_kit.cpp`.
- `zrndr_pipe.cpp`: `IsCharacterNode` is gone, `LandmarkEnable` asks the new bit.
- New calls where SOCOM 2 has them: `CWorld::RegisterAnimCommands` (`CMission::Init`), `AddAssetLibCharacters` (`ReOpen_Load`,
  `testLoad`), `UpdateProjectedMaps` (`LoadWorld`).
- Lens colours with four components: `thezoom.cpp`, `hud_missioncams.cpp`, `hud_newhudmap.cpp`, `hud_pausemenu.cpp`.
- `grid_clutter.cpp`: the port's guard for a missing sound name is gone. `vis_main.cpp`: the call of `DecompressVertex`.
  `vis_local.h`: an outdated comment. `zfts.h`: the declaration of `FilterMissionFolder`.
- `zmath.h`: `TransformBBox`, `ToVu0`. `ztex.h`: `CTexList::Contains`, `CDynTexList::AddAssetTextures`. `zgame.h`:
  `CGameMenu::LoadDesignLibs`.

## Owed by other modules

- **zVisual, zCamera:** nothing any more; put together when the three branches were merged.
- **zAnim:** `SetDynamicMotion` in 0x1e1fe0; `ScrollTexture`'s id in 0x1dd960; both character flags in `zAnimFireWeaponTick` (0x1d9630,
  with 0x262880) and from the root to the instance in `CreateInstanceNode` (0x1ebae0); `Activate` (0x1ef684) puts a character node into
  the phase 2 sets and `State` (0x1ecc70) takes it out.
- **zUI:** `CGameMenu::LoadFromDesign` (0x3eb490) calls `LoadDesignLibs`; `HUDRegisterCommands` (0x224a60) registers more.
- **zSeal, zCharacter:** `SetDescendantRenderGroup` in 0x2832d0 and 0x2fe3d0; `m_placed_explosive` (0x2f4b8c, 0x2fd154, 0x3850d0,
  0x385128); `m_projectedmap` in `SealProcessAltitude` (0x2ee820); both
  character flags in the new `CZSealBody::PlantSatchel` (0x2da530).
- **Apps:** zBone's calls in `LoadWorld` and `UnloadTheWorld` (`stage4-zBone.md`); `LoadWorld` adds
  `m_specMapTexture` to both common buffers and every character set after the light map (0x4b0a50).

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zNode`: ok, and for every other listed module. `--all`: exit 0.
  `literals.py` on the module: 1002 literals with their word, 0 off.
- An emulated R5900 (untracked), the target's instructions against our compiled source:
  - The model files on SOCOM 2's disc, read by `LoadModels_PS2`: all twelve, up to M51's with 666 nodes and 14129 collision pieces. The node trees were compared: names, matrices, boxes, all flags,
    region masks, collision pieces with their points. Equal.
  - `Load` of both worlds, M51 (901 nodes, 16 libraries) and UI: tree, the world's own members and the calls. Equal.
  - Random steps over trees of real models, 44 kinds of step: 140 runs of 250 steps. After every step every node, the world's lists, the
    result and the grid's calls were compared. No difference. Some runs end early, where
    both sides read through a missing parent.
  - The wind (60 runs of ten ticks), projected maps (60), the libraries' searches with textures and mip levels, `AddAssetTextures`,
    `Contains` and the texture sets (60). No difference.
  - It found one fault of ours, now corrected: a projected map was made for instances only, not for a child of any type.
  - Does it find faults? 16 reached branches of the target were turned round, one at a time: 12 seen. Three of the others run only
    while the files are read, before the change was made; the fourth is seen by a direct test of `find_node`.
  - Stand-ins on both sides: `CVisual::Create` (makes none), the readers of textures and palettes, the grid's insert, update and
    remove, the file layer, memory and string functions. Values that went through the vector unit may differ by 2e-5.
- `diff4.py` for each "compiler only". It showed a second fault, now corrected: `AddLandmark` did not ask for the character flag.
- Every directory of `src/` compiled with the port's compiler: 249 units, no failure. The eleven touched files with
  `SOCOM_PORT_TRACE` once more with the trace on: no error.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.

## Open points

- Not run in PCSX2. To be looked at there: the deletion of the emptied "worldmodel", and that nothing in SOCOM 1's data has the
  bits with new meanings set.
- By reading only: decals, `CRenderMap`, `GetLightLevel`, `FindMeshTextures`, `TestFOV`, `LightList_Search`, `GenerateLightList`,
  `LoadDesignLibs`, `AddAssetLibCharacters`, the ray functions, `UpdateMeshMatrices`, the destructors of the world and the
  libraries, the wind's command.
