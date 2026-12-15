# Stage 2: the game module zAnim, list a (2026-12-14)

List `gamez/zAnim`, list a, made with
`python tools/release/compare.py --lane apache-proto --lists gamez/zAnim` (sheet with
`--sheet gamez/zAnim --list a`) at HEAD e78eaa5d. The pairing is the lane's map
(`compare.py --lane apache-proto`, see `comparison-start.md`). Checked by `apache-proto-check-g15`,
who did not write the tool. List a holds the owner files `zanim_menu.cpp`, `zanim_cmd_parse.cpp`,
`zanim_cmd_tick.cpp`, `zanim_set.cpp` and `zanim_load.cpp`; list b is left to another checker.
Rows as the map has them for list a's owner files:

| list | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| zAnim a | 38 (2 in the uncertain list) | 139 (79 `below-line`, 1 more in the uncertain list) | 8 | 71 (12 of them without an owner) | 83 | 244 uncertain, 15 sampled of 138 |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g15/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- **command registrations:** every call of `CZAnimMain::AddCmd` (SOCOM 1 0x1c5a50, SOCOM 2 0x1e72a0)
  on both sides was traced for its registers (a1 name, a2 parse, a3 begin, t0 tick, t1 end) and the
  two lists were joined by command name;
- **the UI command table** was read on both sides and joined by name (SOCOM 1 0x44a2b0, SOCOM 2
  0x509bd0; see below);
- call lists were compared through the map. For each pair, every paired caller's two call lists
  were aligned with the pair masked, to see whether SOCOM 1's call falls on the same call place;
- vtables were read slot by slot, with RTTI names; the static-initialiser table was read in order;
- member offsets (the `a0` each constructor and destructor call is given) decided the twins of
  `CZAnimSetSave`.

Ghidra was not needed. Every committed pair of list a's owner files (185) was cross-checked, not only
the sample.

## What changed between SOCOM 1 and SOCOM 2

- **The text parsers are gone.** SOCOM 2's `InitCommands` (0x1d8300) registers every built-in
  command with a null parse callback (`move a2, zero`), and `ui::UI_COMMAND` and
  `ui::UI_APP_COMMAND` too. All `zAnimLoad*` parsers went, with their helpers: the expression parser
  (`AnimParseExpression`, `NewCmd`, `IsOperator`), the blend-mode readers, the whole text loader
  (`AnimLoadZRDFile`, `AnimLoadSeq`, `AnimLoadAnim`, `AnimParseCmd`, ...) and the text SI-script
  loader (`load_si_script` with `fscanf`). `CZAnimMain::Load(const char*, const char*)` 0x1e4bf0 is now
  `return 1`. The string "zanim_cmd_parse.cpp" is cited only by `zAnimCmdAddData` 0x1d92b0; animation
  data now comes only from the archives (`LoadZAR`).
- **Every SOCOM 1 command is still registered**, with the same tick, begin and end callbacks.
  `OBJECT_OPACITY_FROM_TO`, `OBJECT_ADD_CHILD` and `OBJECT_DELETE_CHILD` are registered once instead
  of twice. Thirteen commands are new:

  | command | begin | tick |
  |---|---|---|
  | OBJECT_MAKE_WORLDCHILD | - | 0x1e0430 |
  | OBJECT_AIM | 0x1dfda0 | 0x1dfca0 |
  | WHEEL_MOTION | 0x1ddcb0 | 0x1dda30 |
  | SCROLL_MOTION | 0x1dd960 | 0x1dd4f0 |
  | UPDATE_SHADOW_MAP_LIGHTING | - | 0x1e1fe0 |
  | BLUR3D | - | 0x1e1340 (helper 0x1d8f60) |
  | IRIS_EFFECT | - | 0x1e0f10 |
  | SCALE_COLOR | - | 0x1e0e80 |
  | TRUE_COLOR_SCALE | - | 0x1e0bf0 (helper 0x1d8dc0) |
  | RIPPLE | - | 0x1e0890 |
  | RIPPLE_NODE_GROUP | - | 0x1e0720 |
  | FOR_CHILDREN | 0x1da9e0 | 0x1da970 |
  | END_FOR_CHILDREN | - | 0x1da8e0 |

  The two FOR_CHILDREN ticks share the child walk 0x1daa00.
- **The UI command table grew a field.** SOCOM 1's entries are 12 bytes (id, name, function; 162
  entries), SOCOM 2's are 16 bytes (197 entries): the fourth word is a per-command parse callback
  `(const char* type, _zrdr*)` that reads the command's arguments, so the parsing moved from the
  generic UI parser into the table. Seven of these callbacks are in list a (0x1f0e70, 0x1f14d0,
  0x1f1a30, 0x1f1cc0, 0x1f3fe0, 0x1f50f0, 0x1f61a0); all cite "zanim_menu.cpp".
  - 38 new UI commands in list a, mostly Medius lobby and buddy work: SelectLocale, DMEInit,
    MediusInit, LobbyConnect, LobbyDisconnect, UpdateAcctInfo, UpdateServerInfo, the friend, ignore
    and clan-message commands, GetGameInfo, GetPlayerInfo, GetClanMemberInfo, the MUIS persona
    commands, CompareValues, GetAvailableMPMissions, CharacterProfile, SuspendMenuInput,
    GetMissionInformation, CanInviteMorePlayersToClan, ClearCareerStats, SetCareerStatsUIVars,
    IsControllerConnected, VerifyPatchLevel, RemoveNonSuppressionMaps.
  - 21 SOCOM 1 UI commands of list a are gone from the table: the four ladder commands (their
    work is in GetLadderInfo's new parse callback 0x1f3fe0), the network-configuration editing
    commands (NetAdd*, NetSave*, NetGet*, NetUpdateIFCVars, NetCnfCount, NetCnfGetDispNames,
    NetCnfDeleteAll), CoopMissionExists, MC_Init, MC_Uninit and RefreshGameListInfo.
  - **IsTeamGame was renamed IsSwitchTeamsOK.** SOCOM 2's entry 0x68 "IsSwitchTeamsOK" stands in
    IsTeamGame's place in the table and its function 0x1f2cd0 in the code; the string "IsTeamGame" is
    gone and the tail call now goes to the new 0x447bd0 (game type 1, 2 or 4) instead of
    `CZOnlineLobby::IsTeamGame`.
- **`CZAnimSetSave`'s four vectors got their own template copies.** SOCOM 1's `SaveNodeStates`
  builds the save with the shared `vector_pod<unsigned>` constructor for +0, +24 and +36 and the
  `CPnt3D` vector constructor for +12. SOCOM 2's (0x1e8c90) calls four separate 20-byte constructors
  (0x1e8d80 for +0, 0x1e8d60 for +12, 0x1e8d40 for +24, 0x1e8d20 for +36), and `CZAnimSet::Unload`
  calls four destructors (0x1e8a60, 0x1e8ad0, 0x1e8b30, 0x1dabb0). The bodies are identical, so the
  tool paired them one member off. The save's clear (0x1e8310) is out of line;
  `__vector_deleter<CPnt3D>::clear` (0x1e9ba0) lost its empty destructor loop;
  `~__vector_imp<CZAnimEx*>` and the `compressed_pair` helpers are inlined.
- **`CZAnim::SaveNodeStates(bool)`** (0x1ebb60) now does `Refresh` instead of `ClearNodePtrs` and
  `GetNodes`, and `CZAnim::Start` calls it as `(this, false)` where SOCOM 1's `Start` inlined it.
- **Inline functions emitted elsewhere.** `CMatrix::Rotate` (0x2d2800) is now emitted among
  `seal_control.cpp`'s functions, `_zrdr::IsArray` (0x271500) with zReader's new accessors.
- **New code outside zAnim that the list had pulled in:** the REMOVE_DECALS parse callback 0x260320
  (node_world.cpp) and the vehicle-definition parser 0x3e7c80 (the new `CVehicle` code).

## The 0.70 line

The deviating pairs of list a, every one checked (registrations, table entries, call places, calls,
vtable slots):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 11 | 11 | 0 |
| 0.30 to 0.50 | 31 | 31 | 0 |
| 0.50 to 0.70 | 37 | 37 | 0 |
| 0.70 and above, sampled | 5 | 5 | 0 |
| 0.70 and above, all (cross-check) | 60 | 59 | 1 (0x1e8b30 at 0.741, a vector destructor paired by position with `~__vector_imp<CZAnimEx*>`) |

All 79 pairs below the line are right. Low similarity measured the compiler change and the removed
text parsers, not identity: the lowest right pairs are `UIGetLadderInfo` at 0.061 (its argument
reading moved to the new parse callback) and `CZAnimMain::Load` at 0.067 (now `return 1`). The
registrations and the UI table settle 51 of the 79 by name.

The tool's errors gather outside the deviating class:

- `unsure`: 8 rows, 7 wrong. Five pair a new SOCOM 2 callback with a removed SOCOM 1 text parser of
  similar shape; one (0x1ebb60) took the callee's name because SOCOM 1 inlines the caller; one
  (0x1e8a60) is a same-shaped vector destructor.
- `exact`: one wrong (0x1e8d40), a member shift among four identical 20-byte constructors.
- `new`: 3 missed pairs, all `CZAnimSetSave` members (see above).

## Checked rows

Every uncertain row of the list has its verdict and reason in [Settled pairs](#settled-pairs).
Confirmed pairs give:

- the registration ("registered as the tick callback of WAIT on both sides") or the UI table entry;
- the call places that agree ("k of m SOCOM 1 call places agree": SOCOM 1's call sits at the same
  place among the paired calls of the paired SOCOM 2 caller);
- the paired calls both sides share.

"Missed pair" marks a new row that pairs with another SOCOM 1 function. A wrong pair is written as a
`new` line for its SOCOM 2 side plus a `removed` line, or the line of the real pair, for its SOCOM 1
side.

The sampled deviating rows (15), all confirmed: 0x1d9390, 0x1da4a0, 0x1db600, 0x1db700, 0x1dbd70,
0x1dc820, 0x1def90, 0x1e0030, 0x1e2bc0, 0x1e44e0, 0x1e48a0, 0x1f3c10, 0x1f4ae0, 0x1f6520, 0x1f6640.

The block also settles rows outside the list that settle rows of this list:

- 0x1e8b30 (found by the cross-check; its SOCOM 1 partner 0x1c7130 is removed);
- the SOCOM 1 sides of the wrong unsure pairs: 0x1b1980, 0x1b0c60, 0x1b42f0, 0x1d0ba0, 0x1d1050.

The cross-check (185 committed pairs) found:

- 168 agree by registration, table entry or call place, 6 differ, 11 have no such evidence;
- the 6 that differ are the five wrong unsure pairs and the renamed IsSwitchTeamsOK;
- of the 9 wrong pairs, 5 differ, 2 agree (0x1e8a60 sits in the destructor run of `Unload`; 0x1ebb60
  sits where SOCOM 1's `Start` calls `CZAnimSet::SaveNodeStates` after inlining
  `CZAnim::SaveNodeStates`), and 2 have no evidence (0x1e8b30, 0x1e8d40);
- the right pairs without that kind of evidence were settled another way: RTTI and the vtable slot
  (`~CZAnimZAR` 0x1e47f0, `CVisual::Get2DVisual` 0x1f0750), the static-initialiser order (0x54a360, 0x54a3c0, after the removed
  `__sinit_ai_vismap.cpp`), the inlined `NewAnimSet` (`Init` 0x1e9080: both of its SOCOM 1 callers'
  callers now call it), a single caller (0x1e49d0, 0x1f3070, `Add` 0x1e7f30), and equal bytes
  (0x271500).

## Settled pairs

```
release	prototype	basis	checker	date	owner	flags
0x1d8cd0	0x1b4d60	CZAnimBlendMode::GetBlendSequenceValue: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g15	2026-12-14		
0x1d8dc0	new	helper of the new TRUE_COLOR_SCALE tick 0x1e0bf0 (its only caller; no calls)	apache-proto-check-g15	2026-12-14		
0x1d8f60	new	helper of the new BLUR3D tick 0x1e1340 (its only caller; no calls)	apache-proto-check-g15	2026-12-14		
0x1d9390	0x1b8b80	sampled; zAnimFireWeaponTick: registered as the tick callback of FIRE_WEAPON on both sides; 17 of 24 paired calls common	apache-proto-check-g15	2026-12-14		
0x1d9bd0	0x1b9290	zAnimCallAnimBegin: registered as the begin callback of CALL_ANIMATION on both sides; 20 of 37 paired calls common	apache-proto-check-g15	2026-12-14		
0x1da4a0	0x1b97e0	sampled; zAnimRangeTestTick: registered as the tick callback of RANGE_TEST on both sides; 11 of 11 paired calls common	apache-proto-check-g15	2026-12-14		
0x1da8e0	new	tick callback of the new zAnim command END_FOR_CHILDREN (InitCommands); calls the child walk 0x1daa00	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1da970	new	tick callback of the new zAnim command FOR_CHILDREN (InitCommands); calls the child walk 0x1daa00	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1da9e0	new	begin callback of the new zAnim command FOR_CHILDREN (InitCommands)	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1daa00	new	child walk shared by the FOR_CHILDREN and END_FOR_CHILDREN ticks (GetNodeRef, GetNode, a node vector)	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1dabb0	new	per-type vector destructor (deletes the buffer, then itself when flagged), byte-identical to 0x1e8a60, 0x1e8b30 and 0x224570; CZAnimSet::Unload calls it for the save's +36 vector; WipeoutTextureAssetCharacters, CWorld::GarbageCollect, Particle::FreeNodePool, CZProjectile::Cleanup, CFlyoutMachine::ReleaseAllActive and 0x380250 call it where SOCOM 1 calls the shared ~__vector_pod<unsigned> 0x14d9b0	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1dac20	0x1b9bf0	zAnimBreakTick: registered as the tick callback of BREAK on both sides; 3 of 3 paired calls common	apache-proto-check-g15	2026-12-14		
0x1dae40	0x1b9d60	zAnimEndIfTick: registered as the tick callback of ENDIF on both sides	apache-proto-check-g15	2026-12-14		
0x1daec0	0x1b9d80	zAnimGoToEndIf: registered as the tick callback of ELSE on both sides; 2 of 2 paired calls common	apache-proto-check-g15	2026-12-14		
0x1db030	0x1b9e30	zAnimIfTick: registered as the tick callback of IF on both sides; 4 of 4 paired calls common	apache-proto-check-g15	2026-12-14		
0x1db310	0x1ba140	CZAnimExpression::ProcExpr: 2 of 2 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g15	2026-12-14		
0x1db600	0x1ba4d0	sampled; zAnimWaitTick: registered as the tick callback of WAIT on both sides	apache-proto-check-g15	2026-12-14		
0x1db700	0x1ba5d0	sampled; zAnimWaitBegin: registered as the begin callback of WAIT on both sides; 1 of 1 paired calls common	apache-proto-check-g15	2026-12-14		
0x1db8f0	0x1ba7c0	zAnimObjectAddChildTick: registered as the tick callback of OBJECT_ADD_CHILD on both sides; 7 of 8 paired calls common	apache-proto-check-g15	2026-12-14		
0x1dba00	0x1ba940	zAnimMultiObjectMotionScriptTick: registered as the tick callback of OBJECT_MOTION_SI_SCRIPT on both sides; 1 of 1 paired calls common	apache-proto-check-g15	2026-12-14		
0x1dbaf0	0x1baa20	zAnimMultiObjectMotionScriptBegin: registered as the begin callback of OBJECT_MOTION_SI_SCRIPT on both sides	apache-proto-check-g15	2026-12-14		
0x1dbb60	0x1baa90	zAnimObjectMotionScriptTick: 1 of 1 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g15	2026-12-14		
0x1dbd70	0x1baca0	sampled; apply_script_frame: 1 of 1 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g15	2026-12-14		
0x1dc230	0x1bb0d0	zAnimObjectOpacityFromToTick: registered as the tick callback of OBJECT_OPACITY_FROM_TO on both sides; 1 of 1 paired calls common	apache-proto-check-g15	2026-12-14		
0x1dc360	0x1bb1e0	zAnimObjectMotionFromToTick: registered as the tick callback of OBJECT_MOTION_FROM_TO on both sides; 12 of 17 paired calls common	apache-proto-check-g15	2026-12-14		
0x1dc820	0x1bb550	sampled; zAnimObjectMotionFromToBegin: registered as the begin callback of OBJECT_MOTION_FROM_TO on both sides; 23 of 28 paired calls common	apache-proto-check-g15	2026-12-14		
0x1dd0a0	0x1bbe30	CZAnimFromToAcc::Tick: 1 of 1 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g15	2026-12-14		
0x1dd2c0	0x1bc020	CZAnimFromToAcc::ComputeRunTime: 1 of 2 SOCOM 1 call places agree; 2 of 3 paired calls common	apache-proto-check-g15	2026-12-14		
0x1dd4f0	new	tick callback of the new zAnim command SCROLL_MOTION (InitCommands)	apache-proto-check-g15	2026-12-14		
0x1dd960	new	begin callback of the new zAnim command SCROLL_MOTION (InitCommands)	apache-proto-check-g15	2026-12-14		
0x1dda30	new	tick callback of the new zAnim command WHEEL_MOTION (InitCommands)	apache-proto-check-g15	2026-12-14		
0x1ddcb0	new	begin callback of the new zAnim command WHEEL_MOTION (InitCommands)	apache-proto-check-g15	2026-12-14		
0x1ddd20	0x1bc250	zAnimObjectMotionTick: registered as the tick callback of OBJECT_MOTION on both sides; 50 of 54 paired calls common	apache-proto-check-g15	2026-12-14		
0x1dee50	0x1bd380	zdb::CNode::GetBBox: 33 of 39 SOCOM 1 call places agree	apache-proto-check-g15	2026-12-14		
0x1def90	0x1bd420	sampled; zAnimObjectMotionBegin: registered as the begin callback of OBJECT_MOTION on both sides; 60 of 60 paired calls common	apache-proto-check-g15	2026-12-14		
0x1dfca0	new	tick callback of the new zAnim command OBJECT_AIM (InitCommands)	apache-proto-check-g15	2026-12-14		
0x1dfda0	new	begin callback of the new zAnim command OBJECT_AIM (InitCommands)	apache-proto-check-g15	2026-12-14		
0x1e0030	0x1be0d0	sampled; zAnimObjectRotateStateTick: registered as the tick callback of OBJECT_ROTATE_STATE on both sides; 11 of 12 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e0190	0x1be200	zAnimObjectTranslateStateTick: registered as the tick callback of OBJECT_TRANSLATE_STATE on both sides; 8 of 8 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e0430	new	tick callback of the new zAnim command OBJECT_MAKE_WORLDCHILD (InitCommands)	apache-proto-check-g15	2026-12-14		
0x1e04e0	0x1be470	zAnimObjectBlendModeTick: registered as the tick callback of OBJECT_BLENDMODE on both sides; 3 of 3 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e0720	new	tick callback of the new zAnim command RIPPLE_NODE_GROUP (InitCommands); cites "zanim_cmd_tick.cpp"	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1e0890	new	tick callback of the new zAnim command RIPPLE (InitCommands)	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1e0bf0	new	tick callback of the new zAnim command TRUE_COLOR_SCALE (InitCommands); calls 0x1d8dc0	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1e0e80	new	tick callback of the new zAnim command SCALE_COLOR (InitCommands; calls the new 0x375280 and 0x375070); the tool's unsure pair with zAnimLoadWhile is wrong: SOCOM 2 registers no text parse callbacks	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1e0f10	new	tick callback of the new zAnim command IRIS_EFFECT (InitCommands); calls GetBlendSequenceValue 0x1d8cd0	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1e1340	new	tick callback of the new zAnim command BLUR3D (InitCommands); calls 0x1d8f60 and GetBlendSequenceValue 0x1d8cd0	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1e15b0	0x1be6a0	zAnimLightTick: registered as the tick callback of LIGHT on both sides; 19 of 20 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e1fe0	new	tick callback of the new zAnim command UPDATE_SHADOW_MAP_LIGHTING (InitCommands)	apache-proto-check-g15	2026-12-14		
0x1e22b0	0x1bf060	zAnimSoundTick: registered as the tick callback of SOUND on both sides; 26 of 26 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e27c0	0x1bf540	zAnimCameraTick: registered as the tick callback of CAMERA on both sides; 7 of 7 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e2bc0	0x1bf910	sampled; zAnimCameraBegin: registered as the begin callback of CAMERA on both sides; 4 of 4 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e30d0	0x1bfde0	zAnimParticleSourceTick: registered as the tick callback of PARTICLE_SOURCE on both sides; 55 of 55 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e4000	0x1c0c60	zAnimMessageTick: registered as the tick callback of MESSAGE on both sides; 1 of 2 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e4070	0x1c0d00	zAnimTimerTick: registered as the tick callback of TIMER on both sides	apache-proto-check-g15	2026-12-14		
0x1e4190	0x1c0e20	zAnimDestructorTick: registered as the tick callback of DESTRUCTION_SOURCE on both sides; 4 of 4 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e44e0	0x1c0f20	sampled; CZAnimMain::LoadZAR: 3 of 3 SOCOM 1 call places agree; 20 of 20 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e48a0	0x1c1290	sampled; CZAnimMain::OpenZAR: 4 of 4 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e4bf0	0x1c3220	CZAnimMain::Load(const char*, const char*): now `return 1` (8 bytes; its text loader AnimLoadZRDFile is gone); both SOCOM 1 call places agree (CMission::ZAnimLoad, CGameMenu::LoadFromDesign)	apache-proto-check-g15	2026-12-14		
0x1e4c00	0x1c3290	CZAnimMain::UnloadCmdSet: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g15	2026-12-14		
0x1e4d60	0x1c33e0	CZAnimMain::Unload: 2 of 2 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e4e80	new	frees a $gp-held buffer (its free call cites "anim_main.cpp", line 2128) and clears three $gp words; caller CZAnimSet::GarbageCollect; placed by that string: it is anim_main.cpp's first function, before ZAnimWildcardApply	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/anim_main.cpp	
0x1e7d80	0x1c6570	CZAnimSetSave::Reset: 1 of 1 SOCOM 1 call places agree; 7 of 7 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e7f30	0x1c6740	CZAnimSetSave::Add: 10 of 10 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e8310	new	CZAnimSetSave's clear put out of line (SOCOM 1 inlines it into CZAnimSet::Unload): zeroes +0x28, clears the CPnt3D vector (0x1e9ba0), deletes the elements of the +24 and +0 vectors; caller CZAnimSet::Unload; proposed name CZAnimSetSave::Clear (guess)	apache-proto-check-g15	2026-12-14		guess
0x1e8400	0x1c6b40	CZAnimSet::LoadSIScript: 1 of 1 SOCOM 1 call places agree; 9 of 9 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e85a0	0x1c6cb0	CZAnimSet::Load: 2 of 2 SOCOM 1 call places agree; 10 of 11 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e87f0	0x1c6e00	CZAnimSet::GarbageCollect: 2 of 2 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e8870	0x1c6e70	CZAnimSet::Unload: 2 of 3 SOCOM 1 call places agree; 8 of 9 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e8a60	new	destructor of CZAnimSetSave's +0 vector (byte-identical to 0x1dabb0); CZAnimSet::Unload calls it last, where SOCOM 1 calls ~__vector_pod<unsigned>; the tool's unsure pair with __vector_deleter<CPnt3D>::clear is wrong (that is 0x1e9ba0)	apache-proto-check-g15	2026-12-14		
0x1e8ad0	new	destructor of CZAnimSetSave's CPnt3D vector (+12): calls ~__vector_deleter<CPnt3D> 0x1e9bb0, then delete when flagged; caller CZAnimSet::Unload; proposed name vector<CPnt3D>::~vector (guess)	apache-proto-check-g15	2026-12-14		guess
0x1e8b30	new	destructor of CZAnimSetSave's +24 vector (byte-identical to 0x1dabb0); caller CZAnimSet::Unload; the tool's pair (0.741, position only) with ~__vector_imp<CZAnimEx*> 0x1c7130 is wrong: SOCOM 2's Unload inlines that destructor	apache-proto-check-g15	2026-12-14		
0x1e8ba0	0x1c71a0	CZAnimSet::Stop: 7 of 8 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e8c90	0x1c7290	CZAnimSet::SaveNodeStates: missed pair; same 144 bytes in the same shape (new 48, member constructors for +0/+12/+24/+36, CZAnimSetSave::Add); called by CZAnim::SaveNodeStates 0x1ebb60; at SOCOM 1's place between Stop and Reset	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_set.cpp	
0x1e8d40	new	constructor of CZAnimSetSave's +24 vector (0x1e8c90 passes +24); the tool's exact pair with the CPnt3D vector constructor 0x1c7320 is one member off (four identical 20-byte bodies)	apache-proto-check-g15	2026-12-14		
0x1e8d60	0x1c7320	__vector_deleter<CPnt3D> constructor: missed pair; 0x1e8c90 calls it for +12, as SOCOM 1's SaveNodeStates calls 0x1c7320 for +12; Add, Reset and 0x1e8310 use +12 as the CPnt3D vector	apache-proto-check-g15	2026-12-14		
0x1e8d80	new	constructor of CZAnimSetSave's +0 vector (identical 20-byte body); only caller 0x1e8c90	apache-proto-check-g15	2026-12-14		
0x1e8da0	0x1c7340	CZAnimSet::Reset: 4 of 4 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e8eb0	0x1c73f0	CZAnimSet::Start: 5 of 5 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e90d0	0x1c8a30	CZAnimSet::SIScript: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g15	2026-12-14		
0x1e9110	0x1c8a70	CZAnimSet::AddAnimEx: 1 of 1 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e91a0	0x1c8b00	CZAnimSet::Anim: 10 of 13 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e9250	0x1c8ba0	CZAnimSet::Anim: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g15	2026-12-14		
0x1e9350	0x1c8ca0	CZAnimSet::NewAnim: 1 of 2 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e9530	0x1c8f90	__vector_imp<CPnt3D>::insert: 1 of 2 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e9a00	0x1c94a0	__vector_imp<CPnt3D>::reserve: 1 of 1 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g15	2026-12-14		
0x1e9ba0	0x1c9670	__vector_deleter<CPnt3D>::clear: missed pair; called by 0x1e8310 for the CPnt3D vector (+12), as SOCOM 1's Unload calls 0x1c9670; the empty destructor loop is gone, the store of zero at +4 is left	apache-proto-check-g15	2026-12-14		
0x1e9bb0	0x1c96c0	~__vector_deleter<CPnt3D>: 1 of 2 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g15	2026-12-14		
0x1ebb60	0x1cbe20	CZAnim::SaveNodeStates(bool): the same loop (bool test, node refs at +0x40, four bit tests on byte +3, GetAnimSet, CZAnimSet::SaveNodeStates 0x1e8c90), with ClearNodePtrs and GetNodes now Refresh; between CreateInstanceNode and GetNodes as in SOCOM 1; Start 0x1ed8e0 calls it with (this, false) where SOCOM 1's Start inlines it; the tool's unsure pair with CZAnimSet::SaveNodeStates is wrong	apache-proto-check-g15	2026-12-14	src/gamez/zAnim/zanim_anim.cpp	
0x1f0480	0x1d09b0	zAnimUIMenuTick: registered as the tick callback of ui::UI_COMMAND on both sides; 4 of 9 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f0770	0x1d0f80	GetUICommandType: 62 of 65 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f0840	new	UI command 0xb3 "GetAvailableMPMissions" (name UIGetAvailableMPMissions)	apache-proto-check-g15	2026-12-14		
0x1f0ab0	new	UI command 0x9b "UpdateServerInfo" (name UIUpdateServerInfo)	apache-proto-check-g15	2026-12-14		
0x1f0c10	new	UI command 0x99 "LobbyDisconnect" (name UILobbyDisconnect)	apache-proto-check-g15	2026-12-14		
0x1f0c60	new	UI command 0xb1 "CompareValues" (name UICompareValues)	apache-proto-check-g15	2026-12-14		
0x1f0e70	new	parse callback of UI command 0xb1 "CompareValues" (the new fourth field of the table entry); reads VALUE1, UIVAR1, VALUE2, UIVAR2, CASE_INSENSITIVE, COMPARE_AFTER_FORMATTING; cites "zanim_menu.cpp"	apache-proto-check-g15	2026-12-14		
0x1f0fe0	new	UI command 0x9a "UpdateAcctInfo" (name UIUpdateAcctInfo)	apache-proto-check-g15	2026-12-14		
0x1f11e0	new	UI command 0xaf "GetMUISPersonaInfo" (name UIGetMUISPersonaInfo)	apache-proto-check-g15	2026-12-14		
0x1f14d0	new	parse callback of UI command 0xaf "GetMUISPersonaInfo" (the new fourth field of the table entry); reads INDEX, NAME; cites "zanim_menu.cpp"; the tool's unsure pair with zAnimLoadUIAppMenu is wrong (ui::UI_APP_COMMAND has no parse callback in SOCOM 2)	apache-proto-check-g15	2026-12-14		
0x1f15a0	new	UI command 0xba "CharacterProfile" (name UICharacterProfile)	apache-proto-check-g15	2026-12-14		
0x1f1a30	new	parse callback of UI command 0xba "CharacterProfile" (the new fourth field of the table entry); reads EXISTS, LOAD, SAVE; cites "zanim_menu.cpp"	apache-proto-check-g15	2026-12-14		
0x1f1b30	new	UI command 0xbc "GetMissionInformation" (name UIGetMissionInformation)	apache-proto-check-g15	2026-12-14		
0x1f1cc0	new	parse callback of UI command 0xbc "GetMissionInformation" (the new fourth field of the table entry); reads MULTIPLAYER, NAME, NUMBER, INDEX; cites "zanim_menu.cpp"	apache-proto-check-g15	2026-12-14		
0x1f1de0	new	UI command 0xb0 "DeleteMUISPersona" (name UIDeleteMUISPersona)	apache-proto-check-g15	2026-12-14		
0x1f2160	new	UI command 0xb2 "MUISPersonaExists" (name UIMUISPersonaExists); the tool's unsure pair with UIRefreshGameListInfo is wrong: RefreshGameListInfo (0x9f) is dropped from the table	apache-proto-check-g15	2026-12-14		
0x1f2290	new	UI command 0xc5 "VerifyPatchLevel" (name UIVerifyPatchLevel)	apache-proto-check-g15	2026-12-14		
0x1f2360	new	UI command 0x98 "LobbyConnect" (name UILobbyConnect)	apache-proto-check-g15	2026-12-14		
0x1f2660	new	builds a reader with CRdrEditor (push, addintnode, addstringnode, pop); callers UpdateAcctInfo 0x1f0fe0, DeleteMUISPersona 0x1f1de0, LobbyConnect 0x1f2360	apache-proto-check-g15	2026-12-14		
0x1f27d0	new	UI command 0x96 "MediusInit" (name UIMediusInit)	apache-proto-check-g15	2026-12-14		
0x1f2850	new	UI command 0x95 "DMEInit" (name UIDMEInit)	apache-proto-check-g15	2026-12-14		
0x1f2930	0x1d5cc0	UIInitNetwork: UI command table entry "InitNetwork" on both sides; 0 of 3 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f2a20	new	UI command 0xc1 "IsControllerConnected" (name UIIsControllerConnected)	apache-proto-check-g15	2026-12-14		
0x1f2ae0	new	UI command 0xbb "SuspendMenuInput" (name UISuspendMenuInput)	apache-proto-check-g15	2026-12-14		
0x1f2b80	0x1d10f0	UICheckTeamStatus: UI command table entry "CheckTeamStatus" on both sides	apache-proto-check-g15	2026-12-14		
0x1f2cd0	0x1d1240	UIIsTeamGame, renamed: SOCOM 2's table entry 0x68 "IsSwitchTeamsOK" stands in IsTeamGame's place in the table (after NotOnCorrectClanTeam, before NetCnfInit) and the function in its code place (after PasswordSecurity, before TransferLeadership); the string "IsTeamGame" is gone; the tail call now goes to the new 0x447bd0 instead of CZOnlineLobby::IsTeamGame; proposed name UIIsSwitchTeamsOK	apache-proto-check-g15	2026-12-14		
0x1f2f90	0x1d1630	UINetCensorText: UI command table entry "NetCensorText" on both sides; 5 of 5 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f30a0	0x1d1740	UIRebootIOP: UI command table entry "RebootIOP" on both sides; 8 of 8 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f3360	0x1d1ba0	UINetCnfSelectCombo: UI command table entry "NetCnfSelectCombo" on both sides; 5 of 6 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f3490	0x1d1cb0	UINetCnfCurrCombo: UI command table entry "NetCnfCurrCombo" on both sides; 7 of 7 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f3670	0x1d1f70	UINetCnfOpen: UI command table entry "NetCnfOpen" on both sides; 17 of 20 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f3940	0x1d21d0	UIClearUIVar: UI command table entry "ClearUIVar" on both sides; 12 of 12 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f3aa0	0x1d22f0	UITestUIVar: UI command table entry "TestUIVar" on both sides; 2 of 2 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f3c10	0x1d2450	sampled; UIPruneUIVarSpaces: UI command table entry "PruneUIVarSpaces" on both sides; 7 of 7 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f3d70	0x1d25a0	UIGetLadderInfo: UI command table entry "GetLadderInfo" on both sides; 1 of 10 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f3fe0	new	parse callback of UI command 0x5c "GetLadderInfo" (the new fourth field of the table entry); reads CLAN, Top10, LadderPressUp, LadderPressDown, LadderUp, LadderDown (the work of the four dropped ladder commands); cites "zanim_menu.cpp"	apache-proto-check-g15	2026-12-14		
0x1f43d0	0x1d2790	UISetMPMissionSeq: UI command table entry "SetMPMissionSeq" on both sides; 3 of 7 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f46e0	new	UI command 0xc6 "RemoveNonSuppressionMaps" (name UIRemoveNonSuppressionMaps)	apache-proto-check-g15	2026-12-14		
0x1f4900	new	UI command 0x94 "SelectLocale" (name UISelectLocale)	apache-proto-check-g15	2026-12-14		
0x1f4990	0x1d2860	UIAdvanceMPMission: UI command table entry "AdvanceMPMission" on both sides; 6 of 8 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f4ae0	0x1d2a00	sampled; UIChangeCharacterType: UI command table entry "ChangeCharacterType" on both sides; 6 of 7 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f4cf0	0x1d2b10	UISendClanMessage: UI command table entry "SendClanMessage" on both sides; 3 of 3 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f4de0	new	UI command 0xa6 "RemoveFromIgnore" (name UIRemoveFromIgnore)	apache-proto-check-g15	2026-12-14		
0x1f4e80	new	UI command 0x9e "RemoveFriend" (name UIRemoveFriend)	apache-proto-check-g15	2026-12-14		
0x1f4f20	new	UI command 0xae "GetClanMemberInfo" (name UIGetClanMemberInfo)	apache-proto-check-g15	2026-12-14		
0x1f4fb0	new	UI command 0xa4 "GetFriendInfo" (name UIGetFriendInfo)	apache-proto-check-g15	2026-12-14		
0x1f5050	new	UI command 0xad "GetPlayerInfo" (name UIGetPlayerInfo)	apache-proto-check-g15	2026-12-14		
0x1f50f0	new	parse callback of UI command 0xad "GetPlayerInfo" (the new fourth field of the table entry); reads ARGUMENT, BRIEFING, CLAN, FRIEND, LADDER; cites "zanim_menu.cpp"	apache-proto-check-g15	2026-12-14		
0x1f5250	new	UI command 0xac "GetGameInfo" (name UIGetGameInfo)	apache-proto-check-g15	2026-12-14		
0x1f5310	new	UI command 0xa9 "RejectFriend" (name UIRejectFriend)	apache-proto-check-g15	2026-12-14		
0x1f53b0	new	UI command 0xa8 "ConfirmFriend" (name UIConfirmFriend)	apache-proto-check-g15	2026-12-14		
0x1f5450	new	UI command 0xa7 "AddToIgnore" (name UIAddToIgnore)	apache-proto-check-g15	2026-12-14		
0x1f54b0	new	UI command 0xaa "AddFriendDirectly" (name UIAddFriendDirectly)	apache-proto-check-g15	2026-12-14		
0x1f5550	new	UI command 0xa3 "AddFriend" (name UIAddFriend)	apache-proto-check-g15	2026-12-14		
0x1f55b0	new	UI command 0x9f "GetLeaderMessages" (name UIGetLeaderMessages)	apache-proto-check-g15	2026-12-14		
0x1f55e0	new	UI command 0xa0 "ModifyClanMessage" (name UIModifyClanMessage)	apache-proto-check-g15	2026-12-14		
0x1f56c0	new	UI command 0xa1 "DeleteClanMessage" (name UIDeleteClanMessage)	apache-proto-check-g15	2026-12-14		
0x1f5750	new	UI command 0xa2 "GetClanRanking" (name UIGetClanRanking)	apache-proto-check-g15	2026-12-14		
0x1f5780	new	UI command 0xa5 "GetIgnoreList" (name UIGetIgnoreList)	apache-proto-check-g15	2026-12-14		
0x1f57b0	new	UI command 0x9d "GetFriendsList" (name UIGetFriendsList)	apache-proto-check-g15	2026-12-14		
0x1f58f0	0x1d2d20	UIBackgroundMPEG: UI command table entry "BackgroundMPEG" on both sides; 8 of 8 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f59e0	0x1d2e00	UIAutoAim: UI command table entry "AutoAim" on both sides; 5 of 5 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f5aa0	0x1d2eb0	UIVagStreaming: UI command table entry "VagStreaming" on both sides; 7 of 7 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f5bf0	0x1d3000	UIInvitePlayerToClan: UI command table entry "InvitePlayerToClan" on both sides; 3 of 3 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f5ce0	new	UI command 0xbe "CanInviteMorePlayersToClan" (name UICanInviteMorePlayersToClan)	apache-proto-check-g15	2026-12-14		
0x1f5eb0	new	UI command 0xc2 "SetCareerStatsUIVars" (name UISetCareerStatsUIVars)	apache-proto-check-g15	2026-12-14		
0x1f5ee0	new	UI command 0xbf "ClearCareerStats" (name UIClearCareerStats)	apache-proto-check-g15	2026-12-14		
0x1f5f20	0x1d32d0	UIPlayMPEGNoFade: UI command table entry "PlayMPEGNoFade" on both sides; 2 of 2 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f5fa0	0x1d3360	UIPlayMPEG: UI command table entry "PlayMPEG" on both sides; 2 of 6 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f61a0	new	parse callback of UI command 0x17 "PlayMPEG" (the new fourth field of the table entry); reads FILE, FADE, INGAME, INTERLACE, AUDIOSTREAM, VALVE, UIVAR, DEST_RECT, SOURCE_RECT, BILINEAR; cites "zanim_menu.cpp"	apache-proto-check-g15	2026-12-14		
0x1f6450	0x1d3410	UISaveConfig: UI command table entry "SaveConfig" on both sides; 1 of 3 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f6520	0x1d3450	sampled; UILoadConfig: UI command table entry "LoadConfig" on both sides; 5 of 5 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f6640	0x1d3570	sampled; UIMC_ChSlot: UI command table entry "MC_ChSlot" on both sides; 2 of 2 paired calls common	apache-proto-check-g15	2026-12-14		
0x1f6790	0x1d3700	UIIsSpaceForSaveGameFile: UI command table entry "IsSpaceForSaveGameFile" on both sides	apache-proto-check-g15	2026-12-14		
0x260320	new	parse callback of the zAnim command REMOVE_DECALS (registered by 0x2603a0 with tick 0x260270); its calloc cites "node_world.cpp"; the tool's unsure pair with zAnimLoadFail is wrong	apache-proto-check-g15	2026-12-14	src/gamez/zNode/node_world.cpp	
0x271500	0x1ac760	_zrdr::IsArray: equal bytes, the only such body in SOCOM 2 (type 4 is the array type of the new node layout); its SOCOM 1 callers in zAnim are gone, SOCOM 2's zReader calls it out of line; now emitted with the zReader accessors 0x271490..0x2714c0	apache-proto-check-g15	2026-12-14		
0x2d2800	0x1be050	CMatrix::Rotate: same size (124), operations 0.935; 2 of 2 remaining SOCOM 1 call places agree (CSealCtrl::PostTick, TickExplosives), the other callers inline it; now emitted among seal_control.cpp's functions	apache-proto-check-g15	2026-12-14		
0x3e7c80	new	parses one vehicle definition (ACTIVATE, COLLISION_BBOX, RECURSIVE, TEAM through the ParseTeamBlock twin 0x1d1d60): the CVehicle counterpart of CTurretDef::Parse, called by the "VEHICLE" reader 0x3e79f0; proposed name CVehicleDef::Parse (guess); the tool's unsure pair with zAnimLoadObjectBlendMode is wrong	apache-proto-check-g15	2026-12-14		guess
removed	0x1ab1b0	zAnimLoadRemoveSatchels: text parse callback of REMOVE_SATCHELS; SOCOM 2 registers REMOVE_SATCHELS with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1ab280	zAnimLoadFireWeapon: text parse callback of FIRE_WEAPON; SOCOM 2 registers FIRE_WEAPON with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1ab6f0	zAnimLoadMessage: text parse callback of MESSAGE; SOCOM 2 registers MESSAGE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1ab8d0	zAnimLoadTimer: text parse callback of TIMER; SOCOM 2 registers TIMER with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1abc30	zAnimLoadDebug: text parse callback of DEBUG; SOCOM 2 registers DEBUG with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1ac770	zAnimLoadObjectDeleteChild: text parse callback of OBJECT_DELETE_CHILD; SOCOM 2 registers OBJECT_DELETE_CHILD with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1ac8c0	zAnimLoadObjectAddChild: text parse callback of OBJECT_ADD_CHILD; SOCOM 2 registers OBJECT_ADD_CHILD with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1aca30	zAnimLoadObjectMotionSIScript: text parse callback of OBJECT_MOTION_SI_SCRIPT; SOCOM 2 registers OBJECT_MOTION_SI_SCRIPT with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1ad1a0	zAnimLoadObjectMotionSIScriptForObject: its only caller is the removed OBJECT_MOTION_SISCRIPT parser	apache-proto-check-g15	2026-12-14		
removed	0x1ad510	zAnimLoadObjectMotion: text parse callback of OBJECT_MOTION; SOCOM 2 registers OBJECT_MOTION with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1af790	CZAnimObjectMotion::GetTranslation: its only caller is the removed OBJECT_MOTION parser	apache-proto-check-g15	2026-12-14		
removed	0x1af9e0	zAnimLoadStopSequence: text parse callback of STOP_SEQUENCE; SOCOM 2 registers STOP_SEQUENCE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1afaf0	zAnimLoadCallSequence: text parse callback of CALL_SEQUENCE; SOCOM 2 registers CALL_SEQUENCE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1afc00	zAnimLoadInvalidateAnim: text parse callback of INVALIDATE_ANIMATION; SOCOM 2 registers INVALIDATE_ANIMATION with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1afd20	zAnimLoadResumeAnim: text parse callback of RESUME_ANIMATION; SOCOM 2 registers RESUME_ANIMATION with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1afe40	zAnimLoadPauseAnim: text parse callback of PAUSE_ANIMATION; SOCOM 2 registers PAUSE_ANIMATION with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1aff40	zAnimLoadStopAnim: text parse callback of STOP_ANIMATION; SOCOM 2 registers STOP_ANIMATION with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b0060	zAnimLoadCallAnim: text parse callback of CALL_ANIMATION; SOCOM 2 registers CALL_ANIMATION with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b03c0	zAnimLoadAnimLODTest: text parse callback of ANIM_LOD; SOCOM 2 registers ANIM_LOD with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b0940	zAnimLoadAnimHealthTest: text parse callback of ANIM_HEALTH; SOCOM 2 registers ANIM_HEALTH with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b0c60	zAnimLoadFail: text parse callback of FAIL; SOCOM 2 registers FAIL with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b0cc0	zAnimLoadRandomWeight: text parse callback of RANDOM_WEIGHT; SOCOM 2 registers RANDOM_WEIGHT with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b0e30	zAnimLoadRangeTest: text parse callback of RANGE_TEST; SOCOM 2 registers RANGE_TEST with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b1390	zAnimLoadNodeRendered: text parse callback of NODE_RENDERED; SOCOM 2 registers NODE_RENDERED with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b1450	zAnimLoadNodeActive: text parse callback of NODE_ACTIVE; SOCOM 2 registers NODE_ACTIVE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b15a0	zAnimLoad_EndIf: text parse callback of ENDIF; SOCOM 2 registers ENDIF with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b1630	zAnimLoad_Else: text parse callback of ELSE; SOCOM 2 registers ELSE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b16b0	zAnimLoad_ElseIf: text parse callback of ELSEIF; SOCOM 2 registers ELSEIF with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b1750	zAnimLoad_If: text parse callback of IF; SOCOM 2 registers IF with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b1800	zAnimLoadBreak: text parse callback of BREAK; SOCOM 2 registers BREAK with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b1870	zAnimLoadEndWhile: text parse callback of END_WHILE; SOCOM 2 registers END_WHILE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b1980	zAnimLoadWhile: text parse callback of WHILE; SOCOM 2 registers WHILE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b1b20	CZAnimMain::AnimParseExpression: its callers were the IF, ELSEIF and WHILE text parsers	apache-proto-check-g15	2026-12-14		
removed	0x1b1fa0	zAnimLoadWait: text parse callback of WAIT; SOCOM 2 registers WAIT with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b2640	zAnimLoadLoop: text parse callback of LOOP; SOCOM 2 registers LOOP with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b2790	zAnimLoadObjectOpacityFromTo: text parse callback of OBJECT_OPACITY_FROM_TO; SOCOM 2 registers OBJECT_OPACITY_FROM_TO with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b2900	zAnimLoadObjectMotionFromTo: text parse callback of OBJECT_MOTION_FROM_TO; SOCOM 2 registers OBJECT_MOTION_FROM_TO with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b3d40	zAnimLoadObjectRotateState: text parse callback of OBJECT_ROTATE_STATE; SOCOM 2 registers OBJECT_ROTATE_STATE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b3f50	zAnimLoadObjectTranslateState: text parse callback of OBJECT_TRANSLATE_STATE; SOCOM 2 registers OBJECT_TRANSLATE_STATE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b41b0	zAnimLoadObjectActiveState: text parse callback of OBJECT_ACTIVE_STATE; SOCOM 2 registers OBJECT_ACTIVE_STATE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b42f0	zAnimLoadObjectBlendMode: text parse callback of OBJECT_BLENDMODE; SOCOM 2 registers OBJECT_BLENDMODE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b4580	zAnimLoadLight: text parse callback of LIGHT; SOCOM 2 registers LIGHT with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b4e50	GetBlendValueSequence: its callers were the removed text parsers (OBJECT_BLENDMODE, LIGHT)	apache-proto-check-g15	2026-12-14		
removed	0x1b5140	GetBlendModes: its callers were the removed text parsers (OBJECT_BLENDMODE, LIGHT)	apache-proto-check-g15	2026-12-14		
removed	0x1b5530	GetBlendMode: its only caller GetBlendModes is removed	apache-proto-check-g15	2026-12-14		
removed	0x1b56a0	zAnimLoadSound: text parse callback of SOUND; SOCOM 2 registers SOUND with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b5b60	zAnimLoadCamera: text parse callback of CAMERA; SOCOM 2 registers CAMERA with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b6cf0	zAnimLoadParticleSource: text parse callback of PARTICLE_SOURCE; SOCOM 2 registers PARTICLE_SOURCE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b8610	zAnimLoadDestructor: text parse callback of DESTRUCTION_SOURCE; SOCOM 2 registers DESTRUCTION_SOURCE with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1b8b20	zAnim_ResetSequenceOffsetStack: its only caller AnimLoadSeq is removed	apache-proto-check-g15	2026-12-14		
removed	0x1b8b30	zAnim_GetSequenceOffsetStackSize: its only caller AnimLoadSeq is removed	apache-proto-check-g15	2026-12-14		
removed	0x1b9ff0	CZAnimExpression::NewCmd: its only caller AnimParseExpression is removed	apache-proto-check-g15	2026-12-14		
removed	0x1ba440	CZAnimExpression::IsOperator: its only caller AnimParseExpression is removed	apache-proto-check-g15	2026-12-14		
removed	0x1c1590	CZAnimMain::AnimParseCmd: part of the text loader; its only caller is removed	apache-proto-check-g15	2026-12-14		
removed	0x1c1610	CZAnimMain::AnimLoadQuadAlignCmd: part of the text loader; its only caller is removed	apache-proto-check-g15	2026-12-14		
removed	0x1c16d0	CZAnimMain::AnimLoadSeq: part of the text loader; its only caller is removed	apache-proto-check-g15	2026-12-14		
removed	0x1c1950	CZAnimMain::AnimLoadAnim: part of the text loader; its only caller is removed	apache-proto-check-g15	2026-12-14		
removed	0x1c2a90	CZAnimMain::AnimLoadNameZRDR: part of the text loader; its only caller is removed	apache-proto-check-g15	2026-12-14		
removed	0x1c2df0	CZAnimMain::AnimLoadAnimList: part of the text loader; its only caller is removed	apache-proto-check-g15	2026-12-14		
removed	0x1c2f50	CZAnimMain::AnimLoadZRDFile: the text loader; its callers now return 1 (Load 0x1e4bf0) or are removed	apache-proto-check-g15	2026-12-14		
removed	0x1c7130	~__vector_imp<CZAnimEx*>: inlined into CZAnimSet::Unload 0x1e8870 (the guarded delete of +8 and of the vector); the tool had it with 0x1e8b30	apache-proto-check-g15	2026-12-14		
removed	0x1c75e0	CZAnimSet::SIScript(const char*, ...): the text SI-script loader; its only caller is removed	apache-proto-check-g15	2026-12-14		
removed	0x1c77c0	load_si_script: reads SI scripts with fscanf; its only caller is removed	apache-proto-check-g15	2026-12-14		
removed	0x1c87b0	_store_frame_data: its only caller load_si_script is removed	apache-proto-check-g15	2026-12-14		
removed	0x1c9470	compressed_pair<allocator<CPnt3D>,...>::first: inlined into insert 0x1e9530 and reserve 0x1e9a00	apache-proto-check-g15	2026-12-14		
removed	0x1c9480	compressed_pair<allocator<CPnt3D>,...>::swap: inlined into insert 0x1e9530 and reserve 0x1e9a00	apache-proto-check-g15	2026-12-14		
removed	0x1d0ba0	zAnimLoadUIAppMenu: text parse callback of ui::UI_APP_COMMAND; SOCOM 2 registers ui::UI_APP_COMMAND with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1d0d20	zAnimLoadUIMenu: text parse callback of ui::UI_COMMAND; SOCOM 2 registers ui::UI_COMMAND with a null parse callback	apache-proto-check-g15	2026-12-14		
removed	0x1d1050	UIRefreshGameListInfo: UI command 0x9f "RefreshGameListInfo" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d1480	UICanLadderPressDown: UI command 0x67 "CanLadderPressDown" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d14d0	UICanLadderPressUp: UI command 0x66 "CanLadderPressUp" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d1500	UILadderDown: UI command 0x65 "LadderDown" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d1540	UILadderUp: UI command 0x64 "LadderUp" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d1890	UINetCnfDeleteAll: UI command 0x89 "NetCnfDeleteAll" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d18a0	UINetSaveCombo: UI command 0x78 "NetSaveCombo" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d19b0	UINetGetIFCInfo: UI command 0x7b "NetGetIFCInfo" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d19c0	UINetGetDevInfo: UI command 0x7a "NetGetDevInfo" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d19d0	UINetUpdateIFCVars: UI command 0x79 "NetUpdateIFCVars" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d19f0	UINetSaveIfc: UI command 0x77 "NetSaveIfc" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d1a00	UINetGetDevIndex: UI command 0x7c "NetGetDevIndex" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d1a10	UINetSaveDev: UI command 0x76 "NetSaveDev" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d1a20	UINetAddCombo: UI command 0x75 "NetAddCombo" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d1a30	UINetAddIfc: UI command 0x74 "NetAddIfc" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d1a40	UINetAddDev: UI command 0x73 "NetAddDev" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d1b90	UINetCnfGetDispNames: UI command 0x71 "NetCnfGetDispNames" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d1e20	UINetCnfCount: UI command 0x6f "NetCnfCount" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d3400	UICoopMissionExists: UI command 0x43 "CoopMissionExists" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d36c0	UIMC_Uninit: UI command 0x5f "MC_Uninit" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
removed	0x1d36e0	UIMC_Init: UI command 0x5e "MC_Init" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g15	2026-12-14		
```

## New and removed

- **Really new (68, plus 8 SOCOM 2 sides of wrong pairs).**
  - The callbacks of the 13 new commands, their helpers 0x1d8dc0 and 0x1d8f60, the child walk
    0x1daa00 (SCALE_COLOR's tick 0x1e0e80 was a wrong pair).
  - 38 UI commands (0x1f2160 was a wrong pair), 7 UI parse callbacks (0x1f14d0 was a wrong pair), and the `CRdrEditor` reader
    builder 0x1f2660 shared by UpdateAcctInfo, DeleteMUISPersona and LobbyConnect.
  - `CZAnimSetSave`'s per-member template copies 0x1e8a60, 0x1e8ad0, 0x1e8b30, 0x1e8d40, 0x1e8d80,
    the out-of-line clear 0x1e8310, and the shared vector destructor copy 0x1dabb0.
  - 0x1e4e80 (frees a `$gp`-held buffer allocated in anim_main.cpp), 0x260320 (REMOVE_DECALS
    parse), 0x3e7c80 (vehicle definitions).
- **Really removed (83, plus 6 SOCOM 1 sides of wrong pairs).**
  - 43 text parse callbacks of built-in commands and the two UI parsers `zAnimLoadUIMenu` and
    `zAnimLoadUIAppMenu`.
  - Their helpers and the text loader: `GetBlendValueSequence`, `GetBlendModes`, `GetBlendMode`,
    `AnimParseExpression`, `NewCmd`, `IsOperator`, `GetTranslation`,
    `zAnimLoadObjectMotionSIScriptForObject`, `zAnim_ResetSequenceOffsetStack`,
    `zAnim_GetSequenceOffsetStackSize`, `AnimParseCmd`, `AnimLoadQuadAlignCmd`, `AnimLoadSeq`,
    `AnimLoadAnim`, `AnimLoadNameZRDR`, `AnimLoadAnimList`, `AnimLoadZRDFile`,
    `CZAnimSet::SIScript(const char*, ...)`, `load_si_script`, `_store_frame_data`.
  - 21 UI commands dropped from the table (listed above).
  - Inlined: the two `compressed_pair` helpers of the `CPnt3D` vector and `~__vector_imp<CZAnimEx*>`.

## Still unsure

- **IsSwitchTeamsOK (0x1f2cd0) as a renamed `UIIsTeamGame`.** Kept as one function, because the
  table slot, the code place and the shape are kept. If a renamed UI command should count as new,
  the line splits into `0x1f2cd0 new` and `removed 0x1d1240`.
- **The element types of `CZAnimSetSave`'s +0 and +24 vectors** are unknown. Their methods still use
  `vector_pod<unsigned>`, so they are pointer vectors; the separate copies show the types differ.
- **0x1dabb0 and SOCOM 1's `~__vector_pod<unsigned>` 0x14d9b0.** The clib note pairs 0x14d9b0 with
  0x224570 by its two callers. 0x1dabb0, an identical copy, stands at 0x14d9b0's call places in four
  more paired callers (`CZAnimSet::Unload`, `WipeoutTextureAssetCharacters`,
  `CWorld::GarbageCollect`, `Particle::FreeNodePool`). It is left `new` here, as one of several
  per-type copies.
- **Guessed names**: `CZAnimSetSave::Clear` for 0x1e8310, `vector<CPnt3D>::~vector` for 0x1e8ad0,
  `CVehicleDef::Parse` for 0x3e7c80. What 0x1e4e80's buffer (`$gp` -0x6914) holds is not known.

## Open questions for the user

The owner column of the block carries these proposals; please confirm or move them.

- **0x1e0e80..0x1e1340** (SCALE_COLOR, IRIS_EFFECT and BLUR3D ticks): the list gives this range to
  `zanim_cmd_parse.cpp` only because of the wrong pair 0x1e0e80 / `zAnimLoadWhile`. The ticks sit
  between the OBJECT_BLENDMODE tick 0x1e04e0 and the LIGHT tick 0x1e15b0, and 0x1e0720 cites
  "zanim_cmd_tick.cpp": proposed `zanim_cmd_tick.cpp`.
- **Unplaced new rows**: 0x1da8e0..0x1dabb0 and 0x1e0720..0x1e1340 to `zanim_cmd_tick.cpp`;
  0x1e8c90 to `zanim_set.cpp` (`SaveNodeStates`' place).
- **0x1e4e80** to `anim_main.cpp`: its free call cites "anim_main.cpp" and it sits just before
  `ZAnimWildcardApply` 0x1e4ec0, the first anim_main.cpp function. The list ends `zanim_load.cpp` on it.
- **0x1ebb60** to `zanim_anim.cpp` (list b's file): it stands between `CreateInstanceNode` and
  `GetNodes`, as `CZAnim::SaveNodeStates` does in SOCOM 1. The `zanim_set.cpp` range then ends at
  0x1e9bb0.
- **0x260320** to `node_world.cpp` (its calloc cites the file; the zNode note has its tick and
  registration).
- **0x3e7c80** goes with the new `CVehicle` code 0x3e6f50..0x3e85d0 (zVehicle note); that block's
  unit is still open.
- **0x2d2800** (`CMatrix::Rotate`, inside seal_control.cpp's range) and **0x271500**
  (`_zrdr::IsArray`, beside zReader's accessors 0x271490..0x2714c0): do inline functions keep their
  SOCOM 1 owner (`zanim_cmd_tick.cpp`, `zanim_cmd_parse.cpp`) or move to the unit that now emits
  them? The block leaves their owner empty.

## Findings outside these lists

- **zAnim list b.**
  - 0x1ecf40 is not `CZAnim::SaveNodeStates` (that is 0x1ebb60). It calls `GetNodes` and
    `CreateInstanceNode`; its callers `FindClones`, `ParseNetworkPacketArgs`, `ActivateArgV` and
    `OnWeaponHit` call it where SOCOM 1 calls `ClearNodePtrs`, `CreateInstanceNode` and `GetNodes`.
  - 0x1efec0 is `CZAnimExVector::Free` (SOCOM 1 0x1d03e0, which the tool has removed) with
    `~CZAnimEx` inlined: per element it stores the vtable 0x553960, calls `SetNodeEx` and deletes.
    `CZAnimSet::Unload` calls it where SOCOM 1 calls `Free`, so the tool's pair with `~CZAnimEx`
    0x1d04d0 is doubtful.
  - 0x1fac20 (parse callback of SendChatText and SendMediusChat: ARGUMENT, RECIP_UIVAR) and 0x1fadd0
    (CopyUIVar's parse callback, "From") cite "zanim_menu.cpp": the file has a second range.
  - New UI commands outside list a: ChoosePrimary 0x1fcfe0, ChooseSecondary 0x1fcec0, ChooseEquip1-3
    0x1fcde0 / 0x1fcd00 / 0x1fcc20, UpdateSelItemValves 0x1fcc10, VCButton 0x1f9160,
    GameHasSpectatorPassword 0x1f84e0, ClanGameClosed 0x1f8690, DoAllSelCharsHaveEquip1-3 0x1fbe10 /
    0x1fbe00 / 0x1fbdf0, HostLANGame 0x1f94a0, ClanGameSwapSides 0x1f8710, CanJoinRoom 0x1f8860,
    CopyUIVar 0x1fbe20, GameRejectsRank 0x1f8610; and elsewhere GetServerList 0x449680,
    DownloadPatch 0x240850, DeletePatch 0x240810. Dropped outside list a: SetSkbPurpose 0x1d7550,
    StoreSOP 0x1d5050.
  - The scratch scripts `cmdtab.py` and `uitab.py` join both registrations and the whole UI table by
    name; they settle most of list b's table entries too.
- **zAI.** `ai::ACTION`, `ai::DOOR` and `ai::SPECIAL` are no longer registered. New: `ai::CREATE`
  (parse 0x313120, tick 0x312f00), `ai::DRAIN` (parse 0x312b80, begin 0x312a60, tick 0x312930, end
  0x312810), `ai::GROUP` (0x30f620 / 0x30f040 / 0x30ef10 / 0x30ee00) and `ai::TURRET` (0x304da0 /
  0x304b20), all registered by 0x313570; `ai::LOOKAT` gained an end callback 0x30cde0. The tool
  pairs `CTDoor::Tick` 0x2cf270 and `CTDoor::End` 0x2cf200 with DRAIN's tick and end: either DOOR
  became DRAIN or those pairs are wrong.
- **Other new commands** (by registration): NVG_NOISE, EXECUTE_ACTION and REMOVE_DECALS (settled in
  the zFTS and zNode notes); RESET_BODY_PARTS (registered by 0x2d57d0: parse 0x2d5730, tick
  0x2d56a0); VBIT (0x352910 / 0x352900) and VWATCH (0x352770 / 0x3526d0), registered by 0x353b30.
- **Library.** Besides 0x1dabb0, `CZAnimSetSave` shows that SOCOM 2 emits separate identical
  constructor and destructor copies per vector type where SOCOM 1 called the shared
  `vector_pod<unsigned>` ones: identical 20-byte constructors and 112-byte destructors should be
  paired by member offset or call place, never by bytes. The shared constructor 0x1e8d20 (exact with
  0x172e10) still has five callers outside zAnim.
- **zSeal / zReader.** `CMatrix::Rotate` 0x2d2800 and `_zrdr::IsArray` 0x271500 are settled here.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 38 (2 in the list) | 37 | 1 (0x1e8d40, one member off) |
| deviating | 139 (79 `below-line` and 1 call-conflict in the list, 15 sampled) | 138 | 1 (0x1e8b30, 0.741, found by the cross-check) |
| unsure | 8 | 1 (0x2d2800) | 7 (0x1e0e80, 0x1e8a60, 0x1ebb60, 0x1f14d0, 0x1f2160, 0x260320, 0x3e7c80) |
| new | 71 | 68 | 3 missed pairs (`CZAnimSet::SaveNodeStates`, the `CPnt3D` vector constructor, its `clear`) |
| removed | 83 | 83 | 0 |

- Sample: 15 sampled rows, all confirmed.
- What the tool missed most:
  - callbacks: a new SOCOM 2 callback took the place of a removed SOCOM 1 parser of similar shape;
    registrations and the UI table name every callback and settle these at once;
  - identical template copies: four 20-byte constructors and three 112-byte destructors, paired by
    position one member off;
  - inlining across the pair: SOCOM 1's `Start` inlines `CZAnim::SaveNodeStates`, so the call place
    pointed at the callee's name.
