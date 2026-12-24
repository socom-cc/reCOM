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

# Part 2: the map set, the planner, paths and events

Files: `ai_maps.cpp`, `ai_astar.cpp`, `ai_path.cpp`, `ai_events.cpp`, `ai_main.cpp`, `ai_search.cpp`, and their declarations in `zai.h`. Map rows: 153
deviating, 63 new, 52 removed functions. Written 2026-12-23.

Second agent (2026-12-23): two faults, corrected. `GetSporeLocation` took its remainder signed; the target (0x1c9284) and the release divide unsigned, so an index of -1 gave another id's
spore (run on MP2: 16 of 24 calls differed; the tests here had only asked for positive ones). Two texts of `PrintPath` ("pt%2d", " LEG START"; its line is dropped). The mark of
`CAiEvent::Tick` was wrong. Fresh seeds of the tests and new ones for what was not reached (events' constructor, `Initalize`, `elevate`, `Extrapolate`, `Open` over a full pool,
`PathPlanExecute` without legs, a mission change on M53): 0 differ.

## What SOCOM 2 changed (part 2)

**The search.** The planners are called `CStealthPlanner`, `CBasicPlanner` and `CRestrainedPlanner`, and have one more virtual function, `is_goal`, which
the search asks (0x1b31c0). The two lists of a search belong to the file (0x561d90 the open nodes, 0x561db0 the closed ones) and are made once, by
`ai::ReservePathPlanner` (0x1b3b10): 1024 and 24576 entries. They never grow; a search that fills one fails with status 6. A closed node is
only its location. A step into water costs a `CBasicPlanner` 5 more, one off the road 1.5 times the path's bias (was 0.8). A cell with an action of type 6 is left
along the action's own direction only. `CAiPath::SetPlanner` gives a path a planner of the caller's.

**Paths.** A point is 8 bytes; its turn angle and `UpdateTurnAngles` are gone. Flag 2 of a point stands only where the map changes. Smoothing (`SmoothPath`,
`SmoothPathLeg`) looks at the ground: where both ends of a line lie on the ground the path's kind wants, the line has to keep to it, else it has to
keep off it; soil 13 stops it. The points it drops are first set to `CAiMapLoc::invalid` and taken out by `CompactPoints`. What a finished plan needs is
`plan_finish` (0x1c5030). New: `PopPoint`, `SetState`, `CopyFrom`. `InsertPathLoc` adds nothing on the cell the path ends on. A trail's point (`AddSnakePoint`) has
flags, and none is added twice.

**`CAiMapLoc::invalid` is all ones** (0x516a40): map 63 too. The release's has map 0. Our source had 0 in all of it, a cell of map 0: a fault since SOCOM 1's release,
corrected here with the places that relied on it (see "Touched outside the files of part 2").

**The map set.** `ReadMapSet` closes the open set first and keeps the set's path (+0xdd). `GetLocation`'s two tolerances are file-level variables.
`ComputeLineVisibility` goes from a height over a cell to a point. `RegisterPathPlan` begins its walk along the route at the second node. `ExtendPath` is told where the
walker stands. `GetBoundary` gives the bits of the location's own map, where the release looked at map 0's cell. New: `DeleteMaps`, `GetMapByLoc`, `GetSporeCount`,
`FindTraversableNeighbor`, `Dist`, `DistSq`, `AbortPathPlan`. Everywhere a location outside its row has no cell.

**Events.** The types have new numbers:

| type | SOCOM 1 | SOCOM 2 | | type | SOCOM 1 | SOCOM 2 |
|---|---|---|---|---|---|---|
| UNKNOWN to VOICE | 0 to 4 | the same | | HELPATTACK, now HELPME | 12 | 9 |
| CORPSE | 6 | 5 | | ALARM | 13 | 10 |
| WEPHIT | 5 | 6 | | LIGHTSOFF, now LIGHTS | 14 | 11 |
| WEPFIRE | 8 | 7 | | DOOR | 7 | 12 |
| EXPLOSION | 9 | 8 | | SURRENDER, GETDOWN | 10, 11 | gone |

The end ("any type") is 13. `GetEventRadius` (0x1b0810) tells how far a type is heard: 40, 100 or 200. `GetNextEvent` hands on how far away the event lies.
A seal's handle of an event is the id alone.

**Noise.** `ai::AddNoise` has four forms: two add noise in all three directions (0x1af360, 0x1af350), two only level (0x1af2f0, 0x1af300, through `GetRandomNoise`
0x1af3b0). The one `ComputeThrowFireParams` calls is level now: its throws miss sideways, no longer upwards.

## Guesses (part 2)

- Names: `water`, `non_path` for the static, `most_open`, `most_closed`, `open_list`, `closed_list`, `find_open`, `plan_finish`, `CompactPoints`, `IsSmoothableCell`,
  `SMOOTH_LINE` and its members, `loc_text`, `min_duration`, `default_radius`, `generic_radius`, `entity_radius`, `height_tolerance` at file level, `m_mapset`, `m_distSq`,
  `ASTAR_FAILURE_LISTFULL`, `AIE_HELPME`, `AIE_LIGHTS` (their texts are the target's).
- That the two new forms of `AddNoise` and `GetRandomNoise` take their range by pointer. The machine code is the same for a reference; in C++ the forms must differ in something.
- The second argument of `CAiPath::SetState`: dropped by the target; a status.

## Quirks of the target kept in the source (part 2)

- `PathPlanImmediate` while the queue's front path is in the middle of its search mixes the nodes of both: they share the lists.
- `find_path`: after a failure one more node is taken off the heap; "no open nodes" overwrites a failure found with the last node.
- `ResetPathPlan` goes back to leg 0, not to the leg that was running. A path in the state ABORT at the front of the queue holds it for the whole tick.
- `FindTraversableNeighbor` counts each neighbour twice and asks the global set.
- `ReadMapSet` leaves a path of 512 or more characters without an end. A map that fails to read is dropped but not deleted.
- `Close` leaves the persistent events where they are.
- `PrintPath` builds a line of text for every point and drops it.
- `GetSporeLocation` writes the directions out with 0.707, `GetDirVec` has 0.5 * sqrt(2). The release did so too; ours called `GetDirVec` and is corrected.

## Where the source stands apart from the target

Port only, under `SOCOM_PORT`:

- The first search reserves the two lists when nobody has (`CGame::StartEngine` does not yet).
- `find_path` looks at eight directions only: for an action of type 6 with direction 8 the target reads past its table of neighbours.
- `CAiPath::PortTurnAngles` (SOCOM 1's `UpdateTurnAngles`) and the point's angle: our `PathFollowTick` slowed down by them. Both went with zSeal's part 7 (2026-12-24).
- `AIE_SURRENDER` and `AIE_GETDOWN` have the numbers 14 and 15, past the end.
- `CAiMaps::ComputeLineVisibility` between two cells, with SOCOM 1's densities, for zSeal and the turret.

Not port only:

- Three classes of guard are in every build: a NULL own cell counts as shade 0 (`GetInterpolatedShadow`; the target reads address 2 or 3), a point past the last leg is passed over
  (`UpdatePathWidth`; the target calls through NULL), and places where the target reads an unset local get a value.
- The port's library takes nodes of equal cost off a heap in another order than Metrowerks', so the port may take the other of two paths of one cost.
- Further guards where the target reads or writes a bad address: port only: a NULL cell in `CAiPlanner::fcost` and `~CAiStar`, a NULL map in `FindTraversableNeighbor`; in every
  build: a node that is not in the open list (`find_path`), an empty path in `AddAvoidPoints`, a NULL list in `GetNextEvent`.
- `CAiEventHandle` keeps the state and the data zSeal's `HandleEvent` wants. `CAiMaps` keeps its shape with the port's lists.
- `Rfloat`'s and `CAiPath::point`'s constructors and `CAiEvent`'s destructor are in `zai.h`: the target has them in line everywhere.
- One template with several rows (`ReadCellTable`, `_saturate`) has one mark that names all instances. The release marks 0x182660 and 0x182090 stood above functions
  whose classes have SOCOM 2's names now (`CBasicPlanner`, `CStealthPlanner`); they are plain comments with the same text, like 0x19e1f0 in part 1.

## Touched outside the files of part 2

Behaviour kept unless said. The numbers of the events were written out in `seal_ai.cpp` (three masks) and `seal_control.cpp` (a 12); they are names now. Raw 0, 1 and 2
kept their meaning. No table is indexed by the type but `m_event_time` (15 entries, `zseal.h`; types up to 12 reach it). `port/` has no event numbers.

- `zseal.h`: the declarations in `ai`.
- `seal_ai.cpp`: the masks; HELPME; `type == ENTITY || WEPHIT`; CORPSE twice; `OnWeaponHit` calls the pointer form of `AddNoise` (as 0x2afdf4);
  `PathFollowTick` presets the altitude of a climb and asks `GetAltitude(loc, &altitude)` (as 0x2a74a0); `m_close_door` starts as `invalid`, `SetRoute` compares x and y with it;
  `PrintPath`'s channel. Behaviour changed: `ComputeThrowFireParams` gets level noise, as the target's (0x29f0fc).
- `seal_aievent.cpp`: the new names. The later of two events wins by the greater number: that order is the new one, with SURRENDER and GETDOWN above all.
- `orders.cpp`: SURRENDER, GETDOWN. `seal_control.cpp`: HELPME. `seal_tasks.cpp`: a goal starts as `invalid`.
- `seal_env.cpp`: `AddSnakePoint`'s flags are 0; a call of `GetAltitude` without a use is gone. `seal_aifollow.cpp`: `ExtendPath` gets the body's place. `seal_aistate.cpp`: no
  `FindCoverLoc` without a map.
- `ai_vis.cpp`: five marks. `ai_mapwalk.cpp`: a comment. `zmath.h`: the mark of `_close_enough` (0x1cd010) and a comment.
- `ai_maps.cpp`, `GetClosestRegion`: a region holds a location only on its own map (0x1c8570). The release did not ask; neither pass had seen it before the emulator did. The two
  tests on missing centres are the coordinator's.
- Script names "LIGHTSOFF", "HELPATTACK", "SURRENDER" and "GETDOWN" now give the caller's fallback, as in the target.

## Owed by others (part 2)

- **zGame:** `CGame::StartEngine` calls `ai::ReservePathPlanner` last (0x243ae4).
- **zSeal:**
  - `HandleEvent` (0x32d430) calls `ComputeLineVisibility(here, &event->m_pos, 15.0f, false)`; `CSealCtrl::ComputeVisibility` between two cells is gone. Ours use the old form.
  - `PathFollowTick` (0x2a7100) does not slow down at turns. `UpdateAiMapLoc` calls `AddSnakePoint` with flags 8 while bit 6 of the seal's byte 0x105d is set, also on the same
    cell then (0x2f05d4), and has warning messages (0x2f0788 to 0x2f089c).
  - The free `FindTraversableNeighbor` (0x1c7b90) goes through `CAiMaps::FindTraversableNeighbor`, `SetAction` too (0x324b24); `CAiSPlan`: `Dist` (0x325e04), `AbortPathPlan`
    (0x3261ec), `SetPlanner` (0x325f00); `SetRoute`: `CopyFrom` (0x2a2970).
  - `PostSoundEvent`, `PlayAiSound`, `CAiSBreach::Tick` and `ActTestIntimidate` (0x4ee540) take their radius from `GetEventRadius`. The orders to surrender and to get down
    without their events. The event handle of 4 bytes.
  - `UpdateAiMapLoc`'s boundary warning compares the new cell with the old `m_mapLoc` (0x2f0738 to 0x2f0750); ours with the old `m_mapLocValid`, so a warning can repeat or fail to come.
  - `PathFollowTick`'s ladder (0x2a7480): the climb is skipped only when the next point has the same action. Ours skips it also when the next point has none, as the release did.
  - `PathFollowTick` and `SetRoute` end with `CSealCtrlAi::SetPathSegment` (0x2aa3c0) and use `PopPoint`; ours stores `m_last_loc` through `next_path_point`.
  - `STATE_SHOTAT` calls the form of `AddNoise` with three arguments; the target's 0x1af360 has one caller only, the form with two. What stands there instead was not read.
  - Done by zSeal's part 7 (2026-12-24): `PathFollowTick` with its ladder, `SetRoute`, `SetPathSegment`, `FindDeployLoc`, `ChooseLookDir`, `UpdateCell`, `PostSoundEvent`, `PlayAiSound`. The rest of this list stands with zSeal's parts 8 and 9.
- **zFTS:** `findAlign` asks `GetSporeCount` (0x2302bc).
- **zVehicle:** the turret's line between two points (0x1d6690, there since part 1).

## Data (part 2)

`ReadMapSet` loads what part 1's section Data says: SOCOM 2's prototype set whole, and the release's sets once they are written as version 22 (as they are, version 23, they are
refused). SOCOM 1's own set (the demo's m8, version 19) was not run here; the packed readers in it are known to crash both readers.

## Checks (part 2)

- Emulator (the target's instructions against this source built by the port's compiler): 30 runs, 39686 calls, 0 differences at the end. All values are compared as raw 32-bit words, no
  tolerance. Map sets: SOCOM 2's prototype set M51 and the release's MP2, MP6, M52, M53, M61, M71, M83, read as version 22.
  - Whole path searches (`PathPlanImmediate`): 540, short, long and impossible ones, with all four kinds of planner and with limits. The same path, cost, node counts and status, up to 17614
    nodes and 302 points. After each, a random run of the other path functions on the path found.
  - `RegisterPathPlan` across maps with the queue ticked in time slices: 108 plans; aborts, resets and flushes between. The planner's clock is a counter on both sides.
  - `ReRoute` (part 1's, never run before): 261 calls, on routes made up between real regions or cells; no set tried has routes. The same.
  - Legs through a map's own routes (flag 0x20) on made-up regions and routes: 498. `ExtendPath`, with and without a template path: 2163. Trails (`AddSnakePoint`): 3167.
  - `ReadMapSet` and all tables, the functions of the map set, `FindCoverLoc`, `FindLookLoc`; events, noise and the helpers of `ai_main.cpp`. `CAiMaps::CreateGraph` on three sets
    cut to two links a map.
- The tests found two faults, both corrected: the directions of `GetSporeLocation`, and the map id `GetClosestRegion` asks for. `GetClosestRegion` ran with the coordinator's
  two tests put into a copy, not as it stands in this commit.
- Reached: 15778 of 17753 (88%) instructions of the six files. Not reached: the constructor of `CAiEvent`, `Initalize`, `Open` over a pool that is not empty, `SetPlanner`,
  `PathPlanExecute` without legs while the path is being planned, `~CAiMaps`, the exact `elevate` and `Extrapolate`, two accessors, and the growing and
  the destructors of library containers. The authored ones among them were compared by reading.
- Stand-ins on both sides, so not compared: the file's `Open`, `fread`, `fseek` and `Close`, `rand` (one generator), memory allocation, `new` and `delete`, the string functions, `memcpy`,
  `__cxa_atexit`, the hooks of the port library's lists. Only in the target: `region::GetCenter` gives the region's map id, which the target leaves unset. Only in ours: the
  heap functions of the search are Metrowerks', because the port's library breaks ties in another order.
- Left out, as the target crashes there or reads what is not set: `UpdatePathWidth` with a point past the last leg, `GetFirstEvent` with a class that does not exist, `GetNextEvent` without
  a position (ours crashes too).
- Not run by the emulator: the edits outside zAI, compared by reading.
- `sweep.sh`, fail 0: zAI 15, zSeal 28, zFTS 15, Apps/FTS 39, zAnim 9, zCamera 4, zCharacter 1, zEntity 5, zGame 3, zInput 4, zSound 8, zVehicle 3, zWeapon 9, zMath 5 units: every
  directory that includes a changed header. No whole-tree build.
- Test hooks, with and without the trace: 40 compile; `spawn/hook_spawn.cpp` fails for an older reason.
- Literals: 1028 with their word, 0 off. `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.
- `srcmarks.py --all`: 0 findings in both lanes (after the merge, with the tool's rules for templates and overloads).

## Open points (part 2)

- Nothing was booted: neither the port nor the target ran a mission with this code.
- Whether a type 6 action with direction 8 occurs outside the sets tested.
