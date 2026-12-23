# Stage 4: gamez/zCharacter (SOCOM 2 prototype)

Files: `src/gamez/zCharacter/`: `char_type.cpp`, `zchar.h`. Map rows: 52 deviating, 19 new, 15 removed functions. Written 2026-12-23.

Second agent: pending.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then compared by an emulated R5900 (see Checks).
Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The sounds.** 75 kinds (the release had 67). DROP_YOUR_WEAPONS_SHOUT, GET_DOWN_SHOUT, ENEMY_SUSPICIOUS, DUMB_ESCORTEE and TANGO_SIGHTED are
gone; INTIMIDATE, BRAVO_IS_DISTANT, DEFUSE_BOMB_COMPLETE, ENEMY_SIGHTED, ENEMY_HOSTILE, ENEMY_CLOSE, ENGAGING, HELPME, THANKYOU, GREETING, STATUS_OK,
STATUS_HOT and PLAYER_IDLE are new; most others have another number. `CHARACTER_SOUND` has named values now, and every caller uses them.
The file names are not copied any more: they are pointers into the characters reader, which stays loaded.

**Speaking.** `PlayAt` (0x281e90) plays only a headset stream at once. Every other sound joins the queue of spoken lines (`CSnd::QueueVocal`) and
is dropped after 3 seconds of waiting. It answers whether the character has the sound.

**`CVoiceFont`** (new): how a character's voice is changed in a network game, six numbers from the tag `VoiceFont`.

**Health.** The defaults and the order in memory: health, armor, full health, six values each. The full health is a copy of the health read.

**`Parse`** (0x283430) reads in parts: `AddGearName` (the pooled names of the anim sets, in spite of its name), `ParseSounds`,
`ClearMultiplayerMessages`. A LOD's model name ends at the file's first point (was at ".xsi"); an entry without a name is passed over. A message whose
name is no command is looked up in the list of network messages (`GetMPMessageId`).

**`Open`** (0x284910). The body parts under `gear_nodes`, and the name of each piece of gear, are numbered by `AddBodyId`. The gear is a vector (was
a list), in a character also.

**`Create`** (0x284700) gives NULL for a name that exists and is not to be replaced (was that type). `GetByNameMod` takes a NULL name.

**Weapons.** `FillSlots` (0x281810) puts entries of item 0xfe behind a weapon that takes more than one slot; `InsertWeapon` (0x2818e0) shifts the rest.

**`Acquire`** puts the model and the gear models it loads in render group 2. `Release` keeps the count from going below 0. A type without
a parent has the parent number -1 (was 0, the first type), so `GetBaseName` gives NULL for it.

`CCharacterType` is 860 bytes (was 772).

## Guesses

- `m_voice_font`, `CVoiceFont`'s members (after its questions, which are the user's names) and that its reading is a function `CVoiceFont::Parse`.
- `CHRSND_...` as names of the enumeration's values (the strings of the reader), `CHRSND_COUNT`, `CHRSND_NONE`. `_sound_names_length`.
- `HEALTH_PARAMS()` and `CVoiceFont()` are constructors: the target sets the values in the constructor of `CCharacterType`.
- Item 0xfe means "covered by the entry before it".
- `MakeModelCache`: how the initialiser gives the cache room for 256 models.

## Quirks of the target kept in the source

- `Open` compares a name with "m83" and prints an empty string (0x51e858, so nothing) for it, `ParseSounds` compares an unknown name with "multiplayer": both without
  effect; only a comment says so.
- `ParseSounds` adds up the lengths of all file names in a word that nothing reads.
- `Create`'s callers write to the answer untested. `CleanupTemporary` runs before them in `CMission::PreOpen`.
- `UpdateLocalSeal` (0x234ab0, zFTS) copies `GetBaseName`'s answer untested: NULL now for a type without a parent, in a network game.
- `AcquireSoundHandles`: a sound without a name keeps the handle of the type it was made from.

## Where the source stands apart from the map

- `GetCharacterSoundType` (the map: removed) is in line in `ParseSounds`.
- `m_rdr_file`: the map leaves the release's word (0x48d8f8 (release)) alone and shows 0x559584 as new: the same object.
- `CVoiceFont`'s and `HEALTH_PARAMS`' constructors have no row of their own; they are built at 0x283e20.

## Touched outside the module (behaviour kept unless said, no marks there)

- `CHARACTER_SOUND` numbers replaced by names: `Apps/FTS/game/orders.cpp`, zSeal's `seal_ai.cpp`, `seal_aievent.cpp`, `seal_aifollow.cpp`,
  `seal_airesponse.cpp`, `seal_aistate.cpp`, `seal_command.cpp`, `seal_control.cpp`, `seal_sensors.cpp`, `seal_unit.cpp`. Each number was put
  against the table of the release and then against what the target passes (the AI's virtual slot +0x24). Three changes follow from the
  sounds that are gone: the two shouts of `seal_aievent.cpp` and `seal_aistate.cpp` are both CHRSND_INTIMIDATE (0x327650), the sight of an enemy is
  CHRSND_ENEMY_SIGHTED, and the directions start at 20 (0x300860).
- `seal_command.cpp`, `zseal.h`: `CSealCtrl::GetMPMessageId`, an interim one (below).
- `seal_cfg.cpp`: `AddBodyId`, an interim one (below).

## Checks

- An emulated R5900 (`build/apache-proto/stage4-zCharacter/emu/`): SOCOM 2's instructions against our compiled source, each member of every
  character, the gear, the model cache, the pooled names and every call outside compared after each step, as whole numbers.
  `t1.py 0`: the prototype's own `character.rdr` (445 types, 42 pieces of gear): 0 of 450 comparisons differ.
  `t1.py <seed> <files>`: made-up files with each tag there or not, then random calls of the module's functions: 0 of 19877 comparisons differ
  (seeds 21 and 22, 60 files each).
  Not reached: branches for a list that is no array, the destructors of the statics (program end).
  Controls: 55 single instructions of the target altered, each noticed.
- Stand-ins on both sides, so not tested: `BodyId`, `AddBodyId`, `AI_PARAMS::Parse`, `GetCommandId`, `GetMPMessageId`, `SetAiAccuracyAngle`, the questions to
  `CZWeapon` and `CZAmmo`, `CSnd`'s plays, `QueueVocal`, `GetSoundByName`, `TerminateOnFinish`, `GetModel` (world and cache), `AddLOD`, `SetDescendantRenderGroup`,
  `CNode::CreateInstance`, `SetName`, `CSTable`, `zrdr_read`, `FindRdr`, `zrdr_free`, the C library.
- Compile sweeps: every unit of `gamez/` and `Apps/`, 255 of 255, fail 0.
- Test hooks, with and without the trace: 40 of 41 compile. `spawn/hook_spawn.cpp` does not, as before this change (private members of `CDynTexList`).

Data: the finished code loads SOCOM 2's `character.rdr` and SOCOM 1's. In SOCOM 1's file the sounds with a name that is gone are passed over
(the shouts, TANGO_SIGHTED and the names spelled CHRNSD_); the rest loads as before.

## Open points

- zSeal: `GetMPMessageId` (0x2c9c00) and `GetMPMessageName` (0x2ca8d0). SOCOM 2 numbers the messages 36 to 70 apart from the commands. Our senders and receivers
  (`PlayRemoteMsg`, `orders.cpp`) still use SOCOM 1's `FT_COMMAND`, so ours answers that number for "CMD_MP_...".
- zSeal: `InitBodyIds` (0x2c9520), `BodyId` (0x2c9430), `AddBodyId` (0x2c9370): body parts count from 1 and stop at `bodyPartMax` - 4 with -1, five names have fixed
  numbers, gear counts from 32. Ours numbers all names in the order of first use, 64 at most, so `AddBodyId` adds nothing yet.
- zSeal: `CSealCtrl::PlayAiSound` (slot +0x24) answers bool and takes a chance in SOCOM 2; ours is still SOCOM 1's.
- zFTS and `zanim_menu.cpp`: `FillSlots` has no caller here yet (0x1fd238, `CreateCustomCharTypes` 0x228480).
- zAnim (`zanim_menu.cpp`): `UIChangeCharacterType` (0x1f4ae0) gives `CVoiceFont`'s values to the voice library.
- zSeal, sounds: `PlayUnitResponse` (0x31fc90) answers bool, takes a chance and picks a random member of the unit. New callers of sounds: `PlayHudResponse` (0x31fc20),
  0x2d06c8 (PLAYER_IDLE), 0x4ed7e0, 0x4ed870, 0x2ae350 (sound 18), and the hostage's 0x3352a8 and 0x3352f0 (sounds 69 and 68).

## Second agent (2026-12-23)

One fault, outside the module: since `PlayAt` queues spoken lines, a man's death has to clear them. `CZSealBody::OnDeath` (0x28cfb0) calls `CSnd::RemoveVocal`
right after the entity's; ours did not, so a dead man went on speaking. Corrected in `seal.cpp`. Read, not run. The made-up files (fresh seed, 3535 checks)
and SOCOM 2's own `character.rdr` (450) again show no difference; no type in that file sets a voice font.
