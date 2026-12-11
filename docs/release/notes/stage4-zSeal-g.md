# Stage 4: gamez/zSeal, part G (seal_aistate.cpp, seal_airesponse.cpp, seal_aievent.cpp; the AI state classes)

Part G of gamez/zSeal: the rows of `docs/release/function-map.tsv` owned by
`src/gamez/zSeal/seal_aistate.cpp`, `seal_airesponse.cpp` and `seal_aievent.cpp`, their data
rows, and the release layouts of the AI state classes these files own. Worker
`socom-release-stage4-w44`, 2026-12-10, who stopped with the rows under "Rows not done"; those
rows written by `socom-release-stage4-w46` the same day (see "Second worker" below): every row
of the three files is written now.

Second agent: `socom-release-stage4-check-k44`, 2026-12-10: four behaviour faults (HandleEvent's ENTITY case set option 8 always; CAiSScript::CanPursue waited 5 s where the release waits 3; CAiSFlee's scream was not posted as an event; CAiSEvent's look-around did not fall through) and two refinements of the port-only StateTick guard, corrected by a small worker (w49); a second reader, `socom-release-stage4-check-k45`, verified them and read in full the functions the first check had only scripted, finding one more (a suspended goto keeps its pursue phase 4), corrected and rechecked by `socom-release-stage4-check-k46`; the state classes' layouts against the port compiler's, all 22 vtables slot by slot, the state stack, every tick of the three files read in full, five jump tables and the 48 exact pairs by bytes, the compiled float words; four data pairs settled: matches the release.

Method: the helpers of `build/release/stage4-w43` copied to `build/release/stage4-w44` (`dr.py`
folded diffs of every deviating row, `ls.py`, `vtc.py` (vtables word by word)), plus `sites.py`
(every call of a function with its argument loads), `jt.py` (status jump tables with their
strings), `masks.py` (GetStateMask's constants), `mydata.py` (the non-exact data rows each of the
rows references in either executable), `offs2.py` (offset pairs per class). Ghidra not needed.

## Layouts

CAiState (zai.h, zAI's, 36 bytes) unchanged here. Its release table 0x489ab0, 13 slots before the
destructor: OnSignal +0x8, OnNotify +0xc (new), Tick +0x10, GetStatus +0x14, CanPushAiState
+0x18, CanSwitchAiState +0x1c, CanAttack +0x20, CanScan +0x24, CanPursue +0x28,
GetScriptResponse +0x2c, CanAccept +0x30 (new), CanCheckStuck +0x34 (new), the destructor +0x38
(the bases 0x25f050 / 0x25f0a0 / 0x25f0b0). Every state table of the family has that order; the
overrides of each are named in the table marks (seal_aistate.cpp above Create, seal_airesponse.cpp
above its first fence). New overrides written: CAiSScript OnNotify / CanPushAiState, CAiSBreach
CanAccept / CanPushAiState, CAiSRestrained and CAiSSurrender CanPushAiState.

Sizes from CAiState::Create 0x2efef0 (release) and the classes changed beyond "every member 4
bytes lower" (CAiState lost a word):

| class | prototype / release | release offset / member | evidence |
|---|---|---|---|
| CAiSBreach | 96 / 96 | members -4 (m_target +0x24 .. m_shout_timer +0x58); new `u32 m_unk_5c` +0x5c | OnSignal 4 clears it (0x2eca38), Tick stores / reads it (0x2eb870, 0x2ec394) |
| CAiSAvoid | 44 / 96 | m_avoid +0x24 (the other seal); `u32 m_unk_28[3]` +0x28 (no access seen); `f32 m_timer` +0x34; `CPnt3D m_dir` +0x38; `CPnt3D m_goal` +0x44; `CPnt3D m_goal_dir` +0x50; `s8 m_goal_type` +0x5c | InitAvoid 0x2f9ba0, SetAvoidGoal 0x2f9cb0, Tick 0x2f9910, OnSignal 0x2fa660 |
| CAiSEvent | 88 / 108 | members to m_start -4 (+0x24 .. +0x48); new `f32 m_wait` +0x4c; m_timer stays +0x50; new `f32 m_react_wait` +0x54; m_next +0x58; new `char m_name[16]` +0x59 | OnSignal 4 (0x2fcd5c ..), ComputeNextState 0x2fcc10, Tick (0x2fc444, 0x2fc6f4, 0x2fcbb8), SetName 0x2fccb0, OnSeeCorpse 0x260c84 |
| CAiSPathRecover | 200 / 264 | m_path +0x24, m_dest +0xc0; new `s32 m_counts[8]` +0xc4, `CAiMapLoc m_ends[8]` +0xe4, `s32 m_best` +0x104 | Create's CAiMapLoc loop 0x2f0330; Tick's FindOpenCells (a2 = this+0xc4, a3 = this+0xe4), 0x2fb7e0 |
| CAiSRush | 52 / 60 | members -4; new `Rfloat m_period` +0x30, `f32 m_timer` +0x38 (a CAiTimer; CAiTimer is declared after the class) | Create 0x2f04d0 .. 0x2f04f4; OnSignal 0x2fb144, 0x2fb1dc |
| CAiSScript | 80 / 76 | every member -4, order kept (comments in zai.h) | the offset pairs of its six functions |
| CAiSCorpse | 56 / - | removed (STATE_CORPSE is a plain CAiState) | Create's table 0x46e800 entry 24 -> 0x2f06d4 |

The other states of these files (CQBAttack, Suspended, Goto, Hostage, Pickup, Flee, Target,
Restrained, Stun, Hold, Surrender, NoAmmo, Reload, ShotAt) keep their members 4 bytes lower, the
sizes as zAI's table; their zai.h / zseal.h member comments still give the prototype offsets (not
rewritten here). Bit 29 of CAiState's +0x18 word (`m_unk_1c_29`, "no access seen" in zAI's note)
is read by CAiSBreach::OnSignal 1 (SetHoldFire, 0x2eca04): its setter is not found yet.

## Functions

The stack (seal_aistate.cpp), rewritten: CanPushAiState 0x2ef610 has a flags word (bit 0: the top
may be of the same type, bit 1: the mask not asked), SUSPENDED first and always, a dead entity
refuses, the mask is CAiStateStack::m_allowed_mask (UpdateStackFlags ANDs GetStateMask 0x2eebd0
(new; five masks changed) over all stacked states), STUNNED refused during ReceiveRestraints, the
top's virtual CanPushAiState last. PushAiState 0x2ef150 passes the flags on (the prototype's
`unique` bool is gone). FindAiState 0x2ef5f0 is the state-mask test (port: still returns the state,
mask asked first). PopToAiState uses the mask. The pops (PopTop) no longer set the order flag,
clear m_stateTimer or write Debug; Signal 0x2efab0 sets the order flag for every signal (handle-2
seals flag their unit's seal 1 too), clears the timer on 0 / 3, the goal only for 0 .. 3, the travel
flag on 1 / 2 / 3, and calls SetStanceTimer(0, 2, true) (no m_desiredPeek). StateTick 0x2ee660:
UpdateStackFlags(!bit 31), avoid states stacked below the top are deleted (remove_if with
DeleteIfAvoidState) and the flags refreshed only when one was removed (`beq` at 0x2ee990 (release)
returns past UpdateStackFlags). New: GetPrevState, HasFlags, GetStateMask, DeleteIfAvoidState.

Deviating, done: Signal, Create (sizes, CORPSE), GetAiState x2, FindAiState, ClearAiState,
CanPushAiState, SetAiState, PushAiState, PopAiState x2, PopToAiState, UpdateStackFlags, StateTick;
CAiSCQBAttack Tick / OnSignal, CAiSSuspended Tick (bit 31) / OnSignal, CAiSBreach OnSignal
(crouch, m_do_lookaround cleared on 0 and set on 1, SetHoldFire), GetStatus (14 phases); CAiSScript
Tick (awareness rise delay table 0x44b460, timer 3), KillResponse, CanPursue (0x2ecdb0: the
awareness must hold 3 s, was 5: `lui 0x4040` at 0x2ecde8 (release), 0x40a0 at 0x2d9160), OnSignal,
GetStatus, ActivateSequence, ActivateSeq; CAiSGoto Tick (hard: look 3, leader 0.75 / 0.65 floats,
follower wait 12 / 25 for every travel tick, the new phase 4 pursuing FindEnemyNear(400)), OnSignal
(SetStanceDelayed); CAiSHostage x2, CAiSPickup x2; CAiSAvoid Tick (hard: rewritten, six phases),
OnSignal. seal_airesponse.cpp: CAiSPathRecover Tick (hard: FindOpenCells twice, seven phases),
GetStatus (renumbered), OnSignal; CAiSEvent OnSignal, ComputeNextState, GetStatus, CanAttack;
CAiSFlee CanAttack / OnSignal; CAiSTarget Tick; CAiSRestrained OnSignal; CAiSSurrender OnSignal
(m_noshoot cleared); CAiSNoAmmo Tick / OnSignal; CAiSShotAt OnSignal (look 5); CAiSRush SetTarget.
seal_aievent.cpp: SetAiEvent (source unchanged).

New: 0x2ee9e0 DeleteIfAvoidState (row 126), 0x2eebd0 GetStateMask (127), 0x2ef4f0 HasFlags (128),
0x2ef9c0 GetPrevState (129), 0x2f9ba0 InitAvoid (130), 0x2f9cb0 SetAvoidGoal (131), 0x2fa470
SetAvoid (132), 0x2ec870 / 0x2ec8b0 CAiSBreach CanAccept / CanPushAiState (122 / 123), 0x2ed130 /
0x2ed1b0 CAiSScript OnNotify / CanPushAiState (124 / 125), 0x2fccb0 CAiSEvent::SetName (119),
0x2fd030 / 0x2fdc90 CanPushAiState of Restrained / Surrender (120 / 121): all the user's decisions,
no guess. Compiler-made, marks only (the port's library stands for them): 0x2f09f0 remove_if,
0x2f0b20 remove_copy_if (sheet 2 rows 362, 365), 0x2f0ae0 / 0x2f0b00 the CAiSAnimate list
constructors (363, 364).

Removed: CAiSCorpse Tick / SetCorpse / OnSignal (removed marks under their fences) and its
destructor and table; the class's declaration in zseal.h replaced by a comment between its fences.

## Statics and data

Named in marks: the removed debug strings of Signal (0x457770 .. 0x4577f0, 0x476240), the pops
(0x457680), Push (0x4576b0), SetAiState (0x4576d0), Script (0x457480 .. 0x4575c0, 0x4575f0,
0x457640), Breach OnSignal (0x457460), PathRecover Tick (0x457e70 .. 0x457ec0); CanPushAiState's
table 0x4576f0 (GetStateMask's jump table 0x46e780 new); AVOID_BUFFER 0x476248 / 0x47624c and
hacknumPercent / hacknumMin 0x476250 .. 0x476268 removed (Goto's new floats 0x48e100 / 0x48e108
with guards 0x48e104 / 0x48e10c, the escort wait 0x48e150 / 0x48e154, init$2778 0x48e14c); Breach's
status strings 0x46e6b0 / 0x46e6d0 / 0x46e6f0 and table 0x46e720; Pickup's table 0x46e760; the
empty names 0x46e650, 0x46ec60; Avoid's table 0x46ec70, statics 0x48e2ec / 0x48e2f0, 0x48e2f4 /
0x48e2f8, constants 0x48cee0 / 0x48cee8 (and seal_ai.cpp's 0x48cee4); PathRecover's table
0x46ec90 and the count 10 in @1966's row 0x48ced8; the Script delay table 0x44b460; CAiSCorpse's
table 0x472900; all 22 state tables of the three files. Strings compared by bytes: the Breach and
PathRecover status tables (both executables, `jt.py`); the rest of the data rows of the unworked
functions are under "Rows not done".

## AI_LOOK

Not renumbered (zai.h unchanged). Release uses in this part: 3 for the point-out look (Goto, was
5 TASK), 5 for the frantic look ShotAt clears (was 6 FRANTIC); with the earlier parts' pairings
(5 -> 3 TASK, 6 -> 5, 8 -> 7, 3 -> 4, 9 -> 9) the values 0, 1, 2 of the release are still unplaced
(the scan / normal looks of seal_aiscan.cpp and seal_control.cpp were not read). Casts written:
`(AI_LOOK)3` CAiSGoto::Tick, `(AI_LOOK)5` CAiSShotAt::OnSignal. The unworked rows of these files
hold more uses (CAiSEvent::Tick 4, CAiSShotAt::Tick, HandleEvent's looks).

## Touched outside these files

- `src/gamez/zSeal/seal_ai.cpp` (F2 at work, two call sites only): UpdateSeal now asks
  CAiSAvoid::SetAvoid(25, the seal, other); CheckStuck calls avoid->SetAvoidGoal(20, m_entity,
  m_stuck.m_other) before m_setup.
- `src/gamez/zSeal/zseal.h` (CSealCtrlAi, declarations only): CanPushAiState(AI_STATE, u32 flags =
  0) (port: the default is what every release caller passes), PushAiState(AI_STATE, u32 flags),
  HasFlags, GetPrevState, static GetStateMask, static DeleteIfAvoidState; FindAiState's comment;
  CAiSCorpse removed (between its fences).
- `src/gamez/zAI/zai.h`: CAiSScript, CAiSBreach, CAiSAvoid, CAiSEvent, CAiSPathRecover, CAiSRush,
  CAiSRestrained, CAiSSurrender (layouts and the new overrides).
- `src/gamez/zSeal/seal_aievent.cpp`: only HandleEvent's AIE_CORPSE case (OnSeeCorpse); the
  function has no mark (not worked).

## For other parts (by file)

- seal_ai.cpp (F2 / F3): OnSeeCorpse writes `ev->m_timer` for the release's +0x4c, which is
  CAiSEvent::m_wait now (m_timer is +0x50): ONE TOKEN TO CHANGE (0x260c84 (release)); its waiting
  SetName("on_corpse") can now be called (CAiSEvent::Tick, not worked, is the reader). The new
  CSealCtrlAi::SetGoalPos(time, type, cell) 0x271020 (row 114) is inlined at its three callers here
  (CAiSAvoid::Tick, CAiSPathRecover::Tick twice) until written. The skill inverse 0x48ca0c
  (AcquireDatabaseHandles) is read by CAiSScript::Tick as a 1.0 stand-in. FindAiState returns the
  state only for the HasFlags-style use at seal_ai.cpp's CanTraverse block: with HasFlags written
  it can become the release's bool. PushAiState's second argument is the release's flags word now:
  callers that still pass the prototype's `unique` true (seal_ai.cpp RESTRAINED, STUNNED, SHOTAT,
  RESCUED, FOLLOW, ACTION x2, PATHRECO) get bit 0 (duplicates allowed); the release passes 0 at
  all of them except AnimSignal / SetSnoozing / SetAiEnabled (1), ActivateEx and PathFollowTick
  (their own argument).
- seal_sensors.cpp, seal_aifollow.cpp, port/test-hooks (this part already passes the release's 0
  at HandleEvent's three and CAiSBreach::Tick's two pushes, unmarked lines of unworked rows):
  PushAiState(.., true) the same way (release: SensorPreTick's EVENT push passes 2, its other pushes
  0); SensorPreTick should call InitAvoid / SetAvoid (0x2c2f88, 0x2c2ed8 (release)) instead of
  storing m_avoid. Done with zSeal (2026-12-10): seal_sensors.cpp:SensorPreTick (InitAvoid, SetAvoid).
- ai_target.cpp: 0x485360 `__sinit_seal_unknown.cpp` (approved row 625) is ai_target.cpp's static
  initialiser: it builds the CSTable 0x522180 (registration record 0x522170), the header's
  `MultiplayerMsgStrings` copy of that unit; it sits after seal_airesponse's (0x485320) in the sinit
  order, ai_target's code follows seal_airesponse's (0x2ffca0) and its offset$1498 (0x5221a0)
  follows the CSTable in .bss. Nothing written for it.

## Rows not done (the first worker's list; all written by w46, below)

seal_aistate.cpp: CAiSBreach::Tick 0x2eb640 (4408 bytes, 14 phases; its data @3550 .. @3554,
breachTimeout 0x4762ac -> 0x48e158 (20.0) with guard init$2920 0x48e15c, new 0x48e160 / 0x48e164,
jump table @3555 0x46e660). seal_aievent.cpp: HandleEvent 0x2f0bd0 (9052 bytes; only its corpse
case edited), CanHearAttenuatedExplosionEvent 0x2f2fa0, EventTick 0x2f30e0, the new 0x2f2f30 /
0x2f2f50, their data (@3243 .. @3250, init$2271, 0x48e190 .. 0x48e1bc, 0x48e224 / 0x48e228,
0x48e264 .. 0x48e278). seal_airesponse.cpp: CAiSRush Tick 0x2fa760 / OnSignal 0x2fb0b0 (0x46ec18 /
0x46ec1c, 0x48e2e0 .. 0x48e2e8, rush_threshold 0x4763e8 / 0x4763ec, @3126 .. @3128), CAiSFlee::Tick
0x2fbd10 (@3436 / @3437), CAiSEvent::Tick 0x2fc2e0 (@3604 0x46ed30; the reader of m_name /
m_wait / m_react_wait), CAiSRestrained::Tick 0x2fce70, CAiSStunResponse Tick / OnSignal, CAiSHold
Tick / OnSignal, CAiSSurrender::Tick 0x2fd980 (@3966 0x46ed80; the new anim types), find_closest_ammo
0x2fe4e0, CAiSReload::Tick 0x2fe6a0 (init$2325), CAiSShotAt::Tick 0x2febd0 (0x48ca04, 0x46eda0,
@4618 / @4619). The state tables' remaining CAiSFollow (seal_aifollow.cpp's) is not this part's.

## Reads of other parts' classes

- CSealCtrlAi +0x3b9 (the mode before the last SetAiMode): `m_last_mode`, F2's member (SetAvoidGoal).
- CSealCtrlAi m_stuck.m_level (+0x304), m_goal_* (CSealCtrl +0x170 bits 0 / 1, +0x174, +0x180,
  +0x1b0), m_no_aimap_collide (+0x172 bit 0), m_handle (+0x284), m_unit's m_escortees (+0x4c).
- CZSealBody +0xf84 bit 4 / 7, +0xf85 bit 0 (m_invisible, m_restrainable, m_restrained: SetAvoid);
  CEntity +0xdd bit 0 (m_noshoot: Surrender OnSignal).
- CAiSPursue +0x2c (m_timer, written -0.0 by the Goto's phase 4).

## Behaviour risks for stage 5

- The stack: duplicates of the top are refused unless a caller passes bit 0; callers still passing
  the prototype's `true` now allow them (see above). Avoid states under the top vanish each tick.
- Signal no longer sets the peek directly; SetStanceTimer does.
- Corpses: no corpse state; OnSeeCorpse's EVENT waits on the wrong member until seal_ai.cpp follows. Done with zSeal (2026-12-10): seal_ai.cpp:OnSeeCorpse (m_wait).
- Path recovery searches open cells and walks there; a direction with no candidate reads
  m_ends[-1] as the release does.
- Goto with option 0x80 pursues the nearest enemy at the destination.

## Lines of other notes this part finishes (for the coordinator)

stage4-zSeal-f1.md:203 (FindOpenCells), :204-205 (SetAvoid / SetAvoidGoal), :211-212 (SetName and
CAiSEvent's layout), :47 (the CAiState table, seal_airesponse.cpp's); stage4-zSeal-e.md:103 (the
second argument); stage4-followup-no-owner.md:56, :111 (FindOpenCells' callers); stage4-zAI.md:99
(CAiSEvent 108), :220 (Signal's log; CAiSAvoid::Tick rewritten), :236-238 (the Breach, Script,
Restrained, Surrender overrides), :243 (SetAvoidGoal's AddAvoidPoints); stage4-zSeal.md:290, :292
(in part), :298.

## Checks

- `srcmarks.py --check gamez/zSeal`: 626 findings before (86 in these files), 402 after (F2 works
  at the same time; 24 left in these files, all rows under "Rows not done" and their data), no
  malformed mark. `--check gamez/zAI`: ok.
- Port: seal_aistate / seal_airesponse / seal_aievent / seal_ai compile; the whole sweep and the
  link: see the report. Floats: 0.649999977f read back as 0x3f266666 from seal_aistate.s; the other
  constants added are exact.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`: ok.

## Second worker (w46): the rows not done

Method: the first worker's helpers (`build/release/stage4-w46`, copied), each release function read
whole (compact listings) beside the first worker's folded diffs; the folded diff hides changed
constants in its "offsets" line, so every function's non-offset constant pairs were listed from it
(the frantic look 6 -> 5 found that way). Ghidra not needed. No layout changed.

Deviating, written (seal_aistate.cpp):
- CAiSBreach::Tick 0x2eb640 (hard): 14 phases (jump table @3555 0x46e660, 13 cases); ABORT (13) runs
  after the switch, also when reached inside it or with m_setup clear; a missing lead state aborts
  only before CLEAR (11). BEGIN counts the members into m_unk_5c; option 1 swaps the stack and entry
  places; STACK (2) waits for the plan and, when the route crosses the door's cell (CAiPath::
  FindPoint), counts down, sets valve 4 and goes straight to ENTER; STACK2 (3) looks at the door
  (look 3, 8 s); WAIT 20 s (breachTimeout); OPEN pushes the door's ACTION with 0x80000003 (was 0x10);
  BANG skips on valve 4, option 4 flashbang (fuse 1), option 2 frag (fuse 1.5, was 2), options
  0x800000b4; BANG_WAIT asks the opener's stack mask for DEPLOY; ENTER sets the body's m_order_flag,
  looks 5 s (look 3), staggers the entry (ENTER_WAIT: m_time = 1.0 x m_index / count, static
  0x48e160 / guard 0x48e164); CLEAR counts members back (+1) and leaves END 10 s, shouts only while
  FindSealInRange(body, 200, m_team == 0) finds a seal; END ends when time is up, all are back, or a
  valid visible target (IsTargetValid stand-in, AI +0x598 bit 2). Output / Debug gone. Done with zSeal (2026-12-10): ai_target.cpp:CAiTarget::IsTargetValid.
- StateTick (first worker's): a port-only guard after the state's Tick (see "Behaviour risks").

seal_aievent.cpp:
- HandleEvent 0x2f0bd0 (hard): see its mark. Auto sighting: same map and a draw under 0.05 x
  CAiMaps::ComputeLineVisibility(here, there, false); the top state's CanAccept (vtable +0x30) can
  refuse; ENTITY: within 15 in height, stale after 1.5 s, a SEAL takes the event (2 s), an AI pushes
  EVENT (option 8 only together with bit 31, for an owner missing from its target list or not
  m_known; neither for a known owner (0x2f1450 -> 0x2f1488 (release)); looks 1-3 s) only with a
  clear line from the owner's cell, an enemy player's event stays unmarked; VOICE new (range halved
  by walls; a team mate's: AcquireAiAware, EVENT options 2 or 3 (his target), look time from the
  distance and his awareness, m_wait 0.25; an enemy's: aware 3 and EVENT looks 1-3 s); DOOR joins
  LIGHTSOFF (stale 3 s, options 8 | 2, looks 0.25-1 s, aware 1); WEPHIT stale 3 s (was 0.5), m_wait
  0, flinch below awareness 2; WEPFIRE team mate's only while stale 3 s; HELPATTACK pursues 15 s; the
  default stale 5 s. The corpse case passes the owner as a seal (NULL otherwise) to OnSeeCorpse.
- CanHearAttenuatedExplosionEvent 0x2f2fa0: not heard when a cell is missing.
- EventTick 0x2f30e0: no target look (the AIL_TARGET block gone); the hearing factor x the skill
  scale 0x48ca08 (seal_ai.cpp's file-local ai_skill_scale: 1.0 stands in); the event look 4. Done with zSeal (2026-12-10): seal_aievent.cpp:EventTick (ai_skill_scale).
- New: 0x2f2f50 `IsValidLoc` (guess: CAiMap::IsValidLoc, sheet 2 row 360; a file-local function
  here, zai.h not touched), 0x2f2f30 (MW's non-const scanline operator[], sheet 2 row 359,
  compiler-made: mark only, the port's vector stands in).

seal_airesponse.cpp:
- CAiSRush::Tick 0x2fa760: the AI's own target follows the rush unless fresh (then the rush follows
  it: SetTargetEntity), a team mate ends it, a prone seal is rushed to 75 (5625; a second, dead test
  for 2500 kept as written), within range or with the target seen it pursues (new phase 4: PURSUE
  pushed with flags 2, timer -0.0, options 2 | bit 31), the cry 65 (as an event) on the m_timer /
  m_period timer, an unenterable cell waits in 3, a failed route waited out plans again (1), at the
  route's end pursue within rush_threshold (6, was 4). OnSignal 0x2fb0b0: a 10 s deadline (option
  1), the cry timer drawn and advanced by 0.5 .. 2 x 3 s (static Rfloat 0x46ec18 / 0x46ec1c, guard
  0x48e2e0); reset sets m_period {1, 4}.
- CAiSFlee::Tick 0x2fbd10: at the safehouse and when the cover route times out the flee ends (was
  STATE_HOLD / phase 0); Output gone; the scream is PlayAiSound(66, true), posted as an AI event
  (`li a2,1` in the delay slot at 0x2fbeb0 (release)).
- CAiSEvent::Tick 0x2fc2e0 (hard): a SEAL drops options 2 / 4 / 8, a flinch drops 0x10 / 0x20; phase
  0 waits m_react_wait; the reaction in phase 1 (flinch: sound 64 as an event, arm anim only standing
  with GetStance(true); option 8: sound 63 one time in four (was 20 always); a corpse: 66 one in
  four), looks 4 with ModifyLookFlags(1), option 2 waits m_wait; search limit 10000; travel at 0.65,
  arrived within 5 cells of the goal; ARRIVED looks 1.5 s, WAITED walks back to m_start (5 s, full
  speed); LOOK_AROUND ChooseLookDir count 10, last look 0 s, and no branch after it (0x2fcb84 ..
  0x2fcb90 (release); the prototype's `b` at 0x2e64a4): it falls into LAST_LOOK, which pops the
  state in the same tick; at the end the state pops itself and
  runs ActivateSeq(m_name, 3) (port: the name copied first, true returned).
- CAiSRestrained::Tick 0x2fce70: clears m_noshoot, option bit 31, SetStanceDelayed(2, 1 s).
- CAiSStunResponse::Tick 0x2fd120: a phase 3 (option 1: lasts while the state clock is below
  m_time); the cough in every phase, gated by options 2 / 4, its instance TerminateOnFinish.
  OnSignal 0x2fd3f0: AllStop and AI mode 2 on entry, signals 2 / 3 end it, reset clears anim (-1),
  sound and m_time.
- CAiSHold::Tick 0x2fd500: ChooseLookDir count 10. OnSignal 0x2fd8b0: ClearGoal on 0 / 3; a prone AI
  crouches on 1 and 2.
- CAiSSurrender::Tick 0x2fd980: AnimTypes::Surrender / SurrenderLoop (zAnim's new types), the wait
  also while the top blend has flag 2.
- find_closest_ammo 0x2fe4e0: GetNumEntries / GetEntry. CAiSReload::Tick 0x2fe6a0: PlayAiSound(62).
- CAiSShotAt::Tick 0x2febd0: jump table 0x46eda0 (new), frantic look 5, ChooseLookDir 10, the
  underfire compared in float with ai::underfire_return (0.75 at 0x48ca04 (release)).

Removed (debug output): every Output / Debug call of the three files was confirmed gone in the
release (seal_aievent's ev_take helper and HandleEvent's four, seal_airesponse's six in Rush, Flee,
ShotAt, seal_aistate's five in CAiSBreach::Tick); then CSealCtrlAi::Debug / Output deleted from
seal_ai.cpp (fences and removed marks kept, the marks' "waits" text updated) and from zseal.h.

Statics and data (marks): @3550 .. @3554, @3243 .. @3250, @3126 .. @3128, @3436 / @3437, @4618 /
@4619 removed (each address in its function's mark); @3555, @3604 0x46ed30, @3966 0x46ed80
(deviating jump tables; strings "Flinch right arm" / "Flinch left arm" 0x46ed00 / 0x46ed20 compared:
equal); new 0x48e158 / 0x48e160 / 0x48e164 (Breach), 0x46ec18 / 0x46ec1c / 0x48e2e0 (Rush
OnSignal), 0x46eda0 (ShotAt). Pairs since the coordinator settled the checker's rows (plain
comments, no marks): breachTimeout 0x4762ac = 0x48e158 (exact; 20, was 10, set on the first Tick);
rush_threshold 0x4763e8 / init$2900 0x4763ec = 0x48e2e4 / 0x48e2e8 (exact; 6, was 4);
underfire_return 0x474f50 = 0x48ca04 (size-only, 0.75 in both; seal_ai.cpp's global). 0x48cee4
(25.0) is read by seal_ai.cpp (0x2602e0 (release)) and by InitAvoid: a shared global whose owner
is open (the source uses a local const and a literal). 0x48ca08 (EventTick's skill scale) and
0x48ca0c (Script Tick's skill inverse) are seal_ai.cpp-shared globals left for the last third of
seal_ai.cpp. Not this part's: 0x48e190 .. 0x48e1bc (new 0x2f63c0 / 0x2f7290),. Done with zSeal (2026-12-10): seal_ai.cpp:AcquireDatabaseHandles (ai_skill_scale, ai_skill_scale_inv).
0x48e224 / 0x48e228 and 0x48e264 .. 0x48e278 (FollowTick), 0x46ebf0 (SetDefaultLookParams).

Floats: 0.0500000008f (0x3d4ccccd), 0.199999989f (0x3e4ccccc: the release's word is the truncated
one), 0.649999977f (0x3f266666), 0.261799396f (0x3e860a92), 4.65661288e-10f (0x30000000) read back
from the compiled .s files; the rest exact.

AI_LOOK uses (release values): CAiSBreach::Tick 3 (STACK2, was AIL_DEPLOY 9; ENTER, was AIL_TASK
5; ClearLook 3); EventTick 4 (was AIL_EVENT 3); CAiSEvent::Tick 4 (three looks, was AIL_EVENT 3);
CAiSShotAt::Tick 5 (was AIL_FRANTIC 6); CAiSEvent::Tick's look-around 0 (was 0: unchanged, so the
release's 0 may still be the prototype's NORMAL); 1 and 2 not seen.

Touched outside the three files (w46): `src/gamez/zSeal/seal_ai.cpp` OnSeeCorpse (`ev->m_wait`,
checked at 0x260c84 (release): `swc1 $f0,76(s3)`; `ev->SetName("on_corpse")` made real; its mark's
"waits" dropped) and the Debug / Output definitions (removed); `src/gamez/zSeal/zseal.h` the
Debug / Output declarations (removed).

Reads of other parts' classes (w46): CSealCtrlAi +0x598 bit 2 (m_target.m_target.m_visible) and
CAiTarget::IsTargetValid (alive flag stand-in) in Breach END, HandleEvent's stale tests, EventTick,
Rush, Flee, Event, Reload; CTarget +0x24 bit 1 (m_known, HandleEvent ENTITY); CSealCtrlAi +0x285. Done with zSeal (2026-12-10): ai_target.cpp:CAiTarget::IsTargetValid.
(m_stance, Hold OnSignal), +0x63c (m_underfire), +0x624 (m_audiofactor), +0x3e8 (m_stateFlags);
CZSealBody +0xf85 bit 1 (m_order_flag, Breach ENTER); CEntity +0xc4 (m_team), +0xdd bit 0
(m_noshoot, Restrained); CZBodyAnimBlend +0x2c bit 1 (m_flags, Surrender); CAiPath +0x78 (m_state)
and its first point (Breach, Event); CAiMap +0x18 / +0x1c (IsValidLoc).

For other parts: seal_ai.cpp (F3): make ai_skill_scale (0x48ca08) readable from seal_aievent.cpp
(EventTick's stand-in 1.0); ai::underfire_return lives at 0x48ca04 in the release (a float in
.sdata). ai_target.cpp: IsTargetValid 0x300940 (every stand-in above). zAI: the inlined. Done with zSeal (2026-12-10): seal_aievent.cpp (ai_skill_scale); ai_target.cpp:CAiTarget::IsTargetValid.
CAiMap::GetCellPos in ShotAt::Tick reads a stored scale at CAiMap +0xb4 (y = min + scale x
altitude) where the prototype computed (max - min) / 1024: the callee's owner should check.

Lines of other notes this finishes (w46): stage4-zSeal-f1.md:111-112 and :211-212 (OnSeeCorpse's
member and SetName), :268 (HandleEvent's corpse case); stage4-zSeal-f2.md:269, :299-300 (the
Output / Debug calls, SetTargetEntity / FindSealInRange used); stage4-zSeal.md:291 (HandleEvent
tables), :379 (find_closest_ammo); stage4-zWeapon.md:200 (find_closest_ammo's entries);
stage4-zAI.md:39 / :240 (HandleEvent's CanAccept), :245 (ComputeLineVisibility(..., false)).

Behaviour risks (w46): a CAiSEvent pops itself at its end and the release goes on with the freed
state; the port copies the name first and StateTick (port-only guard) no longer touches a state
that left the stack during its Tick. The guard fires only for a ticked state that is no longer in
the stack's list (std::find), not when the front changed: a state that pushed another during its
Tick (Breach, Goto phase 4, Rush, Grenade, Rescued) runs the release's normal path (m_ticked
cleared, UpdateStackFlags(!bit 31), bit 31 set and cleared, the response wait). The Breach abort sets valve 3 without a NULL test (as the
release) when m_count was missing. EventTick hears with scale 1.0 until the skill scale is shared.
OnSeeCorpse's EVENT now waits on m_wait (fixed). Rush pursues instead of ending at range.

Checks (w46): `srcmarks.py --check gamez/zSeal` 402 findings before, 333 after, none for the three
files or their data (left: seal_ai.cpp's last third, the sensor files, zseal.h:1264 (older),
aiDebugEnabled 0x475d64 / debug_snoozer 0x4760ec (seal_ai.cpp's)); `--check gamez/zAI` ok. The four
units compile; sweep and link: see the report. `audit docblocks`, `audit source-trace`, `guard
provider`, `audit source-baseline --strict`: ok.

Corrections after the checker (w49): HandleEvent ENTITY (option 8 only with bit 31), CanPursue 3 s,
Flee's scream as an event, CAiSEvent::Tick's fall-through into LAST_LOOK, the StateTick guard
(left the stack) and its avoid clean-up (flags only when removed), the three settled data pairs.
`srcmarks.py --check gamez/zSeal`: no finding for the three files or their data rows; `--check
gamez/zAI` ok; `sweep.sh units zSeal` 28 / 28, link exit 0 (0 undefined, 0 multiple);
CanPursue's 3.0 read back as 0x40400000 from seal_aistate's object.

## After the second reading (k45, 2026-12-10)

- `CAiSGoto::OnSignal`, SUSPEND: a suspended goto keeps phase 4 (its pursue phase, the one whose PURSUE push suspends it) and every other phase goes back to 0: the compare's 4 is a register loaded earlier on another path (`li a1,4` at 0x2ee124, used at 0x2ee1f8 (release)); the source had 3. Corrected by the coordinator exactly as the second agent gave it, and rechecked.
- The StateTick guard's comment said the freed state's bit 31 is set; it is normally clear (cleared after every kept tick), and the release's UpdateStackFlags(true) is then a no-op after PopAiState's own refresh: the port's UpdateStackFlags(false) gives the same flags while a state remains; only a pop that empties the stack differs (the release keeps the old masks).
