# Stage 4: gamez/zSeal, part H1 (seal_sensors, seal_aiscan; FollowTick)

Part H1 of gamez/zSeal: the rows of `src/gamez/zSeal/seal_sensors.cpp` (20 deviating, 16 new,
the exact rest), `seal_aiscan.cpp` (2 deviating), their data rows, and what part H2 left in
`seal_aifollow.cpp` (FollowTick and the three new functions: written up in H2's note,
`stage4-zSeal-h2.md`, section "Part H1: FollowTick and its helpers"). The other parts' notes are
`stage4-zSeal.md`, `-b` .. `-g`, `-h2`. Worker `socom-release-stage4-w50`, 2026-12-10.

Second agent: `socom-release-stage4-check-k48`, 2026-12-10: no source fault; every changed and new function of seal_sensors.cpp and seal_aiscan.cpp read in full beside the release (none covered by script only), the layouts read by the two files confirmed with a probe, constants read as bytes; one earlier settled data row corrected (init$2658 is 0x48df88, not 0x48df80), 14 data pairs and 2 owners settled, three corrections to this note entered: matches the release.

Method: part F's / H2's helpers (`L.py`, `d.py`) copied to `build/release/stage4-w50`; every
deviating pair diffed with the offsets folded, the release read in full where the diff was more
than an offset shift (PreTick, SensorPreTick x2, OnSetTargetVisible x2, SensorTick,
ComputeVisibility, UpdateViewCone, PerturbAimVector, EnemyCallout, PostTick, ScanTick,
SetDefaultLookParams); data users found by an xref scan of the release (`xref.py`). Ghidra not
needed.

## Layouts

No change to CZSealBody, CZKit, CSealCtrl, CSealUnit, CSealCtrlAi, CAiTarget. Their members
read here, all in written layouts: CZSealBody `m_zoom_range` (+0x164), `m_aim_point` (+0x10f8
(release)), `m_concealment` / `m_concealment_frame`, `m_invisible` / `m_inwater` (+0xf84 bits 4
/ 23), `m_hostage_anchor` (+0xde0), `m_stats` (+0x4d0); CSealCtrl `m_aware` (+0xc0),
`m_goal_pos_valid` (+0x170 bit 0), `m_goal_pos` (+0x180); CSealCtrlAi `m_dicipline` (+0x630),
`m_no_target_range` (+0x5d4), `m_mode` (+0x3b8); CEntity `m_check_player_collision` (+0xdc bit 6),
`m_team` (+0xc4); CMission's `AI_PARAMS` (weather_factor, light_scale / light_inside /
shadow_scale, nosnooze_limit; `m_timer` +0x60); CZNetwork `m_bNetwork` (+9); CCompassAnchor
`m_type`, `m_setup`. Methods added to declarations: `CZSealBody::GetConcealment(bool)`,
`CSealCtrlAi::CheckFollowFireLane(u8)`; `CSealCtrlAi::EnemyCallout(CEntity *, CEntity *)` (was
`const CTarget *`).

| type | change | evidence |
|---|---|---|
| CAiRange (seal_ai.cpp -> zseal.h) | moved to zseal.h unchanged; new member `GetIndex` 0x2c4600; `scan_range`, `look_range` and `ai_skill_scale` (0x48ca08) made extern there | PostTick moves the two windows (0x2c4540 .. 0x2c45dc), ScanTick reads the first (0x2f8958) |
| CSnoozeBubble (seal_sensors.cpp, new, guess: every name) | +0 m_dist, +4 m_dy, +8 m_result, +9 m_valid, +0xc m_height, +0x10 m_low, +0x14 m_rangeSq, +0x18 m_pos | PreTick's two stack records (sp176, sp224), Init 0x2c5370 |
| seal_sensors.cpp file statics (new) | `viewer` (0x521630), `viewer_eye` (0x521634), `viewer_eye_valid` (0x521640) | SensorPreTick x2 set them, _GetTargetPerception reads the eye |

## Deviating (seal_sensors.cpp)

| release | prototype | function | change |
|---|---|---|---|
| 0x2bf920 | 0x2afbc0 | PerturbAimVector | weapon accuracy 1 in STATE_DEPLOY, else GetWeaponAccuracy(item, range, false), clamped 0.25 .. 1; standing no longer x0.9; own accuracy x discipline; x skill scale squared |
| 0x2bfb10 | 0x2afd40 | CAiWepHint::GetWeaponAccuracy | the bool doubles (static 2.0, 0x48e044), result clamped 0 .. 1 |
| 0x2bfbd0 | 0x2afdb0 | CSealCtrlAi::UpdateViewCone | source unchanged (offsets) |
| 0x2bfcd0 | 0x2afeb0 | CSealCtrl::UpdateViewCone | zoom = the body's m_zoom_range, narrowing only above 1 (static 1.0 0x48e03c); the cone points at m_aim_point |
| 0x2bfe90 | 0x2affe0 | ComputeVisibility(di, node) | compiler only (sqrt.s inline) |
| 0x2c0570 | 0x2b06b0 | ComputeVisibility(di, target) | the hard one: below 30 the line's value; a moving AI team mate's factor (a static 1.5 clamped in place to 1); fog blend 1.1 / 0.9 by fog x the viewer's zoom; out of sight / by concealment (GetConcealment); weather blend; cover always (prone 100 / 5 / zero-range x cover, crouched 10 / zero-range x 0.25 .. 1, standing 2); x2 when partly seen; clamp 0 .. 1 |
| 0x2c12c0 | 0x2b0b40 | RegisterCanSee | source unchanged (GetTargetPosW's vtable slot) |
| 0x2c14a0 | 0x2b0d20 | CSealCtrlAi::SensorTick | source unchanged |
| 0x2c1610 | 0x2b0e90 | EnemyCallout | takes the entity; a NULL listener calls at random from the table 0x48cb38 as an event; no Output |
| 0x2c1860 | 0x2b10f0 | CSealCtrlAi::NotifyTargetDown | source unchanged (PlayAiSound's new argument) |
| 0x2c1880 | 0x2b1110 | CSealCtrl::SensorTick | ComputeThreat 0.1 base / 0.3 / -1 / x0.9 unit-shared (the call of IsTargetSeenByOther 0x2e0c10 at 0x2c1c10); enemies counted when known or hostile; buddies only team mates; no m_aware store; gain = skill scale x0.95 for team 2 x awareness blend 1 .. 1.5 |
| 0x2c2150 | 0x2b1910 | CSealCtrl::OnSetTargetVisible | a seen enemy: unit Notify 0; outside a network game an escortee's hostage anchor (type 4) switched on |
| 0x2c2300 | 0x2b1980 | CSealCtrlAi::OnSetTargetVisible | the hard one: IsTargetValid; EnemyCallout(entity); startle event type 3, 0.5 s, options bit 31 + 4 within 150 else 8, push 0; the seen seal's m_stats.IncrTimesSeen; becomes hostile within 150 or with the weapon up; a targeted target's sighting time in CTarget::m_aware and its untargeting after 5 s; ComputeThreat as SensorTick (the call of IsTargetSeenByOther 0x2e0c10 at 0x2c2a30); an unreachable chance callout kept (ELF: its flag is never set) |
| 0x2c2c10 | 0x2b20b0 | CSealCtrl::SensorPreTick | the eye stored; an AI team mate within 10 of the player's 1 s path ahead: CanPushAiState(AVOID, 0), SetAvoid, PushAiState(AVOID, 0) unless on top, InitAvoid, m_setup |
| 0x2c3020 | 0x2b21e0 | CSealCtrlAi::SensorPreTick | LookAroundTick; the eye; nearest enemy range into m_no_target_range; awake AI within 100 sets m_check_player_collision; CQB push 0, its victim; no AVOID; SetTarget(NULL) when the target left the list; grenade tests reordered (see the mark); EVENT 2, GRENADE 0; flinch look 0.75 + delay (static 0x48df94) |
| 0x2c3c50 | 0x2b2ca0 | _GetTargetPerception | GetNeckPosW for the cone and the line's tip; the line's tail is the stored eye |
| 0x2c4340 | 0x2b33b0 | PostTick | the two entity windows move on (6, 1) over CEntity::m_list |
| 0x2c4910 | 0x2b3880 | PreTick | the hard one: the snooze pass rewritten (bubbles around the player and unit 3's leader, two sorted lists, nosnooze limit, refresh countdown 3) |
| 0x2c5680 | 0x2b3e40 | CDiPool::~CDiPool | _free line tag 348 (299); __sinit's _malloc tag 329 (280) |

`__sinit_seal_sensors.cpp` 0x484990 (no fence): the colours (see "Map rows believed mispaired"),
the new statics' zero stores, the _malloc tag.

## Deviating (seal_aiscan.cpp)

| release | prototype | function | change |
|---|---|---|---|
| 0x2f8930 | 0x2e3bf0 | ScanTick | outside the window scan_range with no look flag: no scan (the window counts); r_min / r_max 0.05 / 0.25 (were 0.25 / 1.0) |
| 0x2f9400 | 0x2e4660 | SetDefaultLookParams | jump table 0x46ebf0 by the release's AI_LOOK; scan angle and period drawn once; EVENT flags 5; 6 and the new 8; the look stored when changed |

## New functions (seal_sensors.cpp)

0x2c0cc0 `CZSealBody::GetConcealment` (guess, sheet 2 row 372), 0x2c0e40 `SampleCellCover`
(guess, row 373), 0x2c4600 `CAiRange::GetIndex` (guess, row 374), 0x2c5370
`CSnoozeBubble::Init` (guess, row 380); compiler-made (the port's std::list stands for them, no
definition): 0x2c52c0, 0x2c52d0, 0x2c52e0, 0x2c52f0, 0x2c5300, 0x2c53b0, 0x2c5460, 0x2c54e0,
0x2c5630, 0x2c5640, 0x2c5650, 0x2c5660 (rows 375 .. 387).

## Pushes (flags word, from the release's a2)

CSealCtrl::SensorPreTick AVOID 0 (0x2c2f34; CanPushAiState 0 at 0x2c2ec0); SensorPreTick CQB 0
(0x2c33c8), GRENADE 0 (0x2c39e0), EVENT 2 (0x2c3a4c); OnSetTargetVisible EVENT 0 (0x2c24c0).

## Statics and data

New, marked: 0x48e044 / 48 (GetWeaponAccuracy), 0x48e03c / 40 (UpdateViewCone), 0x48dff4 .. 0x48e038
(ComputeVisibility), 0x48dfcc / d0 (GetConcealment), 0x48df3c / 40 (ComputeThreat),
0x48df7c (guard 0x48df80), 0x48df94 / 98 (SensorPreTick), 0x48df9c .. 0x48dfa8 (CSealCtrl's),
0x48deb4 .. 0x48df10 (PreTick), 0x48df14 .. 0x48df20 (PostTick), 0x48cb38 (callout table),
0x48cb4c .. 0x48cb5c, 0x48cb80 .. 0x48cb94 (clamp constants), 0x48e04c (the list's allocator),
0x521600 .. 0x521640 (colours, viewer, eye). Removed, marked: snooze_rate, snoozer_sleep_radius,
snoozer_wakeup_radius, debug_snoozer (and guards), AVOID_THRESHOLD, surprisedRange, v_min, v_max,
nominal_time_base, @3894, @4401, @4790, @4791, the two RTTI rows. Moved, not removed (the second agent's settled pairs): ff_min 0x48dffc (1.1, was 0.5) and its guard 0x48e000, ff_max 0x48e004 (0.9, was 1.0) and its guard 0x48e008; ComputeThreat's init$localstatic6 0x48df38, init$localstatic16 0x48df68, threatVerticalFactor$localstatic17 0x48df6c (0.5 in both) and init$localstatic18 0x48df70; @3117 0x48cb90 and @3118 0x48cb94 (PerturbAimVector's final clamp); vis_rate_see 0x48cb34; the colours _colorEntNoBlock 0x521600 and _colorPlayerNoSee 0x521610. Value changes on exact
rows: snoozer_height 300 (was 50), r_min / r_max.

Strings / tables compared: the callout table 0x48cb38 (new), the jump table 0x46ebf0 (new),
the error string 0x46b630 inside __RTTI__11CParticleEx's row, "seal_sensors.cpp" 0x46b650 (@5784,
the same); every gp constant pair of the clamps read from the release (`elf.py`).

## Touched outside the part's files

- seal_ai.cpp (part F3's third, unworked): CAiRange's class body moved to zseal.h; `scan_range`,
  `look_range`, `ai_skill_scale` lost `static` (marks unchanged, comments say why).
- zseal.h: CAiRange, the three externs, GetConcealment, CheckFollowFireLane, EnemyCallout's
  first parameter.

## Other notes this finishes

stage4-zAI.md:228; stage4-zNode.md:152; stage4-zSeal.md:52, 302; stage4-zSeal-f1.md:174 (the
skill scale readable); stage4-zSeal-f2.md:198-199, 266-268, 303, 320; stage4-zSeal-g.md:144-147,
299-300; stage4-zSeal-h2.md:130-140, 149-150.

## For other parts

- seal_ai.cpp (F3): `CSealCtrlAi::AiStateIs(AI_STATE, u32 mask)` 0x275ed0 is inline in
  ComputeVisibility until written; `ai_skill_scale` can now replace seal_aievent.cpp's stand-in
  1.0 (stage4-zSeal-g.md:244). Done with zSeal (2026-12-10): seal_ai.cpp:AiStateIs(state, mask); seal_aievent.cpp:EventTick.
- AI_LOOK release numbers used here: 0 (FollowTick's two looks, SetDefaultLookParams' look-
  around), 4 (EVENT), 5 (FRANTIC), 6 (guess: TARGET), 7 (BUDDY), 8 (new 15 degree scan), 9.

## Reads of other parts' classes

None left as offsets.

## Map rows believed mispaired

- vis_rate_see 0x475054 (removed): the same 1.0 at 0x48cb34 inside vis_rate_max's row.
- _colorEntNoBlock -> 0x521600 (not 0x521614), _colorPlayerNoSee -> 0x521610 (not 0x521624);
  0x521620 a new colour; 0x521630 / 0x521634 inside _colorPlayerNoSee's row are new statics.
- ff_min / ff_max (removed) and init$2982 -> 0x48e000: the fog blend's two statics moved
  (0x48dffc / 0x48e004).
- AWARE_THRESHOLD 0x48df84 with its guard at 0x48df88; the map's old pairing of init$2658 with 0x48df80 (the guard of the
  new 0x48df7c) is replaced by the second agent's settled row 0x48df88.
- @3117 / @3118 (removed) -> 0x48cb90 / 0x48cb94.

## Behaviour risks for stage 5

- The snooze pass is new code (two sorted std::lists); AIs near the player or the unit 3 leader
  never snooze; the aware counters refresh 3 frames after a pass.
- Sight lines start at the viewer's head and end at the target's neck; concealment, weather and
  light now matter (light from CWorld::GetLightLevel).
- Team mates in the player's path step aside (STATE_AVOID pushed by the player's controller).
- The tanf of CheckFollowFireLane's static is folded by GCC at compile time.

## Corrected on the way, not release changes

None. (Seen, not changed: the `_color*` statics are float colours in both executables, 127 / 1.0
words; the source keeps them as unused int arrays.)
