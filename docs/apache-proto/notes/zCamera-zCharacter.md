# Stage 2: the camera and character-type modules (2026-12-14)

Lists `gamez/zCamera` and `gamez/zCharacter`, each unsplit (list a), from
`python tools/release/compare.py --lane apache-proto` at HEAD 6a6c07ab. Checked by
`apache-proto-check-g2`, who did not write the tool. Rows as the map has them:

| module | exact | deviating | unsure | new | removed |
|---|---|---|---|---|---|
| zCamera | 12 | 63 (1 weak) | 1 | 18 | 5 |
| zCharacter | 0 | 47 (2 weak) | 5 | 10 (3 unplaced) | 16 |

Every uncertain row and every sampled row was read. Evidence, in this order:
- call sites in already paired callers (both images scanned for `jal`/`j` and loaded code
  addresses);
- the ordered lists of paired callees;
- vtable slots, the animation-command table that `RegisterAnimCommands` fills, and the
  (object, destructor) pairs that the static initialisers register;
- member offsets, strings and float constants.

Disassembly came from the tools' decoder on both executables. Ghidra was not needed. "S2" is the
SOCOM 2 prototype, "S1" the SOCOM 1 release. Similarity is the tool's.

## Checked rows

Every confirmed row is in the settled block below, with its basis. These rows needed more than
their callers.

| S2 | S1 | tool | verdict | reason |
|---|---|---|---|---|
| 0x1fea70 | 0x24ff90 `__dt__ vector_deleter<LOD>` | deviating 0.562, below-line (sampled) | **wrong**: S1 0x1d9690 `__dt__ vector_deleter<CCharacterWeap>` | it calls `CCharacterWeap`'s destructor (S2 0x285630 = S1 0x1d89a0), not LOD's; its callers are `insert<CCharacterWeap>` (S2 0x1fe580 = S1 0x1d8ce0) and the `CCharacterType` destructor, which applies it to member +0x298 (S1 +0x258, the weapon vector). S1 0x1d9690 was left removed in zAnim's list |
| 0x286740 | 0x24d0f0 `__dt__3LODFv` | unsure 0.207 | **wrong**: S1 0x24ff90 `__dt__ vector_deleter<LOD>` | it walks 28-byte LOD elements, frees both strings inline and then the block. The `CCharacterType` destructor applies it to member +0x26c (S1 +0x22c, the LOD vector), and `insert<LOD>` calls it. It scores 0.41 (operation 0.75) against the vector destructor and 0.18 against LOD's destructor |
| - | 0x24d0f0 `__dt__3LODFv` | (was the unsure row) | removed | inlined; no S2 function calls a lone LOD destructor |
| 0x324200 | 0x250060 `advance_to` of `list_imp<const void*>` | new / removed | **missed pair** | the same half-size walk, with `__advance` inlined; the shared caller is `resize` of `list_imp<const void*>` (S2 0x37e1f0 = S1 0x32d390) |
| 0x277140 | 0x24fef0 `basic_string::assign(const basic_string&)` | new (owner guess zReader) / removed | **missed pair** | the same member, rebuilt on the new MSL string: it copies the short form inline and otherwise calls the replace core 0x18ca30. It stands at S1's call sites in `insert<LOD>` and `do_assign<LOD>`, where it also takes the calls of S1's three-argument `assign` 0x1eeb60 (zConsole list, removed; its checker should see this). The owner guess is wrong: this is MSL |
| 0x215d70 | 0x1ec5c0 `GetThirdPersonCamPos` | unsure 0.434 | left unsure | see "Still unsure" |
| 0x212160 | 0x1e9ef0 `APFirstPersonCam` | weak 0.157 | confirmed | caller `Tick`; all 10 of S1's calls, in order |
| 0x210480 | 0x1e8ba0 `zdb::CCamera::CCamera` | 0.039 | confirmed | it stores the CCamera vtable; the same two callers |
| 0x283e20 | 0x24d380 `CCharacterType::CCharacterType` | weak 0.137 | confirmed | the same two callers (`Create`, `Open`); 13 of 23 calls. The container constructors and accessors that S1 called are inlined |
| 0x285790 | 0x24edd0 `CCharacterType::ResetAll` | weak 0.115 | confirmed | the same caller; the same walk, now over the gear vector |
| 0x20d090 | 0x1e5ac0 `TestFOG` | 0.545, caller-mismatch (sampled) | confirmed | the slot after `TestLandmarkFOG`. Its callers changed with the rework (one paired caller, one new). Swapping it with `TestLandmarkFOG` scores 0.25 |
| 0x210290, 0x216dc0 | 0x1e89e0, 0x1ed2d0 `RegisterAnimCommands` | exact, caller-mismatch | confirmed | byte-identical. Their caller is S2 0x224a60, which is not the partner of S1's caller 0x226160 (a zAnim question, not a camera one) |
| 0x40a760 | 0x1ede40 `CPnt3D::CPnt3D(const CPnt3D&)` | exact, moved | confirmed | the only byte-identical copy. It sits among S2's UI code and S1's camera callers inline it, so the camera.cpp owner is wrong |
| 0x255100 | 0x1ecbf0 `CMatrix::Transform` | 0.742, moved | confirmed | out of line in S2 next to the matrix code; the camera.cpp owner is wrong |
| 0x2822b0 | 0x24b7f0 `InitMultiplayerMessages` | unsure 0.404 | confirmed | 10 of 11 calls; S1's caller `Parse` now reaches it through the new 0x2825d0 |
| 0x54bd80 | 0x483150 `__sinit_char_type.cpp` | unsure 0.405 | confirmed | the same registered objects and destructors in order (the gear list, model cache, `list<const char*>`, `CCharTypeVec`) |

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1). The
confirmed below-line, weak, unsure and caller-mismatch pairs are listed so that their flag is
lifted. The new and removed rows that were checked are listed with what they do or where their
work went.

```tsv
release	prototype	basis	checker	date
0x1fea70	0x1d9690	vector_deleter<CCharacterWeap> destructor (not LOD's): calls CCharacterWeap's destructor 0x285630; callers insert<CCharacterWeap> 0x1fe580 and the CCharacterType destructor on member +0x298 (S1 +0x258)	apache-proto-check-g2	2026-12-14
0x286740	0x24ff90	vector_deleter<LOD> destructor: walks 28-byte LODs freeing both strings; CCharacterType destructor on member +0x26c (S1 +0x22c) and insert<LOD>; 0.41 against it, 0.18 against LOD's destructor	apache-proto-check-g2	2026-12-14
removed	0x24d0f0	LOD destructor: inlined into the LOD vector code	apache-proto-check-g2	2026-12-14
0x324200	0x250060	advance_to of list_imp<const void*>: same half-size walk, __advance inlined; shared caller resize 0x37e1f0	apache-proto-check-g2	2026-12-14
0x277140	0x24fef0	basic_string::assign(const basic_string&) rebuilt on the new MSL string (short form inline, else replace core 0x18ca30); at S1's call sites in insert<LOD> and do_assign<LOD>; provider MSL, not zReader	apache-proto-check-g2	2026-12-14
0x20cf70	0x1e5990	GetVuMtxSet: one member load, only the offset changed; the same caller	apache-proto-check-g2	2026-12-14
0x20cf80	0x1e59a0	TestLandmarkFOG: the same caller; slot before TestFOG	apache-proto-check-g2	2026-12-14
0x20d090	0x1e5ac0	TestFOG: slot after TestLandmarkFOG; callers changed with the rework; the swap scores 0.25	apache-proto-check-g2	2026-12-14
0x20d180	0x1e5bc0	GetLandmarkFarPlane: the same two callers	apache-proto-check-g2	2026-12-14
0x20d2b0	0x1e5ce0	GetZ: the same three callers	apache-proto-check-g2	2026-12-14
0x20d310	0x1e5d50	InsideMidPlane(CNode*): the same caller; its 4 callees, which tell the overloads apart	apache-proto-check-g2	2026-12-14
0x20d470	0x1e5f50	InsideMidPlane(CCell*): the same caller; its own callee	apache-proto-check-g2	2026-12-14
0x20d5a0	0x1e6080	PlayerCanSeeRegion: the same caller; next to the exact GetPlayerCanSeeRegion	apache-proto-check-g2	2026-12-14
0x20d5f0	0x1e60c0	CanSeeRegion: the same four callers	apache-proto-check-g2	2026-12-14
0x20d6a0	0x1e6160	TestFOV: the same four callers; calls the paired _OutsideGuardBand and sceVu0ClipBBox	apache-proto-check-g2	2026-12-14
0x20d860	0x1e6320	find_convex_hull_xz: caller UpdateFrustum; calls theta_x_z	apache-proto-check-g2	2026-12-14
0x20dac0	0x1e65a0	UpdateFrustum: caller Update; calls find_convex_hull_xz	apache-proto-check-g2	2026-12-14
0x20dd30	0x1e6880	SetHalfVerticalFOVRadians: the same two callers; sinf, cosf; half angle at +0xe4	apache-proto-check-g2	2026-12-14
0x20df00	0x1e6910	SetHalfHorizontalFOVRadians: the same three callers; sinf, cosf; half angle at +0xe0	apache-proto-check-g2	2026-12-14
0x20e280	0x1e6990	CmdTickParams: registered in its slot by RegisterAnimCommands; now calls the new FOV setters	apache-proto-check-g2	2026-12-14
0x20edd0	0x1e7720	CmdParseParams: registered in its slot; all 19 calls	apache-proto-check-g2	2026-12-14
0x2100a0	0x1e8810	CmdTickIndoorsTest: registered in its slot; immediates only	apache-proto-check-g2	2026-12-14
0x210130	0x1e8890	CmdTickControlSwitch: registered in its slot	apache-proto-check-g2	2026-12-14
0x210290	0x1e89e0	zdb::CCamera::RegisterAnimCommands: byte-identical; caller S2 0x224a60	apache-proto-check-g2	2026-12-14
0x2103b0	0x1e8b00	zdb::CCamera destructor: CCamera vtable slot +0x8	apache-proto-check-g2	2026-12-14
0x210480	0x1e8ba0	zdb::CCamera constructor: stores the CCamera vtable; the same two callers	apache-proto-check-g2	2026-12-14
0x2108c0	0x1e92a0	UpdateDirectionalFog: caller Update	apache-proto-check-g2	2026-12-14
0x210990	0x1e9370	InitAltFog: caller the constructor (and now Update)	apache-proto-check-g2	2026-12-14
0x210a70	0x1e9450	zdb::CCamera::Update: the same four callers; all 23 calls	apache-proto-check-g2	2026-12-14
0x212160	0x1e9ef0	APFirstPersonCam: caller Tick; all 10 calls in order	apache-proto-check-g2	2026-12-14
0x213350	0x1ea120	APTeatherCam: caller Tick; 15 of 16 calls	apache-proto-check-g2	2026-12-14
0x213810	0x1ea3d0	GetTetherCamPoints: caller APTeatherCam (and new 0x212540); 10 of 12 calls	apache-proto-check-g2	2026-12-14
0x213e20	0x1ea7c0	GetDeadCamPoints: caller GetTetherCamPoints; 7 of 10 calls	apache-proto-check-g2	2026-12-14
0x214390	0x1eac50	UpdateDeathCamState: caller GetDeadCamPoints; 22 of 28 calls	apache-proto-check-g2	2026-12-14
0x214e90	0x1eb980	ResetDeathCam: the same five callers	apache-proto-check-g2	2026-12-14
0x214ef0	0x1eb9b0	APLookAt: caller Tick; its 5 calls	apache-proto-check-g2	2026-12-14
0x215050	0x1ebbd0	WiggleEcho: the same two callers; same body, field +0x88 now +0xd8	apache-proto-check-g2	2026-12-14
0x215070	0x1ebbf0	WiggleScalar: the same two callers; same body, field +0x84 now +0xd4	apache-proto-check-g2	2026-12-14
0x215170	0x1ebce0	CAppCamera::Tick: CAppCamera vtable slot +0x8; its 16 paired calls	apache-proto-check-g2	2026-12-14
0x2154b0	0x1ebf70	TickCameraWiggle: caller Tick; its 2 calls	apache-proto-check-g2	2026-12-14
0x215890	0x1ec0b0	FirstToThirdPersonTransition: caller Tick; 10 of 10 calls	apache-proto-check-g2	2026-12-14
0x215b00	0x1ec340	ThirdToFirstPersonTransition: caller Tick; 10 of 10 calls	apache-proto-check-g2	2026-12-14
0x216420	0x1ec820	GetFirstPersonCamPos: the same two callers	apache-proto-check-g2	2026-12-14
0x216670	0x1ec970	FTSTick: caller Tick; its look-at tail moved into the new 0x216f50	apache-proto-check-g2	2026-12-14
0x216890	0x1ecc90	SetZoom: the same six callers	apache-proto-check-g2	2026-12-14
0x216960	0x1eccc0	AttachTo: CAppCamera vtable slot +0xc	apache-proto-check-g2	2026-12-14
0x216b70	0x1ed050	CAppCamera constructor: the same caller; stores the vtable; its part lookup moved into 0x211d40	apache-proto-check-g2	2026-12-14
0x216d20	0x1ed240	CmdTick3rdPersonTest: registered by CAppCamera::RegisterAnimCommands	apache-proto-check-g2	2026-12-14
0x216dc0	0x1ed2d0	CAppCamera::RegisterAnimCommands: byte-identical; caller S2 0x224a60	apache-proto-check-g2	2026-12-14
0x216df0	0x1ed300	LookAt: the same five callers	apache-proto-check-g2	2026-12-14
0x2170d0	0x1ed470	ClipCameraChord: the same two callers (and new 0x212540); 35 of 38 calls	apache-proto-check-g2	2026-12-14
0x217b40	0x1ede60	GetNearestIntersectCamPoint: caller ClipCameraChord; its 3 calls	apache-proto-check-g2	2026-12-14
0x40a760	0x1ede40	CPnt3D copy constructor: the only identical copy; it sits among S2's UI code; the camera callers inline it	apache-proto-check-g2	2026-12-14
0x281a80	0x24b2a0	CCharacterWeapList::RemoveWeapon: the same caller; remove_if and erase as in S1	apache-proto-check-g2	2026-12-14
0x281b20	0x24ec50	CCharacterWeapList::AddWeapon: the same caller (and one new); its call	apache-proto-check-g2	2026-12-14
0x281ba0	0x24b360	GetBaseName: the same caller	apache-proto-check-g2	2026-12-14
0x281c30	0x24b400	RdrFetch_CharacterType: the same caller; 5 of 6 calls	apache-proto-check-g2	2026-12-14
0x281d70	0x24b4c0	match_name_to_chartype: caller RdrFetch_CharacterType; its 4 calls	apache-proto-check-g2	2026-12-14
0x281e90	0x24b5f0	PlayAt: the same three callers	apache-proto-check-g2	2026-12-14
0x281fd0	0x24b6c0	CCharacterType::GetSound: the same caller	apache-proto-check-g2	2026-12-14
0x2821e0	0x24b770	ClearMultiplayerMessageSounds: the same caller	apache-proto-check-g2	2026-12-14
0x2822b0	0x24b7f0	InitMultiplayerMessages: 10 of 11 calls; Parse reaches it through the new 0x2825d0	apache-proto-check-g2	2026-12-14
0x2828d0	0x24bb80	AcquireSoundHandles: the same two callers; its 3 calls	apache-proto-check-g2	2026-12-14
0x282a60	0x24bcf0	CSnd::EnableDialog: its vtable slot +0x2c	apache-proto-check-g2	2026-12-14
0x282a70	0x24bd80	GetCharacterSoundTypeString: the CHRSND_ strings; called by the new 0x2825d0 in GetCharacterSoundType's loop	apache-proto-check-g2	2026-12-14
0x282fe0	0x24c150	CCharacterType::CreateInstance: the same caller, told apart from CCharacterGear's by its callers	apache-proto-check-g2	2026-12-14
0x283070	0x24c1e0	Release: the same two callers	apache-proto-check-g2	2026-12-14
0x283150	0x24c2e0	CreateLODs: the same caller; 4 of 7 calls	apache-proto-check-g2	2026-12-14
0x2832d0	0x24c430	Acquire: the same two callers	apache-proto-check-g2	2026-12-14
0x283430	0x24c5b0	CCharacterType::Parse: caller Open; 32 of 50 calls	apache-proto-check-g2	2026-12-14
0x283c40	0x24d160	CCharacterType destructor: the same three callers; members +0x40 later	apache-proto-check-g2	2026-12-14
0x283e20	0x24d380	CCharacterType constructor: callers Create and Open; 13 of 23 calls	apache-proto-check-g2	2026-12-14
0x284420	0x24dc30	CCharacterGearList destructor: registered by the static initialiser in the same place; the list became a vector	apache-proto-check-g2	2026-12-14
0x284640	0x24deb0	CleanupTemporary: the same three callers; remove_if	apache-proto-check-g2	2026-12-14
0x284700	0x24df50	CCharacterType::Create: the same three callers	apache-proto-check-g2	2026-12-14
0x284860	0x24e030	GetByNameMod: the same callers	apache-proto-check-g2	2026-12-14
0x284910	0x24e0b0	CCharacterType::Open: the same caller; 31 of 35 calls	apache-proto-check-g2	2026-12-14
0x285340	0x24e990	UnPack: the same two callers; its 3 calls	apache-proto-check-g2	2026-12-14
0x2854f0	0x24ea90	KorusGetPackedWeapons: the same caller; its packing loop moved into the new 0x285430	apache-proto-check-g2	2026-12-14
0x2856d0	0x24ecb0	CCharacterGearList::FindGear: the same caller	apache-proto-check-g2	2026-12-14
0x285790	0x24edd0	CCharacterType::ResetAll: the same caller; the same walk over the gear vector	apache-proto-check-g2	2026-12-14
0x285880	0x24eed0	remove_if<CCharacterType**>: caller CleanupTemporary	apache-proto-check-g2	2026-12-14
0x285970	0x24ef60	remove_if<CCharacterWeap*>: caller RemoveWeapon	apache-proto-check-g2	2026-12-14
0x285a50	0x24f1b0	do_assign<const LOD*>: caller the constructor; 10 of 13 calls; 28-byte stride	apache-proto-check-g2	2026-12-14
0x285dc0	0x24f650	erase of vector<CCharacterWeap>: caller RemoveWeapon	apache-proto-check-g2	2026-12-14
0x285fe0	0x24f770	reserve of vector<CCharacterWeap>: caller the constructor; 12-byte stride	apache-proto-check-g2	2026-12-14
0x286180	0x24f950	insert of vector<LOD>: caller Parse; 18 of 19 calls	apache-proto-check-g2	2026-12-14
0x286680	0x24ff00	clear of vector_deleter<LOD>: caller Parse; 28-byte stride	apache-proto-check-g2	2026-12-14
0x286840	0x250150	remove_copy_if<CCharacterType**>: caller remove_if<CCharacterType**>	apache-proto-check-g2	2026-12-14
0x2868f0	0x2501d0	remove_copy_if<CCharacterWeap*>: caller remove_if<CCharacterWeap*>	apache-proto-check-g2	2026-12-14
0x286980	0x2502a0	CCharacterModelCache destructor: registered by the static initialiser in the same place	apache-proto-check-g2	2026-12-14
0x286bc0	0x250310	list<const char*> destructor: registered by the static initialiser in the same place	apache-proto-check-g2	2026-12-14
0x286c20	0x2503e0	CCharTypeVec destructor: registered by the static initialiser in the same place	apache-proto-check-g2	2026-12-14
0x323e80	0x24efd0	do_assign of list_deleter<const void*>: moved; 4 of 10 calls; its caller is now the new 0x3209c0	apache-proto-check-g2	2026-12-14
0x54bd80	0x483150	__sinit_char_type.cpp: the same objects and destructors registered in order	apache-proto-check-g2	2026-12-14
removed	0x1e6830	zdb::CCamera::SetNearClip: inlined into its two callers (S2 0x1e27c0, 0x1e2bc0)	apache-proto-check-g2	2026-12-14
removed	0x1e6870	zdb::CCamera::SetFarClip: inlined into its four callers (S2 0x1e27c0, 0x1e2bc0, 0x4afe40, 0x4b5580)	apache-proto-check-g2	2026-12-14
removed	0x1e9be0	zdb::CCamera::GetFogVisibility: its only caller CSealCtrl::ComputeVisibility is gone too; no S2 body like it	apache-proto-check-g2	2026-12-14
removed	0x1ecfe0	data of vector_deleter<CCameraParams>: accessor inlined in AttachTo	apache-proto-check-g2	2026-12-14
removed	0x1ecc70	operator[] of vector_imp<CCameraParams>: accessor inlined in FTSTick	apache-proto-check-g2	2026-12-14
removed	0x2500f0	__advance on the list iterator: inlined into advance_to 0x324200	apache-proto-check-g2	2026-12-14
removed	0x24bd00	GetCharacterSoundType: inlined into the new 0x2825d0 (the same strcasecmp loop, 67 types now 75)	apache-proto-check-g2	2026-12-14
removed	0x24dbe0	data of vector_deleter<LOD>: accessor inlined in the CCharacterType constructor	apache-proto-check-g2	2026-12-14
removed	0x24dbf0	list_deleter<const void*> iterator constructor: inlined in the CCharacterType constructor	apache-proto-check-g2	2026-12-14
removed	0x24dc00	sz of list_deleter<const void*>: accessor inlined; no S2 copy of its bytes	apache-proto-check-g2	2026-12-14
removed	0x24dc10	vector_deleter<CCharacterWeap> constructor: inlined in the CCharacterType constructor	apache-proto-check-g2	2026-12-14
removed	0x24dcd0	vector_deleter<LOD> constructor: inlined in the CCharacterType constructor	apache-proto-check-g2	2026-12-14
removed	0x24f4c0	first of compressed_pair (LOD vector): inlined in do_assign<LOD> and insert<LOD>	apache-proto-check-g2	2026-12-14
removed	0x24f4d0	basic_string::find (old MSL string): S2 Parse calls strchr instead	apache-proto-check-g2	2026-12-14
removed	0x24fed0	swap of compressed_pair (LOD vector): inlined in insert<LOD>	apache-proto-check-g2	2026-12-14
removed	0x2503a0	compressed_pair constructor of the list_deleter: inlined in the static initialisers	apache-proto-check-g2	2026-12-14
removed	0x2503b0	allocator<const void*> converting constructor: inlined in the static initialisers	apache-proto-check-g2	2026-12-14
removed	0x2503c0	alloc of list_deleter<const void*>: accessor inlined in the static initialisers	apache-proto-check-g2	2026-12-14
removed	0x2503d0	compressed_pair constructor (allocator): inlined in the static initialisers	apache-proto-check-g2	2026-12-14
0x20ce00	new	world point to screen through the camera matrix (w > 1e-5, offset 2048); callers CheckDIShoot, GetCharacterHit; name a guess: zdb::CCamera::WorldToScreen	apache-proto-check-g2	2026-12-14
0x20cee0	new	projects a vector with sceVu0RotTransPers and ITOF4; caller new 0x27b5a0	apache-proto-check-g2	2026-12-14
0x20dc20	new	vertical FOV from a full angle in degrees and the screen size: half angle at +0xe4, sine and cosine; callers CmdTickParams, the constructor; name a guess: SetVerticalFOVDegrees	apache-proto-check-g2	2026-12-14
0x20de60	new	horizontal FOV from a full angle in degrees: half angle at +0xe0, sine and cosine; callers CmdTickParams, the constructor; name a guess: SetHorizontalFOVDegrees	apache-proto-check-g2	2026-12-14
0x20dfc0	new	sets both FOV halves with their sines and cosines; caller CmdTickParams	apache-proto-check-g2	2026-12-14
0x211390	new	tether-camera rotation from the player (SetRotate, ToEuler x2); caller GetTetherCamPoints	apache-proto-check-g2	2026-12-14
0x2115d0	new	distance test of camera points (Transform, DistToVector); caller 0x2118f0	apache-proto-check-g2	2026-12-14
0x2118f0	new	a new FTSTick step on the player and camera-effects part; caller FTSTick	apache-proto-check-g2	2026-12-14
0x211d40	new	finds the "camera_effects" part of the attached body, factored out of the constructor, AttachTo and UpdateDeathCamState; name a guess: CAppCamera::FindCameraEffectsPart	apache-proto-check-g2	2026-12-14
0x212150	new	jump to 0x211d40	apache-proto-check-g2	2026-12-14
0x212530	new	returns word +0x28; a new virtual at slot +0xc of CEntity, CZSealBody and CVehicle	apache-proto-check-g2	2026-12-14
0x212540	new	tether camera with aim pitch (GetPitchStickPosDilated, TickAimPitch, GetTetherCamPoints, ClipCameraChord); caller Tick	apache-proto-check-g2	2026-12-14
0x212ac0	new	a new camera mode (0x216070, SetRotate, OuterProduct); caller Tick	apache-proto-check-g2	2026-12-14
0x215480	new	calls slot +0x8 of a global object and returns 0; caller CCoreState::Init	apache-proto-check-g2	2026-12-14
0x2155e0	new	a second first-to-third-person transition (0x216070, CQuat::Apply, atan2f, RotateHead); caller Tick	apache-proto-check-g2	2026-12-14
0x216070	new	a second third-person camera position (PartInSpace, CQuat::Apply); callers APTeatherCam, 0x212ac0, 0x2155e0; twin of 0x215d70	apache-proto-check-g2	2026-12-14
0x2168d0	new	stores its argument in byte +0xd9 unless, under a global flag, the byte is already 6; caller new 0x4b58e0	apache-proto-check-g2	2026-12-14
0x216f50	new	FTSTick's look-at tail (Transform x2, LookAt, SetMatrix)	apache-proto-check-g2	2026-12-14
0x282010	new	frees the multiplayer-message vector (+0x354) and swaps in an empty one; caller the CCharacterType destructor; name a guess: ClearMultiplayerMessages	apache-proto-check-g2	2026-12-14
0x282170	new	swap of two 12-byte vectors; caller 0x282010	apache-proto-check-g2	2026-12-14
0x2821b0	new	sets a vector's size word to 0; caller 0x282010	apache-proto-check-g2	2026-12-14
0x2821c0	new	constructs an empty 12-byte vector; caller 0x282010	apache-proto-check-g2	2026-12-14
0x2825d0	new	parses the sound list (name to type over 75 types, string at +0x14 + 4 * type), then InitMultiplayerMessages; caller Parse; name a guess: CCharacterType::ParseSounds	apache-proto-check-g2	2026-12-14
0x2827e0	new	reads gear names into a list<const char*> (strcmp, _strdup); caller Parse	apache-proto-check-g2	2026-12-14
0x285430	new	packs the weapon vector (+0x2a0) with CZWeapon::PackItemAndAmmoEnums; caller KorusGetPackedWeapons	apache-proto-check-g2	2026-12-14
0x2856b0	new	default constructor of a 12-byte record (two bytes 0xff, two words 0), likely CCharacterWeap; callers new 0x1fd3d0, 0x1fd640, 0x1fd870	apache-proto-check-g2	2026-12-14
0x286a00	new	reserve of a vector of 4-byte elements; caller __sinit_char_type.cpp	apache-proto-check-g2	2026-12-14
```

## New and removed

- **zCamera.** All 18 new rows are new, and all 5 removed rows are removed. There is no missed
  pair. Three removals are accessors or setters that the newer compiler inlines. The fourth,
  `GetFogVisibility`, went with its only caller.
- **zCharacter.**
  - Of 10 new rows, 9 are new and 0x324200 is a missed pair.
  - Of 16 removed rows, 14 are removed and 0x250060 is a missed pair. 0x24fef0 is paired with
    0x277140, which sits outside the lists.
  - The LOD destructor 0x24d0f0 joins the removed rows.
  - 12 of the 14 removals are template accessors, container constructors or `__advance`,
    inlined by the newer compiler. The other two are `GetCharacterSoundType`, inlined into
    0x2825d0, and the old string's `find` (S2 `Parse` uses `strchr`).

Names are given only where the role is plain, and each is marked as a guess.

## Still unsure

| S2 | S1 | candidate | why not settled |
|---|---|---|---|
| 0x215d70 | 0x1ec5c0 `GetThirdPersonCamPos` | 0x215d70 or 0x216070 | S2 has two third-person camera-position bodies. S1's callers split between them: `FirstToThirdPersonTransition` calls 0x215d70, `APTeatherCam` calls 0x216070. For 0x215d70: S1's slot and the higher similarity (0.434). For 0x216070: S1's 28/14 constants. Callers cannot tell which body is the original and which the copy; a body comparison in stage 4 will |

The same twin pattern runs through the new camera modes. 0x212540 is a second tether camera
beside `APTeatherCam`, 0x2155e0 a second first-to-third transition beside 0x215890, and 0x216070
the second position function. The tool kept S1's names on the bodies at S1's places, and that
holds for `APTeatherCam` and the transition (their call lists agree).

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 12 | 12 (3 caller-mismatch rows read; the rest by cross-check) | 0 |
| deviating | 110 | 109 | 1 (0x1fea70) |
| unsure | 6 | 4 counterparts right | 1 (0x286740); 1 left unsure |
| new | 28 | 27 | 1 (0x324200, a missed pair) |
| removed | 21 | 20 | 1 (0x250060, a missed pair); 0x24fef0's partner sat outside the lists |

The line of 0.70 on the deviating pairs of these lists (every row below the line read):

| band | pairs | right | wrong |
|---|---|---|---|
| below 0.30 | 20 (zCamera 7, zCharacter 13) | 20 | 0 |
| 0.30 to 0.50 | 36 (21, 15) | 36 | 0 |
| 0.50 to 0.70 | 28 (17, 11) | 27 | 1 (0x1fea70, 0.562) |
| 0.70 and above | 26 (18, 8), 8 of them sampled | 26 | 0 |

The six unsure pairs are not on the line. Below 0.30: 1 right, 1 wrong. From 0.30 to 0.50:
3 right, 1 left unsure.

- **Sample.** 30 sampled rows (15 per list), 1 wrong (0x1fea70).
- **Cross-check.** 128 committed pairs (76 zCamera, 52 zCharacter) were compared by callers,
  loaded addresses and ordered callees. 57 differences were looked at and 2 pairs were wrong:
  the two vector-deleter destructors. The other differences are of four kinds:
  - callers that are new in S2 (the new camera modes, 0x2825d0, 0x282010, 0x3209c0);
  - callees the newer compiler inlines or puts out of line;
  - `TestFOG`'s callers, which changed with the rework;
  - functions that moved files (`CMatrix::Transform`, the `CPnt3D` copy constructor, the list
    templates at 0x323e80 and 0x3242e0).

What misled it in game code:

- **Same-shaped template destructors.** `vector_deleter<T>::~vector_deleter` bodies look alike
  for every T. The tool gave the CCharacterWeap one to LOD, and then LOD's vector destructor to
  LOD's element destructor. The element destructor that the body calls, and the member offset it
  is applied to in the owner's destructor, decide these pairs.
- **Templates and MSL members emitted in another S2 file** stay new plus removed (`advance_to`,
  `basic_string::assign`). Their owner guesses come from address neighbours and are wrong for
  inline and template code that moved: 0x277140 is given to zReader, the `CPnt3D` copy
  constructor and `CMatrix::Transform` to camera.cpp.
- **The removed rows are mostly the compiler.** 16 of the 21 removed rows are accessors,
  container constructors and small setters that the newer CodeWarrior inlines. In game code a
  removed template helper is rarely a removed feature.
- **Below the line means recompiled.** 83 of the 84 below-line pairs were right, including
  20 below 0.30 (the `CCamera` constructor at 0.039). The tool's pairs found through callers or a
  vtable slot held at any similarity. The one wrong pair was the deleter case above.
- **Twins.** When S2 grew a second version of an S1 function, the tool marks the old place
  "ambiguous" and the copy new, with no pointer between them.

## What changed between SOCOM 1 and SOCOM 2

- **zCamera.** Every S1 camera function survives except five:
  - `SetNearClip` and `SetFarClip`, inlined;
  - two `CCameraParams` accessors, inlined;
  - `GetFogVisibility`, gone with its caller.

  The 18 additions are mostly new third-person machinery in `CAppCamera`: an aim-pitch tether
  camera, a second third-person position and first-to-third transition, a further camera mode,
  a "camera_effects" part lookup and an extra `FTSTick` step. `zdb::CCamera` gains FOV setters
  that take degrees and a world-to-screen projection. The classes grew:
  - `CAppCamera`'s fields moved by +0x50;
  - the `CCamera` vtable went from 14 to 15 slots;
  - the `CEntity` and `CZSealBody` vtables went from 21 to 25 slots, with a new getter at
    +0xc.
- **zCharacter.** `CCharacterType` is the same class with more in it:
  - its LOD and weapon vectors sit 0x40 bytes later;
  - the sound-type table grew from 67 to 75 names;
  - LOD grew from 12 to 28 bytes with the new MSL string;
  - the gear list became a vector.

  The new functions are parsing and cleanup that was split out of `Parse`, the destructor and
  `KorusGetPackedWeapons` (sounds and multiplayer messages, gear names, weapon packing). The
  removals are the compiler's inlining, not lost features.

## Layout notes (for stage 3, shown plainly)

- The `CCamera` guard-band fields moved from +0x48c/+0x49c to +0x2dc/+0x2ec.
- `CAppCamera`: the wiggle fields +0x84/+0x88 are now +0xd4/+0xd8. The other fields that the
  paired bodies read moved by +0x50.
- `CCharacterType`: the weapon vector +0x258 is now +0x298, and the LOD vector +0x22c is now
  +0x26c. `GetWeaponByIndex` reads +0x29c/+0x2a0, where S1 read +0x25c/+0x260. The multiplayer
  messages are at +0x354 in S2.
- LOD is 28 bytes in S2, with two 12-byte MSL strings at +0 and +12 (short-form flag in bit 0).
  `CCharacterWeap` is still 12 bytes.
