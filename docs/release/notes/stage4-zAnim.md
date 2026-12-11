# Stage 4: gamez/zAnim, part A (zanim_anim, zanim_set, zanim_load, zanim_sequence, anim, anim_main)

Part A of gamez/zAnim: the rows of `src/gamez/zAnim/zanim_anim.cpp` (61 deviating, 2 new,
7 removed), `zanim_set.cpp` (13 deviating, 1 removed), `zanim_load.cpp` (4), `zanim_sequence.cpp`
(1), `anim.cpp` (3) and `anim_main.cpp` (24), the module's header `zanim.h` for the classes these
files own, and the statics of `anim.cpp` / `zanim_anim.cpp`. Part B (`zanim_cmd_parse.cpp`,
`zanim_cmd_tick.cpp`) writes `stage4-zAnim-b.md`, part C (`zanim_menu.cpp`) `stage4-zAnim-c.md`.
Worker `socom-release-stage4-w28`, 2026-12-04.

Second agent: `socom-release-stage4-check-k28`, 2026-12-04: no fault; CZAnim's layout at 24 offsets and against the port compiler's, both vtables word for word, State and its seven call sites, the version test (33), InitializeAnimNames' 177 pairs by bytes, all 159 exact pairs and 461 literal references, the 96 allocation line tags; five data pairs corrected (m_defuse, three AnimTypes, one size): matches the release.

Method: both executables' objdump listings (`build/release/stage4-check-k8`) sliced per map row
and diffed with branch targets, callees and data addresses folded through the maps; a classifier
sorted the 106 deviating pairs into offset-only (CZAnim's +8), line-tag-only and real changes;
every real one read in full in the release. Then by script for all 265 paired functions of the
six files: every string literal by bytes (432 references), every data row they load or take the
address of word by word (180 rows, 227 words, and the 143-word animTypeNames table; three jump tables compared by their case pattern),
the global-flag loads of every deviating pair, and the conditional branches with their compare
operands (constants against loaded values). Vtables word for word (vt.py). Ghidra not needed.

## Layouts

### CZAnim (96 bytes, 104 in the release)

Proven by `_calloc(104, 1, ...)` in Copy (0x1c9e28 (release)), the list stride in
CZAnimSet::NewAnim / Anim(int) (`(i * 13) << 3`, 0x1c8bc4 (release)) and the realloc size there
(`li a2,104`, 0x1c8d40 (release)), `0x4ec4ec4f` / `sra 5` (divide by 104) in
CZAnimSet::GetAnimIndex (0x1c8c5c (release)), and every member access of the 61 deviating
zanim_anim.cpp rows (all members from +0x1c read 8 bytes further).

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x1c | `void (*m_end_callback)(CZAnim *, void *)` (new; guess: name and type) | State calls it with (this, +0x20) after the cleanup sequence and clears both (`lw v1,28(s1)`, `jalr v1`, 0x1ccdc4 .. 0x1ccde0 (release)); CNodeAction::ExecuteAction stores OnActionDone (0x200eb8 (release)), the only store of a callback (0x200f50 is loaded nowhere else) |
| - | +0x20 | `void *m_end_callback_data` (new; guess: the name) | ExecuteAction stores the action (0x200ebc (release)); State passes it (`lw a1,32(s1)`) |
| +0x1c | +0x24 | `m_nameindex_table` | `addiu a0,sX,36` before every CZAnimNameIndexTable call (AddName 0x1cb6f0, GetName, Name ... (release)) |
| +0x24 .. +0x5c | +0x2c .. +0x64 | `m_animEx` .. `m_sibling_anim` | +8 each (Unload 0x1c99c8 `lw 100`, HealthInit `lw 48`, SeqValid `lw 92 / 96`, State `lbu 56 / 59`, ... (release)) |

GCC lays CZAnim out as both executables (no vtable).

### _zanim_sound (12 bytes, 16 in the release)

| prototype | release | member | evidence |
|---|---|---|---|
| +0x0, +0x2 | +0x0, +0x2 | `name_index`, `stop_on_exit` | GetSoundRef `lh 0` / `sh s1,0`, StopSounds `lh v0,2` (release) |
| - | +0x4 | `f32 fade_out_time` (new; guess: the name) | GetSoundRef stores -0.1 (`0xbdcccccd`, 0x1cb274 (release)); zAnimSoundTick stores the command's value (0x1bf104 (release)); StopSounds fades a stop-on-exit sound out over it when above 0 (0x1cc984 (release)) |
| +0x4 | +0x8 | `sound_handle` | GetSoundRef `sw v0,8(s0)` (0x1cb2a4 (release)) |
| +0x8 | +0xc | `sound_instance` | StopSounds `lw a0,12(v1)`; Copy `sw zero,12(v0)` (release) |

Stride 16: `(n + 1) << 4` in GetSoundRef (0x1cb230), `addiu s1,s1,16` in StopSounds, calloc(16, n)
in Copy (0x1ca138 (release)).

### CZAnimEx, CNodeEx vtables (7 slots -> 3; each release table is 5 words, 20 bytes, padded to 32 by the next object)

`__vt__Q23zdb7CNodeEx` 0x4892a0 and `__vt__8CZAnimEx` 0x489320 (release), word for word: RTTI,
0, OnWeaponHit (CZAnimEx's own), CNodeEx::OnAction, then +0x10 the new slot: CNodeEx's 0x1d0770
(`return false`) and CZAnimEx's 0x1c9770 (`health (+0x1c) > 0`). OnMove, OnDelete, OnCopy,
OnDoubleClick, OnSelect (+0x10 .. +0x20 in the prototype) are gone. `znode.h` (zNode) already
declares the three slots; `zanim.h` adds CZAnimEx's `virtual bool IsAlive()`. CZAnimEx's own
members are unchanged (+0x4 anim .. +0x20 health max).

### AnimSet statics and AnimTypes

| prototype | release | static | evidence |
|---|---|---|---|
| 0x4761d4 | 0x48e068 | `AnimSet::m_defuse` | Load(_zrdr*) stores the "defusebomb anim set" there (`sw v0,-26120(gp)`, 0x2dec74 (release)); read by CZSealBody::InStateProne / Crouch / Stand, SealAnim and two new seal_body functions (0x28449c .. 0x2aff90 (release)) |
| - | 0x48e06c | `AnimSet::m_restrained` (new; guess: the name) | Load stores the "Restrained anim set" (0x2dec9c (release)); read by CZSealBody::WeaponHitAnim (0x29d344, 0x29d4d4, 0x29d7c8 (release)) |
| 0x4750a8 | 0x48cbb8 | `AnimTypes::FireStand` | "Fire stand"'s type stored there (0x2d9644 (release)) |
| 0x47526c, 0x475270 | 0x48cd7c, 0x48cd80 | `DeathStandChest03`, `PistolDeathStandChest03` | their strings' types stored there; DefineFPAnims reads them as the pair it was |
| - | 0x48cd84 .. 0x48cdac | 11 new types: `DeathBuddyCrouch01`, `DeathBuddyProne01`, `CrouchFlinch`, `ProneFlinch`, `FlinchRightArm`, `FlinchLeftArm`, `FlinchRightLeg`, `FlinchLeftLeg`, `HitStomach01`, `HitShoulder`, `Hit01` (guesses: names from the strings) | InitializeAnimNames; initial -1 (`ffff`) |
| - | 0x48cdd8 | `GuardRestrainedDeath` (guess) | the same |
| - | 0x48ce5c .. 0x48ce78 | 8 new types: `Surrender`, `SurrenderLoop`, `Cough`, `CoughStagger`, `FlashbangCower`, `FlashbangCower2`, `CrouchFlashbangCower`, `CrouchFlashbangCower2` (guesses) | the same; the data map counts them inside PistolLadderSlideLand's row (34..36 bytes), so their marks are plain comments |

The data map pairs m_defuse (0x4761d4) with 0x48e06c and has 0x48e068 as a new seal_body.cpp
object; by the stores it is the other way round (see "Doubts"). FireStand, DeathStandChest03 and
PistolDeathStandChest03 are the map's unsure / removed + new rows of the same statics.

## Deviating

Offset-only (source unchanged; CZAnim's members from +0x1c 8 bytes on), 50 rows: the six
CZAnimMain Sequence* (0x1c44d0 .. 0x1c4a20), SeqValid, SeqFirst, SeqAppendCmd, NewSeq,
GetAnimIndex, ActivateBegin, AnimLoadAnim (anim_main / zanim_load); ExecuteSpecialSequence,
LoadSaveNodeStates, LoadNodeNames, GetNodeRefName, GetName x2, AddName, AddValve, Name,
ClearValvePtrs, ClearNodePtrs, CreateRootNode, SaveNodeStates(bool), GetNodes, GetNodeRef, GetNode,
StopLights, DeleteParticleSources, GetRootNode, Resume, Pause, Running, GetAvailable, MakeClones,
Refresh, GetHealth, HealthInit, OnWeaponHitInit (zanim_anim); CZAnimSet's GarbageCollect, Stop,
Reset, Start, Anim x2, GetAnimIndex, NewAnim, Load (the 104-byte stride).

Line tags only (with or without the offsets): ZAnimWildcardApply 1883, the two name tables'
Load / Unload / AddName (1493 .. 1513, 1627 .. 1672), Close 1914, CZAnimSet::Unload 1150 / 1166 /
1181, LoadSIScript 1322 / 1330, AddNewNodeRef 2506 / 2528, GetCallAnimRef x2 2402, GetTexture
2337, GetParticleSource 2297, GetValve 2257, GarbageCollect 1761 .. 1843, CZAnim::Unload 2931 ..
3029, ActivateEx 485, CZAnimArgCharP's Copy 680 / destructor 692 (the prototype's in comments).
The anim archive walks (LoadZAR x2, the name table's Load, CZAnimSet::Load / LoadSIScript) also
take zArchive's key children as an array: their iterator loops compile to it unchanged.

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x1ccb30 | 0x1cc080 | `CZAnim::State` | after the cleanup sequence of a stopped running anim: the end callback (+0x1c) called with (this, +0x20) when set, both cleared (0x1ccdc4 (release)) | so |
| 0x1c97a0 | 0x1c88c0 | `CZAnim::Load` | `State(1)` after the parameters where the prototype called StopParticleSources, StopSounds, StopLights, StopAnims and stored the state; tags 3117 / 3129 | so |
| 0x1c9e00 | 0x1c8fd0 | `CZAnim::Copy` | 104-byte calloc; `State(1)` twice for the Stop* calls; 16-byte sound records; tags 2734 .. 2852 | so |
| 0x1cce10 | 0x1cc340 | `CZAnim::Tick` | a finished anim: `State(5)` (0x1ccf54 (release)) | so |
| 0x1cd000 | 0x1cc610 | `CZAnim::Stop` | a running anim: RemoveTask, then `State(5)` with the current anim / sequence saved around it (0x1cd0fc (release)) | so |
| 0x1cdc40 | 0x1cd210 | `CZAnim::Reset` | the inlined sibling Reset calls `State(1)` on the copy first (0x1cdcc8 (release)); ends in `State(1)` (0x1cdd24 (release)) | so |
| 0x1cfa80 | 0x1cf0f0 | `CZAnim::Activate` | `State(2)` for the two stores (0x1cfae4), a refused activation `State(5)` (0x1cfc38 (release)) | so |
| 0x1cc940 | 0x1cbe70 | `CZAnim::StopSounds` | a stop-on-exit sound with a fade time > 0: `FadeOut(t)`, `TerminateOnFinish` (0x1cc9a0); no instance but a headset sound (`m_isHeadsetStream`): `Headset::ftsGetHeadset()->StopSound(255, snd)` (0x1cca28 (release)) | so |
| 0x1cb1c0 | 0x1ca4f0 | `CZAnim::GetSoundRef` | a new record's fade time -0.1; tag 2376 | so |
| 0x1cdac0 | 0x1cd160 | `CZAnim::Start` | before the set's first start (`m_WasStarted` 0) every found node with a save flag goes to `CZAnimSet::SaveNodeStates(ref)` (0x1cdb30 (release)) | so |
| 0x1cd9d0 | 0x1cd0a0 | `CZAnim::RestartClones` | the same per anim through `SaveNodeStates(false)` after ClearValvePtrs (0x1cda34 (release)) | so |
| 0x1cd580 | 0x1ccc70 | `CZAnim::FindClones` | the same for the root and each clone (0x1cd674, 0x1cd7d4 (release)); the re-root no longer tests the root it has (0x1cd5d4, 0x1cd734 (release)) | so |
| 0x1cff10 | 0x1cf660 | `CZAnimEx::OnWeaponHit` | the re-root without that test (0x1cffd8 (release)); sqrtf inline (compiler) | so |
| 0x1cb970 | 0x1caca0 | `CZAnim::CreateInstanceNode` | the full instance becomes the root without that test (0x1cba38); tags 2130 / 2133 | so |
| 0x1cf110, 0x1ce340 | 0x1ce750, 0x1cd960 | `ActivateArgV`, `CZAnimArgList::ParseNetworkPacketArgs` | the inline re-root (the port's `ReRootAnim`) without that test (0x1cf290, 0x1cf4dc, 0x1ce47c (release)); ActivateArgV's tag 680 | `ReRootAnim` without the test |
| 0x1cdf40 .. 0x1ce140 | 0x1cd5c0 .. 0x1cd770 | `CZAnim::SequenceRunning`, `SequenceExists`, `Resume`/`Pause`/`Stop`/`ActivateSequence` | the current sequence saved and restored (`lw s0,0x4b31dc`); the prototype set it NULL afterwards | so |
| 0x1c4c80 | 0x1c3ca0 | `CZAnimMain::SeqTick` | the command loop stops at a stopped anim only when it no longer runs: `state == 5 && !Running()` (0x1c4ed4 (release)) | so |
| 0x1c62e0 | 0x1c52e0 | `CZAnimMain::InvExp` | compiler only: `cvt.w.s` for fptosi | mark |
| 0x1c63a0 | 0x1c53b0 | `CZAnimMain::Open` | `m_version = 33` (was 30, 0x1c6420 (release)); the inline Close's tag 1914 | so |
| 0x1c13a0 | 0x1c0340 | `LoadZAR(CZAnimZAR *, const char *)` | an archive must have version 33 (0x1c1430 (release)) | so |
| 0x1c0f20 | 0x1bfe90 | `LoadZAR(const char *, const char *)` | source unchanged: the inlined OpenZAR (180-byte CZAR, Open's fifth argument 0) and LoadZAR (version 33) | mark |
| 0x1c1290 | 0x1c0240 | `OpenZAR` | source unchanged: CZAR 180 bytes (was 164), Open's fifth argument 0 (zArchive's default) | mark |
| 0x1c4210 | 0x1c3230 | `GetDatabaseNode` | source unchanged: CWorld's member at +0x6b8c 16 bytes further (zNode) | mark |
| 0x1c6570 | 0x1c5580 | `CZAnimSetSave::Reset` | the saved parent restored through NULL-tested parents (current before DeleteChild, saved before AddChild; 0x1c6604, 0x1c6620 (release)) | so |
| 0x1c87b0 | 0x1c78f0 | `_store_frame_data` | compiler only: fabsf and float compares (were fabs and double compares) | mark, comment |
| 0x1de4d0 | 0x1dcde0 | `GetFractionalRotations` | each acosf clamped inline: 0 from 1 up, pi from -1 down (0x1de524, 0x1de5c4, 0x1de6e8 (release)); sqrtf inline | a file-local `ClampedAcos` (guess: an inline of the source) |
| 0x2d95c0 | 0x2c7ef0 | `InitializeAnimNames` | 177 name / static pairs (was 157): the 157 in the same order with the same strings (both ELF quirks kept), 20 new types | regenerated from the release (ian.py / ian_gen.py in the scratch folder) |
| 0x2d1f50 | 0x2c0970 | `AnimSet::DefineFPAnims` | one new entry, ProneCover -> PistolProneCover (pistol type), before StepUp's (0x2d6fc8 (release)); malloc tag 1408 | so; `_malloc(..., "anim.cpp", 1408)` for zmalloc's `__LINE__` |
| 0x2dea60 | 0x2ccad0 | `AnimSet::Load(_zrdr *)` | else "Restrained anim set" -> the new `m_restrained` (0x2dec88 (release)) | so |

## New and removed

| release | function | name | placement |
|---|---|---|---|
| 0x1c9770 | `CZAnimEx::IsAlive()`: `!(m_health <= 0)` | the user's decision, row 25 | zanim_anim.cpp, last (below Load, the release's order) |
| 0x1d0770 | `zdb::CNodeEx::IsAlive()`: `return false` | guess (sheet row 26, undecided) | inline in znode.h (zNode); its mark in zanim_anim.cpp above OnWeaponHitInit |

Removed (fence kept, `release: removed` mark): `CZAnim::StopParticleSources` and
`CZAnim::StopAnims` (their callers call State; State keeps the particle loop and the called-anim
loop inline, as in both executables); `CZAnimSet::SaveNodeStates()` (CMission::ZAnimLoad dropped
its call: zFTS; Start / FindClones / RestartClones save per anim). OnMove, OnDelete, OnCopy,
OnDoubleClick, OnSelect had no source (compiler-made; their artifact lines stay).

## Statics and data

- Marks: the AnimTypes and AnimSet rows above; the CNodeEx / CZAnimEx vtables (0x4892a0,
  0x489320 (release)) as marks in zanim_anim.cpp; the new strings of InitializeAnimNames
  (0x46d8b0 .. 0x46dd00) and Load's 0x46de00 named in those functions' marks.
- Size-only (no mark): @2335 (0x48cbb4), PistolDeathStandLarm01 (0x48cd78).
- Compared by bytes: 432 string references of the 265 paired functions (the only differences are
  the new strings above); 180 data rows (227 words) they read: equal, the three jump tables
  (ParseNetworkPacketArgs @5046, AddNetworkPacketArgs @5151, ActivateArgV @5741) with the same
  case pattern and order; `animTypeNames` (exact AnimSet::Load()) equal word for word.
- Exact pairs edited: none.

## Touched outside the module

- `src/gamez/zFTS/fts_action.cpp` (zFTS, checked; its waiting lines): ExecuteAction stores
  `m_handle->m_end_callback = OnActionDone` and `m_end_callback_data = this` (0x200eb8 /
  0x200ebc (release)); its mark and comment updated, `stage4-zFTS.md`'s three waiting lines too.
- `docs/release/notes/stage4-zNode.md`: its zAnim waiting line (the CZAnimEx override) done.

## Collected from the other notes

Sorted by the owner file of the function (the map's owner column).

### Part A (this note): done

- CZAnim +0x1c / +0x20 (zFTS): the layout, State's call, ExecuteAction's stores.
- CZAnimEx::IsAlive 0x1c9770 and the three CNodeEx overrides returning int (zNode): the override
  and the vtable marks; OnWeaponHit returns int in both executables (written by zNode's pass).
- zValve: `CZAnim::AddValve` / `GetValve` marked (offsets only).
- zArchive: LoadZAR / OpenZAR: 180-byte CZAR, Open's fifth argument 0: compile unchanged (marked);
  the key children arrays (the anim loaders' loops): unchanged.
- zWeapon / zEntity: the "drop_item" `ActivateArg(1, 3, node, 0)` returns the copy: ActivateArg is
  an exact pair; nothing owed.
- zBody / zSoftImage / zBone: their classes in `zanim.h` (CHoming, CZBodyAnimBlend,
  CZSIScriptCommon, CZSIScript::Load(int)) are those modules' work and marked; `ACTIVE_ANIM::SetTime`
  (0x1e29d0) is zBody's (body.cpp). Nothing of part A's owed.

### For part B (`zanim_cmd_parse.cpp`, `zanim_cmd_tick.cpp`)

- zParticle: `zAnimParticleSourceTick` (0x1bfde0 (release)): `EnableBBox(true)` for flag
  0x40000000 and the squared fades / distance, done compile-and-behaviour-only: mark them.
- zSound: the 0x400 site plays with `CSndJukebox::Play(MODE_1, ...)` (0x1bf288 (release)),
  edited compile-only: mark it.
- zSound (new here): `zAnimSoundTick` stores the command's fade time into the sound record's new
  +0x4 (`fade_out_time`, 0x1bf104 (release): the float at cmd + the halfword at cmd+18). Done (zAnim
  part B, 2026-12-04: the tick stores it).
- zWeapon: `zAnimFireWeaponTick` calls `SetAnimFired(true)` in a network game (0x1b8f08
  (release)); the new REMOVE_SATCHELS parser 0x1ab1b0 and tick 0x1b8b50 call
  `CZWeapon::RemoveSatchels`.
- zTwoD / zFTS: `zAnimMessageTick` calls the new `Add_Message(text, centered, scale)` and
  `(text, r, g, b, centered, scale)` (0x1c0cbc / 0x1c0cdc (release)) with the float from cmd+12.
- zNode: `zAnimObjectMotionTick` calls the bool overloads of `CWorld::GetAltitude` /
  `GetIntersect`; zMath: it copies CZSIObject's rotations byte-wise (16-aligned CQuat).
- zAnim (map): zAnimTimerTick is 0x1c0d00 and gained the TIMER parser's six test modes.
- The user's command casts (`_zanim_cmd_hdr *` to per-command records) belong to the parsers and
  ticks.

### For part C (`zanim_menu.cpp`)

- zFTS: `UIHaveBeenBannedFromGame` (0x1d2780 `j IsVotedOut`, done compile-only), `UICheckJoinMP`
  (sets CZNetGame +0xb0), the new 0x1d10f0 (CheckTeamStatus, sets +0xb1), 0x1d7490
  (UpdateMpFinalStatsUiVars, the only caller of Apps/FTS/state's `TickMpStats`).
- zSound: "FadeAllSounds" 0x1d1840 calls `CSndInstance::FadeSounds`.
- zNetwork: UIRefreshGameListInfo 0x1d1050 -> `theLobby.RefreshGameInfo(c2d)`,
  UIGetClanMessages 0x1d2ab0 -> `GetClanMessages(true)`, UIGetUsagePolicy 0x1d2ae0 ->
  `GetUsagePolicy()`; the seven `UINet*` bodies written out in `stage4-zNetwork-b.md` (with
  ezNetCnf declarations and offline stubs) and the compile-only stubs left there.
- zUI: UISwitchMenu without LOAD_SCREEN / MENU_SCREEN; UIStoreOptions calls
  `UpdateSystemTuners`; BackgroundMPEG 0x1d2d20 passes its movie name to
  `CMenuState::RestartBackgroundMPEG`; UiApplyStickPreset writes "STICK_INERTIA" = 1 - stick 1's
  inertia; 0x1d69c0 is CWrappedText's out-of-line constructor; GetPopUp's CPopUpDialog is 2928
  bytes, `__vt__12CPopUpDialog` 0x48af00.
- zInput: UISetStickPreset's inertia read (done compile-only); UIStoreOptions' inertia read.
- zUtil: `UIRebootIOP` picks the mode from its argument ("Singleplayer" 1, "Multiplayer" 2,
  "NetConfig" 3, "MainMenu" 4); `UIMC_Changed` 0x1d36b0 = `theMemCard.CheckCard(true)`.
- Apps/FTS/state: UIPlayMPEG's SetMovie(..., true) (done compile-only); PlayMPEGNoFade 0x1d32d0
  calls SetMovie(name, false). Apps/FTS: 0x1d3320 reads theGame +0x200.
- The data rows owned by zanim_menu.cpp (UICommandTable, the new strings 0x4639xx .. 0x4641xx,
  g_MenuStack, 0x580500 ...).

## Other modules must follow

- **gamez/zSeal**: the new AnimTypes are read by CSealCtrlAi::OnStunDamage (FlashbangCower,
  FlashbangCower2, CrouchFlashbangCower, CrouchFlashbangCower2, CoughStagger: 0x273e9c ..
  0x273f0c (release)), CZSealBody::WeaponHitAnim (DeathBuddyCrouch01 / Prone01,
  GuardRestrainedDeath, Surrender, HitStomach01, HitShoulder, Hit01, and `AnimSet::m_restrained`:
  0x29d234 .. 0x29d894 (release)), CAiSSurrender::Tick (Surrender, SurrenderLoop: 0x2fda54
  (release)); `AnimSet::m_defuse` by CZSealBody::InStateProne / Crouch / Stand, SealAnim and two
  new seal_body functions (0x28449c .. 0x2aff90 (release)). Done with zSeal (2026-12-10): seal_ai.cpp:OnStunDamage; seal_env.cpp:WeaponHitAnim; seal_airesponse.cpp:CAiSSurrender::Tick; seal_body.cpp (m_defuse).
- **Data map**: 0x48e068 is m_defuse, 0x48e06c the new restrained set (see Doubts).

## Behaviour risks for stage 5

- The ZAnim version is 33: an anim archive (`zanim.zar`) of version 30, the prototype's data, is
  refused (LoadZAR returns true and loads nothing). The port needs the release's archives.
- An action's anim now calls OnActionDone when it stops after its cleanup, so CNodeAction's
  IsReady / done count work.
- The first set start saves node states per anim (Start, FindClones, RestartClones) where
  CMission::ZAnimLoad saved them for both sets before.
- A stopped anim's sequences keep ticking while its particle sources run (SeqTick).
- Stop-on-exit sounds do not fade yet (part B's tick store); headset sounds without an instance
  are stopped on the headset.
- Re-rooting no longer skips a node that is the root already: the nodes are found again and the
  instance node made again each time.
- GetFractionalRotations: no NaN from acosf outside [-1, 1].

## Corrected on the way, not release changes

- Tick sets ZAnim's current anim and sequence to NULL after the frame before restoring them
  (0x1cc568 / 0x1ccf60 (release)): both executables; the port lacked the two stores.

## Doubts for the coordinator

- Data map: m_defuse 0x4761d4 is paired with 0x48e06c (exact) and 0x48e068 is new
  (seal_body.cpp); AnimSet::Load stores the defuse set at 0x48e068 and the restrained set at
  0x48e06c, and seal_body's defuse states read 0x48e068. The marks follow the stores.
- Data map: FireStand 0x4750a8 (unsure) is 0x48cbb8; DeathStandChest03 / PistolDeathStandChest03
  (removed) are 0x48cd7c / 0x48cd80 (new); the eight types 0x48ce5c .. 0x48ce78 have no rows (inside
  PistolLadderSlideLand's 34..36 bytes).
- The ZAnim version 33 against the port's disc data (above).
- The names of the 20 new AnimTypes, `m_restrained`, the end callback members and
  `fade_out_time` are guesses; `ClampedAcos` is a guessed inline.

## Checks

- `python tools/release/srcmarks.py --check gamez/zAnim`: no finding in part A's files; the
  remaining findings are part B's (zanim_cmd_parse.cpp 54, zanim_cmd_tick.cpp 17) and part C's
  (zanim_menu.cpp, about 200, with their data rows).
- Port (pinned toolchain): `units zAnim` 9 of 9; the whole `units` sweep 243 of 243 (at the second agent's check; while the parts were written one hud unit failed for a time); link: exit 0, undefined 0, multiple 0.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`,
  `progress audit --strict`: pass.
