# Stage 2: the sound and body modules (2026-12-14)

Lists `gamez/zSound` and `gamez/zBody`, each unsplit (list a), from
`python tools/release/compare.py --lane apache-proto` at HEAD c2c31415. Checked by
`apache-proto-check-g4`, who did not write the tool. Rows as the map has them:

| module | exact | deviating | unsure | new | removed |
|---|---|---|---|---|---|
| zSound | 17 | 98 (3 weak) | 6 | 35 (3 unplaced) | 25 |
| zBody | 2 | 61 (4 weak) | 10 | 35 (12 unplaced) | 22 |

The zSound list has 130 uncertain rows, the zBody list 116; each has 15 sampled rows. Every
uncertain and every sampled row was read, and every committed pair of both modules was
cross-checked. Evidence, in this order:
- call sites in already paired callers (both images scanned for `jal`/`j` and loaded code
  addresses);
- the ordered lists of paired callees;
- vtable slots, and the (object, destructor) pairs that the static initialisers register
  (`__register_global_object`, `__construct_array`, `__construct_new_array`);
- member offsets, gp-relative globals and the operations a body performs.

Disassembly came from the tools' decoder on both executables; Ghidra was not needed. "S2" is
the SOCOM 2 prototype, "S1" the SOCOM 1 release. Similarity is the tool's.

## What changed between SOCOM 1 and SOCOM 2

- **zSound.** `CSnd`'s name map became a vector of `CSnd*` sorted by CRC, searched by a new
  binary search. S1's two bank vectors gave way to one vector of 24-byte bank records. Reverb
  settings now come from two lists loaded at mission pre-open instead of `SetReverbSeconds` /
  `SetReverbDepth`, and new mission loaders, a voice-archive opener and a bank parser took over
  `LoadSounds(const char*)`. The jukebox's firefight check became graded (levels 0-3) and its
  arrays grew from 2 to 4 entries. The rest is the newer compiler: `CalcVol`, `FadeTo`,
  `InitInstance` and `SetConfirmVoiceCommands` are inlined, `DebugSoundList` is gone, and vector
  swap, clear and constructor are put out of line.
- **zBody.** `CBody` keeps its vtable slot for slot. Its blend and active-animation pools are
  now built in the `CBody` constructor (`SetBlendPool` is gone), with real element constructors
  and destructors, and blends are taken and returned through two small wrappers. `CZBodyPart`
  grew (a second position and rotation, the id moved to +0x40, flag bits) and gained a reset
  function; its constructor and destructor are inlined, and `AddBodyPart` now calls
  `NewBodyPart` instead of repeating it. The motion-file reader left `CZSealBody` (a new reader
  called by `zBoneOpen`), and `AnimSetup`'s helpers (`AddAnim`, `CopyValues`, `SetMultiplier`,
  `Update`) went with it. `CZBodyAnim` lost its `SetTimeScale` and `NullNode` virtuals; the time
  scale moved to `ACTIVE_ANIM`.

## The 0.70 line

Deviating pairs of both lists, every pair read:

| band | pairs (zSound, zBody) | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 30 (12, 18) | 27 | 3: 0x347920 (0.185), 0x2087e0 (0.094), 0x20bfe0 (0.254) |
| 0.30 to 0.50 | 49 (31, 18) | 49 | 0 |
| 0.50 to 0.70 | 34 (21, 13) | 30 | 4: 0x20b6f0 (0.505), 0x20b9f0 (0.500), 0x20b940 (0.667), 0x224650 (0.680) |
| 0.70 and above | 46 (34, 12), 9 of them sampled | 46 | 0 |

The 16 unsure rows are not on the line. Below 0.30: 2 right, 7 wrong. From 0.30 to 0.50: 3
right. From 0.50 to 0.70: 1 right, 3 wrong.

## Checked rows

Every confirmed row is in the settled block below, with its basis. These rows were wrong or
missed.

| S2 | S1 | tool | verdict | reason |
|---|---|---|---|---|
| 0x347920 | 0x306170 `DebugSoundList` | deviating 0.185, weak | **wrong**: new | the out-of-line find and erase of an instance on the active list (caller `ReleaseSoundInstance`); S1's empty debug walk is removed |
| 0x2817b0 | 0x24b250 `allocator<Ui>()` | unsure 0.5 | **wrong**: new | a float getter, one of six new getters 0x2817b0..0x281800 (caller `UIChangeCharacterType`) |
| 0x3438c0 | 0x305980 map tree `clear` | unsure 0.227 | **corrected** to 0x303190 `vector<CSnd*>` destructor | registered by `__sinit_zsnd_csnd` for the `CSnd*` vector 0x5c6b10 (S1 0x526d50) |
| 0x3439a0 | 0x303190 `vector<CSnd*>` destructor | unsure 0.271 | **wrong**: new | the destructor of the new bank-record vector 0x5c6af0 |
| 0x347250 | 0x3059c0 map `insert_node_at` | unsure 0.299 | **wrong**: new | reserve of the bank-record vector, `CSnd::Init` calls it with (0x5c6af0, 10) |
| 0x347400 | 0x305d40 map `first` | unsure 0.5 | **wrong**: new | a vector clear (size = 0) |
| 0x349bd0, 0x34a6e0, 0x34a7c0 | 0x308360 `IsInFight`, 0x308db0 `vector<float>()`, 0x308e10 `vector<CSndSequence*>()` | new / removed | **missed pairs** | the same caller and call places; the same `__construct_array` objects |
| 0x2087e0 | 0x1e10b0 `CZBodyAnimBlend::Clear` | deviating 0.094, weak | **wrong**: new | a release wrapper: Clear (0x209980) on the blend, then PutBack (0x20c480) |
| 0x208820 | 0x1e5290 `GetNext<ACTIVE_ANIM>` | unsure 0.291 | **wrong**: new | an acquire wrapper: GetNext (0x20c500) on the blend pool, then Clear |
| 0x20bfe0 | 0x1e5550 `PutBack<CZBodyAnimBlend>` | deviating 0.254 | **corrected** to 0x1e5290 `GetNext<ACTIVE_ANIM>` | it inserts into the used list (S1 `GetNext` does, `PutBack` calls `remove_if`); callers `GetActiveAnim` and `PushBlend` on both sides |
| 0x20b6f0 | 0x1e48b0 `AddBodyPart` | deviating 0.505 (sampled) | **corrected** to 0x1e4980 `NewBodyPart` | it returns the new part without storing it; S1 `NewBodyPart`'s callers and place. 0x20b6a0, which the tool gave to `CLook`'s constructor, is `AddBodyPart` |
| 0x20b940 | 0x1e4d20 `~CZBodyPart` | deviating 0.667 | **wrong**: new | a destructor of a 12-byte member (+96) of the blend element; its only caller is the blend array's teardown |
| 0x20b9f0 | 0x1e4d70 `CZBodyPart(CNode*)` | deviating 0.500 | **wrong**: new | a void reset that takes no node; called before the node store in `NewBodyPart` and before freeing in `~CZSealBody` |
| 0x224650 | 0x1e0ba0 `~vector_imp<CZBodyAnimCallback*>` | deviating 0.680 | **wrong**: new | a vector destructor in `CMission`'s code that destroys elements first; body.cpp's copy is 0x2080a0 |
| 0x224700 | 0x1e0d30 `vector_pod::clear` | unsure 0.286 | **wrong**: new | an empty vector constructor; body.cpp's clear copy is 0x208150 |
| 0x2506f0 | 0x1e1910 `vector_pod::size` | unsure 0.222 | **wrong**: new | a VU0 helper of `CGrid`'s intersect code |
| 0x318ad0 | 0x1e3be0 `GetAnimById` | unsure 0.211 | **wrong**: new | returns a flag bit, not the animation; new anim-set code |
| 0x36c8d0 | 0x1e3360 `SetCallbackIndex` | unsure 0.513 | **wrong**: new | a virtual of other classes; `SetCallbackIndex` is 0x207a30 |
| 0x207800, 0x207a30, 0x2080a0, 0x208150, 0x208180, 0x208d60, 0x209980 | `Setup`, `SetCallbackIndex`, `~vector_imp`, `clear`, `~CZBodyAnimCallbackList`, `Representative`, `CZBodyAnimBlend::Clear` | new | **missed pairs** | see the settled block |
| 0x20c070, 0x20c2c0, 0x20c480, 0x20c590, 0x20ca60, 0x20cc70 | the `RTArray` destructors, constructors and `PutBack<CZBodyAnimBlend>`, `~RTList<ACTIVE_ANIM>` | new | **missed pairs** | the element constructors and destructors they pass, their callers, S1's order |

## Settled pairs

```tsv
release	prototype	basis	checker	date
0x342ac0	0x3028d0	CSnd::ResetGroupVolTemp: callers CSnd::StopGroupVolTemp, CSnd::TickGroupVolTemp, CSnd::SetGroupVolTemp +1 agree; 1 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x342cb0	0x302ab0	CSnd::SetGroupVolTemp: callers CZSealBody::HandleGrenadeExplosion, CSnd::StreamSoundVolPan agree; 3 of 3 paired calls common	apache-proto-check-g4	2026-12-14
0x343390	0x302df0	CSnd::PostTick: callers CCoreState::Init, CExitState::Tick, CZPauseTest::HudTick +2 agree (others moved or inlined); 10 of 12 paired calls common	apache-proto-check-g4	2026-12-14
0x343730	0x303010	CSnd::UnloadAllSounds: callers CMission::Close, IOPRebootHandler, CLoadState::Tick agree (others moved or inlined); 5 of 11 paired calls common	apache-proto-check-g4	2026-12-14
0x343a70	0x3032b0	CSnd::vagReadOffset: callers Headset::ConnectedTick, Headset::DisconnectedTick agree (others moved or inlined); 2 of 9 paired calls common	apache-proto-check-g4	2026-12-14
0x343e60	0x303340	CSnd::StreamSoundVolPan: callers CSnd::PlaySound3D, CSnd::PlaySoundVolPanPitch, Headset::DisconnectedTick agree; 8 of 12 paired calls common	apache-proto-check-g4	2026-12-14
0x344250	0x303720	CSnd::CalcVolPan: caller CSndInstance::Tick agrees; 1 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x344400	0x3038d0	CSnd::PlaySoundVolPanPitch: same vtable slot	apache-proto-check-g4	2026-12-14
0x344480	0x303920	CSnd::PlaySound3D: same vtable slot	apache-proto-check-g4	2026-12-14
0x344510	0x303970	CSnd::PlaySoundVol: same vtable slot	apache-proto-check-g4	2026-12-14
0x344590	0x3039c0	CSnd::PlaySound: same vtable slot	apache-proto-check-g4	2026-12-14
0x344610	0x303a10	CSnd::PlaySound3D: same vtable slot; 13 of 14 paired calls common	apache-proto-check-g4	2026-12-14
0x344b60	0x303e50	CSnd::PlaySoundVolPanPitch: same vtable slot; 8 of 9 paired calls common	apache-proto-check-g4	2026-12-14
0x344fd0	0x304260	CSnd::LoadCSnd: caller CSnd::LoadSounds agrees; 24 of 44 paired calls common	apache-proto-check-g4	2026-12-14
0x3455b0	0x304920	CSnd::LoadBank: caller CSnd::LoadSounds agrees; 9 of 12 paired calls common	apache-proto-check-g4	2026-12-14
0x345770	0x304b30	CSnd::AddNewCSnd: caller CSndGroup::LoadSoundGroups agrees (others moved or inlined); 1 of 3 paired calls common	apache-proto-check-g4	2026-12-14
0x345890	0x304bc0	CSnd::LoadSounds: callers CMenuState::Init, IOPRebootHandler agree (others moved or inlined); 15 of 21 paired calls common	apache-proto-check-g4	2026-12-14
0x346570	0x304fe0	CSnd::GetSoundByName: callers CZAnim::GetSoundRef, UISwitchMenu, LoadHeartbeatSounds +22 agree (others moved or inlined); 0 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x3466f0	0x305150	CSnd::UIOpen: callers UISysPostInit, UIVagStreaming, CZNetwork::zNetLoadIRX +1 agree; 2 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x346760	0x3051b0	CSnd::NetOpen: caller CMission::OnMissionStart agrees; 3 of 3 paired calls common	apache-proto-check-g4	2026-12-14
0x346800	0x305230	CSnd::Init: caller CMission::Init agrees; 13 of 18 paired calls common	apache-proto-check-g4	2026-12-14
0x346a00	0x3053c0	IOPRebootHandler: caller CSnd::Init agrees; 3 of 5 paired calls common	apache-proto-check-g4	2026-12-14
0x346af0	0x305410	CSnd::~CSnd: caller CSndGroup::~CSndGroup agrees; 1 of 6 paired calls common	apache-proto-check-g4	2026-12-14
0x346b40	0x305500	CSnd::CSnd: callers CSnd::LoadSounds, CSndGroup::LoadSoundGroups agree; 1 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x3475f0	0x305e70	vector<P12CSndInstance,Q23std26allocator<P12CSndInstance>>::~vector: caller __sinit_zsnd_csndinstance.cpp agrees; 2 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x347660	0x305f00	CSndInstance::InitInstancePool: caller CGame::StartEngine agrees; 4 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x347820	0x306080	CSndInstance::RemoveFromList: callers CSndInstance::StopAllSounds, CSndInstance::PostTick agree; 2 of 5 paired calls common	apache-proto-check-g4	2026-12-14
0x347a20	0x306260	CSndInstance::StopAllSounds: caller CSnd::OnListenerDeath agrees (others moved or inlined); 1 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x347b00	0x306330	CSndInstance::StopAllSounds: callers _OnMissionComplete, CMission::Close, CSnd::UnloadAllSounds agree; 5 of 9 paired calls common	apache-proto-check-g4	2026-12-14
0x347c00	0x306430	CSndInstance::FadeSounds: caller UIFadeAllSounds agrees; 0 of 3 paired calls common	apache-proto-check-g4	2026-12-14
0x347d00	0x3064c0	CSndInstance::TerminateOnFinish: callers zAnimSoundTick, CZAnim::StopSounds, CCharacterType::PlayAt +4 agree	apache-proto-check-g4	2026-12-14
0x347d20	0x3064d0	CSndInstance::Set3D: caller CSnd::PlaySound3D agrees	apache-proto-check-g4	2026-12-14
0x347e60	0x306600	CSndInstance::Tick: caller CSndInstance::PostTick agrees; 9 of 9 paired calls common	apache-proto-check-g4	2026-12-14
0x348040	0x306790	CSndInstance::PostTick: callers CMission::ReOpen_Unload2, CSnd::PostTick, CSndInstance::StopAllSounds +1 agree (others moved or inlined); 6 of 10 paired calls common	apache-proto-check-g4	2026-12-14
0x348190	0x3068e0	CSndInstance::Remove: callers CSealCtrlAi::OnDeath, CSealCtrlAi::OnSetHealth, CSnd::PlaySound3D +2 agree; 1 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x348400	0x306b40	CSndInstance::SetVol: caller zAnimSoundTick agrees; 2 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x3484c0	0x306cc0	CSndInstance::Stop: callers zAnimSoundTick, CZAnim::StopSounds, StopHeartbeat +15 agree; 1 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x348530	0x306e00	CSndInstance::ReleaseSoundInstance: callers zAnimSoundTick, CZAnim::StopSounds, StopHeartbeat +22 agree; 3 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x348680	0x307070	CSndInstance::AcquireSoundInstance: callers CSnd::PlaySound3D, CSnd::PlaySoundVolPanPitch, Headset::DisconnectedTick agree; 1 of 3 paired calls common	apache-proto-check-g4	2026-12-14
0x3489e0	0x307140	CSndInstance::CleanupInstances: caller CMission::Close agrees; 0 of 3 paired calls common	apache-proto-check-g4	2026-12-14
0x348a30	0x3071b0	CSndInstanceVec::~CSndInstanceVec: caller __sinit_zsnd_csndinstance.cpp agrees; 1 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x348ab0	0x307220	list<P12CSndInstance,Q23std26allocator<P12CSndInstance>>::~list: caller __sinit_zsnd_csndinstance.cpp agrees; 2 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x348b30	0x3072b0	CSndGroup::~CSndGroup: same vtable slot; 2 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x348c90	0x3073c0	CSndGroup::NormalizeWeights: callers CSndGroup::LoadCSndGroup, CSndGroup::PlaySoundVolPanPitch, CSndGroup::PlaySound3D +2 agree	apache-proto-check-g4	2026-12-14
0x348e40	0x307570	CSndGroup::LoadCSndGroup: caller CSndGroup::LoadSoundGroups agrees; 7 of 10 paired calls common	apache-proto-check-g4	2026-12-14
0x349060	0x307800	CSndGroup::LoadSoundGroups: caller CSnd::SetupSoundGroups agrees; 6 of 8 paired calls common	apache-proto-check-g4	2026-12-14
0x349190	0x307950	vector<f,Q23std12allocator<f>>::~vector: callers __arraydtor$1011, __sinit_zsnd_jukebox.cpp agree (others moved or inlined); 2 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x349200	0x3079e0	CSndGroup::PlaySoundVolPanPitch: same vtable slot; 2 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x349370	0x307b60	CSndGroup::PlaySound3D: same vtable slot; 2 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x3494e0	0x307ce0	CSndGroup::PlaySoundVol: same vtable slot; 2 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x349630	0x307e40	CSndGroup::PlaySound: same vtable slot; 2 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x349800	0x308010	CSndJukebox::NormalizeWeights: caller CSndJukebox::PlayRandom agrees	apache-proto-check-g4	2026-12-14
0x349a20	0x3081f0	CSndJukebox::PlayRandom: caller CSndJukebox::Play agrees; 4 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x349f30	0x308640	CSndJukebox::ProcessQueue: caller CSndJukebox::Tick agrees; 12 of 12 paired calls common	apache-proto-check-g4	2026-12-14
0x34a260	0x308920	CSndJukebox::LoadMusicLists: caller CSndJukebox::LoadPlaylists agrees; 5 of 5 paired calls common	apache-proto-check-g4	2026-12-14
0x34a440	0x308b20	CSndJukebox::LoadPlaylists: caller CSnd::SetupJukebox agrees; 8 of 12 paired calls common	apache-proto-check-g4	2026-12-14
0x34a550	0x308be0	CSndJukebox::Cleanup: callers CMission::Close, CSndJukebox::LoadPlaylists agree; 1 of 5 paired calls common	apache-proto-check-g4	2026-12-14
0x34a700	0x308d00	vector<P12CSndSequence,Q23std26allocator<P12CSndSequence>>::~vector: callers __arraydtor$1009, __sinit_zsnd_jukebox.cpp agree (others moved or inlined); 2 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x34ab60	0x309160	CSndSequence::Tick: caller CSndJukebox::Tick agrees; 2 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x34ac40	0x309230	CSndSequence::CreateSequence: caller CSndJukebox::LoadMusicLists agrees; 8 of 9 paired calls common	apache-proto-check-g4	2026-12-14
0x34ae70	0x309470	CSndSequence::CSndSequence: caller CSndJukebox::LoadMusicLists agrees	apache-proto-check-g4	2026-12-14
0x34aea0	0x3094d0	__vector_imp<17CSndSequenceEntry,Q23std30allocator<17CSndSequenceEn...: caller CSndSequence::CreateSequence agrees; 6 of 6 paired calls common	apache-proto-check-g4	2026-12-14
0x203850	0x1ddc10	CBody::PartInSpace: callers CAppCamera::GetThirdPersonCamPos, GetFirstPersonCamPos, CZSealBody::PostTick +19 agree (others moved or inlined); 6 of 6 paired calls common	apache-proto-check-g4	2026-12-14
0x2077b0	0x1e2ea0	CZBodyAnim::GetMaxVelocity: caller CZSealBody::SetMaxMotion agrees	apache-proto-check-g4	2026-12-14
0x2079d0	0x1e3300	CZBodyAnim::GetCallbackIndex: callers CZBodyAnimBlend::SetBlendAnims, CBody::PushBlend agree (others moved or inlined)	apache-proto-check-g4	2026-12-14
0x207a90	0x1e2c20	CZBodyAnim::TrueLoopTime: callers CZSealBody::ComputeNextPosition, CZSealBody::Tick, CZSealBody::BeginThrowItem +2 agree (others moved or inlined)	apache-proto-check-g4	2026-12-14
0x208260	0x1e0da0	CBody::Destroy: caller CBody::~CBody agrees; 5 of 11 paired calls common	apache-proto-check-g4	2026-12-14
0x208690	0x1e1000	CBody::~CBody: caller CZSealBody::~CZSealBody agrees; 2 of 5 paired calls common	apache-proto-check-g4	2026-12-14
0x2088f0	0x1e1250	CZBodyAnimBlend::FindAnim: caller CZSealBody::MixAnims agrees; 2 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x208960	0x1e12c0	CZBodyAnimBlend::AddOverlay: caller CZSealBody::Tick_0 agrees; the same opening (links the overlay, stores the weight, copies the time, fields 4 bytes later); the callback-index part with its GetCallbackIndex call was dropped	apache-proto-check-g4	2026-12-14
0x208a70	0x1e14a0	CZBodyAnimBlend::SetBlendAnims: callers CZSealBody::BlendedClimb, CZSealBody::CrouchMoveControl, CZSealBody::MoveControl agree; 12 of 13 paired calls common	apache-proto-check-g4	2026-12-14
0x208ce0	0x1e1650	CZBodyAnimBlend::ReverseDir: caller CZSealBody::PushBlend agrees; 2 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x208dd0	0x1e1750	CZBodyAnimBlend::GetVelocity: caller CZSealBody::Tick_0 agrees; 4 of 5 paired calls common	apache-proto-check-g4	2026-12-14
0x208f00	0x1e1920	CZBodyAnimBlend::Synch: caller CZSealBody::Tick_0 agrees; 4 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x209070	0x1e1a90	CZBodyAnimBlend::Propagate: callers CZSealBody::Tick, CZSealBody::Tick_0 agree (others moved or inlined); 2 of 3 paired calls common	apache-proto-check-g4	2026-12-14
0x209260	0x1e1c90	CZBodyAnimBlend::IsDone: callers CZSealBody::CheckAnim, CZSealBody::CanInterrupt agree (others moved or inlined); 1 of 3 paired calls common	apache-proto-check-g4	2026-12-14
0x209340	0x1e1da0	CZBodyAnimBlend::IsTriggerTime: callers CZBodyAnimBlend::CallbackTick, CZSealBody::Tick_0 agree; 1 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x2094d0	0x1e1f40	CZBodyAnimBlend::CallbackTick: caller CZSealBody::Tick_0 agrees; 7 of 8 paired calls common	apache-proto-check-g4	2026-12-14
0x2096f0	0x1e2190	CZBodyAnimBlend::Reset: caller CBody::PushBlend agrees (others moved or inlined); 8 of 13 paired calls common	apache-proto-check-g4	2026-12-14
0x209b70	0x1e24b0	CBlendOverlay::IsTriggerTime: caller CBlendOverlay::CallbackTick agrees; 0 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x209c40	0x1e2590	CBlendOverlay::Tick: caller CZSealBody::FinishWeaponChange agrees; 5 of 6 paired calls common	apache-proto-check-g4	2026-12-14
0x209ec0	0x1e27c0	CBlendOverlay::Trigger: caller CZSealBody::BlendOverlayPreTick agrees	apache-proto-check-g4	2026-12-14
0x209f20	0x1e2820	CBlendOverlay::IsTriggerTime: caller CZSealBody::BlendOverlayPreTick agrees	apache-proto-check-g4	2026-12-14
0x20a070	0x1e2950	ACTIVE_ANIM::ClearOverlays: caller CZSealBody::MixAnims agrees; 1 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x20a140	0x1e29d0	ACTIVE_ANIM::SetTime: callers CZBodyAnimBlend::Synch, CZBodyAnimBlend::Reset, CBlendOverlay::Tick agree; 1 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x20a250	0x1e2ae0	ACTIVE_ANIM::Clear: caller CZSealBody::Tick_0 agrees (others moved or inlined)	apache-proto-check-g4	2026-12-14
0x20a2c0	0x1e2b10	CActiveAnimPool::PutBack: callers CZSealBody::~CZSealBody, CZSealBody::BlendOverlayPreTick, CZSealBody::Tick_0 +2 agree; 1 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x20a330	0x1e2b40	CActiveAnimPool::GetActiveAnim: callers CZSealBody::Tick, CZSealBody::Tick_0, CZSealBody::BlendedClimb +2 agree; 0 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x20a410	0x1e33c0	CBody::ClearBlendOverlay: callers CZSealBody::Tick, CZSealBody::PushBlend, CZSealBody::BindAnimSet agree; 1 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x20a4d0	0x1e3440	CBody::PopBlend: callers CBody::Destroy, CZSealBody::~CZSealBody, CZSealBody::PopBlend agree (others moved or inlined); 9 of 16 paired calls common	apache-proto-check-g4	2026-12-14
0x20a760	0x1e36e0	CBody::PushBlend: caller CZSealBody::PushBlend agrees; 9 of 17 paired calls common	apache-proto-check-g4	2026-12-14
0x20aa80	0x1e3bd0	CBody::BodySetState: callers CZSealBody::CZSealBody, CZSealBody::BodySetState agree	apache-proto-check-g4	2026-12-14
0x20ab00	0x1e3c20	CBody::BlendPose: caller CZSealBody::BlendPartPoses agrees; 1 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x20ab90	0x1e3cd0	CBody::SmoothAnims: caller CZSealBody::SmoothBlendWeights agrees; 1 of 4 paired calls common	apache-proto-check-g4	2026-12-14
0x20ad50	0x1e3dd0	CBody::ApplyPose: caller CSealCtrlAi::SetAiEnabled agrees; 2 of 2 paired calls common	apache-proto-check-g4	2026-12-14
0x20ae30	0x1e3e80	CBody::SavePose: caller CZSealBody::SavePartPoses agrees; 0 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x20aea0	0x1e3ef0	CBody::Snap: callers CZSealBody::Post, CZSealBody::DetachBody, CZSealBody::CrouchMoveControl +2 agree (others moved or inlined); 0 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x20b270	0x1e4540	CBody::FindPart: caller CZSealBody::CZSealBody agrees (others moved or inlined); 1 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x20b340	0x1e4630	CBody::FindAuxNode: callers CZSealBody::SetupEyes, CZSealBody::DropMPBomb, CZSealBody::RemoteDropMPBomb +1 agree (others moved or inlined); 1 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x20b440	0x1e4710	CBody::AttachAuxPart: caller CZSealBody::AddItem agrees; 1 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x20b630	0x1e47a0	CBody::AttachAuxNode: caller CZSealBody::AddItem agrees; 1 of 9 paired calls common	apache-proto-check-g4	2026-12-14
0x20b7b0	0x1e4a70	CBody::BodySetup: caller CZSealBody::CZSealBody agrees; 0 of 3 paired calls common	apache-proto-check-g4	2026-12-14
0x20bdd0	0x1e4f70	RTList<11ACTIVE_ANIM>::Clear: callers CBody::PushBlend, CZSealBody::BlendedClimb, CZSealBody::CrouchMoveControl +1 agree (others moved or inlined)	apache-proto-check-g4	2026-12-14
0x20be20	0x1e4fc0	RTList<11ACTIVE_ANIM>::Remove: callers CZBodyAnimBlend::SetBlendAnims, CZSealBody::MixAnims agree	apache-proto-check-g4	2026-12-14
0x20bf60	0x1e5220	RTArray<11ACTIVE_ANIM>::PutBack: callers CBody::Destroy, CZBodyAnimBlend::SetBlendAnims, CBlendOverlay::Tick +4 agree; 1 of 1 paired calls common	apache-proto-check-g4	2026-12-14
0x3438c0	0x303190	vector<CSnd*> destructor: __sinit_zsnd_csnd registers it for the CSnd* vector 0x5c6b10 (S1 0x526d50, whose destructor is 0x303190); UnloadAllSounds destroys its temporary with it	apache-proto-check-g4	2026-12-14
0x344fc0	0x304230	CSnd::SetSubtitles: stores the byte gp-0x7038 that GetSubtitles reads; UIStoreOptions calls it with the subtitle option (the tool's exact pair with S1 SetConfirmVoiceCommands 0x2e4830 is wrong)	apache-proto-check-g4	2026-12-14
0x349bd0	0x308360	CSndJukebox::IsInFight: the same caller and both call places in TickInFirefight; now graded (count to level 0-3, byte gp-0x6118, changed flag gp-0x6114)	apache-proto-check-g4	2026-12-14
0x34a6e0	0x308db0	vector<float> constructor: __construct_array for the jukebox array 0x5c6f60 (S1 0x527080); 4 elements, was 2	apache-proto-check-g4	2026-12-14
0x34a7c0	0x308e10	vector<CSndSequence*> constructor: __construct_array for the jukebox array 0x5c6f20 (S1 0x527050)	apache-proto-check-g4	2026-12-14
0x34b3e0	0x309a10	vector_deleter<CSndSequenceEntry>::clear: callers insert 0x34aea0 and the destructor 0x34b370 on both sides (S2 row unowned, outside the list)	apache-proto-check-g4	2026-12-14
0x2817b0	new	float getter (lwc1 $f0,0x14(a0)), one of six new getters 0x2817b0..0x281800; caller UIChangeCharacterType; not allocator<Ui>'s constructor	apache-proto-check-g4	2026-12-14
0x3439a0	new	destructor of the new vector of 24-byte bank records 0x5c6af0 (registered by __sinit_zsnd_csnd; frees through 0x347410)	apache-proto-check-g4	2026-12-14
0x347250	new	reserve of the bank-record vector: CSnd::Init calls it with (0x5c6af0, 10)	apache-proto-check-g4	2026-12-14
0x347400	new	clear of a vector (size = 0); 0x343a40 jumps to it	apache-proto-check-g4	2026-12-14
0x347920	new	find and erase of an instance on the active list 0x5c6ec0; caller ReleaseSoundInstance (S1 DebugSoundList is removed)	apache-proto-check-g4	2026-12-14
0x342e80	new	reverb list loader: reads tagged reals from a zrdr into two vectors; caller 0x3431c0	apache-proto-check-g4	2026-12-14
0x343020	new	second reverb list loader, same shape as 0x342e80; caller 0x3431c0	apache-proto-check-g4	2026-12-14
0x3431c0	new	loads both reverb lists; caller CMission::PreOpen (which called SetReverbSeconds / SetReverbDepth in S1)	apache-proto-check-g4	2026-12-14
0x3432e0	new	snd_AutoReverb(2, x, 240, 3) wrapper; callers audioDecCreate / audioDecDelete	apache-proto-check-g4	2026-12-14
0x343300	new	getter of the word gp-0x6150; caller audioDecCreate	apache-proto-check-g4	2026-12-14
0x343340	new	player-node helper for PostTick (GetBBox of the player node, then a virtual call)	apache-proto-check-g4	2026-12-14
0x343930	new	vector swap, outlined; caller UnloadAllSounds	apache-proto-check-g4	2026-12-14
0x343970	new	vector clear (size = 0), outlined; caller UnloadAllSounds	apache-proto-check-g4	2026-12-14
0x343980	new	empty vector constructor, outlined; caller UnloadAllSounds	apache-proto-check-g4	2026-12-14
0x343a00	new	vector swap, outlined (bank-record vector); caller UnloadAllSounds	apache-proto-check-g4	2026-12-14
0x343a40	new	jump to the clear 0x347400; caller UnloadAllSounds	apache-proto-check-g4	2026-12-14
0x343a50	new	empty vector constructor, outlined; caller UnloadAllSounds	apache-proto-check-g4	2026-12-14
0x343ba0	new	opens the voice archives (CZAR Close, many sprintf of file names); callers CSnd::Init and 0x36b110	apache-proto-check-g4	2026-12-14
0x3443c0	new	forwarder to the global sound object 0x5c6e40 (0x34d890); caller CZSealBody::OnDeath	apache-proto-check-g4	2026-12-14
0x3443d0	new	forwarder to the global sound object 0x5c6e40 (0x34d9b0); caller CCharacterType::PlayAt	apache-proto-check-g4	2026-12-14
0x345b70	new	mission sound loader: builds file names and calls LoadSounds(const char*, const char*); caller CMission::Open (took over S1 LoadSounds(const char*))	apache-proto-check-g4	2026-12-14
0x345f70	new	mission sound-group loader: calls CSndGroup::LoadSoundGroups per file; caller CMission::Open	apache-proto-check-g4	2026-12-14
0x346230	new	binary search over the CRC-sorted CSnd* vector (floor-based midpoints); caller 0x346520	apache-proto-check-g4	2026-12-14
0x3464d0	new	iterator helper of the sorted-vector search; caller 0x346230	apache-proto-check-g4	2026-12-14
0x3464e0	new	iterator helper of the sorted-vector search; caller 0x346230	apache-proto-check-g4	2026-12-14
0x346500	new	iterator helper of the sorted-vector search; caller 0x346230	apache-proto-check-g4	2026-12-14
0x346510	new	iterator helper of the sorted-vector search; caller 0x346230	apache-proto-check-g4	2026-12-14
0x346520	new	lower_bound wrapper over the sorted CSnd* vector; caller 0x346560	apache-proto-check-g4	2026-12-14
0x346560	new	lookup entry of the sorted CSnd* vector; callers AddNewCSnd and GetSoundByName (S1 used the map's find / find_or_insert)	apache-proto-check-g4	2026-12-14
0x346ca0	new	bank parser with fprintf/abort error paths; caller CSnd::LoadBank	apache-proto-check-g4	2026-12-14
0x347410	new	frees the bank-record vector's buffers; caller the destructor 0x3439a0 (unowned)	apache-proto-check-g4	2026-12-14
0x347480	new	destructor registered by __sinit_zsnd_csnd, frees three blocks (unowned)	apache-proto-check-g4	2026-12-14
0x347550	new	walks the active instance list 0x5c6ec0 for another instance with flag bit +0x24 (guess: is the sound still playing elsewhere); caller ReleaseSoundInstance (unowned)	apache-proto-check-g4	2026-12-14
0x34a690	new	vector swap, outlined; caller CSndJukebox::Cleanup	apache-proto-check-g4	2026-12-14
0x34a6d0	new	vector clear, outlined; caller CSndJukebox::Cleanup	apache-proto-check-g4	2026-12-14
0x34a770	new	vector swap, outlined; caller CSndJukebox::Cleanup	apache-proto-check-g4	2026-12-14
0x34a7b0	new	vector clear, outlined; caller CSndJukebox::Cleanup	apache-proto-check-g4	2026-12-14
removed	0x24b250	allocator<Ui> constructor: inlined	apache-proto-check-g4	2026-12-14
removed	0x302c90	CSnd::SetReverbSeconds: CMission::PreOpen now calls the reverb list loader 0x3431c0	apache-proto-check-g4	2026-12-14
removed	0x302cc0	CSnd::SetReverbDepth: as SetReverbSeconds	apache-proto-check-g4	2026-12-14
removed	0x303220	vector<void*> destructor: the void* bank vector 0x526d10 is gone (S2 keeps 24-byte bank records in 0x5c6af0)	apache-proto-check-g4	2026-12-14
removed	0x3036a0	CSnd::CalcVol: inlined into PlaySound3D	apache-proto-check-g4	2026-12-14
removed	0x304240	map tree constructor: the name map became a CRC-sorted CSnd* vector	apache-proto-check-g4	2026-12-14
removed	0x304250	map tree tail: the map is gone	apache-proto-check-g4	2026-12-14
removed	0x304f70	CSnd::LoadSounds(const char*): its work went into the mission loader 0x345b70	apache-proto-check-g4	2026-12-14
removed	0x305060	CSnd::CleanupLoading: empty, no longer called	apache-proto-check-g4	2026-12-14
removed	0x3055d0	map find_or_insert: the map is gone	apache-proto-check-g4	2026-12-14
removed	0x3057a0	map pair destructor: the map is gone	apache-proto-check-g4	2026-12-14
removed	0x305860	map find: the map is gone (lookup 0x346560)	apache-proto-check-g4	2026-12-14
removed	0x305980	map tree clear: the map is gone (the tool's unsure partner 0x3438c0 is the CSnd* vector destructor)	apache-proto-check-g4	2026-12-14
removed	0x3059c0	map insert_node_at: the map is gone	apache-proto-check-g4	2026-12-14
removed	0x305b20	map tree destroy: the map is gone	apache-proto-check-g4	2026-12-14
removed	0x305d40	map compressed_pair first: the map is gone	apache-proto-check-g4	2026-12-14
removed	0x305d50	map compressed_pair first: the map is gone	apache-proto-check-g4	2026-12-14
removed	0x305d60	map tree constructor: the map is gone	apache-proto-check-g4	2026-12-14
removed	0x305d80	map destructor: the map is gone (no longer registered by __sinit_zsnd_csnd)	apache-proto-check-g4	2026-12-14
removed	0x305e50	map compressed_pair second: the map is gone	apache-proto-check-g4	2026-12-14
removed	0x306170	CSndInstance::DebugSoundList: an empty debug walk; PlaySound3D and PlaySoundVolPanPitch no longer call it	apache-proto-check-g4	2026-12-14
removed	0x306bf0	CSndInstance::FadeTo: inlined into FadeSounds	apache-proto-check-g4	2026-12-14
removed	0x306d10	CSndInstance::InitInstance: inlined into AcquireSoundInstance	apache-proto-check-g4	2026-12-14
removed	0x3094c0	compressed_pair constructor: inlined into the CSndSequence constructor	apache-proto-check-g4	2026-12-14
removed	0x309980	compressed_pair swap: inlined into insert	apache-proto-check-g4	2026-12-14
removed	0x2e4830	CSealUnit::SetConfirmVoiceCommands (zSeal list): inlined, the order-response byte gp-0x726c is stored in place; its exact partner 0x344fc0 is SetSubtitles	apache-proto-check-g4	2026-12-14
0x207800	0x1e3030	CZBodyAnim::Setup: the same Sub, bit test, Scale by 1/t and horizontal speed; called by the motion reader (S2 0x2044a0, S1 ReadMotionRdr); keys now decoded by 0x206750	apache-proto-check-g4	2026-12-14
0x207a30	0x1e3360	CZBodyAnim::SetCallbackIndex: the same four-way switch storing a byte (+0x58..+0x5b, was +0x20..+0x23); called by the motion reader (S2 0x2044a0, S1 ReadMotionRdr)	apache-proto-check-g4	2026-12-14
0x2080a0	0x1e0ba0	vector_imp<CZBodyAnimCallback*> destructor: frees the buffer at +8, then itself; the body.cpp copy beside the callback-list code; the tool's 0x224650 destroys elements through another destructor first	apache-proto-check-g4	2026-12-14
0x208150	0x1e0d30	vector_pod<Ui>::clear: byte-identical, body.cpp's copy; the callback list's Clear calls it on the global list (S1: inline there, called by the list destructor)	apache-proto-check-g4	2026-12-14
0x208180	0x1e0c10	~CZBodyAnimCallbackList: __sinit_body registers it for the callback list 0x5634c0 (S1 0x4b4450); calls Clear 0x207fd0	apache-proto-check-g4	2026-12-14
0x208d60	0x1e16d0	CZBodyAnimBlend::Representative: Begin of the active-anim list (now embedded at +48, was a pointer at +0x34); the same 30-odd CZSealBody callers	apache-proto-check-g4	2026-12-14
0x209980	0x1e10b0	CZBodyAnimBlend::Clear: resets the blend and calls RTList<ACTIVE_ANIM>::Clear on its list; reached from PopBlend and PushBlend through the wrappers 0x2087e0 / 0x208820	apache-proto-check-g4	2026-12-14
0x20b6a0	0x1e48b0	CBody::AddBodyPart: calls NewBodyPart 0x20b6f0 and stores the part in the parts vector (+0x64)[id]; callers AddWeapon and the CZSealBody constructor on both sides (the tool paired it with CLook's constructor, zSeal)	apache-proto-check-g4	2026-12-14
0x20b6f0	0x1e4980	CBody::NewBodyPart: virtual call +0xc, BodyId, new(80), returns the part without storing it; callers BodySetup, SetupEyes, AddItem as S1's, and the CZSealBody constructor; NewBodyPart's place (after NullNode, before BodySetup)	apache-proto-check-g4	2026-12-14
0x20bfe0	0x1e5290	RTArray<ACTIVE_ANIM>::GetNext: takes the last free element and inserts it in the used list (insert, not remove_if); callers GetActiveAnim and PushBlend on both sides	apache-proto-check-g4	2026-12-14
0x20c070	0x1e5330	~RTArray<ACTIVE_ANIM>: destroys the element array, then the used list; CBody's destructor calls it (S1 Destroy did); place after GetNext<ACTIVE_ANIM>	apache-proto-check-g4	2026-12-14
0x20c2c0	0x1e5420	RTArray<ACTIVE_ANIM> constructor: __construct_new_array with the ACTIVE_ANIM element ctor/dtor 0x20c410 / 0x20c210; the CBody constructor calls it (S1 SetBlendPool did)	apache-proto-check-g4	2026-12-14
0x20c480	0x1e5550	RTArray<CZBodyAnimBlend>::PutBack: remove_if from the used list; operations 0.95 against S1; caller the release wrapper 0x2087e0 (S1 callers PopBlend, PushBlend)	apache-proto-check-g4	2026-12-14
0x20c590	0x1e5660	~RTArray<CZBodyAnimBlend>: tears down each blend element, then the array and the used list; CBody's destructor calls it (S1 Destroy did)	apache-proto-check-g4	2026-12-14
0x20ca60	0x1e57a0	RTArray<CZBodyAnimBlend> constructor: __construct_new_array with the blend element ctor/dtor 0x20cbb0 / 0x20c8b0; the CBody constructor calls it (S1 SetBlendPool did)	apache-proto-check-g4	2026-12-14
0x20cc70	0x1e5070	~RTList<ACTIVE_ANIM>: __destroy_new_array then delete; callers the blend element destructor 0x20c8b0 and ~CActiveAnimList (S1: the blend array destructor)	apache-proto-check-g4	2026-12-14
0x20cdd0	0x1e5200	RTList<ACTIVE_ANIM>::LIST_ITEM constructor: byte-identical 20 bytes; caller the RTList constructor on both sides (S2 row unowned, outside the list)	apache-proto-check-g4	2026-12-14
0x54a620	0x481ca0	__sinit_body.cpp: registers the callback list global (S2 0x5634c0, S1 0x4b4450) with its destructor 0x208180 / 0x1e0c10 (S2 row unowned)	apache-proto-check-g4	2026-12-14
0x23dd90	0x20e4f0	vector<int> destructor (zFTS list, unsure there): __sinit_zsnd_csnd registers it on both sides (S1 for 0x526d30, S2 for four int vectors 0x5c6a70..0x5c6ad0)	apache-proto-check-g4	2026-12-14
0x54e2b0	0x4853a0	__sinit_zsnd_csnd.cpp: the CSnd* vector 0x5c6b10 (S1 0x526d50) is registered with its destructor on both sides; the map and the void* bank vector gave way to four int vectors and the bank-record vector	apache-proto-check-g4	2026-12-14
0x54e4c0	0x485500	__sinit_zsnd_csndinstance.cpp: the same registered objects in order; 4 of 5 calls	apache-proto-check-g4	2026-12-14
0x207da0	0x1e0910	CZBodyAnimCallbackList::AddCallback: called by the motion reader (S2 0x2044a0, S1 ReadMotionRdr); 5 of 7 calls in order	apache-proto-check-g4	2026-12-14
0x207fd0	0x1e0af0	CZBodyAnimCallbackList::Clear: the same loop freeing each callback's string, then a swap with an empty vector on the global list 0x5634c0 (S1 0x4b4450); called by the list destructor 0x208180	apache-proto-check-g4	2026-12-14
0x20aff0	0x1e40c0	CBody::BodyAddAnim: stores the CZBodyAnim vtable; CZSIScript constructor, GetObject, strcmp, BodyId in order; S1 callers AnimSetup / ReadMotionRdr are gone, S2 caller 0x2c8f10 (called by the CZSealBody constructor) takes AnimSetup's place	apache-proto-check-g4	2026-12-14
0x20b890	0x1e4c10	CBody constructor: stores the CBody vtable; caller the CZSealBody constructor; now builds the two pools (0x20c2c0, 0x20ca60) and the blend stack, SetBlendPool's work	apache-proto-check-g4	2026-12-14
0x20bad0	0x1e4e50	RTStack<CZBodyAnimBlend> constructor: S1 caller SetBlendPool, S2 caller the CBody constructor that absorbed it; 0.70	apache-proto-check-g4	2026-12-14
0x20c500	0x1e55c0	RTArray<CZBodyAnimBlend>::GetNext: the same take-last-free and insert into the used list (operations 0.86; count +0x18, was +0x14); caller the acquire wrapper 0x208820, itself called by PushBlend	apache-proto-check-g4	2026-12-14
0x2087e0	new	blend release wrapper: Clear 0x209980 on the blend, then PutBack 0x20c480 to the pool; callers PopBlend, PushBlend (not CZBodyAnimBlend::Clear itself)	apache-proto-check-g4	2026-12-14
0x208820	new	blend acquire wrapper: GetNext 0x20c500 from the blend pool, then Clear 0x209980; caller PushBlend (not GetNext<ACTIVE_ANIM>)	apache-proto-check-g4	2026-12-14
0x20b940	new	destructor of a 12-byte member (+96) of the blend element: zeroes three words; only caller 0x20c590 (not ~CZBodyPart, which S2 inlines)	apache-proto-check-g4	2026-12-14
0x20b9f0	new	CZBodyPart reset (guess Clear/Reset): returns nothing, takes no node; NewBodyPart calls it before storing the node, ~CZSealBody before freeing parts; S1's constructor is inlined	apache-proto-check-g4	2026-12-14
0x224650	new	vector destructor in CMission's code (caller CMission::Close) that destroys elements through another destructor first; not the callback vector's	apache-proto-check-g4	2026-12-14
0x224700	new	empty vector constructor (zeroes three words, returns this); caller CMission::Close; not vector_pod clear	apache-proto-check-g4	2026-12-14
0x2506f0	new	VU0 helper (three lqc2, one cop2) of CGrid's intersect code; callers NodeGetIntersect, NodeGetIntersectBatch; not vector_pod size	apache-proto-check-g4	2026-12-14
0x318ad0	new	bounds-checked lookup in a pointer vector (+0x48/+0x4c) returning a flag bit of the element; caller FirePosAnim; new anim-set code beside 0x318c30, not GetAnimById	apache-proto-check-g4	2026-12-14
0x36c8d0	new	virtual function of other classes (in two vtables, 0x50b6c0 and 0x50d560): three-way switch storing 1 at +0x2c; not SetCallbackIndex	apache-proto-check-g4	2026-12-14
0x207b30	new	zSoftImage script code (callers the CZSIScriptCommon constructor and 0x207080); not zBody	apache-proto-check-g4	2026-12-14
0x207f60	new	resets every entry of a pointer vector (+0xc = 0, +0x10 = 1); callers CMission::ReOpen_Unload1 and LoadVehicles; owner guess body.cpp unconfirmed	apache-proto-check-g4	2026-12-14
0x208110	new	vector swap, outlined; callers the callback list's Clear, 0x224720, HUDRegisterCommands	apache-proto-check-g4	2026-12-14
0x208160	new	empty vector constructor, outlined; same callers	apache-proto-check-g4	2026-12-14
0x20a040	new	ACTIVE_ANIM time scale: if the anim's flag is set, scale by its factor, store at +0x24; does what S1's virtual CZBodyAnim::SetTimeScale did; CZSealBody controllers and MixAnims call it	apache-proto-check-g4	2026-12-14
0x20aa90	new	sets or clears a part's flag bit (+0x42) by its id; caller CZSealBody::SmoothBlendWeights	apache-proto-check-g4	2026-12-14
0x20ac70	new	applies a part's saved pose to its node (SetPosition, SetRotation); caller new 0x2d56a0	apache-proto-check-g4	2026-12-14
0x20af40	new	copies each part's node position into the part and updates its rotation (0x25ad80); caller the CZSealBody constructor	apache-proto-check-g4	2026-12-14
0x20b240	new	sets parts[i] with a bounds check (+0x60 / +0x64); ~CZSealBody and the weapon/gear code call it	apache-proto-check-g4	2026-12-14
0x20b4c0	new	creates an aux part on a node with a position and quaternion, adds it to the parts vector, positions the node; caller AttachAuxNode (now a wrapper that converts the rotation)	apache-proto-check-g4	2026-12-14
0x20b620	new	empty constructor (returns this); used for the quaternions of a new part	apache-proto-check-g4	2026-12-14
0x20bc80	new	flag test (a & b) != 0 on 16-bit masks; about 50 blend and CZSealBody callers	apache-proto-check-g4	2026-12-14
0x20bca0	new	flag set or clear on a 16-bit mask; blend and CZSealBody callers	apache-proto-check-g4	2026-12-14
0x20c210	new	ACTIVE_ANIM element destructor for the pool array (resets fields, frees if asked)	apache-proto-check-g4	2026-12-14
0x20c410	new	ACTIVE_ANIM element constructor for the pool array	apache-proto-check-g4	2026-12-14
0x20c780	new	destructor of a member (+68) of the blend element; caller 0x20c590	apache-proto-check-g4	2026-12-14
0x20c810	new	destructor of a member (+108) of the blend element; caller 0x20c590	apache-proto-check-g4	2026-12-14
0x20c8b0	new	blend element destructor for the pool array (calls 0x209980, 0x20c9a0, ~RTList 0x20cc70)	apache-proto-check-g4	2026-12-14
0x20c9a0	new	resets an embedded record of the blend element (same opening as the part reset 0x20b9f0); callers 0x20c8b0, 0x20cbb0	apache-proto-check-g4	2026-12-14
0x20cbb0	new	blend element constructor for the pool array (RTList constructor, 0x20c9a0, 0x209980)	apache-proto-check-g4	2026-12-14
0x2246b0	new	vector swap in CMission's code (caller CMission::Close); owner guess body.cpp is wrong	apache-proto-check-g4	2026-12-14
0x2246f0	new	jump to 0x229b40; caller CMission::Close; owner guess body.cpp is wrong	apache-proto-check-g4	2026-12-14
removed	0x1e0900	CZBodyAnim::NullNode: its vtable slot is gone (S2 CZBodyAnim vtable 0x5539c0 has three slots)	apache-proto-check-g4	2026-12-14
removed	0x1e2be0	CZBodyAnim::SetTimeScale: its vtable slot is gone; the scaling now lives on ACTIVE_ANIM (0x20a040)	apache-proto-check-g4	2026-12-14
removed	0x1e2c10	CZBodyAnim::SetTS: inlined (AnimsScaleTS no longer calls it)	apache-proto-check-g4	2026-12-14
removed	0x1e2c90	CZBodyAnim::Reset: inlined (MixAnims no longer calls it)	apache-proto-check-g4	2026-12-14
removed	0x1e2cd0	CZBodyAnim::SetMultiplier: its callers Update and CopyValues are gone	apache-proto-check-g4	2026-12-14
removed	0x1e2e00	CZBodyAnim::CopyValues: its caller AnimSetup is gone	apache-proto-check-g4	2026-12-14
removed	0x1e2f00	CZBodyAnim::Update: Setup 0x207800 no longer calls it	apache-proto-check-g4	2026-12-14
removed	0x1e3b70	CBody::PopBlendTo: inlined (CZSealBody::PushBlend calls PopBlend itself)	apache-proto-check-g4	2026-12-14
removed	0x1e3f90	CBody::SetBlendPool: folded into the CBody constructor, which builds both pools and the stack	apache-proto-check-g4	2026-12-14
removed	0x1e4040	CBody::AddAnim: its caller AnimSetup is gone	apache-proto-check-g4	2026-12-14
removed	0x1e45e0	CBody::FindBodyPart: inlined into CZSealBody::Action	apache-proto-check-g4	2026-12-14
removed	0x1e4d20	~CZBodyPart: inlined (~CZSealBody calls the reset 0x20b9f0 and frees); the tool's 0x20b940 is a member destructor	apache-proto-check-g4	2026-12-14
removed	0x1e4d70	CZBodyPart constructor: inlined into NewBodyPart and 0x20b4c0 (member constructors, reset 0x20b9f0, node store)	apache-proto-check-g4	2026-12-14
removed	0x1e1910	vector_pod<Ui>::size: inlined everywhere; no S2 copy of its bytes has its callers	apache-proto-check-g4	2026-12-14
removed	0x1e3be0	CBody::GetAnimById: no S2 function has its body; S2 callers look animations up through new code (0x318c30)	apache-proto-check-g4	2026-12-14
```

## New and removed

- **zSound.**
  - Of 35 new rows, 32 are new and 3 are missed pairs (`IsInFight` and two jukebox vector
    constructors). Five more S2 functions become new because their pair was wrong (0x2817b0,
    0x3439a0, 0x347250, 0x347400, 0x347920).
  - Of 25 removed rows, 20 are removed and 5 are paired: three to new rows, `SetSubtitles` to
    0x344fc0 and `vector_deleter<CSndSequenceEntry>::clear` to 0x34b3e0 (both S2 rows outside
    the list). The map helpers 0x305980, 0x3059c0, 0x305d40, `DebugSoundList` and
    `allocator<Ui>()` join the removed rows.
  - The new functions are the sorted-vector search, the reverb, mission and bank loaders, the
    voice-archive opener and out-of-line vector helpers. The removals are the map (13 rows) and
    inlining.
- **zBody.**
  - Of 35 new rows, 22 are new and 13 are missed pairs. Nine more S2 functions become new because
    their pair was wrong.
  - Of 22 removed rows, 11 are removed and 11 are paired: eight to new rows, `NewBodyPart` to
    0x20b6f0, and the `LIST_ITEM` constructor and `__sinit_body` to unowned S2 rows (0x20cdd0,
    0x54a620). `~CZBodyPart`, the `CZBodyPart` constructor, `vector_pod::size` and `GetAnimById`
    join the removed rows.
  - The new functions are pool element constructors and destructors, small flag and part helpers,
    the blend wrappers and out-of-line vector helpers; three (0x207b30, 0x2246b0, 0x2246f0) are
    not body code. The removals follow the motion reader's move, the pool set-up's move into the
    constructor, the two dropped virtuals and inlining.

Names are given only where the role is plain; a guess is marked.

## Still unsure

No row of these lists is left unsure. Two pairs rest on place and body only, because the bytes
are a template shared by many copies:
- 0x208150 = S1 0x1e0d30 `vector_pod<Ui>::clear`. It is byte-identical, body.cpp's copy, and
  used by the callback list's code on both sides.
- 0x2080a0 = S1 0x1e0ba0 `~vector_imp<CZBodyAnimCallback*>`. It has the same body and sits in
  body.cpp's template group.

A stage 4 comparison of the callback-list code can overturn them without touching anything else.

## Findings outside these lists

- **0x344fc0** is exact with S1 0x2e4830 `CSealUnit::SetConfirmVoiceCommands` (zSeal list), but
  it is `CSnd::SetSubtitles` (S1 0x304230). It stores the byte gp-0x7038 that `GetSubtitles`
  reads, and `UIStoreOptions` calls it with the subtitle option. S2 stores the order-response
  byte (gp-0x726c) in place, so `SetConfirmVoiceCommands` is removed. The zSeal checker should
  drop that exact row.
- **0x20b6a0** is unsure with S1 0x2aae50 `CLook::CLook` (zSeal list), but it is
  `CBody::AddBodyPart` (S1 0x1e48b0). S1 `CLook`'s constructor needs a new partner.
- **0x23dd90 = S1 0x20e4f0** `vector<int>` destructor (unsure in the zFTS list) is right:
  `__sinit_zsnd_csnd` registers it on both sides.
- **Unowned S2 rows paired here:** 0x34b3e0, 0x20cdd0 and 0x54a620 (see the settled block).
- **Moved out of `CZSealBody` (guesses, for the zSeal and zBone checkers).**
  - 0x2044a0, new and called by `zBoneOpen`, reads the same motion tags as S1 0x28a610
    `ReadMotionRdr`. It calls `AddCallback`, `TrueLoopTime`, `SetCallbackIndex` and `Setup`.
  - 0x2c8f10, new and called by the `CZSealBody` constructor, calls `BodyAddAnim` twice and
    `BindAnimSet`, like S1 0x28a330 `AnimSetup`.
- **Owner guesses.** 0x206750 (zSoftImage) is a VU0 key decoder that `Setup` calls twice. The
  body.cpp guesses for 0x207b30, 0x2246b0, 0x2246f0, 0x224650, 0x224700, 0x2506f0, 0x318ad0
  and 0x36c8d0 are wrong: they are script, mission, grid or anim-set code.

## How the tool did

| class | rows (zSound, zBody) | right | wrong |
|---|---|---|---|
| exact | 19 (17, 2) | 19 | 0; one exact row outside, 0x344fc0, is wrong |
| deviating | 159 (98, 61) | 152 | 7 (1, 6) |
| unsure | 16 (6, 10) | 6 counterparts right | 10 (5, 5) |
| new | 70 (35, 35) | 54 | 16 missed pairs (3, 13) |
| removed | 47 (25, 22) | 31 | 16 paired (5, 11), 4 of them to rows outside the lists |

- **Sample.** 30 sampled rows (15 per list): 29 confirmed, 1 wrong (0x20b6f0).
- **Cross-check.** 194 committed pairs (121 zSound, 73 zBody) were compared by callers, loaded
  addresses and ordered callees. 102 agree outright. 92 differences were looked at (88 partial
  overlaps, 4 with no caller in common), and 17 pairs are wrong (6 zSound, 11 zBody). The other
  differences are callers that are new in S2 or moved (the motion reader, `AnimSetup`'s
  successor, new `CZSealBody` code), callees the newer compiler inlines or puts out of line, and
  vtable-only functions with no direct caller.

What misled it:

- **Wrappers at S1's places.** S2 splits work into a small wrapper and a worker:
  - the blend acquire and release wrappers;
  - `AddBodyPart` over `NewBodyPart`;
  - `AttachAuxNode` over 0x20b4c0.

  The tool gave S1's name to whatever sat at S1's place, and then paired the displaced worker
  with the next free S1 function (`GetNext`/`PutBack` crossed).
- **Inlined constructors and destructors.** With `CZBodyPart`'s constructor and destructor
  inlined, position paired a member destructor and a reset function with them. Whether the body
  returns `this` and whether it takes the node decide this.
- **Template copies.** Byte-identical vector helpers exist in many copies. The tool chose copies
  in `CMission`'s code by callers outside the module; body.cpp's own copies sit at
  0x2080a0..0x208160.
- **A container replaced.** zSound's map became a sorted vector. The tool offered the new
  vector helpers as partners of the removed map helpers at the same places (three unsure rows).
- **Pool templates are found by their element constructors.** The `RTArray` constructors and
  destructors stayed new because S2 builds the elements with `__construct_new_array`. The
  element constructor and destructor they pass identify each one.
- **Below the line means recompiled.** 106 of 113 below-line pairs were right. The wrong ones
  are the wrapper and copy cases above, not low similarity as such.

## Layout notes (for stage 3, shown plainly)

- `CZBodyPart` (80 bytes on both sides).
  - S1: position +0, node +0xc, rotation +0x10, parent +0x20, id +0x24 (short).
  - S2: position +0, node +0xc, a second position +0x10, parent +0x1c, rotation +0x20, a second
    rotation +0x30, id +0x40 (short), flag bits +0x42.
- `CBody`'s parts vector: size +0x60, data +0x64 in S2.
- `CZBodyAnimBlend` embeds its active-anim list at +48 (S1 held a pointer at +0x34).
- `CZBodyAnim`'s callback index bytes are at +0x58..+0x5b (S1 +0x20..+0x23). Its vtable has
  three slots (S1 five).
- `RTArray`'s free count is at +0x18 (S1 +0x14).
- The jukebox's float and sequence arrays have 4 entries (S1 2). Bank records are 24 bytes.
