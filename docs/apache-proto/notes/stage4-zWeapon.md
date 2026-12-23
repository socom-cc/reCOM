# Stage 4: gamez/zWeapon (SOCOM 2 prototype)

Files: `src/gamez/zWeapon/` (eight units and two headers). Map rows: 225 deviating, 99 new, 24 removed, 70 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module read nearly all of it, first what the emulator had not reached, and
ran the mine list (150 random walks, no difference). No fault in the module. Two in the edits forced on zSeal, corrected and read
only: `CZKit::Fire`, `HandleRemotePlaceExplosive` and the turret wrote SOCOM 1's times over those the weapon gives; and in a network game
only the player's own bullets did damage, not those of every seal of the machine.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then the parts named under Checks
compared by an emulated R5900. Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The data.** `ZWepReader::Read` (0x38a4f0) reads the reader file `zweapon.rdr`. SOCOM 1 read the archive `run/zweapon.zar`,
whose keys are gone. Each `ZAMMO` and `ZWEAPON` entry has a function of its own (`ReadAmmo` 0x38b870, `ReadWeapon` 0x38a730).
New keys: display names, three fire sounds and their distances, recoil, damage modifier, slot cost, arming distance, backblast, two
timers, the gravity and acceleration of missiles, a zoomed fire anim for the third person. `ai_params` is parsed by `AI_PARAMS::Parse`
(0x38c3f0). The key `Type` and `CZFTSWeapon::m_type` are gone.

**Item numbers.** The value of a type is now the number of its first item (`EQUIP_PISTOL` 4, was 0; `EQUIP_GRENADE` 121, was 120;
and so on). Four types are new: launcher 145, launched missile 185, turreted weapon 205, turreted launcher 230. Equipment moved
from 180 to 190. `GetIDTypeName` gives a type's text, `GetWeaponUIIndex` the place of an item in the user interface.
Numbers 0 to 3 have no type.

**Firing** (0x38eef0). The virtual `Fire` is the only one left. It takes no times; a projectile gets them from the weapon's two
timers. A weapon with a backblast fires weapon 159 the other way. `PlayFireSound` picks one of three sounds by the listener's distance.

**Rounds in flight.** A launched missile speeds up along its way; the others fall by their weapon's gravity. A shot that hits short
of its weapon's arming distance loses half its speed, bounces and stays a dud. A round with volatile ammo can be shot down: its
node has the extension `CProjectileNodeEx`, which calls `OnProjectileDestroyed` (0x383f50). A launched round of another
machine starts at rest. Rest comes below speed 4 (was 8).

**Who fired.** `m_isplayer` now means "this machine's", so only such a round explodes and leaves the list by its range.
The new bit `m_fired_by_player` means the player's body.

**Damage.** Armor pierce counts the other way: `ResolveDamage` multiplies by the part that gets through. The weapon has a damage
modifier. A claymore does a 32nd outside its cone (was a 16th); the backblast does nothing outside its own. An ammo can
say that its blast needs no free line. After a blast the characters among the hits are served first.

**Placed explosives.** The mine list (`CZMineList`). A held charge waits for the remote (`SetHoldDetonation`). A placed explosive takes
the hits of other blasts itself. `CZProjectileList::Clear` has a second argument, an item: only the shooter's charges of
that item go. The count of active explosives includes launched missiles.

**Decals.** Two pools, temporary and permanent, with sizes from the decals file. The bullet pass sounds end in `.BUL_PASSING`.

**Timers.** A second registered timer (`..._v2`).

**Gone.** The names built in for the user interface and the voice, the shotgun's one-frame pellets, `SetRemovalTime`,
`Fire(CZProjectile &)` and the `Fire` of remote seals.

Sizes: `CZProjectile` 192 bytes, `PlacedExplosive` 272, `CZWeapon` 248, `CZFTSWeapon` 556, `CZAmmo` 64.
Network packets and save records: none is made in this module, and none changed.

## Guesses

- Names made up here, after functions and keys: the new members of `CZAmmo`, `CZWeapon`, `CZFTSWeapon`, `CZProjectile` and
  `PlacedExplosive`; the four new types; `m_fire_sound_distance`; the tracer statics; the removal helper in `zwep_global.cpp`.
- Return types that no caller reads: `ZWepReader::Read`, `UpdateGrenade`.
- `m_lastVolumetricHit` is read by nothing; its place is a guess.

## Quirks of the target kept in the source

- A shot whose projectile could not be set is still heard.
- `ReadWeaponDecals` clears the names before it looks up the material, so nothing is stored.
- The tracer anim that starts on a flyout is forgotten at once, so nothing stops it.
- `HandleDetonateExplosion` tests the wrong hit's bit when it moves the characters forward.
- The constructors leave out the weapon's reload delays and timers, the projectile's removal time, and `m_remote` and
  `m_hold_detonation` of a charge.
- An unknown ammo name makes an ammo that is lost. The reader file is never freed. `ZAMMO`, `ZWEAPON`, `AMMO_TYPES`, `ai_params`
  and `WEAPON_GLOBAL` are not tested: without one the target reads through NULL.
- The bound of `CZAmmoPickupInstance`'s entries is the count of entries that are not empty.
- `Fire` does not test for a free slot for the backblast. The port's build does (`SOCOM_PORT`).

## Where the source stands apart from the map

- `HandleDetonateExplosion` is "removed" for SOCOM 1's release and "new" here: it stands above its old fence. The same for
  `m_allowFireAnimations`.
- The table `MultiplayerMsgStrings` has no copy in this module any more; our definition is gone.
- 0x558a68, what is left of a dud's speed, is not in the data map.
- `std::` rows, `__sinit` and vector destructors are made by the compiler.

## Touched outside the module

No marks. Behaviour kept but for what is said here.

- `zseal.h`: `SealItemOf`, the kind of an item from its number, in place of `m_type`; used in `seal_create.cpp`, `seal_env.cpp`,
  `seal_kit.cpp`.
- `seal_kit.cpp`: names for type numbers; `m_isplayer` and `m_fired_by_player` set for the projectile. The times are the
  weapon's, and the pickups follow the target's items (0x2fd200). `PreFireProjectile` starts the fire anim of grenades and launched
  rounds, and only the one for an unzoomed weapon; the anim at the fire point is left to everything but grenades and turret rounds.
- `seal_env.cpp`, `seal_control.cpp`, `seal_body.cpp`, `seal_sensors.cpp`, `seal_create.cpp`, `fts_mission.cpp`: new arguments and names.
- `zfts.h`: the declaration of `OnProjectileDestroyed`. `fts_net_grenade.cpp`: the split `UpdateGrenade`; a remote projectile
  without velocity now comes to rest.
- `veh_turret.cpp`: the virtual `Fire`. Only a direct-fire weapon tells the AI now.
- `zanim_cmd_tick.cpp`: `FireScriptedProjectile` has the body of the old `Fire(CZProjectile &)`. A scripted projectile that explodes
  no longer does so on impact, as in the target (0x1d9390).
- `orders.cpp`: SOCOM 1's names for the deploy orders.

## Owed by other modules

- **zSeal:** `CZKit::Fire`; `HandleRemotePlaceExplosive` (item 158, a mine, is placed and joins the mine list, 0x2f4e8c;
  `SetHoldDetonation` for a proximity distance above 0, 0x2f49dc); the walk over the mine list; then `SealItemOf` can go. Until then the
  mine list stays empty.
- **zSeal, item numbers:** `DETONATOR`, `DOUBLE_AMMO_LOAD`, `KNIFE`, `RESTRAINTS`, `FLASHLIGHT` and the pistols have SOCOM 1's numbers still; SOCOM 2's data
  has the detonator at 193, double ammo at 194, the pistols at 14 to 16. Plain numbers of this kind stand in `seal_kit.cpp` (`IsUsingItem`
  tests 0xb6 and 0xb8, the target 0xbe and 0xbf at 0x2f1e40) and in `hud_ingame_weaponsel.cpp`. `UpdateCurItemReticule` clears the spread for the types
  0x97, 0x79, 0xbe and 0xc9 only. `UpdateViewCone` (0x300390) has no zoom factor.
- **zFTS:** `RemoteGrenadeUpdateCallback` (0x238560) applies position, velocity and state each by itself, with no guard for state 3.
- **zAnim:** the scripted shot by the virtual `Fire`. **zVehicle:** the turret (done, `stage4-zVehicle.md`). **Apps:** the orders' names from the weapons' display names.
- **zUI:** `GetWeaponUIIndex`. `GetWeaponName` gives the display name now (`hud_main.cpp`, `seal.cpp`).
- **zNetwork, zFTS:** `CZWeapon::PreTick` still tests for the football bomb's game type itself.
- **zAI:** the numbers of the event types moved (7 a shot, 6 a hit, 8 an explosion). The names are used here; the enumeration, the raw numbers in `seal_ai.cpp`
  (`MakeMaskEx`) and the order of the texts in `ai_events.cpp` have to move together.

## SOCOM 1's data

It has no `zweapon.rdr`: the target's message "File zweapon.rdr not found", empty lists, nobody has a weapon. `WEAPON_DECALS`, `BLOOD_DECALS`
and `DECAL_SETS` are found as before; without the pool keys the sizes are the built-in ones. Items 1 to 3 of SOCOM 1 have no type.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zWeapon`: ok, and for every other listed module. `--all`: exit 0.
  `literals.py`: 1028 literals with their word, 0 off.
- An emulated R5900 (untracked), the target's instructions against our compiled source:
  - SOCOM 2's own `zweapon.rdr`, 39 ammo and 86 weapons: every member equal. Thirty-two copies with changed values, keys and names: equal.
  - Every question by item, for all 256 numbers; every weapon and ammo of the file asked for anims, sounds, timers, ranges and modes.
  - 134 functions without calls on random records (8040 runs), the whole record compared.
  - The 37 functions of the projectile, 60 to 480 random runs each, and once more a sixth of it with other seeds: state, hits,
    damage and every call into the engine.
  - Random play with the list, 40 walks of 150 steps and 12 of 200: shots, charges, ticks, detonations, removals, the mine list and
    the tracers, compared after every step. Nine walks end early, where both sides read through a missing parent.
  - The marks and their file (over 300 runs), timers, event callbacks, ammo pickups, tracers, and the start and end of all records and lists.
  - No difference is left. Values from the vector unit may differ in the last bits.
  - 95 percent of the module's instructions were reached, unused padding counted in. Not reached: `CZWeapon::Init`, `OnWeaponHit`,
    the ends of the reader, the callback list and the mine list, and parts of `DestroyMarkList`.
  - It found faults of ours, now corrected: five literals that the compilers cut short, `GetWeaponIndex` taking a number for a weapon,
    a shot unheard when its projectile fails, a new weapon's number 4 for 0.
  - Stand-ins on both sides: nodes, anims, sounds, pickups, the AI's events, the grid's answers, textures, memory and strings.
- `diff4.py` for each deviating function, and `--marks` for each "compiler only": every constant explained (lists and vectors in line, moved members).
- Compiled with the port's compiler: every directory that includes a changed header, no failure. The 66 files with traces once more
  with the trace on: no error; it found one use of `m_type` in a trace, corrected.
- The test hooks: 43 files, two do not compile: `hook_spawn.cpp` (private members of zTexture) and `hook_wall.cpp` (wants its own
  define). Neither is this module's doing.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.

## Open points

- Not run in PCSX2, and not linked: SOCOM 1's data has no weapons for this source.
- 0x559af0, the switch for tracer anims, is set by nothing found.
- `Fire` works out a second start point for the backblast and does not use it; our source leaves that out.
