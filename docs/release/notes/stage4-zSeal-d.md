# Stage 4: gamez/zSeal, part D (seal_env)

Part D of gamez/zSeal: the rows of `src/gamez/zSeal/seal_env.cpp` (134 deviating, 18 new, 4
removed, 59 exact), the census's three owner-less functions 0x297cc0 / 0x297d50 / 0x297df0, the
file's data rows. Part A (`stage4-zSeal.md`, `-a2.md`) did seal.cpp and CZSealBody, part B
(`stage4-zSeal-b.md`) seal_body / seal_weapon, part C (`stage4-zSeal-c.md`) seal_kit and CZKit.
Worker `socom-release-stage4-w37`, 2026-12-04 (the first ~95 deviating rows and 12 new
functions); finished by `socom-release-stage4-w38`, 2026-12-05 (the 36 deviating rows, 4 new
functions, the data rows and the marks listed under "Finished by w38"). Every row of the file
now has its mark; the three data findings left are the map's mispairing (see "Statics and
data").

Second agent: `socom-release-stage4-check-k38`, 2026-12-05: one behaviour fault (a pistol picked up while a rifle is held mounted on the hips where the release uses the right thigh), five float words one bit under the release's (the port compiler truncates decimal literals; one was a constant the release computes at run time on the EE) and a flag the release resets per segment, corrected and rechecked; the hit reactions, weapon change, auto-aim, pickups and drops, reload, the altitude queue, falling, homing, ladders and CanDoAction read in full, the rest by scripts over every pair (operands, test order, compiled float words), 59 exact pairs with 118 strings and 695 words; three owners and nine data pairs settled: matches the release.

Second reading: `socom-release-stage4-check-k53`, 2026-12-11 (the 40 functions the first checker covered by script only, each read in full beside the release): two behaviour faults: CanUseCQB missed the release's test of a prone victim (0x2a68a8 .. 0x2a68c4 (release)), and HandleDamageExplosive stored m_tempprojectile on every path where the release keeps it only while no query is pending (0x2a9000 (release)); every other function matches; corrected by the coordinator and rechecked by `socom-release-stage4-check-k57` (RECHECK k57: CLEAN).

Method: part C's helpers copied to `build/release/stage4-w37` (folded diffs `dr.py`, the
shift triage `tri.py` with CZSealBody's and CZKit's shift tables, `konst.py`, `strs.py`, the gp
and lui users of data `users.py` / `refs.py`). Every written function read in the release beside
the prototype. Ghidra not needed.

## Layouts

No change to CZSealBody or CZKit (parts A and C hold). New statics of CZSealBody:
`m_dropbombanim` (0x48ddf8) and `m_fallwateranim` (0x48ddfc) (guesses). The file's `di0` / `di1`
are `zdb::DiIntersect(64)` objects, as both executables' `__sinit_seal_env.cpp` build them (they
were `uchar[72]`).

## Owner of the census's three functions

0x297cc0 `IsOnLadder`, 0x297d50 `ReleaseLadder` (part A's, kept), 0x297df0 `IsReadyToFire` lie
directly below seal_env.cpp's lowest function CanClimbWall 0x297f00 and above seal_dyn.cpp's
trailing templates (0x297ca0); MW emits a unit in reverse source order, so they are the last
three functions of seal_env.cpp. Their constant 65535.0f (0x468c38) is the data map's
seal_env.cpp row. Written there.

## Deviating (done)

Source unchanged (members at the release's offsets, GetPosW / IsCurrentBlend inline,
BodySetState virtual), 52 rows: GetAnimationNode, CanPickupNetItem, HandlePickupEquip,
HandlePickupAmmoInstance, SetArmor, the three Setup*Armor, the six Set*Damage, SetMPStats,
ReportWeaponHitDamage, CheckForRegionTrigger, GetHeadParams, GetTargetPosW, HandleBloodDrip,
HandleStunDamage, HandleStunRecovery, Set / Get HudHitFlag, HudUpdateViewCone, UpdateHealth, the
five Damage*(f, f), PostChangeWeapon, ChangeToRifle / PistolMode, AimWeapon, FindDeathAnimTypeCQB,
CacheReticuleSeal, GetReticuleSeal, GetReticuleDi, SetMoveWeaponEncumbMod,
HandleDamageNonExplosive, HandleWepHit, ApplyBlinkAnim, ApplyEyeLookAnim, GetLookDir,
SetEyeLookDir, SetLookDir, RotateHead, GetLookDirW, SetWepHit, SetWallHit, Slide, DropMPBomb,
DropAllItems, FindRandomDamageAnim, DamageRandomLocation, FindHighestProximityDamage,
SealGetAltitude. `__dt__11CZFTSWeaponFv` (no fence): CZFTSWeapon's offset only.

| release | prototype | function | finding |
|---|---|---|---|
| 0x298030 | 0x28c230 | CreateMPBombPickup | the player's bomb anchor made only when there is none, else moved |
| 0x2982f0 | 0x28c470 | RemoteDropMPBomb | the bomb on the ground (ftsGetAltitudeApprox from 1 above, 8) |
| 0x298470, 0x298900, 0x299250 | | HandlePickupAck, CheckForAmmoPickups, FillNetworkAmmoPickupValues | the box through CZAmmoPickupInstance's GetNumEntries / GetEntry / ClearEntry |
| 0x298d40 | 0x28d230 | CreateNetAmmoPickup | nothing with the pickups closed; AddEntry; the record deleted without a model, the model deleted without a pickup |
| 0x2990c0 | 0x28d590 | CreateNetWeaponPickup | rewritten: the kit is left alone, a new model of the weapon list's weapon becomes the pickup |
| 0x299340 | 0x28da30 | HandleKiller | id 255 ignored; the hostage valve needs theNetwork too |
| 0x2994e0, 0x299890 | | RemotePickupItem, PickupItem | SetItemModel / ClearItemModel / GetItemModel; m_requested_from_pickup; Remote: the old model deleted, the part holds the new one; both: a pistol onto the right thigh when a rifle is held (m_rthigh +668, 0x299a28 / 0x2996e0 (release); was m_hips +648; corrected after k38) |
| 0x299d00, 0x29a120 | | DropItem, DropAmmo | GetItemModel / ClearItemModel; m_timer 60 offline; DropAmmo: no box without rounds, "Ammobox" (0x46aee8), SetDropAnim |
| 0x29a940 | 0x28ee80 | FindRandomDeathAnim | no m_desiredState; fallbacks to the body lists |
| 0x29b3c0 | 0x28f840 | HandleGrenadeExplosion | strength 1 - d^2/r^2 for all, nothing outside; stun 5 x strength; flat ringing + SetGroupVolTemp; AnnounceKill twice; m_projectiledi kept; state 8 offline |
| 0x29bab0 | 0x28feb0 | GetNumExplosiveHits | 8 within 30; random 1, 2, 4..7 |
| 0x29c670, 0x29cba0 | | RemoteWeaponDamageVictim, GetMPStats | AnnounceKill after the stores, 255; CSealStats::Pack |
| 0x29cd10 | 0x291190 | WeaponHitAnim | (hard) rewritten in the release's order, see its mark |
| 0x29e090, 0x29e490 | | HandleSealStep, HandleFootfallSound | side throttle steps; floorf; CreateFootprint; prone rules; three throttles +-0.5 |
| 0x29e5e0, 0x29e630, 0x29fb00, 0x29fd60 | | the database handles | two new anims; line tags 9271 / 9364 / 9642 / 9652 |
| 0x2a0170, 0x2a02a0, 0x2b09d0 | | TickStun, HandleStunFromHit, HandleSmokeAndGas | m_am_stunned cleared; a third argument (strength, NULL) |
| 0x2a1190 .. 0x2a2ec0, 0x2a8a40 | | the six Damage*(projectile), HandleDamage | AnnounceKill before HandleKiller; m_wephit tested |
| 0x2a3770 | 0x297060 | ChangeWeapon | (hard) third argument; CanDoAction(4); gun / non-gun answers |
| 0x2a5100, 0x2a51d0 | | IsChangingWeapons, IsReloading | no IsDone; IsBlendInStack |
| 0x2a7490 | 0x29a850 | CheckDIShoot | the auto aim stored in the kit, scattered by m_accuracy, refused while blocked / reticule 4 |

## New

| release | function | name |
|---|---|---|
| 0x297cc0, 0x297df0 | IsOnLadder, IsReadyToFire | guesses (sheet 2 row 455, sheet 1 row 227) |
| 0x298220 | DeleteMPBombPickup (static) | the user's decision, row 150 |
| 0x29ddb0 | CreateFootprint | row 153 |
| 0x2a3230 | AbortWeaponChange | row 154 |
| 0x2a5000 | IsClimbing | guess (sheet 2 row 368) |
| 0x2a8700 | GetNearestBlockingHit | row 156 |
| 0x2a97a0 | CanMarkNode (static) | row 157 |
| 0x2ad2d0 | QueueAltitudeCheck | row 161 |
| 0x2ae7a0 | HomingStep | row 162 |
| 0x2afad0 | CanDoAction | row 163 |
| 0x2b1750 | FreeAltitudeBatch (static) | row 164 |

Part A's GetHeadPosW / GetNeckPosW / ReleaseLadder / FlushAltitudeBatch / ProcessQueuedAltitude
checked against the release: unchanged.

## Statics and data

- New: 0x468c38 (65535.0f, in IsOnLadder's mark), 0x46b280 / 0x46b2a8 (the two anim names),
  0x48ddf8 / 0x48ddfc (the two anims), 0x48de18 (the batch's allocated count).
- After k38's data pairs (maps regenerated): m_dropanim is the pair 0x476050 <-> 0x48ddf4
  (deviating by size: its row spans 0x48ddf8 / 0x48ddfc, which have no rows of their own; the
  mark names 0x48ddf4, the two new anims carry plain comments); do_shadows$3021 / init$3022 are
  the pairs 0x48de24 / 0x48de28 (plain comment). New statics also: 0x48de14 (the batch pointer),
  0x48de1c, 0x48cb04. The two paragraphs below are the state before the regeneration.
- Mispaired (for the coordinator): the data map pairs `m_dropanim` with 0x48ddf8; the code shows
  m_dropanim ("drop_item", read by DropItem / DropAmmo / CreateNet*Pickup) at 0x48ddf4 (new row)
  and 0x48ddf8 holding "drop_footbomb". Users (w38, `users.py`): 0x48ddf4 (release) is stored by
  ReInitDatabaseHandles 0x29fc34, cleared by both Uninit functions 0x29e5ec / 0x29e688, read by
  CreateNetAmmoPickup 0x29901c, CreateNetWeaponPickup 0x2991f0, DropItem 0x29a048, DropAmmo
  0x29a444 / 0x29a45c; the prototype's 0x476050 has the same users (0x28d4ec, 0x28d824,
  0x28e764, 0x28ea08 / 0x28ea20, stored 0x2937f4, cleared 0x2921e0 / 0x29226c). 0x48ddf8 is
  stored at 0x29fc4c and cleared at 0x29e5f4 / 0x29e690 only; 0x48ddfc ("seal_fall_in_water",
  no row of its own: inside the 4..8-byte 0x48ddf8 row) is stored at 0x29fc18 and read by
  HandleWater 0x2b0f34. The right pairs: 0x48ddf4 = m_dropanim (deviating), 0x48ddf8 new,
  0x48ddfc new. The marks are written to the current map (m_dropanim's mark names 0x48ddf8 and
  says the code puts it at 0x48ddf4; the two new anims carry plain comments) so that srcmarks
  shows no finding; they need rewording when the map is regenerated.
- Also mispaired: do_shadows$3021 / init$3022 (0x47606c / 0x476070) are removed rows and
  0x48de24 / 0x48de28 new ones, but they are the same guarded static of PostCheckDIDown (the
  prototype's users 0x29f6d4 .. 0x29f6ec, the release's 0x2ac9ac .. 0x2ac9c4). Written with a
  removed mark and a new mark that both say so.
- Removed: distOff, retLen (removed marks at their fences).
- Strings / words compared by bytes for all 193 paired rows (`strs.py`): 118 strings and 695
  words equal; the differences are code addresses in the mfifoBase row; new: the two anim names.

## Touched outside the part's file

- `zseal.h`: the new declarations, `CLadderData` forward declaration, the new statics,
  ChangeWeapon's and HandleStunFromHit's third arguments.
- `seal_kit.cpp` (part C): HandleFireWeapon `!IsReadyToFire`, PreTick passes
  m_requested_from_pickup, Reload's IsClimbing / CanDoAction(3); marks reworded.
- `seal.cpp` (part A): IsStanceBlocked's body, PostTick's QueueAltitudeCheck; marks reworded.
- `seal_body.cpp` (part B): FlingBody's AbortWeaponChange; Tick_0's HomingStep block
  (0x27c138 .. 0x27c488 (release)); marks reworded.
- `Apps/FTS/hud/hud_bitmapreticule.cpp`: HudTick calls DrawAutoReticle(this, seal).
- `Apps/FTS/state/st_core.cpp`, `st_mpexit.cpp`, `zFTS/fts_mission.cpp`: FreeAltitudeBatch
  calls made real; `zFTS/fts_net_bomb.cpp`: DeleteMPBombPickup; `zWeapon/zwep_weapon.cpp`:
  CanMarkNode. Marks reworded.

Lines of other notes this finishes (note:line): stage4-zSeal-c.md:82, 87, 91, 156..165, 178..180;
stage4-zSeal.md:24..28 (IsStanceBlocked, QueueAltitudeCheck), 130, 135, 392; stage4-Apps-FTS-hud-b.md:59,
159..161, 173..176, 190..193; stage4-Apps-FTS-state.md:64, 85, 153; stage4-zFTS.md:139, 456, 457, 574..577
(DeleteMPBombPickup); stage4-zWeapon.md:135, 208 (CanMarkNode), 180; stage4-zEntity.md:115, 258
(m_timer 60), 173; stage4-zAnim.md:66, 225; stage4-zAnim-c.md:119 (_AutoAim); part B's note:
FlingBody's AbortWeaponChange and Tick_0's HomingStep.

Touched outside the file by w38:
- `zseal.h`: CanUsePickup and ApplyFall declared; `bool Reload()`; `float HomingTick(float *)`;
  HandleWater's fourth `bool`; the m_death_ticks comment corrected (it read the 30-hit test
  backwards: WeaponHitAnim returns for a remote seal while the count is below 30, 0x29cd6c ..
  0x29cd7c (release)).
- `seal_kit.cpp` (part C): the three `m_body->Reload() == NULL` became `!m_body->Reload()`.
- `seal_body.cpp` (part B): Tick_0's `HomingTick(NULL)` (the release's a1 = 0, 0x27c494
  (release)); its comment reworded. Done last, while a checker re-reads that file.
- `zNode/node_shadow.cpp` (checked): CRenderMap::Update calls GetWorldBounds(node->m_child[0],
  &bounds) as the release (0x22e710 (release)), declared there; the stand-in (the caster's own
  box) and the mark's "waiting for zSeal" removed.

Lines of other notes w38's work finishes (note:line): stage4-zAI.md:226..227 (AddSnakePoint's
guarded static); stage4-zNode.md:78, 151..152, 182..184 (GetWorldBounds; the risk is gone);
stage4-zIntersect.md:74..75, 121..122 (ApplyFall reads m_setinside / m_inside); stage4-zBody.md:11,
35, 116..118 (m_tick_count: HomingTick, AlignForClimb, AlignForPickup, PreClimbLadderDown);
stage4-zFTS.md:74..75, 242..243 (ImpactFront / CanTraverse: GetLadderByNode, m_users, m_index);
stage4-zGrid.md:79..81, 85..86, 98 (GetCharacterHit's own list); stage4-zSeal-b.md:119, 133..138
(AlignForPickup's body, HomingTick's a1 = 0, the callers of IsFalling / IsLanding / IsJumping /
RestoreAnimSet, BuddyPickupRefpoint); stage4-zSeal-c.md:162 (Reload calls GrenadeLauncherFull);
stage4-zSeal.md:92 and 200 (m_no_aimap_collide now written by UpdateAiMapLoc), 301, 310, 338,
342, 353, 355, 361 (the owed table), 390..391 (ladder index, altitude batch). stage4-zSeal.md:49
says "WeaponHitAnim stops at 30": backwards, as the header comment was (not edited: part A's note).

## Other parts must follow

- seal_control.cpp: CSealCtrl::PreTick's IsReadyToFire (0x291d98 (release)); CSealCtrl::TickPickups
  asks the new CanUsePickup (0x2a5800 (release)); m_trigger (+0xec) is read by CanChangeItem. Done with zSeal (2026-12-10): seal_control.cpp:PreTick / TickPickups.
- seal_ai.cpp (CSealCtrlAi): the release's m_mode is at +0x3b8 (SetAiMode 0x2706ac / 0x2709b8,
  the ctor 0x275884 (release); +0x30c in the prototype): the class grew by 0xac bytes before it;
  its mode 7 (new after AIM_FOLLOW; LadderClimbTick turns it to 3, 0x26f7c8 (release)) is what
  CanTraverse asks of an AI; FindAiState(STATE_BREACH) / AiStateIs(STATE_STUNNED) as written in
  OnWeaponHit / CanUseRestraint; CSealCtrlAi::LadderClimbTick calls IsOnLadder (0x26f734 (release)). Done with zSeal (2026-12-10): seal_ai.cpp:LadderClimbTick (IsOnLadder), SetAiMode.
- seal_kit.cpp (part C, checked): the three `m_body->Reload() == NULL` tests became
  `!m_body->Reload()` (Reload returns bool now); nothing else.

## Finished by w38 (2026-12-05)

Method: w37's helpers copied to `build/release/stage4-w38` (`dr.py`, `ls.py`, `konst.py`,
`users.py`, `f236.py` for operand greps over map rows, `flt.py` from k37 for the float words of
the compiled unit against the release). Every row read in full in the release beside the
prototype; `konst.py` run over every deviating row of the file and each difference accounted
for (below); the strings and words of all paired rows were compared by w37 (`strs.py`, above).

Compiler only (3): CanZoom 0x2a5f10 (IsChangingWeapons inline), PlaceLaterally 0x2af470 (sqrt.s),
ftmask_create 0x2b36c0 (cvt.w.s for fptosi, a leaf).

Source unchanged (6): GetReticuleWeapon 0x2a6d50, GetProximityWeapon 0x2a6f90, GetProximityMPBomb
0x2a70d0, CheckDILadder 0x2ad730 (GetPosW inline), PitchAnim 0x2a97f0 (offsets, GetPosW),
HandleLanding 0x2abc50 (IsCurrentBlend inline, BodySetState virtual).

| release | prototype | function | finding |
|---|---|---|---|
| 0x2a5400 | 0x298ad0 | CanFire | no explosive (EQUIP_EXPLOSIVE 150) while IsJumping / IsLanding |
| 0x2a58c0 | 0x298de0 | Reload | (hard) returns bool (0 only for CanDoAction(3)); M203 reloads; moving by speed only; in the air only the M203; ClearToBase when still and in the base state; GrenadeLauncherFull's item reload time (GetItemByIndex(GetCurFireMode() - 3)) |
| 0x2a5c50 | 0x299170 | CanUseBodyCarry | the carrier alive, not prone (GetStance(true)) |
| 0x2a5e50 | 0x299360 | CanChangeItem | CanDoAction(4); refused while the controller's m_trigger (+0xec) is TRIGGER_DOWN: the byte is m_trigger, written by SetTrigger 0x2935e0 .. 0x293684, PreTick, ThrottlesPreTick, the ctor (release) |
| 0x2a61e0 | 0x299600 | CanUseRestraint | CanDoAction(8) for the stun test; not an AI victim in STATE_STUNNED nor one whose top blend has flag 2 (meaning unknown); only prone refuses |
| 0x2a6670 | 0x2999f0 | CanUseCQB | CanDoAction(7); own top blend flag 2 refuses; the victim's m_restrained and the AI victim's stance / surrender test dropped; only prone refuses |
| 0x2a69e0 | 0x299d10 | CanUseKnife | CanDoAction(6); any stance but prone (was standing only) |
| 0x2a7190 | 0x29a540 | GetReticuleAction | without in_range the action is returned before the matrix is built |
| 0x2a8200 | 0x29b340 | GetCharacterHit | (hard) walks the seal's m_targets (visible seal targets with an awake AI controller: not m_sleeping / m_snoozing, +0x281); window 10000 with y halved, from depth 40 (window 10000) to 85 (900); nearer than the fog's last fifth (m_fog_far - 0.2 x (far - near)); without a solid hit the item's GetMaxRange |
| 0x2a8ef0 | 0x29bdd0 | HandleDamageExplosive | a remote seal is not thrown (was any but the player); no network test of a harmless blast; the constructor's m_projectiledi registered only while the handle is -1 |
| 0x2a90c0 | 0x29bff0 | HandleFallingDamage | a deadly fall (2, 3) is the player's kill: killer index = the player's m_index, AnnounceKill, HandleKiller, weapon 253, AnnounceKill |
| 0x2a94e0 | 0x29c430 | OnWeaponHit | a navy seal AI (m_navyseal) in STATE_BREACH ignores its own or a teammate's GRENADE / HE_GRENADE; RestoreAnimSet after the damage or the death anim |
| 0x2aa3a0, 0x2aa5c0, 0x2aa9f0 | | CLook::SetDir, CLook::SetLookDir, CalcGoalDir | the arc cosines clamped (a file-local ClampedAcos, as zAnim's); sqrt.s |
| 0x2ac150 | 0x29eb00 | PostCheckDIDown | (hard) no altitude query here: the ground is always m_last_altitude (the queued batch; the get-new-altitude bit is QueueAltitudeCheck's alone); the fall step out in ApplyFall; no fall anim over LandForward01 / LandBackward01 / RifleM203Reload; no landing anim while IsLandingFromFall or getting up; PopBlend only with two or more blends; do_shadows asked before the shadow, not interpolated (a guarded static false), saturate between two constants; the hop probe's speed test (both branches the same) left out |
| 0x2ad9a0 | 0x2a0210 | AlignForPickup | the refpoint from the caller; the normal a level, normalised, negated copy of dir (dir untouched); m_tick_count 0; the target refpoint = the refpoint |
| 0x2adae0 | 0x2a0350 | PreClimbLadderDown | the refpoint's height adds the goal's rise over m_posW; target refpoint zero (was (0, 8, 0)); m_tick_count 0; IsRemote once, no representative |
| 0x2add80 | 0x2a05f0 | AlignForClimb | ClampedAcos; m_tick_count 0 |
| 0x2ae250 | 0x2a0a40 | ImpactFront | a ladder (flags 2) is taken when none is held: GetLadderByNode(node, true), m_users + 1, m_ladder_id = m_index |
| 0x2aed50 | 0x2a0f20 | HomingTick | (hard) `float HomingTick(float *dot)`: the dot product out, returns the horizontal length of the eased step (999999 without homing); ClampedAcos; only Stand2Hang eases the height (the reversed ClimbOffLadder case gone); m_tick_count + 1; no TrueLoopTime |
| 0x2af6f0 | 0x2a1850 | CanTraverse | m_fwdhit NULL-tested; CanDoAction(2) for the state and stun tests; flags 2: only with no ladder held and the ladder's m_users <= 0, an AI only in its mode 7 |
| 0x2b01e0 | 0x2a1bb0 | CheckDIFwd1 | m_fwdhit NULL-tested (three times); sliding along no longer sets the top blend's m_ctrl 3 |
| 0x2b0d70 | 0x2a2700 | HandleWater | a fourth argument (in water before); airborne and not in water before: m_fallwateranim at the hit (ActivateArg(1, 5, hit)) |
| 0x2b1120 | 0x2a2a80 | GetTerrainMotionFactor | the slope only for a dot product up to 1 |
| 0x2b1320 | 0x2a2c70 | SealProcessAltitude | passes the old in-water bit to HandleWater; the player never stands on a seal; ground on a seal sets m_get_new_altitude |
| 0x2b31f0 | 0x2a4700 | UpdateAiMapLoc | CSealCtrl::m_no_aimap_collide (bit 16 at +0x170, the controller unchecked): 0 on a walkable cell, 1 off the map, on an unwalkable cell 1 unless within one cell of the last valid one (_close_enough against 0x48cb04 / 0x48cb08); AddSnakePoint's argument a guarded static 3 |

New (4): CanUsePickup 0x2a5800 (the user's decision, row 155: alive, state not 6, not jumping or
landing, speed squared <= 49, then CanFire); ApplyFall 0x2abe70 (row 158: `void
ApplyFall(zdb::IntersectStruct *, float *, bool)`: a falling remote seal only takes state 8 on
its top blend when dead; else the fall step, landing at once while m_slide_descent > 0.001,
m_inside only from a poly with m_setinside); AccumulateWorldBounds 0x2b1a30 and GetWorldBounds
0x2b1d10 (free functions, guesses: sheet 2 rows 369, 370; `_stack` multiplies the node's matrix,
the active children with visuals recurse, a node with a visual list widens the bounds by its
bbox's eight corners; GetWorldBounds pushes the identity and pops).
`__sinit_seal_env.cpp` 0x484590 (no fence): only BuddyPickupRefpoint's initialisation is gone
(the static removed); nothing to mark.

Data (w38): removed AutoAimDistSqd 0x47502c, AutoAimMinDist 0x475030 (GetCharacterHit's
constants now), BuddyPickupRefpoint 0x5086d0, do_shadows$3021 / init$3022 (see above); new
0x48caec / 0x48caf0 (saturate's 0.0f / 1.0f), 0x48cb08 (the near-cell test's zero; its twin
0x48cb04 lies inside the 0x48cb00 row), 0x48de24 / 0x48de28 (do_shadows), 0x48de2c / 0x48de30
(the shadow's interpolate flag), 0x48de34 / 0x48de38 (the snake argument 3). Guessed names:
interpolate_shadow, shadow_min / shadow_max, near_dx / near_dy, snake_point_arg.

Comparisons (`konst.py`) accounted for: CanFire 56 / 57 / 58 (inline IsChangingWeapons), 150;
Reload 6 / 1 (stances), 3 (CanDoAction); the CanUse* CanDoAction kinds 8 / 7 / 6, 28
(STATE_STUNNED), flag 2, stance 2; HandleDamageExplosive -1 (handle), the dropped 72 / 64 (the
DiIntersect); HandleFallingDamage 253; OnWeaponHit 121 / 126 / 10 / 255; CanTraverse 7, 65535;
UpdateAiMapLoc 3, the bit masks; CheckDIFwd1 the dropped 3 (both slide paths stored it in the
prototype). Float words of the compiled unit compared with the release (`flt.py`): every new
literal gives the release's word (0x3e4ccccd written 0.200000003f, 0x3cb60b61 0.0222222228f,
0x3a83126f 0.00100000005f, pi 3.14159275f = 0x40490fdb); the remaining differences are GCC's
folding (the DOT constants) or loads the heuristic does not pair. Corrected after k38 (this
toolchain rounds every literal toward zero): WeaponHitAnim's 0.3 -> 0.300000012f (0x3e99999a),
HandleSealStep's +-0.1 -> 0.100000002f (0x3dcccccd / 0xbdcccccd), HomingStep's 4.71238899f
(compiled 0x4096cbe3) -> 4.712389f (0x4096cbe4), PreClimbLadderDown's (-1.412 - 11.487), which
the release subtracts at run time (0x2adc84, toward zero: 0xc14e624c) and GCC folded to
0xc14e624d -> one constant -12.8989983f (0xc14e624c). All read back from the compiled unit;
the whole-file compare (k38's `flt2.py`) has no word one bit off any more.

## Not done (the list w37 left; every row is written now, see above)

Deviating, no mark yet (36): CanFire 0x2a5400, CZSealBody::Reload 0x2a58c0 (GrenadeLauncherFull),
CanUseBodyCarry 0x2a5c50, CanChangeItem 0x2a5e50 (CanDoAction(4), controller byte +0xec == 1:
member not identified), CanZoom 0x2a5f10, CanUseRestraint 0x2a61e0, CanUseCQB 0x2a6670,
CanUseKnife 0x2a69e0, GetReticuleWeapon 0x2a6d50, GetProximityWeapon 0x2a6f90,
GetProximityMPBomb 0x2a70d0, GetReticuleAction 0x2a7190, GetCharacterHit 0x2a8200 (the new hit
list; AutoAimDistSqd / AutoAimMinDist removed rows), HandleDamageExplosive 0x2a8ef0 (with the kept
m_projectiledi), HandleFallingDamage 0x2a90c0, OnWeaponHit 0x2a94e0, PitchAnim 0x2a97f0,
CLook::SetDir 0x2aa3a0, CLook::SetLookDir 0x2aa5c0, CalcGoalDir 0x2aa9f0, HandleLanding 0x2abc50,
PostCheckDIDown 0x2ac150 (with do_shadows / init$3022 removed, 0x48caec / 0x48caf0 / 0x48cb08 and
0x48de24 .. 0x48de30 new), CheckDILadder 0x2ad730, AlignForPickup 0x2ad9a0 (BuddyPickupRefpoint
removed), PreClimbLadderDown 0x2adae0, AlignForClimb 0x2add80, ImpactFront 0x2ae250 (m_ladder_id),
HomingTick 0x2aed50 (an out argument, a1 = 0 from Tick_0, returns a distance), PlaceLaterally
0x2af470, CanTraverse 0x2af6f0, CheckDIFwd1 0x2b01e0, HandleWater 0x2b0d70 (m_fallwateranim),
GetTerrainMotionFactor 0x2b1120, SealProcessAltitude 0x2b1320, UpdateAiMapLoc 0x2b31f0 (0x48de34 /
0x48de38 new), ftmask_create 0x2b36c0; `__sinit_seal_env.cpp` 0x484590.
New (4): CanUsePickup 0x2a5800 (row 155), ApplyFall 0x2abe70 (row 158), AccumulateWorldBounds
0x2b1a30, GetWorldBounds 0x2b1d10 (sheet 2 rows 369, 370).
Removed (4 compiler-made vector accessors): nothing to write.
The exact pairs' strings and words are compared; their member offsets are not re-checked here.

## Behaviour risks for stage 5

- (w37's, settled by w38) PostCheckDIDown no longer queries: the altitude is only the queued
  batch's (QueueAltitudeCheck in PostTick, the result in PostPostTick), so the ground lags one
  tick behind as in the release; a seal standing on a seal asks for a new query
  (SealProcessAltitude).
- The ladders work now: ImpactFront takes a ladder, CanTraverse refuses a used one (an AI only in
  mode 7, which the unworked seal_ai.cpp never sets: AI seals do not climb ladders until it
  is worked). UNTESTED (no ladder on the port's disc).
- GetCharacterHit only aims at AI seals that are targets of the player (m_targets, visible):
  remote players are never auto-aimed.
- CanChangeItem reads CSealCtrl::m_trigger through m_control for every seal.
- Reload: an unknown stance or an undefined anim now answers true (the kit then takes the
  rounds) where the prototype's NULL made the kit refuse.
- CRenderMap::Update's shadow box is now the caster's first child's subtree.
- WeaponHitAnim: remote seals play hits after 30 dead hits; no mirrored deaths; hits blocked
  during weapon changes.
- HandleGrenadeExplosion: no stun or damage outside the blast radius; the sight-line DI is kept
  from the constructor (HandleDamageExplosive, not worked yet, may still make its own).
- CreateNetWeaponPickup no longer removes the gun from the remote seal's kit.
- di0 / di1 allocate their 64 hits at static initialisation (as seal.cpp's chords).
- GetNearestBlockingHit takes the first blocking hit of each segment (the release's
  never-updated nearest; the flag is cleared per segment, 0x2a8828 (release)).
- A pistol picked up while a rifle is held hangs on the right thigh (m_rthigh), not the hips.

## Corrected on the way, not release changes

- none.

## Doubts for the coordinator

- The guessed names (IsOnLadder, IsReadyToFire, IsClimbing, m_dropbombanim, m_fallwateranim,
  altitude_batch_alloc, HandleStunFromHit's `strength`), DrawAutoReticle as a free function
  (BitmapReticule*, CZSealBody*).
- zseal.h's comment on m_death_ticks says WeaponHitAnim "plays no more death anims from 30 on";
  the release returns for a remote seal while the count is below 30 (part A's comment; not edited).
  w38: verified (0x29cd6c .. 0x29cd7c (release)) and corrected in zseal.h.
- w38: the guessed names AccumulateWorldBounds / GetWorldBounds (sheet 2) and the statics'
  names; the blend flag 2 tested by CanUseRestraint / CanUseCQB is the hit-reaction flag
  (WeaponHitAnim sets it on the hit blend it pushes, 0x29d900 .. 0x29d914 (release)); the
  CSealCtrlAi mode 7 (no name: the release's AI_MODE has a value past AIM_FOLLOW); HandleWater's
  fourth argument keeps the prototype's fence name (the release's mangled name is not known).
- w38: zAnim's ClampedAcos (zanim_sequence.cpp) returns `3.14159274f`, which this toolchain
  rounds toward zero to 0x40490fda (the release: 0x40490fdb); seal_env.cpp writes 3.14159275f.
  w37's HomingStep had the same literal; it calls ClampedAcos now.

## Checks

- `python tools/release/srcmarks.py --check gamez/zSeal`: 1259 at the start of this run (other
  parts moving too), 1201 at the end; the findings left for seal_env.cpp are the rows above.
  `--check Apps/FTS/hud`: ok.
- Port (pinned toolchain): `units zSeal` 28 of 28; the whole sweep 243 of 243; link: exit 0,
  undefined 0, multiple 0.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`: pass.
- w38: `srcmarks.py --check gamez/zSeal` 1201 at the start, 1031 at the end (other parts moving
  too); no finding names seal_env.cpp or one of its data rows, no malformed mark in zSeal (the
  30 comments that began `/* release:` now begin `/* the release:` or `/* the release, new:`).
  `--check gamez/zNode`: ok. Port: `units zSeal` 28 of 28; the whole sweep 243 of 243; link: exit 0,
  undefined 0, multiple 0. The four audits: pass.
- After k38's corrections and the maps' regeneration: srcmarks 907, none for seal_env.cpp or its
  data rows; `units zSeal` 28 of 28; link exit 0, undefined 0, multiple 0.
