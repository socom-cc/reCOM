# Stage 4 follow-up: three new release functions without an owner (zAI, zUI)

The census of owner-less new functions (k33) found three that belong to modules already checked
and that the source did not have. Each is written from the release's instructions alone, placed
in its file in the release's address order (both files run in descending address order, so a
function at a lower address stands further down), with a `release 0x...: new` mark. None of the
three addresses is in `docs/release/approved-names.tsv`: the names are the sheets' proposals,
flagged `guess:`.

## The functions

| release | function | file | owner evidence |
|---|---|---|---|
| 0x1a53f0 (988) | `CAiMaps::WalkLine(const CPnt3D *, const CPnt3D *, callback, data)` (sheet row 219) | `src/gamez/zAI/ai_mapwalk.cpp`, after 0x1a57d0 (the file's end) | between zVehicle's last template 0x1a5340 and CountMapTravelDir 0x1a5ce0, which in the prototype follows zVehicle directly; the only caller of `ai::_interp<CPnt3D>` 0x1a9a80, the template instance emitted in ai_mapwalk.cpp's run; GetLocation / GetMapByIndex / GetCell of CAiMaps; `this` is AiMaps (0x4b3020 (release)) at its call |
| 0x1a57d0 (1292) | `CAiMap::FindOpenCells(const CAiMapLoc &, int *, CAiMapLoc *, int)` (sheet 2 row 453) | `src/gamez/zAI/ai_mapwalk.cpp`, directly after CountMapTravelDir | the same run; the code of CountMapTravelDir / CountMapVisDir (neighbor__6CAiMap 0x449e00 (release), the inline GetNeighbor and GetCell with dummy_cell, the "another floor counts as depth" rule); no statics |
| 0x3bd630 (224) | `CUIVariable::CUIVariable(const CUIVariable &)` (sheet 2 row 469) | `src/gamez/zUI/zui_var.cpp`, above Destroy 0x3bd530 | directly after zui_var.cpp's Destroy, before CUIVarManager's thunks; the class's own members; theUIVarManager's current string table |

- **CAiMaps::WalkLine** 0x1a53f0: false when either end point is on no map (CAiMaps::GetLocation);
  the record's map is the start's (GetMapByIndex). Points every 2 units along the line (t from 0 in
  steps of 2 / length, the 3D length from CPnt3D::Normalize; the point by `ai::_interp<CPnt3D>`
  into the record's new `m_pos`). A point whose cell differs from the last in x or y (the map id
  is not compared) switches the record's map when the cell's map id differs, sets m_dist = t *
  length, m_prev, m_cell (CAiMaps::GetCell), m_loc, and asks the callback (a NULL cell answers 0).
  A point on no map stops the walk with false; so does a 0 answer. The end point (t = 1) is
  offered last unless it is on no map or in the last cell (the last answer stands). The record
  starts at CAiMapLoc::invalid, so the start cell is offered first.
- **CAiMap::FindOpenCells** 0x1a57d0: from a walkable start cell every count is 0 and every end
  the start; otherwise per direction it steps up to depth cells, counting each and keeping it as
  the end, until it reaches a walkable cell (counted); leaving the map ends the direction, with
  the count set to depth on a map other than the first. Returns 1 in the ELF; void here, as its
  siblings (the caller ignores it). The sheet's argument order is wrong: a2 is the int[8] of
  counts (zeroed), a3 the CAiMapLoc[8] of ends, the order of CountMapTravelDir; the caller passes
  this + 0xc4 and this + 0xe4. ELF quirk left out: each direction looks the start cell up again and
  drops it.
- **CUIVariable copy constructor** 0x3bd630: `_zrdr()` (isclone and packed cleared), an empty
  attached list reserved for 16, longevity DORMANT, then the name made again in the manager's
  current string table (`CreateString(other.m_varname)`) and the longevity copied. The value
  (the _zrdr part) and the attached list are NOT copied.

## Layout: MAP_LINEWALK_STRUCT (zai.h)

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| - | +0x1c | `m_dir` (new): the line's direction | CAiMap::WalkLine stores x / z divided by the x/z length (unless 0), y as is, at 0x1a78c0 (0x1a7510) and 0x1a86cc (0x1a8090) (release); CAiMaps::WalkLine the 3D-normalized direction at 0x1a554c (release). The prototype's 0x1a6b00 used these stack words for local point copies |
| - | +0x28 | `m_pos` (new): the point reached | set only by CAiMaps::WalkLine (_interp's output, 0x1a5570 (release)); read by its callback 0x25fa70 (release) (+0x28..+0x30) |

The port's `walk_line` (both CAiMap::WalkLine overloads) now fills `m_dir` as the release does;
their two deviating marks gained "the record keeps the line's direction (+0x1c)". No present
callback of the port reads it.

## Callers

| callee | caller (release) | module | state of the source | what changed |
|---|---|---|---|---|
| CAiMaps::WalkLine | 0x25f510 in new 0x25f260 (deploy-location search; owner guess seal_ai.cpp) | zSeal | 0x25f260 is not in the source yet | nothing (zSeal is being worked): for the zSeal worker. Done with zSeal (2026-12-10): seal_ai.cpp:FindDeployLoc (0x25f260). |
| CAiMap::FindOpenCells | 0x2fb598 and 0x2fb6d0 in CAiSPathRecover::Tick 0x2fb2e0 (seal_airesponse.cpp) | zSeal | the prototype's Tick: no stand-in, no waiting comment | nothing: for the zSeal worker. Done with zSeal (2026-12-10): seal_airesponse.cpp:CAiSPathRecover::Tick. |
| CUIVariable copy | insert of `vector<CUIVariable>` 0x1fe950 (six calls), fts_mission.cpp | zFTS | compiler-made, no source | nothing to edit: the port's vector uses the declared copy constructor by itself |

For the zSeal worker: at both sites CAiSPathRecover::Tick builds a location in a local (its x
and y fields copied in from another record; not traced further here), takes its map by
`AiMaps.GetMapByIndex(loc.m_mapid)`, skips on NULL, calls
`map->FindOpenCells(loc, (int *)(this + 0xc4), (CAiMapLoc *)(this + 0xe4), 5)` (eight of each)
and then sets s6 = 1 before the common exit. 0x25f260 calls
`AiMaps.WalkLine(from, to, 0x25fa70, &record)`; its callback 0x25fa70 reads `m_loc`, `m_start`
and `m_pos` of the walk record. Done with zSeal (2026-12-10): seal_airesponse.cpp:CAiSPathRecover::Tick; seal_ai.cpp:FindDeployLoc.

## The default constructor (zui.h)

The release's resize 0x1fe3d0 builds its default CUIVariable with `reserve(16)` on the attached
list (0x1fe45c (release); the prototype's 0x1fbb30 did not), so the inline default constructor
now reserves 16 too (a comment, no mark: it has no symbol of its own).

## Behaviour for stage 5

- The copy constructor differs from a compiler-made copy: a copied variable has no value (the
  port's `_zrdr()` makes it NULL-typed; the release leaves the type and data words as the raw
  storage had them), no attached objects, and its own copy of the name. In the port the manager's
  vector is filled once by `resize(256)` (GCC default-constructs in place) and never grows, so the
  copy is not expected to run; in the release the resize copies its default variable into all
  256 slots through it (the same end state: no name, dormant, room for 16).
- 256 attached lists now hold 64 bytes each from the start (as in the release).
- CAiMaps::WalkLine has no caller in the port until zSeal writes 0x25f260; FindOpenCells none
  until CAiSPathRecover::Tick is worked. Done with zSeal (2026-12-10): seal_ai.cpp:FindDeployLoc; seal_airesponse.cpp:CAiSPathRecover::Tick.

## Lines this finishes (for the coordinator)

- `docs/release/notes/stage4-zAI.md:179`: "caller the owner-less new 0x1a53f0": its owner is now
  ai_mapwalk.cpp (CAiMaps::WalkLine).
- `docs/release/notes/stage4-zFTS.md:170-171`: the insert's out-of-line CUIVariable copy
  constructor 0x3bd630 is now written (zui_var.cpp).
- `docs/release/notes/stage4-zUI-b.md:5` (zui_var.cpp: 3 deviating) and `:81`: zui_var.cpp has one
  new function too.
- `docs/release/function-map.tsv` rows 0x1a53f0, 0x1a57d0 (owner ai_mapwalk.cpp) and 0x3bd630
  (owner zui_var.cpp) still read owner `-`.

## Guesses and doubts

- All three names are proposals (guess:). The copy constructor's name is forced by its role.
- `m_dir` / `m_pos` are invented names; whether CAiMap::WalkLine's record also reserves +0x28 is
  not visible (it leaves it unset).
- The CAiMaps::WalkLine map switch reads the record's map without a NULL test, as the ELF.

Second agent: `socom-release-stage4-check-k34`, 2026-12-04: no fault; the three functions read in full in the release with their compare operands, the record MAP_LINEWALK_STRUCT (0x34 bytes) from every store and every callback read, both CAiMap::WalkLine overloads re-read against the changed walk_line, the caller sets by a scan of the release, the default constructor's reserve(16) from the release's resize: matches the release.

## From the second agent's check (2026-12-04)

- "No present callback of the port reads it" holds for the port only: the release's `_look_ahead`
  0x26f210 (seal_ai.cpp, deviating; reached through WalkLine 0x1a8090 from the new 0x26f020)
  reads m_dir and, at the start cell, stores dot(data+0x18, m_dir) to data+0x10. For the zSeal
  worker of seal_ai.cpp. Done with zSeal (2026-12-10): seal_ai.cpp:_look_ahead.
- The two FindOpenCells sites in CAiSPathRecover::Tick (0x2fb598, 0x2fb6d0 (release)) copy the
  map id too, not only x and y: the loc is the CAiMapLoc at +0xe0 of `*(CSealCtrlAi+4)`; the map
  is GetMapByIndex(loc.mapid), the call skipped when it is NULL; a2 = this+0xc4, a3 = this+0xe4,
  depth 5. Done with zSeal (2026-12-10): seal_airesponse.cpp:CAiSPathRecover::Tick.
- The new 0x25f260 (zSeal) ignores WalkLine's return; it passes AiMaps, from, to, the callback
  0x25fa70 and a 28-byte record at sp+128 (+0 u8, +4 CPnt3D, +0x10 u8, +0x14 loc, +0x18 int). Done with zSeal (2026-12-10): seal_ai.cpp:FindDeployLoc / _check_goto_cell.
