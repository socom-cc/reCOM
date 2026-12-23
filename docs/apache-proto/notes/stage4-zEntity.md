# Stage 4: gamez/zEntity (SOCOM 2 prototype)

Files: `src/gamez/zEntity/` (`ent_main.cpp`, `ent_entity.cpp`, `ent_control.cpp`, `ent_target.cpp`, `pickup_main.cpp`, `zentity.h`;
`ent_dipool.h` is unchanged). Map rows: 70 deviating, 19 new, 12 removed, 29 exact. Written 2026-12-22.

Second agent: pending.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then both sides run in an emulated R5900 (see
Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The class table** (0x553aa0) has 25 slots, was 21. `GetMatrix` is new at +0xc, before `UpdatePosW`; `PostPreTick` is gone; at the
end stand `IsUsable`, `GetFirePos`, `GetFirepointNode` and `GetAimDir` (+0x5c to +0x68). A plain entity answers no to all four.

| | `CEntity` 0x553aa0 | `CZSealBody` 0x5541c0 | `CTurret` 0x555620 | `CVehicle` 0x555690 |
| --- | --- | --- | --- | --- |
| `GetMatrix` | 0x212530 | the same | 0x23e6d0 | the same |
| `UpdatePosW` | 0x2197f0 | the same | 0x3e3300 | 0x3e6f20 |
| `PrePostTick` | 0x21d190, empty | 0x28ef00 | the same | the same |
| `UpdateAiMapLoc` | 0x2194d0, empty | 0x2f03e0 | 0x3e36e0 | the same |
| `IsUsable` | 0x219440 | the same | 0x3e3180 | the same |
| `GetFirePos` | 0x219450 | the same | 0x3e13b0 | the same |
| `GetFirepointNode` | 0x219460 | 0x315090 | 0x3e13d0 | the same |
| `GetAimDir` | 0x219470 | the same | 0x3e13e0 | the same |

**Layout.** 352 bytes, was 272: the ten `CSaferStr` are 12 bytes each. `m_next_velw` moved from +0x60 to +0x64. The new flag
`m_can_be_pushed` (+0xdc bit 7) moves the flags after it by one. The constructor sets it, and `m_check_player_collision` too, which it
left alone before.

**The ticks.** `PrePostTickAll` (0x219ec0) is a task of its own and calls every entity's `PrePostTick`; before, `PostTickAll` called the
first entity's. `PostPreTick` is gone.

**The cached position.** An entity that joins the list, and a placeholder that takes a new slot, call `UpdatePosW` at once. Both
`TeleportTo` end with the virtual `UpdateAiMapLoc`, which has no argument any more. The one with a matrix normalizes the orientation.

**The target lists.** A target is 48 bytes, was 40: `m_last_seen` and one more word are new, and `m_aware` now holds the rate at which
`m_visibility` changes. `CTargetList::AddTarget` (0x21ad50) and `RemoveTarget` (0x21ae60) hold what `UpdateTargetList` had inline.
The next round robin window starts behind the whole widened window, was behind the count it began with. `RefreshAwareCounters` leaves out
the entities of one's own team.

**Pickups.** A pickup has an owner (an entity's id) in place of the 16-bit net id, and `GetId` makes one 32-bit id of the owner and its
number, with and without a network. So `FindPickup`, `NetworkCreate`, `IsNetIdUsed`, `GetPickupNetEntityID` and `m_nextNetPickupId` are
gone. `Create` takes the owner first and ends with `SendPickupMessage` (0x286d50): a weapon or an ammo box is announced to the other
machines, or without a network gets its 60 seconds. `DropItem` and `DropAmmo` did that before. `CreateNetPickup` (0x287db0) makes one
that another machine announced. In `TickPickups` the timer runs for every type, "never" is -1 (was 9999999), a kept pickup
gets 60 (was 60 more), and without a point nothing happens. The type is a whole byte. Four functions give `m_data` by kind (0x287000, 0x287060, 0x2870d0, 0x2870f0).

## Guesses

- Names: `m_last_seen` (the mission clock when the seal last saw its target), `m_owner`, `AsPlacedExplosive`, the values
  `PU_GRENADE2`, `PU_GRENADE3` and `PU_PLACED4` to `PU_PLACED7`, `pickup_keep_range_sq`, `pickup_lifetime`.
- The parameters and results of `IsUsable`, `GetFirePos`, `GetFirepointNode` and `GetAimDir`: from the callers and from the turret's versions.
- `TakePickup`, `SetupPickup` and `DebugNetPickup` are our own names, for what the target has inline in two functions, and for 0x286ef0.

## Quirks of the target kept in the source

- `DeleteInvalid` reads the id before it tests the pointer.
- `GetNext`, `GetClosest` and `TickPickups` use the position of a pickup without testing that it has a node.
- `Dump`, `DebugPickups` and 0x286ef0 walk and read, and do nothing with it.
- `Destroy` walks the list once more for a pickup that is not in it.
- `RefreshAwareCounters` clears a counter when its entity's turn comes; what the entities before it had added is lost.
- `CTarget`'s constructor leaves `m_aware` unset. The port clears it (`SOCOM_PORT`), since the target is copied afterwards.

## Where the source stands apart from the map

- `nextEntityId` is "removed" in the data map, but the object is at 0x559148, which has no row. `range_tolerance` (0x557d84),
  `nextPickupId` (0x557f14) and the static of `std::sort` (0x557d88) are "new" there and are the release's objects.
- 0x557f1c, the squared distance within which a pickup is kept, has no row either.
- 0x21c380, paired with `CTarget`'s copy constructor, exchanges two targets.
- `CRobin::setup` is inline in `zentity.h`: the target has it only inside `UpdateTargetList`.
- `CSaferStr`'s default constructor (0x1f0550 (release)) was one of this unit's and is gone as a function. Our source never wrote it:
  the compiler makes it, and the two `CSaferStr()` in `Apps/FTS/hud/hud_scorepopup.cpp` ask for that.
- `Apps/FTS/state/st_core.cpp`: the task `entity_preposttick` at 4.7; `ai_direg_tick` at 4.8, was 4.7: the time as in SOCOM 2, which
  names the task `target_pretick`. Our seal's
  `PrePostTick` is empty, so nothing else runs yet.
- `zSeal/seal.cpp`, `zseal.h`: `PostPreTick` is gone, and `PreTick` sets `curChord` to 0 instead, for every seal before the first `Tick`.
  Both `TeleportTo` leave `UpdateAiMapLoc` to `CEntity`'s. `GetFirepointNode` is an override now.
- `zSeal/seal_env.cpp`, `seal_control.cpp`, `seal_kit.cpp`: the 32-bit pickup ids and the owner in every `Create`; `DropItem` and `DropAmmo`
  no longer send or set the time. `UpdateAiMapLoc` without its argument, which every caller gave as false.
- `zSeal/seal_ai.cpp`, `seal_sensors.cpp`: `m_last_seen` for what was `m_aware`, three places.
- `zFTS/fts_mission.cpp`: the map's own weapons and ammo boxes belong to the player and never run out, as in SOCOM 2.
- `zFTS/fts_remote.cpp`: the four pickup packets as SOCOM 2 lays them out (8, 24, 52 and 24 bytes); the handlers find the seal by its
  network object (`GetBodyFromObjectIndex`), and entity ids go through whole, here and in `zSeal`. Behaviour changes: a machine
  with an older build does not understand them.
- Behaviour changes through this module, as in the target: thrown and placed explosives now have an owner without a network too, so
  `DestroyNetPickups` at the end of a mission takes each with its owner. Before, all of them had the net id 0 and went with entity 0.

## Owed by other modules

- zSeal: `PrePostTick` (0x28ef00, 7404 bytes); the task `CollideAll` (0x2924d0) at 4.65; `CanUseTurret` (0x2e2880), which calls `IsUsable`; the
  rate `m_aware` in `SensorPreTick` (0x3015a0, 0x302600); `HandlePickupAck` (0x2d8b10), which calls `Dump`. Our `CZSealBody` constructor
  clears `m_check_player_collision` and `m_can_be_pushed` for the port, because the release left them to the heap. `CEntity`'s constructor
  sets both now, so these two lines have to go when zSeal is worked. Until then the new default does not reach a seal, and only a
  seal reads the flags.
- zSeal, about pickups: `PickupAmmo` (0x2f3ff8) also acknowledges own entries that were taken; `CanPickupNetItem` (0x2d9548) calls
  `CleanupAmmoPickup` once more; `CreateNetAmmoPickup` (0x2d97c0) keeps the drop animation in the box; `CAiSGrenade` (0x29c74c) and
  `CAiSPickup` (0x329568) compare `GetId()`, ours `m_id`; `PlantSatchel` (0x2da530) makes a pickup of type 9; `SensorTick` (0x300e10)
  writes the rate too.
- zFTS: `HandleRemotePlaceExplosive` maps item 0x9e to type 6 as well.
- Apps/FTS, `CCoreState::Init`: the names `target_pretick` (4.8) and `target_post_tick` (10.6); the tasks `ai_posttick` (0x302f60, 10.7) and
  `appCamera_tick` (0x215480, 12.0).
- zVehicle: the turret's `UpdateAiMapLoc`, `IsUsable`, `GetFirePos`, `GetFirepointNode` and `GetAimDir`.
  Done (`stage4-zVehicle.md`).
- The virtual `GetFirepointNode` is not called in zWeapon (its functions have no call through +0x64); its callers belong to zSeal or zAnim.

## Checks

- `srcmarks.py --lane apache-proto --check gamez/zEntity`: ok, as are the other listed modules.
  `--check gamez/zEntity` of the release lane: ok. `--all`: exit 0. `literals.py`: 0 off.
- `diff4.py` on all 70 deviating functions; what it shows for those marked "compiler only" or "source unchanged" is the list and
  vector code of the compiler, and the moves of members and slots that the marks name.
- An emulated R5900 (untracked), the target's instructions against our compiled source, on random sequences of operations. The
  calls that leave the unit and, after every operation, all entities, targets, lists and pickups were compared.
  - Entities: 160 sequences of 45 operations. No difference; floats within 2e-5 (relative above 1, absolute below).
  - Pickups: 140 sequences of 50 operations. No difference.
  - Every authored function of the module was run except those named below; most to the last instruction. Not reached: 19 of 242 instructions in
    `OnUpdateTargetList`, 8 of 268 in `UpdateTargetList`, 14 of 211 in `Destroy`, 7 of 95 in `GetClosest`, and most of `std::sort` for
    long lists and of the vector's growth.
  - 77 direct checks of our side alone, with values worked out from the instructions.
  - The tests find faults: of 12 changes made on purpose 8 were seen at once, 3 after operations were added that reach them, and the last
    (the edge of `GetClosest`'s radius) by the direct checks only.
  - Stand-ins on both sides: `CNode`'s functions, the network's messages, `CZAmmoPickupInstance`, memory, trigonometry.
- Only read, not run against the target: `CEntityCtrl`'s functions, `SetController`, `GetEntityIndex`, `CEntityList::GetEntity`, `OnDeath`,
  `CTarget`'s constructor, `DestroyMPBombNode` and `DebugPickups` as functions of their own (their inline copies were run), the four plain
  answers (`IsUsable` to `GetAimDir`), the lists' destructors, the exact functions that no operation calls, and the edits in zSeal and zFTS.
- Second agent: 2026-12-22, a reader who had not written the module ran what is listed above as only read (18 comparisons, no
  difference), read every other deviating and new function, and found no fault in the module. Four in the forced edits, corrected: the
  task `entity_preposttick` was never removed (0x4b1090); the pickup packets found the seal by its entity id instead of the network
  object; `PickupAckPacketHandler` answered 0 for an unknown seal; ids were cut to 8 bits. These corrections were read, not run.
- Every directory of `src/` compiled with the port's compiler: no failure. The test hooks and port sources that use these headers: 31 of 33
  compile. `spawn/hook_spawn.cpp` reads private members of `CDynTexList`, and `wall/hook_wall.cpp` wants two macros that its own script
  gives it; neither comes from this module.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.

## Open points

- `CEntity` +0x60: four bytes that the constructor leaves alone. No function of `CEntity`, `CZSealBody`, `CTurret` or `CVehicle` was found to use them.
- `CTarget` +0x24 (`m_unk_24`): cleared and copied, no reader found.
- Not run in PCSX2.
