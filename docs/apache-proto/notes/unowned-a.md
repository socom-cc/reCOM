# Unowned rows, list a: new SOCOM 2 functions from 0x180000 to 0x3dffff

Checker `apache-proto-check-g33`, 2026-12-17. The tenth wave's list `unowned-a` has 243 uncertain
rows with SOCOM 2 addresses from 0x18d0a0 to 0x395670: 239 new rows with no owner and 4 deviating
rows below the line. By block: MSL strings 3, zAI 12, zBone 6, zTwoD/zFTS 0x22f980..0x240860 42
(CPnt4D and the exit cleanup 2, turret network 16, multiplayer mission list 9, fts_msgEditor 12,
fts_patch 2, a deque push_back 1), zNode/zVisual 4, zReader 8, zCharacter 7, zSeal 44, zSound and
headset 13, zSystem 5, zUtil 82 (options 19, localization 22, a CRC forwarder 1, the state machine
40), zVideo 5, zNetwork 12. The rows were checked by callers and call places in paired callers,
vtable slots read through RTTI, static-initialiser blocks and the statics they set, file-name
strings and the order of the rodata string pools, with Ghidra read-only. All 243 rows are settled
below: 6 pairs (2 missed pairs, 4 below-line pairs confirmed) and 237 new. 42 rows get an owner, 2
of them flagged `guess`; the other blocks are under "Open questions".

## What changed

- **CAiMap layers** have their own file, `ai_maplayer.cpp` (0x1d7be0, 0x1d7dd0 and 0x1d7e10 cite
  it): CAiMap keeps a vector of named layers (16-byte name, a flag, a cell buffer at +0x28), made by
  the CAiMap constructor and the three loaders 0x1b9ec0, 0x1ba0f0, 0x1ba320 and freed by `~CAiMap`.
- **Code put out of line.** SOCOM 1 computed the visibility weights inside ComputeVisibility; SOCOM
  2 has a small weighting object (0x1d8210, 0x1d8250, 0x1d7f10, 0x1d8150) with the tables
  0x5095f0..0x509790. CGrid's node queries call a box test 0x257b90, and the zVisual deque users call
  `back()` 0x267180 and `empty()` 0x2671d0 where SOCOM 1 inlined them.
- **New zFTS units** between ztwod_messageq.cpp and game_main.cpp, each with its own initialiser:
  - a turret network unit (0x23e460..0x23f190, initialiser 0x54b0f0): network objects
    "TurretObject" and the DME class "PlatformState", registered by DMERegister;
  - a multiplayer mission list (0x23f210..0x23fc00, initialiser 0x54b180, object 0x58da70) with
    the types DEMOLITION, EXTRACTION, SUPPRESSION, BREACH, ESCORT, read by CMission::Init;
  - `fts_msgEditor.cpp` (0x23fcf0..0x2407b0, initialiser 0x54b1e0): the chat editor class
    CMsgEditor (RTTI, vtable 0x553d90), held by CMission and drawn by CHUD;
  - the patch commands DownloadPatch and DeletePatch (0x240850, 0x240810, initialiser 0x54b250),
    filed as `fts_patch.cpp` after Fireteam Bravo 1 (weaker evidence, flagged `guess`).
- **New zUtil units:**
  - an option unit (0x368ca0..0x369be0): a map of named options registered by process_arguments
    and read from the "RELEASE" block of an rdr by CIOPManager::RebootIOP, plus a CRC-32 of strings
    (polynomial 0x04c11db7; SOCOM 1 has no CRC code). The forwarder 0x36c600 serves CSnd, CSndGroup,
    zNetDme and zNetConnect;
  - localization (`util_localization.cpp`, cited by the LOC parser 0x36a850): per-language "LOC"
    tables in rdr and zar form, looked up by message id or by text from C2DString, loaded and
    unloaded by CMission, the states and CHUD, the language chosen from "SYSTEM" or
    sceScfGetLanguage and the "LanguageChoice" valve;
  - `util_statemachine.cpp` (cited by 0x36c610 and 0x36c920): CSimpleStateMachine (RTTI, vtable
    0x555528) runs its own thread and queues member-function-pointer events in a deque; its only
    user is zNetMedius 0x449680. Its deque and cdeque template code fills 0x36ca30..0x36dc90.
- **zSeal:** a new AI state class CAiSUseVehicle (RTTI, vtable 0x554f50) lets seals use mounted
  turrets (aim through veh_turret 0x3e2c90 / 0x3e29f0); a fireteam orders menu (0x2c9780..0x2c9b80)
  with its prompts ("Issue an order to …", "Call in for air support"); a "HOSTILE ACQUIRED" compass
  anchor (0x288360); AI debug lines (0x332aa0..0x333620) beside `ai::LineTo`.
- **zSound:** a sound queue unit with its own initialiser 0x54e600 and three vectors
  (0x5c7020/40/60) fed by PlaySound3D and run by CSnd::PostTick; two new 989snd IOP commands (100
  and 78).
- **zSystem / zVideo / zNetwork:** an IOP RPC check (server 0xf111) after the IOP reboot; a
  capture thread started by zVid_Init with a game copy of `sceGsExecStoreImage`; zNetDme runs the
  network in its own thread (0x391640, stack of 0x19004 bytes) and registers two application
  messages for the Medius lobby set-up 0x452510.
- **Newer MSL:** basic_string's substring constructor, `replace` and `assign(first, last)` are out
  of line (0x18d0a0, 0x18d200, 0x18d370), and the deque code comes in several layers.
- **CIO** has three new virtual slots after `fwrite(const void*, int)`, with defaults 0x274470
  (0), 0x274480 (0) and 0x274490 (1) in all four vtables (CRdrIO 0x554170, CBufferIO 0x5553d0,
  CFileIO 0x555420, CIO 0x555470).

## The 0.70 line

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 1 | 1 (0x257b20 0.146) | 0 |
| 0.30 to 0.50 | 0 | 0 | 0 |
| 0.50 to 0.70 | 3 | 3 (0x2988c0, 0x2988d0, 0x2988e0, all 0.500 exactly) | 0 |
| 0.70 and above, sampled | 0 | 0 | 0 |

The low score of 0x257b20 (`remove_copy<CNode**>`) comes from the new return convention: the
iterator now comes back through a hidden pointer. The three thunks differ only in the offset
(-352 against -272); their targets and slots are paired.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| new | 239 | 237 | 2 missed pairs (0x22f980 with SOCOM 1 0x23a2e0, 0x286ca0 with 0x2513a0) |
| deviating (below the line) | 4 | 4 | 0 |

- No row had an owner in the map. 42 now have one from direct evidence: a file-name string in the
  function or in its unit's string pool (ai_maplayer.cpp, fts_msgEditor.cpp, zrdr_util.cpp,
  headset.cpp, util_localization.cpp, util_statemachine.cpp, zNetDme.cpp), RTTI of the unit's class
  (CMsgEditor), or enclosure between functions of one file. `fts_patch.cpp` is a Fireteam Bravo 1
  name and is flagged `guess`.
- Both missed pairs are small: an 8-byte trivial constructor with many twins in SOCOM 1, and
  `CPickup::SetVisibleByUnit`, whose SOCOM 1 caller (the sensor code) was reworked. The tool had
  already paired its neighbour `GetVisibleByUnit` 0x286d00.
- What the tool cannot do here is owners: most of these rows are new units or new classes with no
  file-name string, and their places are given below as open questions.

## Conflicts

None with settled rows: no row of this list, and neither SOCOM 1 partner (0x23a2e0, 0x2513a0, and
the four confirmed partners), is in `settled-pairs.tsv`. Two disagreements with earlier notes
(not settled rows):

- zGrid-zParticle lists SOCOM 1 0x23a2e0 `CPnt4D::CPnt4D()` as "removed (twins undecidable)". This
  note pairs it with 0x22f980 by a call place: SOCOM 1's `__sinit_vis_main.cpp` 0x4858d0 and SOCOM
  2's 0x54e930 pass it to `__construct_array` for the same array of 20 elements of 16 bytes.
- zGame-small-b calls 0x240860 "the push_back of fts_msgEditor.cpp's deque" and gives that unit as
  0x23fe40..0x240860. 0x240860 has no msgEditor caller: its callers are util_statemachine (0x36c730,
  0x36c920) and zNetMedius (0x4497a0, 0x4498c0, 0x449990, 0x44beb0). fts_msgEditor.cpp is
  0x23fcf0..0x2407b0, and the patch commands (0x240810, 0x240850) follow it.

## Open questions

Owner left empty; range and best guess.

1. **0x18d0a0, 0x18d200, 0x18d370**, newer MSL `basic_string` members: library string code; the
   unit is the library's, not a game file.
2. **0x1c75b0** (squared cell distance), after zar_main's `vector_pod::do_assign` 0x1c73f0, before
   0x1c7690 and `CAiMaps::SetOccupied` 0x1c7bf0: `ai_maps.cpp`.
3. **0x1d3170**, inner destructor of `__vector_deleter<CVehicleRdrEntry>`, after its `clear`
   0x1d3160 and before ai_mapwalk's WalkLine 0x1d31e0: `vehicle_main.cpp` (template tail).
4. **0x1d7e80** (the layer constructor) right after the citing 0x1d7e10, with nothing after it to
   enclose it: `ai_maplayer.cpp`.
5. **0x1d7f10..0x1d8250**, the visibility weighting object (only user ComputeVisibility): the tail of
   `ai_maplayer.cpp` or a new zAI unit; no string.
6. **0x2044a0..0x205500**, CScriptArchive members (the motion reader, the script vector, the
   motion rdr): `bone_archive.cpp`. The block follows zanim_sequence as SOCOM 1's bone_archive.cpp
   did, and 0x2044a0's strings 0x5197a0..0x519908 lie right before "bone_archive.cpp" 0x519920
   (cited by `~CScriptArchive`).
7. **0x22f980** `CPnt4D::CPnt4D()`, a pooled copy between ztwod_messageq.cpp and fts_network.cpp:
   no file of its own; best guess the unit of its first user in that area, `fts_network.cpp`.
8. **0x22f990** (deletes the S, T, P, K, G, B network objects for CMPExitState): `fts_network.cpp`.
9. **0x23e460..0x23f190**, the turret network unit (initialiser 0x54b0f0, "TurretObject",
   "PlatformState"): a new zFTS file; any name would be invented (such as `fts_net_turret.cpp`).
10. **0x23f210..0x23fc00**, the multiplayer mission list (initialiser 0x54b180,
    "NumMultiMissions"): a new zFTS file; name invented if given (such as `fts_mpmission.cpp`).
11. **0x240860**, `deque<T*>::push_back` over `cdeque<const void*>`: its string follows fts_patch's
    and shares the pool of the cdeque block 0x240b50..0x241670 before "game_main.cpp". It goes with
    zGame-small-b's open question 2 (game_state.cpp as in SOCOM 1, or the unit before).
12. **0x257b90** (CNode box test), right after the paired `remove_copy` 0x257b20, between
    node_vector.cpp and node_main.cpp: `node_main.cpp`.
13. **0x267180, 0x2671d0** (deque `back()` and `empty()`), after `~CVisData` 0x267130 and before the
    node_wave code: the tail of `~CVisData`'s unit, as template instances.
14. **0x271490, 0x2714b0, 0x2714c0** (`_zrdr` count, IsString, element accessors): the head of
    `zrdr_file.cpp` or a small accessor unit (compare zAnim-a's question on the zReader accessors).
15. **0x274470, 0x274480, 0x274490** (CIO defaults): inline copies emitted with `zrdr_parse.cpp`,
    beside its exact GetMode/GetSize copies.
16. **0x27abb0** (compares two rdr nodes for CUIVariable::Set), after the citing 0x27a950:
    `zrdr_util.cpp`.
17. **0x2817c0..0x2818e0**, CCharacterType float getters and the CCharacterWeapList members:
    the head of `char_type.cpp`.
18. **0x288360..0x288700**, CZSealBody members ("HOSTILE ACQUIRED" and the zoom checks), right
    after pickup_main: the head of `seal.cpp` ("HOSTILE ACQUIRED" sits right before seal.cpp's
    "ESCORTEE" and "seal.cpp" strings).
19. **0x2c9780..0x2c9c00**, the orders menu helpers and the multiplayer message lookup, after
    seal_cfg's GetDynamics: the head of `seal_command.cpp` (their strings lie between seal_cfg's and
    seal_command's "UNIT").
20. **0x31b990..0x31bd30**, small CSealUnit helpers (AI state push and clear, the command
    parameter, a PlayRemoteMsg wrapper), between GetRemoteAiState and GetCenter: the head of
    `seal_unit.cpp` (zSeal-f's hint).
21. **0x332aa0..0x333620**, AI debug lines (with the inline copies 0x3334d0, 0x3334e0): they use
    `seal_ailines.cpp`'s statics 0x5c1bc0 and the mask gp 0x5597f0 as `ai::LineTo` does:
    `seal_ailines.cpp`.
22. **0x33fe00..0x340d30**, the CAiGroup list code (with the list destructor 0x340170 that the
    initialiser 0x54e1e0 registers) and the new class CAiSUseVehicle: the unit of 0x54e1e0, zSeal-d's
    CAiGroup question; any name (such as `ai_group.cpp`) would be invented.
23. **0x341f90, 0x341fc0**, 989snd IOP commands 100 and 78: the 989snd provider.
24. **0x34b3f0** (address of the headset object's +56, through the pointer 0x5598f0 that only
    headset.cpp uses): `headset.cpp`.
25. **0x34c8a0..0x34d060**, the sound queue (initialiser 0x54e600): an unnamed zSound unit.
26. **0x350d40..0x350f40**, the IOP RPC check: the tail of `zsys_spr.cpp` or a new zSystem unit.
27. **0x357530**, the destructor registered by the new initialiser 0x54e7f0: with that unit (still
    open in the zVisual-zTexture-zEntity note).
28. **0x368ca0..0x369be0**, the option unit and its CRC-32: a new zUtil unit; no string names it.
29. **0x369d80..0x36c420** apart from 0x36a850, the localization code around the one function that
    cites "util_localization.cpp": `util_localization.cpp`.
30. **0x36c600**, the CRC-32 forwarder (`j 0x368ca0`) between the localization code and
    0x36c610: the tail of `util_localization.cpp` or the head of `util_statemachine.cpp`; cannot be
    told.
31. **0x36ca30..0x36dc90**, the CSimpleStateMachine constructor and its deque templates, after the
    citing 0x36c920 (the deque strings follow the "CSimpleStateMachine" RTTI name):
    `util_statemachine.cpp`.
32. **0x36fcd0..0x3709b0**, the capture thread and its helpers: `zvid_capture.cpp`
    (zGraph-small-a's question 1; `RestoreImage` cites "zvid_capture.cpp" and 0x370540's strings
    follow that string).
33. **0x395670**, the voice codec allocation callback beside 0x395660: the voice unit, which has no
    file name (zNetwork note).

## Still unsure

- **0x22f980.** The pair rests on one call place, as the bytes have many twins in SOCOM 1. The name
  `CPnt4D::CPnt4D()` holds either way (Props::Create uses it for the CPnt4D at +48).
- **0x2714c0** behaves as `_zrdr::Get(unsigned)` for the new node layout. SOCOM 1's copy 0x3c6990 is
  settled removed (its call places inline it), so this row stays new.
- **0x2044a0** does the job of SOCOM 1's `ReadMotionRdr` 0x28a610, settled removed by g25; its body
  is new (part of CScriptArchive now), so it stays new. **0x205410** finds a script by name but does
  not create or share one, so it is not SOCOM 1's `Fetch` (settled removed by g29).
- **0x36c910**, an empty virtual in the vtables at 0x50b6c0 and 0x50d560: which classes these are
  is unknown; it is filed with util_statemachine.cpp only because it is enclosed.

## Hints for other checkers

- **g34 (0x3e0000 up, 0x4b0000-0x4dffff, 0x500000 up):** the initialisers 0x54b0f0 (turret
  network), 0x54b180 (mission list), 0x54b1e0 (fts_msgEditor.cpp), 0x54b250 (fts_patch), 0x54e1e0
  (CAiGroup list), 0x54e600 (sound queue), 0x54e7f0 (0x357530's object) and 0x54e930 (vis_main)
  belong to the units above. 0x4b0e60, called by main, runs the option map's destructor 0x3698b0.
  zNetMedius 0x4321c0 and 0x432660 call the mission list (0x23f490, 0x23f530, 0x23f3b0), and
  0x449680 drives CSimpleStateMachine. 0x41c8a0 calls the string substring constructor 0x18d0a0.
- **g35 (0x4e0000-0x4fffff):** 0x4ee6f0, 0x4ee7b0, 0x4f0f90, 0x4f1160 and 0x4f29a0 are the
  fireteam orders menu (they call 0x2c9780..0x2c9b80 and the command parameter getter 0x31bc50);
  0x4ed820 calls the headset accessor 0x34b3f0. 0x4fe630 is the pooled free.
- **C2D subclasses:** slot +0x38 of the C2D vtable 0x555360 is `C2D::Tick`; CMsgEditor overrides it
  (0x2403b0).
- **CTurret** (vtable 0x555620) overrides a new CEntity slot +0xc with 0x23e6d0 (returns this+688).
- **UI command table:** entries are {id, name, function, 0}; "VerifyPatchLevel" (id 0xc5) follows
  DeletePatch at 0x50a800.

## Settled pairs

```tsv
release	prototype	basis	checker	date	owner	flags
0x18d0a0	new	basic_string substring constructor (string, pos, n) of the newer MSL: zeroes the 12-byte string, reserves, then the replace 0x18d200; callers the zReader preprocessor 0x274ce0 and 0x41c8a0; library code	apache-proto-check-g33	2026-12-17		
0x18d200	new	basic_string replace(pos1, n1, const string&, pos2, n2): "basic_string: out_of_range" check and throw (strlen, new[], strcpy, __throw), then the core 0x18ca30; callers 0x18d0a0 and 0x277200; library code	apache-proto-check-g33	2026-12-17		
0x18d370	new	basic_string assign(first, last): calls the core 0x18ca30(this, 0, size(), first, last); caller 0x18ca30; library code	apache-proto-check-g33	2026-12-17		
0x1c75b0	new	CAiMaps: squared distance between the cell centres of two CAiMapLocs (GetCellCenter twice, Sub); 0 for one cell, 1e12 when a centre is missing; only caller 0x1c7690 (its square root)	apache-proto-check-g33	2026-12-17		
0x1d3170	new	inner destructor of __vector_deleter<CVehicleRdrEntry> (frees +8, then itself when flagged); only caller ~__vector_deleter<CVehicleRdrEntry> 0x1d1ad0	apache-proto-check-g33	2026-12-17		
0x1d7be0	new	frees every layer of CAiMap's layer vector (+0xd4..+0xdc), erases it and calls 0x1b8000; caller ~CAiMap; cites "ai_maplayer.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zAI/ai_maplayer.cpp	
0x1d7d20	new	deleting destructor of the layer vector (deletes +8, then itself); caller ~CAiMap; between functions that cite "ai_maplayer.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zAI/ai_maplayer.cpp	
0x1d7da0	new	sets a layer's buffer +0x28 from 0x1b6e40(a1); callers the CAiMap loaders 0x1b9ec0, 0x1ba0f0, 0x1ba320 and read_cells; between functions that cite "ai_maplayer.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zAI/ai_maplayer.cpp	
0x1d7dd0	new	frees a layer's buffer +0x28; caller ~CAiMap; cites "ai_maplayer.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zAI/ai_maplayer.cpp	
0x1d7e10	new	layer deleting destructor (frees the buffer, then itself); caller ~CAiMap; cites "ai_maplayer.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zAI/ai_maplayer.cpp	
0x1d7e80	new	layer constructor (memset, strncpy of a 16-byte name, sets bit 0 of +0x10); callers the CAiMap constructor and the loaders 0x1b9ec0, 0x1ba0f0, 0x1ba320	apache-proto-check-g33	2026-12-17		
0x1d7f10	new	visibility weighting: weighted sum over six factors with the tables 0x5095f0, 0x509710, 0x509728, 0x509790; caller CSealCtrl::ComputeVisibility 0x33c660, whose SOCOM 1 version computed this inline	apache-proto-check-g33	2026-12-17		
0x1d8150	new	visibility weighting: sets the distance class 0-3 by the thresholds 0x509780..0x509788 and a mask bit; caller ComputeVisibility 0x33c660	apache-proto-check-g33	2026-12-17		
0x1d8210	new	visibility weighting constructor (stores a1/a2, class byte +8 = 2, clears the mask +0x24, then 0x1d8250); caller ComputeVisibility 0x33c660	apache-proto-check-g33	2026-12-17		
0x1d8250	new	normalises the 4 x 7 weight table 0x509710 so that each row sums to 1; caller 0x1d8210	apache-proto-check-g33	2026-12-17		
0x2044a0	new	CScriptArchive motion reader: "animations" entries (anim_name, max_velocity, looped, playback, transition_speed_A/B, zanim_callback, the No* flags, BlendTime, skel_root ...), BodyId, CZBodyAnim::Setup, AddCallback, SetCallbackIndex; callers zBoneOpen and the archive loader 0x205800; takes over from SOCOM 1's ReadMotionRdr 0x28a610 (settled removed)	apache-proto-check-g33	2026-12-17		
0x205320	new	CScriptArchive: calls 0x31a990 with the flag bits of +0xd2, then clears them; caller the archive closer 0x205790	apache-proto-check-g33	2026-12-17		
0x205370	new	CScriptArchive: calls 0x31a900 for each script of its vector (+0xdc count, +0xe0 data); callers 0x205800 and AnimSet::Load	apache-proto-check-g33	2026-12-17		
0x205410	new	CScriptArchive: finds a script by name in its vector (strcmp); callers CZSIScript::Read and CreateAndReadIt; not SOCOM 1's Fetch 0x1dea50 (settled removed), which also created and shared	apache-proto-check-g33	2026-12-17		
0x2054c0	new	CScriptArchive: zrdr_free of the motion rdr +0xd4 unless it equals a1, then clears it; callers 0x205800, zBoneOpen, zBoneUnloadAll	apache-proto-check-g33	2026-12-17		
0x205500	new	CScriptArchive: sets the motion rdr +0xd4 when it is empty; caller 0x205800	apache-proto-check-g33	2026-12-17		
0x22f980	0x23a2e0	CPnt4D::CPnt4D(): missed pair; the same 8-byte body (jr ra; move v0,a0); __sinit_vis_main.cpp passes it to __construct_array for the same array of 20 x 16 bytes on both sides (SOCOM 2 0x54e930, SOCOM 1 0x4858d0); other SOCOM 2 callers Particle::Props::Create (the CPnt4D at +48), 0x27afc0, 0x54ac80 (6 x 16 bytes), __sinit_hud_linemap.cpp	apache-proto-check-g33	2026-12-17		
0x22f990	new	deletes the network objects of types 'S', 'T', 'P', 'K', 'G' and 'B' over the 4096 DME slots (zNetGetObject on the network object 0x5d8cf0, then 0x466b38); caller CMPExitState::Init, before zVid_Sync0	apache-proto-check-g33	2026-12-17		
0x23e460	new	turret network unit: when the byte 0x5845ac is set, passes each pending 8-byte entry to 0x23e940, then clears the vector; callers CLoadState::Tick and 0x23e7e0	apache-proto-check-g33	2026-12-17		
0x23e530	new	turret network unit: clears the pending vector (0x23ef90); caller CLoadState::Init	apache-proto-check-g33	2026-12-17		
0x23e540	new	turret network unit: passes the net id at +4 to the zNetDme function 0x391d10 with the network object 0x5d8cf0; caller seal.cpp 0x28b980	apache-proto-check-g33	2026-12-17		
0x23e550	new	turret network unit: sends the local turret state (zNetGetObject, ftsGetPlayer, ToEuler, memcpy, 0x392300, 0x391d00); callers seal.cpp 0x28b6a0, 0x28bb10 and CTurret::PostTick	apache-proto-check-g33	2026-12-17		
0x23e6d0	new	CTurret's override of the new CEntity slot +0xc (vtable 0x555620, word 0x55562c): returns this+688	apache-proto-check-g33	2026-12-17		
0x23e6e0	new	creates the "TurretObject" network object (zNetCreateObject); callers ftsNetworkSealInit and 0x22fcd0	apache-proto-check-g33	2026-12-17		
0x23e7c0	new	turret network unit: empty callback, registered by 0x23ea10	apache-proto-check-g33	2026-12-17		
0x23e7d0	new	turret network unit: empty callback, registered by 0x23ea10	apache-proto-check-g33	2026-12-17		
0x23e7e0	new	turret network unit: remote update callback, registered by 0x23ea10 (runs the pending list 0x23e460)	apache-proto-check-g33	2026-12-17		
0x23e940	new	turret network unit: remote create callback, registered by 0x23ea10; finds the CTurret by name (0x3e3ee0) and queues the request through 0x23eb50 while loading	apache-proto-check-g33	2026-12-17		
0x23ea10	new	registers the "PlatformState" DME class (0x4643f0, six fields through 0x464478, 0x464560) and the remote object callbacks 0x23e940, 0x23e7e0, 0x23e7d0, 0x23e7c0 (zNetRegisterRemoteObjectCallback); caller DMERegister, beside the zNetRegisterSeal/Game/Grenade/Bomb calls	apache-proto-check-g33	2026-12-17		
0x23eb50	new	insert into the pending vector of 8-byte entries ("Memory allocation failure"); caller 0x23e940	apache-proto-check-g33	2026-12-17		
0x23ef90	new	clear of the pending vector (size = 0); callers 0x23e460 and 0x23e530	apache-proto-check-g33	2026-12-17		
0x23efa0	new	free helper of the pending vector's insert; caller 0x23eb50	apache-proto-check-g33	2026-12-17		
0x23f010	new	reserve of the pending vector; caller the initialiser 0x54b0f0 (reserves 20)	apache-proto-check-g33	2026-12-17		
0x23f190	new	destructor of the pending vector, registered by the initialiser 0x54b0f0	apache-proto-check-g33	2026-12-17		
0x23f210	new	multiplayer mission list: random choice of the next mission (rand, vector at and insert); caller UIAdvanceMPMission, which called nothing in SOCOM 1	apache-proto-check-g33	2026-12-17		
0x23f3b0	new	multiplayer mission list: type of the multiplayer mission numbered atoi(name+2); callers 0x432660 and CLoadState::Tick	apache-proto-check-g33	2026-12-17		
0x23f490	new	multiplayer mission list: name of a mission by number and multiplayer flag, "unknown" when absent; caller 0x4321c0	apache-proto-check-g33	2026-12-17		
0x23f530	new	multiplayer mission list: type byte of a multiplayer mission by number; callers zanim_menu 0x1f0840 and 0x1f46e0, zNetMedius, GamePassesTypeFilter	apache-proto-check-g33	2026-12-17		
0x23f5c0	new	multiplayer mission list: loads the list ("NumMultiMissions" CValve, new entries, the parser 0x23fa50); caller CMission::Init	apache-proto-check-g33	2026-12-17		
0x23f750	new	multiplayer mission list: next-mission step; caller UIAdvanceMPMission	apache-proto-check-g33	2026-12-17		
0x23f940	new	multiplayer mission list: entry destructor (string destructor, delete); caller 0x23fc00	apache-proto-check-g33	2026-12-17		
0x23fa50	new	multiplayer mission list: entry parser (NAME, NUMBER, MULTIPLAYER, TYPE with DEMOLITION, EXTRACTION, SUPPRESSION, BREACH, ESCORT); caller 0x23f5c0	apache-proto-check-g33	2026-12-17		
0x23fc00	new	multiplayer mission list: destructor of the list object 0x58da70, registered by the initialiser 0x54b180	apache-proto-check-g33	2026-12-17		
0x23fcf0	new	CMsgEditor: sends a chat to a named player, or shows ':: Player "%s" is unavailable' (GetEntity, sprintf, C2DMessage_Q::Add_Message, CZOnlineLobby::SendChat); only caller 0x23fe70; its string lies between the "CMsgEditor" type name and "fts_msgEditor.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_msgEditor.cpp	
0x23fe40	new	CMsgEditor: clamps the limit at +0x13c to 5..100; caller CHUD::Init; between fts_msgEditor.cpp functions	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_msgEditor.cpp	
0x23fe70	new	CMsgEditor: sends the edited message as "<%s> %s"; cites "fts_msgEditor.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_msgEditor.cpp	
0x2400b0	new	CMsgEditor: enter key, sends the text through 0x23fe70; caller fts_controller 0x23d740; after the function that cites "fts_msgEditor.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_msgEditor.cpp	
0x2401f0	new	CMsgEditor: clears the text; caller fts_controller 0x23d740	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_msgEditor.cpp	
0x240230	new	CMsgEditor: deletes the last character; caller fts_controller 0x23d740	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_msgEditor.cpp	
0x2402c0	new	CMsgEditor: adds a character; caller fts_controller 0x23d740	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_msgEditor.cpp	
0x2403b0	new	CMsgEditor::Tick: slot +0x38 of the CMsgEditor vtable 0x553d90 (RTTI "CMsgEditor"), the place of C2D::Tick in the C2D vtable 0x555360	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_msgEditor.cpp	
0x240560	new	CMsgEditor: uninit, removes its children from the list at +4; caller ~CHUD	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_msgEditor.cpp	
0x240600	new	CMsgEditor::Init: C2DBitmap at +32 and C2DString at +164 put in its list; reads the floats gp 0x559424/0x559428 set by the unit's initialiser 0x54b1e0; caller CHUD::Init	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_msgEditor.cpp	
0x240720	new	CMsgEditor destructor: slot +8 of the vtable 0x553d90; caller ~CMission	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_msgEditor.cpp	
0x2407b0	new	CMsgEditor constructor: stores the vtable 0x553d90, C2D, C2DBitmap and C2DString constructors; caller the CMission constructor	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_msgEditor.cpp	
0x240810	new	UI command DeletePatch (command entry 0x50a7f0, id 0xc4, name "DeletePatch"): deletes "FTSCORE.ENC" and "ZSEALETC.ENC" through 0x3689e0; the file name fts_patch.cpp comes from Fireteam Bravo 1, the unit's initialiser is 0x54b250	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_patch.cpp	guess
0x240850	new	UI command DownloadPatch (command entry 0x50a7e0, id 0xc3, name "DownloadPatch"): an 8-byte stub; the file name fts_patch.cpp comes from Fireteam Bravo 1	apache-proto-check-g33	2026-12-17	src/gamez/zFTS/fts_patch.cpp	guess
0x240860	new	deque<T*>::push_back of the newer MSL over cdeque<const void*> ("deque::push_back length error"; cdeque reserve, resize and push_back, new); callers util_statemachine 0x36c730 and 0x36c920, zNetMedius 0x4497a0, 0x4498c0, 0x449990, 0x44beb0	apache-proto-check-g33	2026-12-17		
0x257b20	0x227ed0	remove_copy<CNode**, CNode**, const CNode*>: confirmed below the line (0.146); the only caller CNodeVector::Remove is paired, at the same place on both sides between node_vector.cpp and node_main.cpp; the iterator now comes back through a hidden pointer, hence the different code	apache-proto-check-g33	2026-12-17		
0x257b90	new	CNode box test: false when bit 6 of +0x5f is clear, else overlap of the box +0x40..+0x54 with the a1/a2 extents per axis; callers CGrid::NodeGetIntersect and NodeGetIntersectBatch, which in SOCOM 1 used vector_pod size/operator[] at this place	apache-proto-check-g33	2026-12-17		
0x267180	new	deque<T*>::back(): address of the last element ((start + size - 1) split by 128-element blocks); callers CPipe::CAlpha::Add, CVisual::VuUpdate, CVisual::GetChainData; no index argument, so not the removed cdeque operator[] 0x20f340 / 0x322720	apache-proto-check-g33	2026-12-17		
0x2671d0	new	deque<T*>::empty() (size +0x14 == 0); callers CPipe::CAlpha::Add, CVisual::VuUpdate, CVisual::GetChainData	apache-proto-check-g33	2026-12-17		
0x271490	new	_zrdr count accessor of the new node layout (the 16-bit +2 for an array node, type 4, else 0); callers _resolveA, _fixup, zrdr_local, zrdr_countarray, 0x27abb0, _Refresh, CCinematicState::SetMovie	apache-proto-check-g33	2026-12-17		
0x2714b0	new	_zrdr::IsString of the new node layout (type byte == 3); caller _Refresh	apache-proto-check-g33	2026-12-17		
0x2714c0	new	_zrdr element accessor of the new node layout (element i of an array node at +4, 8 bytes each, or null); same callers as 0x271490; SOCOM 1's Get(unsigned) copy 0x3c6990 is settled removed (its call places inline it)	apache-proto-check-g33	2026-12-17		
0x274470	new	default of a new CIO virtual (returns 0): slot after fwrite(const void*, int) in the CRdrIO, CBufferIO, CFileIO and CIO vtables (words 0x5541a0, 0x555400, 0x555450, 0x5554a0)	apache-proto-check-g33	2026-12-17		
0x274480	new	default of a new CIO virtual (returns 0): the next slot in the same four vtables (words 0x5541a4, 0x555404, 0x555454, 0x5554a4)	apache-proto-check-g33	2026-12-17		
0x274490	new	default of a new CIO virtual (returns 1): the next slot in the same four vtables (words 0x5541a8, 0x555408, 0x555458, 0x5554a8)	apache-proto-check-g33	2026-12-17		
0x27a950	new	zReader node-array allocator: calloc of a1 8-byte nodes, type byte set; callers ReadArray, MakeUnion and the editor (addstringnode, addintnode, pop, 0x278430, 0x278f20); cites "zrdr_util.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zReader/zrdr_util.cpp	
0x27abb0	new	compares two _zrdr nodes (types through 0x271dd0; float, int and string values through 0x27a4f0, 0x27a4b0, 0x27a490 and strcmp; arrays by count, 0x2714c0 and 0x27a080); caller CUIVariable::Set	apache-proto-check-g33	2026-12-17		
0x2817c0	new	float getter (lwc1 $f0,0x10(a0)) of the six-float block at CCharacterType+824, one of the getters 0x2817b0..0x281800; caller UIChangeCharacterType	apache-proto-check-g33	2026-12-17		
0x2817d0	new	float getter (lwc1 $f0,0xc(a0)) of the same block; caller UIChangeCharacterType	apache-proto-check-g33	2026-12-17		
0x2817e0	new	float getter (lwc1 $f0,0x8(a0)) of the same block; caller UIChangeCharacterType	apache-proto-check-g33	2026-12-17		
0x2817f0	new	float getter (lwc1 $f0,0x4(a0)) of the same block; caller UIChangeCharacterType	apache-proto-check-g33	2026-12-17		
0x281800	new	float getter (lwc1 $f0,0x0(a0)) of the same block; caller UIChangeCharacterType	apache-proto-check-g33	2026-12-17		
0x281810	new	CCharacterWeapList: after each item whose slot cost (0x38f8a0) is 2 or more, inserts cost-1 filler entries (item 254) through 0x2818e0; callers ExecuteChooseDefaultEquipment and CreateCustomCharTypes	apache-proto-check-g33	2026-12-17		
0x2818e0	new	CCharacterWeapList: inserts an entry for an item at a position (CZWeaponList::GetWeapon, GetAmmoCapacity, GetNumMags, GetDefaultAmmoId; shifts the 12-byte entries, then vector insert); caller 0x281810	apache-proto-check-g33	2026-12-17		
0x286ca0	0x2513a0	CPickup::SetVisibleByUnit: missed pair; the same body (unit masks 2, 4, 8 set bits 1/2/3 of +0x1c, else OR the mask); just before GetVisibleByUnit 0x286d00 as in SOCOM 1 (0x251400); called from SensorPreTick's code (0x3017b0) as in SOCOM 1	apache-proto-check-g33	2026-12-17		
0x288360	new	CZSealBody: "HOSTILE ACQUIRED" compass anchor for a valid target (IsTargetValid, GetTimeAcquired, CCompass::CreateAnchor / DeleteAnchor); caller CZSealBody::Tick	apache-proto-check-g33	2026-12-17		
0x288510	new	CZSealBody: zoom check with the mounted turret (0x3e3df0, 0x3e3ce0) and CZKit::HasItem; caller CameraZoom::HandleNewZoom	apache-proto-check-g33	2026-12-17		
0x288620	new	CZSealBody: true when the kit has item 195 or the mounted object (+0xebc, type 3) has its +0x288 flag; caller CameraZoom::HandleNewZoom	apache-proto-check-g33	2026-12-17		
0x288700	new	CZSealBody: kit item check (CZKit::HasItem) for the zoom; caller CameraZoom::HandleNewZoom	apache-proto-check-g33	2026-12-17		
0x2988c0	0x25ef90	CZSealBody::@272@BodySetState thunk: confirmed below the line (0.500); jumps to the paired BodySetState (SOCOM 2 0x2c72c0, SOCOM 1 0x288ad0); same slot of the secondary vtable (words 0x554240 / 0x489a60); the base offset grew from 272 to 352	apache-proto-check-g33	2026-12-17		
0x2988d0	0x25efa0	CZSealBody::@272@GetRootPart thunk: confirmed below the line (0.500); jumps to the paired GetRootPart (0x2973f0 / 0x25d520); same slot (words 0x55423c / 0x489a5c); the offset grew from 272 to 352	apache-proto-check-g33	2026-12-17		
0x2988e0	0x25efb0	CZSealBody::@272@~CZSealBody thunk: confirmed below the line (0.500); jumps to the paired destructor (0x296aa0 / 0x25cd50); same slot (words 0x554234 / 0x489a54); the offset grew from 272 to 352	apache-proto-check-g33	2026-12-17		
0x2c9780	new	orders menu: prompt for a fireteam id ("Issue an order to the entire team . . .", "... team Able", "... team Bravo", "... an Escortee", "Call in for air support"), else its name; caller the HUD orders code 0x4f1160	apache-proto-check-g33	2026-12-17		
0x2c9940	new	orders menu: name of a fireteam or unit id (FIRETEAM, ABLE, BRAVO, ESCORTEE, FRIENDLY, NEUTRAL, TURRETS, SUPPORT, HOSTAGE, ENEMIES, ALLIES, FT_UNKNOWN); callers 0x4f0f90, 0x4f1160, 0x4f29a0	apache-proto-check-g33	2026-12-17		
0x2c9a80	new	orders menu: maps an id (2, 9..13, 16) to a command index (19, 23, 35 ...); callers 0x4f0f90, 0x4f1160	apache-proto-check-g33	2026-12-17		
0x2c9b00	new	orders menu: maps the same ids to a second index (3, 20, 24 ...); callers 0x4f0f90, 0x4f1160	apache-proto-check-g33	2026-12-17		
0x2c9b80	new	orders menu: true when 0x2c9b00's mapping is not 0; callers 0x4ee6f0, 0x4ee7b0	apache-proto-check-g33	2026-12-17		
0x2c9c00	new	id of a multiplayer message by name: strcasecmp against the 71 names of 0x2ca8d0 ("CMD_MP_..."), the twin of GetCommandId 0x2c9c80; caller CCharacterType::InitMultiplayerMessages, which in SOCOM 1 called only GetCommandId	apache-proto-check-g33	2026-12-17		
0x31b990	new	true when (this->+4)->+0xc is set; caller CZSealBody::InvalidateFollowParams	apache-proto-check-g33	2026-12-17		
0x31b9a0	new	pushes an AI state on a unit member (GetAiState, PushAiState); caller CSealUnit::PrivateNotify	apache-proto-check-g33	2026-12-17		
0x31bb80	new	clears an AI state on a unit member (ClearAiState); caller CSealUnit::PrivateNotify	apache-proto-check-g33	2026-12-17		
0x31bc50	new	command parameter getter: copies the 4-byte value at +0x38 when the type +0x34 is 4; callers CSealCtrlAi::OnCommand, seal_command 0x2cc9a0, the HUD orders code 0x4ee7b0	apache-proto-check-g33	2026-12-17		
0x31bcc0	new	command parameter setter: stores a 4-byte value at +0x38 with type 4, or clears the 32 bytes and the type; caller seal_command 0x2cc810	apache-proto-check-g33	2026-12-17		
0x31bd30	new	second wrapper of PlayRemoteMsg 0x31ccb0 at its place in CSealUnit::IssueCommand (0x2b2140, SendMessageMessage, 0x239a70)	apache-proto-check-g33	2026-12-17		
0x332aa0	new	AI debug lines: draws a seal's state with RenderLineWorld (CPnt4D(f,f,f,f), 0x3334d0, 0x3334e0, 0x255040; colours at seal_ailines.cpp's statics 0x5c1bc0; mask gp 0x5597f0); callers CSealCtrlAi::PostTick and CAiSFollow::Tick	apache-proto-check-g33	2026-12-17		
0x3334d0	new	returns the global matrix stack pointer 0x557e98; callers 0x332aa0, 0x333510, ai::LineTo	apache-proto-check-g33	2026-12-17		
0x3334e0	new	identity accessor (returns a0); callers 0x332aa0, 0x333510, ai::LineTo	apache-proto-check-g33	2026-12-17		
0x333510	new	AI debug lines: draws one line with RenderLineWorld (same helpers and statics as 0x332aa0); callers CSealCtrlAi::PostTick and CAiSFollow::Tick	apache-proto-check-g33	2026-12-17		
0x333620	new	AI debug lines: true when the type bit a0 is set in the mask gp 0x5597f0 (or a0 is 0); callers CSealCtrlAi::PostTick and CAiSFollow::Tick	apache-proto-check-g33	2026-12-17		
0x33fe00	new	CAiGroup list erase of a range (unlinks the nodes, 0x33f040, delete); callers 0x33e880 and the group destructor 0x33e910	apache-proto-check-g33	2026-12-17		
0x33fed0	new	CAiGroup list erase (0x33f040, delete); caller the group tick 0x33dfa0	apache-proto-check-g33	2026-12-17		
0x33ff60	new	CAiGroup list node creation and insert (new, "Memory allocation failure", __list_deleter constructor, init); caller 0x33e510	apache-proto-check-g33	2026-12-17		
0x340090	new	empty-list constructor (head, links); caller the group constructor 0x33ea00	apache-proto-check-g33	2026-12-17		
0x3400b0	new	remove_copy_if over list nodes with a predicate in a register (jalr); caller the remove_if 0x33fd10	apache-proto-check-g33	2026-12-17		
0x340170	new	destructor of the static CAiGroup list 0x5c1f10 (0x1b13c0, delete), registered by the initialiser 0x54e1e0	apache-proto-check-g33	2026-12-17		
0x3401d0	new	~CAiSUseVehicle: slot +0x4c of its vtable 0x554f50 (RTTI "CAiSUseVehicle"), the CAiState destructor slot (0x32c440, delete)	apache-proto-check-g33	2026-12-17		
0x340250	new	CAiSUseVehicle virtual (slot +0x10): seal on a turret: target choice (GetEntityById, IsTargetValid, GetTimeAcquired), look and aim (SetLookPosW, SetAimPointW, SetAimDirR) and turret aim through 0x3e2c90 / 0x3e29f0, leave step 0x3406e0	apache-proto-check-g33	2026-12-17		
0x3406e0	new	CAiSUseVehicle: leave step (GetEntityById, 0x28b980, SetLookDirR, SetAiMode, ClearGoal, rand); caller 0x340250	apache-proto-check-g33	2026-12-17		
0x340840	new	stores a float at +0x60 and clears +0x64; caller CTState::Tick	apache-proto-check-g33	2026-12-17		
0x340850	new	CAiSUseVehicle virtual (slot +0x1c): returns 1	apache-proto-check-g33	2026-12-17		
0x340860	new	CAiSUseVehicle::OnSignal (slot +8, OnSignal's slot in CAiSShotAt): 0x28b6a0, ClearLook, 0x2ab190	apache-proto-check-g33	2026-12-17		
0x340940	new	pushes an AI state on the seal of an entity id (GetEntityById, GetAiState, PushAiState); caller CTState::Tick	apache-proto-check-g33	2026-12-17		
0x3409e0	new	pushes the use-vehicle AI state when its condition holds (0x32c2e0, GetEntityById, GetAiState, PushAiState); caller CSealCtrlAi::PreTick	apache-proto-check-g33	2026-12-17		
0x340ba0	new	true when the seal (this->+4) has a mounted object at +0xebc; callers CSealCtrlAi::AttackTick and 0x2a5530	apache-proto-check-g33	2026-12-17		
0x340bb0	new	aim dot through CZSealBody::GetAimDot for a mounted seal; caller CSealCtrlAi::FireWhenReady	apache-proto-check-g33	2026-12-17		
0x340bf0	new	sets the aim direction (SetAimDirR) for a mounted seal; caller CSealCtrlAi::FireWhenReady	apache-proto-check-g33	2026-12-17		
0x340c90	new	sets the aim point (SetAimPointW) for a mounted seal; callers CSealCtrlAi::FireWhenReady and 0x2a5530	apache-proto-check-g33	2026-12-17		
0x340d30	new	CSealCtrlAi: stores the byte +0x6d0 and the point +0x6c4..+0x6cc; caller CSealCtrlAi::InitAiBrain	apache-proto-check-g33	2026-12-17		
0x341f90	new	989snd: sends IOP command 100 with one int (no wait, through snd_SendIOPCommandNoWait); callers CSnd::Init and the two IOPRebootHandlers; SOCOM 1 has no command 100 (as lib-sound-rsa found)	apache-proto-check-g33	2026-12-17		
0x341fc0	new	989snd: sends IOP command 78 with three ints (no wait); callers CSnd::Init and the two IOPRebootHandlers; SOCOM 1 has no command 78	apache-proto-check-g33	2026-12-17		
0x34b3f0	new	returns the address of +56 of the headset object (pointer 0x5598f0, used only by headset.cpp functions and this one), or null; caller 0x4ed820	apache-proto-check-g33	2026-12-17		
0x34c880	new	headset free wrapper: the pooled free 0x4fe630 with "headset.cpp", line 53; caller HeadsetAudioInit	apache-proto-check-g33	2026-12-17	src/Apps/FTS/game/headset.cpp	
0x34c890	new	headset malloc wrapper: _malloc with "headset.cpp", line 47; caller HeadsetAudioInit	apache-proto-check-g33	2026-12-17	src/Apps/FTS/game/headset.cpp	
0x34c8a0	new	empty function (jr ra); caller CSnd::UnloadAllSounds	apache-proto-check-g33	2026-12-17		
0x34c8b0	new	empty function (jr ra); caller CSnd::UnloadAllSounds	apache-proto-check-g33	2026-12-17		
0x34c8c0	new	walks CSndInstance's list 0x5c6ec4 to its end and does nothing else; callers CSnd::PlaySound3D and PlaySoundVolPanPitch	apache-proto-check-g33	2026-12-17		
0x34c900	new	sound queue helper over the vectors 0x5c7020 / 0x5c7060; caller 0x34ca80	apache-proto-check-g33	2026-12-17		
0x34c9d0	new	sound queue: frees the entries of the vectors 0x5c7020..0x5c7068; callers CSnd::UnloadAllSounds and CSnd::Close	apache-proto-check-g33	2026-12-17		
0x34ca80	new	sound queue update (moves entries between the vectors 0x5c7020, 0x5c7040, 0x5c7060; CMatrix::Transform, CSndInstance::Stop, vector_pod insert and erase; CSnd's static 0x5c6d90); caller CSnd::PostTick	apache-proto-check-g33	2026-12-17		
0x34ced0	new	sound queue: adds an entry (new, vector_pod insert into 0x5c7020 / 0x5c7060); caller CSnd::PlaySound3D	apache-proto-check-g33	2026-12-17		
0x34d060	new	sound queue: reserves the three vectors 0x5c7020, 0x5c7040, 0x5c7060; caller CSnd::Init	apache-proto-check-g33	2026-12-17		
0x350d40	new	binds the IOP RPC server 0xf111 (sceSifBindRpc, up to 10 tries), then 0x350db0; caller CIOPManager::RebootIOP	apache-proto-check-g33	2026-12-17		
0x350db0	new	calls the RPC 0xf111 (0x350e70), then compares the scratchpad results 0x70000000/0x70000004 with the 8-entry table 0x50b4f0 (value, low, high); caller 0x350d40	apache-proto-check-g33	2026-12-17		
0x350e70	new	RPC call and wait (sceSifCheckStatRpc, FlushCache, sceSifCallRpc with the end callback 0x350f40); caller 0x350db0	apache-proto-check-g33	2026-12-17		
0x350f40	new	RPC end callback: copies two result words to the scratchpad 0x70000000/0x70000004, then sync and ei	apache-proto-check-g33	2026-12-17		
0x357530	new	vector-like destructor (frees +8, then itself when flagged), registered by the new initialiser 0x54e7f0 for the object 0x5c7710	apache-proto-check-g33	2026-12-17		
0x368ca0	new	CRC-32 of a C string (table 0x5c7990, initial ~0, final complement); caller the forwarder 0x36c600	apache-proto-check-g33	2026-12-17		
0x368d40	new	builds the CRC-32 table 0x5c7990 once (polynomial 0x04c11db7, bit-reversed index; flag in gp); caller 0x368ca0	apache-proto-check-g33	2026-12-17		
0x368e40	new	options: reads the "RELEASE" block of an rdr (zrdr_read, zrdr_flat_findtag_startidx) and sets each registered option by type (atol, atof); "help" lists them; caller 0x369540	apache-proto-check-g33	2026-12-17		
0x3691f0	new	options: sets one option from an rdr node (map find 0x3697f0, 0x2739e0); callers 0x368e40 and 0x369540	apache-proto-check-g33	2026-12-17		
0x369430	new	options: registers an option, map[name] = {address, flags} (0x200 unless 0x100); caller process_arguments	apache-proto-check-g33	2026-12-17		
0x3694b0	new	options: map iterator increment (__red_black_tree increment); caller 0x368e40	apache-proto-check-g33	2026-12-17		
0x369510	new	options: constructor of the option map (0x369bc0); caller process_arguments	apache-proto-check-g33	2026-12-17		
0x369540	new	options: loads the "RELEASE" options from an rdr (zrdr_read, 0x368e40, 0x3691f0, zrdr_free); caller CIOPManager::RebootIOP	apache-proto-check-g33	2026-12-17		
0x369630	new	options: stores four values in gp statics; caller process_arguments	apache-proto-check-g33	2026-12-17		
0x369650	new	options: map<string, option>::operator[] (find, string constructor, insert 0x369be0); caller 0x369430	apache-proto-check-g33	2026-12-17		
0x369770	new	options: frees a tree node; caller 0x3698b0	apache-proto-check-g33	2026-12-17		
0x3697f0	new	options: map find by name; callers 0x368e40 and 0x3691f0	apache-proto-check-g33	2026-12-17		
0x3698b0	new	options: destructor of the option map (tree teardown through 0x369b40, 0x369b50, 0x369b60, 0x369bb0, 0x369770); caller 0x4b0e60, called by main	apache-proto-check-g33	2026-12-17		
0x369b40	new	options: tree node delete; caller 0x3698b0	apache-proto-check-g33	2026-12-17		
0x369b50	new	options: tree header accessor (returns a0+4); caller 0x3698b0	apache-proto-check-g33	2026-12-17		
0x369b60	new	options: tree node teardown step (delete); caller 0x3698b0	apache-proto-check-g33	2026-12-17		
0x369bb0	new	options: identity accessor (returns a0); caller 0x3698b0	apache-proto-check-g33	2026-12-17		
0x369bc0	new	options: tree header constructor (empty links, comparator byte); caller 0x369510	apache-proto-check-g33	2026-12-17		
0x369be0	new	options: tree insert (new node, string reserve and copy, balance_insert, "Memory allocation failure"); caller 0x369650	apache-proto-check-g33	2026-12-17		
0x369d80	new	localization: looks up a string by message id (strcmp, binary search 0x36ae60); caller 0x36a380	apache-proto-check-g33	2026-12-17		
0x369f70	new	localization: looks up a string by its text (strcmp, binary search 0x36b010); callers C2DString::SetString, 0x363580, 0x36a340	apache-proto-check-g33	2026-12-17		
0x36a110	new	localization: reloads the language's tables ("%sLOC.rdr", "%sLOC.zar", "RUN\LOCALE\%s", "DATA\COMMON\ZRDR\LOCRDR\%s\%sLOC.rdr"; AddArchive, CZAR::ReOpen, zrdr_read, 0x36a850, RemoveArchive); caller 0x36b110	apache-proto-check-g33	2026-12-17		
0x36a340	new	localization: localized form of a string, or "(UNLOCALIZED)"; callers the C2DString code 0x361e40, 0x361e60, SetString, 0x363580, 0x364070	apache-proto-check-g33	2026-12-17		
0x36a380	new	localization: localized string by message id (0x369d80); callers the C2DString code 0x361e20, 0x361e60, SetString, 0x363580	apache-proto-check-g33	2026-12-17		
0x36a3c0	new	localization: unloads a named table set (strcmp, vector erase, __destroy_arr, CSTable destructor); callers UpdateMissionArchive, the UnInit of CExitState, CMenuState and CMPExitState, CLoadState::Init, ~CHUD	apache-proto-check-g33	2026-12-17		
0x36a500	new	localization: table entry destructor (delete); callers 0x36a3c0 and 0x36a570	apache-proto-check-g33	2026-12-17		
0x36a570	new	localization: loads a named table set (the LOC paths, new CSTable, __construct_array, 0x36a850, vector insert); callers CMission::Open and Init, UpdateMissionArchive, the Init of CExitState, CMenuState and CMPExitState, CLoadState::Init, the CHUD constructor	apache-proto-check-g33	2026-12-17		
0x36a830	new	localization: 12-byte entry constructor (zeroes three words) for __construct_array; caller 0x36a570	apache-proto-check-g33	2026-12-17		
0x36a850	new	localization: parses a LOC rdr (MSG_ID, LOCALIZED, SCALE, OFFSET) into CSTable strings and sorted vectors; cites "util_localization.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zUtil/util_localization.cpp	
0x36ad50	new	localization: language from the "SYSTEM" setting or sceScfGetLanguage, matched against STATES, FRANCE, GERMANY, SPAIN, ITALY, JAPAN, KOREA, TEST; callers zanim_menu 0x1f4900 and 0x36b0d0	apache-proto-check-g33	2026-12-17		
0x36ae60	new	localization: binary search by message id (strcmp, strlen); caller 0x369d80	apache-proto-check-g33	2026-12-17		
0x36b010	new	localization: binary search by text; caller 0x369f70	apache-proto-check-g33	2026-12-17		
0x36b0d0	new	localization start-up: language (0x36ad50), then 0x36b110; callers CMission::Open and Init, UpdateMissionArchive, the state Inits, the CHUD constructor, recoGrabMemory	apache-proto-check-g33	2026-12-17		
0x36b110	new	localization: sets the language ("LanguageChoice" CValve Create and MakeCallbacks, reload 0x36a110, 0x361ec0, 0x361e10, CSnd 0x343ba0); callers zanim_menu 0x1f4900 and 0x36b0d0	apache-proto-check-g33	2026-12-17		
0x36b1b0	new	localization: sort of 12-byte entries by a 16-bit key (0x36c140, 0x36c420); caller 0x36a850	apache-proto-check-g33	2026-12-17		
0x36b950	new	localization: vector insert of 12-byte entries ("Memory allocation failure"); caller 0x36a850	apache-proto-check-g33	2026-12-17		
0x36be60	new	localization: vector reserve of 12-byte entries ("Memory allocation failure"); callers 0x36a570 and 0x36a850	apache-proto-check-g33	2026-12-17		
0x36c040	new	localization: clears a vector of 12-byte entries; caller 0x36a110	apache-proto-check-g33	2026-12-17		
0x36c090	new	localization: frees a table set's entries (delete); caller 0x36a3c0	apache-proto-check-g33	2026-12-17		
0x36c140	new	localization sort helper: median of three by the 16-bit key; caller 0x36b1b0	apache-proto-check-g33	2026-12-17		
0x36c420	new	localization sort helper (472 bytes, partition step); caller 0x36b1b0	apache-proto-check-g33	2026-12-17		
0x36c600	new	forwarder to the CRC-32 0x368ca0 (j); callers CSnd::LoadCSnd, CSnd::GetSoundByName, CSndGroup::LoadCSndGroup, zNetDme 0x391eb0, CZNetwork::zNetConnect	apache-proto-check-g33	2026-12-17		
0x36c610	new	state machine: starts its thread (_memalign stack citing "util_statemachine.cpp", CreateThread with the entry 0x36c6c0, StartThread); caller zNetMedius 0x449680	apache-proto-check-g33	2026-12-17	src/gamez/zUtil/util_statemachine.cpp	
0x36c6c0	new	state machine thread entry: dispatch 0x36c780, RotateThreadReadyQueue, ExitDeleteThread; between functions that cite "util_statemachine.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zUtil/util_statemachine.cpp	
0x36c730	new	CSimpleStateMachine virtual (slot +8 of the vtable 0x555528, RTTI "CSimpleStateMachine"): queues an event with deque push_back 0x240860	apache-proto-check-g33	2026-12-17	src/gamez/zUtil/util_statemachine.cpp	
0x36c780	new	state machine: dispatches the queued events through member-function pointers (__ptmf_scall), then pops them (0x36d8a0); callers 0x36c6c0 and 0x36c890	apache-proto-check-g33	2026-12-17	src/gamez/zUtil/util_statemachine.cpp	
0x36c870	new	state machine: returns the byte +0x2c, or 0 when +4 is null; caller zNetMedius 0x449680	apache-proto-check-g33	2026-12-17	src/gamez/zUtil/util_statemachine.cpp	
0x36c890	new	state machine: yields (RotateThreadReadyQueue), then dispatches (0x36c780); caller zNetMedius 0x449680	apache-proto-check-g33	2026-12-17	src/gamez/zUtil/util_statemachine.cpp	
0x36c910	new	empty virtual (jr ra) in the vtables at 0x50b6c0 and 0x50d560 (words 0x50b6d0, 0x50b6e0, 0x50d570), beside 0x36c8d0; between functions that cite "util_statemachine.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zUtil/util_statemachine.cpp	
0x36c920	new	state machine shutdown and destructor (vtable 0x555528, push_back 0x240860, RotateThreadReadyQueue, pooled free 0x4fe630 citing "util_statemachine.cpp", 0x36dac0, delete); caller zNetMedius 0x449680	apache-proto-check-g33	2026-12-17	src/gamez/zUtil/util_statemachine.cpp	
0x36ca30	new	CSimpleStateMachine constructor (vtable 0x555528, 0x50b6d8; 0x36d070, 0x36cab0, 0x36dac0); caller zNetMedius 0x449680	apache-proto-check-g33	2026-12-17		
0x36cab0	new	state machine: builds its event deque (0x36cb30, 0x36cbe0, 0x36cc40, 0x36cca0, 0x36d060, 0x242470); caller 0x36ca30	apache-proto-check-g33	2026-12-17		
0x36cb30	new	event deque: construction step through 0x36d370; caller 0x36cab0	apache-proto-check-g33	2026-12-17		
0x36cbe0	new	event deque: iterator from an index (0x36d950); caller 0x36cab0	apache-proto-check-g33	2026-12-17		
0x36cc40	new	event deque: iterator from an index (0x36d950); caller 0x36cab0	apache-proto-check-g33	2026-12-17		
0x36cca0	new	event deque: copy step (0x36d030, 0x36d050, 0x36cd80, 0x36cd10); caller 0x36cab0	apache-proto-check-g33	2026-12-17		
0x36cd10	new	event deque: frees a temporary (delete); caller 0x36cca0	apache-proto-check-g33	2026-12-17		
0x36cd80	new	event deque: step through 0x36d020 and 0x36cdc0; caller 0x36cca0	apache-proto-check-g33	2026-12-17		
0x36cdc0	new	cdeque<const void*> copy step (0x2411e0, 0x278e30, 0x242470, 0x36ce40, 0x36cf10, 0x36cfb0); caller 0x36cd80	apache-proto-check-g33	2026-12-17		
0x36ce40	new	cdeque construction step through 0x36d0f0; caller 0x36cdc0	apache-proto-check-g33	2026-12-17		
0x36cf10	new	cdeque end() iterator (four words); caller 0x36cdc0	apache-proto-check-g33	2026-12-17		
0x36cfb0	new	cdeque begin() iterator (four words); caller 0x36cdc0	apache-proto-check-g33	2026-12-17		
0x36d020	new	identity accessor (returns a0); caller 0x36cd80	apache-proto-check-g33	2026-12-17		
0x36d030	new	zeroes four words (iterator constructor); caller 0x36cca0	apache-proto-check-g33	2026-12-17		
0x36d050	new	identity accessor (returns a0); caller 0x36cca0	apache-proto-check-g33	2026-12-17		
0x36d060	new	identity accessor (returns a0); caller 0x36cab0	apache-proto-check-g33	2026-12-17		
0x36d070	new	constructor chain to 0x36d0a0; caller 0x36ca30	apache-proto-check-g33	2026-12-17		
0x36d0a0	new	constructor step to 0x36d0d0; caller 0x36d070	apache-proto-check-g33	2026-12-17		
0x36d0d0	new	zeroes four words; caller 0x36d0a0	apache-proto-check-g33	2026-12-17		
0x36d0f0	new	cdeque<const void*> construction from a range ("cdeque::construction length error", max_size, new); caller 0x36ce40	apache-proto-check-g33	2026-12-17		
0x36d370	new	deque construction from a range for 12-byte elements (member-function pointers, 42 per 504-byte block): "deque::construction length error", cdeque reserve, resize and push_back, the iterator helpers 0x36d760..0x36d890, 0x36dc90; caller 0x36cb30	apache-proto-check-g33	2026-12-17		
0x36d760	new	copies a six-word deque iterator; caller 0x36d370	apache-proto-check-g33	2026-12-17		
0x36d7a0	new	deque iterator inequality (+0x10); caller 0x36d370	apache-proto-check-g33	2026-12-17		
0x36d7c0	new	deque iterator increment (12-byte elements, 504-byte blocks); caller 0x36d370	apache-proto-check-g33	2026-12-17		
0x36d820	new	deque iterator step (88 bytes, the shape of 0x36d7c0); caller 0x36d370	apache-proto-check-g33	2026-12-17		
0x36d880	new	returns the word +0x10 (iterator current); caller 0x36d370	apache-proto-check-g33	2026-12-17		
0x36d890	new	returns the word +0x10 (iterator current); caller 0x36d370	apache-proto-check-g33	2026-12-17		
0x36d8a0	new	event deque: pops the front event (0x36dc00, delete, cdeque pop_front); caller the dispatcher 0x36c780	apache-proto-check-g33	2026-12-17		
0x36d950	new	event deque: iterator from an index (divides by 42 elements per block, magic 0x86186187); callers 0x36cbe0 and 0x36cc40	apache-proto-check-g33	2026-12-17		
0x36dac0	new	event deque: frees its blocks (delete); callers 0x36c920 and 0x36ca30	apache-proto-check-g33	2026-12-17		
0x36dc00	new	event deque: frees the front block (delete, cdeque pop_front); caller 0x36d8a0	apache-proto-check-g33	2026-12-17		
0x36dc90	new	event deque: iterator arithmetic (magic 0x86186187); caller 0x36d370	apache-proto-check-g33	2026-12-17		
0x36fcd0	new	averages the float samples at 0x5c8170 that the capture thread 0x36feb0 writes; caller 0x2812f0	apache-proto-check-g33	2026-12-17		
0x36feb0	new	capture thread body: SleepThread, DIntr, the zsys_spr.cpp helpers 0x350860 and 0x3507f0, 0x18f088 and 0x18f048, VIF1 and GS CSR registers, store image 0x370540, 0x3709b0, cosf, EIntr; writes the samples 0x5c8170; started by 0x3704e0	apache-proto-check-g33	2026-12-17		
0x3704e0	new	starts the capture thread (CreateThread with the entry 0x36feb0 and the stack 0x5c81b0, StartThread); caller zVid_Init	apache-proto-check-g33	2026-12-17		
0x370540	new	a game copy of libgraph's sceGsExecStoreImage with its own copies of the three error strings ("sceGsExecStoreImage: DMA Ch.1 does not terminate" ...); caller 0x36feb0	apache-proto-check-g33	2026-12-17		
0x3709b0	new	GS transfer size by pixel storage mode (switch on the PSM byte +0x23: 19, 20, 27, 36, 44, 50, 58 ...); caller 0x36feb0	apache-proto-check-g33	2026-12-17		
0x3915d0	new	stops the network thread (clears its thread word 0x559b00 and waits while it is set) and frees its stack 0x559afc (pooled free 0x4fe630 citing "zNetDme.cpp", line 1559); callers UIInitNetwork, CZOnlineLobby::RecoverFromNetError and Bailout	apache-proto-check-g33	2026-12-17	src/gamez/zNetwork/zNetDme.cpp	
0x391630	new	tests the network thread word 0x559b00; callers UIInitNetwork, RecoverFromNetError, Bailout; between functions that cite "zNetDme.cpp"	apache-proto-check-g33	2026-12-17	src/gamez/zNetwork/zNetDme.cpp	
0x391640	new	starts the network thread (_memalign of a 0x19004-byte stack citing "zNetDme.cpp", line 1514; CreateThread with the entry 0x3916f0, StartThread); caller UIInitNetwork	apache-proto-check-g33	2026-12-17	src/gamez/zNetwork/zNetDme.cpp	
0x3916f0	new	network thread entry: 0x392f10, zNetLoadIRX, 0x43f5c0, CZOnlineLobby::Tick, ExitDeleteThread; between 0x391640 and zNetRemoteObjectUpdateCallback 0x391ae0	apache-proto-check-g33	2026-12-17	src/gamez/zNetwork/zNetDme.cpp	
0x391750	new	DME message callback: calls the handler at 0x5d9e88, returns 400; registered by 0x391890	apache-proto-check-g33	2026-12-17	src/gamez/zNetwork/zNetDme.cpp	
0x391780	new	DME message callback (0x4662f0, 0x4518a0, 0x464840); registered by 0x391890	apache-proto-check-g33	2026-12-17	src/gamez/zNetwork/zNetDme.cpp	
0x391820	new	copies a message (memcpy) and sends it through 0x464840; caller 0x452480	apache-proto-check-g33	2026-12-17	src/gamez/zNetwork/zNetDme.cpp	
0x391890	new	registers two DME application messages with the callbacks 0x391780 and 0x391750 (0x4642a0, 0x464328 per field, 0x464798, once for each message); caller 0x452510 (the Medius lobby set-up called from zanim_menu 0x1f2360)	apache-proto-check-g33	2026-12-17	src/gamez/zNetwork/zNetDme.cpp	
0x391a80	new	client index through 0x4660e8 (with this->+0xf4): the halfword +4, or -1; caller fts_net_seal 0x234890	apache-proto-check-g33	2026-12-17	src/gamez/zNetwork/zNetDme.cpp	
0x391ac0	new	forwarder to 0x466800 with this->+0xf4; caller UICheckJoinMP	apache-proto-check-g33	2026-12-17	src/gamez/zNetwork/zNetDme.cpp	
0x391ad0	new	forwarder to 0x466aa0; caller ftsNetworkPlayerInit	apache-proto-check-g33	2026-12-17	src/gamez/zNetwork/zNetDme.cpp	
0x395670	new	voice codec allocation callback (j calloc), loaded by the codec create 0x395530 beside the free callback 0x395660	apache-proto-check-g33	2026-12-17		
```
