# Stage 4: gamez/zSeal, part G (seal_aistate.cpp, seal_airesponse.cpp, seal_aievent.cpp; the AI state classes)

Part G of gamez/zSeal: the rows of `docs/release/function-map.tsv` owned by
`src/gamez/zSeal/seal_aistate.cpp`, `seal_airesponse.cpp` and `seal_aievent.cpp`, their data
rows, and the release layouts of the AI state classes these files own. Worker
`socom-release-stage4-w44`, 2026-12-10. NOT every row is written: see "Rows not done".

Second agent:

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
DeleteIfAvoidState). New: GetPrevState, HasFlags, GetStateMask, DeleteIfAvoidState.

Deviating, done: Signal, Create (sizes, CORPSE), GetAiState x2, FindAiState, ClearAiState,
CanPushAiState, SetAiState, PushAiState, PopAiState x2, PopToAiState, UpdateStackFlags, StateTick;
CAiSCQBAttack Tick / OnSignal, CAiSSuspended Tick (bit 31) / OnSignal, CAiSBreach OnSignal
(crouch, m_do_lookaround cleared on 0 and set on 1, SetHoldFire), GetStatus (14 phases); CAiSScript
Tick (awareness rise delay table 0x44b460, timer 3), KillResponse, CanPursue, OnSignal,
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
  storing m_avoid.
- ai_target.cpp: 0x485360 `__sinit_seal_unknown.cpp` (approved row 625) is ai_target.cpp's static
  initialiser: it builds the CSTable 0x522180 (registration record 0x522170), the header's
  `MultiplayerMsgStrings` copy of that unit; it sits after seal_airesponse's (0x485320) in the sinit
  order, ai_target's code follows seal_airesponse's (0x2ffca0) and its offset$1498 (0x5221a0)
  follows the CSTable in .bss. Nothing written for it.

## Rows not done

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
- Corpses: no corpse state; OnSeeCorpse's EVENT waits on the wrong member until seal_ai.cpp follows.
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
