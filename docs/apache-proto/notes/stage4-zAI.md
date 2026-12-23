# Stage 4: gamez/zAI (SOCOM 2 prototype)

The module is worked in two parts. `ai_vis.cpp` came with zVehicle (`stage4-zVehicle.md`). The module has no row in `stage4-modules.tsv` until
part 2 is done. Addresses here are SOCOM 2's unless tagged.

# Part 1: the maps and their files

Files: `ai_mapio.cpp`, `ai_map.cpp`, `ai_mapdata.cpp`, `ai_mapwalk.cpp`, `ai_maplayer.cpp` (new), `ai_cell.cpp`, `ai_vismap.cpp`, and their
declarations in `zai.h`. Map rows: 149 deviating, 57 new, 77 removed functions. Written 2026-12-23.

Second agent: 2026-12-23. No fault in the map files. Five outside them, corrected after reading each in the target: `PostComputeNextPosition` pushes
around the body's own cell and gives the stuck record the cell that pushed; `GetClosestRegion`, `CreateCompassNavPoints`, `DoRespawn` and
`ftsFixupAiMap` pass over a place without a cell. It ran four of SOCOM 1's own maps through both readers (see Data and Open points).

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then compared by an emulated R5900 (see Checks).

## What SOCOM 2 changed

**Cells lie in layers.** `CAiMapLayer` (0x2c bytes, `ai_maplayer.cpp`) has a name of 16 bytes, flags and the cells. The map's own layer is a member
(+0xa8) and the first of the vector `m_layers`. A row (`scanline`) keeps the index of its first cell, which serves every layer and the extra data; it was a
pointer to the cell and one to the extra bytes. `CAiMap::GetCell` takes a layer number and gives NULL for a location outside its row's span. SOCOM 1 gave
the shared dummy cell of soil 10 there. The dummy still exists (0x5590a8) but nothing uses it.

**The map knows its place in the set.** The constructor takes it (`m_mapid`). The names and regions get it when the map is read (`ValidateCells`),
and the walks, the counters and `GetLocation` write it into the locations they make, where SOCOM 1 wrote 0.

**Map files.** `Read` takes the versions 19 to 22, each by a function of its own, and refuses the rest. What older ones needed (the action formats
15 and 18, region format 4) is gone.

| version | layout |
|---|---|
| 19 | SOCOM 1's; its name record (location, altitude, 15 characters, type) is converted, the altitude dropped |
| 20 | 19, then a graph when bit 0 of the map's flags is set, then the layers after the first |
| 21 | 20 with the new name record: location, 16 characters, direction, type |
| 22 | 21; a layer whose flag 2 is set has no cells in the file |

**The visibility maps are gone** (`CAiVisMap`, all of `ai_vismap.cpp`). **Visibility is a line with heights** instead: ground above the line hides
everything, plants cover it only up to their height (15 grass, 18 brush, 20 forest) and past 30 units. The densities are 0.35, 0.5 and 0.85 (were
0.3, 0.5, 0.98). `CAiMaps::ComputeLineVisibility` between two points (0x1d6690) walks across the maps.

**Walks** take their step as an argument, in cells. The record tells the part of the line walked (+0x34).

**The direction counters** (`CountMapVisDir`, `CountMapTravelDir`, `FindOpenCells`) take one record of depth, counts and ends. In `CountMapVisDir` a cell
of soil 10 no longer ends the view, and leaving the map counts as open only from a cell of soil 9.

**Smaller things.** `GetCellRepelParams` tells the first cell that pushed. `ValidateRoutes` wants a waypoint to have its region's map id. `CreateGraph` adds up
the paths' lengths itself (`CAiMapLoc::Distance`). Names compare on 15 characters (were 14). New: `GetSporeRange`, `lines::FindByLocation`,
`GetRoute`, `GetRouteIndex`.

## Data

- **SOCOM 1's map sets** are version 19 (a finding of the port's work on the older source); the code reads them through `read_v19`. None is in the repository, so
  none was tried: real SOCOM 2 maps rewritten as version 19 were.
  A set whose routes have waypoints with another map id than their regions would lose those routes; whether SOCOM 1's have any is not known.
- **SOCOM 2's prototype set** (`SP/M51/AIMAPS.MPS`, nine maps, version 22) loads whole.
- **SOCOM 2's release sets** (34, inside the ZDB archives) are version 23: `Read` refuses them, as the prototype's does. Version 23 is 22 with one word more after
  each link. With that word taken out they load, and served as further test input.
- In all 35 sets (224 maps) two names, both of the release's M81, and no action lie outside their rows; no route is dropped for its ids. Only M51 and M62 of the
  release have routes (6) and a graph (2). No set has a second layer.

## Guesses

- Names: the members and flags of `CAiMapLayer`, `SetModified`, `MAP_GRAPH`, `MAP_MODIFIED`, `MAP_DIRCOUNT_STRUCT`, `m_t`, `m_dir` of a name, `m_unk_08`,
  `m_unk_14`, `name_v20`, `spore_range`, `VisLineRecord`'s members, `clear_distance`, the three heights and densities, `walk_step`, `OldVisLineRecord`; the helpers
  `read_graph`, `read_layers`, `ForEach`, `region_contains`, which stand for code the target has in line.
- `MAP_MODIFIED` (set by `SetCellLink` and `FreeLayers`, tested by nothing) is taken for a mark of the map editor.

## Quirks of the target kept in the source

- The layers read from a file are never added to `m_layers`: they are lost, and only the first can be used.
- `Read` ends with `CreateGraph(false)`. With routes in the map it makes a new graph and forgets the one just read (a leak); without routes it destroys that one.
- A graph of another version makes `CGraph::Read` seek with swapped arguments; the layers after it are then read from the wrong place.
- A route whose two regions are the same reads through NULL in `CreateGraph`.
- `lines::FindByLocation` gives the first line that starts somewhere else than asked: its test for distance 0 is the wrong way round.
  Its one caller is `CTMap::Tick` (0x30c454).
- `GetSporeRange` without a spore of the id, but with higher ones: `m_first` is the first of those, `m_last` the one before it, `m_count` 0.
- `CountMapVisDir` does not forget the last soil between two directions.
- `read_cells` does not look at what `fread` gives.
- `CAiMaps::ComputeLineVisibility` is 1 when an end is on no map. `SetCellLink` does not test its cell for NULL.
- `CAiMaps::GetCellRepelParams` takes the map from `AiMaps`, whichever set it is asked of.

## Where the source stands apart from the map

- `MAP_FLOODFILL_STRUCT` ends at +0x1a: the region of the cells taken is a local of `FloodFill` (it stood in the record). The table of directions that `FloodFill` builds and
  never reads is left out.
- `read_cells` still knows the formats before version 15, as the target's does, though `Read` never gets there with one.
- One template has several rows, and one mark names them all: `ReadCellTable` (six) and `_saturate` (0x1b90e0, 0x1d7120, 0x1d2520).
  The tool lists these, and the removed `CAiMap::ComputeLineVisibility` (0x1a8e90 (release)), whose name the live one shares.
- 0x1b33a0 (`GetNeighbor` in the map) is a member of the search object in SOCOM 2: part 2's. `CAiMap::GetNeighbor` in `zai.h` is what the counters have in line.

## Touched outside the files of part 1

In part 2's files:

- `ai_maps.cpp`: `scanline::GetCell` (0x1b3220, marked) gives an index. `CAiMaps::GetCellCenter` gives NULL without a cell, as 0x1cb9e0. `GetInterpolatedShadow` takes
  no cell for shade 0, as the dummy cell gave. The maps are made with their number, `Tile` passes layer 0. `ComputeLineVisibility` between two cells keeps SOCOM 1's
  callback (`old_vis_line_callback`).
- `ai_path.cpp`: the step 0.2 at three walks. `ai_events.cpp`: the two calls into the visibility maps are gone, as in the target.

In modules not worked yet; the behaviour is kept unless said:

- `seal.cpp` (a local for the sixth argument of `GetCellRepelParams`), `seal_ai.cpp` (`_look_ahead`, `FindDeployLoc`, `ChooseLookDir`, `LookAroundTick`),
  `seal_aievent.cpp`, `seal_unit.cpp`, `seal_airesponse.cpp` (`FindOpenCells`' record).
  What the counters count is now SOCOM 2's.
- `seal_airesponse.cpp`, `seal_control.cpp`, `seal_ctrl.cpp`: the uses of `m_vismap`, which nothing has set since SOCOM 1's release, are gone. The member stays.
- `seal_sensors.cpp`: `viewer_visibility` walks between the two end points of its record, as the target does (0x33ca10).
- `fts_mission.cpp`: `ftsFixupAiMap` passes over a pickup and an action without a cell (0x220f4c, 0x221704), `CreateCompassNavPoints` a name (0x225a88).
  `seal_create.cpp`, `DoRespawn`: a start place without a cell is refused (0x2d4580).
- `seal.cpp`, `PostComputeNextPosition`: the push is worked out around `m_mapLoc` (0x28e53c), and `CAiStuck::UpdateCell` gets the cell that pushed (0x28e59c).

## Owed by others

- Part 2: `CAiMaps::ComputeLineVisibility` from a cell to a point with a height (0x1d6590); ours goes between two cells, looks through no heights and has SOCOM 1's
  densities. `GetInterpolatedShadow` (0x1cb370) is the same (537 calls) but for a missing own cell: the target reads address 2 or 3 there, ours takes shade 0.
  `CAiMaps::GetLocation(pos)` (0x1cc130), which `CAiMaps::WalkLine` calls at each step, is SOCOM 1's still; the tests found no case where the two choose
  another cell.
- zSeal: `FindDeployLoc` walks with a step of 0.2 cells in the target; ours keeps the 2 units. The seals' own sight (`seal_sensors.cpp`) and `HandleEvent` still use the form
  between two cells. `m_vismap`, `UpdateAiVisMap`. `CAiStuck::UpdateCell` (0x299de0) has a fourth argument and level 2 where ours has 1.
  `CTMap::Tick` (0x30c2b0) also changes the bits of a line found by `lines::FindByLocation`, by the value at +8 (3, 4, 5). `CAiSPathRecover::OnSignal`
  (0x337930) sets the search depth to 10, ours 5. `ChooseLookDir` (0x29b080) takes 3, 5 or 8 directions by its flags and sums each count with its
  two neighbours (0x29b128). `CAiSHold::Tick` (0x33951c) and `CAiHidePlanner::is_goal` (0x32c5fc) see along the line with heights.
- These callers of `GetCellCenter` do not look at its answer, nor does the target: `fts_net_bomb.cpp` (0x2389a0, unset), `fts_player.cpp` (0x22b1b8, from the zero vector),
  `seal_ai.cpp` (0x2a7940, the action keeps its position; 0x2aa4ac, now in `SetPathSegment`, keeps the members where ours has an unset local: zSeal).
- The test hook `aimapio` sums the cells of every layer now; its self-test (`AIMAPIO_SELFTEST`) for the versions before 19 fits only older trees.

## Checks

- Emulator (the target's instructions against this source built by the port's compiler). All values are compared as raw 32-bit words, cells and tables as bytes, from the first run
  on; no helper with a tolerance was used, so nothing had to be repeated. Only the quaternions of `GetDirQuat` may differ by 2e-7 (sine and cosine are two libraries').
- The reader: the prototype's nine maps, and the 215 maps of the release's 34 sets (as version 22, see Data) but for 27 of the large first ones, which only our reader read:
  parameters, cells, rows, every table, lines, packed readers, routes, graph, extra data, each read, allocation and free with its file and line, and what is left
  after the destructor. All the same. Four real maps as versions 19, 20 and 21, with and without two more layers: the same. Over 2000 random maps of all versions, some
  refused, some with a wrong graph: the same, a crash included where a route ends where it starts.
- The other functions: about 100,000 calls over sets of one to three maps, 0 differences. The tests found five faults, corrected before the commit: soil 10
  in `CountMapVisDir`, the reversed test of `lines::FindByLocation`, `AiMaps` in `GetCellRepelParams`, the answer of `read_cells` after a short read, and the region that
  stood in the flood record.
- Reached: 10494 of 11002 instructions of the authored functions (95%). Not reached: `ReRoute`, which needs part 2's planner (read only), `region::GetCenter`
  (exact in the map), and conversions of unsigned numbers that cannot get so high. The library's vector code ran where the readers use it, its other branches not.
- Stand-ins on both sides, so not compared: the file, memory allocation and its functions, the string functions, the hooks of the port library's lists.
  `CAiMaps::GetLocation` and `GetMapByIndex` ran as they are on each side.
- Not run by the emulator: the edits in zSeal, zFTS, `ai_path.cpp`, `ai_events.cpp`, `GetInterpolatedShadow` and `ComputeLineVisibility` between two cells; compared by reading.
- Literals: 1061 with their word, 0 off. Every source directory compiles. `srcmarks.py --all`: ok in both lanes. The part's files have nine findings, all of the
  kinds named above; the rest of the module's are in part 2's files and five in `ai_vis.cpp`.
- One mark of the SOCOM 1 lane, 0x19e1f0 (`ComputeLength`, gone here), is a plain line now: its tool wants the function under it.
- Test hooks: `aimapio/hook_aimapio.cpp` is adapted. `spawn/hook_spawn.cpp` fails for an older reason.

## Open points

- SOCOM 1's own map set (the demo's m8, four maps, version 19): the maps themselves read the same on both sides, but three of them hold packed readers in
  SOCOM 1's older format, on which the target's reader crashes (`_resolveB`, 0x271a58), and so does ours. That comes with zReader's new format (`stage4-zReader.md`), not with this
  part: the older map code read them with the same function. By reading, a boot with SOCOM 1's data stops there; none was made.
- What the bytes +0x14 of a layer and +8 of a row mean: nothing reads them.
