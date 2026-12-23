# Stage 4: gamez/zAnim (SOCOM 2 prototype)

Files: `src/gamez/zAnim/`; the menus, `zanim_menu.cpp`, have their own part at the end, "The menus". The rest: `anim.cpp`, `anim_main.cpp`, `zanim_anim.cpp`, `zanim_cmd_parse.cpp`,
`zanim_cmd_tick.cpp`, `zanim_load.cpp`, `zanim_sequence.cpp`, `zanim_set.cpp`, `zanim.h`. Map rows: 239 deviating, 60 new, 101 removed,
44 exact. Written 2026-12-22.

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

**Scripts are compiled.** The text loader and the text parsers of the commands are gone; a command has no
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
- (Before the menus were done; the module's state now is in their part.) `srcmarks.py --lane apache-proto --check gamez/zAnim`: what is left is `zanim_menu.cpp`'s, but for `__ct__3C2DFv`, the two menu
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

# The menus: zanim_menu.cpp

Map rows: 134 deviating, 76 new, 41 removed, 45 exact. Written 2026-12-23.

Menus: second agent: 2026-12-23. No fault in the code, inside the file or outside it; two comments corrected. It repeated the runs, compared every UI command's
record size in the prototype's archives with our structs (all agree), and found the seven differences to other modules that "Owed by other modules" now names.

## Which data the menus load

A UI command's record is 16 bytes in SOCOM 2 (was 8) and names the command by a string of its anim; nine commands have a longer record.
The archives hold the records finished, and the port's zAnim takes only SOCOM 2's archives (above). So this file runs SOCOM 2's menu data, and
none of SOCOM 1's: for its archives `LoadZAR` loads nothing, so with SOCOM 1's data the menus have no scripts (read, not run).
`missionlist.rdr` is in SOCOM 2's `READERC.ZAR`; SOCOM 1's executables do not name it. When it is missing the list stays empty.

## What SOCOM 2 changed in the menus

**The command's record.** The argument's name index is a halfword at +0x8 (was a byte at +0x7). The command's number is looked up by name on its
first tick and kept at +0xa. The text scripts' three loaders are gone; `UICommandTable` has a fourth column, the parser of a command with a
record of its own. Nothing in the file calls that column.

**The table** (0x509bd0) has 197 commands and an end. Most numbers moved. All 198 entries equal the target's: number, name, function, parser.

**Equipment.** Items can take two slots, the second one filled with item 254, or with the launcher's missile. A weapon that launches grenades
puts them into the next slots, and the items it pushes out come back when it goes.

**The LAN.** Hosting, joining, listing and leaving a game ask `ComeFromLan` and go to the LAN's list.

**The network** starts in a thread (`InitNetwork`), then `DMEInit`, `MediusInit` and `LobbyConnect`. Accounts are kept for each server.
Friends, ignored players and clan ladders have commands of their own.

**Missions.** The multiplayer missions come from `missionlist.rdr`. 254 in a sequence is the medley, 255 a random one.

**Saved games.** The header's version is 10. A slot whose file has another description than a saved game's is listed as corrupted. `SaveConfig` makes the
seven files that are not there yet, with a placeholder as description, and `DoesSlotHaveGame` reads the header.

**Movies.** `PlayMPEG` says by its record how the movie is shown and which audio stream; `PlayMPEGNoFade` is the old command.

**After a single player game** the loading picture is put on the screen (`RestoreImage`, `zVid_KickFinalPacket(true)`).

## Guesses in the menus

- Members made up: `m_command_id`, `m_text_number` of `C2DAnimCmdHdr`; `loader` of the table; all members of the nine `_zui_cmd_*` records, from the
  parsers' tags; `m_input_suspend_time`; `m_whisper_off`, `m_robo_off`; `m_voiceFont`; `CSPCareerStats` and its members; `CMissionEntry`'s and
  `CMissionList`'s; the new members of the cinematic state; `NetCheckJoinInfo`.
- Names made up: `g_ReplacedEquip1`, `g_ReplacedEquip2`, `g_nInitNetworkState`, `s_netcnfList`, `alternate`, `bFireModeSwapped`, `theMissionList`,
  `theUniverse`, `IsSwitchTeamsOK`, `CMissionList::DeleteEntries` (the approved name says `~CMissionEntry`, but it takes the list), the headers `zlobby.h` and
  the file `lobby_offline.cpp`.
- The inline helpers with `Ui` in front (`UiArgument`, `UiSetValve`, `UiFindItemSlot`, `UiShowAccount` and others) are ours, for what the
  target has in place at many commands.

## Quirks kept in the menus

- `RestoreLinkedEquipment` empties the first remembered item twice and the second never.
- `HostLANGame` answers 0 off a LAN, so the command standing alone would make a net game every frame there. The data has it as an IF condition, asked once.
- `CompareValues` with COMPARE_AFTER_FORMATTING compares what the two format strings give.
- `CharacterProfile` for a player on no side hands on what a register held; ours is -1.
- `ListSavedGames` does not test whether the header could be read. The paths in `SysLoadIRX` and `Unload_MissionReader` are built and not used.
- `SetMPMissionSeq` can write its closing 0 one byte behind its 32; ours has 33.
- The only mission of its side is its own next one when it stands last in the list, else it has none.

Where the target reads or writes through NULL, ours tests first, some under `SOCOM_PORT`, the others with a comment that begins with "port:": a sixth item
of a character in `UpdateSelItemValves`, a mission that is not in the list, no net game in `ChangeCharacterType`, a missing name in `DeleteMUISPersona`.

## Where the menus' source stands apart from the map

- `zAnimLoadUIGetTextInput` (0x417890) is zUI's and not written: NULL in the table.
- The map has no row for 0x5590f4, the static of `PlayMPEG`; it is a comment there. The same for 0x1fc4d0, 0x1fb970 and 0x1fb5f0, whose rows have no
  fence.
- `MultiplayerMsgStrings` has room for 1024 strings and is a static of this file now.
- The target asks for a node a second time, for its name, which it drops (0x1f0560); ours leaves that out.
- `CPopUpDialog`, `CPlainBmp`, `CWrappedText`: constructors and destructors as the compiler makes them from zTwoD's and zUI's classes.

## Touched outside zAnim for the menus

New functions of the target, with a mark: `zFTS/fts_mpmission.cpp` (the mission list), `fts_patch.cpp`, `ftsWriteSPCareerStats`, `ftsResetSPCareerStats`,
`GetMappedButton`, `SetMappedButton`, `IsSpectator`, `OnTerrTeam`, `DMEHostGameServer`; `zLobby/lobby_lan.cpp` (`ComeFromLan`), `lobby_game.cpp`
(`IsSwitchTeamsOK`), `zlobby.h`; `zNetwork` `zNetShutdown`, `zNetEnableVoice`, `SetPushed`, `IsChannelBusy`; `zCharacter` `FillSlots`, `InsertWeapon`,
the constructor of `CCharacterWeap`, `CVoiceFont`'s getters; `zSeal` `SwapControllerMappings`; `Apps/FTS` `SuspendMenuInput`.

Behaviour kept, no mark:

- `CMission::Init` reads `missionlist.rdr` when there is one. `CCharacterType` has a voice font, and its copy copies it.
- `SetMovie` has a third argument that it does not use yet. The cinematic state has seven members, which only the menus write.
- `zui_2d.cpp`: the text parsers make a command's record as large as the class is now.
- `CGameMenu` has `m_input_suspend_time`; nothing reads it yet. `hud_pausemenu.cpp` has `bFireModeSwapped`.
- **`port/compat/lobby_offline.cpp`**: answers for the online functions that no module has yet, so that the build links: the LAN's list, the server
  information, friends, clan ladders, the voice font, `SetRadioChannel`, `SetJoinRound`, `NetSendSwapSides`, the network's thread, `GetServerList`. Nothing
  connects, lists are empty. Each goes when its module writes the function.

## Owed by other modules, for the menus

- **zLobby, zNetwork:** all functions in `lobby_offline.cpp`. Differences where ours is still SOCOM 1's: `theVoice` is a pointer there, made and
  deleted by `zNetEnableVoice`; the net library has a heap of its own; `CZOnlineLobby::SendChat` takes the player the text is for; `GetClanMessages` has no argument
  (ours is called with the release's); a mission sequence has 32 entries (ours 12, so the port cuts it to 11); `ezNetCnfGetCombinationList` has a further
  argument, 0. The save module `CZUniversInformationServer::CAcctDB` (table 0x5568f8) is registered by nobody yet.
- **zNetwork, zLobby, before anything goes online:** `CZOnlineLobby::Open` (0x430310) takes the chosen server's host and port (0x1f2620); ours has no argument and
  goes to `m_MediusIP`. It connects on the caller's thread, with DME and Medius up already, and registers handlers and UI variables; ours starts a thread and
  does all of it itself, so Medius would be started twice. The lobby's close (0x4300b0; the map calls it `zNetClose`) acts only on an open lobby (+0x7d) and
  disconnects Medius (0x44fd00); ours always releases the lists and never disconnects. `UIGetServerList` (0x449680) makes the valve that its argument names
  and sets it; the stand-in leaves it alone. `JoinGame` knows the name "RANDOM"; ours was not compared.
- **zFTS, zNetwork:** `CZPersonaState::GetPersonaName` (0x23a860) takes an index into the 24 personas, ours a client's number; whether the two are the same here is open.
- **zUI, records:** `CRenderableString::TickZAnimCmd` (0x3f3030) takes the text's number at +0xc before the name, and has a second sub-command (a valve's value).
  `CUIListBox::TickZAnimCmd` (0x3f5c70) has sub-commands with a 20-byte record and a second name at +0x10. `UIGetTextFromUser` reads the whole 172-byte
  record. `CWrappedText`'s constructor (0x1fa140) also clears a byte at +0xcc; the pop-up is 0xbc0 bytes.
- **zFTS:** a player on no side is "(unknown)" in `UpdateCharWeaponUiVars` (0x227e00); the late joiners' entries (24, two bits at the top; ours 16);
  `SendGameSignalMessage` without the last argument; the own team's word 0x5593f4 (ours `m_net_team`); the character type's name in the net game at +0x124 (ours in
  `theNetwork`); the controller functions past the twelfth, without which `SwapControllerMappings` does nothing; nothing fills `m_career_stats` yet.
- **zUI:** the pop-up's record (0x3f0d80); a reader of `m_input_suspend_time`; `zAnimLoadUIGetTextInput`; `UiSetSkbPurpose` has no caller any more.
- **zCharacter:** `Parse` does not read the voice font (0x283898 to 0x283910).
- **Apps/FTS:** the cinematic state's use of its new members and the movie list (0x4b3120); the pause menu's own use of `bFireModeSwapped`.
- **zUtil:** `SaveConfig` gets 9214 and `GetSaveFileSize` 0 as a further argument.

## Checks of the menus

- All of `src/` compiled with the port's compiler: 256 units, no failure. The objects with `port/compat` leave nothing undefined but the linker's
  and the VU programs' symbols, and nothing twice. The coordinator's build links the ELF.
- `srcmarks.py --lane apache-proto --all`: ok. The switched-off self-test of the hook `camcmd`, the last user of `GetCmdEntry` and `AnimParseCmd`, stands in a
  text file beside it now (`selftest_socom1.txt`). `literals.py`: 1012 literals with their word, 0 off.
- `diff4.py` on the 80 marks of the file that say "compiler only": every constant it shows is explained by the mark; two of the marks are data. Strings compared by text.
- An emulated R5900 (untracked), the target's instructions against our compiled source. The menus, the reader and the string table are real on both
  sides. **Every other function is a stand-in on both sides**: valves, UI variables, ZAnim's names and nodes, weapons, characters, lobby, network, voice,
  sound, memory card, save manager, `ezNetCnf`, menu state, video, the C library's string and number functions, `_malloc`. It writes down its name and arguments
  and answers by the seed. Compared: the result, every call in order with its arguments, valves, variables, weapon lists, menu stack and history,
  net game, cinematic state, the module's statics. Floats by their bits, no tolerance.
  - The 194 commands of the table that are functions of this file, 60 rounds each, eight of them 150. Equal but for two. `GetClanMessages`: the argument named above.
    `DeleteMUISPersona`, 19 of 150: the shown or the stored name is missing, and the target compares through NULL; with two names there was no difference.
  - Where the target itself stops, at a NULL it does not test, the round ends there: the equipment commands with a sixth item, `AdvanceMPMission` without a mission,
    `ChangeCharacterType` without a net game. In 21 more commands some rounds stop on both sides at the same place, most for a missing argument.
  - The nine parsers, 100 rounds each: size, line and every byte of the record. `GetUICommandType`, `zAnimUIMenuTick`, the menu stack's functions, `AuxNetCensorText`. No difference.
  - 21 functions written outside zAnim, 150 rounds. No difference but the library heap in `zNetShutdown`, and `RandomMission` for a side
    without missions, where the target divides by zero. It found one fault, corrected: `NextMission` for the list's last entry.
  - Corrected in the test itself, and all runs named here made after that: it had rounded the stand-ins' floats, and it had read the arguments of `CAcctDB::Remove`,
    `CZOnlineLobby::Open` and two `Format`s one register off.
  - 9970 of the file's 14498 instructions were reached. The rest is in the open points, the vectors' own code, or branches of inlined getters that cannot be taken.
- The test hooks compile with and without the trace, but `hook_spawn.cpp`, which fails at the start commit too (private members of `CDynTexList`). All game
  functions they wrap are still there.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.

## Open points of the menus

- Not run in PCSX2: no build of ours loads SOCOM 2's data yet.
- By reading only, no run reached them: making the pop-up (`GetPopUp` and the constructors), the destructors, the static initialiser, `GetMenuStack`,
  `RegisterMenuNode`, `SetDatabase` and their pairs, `UILobbyEventHandler`; in `SetMenuState` the signals to late joiners; in `RestoreLinkedEquipment` one branch (0x1fda3c); in `Logout` a lobby with a state; in
  `CheckForcedLaunch` more than 2^31 ms; error branches of `SwitchMenu`, `SendClanMessage`, `ModifyClanMessage`,
  `InvitePlayerToClan`. Outside: `SwapControllerMappings` (our configurations have 12 functions, it needs more), `SuspendMenuInput`, `IsSpectator`,
  `OnTerrTeam`, `UIDownloadPatch`, the change in `CMission::Init`.
- Online, everything is the stand-ins' answer. The order of the calls is the target's; what the servers would say was not tried.
