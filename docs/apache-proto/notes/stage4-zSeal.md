# Stage 4: gamez/zSeal (SOCOM 2 prototype)

The module is worked in nine parts. This note has first the list of what each part owes, then a section for each part that is done.
Addresses are SOCOM 2's unless tagged.

| Part | Files | State |
| --- | --- | --- |
| 1 | `zseal.h` (layouts, declarations, numbers); `seal_cfg`, `seal_create`, `seal_ctrl`, `seal_command`, `seal_ik`, `seal_ex`, `seal_handsig`, `seal_squirm`, `seal_aiparams` | written 2026-12-23 |
| 2 | `seal_body`, `seal_anim`, `seal_dyn` | written and checked 2026-12-23 |
| 3 | `seal`, `seal_weapon` | written and checked 2026-12-24 |
| 4 | `seal_env` | written and checked 2026-12-23 |
| 5 | `seal_kit` | written and checked 2026-12-23 |
| 6 | `seal_tasks`, `seal_aifollow` | written and checked 2026-12-23 |
| 7 | `seal_ai` | written and checked 2026-12-24 |
| 8 | `seal_aistate`, `seal_aigroup`, `seal_airesponse`, `seal_aievent`, `seal_aiscan`, `seal_ailines`, `seal_aiturret`, `seal_aimoves` | written and checked 2026-12-24, with the turning round of the Ticks in the whole module |
| 9 | `seal_unit`, `seal_control`, `seal_sensors`, `ai_target` | written and checked 2026-12-24 |

All nine parts are merged since 2026-12-24.

Second agent (part 1, 2026-12-23): one fault, shown by running: a freed hostage who was told to hold a second time went on following (SOCOM 1's step back to the restrained state was
dropped, the new hostage state cannot be reached yet); corrected (interim, `OnCommand`; `t1` shows that one call
more, 400 cases without another difference). Fresh seeds of `t1` (1500), `t2` (1080), `t3`: 0 differ. Read against the instructions: 23
functions of `seal_cfg`, 15 of `seal_create`, 9 of `seal_ctrl`, 6 of `seal_squirm`, `TurnSetup`, both of `seal_handsig`, LASETARGET's search, the callees named below, about 60 members, the
forced edits. No unit was found that can wait for ever. Not compared: `CAiSBreach::Tick` with a breach's end, `SetFormation`, `seal_ex`. The lists below have the points found missing.

# What the later parts owe

From the notes of the other modules and from part 1. Every member, slot, enumerator and helper marked `interim` in `zseal.h` and `zai.h` names
its part; whoever writes the part takes them out. A member that SOCOM 2 has is at its place in the header with a comment `/* +0x... (s2) */`.

**All parts**
- `m_movespeedmod` is gone (parts 4 and 9): damage and load do not slow a seal in SOCOM 2. (`m_encumbmod`, `m_damagemod`, `m_retmods` went with part 4.)
- Hold fire is a bit of the AI (`m_hold_fire`); the valves "<node>_valve_holdfire" and "..._shotat" are gone, and a script of SOCOM 1 that sets one by name changes nothing.
- `PlayRemoteMsg(seal, message)` is still called straight by zFTS's message handler; the target calls `SendRemoteMsg` (0x31d1a0), which is written.

**Part 2** (`seal_body`, `seal_anim`, `seal_dyn`): done but for these points, which wait for others (more under "Part 2", "Interim").
- `ReadMotionRdr` (zAnim) still calls `AddBlendable`, which repeats what `Load` did.
- `m_lateral`, `m_blend_overlay` and `m_use_vel_y` are written into the shared records and stay for the session, as in the target.
- `MixAnims` gives an active anim no type at the ends of the range (the target's). Who reads `m_animType` must bear -1.

**Part 3** (`seal`, `seal_weapon`): done; what stands in it until others are done is listed in its section ("Interim").

**Part 4** (`seal_env`): done; what stands in it until others are done is listed in its section.

**Part 5** (`seal_kit`): done; what stands in it until others are done is listed in its section ("Interim").

**Part 6** (`seal_tasks`, `seal_aifollow`): done but for these points, which wait for others (more under "Part 6", "Interim").
- The general commands `NVG_NOISE` (0x52) and `EXECUTE_ACTION` (0x55, 0x22c950), and the numbers from 0x3b on: zFTS.
- `CTComm::Tick`: `CTComm::Parse` knows SOCOM 2's names of orders only: a text script with an old one gives no record now.

**Part 7** (`seal_ai`): done; what stands in it until others are done is listed in its section ("Interim, and who ends it") and below, under the part that ends it.

**Part 8** (states, groups, responses, events, scans, lines, turret, moves): done.

**Part 9** (`seal_unit`, `seal_control`, `seal_sensors`, `ai_target`): done but for these points, which wait for others (more under "Part 9", "Interim").
- `FindValidReticleGotoLoc` is gone in the target; its last caller is the orders menu (`orders.cpp`, Apps/FTS), which has the body as its own helper `reticle_goto_loc` until it is SOCOM 2's. The menu still offers SOCOM 1's orders `CMD_BREACHBANGCLEAR` to `CMD_MP_SOP7`: `orders_target` there turns them into
  SOCOM 2's; the enumerators in `zai.h` go with it.
- `ActionAvailable` sets bits 18 to 21 (C4, man and leave a turret, victory dance); the HUD's `CActionTxtrMachine` has 18 entries and shows none of them (Apps/FTS). The button does what the HUD has selected, so the HUD's tick selects these four without a picture (`hud_actionbitmap.cpp`, interim), at the
  places of the target's list (0x4dfa90): 19, 20, 11, 10, 12, 7, 16, 1, 2, 13, 18, 17, 3, 4, 5, 6, 8, 9, 14, 15, 21.
- Turrets: the player's button calls `UseTurret` and `DismountTurret` (0x2ceb30, 0x2cebc0). The network's answer (zFTS) is still to come.
- `UpdateLocalSeal`'s second argument, the bodies of `SetRadioChannel` (0x239a70) and `GetTauntString`: zFTS. `m_open_orders` is set by the action button; its reader (0x4f3e04) and the place that clears it (0x4f3f7c) are the orders menu's (Apps/FTS).

**Others, because of part 1**
- zFTS: `CNodeAction::Open` (0x22d510) reads the action's teams and once-only bit (`m_team_mask`, `m_once` keep the constructor's values until then). `AiOrdersPacketHandler` (0x2332b0) takes a target
  byte. `CZNetGame::m_allow_respawn`: 0x2201f0 sets it by the major state; until then it is false, so nobody comes back by the button. The spectator (`IsSpectator`).
- zFTS, from part 2: the message of a pushed anim is SOCOM 2's (8 bytes; 0x2305f0, 0x2334b0, 0x233440), written and read together; its marks, and `DMENetInitPacketHandler`, which SOCOM 2 does not have, are zFTS's.
- zFTS, from part 6: `CNodeAction::GetActionByName` (0x22d450); `seal_tasks.cpp` has a file-level stand-in (`actionByName`).
- zNode, from part 6: `CTMap::Tick` uses `GetAction(root, true)` for what `GetNodeEx` (0x2e4170) does.
- Apps/FTS: `orders.cpp` takes SOCOM 1's names of orders by `orders_command_id`.
- zFTS, from part 4: the messages for a climb (0x231b20 to 0x231b70, 0x231a30, 0x231a60). Until then `ImpactFront` calls `HandleClimbOK` straight, and nobody calls `HandleClimbAsk`.
- zNetwork: `m_new_stats`, `m_full_update_time` (`fts_net_seal.cpp`).
- zFTS, because of part 5: `CMission::Read` (0x2237f0) fills the four words of the night vision goggles (+0x17c to +0x188) that `SetCurItemByIndex` reads: whether the primary or the secondary weapon keeps the night vision on. Until then the world's night flag
  alone decides. `DecrZoomState` (0x289890), `IncrZoomState` (0x289a40) and `HandleNewZoom` (0x4b4f90) read them too.
- Apps/FTS, because of part 5: `CHUDBitmapReticule` maps SOCOM 2's reticule numbers 7 and 9 to SOCOM 1's pictures 6 and 8. `HudTick` (0x4d6ae8) is the only reader of the reload timer. `UpdateColor`: the distance is worked out in the
  scope too (0x4d6108 to 0x4d6328; only a blocked reticule skips it), and C4 is coloured by distance < 396 (0x4d6378); ours skips type 5 and asks `IsAlive` only.
- Apps/FTS and zFTS, because of part 3: the types of a compass mark from 8 on move by two (`Interim` of part 3); with them the numbers of the anchors ABLE and BRAVO in `InitAiBrain` (10 and 11, 0x2b09f0, 0x2b0a08; ours 8 and 9). zFTS: `RequestTurret` (0x23e540), `UpdateLocalTurret` (0x23e550), what `NetworkPlayerCreate` (0x289760) reads. Apps/FTS: `SetLensEffect(1)` (0x4b4a10), the own body in first person, the rest of `CMPExitState::Init` (0x4e3b00).
- Apps/FTS, from part 3's check: `CameraZoom::HandleNewZoom` calls `UpdateTurretScope` (0x288510, at 0x4b5130), which nobody calls in ours. The second loop of `CMPExitState::Init` (0x4e40f0) leaves the seals' statistics alone; ours resets them.
- Respawn by the button (0x2cdd70) wants the dead player's node at opacity 0 (0x2cdee4): `CSealCtrl::OnDeath` (0x2d2d80) fades him in 10 seconds. zFTS sets `m_allow_respawn`.
- From part 9's check. Apps/FTS: `CZHudMissionCams::PlayCamera` (0x4e8ce0) and `CleanupCamera` (0x4e9210) switch the player's controls off and on (`SetControlsEnabled`); ours leave them on during a mission's camera. zFTS: the packet of an order has
  8 bytes, commander and target 16 bits wide, the order at +4 (0x23340c, 0x233328); ours 5 bytes with 8 bits, the same at both ends (`fts_remote.cpp`).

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
- `LASETARGET` asks for item 11 in `AllowCommand`, as the target does: the laser designator, in SOCOM 2's data too.

# Part 2: the body's animations (`seal_body`, `seal_anim`, `seal_dyn`)

Second agent (part 2, 2026-12-23): one fault, shown by running: a body thrown by a blast sank into the ground in its fall, up to 8 below it on landing, and came up again. `SetVertical` had SOCOM 2's rule for the root's
height already, but not yet the return before it that a fall takes there (part 4). Falls, the ladder slide and the dive have the release's rule back until then; run again with the real root heights: the hips stay above the
ground (settled since: "The seam with part 2"). Compared by reading and with fresh seeds (about 30 functions): the states and throttles, the push rules, the pose stack, `seal_dyn` with 75 defaults, every access to `m_ladder_id` in the target, the message, the forced
edits. No state was found that cannot be left. Of twelve alterations that nothing had noticed, six are noticed with more scenes (0x2b7864, 0x2b4264, 0x2bfad8, 0x2bf9ec, 0x2bd008, 0x2bf7a8), and ours is right there.
Not compared: `OnActionButton` beyond a part, `BindAnimSet`'s pushes, the sequences of calls. The lists above have the points found missing.

Map rows of the three files: 120 deviating functions, 44 new, 4 exact, 9 removed, and their data. Every deviating and new authored function was read in the instructions of `s2_proto.elf`. Ghidra read-only.

## What SOCOM 2 changed

**Throttles.** The states (`InStateStand`, `...Crouch`, `...Prone`, `CheckAnim`, `SealAnim`) read the body's own three throttles, no arguments. Slope and water scale the throttles themselves (`ScaleThrottlesBySlope` 0x2ee1b0), not the
speed; `SplitThrottles` (0x2c0150) is only the length of the two and how they share. A sudden stop from a fast walk is taken at once and blended over 0.2 s; an AI's throttles are not smoothed at all.

**Pushing.** `CanPushBlend` (0x2c6560) is one question for all: nothing goes over a dying blend, a fall and its landing while stunned, or a slide. `PushBlend` tells by `m_limp` whether it pushed. Its fourth argument keeps
the network out of it: a jump, dive, ladder, fall, landing, dance, hit or death tells the others itself with one of 19 numbers (`SendPushBlend` 0x2c57d0), and `ReplayPushBlend` (0x2c4e40) does the same step there.
A remote body lands, falls and jumps only when it is sent.

**Falls.** A fall is an anim that holds its last frame until the ground ends it (`StartFall` 0x2baec0, `PushPostFallAnim` 0x2bd3f0). `KnockDown` (0x2bd5e0) fells a body; whatever it carries, holds, climbs or mans is let go. `FlingBody`
takes the throw that `FlingBodyDelayed` (0x2bbc30) kept. `LandWithDamage` (0x2bd1a0) is the damage of a landing. `DiveToProne` (0x2bb4d0) is new, and the prone cover from a blast.

**Weapons.** The launcher has an anim set, five swaps and two overlays of its own (8 and 10, played backwards); it only crouches. The record comes from the anim set in the body's variant (`PickVariant`), and the top blend draws anew when it is uncovered.
`Recoil` runs down by itself; the kick is added by `AddRecoil` (0x2ba510), and on a turret it goes to the turret. `AlignToTurret` (0x2c2a60) holds a mounted seal at the barrel.

**The pose stack.** `CSealAnim` holds the depth and the body itself. `AnimBlend` adds the positions up in the lowest frame, only for the parts that this one poses. `AnimOverlay` takes the weight as it is.

**Others.** The binoculars are a zoom, not anims. `ClimbLadder`, `ClimbLadderDown`, `SlideLadderDown` were cut into a question and a step. A captive set down holds its arms by the overlay GuardRestrainedArms.
`theCharacterDynamics`: `max_blink_rate` in degrees, the sines of the prone pitch limits, room for six cameras (five are read), the defaults of its two inner records in functions of their own.

## Corrected in part 1

- `m_ladder_id` (+0x105e) is one halfword, 65535 for none, as in SOCOM 1's release. Part 1 had cut it into a bit `m_on_ladder` and 15 bits. All readers and writers take the halfword (0x2985f0, 0x2bc5e4, 0x2bc7d4, 0x2d8218, 0x2d829c, 0x2dc798, 0x2dce30, 0x2ea2b8,
  0x2ea3e8, 0x2eaabc, 0x2eb320, 0x2ecaec), and the message of the climb carries it. The four uses in `seal.cpp` and `seal_env.cpp` are SOCOM 1's again.

## Which data it can load

The anims are SOCOM 2's: the types are asked for by name, and SOCOM 1's archives do not load in this tree anyway (`stage4-zAnim.md`). A type that the data does not have has no record; `PushBlend` then leaves the top as it is and says so in `m_limp`.
With SOCOM 1's weapon records (no "RecoilPct") the body is not kicked. With an anim whose drop value is 1.0 or more, as SOCOM 1's have, `PushDeathAnim` drops nothing.

## Interim

Every place says `interim` and names the part that ends it; the lists above have them by part.
- The turret (`DismountTurret`, four places). The fall, the ladder slide, `ApplyVerticalAnim`, the ladder's kinds of `ReplayPushBlend`, `Jump`'s tests, `GetRootPos` and `PostChangeWeapon`'s second argument are settled ("Part 4", "The seam with part 2").
- Kept for callers of other parts: `GetAnimByType`, `LoopTime`, `m_take_snapshot`, `GetTerrainMotionFactor()` (7). `FindValidReticleGotoLoc` and `DMENetInit` went when the parts were joined. The other helpers that part 1 named are gone.

## Guesses

- `bodyPartMax`; the names of the members and statics marked `guess` in the three files; `DropAllItemsCallback` (0x2dc910); the names of the bits that part 1 guessed stay.
- `PushLadderSlideAnim` is a helper for code that the target has inline twice.

## Quirks of the target kept in the source

- `AnimBlend` scans every frame from 0, not from the merged range. A blend stack that is empty is not tested in most places.
- `~CSealAnim` clears the 100 bytes of the stack's head but does not give them back.
- The messages of the kinds carry the type of a hang (0x22), which stands for nothing; the ladder's carry the ladder's number as the state, of which one byte arrives.
- `CrouchToPickupBuddy` writes the callback into `Crouch`'s answer without a test.
- `Tick` works out the throttles of the frame before the step that flag 0x8 skips.

Where the port differs: `RandomDeathAnim` tests the fallback lists for an entry; `HeadLooksProne` and `RestrainBuddy` guard the pointers that are commented there.

## Touched outside part 2

- `seal_env.cpp` (part 4), new and marked, because the body needs them: 0x2ee1b0, 0x2c0150, 0x2e16f0, 0x2e1900, 0x2e1790, 0x2e1630, 0x2db260, 0x2dc6d0, 0x2dc770, 0x2dc910, 0x2ec5f0. `seal.cpp` (3): `IsInLadderAnim` 0x292bf0. `seal_control.cpp` (9): `IsActionButtonDown` 0x2d0160.
- Without a mark: `ImpactFront` asks before it climbs; `HandleLanding` cuts to the base blend before it pushes the landing (`PushBlend` no longer does); the blast calls `FlingBodyDelayed` and `FlingBody`; `PickupItem`'s arguments of `Action`; `Tick` (3): `SealAnim`'s one argument, the
  cut before the ladder's exit; `OnActionButton` asks `CanSlideLadderDown`; `seal_kit.cpp`: `AddRecoil` for `m_recoilParam`; `seal_cfg.cpp`: the helpers gone, `BindAnimSet`'s pushes.
- `zGame/game_engine.cpp`: `CSealAnim` makes and clears its pointer itself. `zAnim/zanim.h`, `zBody/zbody.h` (friends), `zCharacter/zchar.h` (the two records' constructors).
- `zFTS/fts_remote.cpp`, `fts_network_dme.cpp`: the message of a pushed anim, 8 bytes, sender and receiver together; a spectator sends none. Both sides must be of this build.

## Checks

- `srcmarks.py --lane apache-proto --check gamez/zSeal`, with a row put in for the run: of the three files' rows only `GetRootPos`, `FindValidReticleGotoLoc`, `LowerBinoculars`, `RaiseBinoculars` and `DMENetInit`, removed but still used
  (interim, above). `srcmarks.py --all`, both lanes: exit 0. `literals.py`: 1097, 0 off. `strcmp.py` on the three files: no string of another text. `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.
- Every unit of `src/` compiles: 272, no failure. No function that one of them calls is without a body in `src/` or `port/compat/`, and none has two.
- `laychk.py`: 760 members, 21 distances to explain: part 1's 20 and `m_fwdlook` after `m_ladder_id`, which the port's compiler aligns.
- The 40 test hooks, with and without the trace: only `spawn/hook_spawn.cpp` does not compile, as before. Seventeen of them wrap `GetTerrainMotionFactor()`: they still link, but the player's movement does not ask it any more, so they do
  not steer him. For the coordinator.
- An emulated R5900 (untracked), the target's instructions against our compiled source; the whole body, its partner, blends, anims, parts, controllers, arguments, calls and answer compared as raw words.
  - Single calls, 157 functions of the map, two kinds of random scene (values at random; values that lead into the branches). After the last edit 80 seeds of each kind, before it 120 and 160: no difference but those below. Floats within
    5e-6 pass; most such differences are 1.2e-07, `ApplyAnimRotDelta`'s (up to 1.3e-05) came from a stand-in for `sceVu0OuterProduct` that computed in doubles on one side: with single words there, 200 seeds, 0 differ in any bit.
  - Sequences of up to 25 calls on one pair of bodies, with the code of `seal_body`, `seal_anim`, `seal_dyn`, `body.cpp` and `zanim_sequence.cpp` real on both sides (real pools and lists), the state compared after every step. After the last edit
    250 of each kind, 7665 steps: 48 of the 500 differ, all by lines marked interim. Proof: a copy of `seal_body.cpp` without two of them (`PopBlend`'s settling after a fall, `m_airborne` in the ladder slide), same seeds, 8041 steps:
    1 differs, `SetVertical` in a dive, the third. 3 more, not in the 48, the test ended at `SetVertical`'s altitude and counted apart. 319 of the 500 end early because both sides stop at a bad address that the random state holds.
  - `theCharacterDynamics.Load`: 60 random files, 100 questions each: the same questions in the same order, the same values and five cameras, but for the two prone limits that stay cosines (interim). The script's readers are stand-ins.
  - The differences that stay (before part 4; the interim ones are gone, see part 4's checks): `SetVertical`'s altitude in a dive, a fall and a ladder slide; `PopBlend` after a fall (the altitude, the skeleton's height, the ladder let go); `m_airborne` after the ladder slide; `m_altitude_queued`; `Jump`'s stand-in tests for
    `CanDoAction(11)` (all interim); the constructor and destructor of `CSealAnim`, static in the target, compared by hand; `RandomDeathAnim`'s guard.
  - Not compared, no counterpart: the instances of `vector` and of its iterators, `AnimSet::GetName`, the two static initialisers.
  - Faults of ours that the tests found, corrected: `CheckAnim` held the landing of a dead remote body, not of a living one (0x2bf7d0); `CrouchToPickupBuddy` did not know the type itself, only the set's base type; `ResetGear` left the action's parent link;
    `Stand_0` from prone; `m_desiredState` in `PushPostFallAnim`; `CanDiveToProne`'s velocity; `AnimOverlay`'s question about the position; five float literals below their word; the ladder's number (above).
  - Controls: 143 functions, 18343 instructions, altered one at a time with the seeds that reach them. 536 were noticed by nothing, 557 only by an exception. Not noticed, and why: the low bits of constants, less than the tolerance; the limit of 12 pops,
    which no stack reaches; -1 against -2 where only the sign is asked; the clearing of lists that are written before they are read (`AnimBlend`); `or` with a bit of 0, moves of a value the register holds; stores that repeat; addresses of zero vectors beside zeros;
    arguments that the stand-ins do not compare; tests of `m_control` for NULL, which no scene has; restores of saved registers.
  - Never reached in any single call or sequence: 334 of the 18343 instructions, so only read. Many are the ends of `ClearStack` after 12 pops, which is inline in most functions. Else: quadrants outside 0 to 3 (`UpdateQuadrant`), the clamps of `acosf`
    and an exact axis (`AlignToTurret`), the victim's half of `CanDoVictoryDance`, `CBody::PushBlend` answering NULL (0x2c6190), part of the crouched step turn (0x2c21a0), a pickup's end with the other one still in his (0x2bf950), `AnimOverlay` at 0x2b3dc8.
- Stand-ins on both sides, so not tested: the script's readers (`CZSIObject::GetPos`, `GetRot`, `GetVelRaw`, `Fast`), node virtuals, the controllers, `CanPushAiState`, `PushAiState`, `AnimSet::PickVariant`, `PickRandomAnimId`, `BaseAnim`, `AnimId`,
  `CZBodyAnim::TrueLoopTime`, `GetMaxVelocity`, `NetSendPushBlend`, `HeadLook` and the blink's helpers, `HomingStep`, `Slide`, the allocators, the C library's mathematics. Not compared: `RestrainBuddy`'s interim push and `DropAllItems`, the arguments of
  `PitchAnim`, `DismountTurret`, `ApplyVerticalAnim`, `SetCaptor`. `m_in_fall_anim` was cleared before `CheckAnim`, `SetVertical` and every step.
- Only read, not run: `FindValidReticleGotoLoc`, the vector code of `seal_dyn` beyond what `Load` calls, the forced edits in other files but those named above, the message of a pushed anim in zFTS.

## Open points

- Not run in PCSX2.
- The seventeen test hooks that wrapped `GetTerrainMotionFactor()` wrap `PostCheckDIDown` now, which `Tick` calls for every seal in every frame; the hook's work runs after it, at the place in the frame where it ran before. Compiled, not run.

# Part 3: a character's frame (`seal`, `seal_weapon`)

Second agent (part 3, 2026-12-24): no fault. One gap in the tests, closed: the sequences of whole frames below have a stand-in for `ComputeNextPosition` (0x290f30), because `Tick` calls it through the table of virtual functions; with the
real one in its place, 200 and 250 worlds (18509 calls), and 580 worlds with a respawn over the same memory filled with two patterns, no difference but rounding. Read whole beside the target and equal: the constructor and destructor,
the six tasks, `ComputeNextPosition`, `CollideSeals`, `ResolveCollision`, `OnDeath`, the turret's three, `SetFade`, the remote state, the statistics, the aim, all forced edits outside, the static initialisers. Not compared: what the stand-ins
replace; the 156 instructions that never ran, as a list. What it found for later parts stands in the lists above.

Map rows of the two files: 104 deviating functions, 41 new, 6 exact, 12 removed, and their data. Every deviating and new function was read in the instructions of `s2_proto.elf`. Ghidra read-only.

## The order of a frame

`CCoreState::Init` (0x4b19e0) makes the tasks, `auxUnload` (0x4b0f10) takes them out; ours has the same now.

| Task | Priority | What it does with a seal | Reads |
| --- | --- | --- | --- |
| `entity_pre_tick` | 1.0 | `PreTick` (0x295880) of each: the fade's step, `curChord` = 0, the three throttles, the detail flags | the controller |
| `entity_tick` | 4.6 | `Tick` (0x294a30) of each: the jump, the end of a dive, the ground (`PostCheckDIDown`), the anims, then `ComputeNextPosition` (0x290f30): `m_next_quat`, `m_next_velw`, `dpos`. In a network game it ends with `CollidePlayers` | the throttles |
| `body_collide_tick` | 4.65 | new: `CollideAll` (0x2924d0), single player only: two seals that would meet change each other's `m_next_velw` and `dpos` | every seal's `dpos` of this frame |
| `entity_preposttick` | 4.7 | `PrePostTick` (0x28ef00) of each: the wall chords of the move, into the batch | `dpos` after the collisions |
| `diTick` | 5.0 | the world answers the batch | the chords |
| `entity_post_tick` | 6.0 | `PostTick` (0x294210) of each: `PostComputeNextPosition` (0x28d6e0) takes the wall's part out of the move and moves the node, then the kit, the stun, the steps; after all of them `PostPostTick` (0x2940e0) of each: the altitude's batch, the carried body | the answers |

So the walls are looked for with the move that the collisions left. SOCOM 1 registered them inside `Tick`, before any other seal had moved.

## What SOCOM 2 changed

**Collisions.** Each seal is an upright cylinder (`GetCollideCylinder`) after this frame's move. `CollideSeals` finds the first one it meets; `ResolveCollision` parts them along the line between them by their weights (AI 1, others more), gives 0.7 of the speed back
and lets them slide past each other. Both have to have `m_check_player_collision`, and `CanBePushed` decides who moves. In a network game SOCOM 1's way stays: `CollidePlayers`, each against the others, with the sizes of seven new constants.
A climb off a ladder that meets a seal is turned back. A seal that turns on the spot keeps the planted foot in its place (`ApplyFootPlant`).

**Walls.** `PostComputeNextPosition` takes only the nearest hit of each chord and takes out of the move the part along its normal; SOCOM 1 pushed the body back out of the wall. A wall ahead stops the move, and the stance no longer rises there. `HandleWeaponIntersect` runs every frame.
An AI looks for walls only while bit 0 is set in a word of the program (0x5595fc) and in one of his controller (+0x270). The start-up code and `InitAiBrain` (0x2b06f0) set all bits and nothing clears them, so he always does.

**Tick.** The jump starts here, before the wall is looked at (0x294c08, 0x294c8c); the end of a dive (0x294ce0); no turn or strafe on a ladder or a slide; crouched, a step takes the launcher from the shoulder; mines near the seal go off (`CheckProximityExplosives`).
`HandleSliding` asks the polygon (`m_slidetype`) whether it is steep. A moving seal's noise comes from his speed and the ground's material alone.

**Turrets.** `UseTurret` asks for one (in a network game the network decides), `MountTurret` puts the turret's weapon in the hands as an item of its own and hands the controller over, `DismountTurret` gives the rounds back to the turret and the old item to the hands.
`OnDeath`, `KnockDown`, `FlingBody`, a stab, a restraint and a buddy pickup dismount. The turret's or the seal's thermal scope (`HasThermalScope`, item 195) gives a zoom step of its own (2).

**Death.** `OnDeath`: the grenade in the hand is thrown (`ThrowGrenadeOnDeath`), waiting voice lines go, the items fall in the next `PostMortemPreTick`, the compass marks go. A remote seal has a state (1 alive, 2 dying, 3 dead: `SetRemoteState`) and dies after 5 seconds if his body did not (`TickRemoteState`).

**Stats.** All counters have 16 bits, 17 are new. The score follows events (a kill 2, a rescue 3, a bomb placed or defused 2, a round won 5, survived 1, a stealth kill 2 or 4; a team mate, a suicide, a hostage 2 less), no longer the hits and shots.
`UpdateTeamScores` fills the net game's valves "seals_team_score" and "terrs_team_score".

**The body.** The five weapons' parts and gear are one table (`m_weapons`); the grenade has no part, the launcher has one at the upper spine; the constructor makes it, so `AimWeapon` has a direction for a launcher in the hand, which it lacked between the parts. The destructor deletes all five and clears every number of `bodyPartMax` and above (-1 too).

**Aim.** Up and down is the direction's height (was its z). Lying down, an aim beyond the pitch is refused and the one of the frame before kept; he no longer gets up for it. What is further than 30 can always be aimed at.

## Gone, and where the work went

- The empty `PostPreTick`: `PreTick` starts the chords over. `GetAnimByType`: `AnimSet::PickVariant`. `CanProneAim`: in line in `UpdateAimDir`. Six accessors of the action masks: in line, they are in `zseal.h`. `m_death_ticks`: `OnDeath` and `OnWeaponHit` start the death's anim. `m_take_snapshot`: nothing read it.
- `CMPExitState::Init` counted the rounds won and tied; now every winner and every survivor gets his points (`UpdateMvpScore`, `SecondMvp`), as at 0x4e3b00.

## Which data it can load

SOCOM 1's data still runs. SOCOM 2's is needed for: the heartbeat's three sounds and the night vision's, the ladder slide's; the two team valves (made by the menus; NULL until then, tested); `weapon_overrides` in `mission.rdr`; the hip node's name "skel_root" (SOCOM 1's characters have it too);
the launcher gear and the anim sets "launcher" and "turret"; the compass picture of the hostile mark; the thermal scope (item 195).

## Interim, and who ends it

- Part 7 and part 8: done (2026-12-24).
- zFTS: `CZTurretState::RequestTurret` (0x23e540) and `UpdateLocalTurret` (0x23e550): in a network game nobody gets a turret. `CMission::Read` (0x2237f0) and the four words of the night vision. `UnpackStats` (`fts_net_seal.cpp`) has SOCOM 1's packed stats.
  `NetworkPlayerCreate` takes the type's name and the team from where SOCOM 1 had them (the target: the net game's +0x124, the static 0x5593f4). `CMission::DecrementTeamValves` has no caller left. The numbers of a compass mark (below) come from zFTS as well.
- Apps/FTS: a compass mark has 36 types in SOCOM 2 (10 "ABLE", 11 "BRAVO", 9 hostile, letters from 12), ours 34. All types from 8 on move together, in the pictures, the maps' numbers and zFTS; so ours keeps 8 and 9 for the two, and the hostile mark is made with type 0 and switched off.
  `SetLensEffect(1)` (0x4b4a10) in `SetCurZoomState`; what hides the own body in first person there (ours still sets the node's opacity). The rest of `CMPExitState::Init`: the spectators, the round's bonuses (0x4e4db0).

## Guesses

- Names: the members and constants marked "guess" in the sources: `ai_wall_chords`, `push_limit`, the sizes of the cylinders and the noise's four, `CanBePushed`, `NightVisionOverride`, `PiggyBackTarget` and the other small static functions (in line in the target), the arguments of the stats functions.
- That item 195 is a thermal scope the seal carries, and what `m_unk_20`, `m_unk_34`, `m_unk_40` of the stats count.

## Quirks of the target kept in the source

- `CollideAll` stops a pass at the first pair it resolves, and makes two passes: at most two pairs a frame. A crouched seal's cylinder is as high as it is wide (7).
- `CalcAimGoal`, lying: the cosine of the goal is held against the sines of the limits; nearly every pitch passes there, `UpdateAimDir` refuses it afterwards.
- `CanThrow` says yes in every state but standing, crouched and prone. `RefreshTeamValves` at each death in single player too. A part numbered -1 is cleared and never freed.
- `PickupObject` answers the activation's address where it did something; its caller (0x329630) only asks for not 0.
- `GetRootPart` is called for nothing in `Tick`; the tip of the weapon's chord starts from what the tail holds when there is no aim point.

## Where the source stands apart from the map

- 0x5595fc (`ai_wall_chords`) is mapped to `seal.cpp`, which alone reads it, but `seal_ai.cpp`'s start-up code (0x54c898) gives it its value: it is that file's object. Not moved.
- 0x557fa8 (the longest push, 5) and 0x5595b0 (the ladder slide's sound) have no row in the data map.
- For the port only: the constructor clears the five detail flags and `m_slide_descent`, which the target leaves to the heap; a missing rifle or pistol part in `GetNodePos` and a missing part of the item in hand in `GetBackIntersectPoints` are tested.

## Changed in the layouts of the earlier parts

- `zseal.h`: out are `GetFollowState`, `m_death_ticks`, `m_take_snapshot`, `GetAnimByType`, `CanProneAim`, `m_grenade`. `CSealStats` has the target's functions and counters by name. `CollideAll(float, void *)`, `CollidePlayers(float)`, `UpdateTurretScope(float)`, `ResetPlayerView(CSealCtrl *)`, `SetRemoteState(u8)`,
  `AdvancePiggyBack(bool)`, `RetreatPiggyBack(bool)`, `IsStanceBlocked` with three sizes, static `GetSlopeOffset`; `UseTurret`, `MountTurret`, `HasThermalScope` take an entity; `CCompass::DeleteAnchor` is static and answers; the action masks' accessors are in line. The comment of the controller's +0x270.

## Touched outside part 3

No marks unless said; behaviour as before unless said.
- `seal_body.cpp`: `KnockDown`, `FlingBody`, `AlignToStabBuddy`, `StabBuddy` dismount; `seal_env.cpp`: `AlignForPickup` too, and `CheckDIFwd1` no longer jumps. `seal_cfg.cpp`: the helper `GetAnimByType` is gone, `SetupGear` no longer waits for the launcher's part. `seal_dyn.cpp`: the sines of the two pitch limits.
- `seal_kit.cpp`: a throw asks `CanThrow` (0x2f6e0c). `seal_ai.cpp`, `InitAiBrain`: the word +0x270.
- `st_core.cpp`: the task. `st_mpexit.cpp`: the round's points and the new counters' sums. `fts_mission.cpp`: the net game's three valves (0x2209c4) and their start value (0x220c40). `fts_net_bomb.cpp`: `Plant`, `Defuse`, `Bomb` (0x238bbc, 0x238c10). `znet.h`: the three valves.
- `hud.h`: `CCompassAnchor::AddColor` is in line. `hud_actionbitmap.cpp`, `seal_control.cpp`: the masks are cleared by themselves; the setters no longer do it.

## Checks

- `srcmarks.py --lane apache-proto --check gamez/zSeal`, with a row put in for the run: nothing of the rows of these two files. `srcmarks.py --all`, both lanes: exit 0. `literals.py`: 1119, 0 off. `strcmp.py`: each text that SOCOM 2 changed in these functions is followed. `audit docblocks`,
  `audit source-trace`, `guard provider`, `audit docs --strict`: ok.
- `sweep.sh` on the directories that include a changed header: `gamez/zSeal`, `zFTS`, `zNetwork`, `zAI`, `zAnim`, `zCamera`, `zCharacter`, `zEntity`, `zGame`, `zInput`, `zLobby`, `zNode`, `zSound`, `zSystem`, `zVehicle`, `zWeapon`, `Apps`; after the merge of parts 5 and 6: no failure; `gamez/zSeal` 29 units. The test hooks, with and without trace: 40 of 41 compile; `hook_spawn.cpp` fails at members of `CDynTexList` that are private since an earlier part, not by this one. The functions they wrap are still called from another file than their own.
- An emulated R5900 (untracked), the target's instructions against our compiled source: the whole body, the objects around it, the statics, the arguments, the calls with their arguments and the answer compared as raw words; floats within 5e-6 pass (the largest difference taken as equal: 1e-6).
  - Single calls: the 137 functions that have code of ours, 150 to 1500 random scenes each, a directed search for the branches not yet taken, and for the 25 that random scenes passed too seldom (turrets, the ways of a frame, the aim, the ghosts) scenes set up for them, until nearly every instruction had run in eight scenes that end; every function without a difference but for these: the interim points (the compass types, the pickups by id, the own body's opacity where he has no node),
    the port's test for a missing turret (`IncrZoomState`), the order of the writes before `exit` when a character lacks a part (constructor), the bits of a number that is none on both sides (`ComputeNextPosition`), chords past the end of the array (`PostComputeNextPosition`).
  - Never reached: 156 of the 15776 instructions: ways that the function itself has shut before (the opacity it has just set, a second question whether he lives, in `PostTick` the remote controller's state where there is no controller, in `CalcAimGoal` a state it has
    refused above), the compiler's second half of a conversion from an unsigned number, tests of one thing twice.
  - Sequences of whole frames (`PreTick`, `Tick`, `CollideAll`, `PrePostTick`, `PostTick`, `PostPostTick`, each side on its own state): 1050 worlds of 8 to 14 frames, about 63,000 calls; between the frames he walks, stands, crouches, lies down, jumps, falls, lands, is on a ladder and off it, on a turret and off it, is hurt, dies, lives again,
    is remote, stunned, in smoke. No difference but the hostile mark's type and a carrier without a node (both sides end at the bad address, one call apart). About half the worlds end early at a bad address on both sides.
  - Constructor and destructor on memory filled with two kinds of garbage: no bit that only one side sets, but those cleared for the port. The destructor (300 scenes): the same calls up to the members' own destructors, and the same blocks freed, each once.
    Neither side gives a value to: `m_limp`, `m_item_before`, `m_mounted_item`, `m_action_command`, the four times of the weapon's sequence, `chordStart`, `next_posw`, `m_crouch_thr_*`, `m_crouch_wt_*`, `m_twist_back`, `m_local_drot`, `m_deathType`, `m_time_of_death`, `m_ClientIndex`, `m_stunned`,
    `m_left_game`, `m_joined_unit`, `m_doPostTick`, `m_doCZSealBodyPostTick`, `m_aimpt_attainable`, `m_firept_attainable`, `m_inside`, `m_footL_planted`, `m_footR_planted`, `m_unk_105d_3`, `m_death_pending`, `m_fwdlook`, the places in `m_fwdhit` and `m_wephit`, `m_climb_request`'s ladder and direction, `m_jumpImpulse`,
    `m_aim_point`, `m_reticle_pt`, `m_fixed_foot`, `m_fade_goal`, `m_fade_rate`, `m_last_reticule`, the last altitude's place and time, `m_last_valid_maploc`, `m_last_valid_CPnt`, `m_default_animset`, `m_CurrentBlendAnimType`, `m_cachedReticuleSeal`, `m_useCachedReticuleSeal`, `m_QueryCharacterAltitude`, the three numbers of the remote shots,
    `m_my`, `m_numDeathAnimsPlayed`, `m_slide_descent`. All but the last are written before they are read (`seal_create`, `PreTick`, `PrePostTick`) or do no harm; `m_slide_descent` is cleared for the port.
  - The functions of other files that this part touched, `KnockDown`, `FlingBody`, `StabBuddy`, `AlignToStabBuddy`, `AlignForPickup`, `CheckDIFwd1` and the fire function 0x2f6830 with its `CanThrow`: 120 to 200 scenes each, 0 differ.
  - Controls: single instructions of the target altered, the same scenes run again (an exception does not count as noticed). First look, all functions but the destructor: 10603 alterations, 8043 noticed, 1160 end in an exception. Second look, 1717 alterations of the instructions left open, with 200 scenes and a
    search: 452 noticed, 84 end in an exception, 1181 without effect. The destructor, with a tool of its own: 368, 138 noticed, 40 in an exception. What stays without effect: the low half of a constant (below the tolerance), a zero stored over a zero or read from another place, a value stored and written again before the
    end, a register saved or a value copied that is not used, a question asked twice, a tolerance test of three lengths where one of them decides, stores into the object that goes away, statics and members of the camera that the harness does not compare (the heartbeat's sounds 0x5bccf0 to 0x5bccf8, the camera's +0x480
    and +0x484, `root_up` 0x5be1c0). The functions with many of them (`PostComputeNextPosition`, `HandleWeaponIntersect`, `CollideSeals`, `CollidePlayers`, `ResolveCollision`, `ComputeNextPosition`, `TestTraverse`, `IsStanceBlocked`, `GetBackIntersectPoints`, `PostPostTick`, `SetWeaponState`, the compass
    functions, the destructor) were read once more side by side with the target: they agree.
- One fault of this part's first version, found by the sequences: `PrePostTick` asked for one of the two words of an AI's wall chords, not both, and nothing had set the second one (`InitAiBrain`, 0x2b06f0): no AI would have looked for a wall.
- Stand-ins on both sides, so not tested: the altitude queue's intersections (`CWorld`, `DiIntersect`), the sounds, the kit, the controller, the anims' own functions, the camera, the valves' callbacks, the AI map, and in the sequences `ComputeNextPosition` (see the second agent's line); `CZTurretState`'s two and `SetLensEffect` are asked by the target alone and left out of the comparison.
- Only read: the static initialisers (0x54bf00, 0x54d830), the instances of the library's templates, `st_core.cpp`, `st_mpexit.cpp`, `fts_mission.cpp`, `fts_net_bomb.cpp`.

## Open points

- Not run in PCSX2. No turret, no network game and no dive was played.

# Part 4: a character's movement in the world (`seal_env`)

Second agent (part 4, 2026-12-23): one fault: the constructor and `PreTick` (part 3's) did not give the new bits of +0x105d a value, and a seal's memory is not cleared: with bit 3 set by chance he walks at one height, through
steps and into a slope, and never falls (run); with bits 1 and 2 an anim holds its last frame (read). Corrected (0x298190 to 0x298414, 0x295a50). In `seal_env.cpp` no difference was found. Read: the damage functions whole, with
the parts that the random scenes never reached, falls, the altitude queue, climbs, ladders, `AimWeapon`. Run with objects of its own: the sequences with new seeds (92 worlds, 22700 steps), and a walk over uneven ground (steps,
ledges, a slope, holes, a floor above, jumps; 94 worlds of up to 100 frames) through the functions in the order of our tick: the heights follow the ground, only the differences named below. No frame of the altitude check is lost or
done twice; the shares of 255 and the radians agree at both ends. Not compared: `CanUse...`, `GetProximity...`, `DropItem`, `PlantSatchel`, a landing on another seal or a vehicle, water; the walls are stand-ins.

Map rows of the file: 162 deviating functions, 36 new, 10 exact, 42 removed, and their data. Every deviating and new function was read in the instructions
of `s2_proto.elf`. Ghidra read-only.

## What SOCOM 2 changed

**Ground and falling.** The fall's start and end are asked from the body (`CanStartFall`, `CheckQueuedAltitude`) and no longer from the landing itself. A ladder slide falls with 0.8 of the gravity. Fall damage grows
from the first land speed to the third and counts for AIs too; a landing drops a dead body. The volumetric hits are kept by value. What an anim's own height does to the altitude is one function of its own (0x2d62f0).
The ground polygon's bit for projected maps goes to the seal's node. `GetTerrainMotionFactor`'s work is `ScaleThrottlesBySlope` (0x2ee1b0) now.

**Walls, ladders, climbing.** A wall is faced from 0.3 (was 0.65). `CanTraverse` looks for a second wall above the hit (`TestTraverse`, 0x291500). `ImpactFront` answers whether a climb starts. A ladder is taken by
`StartLadderClimb` from the ladder's index alone, and in a network game the host is asked (`HandleClimbAsk`, `HandleClimbOK`, `CheckClimbRequest`). The homing turns the refpoint first and scales the whole offset.
A crate climb is not homed any more. The hop down over an edge is gone.

**Damage.** Six regions by one function (`DamageLocation`, 0x2dfcb0, and 0x2dfe40 for a projectile). A spent limb passes 0.3 of the damage to the body; dead when the head's or the body's health is 0, else the health is the
share of the five other parts. No damage levels, no slowing down, no wider reticule; the load of the kit slows nobody. A blast hits by its fragments, each with a location from a table; the throw waits for the hit's end.
The stun is chosen by the item. Deaths of the player's team mates have their own table of anims. The network sends each region as a share of 255.

**Weapons.** The launcher and the turret have anim sets of their own; `ChangeToLauncher`, `ChangeFromLauncher`, `ChangeToRifleMode`, `ChangeToPistolMode`, `PushTurretAnim`, `PushTurretExitAnim` are new. A shotgun is pumped and loaded round by round.
The body follows one goal (`PitchAnim`), which is the line from the weapon to the reticle; the corrections are gone.

**Pickups.** One function for local and remote seals (`PickupItem`). Every pickup is made by `CPickup::Create`, which tells the others. A dead AI leaves his satchel (`PlantSatchel`; part 7 calls it).

**Kills.** `HandleKiller` counts a suicide, a team kill, a hostage and a kill apart; stealth kills are counted too.

**A layout of part 1 corrected.** +0x105e is the ladder's index in all 16 bits, 65535 for none (`ReleaseLadder` 0x2d8334, `HandleClimbAsk` 0x2ea478). The bit `m_on_ladder` is gone.

## Which data it can load

- `damanim.rdr` and `decals.rdr` of the prototype were read through both sides: the same lists. `dynamics.rdr` has the keys used here (`land_fall_rate` 40, `land_hard_fall_rate` 115, the look and blink limits).
- `max_blink_rate` is degrees a second in SOCOM 2's file (300) and turns a second in SOCOM 1's (1.5). The target's `Load` (0x2d64f0, part 2) multiplies by pi/180; part 2's reads it so: with SOCOM 1's file a gaze turns 360 times too slowly.
- An action's `elevation` is read now (`CNodeAction`); without the key it is -1: the range counts in height too, as before.
- The sounds `.RIFLE_BUTT`, `.BONE_BRK_1`, `.RINGING_EARS`, `~LADDER_SLIDE`, `.NV_GOGGLES_ON`, `.NV_GOGGLES_OFF` are SOCOM 2's names: silent with SOCOM 1's archives. With SOCOM 1's motion data there are no launcher or turret anims.

## Guesses

- Names: `m_elevation`, `m_dropsatchelanim`, the four sound statics, the second argument of `HandleKiller`, the argument of `Reload`, `IsClimbHit`, `DropAllItemsCallback` (0x2dc910), the local statics `level_edge`, `near_dx`,
  `near_dy`, `g_explosionLocations`, `g_explosionLocationChances`; each has a comment with what reads it.
- `CZNetGame` +0x109 is taken for `m_game_type`. `OnSealTeam` (0x239ff0) looks at the body's own team bit, as `OnTerrTeam` does (part 1).
- `HandleSmokeDamage` (0x2db4c0) and `HandleGasDamage` (0x2db470) had each other's name in the approved list; exchanged with the user's yes, 2026-12-23: the first stuns as a smoke grenade (item 0x7a, `m_isinsmoke`), the second as tear gas (0x7d, `m_isingas`).

## Quirks of the target kept in the source

- `ReInitDatabaseHandles` stores "drop_satchel" over the bomb's anim; `m_dropsatchelanim` stays NULL (0x2df09c).
- `StartLadderClimb`: when no edge of the ladder's polygon is level within 0.01, the point to climb to is never set (stack garbage).
- `RemoteWeaponDamageVictim`: the head shot of a living victim is never counted. `CanPickupNetItem` tests the entity, not the seal. `HasItemWithAmmo` ends at the first item of that number without a round.
- `HandleWater`: a speed state of 3 reads the word after the three anims (guarded in the port). `ShowProjectile` uses the fire point untested.
- `ReadAnimPair`: the pistol's anim is taken by the length of the rifle's list.

## Where the source stands apart from the map

- 0x2c0150 was paired with `GetTerrainMotionFactor`, but is the split of `MoveControl`'s and `CrouchMoveControl`'s throttles, which the release has inline: `SplitThrottles` now, in the map too (the user's decision,
  2026-12-23); what SOCOM 1's function did is `ScaleThrottlesBySlope` (0x2ee1b0).
- The map calls the slot 0x2197f0 `GetPosW`; by what it does it is `UpdatePosW`.
- Data that the data map has as removed and new are the same objects: `FLASHBANG_DOT`, `RESTRAINT_DOT`, `do_shadows`, the shadow's bounds, `interpolate_shadow`, `snake_point_arg`, `near_dx`, `near_dy`, two `ios_base::Init`, `m_dropanim`,
  `m_dropbombanim`, `m_blooddriptexhandles`. 0x516dd0 (the type record of `zdb::CNodeEx`) has three rows, the one with "new" is too many. The marks say it at each.
- 42 functions are gone; their marks say where the work went: the twelve `Damage...`, the four `Get...Damage` and the six `Set...Damage` into `DamageLocation` and `SetLocationDamage`; `HandleStunFromHit` into `HandleStunDamage`;
  `HandleStunRecovery` into `TickStun`; `DamageRandomLocation` into `HandleGrenadeExplosion`; `RemotePickupItem` into `PickupItem`; `SetArmor` into the constructor. Dropped for good: `DestroyAimAnims`, `SetMoveWeaponEncumbMod`,
  `FindHighestProximityDamage`, `SetMPStats`.
- `GetNodeEx` (0x2e4170) and the vectors' instances are inline or the library's in ours. `CheckClimbRequest` (0x2ea4c0) is a plain function, as in the target. `CreateMPBombPickup` answers the pickup in the target, whether there is one in ours.
- Marks of callees written here in other parts' files: `TestTraverse` (0x291500), `CSealStats::ScoreDeath`, `ScoreKill`, `Kill`, `DeductKill`, `Hit`, `IncrStealthPoints`, `IncrStealthKills`, the four sound statics (`seal.cpp`); `HasItemWithAmmo` (0x2ff6f0),
  `FindItemOfClass` (0x2f0d80), `ShowProjectile` (0x2f0cf0), `IsReloadDelayActive` (0x2f99a0) (`seal_kit.cpp`); `IsAttackTimerDone` (0x2a4b50) (`seal_ai.cpp`); `CZNetGame::OnSealTeam` (0x239ff0) (`fts_net_persona.cpp`).

## The seam with part 2

Part 2 was written beside this part and ended in places that only the two together can have. All are closed, each read in the instructions of both ends:
- A fall ends at the ground and nowhere else: `CheckQueuedAltitude` (0x2d5880) clears `m_in_fall_anim`, sets `m_may_fall` and asks that the node be put on the ground (`m_altitude_queued`, carried out by `ProcessQueuedAltitude`); `ApplyFall` lands on `m_may_fall`;
  `ApplyVerticalAnim`, called by `Tick_0` with the root's place before the pose, moves the altitude by what the anim moves the root. So `SetVertical` answers the plain altitude in a fall and queues the check, `CheckAnim` holds the last frame of whatever anim runs
  while `m_in_fall_anim` is set (0x2bf810), and SOCOM 1's settling in `PopBlend` and the exception that part 2's check had put into `SetVertical` are gone.
- `m_airborne` of a ladder slide is set at the end of Ladder2Slide only. `Tick` asks `PostCheckDILadder` only over the climb's own blend (0x294b90). `PostComputeNextPosition` clears `m_altitude_queued` before `SetVertical` (0x28e5f8).
- `ReplayPushBlend`'s kinds 5 and 6 start the climb by `StartLadderClimb`. `Jump` asks `CanDoAction(11)`, which has the tests. The hit and death anims tell the net themselves (kinds 15 and 14).
- A throw: `FlingBodyDelayed` keeps it when the blast hits, `FlingBody` carries it out after the damage (kept at 0x2dbdbc, 0x2dc39c, 0x2e5a2c, 0x2e5b2c, 0x3e6ba0; done at 0x2dbef0, 0x2dc498, 0x2e6458). `UpdateHealth` pushes the death.

## Interim: what stands in until others are done

- SOCOM 1's `GetTerrainMotionFactor()` stays for `CSealCtrlAi` (7).
- `HandleClimbOK` is called straight in a network game: zFTS has no message for it (0x231b20 to 0x231b70, 0x231a30, 0x231a60), so nobody calls `HandleClimbAsk`.
- `UnpackStats` (`fts_net_seal.cpp`): SOCOM 1's packed stats (zFTS).
- `ScanTick` (`seal_aiscan.cpp`, 8) turns SOCOM 1's turns a second into the radians that `SetLookDir` takes now.
- `IsAttackTimerDone`: nothing sets `m_attack_time` yet (7). `Reload(true)` is `CZKit::AdvanceLauncherReload`'s (5).

## Touched outside the part

No marks but those named above.
- `seal.cpp`: the calls with the new arguments; the constructor's armour; `OnDeath` marks the items for dropping and drops the MP bomb, `PostMortemPreTick` drops the items; the stats; a climb request is looked at in `Tick`.
- `seal_kit.cpp` (four calls of `SetMoveWeaponEncumbMod` out), `seal_tasks.cpp`, `seal_aiscan.cpp`: arguments. `seal_body.cpp`, `seal_anim.cpp`: the seam above, the marks' comments with it.
- zFTS: `fts_net_seal.cpp` sends and takes each region's health as a share of 255 (was a level of damage: both ends changed together), `HandleKiller`'s second argument; `fts_action` (`m_elevation`); `fts_mission.cpp` (`DestroyAimAnims` out);
  `fts_net_persona.cpp`, `zNetwork/znet.h` (`OnSealTeam`).
- `zIntersect/zintersect.h`: `CZSealBody` may read a polygon's points. `zCharacter/zchar.h`: the start values of three eye members, which the target's initialiser sets (0x54ce90).
- Removed from `zseal.h`: `m_encumbmod`, `m_damagemod`, `m_retmods`, `m_on_ladder`, the declarations of the functions that are gone. `m_movespeedmod` went with part 9.
- Test hooks that no longer compiled (corrected after the merge): `teamhud/hook_th.cpp` line 250 (`DamageBody` is `DamageLocation(damage, 1.0f, DAMAGE_LOCATION::BODY)`), `win/hook_win.cpp` line 263 and, with
  `SOCOM_HOOK_KILLER`, `death/hook_death.cpp` line 65 (`HandleKiller` has a second argument, `false`), `states/hook_states.cpp` line 430 (`HandleStunDamage(EQUIP_ITEM::FLASHBANG, &blast, &strength)`, the strength a float of 0 to 1).

## Checks

- `srcmarks.py --lane apache-proto --check gamez/zSeal`, with a row put in for the run: nothing of this file's rows. `srcmarks.py --all`, both lanes: exit 0. `literals.py`: 1091, 0 off. `strcmp.py`: each text that SOCOM 2 changed in this file's functions is followed. `audit docblocks`,
  `audit source-trace`, `guard provider`, `audit docs --strict`: ok.
- `sweep.sh` on the 21 directories that include a changed header: no failure; `gamez/zSeal` 29 units.
- The 41 test hook sources, with and without the trace: only three of those listed above are newly broken (`death/hook_death.cpp` with `SOCOM_HOOK_KILLER` by reading), `spawn/hook_spawn.cpp` failed before.
- An emulated R5900 (untracked), the target's instructions against our compiled source: the whole body, the objects around it, the statics, the arguments, the calls with their arguments and the answer compared as raw words. Floats within 5e-6 pass.
  - Single calls: 200 functions with random scenes and a directed search for the branches not yet taken, up to 200 scenes each and every scene that reached something new kept; the last pass, after the last edit, 12386 scenes: 196 functions without a difference. The largest
    difference of a float taken as equal is 6e-07 in the sequences, 1.4e-06 in part 2's functions.
  - Those that differ, and why: `~CZFTSWeapon` (0x2da490) and `UninitDatabaseHandles` (0x2de090) end in lists and callbacks that are laid out otherwise in ours, compared by hand; `HandleGrenadeExplosion` without a hit (the target hands on a register it never
    set, 0x2dbdc8) and `StartLadderClimb` without a level edge (its unset stack); `HandleSealStep` and `HandleLanding` only when a stand-in answers a number outside 0 to 3; `HandleSmokeAndGas` where the node has no parent and the stand-in answers all the same;
    `PickupItem` where a buffer has not been set; `BlinkTick` in the bits of a number that is none on both sides.
  - Sequences of six kinds (walking, falling, sliding, climbing, damage, items), 60 worlds each with two seeds, 61433 steps with this file's code real on both sides: only the differences just named.
  - The seam with part 2: all 157 functions of part 2 again, 25 seeds of each of the two kinds, and 200 for eight whose code the merge changed (`ReplayPushBlend` too slow for the time given: 25): 0 differ, no allowance for the fall any more; its sequences, 500 with 7960 steps: 0 differ, 332 end early at a bad address on
    both sides. Not run: the constructor and destructor of `CSealAnim`, the instances without a counterpart.
  - The whole fall, frame by frame with the real root heights of the motions: thrown up at 50 and at 20, forward and backward, off a ledge of 100, each living and dead; a jump; a ladder slide from 100 and from 20; a dive on the flat and over a ledge; at two
    gravities and with the anims' other variants. No frame differs. The living stands again with his node on the ground (after the dive he lies prone), the dead lies in the last frame of his landing. The hips are never lower than 0.77 above the ground, the node
    goes 0.75 below it for the landing of the long ladder slide, in the target too. Stand-ins there: `Animate`, the altitude under the body (flat ground), `CNode::SetPosition`, `UpdateHealth`, the sounds; `Tick`, `ComputeNextPosition` and
    `PostComputeNextPosition` are written out in the target's order.
  - `damanim.rdr` and `decals.rdr` of the prototype's data through both sides: 110 lists, 274 entries, the same.
  - Steered scenes for the places that no random scene reached: the living body's health and the hit it takes (`UpdateHealth`), the wall faced squarely (`CheckDIFwd1`), a figure near the middle of the screen (`GetCharacterHit`) and the shot turned to him
    (`CheckDIShoot`), the ammunition beside a weapon (`GetProximityWeapon`, `GetReticuleWeapon`), the goal's direction (`CalcGoalDir`): 150 to 250 each, 0 differ.
  - Controls: 200 functions, 13431 instructions, altered one at a time with the seeds of the coverage run; 8931 were noticed, an exception not counted. Of the other 4500, 2531 have no effect in the target itself with these seeds (a value that is there already, a
    register restored, an address of a zero vector beside another), 852 end in an exception, 869 the later comparison notices; the last 248 were looked at one by one. The functions that read the axes, and three others, once more after
    the correction: 2384 altered, 1931 noticed; of the rest 343 without effect, 82 exceptions, `GetWorldBounds` with the real walk below it: 4 of 24 not noticed, the frame and registers.
  - Never reached: 776 of the 21740 instructions, 68 of them run in the steered scenes. Only read: 69 in `ProcessQueuedAltitude` behind a flag that nothing clears (0x5582cc); in `WeaponHitAnim` 161 (the partner's homing among them), `FindRandomDamageAnim` 47, `CanTraverse` 44,
    `ImpactFront` 37, `StartLadderClimb` 31, `ChangeWeapon` 24, `HandleWater` 22; many are the compiler's second half of a conversion from an unsigned number, which no 16 bit value reaches.
- Three faults of ours came out after the merge, all corrected: `QueueAltitudeCheck` asked for the ground under the place of the frame before (`GetPosW`) and not under the one just computed (0x2e9af0); `FinishWeaponChange` did not pass the launcher to
  `PostChangeWeapon` (0x2b6f50); `AimWeapon` without a gun set the direction to zero and not to `unit_nz` (0x2e2838, as in the release, 0x2a5c20; the fault was only in this part's first version, SOCOM 1's source has `unit_nz`). The first had stayed hidden because the tests did not look into the batches of the altitude check. The last because the constants that start-up code
  sets (`unit_x`, `unit_y`, `unit_z`, `unit_nz`, `CMatrix::identity`) were zero on both sides, in the listings too; they have the values of the target's initialisers now, and the 19 functions that read them were run again and, but for `StartLadderClimb`, altered again. Part 2's tests ran the initialisers.
- Stand-ins on both sides, so not tested: the intersection (`CWorld`, `DiIntersect`), the sounds, the pickups' and projectiles' own code, the kit's and the controllers' functions of other parts, the net messages, `Animate` and the skeleton's matrices, the camera, the
  C library's mathematics.
- Only read, not run: `GetNodeEx` (0x2e4170), the static initialiser (0x54d2a0), the instances of the library's templates, the edits in zFTS and in `seal.cpp`'s `Tick`.

## Open points

- Not run in PCSX2: walking, falling, ladders, climbing, water, doors and the actions in reach were not played.
- A body thrown by a car keeps the throw until the next hit, as in the target.
- The ladder's climb in a network game waits for zFTS's messages.

# Part 5: the kit (`seal_kit.cpp`)

Map rows of the file: 166 functions (116 deviating, 39 new, 9 removed, 2 exact) and 97 data rows. Every deviating and new function was read in the instructions of `s2_proto.elf`, and the whole file once more
against them at the end. Ghidra not used.

Second agent (part 5, 2026-12-23): no difference in `seal_kit.cpp`. One loss at the seam to part 9, read: C4 cannot be placed any more (the weapon menu refuses it as the target's does, and the action button, by which the target
places it, does not know it yet), and two seams of the player's buttons were missing in the list; part 9 has done all three. With SOCOM 1's data nobody has a weapon, so nothing is lost in play today. Run with objects
of its own: 152 functions with 12 fresh seeds each, only the known endless `SetItemWithAmmo` differs; 60 sequences; 52 sequences of whole frames with the trigger pressed, held and let go, 8725 calls, 0 differ (few shots: 23, and 7 throws); the
constructor over other garbage. Read: reload delays, `PickupAmmo` with its message, `SetCurReticule`'s argument at all callers, every item number written as a literal, the respawn, the closing up of the slots. Not compared: the body's and the
controller's answers (stand-ins), a death in the middle of a throw, who frees nodes and sounds over a whole mission.

## What SOCOM 2 changed

**What is in the hand.** A launcher's fire mode is the item number of the grenade it launches (4 and up; SOCOM 1: the slot + 3). `GetCurItem`, `GetItemByIndex`, `GetItemAmmo` then give the grenade;
`GetResolvedItem` gives the gun. A slot is found by `GetItemIndexWithAmmo`: the first of the item with a loaded magazine, else its last. Every user outside the kit was looked at: only the HUD's weapon menu needs the gun.

**Changing.** `ChangeItemState` asks the body for what the change needs: guns and launchers are requested and changed by `PreTick`, other items hang on the hand at once. A magnifying zoom ends; the night
vision goes off unless the mission or the item's kind keeps it. No encumbrance. The primary weapon's fire mode is kept over a respawn.

**Firing.** A shot goes from the fire point to the aim point, for an AI or a mounted seal along the aim. A turret fires from its barrel. A weapon with one round a time shows the reload after a delay of its own
(`SetReloadDelay`, `AdvanceLauncherReload`). The missile is hidden while it flies. Another seal's client gets one message (`SendRemoteMsg`).

**Explosives.** C4 goes on the thing under the cross hairs, within about 20 units, when its damage breaks it (`HandleFireWeapon` keeps the spot, `TickExplosives` places). The mine (158) is new and joins
`CZWeapon`'s list of mines; a charge whose ammunition has a proximity distance holds its detonation. The detonator comes with claymores, or in single player when the fireteam may be told to place one. A seal who dies with a grenade in the throw drops it live.

**Picking up and dropping.** New items take the slots 2 to 4 only, and are left when those are full. Items that are dropped or used up close up the slots behind them. A launcher that is dropped stays in the kit without its rounds.
In a network game a seal says which of his own entries he took back.

**Reticule and scope.** A turret's own spread while mounted; the size also follows the pitching head; explosives and equipment have no spread. A thermal scope (195) shows another scope model.

**Gone.** `GetWeapon`, `GetCurWeapon` (`GetItemByIndex`, `GetItemAmmo`), `EmptyAmmoCountTotal` (in line), `GetItemIndex(SEAL_ITEM)` (`FindItemOfClass`), `SetCurItemState` (`ChangeItemState`),
`CurItemHasFiremodeGraphic` (`CurItemShowsAmmo`, another rule); for good: `GetTotalEnc`, `TickFlashlight`, `GetFiremodeName`.

## Which data it can load

The kit reads no file itself. The item numbers are those of SOCOM 2's `weapons.rdr` (`EQUIP_ITEM` in `zweapon.h`); its weapons, ammunition, sounds (`.GUN_EMPTY`, `~LSR_DES_LOCK`) and character models fit.
With SOCOM 1's data nobody has a weapon at all (`stage4-zWeapon.md`), and its archives do not load in this tree (`stage4-zAnim.md`). A SOCOM 1 number would now select:

| SOCOM 1 | was | SOCOM 2 |
| --- | --- | --- |
| 1 to 3 | pistols | no type |
| 181, 182, 183 | flashlight, binoculars, restraints | the F2000's HE, smoke and fragmentation grenades |
| 184, 186 | old night vision, knife | nothing; the RPG's missile |
| 187, 188 | detonator, double ammunition | nothing |

New there: binoculars 190, night vision 191, detonator 193, double ammunition 194, thermal scope 195. Grenades 121 to 123, claymore 153, satchel 152, C4 151, MP bomb 154 and the M203's 171, 173, 175 keep their numbers.

## Guesses

- Names: the four words `m_primary_nvg_given` and so on (`zfts.h`), `m_velPitch` (`zentity.h`), `g_C4Spot`, `g_pC4Node`, `g_C4Pos`, the statics `parent_models`, `kick_on`, `wander_on`; the file's helpers.
- `m_reload_pending` (the kit's bit 17): what follows the delay before a reload, the next round or a whole reload.

## Quirks of the target kept in the source

- `ItemShowsAmmo` wraps its index and then asks the item in the hand.
- `PickupAmmo`: for a weapon of two slots the second search finds the same free slot again, so one free slot is enough; `CanPickupAmmoEntry` wants two.
- `AdvanceLauncherReload`: only a missile looks for a loaded magazine; other grenades take the next index, which may leave the ten.
- `UpdateNumItems` closes the slots up but does not lower the selection.
- `WeaponIsM203Mode` and `CurWeaponIsM203Mode` always answer no: `GetItemByIndex` already gives the grenade, whose kind is not the launcher's. Their callers (`Reload` 0x2e23b0, `PitchAnim` 0x2e64f0, `CanDoAction` 0x2ecf70,
  `UpdateAimDir` 0x3143a0) never take that way. `HasGrenadeLauncherAmmo` answers no in `CycleFireMode` for the same reason.
- `SetItemByIndex` accepts slot 30, one too many. `FindNextGrenadeLauncherAmmo` does not use its index.
- `ReParentToRifle` and `ReParentToPistol` work out kinds of items and drop them; `ChangeItemState` only asks whether the item is a gun.
- `throw_min_speed` is 0, `do_adjust` and both `can_fire` are never changed. `l_offset` of `ThrowGrenadeOnDeath` is set and not read.

Where the port differs (`SOCOM_PORT`): slot -1 is not read or written; no item, no ammunition and no launcher node are tested where the target faults; a magazine index stays below ten and a capacity of 0 ends the
loop in `SetItemWithAmmo`; a mounted seal's grenade starts unturned (the target leaves the rotation unset).
A box of more than eight entries: the pickup request has room for eight (`fts_net`); the target writes the ninth past it.

## Interim, and who ends it

- The trigger power after a player's throw and the detonator's `AllowCommand`: done with part 9.
- `m_reticle_distSq` is written by `UpdateColor` of the HUD, as in the target; `OnActionButton` asks it for C4 (part 9, done).

## Touched outside part 5

No marks; behaviour as before unless said.
- `zseal.h`: declarations of the nine functions that are gone taken out; `SetCurFireMode`, `InitItemModel` answer bool, `SetCurReticule(bool)` the reticule, `AdvanceLauncherReload` nothing; `FindGrenadeLauncherAmmo`
  and `HasGrenadeLauncherAmmo` with the target's arguments; `SolveLobAim` no longer static; three const; new `ChangeItemState`, `GetCurIcon`. No member was moved.
- `zweapon.h`: `EQUIP_ITEM` with SOCOM 2's numbers. `zfts.h`: the four words above. `zentity.h`: `m_velPitch` (+0x60), set by `TickAimPitch` (`seal_control.cpp`, 0x2cfbc0) and read by the reticule.
- `seal.cpp`, `seal_sensors.cpp`, `seal_ai.cpp`, `seal_airesponse.cpp`, `seal_create.cpp`: `GetCurWeapon(&weapon, NULL)` is `GetCurItem()` (the grenade in a launcher's mode, as in the target);
  `SetCurReticule(false)`. `seal.cpp`: the constructor sets `m_reticle_distSq` to 100000 and `m_recreated` to false (0x297e5c), which `FirstTickSetup` reads.
- `hud_bitmapreticule.cpp`: `UpdateColor` asks with the C4's damage (0x4d6134) and writes the distance; the two reticule numbers. `hud_main.cpp`: the fire mode's picture and name by the grenade.
  `hud_weaponsel.cpp`: `GetResolvedItem`. `thezoom.cpp`: `SetCurReticule(true)`. `znode.h`, `node_main.cpp`: comments.

## The seams with parts 2 and 4

Closed at the merge, each read at both ends in the instructions.
- `CZKit::Reload` calls the body's `Reload(false)` (0x2fa230, 0x2fa324, 0x2fa434), `AdvanceLauncherReload` `Reload(true)` (0x2fa6f4): the pump after a shot. The argument has no default any more.
- `CZKit::Recoil` ends with `AddRecoil(GetRecoilPct())` (0x2faba0); nothing else adds to `m_recoilParam`.
- `RaiseBinoculars` and `LowerBinoculars` lost their last caller and are out of `seal_body.cpp`.
- `PostChangeWeapon` has both arguments everywhere: the item left is none, but from the launcher (0x2b6fd0 to 0x2b7018, 0x2bf68c, 0x2bf6a8). `ChangeItemState` gives the launcher's part to `SetPartAsGear` untested, which tests it.
- `SealItemOf` is gone. `HandleStunDamage` is called in `seal_env.cpp` only.
- First values: every member and bit of `CZKit` that this part reads is set by its constructor, by `Init`, or left by the target's constructor too (the test runs the constructor over a filled kit); a respawn constructs the body anew.
  Of the body's and the controller's, `m_recreated` had none. `m_velPitch` has none in the target either; `TickAimPitch` sets it before the reticule reads it.

## Checks

- `srcmarks.py --lane apache-proto --check gamez/zSeal`, with a row put in for the run: nothing open of this file's rows. `srcmarks.py --all`, both lanes, and `--check gamez/zSystem`: exit 0. `literals.py`: 1094, 0 off.
  `strcmp.py`: each text that SOCOM 2 changed is followed. `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.
- `sweep.sh` over the whole of `src/` after the merge: 275 units, 0 failures; no symbol twice, none missing that `port/compat` does not have.
- The 41 test hook sources, with and without the trace: `kit/hook_kit.cpp` line 329 names `SealItemOf` (with the trace only; it becomes `CZKit::GetSealItem(w->m_ID)`). `spawn/hook_spawn.cpp` failed before.
- An emulated R5900 (untracked), the target's instructions against our compiled source: the kit, the body, the controller, the objects around them, the statics, the arguments, the calls with their arguments and the answer compared as raw words.
  Only floats above 1e-20 may differ, single ones by 2e-6 of their size, vectors by 1e-6 of the longest component. The largest differences were 0 and 5.4e-07.
  - Single calls: 152 functions, 60 and 40 random scenes each after the merge, and 40 with arguments out of range; more, up to 400, for those a test was sharpened for before it. `Reload` and `AdvanceLauncherReload` 1500 each, `Recoil` and
    `ChangeItemState` 400: every instruction of the first two was run. 150 functions without a difference.
  - Those that differ, and why: `SetItemWithAmmo` with rounds for more than ten magazines (the target writes on into the next slot; ours stops), without a capacity (the target never ends) or for slot -1; `PickupAmmo` with a box of nine entries (above).
  - Sequences: 300 of ten kinds (throwing, placing, setting off, reloading, changing, dropping, picking up, modes, empty weapons, mixed), 7571 steps: 0 differ.
  - A fault of ours that the last run found, corrected: `RemoveItemAndAmmo` with the index just behind the items left the last slot's magazines and ammunition, which the target empties.
  - Where the target faults and ours does not (the port's tests above): 0x2f0d34, 0x2f5d5c, 0x2f82f8, 0x2f8e80, 0x2fa5f4, 0x2fbc74, 0x2fd51c, 0x2fdca4, 0x38e424, 0x38e43c, 0x38e440, 0x3900d4.
  - Set by the test, not by the game's code: the constants of the start-up code on both sides (`zero`, the axes, `unit_nz`, the identities; `unit_nz` is not read by the kit), the controller's word +0x40c of the target 1, the guards of three
    function statics (0x559750, 0x559754, 0x559758) cleared before each run of the target.
  - Not compared: the rotation given to a mounted seal's launched grenade (the target leaves it unset); the trigger power after a player's throw (part 9).
  - Controls: 152 functions, 15408 instructions, 9397 altered one at a time with the seeds of the coverage run, 563 not reached there. 1658 were noticed by nothing and 968 only by an exception; a second pass with 300 to 400 scenes
    left 1802 of the two kinds, 1104 noticed by nothing. All were looked at. They are: a value that is computed and not used (the hand's point for C4, the kinds in `ReParentToRifle`, the index of `FindNextGrenadeLauncherAmmo`,
    0x559744), the wrap of an index that is inside already, a store of what is there already, a bit set twice, limits beside numbers that never come (0xff, 0xfe, the types), -1 for an index that is always found, the number of items read from
    the word beside it, saved registers, and answers of stand-ins that are left out of the log (`GetInstance`, `GetAiState` and the like).
- Stand-ins on both sides, so not tested: the C library, `rand`, `new` and `delete`; `CAiMaps::GetLocation`; `GetAnim`, `Activate`, `ActivateArg`; `PartInSpace`, `FindPart`, `CSequence::Weight`; the cameras; `CEntity::GetNode`; the message queue and
  the messages (`SendPickupAckMessage`, `SendMayIPickupMessage`, `SaveFireMessage`, `SendRemoteMsg`, `RequestNewBombState`); `GetMaterial`; `CNode`'s, `CWorld`'s and `CLightMap`'s functions; `Particle::SetLensTint`; `FindGear`; `CPickup`'s functions;
  the compass; the statistics; `CSealCtrl`'s and `CSealCtrlAi`'s; `CSealUnit::Notify`, `AllowCommand`; the sounds; `PlacedExplosive`'s; `CZProjectile`'s `IsInRange`, `Set`, `GetInstance`, `SetProjectile`, the projectile list; the entries of the ammunition box;
  `CZWeapon::Fire`, `GetWeapon`, `GetAmmo`, `GetDefaultAmmo`, `IsLegalAmmo`; of the body: `CanThrow`, `CanFire`, `CanDoAction`, `CanCrouch`, `IsReloading`, `IsThrowing`, `IsClimbing`, `IsReadyToFire`, `ChangeWeapon`, `ChangeToRifleMode`, `ChangeToPistolMode`,
  `RePose`, `SetPartAsGear`, `Reload`, `AddRecoil`, `BeginThrowItem`, `PerformAction`, `SetCurZoomState`, `GetReticuleDi`, `GetAimDot`, `GetFP`, `GetFirepointPos`, the armour, the adrenaline, the MP bomb's functions.
- Only read, not run: the static initialiser (0x54d620), the edits outside the file.

## Open points

- Not run in PCSX2: firing, reloading, changing, grenades, satchels and claymores, picking up and dropping were not played after this part.
- Nobody can be seen to use a turret (9).

# Part 6: the script commands and the state FOLLOW (`seal_tasks`, `seal_aifollow`)

Second agent (part 6, 2026-12-23): one fault: near his place a follower takes the leader's speed now (0x32faf4), and `CAiSGoto::Tick` still let a leader stop for a follower 12 or 25 cells behind: both stood for good (6 of 10 starts
of Bravo with a freed hostage, `CAiSFollow::Tick` and `FollowTick` run, the map, the walking and the wait stand-ins). SOCOM 2 still has the comparison (0x329118 to 0x329178, for a seal with followers), but nobody writes the distance any
more (searched in the whole ELF), so it is 0 and nobody waits; both ends are so in ours now, 0 of 10 stand, with the target's distances. Read, no other difference: all functions of FOLLOW, the eleven in other files, the way
from the order to the movement, GROUP, MOVE, INSTATE; the table 0x313570 and the strings by script. Run with fresh seeds: all commands (only GROUP differs, interim), 37 sequences of 300 and 360 frames with a leader who walks, stops and turns,
0 differ. Read less than the rest: Parse to End of GOTO, LOOKAT, SOUND, TURRET, FIREWEAPON, CREATE, INVIEW, MAP, PARAM, STATE, ANIMATE were only run; the "compiler only" marks of `seal_tasks.cpp` but for `CTMove` were not checked again.

Map rows of the two files: 104 deviating functions, 25 new, 3 exact, 14 removed, and their data. Every deviating and new function was read in the instructions of `s2_proto.elf`. Ghidra read-only.

## What SOCOM 2 changed

**The commands** (`RegisterCommands` 0x313570). 34 in the target's order, 0x201 COMM to 0x222 WAIT; a compiled script holds the number. New are CREATE, DRAIN, GROUP and TURRET; ACTION, DOOR and SPECIAL are gone: `ai::STATE` "push" "action" names a node's action by its valve,
and the action's own animation runs its commands. LOOKAT has an `End`.

**Records.** An entity stands in a record as a reference of 4 bytes (`TASK_ENTITY`: an id once it is found, before that a name of the anim), no longer as a string behind it. A name that nobody has leaves the select's seal out of it. More parsers refuse: a team order without a team or a known name, a signal nobody
knows, a select of nobody, a region without anything to look for.

**The commands one by one.** PARAM gives each parameter its own kind of value (real, whole number, stance, role, region) and compares or sets it in one function (`ApplyParam` 0x30a570); five new ones, 15 to 19. ANIMATE runs in phases: prewait, anim, "blocking", postwait. LOOKAT tells its look in `Begin`; a look nobody waits for lasts 3 s.
GOTO can "teleport", and clears the route when it ends. HOLD goes back to the mode before (`RestoreAiMode`). INREGION looks for one thing: an entity, a weapon by its number, a node's place, teams. STATE can take states away ("popif", "popto", "pop"). MAP also changes a line. MACRO's state takes over the critical flag of the script it covers.
STOPALL switches the controls too. FIREWEAPON adds its flags to the deploy state.

**FOLLOW.** The follow parameters are the state's (`CAiSFollow`, 272 bytes), not the controller's. `CAiSFollow::Tick` (0x32ed50) decides, in nine phases; `FollowTick` (0x32ebb0) only moves the seal by two flags of the state. `SetFollowMaster` answers whether the master was taken and counts his followers (`m_num_followers`); a seal
whose master is gone gets out of the state. A follower stands and watches his sector of the unit (`UpdateLook`), an escortee looks at the master. The last valid goal, the followers' distance and the hold-up of the unit are gone.

## Which data it can load

The compiled scripts of SOCOM 2's prototype: every `ai::` record of its archives was decoded with the structures of `seal_tasks.cpp`. 1330 records in six archives (three for the user interface and multiplayer, two common ones, the mission M51): each number is one of the 34, each size is that of the structure with its names, no exception.
MACRO 137, ANIMATE 87, GOTO 138, DEBUG 211, SETANIMSET 180, SIGNAL 95, PARAM 82, SETMODE 30, LOOKAT 73, HOLD 68, STATE 66, STANCE 60, SOUND 47, EVENT 24, COMM 10, MOVE 10, GROUP 6, PAINT 4, FIREMODE 2; none of the other 15, whose layouts rest on the instructions alone. The scripts themselves were not run.
SOCOM 1's compiled scripts are not loaded in this tree (their version differs, `stage4-zAnim.md`), so the game as it runs today, on SOCOM 1's data, uses none of these commands; the state FOLLOW it uses all the time.

## Interim

Every place says `interim` and names the part that ends it; the lists above have them by part.

## Guesses

- The names of the members of `CAiSFollow` and of the records; `TASK_ENTITY`; `m_role` (+0x275, was `m_vehicle_use` in part 1: "role" is the parameter's name); `g_bControlsEnabled`; the statics of `CAiSFollow::Tick` that SOCOM 1 does not have (`lead_time`, `still_speed`, `coming_dot`, `cells_per_unit`, `arrive_slops`, `close_dist`, `look_time`); the
  helpers of `seal_tasks.cpp` for what the target has in line (`taskSeal`, `asSeal`, `taskEntity`, `zrdrItem` and the like).
- What the members m_unk_7b, m_unk_7f and m_unk_98 of the state are for.

## Quirks of the target kept in the source

- `CTGroup::Begin`: a script entry "zanim" (none of the six real groups has one) has no jump behind it (0x30f4d0), so the next 32 bytes are read as a camera. The port stops there (`SOCOM_PORT`).
- `CTGroupData::Parse` stores three plain numbers but answers false; "teleport" is looked for beside "options". `CTCreate::Parse` puts neither the seal nor the vehicle in the record.
- `CTMap::Parse`: the tag "line" is not kept but compared (0x30c754), so no script can get the modes 3 to 5. They are written, and tested with records made by hand.
- `CTPlay`: "no stance" goes into a byte that `Begin` clears; without anims it divides by zero. FIREWEAPON deploys without a valid target. ai::DRAIN has no parser that gives a record. `SetLookTarget` (0x334840) says yes to no entity.
- `UpdateFollowParams` shuffles its statics at the end, for all seals.

## Changed in the layouts of part 1

- `zseal.h`: out are the controller's sixteen interim members `m_last_master` to `m_followStay`, `HasFollower`, `SetFollowOffset`, `CheckFollowFireLane` and the `HandleFollowTick...` of the controller, `CTAction`, `CTSpecial`, `CTSignal::GetSignalByName`, `CTDoor`'s `Begin` and `Parse`. `SetFollowMaster` and `GetGoalPos` answer bool,
  `GetFollowMaster` takes a bool, `IsTeamInRegion` a region. `m_vehicle_use` is `m_role`. New declarations: `SetSpeed`, `SetSleepRegion`, `TeleportTo`, `get_lookat`, `get_role`, `CTParam::ApplyParam`.
- `zai.h`: the members and functions of `CAiSFollow`; `line_data` has its shown bit; `CAiMap::IsInside`.

## Touched outside part 6

- New and marked, because the commands need them: `seal_ai.cpp` `RestoreAiMode` 0x2ab190, `SetNoTurnTravel` 0x2ab980, `SetSpeed` 0x2aed50, `SetSleepRegion` 0x2ab550, `IsTeamInRegion` 0x2ab630, `TeleportTo` 0x2a2bf0, `get_lookat` 0x2b2300, `get_role` 0x2b2700, and 0x299320 (in `zai.h`); `seal_aiscan.cpp` `SetLookTarget` 0x334840; `seal_control.cpp`
  `SetControlsEnabled` 0x2d3910.
- Without a mark: `seal_ai.cpp`: the interim members' start values, `GetFollowMaster(true)`, `InitAiBrain` clears `m_role`, `m_sleep_mask` and `m_sleep_region` (0x2b085c, 0x2b0850, 0x2b084c): nobody did, and PARAM compares the role; `seal.cpp`: `m_num_followers` starts at 0 (0x297898); `seal_unit.cpp`, `OrderSeal`: the offset goes to the state, after the order; `seal_aistate.cpp`, `CAiSGoto::Tick`: asks `m_num_followers` (0x329118); `zbody.h`: a friend.

## Checks

- `srcmarks.py --lane apache-proto --check gamez/zSeal`, with a row put in for the run: of the two files only four lines "removed, but ... is used": `SetHoldFire` (interim) and the helpers `ContainsPoint` and `AiStateIs`, which the target has in line. `srcmarks.py --all`, both lanes: exit 0. `literals.py`: 1089, 0 off.
  Every string that a function of the target refers to stands in ours. `diff4.py` on every mark that says "compiler only". `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.
- All checks were repeated with part 4 merged in. `sweep.sh`: `gamez/zSeal` 29 units, `Apps/FTS` 39 and the 20 other directories that include a header changed by part 4 or 6: no failure.
- The 41 test hook sources: without the trace as before (only `spawn/hook_spawn.cpp` fails). With the trace `fireteam/hook_fireteam.cpp` (81) and `orders/hook_orders.cpp` (83) no longer compile: they print `m_followMode`, now `CAiSFollow::m_substate` of the state on top.
- An emulated R5900 (untracked), the target's instructions against our compiled source; seals, controllers, states, records, arguments, calls and answers compared as raw words.
  - The commands in sequences (one or two Parse of random and of well-formed trees, then up to 11 of Begin, Tick and End in any order while the world changes): 34 commands with 400 seeds each, and the same number of new seeds after the merge. No difference but one, in the first run: a sound record
    without names, which only the test's fuzzing makes, traps in ours (`rand() % 0`), not in the target. GROUP with a copy of our source that has part 8's group calls in: 250 seeds, 0 differ.
  - FOLLOW: its 24 functions singly, 300 seeds each, `Tick` with 1500 and 700 more, and sequences of up to 28 calls (signals, `Tick`, `FollowTick`, the master dies, stops, moves on, another state comes on top), 800, and 500 after the merge: no difference.
  - The ten functions in others' files: 300 seeds each, 0 differ.
  - The constants that start-up code sets (`CPnt3D::unit_nz` and the others of `zMath`) were zero on both sides until the merge; now the initialisers of both sides run first. Of this part only `CTMove::Parse` reads one (`unit_nz`, 0x51d110): run and altered again, right.
  - First values: the records come zeroed from `_calloc`; `Create` makes the state FOLLOW with `new CAiSFollow()`, which clears it (seen in the compiled code; the target leaves `m_timer`, `m_master_dist` and `m_last_valid_goal` unset; the hiding phases set the timer when they begin, `Tick` sets the distance).
    Of the controller's members that the commands set, nobody cleared `m_role`, `m_sleep_mask` and `m_sleep_region`: corrected in `InitAiBrain`.
  - Tolerance: only for `m_goal`, `m_to_goal` and `m_goal_dist` (sums of products in another order), at most 3e-5 beside values above 0.001; the largest difference in the first runs 0.00024 on values of some hundreds.
  - Faults of ours that the tests found, corrected: the bit-fields of `TASK_MACRO` were too wide; `CTFireWeapon::Tick` with no valid target; an extra condition in `CTSignal::Tick`; `CTGroup::Begin`'s missing jump; `SetLookTarget`'s answer for no entity; four literals of `seal_aifollow.cpp` one step below their word (a follower exactly on the limit was not near).
  - Controls: single instructions altered, with the seeds that reach them (up to 40, then up to 200 for those left over). FOLLOW, all 2180: noticed 1864. The commands, every third, 2930: noticed 2037. Not noticed, and why: in 273 of the commands' the target itself stops at a bad address, which does not count; moves of a value the register
    holds; clearing what `_calloc` has cleared; the look-up of the seal and his controllers in handlers that then do nothing with them (DOOR, DRAIN, MOVE's `Tick` and `End`, PURSUE's `End`, WAIT, TURRET, the third look-up of an entity in ANIMATE and SETANIMSET); the first of WAIT's two draws; `xor` and `or` with the invalid place, which is 0; the
    vertical parts of vectors that are flattened; `velsquared`, written and never used; the second question of `UpdateFollowParams` in one frame; arguments the stand-ins do not compare. In PARAM's comparisons and STATE's push of a follower with an offset the altered place was reached by fewer than 15 seeds: only read closely.
  - Never reached: most of the modes 1 of an entity's second and third look-up in one call (the first has settled it), GROUP's buffer of 2048 bytes running full, the parser of MAP's lines (dead in the target), the "wait" of HOLD behind a list (dead too), 114 instructions of PARAM and 97 of STATE (single operators of single parameters; ends).
- Stand-ins on both sides, so not tested: everything outside the two files but `zReader`'s readers, the arithmetic of `CPnt3D` and `CMatrix` and the vectors; so `PushAiState`, `GetAiState`, the paths' planning, the cells of the maps, `GetDuckStance`, `SetRoute`, `IssueCommand`, `CZAnim`'s functions, `CAiGroup`, the pickups, the sounds. The mathematics of the C library is Python's in
  single precision. Not compared (interim): `PlayAiSound`'s second and third argument, `ChooseLookDir`'s flag word, `PostSoundEvent`'s arguments, `SetHoldFire(false)`, the followers' distance, the line to the goal, `m_setup` in MACRO, `Tick`'s answer (ours is the opposite sense), a bored set, a pushed USEVEHICLE.
  In FIREWEAPON the point of an invalid target was cleared on the target's side (unset there).
- Only read, not run: `OrderSeal`'s change, `CAiSGoto::Tick`'s, the constructor's.

## Open points

- Not run in PCSX2: neither the followers in the game nor a script of SOCOM 2.
- The two test hooks above.


# Part 8: the states of an AI, their stack, its responses, groups, events, looks, lines and the gun (`seal_aistate`, `seal_airesponse`, `seal_aigroup`, `seal_aievent`, `seal_aiscan`, `seal_ailines`, `seal_aiturret`, `seal_aimoves`)

Second agent (part 8 and the module as a whole, 2026-12-24): one fault, shown by running: `CAiSAvoid::SetAvoid` (0x336060) did not give way to an invisible seal, a test of SOCOM 1's that the target has not; corrected. The turned Ticks are right for every state, the tables of 27 state classes equal slot by slot.
Read whole beside the target: all states but the middle of FOLLOW (part 6), `CAiGroup`, `HandleEvent`, `ScanTick` and the look setters, the lines, the responses; ANIMATE's callback lists and GRENADE's four callbacks (never run by anybody). Run with fresh seeds, 0 differ: 60 lives of states, 150 events, 24 hostage stories, 60 at the gun, 60 groups, 60 on a leash.
A second mission in one run: the rush counter, the group ids, the groups and the scan window start anew (read). Not compared: destructors, most `GetStatus` texts, `CAiRange::Contains`; turrets of zVehicle, anims, sounds and the network are stand-ins in all tests.

Every deviating and new function of the eight files, and the seven states of `seal_ai.cpp`, was read in the instructions of `s2_proto.elf`. Ghidra read-only.

## What SOCOM 2 changed

**A Tick's answer.** 0 is "goes on", anything else is "done" (`CAiState::RESULT`); SOCOM 1's sense was the other one. `Tick` does not ask `m_setup` itself: `CAiStateStack::Update` (0x32bff0) does, and `EndTick` answers it. Who pushes a state need not set `m_setup`: the signal "pushed" does
(`CAiStateStack::Signal`, 0x32b230 to 0x32b23c), after the reset's own signal.

**A stack in every state.** A state has a stack of its own (`m_stack`). While something is on it, that is ticked and the state gets `PostTick`. What goes on it is nearly always a plan.

**PLAN** (`CAiSPlan`, 24): the way to one or more places, or with a planner to a cell that sees or does not see a place (`CAiHidePlanner`). It walks the way itself (option 4) or leaves it to the state below. At its end it sets the phase of its parent (`m_success_step`, `m_fail_step`; -1: none). So HOLD, SHOTAT, RELOAD, EVENT, FLEE, PICKUP,
HOSTAGE, RUSH, TARGETING and USEVEHICLE no longer plan themselves.

**What may cover what** is a mask of each state (`GetStateMask`, jump table 0x525030), all 30 as in the target.

**The leash.** Who is further from his leash (a point or an entity) than its length goes back or follows (0x329b3c), when the state lets him.

**The states one by one.** HOLD looks for a place that sees the ordered one and says so when there is none; its anim keeps it in its last phase. GOTO can teleport, has three speeds of its own, and ends where the unit points out a direction. BREACH counts its men and asks valves in a new order. HOSTAGE has seven phases: kneeling, standing, freed (3),
looking round (5), hiding from an enemy he sees (6); the restrained one is a phase, no state. SHOTAT hides by a plan, then steps up to three cells from the shots. RELOAD hides from a target too, and goes on while it walks. NOAMMO: who is no SEAL and finds nothing gives up. RUSH: no more than `g_RushMax` at a time. PATHRECO steps back from a
wall. EVENT looks, goes there, looks round, goes back, and pops itself.

**Events** (`seal_aievent`). Hearing is weighed by walls and by the difference in height (`GetHearingAttenuation` 0x32e5c0); each kind of sound has its handler in one function (`HandleHeardEvent` 0x32ccf0). `HandleEvent` gets the squared distance. The courage falls by three steps (near, hidden, else). The event handle holds an id
alone; nobody waits for a line of sight any more.

**Groups** (`seal_aigroup`, class `CAiGroup`, new). A script makes a group, puts members with places in it and entries of actions (camera, sound, anim, zanim, the like) with their times. The group sends the members to their places, waits until all hold, then plays entry by entry, and is deleted at its end.

**Looks.** `m_scan_angle` is one angle, all speeds are radians a second. `GetLookDot`, `LookAtCell`; `SetDefaultLookParams` is told whether the kind of look changed.

**The gun** (`seal_aiturret`, new). USEVEHICLE: a plan to a cell beside the turret, `Mount`, then it turns the turret to what is aimed at, or to a direction drawn every 3 s, until its use time runs out. A gunner (role 2) takes any free turret within 500 (`CheckUseVehicle`), a script orders it (`ai::STATE` "usevehicle").

**Lines.** One function says whether a kind of line is shown (`IsLineTypeOn`, `ai_line_mask`). Nobody writes that mask, neither in the target (searched) nor in ours: only kind 0 is ever drawn.

## The states: who enters, who ends

"Push" is `PushAiState` or `PushPlan`. The enemy's or the teammate's base is HOLD (`SetGoalState`); it is never popped, it is changed. All answer in SOCOM 2's sense: 0 goes on, anything else is done.

| No. | State | Entered by (target) | Ended by |
| --- | --- | --- | --- |
| 1 | SCRIPT | `ActivateEx`, `CTMacro::Tick`, `PostTick`, `InitAiBrain` (`SetAiState`) | its anim no longer runs; the wait for a response sequence by that sequence or the response's end (`StateTick`) |
| 2 | HOLD | `OnCommand`, `CAiGroup::AddMember`, a script, the base | option 4 (`m_time`); else an order, a script. Phase 8 (anim or hand signal) never ends (target) |
| 3 | AVOID | `CheckStuck` | its times (0, 0.25, 2 s), the other one dead or gone; phase 5 by the other's own AVOID |
| 4 | DEPLOY | `DeployItem`, `CTFireWeapon`, `OnCommand`, BREACH | the throw or the shot, its failure |
| 5 | LASING | a script by number only | plain `CAiState`: the base Tick answers "done", so with its first tick |
| 6 | SURRENDER | `DoReaction` | phases by time and anim; phase 5 waits for whoever restrains him (`RestrainBuddy`, which puts HOSTAGE on top) |
| 7 | USEVEHICLE | `UseVehicle` (scripts, `CheckUseVehicle`) | no turret, no way, the use time; without one (`CheckUseVehicle`) his death or a state over it, after which he goes there again |
| 8 | GOTO | `OnCommand`, `CAiGroup::Tick`, a script | the route's end, no route, the player 90 cells behind; option 0x80 at once |
| 9 | FOLLOW | `OnCommand`, `AcquireRemoteAi`, the leash | the master gone; an order |
| 10 | BREACH | `AddBreachMember` (`IssueCommand`) | each wait by a count or value of the valves, or the opener's DEPLOY / ACTION; a time limit |
| 11 | ACTION | `OnCommand`, `PathFollowTick`, BREACH | the action's anim or its valve |
| 12 | PURSUE | `HandleEvent`, `AttackTick`, RUSH, `CTPursue`, GOTO (option 0x100) | its timer, the target lost |
| 13 | ANIMATE | GRENADE, a script | the anim |
| 14 | CQB | `SensorPreTick` | 2.5 s after the blow, 1 s without one |
| 15 | FLEE | `DoReaction` | the route's end; no region: a new reaction, then cover for 5 s, or 3 s. A target it sees but no cover: it asks again each frame until the target is no longer valid (target) |
| 16 | PATHRECO | `CheckStuck`, `PathFollowTick` | its phases; more than 15 tries |
| 17 | RESCUED | `CSealCtrlAi::PostTick` (0x2ad988, `SetAiState`) | its route or time |
| 18 | SUSPENDED | `SetAiEnabled`, `SetSnoozing`, `AnimSignal`, RESCUED | a pop by who suspended him (`SetAiEnabled(true)`, `SetSnoozing(false)`) |
| 19 | SHOTAT | `CSealCtrlAi::Tick` | hidden, or dodged (2.5 s) and back; a reaction at once |
| 20 | RELOAD | `AttackTick` | the reload's end (`PostTick`: the weapon ready again) |
| 21 | NOAMMO | `AttackTick` | the box taken; nothing found: no SEAL gives up, a SEAL asks again (target) |
| 22 | PICKUP | `SensePickup`: `CheckAmmoPickup`, `CheckWeaponPickup`; a script | the pickup gone, no way, 3 s after it |
| 23 | HOSTAGE | `PushHostageState` | nobody: base of a hostage. FOLLOW goes over it |
| 24 | PLAN | `PushPlan` and its kin, TARGETING | the way found (AIRES_ROUTED), walked, or failed. A path that never leaves the queue would hold it: the planner always answers (`stage4-zAI.md`) |
| 25 | EVENT | `HandleEvent`, `OnSeeCorpse`, `SensePickup` | pops itself in phase 9; `m_time` |
| 26 | TARGETING | `AttackTick` | `m_time`, or no target for 3 s |
| 27 | GRENADE | `SensePickup` | its anim and dodge |
| 28 | STUNNED | `OnStunDamage` | the anim, or its time without one |
| 29 | RUSH | `DoReaction`, a script | the seal dead, gone or of his team, `m_time`; else PURSUE goes over it. Phase 0 waits for a place among `g_RushMax`: `OnSignal` gives each place back |

`CAiSUnknown` (0) is never pushed; it answers for an empty stack.

**Shown by running: an enemy who hears steps goes to look.** An ENTITY event through `HandleEvent`, the real stack, `Signal` and up to 90 frames of `StateTick`, on both sides: 600 events, 49 taken, 0 differ. 15 of the 49 lives last 60 frames and more; phases look (1), wait (7), plan (3), there (5), wait (7), the look on the event (`AIL_EVENT`) in all of
phases 3 to 8. 18 ended with their first Tick, on both sides, all because the time given to the event was used up or the target was seen (option 0x10), none because of `m_setup`.

## Which data it can load

- Responses (`g_ResponseAnims`, `PickRandomResponse`): the anim types of SOCOM 2 (`AnimTypes`, `-1` where the data has none). With SOCOM 1's data they are not there: an AI who hears or sees something reacts without the anim, and the state goes on at once. The same for "Surrender loop" and the cower and cough of a stun.
- Groups: SOCOM 1's data has none. Six `ai::GROUP` records are in SOCOM 2's.
- Turrets: roles and "usevehicle" stand in SOCOM 2's AI parameters and scripts only.
- The numbers of states in compiled scripts are SOCOM 2's.

## Interim

Nothing of this part. Its last points went with the turning round ("The turning round" below).

## The turning round

All states answer in SOCOM 2's sense since then, those of `seal_ai.cpp` too. Every answer of a `Tick` and a `PostTick` in `src` and `port` was looked up: only `CAiStateStack::Update` (0x32bff0) reads them, and `m_popped_result` hands the last one on. With it, by the target's instructions:

- `CAiSAction` in SOCOM 2's shape (0x3243c0, 0x324c80): it walks to the stand place, looks along the action's direction, then plays the anim or runs the valve.
- GRENADE: the look behind the thrower and the way behind cover are plans on its own stack. DEPLOY, PURSUE, ANIMATE and RESCUED only change the answer.
- Gone: the state 30, RESTRAINED (`CAiSRestrained`) and CORPSE; the events 14 and 15; the valves "holdfire" and "shotat" with `SetHoldFire`; the line of sight an event asked for (`SensorTick`'s block, `RegisterCanSee`, three members, SOCOM 1's `ComputeLineVisibility` between two cells with its
  records); `InitAvoid`. `HandleEvent` (0x32d070) calls `CAiEventQ::Create` at 0x32d34c, its only caller, and drops the answer; a handle is the id alone.
- Called now: `AcquireResponseHandles`, `ReleaseResponseHandles`, `CAiGroup::ResetIds` and `DeleteAll`, `SetGroup(NULL)`, `CheckUseVehicle`, `PushHostageState(3, 0)` for a network game's hostages, `SealJoinUnit` with unit 17 tested for NULL (0x2b0cd0).
- Found by the test with missing points: `SetAimPointW(NULL)` (0x340c90) aims straight ahead (0, 0, -1), ours aimed at nothing (0, 0, 0). Corrected.

## Guesses

Names of my own; the ones of the map and of `approved-names.tsv` first.
- `seal_airesponse`: `g_ResponseSounds`, `RESPONSE_TYPE`, `g_ResponseAnims`, `g_ResponseAnimsInit`, `hideTime`, `reloadTime`, `g_HoldLook`, `coverIgnoreBlocked`, `cautiousSpeed`, `investigateSpeed`, `investigateLimit`, `investigateDist`, `arrivedScan`, `arrivedTime`, `fleeProximity`, `g_OpenCellDepth`, `stepBack`, `stepBackTime`, `maxTries`, `g_RushMax`, `g_RushCount`.
- `seal_aistate`: `moveSpeed`, `runSpeed`, `stealthSpeed`, `arriveScale`, `SetPhase`, `EndTick`, the members of `CAiSPlan`, `CAiHidePlanner` and the leash. `seal_aievent`: `courageDrop`, `courageDropNear`, `courageDropHidden`, `seeEventChance`. `seal_aigroup`: `m_current`, `m_dt`. `seal_aiscan`: `swingScale`, `firstSide`, `scanHeight`.
  `seal_aifollow`: `goalLift`. `seal_aiturret`: `useVehicleRange`.
- What several rows of the map have as "a function of the same name" was paired by its instructions; no pair was found wrong.

## Quirks of the target kept in the source

- A state may pop itself in its Tick (EVENT). The target goes on with the freed one: it reads its `m_result` and `m_setup`. The port counts the time, answers 0 like the target and stops there.
- `DismountTurret(false)` is refused while he still steps up to the gun. If his use time runs out in that second, the state ends and he stays on the gun until he dies or is knocked down (no gunner without a time; seen in the runs on both sides: eight of 660 stories). One who is covered by another state then goes on: his state comes back, finds him mounted, ends and dismounts.
- In a network game `UseTurret` answers yes when it has only asked for the turret (`RequestTurret`): the state is then in its phase on the gun without a gun, until its use time or, without one, until another state covers it.
- PICKUP: `PickupObject` answers yes for a live grenade only, so anything else is taken again in every tick until it is gone.
- PATHRECO with no open direction walks to the word before the array. HOLD's phase 8. GOTO ends when the unit points.
- The members 0 and 1 of a group are written through NULL when they get a place before a third one is there (the port makes room). One without a place of his own goes to cell 0.
- `CTState` pushes USEVEHICLE and then calls `UseVehicle`, which pushes it again: the lower one ends when it comes up.
- A wall makes one hear better: the scale is put on the distance. `DrawDiamond`: two of the four sides are the diagonals. The line to a follower's goal starts and ends at the same point.
- `LookAtCell` for one's own cell and `SetLookTarget` for no entity look at nothing and answer yes.
- After a new plan is pushed the target asks the type of the top and writes through NULL when it is another; ours does not ask.

Port only: no map, no unit, no control, no valve where the target reads through NULL (each place says so); FLEE goes to the cover it found (the target to a word of the stack that nobody set).

## Touched outside part 8

- With a mark: `seal_aifollow.cpp` `Tick` (the sense, the line to the goal), `seal_tasks.cpp` `CTState::Tick`, `CTGroup::Begin` and `Tick`, `CTMacro::Tick`.
- Without: `seal_command.cpp` (HOLDPOS no longer pops to RESTRAINED; OVERWATCH pushes its plan), `seal_body.cpp` (`RestrainBuddy`: `CanRestrain(3)`, `PushHostageState(3, 0)`, `SetCaptor(this, true)`), `seal_control.cpp` (`m_scan_angle` in the constructor),
  `seal_sensors.cpp` (`CAiGroup::TickAll` in `PreTick`, 0x303cd4), `orders.cpp` (the orders to surrender and to get down are voices, with `m_userdata` GENERIC), `zrender.h` (`CStack::Top`).
- `zai.h`: the states' classes, `CAiState::RESULT`, `STATE_PLAN`. `zseal.h`: `CAiGroup::AddAnim`, `m_scan_angle`, `HandleEvent`'s second argument, `HandleHeardEvent`, `GetHearingAttenuation`, `ai::IsLineTypeOn`, `SetLineColor`, `UseVehicle`, `UseTurret(CEntity *)`, `CSealStats::m_num_hostages_restrained`.
- `seal.cpp` (`ExecuteAction_ApplyRestraint`): no count any more; `CAiSHostage::Tick` counts it (0x33516c), once at each restraint.
- At a restraint the team valves are no longer counted anew and `m_noshoot` stays (the target does both when he surrenders).
- With the turning round: `seal_ai.cpp` (above), `seal_sensors.cpp` (`SensorTick`, `PreTick` asks `GetGroup()`), `seal_command.cpp`, `seal_tasks.cpp`, `seal_unit.cpp` (`m_hold_fire` written in place), `seal_body.cpp` (comments), `zAI/zai.h`, `ai_events.cpp` (two names, `Create`), `ai_maps.cpp`
  (the old line of sight), the test hook `win/hook_win.cpp` (HOSTAGE for RESTRAINED).

## Checks

All tests run both sides in the emulator and compare the raw words of the seal, the controller, the states with their stacks, the units, and what the stand-ins were called with. The source is the one after the turning round; where it is older it says so.
"Real" are the functions of parts 3, 7, 8 and 9 on both sides in the lives, the events and the ways; the anims, the path's search, sounds, the maps, the kit and the network are stand-ins there.

- **Lives of states** (`s8`): a state is pushed by `PushAiState` with drawn parameters, 10 to 70 frames of `StateTick` with other states pushed over it and popped, the world changing between (place, target seen, path done, the shooter dead). 250 over all states, then 50 for each of 25 states, 120 for RESCUED and BREACH with a unit 17: 0 differ, no float differs.
  About one in ten stops on both sides at the same place, where the target reads through a NULL (a valve, an action, a unit the test did not give); of RESCUED and BREACH one in three.
- **A hostage told to hold** (`q8 hold`): the whole frame (`PreTick`, `Tick`, `PostTick`). The order puts him in HOSTAGE, kneeling (2), and he stays there, looking round (5), for 12 seconds; FOLLOW takes him out of unit 17 behind the player; in the zone he is RESCUED and back in unit 17. 40 stories, 0 differ: 38 held, 25 went the whole way, the others stopped on both sides at a cell whose
  action the test's map does not have (0x2a7420). HOSTAGE stays below FOLLOW for good, in the target too.
- **From restrained to rescued** (`q8 tied`): `PushHostageState(3, 0)`, `SetCaptor`, up from the ground, then the same way. 40 stories, 25 whole; one differs, in the last bit of one throttle (7.5e-9 of 0.079).
- **Hit, stunned, killed, brought back** (`q8 hit`): `OnWeaponHit`, SHOTAT, `OnStunDamage`, STUNNED, `OnDeath`, `PostMortemPreTick`, `InitAiBrain` with `m_has_respawned`, 20 frames. 40 stories, 0 differ (largest 6e-8), 35 whole: the stack is empty when he is dead and when he is back.
- **Events** (`s8`, EV): `HandleEvent`, the real stack, `Signal` and up to 90 frames. 700 events of all types, 40 taken, 0 differ; 19 of the 40 lives last 60 frames and more, the others end in a phase of their own. An ENTITY event is an enemy who hears steps: see above (600 more before the turning round). 150 lives of EVENT with other states over it: 0 differ.
- Single calls (`t8`): each function of the eight files, 60 stories with missing points and places drawn too, and before the turning round 100 to 200 without: 0 differ but for `StateTick`, where a state that popped itself is written to by the target (below, two of 60). ACTION, DEPLOY, GRENADE, ANIMATE, PURSUE, RESCUED with every phase drawn, 200 to 300 stories each, once more with missing points, and `SetUnderFire`, `ReleaseDatabaseHandles`, `UpdateEventMask`: 0 differ.
  Not reached by anything: the calls at a fraction of an anim in `CAiSAnimate::Tick` (0x29c450 to 0x29c504; only GRENADE's phases 4 and 5 hang one in, and nothing chooses those) and the four callbacks of GRENADE; read only.
- **The gun** (`m8`): `CheckUseVehicle` or `UseVehicle`, the way, the real `UseTurret`, `MountTurret`, `DismountTurret`, frames on the gun, another state over it, the time out, his death. 660 stories, 0 differ: mounted 96 times, covered on the gun 26 times, dismounted 37 times, dead on it 31 times, each time the seal is off and the gun free afterwards.
- **A restraint** (`r23`): `CanRestrain(3)`, `PushHostageState(3, 0)` and what `SetCaptor` writes, over HOLD, FOLLOW, SURRENDER and HOSTAGE, then up to 120 frames, a FOLLOW over it, a second try. 240 stories, 0 differ: 189 restrained, each counted once for the captor (`+0x26` 150, `+0x28` 39), a second restraint refused.
- **The leash** (`l8`): `StateTick` and `UpdateStackFlags` with HOLD or GOTO outside the radius, about a point and about an entity, 200 and 150 single calls; 200 lives of HOLD, GOTO, SHOTAT, FOLLOW and RELOAD on a leash. The lives: 0 differ. The calls: he is taken back, FOLLOW is pushed behind the entity, the flag goes. A hostage's change of teams: 150 calls with drawn masks (before the turning round), 0 differ.
  In one of the 350 calls something differs: EVENT was drawn into the stack of another state, where no code puts it, and took its owner with it (the target goes on writing into the freed states).
- **`CAiState::Create`** (`c8`): every number from 0 to 30 with three patterns of memory: number, table, every member: the same. The planners of the three `PushHidePlan`: 293, table and members the same.
- Groups (`g8`, before the turning round): stories of `Create`, members, entries and up to the group's end, 0 differ but for the documented guard (the target writes through NULL there).
- Memory of the states full of 0xcc or 0x33 before the constructor (`UNS`): words the target leaves as they are and ours sets to 0 (`src/` has them in the constructor; the word is in brackets where somebody reads it before a write):
  all states `m_result`, `m_unk_18`, `m_unk_18_0`, `m_stack.m_result`, `m_stack.m_time`; AVOID its goal, `m_dir`, `m_timer`, `m_unk_28`; FLEE and NOAMMO and USEVEHICLE `m_loc`; FOLLOW all of its members but the options (`m_timer` is counted down from what is there: target); GOTO `m_unk_70`; HOLD `m_anim`, `m_lookPos`; RELOAD `m_evade_loc`, `m_old_stance`;
  SCRIPT `m_response`; SHOTAT `m_anim`, `m_moving`, `m_pos`, `m_shooter` (`m_pos` is read at the first frame; its pusher `CSealCtrlAi::Tick` sets it, a bare push does not).
- Set by the tests on both sides, not by the game: he never snoozes or sleeps in the ways, the zone is there and the last path done when the story says so; `ftsGetPlayer` is one seal; `expf`, `acosf`, `asinf`, `atan2f`, two vector functions of the SDK and the compiler's `double` helpers are the host's.
  `ai::AddNoise` (sounds heard at a distance) and `CSealStats::Rescue` are counted by their call only. Never compared: a turret's own code (`gamez/zVehicle`), the anim system, sounds, the kit, the network.
- **Controls**: each instruction that decides, computes, loads or stores and was reached was altered in up to three ways, with the seeds of the run that reached it. The eight files (before the turning round): 11896 instructions, 9227 noticed.
  The converted functions of `seal_ai.cpp`: 1926 instructions, 1402 noticed (ACTION 394 of 488, DEPLOY 315 of 471, GRENADE 272 of 396, PURSUE 179 of 241, RESCUED, ANIMATE, GRENADE's `PostTick`, `SetUnderFire` and `UpdateEventMask` 242 of 330). The quiet ones were sorted by their instruction:
  the target itself stops (no notice by the rules of the test); registers saved and restored; the address of a global object whose member is called, of a local that is only handed on; a value moved to where it is already, bits set or cleared that are so already, a word taken twice; masks above the 32-bit word (`li -1; dsll32`); the low halves of float constants (inside the tolerance);
  values written again before anybody reads them (`ClearLook` in the ends of states, the table of `CAiPlanner` before `CAiHidePlanner`'s, the leash's place where only "is there one" is asked); limits that no drawn value lies between; branches whose two ways meet again (`CAiSRush::OnSignal` 0x336d98); guards of static data already made; a result nobody reads.
  In GRENADE besides: phases 2, 4 and 5, which nothing chooses in the target (the going for the grenade, the fuse, its limits; 38 of the 124 quiet ones), and how far to run, a limit in cells for the plans: of ten of these instructions the lives notice six; not the margin of two cells (0x29ce3c, 0x29ce4c), nor 0x29c988 and 0x29ca5c. By reading: such a limit shows only where a cell lies between the two values. In `UpdateEventMask`: the lists of types, made once per run; the masks themselves are compared.
  Two groups were quiet because the comparison did not look: the object `CAiState::Create` answers and the new planner. It looks now (`t8`, `c8`): of these four functions 456 were altered; quiet are, but for the kinds above, the bound 0x1e of the jump table and three sizes handed to `new` (compared with the layout).
- `sweep.sh`: 18 directories, 185 units, 0 fail. `literals.py`: none off. Every member with an offset against the compiler's layout: nothing new to explain. Strings (`strcmp`, before the turning round): two lines, `Create` and `__sinit_seal_aistate`, both words of the type records whose pointers happen to read as text; no text differs.
  `srcmarks.py --all`: 0 findings in both lanes; `--check gamez/zSeal` with a temporary row: 393, all of them rows of `seal_ai.cpp` or uses of a removed function's name by another function (see part 7). The hooks compile with and without the trace but for `hook_spawn.cpp`, which reads two private members of `CDynTexList` (not of this module).

## Open points

- Not run in PCSX2.
- `seal.cpp` 4333 still says that the levels of `CAiStuck` are SOCOM 1's; they are SOCOM 2's now and the test there is right (part 3's comment).

# Part 9: the units, the player's control, the senses, an AI's target (`seal_unit`, `seal_control`, `seal_sensors`, `ai_target`)

Second agent (part 9, 2026-12-24): no difference in the four files. Two faults at the seams, read, both corrected: the HUD's list of actions ends at 17, so C4, the turrets and the victory dance were never selected and the button could not do them;
and a player killed in first person had the opacity 0 already (the interim hiding), so his fade never started, the next zoom step made him opaque, and he could not have come back in a net game (`SetCurZoomState` starts the fade then).
Read whole beside the target: the player's `PreTick` with the 69 instructions no test reached, `OnActionButton`, `PerformProximityActions`, `TickAimPitch`, the unit's `IssueCommand`, `Tick` and formation, both `ComputeVisibility`,
`SealAiPostTick`, `CAiTarget`. Run with fresh seeds: all six tests, 0 differ. Read only: dead, menu open and controls off in the sequences. Not compared: every caller of every changed function, the sizes of the net messages beside the order's.
A pad that reports no pressure gives no change of stance by TRIANGLE, in the target too.

Joined with part 7 (2026-12-24): `PlayAiSound` answers and takes event and chance in both controllers; `m_vissens`, `diCount`, `PerformCollisionActions` and the parameters set twice are gone; a throw's pickup goes by `SetPickup`.

Map rows of the four files: 131 deviating functions, 94 new, 19 exact, 35 removed, and their data. Every deviating and new function was read in the instructions of `s2_proto.elf`. Ghidra read-only.

## What SOCOM 2 changed

**The player's buttons** (`CSealCtrl::PreTick` 0x2d01d0).

| Button | SOCOM 1 (what ours did) | SOCOM 2 (what ours does now) |
| --- | --- | --- |
| Action | what the reticule or the surroundings offer, short or held | the same; new: C4 (18), man a turret (19), leave it (20), the victory dance of a network game (21); a node's action also asks for the team and `IsAvailable`, or opens the orders menu; nothing for 0.75 s after a menu |
| Action held, pad left / right | anim commands 3 / 2 | the same |
| Jump | a jump unless the HUD's first action is selected | gives way to the reticule's action (13), the satchel (17) and the MP bomb (7), and asks `CanDoAction(11)`; shared with Action as before |
| TRIANGLE | one click a stance down, two up | by pressure. Light (under 0.3, when it is let go): stand to crouch, crouch to stand, prone to crouch. Hard (0.3 or more, at once): stand and crouch to prone, prone to stand; standing and running he dives (`CanDiveToProne`) |
| pad up, down | zoom in, out | the same (behind a turret's thermal scope the new state 2) |
| pad left, right | peek by pressure | the same |
| Reload | `Reload()` at once | `SetReloadDelay(-1.0, false)`: after the character type's delay, in place of a running one |
| Fire mode | the next mode | a double click, or 0.4 s held (`HandleFireModeButton`, new); with the option `bFireModeSwapped` at once |
| Swap weapon 1, 2 | the stored slot | only a slot that is there and may be chosen, else the error sound; the second not when the option gives the button to the voice |
| Aim mode | let go with the stick at rest: the pitch goes back to the middle | the same |
| Fire | trigger; for a grenade the power of the throw | the same; the power is cleared when the throw is over |
| sticks | throttles 0 to 2, pitch | the same without `m_movespeedmod`; the pitch's speed goes to throttle 3, and a mounted seal's own pitch stays |
| nothing for 60 s | nothing | his unit asks what the matter is (`CHRSND_PLAYER_IDLE`); not in a network game |

`SetControlsEnabled` (ai::STOPALL) switches `PreTick`, `Tick` and `PostTick` off. In a network game a dead player who may come back fades out in 10 seconds (`OnDeath` 0x2d2d80: `SetFade(0.0, 0.1, 2)`; the button brings him back once he is at 0, `PostMortemPreTick` 0x2cdee4). The writes at 0x2d0cb0 and 0x2d0d14 are not his: they are
the carried body's, hidden while the carrier looks in first person. A player who falls out of the world goes back, stands still while the cable is out, and is faded in when he comes back (`m_recreated`).
`TickVictims` and `TickPickups` look through the whole list and keep the nearest. The limits of the prone aim tilt with the ground. A flash bang gives an animation, not a flash of the HUD.

**The units.** 196 bytes. An order carries its `FT_TARGET`; the pointer that goes with it (an action's node, a point) is kept in the unit (`SetCommandData`, `GetCommandData`). `IssueCommand` (0x31e080) sends the radio units of a network game to `PlayCommandMsg` (0x31bd30). ACTION is one AI's, also one of a unit below; REGROUP makes Able follow
and Bravo take the end of the player's trail; one BREACH. Unit 18 holds the other escortees (team bit 0x40000).
The formation is the unit's: `RefreshFollow` (0x320410) gives each follower the next place (`GetFormationOffset` 0x3205e0) when somebody joins, leaves or dies; `SetFormation` only says "follow". `Notify` goes to the whole tree from its top unit, with a new message 4 (go after this one). `PlayUnitResponse` (0x31fc90) takes a chance and draws among all members, those
of the units below included, and answers. A member's death in the units 1 to 3 is called out by any of the three. A new unit's two pointing directions are (0, 0, -1). The spoken confirmation is named by the leader's handle, the order and its target.
A node's action has its direction the other way round (`CanUseAction`, `CanDeployAtAction`, `SetupActionCommand`).

**The senses.** What is seen is a number from 0 to 2 per target (`m_visibility`), at 1 it is seen; it goes up by what the sight line gives per second (`m_aware`, which can be negative: one who cannot be perceived loses 0.15 of what is seen of him per second, a blocked line takes 1 x `visual_sens`; a turret always 0.15). `visual_sens` counts twice, in `SensorTick` and in `ComputeVisibility`, as in the target. `CSealCtrl::ComputeVisibility` (0x33c660) is a function without a receiver now, with `CAiVisibility`'s factors: distance, speed, stance, how well he is seen already, the
concealment of his place (light and cover, once a frame), the cover along the line. Fog, smoke and the viewer's own experience count no more. A turret sees by the same function (`CTurret::ComputeVisibility` 0x33cae0).
How much a target counts is `GetSightingScore` (0x33d150): within 1000, more for an enemy who is hostile or faces him, less from above, negative for a friend. The sight lines come from `CDiPool`, a class of its own with a free list (`ent_dipool.h`).
SEALs also notice an enemy behind them within 100. No enemy starts at a sight any more; every AI calls out each time one comes into sight; an enemy seal turns hostile within 250 when his AI rushes. Nobody is told to step aside from here (`CAiStuck::UpdateSeal` does it, part 7). Pickups are looked for in one walk (`SensePickups` 0x302100): a live grenade, an ammo box or a weapon he can use.
The controller stands before the body in the frame (the table in part 3): `UnitTick` 0.8, `ai_pre_tick` 0.9, his `PreTick` out of `entity_pre_tick` 1.0, his `Tick` at the head of the body's at 4.6, his `PostTick` at the end of the body's at 6.0. He reads the place the node had at the end of the last frame (`m_posW`), never this frame's `dpos` or `m_next_velw`.
The windows that decide who scans, looks around or falls asleep are a task of their own, `SealAiPostTick` (0x302f60, at 10.7, after `ai_post_tick`).

**The AI's target** (`CAiTarget`). No threat, no "reset aim". A shot goes straight or wide: the first `m_miss_count` always wide, the others straight with the probability `accuracy`; a wide one misses by up to 15 to a side and 7.5 to 15 downwards, at any distance. `GetFireAccuracy` (0x300210): crouched 1.25, prone 1.5, moving faster than 25 0.7, times his discipline.

## Which data it can load

- The confirmations: "SND_01_FOLLOW", "SND_01_DEPLOYFRAG" are SOCOM 2's; SOCOM 1's data has "SND_BRAVO_1_WILL_FOLLOW" and none is found there, so nothing is said.
- The persona's radio lines: SOCOM 2 has five more (48 to 52) and five taunts. The flash's anims "blindplayer01" to "03" and the victory dance are in SOCOM 2's archives.
- C4, the turrets, unit 18's hostages, the actions' directions and extra cells: from SOCOM 2's maps, rosters and kits. With SOCOM 1's maps the turned directions send a seal to the wrong side of a door, and (part 7: no `reverse_ladder_dir` any more) of a ladder.
- The senses need nothing new: `SEAL_AI_PARAMS` has its values from the roster or its constructor.

## Interim

- The own body in first person: `SetCurZoomState` (`seal.cpp`) hides it as SOCOM 1 does; what hides it in the target is Apps/FTS's. `DismountTurret` fades the body in (`SetFade`), and with the turret's button that can happen now, so `CZSealBody::PreTick` keeps the player's opacity at 0
  while a fade runs outside third person (one step, marked; read, not run: `seal.cpp` was not in this part's emulator). It goes with the other.
- `CSealCtrl::PlayAiSound` keeps `(sound, bool)` and no answer until part 7 has its three arguments. The body it gets then: he speaks when `chance >= 1.0` or `rand() * 4.656613e-10 <= chance`, `PlayAt` answers, `PostSoundEvent(event)`. `SealSays` (`seal_unit.cpp`) answers true for it; `EnemyCallout` draws against the chance 0 itself.
- `SensePickup`, `CheckWeaponPickup` and `CheckAmmoPickup` write the state's members (7, 8: `SetPickup`).
- The voice channel (`SetRadioChannel`), the turned-off sending in `UpdateLocalSeal`'s second argument, `GetTauntString`: zFTS.
- `sleep_range` and `GetTopUnit` are defined in `seal_ai.cpp` (7).

## Guesses

- Names: `g_bControlsEnabled`, `turn_look`, `use_piecewise`, `aim_recentre_state`, `DumpLists` (0x31cb80, its print is compiled out), the statics of `GetFormationOffset`, `IsHostUnit`, `vis_gain`, `vis_loss_rate`, `diNonVolCountLine`, `behindSquaredThreshold`, `pickupMaxTime`, `flinchTime`, `knownBoost`, `nominal_zoom`, `point_radius`, `miss_width`, `miss_height`, the members of `CDiPool::dir`.
- That SOCOM 2's AI maps have the actions' directions the other way round: read from three functions that all changed alike; shown by the second agent on the maps of mission M51: the 14 door and breach actions of four maps all point away from the extra cells 0 to 2 and towards 3 to 5 (one of the 42 cells the other way, one across). So no guess any more.
- `use_piecewise` (0x5596e0) and `turn_look` (0x5596dc) are switches that nothing sets.

## Quirks of the target kept in the source

- `ComputeVisibility` and `OnSetTargetVisible` stand in two units there and each has its own `diNonVolCount`: the one that is counted is not the one that is asked, so with an answered line `m_dirty_di` is always clear (`diNonVolCountLine`).
- `PushAiState` and `ClearAiState` of a unit never reach the units below. In `GetFormationOffset` the kind of formation is not read, the third and the fourth place are the same.
- An ammo box that he does not want ends the walk over the pickups. `EnemyCallout` without a listener speaks with the chance 0, that is never. `IssueCommand` for a radio unit: a line that an escortee follows is sent twice.
- `TickVictims`: once there is a victim, only live entities are looked at. A turn alone, or a step aside alone, does not count as input for the 60 s.
- `SensorTick` asks whether the target is valid and drops the answer; both screen offsets go to the camera's y; a CLEARAREA answers false.
- Where the target reads through NULL (a missing Bravo or Able, no seal under the reticule, an empty unit) the source says so. Ours tests in `VoiceHandSignal`, in `AddBreachMember` and for the escortee who joins a unit without seals (the target gives the order with a pointer out of the list's end; ours lets him join without one).
- Not kept: `PlayUnitResponse` on a unit without seals divides the draw by 0.

## Where the source stands apart from the map

- 0x31f730 is `CAiState`'s constructor (was paired with `Reset`, which is 0x32adf0) and 0x3209c0 is `CAiState`'s copy (was `BREACH_MEMBER::operator=`): corrected in the map and in Ghidra, 2026-12-24. Still open: 0x521e48, paired with `__RTTI__11CParticleEx`, is the middle of the string "flash_lightmap".
- `CDiPool::Alloc` (0x3007b0) is the free list's own function (its `this` is `m_free`); the pool stands in `ent_dipool.h`, `SetIntersectCharacters` in `zintersect.h`.
- `RegisterCanSee` has a mark `removed` and stays, interim.

## Changed in the layouts of part 1

- `CAiTarget` (+0x30) is one bit `m_targeted` and unused bits, not `m_threat`; its interim `m_reset_aim` and `m_targeted` at the end are gone. This contradicts part 1's layout: 0x33c5a0, 0x33c340.
- `CZSealBody` +0x1058: bit 2 is `m_aim_point_valid` (0x3004b0). `CSealUnit`: the order's data, the refresh flag, the formation. Out of `zseal.h`: the vis map and what filled it, the pressure readings, `PerformCollisionActions`, `ComputeThreat`, the interim orders and `OrderSeal`.
- `ent_dipool.h`: `CDiPool` as SOCOM 2's.

## Touched outside part 9

- `zEntity/ent_dipool.h`: `CDiPool` (above); the marks of its functions stand at the end of `seal_sensors.cpp`. `zIntersect/zintersect.h`: `SetIntersectCharacters` (0x33d8c0), its mark there too. `Apps/FTS/state/st_core.cpp`: the task "ai_posttick" (10.7) is added and removed with the others, as in the target.
- `zFTS`: `CCtrlrConfigs::GetDoubleClick` (0x23d620), `CNodeAction::m_orders_menu` (the constructor clears it; `Open`, which reads the word `tcm`, is zFTS's), `m_open_orders`, the declaration of `GetTauntString`; `AiOrdersPacketHandler` gives the order straight to the seal, without SOCOM 1's point; `IssueCommand` with `TGT_UNKNOWN` for NULL in
  `fts_network.cpp`, `seal.cpp` (two) and `seal_tasks.cpp`. `port/compat/lobby_offline.cpp`: `GetTauntString` gives no text.
- `seal.cpp` (3): `m_movespeedmod` out of the constructor and of `zseal.h`; the interim step in `PreTick` ("Interim"); the comment at `CurrentPickupSecondary` (the controller holds ids in the target too: 0x28a090 and 0x28a0a0 end in `FindNetPickup`).
- `Apps/FTS/game/orders.cpp`: `orders_target` turns the menu's orders into SOCOM 2's order, target and data.
- `zAI/zai.h`: `CAiState`'s constructor sets the new members too (0x31f730; `m_ticked` and `m_unk_0c_1` start as 1 there).
- `seal_kit.cpp`: the detonator asks `AllowCommand` with `TGT_CLAYMORE`; `TickExplosives` no longer clears the trigger power (`PreTick` does, 0x2d13a0). `seal_ai.cpp`: `SetTarget` with one argument; the sum that `GetTimeVisible` was, in place (7). `zVehicle/veh_turret.cpp`: `UpdateTarget` and `SetTarget` with one argument, `Alloc`.

## Checks

- `srcmarks.py --lane apache-proto --check gamez/zSeal`, with a row put in for the run: of the rows of these four files only `RegisterCanSee` (its mark says removed, it stays until part 8). `srcmarks.py --all`, both lanes: exit 0. `literals.py`: 1115, 0 off. `strcmp.py` and `diff4.py` on every function marked "compiler only" or "source unchanged": each difference explained. `audit docblocks`,
  `audit source-trace`, `guard provider`, `audit docs --strict`: ok.
- `sweep.sh`, after the merge of part 3: all 275 units of `src/` compile. Of the functions of zSeal only `GetTopUnit` and `sleep_range` (7) are then without a definition.
- An emulated R5900 (untracked), the target's instructions against our compiled source: bodies, controllers, units, the pool, the pad, arguments, calls and answers compared as raw words. The start-up code of `zMath` and of `seal_control.cpp` runs first on both sides, and the microprogram of VU0 is the target's for both.
  - `seal_control.cpp`: 31 functions, 250 and 250 more seeds each, `PreTick`, `Tick` and `ThrottlesPreTick` also in 40 runs of 40 frames in the order of the tasks with buttons pressed, held and let go: 0 differ.
  - `seal_unit.cpp`: 60 tests of its functions, 600 seeds each, and 40 sequences (2262 steps: join, die, revive, orders, messages, ticks): 0 differ but where the target reads through NULL or takes the first seal of a unit without seals (`TickAll`, `IssueCommand`, `VoiceHandSignal`: 1 to 3 cases of 600), and ours answers.
  - `seal_sensors.cpp`, `ai_target.cpp`: 37 functions, 400 to 600 seeds each in four runs; `PreTick` with up to 28 seals round about the player, 520 cases, 605 put to sleep or woken; `CheckLineOfFire` with others near the line, 400; and 60 runs of 60 frames in the order of the tasks (25200 steps; 85 times into sight, 112 out of it): 0 differ but
    `ComputeVisibility` for an entity that is no seal (2 cases): the target leaves the stance factor unset there, the port sets 1.
  - Tolerance: none in the last runs but for `GetSightingScore` and `ComputeVisibility`; largest difference 2.1e-07.
  - Constructors on memory filled with four patterns. `CSealCtrl` and `CSealCtrlAi` make the writes of the target; ours also clears the unused half of `m_scan_angle` and three spare bytes each of `m_visrange`, `m_aware` and `m_targetThreat`. Set by neither: `m_look_timer`, `m_look_mode`, `m_look_type`, `m_look_data`, `m_look_data_mdir`, `m_look_bias`, `m_look_flags`,
    `m_fov`, `m_fovtan`, `m_fovcos`, `m_throwwait`, `m_HudUpdateViewCone`, `m_goal_dir`, `m_goal_pos`, `m_remote_goal_pos`, `m_remote_goal_quat`, `m_camState`. Of these ours could read before it writes: `m_look_bias` (`seal_aiscan.cpp`; part 8). `CSealUnit`: the target leaves both `start_turn`, the order's data, the refresh flag, `m_ambush_dir`,
    `m_follower_is_pointing`, the valve and its channel as allocated; ours clears them. `CAiTarget`: `m_vec` unset on both, `m_target.m_aware` in the target only. The pool: every member.
  - Controls: each instruction altered, with the seeds that reach it. Not noticed and why: addresses of locals; reads and writes of flag words that the next step repeats or whose bits are set already; calls whose answer is dropped (`GetPosW`, `IsTargetValid`, `DumpLists`, whose print is compiled out); operands that are 0 (`CPnt3D::zero`, x and y of `unit_nz`); the
    nearest hidden enemy's score in `SensorTick`, kept and never used; its factor for as many friends as enemies, where the goal is cut to 0 anyway; the arc cosine's limits, never reached by a unit vector. `CTurret::ComputeVisibility`: every one noticed. In `PreTick` of the player 135 of 909 are left, most of them conversions and flag words; read, not run, are its
    69 instructions that no seed reached (the network game's fall, the cable).
  - Faults of ours that the tests found, corrected: the units' two pointing directions start as (0, 0, -1) (`unit_nz`, SOCOM 1: `unit_z`); the escortee who joins a unit without seals; the bits a breach member copies; `EnemyCallout`'s draw.
  - Switches were drawn on both sides, so that both ways run: `use_piecewise`, `turn_look`, `m_bobbing1stperson_enabled`, `ShouldConfirmVoiceCommands`, `bgAutoMessagesOn`.
- Stand-ins on both sides, so not tested: what other files do (`PlayAiSound`, `PushAiState`, `PopAiState`, the kit, the anims, the pickups, the sight lines through the world, the light, the AI maps' line, the statistics, the voice, the network messages); `IsTargetValid` answers by a drawn value in the unit's tests. Not compared (interim): `m_ticked`, `m_unk_0c_1`, `diNonVolCount`,
  the setup of a pushed GRENADE or PICKUP state (its pickup is). `GetGroup` answers from a drawn word, `TickAll` does nothing.
- Test hooks, with and without trace, against the start commit: `fireteam/hook_fireteam.cpp` (108, 115) and `win/hook_win.cpp` (925) no longer compile, `IssueCommand(.., NULL, false)` takes an `FT_TARGET` now (`TGT_UNKNOWN`); `spawn/hook_spawn.cpp` failed before. Repaired when the parts were joined, with `combat` (part 7's `SetDoReaction`) and the wrap of `GetSealByIndex` in `hud`; `actions` only waits for a real press. These compile and no longer reach what they were made for: `hud/hook_hud.cpp` (61) wraps `GetSealByIndex(unsigned)`, now `(int, int)`;
  `actions/hook_actions.cpp` (574) presses TRIANGLE without a pressure. To be looked at when they run next, as they use members whose meaning changed: `actions` 598 (`m_goal_pos_valid`), `leftovers` 153, 314 to 345, `pickups` 432, `hook_pickstance` 451 (`m_victimbody`, `m_corpsebody`), `combat` 459 (`SetTarget`).

## Open points

- Not run in PCSX2: this part links only with part 7 (`sleep_range`, `GetTopUnit`).
- Not written, other modules': the orders menu's readers of `m_open_orders`; `CNodeAction::Open`'s word `tcm`; the bit 6 of `CZSealBody` +0x1059, which `UpdateRollandsUnitStuff` (0x2352a0, zFTS) sets.
- `InitAvoid` (`seal_aistate.cpp`) has no caller left here; the target has none in these files either.
- SOCOM 1's `CAiMaps::ComputeLineVisibility` between two cells (`ai_maps.cpp`) has only `HandleEvent` left (8).

# Part 7: the AI's controller (`seal_ai.cpp`)

Second agent (part 7, 2026-12-24): no fault. Sequences with fresh seeds on the tree joined with part 9 (walk, noturn, evasive, look9, order, stop, seal, wall, enemy, ladder, follow): 0 differ. Seven functions differ in single calls, each by a marked interim step or by a member of the port: `CAiSGrenade::Tick`, `SetAnimSet`, `PreTick`,
`InitAiBrain`, `Initalize`, the constructor (`m_ladder_flags`), the destructor (`m_event.m_bits.m_vec`). Not run: a door in a sequence, the skill levels.

Joined with part 9 (`fa26c9dc`, 2026-12-24). The sources are those of `544b21ad`; `get_valve` and the mark of `UpdateEventMask` as corrected in `42349faa`.

Map rows of the file: 146 deviating functions, 73 new, 25 exact, 33 removed, and 577 rows of data. Every deviating and new function was read in the instructions of `s2_proto.elf`. The functions of `CAiSAction` that stand in this file belong to
`seal_aistate` (part 8) in the map and are untouched. Ghidra read-only.

## What SOCOM 2 changed

**Sleepers.** An AI with a region to sleep in sleeps until a seal of the given teams is in it (`CheckSleep` 0x2ab3b0); a third window (`sleep_range`) goes through them, five a frame. While he sleeps or snoozes his collision bits are off, and his states hear of it (signals 5 and 6). A suspended AI runs its later
ticks only while the AI is switched off as a whole (`!aiEnabled`), without a question for its ground.

**Team-mates and enemies.** The team-mates are `able2`, `bravo1` and `bravo2`; they get a flashbang and the items 128 and 127, are no longer invincible, stay within 300 of the player, and slide down ladders. One whom the player has hurt too much (130 points; a hit counts 60) disowns him: the player loses his teams and his unit hears of
it (`DisownPlayer` 0x2a1df0). An enemy who dies unaware fires a last burst in 15 of 100 deaths, a team-mate leaves his satchel.

**Walking.** `SetPathSegment` (0x2aa3c0) keeps the straight way to the next point, `PathFollowTick` walks on it. The throttles come from the distance by a damped rule (`SteerForward`, `SteerSide`), without slowing into turns; the turn is `ComputeTurnThrottle`'s. Only forward and side are ramped, by rates of the mode (`UpdateThrottle`).
Side steps under fire (`GetEvasiveStrafe` 0x2a8940), a push away from walls and other seals (`m_fudge_goal...`), a speed that is limited to 0.12 with a bored anim set (`SetSpeed`, `SetAnimSet`). `CAiStuck` has three levels now, 1 another seal, 2 a map cell, 4 a wall, and one limit from 4 s at rest to 0.5 s at full speed.

**Firing.** `ComputeFireParams` (0x29f8f0) works out look, aim and accuracy for every kind of shot. `AttackTick` lost the spray (`SprayTick` 0x2a53b0) and got explosives: an enemy throws or fires one once in 12 s at most, 25 of 100 times (`ChooseExplosive` 0x2a4e70); a target to be taken alive is called at and gets a flashbang. Hold fire is a bit.
The weapon is never a thrown item, a launcher or a satchel. No bursts for pistols and shotguns.

**States here.** GRENADE: only running away and hiding are left. PURSUE: the spots to peek from by `FindPeekLoc`; the side to peek stays when none is found. DEPLOY: the times 4 s after a throw and 3 s after a shot, satchels are placed. ANIMATE and RESCUED: the time in the phase, `m_result`.

**Senses and voice.** Awareness keeps its goal at 0.4 from level 2 up; the alarm spreads by how long the buddy has been aware. A reaction can be asked for by number (`SetDoReaction`); the weights follow the friends and enemies within 300. `PlayAiSound` draws a chance, posts the event of a kind with `GetEventRadius`, and keeps the time of every line.

## Which data it can load

`seal_ai.cpp` reads no file, but asks for names and numbers that SOCOM 1's data does not have:
- the anim modes "bored02", "bored03", "suspicious", "ready" and "conversation": without them `SetAnimSet` answers no and the anims stay (`CTSetAnimSet::Tick` then takes SOCOM 1's set by its name, `SOCOM_PORT`);
- the names "able2", "bravo1", "bravo2" of the nodes and of the valves "snd_able2", "snd_bravo1", "snd_bravo2": SOCOM 1's Hutchins, Bailey and Dimone are taken too (`SOCOM_PORT`);
- the voice lines and ".COUGH"; the items 127 and 128, which SOCOM 1's weapon list lacks (nothing is given then); the damage type 26 (gas), the AI parameters of the character types with SOCOM 2's values;
- the skins' hand signals of the levels 2 and 3 are gone.

## Interim, and who ends it

- What waited for part 8 (the answers of the Ticks, the group and response calls, the rush's two words, GRENADE's plans, the hold fire and shotat valves) is in the tree since part 8.
- **Apps/FTS:** `aiDeployList`, which only the orders menu (`orders.cpp`) reads now.
- **Apps/FTS and zFTS:** the numbers of the anchors ABLE and BRAVO in `InitAiBrain`: 10 and 11 in the target (0x2b09f0, 0x2b0a08), 8 and 9 here; all compass types from 8 on move together (part 3's `Interim`).

## Guesses

- The names of the new statics (each says "guess" where it stands), of the members `m_alarm_counted`, `m_seg_dot`, `m_ladder_cell`, `CAiStuck::m_limit`, `STUCK_LEVEL`, `CAiSPathRecover::m_tries`, the enumeration `AI_ANIMSET`; the helpers for what the target has in line (`PassPathPoint`, `SteerForward`, `SteerSide`, `turn_throttle`, `EndStateTick`).
- What `CSealStats::m_unk_20` counts (1 for an AI alarmed for 8 seconds, 2 for one that knows the player for 5): written, no reader seen. What the byte 0x559638 in `OnStunDamage` was for: read, nothing sets it.

## Quirks of the target kept in the source

- `IsExplosiveSafe` (0x2a5070) says yes only for the flashbang: nothing answers yes behind the tests of the others. So an explosive that is asked for by its number is only ever the flashbang, and an enemy's list (`ChooseExplosive` 0x2a4e70) is not guarded by it: there it is "has it with ammunition, or it is safe".
  `ChooseExplosive` reads the place of the target before anything else, through NULL without one (its callers have one).
- `CAiSGrenade::GetProjectile` (in line at 0x29d100, 0x29d2ec, 0x29d868, 0x29d9b4, 0x29da64, 0x29db20) answers NULL for the very pickup that was pushed; the release answered it for that one only. So the four callbacks of a throw back do nothing and no fuse is stretched. Nobody goes for a grenade any more, so it shows nowhere.
- `FindTeammateInRange` (0x2a8cd0) finds a seal that shares NO bit with the seal's teams.
- `Tick` asks for an awareness by `SetAiAware(3.0f, <a pointer's truth>)`: the second argument is a word of flags there.
- `LadderClimbTick` passes a point that `SetAiMode` has passed already; what `SlideTick` stored in `PreTick` is lost in `Tick`; `CAiSPursue::CopyTarget` reads a state of another kind all the same; `CAiSAnimate`: an anim that plays already ends the state at once.
- `SetAiAware(level)` with a level above 4 reads past its table on both sides; every caller passes 0 to 4.
- `get_valve` (0x2b1860) starts at 0, whose name is "error": the valve name "error" is found as valve 0, not refused.
- With no target the AI's `DeployItem` answers yes though nothing was pushed when the state stack refuses it.

## Changed in the layouts

`zseal.h`:
- `CAiStuck`: the levels are 1 seal, 2 cell, 4 wall (`STUCK_LEVEL`; was read as SOCOM 1's 4, 1, 2); +0x0c is the frames since the last report, signed, +0x10 a float, the limit. `UpdateCell`, `UpdatePos` (two forms) and `UpdateSeal` answer bool.
- `CSealCtrlAi`: +0x268 `m_alarm_counted`, +0x430 a `CAiCell *` (`m_ladder_cell`), +0x538 `m_seg_dot` (part 1 took it for a timer). Out: the interim `m_stuckTimer`, `m_last_loc`, `m_pathGoalVec`, `m_pathGoalDist`, `m_pathGoalDot`; `minTurnAngle`, `rateRotateMax`, `get_valve(SEAL_VALVE)`, `GetAiAware(float)`, `CanEngageTarget`,
  `PushEventState`, `SetReturnVelocity`, `GetDefaultRouteBias`, `CEnvironment`'s `GetTerrainMotionFactor`. `AI_ANIMSET` is at file level.
- Other signatures: `PlayAiSound(sound, s8 event = -1, float chance = 1)` answers bool, `PostSoundEvent(s8)`, `SetDoReaction(bool, s8)`, `CreateAiEvent` answers the event, `ChooseLookDir`'s third argument is a word of flags, `SetRoute(const CAiPath &)`, `ComputeAimDir` and `ComputeFireParams` take a reference, `FindPeekLoc` two references, `ChooseWeapon` and
  `DeployItem` answer bool, `ActivateEx` answers bool; the overrides `SetFudgeVelM`, `-R`, `-W` and `ComputeTurnThrottle`; `FindSealInRange` has two more arguments with defaults (interim, part 8). New: `StopAttack`, `CheckSleep`, `SetPathSegment`, `PassPathPoint`, `SetStanceDelayed` with two stances, `sleep_range`.
- `zai.h`: `CAiPath::point` is 8 bytes (`m_angle` and `PortTurnAngles` went); `CAiSPathRecover::m_best_dir` is at +0x13c, `m_tries` at +0x140; `CAiMap::WrapDir`; overrides of `CAiSPursue` (`CanCopy`, `CopyTarget`), `CAiSGrenade` (`SetPickup`, `PostTick`, `CanLookAround`), `CAiSDeploy` (`CanLookAround`).

## Touched outside the part

New and marked: `seal_airesponse.cpp` `IsInEventState` 0x339b40; `seal_aiturret.cpp` `IsMounted` 0x340ba0, `GetAimDot` 0x340bb0, `SetAimDirR` 0x340bf0 (the firing calls them); `zweapon.h` `GetMaxFireMode` 0x2a3c40, `GetSoundRadius` 0x2a3c50. Without a mark:
- `seal.cpp`: the test for a seal in the way asks `STUCK_SEAL`; `UpdateCell(..., 0)`. `seal_env.cpp`: `UpdatePos` with the matrix; `GetTerrainMotionFactor` out, its last caller went.
- `seal_airesponse.cpp`: the stuck levels, `ChooseLookDir`'s flag 4 twice, `PlayAiSound`'s arguments, two callers of `SetDoReaction` (their weights are gone). `seal_aistate.cpp`: the levels, `StateTick` adds the frame to `m_substate_time`, `PlayAiSound`. `seal_aifollow.cpp`: flag 4. `seal_aiscan.cpp`: the names of two look flags ("weaponready" 0x20, "modified" 0x80).
- `seal_command.cpp`, `seal_unit.cpp`, `seal_control.cpp`, `seal_sensors.cpp`: `PlayAiSound`'s arguments; `seal_sensors.cpp`: `PostTick` moves `sleep_range` along, five a frame, and gives a grenade state its pickup by `SetPickup`.
- `seal_tasks.cpp`: `PostSoundEvent(0)`; `CTSetAnimSet` asks `SetAnimSet` for a bored set as the target does (it kept the name before; ends an interim step of part 6).
- `ai_path.cpp`: `PortTurnAngles` out.

## Where the source stands apart from the map

- The block of rows at the end of the file (data and what is in line) is not written yet.
- Templates and one-line functions that our tree has in line or that the compiler makes: 0x298650, 0x2a0e90 to 0x2a0f50, 0x2b2d30 to 0x2b30d0, 0x32afa0; each gets its row in that block. `turn_throttle` holds the body that `CSealCtrl::ComputeTurnThrottle` (0x2aa560) and the AI's (0x2aa670) both have.
- The data map does not know 0x51ed30, 0x5581c0 and 0x558100 as objects, has 0x558164 inside 0x558160 and 0x51ed38 as a row of its own inside `awareRangeMin`; 0x558024 is `hud_scorepopup.cpp`'s there, but `PreTick` reads it (`s_suspended_ticks`). The map itself is unchanged.

## Checks

- Before the join: `sweep.sh` on `gamez/zSeal` 30 ok, 0 fail and on `gamez/zAI` 15 ok, 0 fail; `literals.py`: 1105 words, 0 off; `strcmp.py`: each text that SOCOM 2 changed in these functions is followed. The other directories, the test hooks and the marks of the module were not repeated by this part after the join.
- An emulated R5900 (untracked), the target's instructions against our compiled source: the calls with their arguments, the answer, the objects, the globals and what lies behind the pointers compared as raw words; floats within 5e-6 pass (the largest difference taken as equal: 1.1e-07).
  - Single calls: all 226 functions with code of ours, 150 random scenes each and a directed search for the branches not yet taken, all of it after the merge of part 3; for the 48 that random scenes passed too seldom (the ticks of the states, the path follower, the firing, `CheckStuck`, `OnSeeCorpse`, the look ahead) 250 more
    with values as the game has them. 1401 of their 23198 instructions were never run. Each function without a difference but for these: the interim points (GRENADE's hiding places, `InitAiBrain`'s restrained state, the two valves in `Initalize` and `PreTick`, the speed in `SetAnimSet`), SOCOM 1's names in `SetTeammateSoundValve`,
    SOCOM 1's two event types in `UpdateEventMask`, a mode past the end of `modeRate` (`UpdateThrottle`), a null pointer or a number that is none where the two sides stop or print it differently (`InitAiBrain`, `FindTeammateInRange`), an answer 2 from a stand-in for a bool (`AttackTick`).
  - Never reached: the lines of type 0x20 in `PostTick` (113 instructions, part 8's), the part of the target's `SetAnimSet` in line in itself that no value can reach (54), GRENADE's phases 4 and 5 (nobody plans them) and its ways on foot, the times of a thrown satchel and the laser in DEPLOY, a corner on both sides in `CheckStuck`, the call to one to be taken alive in `AttackTick`, a list of callbacks in ANIMATE and its destructor, the debug lines, and single guards against NULL. Read once more side by side with the target.
  - Sequences of frames, each side on its own state: walking (`SetPathSegment`, `PathFollowTick`, `UpdateThrottle`, `PassPathPoint`, `CheckStuck` in the real order; straight ways, bends, evading, without turning, looking elsewhere, a seal, a wall, a ladder in the way), orders to stop and to change the way, an enemy who comes, is lost and shoots, a follower,
    the state machine with states of its own that push, end and die: walk, noturn, evasive, look9 20 runs each and 12000 frames, order 18000, stop 16000, with the last object: 0 differ (place within 0.05, throttles within 0.001, the calls in their order). A seal or a wall in the way, a ladder, an enemy, a follower and the state machine were run before the last corrections (20 runs each: 0 differ but for 2 of the seal's and 1 of the ladder's, where a compare lay on its limit), and again by the second agent on the joined tree.
  - Constructor and destructor on memory filled with two kinds of garbage: no bit that only the target sets. Only ours sets (before the join), for the port: `m_modeTimer`, `m_idleTimer`, `m_stateStack.m_time`, `m_peek_goal`, `m_eventMask`, `m_ladder_flags`, `m_creeping`, `m_navyseal`, the event queue's distance, the unused bits, `m_group`; interim: `m_holdCover`, the two valves, `m_aiParams`.
    The members of the parameters' part (the leash, the reaction and its kind, the peek timer, the four senses, the trigger) come from `SEAL_AI_PARAMS`' constructor, a stand-in here (part 1's `seal_aiparams.cpp`). Neither gives a value to: `m_throttle_goal`, `m_sleep_mask`, `m_sleep_region`, `m_last_mode`, `m_lastPos`, the masks and flags of `m_stateStack`,
    `m_ladder_cell`, `m_ladder_action`, `m_seg_...`, `m_strafe...`, `m_throttle_anim`, `m_travel_speed`, `m_saved_animset`, `m_aim`, `m_aim_type`, `m_unk_250`, `m_unk_328`. `InitAiBrain` gives them one before the first tick (itself or through `SetAiMode`, `SetPathSegment`, `UpdateAnimSet`, `SetAim`, `EndLadderClimb`), but for: `m_throttle_anim`, which
    `UpdateThrottle` reads first (a chance number is no anim: it is set to none), and `m_unk_250` and `m_unk_328`, which nothing reads. The target leaves `m_ladder_flags` to chance too, and `EndLadderClimb` clears its lower half only: an AI who comes into the ladder mode by the anim alone would get his collision bit and one path point too many from the upper half when he leaves it.
  - Controls: single instructions of the target altered, the same scenes run again and a short search (an exception does not count as noticed): 14495 altered, 10975 noticed, 1167 end in an exception only, 2353 noticed nothing.
    Of the 2353, sorted by what the instruction does: 87 put away a register that the scene's caller does not use, 73 keep an argument in a register that still holds it, 124 build a zero from a zero, 92 the low half of a constant (less than the tolerance), 78 a mask whose changed bit is clear in every scene, 112 the test for an empty stack, whose top reads as no state all the same;
    then in whole functions: the tests in `IsExplosiveSafe` (66: nothing behind them changes the answer, see "Quirks"), the destructors' vtables and part 8's calls (47), `AI_FIREPARAMS::reset` (26: zeros from another place are zeros), the parts that wait for others, whose difference hides the rest.
    The remaining ones (about 1600: loads, stores, branches and constants) were not explained one by one: they were read as groups in the source beside the target, and most stand where the scene has one value only or a later test decides alike. The constructor and `Initalize` are not covered by controls (every scene differs by the interim members); they were compared member by member.
- Faults of ours that the runs found: the switched-off AI's branch in `PreTick`, `GetProjectile`'s test of the id, the times after a grenade that is gone, `CanRestrain`, the number of the map of a spot to peek from; `PathFollowTick` walked sideways with a goal to look at though he did not aim (one "or" for an "and", 0x2a82bc), and `FindEnemyNear` still asked whether he may be shot at (0x2a8fec); `get_valve` refused the name "error".
- Stand-ins on both sides, so not tested: the AI map's questions (`CAiMap`, `CAiMaps`: cells, regions, lines, path plans), the path's own functions, the anims, sounds, valves, the kit and the weapons' data, `CAiTarget`'s sightings, the unit and the groups, the memory and the C library; the functions of parts 8 and 9 (`PushAiState`, `GetAiState`, `StateTick`, `SensorTick`,
  `SetAvoidGoal`, `SetLoc`, the setters of `CAiSAction`, `CAiSEvent`, `CAiSScript`). `CSealCtrlAi`'s own functions are stand-ins where another one calls them, and each was run by itself. Real on both sides: vectors, matrices, quaternions, `IsInside`, `GetMapByLoc`, `IsTargetValid`, `GetPosW`, `CanSeeLine`'s place.
- Calls that are left out of the comparison on both sides: `CAiGroup`'s (`Release`, `ResetIds`, `DeleteAll`), `GetGroup`, `SetGroup`, the responses' handles, `CheckUseVehicle`, `IsLineTypeOn` (all interim), `GetFireAccuracy`, the bases' destructors. The event types SURRENDER and GETDOWN were taken out of our side's masks in the last run (interim).
- Only read: `CAiMap::IsInside` 0x299320 (its body is run where others call it, on a stand-in for the cell), the blocks named under "never reached", `CAiSAnimate`'s destructor, the callers' ways into parts 8 and 9.

## Open points

- Not run in PCSX2.
- What waits for others: under "Interim, and who ends it".
- `s_suspended_ticks` (0x558024: a suspended AI runs its later ticks while the AI is switched off as a whole) and 0x559638 (`OnStunDamage`: a team-mate is stunned too) are read and never written.

