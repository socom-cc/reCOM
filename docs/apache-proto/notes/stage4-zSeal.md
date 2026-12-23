# Stage 4: gamez/zSeal (SOCOM 2 prototype)

The module is worked in nine parts. This note has first the list of what each part owes, then a section for each part that is done.
Addresses are SOCOM 2's unless tagged.

| Part | Files | State |
| --- | --- | --- |
| 1 | `zseal.h` (layouts, declarations, numbers); `seal_cfg`, `seal_create`, `seal_ctrl`, `seal_command`, `seal_ik`, `seal_ex`, `seal_handsig`, `seal_squirm`, `seal_aiparams` | written 2026-12-23 |
| 2 | `seal_body`, `seal_anim`, `seal_dyn` | SOCOM 1's |
| 3 | `seal`, `seal_weapon` | SOCOM 1's |
| 4 | `seal_env` | SOCOM 1's |
| 5 | `seal_kit` | SOCOM 1's |
| 6 | `seal_tasks`, `seal_aifollow` | SOCOM 1's |
| 7 | `seal_ai` | SOCOM 1's |
| 8 | `seal_aistate`, `seal_aigroup`, `seal_airesponse`, `seal_aievent`, `seal_aiscan`, `seal_ailines`, `seal_aiturret`, `seal_aimoves` | SOCOM 1's |
| 9 | `seal_unit`, `seal_control`, `seal_sensors`, `ai_target` | SOCOM 1's |

The module has no row in `stage4-modules.tsv` until part 9 is done.

Second agent (part 1, 2026-12-23): one fault, shown by running: a freed hostage who was told to hold a second time went on following (SOCOM 1's step back to the restrained state was
dropped, the new hostage state cannot be reached yet); corrected (interim, `OnCommand`; `t1` shows that one call
more, 400 cases without another difference). Fresh seeds of `t1` (1500), `t2` (1080), `t3`: 0 differ. Read against the instructions: 23
functions of `seal_cfg`, 15 of `seal_create`, 9 of `seal_ctrl`, 6 of `seal_squirm`, `TurnSetup`, both of `seal_handsig`, LASETARGET's search, the callees named below, about 60 members, the
forced edits. No unit was found that can wait for ever. Not compared: `CAiSBreach::Tick` with a breach's end, `SetFormation`, `seal_ex`. The lists below have the points found missing.

# What the later parts owe

From the notes of the other modules and from part 1. Every member, slot, enumerator and helper marked `interim` in `zseal.h` and `zai.h` names
its part; whoever writes the part takes them out. A member that SOCOM 2 has is at its place in the header with a comment `/* +0x... (s2) */`.

**All parts**
- `m_movespeedmod`, `m_encumbmod`, `m_damagemod`, `m_retmods` are gone in SOCOM 2: damage does not slow a seal or widen the reticule. Readers in parts 3, 4 and 9.
- Hold fire is a bit of the AI (`m_hold_fire`), not a valve. `SetHoldFire` and `InitAiBrain` write both; the readers of `m_valve_holdfire` are in `seal_ai` (7),
  `seal_aievent` (8) and `seal_unit` (9). `m_valve_shotat` and the two enumerators go with them.
  A script that sets "<node>_valve_holdfire" by name changes the valve only, while `AllowCommand` reads the bit.
- `PlayRemoteMsg(seal, message)` is still called straight in `seal.cpp` (3: 0x28cd70), `seal_kit.cpp` (5: `Fire` 0x2fc680) and by zFTS's message handler; the target calls
  `SendRemoteMsg` (0x31d1a0), which is written.
- Stats (who a kill counts for): himself `DeductKill` (+0x14, -2), one of his team `Kill` (+0x16, -2), an enemy `ScoreKill` (+2); the victim's flag 0x20000 is for
  `ScoreDeath`; `UpdateMvpScore` +5, the second +1, planting and defusing +2.

**Part 2** (`seal_body`, `seal_anim`, `seal_dyn`)
- The interim helpers `ItemAnim`, `ActiveType`, `GpRecord` (`seal_body.cpp`) and `GetAnimByType`, `TypeOfAnim`, `BodyAnim`, `NewActiveAnim`, `AddBodyAnims`,
  `TypeBodyAnims`, `BodyPartOfId`, `LoopTime`, `m_body_anims`, `m_anim_types`, `m_take_snapshot` (`seal_cfg.cpp`, `zseal.h`). In the target a type's record comes from
  `m_animset->PickVariant(type, m_anim_variant)`. `ReadMotionRdr` still calls `AddBlendable`, which repeats what `Load` did.
- `PushBlend` (0x2c5860): a fifth argument; it and `Jump` (0x2bb150) store no playback rate. `AnimPush` has a new signature, `AnimPop` no argument.
- `AnimSet::GetName` (0x2b5a70) and the vector's wrappers (0x2b59f0 to 0x2b5ab0).
- The tick calls `Propagate(m_dT, false)` first, which uses up the step that flag 0x8 skips: compare the order. `m_lateral`, `m_blend_overlay` and `m_use_vel_y` are written into
  the shared records and stay for the session. Drop the copy per body, the loop time and both factors in `GetVelocity` (zSoftImage).
- `CSealAnim`'s constructor (0x2b3270) and destructor make, store and free the object themselves; ours is made by `StartEngine`.
- `FlingBody` (0x2bb6d0) carries out and clears the throw that `FlingBodyDelayed` keeps (`m_fling_from`, `m_fling_damage`, `m_fling_radius`). `SetRecoil` (0x2b862c) on a turret.
- `RestrainBuddy` uses `PushHostageState(3, 0)`: only TOGETHER with the state masks (part 8): with our mask of state 23 a FOLLOW cannot be pushed over the hostage state, and he never follows
  again. Then `PopToAiState(STATE_RESTRAINED)` in `OnCommand`'s HOLDPOS (`seal_command.cpp`, interim) goes too. `HandleRemotePlaceExplosive` (0x2f49dc, 0x2f4e8c): see part 5.
- `MixAnims` gives an active anim no type at the ends of the range (the target's). Who reads `m_animType` must bear -1.

**Part 3** (`seal`, `seal_weapon`)
- `PreTick`: the fade that `SetFade` asks for (0x295880 to 0x295990). Until then a player who comes back in a network game stays invisible (`ReCreate` starts him at 0).
- The constructor (0x2974a0): the launcher's part (0x297c34); its two lines for `m_check_player_collision` and `m_can_be_pushed` go, `CEntity`'s constructor sets both now.
- `~CZSealBody` (0x296aa0): leaves the turret, `ResetGear`, removes the hostile anchor, deletes the parts of all five `m_weapons`; ours gives rifle, pistol and grenade back to the body, and a
  launcher's part would not be covered. It also sets every part to NULL whose id is `bodyPartMax` or more, -1 included, which is never freed then.
- `IncrZoomState` over the new state 2. `BodyWepPart` is interim, `m_weapons` has the parts. `m_grenade`, `m_death_ticks`. `CreepTick`'s second argument.
- `PrePostTick` (0x28ef00, 7404 bytes); the task `CollideAll` (0x2924d0) at 4.65; `ResolveCollision`, which reads `m_can_be_pushed`.
- `SetDescendantRenderGroup` in 0x2832d0. The voice library in 0x28cfb0.

**Part 4** (`seal_env`)
- `SealProcessAltitude` (0x2ee820) sets `m_projectedmap`; `HandleSliding` and it read `m_slidetype`.
- `UpdateAiMapLoc`: `AddSnakePoint` with flags 8 while bit 6 of the body's byte +0x105d is set, also on the same cell (0x2f05d4); its messages (0x2f0788 to 0x2f089c);
  the boundary warning compares with the old `m_mapLoc` (0x2f0738 to 0x2f0750), ours with the old `m_mapLocValid`.
- `HandleStunDamage` (0x2df740) takes an `EQUIP_ITEM`. The three `Read...Anim` functions of `AnimSet` (0x2de200, 0x2de360, 0x2de4c0) are declared in `zanim.h`.

**Part 5** (`seal_kit`)
- `Fire`; the walk over the mine list; `HandleRemotePlaceExplosive`: item 158 is placed and joins the list (0x2f4e8c), `SetHoldDetonation` for a proximity distance
  above 0 (0x2f49dc). Then `SealItemOf` goes; `GetSealItem` (0x2f0f70) is written.
- Item numbers: `DETONATOR` 193, `DOUBLE_AMMO_LOAD` 194, the pistols 14 to 16; `KNIFE`, `RESTRAINTS`, `FLASHLIGHT`; plain numbers in `seal_kit.cpp`.
- `PickupAmmo` (0x2f3ff8) also acknowledges own entries that were taken; `CanPickupNetItem` (0x2d9548) calls `CleanupAmmoPickup` once more; `CreateNetAmmoPickup` (0x2d97c0) keeps the
  drop animation in the box; `PlantSatchel` (0x2da530) makes a pickup of type 9 with both character flags; `HandlePickupAck` (0x2d8b10) calls `Dump`.
- `m_placed_explosive` (0x2f4b8c, 0x2fd154, 0x3850d0, 0x385128); `SetDescendantRenderGroup` in 0x2fe3d0.
- `Apply_LensEffects` (0x2f8fc0): the fade to white in 0.25 s when the effects go off (0x2f8fe8), the argument of `Particle::SetLensTint` 1 off, 0 on (0x2f900c, 0x2f9084).
- `m_primary_firemode`: only `SetPrimaryFireMode` and the constructor write it yet; `FirstTickSetup`, `CycleFireMode`, `SetCurItemEnum` do too in the target. `SetCurReticule` answers bool. The projectile
  index at +0x87c.

**Part 6** (`seal_tasks`, `seal_aifollow`)
- The commands `ai::` (0x313570) must stand in the target's order before SOCOM 2's scripts can run: CREATE 0x202, DRAIN 0x204, GROUP 0x209, TURRET 0x220 are new; ACTION, DOOR, SPECIAL are
  gone; `ai::LOOKAT` has an End (`CTLookAt::End`). The general commands `NVG_NOISE` (0x52) and `EXECUTE_ACTION` (0x55, 0x22c950) are still missing (zFTS).
- `CAiSFollow::OnSignal`: signal 7 calls the path template interim. `SetFollowMaster` (0x3308f0): counts the followers (+0x540), refuses a dead master and oneself. All members marked part 6.
- The task ACTION sets `m_action` without `CAiSAction::SetAction` (0x324a10), so without the reservation. `CTMap::Tick` (0x30c2b0) changes the bits of a line too.
- `CTComm::Tick`: the messages. `CTComm::Parse` knows SOCOM 2's names of orders only: a text script with an old one (CMD_AWARE, CMD_GOTONODE) gives order 0, silently.

**Part 7** (`seal_ai`)
- `SetStanceDelayed(-1.0)` draws 0.25 + 0.95 x a random share; ours 0.15 + 0.6. `PlayAiSound(sound, chance, flag)` (slot +0x24) answers bool, takes a chance and the
  radius of `GetEventRadius`; the orders call it with (-1, 1.0) there, ours keeps SOCOM 1's two arguments.
- `CSealCtrlAi`'s constructor (0x2b1210): the values it sets itself (`SetViewRange` 1000 and the rest). Ours keeps `m_reaction.m_none` = 1 after `SEAL_AI_PARAMS` has cleared it; the target leaves 0.
- `AI_FIREPARAMS::reset` (0x29fe60) also sets `m_targetDist` 0 and `m_accuracy` 1.0; ours leaves them unset (the test found it).
- `CAiSHostage` phases with part 8; `STATE_RESTRAINED` and `STATE_CORPSE` are interim names of 7 and 24.
- `PathFollowTick` (0x2a7100): no slowing down at turns; the ladder is skipped only when the next point has the same action (0x2a7480). It and `SetRoute` end with `SetPathSegment`
  (0x2aa3c0) and `PopPoint`; `SetRoute` uses `CopyFrom` (0x2a2970). The free `FindTraversableNeighbor` (0x1c7b90) goes through `CAiMaps`.
- `FindDeployLoc` walks with a step of 0.2 cells, ours 2 units. `CAiStuck::UpdateCell` (0x299de0): a fourth argument, level 2.
- `ChooseLookDir` (0x29b080): 3, 5 or 8 directions by its flags, each count with its two neighbours. `LookAroundTick` over both halves (`AI_LOOKAROUND::GetCount`).
- `CAiSBreach::Tick`, `PostSoundEvent`: `GetEventRadius`.

**Part 8** (states, groups, responses, events, scans, lines, turret, moves)
- `GetStateMask` (`UpdateStackFlags` 0x32b4d0, jump table 0x525030) is still the release's. States 0, 1, 2, 8 to 13 and 17 are equal, 7 is another state (0x188d0040), all others have bit 24 (PLAN) in
  the target; more than that: 4 0x19044bc6, 6 0x19874a8e, 16 0x1ffe48c6, 19 0x31040800, 22 0x390449c2, 23 0x190f4bc0, 25 0x391c4942. Together with `RestrainBuddy` (part 2). The
  function also sets the stack flag 0x10 for a leash (0x32b610). (`stage4-zSeal-1/checker/tree/build/apache-proto/stage4-zSeal-1/emu/masks.py` prints all 30.)
- OVERWATCH in `OnCommand` (`seal_command.cpp`) does everything but `PushPlan(&loc, 5, -1, -1)` (0x325040): a plan goes on the hold state's own stack, which nothing runs yet, and
  `CAiState::Create` makes a corpse for its number. Needed: `CAiSPlan` with `AppendLoc` (0x3260a0), `Dist` (0x325e04), `AbortPathPlan` (0x3261ec), `SetPlanner` (0x325f00); the
  nested stacks' tick; `CAiState::Signal` (0x32b010). Then the call goes in where the comment stands.
- `CAiSHostage::Tick`: phase 2 stands and holds, phase 3 is the restrained one; no going back to RESTRAINED. Its sounds 69 and 68 (0x3352a8, 0x3352f0). `CAiSRestrained` goes with it.
- `HandleEvent` (0x32d430): `ComputeLineVisibility(here, &event->m_pos, 15.0f, false)`. The events of the orders to surrender and to get down. The event handle has 4 bytes;
  `CAiEventHandle::m_state`, `m_data` and `CAiEventQ`'s requests are interim, `m_event_time` too.
- `STATE_SHOTAT` calls an `AddNoise` that the target has for one other caller only. `CAiSPathRecover::OnSignal` (0x337930): search depth 10, ours 5.
- `CAiSHold::Tick` (0x33951c), `CAiHidePlanner::is_goal` (0x32c5fc): lines with heights. `CAiSGrenade` (0x29c74c), `CAiSPickup` (0x329568) compare `GetId()`; `CAiSPickup::m_take` is interim.
- `m_scan_angle` is one number in SOCOM 2 (the header has a range still), with `SetDefaultLookParams`' (0x334970) second bool. `CAiGroup` and its enumerations are declared, all but `AddAnim` (0x33eee0; the comment in the class says why).
- The mode 8 (`AIM_UNKNOWN`) of an empty stack; `AIL_GROUP`, `AIL_VEHICLE`, `CAiSUseVehicle`.

**Part 9** (`seal_unit`, `seal_control`, `seal_sensors`, `ai_target`)
- `CSealUnit::IssueCommand` (0x31e080) and `AllowCommand` with an `FT_TARGET`. Then `OrderTarget`, `SealAllows`, `OrderSeal`, `IsMoveOrder` (`seal_unit.cpp`) go, and with them the
  interim orders `CMD_BREACHBANGCLEAR` to `CMD_MP_SOP7`. `OrderSeal` is used by zFTS too.
- `CreateSinglePlayerUnits` (0x321290) also makes unit 18, the escortees with team bit 0x40000; ours does not, and `OnCommand`'s HOLDPOS calls `GetUnitByTeam(18)->SealJoinUnit` for such a one.
- `SetFormation` (0x3202c0); `CanDeployAtAction` (0x320e20) beyond its first tests; `m_hold_up`, `m_leader_target`; `ActionAvailable`'s bits 18 to 21; `PlayCommandMsg`; `VoiceHandSignal` by commands.
- `PlayUnitResponse` (0x31fc90) answers bool, takes a chance, picks a random member; `PlayHudResponse` (0x31fc20).
- `CanUseTurret` (0x2e2880), `AimAt` (0x340608), `HasValidTarget` (0x304cdc): until then nobody can man a turret, `m_mounted` is never set. `UpdateLocalSeal`'s second argument: from zFTS.
- `CSealCtrl::ComputeVisibility` (0x33cc40): smoke and fog do not count; the one between two cells is gone; the characters' own by `CAiVisibility` (0x33c660), concealment once a
  frame. `GetFogVisibility`'s body stands in `seal_sensors.cpp` as a helper. `m_vismap`, `m_vissens` go. `SensorPreTick` (0x3015a0, 0x302600) and `SensorTick` (0x300e10) write the rate `m_aware`.
- `CAiTarget` (0x33bda0, constructor 0x33c5a0): the aim error is an offset of up to 15 sideways and 9 to 18 down, and straight with the probability `accuracy`; `m_time_set`;
  `m_reset_aim` and `m_targeted` are interim. `AddNoise` at the target.
- `TickAimPitch` (0x2cfbc0) sets throttle 3 (0x2cfe3c, 0x2cfedc). The controller's interim members; the slot `PerformCollisionActions` is gone.

**Others, because of part 1**
- zFTS: `CNodeAction::Open` (0x22d510) reads the action's teams and once-only bit (`m_team_mask`, `m_once` keep the constructor's values until then). `AiOrdersPacketHandler` (0x2332b0) takes a target
  byte. `CZNetGame::m_allow_respawn`: 0x2201f0 sets it by the major state; until then it is false, so nobody comes back by the button. The spectator (`IsSpectator`).
- Apps/FTS: `orders.cpp` takes SOCOM 1's names of orders by `orders_command_id`.
- zNetwork: `m_new_stats`, `m_full_update_time` (`fts_net_seal.cpp`).

# Part 1: layouts, declarations, shared numbers, and nine files

Map rows of the nine files: 61 deviating functions, 40 new, 14 removed, 12 exact, and their data. Every deviating and new authored function was read in the instructions of
`s2_proto.elf`. Ghidra read-only.

## What SOCOM 2 changed

**Classes.** `CZSealBody` ends at +0x1454, `CSealCtrlAi` at +0x6d4. What each member is, and who reads and writes it, stands in `zseal.h`. The larger changes:
- `CSealCtrlAi` has a second base, `SEAL_AI_PARAMS` (+0x250), with a constructor of its own (0x33da50). `CAiStateStack` holds the clock and the flags of the states.
- The six damage regions, the five weapon slots and the obj-anims are arrays. The pose stack (`CSealAnim`) is one block of poses, `bodyPartMax` a frame.
- The hand signals' anim types are six `CHandSignal`. `CAiGroup`, `CAiSHostage`, `CAiSUseVehicle`, `CAiSPlan`, `CAiSUnknown` are new states or classes; `CAiSRestrained` and the corpse are gone.

**Numbers.**
- `FT_COMMAND`: the orders to 29 in another order; 36 to 70 are the messages of a network game (`GetMPMessageId`, `GetMPMessageName`). One breach order; PULLOUT, OVERWATCH, SUPPORT, SLEEP are new.
- `FT_TARGET`, new: an order carries one byte for what it is for (an item, a place, a way to breach, "the unit's data") in place of a pointer.
- Body parts: "skel_root" 0, the four weapons 28 to 31, "rifle_out" 32 (`InitBodyIds`); other names count from 1 and stop below the weapons with -1; gear counts from 33 (`AddBodyId`).
- Hand signals count from 1. A zoom state 2 is new, those behind it move up. The looks 4 and 10 are new. `DAMAGE_LOCATION`: left arm 2, body 3, right leg 4, left leg 5.
- The states 7 (use a vehicle) and 24 (plan) have new meanings. An AI has two valves, alive and aware.

**Orders** (`seal_command.cpp`). Whether an order is allowed is asked by functions of their own (`AllowCommandInRange`, `...FOLLOW`, `...HOLDPOS`, `...GETDOWN`, `CanPullOut`, `AllowActionCommand`).
An escortee obeys only one of his team who has him under the reticule, less than 20 cells away. For a hostage of the other kind (team bit 0x40000) and for actions it is 30 cells. OVERWATCH walks two lines over the AI map to a place with a free view.
A hostage told to hold or get down goes into the hostage state. A seal who follows keeps master, place and formation in the state. AWARE, LASETARGET and REGROUP do nothing for a seal any more.

**Coming back.** `DoRespawn` draws one of the entry's respawn places; the distance and the sight of the player do not count. In a network game a player comes back by a button, 5 s after his death.
`ReCreate` keeps the fire mode and the AI net state, and a player's new body fades in.

**Animations** (`seal_cfg.cpp`). The functions that turn one anim into another take and give anim types. The records come from the anim set, in the body's variant. Every body is set up the same way.

**Wait and hold** (`CWaitHold`). A range is a minimum and a maximum; a wait is drawn, and the hold after it.

## Which data it can load

The hand signals' names, the body parts and the respawn places are SOCOM 2's. SOCOM 1's archives do not load in this tree anyway (`stage4-zAnim.md`). With SOCOM 1's `motion.rdr` "Wave", "Shrug" and "Radio" would be
passed over; SOCOM 1's roster has no `respawn_setup`; its scripts' orders with SOCOM 1's names (`CMD_GOTONODE`, `CMD_BOMB` and so on) are only known to `orders.cpp`. SOCOM 1's "multiplayer" message names have no number.

## Guesses

- The names marked `guess` in `zseal.h`, `zai.h`, `fts_action.h`: members and enumerators that neither the prototype nor the approved list names, each with what reads and writes it.
- `seal_command.cpp`: `WALK_LINE_RESULT`, `g_bAlwaysInReach`, `g_bSatchelAnywhere`, the statics' names, the helpers `CellsApart`, `InReach`, `GetDeployItem`, `TopState`.
- `seal_cfg.cpp`: the names of the six fixed numbers and of the second counter. `seal_handsig.cpp`: the name table.
- `OnTerrTeam` (0x239ee0) looks at the body's own team bit; the target compares the player's team or that of the seal's persona.
- `InitBodyIds` and `SealRegisterCommands` are called in `CMission::Init` at the target's places; what zFTS still lacks around them was not compared.

## Quirks of the target kept in the source

- OVERWATCH changes the side of its second line in a static, so for all seals and for good.
- `GetCommandData` copies four bytes; DEPLOY gives it one byte to fill (0xff(sp)). Ours gives a word and takes the low byte.
- The end of the order FOLLOW still asks whether the order was REGROUP, which has no case any more.
- ESCORT tests neither the source nor the reticule's seal's place for NULL; `IssueCommand` does not test the control, FOLLOW's and ACTION's state are used untested.
- `CZSealBody::Create` counts the character's nodes into a text that nothing prints.
- `MixAnims` leaves the type -1 at the ends of the range.
- `AI_LOOKAROUND`'s constructor sets the depths to 15 and clears them right after.
- Two switches of `seal_command.cpp` and the escort's are never set.

Where the port differs: a seal without a state on top (`TopState`) gives NULL as in the target; the calls through NULL named above are commented, not guarded.

## Where the source stands apart from the map

- `SEAL_AI_PARAMS`' constructor is the only code of `seal_aiparams.cpp` (new file). `MultiplayerMsgStrings`, the header's string table, has a copy in each unit, as in the target.
- `MenuStateIs` (0x28f120 (release)) is gone; its release mark is a plain comment with the same text.
- The marks of the callees that part 1 needed stand in the files of their owners: `SetFade` (0x295fb0), `RebindAnimVariant` (0x2ba6e0), `AnimRefresh` (0x2b4e60), `GetSealItem` (0x2f0f70), `SetPrimaryFireMode`,
  `GetPrimaryFireMode` (0x2fbcb0, 0x2fbcc0), `SetupExplosionDamage` (0x2fe960), `IsNetworkGame` (0x2b2140), `StanceIs` (0x2a3090), `DeployItem` (0x2a4b80), `PushHostageState` (0x298a60),
  `SetMaster`, `SetFormation` (0x330980, 0x3309c0), `SetCaptor` (0x3353a0), `CAiSAction::SetAction` (0x324a10), `HasSequence` (0x3287a0), `CAiStateStack::Signal`, `Top` (0x32b480, 0x32c2e0), `SendRemoteMsg` (0x31d1a0),
  `IsSameUnit` (0x323d50), `GetFormationOffset` (0x3205e0), the unit's command data (0x31bc50, 0x31bcc0, 0x323be0), `CNodeAction::IsAvailable`, `Reserve`, `Unreserve` (0x22ce60 to 0x22cfa0), `OnTerrTeam` (0x239ee0), `IsCurrentBlend` (0x2b4ea0; inline in the release).

## Touched outside part 1

Behaviour as before unless said; no marks but those above.
- `seal_unit.cpp`: the units take SOCOM 1's orders with their pointers and turn them into SOCOM 2's for each seal (`OrderSeal`). Changed behaviour of the orders, as the seals follow SOCOM 2's now: AWARE and LASETARGET do
  nothing (LASETARGET can still be allowed and confirmed); CLEARAREA is not offered in the menu any more, REGROUP only while a member does not follow; REGROUP is a FOLLOW that a follower confirms too, without its own offset; HOLDPOS has no buffer; CLEARAREA goes to the cross hairs, not to the place in the data; an order out of reach is refused.
- `seal_aistate.cpp`, `seal_ai.cpp`, `seal_aifollow.cpp`: the option bits of `CAiSGoto`, the captor of `CAiSHostage`, `CAiSAction` gives its action back on signals 1 and 3, the state stack's clock and flags.
- `seal_airesponse.cpp`, `seal_aiscan.cpp`, `seal_aievent.cpp`, `seal_tasks.cpp`, `seal_sensors.cpp`, `seal_control.cpp`, `ai_target.cpp`, `seal.cpp`, `seal_weapon.cpp`, `seal_env.cpp`, `seal_kit.cpp`, `seal_body.cpp`: the names and places of members and numbers.
- `zEntity/zentity.h` (`DAMAGE_LOCATION`), `zVehicle/veh_vehicle.cpp` (a plain number of it), `zAnim/zanim.h` (the pose stack), `zInput` (the remote controller's order functions and `GetRemoteAiState`), `zNetwork/znet.h`.
- zFTS: `fts_mission.cpp` (the calls named above; `GetClosestAction`), `fts_action` (three members, `GetClosestAction` gives the action and its distance), `fts_net_seal.cpp` (the health arrays), `fts_remote.cpp` (`OrderSeal`).
- Apps/FTS: `orders.cpp` (the numbers; the old names), `hud_newhudmap.cpp` (the zoom states by name).

## Checks

- `srcmarks.py --lane apache-proto --check gamez/zSeal`: the module has no row yet. With one put in for the run, no row of the nine files is without its mark, and the only lines about them say that
  a removed function's name is still used: `GetAnimByType`, `BodyWepPart` (interim helpers) and `SetHoldFire`, `AiStateIs`, `FindAiState` (parts 7 and 8 have not worked their rows).
- `srcmarks.py --all`, both lanes: exit 0. `literals.py`: 0 off. `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.
- Every unit of `src/` compiles: 261, no failure. No function that one of them calls is without a body in `src/` or `port/compat/`, and none has two.
- `laychk.py`: 760 members of `zseal.h` and `zai.h` against the compiler's layout; 20 distances differ and are explained by padding, by GCC's reuse of a base's tail, by the port's larger lists, or by an interim member.
- The 40 test hooks against this tree and the start commit's, with and without the trace: three no longer compile and are for the coordinator. `actions/hook_actions.cpp` line 586: `m_fwdhit` is the hit itself now
  (none while its `m_node` is NULL). `pickups/hook_pickstance.cpp` line 402 and `teamhud/hook_th.cpp` line 250: `m_loc_health` and `m_loc_healthMax`, `[(int)DAMAGE_LOCATION::BODY]`. `spawn/hook_spawn.cpp` did not compile before either.
- An emulated R5900 (untracked), the target's instructions against our compiled source:
  - `t0`: all name functions of `seal_command.cpp` and `GetCommandItem`, `GetFirstCommand`, `GetLastCommand`, `HasCommands` for every argument, `GetFormationOffset`, `CWaitHold::Set`: 4264 cases, no difference.
  - `t1`: the ten functions that decide and carry out an order, on random scenes (teams, units, distances at and about the limits of 20 and 30 cells, states, actions, targets): more than 11000 cases, no difference
    in the answer, the calls or the state.
  - `t2`: 18 of the callees named above, 300 scenes each: no difference.
  - `t3`: `SEAL_AI_PARAMS`' constructor over a filled block: every member the same but what parts 7 and 9 owe (above) and unused bytes.
  - The tests found three faults of ours, corrected: a REGROUP was still a FOLLOW; an escortee of unit 17, or in a network game one of another unit, could be told to hold; `m_lookaround`'s depths.
  - Controls: each of about 2000 instructions of the target that decides something or carries a number was altered, one at a time, with the same scenes. Not noticed, and why: addresses of stood-in objects and arguments the
    stand-ins do not compare (`AiMaps`, the callback of `WalkLine`, buffers on the stack, the second argument of `SetAiState`, `PlayAiSound`'s new ones); moves of a value the register holds already; stores that the next
    store repeats; bits set twice; bit 0 of a state's byte +0x4a; loads of a switch that is 0
    like its neighbour; OVERWATCH's `PushPlan`, which ours leaves out; "of one team" for no source, which every caller has refused before.
  - Never run: LASETARGET's search of the anims (32 instructions of `AllowCommand`), and the branches after a NULL that cannot be.
- Stand-ins on both sides, so not tested: `CNodeAction::GetClosestAction`, `CAiMaps` (`GetLocation`, `GetCellCenter`, `WalkLine`, `GetActionById`, `GetRegion`, `FindTraversableNeighbor`), `CanPushAiState`, `PushAiState`, `SetAiState`,
  `ClearAiState`, `PopToAiState`, `SetStanceDelayed`, `PlayAiSound`, `PlayRemoteMsg`, `SendMessageMessage`, `FindDeployLoc`, `SetFollowMaster`, `GetStance`, `SequenceExists`, `CAiState::Signal`, the unit's joining functions,
  `CanDeployAtAction`, `memset`, `rand`, the allocators. In `t1` the callees of `t2` as well.
- Only read, not run: `seal_cfg.cpp`, `seal_create.cpp`, `seal_ctrl.cpp`, `seal_ik.cpp`, `seal_handsig.cpp`, `seal_squirm.cpp` but `CWaitHold::Set`; `SetFade`, `RebindAnimVariant`, `AnimRefresh`, the kit's callees, `OnTerrTeam`; the
  conversion of the units' orders; all forced edits.

Tools for the later parts, untracked, in `build/apache-proto/stage4-zSeal-1/`: `scan.py build s2|s1|p` runs every function abstractly and lists, for each class and offset, width, sign, reads, writes and functions (`show.py`,
`table.py CLASS`, `ctx.py CLASS OFF`, `bits.py`, `align.py` read its result); `ca.py ADDR` a compact listing with the callees' names; `laychk.py` the header's offsets against the compiler; `owed.py`, `rows.py`, `newfns.py` what a file still
lacks; `emu/` the tests (`b.sh` builds our side, `h.py` both sides and the stand-ins, `mut.py` the controls).

## Open points

- Not run in PCSX2.
- `LASETARGET` still asks for item 11 in `AllowCommand`, as the target does; what item 11 is in SOCOM 2 was not looked up.
