# Stage 2: the game module zAI (2026-12-14)

List `gamez/zAI`, unsplit (list a), made with
`python tools/release/compare.py --lane apache-proto --lists gamez/zAI --split 1` (sheet with
`--sheet gamez/zAI --list a`) at HEAD b1d42dab. The pairing is the lane's map
(`compare.py --lane apache-proto`, see `comparison-start.md`). Checked by `apache-proto-check-g11`
and, in a second pass, `apache-proto-check-g12`; neither wrote the tool. Rows of the list by class:

| module | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| zAI | 29 (6 flagged in the list) | 250 (180 `below-line` and 20 weak in the list) | 35 | 125 in the list | 147 | 513 uncertain, 15 sampled of 230 deviating |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g11/`
(several copied from the check-g6 and check-g8 folders):

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- for each pair, every paired caller's two call lists were aligned through the map with the pair
  masked, to see whether SOCOM 1's call falls on the same call place;
- the planner vtables were read slot by slot with RTTI names;
- the static initialisers' registrations were traced;
- template twins were told apart by the element sizes in their bodies and by their callees.

Ghidra was not needed.

The first pass settled 406 rows: all of ai_main, ai_events, ai_astar, ai_cell, ai_map, ai_mapio,
the static initialisers and the vismap code, most of ai_path, and parts of ai_maps, ai_mapdata and
ai_mapwalk. It left 96 rows. `apache-proto-check-g12` settled 95 of those in a
[second pass](#second-pass-apache-proto-check-g12). One row is left, 0x1d4510; it waits on a
correction to a first-pass row (see [Still unsure](#still-unsure)). 0x1bca60 (placement
`operator new`) was already settled by `apache-proto-check-g5`.

## What changed between SOCOM 1 and SOCOM 2

- **The visibility maps are gone.** All of SOCOM 1's ai_vismap code (0x1a0700-0x1a2b40,
  `CAiVisMap`, `TickVisMaps`, `UpdateVisibilityMap`, `CenterRegion`, `~CAiVisMapList`) and its
  static initialiser 0x481950 have no SOCOM 2 counterpart: `CAiEvent::Tick`, `CAiEvent::Close` and
  `~CSealCtrl` no longer call them. The SOCOM 2 functions at that place (0x1cf3c0-0x1d0b50) are
  ai_mapdata templates: `sort<name>` and its two helpers, `remove_copy_if<route>`, a route
  assignment and the link `erase`.
- **The old action formats are gone.** `ReadCellTableCvt` for the v15 and v18 action formats and
  all their vector code (about 25 SOCOM 1 functions, 0x189c70-0x192820) have no SOCOM 2
  counterpart; the region v4 conversion stays.
- **`CAiMap::Read` was split.** The 3720-byte SOCOM 1 `Read` is now 0x1bab30, which calls one of
  four per-version readers (0x1b9ec0, 0x1ba0f0, 0x1ba320, 0x1ba550), then `ValidateCells`,
  `ValidateRoutes` (0x1cd940) and `CreateGraph`. `read_cells` is 0x1ba740.
- **Planners renamed and a virtual added.** RTTI: `CRestrainedTravel`, `CStealthTravel` and
  `CBasicTravel` are `CRestrainedPlanner`, `CStealthPlanner` and `CBasicPlanner` in SOCOM 2. A new
  slot +0x0c (0x1b31c0, a CAiMapLoc compare) sits before `dist`; `reset` (slot +8) is now empty.
  The overridden `fcost` of the stealth and basic planners are 0x1b3c60 and 0x1b4060.
- **A* moved its node vectors to globals.** 0x1b3b10 reserves a node vector (0x561d90) and a
  CAiMapLoc vector (0x561db0); the ai_astar static initialiser registers their destructors.
  `GetNeighbor` (0x1b33a0) takes a new leading object.
- **Path post-processing reshaped.** `plan_complete`'s steps are out of line (0x1c5030: SmoothPath,
  UpdatePointFlags, UpdatePathWidth, PrintPath); `PostProcess` and `UpdateTurnAngles` are gone;
  `SmoothPath` takes a second argument; `CAiSFollow::Tick` absorbs `FollowTick` and calls
  `ExtendPath`.
- **Cell access through new helpers.** `dummy_cell`, `scanline::GetCell`'s pointer form and the
  `data`/`alloc` accessors are gone; SOCOM 2 calls small helpers instead (0x1b2df0, 0x1b2e30,
  0x1b3210, 0x1b3220, 0x1b3280, 0x1b32a0, 0x1b6cc0-0x1b6d20, 0x1b7540-0x1b7600, 0x1c8110,
  0x1c8200). `scanline::GetCell` is 0x1b3220 and now returns an index.
- **The newer library.** `compressed_pair` helpers, iterator constructors and `swap<unsigned>` are
  inlined; SOCOM 2 has out-of-line iterator `begin`/`end`/`!=`/`++`, per-type vector destructor
  wrappers (0x1b3a40, 0x1b8480, 0x1b8550) and clear forwarders (0x1b3ae0, 0x1cce10, 0x1ccda0);
  trivially destructible vectors clear by setting the size (0x1b9cf0-0x1b9d20, 0x1c2d30).
- **Noise and events.** `AddNoise` gained an (in, out, noise) form with the generator split out
  (0x1af300, 0x1af3b0); `CAiEvent::Close`'s body is 0x1b0510; 0x1b0810 is a float by event kind.

## The 0.70 line

The deviating and unsure pairs of the module (every pair of the module was cross-checked; the
bands count the tool's pairs as the scan saw them):

| band | pairs | confirmed | wrong | left |
|---|---|---|---|---|
| below 0.30 | 86 | 76 | 10 (0x1b1930 0.158, 0x1b6ce0 0.200, 0x1b6d00 0.286, 0x1bca00 0.244, 0x1c8200 0.240, 0x286d10 0.182, 0x329e70 0.250; second pass: 0x1c7df0 0.204, 0x1cd7d0 0.174, 0x1d7440 0.200) | 0 |
| 0.30 to 0.50 | 73 | 65 | 8 (0x1af3b0 0.473, 0x1b3210 0.333, 0x1ccec0 0.408; second pass: 0x1c7690 0.333, 0x1cb7d0 0.333, 0x1cd790 0.364, 0x1cd880 0.400, 0x1d6690 0.366) | 0 |
| 0.50 to 0.70 | 63 | 55 | 8 (0x1b3a40, 0x1b8480, 0x1b8550 at 0.553, 0x1b63c0 0.681, 0x1b9d20 0.500, 0x1c2d30 0.500; second pass: 0x1cd870 0.500, 0x1cec90 0.500) | 0 |
| 0.70 and above, sampled | 2 | 2 | 0 | 0 |
| 0.70 and above, all (cross-check) | 82 | 9 by hand, 58 agree by call places or calls | 6 (see below) | 9 without evidence |

Final figures after both passes; the second pass confirmed 22 pairs and found 11 wrong (its own
table is in [Second pass](#second-pass-apache-proto-check-g12)). Between 0.50 and 0.70 the first
pass's table had said 50 confirmed and 7 left, but its own block gives 49 and 8 (recounted with
the first pass's band script). Two corrections proposed in the second pass would make below 0.30
75 / 11 and at or above 0.70 7 wrong / 8 left.

Wrong pairs at or above 0.70:

- 0x1c9f20 / 0x199030, exact 1.000: one-instruction forwarders paired one place off. 0x1c9f20
  jumps to `ai::AbortPathPlan`; `CAiMaps::SmoothPath` is 0x1c9f10.
- 0x1b3af0 / 0x180650, exact 1.000: zeroing constructors; 0x1b3af0 is FreeTables' CAiMapLoc
  vector constructor (0x18a440).
- 0x1bb250 / 0x189910 and 0x1bb540 / 0x189bc0, 0.837: the `ReadCellTable` names and actions twins
  are swapped (element sizes 40 and 24 and their `resize` callees say so).
- 0x1b31c0 / 0x193890, 0.708: a planner virtual (no loop) paired with `find<CAiPath::point*>`.
- 0x1c7f20 / 0x196af0, exact 1.000 (second pass): one-word iterator copies; SOCOM 2's serves
  `SetRegionType` only, SOCOM 1's is the `list_deleter<const void*>` iterator constructor, inlined
  at all its places.

The 9 pairs above the line without evidence are one-instruction accessors and exact twins
(0x1b0b80, 0x1b3260, 0x1b90a0, 0x1b90c0) and four single-caller functions (0x1b7260, 0x1c6020,
0x1cb7f0, 0x1ceca0). The second pass found 0x1b3260 / 0x19e7e0 wrong (0x1b3260 indexes
scanlines) and proposes a correction for it. The `__vector_deleter` destructor run
0x1b91d0-0x1b9550 (all 0.808) was checked by element type and is not shifted; `GetRegion`
(0x1ce910, 3 of 3 callers) and `GetCellName` (0x1cf140) at 0.741 are right.

Low similarity is mostly the compiler change: 196 of the 222 pairs below the line are right. The
wrong ones are one-instruction or same-shaped library functions and code that changed its job
(`AbortPathPlan` paired with `SmoothPath`).

## Checked rows

Every settled row has its verdict and reason in [Settled pairs](#settled-pairs). Confirmed pairs
give the call places that agree ("k of m SOCOM 1 call places agree"), the paired calls both sides
share, or the vtable slot or registration. "Missed pair" marks a new or removed row that pairs
with another row. A wrong pair is written as a `new` line for its SOCOM 2 side, a `removed` line
or the line of the real pair.

The sampled deviating rows: 0x1af950, 0x1b0120, 0x1b1cf0, 0x1b62f0, 0x1b89b0, 0x1b8bd0, 0x1b94e0,
0x1bc0d0, 0x1bc140, 0x1c2420, 0x1c7f60, 0x1ca7a0, 12 confirmed. 0x1c6250 and 0x1ce830 were not
reached. 0x1cec90 / 0x19f130 is left as doubtful: both are `SetCellLink`'s only accessor call, but
SOCOM 1's returns a0+8 and SOCOM 2's returns a0. The second pass confirmed 0x1c6250 and 0x1ce830
and found 0x1cec90 / 0x19f130 wrong.

Rows marked by a plain evidence count ("k of m SOCOM 1 call places agree; n paired calls common")
were accepted by a strict rule: all call places agree, or at least two and half of them, or at
least three paired calls covering half of each side's calls. Rows below that rule were checked by
hand or left.

## Settled pairs

```text
0x1af010	0x17d400	ai::get_clock_direction: its only SOCOM 1 call place (CSealCtrlAi::EnemyCallout) agrees; fabsf in both	apache-proto-check-g11	2026-12-14
0x1af1e0	0x17d5e0	ai::quadratic: 2 of 5 SOCOM 1 call places agree; operations 0.91	apache-proto-check-g11	2026-12-14
0x1af2f0	0x17d6f0	ai::AddNoise(CPnt3D*, const PNT2D&): missed pair; at its SOCOM 1 call place in CSealCtrlAi::ComputeThrowFireParams; now forwards (p, p, n) to 0x1af300, whose generator 0x1af3b0 holds SOCOM 1's Rfloat-style noise code (same constants 1.0, 0.5, -1.0, 2^-31)	apache-proto-check-g11	2026-12-14
0x1af300	new	(in, out, noise) form of the Rfloat-style AddNoise: generator 0x1af3b0 into a temporary, then CPnt3D::Add; caller 0x1af2f0	apache-proto-check-g11	2026-12-14
0x1af3b0	new	Rfloat-style noise generator (Rfloat inlined: rand scaled by 2^-31, two components) split out of SOCOM 1's AddNoise(CPnt3D*, const PNT2D&); caller 0x1af300; the tool's pair with AddNoise(const CPnt3D*, CPnt3D*, const PNT2D&) is wrong (no Add, other generator)	apache-proto-check-g11	2026-12-14
0x1af350	new	two-argument wrapper (p, p, n) of 0x1af360; caller CSealCtrlAi::OnWeaponHit, at the place where SOCOM 1 called 0x17d6f0	apache-proto-check-g11	2026-12-14
0x1af360	0x17d9b0	ai::AddNoise(const CPnt3D*, CPnt3D*, const PNT2D&): missed pair; (in, out, noise): MakeNoise 0x1af550 into a temporary, then CPnt3D::Add; SOCOM 1's body is MakeNoise inline plus Add (0x1af550 against 0x17d9b0: operations 0.91); its SOCOM 1 caller CSealCtrlAi::Tick no longer calls it	apache-proto-check-g11	2026-12-14
removed	0x17d9a0	Rfloat::Rfloat: inlined (the noise generator 0x1af3b0 and the turret code inline it)	apache-proto-check-g11	2026-12-14
0x1af550	0x17dc20	ai::MakeNoise: six rand calls as before (operations 0.93); now reached through 0x1af360; SOCOM 1's caller CAiTarget::ModifyAimDir inlines its own noise	apache-proto-check-g11	2026-12-14
0x1af7d0	0x17deb0	CAi::AlignToPoint: its SOCOM 1 call place agrees; 7 of 7 paired calls common	apache-proto-check-g11	2026-12-14
0x1af950	0x17e050	CAi::LeadTargetG: sampled; its SOCOM 1 call place agrees; 6 of 6 paired calls common	apache-proto-check-g11	2026-12-14
removed	0x17e1f0	compressed_pair_imp second (CAiEventHandle list): inlined	apache-proto-check-g11	2026-12-14
0x1afaf0	0x17e200	CAiEventQ::Create: the only caller CSealCtrlAi::HandleEvent agrees on both sides; insert<CAiEventHandle> kept, the compressed_pair calls inlined	apache-proto-check-g11	2026-12-14
0x1afb80	0x17e300	CAiEvent::MakeMaskEx: 3 of 3 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1afd20	0x17e4b0	CAiEvent::CAiEvent: the same calls (CBits::Resize, memset) and constants (0xffff0001, the zero vector); its SOCOM 1 caller, the CSealCtrlAi constructor, now builds the member through the new 0x33da50	apache-proto-check-g11	2026-12-14
removed	0x17e5c0	CBits::~CBits: inlined (0x1b0510 frees with "zmath_bits.h" inline); CPickup::Close calls the general free 0x4fe630 at its place	apache-proto-check-g11	2026-12-14
removed	0x17e8e0	list_deleter<const void*> generic_iterator constructor: inlined by the newer library	apache-proto-check-g11	2026-12-14
removed	0x17e8f0	list_deleter<const void*>::begin: inlined by the newer library	apache-proto-check-g11	2026-12-14
0x1afe00	0x17e620	CAiEvent::GetNextEvent: 2 of 4 SOCOM 1 call places agree, the other 2 callers inlined it	apache-proto-check-g11	2026-12-14
0x1affb0	0x17e7e0	CAiEvent::GetFirstEvent: its only SOCOM 1 call place (CSealCtrlAi::EventTick) agrees; the list helpers inlined	apache-proto-check-g11	2026-12-14
0x1b0080	0x17e900	CAiEvent::Tick(float, void*): its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1b0120	0x17e9e0	CAiEvent::Release: sampled; its SOCOM 1 call place agrees; 3 of 4 paired calls common	apache-proto-check-g11	2026-12-14
0x1b01d0	0x17ea90	CAiEvent::Create(CAiEvent*): 5 SOCOM 1 call places agree (4 callers unpaired, 5 inlined it)	apache-proto-check-g11	2026-12-14
removed	0x17eb90	compressed_pair_imp second (CAiEvent list): inlined	apache-proto-check-g11	2026-12-14
0x1b02c0	0x17eba0	CAiEvent::Acquire: 6 SOCOM 1 call places agree; 5 of 6 paired calls common	apache-proto-check-g11	2026-12-14
removed	0x17eda0	CBits::GetWordCount: inlined into Acquire and HandleEvent	apache-proto-check-g11	2026-12-14
removed	0x17edd0	CAiEvent::~CAiEvent: inlined into Close's body 0x1b0510 (frees with "zmath_bits.h")	apache-proto-check-g11	2026-12-14
removed	0x17ee40	list_deleter<const void*>::end: inlined by the newer library	apache-proto-check-g11	2026-12-14
0x1b04a0	0x17ee50	CAiEvent::Close: both SOCOM 1 call places (CMission::Close, ReOpen_Unload2) agree; now stores 32 in a gp word and jumps to 0x1b0510, which holds the event-list walk; CAiVisMap::CloseAll is no longer called	apache-proto-check-g11	2026-12-14
0x1b0510	new	CAiEvent::Close's body put out of line: walks the event list, frees each event (~CAiEvent inline, "zmath_bits.h"), list erase and insert; only reached from 0x1b04a0	apache-proto-check-g11	2026-12-14
0x1b04b0	0x17f020	CAiEvent::Open: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b0690	0x17f0e0	CAiEvent::GetEventFromString: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1b0810	new	float by a 1-byte event kind (1, 3, other: three gp constants); callers CSealCtrlAi::PostSoundEvent, PlayAiSound, CAiSBreach::Tick, 0x4ee540 (an event radius lookup, guess)	apache-proto-check-g11	2026-12-14
0x1b08a0	0x17f1b0	CAiEvent::GetEventString: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1b09b0	0x17f2a0	remove_if<list<CAiEvent*>>: its only caller CAiEvent::Tick(float, void*) agrees on both sides; remove_copy_if at the end on both	apache-proto-check-g11	2026-12-14
0x1b0ab0	0x17f550	compressed_pair<number<unsigned,1>, ...> constructor (one-word copy): twins undecidable (0x17f8f0 has the same bytes); SOCOM 2 calls it from remove_if, SOCOM 1 from push_back, which is now out of line as 0x1b0ac0	apache-proto-check-g11	2026-12-14
0x1b0ac0	0x17f3c0	push_back (pointer list): missed pair; at its SOCOM 1 call place in remove_if<list<CAiEvent*>>; the newer library inserts at end() through 0x1b0b50 instead of building the node itself; SOCOM 1's other callers (CGraph::PopulateTree, BuildTree) now inline it	apache-proto-check-g11	2026-12-14
0x1b0b50	new	push_back's insert-at-end step (list insert 0x1b0e10 with end()); caller 0x1b0ac0	apache-proto-check-g11	2026-12-14
0x1b0b90	new	list iterator != (one-word compare); caller remove_if 0x1b09b0	apache-proto-check-g11	2026-12-14
0x1b0bb0	new	list iterator ++ (next link at +4); caller remove_if 0x1b09b0	apache-proto-check-g11	2026-12-14
0x1b0bd0	0x17f590	remove_if<binder2nd<equal_to<const void*>>>: 18 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b0fd0	0x17f780	list_deleter<CAiEventHandle>::insert: its only caller CAiEventQ::Create agrees; 4 of 4 paired calls common	apache-proto-check-g11	2026-12-14
removed	0x17f8d0	compressed_pair_imp first (CAiEventHandle list): inlined	apache-proto-check-g11	2026-12-14
removed	0x17f8e0	compressed_pair_imp second (CAiEventHandle list): inlined	apache-proto-check-g11	2026-12-14
removed	0x17f8f0	compressed_pair_imp constructor (CAiEventHandle list): inlined	apache-proto-check-g11	2026-12-14
0x1b10d0	0x17f900	remove_copy_if<list<CAiEvent*>>: its only caller remove_if agrees; CAiEvent::Tick(float) kept; the inline push_back is now 0x1b11c0	apache-proto-check-g11	2026-12-14
0x1b11c0	new	push_back at end() for remove_copy_if's output (end 0x1b1210, list insert); caller remove_copy_if 0x1b10d0	apache-proto-check-g11	2026-12-14
0x1b1210	new	list end() iterator (stores a1+4); callers 0x1b11c0, ~CGTree 0x1b13c0, list_imp init 0x37e350; the tool's pair with compressed_pair_imp first 0x1dc5a0 (returns a0) is wrong	apache-proto-check-g11	2026-12-14
removed	0x1dc5a0	compressed_pair_imp first (pointer-list allocator): inlined; the list init 0x37e350 calls end() 0x1b1210 at its place	apache-proto-check-g11	2026-12-14
0x1b1220	new	inner erase loop of the CAiEventCallback list (unlinks the range and deletes each node); caller erase 0x1b1320	apache-proto-check-g11	2026-12-14
0x1b1320	0x17fa50	list_deleter<CAiEventCallback>::erase: its only caller ~CAiEventCallbackList agrees on both sides; the loop is now in 0x1b1220	apache-proto-check-g11	2026-12-14
0x1b13a0	new	list end() iterator (stores a1+4); caller erase 0x1b1320	apache-proto-check-g11	2026-12-14
0x1b13b0	new	list begin() iterator (loads +8); caller erase 0x1b1320	apache-proto-check-g11	2026-12-14
0x1b1440	new	list begin() iterator (loads +8); callers ~CGTree 0x1b13c0, 0x245600, 0x3220e0	apache-proto-check-g11	2026-12-14
0x1b1450	new	pointer-list range erase shared by the newer library (unlink, delete nodes); callers ~list<CRipple*>, ~list<const char*>, do_assign, list_imp insert	apache-proto-check-g11	2026-12-14
removed	0x17fbc0	list_deleter<CAiEventCallback> iterator constructor: inlined	apache-proto-check-g11	2026-12-14
removed	0x17fbd0	list_deleter<CAiEventCallback> iterator constructor (second form): inlined	apache-proto-check-g11	2026-12-14
removed	0x17fbe0	list_deleter<CAiEventCallback>::tail: inlined	apache-proto-check-g11	2026-12-14
0x1b1500	0x17fb20	CAiEventCallbackList::~CAiEventCallbackList: its SOCOM 1 call place in the ai_events static initialiser agrees	apache-proto-check-g11	2026-12-14
0x1b1560	0x17fbf0	CAiEventList::~CAiEventList: 3 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b15c0	0x17fc90	ai::PathPlanImmediate: its SOCOM 1 call place agrees; 8 of 8 paired calls common	apache-proto-check-g11	2026-12-14
0x1b16f0	0x17fdb0	ai::TickPathPlanner: 1 of 2 SOCOM 1 call places agree; 8 of 8 paired calls common	apache-proto-check-g11	2026-12-14
0x1b1930	0x17ffe0	ai::AbortPathPlan: missed pair; 11 of its 12 SOCOM 1 callers call it (CAiPath::SetSnakeLength, Clear, ~CAiPath, CAiSRescued/CAiSGrenade/CAiSDeploy::Tick, SetRoute, ClearRoute, LadderClimbTick, InitAiBrain, CAiSFollow::OnSignal); the same calls (~CAiStar, delete, plan_complete, remove_if twice), operations 0.84; the tool's pair with CAiPath::SmoothPath is wrong	apache-proto-check-g11	2026-12-14
removed	0x180200	binder2nd<equal_to<const void*>> constructor: inlined (PathPlanExecute and PathPlanBegin keep all their other calls)	apache-proto-check-g11	2026-12-14
0x1b1a20	0x1800b0	ai::PathPlanExecute: 1 of 2 SOCOM 1 call places agree; 7 paired calls common	apache-proto-check-g11	2026-12-14
0x1b1b90	0x180220	ai::PathPlanAbort: 1 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b1c00	0x180280	ai::PathPlanBegin: 7 of 7 paired calls common	apache-proto-check-g11	2026-12-14
0x1b1cf0	0x180370	ai::FlushPlannerQueue: 3 of 3 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b1df0	0x180480	CAiPath::CreatePlanner: 2 of 2 SOCOM 1 call places agree; the node-vector constructor and reserve are no longer called (the node vectors are now globals, see 0x1b3b10)	apache-proto-check-g11	2026-12-14
0x1b1f60	new	setter: stores its argument at +4 and sets the byte at +8 to 1; caller 0x325f00 (outside zAI)	apache-proto-check-g11	2026-12-14
removed	0x181630	vector_deleter<CAiPath::point>::data (returns a0+8): inlined; no SOCOM 2 copy of that accessor in the module	apache-proto-check-g11	2026-12-14
0x1b1f70	0x180670	CAiStar::find_path: 2 of 2 SOCOM 1 call places agree; 10 paired calls common	apache-proto-check-g11	2026-12-14
0x1b2df0	new	cell-action predicate (action kind in the low 5 bits below 11, tested against the mask 0x701); 12 callers in the map and seal-AI code	apache-proto-check-g11	2026-12-14
0x1b2e30	new	cell lookup by CAiMapLoc (row table at +0x154, 12-byte scanlines; returns the cell or 0); about 40 callers in the map code, where SOCOM 1 used scanline::GetCell or dummy_cell inline	apache-proto-check-g11	2026-12-14
0x1b2f60	0x1816d0	CAiPlanner::fcost: the last slot of the CAiPlanner and CRestrainedTravel vtables (CRestrainedPlanner in SOCOM 2) on both sides	apache-proto-check-g11	2026-12-14
removed	0x181c40	vector_deleter<node>::data (returns a0+8): inlined	apache-proto-check-g11	2026-12-14
removed	0x181c30	vector_deleter<node>::alloc (returns a0): inlined; the tool's pair with 0x1b3210 is wrong (that one indexes an array)	apache-proto-check-g11	2026-12-14
0x1b3210	new	element address (base at +8 plus 4 * index); about 15 callers in the map code	apache-proto-check-g11	2026-12-14
0x1b3220	0x196fd0	CAiMap::scanline::GetCell: missed pair; the same range test on the two halfwords at +0 and +2 and base at +4 (operations 0.71); now returns an index and -1 instead of a pointer and dummy_cell; the tool's pair 0x1c8200 is another function	apache-proto-check-g11	2026-12-14
0x1b3280	new	map index check (0 <= index < the count at +0xd8); called with 0x1b3220 by the map code	apache-proto-check-g11	2026-12-14
0x1b32a0	new	cell-exists test for a CAiMapLoc (row and column ranges, row table at +0x154); called with 0x1b3220 by the map code	apache-proto-check-g11	2026-12-14
0x1b3390	0x182080	CAiPlanner::reset: the first slot (+8) of all four planner vtables on both sides; the body is now empty (it cleared the byte at +4); guess by slot	apache-proto-check-g11	2026-12-14
0x1b31c0	new	planner virtual at slot +0x0c of all four SOCOM 2 planner vtables (a new slot before dist): compares the packed fields of two CAiMapLoc arguments; the tool's pair with find<CAiPath::point*, CAiMapLoc> (0.708) is wrong: no loop	apache-proto-check-g11	2026-12-14
removed	0x193890	find<CAiPath::point*, CAiMapLoc>: inlined; SOCOM 2's SmoothPath helper 0x1c60c0 calls remove_copy and erase but no find	apache-proto-check-g11	2026-12-14
0x1b33a0	0x1819f0	CAiMap::GetNeighbor: missed pair; at its find_path call place; the same direction tables (dx, dy at table + dir * 8) and range checks against +0x18 and +0x1c, operations 0.48; now takes a leading object whose +4 holds the map	apache-proto-check-g11	2026-12-14
0x1b3580	0x1819a0	CAiPlanner::is_traversable: the same vtable slot (CAiPlanner, CStealth, CBasic) on both sides	apache-proto-check-g11	2026-12-14
0x1b35c0	new	cell walk helper of find_path (uses 0x1b32a0, 0x1b3280, 0x1b3220, 0x1b3210); caller find_path only	apache-proto-check-g11	2026-12-14
0x1b3780	0x181cc0	CAiStar::~CAiStar: 6 of 7 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b3b10	new	reserves the global node vector at 0x561d90 (1024) and the CAiMapLoc vector at 0x561db0 (24576); caller 0x243a50	apache-proto-check-g11	2026-12-14
0x1b3b50	0x181f70	CRestrainedTravel::is_traversable: the same vtable slot (CRestrainedTravel, CRestrainedPlanner in SOCOM 2)	apache-proto-check-g11	2026-12-14
0x1b3c60	0x182090	CStealthTravel::fcost: missed pair; the last slot of the CStealthTravel vtable, whose class is CStealthPlanner in SOCOM 2 (RTTI names); operations 0.44	apache-proto-check-g11	2026-12-14
0x1b3fe0	new	float cost term of the stealth and basic fcost (scaled by +0xe8 and +4 of the planner); callers 0x1b3c60, 0x1b4060	apache-proto-check-g11	2026-12-14
0x1b4040	new	cell-action compare (low 5 bits equal); callers 0x1b3c60, 0x1b4060	apache-proto-check-g11	2026-12-14
0x1b4060	0x182660	CBasicTravel::fcost: missed pair; the last slot of the CBasicTravel vtable, whose class is CBasicPlanner in SOCOM 2 (RTTI names)	apache-proto-check-g11	2026-12-14
0x1b4310	new	clears the word at +4; caller ~CAiStar only; not in any vtable, so the tool's pair with CAiPlanner::reset is wrong	apache-proto-check-g11	2026-12-14
0x1b4320	0x182b60	push_heap<node*>: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b44d0	0x182cf0	pop_heap<node*>: its only caller find_path agrees on both sides; calls __insert_heap_down on both	apache-proto-check-g11	2026-12-14
0x1b4720	0x18a910	vector_imp<CAiMapLoc>::insert: 11 of 12 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b4e10	0x19db50	vector_imp<CAiMapLoc>::reserve: 3 of 4 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
removed	0x1837b0	compressed_pair_imp swap (CAiPath::point allocator): inlined	apache-proto-check-g11	2026-12-14
0x1b5000	0x182e70	vector_imp<CAiPath::point>::insert: 2 of 9 SOCOM 1 call places agree; 5 paired calls common	apache-proto-check-g11	2026-12-14
removed	0x183f10	compressed_pair_imp swap (node allocator): inlined	apache-proto-check-g11	2026-12-14
0x1b5900	0x1837d0	vector_imp<node>::insert: 2 of 3 SOCOM 1 call places agree; 6 paired calls common	apache-proto-check-g11	2026-12-14
removed	0x184190	vector_deleter<node>::clear: inlined	apache-proto-check-g11	2026-12-14
0x1b6060	0x183f30	vector_imp<node>::reserve: 6 of 6 paired calls common; now called by 0x1b3b10 for the global node vector instead of CreatePlanner	apache-proto-check-g11	2026-12-14
0x1b6260	0x188150	vector_deleter<CAiMapLoc>::clear: 7 of 11 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b62e0	0x182b10	vector_deleter<CAiPath::point>::clear: 5 of 5 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b62f0	0x1841e0	__insert_heap_down<node*>: its only caller pop_heap agrees on both sides	apache-proto-check-g11	2026-12-14
0x1b63c0	0x1842b0	vector_deleter<CAiPath::point>::~vector_deleter: 2 of 2 SOCOM 1 call places agree (vector_imp<CAiPath::point>::insert, ~CAiPath); the tool's pair with ~vector_imp<CAiMapLoc> is wrong (the SOCOM 2 copy at that type's places is 0x1b6270)	apache-proto-check-g11	2026-12-14
removed	0x18a3e0	vector_imp<CAiMapLoc>::~vector_imp: merged; its three SOCOM 1 call places (resize<line>, resize<route>, ~CAiPath) call 0x1b6270 in SOCOM 2	apache-proto-check-g11	2026-12-14
0x1b6430	0x184360	ai::CAiPathQueue::~CAiPathQueue: registered by the ai_astar static initialiser on both sides	apache-proto-check-g11	2026-12-14
0x1b6510	0x184120	vector_deleter<node>::~vector_deleter: registered by the ai_astar static initialiser for the global node vector at 0x561d90 (SOCOM 1: called from ~CAiStar); operations 0.79; guess between same-byte copies	apache-proto-check-g11	2026-12-14
0x1b6490	new	vector destructor (same bytes as 0x1b6510) registered by the ai_astar static initialiser for the global CAiMapLoc vector at 0x561db0	apache-proto-check-g11	2026-12-14
0x31f940	0x181640	CAiMapLoc::CAiMapLoc(const CAiMapLoc&): same bytes; the only SOCOM 2 copy, emitted next to CSealUnit::IssueCommand (its only caller), so its owner is that unit, not ai_astar	apache-proto-check-g11	2026-12-14
0x329e70	new	forwards (this+1036, this, a1, a2) to 0x32bae0; callers in CSealCtrlAi code (0x298a60, 0x2a1800, 0x2cb150, 0x305d90, 0x33e580): another module; the tool's pair with an identity accessor is wrong	apache-proto-check-g11	2026-12-14
removed	0x180360	compressed_pair_imp second (identity accessor at the start of CAiMaps functions): inlined, no call at those places in SOCOM 2	apache-proto-check-g11	2026-12-14
0x1b6ce0	new	identity accessor (returns a0); callers in the map code; the tool's pair with PNT3D::operator= (copies three floats) is wrong	apache-proto-check-g11	2026-12-14
removed	0x17edb0	PNT3D::operator=: inlined (none of its SOCOM 1 callers' partners call a copy)	apache-proto-check-g11	2026-12-14
0x1b6d00	new	bit-7 flag test on the first byte of a cell (bool); called where SOCOM 1 called dummy_cell; the tool's pair with CAiMap::dummy_cell (returns a gp address) is wrong	apache-proto-check-g11	2026-12-14
removed	0x1871a0	CAiMap::dummy_cell: inlined or gone; no SOCOM 2 function returns a gp address in its place (one such accessor exists, in the UI code)	apache-proto-check-g11	2026-12-14
0x1c4e70	0x194ad0	CAiPath::SmoothPath: missed pair; 3 of 3 SOCOM 1 call places agree (plan_complete through 0x1c5030, ExtendPath 0x1c9a40, CAiMaps::SmoothPath 0x1c9f10); calls SmoothPathLeg and the remove_copy/erase step 0x1c60c0; operations 0.57; now takes a second argument	apache-proto-check-g11	2026-12-14
0x1c9a40	0x198c50	CAiMaps::ExtendPath: missed pair; its SOCOM 1 caller FollowTick is folded into CAiSFollow::Tick, which calls it; the same calls (CanTravelLine, AppendPathLoc, IncrementPathId, PointInPath, SmoothPath), operations 0.53	apache-proto-check-g11	2026-12-14
0x1c9f10	0x199030	CAiMaps::SmoothPath(CAiPath&): one-instruction forwarder to SmoothPath (now with a1 = 0); caller CAiSFollow::Tick (SOCOM 1: FollowTick, folded into it)	apache-proto-check-g11	2026-12-14
0x1c9f20	new	one-instruction forwarder to ai::AbortPathPlan (0x1b1930); caller 0x326150; the tool's exact pair with CAiMaps::SmoothPath is wrong (one place off)	apache-proto-check-g11	2026-12-14
0x1c5030	new	plan_complete's finishing steps out of line: SmoothPath 0x1c4e70, UpdatePointFlags 0x1c40d0, UpdatePathWidth 0x1c3ef0, PrintPath; caller plan_complete only	apache-proto-check-g11	2026-12-14
removed	0x194bb0	CAiPath::PostProcess: its two call places in plan_legcomplete now call plan_complete	apache-proto-check-g11	2026-12-14
0x1c3ef0	0x193a40	CAiPath::UpdatePathWidth: missed pair; calls GetLocationWidth as before, operations 0.72; called from 0x1c5030 (plan_complete's steps)	apache-proto-check-g11	2026-12-14
0x1c40d0	0x193c40	CAiPath::UpdatePointFlags: missed pair; called from 0x1c5030 in plan_complete's order; the cell reads now use 0x1b32a0, 0x1b3280, 0x1b3220, 0x1b3210 instead of data and dummy_cell; operations 0.56	apache-proto-check-g11	2026-12-14
removed	0x193f90	CAiPath::UpdateTurnAngles: gone; no SOCOM 2 zAI function calls acosf	apache-proto-check-g11	2026-12-14
0x1c8200	new	CAiMaps map lookup by the 6-bit map index of a CAiMapLoc (walks the map list); called where SOCOM 1 inlined the map step before scanline::GetCell; the tool's pair with scanline::GetCell is wrong	apache-proto-check-g11	2026-12-14
0x1c8110	new	cell lookup by CAiMapLoc through 0x1b32a0, 0x1b3280, 0x1b3220 and 0x1b3210; called next to 0x1c8200 at SOCOM 1's scanline::GetCell places	apache-proto-check-g11	2026-12-14
removed	0x18afe0	compressed_pair_imp swap (CAiMapLoc allocator): inlined	apache-proto-check-g11	2026-12-14
0x1b3af0	0x18a440	vector_deleter<CAiMapLoc> constructor: same bytes, at its SOCOM 1 call place in CAiMaps::FreeTables (CAiMapLoc table step); the tool's pair with the node-vector constructor 0x180650 is wrong (CreatePlanner no longer builds node vectors)	apache-proto-check-g11	2026-12-14
removed	0x180650	vector_deleter<node> constructor: inlined; its only SOCOM 1 caller CreatePlanner no longer constructs node vectors	apache-proto-check-g11	2026-12-14
0x1b3ae0	new	forwarder to vector_deleter<CAiMapLoc>::clear 0x1b6260 (the outer vector clear); caller CAiMaps::FreeTables, at the clear step	apache-proto-check-g11	2026-12-14
0x1b3aa0	0x19d7a0	swap<CAiMapLoc>: the three-word swap at its SOCOM 1 place in FreeTables (CAiMapLoc table step); swap<unsigned> inlined	apache-proto-check-g11	2026-12-14
0x1b3a40	new	destructor wrapper of vector_deleter<CAiMapLoc> (destroy, then delete by flag); caller FreeTables after the swap; the tool's pair with swap<CAiMapLoc> is wrong (no swap in the body)	apache-proto-check-g11	2026-12-14
0x1b6730	0x184400	CAiCell::CAiCell: its only SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1b6590	new	cell initialiser (404 bytes); callers CAiCell::CAiCell and 0x1b6e40	apache-proto-check-g11	2026-12-14
0x1b6760	0x1845a0	CAiMap::GetCellRepelParams: its SOCOM 1 call place agrees; 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1b6cc0	new	forwarder to CPnt3D::Add with the first argument as output (in-place add); callers in the map code	apache-proto-check-g11	2026-12-14
0x1b6cd0	new	forwarder to CPnt3D::Scale with the point as output (in-place scale); callers in the map code	apache-proto-check-g11	2026-12-14
0x1b6cf0	new	accessor: low 4 bits of the byte at +8; callers in the map code	apache-proto-check-g11	2026-12-14
0x1b6d20	new	float from a packed CAiMapLoc field (112 bytes); callers in the map code	apache-proto-check-g11	2026-12-14
0x1b6d90	0x184cb0	CAiMaps::GetCellRepelParams: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1b6e40	new	allocation helper (144 bytes); caller 0x1d7da0, the cell-array allocator of the map readers	apache-proto-check-g11	2026-12-14
0x1b6ed0	0x184d50	CAiMap::TransformTo: its call place in CAiMaps::GetLocationDelta agrees (the other SOCOM 1 caller GetBoundary is gone); GetDirVec kept, Scale and Add now through 0x1b6cd0 and 0x1b6cc0	apache-proto-check-g11	2026-12-14
0x1b72f0	0x185280	CAiMap::ResetCells: 5 paired calls common	apache-proto-check-g11	2026-12-14
0x1b7540	new	accessor (halfword at +4); callers ResetCells, ValidateCells, 0x1d3e70, FloodFill	apache-proto-check-g11	2026-12-14
0x1b7550	new	element address (12-byte elements, base at +8); same four callers	apache-proto-check-g11	2026-12-14
0x1b7570	new	checked index into the table at +0xdc (count at +0xd8); same four callers	apache-proto-check-g11	2026-12-14
0x1b75d0	new	accessor (word at +4); same four callers	apache-proto-check-g11	2026-12-14
0x1b75e0	new	accessor (halfword at +6); same four callers	apache-proto-check-g11	2026-12-14
0x1b75f0	new	identity accessor (returns a0); same four callers	apache-proto-check-g11	2026-12-14
0x1b7600	new	builds a packed CAiMapLoc (188 bytes); same four callers	apache-proto-check-g11	2026-12-14
0x1b76c0	0x1855c0	CAiMap::ValidateCells: its SOCOM 1 call place agrees (Read, after the table reads); 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1b8000	new	set or test of flag bit 2 in the word at +0x58; callers SetCellLink, 0x1d7be0	apache-proto-check-g11	2026-12-14
0x1b82a0	0x1860d0	CAiMap::CAiMap: missed pair; at its SOCOM 1 call place in CAiMaps::ReadMapSet (right after operator new, before Read); the nine vector constructors are inlined (zeroed word triples from +0xd4); now takes a second argument	apache-proto-check-g11	2026-12-14
removed	0x1862d0	vector_deleter<CAiMap::scanline> constructor: inlined into CAiMap::CAiMap	apache-proto-check-g11	2026-12-14
removed	0x1862f0	vector_deleter<CAiMap::route> constructor: inlined into CAiMap::CAiMap	apache-proto-check-g11	2026-12-14
removed	0x186310	vector_deleter<CAiMap::reader> constructor: inlined into CAiMap::CAiMap	apache-proto-check-g11	2026-12-14
removed	0x186330	vector_deleter<CAiMap::line> constructor: inlined into CAiMap::CAiMap	apache-proto-check-g11	2026-12-14
0x1cce20	0x186350	vector_deleter<CAiMap::spore> constructor: same bytes, at its SOCOM 1 call place in FreeTables (spore step); inlined in the CAiMap constructor	apache-proto-check-g11	2026-12-14
removed	0x186370	vector_deleter<CAiMap::region> constructor: inlined into CAiMap::CAiMap	apache-proto-check-g11	2026-12-14
removed	0x186390	vector_deleter<CAiMap::link> constructor: inlined into CAiMap::CAiMap	apache-proto-check-g11	2026-12-14
removed	0x1863b0	vector_deleter<CAiMap::action> constructor: inlined into CAiMap::CAiMap	apache-proto-check-g11	2026-12-14
0x1ccdb0	0x186440	vector_deleter<CAiMap::name> constructor: same bytes, at its SOCOM 1 call place in FreeTables (name step)	apache-proto-check-g11	2026-12-14
0x1b8040	0x185eb0	CAiMap::~CAiMap: 12 paired calls common	apache-proto-check-g11	2026-12-14
0x1b8480	new	destructor wrapper of vector_deleter<CAiMap::spore> (destroy, then delete by flag); caller FreeTables after the swap; the tool's pair with swap<spore> is wrong	apache-proto-check-g11	2026-12-14
0x1ccdd0	0x19d860	swap<CAiMap::spore>: the three-word swap at its SOCOM 1 place in FreeTables (spore step); swap<unsigned> inlined	apache-proto-check-g11	2026-12-14
0x1cce10	new	forwarder to vector_deleter<CAiMap::spore>::clear 0x1b9d30; caller FreeTables, at the clear step	apache-proto-check-g11	2026-12-14
0x1b84e0	0x1863d0	CAiMap::names::~names: calls ~vector_deleter<name> 0x1b91d0 (whose other callers are name-vector functions); 1 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b8550	new	destructor wrapper of vector_deleter<CAiMap::name> (destroy, then delete by flag); caller FreeTables after the swap; the tool's pair with swap<name> is wrong	apache-proto-check-g11	2026-12-14
0x1ccd60	0x19d800	swap<CAiMap::name>: the three-word swap at its SOCOM 1 place in FreeTables (name step); swap<unsigned> inlined	apache-proto-check-g11	2026-12-14
0x1ccda0	new	forwarder to vector_deleter<CAiMap::name>::clear 0x1b9cf0; caller FreeTables, at the clear step	apache-proto-check-g11	2026-12-14
0x1ccc70	0x19d6a0	CAiMaps::FreeTables: the same per-table steps in the same order (spore, name, CAiMapLoc: construct, clear, swap, destroy) and CGraph::Destroy last; now reached through 0x1cce40 from Close	apache-proto-check-g11	2026-12-14
0x1cce40	new	CAiMaps::Close's body out of line: erases the map list, ~CAiMap, FreeTables; caller Close only	apache-proto-check-g11	2026-12-14
0x1b85b0	0x186460	CAiMap::GetSoilByName: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1b8630	0x1864e0	CAiMap::GetSoilName: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
removed	0x186900	GetClosestDir(unsigned, unsigned, const CPnt3D*): static helper inlined into both GetClosestDir callers	apache-proto-check-g11	2026-12-14
0x1b8750	0x1865c0	CAiMap::GetClosestDir(const CAiMapLoc&, const CPnt3D*): its SOCOM 1 call place agrees; 4 paired calls common	apache-proto-check-g11	2026-12-14
0x1b8930	0x186a10	CAiMap::GetClosestDir(const CAiMapLoc&, const CAiMapLoc&): 2 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b89b0	0x186b10	CAiMap::GetClosestDir(const CPnt3D*): 3 of 5 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g11	2026-12-14
0x1b8bd0	0x186d30	CAiMap::GetDirByName: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1b8ed0	0x187010	CAiMap::GetDirDot: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1b9130	0x187240	vector_imp<CAiMap::scanline>::resize: 1 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1b94e0	0x1875e0	vector_deleter<CAiMap::scanline>::~vector_deleter: the destructor run 0x1b91d0-0x1b9550 checked by element type (each SOCOM 2 copy is called by its own type's insert, swap or container destructor): no shift; its only caller ~CAiMap agrees	apache-proto-check-g11	2026-12-14
0x1b95c0	0x1876c0	vector_imp<CAiMap::scanline>::erase: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1b97e0	0x1877d0	vector_imp<CAiMap::scanline>::insert: its SOCOM 1 call place agrees; 6 paired calls common	apache-proto-check-g11	2026-12-14
removed	0x187d00	compressed_pair_imp first (scanline allocator, identity): inlined	apache-proto-check-g11	2026-12-14
removed	0x187d10	compressed_pair_imp swap (scanline allocator): inlined	apache-proto-check-g11	2026-12-14
0x1b9cf0	0x187d30	vector_deleter<CAiMap::name>::clear: called by ~vector_deleter<name> 0x1b91d0 and the FreeTables forwarder, as SOCOM 1's clear<name>; the element loop is gone (size set to 0)	apache-proto-check-g11	2026-12-14
0x1b9d00	0x187d80	vector_deleter<CAiMap::action>::clear: called by ~vector_deleter<action> 0x1b9240, as SOCOM 1's	apache-proto-check-g11	2026-12-14
0x1b9d10	0x187dd0	vector_deleter<CAiMap::link>::clear: called by ~vector_deleter<link> 0x1b92b0, as SOCOM 1's	apache-proto-check-g11	2026-12-14
0x1b9d20	0x187e20	vector_deleter<CAiMap::region>::clear: called by ~vector_deleter<region> 0x1b9320, as SOCOM 1's; the tool's pair with compressed_pair first (identity, called by insert<scanline>) is wrong	apache-proto-check-g11	2026-12-14
0x1b9d30	0x187e70	vector_deleter<CAiMap::spore>::clear: called by ~vector_deleter<spore> and the FreeTables forwarder, as SOCOM 1's	apache-proto-check-g11	2026-12-14
0x1b9d40	0x187ec0	vector_deleter<CAiMap::line>::clear: its SOCOM 1 call place agrees (~vector_deleter<line>)	apache-proto-check-g11	2026-12-14
0x1b9dd0	0x187fa0	vector_deleter<CAiMap::reader>::clear: its SOCOM 1 call place agrees (~vector_deleter<reader>)	apache-proto-check-g11	2026-12-14
0x1b9de0	0x187ff0	vector_deleter<CAiMap::scanline>::clear: its SOCOM 1 call place agrees (~vector_deleter<scanline>)	apache-proto-check-g11	2026-12-14
0x1b9df0	0x188040	vector_deleter<CAiMap::route>::clear: its SOCOM 1 call place agrees (~vector_deleter<route>)	apache-proto-check-g11	2026-12-14
0x1bab30	0x1886a0	CAiMap::Read: missed pair; at its SOCOM 1 call place in ReadMapSet (right after the constructor); ends with ValidateCells and CreateGraph as before; the per-version cases are now the four functions 0x1b9ec0, 0x1ba0f0, 0x1ba320, 0x1ba550	apache-proto-check-g11	2026-12-14
0x1b9ec0	new	map reader for one file version (read_cells 0x1ba740, read_scanlines, the cell tables, lines, readers, routes, AllocEx, CGraph::Create); split out of CAiMap::Read	apache-proto-check-g11	2026-12-14
0x1ba0f0	new	map reader for another file version (same calls as 0x1b9ec0); split out of CAiMap::Read	apache-proto-check-g11	2026-12-14
0x1ba320	new	map reader for an older file version (regions through ReadCellTableCvt<regions, region_v4>); split out of CAiMap::Read	apache-proto-check-g11	2026-12-14
0x1ba550	new	map reader for the oldest kept file version (no graph); split out of CAiMap::Read	apache-proto-check-g11	2026-12-14
0x1ba650	0x1881a0	CAiMap::read_scanlines: called by the version readers split out of Read, as SOCOM 1's Read called it; 1 of 1 paired call common	apache-proto-check-g11	2026-12-14
0x1ba740	0x188270	CAiMap::read_cells: missed pair; called by all four version readers, as SOCOM 1's Read called it in every version case; operations 0.56; allocates through 0x1d7da0 instead of _malloc	apache-proto-check-g11	2026-12-14
0x1bac80	new	version-reader helper (calls 0x1cd910, 0x1cd8a0); callers 0x1b9ec0, 0x1ba0f0, 0x1ba320	apache-proto-check-g11	2026-12-14
0x1bace0	new	version-reader helper (calls CAiMap::GetRegion); callers 0x1b9ec0, 0x1ba0f0, 0x1ba320	apache-proto-check-g11	2026-12-14
0x1badc0	0x189530	CAiMap::read_readers: 6 of 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1bb0f0	0x1897d0	ReadCellTable<CAiMapLocVec, CAiMapLoc>: callers read_routes and read_lines on both sides; calls resize<CAiMapLoc> on both	apache-proto-check-g11	2026-12-14
0x1bb250	0x189bc0	ReadCellTable<actions, action>: the tool swapped the names and actions twins (0.837); this one calls resize<action> 0x1bbf60 and sizes 40-byte elements like SOCOM 1's actions table; with the swap fixed the version readers call names, actions, links, regions, spores in SOCOM 1's order	apache-proto-check-g11	2026-12-14
0x1bb540	0x189910	ReadCellTable<names, name>: swapped twin (see 0x1bb250); calls resize<name> 0x1bbec0 and sizes 24-byte elements like SOCOM 1's names table	apache-proto-check-g11	2026-12-14
removed	0x189c70	ReadCellTableCvt<actions, action, actions_v15, action_v15>: gone; no SOCOM 2 version reader converts the v15 action format	apache-proto-check-g11	2026-12-14
removed	0x189e80	vector_deleter<action_v15> constructor: gone with the v15 action reader	apache-proto-check-g11	2026-12-14
0x1bb600	0x189ea0	ReadCellTableCvt<regions, region, regions_v4, region_v4>: called by the two older version readers (as by SOCOM 1's older Read cases); 2 paired calls common	apache-proto-check-g11	2026-12-14
removed	0x18a010	vector_deleter<region_v4> constructor: inlined into ReadCellTableCvt<regions>	apache-proto-check-g11	2026-12-14
removed	0x18a030	ReadCellTableCvt<actions, action, actions_v18, action_v18>: gone; no SOCOM 2 version reader converts the v18 action format	apache-proto-check-g11	2026-12-14
removed	0x18a220	vector_deleter<action_v18> constructor: gone with the v18 action reader	apache-proto-check-g11	2026-12-14
0x1bb900	0x18a240	vector_imp<CAiMap::line>::resize: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1bbac0	0x18a460	vector_imp<CAiMap::route>::resize: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1bbbe0	0x187f40	vector<CAiMapLoc>::~vector: 1 of 4 SOCOM 1 call places agree (erase<route>); calls ~vector_deleter<CAiMapLoc> and delete as before	apache-proto-check-g11	2026-12-14
0x1bbf60	0x18a630	vector_imp<CAiMap::action>::resize: missed pair; called by ReadCellTable<actions> 0x1bb250 as in SOCOM 1; calls the action erase 0x1bef10 and insert 0x1bf2e0; operations 0.68	apache-proto-check-g11	2026-12-14
0x1bef10	0x18b090	vector_imp<CAiMap::action>::erase: missed pair; called by resize<action> 0x1bbf60; 40-byte elements (divides by 40); operations 0.41	apache-proto-check-g11	2026-12-14
0x1bf2e0	0x18b1d0	vector_imp<CAiMap::action>::insert: missed pair; called by resize<action> 0x1bbf60; calls ~vector_deleter<action>; operations 0.47; the action copy constructor is inlined into it	apache-proto-check-g11	2026-12-14
removed	0x18b680	compressed_pair_imp swap (action allocator): inlined	apache-proto-check-g11	2026-12-14
removed	0x18b6a0	CAiMap::action copy constructor: inlined into insert<action> 0x1bf2e0	apache-proto-check-g11	2026-12-14
0x1bbc80	0x18a590	vector_imp<CAiMap::reader>::resize: its SOCOM 1 call place agrees; 3 of 3 paired calls common	apache-proto-check-g11	2026-12-14
0x1bbd30	0x18a7d0	vector_imp<CAiMapLoc>::resize: 1 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1bbda0	0x18a840	vector_imp<CAiMapLoc>::erase: 1 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1bbec0	0x18b000	vector_imp<CAiMap::name>::resize: its only caller is ReadCellTable<names> on both sides (after the twin swap is fixed); 2 of 2 paired calls common	apache-proto-check-g11	2026-12-14
0x1bc0d0	0x18b820	vector_imp<CAiMap::link>::resize: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1bc140	0x18b890	vector_imp<CAiMap::region>::resize: 1 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1bc290	0x18b9e0	vector_imp<CAiMap::spore>::resize: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
removed	0x18bc00	vector<CAiMapLoc>::operator=: inlined; SOCOM 2's line and route erase/insert call do_assign 0x1bdf10 directly	apache-proto-check-g11	2026-12-14
0x1bc390	0x18bad0	vector_imp<CAiMap::line>::erase: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1bc520	new	identity accessor; caller erase<line> 0x1bc390	apache-proto-check-g11	2026-12-14
0x1bc530	new	identity accessor; caller erase<line> 0x1bc390	apache-proto-check-g11	2026-12-14
removed	0x18c080	compressed_pair_imp swap (line allocator): inlined	apache-proto-check-g11	2026-12-14
0x1bc540	0x18bc50	vector_imp<CAiMap::line>::insert: 7 paired calls common	apache-proto-check-g11	2026-12-14
0x1bca00	0x18c0f0	vector_imp<CAiMapLoc> copy constructor: calls init<const CAiMapLoc*> like SOCOM 1's copy constructor (the assignment calls do_assign); its caller insert<line> is one of the copy constructor's two SOCOM 1 callers; the tool's pair with operator= is wrong	apache-proto-check-g11	2026-12-14
removed	0x18c0a0	vector_imp<CAiMapLoc>::operator=: inlined; do_assign 0x1bdf10 is called directly by line and route erase/insert	apache-proto-check-g11	2026-12-14
0x1bca70	0x18c150	vector_imp<CAiMap::reader>::erase: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
removed	0x18c9a0	compressed_pair_imp swap (reader allocator): inlined	apache-proto-check-g11	2026-12-14
0x1bcc60	0x18c230	vector_imp<CAiMap::reader>::insert: its SOCOM 1 call place agrees; 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1bd3f0	0x18c9c0	vector_imp<CAiMap::route>::erase: 1 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
removed	0x18d660	compressed_pair_imp swap (route allocator): inlined	apache-proto-check-g11	2026-12-14
0x1bd5a0	0x18cb50	vector_imp<CAiMap::route>::insert: 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1bdb10	new	CAiMap::route copy (packed CAiMapLoc copy and two init<const CAiMapLoc*> calls) out of line; caller insert<route> 0x1bd5a0; guess: the route copy constructor	apache-proto-check-g11	2026-12-14
removed	0x18d700	vector_imp<action_v15>::resize: gone with the v15 action reader	apache-proto-check-g11	2026-12-14
removed	0x18d840	vector_imp<action_v18>::resize: gone with the v18 action reader	apache-proto-check-g11	2026-12-14
0x1bdc80	0x18d680	vector_imp<region_v4>::resize: its only caller ReadCellTableCvt<regions> agrees; calls insert and erase<region_v4> on both sides	apache-proto-check-g11	2026-12-14
removed	0x18d960	vector_deleter<action_v15>::~vector_deleter: gone with the v15 action reader	apache-proto-check-g11	2026-12-14
removed	0x18d9d0	vector_deleter<action_v18>::~vector_deleter: gone with the v18 action reader	apache-proto-check-g11	2026-12-14
0x1bdd20	0x18d8f0	vector_deleter<region_v4>::~vector_deleter: its only caller ReadCellTableCvt<regions> agrees; calls the region_v4 clear 0x1c2d30	apache-proto-check-g11	2026-12-14
removed	0x18df10	compressed_pair_imp first (CAiMapLoc allocator, identity): inlined	apache-proto-check-g11	2026-12-14
0x1bdf10	0x18dbc0	vector_imp<CAiMapLoc>::do_assign<const CAiMapLoc*>: 6 of 6 paired calls common; its SOCOM 1 callers (the two operator= forms) are inlined into the line and route erase/insert that call it	apache-proto-check-g11	2026-12-14
0x1be280	0x18df20	vector_imp<CAiMap::name>::erase: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
removed	0x18e910	compressed_pair_imp swap (name allocator): inlined	apache-proto-check-g11	2026-12-14
0x1be600	0x18e050	vector_imp<CAiMap::name>::insert: 1 of 2 SOCOM 1 call places agree; 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1c0020	0x18e930	vector_imp<CAiMap::link>::erase: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
removed	0x18f300	compressed_pair_imp swap (link allocator): inlined	apache-proto-check-g11	2026-12-14
0x1c0180	0x18ea00	vector_imp<CAiMap::link>::insert: 1 of 2 SOCOM 1 call places agree; 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1c0aa0	0x18f320	vector_imp<CAiMap::region>::erase: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
removed	0x18fd30	compressed_pair_imp swap (region allocator): inlined	apache-proto-check-g11	2026-12-14
0x1c0e30	0x18f460	vector_imp<CAiMap::region>::insert: its SOCOM 1 call place agrees; 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1c1750	0x18fd50	vector_imp<CAiMap::spore>::erase: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
removed	0x1905c0	compressed_pair_imp swap (spore allocator): inlined	apache-proto-check-g11	2026-12-14
0x1c1930	0x18fe60	vector_imp<CAiMap::spore>::insert: its SOCOM 1 call place agrees; 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1c20c0	0x1905e0	vector_imp<region_v4>::erase: its SOCOM 1 call place agrees	apache-proto-check-g11	2026-12-14
0x1c2420	0x190710	vector_imp<region_v4>::insert: its SOCOM 1 call place agrees; 6 paired calls common	apache-proto-check-g11	2026-12-14
removed	0x190fe0	compressed_pair_imp first (region_v4 allocator, identity): inlined	apache-proto-check-g11	2026-12-14
removed	0x190ff0	compressed_pair_imp swap (region_v4 allocator): inlined	apache-proto-check-g11	2026-12-14
removed	0x191010	vector_imp<action_v15>::erase: gone with the v15 action reader	apache-proto-check-g11	2026-12-14
removed	0x191130	vector_imp<action_v15>::insert: gone with the v15 action reader	apache-proto-check-g11	2026-12-14
removed	0x191fd0	compressed_pair_imp first (action_v15 allocator): gone with the v15 action reader	apache-proto-check-g11	2026-12-14
removed	0x191fe0	compressed_pair_imp swap (action_v15 allocator): gone with the v15 action reader	apache-proto-check-g11	2026-12-14
removed	0x192000	vector_imp<action_v18>::erase: gone with the v18 action reader	apache-proto-check-g11	2026-12-14
removed	0x192140	vector_imp<action_v18>::insert: gone with the v18 action reader	apache-proto-check-g11	2026-12-14
removed	0x192630	compressed_pair_imp first (action_v18 allocator): gone with the v18 action reader	apache-proto-check-g11	2026-12-14
removed	0x192640	compressed_pair_imp swap (action_v18 allocator): gone with the v18 action reader	apache-proto-check-g11	2026-12-14
removed	0x192660	action_v18 copy constructor: gone with the v18 action reader	apache-proto-check-g11	2026-12-14
0x1c2d30	0x192780	vector_deleter<region_v4>::clear: called by ~vector_deleter<region_v4> as SOCOM 1's; the element loop is gone (size set to 0); the tool's pair with compressed_pair first is wrong	apache-proto-check-g11	2026-12-14
removed	0x1927d0	vector_deleter<action_v15>::clear: gone with the v15 action reader	apache-proto-check-g11	2026-12-14
removed	0x192820	vector_deleter<action_v18>::clear: gone with the v18 action reader	apache-proto-check-g11	2026-12-14
0x1cb760	0x185550	CAiMapLoc::CAiMapLoc(unsigned, unsigned, unsigned): same bytes; the SOCOM 2 copy is emitted next to CAiMaps::GetInterpolatedShadow (its only caller), SOCOM 1's in the cell code (ResetCells, ValidateCells, which now inline it)	apache-proto-check-g11	2026-12-14
0x1c2d40	0x192870	CAiPath::AddAvoidPoints: 1 of 1 SOCOM 1 call places agree; 11 paired calls common	apache-proto-check-g11	2026-12-14
0x1c3440	0x193150	CAiPath::FindPoint: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c3510	0x193200	PrintPath__7CAiPathCFv: 5 of 9 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c3910	0x193400	AddSnakePoint__7CAiPathFRC9CAiMapLoc: 9 paired calls common	apache-proto-check-g11	2026-12-14
0x1c3dc0	0x193900	SetSnakeLength__7CAiPathFUi: 2 of 2 SOCOM 1 call places agree; 4 paired calls common	apache-proto-check-g11	2026-12-14
0x1c43c0	0x194220	SmoothPathLeg__7CAiPathFi: 9 paired calls common	apache-proto-check-g11	2026-12-14
0x1c4790	0x194920	_SmoothLineCallback__FRC19MAP_LINEWALK_STRUCTPv: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c50a0	0x194d10	InsertPathLoc__7CAiPathFRC9CAiMapLocP6CAiMap: 3 paired calls common	apache-proto-check-g11	2026-12-14
0x1c53b0	0x194f20	AppendPathLoc__7CAiPathFRC9CAiMapLocP6CAiMap: 1 of 2 SOCOM 1 call places agree; 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1c5760	0x195270	Clear__7CAiPathFv: 9 of 11 SOCOM 1 call places agree; 3 paired calls common	apache-proto-check-g11	2026-12-14
0x1c5810	0x195350	plan_legcomplete__7CAiPathFQ27CAiPath10PATH_STATE: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c5900	0x195480	plan_complete__7CAiPathFQ27CAiPath10PATH_STATE: 5 of 6 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c5940	0x195520	plan_addleg__7CAiPathFP6CAiMapRC9CAiMapLocRC9CAiMa: 2 of 2 SOCOM 1 call places agree; 11 paired calls common	apache-proto-check-g11	2026-12-14
0x1c6560	0x195fc0	__dt__7CAiPathFv: 4 of 5 SOCOM 1 call places agree; 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1c67f0	0x196280	resize__Q23std68__vector_imp<Q27CAiPath5point,Q23s: 3 of 3 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c71a0	0x196530	reserve__Q23std68__vector_imp<Q27CAiPath5point,Q23: 2 of 2 SOCOM 1 call places agree; 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1c7c80	0x196b30	SetRegionType__7CAiMapsFPCQ26CAiMap6regionQ36CAiMa: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c7f60	0x196cb0	GetRandomLoc__7CAiMapsFPCQ26CAiMap6regionR9CAiMapL: 3 of 3 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c8280	0x197040	GetRegionTypeContainer__7CAiMapsFQ36CAiMap6region4: 3 of 4 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c8440	0x197230	GetClosestRegion__7CAiMapsFRC9CAiMapLocQ36CAiMap6r: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c8730	0x1978f0	Tile__7CAiMapsFPCQ26CAiMap6regionUiUi: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c87f0	0x1979e0	GetCellNameString__7CAiMapsCFRC9CAiMapLoc: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c8940	0x197b20	CreateGraph__7CAiMapsFb: 1 of 1 SOCOM 1 call places agree; 12 paired calls common	apache-proto-check-g11	2026-12-14
0x1c8be0	0x197da0	ValidateLinks__7CAiMapsFv: 1 of 1 SOCOM 1 call places agree; 4 paired calls common	apache-proto-check-g11	2026-12-14
0x1c8e80	0x198000	ReadMapSet__7CAiMapsFPCcPCc: 1 of 1 SOCOM 1 call places agree; 17 paired calls common	apache-proto-check-g11	2026-12-14
0x1c90b0	0x1981f0	_fixupNode__FP6CGraphP6CGNodebRUiPv: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c9470	0x198690	UpdateNameTables__7CAiMapsFv: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c97c0	0x198990	UpdateActionTables__7CAiMapsFv: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1c9f30	0x199040	GetLocationDelta__7CAiMapsFRC9CAiMapLocRC9CAiMapLo: 1 of 3 SOCOM 1 call places agree; 3 paired calls common	apache-proto-check-g11	2026-12-14
0x1ca1d0	0x199350	RegisterPathPlan__7CAiMapsFRC9CAiMapLocPC9CAiMapLo: 2 of 2 SOCOM 1 call places agree; 16 paired calls common	apache-proto-check-g11	2026-12-14
0x1ca850	0x19a410	CanTravelLine__7CAiMapsFRC9CAiMapLocRC9CAiMapLocP9: 5 of 9 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1ca900	0x19b0c0	CAiMaps::GetAltitude: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1cb370	0x19b2a0	GetInterpolatedShadow__7CAiMapsFRC9CAiMapLocPC6CPn: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1cb9e0	0x19bc70	GetCellCenter__7CAiMapsFRC9CAiMapLocP6CPnt3D: 11 of 18 SOCOM 1 call places agree; 3 paired calls common	apache-proto-check-g11	2026-12-14
0x1cbd70	0x19c5a0	GetCellAction__7CAiMapsFRC9CAiMapLoc: 3 of 3 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1cbe10	0x19c660	GetRegion__7CAiMapsFRC9CAiMapLoc: 4 of 5 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1cbeb0	0x19c720	GetRegion__7CAiMapsFPCcR9CAiMapLoc: 4 of 6 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1cbf60	0x19c800	GetActionById__7CAiMapsFUiR9CAiMapLocPPQ26CAiMap6a: 6 of 8 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1cc030	0x19c8e0	GetLocation__7CAiMapsFPCcR9CAiMapLoc: 5 of 7 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1cc130	0x19c9b0	GetLocation__7CAiMapsFPC6CPnt3DR9CAiMapLoc: 17 of 30 SOCOM 1 call places agree; 5 paired calls common	apache-proto-check-g11	2026-12-14
0x1ccbd0	0x19d590	Reset__7CAiMapsFv: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1ccc30	0x19d610	Close__7CAiMapsFv: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1ccfb0	0x19d9c0	__ct__12CAiMapLocVecFv: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1cd010	0x19da80	_close_enough<f>__FRCfRCfRCf: 41 of 52 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1cd110	0x19dd80	reserve__Q23std64__vector_imp<Q26CAiMap4name,Q23st: 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1cd390	0x19e030	CreateGraph__6CAiMapFb: 8 paired calls common	apache-proto-check-g11	2026-12-14
0x1ce130	0x19e860	__dt__Q26CAiMap7readersFv: 1 of 1 SOCOM 1 call places agree; 3 paired calls common	apache-proto-check-g11	2026-12-14
0x1ce570	0x19ea80	InflateRegion__Q26CAiMap6regionFiiiiPC6CAiMap: 1 of 1 SOCOM 1 call places agree; 4 paired calls common	apache-proto-check-g11	2026-12-14
0x1cea70	0x19ef00	SetCellLink__6CAiMapFRC9CAiMapLocb: 1 of 2 SOCOM 1 call places agree; 3 paired calls common	apache-proto-check-g11	2026-12-14
0x1cf1f0	0x19f500	ValidateName__Q26CAiMap4nameFv: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1d31e0	0x1a53f0	CAiMaps::WalkLine: 1 of 1 SOCOM 1 call places agree; 12 paired calls common	apache-proto-check-g11	2026-12-14
0x1d3650	0x1a57d0	CAiMap::FindOpenCells: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1d3960	0x1a5ce0	CountMapTravelDir__6CAiMapFRC9CAiMapLocPiP9CAiMapL: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1d3e70	0x1a63b0	Tile__6CAiMapFPCQ26CAiMap6regionUiUi: 17 paired calls common	apache-proto-check-g11	2026-12-14
0x1d4760	0x1a6b10	_tile_boundary__FRC18MAP_FOREACH_STRUCTPv: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1d4800	0x1a6b60	_tile_soil__FRC18MAP_FOREACH_STRUCTPv: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1d48a0	0x1a6bf0	FloodFill__6CAiMapFRC9CAiMapLocQ26CAiMap3DIRiPFR20: 10 paired calls common	apache-proto-check-g11	2026-12-14
0x1d5010	0x1a7510	WalkLine__6CAiMapFRC9CAiMapLocPC6CPnt3DPFRC19MAP_L: 3 of 4 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1d5a60	0x1a8090	WalkLine__6CAiMapFRC9CAiMapLocRC9CAiMapLocPFRC19MA: 5 of 7 SOCOM 1 call places agree; 7 paired calls common	apache-proto-check-g11	2026-12-14
0x1d6720	0x1a8f20	ComputeLineVisibility__6CAiMapFRC9CAiMapLocRC9CAiM: 3 paired calls common	apache-proto-check-g11	2026-12-14
0x1d6890	0x1a8fb0	CanSeeLine__6CAiMapFRC9CAiMapLocPC6CPnt3DP9CAiMapL: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1d68d0	0x1a8fd0	CanTravelLine__6CAiMapFRC9CAiMapLocRC9CAiMapLocP9C: 2 of 4 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1d6ac0	0x1a9130	_SeeLineCallback__FRC19MAP_LINEWALK_STRUCTPv: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1d6b30	0x1a9190	_TravelLineCallback__FRC19MAP_LINEWALK_STRUCTPv: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1d72b0	0x1a9cd0	insert__Q23std56__list_deleter<9CAiMapLoc,Q23std21: 2 of 2 SOCOM 1 call places agree; 4 paired calls common	apache-proto-check-g11	2026-12-14
0x1d7710	0x1aa2d0	FindCoverLoc__6CAiMapFRC9CAiMapLocPC6CPnt3DR9CAiMa: 1 of 4 SOCOM 1 call places agree; 6 paired calls common	apache-proto-check-g11	2026-12-14
0x1ccec0	0x19d8c0	CAiMaps::~CAiMaps: registered by the ai_maps static initialiser on both sides; the same calls (CGraph::Destroy, two __destroy_arr, ~vector_deleter<spore>, list erase, delete); the tool's pair with ~CAiVisMapList is wrong	apache-proto-check-g11	2026-12-14
removed	0x1a2b40	CAiVisMapList::~CAiVisMapList: gone with the visibility maps (its only caller, the ai_vismap static initialiser, is gone)	apache-proto-check-g11	2026-12-14
removed	0x481950	__sinit_ai_vismap.cpp: gone with the visibility maps	apache-proto-check-g11	2026-12-14
removed	0x1a0700	visCallback: gone with the visibility maps (its caller UpdateVisibilityMap is gone)	apache-proto-check-g11	2026-12-14
removed	0x1a0bc0	CAiMap::UpdateVisibilityMap: gone with the visibility maps (its caller TickVisMaps is gone)	apache-proto-check-g11	2026-12-14
removed	0x1a1110	CAiVisMap::FindEvadeLocation: gone with the visibility maps	apache-proto-check-g11	2026-12-14
removed	0x1a1230	CAiVisMap::CheckBoxEdges: gone with the visibility maps	apache-proto-check-g11	2026-12-14
removed	0x1a1d80	CAiVisMap::GetMark: gone with the visibility maps	apache-proto-check-g11	2026-12-14
removed	0x1a1e50	CAiVisMap::~CAiVisMap: gone with the visibility maps	apache-proto-check-g11	2026-12-14
removed	0x1a1eb0	CAiVisMap::CAiVisMap: gone with the visibility maps	apache-proto-check-g11	2026-12-14
removed	0x1a2040	CAiVisMap::CloseAll: gone; SOCOM 2's CAiEvent::Close no longer calls it	apache-proto-check-g11	2026-12-14
removed	0x1a2140	CAiVisMap::ReleaseDynamicVisMap: gone; SOCOM 2's ~CSealCtrl no longer calls it at its SOCOM 1 place	apache-proto-check-g11	2026-12-14
removed	0x1a2180	CAiVisMap::UpdateDynamicVisMap: gone with its caller CSealCtrl::UpdateAiVisMap	apache-proto-check-g11	2026-12-14
removed	0x1a2560	CAiMap::CenterRegion: gone with the visibility maps	apache-proto-check-g11	2026-12-14
removed	0x1a2760	find<list<CAiVisMap*>::iterator>: gone with the visibility maps	apache-proto-check-g11	2026-12-14
removed	0x1a27a0	CAiVisMap::TickVisMaps: gone; SOCOM 2's CAiEvent::Tick(float, void*) no longer calls it at its SOCOM 1 place	apache-proto-check-g11	2026-12-14
removed	0x1a2aa0	list_deleter<const void*> iterator ++ (vismap copy): gone with the visibility maps	apache-proto-check-g11	2026-12-14
removed	0x1a2ac0	list_deleter<const void*> iterator == (vismap copy): gone with the visibility maps	apache-proto-check-g11	2026-12-14
removed	0x1a2ae0	remove_copy<list<CAiVisMap*>::iterator>: gone with the visibility maps	apache-proto-check-g11	2026-12-14
0x54a2a0	0x4818a0	__sinit_ai_maps.cpp: the same registrations (names constructor and destructor array, CAiMapLocVec constructor and destructor array, ~CAiMaps)	apache-proto-check-g11	2026-12-14
0x1ccfd0	0x19da10	CAiMap::names::names: the constructor of the array built by the ai_maps static initialiser on both sides (paired with ~names 0x1b84e0)	apache-proto-check-g11	2026-12-14
removed	0x19da00	compressed_pair_imp constructor (CAiMapLoc allocator): inlined into the CAiMapLocVec constructor	apache-proto-check-g11	2026-12-14
removed	0x19da50	compressed_pair_imp constructor (name allocator): inlined into the names constructor	apache-proto-check-g11	2026-12-14
0x1cd940	0x19e340	CAiMap::ValidateRoutes: missed pair; at its SOCOM 1 place in Read (after ValidateCells, before CreateGraph); remove_if<route> inlined, calls remove_copy_if<route> 0x1cf3c0; operations 0.52	apache-proto-check-g11	2026-12-14
removed	0x19f780	remove_if<CAiMap::route*>: inlined into ValidateRoutes	apache-proto-check-g11	2026-12-14
0x1cf3c0	0x1a04c0	remove_copy_if<CAiMap::route*>: missed pair; reached from ValidateRoutes as in SOCOM 1 (through the inlined remove_if); operations 0.43	apache-proto-check-g11	2026-12-14
0x1d0a40	new	CAiMap::route assignment (two do_assign<const CAiMapLoc*> calls); caller remove_copy_if<route> 0x1cf3c0	apache-proto-check-g11	2026-12-14
0x1cf0c0	0x19f430	CAiMap::names::SortByNames: its only callee is sort<name> on both sides	apache-proto-check-g11	2026-12-14
0x1cf4b0	0x19f810	sort<CAiMap::name*>: missed pair; its only caller SortByNames agrees on both sides; calls the two sort helpers on both	apache-proto-check-g11	2026-12-14
0x1d0310	0x1a0090	__sort132<CAiMap::name*>: missed pair; called by sort<name> only; guess by size order between the two sort helpers (1836 against 1060, the selection sort being the smaller on both sides)	apache-proto-check-g11	2026-12-14
0x1d0b50	0x1a0560	__selection_sort<CAiMap::name*>: missed pair; called by sort<name> only; the smaller of the two sort helpers on both sides	apache-proto-check-g11	2026-12-14
0x1d01d0	0x1a0010	vector_imp<CAiMap::link>::erase: missed pair; reached from SetCellLink through 0x1ced50 (SOCOM 1: called by SetCellLink); operations 0.54	apache-proto-check-g11	2026-12-14
removed	0x17f520	compressed_pair_imp first (pointer-list node allocator): inlined; its only caller push_back is now out of line in the newer form 0x1b0ac0	apache-proto-check-g11	2026-12-14
removed	0x17f530	number<unsigned, 1>::operator unsigned: inlined; only caller push_back	apache-proto-check-g11	2026-12-14
removed	0x17f540	compressed_pair_imp second (number<unsigned, 1>): inlined; only caller push_back	apache-proto-check-g11	2026-12-14
removed	0x17f560	compressed_pair_imp constructor (number<unsigned, 1>): inlined; only caller push_back	apache-proto-check-g11	2026-12-14
0x54a110	0x481780	__sinit_ai_astar.cpp: registers ~CAiPathQueue on both sides; SOCOM 2 adds the two global vectors (0x1b6510, 0x1b6490)	apache-proto-check-g11	2026-12-14
0x54a210	0x481820	__sinit_ai_path.cpp: the same static CAiMapLoc initialisation (masks 0xfff8003f, 0x7ffff, one value stored to the same static repeatedly)	apache-proto-check-g11	2026-12-14
0x286d10	new	accessor (20 bytes) called by CAiSGrenade callbacks, pickup and kit code: another module; the tool's pair with vector_imp<scanline>::operator[] is wrong (no shared caller)	apache-proto-check-g11	2026-12-14
0x1b3260	0x197020	vector_imp<CAiMap::scanline>::operator[]: indexes the scanline vector at map +332 (12-byte elements); CSealCtrlAi::CheckStuck 0x2994d0 and 0x1d4510 call it so; corrects the first pass (removed) and the tool's exact pair with 0x19e7e0; taken by the coordinator from the second pass	apache-proto-check-g12	2026-12-14
0x1d4510	0x197640	CAiMap::GetCellCenter: SOCOM 1's calls in order, operations 0.775 (0x4d1320: 0.479); called from the HUD's FindValid 0x4cfd80 with (map, location, point); corrects the first pass's guess 0x4d1320; taken by the coordinator from the second pass	apache-proto-check-g12	2026-12-14
removed	0x19e7e0	inlined in SOCOM 2; its exact pair with 0x1b3260 was by equal bytes only (0x1b3260 is the scanline indexer 0x197020)	apache-proto-check-g12	2026-12-14
0x4d1320	new	HUD line-map helper that follows SOCOM 2's CAiMaps::GetCellCenter 0x1cb9e0 call for call; not SOCOM 1's CAiMap::GetCellCenter (that is 0x1d4510)	apache-proto-check-g12	2026-12-14
0x1c60c0	new	SmoothPath's compaction step (remove_copy<CAiPath::point*> then erase); caller SmoothPath 0x1c4e70 only; SOCOM 1 inlined it in SmoothPath and PostProcess	apache-proto-check-g11	2026-12-14
0x1c4f40	new	destructor wrapper of the point vector (0x1b63c0, then delete by flag); caller SmoothPath 0x1c4e70	apache-proto-check-g11	2026-12-14
0x1c4fa0	new	SmoothPath helper (64 bytes, no calls); caller SmoothPath 0x1c4e70	apache-proto-check-g11	2026-12-14
0x1c4fe0	new	SmoothPath helper calling the vector growth routine 0x1c69b0; caller SmoothPath 0x1c4e70	apache-proto-check-g11	2026-12-14
0x1c69b0	new	vector allocation routine (operator new with the library's fprintf/abort length checks); caller 0x1c4fe0	apache-proto-check-g11	2026-12-14
0x1c68f0	0x196390	remove_copy<CAiPath::point*, CAiMapLoc>: reached from SmoothPath (through its step 0x1c60c0) as in SOCOM 1; its other SOCOM 1 caller PostProcess is gone	apache-proto-check-g11	2026-12-14
0x1c7040	0x196420	vector_imp<CAiPath::point>::erase: 2 of 3 SOCOM 1 call places agree (SmoothPath through 0x1c60c0, resize<point>); the third caller PostProcess is gone	apache-proto-check-g11	2026-12-14
0x1c3330	0x193060	CAiPath::PointInPath: called twice by ExtendPath 0x1c9a40 as by SOCOM 1's ExtendPath, and by _SmoothLineCallback	apache-proto-check-g11	2026-12-14
0x1d6c70	0x1a92e0	CAiMap::GetLocationWidth: called by UpdatePathWidth 0x1c3ef0 as in SOCOM 1; 1 of 2 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1ccb60	0x19d4f0	CAiMaps::GetMapByIndex: 19 SOCOM 1 call places agree	apache-proto-check-g11	2026-12-14
0x1d7120	0x1a9b50	_saturate<float>: 31 SOCOM 1 call places agree; operations close (0.68)	apache-proto-check-g11	2026-12-14
0x1ca7a0	0x19a320	CAiMaps::CanSeeLine: sampled; 3 of 7 SOCOM 1 call places agree, the rest inline it or are gone	apache-proto-check-g11	2026-12-14
0x1cf2f0	0x19f5d0	CAiMap::FreeEx: 1 of 2 SOCOM 1 call places agree; 1 of 1 paired call common	apache-proto-check-g11	2026-12-14
```

## Second pass (apache-proto-check-g12)

`apache-proto-check-g12` checked the 96 rows the first pass left, with the same method and the
first pass's scripts (copied to `build/apache-proto/check-g12/`). One addition: a scan for code
loads whose `lui` and `addiu` sit far apart. The first pass's scan pairs them only within 11
instructions, but `SortByNames` 0x1cf0c0, for one, loads `CompareT<name>` with the `addiu` in a
call's delay slot 0x34 bytes after the `lui`. Ghidra was not needed. 95 rows are settled; 0x1d4510
is left (see [Still unsure](#still-unsure)).

| class | rows | confirmed | wrong | missed pair | kept new or removed | left |
|---|---|---|---|---|---|---|
| exact (flagged) | 1 | 0 | 1 | - | - | 0 |
| deviating | 22 | 18 | 4 | - | - | 0 |
| deviating (weak) | 3 | 3 | 0 | - | - | 0 |
| unsure | 7 | 1 | 6 | - | - | 0 |
| new | 38 | - | - | 7 | 30 | 1 |
| removed | 25 | - | - | 7 | 18 | 0 |

The 11 wrong pairs are split into `new` and `removed` lines, except two sides that found their
real partner: 0x1a9ef0 pairs with 0x1d7440, and 0x19e5a0 with 0x1cdd80. Nine pair lines are not
tool pairs:

- 0x1c7bf0 / 0x1967d0 `SetOccupied`, 0x1cbd30 / 0x19c120 `GetBoundary`, 0x1cdd90 / 0x19e5c0
  `ReRoute`, 0x1d6590 / 0x199c00 `CAiMaps::ComputeLineVisibility` and 0x1d7460 / 0x1a9f10
  `FindLookLoc` join a new and a removed row of this list;
- 0x1c7b90 / 0x2fe0e0 `FindTraversableNeighbor` joins a new row with a removed row of the zSeal
  list;
- 0x1c66f0 / 0x196140 `CAiPath::CAiPath`, 0x1cdd80 / 0x19e5a0 `_invalid_route` and 0x1d7440 /
  0x1a9ef0 `CPnt3D::operator=` replace wrong tool pairs. 0x1c66f0 is from the zSeal list, where
  the tool paired it with `CSealStats::Reset` 0x252f20.

The tool's pairs of these rows by band:

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 13 | 10 | 3 (0x1c7df0 0.204, 0x1cd7d0 0.174, 0x1d7440 0.200) |
| 0.30 to 0.50 | 11 | 6 | 5 (0x1c7690 0.333, 0x1cb7d0 0.333, 0x1cd790 0.364, 0x1cd880 0.400, 0x1d6690 0.366) |
| 0.50 to 0.70 | 8 | 6 | 2 (0x1cd870 0.500, 0x1cec90 0.500, the sampled row) |
| 0.70 and above | 1 | 0 | 1 (0x1c7f20 1.000) |

The wrong pair at or above the line is 0x1c7f20 / 0x196af0 (exact, 1.000). Both are one-word
iterator copies with the same bytes. SOCOM 2's is a `vector<CAiMapLoc>` iterator used only by
`SetRegionType`. SOCOM 1's is the `list_deleter<const void*>` iterator constructor, and none of the
partners of its callers calls anything at its places.

What these rows show:

- **`CAiPath::point` is 8 bytes in SOCOM 2** (12 in SOCOM 1). The pop 0x1c38c0 and the path copy
  0x1c63b0 scale point indexes by 8. The point vector sits at path +0x8c. None of SOCOM 1's
  out-of-line point accessors (`empty`, `begin`, `end`, `size`, `operator[]`, `alloc`) stays out
  of line, and the point constructor is built inside `InsertPathLoc` 0x1c50a0.
- **The newer library's iterators.** `SetRegionType`, `CAiMap::CreateGraph` and `SetCellLink` call
  out-of-line `begin`, `end`, `!=`, `++` and dereference helpers (0x1c7f10-0x1c7f50,
  0x1cd790-0x1cd890, 0x1cec50-0x1cedb0) where SOCOM 1 used raw pointers. `find` is inlined into
  `remove` 0x1c7df0. `CAiMapLocVec::ComputeLength` is inlined into `CreateGraph`, which keeps only
  the distance step out of line (0x1cd7d0).
- **Line visibility runs over all maps.** `CAiMaps::ComputeLineVisibility` 0x1d6590 and the new
  point-to-point form 0x1d6690 walk with `CAiMaps::WalkLine` and the callbacks `_VisLineCallback`
  0x1d6950 and the new 0x1d68f0. `CAiMap::ComputeLineVisibility(loc, point, flag)` is gone.
- **Cell flags through accessors.** 0x1cb1a0, 0x1cb7d0 and 0x1cb7e0 replace SOCOM 1's inline
  tests after `dummy_cell`. A new 2-bit cell field (bits 6-7 of byte 2) is set by the third tile
  callback 0x1d47b0 and read by 0x1cb7d0.
- **Spores and readers by lookup.** `GetSporeLocation` finds a spore's range through 0x1ce330;
  0x1c9430 returns the count (both are called from `findAlign`). `CTMap::Tick` finds a reader by
  location through 0x1ce230.
- **`FindTraversableNeighbor` moved into the map code.** SOCOM 1 had it in seal_airesponse.cpp;
  SOCOM 2 places it (0x1c7b90) among the `CAiMaps` functions, with its neighbour search out of
  line (0x1c76c0, the same 8-direction table).

Corrections proposed to two first-pass rows. These rows stay as the first pass wrote them; the
corrections are for the coordinator:

- **`removed 0x197020` should be `0x1b3260 0x197020`.** 0x1b3260 (24 bytes, 12-byte elements,
  data at +8) is the scanline vector's `operator[]`. `CAiMaps::GetCell` 0x1cbc00,
  `CSealCtrlAi::CheckStuck` 0x2994d0 and 0x1d4510 call it with a0 = map +332 (the scanline
  vector), right before `scanline::GetCell` 0x1b3220. It cannot index points, which are 8 bytes in
  SOCOM 2. Its single copy sits in ai_astar's range because the A* code is its first user in
  SOCOM 2. The tool's exact pair 0x1b3260 / 0x19e7e0 (1.000, one of the pairs left above the line)
  is then wrong. Proposed: `0x1b3260 0x197020` and `removed 0x19e7e0`. 0x19e7e0 is inlined:
  `ReRoute` 0x1cdd90 and `CheckStuck` call nothing at its place.
- **`0x4d1320 0x197640` (`CAiMap::GetCellCenter`, a guess) should be `0x1d4510 0x197640`, with
  `0x4d1320 new`.** 0x1d4510 makes SOCOM 1's calls in order: the cell lookup (now through the
  scanline helpers), `GetCellAction`, `GetDirVec`, `Scale` and `Add`. Its operations score is 0.775
  against 0x4d1320's 0.479. The HUD's `FindValid` 0x4cfd80 calls it with (map, location, point).
  0x4d1320 follows SOCOM 2's `CAiMaps::GetCellCenter` 0x1cb9e0 call for call (0x1b2e30, 0x1b6d20,
  `GetCellAction`, `GetDirVec`, 0x1b6cd0, 0x1b6cc0), then transforms the point with 0x4c9f80.
  That makes it a new HUD line-map helper.

If both corrections are taken, the band table above the settled pairs changes: below 0.30 becomes
75 confirmed and 11 wrong, and at or above 0.70 becomes 7 wrong and 8 left.

Leads for other modules' checkers:

- **zSeal.**
  - 0x1c66f0 is `CAiPath::CAiPath`, settled here. The tool's unsure pair 0x1c66f0 / 0x252f20 is
    wrong, so `CSealStats::Reset` 0x252f20 needs its own row.
  - 0x2fe0e0 `FindTraversableNeighbor` (SOCOM 1 seal_airesponse.cpp) is settled here with
    0x1c7b90.
  - 0x29ff60, which the tool pairs with `CSealCtrlAi::FindCoverLoc`, calls `FindLookLoc`
    0x1d7460. The new 0x2a00b0 calls `CAiMap::FindCoverLoc` 0x1d7710 at +0xf8, as SOCOM 1's
    `CSealCtrlAi::FindCoverLoc` 0x267730 did. 0x2a00b0 may be `CSealCtrlAi::FindCoverLoc`, and
    0x29ff60 a new look-location wrapper.
  - 0x2a2970 calls the path copy 0x1c63b0; its tool pair with `GetDefaultRouteBias` looks wrong.
  - 0x1c75b0 (new, not in this list) returns the squared distance between two cell centres. Its
    only caller is 0x1c7690, which the seal AI state code 0x325af0 calls. 0x324a10 calls the
    neighbour search 0x1c76c0.
- **HUD.** 0x4c9f80 may be SOCOM 2's form of `WorldToDraw` 0x3e89b0 (operations 0.54, a lead
  only).

Settled rows of the second pass:

```text
removed	0x19dd70	compressed_pair_imp first (name allocator, identity): inlined; reserve<name> 0x1cd110 calls nothing at its place	apache-proto-check-g12	2026-12-14
removed	0x192e50	vector_imp<CAiPath::point>::empty: inlined; at its SetAiMode place the pop of the last point is now 0x1c38c0, AddAvoidPoints and the CAiS ticks test inline, PostProcess is gone	apache-proto-check-g12	2026-12-14
removed	0x192e60	vector_imp<CAiPath::point>::end: inlined (AddAvoidPoints, UpdatePathWidth 0x1c3ef0, UpdatePointFlags 0x1c40d0 call nothing at its place)	apache-proto-check-g12	2026-12-14
removed	0x192e80	CAiPath::point::point: inlined; SOCOM 2's AddAvoidPoints inserts through InsertPathLoc 0x1c50a0, which builds the point inline before insert<point>	apache-proto-check-g12	2026-12-14
removed	0x192f60	vector_deleter<CAiPath::point>::alloc (identity): inlined (AddAvoidPoints, PathFollowTick, SetAiMode)	apache-proto-check-g12	2026-12-14
removed	0x193380	vector_imp<CAiPath::point>::begin const: inlined (PrintPath, GetLegBoundary call nothing at its place)	apache-proto-check-g12	2026-12-14
removed	0x193390	vector_imp<CAiPath::point>::end const: inlined (PrintPath, GetLegBoundary)	apache-proto-check-g12	2026-12-14
removed	0x1933f0	compressed_pair_imp first (point allocator, identity): inlined; reserve<point> 0x1c71a0 calls nothing at its place	apache-proto-check-g12	2026-12-14
0x1c38c0	new	CAiPath point pop: if the point vector at +0x8c (8-byte points in SOCOM 2) is not empty, copies the last point's location to *out (when given), drops it and returns true; callers SetAiMode, CheckStuck, PathFollowTick, LadderClimbTick, at the places of SOCOM 1's empty, back and pop_back sequence; guess: CAiPath::PopPoint	apache-proto-check-g12	2026-12-14
removed	0x193c30	vector_imp<CAiPath::point>::begin: inlined (UpdatePathWidth 0x1c3ef0, UpdatePointFlags 0x1c40d0; UpdateTurnAngles is gone)	apache-proto-check-g12	2026-12-14
0x1c4e00	new	cell-action test by path type (low 5 bits of the action's first byte; path byte +9 = 2: kinds 2, 4, 5, 12; = 1: kind 3; other types: true); caller _SmoothLineCallback 0x1c4790 only	apache-proto-check-g12	2026-12-14
removed	0x195b20	vector_deleter<CAiMapLoc>::data: inlined; plan_addleg 0x1c5940 calls nothing at its place	apache-proto-check-g12	2026-12-14
0x1c5dc0	0x195ba0	CAiPath::GetLegBoundary: its only SOCOM 1 call place (SmoothPathLeg) agrees; SOCOM 2's PrintPath calls it too; sizes 608 and 604	apache-proto-check-g12	2026-12-14
0x1c6250	0x195ea0	CAiPath::GetLength: sampled; its call place in CAiMaps::CreateGraph agrees; its SOCOM 1 caller FollowTick is folded into CAiSFollow::Tick 0x32ed50, which calls it; operations 0.83	apache-proto-check-g12	2026-12-14
0x1c63a0	new	CAiPath setter of the byte at +0x78 (cleared by the constructor 0x1c66f0); caller ai::PathPlanAbort 0x1b1b90	apache-proto-check-g12	2026-12-14
0x1c63b0	new	copies another CAiPath into this one when its state byte +0x78 is 2-4: the CAiMapLoc vectors through do_assign 0x1bdf10, the uint vector, the point vector through 0x1c6b90, then the path id +1 and PrintPath; caller 0x2a2970 (seal AI); guess: CAiPath assignment	apache-proto-check-g12	2026-12-14
0x1c66f0	0x196140	CAiPath::CAiPath: missed pair; sits between ~CAiPath and CAiPathStats::reset as in SOCOM 1; the same member stores in the same order (+0x78, +9, +0xc = 1.0, ..., +0x18 = 3, +8), the vector constructors and CAiPathStats::reset inlined; the partners of 4 of its 5 SOCOM 1 callers call it (CAiMaps::CreateGraph, ReRoute 0x1cdd90, the CZSealBody constructor, the CSealCtrlAi constructor through 0x33da50); the tool's pair with CSealStats::Reset 0x252f20 (zSeal list) is wrong	apache-proto-check-g12	2026-12-14
removed	0x196230	vector_deleter<CAiPath::point> constructor: inlined into CAiPath::CAiPath 0x1c66f0 (zero stores at +0x8c to +0x94)	apache-proto-check-g12	2026-12-14
0x1c6b90	new	vector_imp<CAiPath::point>::do_assign<const point*> (8-byte elements; the shape of do_assign<const CAiMapLoc*> 0x1bdf10, operations 0.70); caller 0x1c63b0	apache-proto-check-g12	2026-12-14
0x1c7bf0	0x1967d0	CAiMaps::SetOccupied: missed pair; at both SOCOM 1 call places (CZSealBody::OnDeath, UpdateAiMapLoc); clears bit 5 of the first location's cell and sets it in the second's, as before; the cells now come from CAiMaps::GetCell 0x1cbc00	apache-proto-check-g12	2026-12-14
removed	0x196b20	list_deleter<const void*>::begin const: inlined; none of its SOCOM 1 callers' partners calls anything at its place	apache-proto-check-g12	2026-12-14
0x1c7690	new	distance between the cell centres of two locations (sqrt of 0x1c75b0, which returns 1e12 when a cell is missing); caller 0x325af0 (seal AI state code); the tool's pair with the list<CAiMap*> iterator constructor is wrong	apache-proto-check-g12	2026-12-14
removed	0x196b00	list<CAiMap*> iterator constructor: inlined; none of its SOCOM 1 callers' partners calls anything at its place	apache-proto-check-g12	2026-12-14
0x1c76c0	new	neighbour search from a CAiMapLoc: the 8-direction table 0x5095a0 (the same values as SOCOM 1's 0x449e00) with cell lookups (0x1b2e30, 0x1b2df0) and, new, CSealCtrl::GetAiNetState; split out of FindTraversableNeighbor; callers 0x1c7b90, 0x324a10 (seal AI)	apache-proto-check-g12	2026-12-14
0x1c7b90	0x2fe0e0	FindTraversableNeighbor(const CPnt3D*, CAiMapLoc&): missed pair across modules (SOCOM 1 seal_airesponse.cpp); at its SOCOM 1 call place in CAiSNoAmmo::Tick (one new caller, 0x340250); GetLocation first as before, then the neighbour search, now out of line in 0x1c76c0 (same direction table); SOCOM 2 places it among the CAiMaps functions	apache-proto-check-g12	2026-12-14
0x1c7db0	new	vector<CAiMapLoc>::erase(iterator, iterator) forwarder returning an iterator (calls erase 0x1bbda0); caller SetRegionType at SOCOM 1's erase place	apache-proto-check-g12	2026-12-14
0x1c7df0	new	remove<CAiMapLoc> over iterators: find inlined, then remove_copy 0x1cd050; caller SetRegionType at SOCOM 1's find and remove_copy places; the tool's pair with find<CAiMapLoc*> is wrong (find calls no remove_copy)	apache-proto-check-g12	2026-12-14
removed	0x196c40	find<CAiMapLoc*, CAiMapLoc>: inlined into remove 0x1c7df0	apache-proto-check-g12	2026-12-14
0x1c7f10	new	vector<CAiMapLoc> begin() iterator (stores the data word at +8); caller SetRegionType	apache-proto-check-g12	2026-12-14
0x1c7f20	new	vector<CAiMapLoc> iterator copy (one word); caller SetRegionType only; the tool's exact pair with the list_deleter<const void*> iterator constructor is wrong: same bytes, but none of that function's SOCOM 1 callers' partners calls it and SOCOM 1's SetRegionType does not	apache-proto-check-g12	2026-12-14
removed	0x196af0	list_deleter<const void*> iterator constructor: inlined; none of its SOCOM 1 callers' partners calls anything at its place	apache-proto-check-g12	2026-12-14
0x1c7f30	new	vector<CAiMapLoc> end() iterator (data + 4 * size); caller SetRegionType	apache-proto-check-g12	2026-12-14
0x1c7f50	new	identity accessor; caller SetRegionType (twice)	apache-proto-check-g12	2026-12-14
0x1c88a0	0x197a40	CAiMaps::GetCellName: its only SOCOM 1 call place (PrintPath) agrees; calls CAiMap::GetCellName on both; findAlign calls it too in SOCOM 2	apache-proto-check-g12	2026-12-14
0x1c9210	0x198380	CAiMaps::GetSporeLocation: its call place in findAlign agrees; SOCOM 1's other caller ftsNetworkPlayerInit now reaches it through findAlign and 0x22ff20; GetCellCenter last on both	apache-proto-check-g12	2026-12-14
0x1c9430	new	spore count by id (0x1ce330 into a temporary, returns the count word); caller findAlign; guess: CAiMaps::GetSporeCount	apache-proto-check-g12	2026-12-14
0x1d6590	0x199c00	CAiMaps::ComputeLineVisibility: missed pair; at its SOCOM 1 call place in CSealCtrlAi::HandleEvent; now the cell centre by GetCellCenter 0x1cb9e0 and one walk over all maps (CAiMaps::WalkLine with the visibility callbacks, _saturate, 1 - x) instead of two per-map calls; the second argument is now a point	apache-proto-check-g12	2026-12-14
removed	0x19a500	CAiMaps::GetAltitude(const CAiMapLoc&) (float form): gone; PathFollowTick calls the bool form 0x1ca900 at its place, HandleFallingDamage no longer reads the altitude there	apache-proto-check-g12	2026-12-14
0x1ca9e0	0x19a6a0	CAiMap::GetBilinearAltitude: its only SOCOM 1 call place (ftsGetAltitudeApprox) agrees in order; the same four cell reads, dummy_cell replaced by the cell helpers	apache-proto-check-g12	2026-12-14
0x1cb1a0	new	cell flag test (bit 3 of byte 3); caller ftsGetAltitudeApprox, where SOCOM 1 tested the cell inline after dummy_cell	apache-proto-check-g12	2026-12-14
0x1cb1c0	0x19af20	CAiMap::GetLocation(const CPnt3D*, CAiMapLoc&): its only SOCOM 1 call place (ftsGetAltitudeApprox) agrees in order	apache-proto-check-g12	2026-12-14
0x1cb360	new	identity accessor; callers CAiMap::CreateGraph, ftsGetAltitudeApprox, CSealUnit::IssueCommand, 0x32a630	apache-proto-check-g12	2026-12-14
0x1cb7d0	new	cell field accessor (bits 6-7 of byte 2); caller GetInterpolatedShadow, on the cell returned by 0x1b2e30; the tool's pair with data<scanline> (a0+8 of the map's scanline vector) is wrong	apache-proto-check-g12	2026-12-14
removed	0x19ba90	vector_deleter<CAiMap::scanline>::data const: inlined; SOCOM 2's GetInterpolatedShadow gets its cells through 0x1b2e30	apache-proto-check-g12	2026-12-14
0x1cb7e0	new	cell flag test (bit 0 of byte 3); callers GetInterpolatedShadow, _check_goto_cell, where SOCOM 1 tested the cell inline after dummy_cell	apache-proto-check-g12	2026-12-14
0x1cbd30	0x19c120	CAiMaps::GetBoundary: missed pair; at both SOCOM 1 call places in UpdateAiMapLoc; returns the same 2-bit field (bits 3-4 of byte 2) of the cell, now from CAiMaps::GetCell 0x1cbc00; SOCOM 1's TransformTo path for other maps is gone	apache-proto-check-g12	2026-12-14
0x1cbc00	0x19bfc0	CAiMaps::GetCell: 3 of 11 SOCOM 1 call places agree and one more in its block; the new pairs SetOccupied 0x1c7bf0 and GetBoundary 0x1cbd30 call it where SOCOM 1 inlined the lookup; dummy_cell replaced by the cell helpers	apache-proto-check-g12	2026-12-14
0x1cd050	0x19dad0	remove_copy<CAiMapLoc*, CAiMapLoc>: the same compare-and-copy loop (packed fields at +0 and +2), now over iterator objects; reached from SetRegionType through remove 0x1c7df0 as SOCOM 1's SetRegionType called it	apache-proto-check-g12	2026-12-14
0x1cdd90	0x19e5c0	CAiMap::ReRoute: missed pair; at its SOCOM 1 call place in ValidateRoutes 0x1cd940; the same calls (CAiPath constructor 0x1c66f0, PathPlanBegin, PathPlanAddLeg, PathPlanAbort, PathPlanExecute, TickPathPlanner, clear and resize<CAiMapLoc>, ~CAiPath); operations 0.62	apache-proto-check-g12	2026-12-14
0x1cd790	new	iterator != (one-word compare); caller CAiMap::CreateGraph; the tool's pair with _invalid_route is wrong	apache-proto-check-g12	2026-12-14
0x1cdd80	0x19e5a0	_invalid_route: missed pair; loaded by ValidateRoutes 0x1cd940 as the remove_if predicate, as SOCOM 1's ValidateRoutes loaded 0x19e5a0; the same bit-0 test	apache-proto-check-g12	2026-12-14
0x1cd7b0	new	vector<CAiMapLoc> end() iterator (data + 4 * size); caller CAiMap::CreateGraph	apache-proto-check-g12	2026-12-14
removed	0x19e2a0	FindByLocation<regions, region>: inlined; SOCOM 2's CreateGraph, ValidateRoutes 0x1cd940 and ReRoute 0x1cdd90 call nothing at its places	apache-proto-check-g12	2026-12-14
0x1cd7d0	new	distance in cells between two CAiMapLocs (sqrt of dx*dx + dy*dy); caller CAiMap::CreateGraph, which now sums a route's length itself over iterators; the tool's pair with CAiMapLocVec::ComputeLength (the whole sum) is wrong	apache-proto-check-g12	2026-12-14
removed	0x19e1f0	CAiMapLocVec::ComputeLength: inlined into CAiMap::CreateGraph (iterator loop over 0x1cd880, 0x1cd840, 0x1cd7b0, 0x1cd790 with the step 0x1cd7d0)	apache-proto-check-g12	2026-12-14
0x1cd840	new	iterator post-increment (returns the old position, advances by 4); callers CAiMap::CreateGraph, CAiLinePtItr::Advance 0x4d1290	apache-proto-check-g12	2026-12-14
0x1cd860	new	one-word copy returning its target (iterator or CAiMapLoc copy); callers CAiMap::CreateGraph, SetCellLink	apache-proto-check-g12	2026-12-14
0x1cd870	new	iterator dereference (returns the word at a0); callers CAiMap::CreateGraph, CAiLinePtItr::Advance; the tool's pair with size<CAiPath::point> (word at +4) is wrong	apache-proto-check-g12	2026-12-14
removed	0x19e800	vector_imp<CAiPath::point>::size const: inlined; ReRoute 0x1cdd90 and CheckStuck call nothing at its place	apache-proto-check-g12	2026-12-14
0x1cd880	new	vector<CAiMapLoc> begin() iterator (stores the data word at +8); callers CAiMap::CreateGraph, CZLineMap::TickLine (at the place of SOCOM 1's data()); the tool's pair with data<CAiMapLoc> const (returns a0+8) is wrong	apache-proto-check-g12	2026-12-14
removed	0x1933b0	vector_deleter<CAiMapLoc>::data const: inlined (PrintPath, UpdatePathWidth, UpdatePointFlags, GetLegBoundary call nothing at its place); TickLine calls the begin iterator 0x1cd880 there	apache-proto-check-g12	2026-12-14
0x1cd890	new	vector empty test (size word at +4 is 0); caller CAiMap::CreateGraph	apache-proto-check-g12	2026-12-14
0x1cd8a0	new	index of an element pointer in the map's 36-byte table at +0x144 (-1 when absent); caller the version-reader helper 0x1bac80	apache-proto-check-g12	2026-12-14
0x1cd910	new	element pointer by index in the same 36-byte table (0 when out of range); caller 0x1bac80	apache-proto-check-g12	2026-12-14
0x1ce230	new	reader lookup by location (16-byte entries whose first CAiMapLoc equals the argument); caller CTMap::Tick 0x30c2b0 after SetRegionType (new use); guess: CAiMap::readers::FindByLocation	apache-proto-check-g12	2026-12-14
0x1ce330	new	spore range by id (first, last and count of the 12-byte spores with an id); callers GetSporeLocation 0x1c9210, 0x1c9430	apache-proto-check-g12	2026-12-14
0x1ce490	0x19e9b0	CAiMap::region::Union: its only caller FloodFill agrees on both sides; calls InflateRegion on both; operations 0.96	apache-proto-check-g12	2026-12-14
0x1ce6f0	0x19ec10	CAiMap::GetRegionContaining: its two call places in plan_addleg agree	apache-proto-check-g12	2026-12-14
0x1ce830	0x19ed30	CAiMap::GetRegion(const char*, CAiMapLoc&): sampled; its only caller CAiMaps::GetRegion(const char*) agrees on both sides; strcasecmp on both	apache-proto-check-g12	2026-12-14
0x1cec50	new	vector<CAiMap::link>::back (data + 8 * size - 8); caller SetCellLink	apache-proto-check-g12	2026-12-14
0x1cec70	new	push_back forwarder: insert<link> 0x1c0180 at end() with count 1; caller SetCellLink at SOCOM 1's insert place	apache-proto-check-g12	2026-12-14
0x1ced50	new	vector<CAiMap::link>::erase forwarder returning an iterator (calls erase<link> 0x1d01d0); caller SetCellLink at SOCOM 1's erase place	apache-proto-check-g12	2026-12-14
0x1ced90	new	iterator != (one-word compare, same bytes as 0x1cd790); caller SetCellLink	apache-proto-check-g12	2026-12-14
0x1cedb0	new	vector<CAiMap::link> end() iterator (data + 8 * size); caller SetCellLink	apache-proto-check-g12	2026-12-14
0x1cec90	new	identity: returns its argument, the link built on the stack before push_back (guess: the empty link constructor); caller SetCellLink; the tool's sampled pair with data<link> (a0+8 of the link vector) is wrong	apache-proto-check-g12	2026-12-14
removed	0x19f130	vector_deleter<CAiMap::link>::data: inlined; SOCOM 2's SetCellLink appends through 0x1cec70	apache-proto-check-g12	2026-12-14
0x1cedd0	0x19f1d0	FindIteratorByLocation<links, link>: its only caller SetCellLink agrees on both sides; operations 0.88	apache-proto-check-g12	2026-12-14
0x1cee80	0x19f260	CAiMap::FindActionLocation: its only caller CAiMaps::GetActionById agrees on both sides	apache-proto-check-g12	2026-12-14
0x1cefc0	0x19f370	CAiMap::GetLocation(const char*, CAiMapLoc&): its only caller CAiMaps::GetLocation(const char*) agrees on both sides; strncasecmp on both	apache-proto-check-g12	2026-12-14
0x1cf110	new	copies up to 15 characters to +4 and terminates at +0x13 (a name set; guess: the region name taken from region_v4); caller ReadCellTableCvt<regions> 0x1bb600, where SOCOM 1 called strncpy inline	apache-proto-check-g12	2026-12-14
0x1cf200	0x19f510	CAiMap::GetMapEx: its only SOCOM 1 call place (ftsGetAltitudeApprox) agrees in order	apache-proto-check-g12	2026-12-14
0x1cf320	0x19f630	CAiMap::AllocEx: called by the four version readers split out of Read, as SOCOM 1's Read called it; __dla__, new[] and memset on both	apache-proto-check-g12	2026-12-14
0x1cf390	0x19f740	CompareT<CAiMap::name>: loaded by SortByNames 0x1cf0c0 (lui at +4, addiu at +0x38) and passed to sort<name>, as SOCOM 1's SortByNames does; strncasecmp on both	apache-proto-check-g12	2026-12-14
0x1d3b40	0x1a5fb0	CAiMap::CountMapVisDir: both SOCOM 1 call places (LookAroundTick, ChooseLookDir) agree	apache-proto-check-g12	2026-12-14
0x1d47b0	new	tile callback setting the 2-bit field at bits 6-7 of a cell's byte 2 (as _tile_boundary sets bits 3-4); a third pass of CAiMap::Tile 0x1d3e70	apache-proto-check-g12	2026-12-14
removed	0x1a74a0	list_deleter<CAiMapLoc>::~list_deleter: inlined; SOCOM 2's FloodFill calls erase 0x1d7170 directly at its place	apache-proto-check-g12	2026-12-14
0x1d6690	new	line visibility between two points over all maps (CAiMaps::WalkLine with 0x1d6950 or 0x1d68f0, _saturate, 1 - x); callers CAiSHold::Tick, 0x33c660 (new uses); the core of SOCOM 1's CAiMap::ComputeLineVisibility(loc, point) moved to the multi-map walker; the tool's pair with that function is wrong (no common caller, other receiver and arguments)	apache-proto-check-g12	2026-12-14
removed	0x1a8e90	CAiMap::ComputeLineVisibility(const CAiMapLoc&, const CPnt3D*, bool): gone; the pair of its only caller, 0x1d6590, holds the equivalent code inline over CAiMaps::WalkLine	apache-proto-check-g12	2026-12-14
0x1d68b0	0x1a8fc0	CAiMap::CanSeeLine(loc, loc, loc*): its only caller CAiMaps::CanSeeLine agrees; tail call to WalkLine<loc, loc> with _SeeLineCallback (0x1d6ac0 / 0x1a9130) on both	apache-proto-check-g12	2026-12-14
0x1d68f0	new	visibility walk callback: sets the walk value to 1.0 on cells of action kinds 0, 8 and 10, then continues in _VisLineCallback 0x1d6950; loaded by 0x1d6590, 0x1d6690 and 0x1d6720 when their flag is clear	apache-proto-check-g12	2026-12-14
0x1d6950	0x1a8fe0	_VisLineCallback: loaded by ComputeLineVisibility(loc, loc) on both sides (0x1d6720 / 0x1a8f20), and by 0x1d6590 and 0x1d6690 in SOCOM 2	apache-proto-check-g12	2026-12-14
removed	0x1a9e90	compressed_pair_imp first (list_deleter<CAiMapLoc> node allocator): inlined; insert 0x1d72b0 calls nothing at its place	apache-proto-check-g12	2026-12-14
removed	0x1a9ea0	compressed_pair_imp second (list_deleter<CAiMapLoc>): inlined; insert 0x1d72b0 calls nothing at its place	apache-proto-check-g12	2026-12-14
removed	0x1a9eb0	compressed_pair_imp constructor (list_deleter<CAiMapLoc>): inlined; insert 0x1d72b0 calls nothing at its place	apache-proto-check-g12	2026-12-14
0x1d7440	0x1a9ef0	CPnt3D::operator=: the same 32 bytes (the copy constructor 0x1ede40 orders its loads differently); sits between the list_deleter<CAiMapLoc> constructor and FindLookLoc as in SOCOM 1; now called out of line by 30 functions; the tool paired it one place off with the empty constructor	apache-proto-check-g12	2026-12-14
removed	0x1a9ee0	CPnt3D::CPnt3D(): an empty constructor, inlined; the partners of 10 of its 13 SOCOM 1 callers call nothing at its place, two call operator= 0x1d7440 there	apache-proto-check-g12	2026-12-14
0x1d7460	0x1a9f10	CAiMap::FindLookLoc: missed pair; the same calls in the same order (cell, GetCellAction, GetDirVec, scale, add, SubXZ, GetClosestDir, FloodFill) and it loads _find_look 0x1d79c0 as SOCOM 1's loads 0x1aa690; caller 0x29ff60 (see the findings)	apache-proto-check-g12	2026-12-14
0x1d79c0	0x1aa690	_find_look: loaded by FindLookLoc on both sides (0x1d7460 / 0x1a9f10); calls CanSeeLine on both	apache-proto-check-g12	2026-12-14
0x1d7aa0	0x1aa780	_find_cover: loaded by CAiMap::FindCoverLoc on both sides (0x1d7710 / 0x1aa2d0); GetClosestDir and GetDirDelta on both	apache-proto-check-g12	2026-12-14
```

## New and removed

Settled new rows (72 in the first pass, 40 in the second) are SOCOM 2's own code:

- library helpers of the newer compiler (iterators, per-type wrappers, clear forwarders, element
  accessors);
- the cell-access helpers listed above;
- code split out of SOCOM 1 functions (`Read`'s four version readers, `Close`'s body 0x1cce40,
  `CAiEvent::Close`'s body 0x1b0510, `plan_complete`'s steps 0x1c5030, SmoothPath's helpers
  0x1c4f40-0x1c4fe0 and 0x1c60c0);
- new behaviour: the planner virtual 0x1b31c0, the global-vector setup 0x1b3b10, the event-kind
  float 0x1b0810, the `AddNoise` forms 0x1af300 and 0x1af350;
- second pass: the path pop 0x1c38c0 and copy 0x1c63b0, the cell-flag accessors, the spore and
  reader lookups, the all-maps line visibility 0x1d6690 with its callback 0x1d68f0, the third tile
  callback 0x1d47b0, and the neighbour search 0x1c76c0 split out of `FindTraversableNeighbor`.

Settled removed rows (102 in the first pass, 28 in the second) are mostly inlined library code
(compressed pairs, iterator constructors, swaps, vector constructors, the point accessors), the
visibility maps, and the v15/v18 action formats. Also gone: `dummy_cell`, `PostProcess`,
`UpdateTurnAngles`, the static `GetClosestDir` helper, `PNT3D::operator=`, the float form of
`CAiMaps::GetAltitude`, `CAiMapLocVec::ComputeLength` (inlined into `CreateGraph`) and
`CAiMap::ComputeLineVisibility(loc, point, flag)`.

Placement for the user:

- The block 0x1cf3c0-0x1d0b50 sits where SOCOM 1's ai_vismap.cpp was, but holds ai_mapdata
  templates (`sort<name>` and helpers, `remove_copy_if<route>`, the route assignment, the link
  erase). No file-name string was found for it; it belongs with ai_mapdata.cpp unless the user
  wants a file of its own. ai_vismap.cpp has no SOCOM 2 code.
- 0x1b9ec0, 0x1ba0f0, 0x1ba320, 0x1ba550 (map readers per file version) need names; they sit
  between the scanline vector code and `read_scanlines`, so ai_mapio.cpp.
- 0x1b3b10 (global vector setup, called from 0x243a50) sits in ai_astar.cpp's range.
- 0x1c7b90 `FindTraversableNeighbor` and its new neighbour search 0x1c76c0 sit among the
  `CAiMaps` functions (after the cell-distance helpers 0x1c75b0 and 0x1c7690, before
  `SetOccupied` 0x1c7bf0 and `SetRegionType` 0x1c7c80), not in the seal AI
  response code as in SOCOM 1 (seal_airesponse.cpp); the user decides their file.

## Still unsure

The second pass settled 95 of the 96 rows the first pass left here (see
[Second pass](#second-pass-apache-proto-check-g12)). One row is left:

- 0x1d4510 (new in the tool, 580 bytes, ai_mapwalk range). It is SOCOM 1's
  `CAiMap::GetCellCenter` 0x197640: the same calls in order, operations 0.775, and the call place
  in the HUD's `FindValid`. But the first pass's block holds 0x197640 with 0x4d1320 (a guess). The
  row waits on the coordinator taking the proposed correction (`0x1d4510 0x197640`,
  `0x4d1320 new`).

The other proposed correction to a first-pass row is not tied to a list row: `removed 0x197020`
should be `0x1b3260 0x197020`, and `removed 0x19e7e0` replaces the tool's exact pair 0x1b3260 /
0x19e7e0.

The first pass's leads were followed up:

- `CAiMaps::GetCell` and `GetBilinearAltitude` are confirmed.
- `SetOccupied`, `GetBoundary` and `CAiMaps::ComputeLineVisibility` pair with 0x1c7bf0, 0x1cbd30
  and 0x1d6590.
- The float `GetAltitude` 0x19a500 is gone.
- `FindLookLoc` pairs with 0x1d7460.
- 0x1d7440 is `CPnt3D::operator=` (0x1a9ef0).
- 0x1cec90 / 0x19f130 is wrong.

## Findings outside these lists

- **The hint about 0x2734c0 is rejected as stated.** 0x2734c0 is SOCOM 1's
  `CAiCone::ContainsPoint`; no SOCOM 2 function starts at 0x2734c0. In SOCOM 2 its seven callers
  inline it (only `CPnt3D::Sub` remains at its call places), except `CZProjectile::GetDamage`,
  which calls 0x3847f0. 0x3847f0 calls `CZAmmo::GetExplosionRadius`, `tan` and double-precision
  helpers and sits next to `GetDamage`: it is a projectile helper, so the tool's pair 0x3847f0 /
  0x2734c0 is wrong. Proposed rows for the projectile module's checker: 0x3847f0 `new`, 0x2734c0
  `removed` (inlined).
- **Rows settled here whose SOCOM 2 copy lives in another module's code:** 0x31f940
  (`CAiMapLoc` copy constructor, next to `CSealUnit::IssueCommand`), 0x4d1320 (`GetCellCenter`
  copy in the HUD line-map code; the second pass proposes 0x1d4510 instead), 0x1cb760 (`CAiMapLoc(unsigned, unsigned, unsigned)` next to
  `GetInterpolatedShadow`), 0x329e70 and 0x286d10 (CSealCtrlAi and pickup code, the tool's zAI
  owner is wrong).
- **Callers outside zAI** of new zAI code: 0x325f00 (calls 0x1b1f60), 0x326150 (calls 0x1c9f20),
  0x243a50 (calls 0x1b3b10), 0x4ee540 (calls 0x1b0810), 0x33da50 (builds the `CAiEvent` member of
  the `CSealCtrlAi` constructor).
- `CAiSFollow::Tick` (0x32ed50) absorbs SOCOM 1's `FollowTick` 0x2f3590: it calls `ExtendPath`
  and `CAiMaps::SmoothPath`.
- The second pass's leads for the zSeal and HUD checkers are listed at the end of
  [Second pass](#second-pass-apache-proto-check-g12).

## How the tool did

| class | rows | right | wrong | left |
|---|---|---|---|---|
| exact (flagged) | 6 | 3 | 3 (0x1b3af0, 0x1c9f20; second pass: 0x1c7f20) | 0 |
| deviating | 180 | 168 | 12 (0x1b3a40, 0x1b63c0, 0x1b6ce0, 0x1b6d00, 0x1b8480, 0x1b8550, 0x1c8200, 0x1ccec0; second pass: 0x1c7df0, 0x1cd870, 0x1cec90, 0x1d7440) | 0 |
| deviating (weak) | 20 | 20 | 0 | 0 |
| unsure | 35 | 18 | 17 (0x1af3b0, 0x1b1930, 0x1b3210, 0x1b4310, 0x1b9d20, 0x1bb250, 0x1bb540, 0x1bca00, 0x1c2d30, 0x286d10, 0x329e70; second pass: 0x1c7690, 0x1cb7d0, 0x1cd790, 0x1cd7d0, 0x1cd880, 0x1d6690) | 0 |
| new | 125 | 88 (one settled by `apache-proto-check-g5`) | 36 missed pairs | 1 (0x1d4510) |
| removed | 147 | 107 | 40 missed pairs | 0 |

Final figures after both passes (the second pass settled 1 exact, 22 deviating, 3 weak, 7 unsure,
37 new and 25 removed rows).

- Sample: 15 sampled rows, 14 confirmed, 1 wrong (0x1cec90, second pass).
- Cross-check: all 314 committed pairs of the module were compared by call places, calls,
  vtable slots and registrations. 82 sit at or above the line: 67 agree, 6 are wrong (above), and
  9 have no evidence of that kind (of these the second pass found 0x1b3260 / 0x19e7e0 wrong and
  proposes a correction).
- Missed pairs: the first pass joined 26 pairs of a new row and a removed row, and 17 more pairs
  replaced a wrong tool pair. The second pass joined 6 (one across modules) and replaced 3.
- What the tool missed most:
  - code that changed its job or was split: `AbortPathPlan`, `Read`, `ValidateRoutes`, the
    `SmoothPath` family, the planners' `fcost`;
  - same-shaped library twins: swaps against destructor wrappers, the `ReadCellTable` names and
    actions twins, `clear` against `first`, one-instruction forwarders;
  - functions whose evidence is a call place in a removed SOCOM 1 caller, or a static-initialiser
    registration;
  - (second pass) the newer library's out-of-line iterator helpers, paired with SOCOM 1 accessors
    of the same shape (0x1c7f20, 0x1cd790, 0x1cd870, 0x1cd880, 0x1cec90), and functions that moved
    from one map class to the other (`ComputeLineVisibility`, `FindTraversableNeighbor`).
