# Stage 4: gamez/zSeal, part F1 (seal_ai.cpp, release 0x25f050 .. 0x2676d0; CSealCtrlAi's layout)

Part F1 of gamez/zSeal: the first third of `src/gamez/zSeal/seal_ai.cpp` by release address
(0x25f050 .. 0x2676d0: 23 deviating, 29 new, 4 exact), the removed 0x259230, 0x259240, 0x25ab70,
0x25ab90, their data rows, and in `zseal.h` the complete release layout of CSealCtrlAi. Workers
`socom-release-stage4-w40` (the layout and about half of the rows) and `socom-release-stage4-w42`
(the rest: FindDeployLoc and its callback, OnSeeCorpse, the Ticks of CAiSPursue, CAiSAnimate,
CAiSGrenade and CAiSDeploy, SetReturnVelocity and the grenade callbacks), 2026-12-05. Every row
of the range is written.

Second agent: `socom-release-stage4-check-k41`, 2026-12-10: no fault in the code of any function read in full (the grenade, pursue, deploy and animate ticks, FindDeployLoc, OnSeeCorpse, the action state, the fire parameters, the stuck record); CSealCtrlAi's layout by 847 `this` accesses at 129 offsets, against the port compiler's, and the state classes' sizes from their allocations; corrected and rechecked: a Dump override the release no longer has, a missing jump-table mark, the look-around flag's setters, a folded sum the release makes at run time; five statics re-paired: matches the release. Open for the data lane: the map classes `__vt__11CSealCtrlAi` exact although its word +0x68 now names CSealCtrl::Dump (the override 0x269430 is removed); the header says so in a plain comment until the tool classes the row deviating.

Second reading: `socom-release-stage4-check-k55`, 2026-12-11 (the 13 functions the first checker covered by script only, each read in full beside the release): one behaviour fault: CAiSRescued::SetExtractValve missed the release's new store of option bit 31 (0x261194 .. 0x2611a4 (release)); every other function matches; corrected by the coordinator and rechecked by `socom-release-stage4-check-k57` (RECHECK k57: CLEAN).

Method: part E's helpers copied to `build/release/stage4-w40` (`dr.py` folded diffs, `ls.py`,
`rng.py` (accesses by displacement and address-of over the AI functions), `fw.py` (the masks on a
word), `spell.py` (the float spelling)). The layout from the constructor 0x275350 against
0x26b1c0, the offset pairs of every paired CSealCtrlAi / CAiS* function (`offs.py`), the bit masks
of +0x280 and +0x3f0 in all functions, the allocation (`li a0,1680`). Ghidra not needed.

## Layouts

### CSealCtrlAi (0x5d0 bytes of members, 1488 allocated; release 0x688, 1680 allocated)

| prototype | release | member | evidence |
|---|---|---|---|
| +0x240 .. +0x288 | same | m_holdCover .. m_stance_delay | ctor; the pairs |
| +0x280 bits 13-31 (`m_unused : 19`) | bit 13 `m_do_lookaround`, bit 14 `m_unknown_14`, bit 15 `m_deep_sleeper`, `m_unused : 16` | ctor clears 13 and 15 alone (`and -33`, `and -129` on +0x281, 0x275794, 0x27580c) and bits 16-31 (`sh zero,642`); InitAiBrain sets 13 (0x274be4 .. 0x274bf0) and clears 15 (0x274b10); CAiSBreach::OnSignal 0x2ec8f0 clears 13 on signal 0 (0x2ec97c) and sets it on signal 1 (0x2eca0c); LookAroundTick runs only while 13 is set (0x2604b0); bit 14: no access anywhere (corrected by part F2 after F1's checker) |
| - | +0x28c (112) | `AI_LOOKAROUND m_lookaround` (new type: cell, range 15, threshold 7, index, counts[2][8], cells[8]) | ctor 0x27537c .. 0x2753ec; LookAroundTick `addiu s5,s0,652` |
| - | +0x2fc (44) | `CAiStuck m_stuck` (new type: start, value, level, frame, mode, cell, other seal, flag, point) | Update / Reset 0x260070 / 0x260410; ctor 0x2753f0 .. 0x275414; CheckStuck; seal.cpp's three calls |
| - | +0x328 (12) | `u8 m_unk_328[12]` | no access in any function that reaches a CSealCtrlAi |
| +0x28c .. +0x29c | +0x334 .. +0x344 (+0xa8) | m_peek_goal, m_peek_timer | PostTick, Tick |
| +0x29c (96) | +0x344 (100) | m_fire_params: AI_FIREPARAMS grew 4 (below) | reset / setup |
| +0x2fc .. +0x324 | +0x3a8 .. +0x3d0 (+0xac) | m_reaction .. m_lastPos (m_mode +0x3b8) | SetAiMode, DoReaction |
| +0x324 (12) | +0x3d0 (20) | m_stateStack: CAiStateStack has two new members (zai.h) | ctor 0x2754cc (stores through the stack's base); UpdateStackFlags 0x2eeba4 |
| +0x330, +0x334 | +0x3e4, +0x3e8 | m_stateTimer, m_stateFlags | StateTick, CanPushAiState |
| +0x338 `m_ladder_state` (byte) | removed | - | no byte access; the release keeps the climb in the two words below |
| - | +0x3ec | `CAiMap::action *m_ladder_action` | PathFollowTick 0x26da04 (GetCellAction), LadderClimbTick 0x26f690 (GetLadderByIndex of its index) |
| - | +0x3f0 | `u32 m_ladder_flags` (masks, lw / sw only: 1, 2, 4, 8 / 0x10, 0x20, 0x80, 0x80000, 0x100000) | PathFollowTick 0x26d9fc, LadderClimbTick, SetAiMode 0x2708c8 .., ctor `and 0xffff0000` |
| +0x33c .. +0x5cc | +0x3f4 .. +0x684 (+0xb8) | m_task_anim .. m_awareTimer | ctor, every pair (offs.py) |

The vtable `__vt__11CSealCtrlAi` (0x4722d0 / 0x489c30 (release), 168 bytes) pairs, but CSealCtrlAi
no longer overrides `Dump`: word 26 (+0x68) is `CSealCtrl::Dump` 0x2735b0 (release), as in
`__vt__9CSealCtrl` (the prototype's `CSealCtrlAi::Dump` 0x269430 is a removed row). Part F2 removed
the override (declaration in zseal.h, definition in seal_ai.cpp with the removed mark under its
fence) and marked the vtable (found by F1's checker).

For later parts: seven state-class vtables are deviating with no mark and need an owner
(CAiSRescued, CAiState (seal_airesponse), Pursue, Animate, Grenade, Deploy, Action); see part F2's
note for those it marked. Done with zSeal (2026-12-10): the seven tables marked (parts F2, G).

### Other types

| type | change | evidence |
|---|---|---|
| AI_FIREPARAMS (zseal.h) | new `f32 m_throw_time` +0x54 (the throw's flight time); m_timeout +0x58, m_stance +0x5c, m_flags +0x60; 100 bytes | reset 0x266bd4, setup 0x266954, ComputeThrowFireParams 0x266200 |
| CAiStateStack (zai.h) | new `s32 m_allowed_mask` (+0xc, -1) and `u32 m_state_mask` (+0x10, 1 << state), inline ctor | ctor 0x2754cc; UpdateStackFlags; FindAiState 0x2ef5f0; CanPushAiState 0x2ef6ec |
| CAiSDeploy (zai.h) | from +0x24; m_unk_40 removed; new `f32 m_unk_54` (+0x54) and `f32 m_lase_timer` (+0x58, ClearTimer's timer); m_travel / m_unk_60 stay at +0x5c / +0x60; 100 bytes; new override CanPushAiState | OnSignal 0x265c90, Tick's accesses |
| CAiSAction (zai.h) | from +0x24; new m_tries +0x38, m_loc +0x3c, m_done_count +0x40, m_animset +0x44, m_anim +0x48; six new overrides | Tick 0x266be0, OnSignal 0x2673e0, OnNotify 0x2675c0 |
| CAiSAnimate (zai.h) | m_anim a half word +0x24, m_mode +0x26 (the PushBlend's int argument now; no end test reads it), m_until +0x28 (OnSignal sets it, nothing reads it), new m_limit +0x2c; new `std::list<AT_CALLBACK> m_at_calls` +0x30 and `std::list<SPAN_CALLBACK> m_span_calls` +0x3c (MW lists, 12 bytes each: size, end node; the record from node +8); 72 bytes (stage4-zAI.md: 52 -> 72) | OnSignal 0x2629b0, Tick 0x262720 (the loops 0x262800, 0x262868), the pushes in CAiSGrenade::Tick 0x263e54 / 0x263eec (inserts 0x2770c0, 0x2772f0) |
| CAiSGrenade (zai.h) | the members 4 bytes lower (CAiState); new u8 `m_return_set` +0x3d, `u32 m_unk_40[3]` +0x40 (no access seen), `CPnt3D m_return_dir` +0x4c, `CPnt3D m_return_vel` +0x58; the release's phases renumbered (m_next 4 kick, 5 throw back, 6 hide); static callbacks GrenadeThrowCallback .. GrenadeReleaseCallback; port helper GetProjectile | SetReturnVelocity 0x264600 (stores at +0x3d, +0x4c, +0x58), the callbacks (read +0x24, +0x2c, +0x58), Tick (+0x34, +0x3c) |
| CAiRange (seal_ai.cpp, new) | a 6-word window of entity indices; four statics 0x51ff20 .. 0x51ff80 | Init 0x260860, __sinit 0x483bc4 .. 0x483c40 |

zai.h: CAiState's three new base virtuals were already there (zAI); the AI_LOOK numbering was
not changed (see below).

## Functions

Deviating, done: reset 0x266af0, setup 0x266830 (is_throwtype; launcher items 142, 143, 171-179),
is_throwtype 0x2667f0 (120..126), UpdateThrowFireParams 0x266250 (re-aim without tracking,
ClearLook 9), ComputeProjectileFireParams 0x266380 (target point; the arc elevation searched in
0.025 steps, up to 10, `_close_enough(h, 0, 10)`; flag 0x4000000; item 11), ComputeThrowFireParams
0x265e10 (hand (6, 14, 0) static; throw noise for non-navy seals by the skill scale 0x48ca08;
flight time), CAiSDeploy::OnSignal 0x265c90 (weapon state 2, lase timer; signal 2 new),
CanDeployItem 0x265b90 (source unchanged), CAiSAction::OnSignal 0x2673e0 and Tick 0x266be0
(rewritten: first-tick cell, re-routes, creep mode, CanUseAction, the anim kept by the state, phases
8 / 9), CAiSRescued Tick / SetExtractValve / OnSignal (DeleteHostageAnchor at 0x261240),
ChooseLookDir 0x261290 (direction list, five near a point, no bonus), CAiSPursue GetStatus /
OnSignal, CAiSAnimate::OnSignal, CAiSGrenade::OnSignal (offsets only).

New, done: 0x25f050 / 0x25f0a0 / 0x25f0b0 (CAiState's inline bases in zai.h; marks in
seal_ai.cpp), PushEventState 0x25f0c0, CheckStuck 0x25fbf0, CAiStuck's GetElapsed 0x260040,
Update 0x260070, UpdateCell 0x260160, UpdatePos 0x260270, UpdateSeal 0x2602e0, Reset 0x260410,
LookAroundTick 0x260430, CAiRange::Init 0x260860, CAiSDeploy::CanPushAiState 0x265e00, CAiSAction
GetStatus 0x267330, OnNotify 0x2675c0, CanAccept 0x267650, CanCheckStuck 0x2676b0, CanAttack
0x2676c0, CanPursue 0x2676d0. Names: approved-names rows 87-106 without guess; the sheet-2 names
(CAiStuck's methods, LookAroundTick, Init) and every new member / type name are guesses.

Removed: HasSniperRifle 0x259230, InGuardRegion 0x259240 (inlined: bodies inline in zseal.h,
removed marks under their fences; callers kept); 0x25ab70 / 0x25ab90 (out-of-line copies of
CEntity::IsAlive / CTarget::GetEntity, no fence in seal_ai.cpp: nothing to do).

## The second worker's rows (w42)

Method: w40's helpers copied to `build/release/stage4-w42` (`dr.py`, `ls.py`, `refs.py`), plus
`mydata.py` (the srcmarks data findings referenced by these rows in either executable). Every Tick
read whole in the release with its jump table (@6620, @7244, @5862); the compare operands and
global-flag tests traced per branch.

New:
- 0x25f260 `FindDeployLoc` (approved row 91; zseal.h: a member `(from, to, CPnt3D *target,
  CAiMapLoc *dest)`, not static: OnCommand passes the controller in a0, the body never reads it):
  both points on the maps, the far point's cell inside (CAiCell::m_inside), the near one's not;
  CAiMaps::WalkLine (0x1a53f0) with the 28-byte DEPLOY_WALK; on success the target is the last
  point outside and the cell the fourth one walked (or the start cell), then stepped one cell
  back toward the near point (GetClosestDir + 4), else one forward, when walkable (GetNeighbor);
  otherwise false with the far point and the NEAR point's cell (as the ELF: `dest = from_loc`).
  WalkLine's answer ignored. seal_command.cpp's waiting call made real (see below).
- 0x25fa70 `_check_goto_cell` (guess, sheet 2 row 333): stop at the first cell on the far
  point's side; before it keep the point, the fourth cell is the deploy cell.
- 0x2608c0 `OnSeeCorpse` (row 93): see its mark. It pushes STATE_EVENT (kind 6, options 0x32
  and 1), not STATE_CORPSE; a recent kill by a living seal looks at the killer and waits
  1 + 2 x (time dead / 5) (CAiSEvent +0x4c, m_timer); else the event is named "on_corpse"
  (CAiSEvent::SetName 0x2fccb0 and its +0x59 name are seal_airesponse.cpp's: the call waits). Done with zSeal (2026-12-10): seal_ai.cpp:OnSeeCorpse (SetName).
  Half the time PlayAiSound(64, true). The target test is IsTargetValid (waits; the alive flag). Done with zSeal (2026-12-10): ai_target.cpp:CAiTarget::IsTargetValid.
- 0x2629a0 / 0x264240 `GetSelf` (rows 94 / 95): out-of-line end() of the anim callback lists;
  the port's std::list stands for them (marks only, no definition).
- 0x264250 / 0x2643a0 / 0x264440 / 0x2644e0 (rows 96-99): CAiSGrenade statics: the throw (hand
  matrix, m_return_vel turned by the body's matrix, SetLaunch, owner), in the hand (SetPos), the
  grab (SetPosStill), the kick's release (from the instance's own translation).

Deviating:
- 0x261490 CAiSPursue::Tick: no task look while unseen (the whole block at 0x259b58 gone); the
  delay phase rewritten (a preset look / cover flag plans at once; under fire after any delay
  the flag is chosen by sight and it plans; else after 3 s the flag is chosen, plan next tick);
  every flag change sets option bit 31 (hold, panic, delay); the goto's stance coin through
  Rfloat(0, 1) (0x17d9a0); the under-fire test in float (was double); Debug lines removed.
  The search look is the release's look 5 (was AIL_FRANTIC 6): cast, see AI_LOOK below.
- 0x262720 CAiSAnimate::Tick: PushBlend(anim, m_mode, false); no end modes: the state lasts while
  its anim is the top blend; the one-shot calls (fraction reached: call, erase; false ends the
  state), then the span calls; with option bit 0 also until the state clock reaches m_limit.
- 0x262a10 CAiSGrenade::Tick: see its mark. Phases renumbered (13 -> 10); allowThrowbacks 1 (the
  prototype's throw-back code was dead); training above 0.8 chooses by distance (120), else a
  coin; SetReturnVelocity at the decision; kick / throw back as anim callbacks; the flee reach
  0.5 .. 1.2 x the radius by training, at least 200 for a navy seal; a navy seal stuck on the
  way (m_stuck level 2 / 4) gives up and adds 1 s to the fuse; the planning fuse stretch gone;
  option bit 0 marks a grenade another AI locked (phase 6 flees again past 1 s); awareness 3 at
  the grenade instead of the alert block; all Debug / Output gone.
- 0x264600 SetReturnVelocity: a new signature (grenade state, controller) -> true, static in
  zseal.h (guess: it could as well be a CAiSGrenade member); computes m_return_dir and
  m_return_vel (thrower: the distance as speed; else a free look direction with scatter at 200;
  x 1.6 along (0, 0.707, -0.707) to throw back, x 1.2 along (0, 0.5736, -0.8191) to kick); the
  fire-solution code, the launch and the owner change are gone from it (the callbacks launch).
  vScale / hScale are set and never read.
- 0x264ac0 CAiSDeploy::Tick: see its mark. Thrown 120 .. 126; option 0x40 (FindDeployLoc found
  a cell) skips the sight test and the walk watches only the stuck record (> 0.25 s drops the
  option); a prone seal rises to a crouch on setting off; flag 0x1000000 flattens fp's look
  direction; SetAiMode(4) in phase 5; m_unk_54 = fp.m_throw_time (so AI_FIREPARAMS +0x54 has a
  reader); the designator's lase time is CZKit::GetLaseDelay (0x2657dc, 0x26580c) with
  CZWeapon::RegisterTimer on m_lase_timer, which phase 9 counts up; a non-thrown item waits 7 s
  and gets SetItemAmmo(index, NULL, 2, 1); phase 8: option 0x80 clamps m_unk_54 to 0 .. 0.25
  into the projectile's m_nohit_time; the fire sound (11) moved to the end of phase 8.

String / table compares (brief 2026-12-04): the jump tables @5862 (exact), @6620 (10 + 2 zero
words), @6621 / @7244+0x30 (the inline is_throwtype, 7 entries all "thrown"), @7244 (12 cases,
same order); "Return throw grenade" @6611 (exact); "on_corpse" @3791 0x4690e0. Floats written
nine-digit with their words and read back from `seal_ai.s` (0x3eb33333, 0x3f060a92,
0x3e851eb8, 0x3f428f5c, 0x40533333, 0x3fe66666, 0x40066666, 0x3fcccccd, 0x3f99999a,
0x3f34fdf4, 0xbf34fdf4, 0x3f12d57c (as a 64-bit pair), 0xbf51b3d0; 1.3 + tb_timeToThrow folds).

AI_LOOK: not renumbered. Release uses seen in this third: 5 = the prototype's FRANTIC 6
(pursueSearchLook, Pursue phase 7), 3 = TASK 5 (Grenade phase 2), 8 (LookAroundTick, new),
9 (UpdateThrowFireParams), -1. Not enough to place 0, 1, 2, 6 (CORPSE and TARGET of the
prototype are 4 and 7 there); casts kept.

Doubts: what `m_unk_328[12]` is: not touched by these rows. m_do_lookaround (bit 13) is set by
InitAiBrain and by CAiSBreach::OnSignal (signal 1): until InitAiBrain is written (last third)
nothing in the port sets the bit, so LookAroundTick never turns the look; seal_aistate.cpp's
CAiSBreach::OnSignal follows. CAiSGrenade +0x40 .. +0x4b and the reader of m_return_set unknown. Done with zSeal (2026-12-10): seal_ai.cpp:InitAiBrain.
FindDeployLoc's member-vs-static form is a guess.

## Touched outside the range and file

- seal_ai.cpp outside the range (compile only, no marks): `m_ladder_state` renamed to
  `m_ladder_flags` in the ctor (InitAiBrain block, about line 1167), SetAiMode (about 2622) and
  LadderClimbTick (about 2730 .. 2874); the file-scope `ai_skill_scale` (0x48ca08) and the four
  CAiRange statics with their type near the top (marked).
- seal.cpp (part A's): PostComputeNextPosition names its argument `dT`, makes the two waiting
  calls real (UpdatePos on the first wall hit; UpdateCell on the repel, no push for an AI at
  stuck level 4); CollidePlayers' UpdateSeal call real; both marks reworded.
- zai.h: CAiStateStack, CAiSDeploy, CAiSAction, CAiSAnimate, CAiSGrenade (above); four of w40's
  comments there and six in zseal.h / seal_ai.cpp that srcmarks read as malformed marks reworded
  (w42).
- seal_command.cpp (part E's, w42): OnCommand DEPLOY's waiting FindDeployLoc call made real
  (`found = FindDeployLoc(source->GetPosW(), &source->m_aim_point, &deploy->m_target,
  &deploy->m_dest)` for every item but the satchel; the stand-in target copy removed); the mark
  there already describes it.
- zseal.h: FindDeployLoc's and SetReturnVelocity's declarations (the release's signatures).

## For the later thirds and other parts

- CSealCtrlAi's ctor / InitAiBrain (later third): the new members' release values (the inline
  ctors of AI_LOOKAROUND, CAiStuck and CAiStateStack already give them); `m_ladder_flags`
  replaces the ladder state (the unworked LadderClimbTick uses it as a state number); m_mode 7.
- LadderClimbTick 0x26f5f0: IsOnLadder at 0x26f734, the flag word's bits, m_ladder_action.
- `_look_ahead` 0x26f210 reads MAP_LINEWALK_STRUCT m_dir; LookAhead 0x26f020 (row 112) is needed
  by CAiSAction::Tick (waiting comment there). Done with zSeal (2026-12-10): seal_ai.cpp:LookAhead.
- InitAiBrain 0x274aec sets, GetDefaultRouteType 0x26978c clears m_ai_no_wallstop; InitAiBrain
  clears bit 15 and sets bit 13 too.
- PostSoundEvent 0x267f60, SetStanceTimer 0x269ed0, PlayAiSound's bool, CAiWepHint bits 14-31:
  the second third. `aiDeployList` 0x468fd0 (now {121, 122, 123, 126, 171, 173, 175, 152}) is
  not written here. Done with zSeal (2026-12-10): seal_ai.cpp (PostSoundEvent, SetStanceTimer, aiDeployList).
- Hostage anchors: Delete at 0x261240 written (this third); Delete 0x272090 / 0x273b54, Create(4)
  0x27207c / 0x274efc, Create(8) 0x274c84, Create(9) 0x274c98 are the later thirds'. Done with zSeal (2026-12-10): seal_ai.cpp (all seven anchor calls).
- CAiSPathRecover::Tick 0x2fb2e0 is seal_airesponse.cpp's (not seal_ai.cpp's): FindOpenCells.
- seal_airesponse.cpp: CAiSAvoid::SetAvoid 0x2fa470 (row 132) and SetAvoidGoal 0x2f9cb0 (row 131):
  UpdateSeal and CheckStuck wait for them (UpdateSeal reports nothing until then). Done with zSeal (2026-12-10): seal_aistate.cpp:SetAvoid / SetAvoidGoal.
- ai_target.cpp: IsTargetValid 0x300940 (UpdateThrowFireParams waits, the alive flag stands in). Done with zSeal (2026-12-10): ai_target.cpp:CAiTarget::IsTargetValid.
- AI_LOOK: this part uses the release's numbers as casts ((AI_LOOK)9 UpdateThrowFireParams,
  (AI_LOOK)8 LookAroundTick; AIL_DEPLOY 9 is the same in both; w42: (AI_LOOK)5 in
  CAiSPursue::Tick, (AI_LOOK)3 in CAiSGrenade::Tick). The enum was not renumbered.
- ai_target.cpp: IsTargetValid also waits in OnSeeCorpse and CAiSPursue::Tick (alive flag). Done with zSeal (2026-12-10): ai_target.cpp:CAiTarget::IsTargetValid.
- seal_airesponse.cpp: CAiSEvent::SetName 0x2fccb0 and its name member (+0x59) for OnSeeCorpse's
  "on_corpse"; CAiSEvent's release layout (m_timer +0x4c is written by OnSeeCorpse). Done with zSeal (2026-12-10): seal_airesponse.cpp:CAiSEvent::SetName.
- Later thirds: 0x2676e0 / 0x2676f0 (new rows past this range); CSealCtrlAi::ClearRoute (the
  release inlines it without Debug in the Grenade and Deploy Ticks: the port calls it);
  PlayAiSound's event bool (OnSeeCorpse passes true). Done with zSeal (2026-12-10): seal_ai.cpp (0x2676e0, 0x2676f0, PlayAiSound).
- A fault in seal_unit.cpp (part D's, not changed here): 0x2e9418 (release) reads
  CSealCtrlAi +0x598 bit 2, which is `m_target.m_target.m_visible` (CTarget +0x24 bit 2), not
  `m_target.m_targeted` (CAiTarget's own word); the same test stands in OnSeeCorpse and
  CAiSPursue::Tick here. Done with zSeal (2026-12-10): seal_unit.cpp (stage4-zSeal-e.md correction); ai_target.cpp:CAiTarget::IsTargetValid.

## Statics and data

New, marked: 0x48ca08 (skill scale), 0x48ca5c (10.0), 0x48ca68 (direction list), 0x48cee4
(25.0), 0x48db7c / 0x48db80, 0x48db8c .. 0x48dba0, 0x48dba4, 0x48dba8 .. 0x48dbb8, 0x48dca0 ..
0x48dcbc, 0x4692b8 .. 0x469310 (GetStatus strings and table), 0x51ff20 .. 0x51ff94, 0x520010 ..
0x520018. Removed: max_y$4397 / init$4398, @5233, @7574. Deviating: @6894 (is_throwtype's table,
7 entries), @7709 (CAiSAction::Tick's table).

w42 (named in the function marks): Pursue: @5856 .. @5859 removed. Grenade: @6605 .. @6610 and
@9210 removed; @6620 deviating (10 cases); tb_timeToParent$4684 0x475edc (0.21) is the new
0x48dc00 (0.26) with the paired guard init$4685 0x48dc04: the map lists a removed and a new row
for one static (mispaired, as the brief's 2026-12-04 batch-13 note says); new 0x48dc08 / 0c,
0x48dc10 / 14, 0x48dc40 / 44, 0x48dc48 / 4c, 0x48dc58 / 5c; tb_timeToThrow now 1.5 (was 0.56),
allowThrowbacks 1 (both values set in code; their rows are bss). SetReturnVelocity: vScale$4631,
init$4632, hScale$4634, init$4635 removed, now 0x48dbd8 / dc and 0x48dbe0 / e4 (the same
statics, unread); new 0x48dbe8 .. 0x48dbfc and 0x520020 .. 0x520038. Deploy: @7214 .. @7235
removed; @7244 deviating (12 cases and the inline is_throwtype's 7 at +0x30); new 0x48dbd0 / d4;
0x48ca60 is the constant 0.0 saturate's reference reads.
Rows the coordinator's list named that these rows do not use: @8740 (AnimSignal), @11755
(PreTick), _look$3310 / mmt_move$3307 (LadderClimbTick), stuckThreshold$3433 (PathFollowTick),
duckRange$3858 (GetDuckStance), 0x48ca00 (OnStunDamage), 0x48db74 / 0x48db78 (AcquireAiAware),
0x48ca0c (AcquireDatabaseHandles, CAiSScript::Tick), 0x48ca04 / 0x48cee0 / 0x48cee8
(seal_airesponse.cpp): the later thirds' and seal_airesponse.cpp's. Done with zSeal (2026-12-10): seal_ai.cpp, seal_airesponse.cpp.

## Lines of other notes this part finishes (for the coordinator)

stage4-zSeal.md:27-32 (the three seal_ai calls of PostComputeNextPosition / CollidePlayers; the
UpdateSeal one stays inert until SetAvoid exists), :33-35 (0x261240 only);
stage4-zSeal-e.md:24 and :98 (bits 13-14 split), :104 (CAiSDeploy's +0x40 word removed);
stage4-zSeal-d.md:170 (m_mode at +0x3b8: layout).
w42: stage4-zSeal-c.md:166 (GetLaseDelay in CAiSDeploy::Tick); stage4-zSeal-e.md:94
(FindDeployLoc; the PlayAiSound bool stays the second third's); stage4-followup-no-owner.md:55,
:82, :115 (CAiMaps::WalkLine has its caller 0x25f260).

## Behaviour risks for stage 5

- The stuck record now runs for AIs (UpdateCell / UpdatePos), but CheckStuck has no caller until
  the later thirds write PreTick; the seal-in-the-way level never arises (SetAvoid waits). Done with zSeal (2026-12-10): seal_ai.cpp:PreTick (CheckStuck); seal_aistate.cpp:SetAvoid.
- CAiSAction now keeps the action's anim itself and completes on the action's done count; the
  look-ahead re-route waits (LookAhead). Done with zSeal (2026-12-10): seal_ai.cpp:LookAhead.
- Thrown grenades: noise for non-navy seals; a different hand point; projectile arcs searched.
- seal.cpp: other code writes `0.0500000007f` for 0x3d4ccccd, which this toolchain compiles to
  0x3d4ccccc (seen in seal.s); not this part's lines (settled by the float audit).
- AIs now throw grenades back (allowThrowbacks 1) through anim callbacks that depend on the
  "Return throw grenade" and KickGrenade anims reaching 0.26 / 0.4 / 0.76; a grenade picked up
  is moved with SetPos each tick, no longer parented to the hand.
- Deploys: a found deploy cell is walked to without the 20 / 30 s give-up; the designator's lase
  time comes from CZKit::m_lase_delay; OnSeeCorpse has no port caller until seal_aievent.cpp's HandleEvent (its AIE_CORPSE case) is
  worked.

## Checks

- `python tools/release/srcmarks.py --check gamez/zSeal`: 907 before, 806 after (the remaining
  findings of this range are the rows under "Not done").
- Port: the whole sweep 243 of 243; link: exit 0, undefined 0, multiple 0.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`: ok.
- Floats: 0.0250000004f (0x3ccccccd), 0.707000018f (0x3f34fdf4), 0.0500000008f (0x3d4ccccd) read
  back from the compiled units.
- w42: srcmarks --check gamez/zSeal 806 before, 709 after: none for a row of 0x25f050 ..
  0x2676d0 or a data row they use, none for CSealCtrlAi's layout; --check gamez/zAI ok; audits
  ok; sweep and link: see the report.
