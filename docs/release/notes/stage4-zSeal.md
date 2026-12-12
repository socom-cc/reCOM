# Stage 4: gamez/zSeal, part A (seal, seal_create, seal_anim, seal_cfg, seal_dyn, seal_ik, seal_squirm, seal_handsig, seal_ex, seal_aimoves; CZSealBody)

Part A of gamez/zSeal: the rows of `src/gamez/zSeal/seal.cpp` (56 deviating, 13 new with the
census's two, 3 removed), `seal_create.cpp` (8), `seal_anim.cpp` (5 deviating, 3 new),
`seal_cfg.cpp` (15), `seal_dyn.cpp` (1), `seal_ik.cpp` (1), `seal_squirm.cpp` (3), `seal_handsig.cpp`
(1), `seal_ex.cpp` / `seal_aimoves.cpp` (exact only), their data rows, and in `zseal.h` the complete
layout of CZSealBody and its vtables. The later parts write `stage4-zSeal-b.md` etc.
Worker `socom-release-stage4-w32`, 2026-12-04.

Second agent: `socom-release-stage4-check-k35`, 2026-12-04: two faults (Tick cleared a time-dead count the release does not have and never reset the death-anim count, which the release clears while the seal is alive; UpdateAiEvent's 1e-6 was one bit under the release's word) and two wrong statements about statics (init$2856 is kept; PostComputeNextPosition's radius and push limit were swapped), corrected and rechecked; CZSealBody's layout at 323 offsets of 191 members and against the port compiler's order of all 220, both vtables word for word, the hard functions and all new ones read in full, 854 literal and word loads; 27 data pairs settled: matches the release.

Second reading: `socom-release-stage4-check-k53`, 2026-12-11 (the functions the first checker covered by script only): collideCylinders matches; CharacterDynamics::Load left the five cameras' m_cam_offset unset where both executables start it at (0, 0, 0) (0x296d48, 0x296e58, 0x296f64, 0x297070, 0x29717c (release)): a source fault of both lanes, not a release change; corrected by the coordinator and rechecked by `socom-release-stage4-check-k57` (RECHECK k57: CLEAN).

Cross-part audit: `socom-release-stage4-check-k56`, 2026-12-11 (the whole module, all thirteen parts): the port compiler's layouts of the zSeal classes agree with the digest's release layouts (member order, bit positions and widths); 2098 accesses to members of another part's class in about 309 paired functions compared with the release by offset, width, kind and bit, the 16 flagged places read at the instruction: no fault. Limits of the method: an access counts as matching when the same offset, width and kind occurs anywhere in the paired function (the base register is checked only at the places read by hand); release accesses the source never names were not looked for; 12 accesses with a variable index and the lambda closures' own captures were not compared.

Method: both executables' listings (`build/release/stage4-check-k8`) sliced per map row and diffed
with branch targets, callees and data folded through the maps (`build/release/stage4-w32/dr.py`,
`L.py`); the prototype's DWARF layout of CZSealBody (`dw.py`) against every release access
(`acc.py`, the constructor's and destructor's stores, `bits.py` for the bit tests of all paired
functions); vtables word for word (`vt.py`); for every deviating row the immediate constants
(`konst.py`); every string and data word that the 195 paired functions of the part load (`strs.py`:
1396 references); the global-flag loads of the deviating rows (`flags.py`). Ghidra not needed.

## Not finished (the coordinator's decision)

- `CZSealBody::ComputeNextPosition` (0x256090 (release)) was worked afterwards by a second worker:
  `stage4-zSeal-a2.md`.
- `CZSealBody::IsStanceBlocked` (0x255da0, new) is written as `return false`: its ray test needs
  `GetNearestBlockingHit` (0x2a8700 (release), seal_env.cpp's new function); the segment it builds
  is described in its comment. Done with zSeal (2026-12-10): seal.cpp:IsStanceBlocked (part D).
- Calls of later parts' new functions are comments at their places: `QueueAltitudeCheck`
  (0x2ad2d0, PostTick), seal_ai.cpp's 0x260270 / 0x260160 (PostComputeNextPosition) and 0x2602e0
  (CollidePlayers), `AlignToRestrainBuddy` / `AlignToStabBuddy` (0x27a420 / 0x27a890, the action
  functions still call RestrainBuddy / StabBuddy). Done with zSeal (2026-12-10): seal.cpp:PostTick (QueueAltitudeCheck), PostComputeNextPosition, CollidePlayers, ApplyRestraint / KnifeAttack (AlignTo*Buddy).
  While seal_ai's 0x260160 waits, the source pushes every seal off the AI map cells; the release
  gives an AI with flag 0x4 at ai+0x304 no push. Done with zSeal (2026-12-10): seal.cpp:PostComputeNextPosition (UpdateCell).
- For the seal_ai.cpp part, the release's seven hostage-anchor call sites: DeleteHostageAnchor at
  0x261240 / 0x272090 / 0x273b54; CreateHostageAnchor(4) at 0x27207c / 0x274efc; CreateHostageAnchor(8)
  at 0x274c84 and CreateHostageAnchor(9) at 0x274c98 (these two not written yet). Done with zSeal (2026-12-10): seal_ai.cpp:SetAiNetState, OnDeath, InitAiBrain, CAiSEscort (all seven).

## Layouts

### CZSealBody (4416 bytes, 4480 in the release)

The size from operator new in Create and CreateRemoteSeal (`li a0,4480`, 0x2955a0, 0x295060
(release)). Offsets are the executables' (GCC adds the vtable pointer and other string sizes; the
header keeps the executables' order, not their offsets). CEntity (+0, 272 bytes) and CBody (+0x110,
72) keep their sizes (zEntity's +12 lies inside CEntity's padding).

| prototype | release | member | evidence |
|---|---|---|---|
| +0x178 bits 0, 1..31 | +0x178 bit 0, bit 1, bit 2, 3..31 | `m_useCachedReticuleSeal`; `m_QueryCharacterAltitude` (moved from +0xde8 bit 0); `m_crouch_to_stand` (new, guess) | CacheReticuleSeal / GetReticuleSeal bit 0; CollidePlayers sets bit 1 (0x259c24), SealGetAltitude / PostCheckDIDown read it; InStateCrouch sets / clears bit 2 (0x284fcc, 0x2850f0), GetStance reads it (0x288c1c), the ctor clears it (0x25d654) |
| - | +0x17c | `u8 m_death_ticks` (new, guess) | PreTick increments it per dead hit (0x25be80); WeaponHitAnim stops at 30 (0x29cd74); ctor 0 (0x25eb08) |
| +0x17c | +0x17d | `m_TriggerCount` | SaveFireMessage 0x2062e8, UpdateLocalSeal 0x2071bc, PostCreateSeal 0x295ca0 |
| +0x320, +0x340, +0x360 | +0x360, +0x320, +0x340 | `m_last_altitude`, `m_last_reticule`, `m_last_reticule_action` (reordered) | the reticule node at +0x33c (CacheReticuleSeal 0x2a7400), the action's at +0x35c (GetReticuleAction), the altitude's normal / node at +0x370 / +0x37c (DetachBody, PutdownBuddy, HandleBloodDrip, both TeleportTo, 0x2ad0e0) |
| - | +0x384, +0x388 | `f32 m_concealment`, `u32 m_concealment_frame` (new, guess) | GetConcealment 0x2c0cc0 caches its value and frame stamp; ctor 0 (0x25d960) |
| +0x384 .. +0x464 | +0x38c .. +0x46c | `m_snakePath` .. `m_CurrentBlendAnimType` (+8) | ctor stores; SetSnakePathUpdate; GetMaxXMotion etc. (`m_animset` +0x464) |
| - | +0x470 | `CZAnim *m_action_anim` (new, guess) | CSealCtrl::OnActionButton stores the node action's anim (0x28fcf8); InStateProne / Crouch / Stand stop and clear it; ctor / dtor clear it |
| - | +0x474 | `CZAnim *m_zoom_anim` (new, guess) | SetCurZoomState: "zoom_control" started for binoculars / weapon zoom, stopped otherwise |
| +0x468 .. +0x520 | +0x478 .. +0x530 | `m_charType` .. `m_kit` (+16) | GetCharacter 0x2953f0; m_mp_stats +0x47c, m_stats +0x4d0 (HandleKiller `addiu a0,s0,1232`); OnMissionStart (m_kit) |
| +0xd9c .. +0xde4 | +0xdc0 .. +0xe08 | `m_sealEx` .. `numChords` (+36) | CZKit is 2192 bytes in the release (+20; seal_kit.cpp's part); the ctor's stores 0x25d944.., the action masks, the anchors |
| +0xde8 | - | `m_QueryCharacterAltitude` | moved to +0x178 bit 1 |
| +0xde9 .. +0xe30 | +0xe0c .. +0xe50 | `m_threatdir`, `m_threatscale`, `m_threatangle`, `m_doCZSealBodyPostTick` (+35 / +32) | ctor loops; Tick / PostTick 0x25b194, 0x25a8e8 |
| +0xe34 .. +0xe50 | +0xe54 .. +0xe70 | `dpos`, `m_my`, `next_posw` (+32) | PostComputeNextPosition, ComputeNextPosition |
| - | +0xe70 .. +0xe7c | `m_crouch_thr_x` (strafe), `m_crouch_thr_z` (forward), `m_crouch_wt_x`, `m_crouch_wt_z` (new, guess) | CrouchMoveControl stores them (0x282f10..); Tick_0 scales by them, -99 none (0x27bea8..); SealAnim sets -99 |
| +0xe50 .. +0xeb4 | +0xe80 .. +0xee4 | `m_anim_handled` .. `m_lastkiller_id` (+48) | ctor; HandleKiller 0x299354 (+0xee4); GetTimeDead (+0xed8 m_time_of_death) |
| +0xeb8 | +0xee8 | `m_ClientIndex` | CreateRemoteSeal 0x295388 |
| +0xebc, +0xec1, +0xec2 | - | `m_vote_tally`, `m_voted_against`, `m_local_voted_against` (removed) | the ctor's stores gone; the votes live in the personas (zFTS) |
| +0xec0, +0xec3 .. +0xec7 | +0xeec, +0xeed .. +0xef1 | `m_new_stats`, `m_advance_camera` .. `m_left_game` | PostMortemPreTick (+42), HandleStunDamage |
| +0xec8 .. +0xf5c | +0xef4 .. +0xf88 | `m_full_update_time` .. the two flag words (+44) | ctor; the bit tests of every paired function agree bit for bit (bits.py: 0 differences) |
| +0xf5c bits 6..31 | +0xf88 bits 6..15, +0xf8a | `m_unused_bits` 26 -> 10; `u16 m_ladder_id` (new, guess) | ctor 0xffff (0x25ecb4); ImpactFront stores the ladder's index (0x2ae700), ReleaseLadder 0x297d50 / CanTraverse read it |
| +0xf60 .. +0xf74 | +0xf90 .. +0xfa4 | `m_fwdlook` (16-aligned), `m_zoomval`, `m_fwdhit` (+48) | ctor, dtor |
| - | +0xfa8 | `f32 m_pose_blend_wt` (new, guess) | SmoothBlendWeights / BlendPartPoses; BlendOverlayPreTick and 0x27b620 set it; ctor 0 |
| +0xf78 .. +0xfdc | +0xfac .. +0x1010 | `m_weapons` .. `m_inwateranim` (+52) | dtor, HandleSliding |
| +0xfe0 .. +0x112e | +0x1020 .. +0x116e | `m_wateranimnode` (16-aligned) .. `m_fixed_foot` (+64) | ctor (`addiu a0,v0,4128`), UpdateAimParams etc. |
| +0x1130 | - | `m_TimeSpentDead` (removed) | no access in the release; the prototype's readers were Tick and CTeamMateNames::Tick (now GetTimeDead) |
| +0x1134 | +0x1170 | `m_numDeathAnimsPlayed` (+60; the class is 16-aligned, 4480 bytes) | Tick clears it while alive (0x25b20c); WeaponHitAnim counts it (0x29d2f0, 0x29d370, 0x29d380) |

### CZSealBody's vtables

`__vt__10CZSealBody` 0x4899f0 (release), 21 slots (was 18), word for word: dtor, UpdatePosW,
PreTick, Tick, PostPreTick, PrePostTick, PostTick, **PostPostTick** (0x25a6d0, new), ComputeNextPosition,
UpdateNextPosition, GetTargetPosW, **GetHeadPosW** (0x29dc10), **GetNeckPosW** (0x29db40), TeleportTo x2,
ResetToInitialState, UpdateAiMapLoc, OnMissionStart, OnMissionEnd, OnRecycleEntity, OnDeath. The
CBody table at 0x489a4c (release): @272 dtor, NullNode, @272 GetRootPart, the thunk 0x25ef90 to
BodySetState, GetRootPart, PostMortemPreTick, BodySetState. zseal.h declares the three new
overrides; BodySetState overrides CBody's new virtual (zBody). `__vt__7CSealEx` 0x489d90 follows
CNodeEx's release table (zNode; marked in seal_ex.cpp).

### Other classes (only what part A's functions need)

| class | change | evidence |
|---|---|---|
| CCompassAnchor (hud.h, 24 -> 44 bytes) | `m_setup` bit 20 (new), `m_unused` 12 -> 10; `s32 m_cur_color` +0x18, `s32 m_last_color` +0x1c, `std::vector<CPnt3D> m_colors` +0x20 (all new; names: the user's decisions, rows M11 .. M14: the list holds the anchor's own icon colours, which MapCompass::Tick passes to SetColor) | CreateAnchor's new(44) and stores (0x2527f8..), DeleteAnchor destroys the vector, GetCurrentColor / AddColor |
| CZKit (seal_kit.cpp's) | `ClearSniperKick()` declared (0x2b3a80) | DecrZoomState |
| CSealCtrl (seal_control.cpp's) | `f32 m_pitch_stick` after m_aimYaw (+0x13c (release)); `m_no_aimap_collide` bit 16 of the flag word (+0x172 bit 0) | Tick 0x25ba14; PostComputeNextPosition 0x255670; ThrottlesPreTick stores the stick (0x2926a8) |
| CSealStats | GetPointsEarned removed; Rescue, Bomb, Pack | rows 78 .. 80 |

Seen but left for later parts: CSealCtrl's other shifts (+4 from +0x130, +8 from +0x138), CZKit's
+12 / +20 shifts, CSealCtrlAi's +172 / +184 shifts and the sub-object at +0x2fc used by the three
waiting seal_ai calls, CSealUnit (168 bytes), CAiTarget (+2 from +92), the 20 new CAiState vtable
slots. Done with zSeal (2026-12-10): zseal.h (CSealCtrl, CZKit, CSealCtrlAi, CSealUnit, CAiTarget layouts); the state tables.

## Deviating

Source unchanged (CZSealBody's, CEntity's, CSealCtrl's or CPickup's members at the release's
offsets; GetPosW inline; IsCurrentBlend inline), 44 rows: NetworkPlayerCreate, CurrentPickup(Secondary),
CompassAnchor_MPBase / MPBomb, the eight Action* accessors, ExecuteDelayedAction_Jump / Climb,
SetSnakePathUpdate, PostMortemPreTick, PickupObject, _rethrow_grenade, AddWeapon, OnMissionStart,
CreateAiEvent, HandleWeaponIntersect, HandleSliding; seal_cfg's GpAnim, FirePosAnim, BaseAnim,
BaseAnim_0 x2, GetAnimByType, BindAnimSet, RefPoint, RefPointY, SetMaxMotion, GetMaxZMotion,
GetMaxXMotion; Create, ReCreate, GetCharacter; TurnSetup; ConfigureWeaponAnim, GetRootPos,
SetVertical, Animate. Compiler only: collideCylinders (sqrt.s, div.s), CharacterDynamics::Load
(sqrt.s).

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x251a00 | 0x24d6e0 | TickHeartbeat | the new loop's sound NULL-tested | so |
| 0x251c20, 0x251d90 | 0x24d8f0, 0x24da30 | UnMakeGhost, MakeGhost | unit 24 issues CMD_RADIO_CHANNEL_ZERO / THREE for the seal | so |
| 0x252050 | 0x24dcc0 | DecrZoomState | ClearSniperKick for the binoculars and a weapon's first zoom | so |
| 0x252150 | 0x24ddb0 | IncrZoomState | no InitializeSniperKick | so |
| 0x2522a0 | 0x24df40 | SetCurZoomState | no TriggerPowerReset; NVG range 2; the player's NVG / binoculars clear all targets' visibility; "zoom_control" anim (m_zoom_anim) | so (three file-local helpers for the repeated blocks) |
| 0x2526c0, 0x2527d0 | 0x24e1a0, 0x24e290 | DeleteAnchor, CreateAnchor | the 44-byte anchor; tags 5676 / 5681 (were 4901 / 4906) | so |
| 0x252db0, 0x253150 | 0x24e6c0, 0x24e9f0 | CSealStats::Shot, Hit | hit percentage 0 without shots | so |
| 0x253530, 0x2536b0 | 0x24ed10, 0x24ee90 | ApplyRestraint, KnifeAttack | the round stats (m_stats) count; the release aligns first (AlignTo*Buddy: waits) | so, the align calls a comment. Done with zSeal (2026-12-10): seal.cpp:ApplyRestraint / KnifeAttack. |
| 0x253580 | 0x24ed60 | ExecuteAction_CQBAttack | the victim's killer index, AnnounceKill, HandleKiller(id) | so |
| 0x2537d0, 0x2538c0 | 0x24ef80, 0x24efe0 | TeleportTo x2 | m_last_altitude reset to the new point (normal up) | a file-local helper |
| 0x2539b0, 0x253af0 | 0x24f050, 0x24f180 | Retreat / AdvancePiggyBack | escortees (team 0x20000) skipped | so |
| 0x253f10 | 0x24f590 | SetHealth | a dead body stays dead | so |
| 0x2541f0 | 0x24f6d0 | OnDeath | ReleaseLadder; the player's view reset (SeeFarther, heartbeat, rumble, zoom, SetZoom(1)); headset StopCurrent offline; the kill message moved to AnnounceKill; a remote seal's pistol / throwable nodes off | so |
| 0x254500 | 0x24f9a0 | NormalizeToTerrain | (Pow gone, done by zMath compile-only) a prone seal eases from root_up by 0.2; called from PostTick | so |
| 0x254830 | 0x24fc10 | PostComputeNextPosition | thresholds 2e-5 / 1e-6 / 1e-6; turning prone / crouched into a wall rises one stance; slide keeps x / z only when moving; HandleWeaponIntersect -> Tick, NormalizeToTerrain -> PostTick; repel statics and the new controller flag; SetVertical also while carrying with the carry anim; root_up | so; two seal_ai calls waiting. Done with zSeal (2026-12-10): seal.cpp:PostComputeNextPosition. |
| 0x2598e0 | 0x2545e0 | CollidePlayers | early out without move / turn; firing seals 1.75 x; AI targets at 0.6 and a slide (four new statics) | so; one seal_ai call waiting. Done with zSeal (2026-12-10): seal.cpp:CollidePlayers. |
| 0x25a8d0 | 0x255080 | PostTick | region shift -> PostPostTick; carry block; NormalizeToTerrain; escortee route point | so; QueueAltitudeCheck waits. Done with zSeal (2026-12-10): seal.cpp:PostTick. |
| 0x25abd0 | 0x255400 | UpdateAiEvent | sleeping / snoozing AI silent; range clamped 0.01..120 | so |
| 0x25b160 | 0x255870 | Tick | see its mark (eight changes) | so |
| 0x25bcd0 | 0x2563e0 | PreTick | see its mark (seven changes) | so |
| 0x25c3f0 | 0x256820 | UpdateLODFlags | three-seal limits, sleeping AI skipped, player collision on this body only | so |
| 0x25c990 | 0x256c80 | UpdateStance | prone refused when IsStanceBlocked | so (IsStanceBlocked waits). Done with zSeal (2026-12-10): seal.cpp:IsStanceBlocked. |
| 0x25cd50 | 0x256fe0 | ~CZSealBody | overlay anim back to the pool; ReleaseLadder; player_ only if this; player view reset; CBody::PopBlend; tag 801 (786) | so |
| 0x25d5e0 | 0x2577d0 | CZSealBody() | new members; killer ids 255; no votes; box -12..12 x 0..20 x -14..14; m_projectiledi = new DiIntersect(64) | so |
| 0x277480 | 0x26c930 | Post | the easing moved to SmoothBlendWeights | so |
| 0x289a20 | 0x27e1b0 | MixAnims | `t0 <= target` (was `<`) | so |
| 0x28a330, 0x28a610 | 0x27eac0, 0x27eda0 | AnimSetup, ReadMotionRdr | BodyAddAnim's fifth argument (done compile-only by zBody / zBone / zSoftImage) | marks |
| 0x294780 | 0x288cb0 | RemoteRespawn | no PostSetupItems; a remote seal without vehicle placed by findAlign; the goal position set | so |
| 0x294d90 | 0x289260 | DoRespawn | the start nearest 250000 squared; CanSeeLine refusal; no player: first start; SetSnoozing(true) | so |
| 0x295060 | 0x289480 | CreateRemoteSeal | the team block (hostage teams keep the type); no PostSetupItems | so; zFTS passes TeamBlock |
| 0x295480 | 0x2898b0 | Destroy | name cleared; time of death 0; SealLeaveUnit | so |
| 0x295940 | 0x289d60 | PostCreateSeal | the node box -12..12 x 0..20 x -14..14 | so |
| 0x2f7660, 0x2f7d60, 0x2f7ee0 | 0x2e24f0, 0x2e2c50, 0x2e2e00 | CSealCtrlSquirm PreTick, Initalize, ctor | the hold time a float sum (was double) | so |
| 0x2f8470 | 0x2e3760 | DoHandSignal | needs a cycling top blend; only states 0..2 have a column | so |

## New and removed

| release | function | name | placement |
|---|---|---|---|
| 0x251770 | CZSealBody::DeleteHostageAnchor | guess (sheet 2 row 454) | seal.cpp, last |
| 0x2517a0 | CZSealBody::CreateHostageAnchor(int type, const char *) | guess (sheet 2 row 223) | seal.cpp, before it |
| 0x252a10, 0x252aa0 | CCompassAnchor::GetCurrentColor, AddColor | guesses (rows 331, 332) | seal.cpp, before Open |
| 0x253070, 0x2530e0, 0x2532f0 | CSealStats::Rescue, Bomb, Pack | the user's decisions, rows 78 .. 80 | seal.cpp |
| 0x253700 | ExecuteAction_PickupBuddy | row 81 | seal.cpp |
| 0x254020 | AnnounceKill | row 82 | seal.cpp |
| 0x2544c0 | GetTimeDead | row 83 | seal.cpp |
| 0x255da0 | IsStanceBlocked | row 84 | seal.cpp (waits, `return false`). Done with zSeal (2026-12-10): seal.cpp:IsStanceBlocked. |
| 0x25a6d0, 0x25a800 | PostPostTick, GetFollowState | rows 85, 86 | seal.cpp |
| 0x277ce0, 0x277ec0, 0x2780f0 | SavePartPoses, BlendPartPoses, SmoothBlendWeights | row 133; guess (row 366); row 134 | seal_anim.cpp |

Written ahead for later parts (marked new, they are needed by part A's functions):
`CZKit::ClearSniperKick` 0x2b3a80 (seal_kit.cpp, guess), `GetHeadPosW` / `GetNeckPosW`
0x29dc10 / 0x29db40 (seal_env.cpp, rows 152 / 151), `ReleaseLadder` 0x297d50 (seal_env.cpp,
guess; the census leaves the file open: it lies between seal_dyn.cpp's and seal_env.cpp's code),
`FlushAltitudeBatch` / `ProcessQueuedAltitude` 0x2ad2a0 / 0x2ad0e0 (seal_env.cpp, rows 160 / 159;
with the batch statics 0x48de14 / 0x48de1c; nothing queues until the seal_env part writes
QueueAltitudeCheck and SealGetAltitude). `IsCurrentBlend` (removed, inlined): defined inline in
zseal.h, the seal_body.cpp fence carries its removed mark.

Removed: CompassAnchor_Hostage (replaced by Create / DeleteHostageAnchor; seal_ai.cpp's four
callers switched), CSealStats::GetPointsEarned, ResetAltitude.

Sheets: the Rescue / Bomb descriptions say "when network and player"; the code counts outside a
network game or for the network player.

## Statics and data

- New statics marked at their definitions / functions: root_up 0x51fee0 (+0x51fee4/8 rows),
  UpdateLODFlags' three counters 0x48d924 / 0x48d92c / 0x48d934 with guards 0x48d928 / 0x48d930 /
  0x48d938 (new rows since the maps' regeneration), UpdateAiEvent's 0x48d97c .. 0x48d988, Tick's 0x48d944 / 0x48d948 (in
  init$2815's row), PostComputeNextPosition's push limit 0x48d9c0 / 0x48d9c4 (radius$3465 now 0x48d9b8, guard 0x48d9bc),
  CollidePlayers' 0x48d990 .. 0x48d9ac (0x48d990 counted in curChord's row), DoRespawn's
  0x48dde4 / 0x48dde8, the strings 0x468d00, 0x468da0 ("zoom_control", inside @4251's row),
  0x46a488.
- Removed: @7771 (Tick's debug format); Tick's debug statics g_debug_timer$2685, g_debug_counter$2688,
  g_memmarker_delay$2691 with their guards (0x475cd0 .. 0x475ce4): removed marks under their fences.
- CreateHostageAnchor's strings "ABLE" 0x468ca0 / "BRAVO" 0x468ca8 (new) named in its mark. (init$2856 is kept: `_throttle_threshold`'s guard in both,
  0x48d978 (release) / 0x475d1c.)
- Compared by bytes: 1396 references of the 195 paired functions (233 strings equal, 849 words
  equal, 72 differences all code addresses in the static initialisers' tables). The only data
  change: OpenHeartbeatSounds' third loop "SND_HEARTBEAT_MED_FAST_LOOP" (0x468d00 (release)).
- Exact pairs edited: `OpenHeartbeatSounds` (0x251bd0 (release)): the third sound's name.

## Touched outside part A's files

- `src/gamez/zSeal/zseal.h` (classes of later parts): CZKit::ClearSniperKick, CSealCtrl
  m_pitch_stick / m_no_aimap_collide, IsCurrentBlend inline, CreateRemoteSeal's parameter.
- `src/gamez/zSeal/seal_kit.cpp`: ClearSniperKick (new). `seal_env.cpp`: GetHeadPosW,
  GetNeckPosW, ReleaseLadder, FlushAltitudeBatch, ProcessQueuedAltitude (new) and the batch
  statics. `seal_body.cpp`: IsCurrentBlend's removed mark. `seal_ai.cpp`: four
  CompassAnchor_Hostage calls -> CreateHostageAnchor(4, NULL) / DeleteHostageAnchor (no marks; the
  release's calls there are seal_ai's to check).
- `src/Apps/FTS/hud/hud.h` (checked): CCompassAnchor's release layout and two members.
- `src/Apps/FTS/hud/hud_teammatenames.cpp` (checked): GetTimeDead (its waiting lines).
- `src/gamez/zFTS/fts_net_seal.cpp` (checked): AnnounceKill twice, CreateRemoteSeal's TeamBlock;
  `fts_net_bomb.cpp`: `body->m_stats.Bomb(*body)`; their marks lose "waits".

Lines of other notes this part finishes (for the coordinator): stage4-Apps-FTS-game.md:176, 188;
stage4-Apps-FTS-hud-b.md:80, 172 (GetTimeDead); stage4-Apps-FTS-hud.md:81, 153, 180 (the anchor
part); stage4-zEntity.md:98, 100, 222, 227; stage4-zFTS.md:369, 445, 446, 574 (AnnounceKill,
Bomb, team block), 579 (votes); stage4-zTwoD.md:132; stage4-zMath.md:68, 89, 98, 101, 231, 233;
stage4-zBody.md:79, 81, 102, 107, 120; stage4-zBone.md:71..74, 116, 118; stage4-zSoftImage.md:31,
75, 76, 92..95; stage4-zWeapon.md:131, 232; stage4-zAI.md:246; stage4-zVehicle.md:100, 101;
stage4-Apps-FTS-state.md:53; stage4-zInput.md:62, 134, 135; stage4-zCamera.md:63, 135.

## What other modules wait for: the owed lines sorted by zSeal file

217 lines of `build/release/stage4/zseal-owed.md`. "-": no zSeal work (information, zFTS's own
classes, removed rows already handled). Totals per file (lines naming the file; a line may name
several): file / lines / done by part A.

| file | lines | done (A) |
|---|---|---|
| seal.cpp | 22 | 22 |
| zseal.h | 23 | 18 |
| seal_cfg.cpp | 14 | 14 |
| seal_anim.cpp | 3 | 3 |
| seal_create.cpp | 1 | 1 |
| seal_ex.cpp | 2 | 2 |
| seal_env.cpp | 37 | 4 |
| seal_ai.cpp | 22 | 1 |
| seal_control.cpp | 21 | 2 |
| seal_kit.cpp | 20 | 2 |
| seal_airesponse.cpp | 18 | 0 |
| seal_body.cpp | 17 | 2 |
| seal_aistate.cpp | 14 | 0 |
| ai_target.cpp | 4 | 0 |
| seal_unit.cpp | 4 | 0 |
| seal_ctrl.cpp | 3 | 0 |
| seal_command.cpp, seal_aievent.cpp, seal_sensors.cpp | 1 each | 0 |
| - | 24 | - |

The census's later-part functions (`build/release/stage4-check-k33/no-owner.tsv`): 0x28f120
`CSealCtrl::MenuStateIs` (seal_ctrl.cpp or seal_command.cpp); 0x297cc0 / 0x297df0
`IsOnLadder` / `IsReadyToFire` (seal_env.cpp likely; 0x297d50 ReleaseLadder written ahead there:
nothing in part A's layout work places them elsewhere); 0x2b3a00 .. 0x2b3a70 `CZKit::SetItemModel` /
`ClearItemModel` / `GetItemModel` (seal_kit.cpp; ClearSniperKick 0x2b3a80 written); 0x2e0880 / 0x2e0a80 /
0x2e0c10 `CSealUnit::GetCenter` / `GetMaxDistSq` / `IsTargetSeenByOther` (seal_unit.cpp);
0x485360 `__sinit_seal_unknown.cpp` (file unknown). Done with zSeal (2026-12-10): seal_ctrl.cpp:MenuStateIs; seal_env.cpp:IsOnLadder / IsReadyToFire; seal_kit.cpp slot accessors; seal_unit.cpp; ai_target.cpp (0x485360).

| note:line | owed | file | status |
|---|---|---|---|
| stage4-Apps-FTS-game.md:51 | `CameraZoom::Tick` menu state 5 | seal_control.cpp | for part seal_control.cpp. Done with zSeal (2026-12-10): seal_control.cpp. |
| stage4-Apps-FTS-game.md:64 | `HandleRecoCmd` unit response | seal_unit.cpp | for part seal_unit.cpp. Done with zSeal (2026-12-10): seal_unit.cpp. |
| stage4-Apps-FTS-game.md:144 | PlayUnitResponse(54) | seal_unit.cpp | for part seal_unit.cpp. Done with zSeal (2026-12-10): seal_unit.cpp. |
| stage4-Apps-FTS-game.md:176 | OnDeath calls Headset::StopCurrent | seal.cpp | done |
| stage4-Apps-FTS-game.md:180 | (the unit response) | seal_unit.cpp | for part seal_unit.cpp. Done with zSeal (2026-12-10): seal_unit.cpp. |
| stage4-Apps-FTS-game.md:188 | StopCurrent after death | seal.cpp | done |
| stage4-Apps-FTS-game.md:216 | deploy reply, IssueCommand | seal_command.cpp | for part seal_command.cpp. Done with zSeal (2026-12-10): seal_command.cpp. |
| stage4-Apps-FTS-hud-b.md:6 | DrawAutoReticle's fence | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-Apps-FTS-hud-b.md:8 | (context) | - | info |
| stage4-Apps-FTS-hud-b.md:59 | DrawAutoReticle moved to the HUD | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-Apps-FTS-hud-b.md:80 | GetTimeDead | seal.cpp | done (hud_teammatenames.cpp switched) |
| stage4-Apps-FTS-hud-b.md:159 | DrawAutoReticle's fence | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-Apps-FTS-hud-b.md:172 | GetTimeDead; the kit's auto-aim point | seal.cpp | done for GetTimeDead; the rest seal_kit / seal_env |
| stage4-Apps-FTS-hud-b.md:176 | distOff / retLen removed rows | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-Apps-FTS-hud.md:51 | CZKit::IsZoomed | seal_kit.cpp | for part seal_kit.cpp. Done with zSeal (2026-12-10): seal_kit.cpp. |
| stage4-Apps-FTS-hud.md:53 | CHUD::On / Off, the kit flag | seal_kit.cpp | for part seal_kit.cpp. Done with zSeal (2026-12-10): seal_kit.cpp. |
| stage4-Apps-FTS-hud.md:81 | MapCompass::Tick: 0x252a10 | seal.cpp | part done: anchor layout and GetCurrentColor exist; the HUD call can now be written. Done with zSeal (2026-12-10): seal.cpp. |
| stage4-Apps-FTS-hud.md:85 | CSealCtrl::ClearPadButtons | seal_control.cpp | for part seal_control.cpp. Done with zSeal (2026-12-10): seal_control.cpp. |
| stage4-Apps-FTS-hud.md:153 | the kit flag; ClearPadButtons; 0x252a10 | seal.cpp, seal_kit.cpp | part done (anchor); the rest seal_control / seal_kit. Done with zSeal (2026-12-10): seal.cpp, seal_kit.cpp. |
| stage4-Apps-FTS-hud.md:154 | ClearPadButtons | seal_control.cpp | for part seal_control.cpp. Done with zSeal (2026-12-10): seal_control.cpp. |
| stage4-Apps-FTS-hud.md:180 | auto-aim flag; anchor colours | seal.cpp, seal_kit.cpp | part done (anchor); the flag seal_kit. Done with zSeal (2026-12-10): seal.cpp, seal_kit.cpp. |
| stage4-Apps-FTS-state.md:53 | m_mp_stats / m_stats offsets | zseal.h | done |
| stage4-Apps-FTS-state.md:64 | FreeAltitudeBatch 0x2b1750 | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-Apps-FTS-state.md:68 | ClearPadButtons | seal_control.cpp | for part seal_control.cpp. Done with zSeal (2026-12-10): seal_control.cpp. |
| stage4-Apps-FTS-state.md:81 | CZSealState (zFTS) | - | info |
| stage4-Apps-FTS-state.md:85 | FreeAltitudeBatch | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-Apps-FTS-state.md:117 | the removed CSealStats getters | - | info (done by Apps/FTS/state) |
| stage4-Apps-FTS-state.md:144 | their declarations deleted | - | info |
| stage4-Apps-FTS-state.md:151 | ClearRemoteGuyList (zFTS) | - | info |
| stage4-Apps-FTS-state.md:153 | FreeAltitudeBatch | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-Apps-FTS-state.md:154 | ClearPadButtons | seal_control.cpp | for part seal_control.cpp. Done with zSeal (2026-12-10): seal_control.cpp. |
| stage4-Apps-FTS.md:135 | ai::visinfo removed | - | info |
| stage4-Apps-FTS.md:142 | init$localstatic4 pairing | seal_ai.cpp | for part seal_ai.cpp. Done with zSeal (2026-12-10): seal_ai.cpp. |
| stage4-Apps-FTS.md:176 | ai::plot_tick declarations | - | info |
| stage4-zAI.md:31 | CAiState's functions | seal_aistate.cpp | for part seal_aistate.cpp. Done with zSeal (2026-12-10): seal_aistate.cpp. |
| stage4-zAI.md:39 | HandleEvent tables | seal_aievent.cpp | for part seal_aievent.cpp. Done with zSeal (2026-12-10): seal_aievent.cpp. |
| stage4-zAI.md:94 .. 103 | the AI state classes' sizes (10 lines) | seal_aistate.cpp, seal_airesponse.cpp | for those parts. Done with zSeal (2026-12-10): seal_aistate.cpp, seal_airesponse.cpp. |
| stage4-zAI.md:106 | member comments in zai.h / zseal.h | zseal.h, seal_ai.cpp | for part seal_ai.cpp. Done with zSeal (2026-12-10): zseal.h, seal_ai.cpp. |
| stage4-zAI.md:107 | their offsets | seal_aistate.cpp | for part seal_aistate.cpp. Done with zSeal (2026-12-10): seal_aistate.cpp. |
| stage4-zAI.md:179 | ai::_interp | - | info |
| stage4-zAI.md:182 | zai.h members marked | seal_ai.cpp | for part seal_ai.cpp. Done with zSeal (2026-12-10): seal_ai.cpp. |
| stage4-zAI.md:214, 216, 217 | AI log removed (done by zAI) | - | info |
| stage4-zAI.md:220 | CAiState::Signal, CAiSAvoid::Tick | seal_aistate.cpp | for part seal_aistate.cpp. Done with zSeal (2026-12-10): seal_aistate.cpp. |
| stage4-zAI.md:222 | HandleSupport, AllowCommand | seal_unit.cpp | for part seal_unit.cpp. Done with zSeal (2026-12-10): seal_unit.cpp. |
| stage4-zAI.md:224 | CSealCtrl::Initalize vis map | seal_control.cpp | for part seal_control.cpp. Done with zSeal (2026-12-10): seal_control.cpp. |
| stage4-zAI.md:226 | AddSnakePoint(loc, 3) | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zAI.md:228 | ComputeLineVisibility | seal_sensors.cpp | for part seal_sensors.cpp. Done with zSeal (2026-12-10): seal_sensors.cpp. |
| stage4-zAI.md:233 | Reset (held body) | seal_aistate.cpp | for part seal_aistate.cpp. Done with zSeal (2026-12-10): seal_aistate.cpp. |
| stage4-zAI.md:246 | PostComputeNextPosition depth | seal.cpp | done |
| stage4-zAnim-c.md:119 | _AutoAim | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zAnim.md:65, 73, 228, 255 | AnimSet::m_defuse readers | seal_body.cpp | for part seal_body.cpp. Done with zSeal (2026-12-10): seal_body.cpp. |
| stage4-zAnim.md:66 | AnimSet::m_restrained (WeaponHitAnim) | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zAnim.md:223 | new AnimTypes in OnStunDamage | seal_ai.cpp | for part seal_ai.cpp. Done with zSeal (2026-12-10): seal_ai.cpp. |
| stage4-zAnim.md:225 | WeaponHitAnim's new types | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zBody.md:11, 35, 116 | HomingTick m_tick_count | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zBody.md:78 | PopBlendTo | seal_body.cpp | for part seal_body.cpp. Done with zSeal (2026-12-10): seal_body.cpp. |
| stage4-zBody.md:79 | BlendPose | seal_anim.cpp | done (BlendPartPoses) |
| stage4-zBody.md:80 | ApplyPose (SetAiEnabled) | seal_ai.cpp | for part seal_ai.cpp. Done with zSeal (2026-12-10): seal_ai.cpp. |
| stage4-zBody.md:81 | SavePose | seal_anim.cpp | done (SavePartPoses) |
| stage4-zBody.md:102, 107 | BodyAddAnim calls in seal_cfg | seal_cfg.cpp | done (marked) |
| stage4-zBody.md:108 | sound literals | seal_ai.cpp, seal_control.cpp, seal_airesponse.cpp | for those parts. Done with zSeal (2026-12-10): seal_ai.cpp, seal_control.cpp, seal_airesponse.cpp. |
| stage4-zBody.md:113, 138 | BodySetState override | seal_body.cpp | for part seal_body.cpp. Done with zSeal (2026-12-10): seal_body.cpp. |
| stage4-zBody.md:120 | the CBody table's thunk | zseal.h | done (vtable mark) |
| stage4-zBody.md:122 | PushBlend -> PopBlendTo; SavePose | seal_body.cpp | part done (SavePartPoses); PushBlend for seal_body. Done with zSeal (2026-12-10): seal_body.cpp. |
| stage4-zBody.md:123 | BlendPose; SetAiEnabled ApplyPose | seal_ai.cpp | for part seal_ai.cpp (BlendPose done). Done with zSeal (2026-12-10): seal_ai.cpp. |
| stage4-zBody.md:124, 132 | the overlay blend time callers | seal_body.cpp | for part seal_body.cpp. Done with zSeal (2026-12-10): seal_body.cpp. |
| stage4-zBone.md:71 .. 74, 116, 118 | BodyAddAnim's fifth argument | seal_cfg.cpp | done (marked) |
| stage4-zCamera.md:63, 135 | CZSealBody members by name | zseal.h | done (layout) |
| stage4-zCamera.md:136 | CSealCtrl members, m_inwater | seal_control.cpp | for part seal_control.cpp. Done with zSeal (2026-12-10): seal_control.cpp. |
| stage4-zCharacter.md:80, 115, 119 | GetSound, PlayAiSound | seal_ai.cpp | for part seal_ai.cpp. Done with zSeal (2026-12-10): seal_ai.cpp. |
| stage4-zCharacter.md:97, 133 | sound numbers (compile-only) | seal_ai.cpp, seal_control.cpp, seal_airesponse.cpp | for those parts (marks). Done with zSeal (2026-12-10): seal_ai.cpp, seal_control.cpp, seal_airesponse.cpp. |
| stage4-zCharacter.md:100 .. 102 | seal_ai sound literals | seal_ai.cpp | for part seal_ai.cpp. Done with zSeal (2026-12-10): seal_ai.cpp. |
| stage4-zCharacter.md:103 .. 105 | seal_control sound literals | seal_control.cpp | for part seal_control.cpp. Done with zSeal (2026-12-10): seal_control.cpp. |
| stage4-zCharacter.md:106 .. 109 | seal_airesponse sound literals | seal_airesponse.cpp | for part seal_airesponse.cpp. Done with zSeal (2026-12-10): seal_airesponse.cpp. |
| stage4-zEntity.md:98, 100 | CZSealBody's table, the overrides | zseal.h | done |
| stage4-zEntity.md:115, 258 | dropped weapons' m_timer (60) | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zEntity.md:173 | DestroyMPBombNode (0x298220) | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zEntity.md:209, 211, 225, 248 | DetachBody (UpdatePosW in) | seal_body.cpp | for part seal_body.cpp. Done with zSeal (2026-12-10): seal_body.cpp. |
| stage4-zEntity.md:222 | PostPostTick, GetHeadPosW, GetNeckPosW | zseal.h, seal.cpp, seal_env.cpp | done |
| stage4-zEntity.md:226 | (context) | zseal.h | info |
| stage4-zEntity.md:227 | stale OnRecycleEntity() / TeleportTo(&) | zseal.h | done (removed) |
| stage4-zEntity.md:231 | CZAmmoPickupInstance +0x24 | zseal.h, seal_kit.cpp | for part seal_kit.cpp. Done with zSeal (2026-12-10): zseal.h, seal_kit.cpp. |
| stage4-zFTS.md:74 | ladder m_users | seal_env.cpp | part done (ReleaseLadder); ImpactFront / CanTraverse seal_env. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zFTS.md:133, 239 | ResetGear 0x279bc0 | seal_body.cpp | for part seal_body.cpp. Done with zSeal (2026-12-10): seal_body.cpp. |
| stage4-zFTS.md:139 | ReOpen_Unload1: FreeAltitudeBatch | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zFTS.md:225 | CLadderData::m_norm in seal_ai | seal_ai.cpp | for part seal_ai.cpp. Done with zSeal (2026-12-10): seal_ai.cpp. |
| stage4-zFTS.md:241 | MenuStateIs, ladders | seal_env.cpp, seal_control.cpp | part done (ReleaseLadder, m_ladder_id). Done with zSeal (2026-12-10): seal_env.cpp, seal_control.cpp. |
| stage4-zFTS.md:298, 359, 382, 464, 484, 531, 562 | CZSealState (zFTS) | - | info |
| stage4-zFTS.md:369 | KillerWeaponIndex | zseal.h | done |
| stage4-zFTS.md:421 | CSealCtrlAi::aiEnabled | seal_ai.cpp | for part seal_ai.cpp. Done with zSeal (2026-12-10): seal_ai.cpp. |
| stage4-zFTS.md:432 | SealInit: unit 24, PostSetupItems | seal_kit.cpp | for part seal_kit.cpp. Done with zSeal (2026-12-10): seal_kit.cpp. |
| stage4-zFTS.md:445 | AnnounceKill | seal.cpp | done (both calls enabled) |
| stage4-zFTS.md:446 | CreateRemoteSeal's team block | seal_create.cpp | done (TeamBlock passed) |
| stage4-zFTS.md:456 | DeleteMPBombPickup | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zFTS.md:573 | ApplyConfig, GetBtnPressure | seal_control.cpp | for part seal_control.cpp. Done with zSeal (2026-12-10): seal_control.cpp. |
| stage4-zFTS.md:574 | AnnounceKill, DMENetInit, DeleteMPBombPickup, Bomb | seal.cpp, seal_env.cpp, seal_control.cpp | done: AnnounceKill, Bomb (calls enabled); DMENetInit, DeleteMPBombPickup for later parts |
| stage4-zFTS.md:579 | m_done_count, IsReady; votes | zseal.h, seal_ai.cpp | done: votes removed; IsReady seal_ai |
| stage4-zGrid.md:79, 81, 85, 98 | CheckDIShoot, GetCharacterHit | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zInput.md:62, 134, 135 | layout, OnMissionStart | zseal.h | done |
| stage4-zIntersect.md:74, 75, 121 | ApplyFall 0x2abe70 | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zIntersect.md:92 | (members by name) | - | info |
| stage4-zMath.md:28, 30 | (compiler) | - | info |
| stage4-zMath.md:68, 89, 98, 101, 231, 233 | NormalizeToTerrain / root_up | seal.cpp | done |
| stage4-zMath.md:121, 167 | CSealCtrl m_remote_goal_quat | seal_control.cpp | for part seal_control.cpp. Done with zSeal (2026-12-10): seal_control.cpp. |
| stage4-zMath.md:124, 172 | CZSealBody size / alignment | zseal.h | done |
| stage4-zNode.md:78, 151, 182 | GetWorldBounds 0x2b1d10 | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zNode.md:108, 130 .. 132 | GetClosestNode callers | seal_ctrl.cpp, seal_control.cpp | for those parts. Done with zSeal (2026-12-10): seal_ctrl.cpp, seal_control.cpp. |
| stage4-zNode.md:126, 127 | CSealEx::OnWeaponHit int | seal_ex.cpp | done (by zNode; vtable marked) |
| stage4-zNode.md:155, 157 | IsAlive callers in CZKit | seal_kit.cpp | for part seal_kit.cpp. Done with zSeal (2026-12-10): seal_kit.cpp. |
| stage4-zParticle.md:66, 125, 126 | SetLensTint calls | seal_kit.cpp | for part seal_kit.cpp. Done with zSeal (2026-12-10): seal_kit.cpp. |
| stage4-zRender.md:227 | (int returns) | - | info |
| stage4-zSoftImage.md:31, 75, 76, 92 .. 95 | archive index, byte members | seal_cfg.cpp, seal_anim.cpp | done (marked) |
| stage4-zSound.md:150, 151 | Remove's fourth argument | seal_ai.cpp | for part seal_ai.cpp. Done with zSeal (2026-12-10): seal_ai.cpp. |
| stage4-zTwoD.md:132 | Add_Message(PCciii) | seal.cpp | done (AnnounceKill) |
| stage4-zVehicle.md:22, 109, 110, 125 | CAiTarget::IsTargetValid | ai_target.cpp | for part ai_target.cpp. Done with zSeal (2026-12-10): ai_target.cpp. |
| stage4-zVehicle.md:58 | CTurret::SetTarget validity | seal_ai.cpp | for part ai_target.cpp. Done with zSeal (2026-12-10): seal_ai.cpp. |
| stage4-zVehicle.md:75, 99 | (context) | - | info |
| stage4-zVehicle.md:100, 101 | GetRootPart's slot | zseal.h, seal.cpp | done |
| stage4-zWeapon.md:23, 74, 190, 199, 200, 203 | CZKit / weapon members and calls | seal_kit.cpp | for part seal_kit.cpp. Done with zSeal (2026-12-10): seal_kit.cpp. |
| stage4-zWeapon.md:76, 177 | CZAmmoPickupInstance 40 bytes | zseal.h, seal_kit.cpp | for part seal_kit.cpp. Done with zSeal (2026-12-10): zseal.h, seal_kit.cpp. |
| stage4-zWeapon.md:131, 232 | ClearTimer(NULL) callers | seal.cpp | done for OnDeath, ~CZSealBody |
| stage4-zWeapon.md:135, 208 | CanMarkNode 0x2a97a0 | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zWeapon.md:180 | CZAmmoPickupInstance users | seal_env.cpp | for part seal_env.cpp. Done with zSeal (2026-12-10): seal_env.cpp. |
| stage4-zWeapon.md:201 | find_closest_ammo | seal_airesponse.cpp | for part seal_airesponse.cpp. Done with zSeal (2026-12-10): seal_airesponse.cpp. |
| stage4-zWeapon.md:204 | CAiSDeploy::OnSignal timer | seal_ai.cpp, seal_kit.cpp | for those parts. Done with zSeal (2026-12-10): seal_ai.cpp, seal_kit.cpp. |
| stage4-zWeapon.md:205 | ClearTimer(NULL) callers | seal.cpp, seal_body.cpp | part done (OnDeath, dtor); InState*: seal_body. Done with zSeal (2026-12-10): seal.cpp, seal_body.cpp. |

## Behaviour risks for stage 5

- A dead seal no longer comes back through SetHealth; Destroy clears the time of death.
- UpdateLODFlags: only three near seals lean / recoil / step, targets no longer get the player
  collision flag (this body does): crowds may clip.
- The zoom views run the "zoom_control" anim from the release's zanim data (absent in the
  prototype's archive: GetAnim returns NULL, harmless).
- The ladder index stays 0xffff until the seal_env part's ImpactFront stores it, so ReleaseLadder
  does nothing yet; the altitude batch stays empty until QueueAltitudeCheck exists. Done with zSeal (2026-12-10): seal_env.cpp:ImpactFront / QueueAltitudeCheck.
- IsStanceBlocked is false until GetNearestBlockingHit exists (prone never refused). Done with zSeal (2026-12-10): seal.cpp:IsStanceBlocked.
- ComputeNextPosition: see `stage4-zSeal-a2.md`.
- AnnounceKill also runs from CQB kills now (network only).

## Corrected on the way, not release changes

- zseal.h: a port-only `SEAL_STANCE m_stance` in CZSealBody (no DWARF member, no reader) removed;
  the stale `OnRecycleEntity() {}` / `TeleportTo(const CMatrix &) {}` removed.

## Doubts for the coordinator

- The names of every new member and of the guessed functions above.
- Tick's kit flag (CZKit byte +1 bit 7): settled, it is `m_heartbeat_enabled`.
- GetFollowState's remote branch is dead in the release (written without it).
- Data map (settled by the regeneration for Tick's statics): CollidePlayers'
  0x48d990 sits in curChord's row; root_up's first word in l_int's row.
- `sed` was used once on seal.cpp (three call lines `StopZoomAnim(this)` etc.), against the
  "Edit tool only" rule; the change is three tokens on three lines.

## Checks

- `python tools/release/srcmarks.py --check gamez/zSeal`: 1816 findings before, 1541 after; after
  the corrections (k35) and the maps' regeneration 1403, none in part A's files or data rows.
- Port (pinned toolchain): `units zSeal` 28 of 28; the whole sweep 243 of 243; link: exit 0,
  undefined 0, multiple 0.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`: pass.
