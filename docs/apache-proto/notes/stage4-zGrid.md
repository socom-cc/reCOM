# Stage 4: gamez/zGrid (SOCOM 2 prototype)

Files: `src/gamez/zGrid/` (`grid_main.cpp`, `grid_di.cpp`, `grid_clutter.cpp`, `grid_cell.cpp`, `zgrid.h`, `grid_clutter.h`).
Map rows: 65 deviating, 2 new, 2 removed, 12 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new authored function
in the instructions. Corrected after that reading: two loops over the atoms are signed, `~CGrid` has the target's
order outside the port, `l_Tick` gives false; and here the altitude probes and the frame number are described in full.

Method: every deviating and new authored function read in the instructions of `s2_proto.elf`, Ghidra read-only;
then the instructions run (see Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**A clutter stands in every cell its box touches.** `CGrid::AddClutter` (0x248930) takes the model's box, scaled and
moved to the clutter, and adds the clutter to all cells under it (was: the one cell under its position). A clutter
counts the lists that hold it (`m_shares`, 4 bits), a list refuses the sixteenth and answers false
(`CClutterList::Add`, 0x24d1c0), and the last list that lets go deletes it (`Free`, 0x24cde0). It is drawn once a frame: it
keeps the low 14 bits of the frame number it was drawn in (`CClutter::Render`, 0x24c6e0).

**Two halves of a clutter list.** `Add` puts clutter with a reflective model behind the rest and counts the others.
`CCell::SetClutterActive` (0x24af80, new) turns on drawing by halves: each call of `CClutterList::Render` (0x24cee0) then
draws one half and turns to the other. Off, a call draws the whole list, as before.

**Drawing distance.** The list's test takes 0.707 of the cell's size for its half width (was 0.5). Each fading clutter
beyond its own range ends the drawing of the list. `m_nearFadeNegStart` (bit 12 of a clutter's flags) is a second form
of the near fade: the start is stored negative and the clutter grows solid from there on.

**A sound for clutter that gets pushed.** `ClutterTick` (0x24ba60) plays the world's foliage sound where a bend starts. It is
looked up once, at the first bend; the constructor of the manager forgets it.

**Altitude probes walk like chords.** `NodeGetAltitude` is gone; `GetAltitude` (0x247da0) uses `NodeGetIntersect`. So a probe
tests the DIs with bit 1 of the type (was bit 0), and `m_IntersectCharacters` decides about characters (was
`m_AltitudeCharacters`). It also differs from SOCOM 1's in what `NodeGetIntersect` (0x245e30) does for every ray:
- The camera filter holds: without the camera collide flag, DIs with bit 0 of the camera type are left out; with it, those
  with bit 1 and those of a volumetric material (0x24607c).
- A node's first hit ends its DIs only if the node's DI vector says so (0x246010; always before).
- Back faces go by the node's flag (0x246024; always left out before).
- A node without DIs is tested against its box too, and a miss leaves out its children. The root of a character must be
  hit in its box.

**The walks.** `CMatrix::IsIdentity` instead of the unit's own `MatrixIsIdentity`, its answer in a local. The ray is loaded
once per node (`LoadTipAndTail`) and a hit goes to world space in slot 16 of the microcode. The test of a segment
against a node's box is a function, `CNode::BoxRejects` (0x257b90). `NodeGetIntersectBatch` (0x246590) deals with the
batch's own node first and does not push the matrix when every ray is done.

**Smaller.** `CGrid::SetTraversalRect` (0x249f40, new): a traversal over a rectangle. `ReadClutter` (0x2483d0) builds the same
path with `strcat`. `CGrid::Read` zeroes the parameters first. A cell is 288 bytes (SOCOM 1: 272).

**Compiler only.** The traversal, the cell lookup, the ordered cell list, `Create`, `Destroy`, `Update`, `Remove`, the effectors,
`TickForce`, `GetMatrix`, the ray's answers (`GetNearestIntersect`, `GetHighestAltitude`, `SortNearToFar`).

## Guesses

- Names made up here: `m_shares`, `m_frame`, `m_nearFadeNegStart`, `m_flag13` (clutter flags; nothing read bit 13),
  `m_NonReflectiveCnt`, `m_ReflectivePass`, `m_Active` (list), `g_bFoliageSoundFound`, `g_pFoliageSound`,
  `g_bSkipIntersectBatch`, `m_foliage_sound` (`CWorld` +0x134, after the approved `SetFoliageSound`), `AltitudeWalk`, and the
  helpers of `grid_di.cpp` (`PushNodeMatrix`, `PopNodeMatrix`, `HitToWorld`, `PassesCamera`, `MissesBox`).
- `g_bSkipIntersectBatch` (0x559470) makes `GetIntersectBatch` do nothing. No code sets it; probably a debugging switch.

## Quirks of the target kept in the source

- A clutter refused by a later cell is deleted by `ReadClutter` while the cells before still hold it, a double delete. The
  port deletes it only when no list holds it (`SOCOM_PORT`).
- `AddClutter` does not turn the model's box with the clutter's matrix.
- The sorting pass of `CClutterList::Add` is meant for a clutter at the end of the list, but runs over the whole list
  also when the new one went into the middle.
- `CClutter::Render` compares only 14 bits of the frame number, so a clutter is left out 16384 frames after its last drawing.
  A new one is left out in the frames that match its first value: 0, or, from an archive, what its "params" hold
  (`CClutter::Read` clears bits 14 to 17 only, 0x24cc40). No archive was looked at.
- `SetTraversalRect` sets a two-point boundary, for which cells are not tested against the edges: the rectangle's cells
  all take part.

## Where the source stands apart from the map

- `~CGrid` (0x24ad80) calls `Destroy` first and then deletes the clutter manager, whose anims write into the deleted
  clutter. The port does it the other way round (`SOCOM_PORT`).
- `NodeCheck` is "removed" in the data map, but the object is at 0x55946c, which has no row. The definition stands above
  its fence, which has the `removed` mark.
- `CClutterList::Render` reads the camera's position from the copy that `CCamera::Update` (0x210ac8) keeps at +0x2ac
  (`m_world_pos`), since zCamera was worked.
- The compiler's own functions without a fence have no mark: `~CStack` (0x248360), the two vector destructors (0x24b1d0,
  0x24b250) and the unit's static initialiser (0x54b3e0).

## Touched outside the module

- `zNode/znode.h`, `node_main.cpp`: `CNode::BoxRejects`, with its `new` mark.
- `zNode/node_world.h`, `node_world.cpp`: the member `m_foliage_sound`, NULL from the constructor. The three altitude functions
  of `CWorld` go through a helper, `AltitudeWalk`, which hands `m_AltitudeCharacters` to the walk as `m_IntersectCharacters`,
  so that their answer about characters stays as it was; the rest of their answer is the new walk's. No marks.

## Owed by other modules

- zNode: `CWorld::SetFoliageSound` (0x2603d0) and the release of the name in `~CWorld`. Until then no sound plays, and
  `ClutterTick` skips the lookup in the port (`SOCOM_PORT`). SOCOM 2's forms of the altitude functions: `GetAltitudes`
  (0x2630e0) sets type 2 and clears `m_IntersectCharacters` for the walk. The virtual `FindChild` (0x25b240) that makes
  the vtable of `CCell` (0x553e40) one entry longer.
- zRender: `RenderWorld` calls `SetClutterActive` with true before and false after the cells; the caller of `RenderClutter`
  (0x27e580) tests the fog.
- zCamera: the stored position (done with that module).

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zGrid`: ok; the modules worked before and the release
  lane's marks still ok.
- An emulated R5900 with VU0 (untracked), the target's instructions against our compiled source. Every run builds a
  random world: a grid, nodes with children, turned matrices and DIs, clutter in the cells. Compared after each call:
  the answers, the atom lists, the clutter lists, the hit records, the heap calls and the matrix stack.
  - Rays, 130 runs: `GetIntersect` and `GetAltitude` (12 a run), `GetIntersectBatch` (5 a run, up to 5 rays each), with
    `GetNearestIntersect`, `GetHighestAltitude`, `SortNearToFar`. 1,276 hits, no difference.
  - Grid, 80 runs: `Create`, `Insert`, `Remove`, `Update`, `AddClutter`, both traversals, `SetTraversalRect`, `SetCellBoundary` with
    `GetNextCell`, `GetCell`, `InitDescendantsVisuals`, `InitDescendantsDI`, `DeleteClutter`. No difference.
  - Clutter, 100 runs of 6 frames: both constructors, `SetClutterActive`, `RenderClutter`, `CClutterList::Render`,
    `CClutter::Render`, `GetMatrix`, `Tick`, `ClutterTick`, `TickForce`, `TestCellMid`, the effectors, `ClearAnimations`, the
    manager's destructor. 97 runs equal. In 3 the bend differs in the last bits; it comes from `CQuat::SlerpFaster`
    (zMath), which gives another last bit for the same input. With the target's answer used for both sides these 3 are
    equal too.
  - `CNode::BoxRejects` (40 runs of 40) and the path `ReadClutter` opens (40 runs). No difference.
- Replaced by stand-ins in these runs: the heap, the scheduler, the renderer's mesh and node calls,
  `CCamera::CanSeeRegion`, the sound, the archive.
- By reading only: `CClutter::Read`, `CGrid::Read`, `ReadClutter` past the opening of the archive, `CGrid::Destroy`,
  `gridRemoveNodeFromGrids`, `_cmpdi`, `CCell::UpdateBBox` and the destructors of `CGrid` and `CCell`.
- Every unit of `src` compiles.

## Open points

- An altitude probe tests other DIs than before ("Altitude probes" above). With SOCOM 1's data, ground could be lost by the
  bit of the type, by the camera type, or by a bad box on a parent without DIs. A boot or a count over the DIs would show it.
- Not run in PCSX2.
