# Stage 4: gamez/zVehicle (SOCOM 2 prototype)

Files: `src/gamez/zVehicle/`: `veh_turret.cpp`, `veh_vehicle.cpp` (new), `vehicle_main.cpp`, `zvehicle.h`. Map rows: 43 deviating, 67 new,
14 removed, 2 exact functions. Written 2026-12-22.

Second agent: 2026-12-23. One fault, corrected: a vehicle threw a character at once; in the target the throw waits for the next hit. No fault in
the module's own functions. Two differences in zSeal's functions that the turret uses, and two in zFTS, are in the list of what is owed.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then compared by an emulated R5900 (see Checks).
Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The roster** (`vehicles.rdr`, `vehicle_main.cpp`). An entry has a type: `character` or `vehicle` names what it is. The starts come from
`setup` alone (`start` and `dir` are gone), and `respawn_setup` gives a second list of places to come back to. Both chosen starts are four bits of
the flag word. A respawning character begins at any of its starts (was always the first). The squad's built-in display names are gone.
352 bytes, was 268. `Load` reads one entry; the walk over the list is in `Open`.

**A person can man a turret.** The tag `MANUAL` makes it his: his controller's throttle turns it, `m_triggered` fires it, his camera hangs on
the barrel's matrix. `IsUsable` (0x3e3180) asks whether somebody is on it, `MOUNTABLE_RANGE` and `MOUNTABLE_ANGLE`. On another console it turns
toward the angles the network tells (`UpdateTurnRates`). A scope, and a thermal one, can be shown.

**Turning.** A turret no longer jumps to its target. It has turn rates (`RATES`), and each tick turns the nodes within the limits
(`RotateYaw`, `RotatePitch`, `BuildMatrices`); close to the target it slows down. An `AUTOSCAN` turret without a target swings between its yaw limits.

**The AI's turret.** It asks for a sight line to every hostile entity in its cone (`UpdateSightChecks`) and gets the answers through the same pool as the
characters (`_diPool`). `CTurret::ComputeVisibility` (0x33cae0) gathers how well it sees each. It fires when the barrel is within 10 to 2
degrees of the target, by `target_discipline` (`GetTurretAimCos`), and the line of fire is free. The valve `turret_holdfire` is gone.

**Definitions.** `CTurretDef` keeps the limits' sines and cosines, the weapon and ammo as ids. The defaults are 60 and 30 degrees (were 179.9 and 89.9).
All turrets stand in a list; `RefillAmmo` gives them their load again. Sizes: `CTurretDef` 412 bytes (was 400), `CTurret` 960 (was 768).

**`CVehicle`** (new, 576 bytes): a node that the animations move, by `ai_vehicles.rdr`. While it moves or turns it stuns the characters of this
console that its box meets and kills who stands inside the box. It also leaves each a throw (`FlingBodyDelayed` 0x2bbc30). Only `FlingBody` (0x2bb6d0)
carries that out, and only a hit calls it (0x2dbef0, 0x2dc498, 0x2e6458): who is run over does not fly, the next round or blast throws him,
unless it brings a throw of its own.

**`CAiVisibility`** (new, `gamez/zAI/ai_vis.cpp`, which this module needs): how well one entity sees another, from six weighted factors:
distance, speed, how well it is seen already, concealment, stance, and the line over the AI maps.

## Guesses

- Every name marked "guess" in `zvehicle.h`, `ent_dipool.h`, `zai.h` and `ai_vis.cpp`: the flags `m_is_ai`, `m_built`, `m_autoscan`;
  `m_thermal`, `m_mount_range_sq`, `m_mount_cos`, `m_lookdir`, `m_respawn`, `m_respawnIndex`, `m_turret_list`, `m_num_turrets`, `m_max_turrets`,
  `m_scan_low`, `m_def`, `m_scope`, `m_thermal_scope`, `m_barrel_mtw`, `m_wantdir`, `m_recoil`; `AI_VIEWER`; the members and factors of `CAiVisibility`;
  `vehicle_debug_mask`; `ENT_TYPE_VEHICLE`.
- `turret_debug_mask` (seven bits) and `vehicle_debug_mask` (five bits set) are read by nothing. That each is one structure is a guess.

## Quirks of the target kept in the source

- `m_pitch` starts as the sine of the pitch. `SampleDynamics` divides by a time of 0 when a manned turret is made.
- `ai_params` gives the view angle in degrees; `Parse` overwrites it with radians.
- `BuildMatrices` does not test the two parts: a manned turret without them would read through NULL.
- `CollideCharacters`: the first character's margin (8, or 12 with a body on his shoulder) serves all others; the root's matrix is used for corners in the box node's space;
  `m_move` is added to the place and the sum not used.
- `AddVehicleImpact` takes eight kinds of stun where seven values exist, as `HandleStunDamage` does.
- A list of more than four starts writes past the entry's four places.
- `CAiVisibility` divides its weights by their sum each time one is made. For an entity that is no character the stance is read unset; the port's
  build sets it to standing (`SOCOM_PORT`).

## Where the source stands apart from the map

- `AI_PARAMS`'s constructor moved into the class (`zai.h`): the target has it in line only.
- 0x1d1d60 is a second copy of `ParseTeamBlock` (0x22bc50, zFTS). The source has one.
- The target's two static unit matrices in `RotateYaw` and `RotatePitch` are read by nothing and left out.
- 0x5d1745 is no object but a constant in the vector's `insert`.
- `CTurret::ComputeVisibility` stands in `seal_sensors.cpp`, as in the target.
- `std::` rows, `__sinit`, copy constructors and vector destructors are made by the compiler.

## Touched outside the module

- `gamez/zAI/ai_vis.cpp` (new) and `zai.h`: `CAiVisibility`, with marks.
- `gamez/zAI/ai_map.cpp`: the mark of `_saturate`'s instance for `u32` (0x1d2520); no code changed. `zai.h`: `AI_PARAMS`'s constructor (see above).
- `gamez/zSeal/seal_env.cpp`: `AddVehicleImpact` (0x2df8c0) and `DamageAllLocations` (0x2e60a0), with marks. Only `CVehicle` calls them.
- `gamez/zSeal/seal_sensors.cpp`: `CTurret::ComputeVisibility`, with a mark, and `viewer_visibility`, the body of 0x33c660, without one: the characters
  keep SOCOM 1's way of seeing. `CDiPool` moved to `gamez/zEntity/ent_dipool.h`; `_diPool` is no longer static.
- `zseal.h`: `CSealCtrl::ComputeVisibility(DiIntersect *, CNode *)` is static; it used no member.
- `gamez/zSeal/seal_create.cpp`, `DoRespawn`: takes the places of `respawn_setup`. The choice among them is SOCOM 1's still.
- `gamez/zFTS/fts_mission.cpp`: `CVehicle::Init` after `CTurret::Init`. `fts_player.cpp`: an entry is made a character or a vehicle by its type;
  `CVehicle::LoadVehicles` after the turrets, outside a network game.
- `zentity.h`: `ENT_TYPE_VEHICLE`. `zbody.h`: `CVehicle` is a friend (it reads `m_state`).

## Owed by other modules

- **zFTS:** the loader (0x22b610) makes turrets in a network game too, on the session's master, unless one is in the list already (0x22b7a0);
  ours has none there. A spawner is made only when `CanLoadVehicle` passes and the name is not the one at 0x5be350 (0x22b86c); ours makes one for every
  recycled entry. `CZTurretState::UpdateLocalTurret` (0x23e550) and the rest of the turret's network state. `PostTick` leaves the call out, with a comment;
  `CreateFromNodeIndex` waits for its caller at 0x23e9d4. `CanLoadVehicle` (0x22b5f0). The target loads turrets and vehicles before the roster
  (0x22b7d0) and reads both files from `data/common/zrdr`. `CMPExitState::Tick` (0x4e3950) calls `RefillAmmo`.
- **zSeal:** getting on a turret: `CanUseTurret` (0x2e2880), `AimAt` (0x340608), `SetRecoil` (0x2b862c), `HasValidTarget` (0x304cdc). Until then nobody can man
  one. `FlingBody` (0x2bb6d0) must carry out and clear the throw that `FlingBodyDelayed` keeps (`m_fling_from`, `m_fling_damage`, `m_fling_radius`);
  until then a vehicle's throw is never carried out. The turret's aim error, `CAiTarget::ModifyAimDir` (0x33bda0): a miss is off by up to 15 units
  sideways and 9 to 18 down at any range, and a shot goes exactly straight with the probability `accuracy`; ours draws an angle (measured: at a range of
  500 with accuracy 0.8, 0.34 degrees on average against our 2.35). The clearness of a sight line, `CSealCtrl::ComputeVisibility` (0x33cc40): smoke
  and fog volumes do not count at all; ours still charge their depth, so they blind our turret. `DoRespawn` (0x2d44c0) by `Randomize`, `GetRespawnName` and
  `GetRespawnDir`. The characters' own `ComputeVisibility` by `CAiVisibility` (0x33c660), where a character's concealment is worked out once a frame.
- **zAI:** `CAiMaps::ComputeLineVisibility` between two points (0x1d6690). The turret takes the one between two cells.
- **zCamera:** the scope of a manned turret (`ShowScopeNode`, `ShowNodes`, from 0x28b934 on).

## Data

The build loads SOCOM 1's data today. Its turrets have none of the new tags: AI-driven, the rates 1, a definition without limits gets the narrower defaults.
Its roster has no `respawn_setup`: an AI that should come back has no place, and its respawns end; and one that respawns may now begin at a place meant
for its return. Nine of its twelve single player missions have such entries. Six of its network maps (mp5 to mp9, mp12) name their places with `start`,
which is no longer read, so those entries have none. SOCOM 1 has no `ai_vehicles.rdr`: without it there are no vehicles.
SOCOM 2's prototype data (read only, one mission, M51) has 36 turret definitions, most of them `MANUAL`, two vehicles (`tank` and `drugplane`, whose `HEALTH` nothing reads)
and a roster of 39 characters without a vehicle.

## Checks

- Emulator (the target's instructions against this source built by the port's compiler, random input, several seeds): 0 differences in every group.
  Definitions and roster: 400 runs a seed of `CTurretDef` and `Parse`, 200 of the two `Init`, 300 of `CVehicleRdr`, `GetTurretAimCos`, `AI_PARAMS::Merge`.
  Turrets: construction to destruction, angles and matrices, aim rates, `Rotate`, `IsUsable`, `Fire`, targets and trigger, sight checks, scan, the
  three ticks. Vehicles: start matrix, life, scans, box collisions, `AddVehicleImpact`, `DamageAllLocations`. `CAiVisibility`,
  `CTurret::ComputeVisibility`. SOCOM 2's own `ai_turrets.rdr`, `ai_vehicles.rdr` and M51's `vehicles.rdr` read the same on both sides.
- The authored functions of the module and the outside ones it needs: 7408 of 7565 instructions reached (97.9%); the rest is mostly padding.
- Stand-ins on both sides, so not compared: nodes, weapons, projectiles, the AI maps and the line over them, cover, light, `CAiTarget`, the seal's
  `FlingBody`, `IsFalling`, `UpdateHealth`, strings, memory, trigonometry, the clearness of a line (0x33cc40). The reader and `ParseTeamBlock` are the target's on both sides.
  The missing call of `UpdateLocalTurret` in `PostTick` is not seen by the test. Library instances (vector) were read, not run.
- Not run by the emulator: the edits in `DoRespawn`, `fts_mission.cpp` and `fts_player.cpp`; compared by reading.
- Literals: 1051 with their word, 0 off (six were off by the last digits and are corrected).
- Every source directory compiles, also the files with a trace with the trace on.
- `FlingBodyDelayed` was read, not run.
- Test hooks: `zvehicle/hook_zvehicle.cpp` is adapted and compiles in all its modes; its turret was written for one that sets its nodes at once
  and has not been run. `spawn/hook_spawn.cpp` fails for an older reason
  (private members of `CDynTexList`).

## Open points

- Not run in PCSX2.
- `AI_LOOKDIR` is read and used by nothing found.
- Whether the target's margin for a carried body is meant for the carrier: the test is `m_state` 9 with `m_carry` set.
