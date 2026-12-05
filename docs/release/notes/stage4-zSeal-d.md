# Stage 4: gamez/zSeal, part D (seal_env; not finished)

Part D of gamez/zSeal: the rows of `src/gamez/zSeal/seal_env.cpp` (134 deviating, 18 new, 4
removed, 59 exact), the census's three owner-less functions 0x297cc0 / 0x297d50 / 0x297df0, the
file's data rows. Part A (`stage4-zSeal.md`, `-a2.md`) did seal.cpp and CZSealBody, part B
(`stage4-zSeal-b.md`) seal_body / seal_weapon, part C (`stage4-zSeal-c.md`) seal_kit and CZKit.
Worker `socom-release-stage4-w37`, 2026-12-04. NOT FINISHED: the rows still open are listed
under "Not done"; everything written compiles and links.

Second agent:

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
| 0x2994e0, 0x299890 | | RemotePickupItem, PickupItem | SetSlot / ClearSlot / GetSlot; m_requested_from_pickup; Remote: the old model deleted, the part holds the new one |
| 0x299d00, 0x29a120 | | DropItem, DropAmmo | GetSlot / ClearSlot; m_timer 60 offline; DropAmmo: no box without rounds, "Ammobox" (0x46aee8), SetDropAnim |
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
- Mispaired (for the coordinator): the data map pairs `m_dropanim` with 0x48ddf8; the code shows
  m_dropanim ("drop_item", read by DropItem / DropAmmo / CreateNet*Pickup) at 0x48ddf4 (new row)
  and 0x48ddf8 holding "drop_footbomb".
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

## Other parts must follow

- seal_control.cpp: CSealCtrl::PreTick's IsReadyToFire (0x291d98 (release)).

## Not done (rows that remain for this part)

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
removed), PreClimbLadderDown 0x2adae0, AlignForClimb 0x2add80, ImpactFront 0x2ae250 (m_ladderId),
HomingTick 0x2aed50 (an out argument, a1 = 0 from Tick_0, returns a distance), PlaceLaterally
0x2af470, CanTraverse 0x2af6f0, CheckDIFwd1 0x2b01e0, HandleWater 0x2b0d70 (m_fallwateranim),
GetTerrainMotionFactor 0x2b1120, SealProcessAltitude 0x2b1320, UpdateAiMapLoc 0x2b31f0 (0x48de34 /
0x48de38 new), ftmask_create 0x2b36c0; `__sinit_seal_env.cpp` 0x484590.
New (4): CanUsePickup 0x2a5800 (row 155), ApplyFall 0x2abe70 (row 158), AccumulateWorldBounds
0x2b1a30, GetWorldBounds 0x2b1d10 (sheet 2 rows 369, 370).
Removed (4 compiler-made vector accessors): nothing to write.
The exact pairs' strings and words are compared; their member offsets are not re-checked here.

## Behaviour risks for stage 5

- QueueAltitudeCheck runs while PostCheckDIDown is still the prototype's (immediate query): the
  get-new-altitude bit may be spent by either; the batch result lands in PostPostTick.
- WeaponHitAnim: remote seals play hits after 30 dead hits; no mirrored deaths; hits blocked
  during weapon changes.
- HandleGrenadeExplosion: no stun or damage outside the blast radius; the sight-line DI is kept
  from the constructor (HandleDamageExplosive, not worked yet, may still make its own).
- CreateNetWeaponPickup no longer removes the gun from the remote seal's kit.
- di0 / di1 allocate their 64 hits at static initialisation (as seal.cpp's chords).
- GetNearestBlockingHit takes only the first blocking hit (the release's never-updated nearest).

## Corrected on the way, not release changes

- none.

## Doubts for the coordinator

- The guessed names (IsOnLadder, IsReadyToFire, IsClimbing, m_dropbombanim, m_fallwateranim,
  s_altitudeBatchAlloc, HandleStunFromHit's `strength`), DrawAutoReticle as a free function
  (BitmapReticule*, CZSealBody*).
- zseal.h's comment on m_deathHitCount says WeaponHitAnim "plays no more death anims from 30 on";
  the release returns for a remote seal while the count is below 30 (part A's comment; not edited).

## Checks

- `python tools/release/srcmarks.py --check gamez/zSeal`: 1259 at the start of this run (other
  parts moving too), 1201 at the end; the findings left for seal_env.cpp are the rows above.
  `--check Apps/FTS/hud`: ok.
- Port (pinned toolchain): `units zSeal` 28 of 28; the whole sweep 243 of 243; link: exit 0,
  undefined 0, multiple 0.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`: pass.
