# Stage 4: gamez/zAI

Files: `src/gamez/zAI/zai.h`, `ai_main.cpp`, `ai_events.cpp`, `ai_astar.cpp`, `ai_cell.cpp`,
`ai_map.cpp`, `ai_mapio.cpp`, `ai_path.cpp`, `ai_maps.cpp`, `ai_mapdata.cpp`, `ai_vismap.cpp`,
`ai_mapwalk.cpp`, `ai_search.cpp`, `ai_log.cpp`. Map rows: 398 exact, 50 deviating, 11 new,
8 removed (`notes/zAI.md`). Worker `socom-release-stage4-w21`, 2026-12-03.

Second agent: `socom-release-stage4-check-k20`, 2026-12-03: matches the release; the 28 state tables, the CAiState layout (every bit, against the port compiler's own) and all 398 exact rows verified independently; one address in a comment corrected (0x48de34).

Method: both executables' listings (`build/release/stage4-check-k8/`), sliced per map row and
normalised (calls and data through `function-map.tsv` / `data-map.tsv`, `$gp` 0x494670 (release),
branch targets folded) by a scratch script under `build/release/stage4-w21/`. Every one of the
398 exact rows was compared instruction by instruction with the `this`/pointer offsets kept raw:
no exact row differs in an offset or a constant (four differ only in a `%lo` whose `lui` stands
before a branch; the addresses map to the same objects), so no exact pair needed a source edit.
Each deviating row was first reduced to its calls, memory offsets, constants and data, then the
differing places read in full. Addresses without a tag are the prototype's.

## Layouts

No zAI class changed its layout: the exact rows and the deviating ones read every member of
CAiMap, CAiMaps, CAiPath, CAiPath::point, CAiPathStats, CAiStar, CAiEvent, CAiVisMap, the walk
and flood-fill records at the same offsets in both executables.

| prototype | release | member | evidence |
|---|---|---|---|
| CAiMap +0xb4 | +0xb4 | `m_alt_quant`: the constructor set 1.0 and nothing read it | the release's CAiMap::Read sets `(max.y - min.y) * 0.000976563` (0x1894d0 (release)), the constructor no longer stores it (0x1860d0 (release)); every altitude (GetCellPos inline, the fcosts, the walk callbacks, GetAltitude, GetBilinearAltitude, the vis map, GetLocation, CountMapVisDir) reads it where the prototype computed the step from the bounding box |
| visibility walk record, 12 bytes (cover, first shadow, last shadow) | 8 bytes (cover, blocked byte at +4) | local record of ComputeLineVisibility / _VisLineCallback (port: `VisLineRecord`) | 0x1a8f20, 0x1a8fe0 (release) |
| - | 16 bytes (from, to, found, distance limit) | the closure of the new AddAvoidPoints (port: `AVOID_WALK`, names invented) | 0x192870, 0x192f70 (release) |

### CAiState (declared in zai.h; every function of it is zSeal's)

Its table, 10 slots at 0x4721b0, has 13 at 0x489ab0 (release): OnSignal, **OnNotify** (+0xc),
Tick, GetStatus, CanPushAiState, CanSwitchAiState, CanAttack, CanScan, CanPursue,
GetScriptResponse, **CanAccept** (+0x30), **CanCheckStuck** (+0x34), the destructor. The header
now declares the virtuals in that order (the prototype's own order was already that, without the
new three: see "Corrected on the way") with the three new bases inline (names: the user's
decisions, rows 87-89; their arguments are guesses from the overrides and the caller
CSealCtrlAi::HandleEvent 0x2f1194 (release)). All 28 release tables of the family were compared
slot by slot with the overrides zai.h declares; what the derived classes owe is listed under
"Other modules must follow".

The base's data (no DWARF record; names invented) is written in zai.h with `release:` notes at
every member (decided by the coordinator, 2026-12-03). Evidence: Reset 0x2d1e60 / 0x2e43f0
(release), StateTick 0x2da980 / 0x2ee660 (release), Signal 0x2dbdc0 / 0x2efab0 (release), the
member-wise state copy in AddBreachMember 0x2d3540 / 0x2e63e0 (release) (it shows each member's
width and type: lw / lwc1 / lb), and a histogram of every paired load and store below +0x30 in
all deviating and exact CAiS* / CAiState / StateTick rows (`build/release/stage4-w21/stoff.py`).
The base is 40 bytes in the prototype and 36 in the release: Create allocates a bare CAiState
with new(40) at 0x2dc4e0 and new(36) at 0x2f0180 (release) (the constructor is the vtable and
Reset, inline).

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +0x04 (u32) | +0x08 | `m_option_flags` (moved) | lw +4 -> +8 63 pairs, sw 29; the copy's `lw` 0x2d3594 / 0x2e643c (release); StateTick sets and clears bit 31 (0x2ee714 (release)) |
| +0x08 (f32) | +0x04 | `m_time` (moved) | swc1 +8 -> +4 34 pairs, lwc1 25; Reset stores both words in the other order |
| +0x0c bit 0 | +0x18 bit 17 (+0x1a bit 1) | `m_setup` (moved) | Reset 0x2e443c (release); the states' `lbu +12 -> +26` (87 pairs) |
| +0x0c bit 1 | +0x18 bit 18 | `m_unk_0c_1` (moved) | Reset |
| +0x0c bit 2 | +0x18 bit 19 | `m_response` (moved) | Reset; StateTick 0x2ee750 (release) |
| +0x0c bits 3-31 | +0x18 bits 30-31 | `m_unk_0c_3` (moved, narrowed from 29 bits to 2) | Reset clears exactly these (0x2e4468 (release): +0x1b & ~0xc0) |
| +0x0c word | - | the bit field word itself (removed: its bits now share the +0x18 word) | nothing reads +0x0c as a word in the release; the copy moves a byte there (m_state) |
| +0x10 (u8) | +0x0c | `m_state` (moved) | Reset; StateTick 0x2ee79c (release); the copy's `lb` |
| +0x14 | +0x10 | `m_substate` (moved) | sw +20 -> +16 40 pairs, lw 20, lbu 11; Reset |
| +0x18 (u32 in the source) | +0x14 (f32) | `m_unk_18` (moved; retyped: both copies use lwc1) | 0x2d35bc / 0x2e6454 (release) |
| +0x1c bits 0-8 | +0x18 bits 20-28 | `m_unk_1c_0` (moved; the order kept: travel flag, stance 4 bits, AI mode 4 bits) | Signal 2 / 3: 0x2dc044.. / 0x2efd20.. (release) |
| +0x1c bit 9 (+0x1d bit 1) | +0x18 bit 16 (+0x1a bit 0) | `m_ticked` (moved) | StateTick 0x2daa20 / 0x2ee6fc (release) |
| +0x1c bits 10-31 | +0x18 bits 0-15, bit 29 | `m_unk_1c_10` (removed: no access in either executable); the release's free bits are `m_unk_18_0` (16) and `m_unk_1c_29` (1) (new names) | the copy moves the word (0x2e645c (release)) |
| +0x20 (u32 in the source) | +0x1c (f32) | `m_unk_20` (moved; retyped: the speed Signal 2 saves, lwc1 / swc1) | 0x2dc0c8 / 0x2efd80 (release) |
| +0x24 | +0x20 | `m_unk_24` (moved; the CAiMapLoc Signal 2 saves) | 0x2efdf0 (release) |
| +0x28 | +0x24 | the first member of a derived state | lw +40 -> +36 31 pairs, sw 17, and the sizes below |

The 4 bytes come from the +0x0c word: its four users went into the +0x18 word, whose 22 unused
upper bits of the prototype (`m_unk_1c_10`) had room. The port's compiler gives the same layout
(probe `build/release/stage4-w21/probe.cpp`, the pinned GCC): sizeof 36; m_time +4,
m_option_flags +8, m_state +12, m_substate +16, m_unk_18 +20, m_unk_20 +28, m_unk_24 +32; in the
word at +24 m_unk_18_0 0x0000ffff, m_ticked 0x00010000, m_setup 0x00020000, m_unk_0c_1
0x00040000, m_response 0x00080000, m_unk_1c_0 0x1ff00000, m_unk_1c_29 0x20000000, m_unk_0c_3
0xc0000000: every bit where the release's masks put it.

Derived states: Create's allocation sizes against the port's sizeof (the probe), every first own
member at +0x24 (36) in the port (CAiSSuspended's 16-aligned matrix at +0x30 in both):

| class | prototype | release | port | |
|---|---|---|---|---|
| CAiSCQBAttack, CAiSNoAmmo, CAiSReload | 48 | 44 | 44 | equal |
| CAiSFlee, CAiSPickup, CAiSPursue, CAiSRescued | 52 | 48 | 48 | equal |
| CAiSFollow, CAiSTarget | 40 | 36 | 36 | equal |
| CAiSGoto, CAiSHold, CAiSSurrender | 60 | 56 | 56 | equal |
| CAiSHostage, CAiSRestrained | 44 | 40 | 40 | equal |
| CAiSScript | 80 | 76 | 76 | equal |
| CAiSShotAt | 64 | 60 | 60 | equal |
| CAiSStunResponse | 68 | 64 | 64 | equal |
| CAiSSuspended | 128 | 128 | 128 | equal (16-aligned) |
| CAiSAction | 60 | 76 | 56 | differs: +20 own members in the release (zSeal). Done with zSeal (2026-12-10): zai.h:CAiSAction. |
| CAiSAnimate | 52 | 72 | 48 | differs: +24 own (zSeal; `zSeal-b.md`: its anim type +44 -> +36). Done with zSeal (2026-12-10): zai.h:CAiSAnimate. |
| CAiSAvoid | 44 | 96 | 40 | differs: +56 own (zSeal: the rewritten avoid). Done with zSeal (2026-12-10): zai.h:CAiSAvoid. |
| CAiSBreach | 96 | 96 | 92 | differs: +4 own (zSeal). Done with zSeal (2026-12-10): zai.h:CAiSBreach. |
| CAiSDeploy | 100 | 100 | 96 | differs: +4 own (zSeal). Done with zSeal (2026-12-10): zai.h:CAiSDeploy. |
| CAiSEvent | 88 | 108 | 84 | differs: +24 own (zSeal; SetName 0x2fccb0). Done with zSeal (2026-12-10): zai.h:CAiSEvent. |
| CAiSGrenade | 68 | 100 | 64 | differs: +36 own (zSeal: the new grenade callbacks). Done with zSeal (2026-12-10): zai.h:CAiSGrenade. |
| CAiSPathRecover | 200 | 264 | 196 | differs: +68 own (zSeal). Done with zSeal (2026-12-10): zai.h:CAiSPathRecover. |
| CAiSRush | 52 | 60 | 48 | differs: +12 own (zSeal). Done with zSeal (2026-12-10): zai.h:CAiSRush. |
| CAiSCorpse | 56 | - | 52 | gone from the release's Create (its OnSignal is a removed row; zSeal). Done with zSeal (2026-12-10): seal_airesponse.cpp:CAiSCorpse::OnSignal (removed mark). |
| CAiSPlan, CAiSUnknown, CAiSUseVehicle | - | - | 36 | not allocated by Create in either executable |

The comments of the derived classes' members in zai.h and zseal.h still give their prototype
offsets (+0x28 ...): zSeal's when it works them. Done with zSeal (2026-12-10): zai.h (release offsets in the member comments).

`CAiSSuspended`'s pads stay removed (e3c8dae3).

## Deviating

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x17d5e0 | 0x17e070 | `ai::quadratic` | sqrtf inline as sqrt.s | compiler only |
| 0x17d6f0 | 0x17e1b0 | `ai::AddNoise(CPnt3D*, const PNT2D&)` | the inlined MakeNoise: the sign from an out-of-line `Rfloat(0, 1)` (new 0x17d9a0 (release)) and `operator float` 0x17d930 (release), the product single precision (the prototype: rand inline, double product) | through MakeNoise (as before) |
| 0x17d9b0 | 0x17e520 | `ai::AddNoise(const CPnt3D*, CPnt3D*, ...)` | the same inlined MakeNoise (Rfloat draws inline) | as above |
| 0x17dc20 | 0x17e8a0 | `ai::MakeNoise` | sign and magnitude are Rfloat draws, the product single precision | `ai_rfloat_draw(Rfloat(...))`, a float product |
| 0x17e050 | 0x17eeb0 | `CAi::LeadTargetG` | the lead point is no longer raised by 49 t^2; sqrt.s | the drop line deleted |
| 0x17e900 | 0x17f780 | `CAiEvent::Tick(float, void*)` | dT is summed in a new static (0x48d304 (release), in nextId's row), tested against itself (never less), handed on and cleared | the static sum |
| 0x17ea90 | 0x17f8f0 | `CAiEvent::Create` | an expiring event lasts at least 0.1 (0x48c7b0 (release)) | the clamp |
| 0x180670 | 0x1814c0 | `CAiStar::find_path` | an action of type 4 is kept to its direction like a door (type 1) in both tests; fptosi inline | the type tests |
| 0x1816d0 | 0x182500 | `CAiPlanner::fcost` | a step onto soil 13 (collision) costs 25 unless the stairs test ran; m_alt_quant | `else if (soil == 13) return 25` |
| 0x182660 | 0x183450 | `CBasicTravel::fcost` | the inlined base cost as above | source unchanged |
| 0x182090 | 0x182ed0 | `CStealthTravel::fcost` | cover is soil 2, 4, 5 or 12 without an action or link bit (was: any shadow or soil 2, 4, 5); a cover-to-cover step costs 1 - bias/2 of the base (was: 1 - (bias + shadow_bias[shadow])) | `stealth_cover`, `0.5f * bias`; shadow_bias 0x4390a0 gone |
| 0x1845a0 | 0x1853a0 | `CAiMap::GetCellRepelParams` | depth = the length of repel when a neighbour pushed, untouched otherwise (was: always 1); m_alt_quant | so |
| 0x184d50 | 0x185b50 | `CAiMap::TransformTo` | to the same map the location is copied (1) | so |
| 0x185280 | 0x186080 | `CAiMap::ResetCells` | each cell goes through the new `_reset_cell` (which also turns soil 13 back to 1) | so |
| 0x185bc0 | 0x186a30 | `CAiMap::_validate_cell` | the inlined `_reset_cell`: soil 13 back to 1 | calls `_reset_cell` |
| 0x185eb0 | 0x186c20 | `CAiMap::~CAiMap` | `_free` tagged 388 (368) | tag |
| 0x1860d0 | 0x186e40 | `CAiMap::CAiMap` | no `m_alt_quant = 1` | deleted |
| 0x186460 | 0x1871d0 | `CAiMap::GetSoilByName` | a loop over 14 soils through the new GetSoilName (12 "grass", 13 "collision"; the prototype's index 12 was "default" again, jump table 0x4491f0 gone) | so |
| 0x1865c0 | 0x187330 | `CAiMap::GetClosestDir(loc, pos)` | the inlined GetCellPos reads m_alt_quant | source unchanged |
| 0x1870a0 | 0x187d90 | `CAiMap::GetDirVec` | the diagonal is the new static 0.5 * sqrt(2) (0x460a28 (release)) for the literal 0.707 | `dir_diagonal` |
| 0x188270 | 0x188f60 | `CAiMap::read_cells` | `_malloc` tagged 598 (597) | tag |
| 0x1886a0 | 0x189390 | `CAiMap::Read` | m_alt_quant set before ValidateCells; the versions and the old formats (2-19) are unchanged | so |
| 0x193400 | 0x193930 | `CAiPath::AddSnakePoint` | a second argument (UpdateAiMapLoc passes a static 3): the cell met again at index 1..n of the trail cuts the newer points off (memmove, resize; m_length untouched) | `AddSnakePoint(loc, int lookback)` (name a guess) |
| 0x193c40 | 0x1940a0 | `CAiPath::UpdatePointFlags` | flag 4 by soil 2, 4, 5, 12 only (no shaded walkable cell) | so |
| 0x194220 | 0x194700 | `CAiPath::SmoothPathLeg` | an action of type 4 kept like type 1; a stealth path keeps no shaded cells | `smooth_point_ok` |
| 0x194920 | 0x194f80 | `_SmoothLineCallback` | m_alt_quant | so |
| 0x195ea0 | 0x196510 | `CAiPath::GetLength` | sqrt.s | compiler only |
| 0x197040 | 0x1976d0 | `CAiMaps::GetRegionTypeContainer` | a region on another map than the location's is passed over | so |
| 0x197640 | 0x197cb0 | `CAiMap::GetCellCenter` (inline in zai.h, no fence) | m_alt_quant through GetCellPos | source unchanged (comment) |
| 0x198990 | 0x199010 | `CAiMaps::UpdateActionTables` | the seven region lists reserve the set's region count; each action's own location takes the map id | so |
| 0x199040 | 0x199610 | `CAiMaps::GetLocationDelta` | across maps both ends are moved onto map 0 and measured there (was: a onto b's map); 10000 when a map is missing | so |
| 0x199c00 | 0x19a120 | `CAiMaps::ComputeLineVisibility` | a third (bool) argument passed on; across maps each end's line is walked to the other end's cell position (new CPnt3D overload) and both results dropped: 1 (was: TransformTo onto map 0 and measured) | so (ELF quirk kept, see risks) |
| 0x19a500 | 0x19a660 | `CAiMaps::GetAltitude(loc)` | m_alt_quant | `cell_altitude` |
| 0x19a6a0 | 0x19a820 | `CAiMap::GetBilinearAltitude` | m_alt_quant | so |
| 0x19bc70 | 0x19bc60 | `CAiMaps::GetCellCenter` | m_alt_quant | `cell_altitude` |
| 0x19c9b0 | 0x19c9b0 | `CAiMaps::GetLocation(const CPnt3D*, ...)` | soil 10 is skipped only once the first map's cell has m_mes; the half-unit match needs a walkable cell (`_close_enough` with a new static 0.5); on later floors a walkable cell replaces an unwalkable best within 0.5 + \|diff\|, any other within \|diff\|; m_alt_quant | so |
| 0x19db50 | 0x2bede0 | `reserve<CAiMapLoc>` (template, no fence) | MSL inlining | nothing |
| 0x19e1f0 | 0x19dea0 | `CAiMapLocVec::ComputeLength` (no fence) | sqrt.s | compiler only (mark above it) |
| 0x1a0700 | 0x1a0460 | `visCallback` | m_alt_quant (vis_altitude); sqrt.s | so |
| 0x1a2180 | 0x1a1f10 | `CAiVisMap::UpdateDynamicVisMap` | m_alt_quant | so |
| 0x1a2560 | 0x1a2300 | `CAiMap::CenterRegion` | registers, x - half width computed at the store | compiler only |
| 0x1a5fb0 | 0x1a56d0 | `CAiMap::CountMapVisDir` | a cell more than 15 units above the start cell ends the direction | so |
| 0x1a7510 | 0x1a6b00 | `CAiMap::WalkLine(loc, CPnt3D*)` | a NULL cell fails the walk; an end point off the bounds, grid or row ends it with the last answer, no callback (was: the previous cell stood); m_alt_quant | `walk_line` |
| 0x1a8090 | 0x1a7570 | `CAiMap::WalkLine(loc, loc)` | the same | `walk_line` |
| 0x1a8f20 | 0x1a8280 | `CAiMap::ComputeLineVisibility(loc, loc)` | a third (bool) argument: without it a line over a blocking cell gives 0; no shadow scaling (shadow_scale 0x4390f0 gone) | so |
| 0x1a8fe0 | 0x1a8360 | `_VisLineCallback` | a cell of soil 0, 8, 10 sets the record's blocked flag; cover only past 30 units, densities 0.3 / 0.5 / 0.98 (new statics), no shadows | so |
| 0x1a9190 | 0x1a84c0 | `_TravelLineCallback` | m_alt_quant | so |
| 0x1a9f10, 0x1aa2d0 | 0x1a9590, 0x1a9970 | `CAiMap::FindLookLoc`, `FindCoverLoc` | the inlined GetCellPos reads m_alt_quant; sqrt.s | source unchanged |
| 0x4817e0 | 0x46a2e0 | `__sinit_ai_map.cpp` (no fence) | also sets the new static 0x460a28 to 0.5 * sqrt(2) | the static's initialiser |

## New and removed functions

| release | function | name |
|---|---|---|
| 0x17d9a0 | `Rfloat::Rfloat(float min, float max)`: min, max - min (declared in zmath.h, defined in ai_main.cpp) | guess: sheet 2 row 261 |
| 0x185db0 | `CAiMap::_reset_cell`: action state 0 and type valid, soil 13 -> 1, not occupied | guess: row 18 |
| 0x1864e0 | `CAiMap::GetSoilName(unsigned char)`: 14-way switch | guess: row 19 |
| 0x187010 | `CAiMap::GetDirDot(DIR, DIR)`: 1, c, 0, -c, -1 by the difference | guess: row 20 |
| 0x192870 | `CAiPath::AddAvoidPoints(const CAiMapLoc&, const CPnt3D*, const CAiMapLoc&, int)`: a side step at the path's end (caller CAiSAvoid::SetAvoidGoal) | guess: row 23 (arguments guessed) |
| 0x192e80 | `CAiPath::point::point(const CAiMapLoc&)` (zai.h also gains `point() {}`) | guess: sheet 2 row 263 |
| 0x192f70 | `_avoid_walk_cb` (static): AddAvoidPoints' line callback | guess: sheet 2 row 264 |
| 0x193150 | `CAiPath::FindPoint(const CAiMapLoc&, unsigned int*) const` | guess: row 24 |
| 0x19b0c0 | `CAiMaps::GetAltitude(const CAiMapLoc&, float*)` | guess: sheet 2 row 262 |
| 0x1a8e90 | `CAiMap::ComputeLineVisibility(const CAiMapLoc&, const CPnt3D*, bool)` | guess: row 21 |
| 0x1a9a80 | `ai::_interp<CPnt3D>` (template declared in zseal.h's class ai; caller the new 0x1a53f0, CAiMaps::WalkLine: written in the follow-up pass, `stage4-followup-no-owner.md`) | guess: row 22 |

None of these addresses is in `approved-names.tsv`. The three new CAiState bases (rows 87-89)
are written in zai.h with marks although the map gives them to seal_ai.cpp.

Removed (fences stay with `removed` marks): `CAi::GetToRightXZ` 0x17ec40, `CAiPath::PassesThrough`
0x1937f0, `CAiMap::region::Contains` 0x19e020 (no fence: emitted from zai.h; a comment where it
stood), `CAiVisMap::RegisterDynamicVisMap` 0x1a2500, and the whole AI log: `CAiLog` ctor, dtor,
Create, Write (ai_log.cpp keeps only its fences; the class is gone from zai.h).

## Statics

| release | prototype | object | mark |
|---|---|---|---|
| 0x460a28 | - | `dir_diagonal` (guess), 0.5 * sqrt(2) | new, ai_map.cpp |
| 0x460aa0, 0x460aa8, 0x460ac0 | - | "grass", "collision", GetSoilName's jump table | new, at GetSoilName |
| - | 0x4491f0 | GetSoilByName's jump table @2412 | removed (named in GetSoilByName's mark) |
| 0x48d3d4..0x48d3f0 | 0x4757b4..0x4757c8 | `_VisLineCallback`'s densities (0.3, 0.5, 0.98; were 0.1, 0.22, 0.4) and guards, a new distance 30 | removed / new under the old fences |
| - | 0x4390f0, 0x4390a0 | `shadow_scale$821`, `shadow_bias` | removed |
| 0x48d378, 0x48d37c, 0x48c7e0, 0x48c7e4 | 0x474d4c | GetLocation's height tolerance 0.5 and guard, the zero literals of its tests (@1198 removed) | new / removed |
| 0x48d304 | - | CAiEvent::Tick's sum (inside nextId's row, size-only) | named in Tick's mark |
| 0x48c7b0 | - | Create's 0.1 (inside bit_count's row, size-only) | named in Create's mark |
| 0x48c810, 0x48c814 | - | the new ComputeLineVisibility's saturate limits | named in its mark |
| - | 0x4757d0, 0x449760, 0x49b2c0 | `CAiLog::m_log`, "ai_log.cpp", ai_log's line-tag data | removed |

`nosee_byte$1028` (exact, 0x48d394 (release)) keeps its fence at RegisterDynamicVisMap's place,
now at file scope, and UpdateDynamicVisMap reads it as both executables do. The other deviating
data rows are size-only (srcmarks).

## Touched outside the module

- `src/gamez/zMath/zmath.h` (zMath, checked): `Rfloat` gains `Rfloat() {}` and the declaration of
  the new `Rfloat(float min, float max)` (defined in ai_main.cpp). No mark.
- `src/gamez/zVehicle/veh_turret.cpp` (checked): `turret_sees` builds its draw with
  `Rfloat(0.0f, 1.0f)`; `stage4-zVehicle.md`'s zAI line marked done.
- `src/gamez/zSeal/zseal.h` (not worked): the declarations of GetAiLog, SetAiLogEnabled and
  PutAiLog deleted; `template <class T> static T &_interp(...)` added to class `ai`.
- `src/gamez/zSeal/seal_ai.cpp`: the bodies of GetAiLog, SetAiLogEnabled, PutAiLog deleted
  (fences left without marks: removed rows of zSeal); the AI log records in InitAiBrain,
  PreTick (`logFrameNum` now unused) and SetAiMode deleted; LadderClimbTick's PassesThrough
  test deleted (the release rewrote it).
- `src/gamez/zSeal/seal_aistate.cpp`: CAiState::Signal's log record deleted; CAiSAvoid::Tick
  computes GetToRightXZ's turn inline (prototype behaviour; the release rewrote the Tick). Done with zSeal (2026-12-10): seal_aistate.cpp:CAiSAvoid::Tick (rewritten).
- `src/gamez/zSeal/seal_unit.cpp`: HandleSupport and AllowCommand test the region with a
  file-local copy of the removed region::Contains (prototype behaviour). Done with zSeal (2026-12-10): seal_unit.cpp:CanExtractEscortee (0x2ea6e0).
- `src/gamez/zSeal/seal_control.cpp`: CSealCtrl::Initalize makes no vis map (as 0x293ac0
  (release)).
- `src/gamez/zSeal/seal_env.cpp`: `AddSnakePoint(loc, 3)` (the release passes a guarded static
  3, 0x48de34 (release)). Done with zSeal (2026-12-10): seal_env.cpp:UpdateAiMapLoc.
- `src/gamez/zSeal/seal_sensors.cpp`: `AiMaps.ComputeLineVisibility(..., true)` (as 0x2c0b34
  (release)). Done with zSeal (2026-12-10): seal_sensors.cpp (ComputeLineVisibility).

## Other modules must follow

- **gamez/zSeal**: Reset (zai.h's held body; 0x2e43f0 (release)) stores the same members by
  name; the nine states that differ in size above; the overrides the release tables add: CAiSAction OnNotify 0x2675c0,
  CanAccept 0x267650, CanCheckStuck 0x2676b0, GetStatus 0x267330, CanAttack 0x2676c0,
  CanPursue 0x2676d0, CanScan 0x2676e0, CanPushAiState 0x2676f0; CAiSBreach CanAccept 0x2ec870,
  CanPushAiState 0x2ec8b0; CAiSScript OnNotify 0x2ed130, CanPushAiState 0x2ed1b0; CAiSDeploy
  0x265e00, CAiSRestrained 0x2fd030, CAiSSurrender 0x2fdc90 CanPushAiState; CAiSGrenade's
  CanAttack removed (0x26c750; still declared in zai.h); the callers of the new virtuals
  (HandleEvent's CanAccept 0x2f1194 (release)). The removed GetAiLog, SetAiLogEnabled, PutAiLog,
  `aiLog*` statics and `logFrameNum$3101` need their marks (bodies already gone); the rewritten
  CAiSAvoid::Tick, LadderClimbTick and the new 0x2ea6e0 replace the compile-only copies above;
  UpdateAiMapLoc's static 3; the new callers of AddAvoidPoints (SetAvoidGoal), FindPoint
  (CAiSBreach::Tick), GetAltitude(loc, float*) (CAiSPathRecover::Tick), GetDirDot (0x2e6b70),
  CAiMaps::ComputeLineVisibility(..., false) (HandleEvent), Rfloat(min, max) (CAiSPursue::Tick);
  CZSealBody::PostComputeNextPosition now gets depth only when pushed.
- **gamez/zFTS**: ftsGetAltitudeApprox (`fts_main.cpp:126`) and the altitude in
  `fts_mission.cpp:2488` still compute the step from the bounding box: check whether their
  release code reads m_alt_quant (+0xb4).

## Behaviour risks for stage 5

- Cross-map line visibility is always 1 (the release walks both lines and drops the results).
- The stealth planner's cover no longer counts shadows; grass (12) is cover. Soil 13
  ("collision") costs 25 to step on and is turned back to default by ValidateCells/ResetCells;
  "grass" and "collision" are now parsed by GetSoilByName.
- GetLocation may now return a soil-10 cell when the first map's cell has no m_mes bit, and
  prefers walkable cells within half a unit.
- A cell more than 15 units above the start ends a direction of CountMapVisDir (ChooseLookDir);
  events last at least 0.1 s; lead shots aim without the drop; AI noise is the same in effect
  (a float product).
- The snake trail loses its loop when a seal walks back over one of its last three cells.
- GetCellRepelParams leaves depth unset when nothing pushes (the caller's own value stays).

## Corrected on the way, not release changes

- CAiState's `m_unk_18` and `m_unk_20` are f32 (both executables copy them with lwc1/swc1, and
  Signal saves the controller's speed in `m_unk_20`); the source had u32.

- CAiState's virtuals were declared in another order than both executables' tables (the
  prototype's 0x4721b0: OnSignal, Tick, GetStatus, CanPushAiState, CanSwitchAiState, CanAttack,
  CanScan, CanPursue, GetScriptResponse, destructor); the declaration now follows the tables.
- UpdateDynamicVisMap clears the marks with `nosee_byte` (both executables read the static there,
  0x1a2294 and 0x1a24f0 (release)); it wrote a literal 0.
