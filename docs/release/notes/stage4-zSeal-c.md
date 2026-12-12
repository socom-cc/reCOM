# Stage 4: gamez/zSeal, part C (seal_kit; CZKit)

Part C of gamez/zSeal: the rows of `src/gamez/zSeal/seal_kit.cpp` (112 deviating, 6 new, 1
removed, 5 exact), the census's four owner-less functions placed in the file (0x2b3a00 ..
0x2b3a80), its data rows, and in `zseal.h` the complete layout of CZKit. Part A
(`stage4-zSeal.md`) did seal.cpp and CZSealBody; the other parts write `stage4-zSeal-b.md` etc.
Worker `socom-release-stage4-w35`, 2026-12-04.

Second agent: `socom-release-stage4-check-k36`, 2026-12-04: two faults (TickExplosives read the trigger power after the reset the release added, so a player's throw used none; HandleFireWeapon's claymore-limit message kept the old text) and three data marks naming the wrong objects, corrected and rechecked; CZKit's layout at 67 offsets and against the port compiler's (every member at the release's offset, 0x890 bytes), the flag word bit by bit (bit 13 is the new flag), the 17 inlined reset sites, the firing and explosive functions and all new ones read in full, the 69 unchanged rows; 13 data pairs and five owners settled: matches the release, apart from the calls that wait for other parts (listed below).

Method: part A's helpers copied to `build/release/stage4-w35`: every deviating pair diffed with
branches, callees and data folded through the maps and registers folded (`dr.py`), triaged by the
offsets the CZKit shift does not explain (`tri.py`); the callee multisets (`calls.py`); the bit
accesses of the kit's flag word in the file and through the body (`kbits.py`); the immediate
constants of every deviating pair (`konst.py`), the global loads and the branch counts
(`flags.py`), every difference accounted for below; for all 117 paired rows, exact ones included,
every string and data word they load by bytes (`strs.py`: 215 references, 16 strings equal, 141
words equal; the differences: @6888 and the two lase sound names, the rest code addresses).
Every new function read in full in the release. Ghidra not needed.

## Layout: CZKit (2172 bytes, 2192 in the release)

From the constructor (0x2be9f0 (release)), Init, the bit tests of every paired function and the
accesses through the body (CZKit at CZSealBody +0x530 (release)). GCC lays the members in the
same order (the CPnt3D and the vector have the port's sizes).

| prototype | release | member | evidence |
|---|---|---|---|
| +0x0 bits 0..12 | the same | `m_first` .. `m_requested_item` | the ctor's stores, kbits.py |
| - | +0x0 bit 13 (+1 bit 5) | `m_requested_from_pickup` (new, guess) | PickupItem / RemotePickupItem set it with m_requested_item; SetCurItemEnum / SetCurItemByIndex clear it (0x2bf4a8, 0x2bc4f8); PreTick passes it to ChangeWeapon and clears it (0x2b9770 (release)) |
| bit 13 | bit 14 | `m_current_requested_ammo` | PickupAmmo -33 -> -65, PendingPickupHandled 0x2b4340 (release) |
| bit 14 | bit 15 (+1 bit 7) | `m_heartbeat_enabled` | the ctor sets it (0x2bee28 (release)); CZSealBody::Tick's bit 7 (part A's doubt: this flag) |
| - | bit 16 (+2 bit 0) | `m_auto_aim_active` (new, guess) | CheckDIShoot sets it (0x2a7c70), CHUD::Off clears it (0x3d879c), DrawAutoReticle tests it (0x3f0150), the ctor clears it (all release) |
| bits 15..31 `m_unused : 17` | bits 17..31 `: 15` | `m_unused` | the ctor's halfword store at +2 (0x2beeb0 (release)) |
| - | +0x4 | `CPnt3D m_auto_aim_point` (new, guess) | CheckDIShoot stores it (0x2a7c44 .. 0x2a7c54), DrawAutoReticle projects it (0x3f0160) (release) |
| +0x4 .. +0x874 | +0x10 .. +0x880 | `m_retposx` .. `m_lasesnd_fin` (+12) | the ctor, Init (sounds 0x2be6f0 ..), every accessor |
| - | +0x884 | `CSndInstance *m_lasesnd_start_inst` (new, guess) | TickLaserDesignator starts the lock loop into it (0x2b83c0) and stops / releases it (0x2b8224); HandleFireWeapon stops it (0x2b782c); ctor 0 (release) |
| - | +0x888 | `CSndInstance *m_lasesnd_fin_inst` (new, guess) | HandleFireWeapon plays the miss sound into it (0x2b780c); TickLaserDesignator (0x2b83dc) and WillFireWeapon (0x2b8cb8) stop it; ctor 0 (release) |
| +0x878 | +0x88c | `m_pickupRequestWait` (+20) | the ctor 0x2bed94, PickupAmmo (release) |

The m_items_avail vector (+0x824 (release)): the census's three slot accessors read its count
(+0x828) and data (+0x82c) directly.

## Deviating

Source unchanged (members at the release's offsets; the marks say which), 57: the accessors and
the item / ammo / mag queries (IsUsingItem x2, IsUsingScope, IsUsingBinocs, ScreenOffsetX / Y,
IncrScreenOffsetY, InitializeSniperKick, PendingPickupHandled, RemoveAmmo, CanAddAmmo,
PickupAmmo(weapon, ammo, count), FillWeaponEnum, GetTotalEnc, CurMagHasAmmo,
WeaponIsGrenadeLauncherMode, CurWeaponIsM203Mode, ItemHasAmmo x3, CurItemHasAmmo,
isSelectableItem, SetItemAmmo x2, SetBody, GetNumItems, GetSelectedItemNum, GetIcon, GetItemName,
GetReticuleByIndex, SetCurReticule, CurReticuleTypeChanged, GetCurZoom, IsZoomed, FetchLaseTarget,
HandlePlacingExlosive, DetonateRemoteExplosives and TickFlashlight (GetPosW inline, sqrt.s),
GetItemByIndex, GetCurItem, GetCurFireMode, EmptyAmmoCountTotal, GetCurMaxAmmoCount,
GetMaxAmmoCount, GetNumMags, GetCurNumMags, CanChangeItem, FireCur, GetWeapon, GetCurWeapon,
UseItemModel, ReParentToRifle / Pistol, InitItemModel, SetupBinocular, Setup2XAmmo, UnInit,
GetCurItemType, GetCurItemIDType, NVG_Enabled x2, ~CZKit, HasSniperRifle, HasItem, GetItemIndex x2,
GetAmmoIndex, GetCurItemEnum, sealSaveFireModes).

SetWeaponInfoChanged now also resets the controller's trigger power (TriggerPowerReset); the
release inlines it wherever the prototype set m_weaponinfoChanged (17 sites: UpdateNumItems,
RemoveItemAndAmmo, FillAmmoPickupInstance, AddAmmo, SetItemByIndex, HandleRemotePlaceExplosive,
HandleFireWeapon x2, TickExplosives, Reload x2, SetCurFireMode, CycleFireMode, SetCurItemByIndex,
PostSetupItems, SetCurItemEnum, SetCurItemState): the source calls SetWeaponInfoChanged there.

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x2b3a90 | 0x2a4f70 | ResetScreenOffsetXY | the camera takes the sniper sway only in a weapon zoom of a kit with a body, else 0 | so |
| 0x2b3b30 | 0x2a4ff0 | Binocs_Enabled | turning them off resets the trigger power | so |
| 0x2b3bd0 | 0x2a5040 | SniperTick | a zero x limit ends the wander | so |
| 0x2b4310 | 0x2a5760 | SetWeaponInfoChanged | TriggerPowerReset (tail call) | so (port: NULL body / controller guarded) |
| 0x2b4790 | 0x2a5bb0 | FillAmmoPickupInstance | CZAmmoPickupInstance::AddEntry | so |
| 0x2b50f0 | 0x2a6530 | PickupAmmo(CPickup *) | GetNumEntries / GetEntry / SetEntry; the pending test repeated in a network game; offline an emptied box is destroyed | so |
| 0x2b5470 | 0x2a6900 | PickupMPBomb | the bomb anchor deleted only when set; a dead player drops the bomb again (both paths) | so (a file-local helper) |
| 0x2b5700 | 0x2a6b30 | HandlePlaceMPBomb | gear hidden first; the reticule refreshed | so |
| 0x2b5830 | 0x2a6c40 | CurItemHasFiremodeGraphic | the detonator excluded | so |
| 0x2b5ae0 | 0x2a6ed0 | HandleRemotePlaceExplosive | two node arguments (placed on: SetPlacedOnNode; attached to: SetAttachNode with the matrix relative to it); C4 fuse 14.5 (was 5); default ammo | so; zseal.h's signature |
| 0x2b60d0 | 0x2a7410 | FireGrenade | the two node arguments NULL | so |
| 0x2b6270 | 0x2a75a0 | SetCurAccuracy | the spread size is m_retsize (not x5) and no burst growth | so |
| 0x2b7030, 0x2b7100 | 0x2a8370, 0x2a8440 | GetFiremodeName / Graphic | an empty slot gives NULL | so |
| 0x2b75c0 | 0x2a8890 | UpdateCurItemReticule | GetStance(true) | so |
| 0x2b7730 | 0x2a8a00 | HandleFireWeapon | see its mark: designator sounds, claymore not in water deeper than 0.32 x scale, C4 only on a live node extension, aim along m_aim_dir when GetAimDot <= 0.9, the player's launcher grenade lobbed by SolveLobAim; @6888 now "Max Claymores Placed (4)" | so; the throw's `!IsReadyToFire -> TriggerPowerReset` (0x2b7adc) waits: the source still tests IsThrowing(false). Done with zSeal (2026-12-10): seal_kit.cpp:HandleFireWeapon (IsReadyToFire). |
| 0x2b81a0 | 0x2a90a0 | TickLaserDesignator | lock loop / miss sound instances; no PlayErrorSound; ClearTimer(&m_lase_timer) | so |
| 0x2b8b10 | 0x2a97d0 | GetFireDelay | a launcher grenade mode takes the grenade's wait (not the multi launcher) | so |
| 0x2b8c40 | 0x2a98a0 | WillFireWeapon | no printf; trigger up stops the miss sound; network: at most 6 live grenades / explosives (GetNumActiveExplosives) for a local seal | so |
| 0x2b9140 | 0x2a9c20 | Tick | the empty-launcher cycle needs a launcher mode; fire mode 0 cycles to m_maxfiremode (1..3) | so |
| 0x2b9720 | 0x2aa190 | PreTick | FirstTickSetup; m_requested_from_pickup | so; ChangeWeapon's third argument waits. Done with zSeal (2026-12-10): seal_kit.cpp:PreTick (ChangeWeapon's third argument). |
| 0x2b9820 | 0x2aa310 | Apply_LensEffects | Particle::SetLensTint | so |
| 0x2b9cd0 | 0x2aa7a0 | TickExplosives | C4: probe 20, live node extension, turned to the normal, both node arguments; the others via GetPlacementPos with a height check, placed on the hit node; throw's least speed 0.05 (was 0.3); the trigger power read first (0x2ba200), before the inlined SetWeaponInfoChanged resets it (0x2ba260) | so (fixed after k36: the source had read it after the reset) |
| 0x2ba9f0 | 0x2ab220 | TickReticule | GetStance(true); m_retmin floor; goal <= 0.25 x target max; growth by the dilate-upon-movement step | so |
| 0x2bad60 | 0x2ab530 | Reload | the release's order: IsThrowing, IsReloading, IsClimbing (0x2a5000), state 9 (carrying), CanDoAction(body, 3) (0x2afad0), binoculars | so; IsClimbing and CanDoAction wait. Done with zSeal (2026-12-10): seal_kit.cpp:Reload (IsClimbing, CanDoAction). |
| 0x2bb1b0 | 0x2ab910 | Recoil | GetStance(true); kick count / end scale; the reticule grows by the fire dilation and the accuracy slope (SetCurAccuracy's former growth) | so |
| 0x2bb820 | 0x2abed0 | GetCurAmmoCount | the launcher test on the wrapped slot | so |
| 0x2bb940 | 0x2abf80 | GetAmmoCount | the item's own launcher test (the prototype's quirk gone) | so |
| 0x2bbe60 | 0x2ac4a0 | FindNextGrenadeLauncherAmmo | the M79 takes only launcher grenades (IsGrenadeLauncherGrenade) with ammo | so |
| 0x2bc330, 0x2bf2c0 | 0x2ac8c0, 0x2af610 | SetCurItemByIndex, SetCurItemEnum | m_requested_from_pickup cleared with each request; SetCurItemEnum cycles a fire mode for a plain item at 0 | so |
| 0x2bc720 | 0x2acd70 | Fire | see its mark (threat range 1100, default ammo first, the M203 model 171..179, the kit reloads an emptied mag, new fuse / removal table, Reload for the M203 blend, the fire point fallback) | so (a file-local helper) |
| 0x2be600 | 0x2ae9e0 | Init | the designator lock / miss loops; SetLensTint; ClearTimer(NULL) in the player block, then ClearTimer(&m_lase_timer) once | so |
| 0x2be9f0 | 0x2aedc0 | CZKit() | the layout above; ResetScreenOffsetXY | so |
| 0x2be330, 0x2bf6d0, 0x2bb6c0, 0x2bbff0 | | PostSetupItems, SetCurItemState, SetCurFireMode, CycleFireMode | SetWeaponInfoChanged inline | so |

`__sinit_seal_kit.cpp` (0x4848f0 (release), no fence) registers MultiplayerMsgStrings with the
record @1877 (0x521330 (release), an exact pair) and also constructs the MSL stream initialisers
std::__nInit (0x48de3c) and std::__wInit (0x48de40) with their new registration records 0x521360
and 0x521370 (0x484940, 0x484960 (release)): marked as data after g_arrSavedFireModeInfo; nothing
to write (the port's library does it).

The trigger-power order (found by k36): the release reads a value before an inlined
SetWeaponInfoChanged only in TickExplosives' throw (fixed). The other 16 sites read no controller
value after the reset; HandleFireWeapon's throw uses its `power` argument, which kit Tick reads
(0x2b91d4) before HandleFireWeapon; SetItemByIndex and SetCurItemByIndex clear the power
themselves afterwards, as the release.

## New and removed

| release | function | name | placement |
|---|---|---|---|
| 0x2b3a00, 0x2b3a20, 0x2b3a50 | CZKit::SetItemModel / ClearItemModel / GetItemModel (m_items_avail entry index + 1) | guesses (sheet 2 rows 456 .. 458); srcmarks: no finding (owner-less rows, marks accepted) | last in the file |
| 0x2b3a80 | CZKit::ClearSniperKick | guess (row 459); written by part A, comment corrected (m_retoffsetx / y) | last |
| 0x2b6670 | GrenadeLauncherFull | the user's decision, row 165 | before CurMagHasAmmo |
| 0x2b7500 | GetCurReticule | row 166 | before GetReticuleByIndex |
| 0x2b7f40 | SolveLobAim (static: the call passes the body in $a0, unread; guess) | row 167; statics 0x48de7c .. 0x48de98, constants 0x48cb18 / 0x48cb1c | before HandleFireWeapon |
| 0x2b89a0 | FirstTickSetup | row 168 | before DetonateRemoteExplosives |
| 0x2ba780 | GetPlacementPos(bool liquid) -> IntersectStruct * | row 169 | before TickExplosives |
| 0x2bf820 | static GetLaseDelay | guess (sheet 2 row 371) | before SetCurItemState |

Removed: ChangeItemModel (its only caller became FirstTickSetup; declaration deleted).

## Statics and data

- @6888 0x46b510 (release, 25 bytes with its 0): "Max Claymores Placed (4)" (was "Max Remote
  Explosives Placed [4]"), HandleFireWeapon's message (0x2b78ac): the literal edited; @9865 / @9866 (0x46b5a0 / 0x46b5c0, "unsure" rows): the lase
  sounds "SND_LASER_DESIGNATOR_LOCK_LOOP" / "_MISS_LOOP" (were "SND_BONE_BREAK_CRUNCH_01" /
  "SND_MAGNETIC_LOCK_DISENGAGE"): Init's literals edited.
- Removed: @7347 0x454128 (WillFireWeapon's empty printf string).
- @2331 (0x475034) and 0x48cb0c are one object, throw_min_speed (TickExplosives' saturate
  0x2ba51c (release)): an exact pair after the coordinator's map regeneration; a plain comment.
- New: SolveLobAim's statics (above) and its own constants 0x48cb18 (0.0 target) and 0x48cb1c
  (5.0 tolerance), not part of m_lase_dist_max; the iostream initialisers and their records
  (above). Size-only: m_lase_dist_max, init$3297, MultiplayerMsgStrings.
- Exact pairs edited: none.

## Touched outside the part's file

- `src/gamez/zSeal/zseal.h`: CZKit's layout, the new / removed declarations,
  HandleRemotePlaceExplosive's signature.
- `src/Apps/FTS/hud/hud_main.cpp` (checked): CHUD::Off clears m_auto_aim_active (its waiting comment
  made real, mark wording updated; port: NULL camera entity guarded).

Lines of other notes this part finishes: stage4-Apps-FTS-hud.md:53, 153, 180 (the flag part);
stage4-zNode.md:155, 157; stage4-zParticle.md:66, 125, 126; stage4-zWeapon.md:23, 74, 190, 199,
200, 203 (the kit's sites); stage4-zSeal.md:85, 395..396 (the kit bit: m_heartbeat_enabled).

## Other parts must follow (by file)

- seal_env.cpp: CheckDIShoot stores m_auto_aim_point (+4..+0xc) and m_auto_aim_active (bit 16)
  (0x2a7c44 .. 0x2a7c70) and calls GetCurReticule (0x2a799c); DrawAutoReticle (fence there, the
  HUD's function) reads them; the slot accessors' callers: SetItemModel by PickupItem and
  RemotePickupItem, ClearItemModel by PickupItem, RemotePickupItem and DropItem, GetItemModel by
  RemotePickupItem and DropItem (not PickupItem); PickupItem / RemotePickupItem set
  m_requested_from_pickup; ChangeWeapon's third argument (PreTick passes bit 13 at 0x2b9770);
  CZSealBody::Reload calls GrenadeLauncherFull (0x2a5af8). Done with zSeal (2026-12-10): seal_env.cpp:CheckDIShoot, PickupItem, RemotePickupItem, DropItem, Reload.
- No owner in the map: IsReadyToFire 0x297df0 (callers: HandleFireWeapon's throw, 0x2b7adc, and
  CSealCtrl::PreTick 0x291d98, seal_control.cpp); the kit Reload's IsClimbing 0x2a5000 and
  CanDoAction 0x2afad0 where their parts place them. Done with zSeal (2026-12-10): seal_env.cpp:IsReadyToFire / IsClimbing / CanDoAction.
- seal_ai.cpp: CAiSDeploy::Tick calls GetLaseDelay twice (0x2657dc, 0x26580c). Done with zSeal (2026-12-10): seal_ai.cpp:CAiSDeploy::Tick.
- seal_command.cpp: CSealCtrlAi::OnCommand calls GetLaseDelay (0x28d210). Done with zSeal (2026-12-10): seal_command.cpp:OnCommand.

## Behaviour risks for stage 5

- SetWeaponInfoChanged resets the throw power on every item / ammo change (a throw held while a
  pickup arrives loses its power).
- Placing: C4 only on targets whose node extension is alive (breachables); claymores refused in
  deep water; the ground pick (GetPlacementPos) and the height check are new.
- The new fuse / removal times; the launcher's lob solve aims at the reticule's hit point.
- The player's grenade throw takes its trigger power from before the kit's power reset (fixed
  after k36: it had thrown with zero power every time); worth a boot check of throw range.
- Reload is not refused while climbing until IsClimbing / CanDoAction exist; the throw test still
  uses IsThrowing until IsReadyToFire exists; m_requested_from_pickup has no effect until
  ChangeWeapon takes it; the auto-aim point is never stored until CheckDIShoot is worked.

## Corrected on the way, not release changes

- none.

## Doubts for the coordinator

- The names of the five new members and of the guessed functions; SolveLobAim declared static
  (HandleFireWeapon passes the body, not the kit, in $a0).
- The bit order of +1 bit 5 / bit 6: the new flag taken at bit 13 (the stores that set
  m_requested_item clear it; PickupAmmo's moved -33 -> -65 puts m_current_requested_ammo at 14).

## Checks

- `python tools/release/srcmarks.py --check gamez/zSeal`: 1541 findings before, 1402 after; after
  k36's corrections and the regenerated maps 1326, none for seal_kit.cpp, its data rows or CZKit. `--check Apps/FTS/hud`: ok.
- Port (pinned toolchain): `units zSeal` 28 of 28, `units hud` 22 of 22; the whole sweep 243 of
  243; link: exit 0, undefined 0, multiple 0.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`: pass.
