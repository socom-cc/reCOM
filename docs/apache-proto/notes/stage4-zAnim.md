# Stage 4: gamez/zAnim (SOCOM 2 prototype)

Files: `src/gamez/zAnim/` without `zanim_menu.cpp`: `anim.cpp`, `anim_main.cpp`, `zanim_anim.cpp`, `zanim_cmd_parse.cpp`,
`zanim_cmd_tick.cpp`, `zanim_load.cpp`, `zanim_sequence.cpp`, `zanim_set.cpp`, `zanim.h`. Map rows: 239 deviating, 60 new, 101 removed,
44 exact. Written 2026-12-22.

**zanim_menu.cpp: not done** (134 deviating, 76 new, 41 removed, 45 exact). The module has no row in `stage4-modules.tsv` until then.

Second agent (without the menus): 2026-12-23. One fault, corrected: an IF whose expression begins with an operator starts from false in the target
(0x1db0c0), ours started from true as SOCOM 1 does; no archive of the prototype has one (24 expressions run again after
the correction: equal). What it found missing below: the command numbers.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then the parts named under Checks
compared by an emulated R5900. Addresses here are SOCOM 2's unless tagged.

## Which data it loads

`LoadZAR` (0x1e49d0) asks the archive for the zAnim version 67; SOCOM 1's have 33, and their command numbers and records are others. So
the code loads only SOCOM 2's `*anim.zar` files. For one of SOCOM 1's it returns true and loads nothing: no script runs there.
SOCOM 1's `animset.rdr` can still be read.
The scripts of SOCOM 2's files do not run rightly yet: they name a command by its place in the order of registration, and the commands that zSeal,
zFTS and others register are not SOCOM 2's (see "Owed by other modules").

## What SOCOM 2 changed

**Scripts are compiled.** The text loader and the text parsers of the commands are gone (three for the menus are left); a command has no
parser any more (20 bytes), and `CZAnimMain::Load` (0x1e4bf0) only returns true.

**Commands.** Thirteen new ones stand among the old, so most numbers moved: OBJECT_MAKE_WORLDCHILD, OBJECT_AIM, WHEEL_MOTION, SCROLL_MOTION,
UPDATE_SHADOW_MAP_LIGHTING, BLUR3D, IRIS_EFFECT, SCALE_COLOR, TRUE_COLOR_SCALE, RIPPLE, RIPPLE_NODE_GROUP, FOR_CHILDREN, END_FOR_CHILDREN.

**OBJECT_MOTION** (0x1ddd20). The share of the node's height at which it comes to rest is the record's (was 0.35). The gravity
is the anim set's own, -98 (was -9.8). The spin turns the node as a quaternion.

**OBJECT_MOTION_FROM_TO** (0x1dc820, 0x1dc360). The record holds what every move has; the translation, the accelerator and the scale stand
behind it at an offset each. The rotation goes between two quaternions, the target may be relative to another node.

**CALL_ANIMATION** (0x1d9bd0). The points stand behind the record. A normal (flags 0x40, 0x80) and a velocity (0x400: by chance, from
ranges) can be passed. The flag for waiting is 0x200.

**Other commands.** An IF level outside 0..255 marks the anim as faulty and is not stored. A script motion can hold its
first frame (0x10). MESSAGE takes its text by the language's number and has no colour. FIRE_WEAPON (0x1d9390) fires through the
weapon's virtual `Fire`. PARTICLE_SOURCE sets the lens tint's index and the perturbation in the source's own space.
A LIGHT that is moved gets its `m_WorldPosition`. OBJECT_ROTATE_STATE's flag 4 takes the AT node's own matrix.

**The interpolation of a script** is one bit of its byte (0x1dbf50). SOCOM 1 asks the bit too, but its data has only 0 and 1 there as far as
known, so a `bool` did no harm; SOCOM 2's has 0x10. `spline_interp` is a bit now.

**The anim table.** `AnimSet::Load` (0x318140) fills one table of 600 entries for all sets, `animTable`: a type, its animation, and for
some types modes with several variants each. The set's own vectors of numbers and base types are gone; its eight blendables
are members. The call can read another `animset.rdr` over the sets that are there. The movement speeds come from the game's data. Two more
sets are kept (launcher, turret). 52 new types; the readers' path is `data/common/zrdr`.

**Anims.** `SetRootNode`, `StopCallAnims`, `ActivateExV` and `GetNode` of the argument list are functions now. A reference past the end
of the node list adds empty ones. A character put into the world or taken from it joins or leaves the second phase's
common texture set. `CZAnimSetSave::Reset` puts back one node, and makes a node that is active again opaque.

**Hits** (0x1ef9c0). An anim with `m_local_hits_only` is destroyed only by a shot that this machine fired; another's leaves it a health
of 0.01. `CZAnimEx::IsAlive` (0x1ef920) takes the damage at hand and asks whether the shield stops it.

## Guesses

- Names of flags and members made up here: `m_local_hits_only`, `m_start_invalid`, `m_debug` (which of the bits), `m_gravity` (of a set),
  `m_anims`, `m_unknown_*`; in the records `lift`, `tint_index`, `ignore_blast_los`, `m_text_id` and the members of the thirteen new ones.
- The table: `CAnimTableEntry`, `ANIM_TABLE_MODE`, `ANIM_TABLE_VARIANT` and their members, `animTable`, `animTableCount`, `animSets`,
  `animModePool`, `animModeNext`, `numAnimModes`, `modeNamesMap`, `m_launcher`, `m_turret`.
- About 50 `AnimType` statics have their name from the string each is looked up by ("Shotgun pump": `ShotgunPump` and so on).
- `GrowAnimList` is an inline helper of ours for what the target has in place.

## Quirks of the target kept in the source

- A move from-to with three valves (0x400) does not move the node until its end; its "to" with an accelerator is not shifted.
- FOR_CHILDREN does not test its parent when it goes on to the next child.
- The range test where the IF level is read can never fail. The result of `Reflect` in the motion's begin is dropped.
- UPDATE_SHADOW_MAP_LIGHTING sets 0 before its first key. BLUR3D sets what its stack holds before the first key: ours keeps
  the colour. FIRE_WEAPON reads no direction when the direction's node is missing: ours is zero.
- The pool of the modes is not tested for full, entries of the table are never given back, and an unknown type read over the sets that
  are there writes entry -1. Thirteen type names are looked up twice.
- An argument of type 9 that came by the network is taken as the list itself.

## Where the source stands apart from the map

- Most `AnimType` statics are "removed" rows for SOCOM 1 and "new" rows here, but the same objects.
- `CZAnim::HealthInit` stands in place in `CZAnim::Load`; the destructor of `CZAnimEx` is inline in `zanim.h`.
- The box function at 0x1dee50, which the map gives to this module, is `CNode`'s: its mark is in `znode.h`.
- The function rows without a mark (`__sinit`, vectors' functions) are made by the compiler.

## Touched outside the module

Behaviour kept, no marks but the one named.

- `zNode/znode.h`: `IsAlive` has the damage as argument (default: the largest float); the mark of 0x1dee50.
- `Apps/FTS/options.cpp`: `m_LoadFromZAR` is not set there any more, the constructor of `CZAnimMain` does it.
- `zSeal/seal_tasks.cpp`: reads the command table, `GetCmdEntry` is gone. `seal_body.cpp`, `seal_ai.cpp`, `seal_cfg.cpp`: anim types
  by name where they were numbers from 33 up (the numbers moved), the blendables as members, `UpdatePeek` looks two types up by name.
- Test hooks: `camcmd/hook_camcmd.cpp` tested the text parsers `GetCmdEntry` and `AnimParseCmd`, both gone; its test is switched off
  (`SOCOM_HOOK_TEXT_PARSERS`) and only says so. `jump/hook_jump.cpp` compared a type with 44, which is 42 now.

## Owed by other modules

- **zAnim's menus:** `zanim_menu.cpp` and its three parsers `zAnimLoadUIMenu`, `zAnimUIAppMenu`, `zAnimLoadUIAppMenu`;
  `__ct__3C2DFv` (0x365210); what `stage4-zSave.md` and `stage4-zVideo.md` ask of zAnim is all in that file.
- **zSeal, zFTS, zValve, zCamera (the command numbers):** the registrations must stand in the target's order before SOCOM 2's scripts can run.
  The general set: `RESET_BODY_PARTS` (0x2d57d0) takes 0x3b, just before VALVE, so everything from there on is one too low in ours (its VALVE
  records run our VBIT); `NVG_NOISE` (0x52) and `EXECUTE_ACTION` (0x55, 0x22c950) are missing; `REMOVE_DECALS` is 0x56, ours 0x51.
  The set `ai::` (0x313570): CREATE 0x202, DRAIN 0x204, GROUP 0x209 and TURRET 0x220 are new; ACTION, DOOR and SPECIAL are gone; only DEBUG,
  EVENT, FIREMODE, FIREWEAPON, GOTO and TEAM have the right number; `ai::LOOKAT` has an End (`CTLookAt::End`). M51's own archive has 188 VALVE
  records and 936 of 1305 `ai::` records with such a number, uizanim 4383 VALVE records. Files: `seal_tasks.cpp`, `fts_mission.cpp`.
- **zSeal:** its own use of the table's modes; `ReadMotionRdr` still calls `AddBlendable`, which only repeats what `Load` did.

## Checks

- Every directory of `src/` compiled with the port's compiler: 250 units, no failure. zAnim itself was compiled with zWeapon's new
  `zweapon.h` (commit 6f9a96ba): `zAnimFireWeaponTick` does not compile against the older header.
- `srcmarks.py --lane apache-proto --check gamez/zAnim`: what is left is `zanim_menu.cpp`'s, but for `__ct__3C2DFv`, the two menu
  loaders, and four uses of removed functions in `hook_camcmd.cpp`. The 23 listed modules: ok. `--all`: exit 0.
  `literals.py`: 985 literals with their word, 0 off.
- `diff4.py` on the 124 marks that say "compiler only" or "source unchanged": every constant it shows is explained by the mark. The
  strings compared by their text.
- An emulated R5900 (untracked), the target's instructions against our compiled source. Equal means: results, calls with arguments,
  the records, the nodes and ZAnim's memory.
  - Loading: six of SOCOM 2's archives, up to 583178 words. The 60 commands have the right begin and tick.
  - The table: 18 sets, 461 entries, 353 types, 7 modes, the 169 static types, 102 death and flinch types; then its queries (350 rounds).
  - Commands: 31 kinds on random records, 3700 steps in four runs, both sides with the same nodes before each step. No difference but in
    two steps where OBJECT_AIM has a direction without length: both sides normalize zeros, and there the test's own division stops.
  - Whole archives (czanim, ldzanim, mzanim of M51, mpzanim, extzanim): random anims started, 18 to 60 frames, with random calls (arguments,
    network packets, hits, resets) and random programs of nested IF, WHILE, BREAK and called anims. No difference. Two runs
    end early, where both sides ask a grid that the test's world has not.
  - It found, besides smaller ones, the script's interpolation bit: every straight script motion of the archives would have been a curve through zeros.
  - Does it find faults? 96 reached branches of the target were turned round, one at a time: 91 seen at once, three more with more steps, one after
    the light's flags were compared too. One cannot be seen: it leads to a result the target drops.
  - The first comparison of the commands took small whole numbers for equal floats, and most commands of an archive found no node and ended. Both were
    corrected, and all runs named here were made after that.
  - Stand-ins on both sides: sound, headset, weapons, the menu commands, readers, textures, memory and string functions. Nodes that an
    archive names and the test's tree lacks were given another node.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.

## Open points

- Not run in PCSX2, and not possible before the build loads SOCOM 2's data.
- MESSAGE and FIRE_WEAPON as merged with zTwoD and zWeapon were read by two readers, not run.
- By reading only, no run reached them: `CreateInstanceNode` past its first tests (with the character flags), `FindClones`, `MakeClones`
  past its first tests, `LoadNodeNames`, `GetNodeSearchScope`, `GetRootNode`, the wildcards' `Apply` and `AddWildcardName`,
  `GetCmd` / `GetValve` / `GetCharP` of the argument list, `ActivateEx` (`ActivateExV` was run), `CZAnimMain::Close`,
  DESTRUCTION_SOURCE, `CBlendable::Contains`, the static initialisers.
- `m_unknown_8` of a script and the other `m_unknown_*` members: nothing found reads them.
