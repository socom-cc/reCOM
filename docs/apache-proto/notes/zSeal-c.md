# zSeal, list c: seal_ai, seal_aistate, seal_aiscan, seal_ex, seal_ik

Check of list c of `gamez/zSeal` (266 uncertain rows and 15 sampled deviating rows) by
apache-proto-check-g23, 2026-12-14. Words: "SOCOM 2" is the SOCOM 2 prototype (s2_proto.elf, the tool's
"release"); "SOCOM 1" is the SOCOM 1 release (SCUS_971.34, the tool's "prototype"). Evidence is vtable
slots read through the RTTI names, call places in paired callers, paired calls both sides share, static
initialiser table positions and, for small functions, the bodies. Ghidra was only read.

## What changed

- **The AI state list became a state-stack class.** SOCOM 1 keeps the CSealCtrlAi state list at
  this+0x3d0 and works on it in PushAiState, PopAiState (two), PopToAiState, SetAiState, ClearAiState and
  UpdateStackFlags. SOCOM 2 has a stack object at this+0x40c with its own methods (push 0x32bea0, set
  0x32bd40, pop 0x32bc10, pop(state) 0x32b960, pop-to 0x32bae0, find 0x32c220, top 0x32c2e0 / 0x32c310,
  0x32b8f0, 0x32ba10, 0x32bff0, 0x32c190, 0x32c340); the CSealCtrlAi methods are now forwarders of
  12 to 24 bytes (0x329df0 push, 0x329ea0, 0x329e70, 0x329e90 pops, 0x329d90 set). The state enum byte
  moved from +0xc to +0x30 in the state object, and the default state is 0x5c19d0 (SOCOM 1 0x521ea0).
  GetStateMask, FindAiState, AiStateIs, KillResponse, front, the list constructor and destructors and
  the compressed_pair helpers are inlined. The tool left CAiState::Signal (0x32b010), CAiState::Create
  (0x32a630) and UpdateStackFlags (0x32b4d0) unpaired; their calls, vtable tables and mask constants
  match SOCOM 1's.
- **CAiState vtable.** Five new slots (+0x14, +0x3c, +0x40, +0x44, +0x48); GetStatus moved +0x14 to +0x18
  and every later slot by 4; the destructor moved +0x38 to +0x4c. New classes CAiSPlan (vtable 0x554710),
  CAiHidePlanner (0x5546f0) and CAiSUseVehicle (0x554f50); CAiSRestrained is gone. The new slots are
  filled with 8-byte stubs that equal old ones byte for byte, which gave the tool two wrong exact pairs
  (0x2b2cb0, 0x3284d0) and several wrong unsure ones (0x334e70, 0x2b2ce0).
- **CSealCtrl vtable.** Four new float3 setters at +0x90 to +0x9c (CSealCtrl 0x2aa560, CSealCtrlAi
  0x2aa670), GetAiStateEnum became a CSealCtrl virtual at +0xa4 (CSealCtrlAi 0x2b1930, base returns 0),
  PerformCollisionActions and CSealCtrlAi's GetJumpFlag are gone; later slots shift by 4.
- **Look fields moved by 4** (SetLookTimer +0x14 to +0x18, SetLookRate +0x18 to +0x1c).
- **CAiCone::ContainsPoint and Rfloat::operator float have no SOCOM 2 copy**: both are inlined at
  their call places; the tool paired them with unrelated new functions.
- CZSealBody::TurnSetup and FootInSpace (seal_ik.cpp) are gone; at TurnSetup's two places SOCOM 2 calls
  0x2f09c0, which only clears two flag bits.

## The 0.70 line

Committed pairs of this list, by the tool's similarity (sampled rows that are also uncertain rows counted
once):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 24 | 19 | 5 |
| 0.30 to 0.50 | 59 | 52 | 7 |
| 0.50 to 0.70 | 34 | 32 | 2 |
| 0.70 and above, sampled | 2 | 2 | 0 |
| 0.70 and above, other list rows (8 exact, 1 deviating, 1 unsure) | 10 | 8 | 2 |
| all committed pairs in the list's ranges (cross-check) | 166 | 150 | 16 |

Below the line 103 of 117 pairs are right (88%); deviating pairs below the line 101 of 105 (96%), unsure
pairs 3 of 13. The 37 committed pairs outside the list (22 deviating, 15 exact) all agree by vtable slot,
call place or table position.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| deviating (all in the ranges) | 130 | 126 | 4 |
| exact | 23 | 21 | 2 |
| unsure | 13 | 3 | 10 |
| new (list rows) | 107 | 95 | 12 paired here |
| removed (list rows) | 32 | 22 | 10 paired here (one held back, see Conflicts) |

Wrong deviating pairs: 0x298a60 (a new push wrapper, not PushAiState), 0x32c2e0 (the stack's top, not
GetAiState const), 0x32c440 (CAiState's new list destructor), 0x3329b0 (not Rfloat::operator float).
The new and removed rows paired here are mostly slot moves (CanAttack, CanCheckStuck, CAiSUnknown Tick
and OnSignal, CAiSHostage::Tick) and the state-stack functions above.

## Conflicts

- 0x329e70 is settled as `new` by apache-proto-check-g11 (a forwarder to 0x32bae0 in another module).
  This check finds it is CSealCtrlAi::PopToAiState, SOCOM 1 0x2eeeb0: it is the call at PopToAiState's
  place in OnCommand (SOCOM 1's only caller), it forwards to the stack's pop-to method, and its
  neighbours 0x329df0 / 0x329e90 / 0x329ea0 are PushAiState and the two PopAiState. The pair is not in
  the settled block below; 0x2eeeb0 stays open until the conflict is decided.

## Open questions

Placements (no file-name string exists in SOCOM 2 for seal_ai, seal_aistate, seal_aiscan, seal_ex or
seal_ik; the only zSeal strings are seal.cpp, seal_anim.cpp, seal_create.cpp, seal_env.cpp and
seal_tasks.cpp). Several owner ranges of this list come from wrong pairs:

- 0x298a60 and 0x298ce0 (listed seal_aistate.cpp) sit among CSealCtrlAi code in the seal_ai.cpp range
  0x2988f0-0x2a8cd0: seal_ai.cpp.
- 0x32afa0-0x32c670 (listed seal_ai.cpp) holds CAiState::Create, Signal, UpdateStackFlags, GetAiState
  and the state stack, all SOCOM 1 seal_aistate.cpp content; the seal_ai.cpp owner comes from the
  inline Rfloat::operator= copy at 0x32afa0. Suggest seal_aistate.cpp for the whole 0x325040-0x32ccf0.
- 0x334de0 (SetLookRate, listed seal_ai.cpp) belongs with the other look setters in seal_aiscan.cpp.
- 0x322990 sits in the CSealUnit range and walks a unit list: seal_unit.cpp (list f).
- 0x3329b0 follows the CSealCtrlSquirm constructor 0x3328a0, one of its callers: seal_squirm.cpp?
- 0x33faf0-0x33fca0 lies inside list d's seal_sensors.cpp range 0x33d240-0x33fd10.
- 0x3847f0 sits among the CZProjectile functions (only caller GetDamage 0x384b70): the projectile file.
- 0x2d2900 and 0x2d2920 (blend and sin/cos helpers) sit between CDynGrenade::ComputeTimeToImpact 0x2d28a0
  and CSealCtrl::SetTrigger 0x2d2a50: whichever file holds those.
- seal_ex.cpp and seal_ik.cpp: both static initialisers exist at the same table positions as SOCOM 1
  (0x54d580, 0x54d5d0). CSealEx::OnWeaponHit 0x2f09b0 (exact) is seal_ex.cpp; 0x2f09c0 replaces TurnSetup
  at its places, so seal_ik.cpp; 0x2f0a20-0x2f1620 (weapon-model helpers, a grenade throw on death, a
  PickupItem helper) have no SOCOM 1 counterpart: the tail of seal_ik.cpp or the head of the kit file.

Still unsure (settled, weaker evidence):

- 0x298a60 / 0x298ce0: the pushed state 23 as the restrain state is a guess (SOCOM 1's CAiSRestrained is
  gone, callers RestrainBuddy and OnCommand).
- 0x334e80 is CAiSHostage::Tick by vtable slot only; the body grew from 388 to 1304 bytes.
- 0x334de0 is SetLookRate by body, field shift and order after SetLookTimer; its callers differ.
- 0x2ee9e0 DeleteIfAvoidState and 0x2ef9c0 GetPrevState are marked removed because nothing is called at
  their places; they may be inlined into the stack's 0x32c190 and CAiSAvoid::Tick.

## Hints for other checkers

- List b: 0x329df0 is PushAiState (SOCOM 1 0x2ef150), not taskFindParam 0x2c59d0; 0x329ea0 is
  PopAiState(AI_STATE) 0x2eed60 and 0x329e90 PopAiState() 0x2ef020 (both settled here from the SOCOM 1
  side); 0x329e70 see Conflicts; 0x329e50 is a new forwarder to 0x32ba10 (caller StateTick). 0x2a8cd0 is a
  new wrapper of FindSealInRange used at its place in CAiSBreach::Tick. 0x2a0e90 (lh +0x12c6) and
  0x2a0f40 (lw +4) are getters called by 0x2a0bf0. PerformCollisionActions 0x268350 is removed (its slot
  is gone). SetReturnVelocity 0x264600: CAiSGrenade::Tick calls the new 0x325330 and 0x2b2d30 at its place.
- List d: 0x33faf0-0x33fca0 (settled here as new) lies in the seal_sensors range; 0x3329b0 (new) follows
  the CSealCtrlSquirm constructor.
- List f: 0x322990 (new) belongs in seal_unit.cpp; 0x2d2900 / 0x2d2920 (new) sit before CSealCtrl::SetTrigger.
- ai module: Rfloat::operator float 0x17d930 has no SOCOM 2 copy (inlined, for example in 0x3329b0 and
  the CSealCtrlAi constructor's helper 0x33da50).
- zWeapon: 0x3847f0 (new) is a CZProjectile::GetDamage helper and belongs with the projectile code.

## Settled pairs

```
release	prototype	basis	checker	date
0x298a60	new	wrapper that pushes AI state 23 (guess: the restrain state; SOCOM 1's CAiSRestrained class is gone): tests seal flags (+0x1058, +0xc4, +0x41c), CanPushAiState(23) twice, the stack forwarder 0x329e70 with states 23, 6, 1, ClearAiState, then PushAiState 0x329df0(23); callers InitAiBrain, RestrainBuddy, OnCommand; the tool's pair with PushAiState is wrong	apache-proto-check-g23	2026-12-14
0x298ce0	new	test half of 0x298a60 (the same flag tests, returns CanPushAiState(23)); caller RestrainBuddy (guess: a can-restrain test)	apache-proto-check-g23	2026-12-14
0x2a8ce0	0x26ecb0	FindSealInRange: the same walk over the target list at +0xcc..+0xd4 (entries 40 -> 48 bytes), the flag at +0xdd, virtual calls +0x30 and +0x38, the team mask +0xc4 and the range test, plus a new bool argument and a GetRange call; SOCOM 1's caller CAiSBreach::Tick now reaches it through the wrapper 0x2a8cd0 (list b) at the same place	apache-proto-check-g23	2026-12-14
0x2a8ec0	0x26ee30	CSealCtrlAi::FindEnemyNear: its call place in CAiSGoto::Tick agrees; 1 of 1 paired calls common	apache-proto-check-g23	2026-12-14
0x2a90c0	0x26f020	CSealCtrlAi::LookAhead: 3 of 3 callers agree (CreepTick, PathFollowTick, CAiSAction::Tick); 4 of 4 paired calls common	apache-proto-check-g23	2026-12-14
0x2a9270	0x26f210	_look_ahead (MAP_LINEWALK callback): its address is loaded by LookAhead on both sides	apache-proto-check-g23	2026-12-14
0x2a9650	0x26f5f0	CSealCtrlAi::LadderClimbTick: its call place in PreTick agrees; 26 of 54 paired calls common	apache-proto-check-g23	2026-12-14
0x2aa2d0	new	mode-and-facing helper split out of LadderClimbTick and InitAiBrain (SetAiMode, SetGoalDir, 0x2aed50) at the places of SOCOM 1's inline SetAiMode / SetGoalPos / SetGoalDir sequence	apache-proto-check-g23	2026-12-14
0x2aa3c0	new	direction between two map cells (ClearLook, GetCellCenter twice, Sub, Normalize); callers CheckStuck, SetRoute, PathFollowTick, LadderClimbTick, SetAiMode, InitAiBrain	apache-proto-check-g23	2026-12-14
0x2aa560	new	CSealCtrl's override of the new CSealCtrl virtual at +0x9c (in the vtables of CSealCtrl, CSealCtrlCopy, CRemoteCtrl, CSealCtrlSquirm); calls _saturate<f>	apache-proto-check-g23	2026-12-14
0x2aa670	new	CSealCtrlAi's override of the new virtual at +0x9c; calls _saturate<f>	apache-proto-check-g23	2026-12-14
0x2aa850	0x2704c0	CSealCtrlAi::UpdateThrottle: at its call place at the end of PreTick; the same three-component throttle loop (fabsf pairs, rate tables, _close_enough), with new state and stance tests in front; the tool's unsure pair is right	apache-proto-check-g23	2026-12-14
0x2aad50	0x270680	CSealCtrlAi::SetAiMode: 48 SOCOM 1 call places agree; 32 of 40 callers	apache-proto-check-g23	2026-12-14
0x2ab190	new	12-instruction wrapper calling SetAiMode with fixed arguments; callers CTHold::End, CAiSUnknown::OnSignal 0x326530 and two new AI functions	apache-proto-check-g23	2026-12-14
0x2ab1c0	0x270af0	CSealCtrlAi::SetSleeping: 3 of 4 callers agree; 9 of 9 paired calls common	apache-proto-check-g23	2026-12-14
0x2ab3b0	new	sleep test in PreTick (0x2ab630, then SetSleeping)	apache-proto-check-g23	2026-12-14
0x2ab550	new	region query (GetRegion); caller taskParamCompare	apache-proto-check-g23	2026-12-14
0x2ab630	new	helper of 0x2ab3b0, also called by CTRegion::Tick	apache-proto-check-g23	2026-12-14
0x2ab7a0	0x270c40	CSealCtrlAi::SetSnoozing: callers SetSleeping and PreTick(float, void*) agree; PushAiState (0x329df0), GetAiState and PopAiState (0x329ea0) in SOCOM 1's order	apache-proto-check-g23	2026-12-14
0x2ab980	new	kit query (GetCurItem); 6 AI callers (CAiSFollow, CAiSPathRecover, CAiSShotAt ticks and new state code)	apache-proto-check-g23	2026-12-14
0x2abb80	0x270f30	CSealCtrl::SetGoalPos: sampled; 5 SOCOM 1 call places agree (CAiSAction::Tick, CTMove::Begin and others); the call to SetGoalDir is common	apache-proto-check-g23	2026-12-14
0x2abef0	0x271290	CSealCtrlAi::PreTick: CSealCtrlAi vtable slot +0xc	apache-proto-check-g23	2026-12-14
0x2acd90	0x271a70	CSealCtrlAi::PostMortemPreTick: vtable slot +0x14; 6 of 6 paired calls common	apache-proto-check-g23	2026-12-14
0x2ad0e0	0x271da0	CZSealBody::AcquireRemoteAi: caller zDoClientLeavesCallback agrees; 8 of 11 paired calls common	apache-proto-check-g23	2026-12-14
0x2ad2c0	0x271f70	CRemoteCtrl::SetAiNetState: CRemoteCtrl vtable slot +0x70; 7 of 7 paired calls common	apache-proto-check-g23	2026-12-14
0x2ad4b0	0x272170	CSealCtrlAi::GetAiNetState: vtable slot +0x6c	apache-proto-check-g23	2026-12-14
0x2ad740	0x2723c0	CSealCtrlAi::PostTick: vtable slot +0x3c	apache-proto-check-g23	2026-12-14
0x2add10	0x272750	CSealCtrlAi::Tick: vtable slot +0x10	apache-proto-check-g23	2026-12-14
0x2aebc0	0x2735b0	CSealCtrl::Dump: slot +0x68 of all five controller vtables	apache-proto-check-g23	2026-12-14
0x2aed50	new	helper calling 0x2a0fe0 and _saturate<f>; 17 AI callers	apache-proto-check-g23	2026-12-14
0x2aedc0	new	stub `j 0x2aed50`; caller 0x2a0bf0	apache-proto-check-g23	2026-12-14
0x2aedd0	new	PlayAnim(AnimType, SEAL_STATE) wrapper that records the anim type at +0x684 on success; callers CAiSEvent::Tick, CAiSShotAt::OnSignal, 0x338a30	apache-proto-check-g23	2026-12-14
0x2aee20	new	pops the body's top anim blend when its anim type (+0x2c) equals the argument (Top, PopBlend); caller 0x33f580	apache-proto-check-g23	2026-12-14
0x2aeec0	0x273670	CSealCtrlAi::PlayAnim(AnimType, SEAL_STATE): 3 of 4 callers agree (CAiSStunResponse, CAiSHold, CAiSSurrender ticks); 4 of 6 paired calls common	apache-proto-check-g23	2026-12-14
0x2af090	0x273840	CSealCtrlAi::AnimIsPlaying: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g23	2026-12-14
0x2af170	0x2738f0	CSealCtrlAi::OnDeath: vtable slot +0x18; 12 of 18 paired calls common	apache-proto-check-g23	2026-12-14
0x2af6f0	0x273c60	CSealCtrlAi::OnStunDamage: vtable slot +0x50; 15 of 16 paired calls common	apache-proto-check-g23	2026-12-14
0x2afc90	new	event helper (0x33fb10, 0x33e880); callers HandleEvent and 0x32ccf0	apache-proto-check-g23	2026-12-14
0x2afd30	0x2741a0	CSealCtrlAi::OnWeaponHit: vtable slot +0x4c	apache-proto-check-g23	2026-12-14
0x2afff0	0x274390	CSealCtrlAi::OnWeaponEvent: vtable slot +0x44	apache-proto-check-g23	2026-12-14
0x2b0310	new	15-instruction helper of HandleEvent (no calls)	apache-proto-check-g23	2026-12-14
0x2b0350	0x274610	CSealCtrlAi::UpdateEventMask: 3 of 3 callers agree; 3 of 3 paired calls common	apache-proto-check-g23	2026-12-14
0x2b0540	0x274810	CSealCtrl::CreateAiEvent: sampled; 2 of 2 SOCOM 1 call places agree (both OnWeaponEvent); 3 of 3 paired calls common	apache-proto-check-g23	2026-12-14
0x2b06b0	0x274970	CSealCtrlAi::InitAiBrain: 4 of 4 callers agree	apache-proto-check-g23	2026-12-14
0x2b0db0	new	kit set-up in InitAiBrain (GetItemIndex, GetNumItems, SetItem, SetItemAmmo twice)	apache-proto-check-g23	2026-12-14
0x2b0ef0	0x274fd0	CSealCtrlAi::OnMissionStart: vtable slot +0x5c; 5 of 5 paired calls common	apache-proto-check-g23	2026-12-14
0x2b0fd0	0x275060	CSealCtrlAi::Initalize: vtable slot +0x40	apache-proto-check-g23	2026-12-14
0x2b1110	0x275150	CSealCtrlAi::~CSealCtrlAi: vtable slot +8	apache-proto-check-g23	2026-12-14
0x2b1210	0x275350	CSealCtrlAi::CSealCtrlAi: 2 of 2 SOCOM 1 call places agree (ftsCreateSeal, AcquireRemoteAi)	apache-proto-check-g23	2026-12-14
0x2b1520	0x275ac0	CSealCtrlAi::GetStatusString: caller CTeamNames::Tick agrees	apache-proto-check-g23	2026-12-14
0x2b1860	0x275de0	CSealCtrlAi::get_valve(const char*): its call place in CTValve::Parse agrees	apache-proto-check-g23	2026-12-14
0x2b1930	0x275fb0	CSealCtrlAi::GetAiStateEnum: GetAiState const (0x32a160), then the state's enum byte (now +0x30, was +0xc), 48 bytes on both sides; now CSealCtrlAi's override of a new CSealCtrl virtual at +0xa4 (base 0x22c440 returns 0); the tool's unsure pair with AiStateIs is wrong	apache-proto-check-g23	2026-12-14
0x2b1960	0x275fe0	CSealCtrlAi::SetAiEnabled: 3 of 4 callers agree; StateTick and PopAiState (0x329ea0) at SOCOM 1's places	apache-proto-check-g23	2026-12-14
0x2b1cd0	0x276330	CSealCtrlAi::ReleaseDatabaseHandles: sampled; 2 of 2 callers agree (CMission::Close, ReOpen_Unload1); 3 paired calls common	apache-proto-check-g23	2026-12-14
0x2b1d20	0x276370	CSealCtrlAi::AcquireDatabaseHandles: 2 of 2 callers agree (CMission::Open, ReOpen_Load)	apache-proto-check-g23	2026-12-14
0x2b2140	new	getter of the global byte 0x5d8cf1 (also tested inline by 0x298a60); 10 callers	apache-proto-check-g23	2026-12-14
0x2b2150	0x276690	sealai::get_stance: sampled; callers CTStance::Parse and CTPlay::Parse agree (CTParam::Parse is new)	apache-proto-check-g23	2026-12-14
0x2b2260	0x276770	sealai::get_aiseq: sampled; 4 SOCOM 1 call places agree (CAiSScript Tick, OnSignal, ActivateSequence; KillResponse is gone)	apache-proto-check-g23	2026-12-14
0x2b2300	new	name-to-enum lookup (strcasecmp table); caller CTLookAt::Parse	apache-proto-check-g23	2026-12-14
0x2b2460	0x2767f0	sealai::get_state(const char*): 2 of 2 callers agree	apache-proto-check-g23	2026-12-14
0x2b24e0	0x276870	sealai::get_state(AI_STATE): only caller get_state(const char*) on both sides	apache-proto-check-g23	2026-12-14
0x2b2700	new	name lookup (strcmp table); caller CTParam::Parse	apache-proto-check-g23	2026-12-14
0x2b2960	0x275300	CAiState::~CAiState: CAiState vtable last slot (+0x4c, was +0x38); now also destroys a list member (0x32c440)	apache-proto-check-g23	2026-12-14
0x2b29d0	0x276b70	CAiSPursue::~CAiSPursue: vtable last slot	apache-proto-check-g23	2026-12-14
0x2b2a50	new	CAiSPursue's override of the new CAiState slot +0x44	apache-proto-check-g23	2026-12-14
0x2b2a90	0x276bf0	CAiSAnimate::~CAiSAnimate: vtable last slot	apache-proto-check-g23	2026-12-14
0x2b2b90	0x276d80	CAiSGrenade::~CAiSGrenade: vtable last slot	apache-proto-check-g23	2026-12-14
0x2b2c10	0x276de0	CAiSGrenade::CanPursue: equal bytes, confirmed by CAiSGrenade's slot +0x2c (CanPursue, was +0x28)	apache-proto-check-g23	2026-12-14
0x2b2c20	new	CAiSGrenade's override of the new CAiState slot +0x3c	apache-proto-check-g23	2026-12-14
0x2b2c30	0x276df0	CAiSDeploy::~CAiSDeploy: last slot of the CAiSDeploy vtable on both sides (+0x4c, was +0x38)	apache-proto-check-g23	2026-12-14
0x2b2cb0	new	CAiSDeploy's override of the new CAiState slot +0x3c (same two instructions as CanAttack); the tool's exact pair with CanAttack is wrong	apache-proto-check-g23	2026-12-14
0x2b2cc0	0x276e50	CAiSDeploy::CanAttack: CAiSDeploy vtable slot +0x24 (CanAttack, was +0x20); equal bytes (jr ra; move v0, zero)	apache-proto-check-g23	2026-12-14
0x2b2ce0	0x268320	CSealCtrlAi::OnActionButton: CSealCtrlAi vtable slot +0x78 on both sides; both jr ra; nop	apache-proto-check-g23	2026-12-14
0x2b2cf0	0x268340	CSealCtrlAi::PerformReticleActions: CSealCtrlAi vtable slot +0x84 (was +0x80)	apache-proto-check-g23	2026-12-14
0x2b2d00	0x268330	CSealCtrlAi::PerformProximityActions: CSealCtrlAi vtable slot +0x88 (was +0x84)	apache-proto-check-g23	2026-12-14
0x2b2d30	new	int maximum (_max<int> shape: slt, movn), 24 bytes; caller CAiSGrenade::Tick	apache-proto-check-g23	2026-12-14
0x2b2d50	0x276f00	ai::_max<f>: the same compare-and-select body (one nop fewer); callers ComputeThrowFireParams, CSealCtrl::PostTick, ComputeTimeToImpact agree; this row is new in the map, the tool put _max<f> on 0x2d2900	apache-proto-check-g23	2026-12-14
0x2b2d80	0x276f30	_close_enough<int>: 2 of 2 callers agree (PathFollowTick, UpdateAiMapLoc)	apache-proto-check-g23	2026-12-14
0x2b2f00	0x2770c0	__list_deleter::insert (first instance): CAiSGrenade::Tick calls it three times then the second instance, the same order as SOCOM 1	apache-proto-check-g23	2026-12-14
0x2b3010	0x277240	__list_deleter::erase: called directly by ~CAiSAnimate, whose list destructor 0x276d10 (its SOCOM 1 caller) is inlined	apache-proto-check-g23	2026-12-14
0x2b30d0	0x2772f0	__list_deleter::insert (second instance): fourth insert call in CAiSGrenade::Tick on both sides	apache-proto-check-g23	2026-12-14
0x2d2900	new	float blend (b*t + a*(1-t)), 28 bytes; callers CSealCtrl::PostTick, TickExplosives, 0x2f1070; the tool's unsure pair with _max<f> is wrong (_max<f> is 0x2b2d50)	apache-proto-check-g23	2026-12-14
0x2d2920	new	sinf and cosf of one angle into two outputs; callers CSealCtrl::PostTick, TickExplosives, 0x2f1070	apache-proto-check-g23	2026-12-14
0x2f09c0	new	clears two flag bits at +0x105c when +0x320 and +0x324 are set; called at TurnSetup's places in InStateCrouch and StandTurning	apache-proto-check-g23	2026-12-14
0x2f0a20	new	CZSealBody float getter (+0x89c); callers OnActionButton, PerformProximityActions, BitmapReticule::UpdateColor	apache-proto-check-g23	2026-12-14
0x2f0a30	new	kit set-up helper (IsPrimary, GetIDType); caller CZKit::FirstTickSetup	apache-proto-check-g23	2026-12-14
0x2f0cf0	new	helper of the new 0x2e1a50	apache-proto-check-g23	2026-12-14
0x2f0d80	new	weapon-model helper (GetIDType, 0x38df10, 0x38df00, 0x38def0); callers CZSealBody::Tick, PickupItem	apache-proto-check-g23	2026-12-14
0x2f0eb0	new	weapon-model query of the same family; 7 callers (CanUsePickup, CheckDIShoot, UpdateAimDir, GetNodePos, GetFirepointNode, GetFirepointPos, CHUD::Tick) at the places of SOCOM 1's removed GetCurItemType	apache-proto-check-g23	2026-12-14
0x2f0f70	new	weapon-model helper of the same family; callers PostCreateSeal, CreateNetWeaponPickup, PickupItem, DropItem	apache-proto-check-g23	2026-12-14
0x2f1010	new	clears two projectile lists (CZProjectileList::Clear twice); caller CZSealBody::OnDeath	apache-proto-check-g23	2026-12-14
0x2f1070	new	1444-byte grenade throw on death (BaseAnim wrapper 0x2b4ea0, PartInSpace, ComputeMaxVel, ComputeElevOfs, ComputeTimeToImpact, Fire); caller CZSealBody::OnDeath	apache-proto-check-g23	2026-12-14
0x2f1620	new	vector insert helper; caller PickupItem at SOCOM 1's SetItemModel place	apache-proto-check-g23	2026-12-14
0x322990	new	walks the global list at 0x5c1878 for an entry whose +0x58 equals the argument, then calls 0x322880; callers AllowCommand, AllowCommandHOLDPOS, AllowCommandFOLLOW; the tool's unsure pair with GetAiStateEnum is wrong (GetAiStateEnum is 0x2b1930)	apache-proto-check-g23	2026-12-14
0x324340	0x276e60	CAiSAction::~CAiSAction: last vtable slot on both sides	apache-proto-check-g23	2026-12-14
0x3243c0	0x266be0	CAiSAction::Tick: sampled; CAiSAction vtable slot +0x10 on both sides	apache-proto-check-g23	2026-12-14
0x324a10	new	action lookup (GetActionById, 0x1c8200, 0x1c8110); callers PathFollowTick, OnCommand, CTState::Tick, CAiSBreach::Tick	apache-proto-check-g23	2026-12-14
0x324ba0	0x267330	CAiSAction::GetStatus: CAiSAction vtable slot +0x18 (was +0x14)	apache-proto-check-g23	2026-12-14
0x324c80	0x2673e0	CAiSAction::OnSignal: vtable slot +8	apache-proto-check-g23	2026-12-14
0x324ec0	0x2675c0	CAiSAction::OnNotify: vtable slot +0xc	apache-proto-check-g23	2026-12-14
0x324fb0	0x2676b0	CAiSAction::CanCheckStuck: vtable slot +0x38 (was +0x34); the same three instructions (field +0x10 now +0x34, sltiu 6); the tool missed it	apache-proto-check-g23	2026-12-14
0x324ff0	0x2676f0	CAiSAction::CanPushAiState: vtable slot +0x1c (was +0x18)	apache-proto-check-g23	2026-12-14
0x325040	new	pushes state 24 through the stack push 0x32bea0 and fills it with a route (0x3260a0) and three fields; callers CAiSGrenade, CAiSPickup, CAiSEvent and CAiSHold ticks, OnCommand, 0x340250; the tool's unsure pair with ActivateSeq is wrong	apache-proto-check-g23	2026-12-14
0x325190	new	state-push helper (0x325670, the push 0x32bea0, 0x3260a0, operator new); caller CAiSHold::Tick	apache-proto-check-g23	2026-12-14
0x325330	new	state-push helper of the same shape; caller CAiSGrenade::Tick	apache-proto-check-g23	2026-12-14
0x3254d0	new	state-push helper of the same shape; callers CAiSHostage::Tick, CAiSShotAt::Tick, 0x33a630	apache-proto-check-g23	2026-12-14
0x325670	new	cover-position search shared by the three helpers above	apache-proto-check-g23	2026-12-14
0x325af0	new	CAiSPlan::Tick (slot +0x10 of the new CAiSPlan vtable 0x554710)	apache-proto-check-g23	2026-12-14
0x325f00	new	CAiSPlan path set-up (AppendPathLoc, RegisterPathPlan); caller 0x325af0	apache-proto-check-g23	2026-12-14
0x3260a0	new	puts a map location into a state's route vector; callers 0x325040, the three push helpers, CAiSRush::Tick, 0x337e20	apache-proto-check-g23	2026-12-14
0x326140	new	12-byte helper; caller 0x337e20	apache-proto-check-g23	2026-12-14
0x326150	new	CAiSPlan::OnSignal (slot +8 of the CAiSPlan vtable)	apache-proto-check-g23	2026-12-14
0x326290	new	CAiSPlan::GetStatus (slot +0x18 of the CAiSPlan vtable)	apache-proto-check-g23	2026-12-14
0x3262a0	0x2eb0a0	CAiSCQBAttack::Tick: sampled; CAiSCQBAttack vtable slot +0x10 on both sides	apache-proto-check-g23	2026-12-14
0x326410	0x2eb1f0	CAiSCQBAttack::OnSignal: vtable slot +8	apache-proto-check-g23	2026-12-14
0x326490	0x2eb270	CAiSUnknown::Tick: CAiSUnknown vtable slot +0x10 on both sides; grown from 8 to 148 bytes (three virtual calls, a flag at +0x4a); the tool missed it	apache-proto-check-g23	2026-12-14
0x326530	0x2eb280	CAiSUnknown::OnSignal: CAiSUnknown vtable slot +8 on both sides; grown from 8 to 128 bytes (SetAiMode, 0x2ab190); the tool missed it	apache-proto-check-g23	2026-12-14
0x3265b0	0x2eb290	CAiSSuspended::Tick: vtable slot +0x10	apache-proto-check-g23	2026-12-14
0x326780	0x2eb450	CAiSSuspended::OnSignal: vtable slot +8	apache-proto-check-g23	2026-12-14
0x3269b0	0x2eb640	CAiSBreach::Tick: vtable slot +0x10	apache-proto-check-g23	2026-12-14
0x327870	new	368-byte helper of CAiSBreach::Tick (no calls)	apache-proto-check-g23	2026-12-14
0x3279e0	0x2ec790	CAiSBreach::GetStatus: vtable slot +0x18 (was +0x14)	apache-proto-check-g23	2026-12-14
0x327bb0	0x2ec8f0	CAiSBreach::OnSignal: vtable slot +8	apache-proto-check-g23	2026-12-14
0x327d40	0x2eca60	CAiSScript::Tick: vtable slot +0x10	apache-proto-check-g23	2026-12-14
0x3280f0	0x2ece30	CAiSScript::OnSignal: vtable slot +8	apache-proto-check-g23	2026-12-14
0x328440	0x2ed130	CAiSScript::OnNotify: sampled; vtable slot +0xc	apache-proto-check-g23	2026-12-14
0x3284d0	new	CAiSScript's new CanAttack override (slot +0x24; SOCOM 1's CAiSScript used the base); 8 bytes equal to CAiSUnknown::Tick, hence the tool's exact pair, which is wrong	apache-proto-check-g23	2026-12-14
0x3284e0	0x2ecdb0	CAiSScript::CanPursue: vtable slot +0x2c (was +0x28)	apache-proto-check-g23	2026-12-14
0x328540	0x2ed1b0	CAiSScript::CanPushAiState: vtable slot +0x1c (was +0x18)	apache-proto-check-g23	2026-12-14
0x328640	0x2ed290	CAiSScript::ActivateSequence: callers InitAiBrain and ActivateSeq (0x3287f0) agree; 6 of 6 paired calls common	apache-proto-check-g23	2026-12-14
0x3287a0	new	SequenceExists wrapper; callers OnCommand, 0x2ccb90	apache-proto-check-g23	2026-12-14
0x3287f0	0x2ed3f0	CSealCtrlAi::ActivateSeq: tests that the top state's enum is 1 (SOCOM 1: AiStateIs(1)) and calls CAiSScript::ActivateSequence on it; called only by CAiSEvent::Tick, SOCOM 1's only caller; the tool left it unpaired	apache-proto-check-g23	2026-12-14
0x3288b0	0x2ed4b0	CAiSGoto::Tick: sampled; CAiSGoto vtable slot +0x10 on both sides	apache-proto-check-g23	2026-12-14
0x3293a0	0x2ee110	CAiSGoto::OnSignal: vtable slot +8	apache-proto-check-g23	2026-12-14
0x329510	0x2ee430	CAiSPickup::Tick: vtable slot +0x10	apache-proto-check-g23	2026-12-14
0x329740	new	helper (0x286d10); callers 0x301e70, 0x301f90	apache-proto-check-g23	2026-12-14
0x3297b0	0x2ee5f0	CAiSPickup::OnSignal: vtable slot +8	apache-proto-check-g23	2026-12-14
0x329800	0x2ee660	CSealCtrlAi::StateTick: 2 of 2 callers agree (PreTick, SetAiEnabled)	apache-proto-check-g23	2026-12-14
0x329cc0	new	squared x-z distance of two points; caller StateTick	apache-proto-check-g23	2026-12-14
0x329d00	new	returns a0+28; caller StateTick; the tool's unsure pair with list front is wrong	apache-proto-check-g23	2026-12-14
0x329d10	new	location accessor; caller StateTick	apache-proto-check-g23	2026-12-14
0x329d90	0x2ef2e0	CSealCtrlAi::SetAiState: 3 of 3 callers agree (PostTick, InitAiBrain, OnCommand); CanPushAiState then the stack's set 0x32bd40	apache-proto-check-g23	2026-12-14
0x329df0	0x2ef150	CSealCtrlAi::PushAiState: CanPushAiState, then the push 0x32bea0 on the state stack at this+0x40c (SOCOM 1's list at +0x3d0); called at SOCOM 1's PushAiState places in 25 paired callers (CheckStuck, OnSeeCorpse, CAiSRescued::Tick, AttackTick, PathFollowTick, SetSnoozing, OnStunDamage, SetAiEnabled, SensorPreTick, HandleEvent, CAiSRush::Tick and others); the tool pairs it with taskFindParam (list b)	apache-proto-check-g23	2026-12-14
0x329e90	0x2ef020	CSealCtrlAi::PopAiState(): forwarder to the plain pop 0x32bc10 (erase, Signal, UpdateStackFlags), called by CAiSEvent::Tick, SOCOM 1's only caller; list b row on the SOCOM 2 side	apache-proto-check-g23	2026-12-14
0x329ea0	0x2eed60	CSealCtrlAi::PopAiState(AI_STATE): forwarder to the stack method 0x32b960, called at all 3 SOCOM 1 call places (AnimSignal, SetSnoozing, SetAiEnabled); list b row on the SOCOM 2 side	apache-proto-check-g23	2026-12-14
0x329ec0	0x2ef610	CSealCtrlAi::CanPushAiState: callers AllowCommand, AllowCommandFOLLOW, CAiSBreach::Tick, CAiSGoto::Tick, StateTick, SetAiState and the PushAiState pair agree	apache-proto-check-g23	2026-12-14
0x32a0c0	0x2ef830	CSealCtrlAi::ClearAiState: 5 of 6 callers agree (ResetToInitialState, OnDeath, InitAiBrain, OnMissionEnd, OnCommand)	apache-proto-check-g23	2026-12-14
0x32a150	new	forwarder to the stack's find-by-enum 0x32c220; callers OnCommand, CAiSBreach::Tick, CAiSHostage::Tick, SetAvoidGoal, 0x2ccb90	apache-proto-check-g23	2026-12-14
0x32a160	0x2efa10	CSealCtrlAi::GetAiState() const: twin of GetAiState() 0x32a1a0 as in SOCOM 1 (top of the stack or the default state 0x5c19d0, SOCOM 1 0x521ea0); its callers GetAiNetState and GetAiStateEnum agree; this row is new in the map	apache-proto-check-g23	2026-12-14
0x32a1a0	0x2efa60	CSealCtrlAi::GetAiState(): 41 SOCOM 1 call places agree	apache-proto-check-g23	2026-12-14
0x32a1e0	new	helper (0x2a0b90, 0x2a0b20); caller 0x338a30	apache-proto-check-g23	2026-12-14
0x32a270	new	helper (0x2a0bf0); caller CAiSEvent::Tick	apache-proto-check-g23	2026-12-14
0x32a2c0	new	helper of CAiSHostage::Tick	apache-proto-check-g23	2026-12-14
0x32a350	new	helper of CAiSHostage::Tick	apache-proto-check-g23	2026-12-14
0x32a3a0	new	helper of CAiSHostage::Tick	apache-proto-check-g23	2026-12-14
0x32a430	new	split out of CAiState::Signal (SetStance, 0x2ab980, SetAiMode, 0x2aed50); caller 0x32b010	apache-proto-check-g23	2026-12-14
0x32a630	0x2efef0	CAiState::Create: operator new and Reset per state with the state vtables (both list every CAiState vtable); called by the stack's push and set as Create was by PushAiState and SetAiState; the tool left it unpaired	apache-proto-check-g23	2026-12-14
0x32adf0	new	helper of CAiState::Create 0x32a630	apache-proto-check-g23	2026-12-14
0x32af80	new	helper of CAiState::Create 0x32a630	apache-proto-check-g23	2026-12-14
0x32af90	new	helper of CAiState::Create 0x32a630	apache-proto-check-g23	2026-12-14
0x32afa0	0x26bc60	Rfloat::operator=(float): equal bytes (16); callers in SOCOM 2 are the new Create 0x32a630 and constructors	apache-proto-check-g23	2026-12-14
0x32afb0	new	wrapper of the list constructor 0x32cbd0; caller CAiState::Create	apache-proto-check-g23	2026-12-14
0x32afe0	new	wrapper of the list constructor 0x32cbb0; caller CAiState::Create	apache-proto-check-g23	2026-12-14
0x32b010	0x2efab0	CAiState::Signal: the same calls (GetSealByIndex, SetAiMode twice, SetTrigger twice, SetStanceTimer, ClearGoal four times), 1136 bytes against 1088; called by the stack's push, set and pop; the tool left it unpaired	apache-proto-check-g23	2026-12-14
0x32b480	new	calls CAiState::Signal 0x32b010; callers SetSleeping, OnCommand	apache-proto-check-g23	2026-12-14
0x32b4d0	0x2eea20	CSealCtrlAi::UpdateStackFlags: called at its places in the constructor, AnimSignal, StateTick and ClearAiState, and by the stack's push, set and pop; GetStateMask's mask table is inlined into it (constant 0x3ffffbd6 is built in both); the tool left it unpaired	apache-proto-check-g23	2026-12-14
0x32b8f0	new	state-stack method (pop then UpdateStackFlags); callers ClearAiState, Signal, 0x338b80	apache-proto-check-g23	2026-12-14
0x32b960	new	state-stack pop(state); caller the forwarder 0x329ea0	apache-proto-check-g23	2026-12-14
0x32ba10	new	state-stack method (pops twice); caller the forwarder 0x329e50	apache-proto-check-g23	2026-12-14
0x32bae0	new	state-stack pop-to(state); caller the forwarder 0x329e70	apache-proto-check-g23	2026-12-14
0x32bc10	new	state-stack pop() (Signal, erase, Signal, UpdateStackFlags); 6 callers	apache-proto-check-g23	2026-12-14
0x32bd40	new	state-stack set(state) (Create, insert, Signal, erase); caller SetAiState	apache-proto-check-g23	2026-12-14
0x32bea0	new	state-stack push(state) (Signal, Create, insert, ActivateSequence, UpdateStackFlags); 9 callers	apache-proto-check-g23	2026-12-14
0x32bff0	new	state-stack update called first in StateTick	apache-proto-check-g23	2026-12-14
0x32c190	new	state-stack remove_if plus erase; caller StateTick	apache-proto-check-g23	2026-12-14
0x32c220	new	state-stack find by enum; callers StateTick and the forwarder 0x32a150	apache-proto-check-g23	2026-12-14
0x32c2e0	new	state-stack top() const (a0 is ctrl+0x40c; returns 0 when empty, no default state); 14 of SOCOM 1's const GetAiState call places and AiStateIs's places now call it directly; the tool's pair with GetAiState() const is wrong (that is 0x32a160)	apache-proto-check-g23	2026-12-14
0x32c310	new	byte twin of 0x32c2e0 (non-const top); callers CAiSGrenade, CAiSRush, CAiSEvent and CAiSHold ticks	apache-proto-check-g23	2026-12-14
0x32c340	new	list clear (erase loop); callers ~CSealCtrlAi and 0x32c440	apache-proto-check-g23	2026-12-14
0x32c440	new	destructor of CAiState's new list member: called by ~CAiState and every state destructor; the tool's pair with CAiSAnimate's list destructor is wrong	apache-proto-check-g23	2026-12-14
0x32c4d0	new	list constructor wrapper; callers CAiState::Reset, PrivateNotify, Create, 0x33da50	apache-proto-check-g23	2026-12-14
0x32c510	new	CAiHidePlanner virtual (slot +8 of the new CAiHidePlanner vtable 0x5546f0)	apache-proto-check-g23	2026-12-14
0x32c520	new	CAiHidePlanner virtual (slot +0xc; ComputeLineVisibility)	apache-proto-check-g23	2026-12-14
0x32c660	new	CAiHidePlanner virtual (slot +0x10)	apache-proto-check-g23	2026-12-14
0x32c670	new	CAiSPlan::~CAiSPlan (last slot of the CAiSPlan vtable)	apache-proto-check-g23	2026-12-14
0x32c720	0x2eb030	CAiSCQBAttack::~CAiSCQBAttack: last vtable slot	apache-proto-check-g23	2026-12-14
0x32c7a0	0x2eb090	CAiSCQBAttack::CanAttack: CAiSCQBAttack vtable slot +0x24 (was +0x20); equal bytes; the tool missed it	apache-proto-check-g23	2026-12-14
0x32c7b0	0x2f0780	CAiSUnknown::~CAiSUnknown: last vtable slot; also registered by __sinit_seal_aistate.cpp on both sides	apache-proto-check-g23	2026-12-14
0x32c830	0x2f07e0	CAiSSuspended::~CAiSSuspended: sampled; last vtable slot	apache-proto-check-g23	2026-12-14
0x32c8b0	0x2f0840	CAiSSuspended::CanAttack: vtable slot +0x24 (was +0x20); equal bytes	apache-proto-check-g23	2026-12-14
0x32c8c0	0x2f0850	CAiSSuspended::CanPursue: vtable slot +0x2c (was +0x28); equal bytes	apache-proto-check-g23	2026-12-14
0x32c8e0	new	CAiSBreach's override of the new CAiState slot +0x3c	apache-proto-check-g23	2026-12-14
0x32c8f0	0x2f0870	CAiSScript::~CAiSScript: last vtable slot	apache-proto-check-g23	2026-12-14
0x32c970	0x2f08d0	CAiSGoto::~CAiSGoto: last vtable slot	apache-proto-check-g23	2026-12-14
0x32c9f0	new	CAiSGoto's override of the new CAiState slot +0x40	apache-proto-check-g23	2026-12-14
0x32ca00	new	CAiSGoto's override of the new CAiState slot +0x3c	apache-proto-check-g23	2026-12-14
0x32ca20	0x2f0990	CAiSPickup::~CAiSPickup: last vtable slot	apache-proto-check-g23	2026-12-14
0x32caa0	0x2f09f0	std::remove_if: calls the paired remove_copy_if 0x32cbf0 on both sides; its caller is the stack's 0x32c190, called from StateTick (SOCOM 1: StateTick directly)	apache-proto-check-g23	2026-12-14
0x32cbb0	0x2f0ae0	__list_deleter constructor: equal bytes; reached from CAiState::Create on both sides (through 0x32afe0)	apache-proto-check-g23	2026-12-14
0x32cbd0	0x2f0b00	__list_deleter constructor: equal bytes; reached from CAiState::Create on both sides (through 0x32afb0)	apache-proto-check-g23	2026-12-14
0x32cbf0	0x2f0b20	std::remove_copy_if: sampled; only caller remove_if on both sides	apache-proto-check-g23	2026-12-14
0x32ccf0	new	884-byte event handler helper (IsTargetValid, AcquireAiAware, CanSeeLine); caller HandleEvent	apache-proto-check-g23	2026-12-14
0x3329b0	new	sets two Rfloat ranges (+0/+4 and +8/+0xc), evaluates both inline (rand) and stores the sum at +0x10; callers CSealCtrlSquirm and CTurret constructors, CTurretDef constructor, 0x33da50; the tool's pair with Rfloat::operator float is wrong	apache-proto-check-g23	2026-12-14
0x333c10	0x2f8930	CSealCtrl::ScanTick: 2 of 2 callers agree (CSealCtrlAi::Tick, CSealCtrl::Tick)	apache-proto-check-g23	2026-12-14
0x3343a0	new	look helper (GetLookDir); caller CAiSAction::Tick	apache-proto-check-g23	2026-12-14
0x3343f0	0x2f90b0	CSealCtrl::ClearLook: 7 callers agree (CAiSPursue::Tick, CAiSDeploy::OnSignal, UpdateThrowFireParams, PreTick, InitAiBrain, CSealCtrl::Tick, the constructor)	apache-proto-check-g23	2026-12-14
0x334480	0x2f9130	CSealCtrl::SetLookDirR: 2 of 2 callers agree	apache-proto-check-g23	2026-12-14
0x334580	0x2f9220	CSealCtrl::SetLookDirW(AI_LOOK, DIR): sampled; callers LookAroundTick, IdleTick, CAiSHold::Tick agree	apache-proto-check-g23	2026-12-14
0x334620	0x2f92b0	CSealCtrl::SetLookDirW(AI_LOOK, const CPnt3D*): callers CAiSGrenade::Tick, FireWhenReady, CAiSGoto::Tick agree	apache-proto-check-g23	2026-12-14
0x334720	new	look helper (GetCellCenter, SetDefaultLookParams); caller CAiSAction::Tick	apache-proto-check-g23	2026-12-14
0x334840	new	look setter (SetDefaultLookParams); callers CTLookAt Tick and Begin, CAiSHostage::Tick, 0x33dd20	apache-proto-check-g23	2026-12-14
0x334900	0x2f93a0	CSealCtrl::SetLookPosW: sampled; 8 callers agree (CAiSPursue::Tick, ConfirmAiState, PreTick, CAiSBreach::Tick, EventTick, CAiSEvent::Tick, CAiSShotAt::Tick and others)	apache-proto-check-g23	2026-12-14
0x334970	0x2f9400	CSealCtrl::SetDefaultLookParams: 6 of 6 callers agree (ScanTick, ClearLook, SetLookDirR, both SetLookDirW, SetLookPosW)	apache-proto-check-g23	2026-12-14
0x334d90	0x2f9840	CSealCtrl::SetScanAngle: callers CAiSPursue::Tick, CAiSEvent::Tick, CAiSHold::Tick agree	apache-proto-check-g23	2026-12-14
0x334da0	0x2f9860	CSealCtrl::ModifyLookFlags: 9 callers agree	apache-proto-check-g23	2026-12-14
0x334dc0	0x2f9880	CSealCtrl::SetLookFlags: callers CAiSPursue::Tick and CTLookAt agree	apache-proto-check-g23	2026-12-14
0x334dd0	0x2f9890	CSealCtrl::SetLookTimer: sampled; 9 callers agree; the stored field moved from +0x14 to +0x18	apache-proto-check-g23	2026-12-14
0x334de0	0x2f98a0	CSealCtrl::SetLookRate: the next setter after SetLookTimer on both sides; stores the float and clears the next word with the same +4 shift (+0x18/+0x1c to +0x1c/+0x20); its callers differ (CTLookAt::Begin, CAiSEvent::Tick against ConfirmAiState, CTLookAt::Tick)	apache-proto-check-g23	2026-12-14
0x334df0	0x2f0930	CAiSHostage::~CAiSHostage: last vtable slot	apache-proto-check-g23	2026-12-14
0x334e70	new	CAiSHostage's new CanAttack override (slot +0x24); the tool's unsure pair with SetLookRate is wrong	apache-proto-check-g23	2026-12-14
0x334e80	0x2ee250	CAiSHostage::Tick: CAiSHostage vtable slot +0x10 on both sides; reworked (1304 bytes against 388; ClearRoute, AllStop, SetStance still called); the tool missed it	apache-proto-check-g23	2026-12-14
0x3353a0	new	88-byte helper; callers RestrainBuddy, OnCommand	apache-proto-check-g23	2026-12-14
0x335400	new	CAiSHostage's new CanScan override (slot +0x28)	apache-proto-check-g23	2026-12-14
0x335410	new	CAiSHostage's new CanPushAiState override (slot +0x1c)	apache-proto-check-g23	2026-12-14
0x335470	0x2ee3e0	CAiSHostage::OnSignal: sampled; vtable slot +8 on both sides	apache-proto-check-g23	2026-12-14
0x3354d0	0x2f9910	CAiSAvoid::Tick: vtable slot +0x10	apache-proto-check-g23	2026-12-14
0x3357c0	0x2f9cb0	CAiSAvoid::SetAvoidGoal: caller CheckStuck agrees; 20 paired calls in the same order	apache-proto-check-g23	2026-12-14
0x336060	0x2fa470	CAiSAvoid::SetAvoid: caller CAiStuck::UpdateSeal agrees	apache-proto-check-g23	2026-12-14
0x336250	0x2fa660	CAiSAvoid::OnSignal: vtable slot +8	apache-proto-check-g23	2026-12-14
0x33b4d0	0x2f98b0	CAiSAvoid::~CAiSAvoid: last vtable slot	apache-proto-check-g23	2026-12-14
0x33faf0	new	stores a1->+4 (or 0) at this+0x42c; callers InitAiBrain and the CSealCtrlAi constructor; the tool's unsure pair with the event-handle list constructor is wrong	apache-proto-check-g23	2026-12-14
0x33fb10	new	forwarder to 0x33f8c0; callers OnWeaponHit, OnWeaponEvent, PreTick(float, void*), 0x2afc90	apache-proto-check-g23	2026-12-14
0x33fb20	new	destructor slot of a new vtable (word 0x554ef8)	apache-proto-check-g23	2026-12-14
0x33fba0	new	destructor slot of a new vtable (word 0x554f18)	apache-proto-check-g23	2026-12-14
0x33fc20	new	destructor slot of a new vtable (word 0x554f38)	apache-proto-check-g23	2026-12-14
0x33fca0	new	helper; caller 0x33e580	apache-proto-check-g23	2026-12-14
0x3847f0	new	explosion-cone test for CZProjectile::GetDamage (GetExplosionRadius, tan, the cone test); sits among the CZProjectile code; the tool's unsure pair with CAiCone::ContainsPoint is wrong	apache-proto-check-g23	2026-12-14
0x54c850	0x483b90	__sinit_seal_ai.cpp: table position 67 on both sides, between seal.cpp and seal_anim.cpp; its data block is used by the paired LookAroundTick, ComputeThrowFireParams, PreTick, Initalize, AcquireDatabaseHandles and ScanTick	apache-proto-check-g23	2026-12-14
0x54dfd0	0x4852e0	__sinit_seal_aiscan.cpp: table position 92 on both sides, between seal_handsig.cpp and seal_airesponse.cpp; same calls (CSTable constructor, __register_global_object)	apache-proto-check-g23	2026-12-14
removed	0x269130	CSealCtrlAi::SetRouteSearchLimit: CAiSEvent::Tick, its only caller, calls nothing that stores a uint at its place; the tool's unsure pair with 0x334de0 (a float setter) is wrong	apache-proto-check-g23	2026-12-14
removed	0x26bc70	CSealCtrlAi::CanEngageTarget: AttackTick, its only caller, calls nothing at its place	apache-proto-check-g23	2026-12-14
removed	0x270380	CSealCtrl::ComputeTurnThrottle: no SOCOM 2 code builds its two turn constants; at its places in CreepTick and PathFollowTick SOCOM 2 calls nothing like it (only _min<f>)	apache-proto-check-g23	2026-12-14
removed	0x2734c0	CAiCone::ContainsPoint: no twin in SOCOM 2; at six of its seven places (CSealCtrlAi::Tick, DoRespawn, _GetTargetPerception, PreTick, CTInView::Tick, HandleEvent) SOCOM 2 calls no such function; GetDamage's place calls the new 0x3847f0	apache-proto-check-g23	2026-12-14
removed	0x2737f0	CSealCtrlAi::PlayAnim(const char*, SEAL_STATE): no SOCOM 2 function calls FindAnimType then PlayAnim; at its place in CAiSEvent::Tick SOCOM 2 calls the new 0x338a30	apache-proto-check-g23	2026-12-14
removed	0x275290	__list_deleter<CAiEventHandle>::~__list_deleter: inlined; ~CSealCtrlAi calls its erase 0x1b0f10 at its place	apache-proto-check-g23	2026-12-14
removed	0x275d70	CSealCtrlAi::get_valve(SEAL_VALVE): inlined; Initalize, its only caller, calls nothing at its place	apache-proto-check-g23	2026-12-14
removed	0x275ed0	CSealCtrlAi::AiStateIs(AI_STATE, mask): its only caller ComputeVisibility is removed	apache-proto-check-g23	2026-12-14
removed	0x275f60	CSealCtrlAi::AiStateIs(AI_STATE) const: inlined; at its places (CanUseRestraint, Fire, HandleRemotePlaceExplosive, SensorPreTick, CTPursue::Tick, CTInState::Tick, CanExtractEscortee, CAiSAvoid::Tick, SetAvoid) SOCOM 2 calls the state stack's top 0x32c2e0 and tests the enum byte	apache-proto-check-g23	2026-12-14
removed	0x276ca0	__list_deleter::~__list_deleter (CAiSAnimate's first list): inlined; ~CAiSAnimate calls its erase 0x2b2dc0 directly	apache-proto-check-g23	2026-12-14
removed	0x276d10	__list_deleter::~__list_deleter (CAiSAnimate's second list): inlined; ~CAiSAnimate calls its erase 0x2b3010 directly	apache-proto-check-g23	2026-12-14
removed	0x276ed0	CSealCtrlAi::GetJumpFlag: SOCOM 1's CSealCtrlAi-only slot +0xa4 is gone; SOCOM 2's +0xa4 is the new GetAiStateEnum override; the tool's unsure pair with 0x2b2ce0 is wrong	apache-proto-check-g23	2026-12-14
removed	0x276f70	__list_deleter<CAiEventHandle> constructor: the CSealCtrlAi constructor, its only caller, constructs no such list in SOCOM 2 (~CSealCtrlAi erases it directly)	apache-proto-check-g23	2026-12-14
removed	0x277210	compressed_pair_imp::first: inlined; the paired insert 0x2b2f00 calls nothing at its place	apache-proto-check-g23	2026-12-14
removed	0x277220	compressed_pair_imp::second: inlined into the paired insert 0x2b2f00	apache-proto-check-g23	2026-12-14
removed	0x277230	compressed_pair_imp::compressed_pair_imp: inlined into the paired insert 0x2b2f00	apache-proto-check-g23	2026-12-14
removed	0x277450	compressed_pair_imp::first: inlined into the paired insert 0x2b30d0	apache-proto-check-g23	2026-12-14
removed	0x277460	compressed_pair_imp::second: inlined into the paired insert 0x2b30d0	apache-proto-check-g23	2026-12-14
removed	0x277470	compressed_pair_imp::compressed_pair_imp: inlined into the paired insert 0x2b30d0	apache-proto-check-g23	2026-12-14
removed	0x2b37c0	CZSealBody::TurnSetup: at its places in InStateCrouch and StandTurning SOCOM 2 calls 0x2f09c0, which only clears two bits at +0x105c and calls nothing (SOCOM 1 calls Top, Representative and FootInSpace twice)	apache-proto-check-g23	2026-12-14
removed	0x2b3860	CZSealBody::FootInSpace: only caller TurnSetup is removed	apache-proto-check-g23	2026-12-14
removed	0x2ec780	__list_deleter<const void*>::front: inlined; the state list became the new stack class	apache-proto-check-g23	2026-12-14
removed	0x2eccf0	CAiSScript::KillResponse: inlined; at its places in CAiSScript::Tick and StateTick SOCOM 2 calls SequenceRunning, get_aiseq, StopSequence and ResumeSequence directly	apache-proto-check-g23	2026-12-14
removed	0x2ee9e0	CSealCtrlAi::DeleteIfAvoidState: StateTick, its only caller, now calls the stack's remove_if wrapper 0x32c190 instead	apache-proto-check-g23	2026-12-14
removed	0x2eebd0	CSealCtrlAi::GetStateMask: inlined into UpdateStackFlags 0x32b4d0, which builds its mask constants	apache-proto-check-g23	2026-12-14
removed	0x2ef4f0	CSealCtrlAi::HasFlags: only caller CanEngageTarget is removed	apache-proto-check-g23	2026-12-14
removed	0x2ef5f0	CSealCtrlAi::FindAiState: inlined; at its places in DoSetStance, CSealCtrlAi::Tick, SensorPreTick and others SOCOM 2 calls nothing new	apache-proto-check-g23	2026-12-14
removed	0x2ef9c0	CSealCtrlAi::GetPrevState: CAiSAvoid::Tick, its only caller, calls nothing at its place	apache-proto-check-g23	2026-12-14
removed	0x2f9ba0	CAiSAvoid::InitAvoid: SensorPreTick, its only caller, calls nothing at its place	apache-proto-check-g23	2026-12-14
```
