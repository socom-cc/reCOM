# Stage 2: the game modules zGame, zIntersect, zBone, zInput, zMath and zSave (2026-12-15)

Lists `gamez/zGame`, `gamez/zIntersect`, `gamez/zBone`, `gamez/zInput`, `gamez/zMath` and
`gamez/zSave`, each unsplit (list a), made with `python tools/release/compare.py --lane apache-proto
--lists <module>` at HEAD 7e9b521c. The pairing is the lane's map (`compare.py --lane apache-proto`,
see `comparison-start.md`). Checked by `apache-proto-check-g29`, who did not write the tool. Rows as
the map has them (every row whose SOCOM 2 address lies in a list's owner ranges, or that a list
holds):

| module | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| zGame | 6 | 23 (17 `below-line`) | 4 | 16 | 23 | 61 uncertain (2 unplaced new rows placed in the list), 15 sampled of 22 |
| zIntersect | 7 | 46 (29 `below-line`) | 2 | 12 | 9 | 54 uncertain (2 exact rows with moved callers), 15 sampled |
| zBone | 0 | 1 (1 `below-line`) | 6 | 20 | 4 | 30 uncertain, 1 sampled |
| zInput | 12 | 33 (15 `below-line`) | 1 | 4 | 3 | 23 uncertain, 15 sampled |
| zMath | 19 | 35 (16 `below-line`) | 0 | 5 | 2 | 22 uncertain, 15 sampled |
| zSave | 4 | 4 (1 `below-line`) | 1 | 2 | 7 | 11 uncertain, 4 sampled |

zBone's sixth unsure row (0x206060) and zMath's fifth new row (0x2541e0) belong to other lists.

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g29/`
(copied from check-g26):

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- call lists were compared through the map, call place by call place;
- vtables were read slot by slot, with RTTI names;
- the static initialisers' registered (object, destructor) pairs were traced;
- equal-byte bodies were searched on both sides for every small function.

Ghidra was not needed. Every committed pair of the six modules was cross-checked (204 pairs), not
only the sample.

## What changed between SOCOM 1 and SOCOM 2

- **The library under zGame.** The deque code was rebuilt on a newer MSL. One out-of-line
  `deque<const void*>` destructor (0x2425f0) replaces `tear_down` plus the map's `cdeque`
  destructor; `grow_buf_back`, `do_assign`, the iterator helpers and `operator[]` are gone or
  inline; the constructors and growth code come in two or three small layers. The `cdeque` code
  itself (resize, push_back, reserve, max_size, erase, insert) now sits before `game_main.cpp`,
  after a new unit that names itself `fts_msgEditor.cpp`. One `push_back` (0x242fb0) serves the
  `deque<const void*>` and the `deque<unsigned>` callers.
- **zGame itself.** `CGame::Tick` starts the net thread through a new function (0x241ed0) that
  cites `game_main.cpp`; `CGame::Pop`, `Push` and `Switch` now call `Acquire` (SOCOM 1 inlined it)
  and `PopTo` calls `Pop`.
- **zIntersect.** `CDI` lost its first 0x10 bytes (the count moved from +0x14 to +4). The material
  map was rebuilt on the newer `std::string`: no reference count, so `addRef`, `begin`, `size` and
  the `CharArray` destructor are gone and the key compare is one helper (0x252430). Two name setters
  of `SetDefaultMaterial` are now out of line (0x252000, settled, and 0x252070).
- **zBone.** There are two script archives now, a global one (0x563270) and a mission one
  (0x563380, loaded from `motion_s.zar` by 0x205800), each with three new vectors. `zBoneOpen`
  inlines `zBoneInit`, `zBoneLoadAll` and `zBoneClose`; `CScriptArchive::Fetch` and the `CZSIScript`
  loader are gone; the motion rdr is read lazily (0x205520).
- **zInput.** The pad library is libpad2 (`scePad2CreateSocket` where SOCOM 1 opened a port);
  `CPad`'s fields moved (the double-click array from +0x84 to +0x74); the reboot handler no longer
  recreates the pads; a USB keyboard query and close (0x24f360, 0x24f500) were added;
  `CRemoteCtrl::GetRemoteAiState` is virtual now (slot +0xa4).
- **zMath.** The same code in the same order, recompiled; four new helpers (a `CFRect` from two
  points, an identity-matrix test, a VU0 batch transform and a VU0 scale-add); `CQuat::Ln` and
  `Div` went with their only caller.
- **zSave.** Only registration and `SaveRdr` are left: `Load`, `Save` and their list helpers are
  gone (SOCOM 2's memory-card load and save entry points are 8-byte stubs), and the module-name
  search is split out of `RegisterModule`.

## The 0.70 line

The deviating pairs of the six lists, every one checked (callers, calls, vtable slots,
registrations, equal-byte searches):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 23 (zGame 8, zIntersect 10, zBone 1, zInput 3, zMath 1) | 21 | 2 (0x2521a0 at 0.278, 0x252330 at 0.209: `find` and `find_or_insert` swapped) |
| 0.30 to 0.50 | 23 (zIntersect 11, zInput 5, zMath 6, zSave 1) | 23 | 0 |
| 0.50 to 0.70 | 33 (zGame 9, zIntersect 8, zInput 7, zMath 9) | 33 | 0 |
| 0.70 and above, sampled | 30 (zGame 4, zIntersect 5, zInput 10, zMath 8, zSave 3) | 30 | 0 |
| 0.70 and above, all (cross-check) | 59 | 59 | 0 |

Low similarity measured the newer compiler and library, not identity: `swap<CGameStateChangeCmd>` is
right at 0.103 and `SetCDIBBox` at 0.128. The two wrong deviating pairs are two map template
functions of equal use, paired the wrong way round by size (0x2521a0 and `find` are both 288 bytes).

The tool's errors gather outside the deviating class:

- `unsure`: 13 listed rows, 4 wrong (0x2425f0 in zGame, three in zBone);
- `new` and `removed`: 20 rows are halves of 12 missed pairs (zGame 7, zBone 2, zInput 2, zSave 1),
  mostly `cdeque` template code and functions whose bodies were reshaped;
- `exact`: one equal-byte accessor of another class (0x4138e0).

## zGame

- **Confirmed** (by callers, calls, vtable and registration): reserve, max_size,
  `NetTickThreadEntry`, `CGame::Tick`, `~CGame`, `CGame::CGame`, the `cdeque` destructor 0x2424d0,
  `pop_front`, `PopTo`, `Pop`, `Push`, `Switch`, the `CGameStateChangeCmd` pool code (`DestroyPool`'s
  callees, `CreatePool`, `Acquire`, `resize`, `erase`, `insert`), `~CPool` and the two static
  initialisers. `Acquire`'s caller-mismatch is real: SOCOM 1 inlined it into `Pop`, `Push` and
  `Switch` and called it from `PopTo`; SOCOM 2 does the reverse.
- **Wrong pair: 0x2425f0 / 0x20f1b0.** 0x2425f0 frees every block of the ring, then the map buffer,
  then `this`: it is the whole `deque<const void*>` destructor, at the places of both `tear_down`
  (0x20f370) and `~cdeque<const void*const*>` (0x20f1b0) in `~CGame`, `~CRdrEditor` and
  `CRdrEditor`. It is new; both SOCOM 1 functions are inlined into it.
- **Missed pairs (7).** The `cdeque` code before `game_main.cpp`: resize 0x240b50 (insert, then
  erase), push_back 0x240da0, erase 0x241240 and insert 0x241670 (both only called by resize);
  `deque(const allocator&)` 0x242440 at its place in `CGame`'s constructor; the `cdeque` `pop_front`
  0x242730; `__vector_deleter::clear` 0x242bf0 at `DestroyPool`'s clear place.
- **New.** The net-thread starter 0x241ed0 (cites `game_main.cpp`, so `game_main.cpp` starts there);
  the growth helpers 0x2410a0, 0x2411b0, 0x2411c0, 0x2411e0; the constructor layers 0x242470,
  0x242480, 0x2424b0; the deque reset 0x242760; the vector helpers 0x242f30 and 0x242f40.
- **Removed.** `grow_buf_back`, `do_assign` and the iterator helpers (==, ++, *, -, +=, two
  constructors), `tear_down` and `operator[]` of `cdeque`, `~CGameStateChangeCmd` and two
  `compressed_pair` helpers of `insert`.
- **0x444a30 / 0x2110d0** (exact, `cdeque::swap`): the only copy on each side, so the pair is right,
  but SOCOM 2 emits it in `zNetMedius.cpp` beside its only caller 0x444020 (the lobby chat deque's
  push_back), not in `game_state.cpp`.

## zIntersect

- **Confirmed:** the `IntersectStruct` and `CDI` code (vtable slots of `CDIBBox` and `CDIPoly`,
  the 63 and 64 call places of `DiIntersect`'s constructor and destructor), the `CMaterialExArray`
  members, and the map template code (`insert_node_at`, `destroy`, `~pair`, the rotations,
  `~map` by its three registrations, `first` and `second` by their call places).
  - `CDI::Release` 0x24f9f0 (0.400, imm-only) has its count at +4 instead of +0x14, matching
    `CDI::CDI`'s 0x10 shift; `~CNode` reaches it through the new 0x2593b0.
  - `LoadTipAndTail` 0x2507d0 (weak, 0.149): its two call places in `CGrid` agree.
  - `rotate_right` and `rotate_left` (0.543 each) are not swapped: 0x252b40 starts from the +0
    child like SOCOM 1's `rotate_right`.
- **Wrong pairs: the map `find` and `find_or_insert` are swapped.**
  - 0x2521a0 takes (map, key), compares through 0x252430 and inserts a node through
    `insert_node_at` 0x252490 when the key is missing: `find_or_insert` 0x222ee0. Its callers
    include `CreateDefaultMaterials` and `AnimSet::Load()`, which call `find_or_insert` in SOCOM 1.
  - 0x252330 takes (result, map, key), only compares and returns an iterator: `find` 0x2231f0. Its
    callers include `ResolveMaterialIndex`, `ResolveDecalMaterialIndex` and `FindAnimType`, which
    call `find` in SOCOM 1.
  - `BodyId`'s call places seem to say the opposite, but `BodyId` itself changed: SOCOM 1 calls
    `find_or_insert`, `find`, `find_or_insert`; SOCOM 2 calls `find`, then `find_or_insert` (by the
    argument registers).
- **CPnt3D(float, float, float) 0x221c50 and CPnt4D(float x4) 0x3334f0** (exact, caller-mismatch):
  equal bytes and the only copy on each side, so the pairs are right. SOCOM 2's `SetCDIBBox`
  inlines them; the out-of-line copies sit in `fts_mission.cpp` (between `aiMapPlaceItem` and
  `CLadderList::GetClosestLadder`) and `seal_ailines.cpp` (before `ai::LineTo`, its caller).
- **New.** An `IntersectStruct` flag accessor 0x24f760 (bit 3 of the `CDI` flag byte; callers
  `CAppCamera`); vector accessors and helpers of the material array (0x2513d0, 0x2513e0, 0x251eb0,
  0x251ef0, 0x251f00); the second name setter 0x252070 (cites `int_material.cpp`); the string
  less-than 0x252430; the tree node helpers 0x2528b0 and 0x2528d0. 0x2506f0 and 0x252000 were
  settled before.
- **Removed.** `PNT4D::operator=`, the tree's `end`, `tail` and iterator constructor (inline), and
  the old string's `begin`, `size`, `CharArray` destructor, `addRef` and allocator constructor.
- **CBBox8::Build 0x250290 / 0x1f8190** (0.510, not listed): right (same operations, the call place
  in `BuildNodeLocalLightList` agrees), but SOCOM 2 emits it inside `int_bbox.cpp`, after
  `SetCDIBBox`, its first caller; SOCOM 1 had it in `zrndr_pipe.cpp`.

## zBone

- **Confirmed:** `zBoneOpen` 0x2059b0 (0.289), `~CScriptArchive` 0x2055b0 and
  `__sinit_bone_init.cpp` 0x54a540 (by the registration of `~CScriptArchive` for the archive).
- **Wrong pairs (3 of 5 unsure).**
  - 0x205570 is `CScriptArchive::LoadAll` 0x1de9d0 (FetchAll on this+12 with a callback, count at
    +0xd0), not `zBoneLoadAll`, which `zBoneOpen` inlines.
  - 0x205520 reads the motion rdr into +0xd4 on first use; it is not `Fetch` (gone with
    `CZSIScript::Load`; no `null_anim` string is left).
  - 0x206080 returns the current archive or the global one; `zBoneInit` is inlined into `zBoneOpen`.
- **Missed pair:** 0x205bb0 is `zBoneUnloadAll` 0x1decf0 (cites `bone_init.cpp`, deletes each script
  through vtable +8, called at the same place in `~CScriptArchive`; now takes the archive).
- **New:** the archive initialiser 0x205720, the two field getters 0x205770 and 0x205780 (SOCOM 1's
  gp globals -0x7218 and -0x721c, read directly by `CCinematicState`), the mission loader 0x205800,
  twelve vector helpers (three vectors, each with destructor, swap, clear and constructor), the
  archive getters and setter 0x206050, 0x206070, 0x206080.

## zInput

- **Confirmed:** all 16 listed pairs and the 10 sampled ones, by call places, calls and the
  `CRemoteCtrl` vtable (0x5545d0; SOCOM 1 0x489db0): `PostMortemPreTick` at +0x14, `PreTick` at +0xc.
  `CPad::Tick` (unsure, 0.281) has 31 of 31 paired calls in common. `GetRemoteAiState` 0x31b940
  (0.718) is the same body, now virtual at +0xa4.
- **Wrong exact pair: 0x4138e0 / 0x21f4e0 `CPad::IsOpen`.** 0x4138e0 has equal bytes but is called
  only by the new 0x413160, in a run of new accessors (0x4138c0..0x413a70). The real `IsOpen` is
  0x24f1a0 (socket at +0xd8 >= 0, at `IsOpen`'s place in `CreatePad`).
- **Missed pair:** 0x24f1b0 is `CPad::CPad(int, int)` 0x21f4f0 (caller `CreatePad`;
  `scePad2CreateSocket` at `scePadPortOpen`'s place, `ReadControlFile`, `Flush`, the same float
  constants).
- **New:** the USB keyboard query 0x24f360 (caller `TickSkb`) and the `sceUsbKbEnd` jump 0x24f500
  (callers `Uninit` and `IOPRebootHandler`).
- **Removed:** `GetSingleClick` (no body with its -1.0 compare is left) and
  `GetRemoteAiFollowMaster` (the two `AllowCommand` callers call new functions at its place).

## zMath

- **Confirmed:** all 16 listed pairs and the 15 sampled ones. The order of the code is the same on
  both sides, and the call places agree.
- **New:** 0x253110 (a `CFRect` from two points, caller `CGrid::AddClutter`), 0x254fb0 (identity
  test before `Multiply` in the grid and `CPipe` code), 0x255040 (VU0 batch transform, 16 callers,
  `ai::LineTo` among them), 0x255d40 (VU0 scale-add, at `Add`'s place after `Scale` in two blend
  functions).
- **Removed:** `CQuat::Ln` and `CQuat::Div`, whose only caller `_store_frame_data` is removed.

## zSave

- **Confirmed:** `SaveRdr`, `~CSaveManager` (unsure; `~CMemCard` calls it at both places) and the
  four sampled rows.
- **Missed pair:** 0x420130 is `RegisterModule` 0x3fe670 (its place in the `CSaveModule`
  constructor, the same list insert); the name search is split out into the new 0x41ff00.
- **Removed:** `Load`, `Save`, `RemoveExtension` and the list `sort` and `merge`. SOCOM 2's
  `CMemCard` load and save entry points are 8-byte stubs and no `CSaveModuleList` string is left.
  `__sinit_zsav_manager.cpp` was settled removed before.

## Settled pairs

Every uncertain row of the six lists has its verdict and reason here, except the rows already in
`settled-pairs.tsv` (0x205790, 0x2506f0, 0x252000, `removed 0x488070`) and the conflict below.
"Missed pair" marks a new or removed row that pairs with another row; a split row is written as a
`new` line and a `removed` line.

```
release	prototype	basis	checker	date
0x240b50	0x210a20	cdeque<const void*>::resize: missed pair; calls insert (0x241670) then erase (0x241240) as SOCOM 1; callers the deque push_backs 0x242fb0 and 0x4318b0, whose SOCOM 1 partners call resize	apache-proto-check-g29	2026-12-15
0x240da0	0x211e80	cdeque<const void*>::push_back: missed pair; stores at (start+size) mod capacity or grows through new ("Memory allocation failure"); called by the deque push_back and grow code where SOCOM 1 called it	apache-proto-check-g29	2026-12-15
0x240f40	0x210840	cdeque<const void*>::reserve: "cdeque::reserve length error" on both sides; called by the deque push_backs at SOCOM 1's places; max_size, new, delete in order	apache-proto-check-g29	2026-12-15
0x2411f0	0x212110	cdeque<const void*>::max_size: 0x3fffffff (now through a static local); called by reserve 0x240f40 as by 0x210840	apache-proto-check-g29	2026-12-15
0x241240	0x211120	cdeque<const void*>::erase: missed pair; only caller resize 0x240b50 and no calls, as SOCOM 1	apache-proto-check-g29	2026-12-15
0x241670	0x211450	cdeque<const void*>::insert: missed pair; only caller resize 0x240b50; max_size check ("cdeque max_size error"), new, delete; the iterator += steps are inline	apache-proto-check-g29	2026-12-15
0x241fa0	0x20eca0	NetTickThreadEntry: zSysSleep, CZNetwork::zNetTick, ExitDeleteThread in order; its address is now loaded by the new thread starter 0x241ed0 (SOCOM 1: CGame::Tick)	apache-proto-check-g29	2026-12-15
0x242030	0x20ed20	CGame::Tick: CGame vtable slot; zNetUpdate, CConsole::Tick, pop_front, CGameStateChangeCmd::Release in order; the thread start moved to 0x241ed0	apache-proto-check-g29	2026-12-15
0x242350	0x20f120	~CGame: CGame vtable word; the deque destructor (0x2425f0), then delete	apache-proto-check-g29	2026-12-15
0x2423d0	0x20f220	CGame::CGame: stores the CGame vtable; the deque constructor 0x242440 and memset at SOCOM 1's places	apache-proto-check-g29	2026-12-15
0x242440	0x20f520	deque<const void*>::deque(const allocator&): missed pair; its call place in CGame's constructor; now built from 0x242480 and 0x242470 (CRdrEditor's instance is 0x278ea0, settled new)	apache-proto-check-g29	2026-12-15
0x2424d0	0x20f2b0	cdeque<const void*>::~cdeque: same body (delete the buffer at +0xc, then this if flagged); its callers changed: SOCOM 2 uses it for a temporary in the deque copy helper 0x278b20	apache-proto-check-g29	2026-12-15
0x242540	0x20f080	deque<const void*>::pop_front: CGame::Tick's call place; rewritten on the newer MSL (start +0x10, size +0x14, blocks of 128)	apache-proto-check-g29	2026-12-15
0x242730	0x2101d0	cdeque<const void*>::pop_front: missed pair; the only cdeque pop_front body on each side (size-1, start+1, wrap); its callers moved from the push_backs to the deque pop_fronts	apache-proto-check-g29	2026-12-15
0x2425f0	new	deque<const void*>::~deque, out of line: the tear_down loop (delete each block), then the map buffer and this; at the places of both tear_down 0x20f370 and ~cdeque<PPCv> 0x20f1b0 in ~CGame, ~CRdrEditor and CRdrEditor; the tool's pair with 0x20f1b0 is wrong	apache-proto-check-g29	2026-12-15
removed	0x20f1b0	~cdeque<const void*const*>: inlined into the new deque destructor 0x2425f0	apache-proto-check-g29	2026-12-15
removed	0x20f370	deque<const void*>::tear_down: inlined into the new deque destructor 0x2425f0	apache-proto-check-g29	2026-12-15
0x242810	0x20f550	CGame::PopTo: the call place in CMission::_RecoverFromNetError agrees; now calls Pop twice where SOCOM 1 inlined Acquire and push_back	apache-proto-check-g29	2026-12-15
0x242930	0x20f710	CGame::Pop: 6 of 6 SOCOM 1 callers paired; Acquire, then the deque push_back	apache-proto-check-g29	2026-12-15
0x2429c0	0x20f860	CGame::Push: 6 of 6 SOCOM 1 callers paired; Acquire, then the deque push_back	apache-proto-check-g29	2026-12-15
0x242a50	0x20f9d0	CGame::Switch: 11 of 11 SOCOM 1 callers paired; Acquire, then the deque push_back	apache-proto-check-g29	2026-12-15
0x242b50	0x20ff80	__vector_deleter<CGameStateChangeCmd>::~__vector_deleter: DestroyPool's call place; its base part is now out of line (0x242f40)	apache-proto-check-g29	2026-12-15
0x242bb0	0x20fba0	swap<CGameStateChangeCmd>: DestroyPool's call place; swap<unsigned> inlined	apache-proto-check-g29	2026-12-15
0x242bf0	0x20ff30	__vector_deleter<CGameStateChangeCmd>::clear: missed pair; DestroyPool's clear place (constructor, clear, swap, destructor); now a jump to 0x242f30 (size = 0)	apache-proto-check-g29	2026-12-15
0x242c20	0x20fc20	CGameStateChangeCmd::CreatePool: caller StartEngine; calls resize	apache-proto-check-g29	2026-12-15
0x242d40	0x20fd10	CGameStateChangeCmd::Acquire: callers Pop, Push, Switch (SOCOM 1 inlined it there and called it from PopTo); body 0.745	apache-proto-check-g29	2026-12-15
0x242e60	0x20fe70	__vector_imp<CGameStateChangeCmd>::resize: caller CreatePool; insert and erase in order	apache-proto-check-g29	2026-12-15
0x243240	0x210210	__vector_imp<CGameStateChangeCmd>::erase: only caller resize on both sides	apache-proto-check-g29	2026-12-15
0x243420	0x210320	__vector_imp<CGameStateChangeCmd>::insert: only caller resize; the compressed_pair helpers and ~CGameStateChangeCmd are inline	apache-proto-check-g29	2026-12-15
0x2438f0	0x212130	CPool::~CPool: registered by __sinit_game_state.cpp for the pool object; the vector_deleter destructor is inline	apache-proto-check-g29	2026-12-15
0x54b2b0	0x482640	__sinit_game_state.cpp: registers ~CPool for the pool (its constructor call is now inline)	apache-proto-check-g29	2026-12-15
0x243970	0x2121a0	CGame::StopEngine: sampled; caller COurGame::StopEngine; 21 of 22 calls paired and in order, DestroyPool among them	apache-proto-check-g29	2026-12-15
0x243a50	0x212280	CGame::StartEngine: sampled; caller COurGame::StartEngine; calls in order, CreatePool last	apache-proto-check-g29	2026-12-15
0x54b2f0	0x482680	__sinit_game_engine.cpp: sampled; the same three registrations (CSTable(?, 400), __nInit, __wInit)	apache-proto-check-g29	2026-12-15
0x2410a0	new	cdeque growth size (double, capped by max_size; "cdeque max_size error"); callers the cdeque push_back 0x240da0 and 0x444a80	apache-proto-check-g29	2026-12-15
0x2411b0	new	returns 0x3fffffff (allocator max_size); caller 0x2410a0	apache-proto-check-g29	2026-12-15
0x2411c0	new	larger of two unsigned by reference (std::max); caller 0x2410a0	apache-proto-check-g29	2026-12-15
0x2411e0	new	returns its argument; shared by four deque helpers (0x2410a0, 0x278bd0, 0x36cdc0, 0x430d90)	apache-proto-check-g29	2026-12-15
0x241ed0	new	net-thread starter citing "game_main.cpp" (memalign, CreateThread, StartThread with entry 0x241fa0); split out of CGame::Tick; first function of game_main.cpp	apache-proto-check-g29	2026-12-15
0x242470	new	returns its argument: the allocator step of the deque constructors (CGame, CRdrEditor, vis, lobby)	apache-proto-check-g29	2026-12-15
0x242480	new	deque base constructor: cdeque constructor 0x2424b0, then +0x10 and +0x14 zeroed; caller 0x242440	apache-proto-check-g29	2026-12-15
0x2424b0	new	cdeque<const void*> constructor (zeroes four words), game_main.cpp's copy of 0x4310a0; caller 0x242480	apache-proto-check-g29	2026-12-15
0x242760	new	deque reset when the last element goes: frees blocks down to two, start 64 or 0; callers pop_front 0x242540 and deque<unsigned>::pop_back 0x279760	apache-proto-check-g29	2026-12-15
0x242f30	new	stores 0 at +4 (vector clear); reached through 0x242bf0	apache-proto-check-g29	2026-12-15
0x242f40	new	__vector_imp<CGameStateChangeCmd> destructor part (size 0, delete the buffer, delete this if flagged); caller 0x242b50	apache-proto-check-g29	2026-12-15
removed	0x210bd0	deque<const void*>::grow_buf_back: inlined into the deque push_back 0x242fb0, which calls reserve, resize, new and the cdeque push_back itself	apache-proto-check-g29	2026-12-15
removed	0x210e40	cdeque do_assign: only caller grow_buf_back is gone; the newer deque has no do_assign	apache-proto-check-g29	2026-12-15
removed	0x211050	cdeque iterator ==: callers are the three do_assign instances, all gone	apache-proto-check-g29	2026-12-15
removed	0x211070	cdeque iterator ++: callers are the do_assign instances, all gone	apache-proto-check-g29	2026-12-15
removed	0x2110b0	cdeque iterator *: callers are the do_assign instances, all gone	apache-proto-check-g29	2026-12-15
removed	0x2110c0	cdeque iterator -: callers are the do_assign instances, all gone	apache-proto-check-g29	2026-12-15
removed	0x211e30	cdeque iterator +=: callers insert and two deque destroy functions; 0x241670 makes no such call	apache-proto-check-g29	2026-12-15
removed	0x20f310	cdeque<const void*>::tear_down: inlined into the cdeque and deque destructors (0x2424d0, 0x2425f0)	apache-proto-check-g29	2026-12-15
removed	0x20f340	cdeque<const void*>::operator[]: no copy in SOCOM 2; none of its 15 call places calls a function there	apache-proto-check-g29	2026-12-15
removed	0x20f4e0	cdeque iterator copy constructor: callers are tear_down, grow_buf_back, make_iterator and destroy of three deques, all inlined or gone	apache-proto-check-g29	2026-12-15
removed	0x20f500	cdeque iterator constructor: same callers as 0x20f4e0, all inlined or gone	apache-proto-check-g29	2026-12-15
removed	0x20fe20	~CGameStateChangeCmd: only caller insert 0x210320; 0x243420 calls no destructor	apache-proto-check-g29	2026-12-15
removed	0x210810	compressed_pair<allocator<CGameStateChangeCmd>,unsigned>::first: only caller insert; inline in 0x243420	apache-proto-check-g29	2026-12-15
removed	0x210820	compressed_pair<allocator<CGameStateChangeCmd>,unsigned>::swap: only caller insert; inline in 0x243420	apache-proto-check-g29	2026-12-15
0x221c50	0x221070	CPnt3D::CPnt3D(float, float, float): identical bytes, the only copy on each side; SOCOM 2 emits it in fts_mission.cpp (between aiMapPlaceItem and CLadderList::GetClosestLadder), SetCDIBBox inlines it	apache-proto-check-g29	2026-12-15
0x3334f0	0x221050	CPnt4D::CPnt4D(float, float, float, float): identical bytes, the only copy on each side; SOCOM 2 emits it in seal_ailines.cpp before ai::LineTo, its caller	apache-proto-check-g29	2026-12-15
0x24f5c0	0x21f990	IntersectStruct::GetIntersectedEdgePoints: the call places agree; 6 of 6 paired calls common	apache-proto-check-g29	2026-12-15
0x24f6a0	0x21fba0	IntersectStruct::GetIntersectedEdgePointsY: the call place agrees; 6 of 6 paired calls common	apache-proto-check-g29	2026-12-15
0x24f9f0	0x21ff90	CDI::Release: same code, the count moved from +0x14 to +4 with CDI's layout (the constructor shows the same 0x10 shift); called at ~CNode's place through the new 0x2593b0	apache-proto-check-g29	2026-12-15
0x24fae0	0x220080	CDI::CDI: 4 of 4 callers agree (SetCDIBBox, the CDIBBox and CDIPoly constructors, __sinit_fts_main.cpp)	apache-proto-check-g29	2026-12-15
0x24fd60	0x220300	CDIBBox::SetCDIBBox: stores the CDIBBox vtable; 36 paired calls common	apache-proto-check-g29	2026-12-15
0x250360	0x221090	CDIBBox::GetIntersect: the CDIBBox vtable slot	apache-proto-check-g29	2026-12-15
0x2505f0	0x221340	CDI::SetEdgeVecsAndNorm: 6 call places agree; 4 of 4 calls	apache-proto-check-g29	2026-12-15
0x250710	0x221480	CDIPoly::GetIntersect: the CDIPoly vtable slot	apache-proto-check-g29	2026-12-15
0x2507d0	0x2215a0	DiIntersect::LoadTipAndTail: the call places in CGrid::NodeGetIntersect and NodeGetIntersectBatch agree (its third SOCOM 1 caller, NodeGetAltitude, is removed)	apache-proto-check-g29	2026-12-15
0x250870	0x221680	CDI::GetEdgeIntersectsY: the call place agrees; 3 of 3 paired calls common	apache-proto-check-g29	2026-12-15
0x250a90	0x2218c0	CDI::GetEdgeIntersects: the call place agrees; 1 of 1 paired call common	apache-proto-check-g29	2026-12-15
0x250c50	0x221a80	intersect2d: the call place agrees; 6 of 6 paired calls common	apache-proto-check-g29	2026-12-15
0x250ea0	0x221cd0	CDIPoly::GetAltitude: the CDIPoly vtable slot	apache-proto-check-g29	2026-12-15
0x2511f0	0x221fa0	CMaterialExArray::SetDefaultMaterial: the call place agrees; its name code is now out of line (0x252000, 0x252070)	apache-proto-check-g29	2026-12-15
0x2513f0	0x222200	CMaterialExArray::ReadMaterials: the call place agrees; 37 paired calls common	apache-proto-check-g29	2026-12-15
0x2519e0	0x222820	CMaterialExArray::GetWeaponAnimMaterialEx: 2 call places agree	apache-proto-check-g29	2026-12-15
0x251a50	0x2228b0	CMaterialExArray::CreateDefaultMaterials: the call place agrees; 12 paired calls common	apache-proto-check-g29	2026-12-15
0x251cf0	0x222b40	CMaterialExArray::UnInit: the call place agrees; the vector constructor, clear and swap are now local instances (0x251f00, 0x251ef0, 0x251eb0), ~vector and clear as before	apache-proto-check-g29	2026-12-15
0x251e40	0x222c70	vector<CMaterialEx*>::~vector: registered by __sinit_int_material.cpp as before; also called by UnInit now	apache-proto-check-g29	2026-12-15
0x251f20	0x222d00	CMaterialExArray::ResolveDecalMaterialIndex: 2 call places agree; calls the map find 0x252330	apache-proto-check-g29	2026-12-15
0x251f90	0x222d90	CMaterialExArray::ResolveMaterialIndex: 5 call places agree; calls the map find 0x252330	apache-proto-check-g29	2026-12-15
0x2521a0	0x222ee0	map<string,int> find_or_insert: re-pair; takes (map, key) and inserts a node through insert_node_at 0x252490 when the key is missing; callers CreateDefaultMaterials and AnimSet::Load as SOCOM 1's; the tool's pair with find 0x2231f0 is swapped	apache-proto-check-g29	2026-12-15
0x252330	0x2231f0	map<string,int> find: re-pair; takes (result, map, key), compares only and returns an iterator; callers ResolveMaterialIndex, ResolveDecalMaterialIndex and FindAnimType as SOCOM 1's find; the tool's pair with find_or_insert is swapped	apache-proto-check-g29	2026-12-15
0x2522c0	0x223110	pair<const string,int>::~pair: deleting destructor (the string buffer, then this if flagged); caller destroy; the newer string has no reference count	apache-proto-check-g29	2026-12-15
0x252490	0x223350	__tree::insert_node_at: caller find_or_insert (0x2521a0); new node, key copy, balance_insert in order	apache-proto-check-g29	2026-12-15
0x252630	0x2235c0	__tree::destroy: callers clear and ~map agree	apache-proto-check-g29	2026-12-15
0x2528c0	0x2237e0	compressed_pair::first (tree allocator): destroy's call place; returns this+4 now	apache-proto-check-g29	2026-12-15
0x252b40	0x223a20	__red_black_tree::rotate_right: caller balance_insert; the same left-child (+0) steps	apache-proto-check-g29	2026-12-15
0x252bd0	0x223ab0	__red_black_tree::rotate_left: caller balance_insert; the same right-child (+4) steps	apache-proto-check-g29	2026-12-15
0x252c80	0x223b60	map<string,int>::~map: registered by the same three static initialisers (int_material, seal_cfg, anim)	apache-proto-check-g29	2026-12-15
0x252d00	0x223c30	compressed_pair::second (tree): ~map's first call place	apache-proto-check-g29	2026-12-15
0x24f820	0x21fdc0	CDI::Read: sampled; vtable words agree	apache-proto-check-g29	2026-12-15
0x24fa10	0x21ffb0	CDI::Allocate: sampled; vtable words agree	apache-proto-check-g29	2026-12-15
0x24fc40	0x220190	DiIntersect::~DiIntersect: sampled; 64 call places agree	apache-proto-check-g29	2026-12-15
0x24fcb0	0x220200	DiIntersect::DiIntersect(int): sampled; 63 call places agree	apache-proto-check-g29	2026-12-15
0x2510f0	0x221ea0	CDIBBox::CDIBBox: sampled; the call place and its one call agree	apache-proto-check-g29	2026-12-15
0x24f760	new	IntersectStruct accessor: bit 3 of the flag byte +0xb of the CDI at +0xc (0 when none); callers CAppCamera's first-person, tether and region code; int_main.cpp, before IsInside	apache-proto-check-g29	2026-12-15
0x2513d0	new	returns word +4 (vector size); caller SetDefaultMaterial	apache-proto-check-g29	2026-12-15
0x2513e0	new	returns word +0 (vector data); caller SetDefaultMaterial	apache-proto-check-g29	2026-12-15
0x251eb0	new	swaps three words (vector<CMaterialEx*> swap); caller UnInit at SOCOM 1's vector_pod swap place	apache-proto-check-g29	2026-12-15
0x251ef0	new	stores 0 at +4 (vector clear); caller UnInit	apache-proto-check-g29	2026-12-15
0x251f00	new	zeroes three words (vector constructor); caller UnInit at SOCOM 1's vector_pod constructor place	apache-proto-check-g29	2026-12-15
0x252070	new	second name setter of the material code (free and strdup citing int_material.cpp, lines 58 and 59); caller SetDefaultMaterial, where SOCOM 1 inlines the same code	apache-proto-check-g29	2026-12-15
0x252430	new	string less-than through basic_string::compare; callers the map find and find_or_insert, 0x276ee0, 0x369650, 0x3697f0	apache-proto-check-g29	2026-12-15
0x2528b0	new	jump to delete (tree node deallocate); caller destroy	apache-proto-check-g29	2026-12-15
0x2528d0	new	destroys a map pair in place (frees a long string buffer); caller destroy	apache-proto-check-g29	2026-12-15
removed	0x221020	PNT4D::operator=: no copy left; SetCDIBBox and its other callers copy inline	apache-proto-check-g29	2026-12-15
removed	0x222810	__tree::end: only caller ReadMaterials, which has no call there	apache-proto-check-g29	2026-12-15
removed	0x222d80	__tree::tail: none of its 6 call places calls a function there	apache-proto-check-g29	2026-12-15
removed	0x222e10	__tree iterator constructor: neither of its 2 call places calls a function there	apache-proto-check-g29	2026-12-15
removed	0x2230b0	basic_string CharArray destructor: the newer string has no reference-counted CharArray	apache-proto-check-g29	2026-12-15
removed	0x2231d0	basic_string::begin (old string): find and find_or_insert compare through 0x252430	apache-proto-check-g29	2026-12-15
removed	0x2231e0	basic_string::size (old string): find and find_or_insert compare through 0x252430	apache-proto-check-g29	2026-12-15
removed	0x2234b0	basic_string CharArray::addRef: the newer string is not reference-counted; insert_node_at copies the key through 0x180ed0 and 0x18ca30	apache-proto-check-g29	2026-12-15
removed	0x2235b0	allocator<CharArray> constructor: old string; inline	apache-proto-check-g29	2026-12-15
0x2059b0	0x1dedf0	zBoneOpen: sampled (0.289); now inlines zBoneInit (flag bit 2 of archive byte +0xd2), zBoneLoadAll and zBoneClose; opens run/motion_p.zar or run/motion.zar, then reads motion.rdr from data/common/zrdr	apache-proto-check-g29	2026-12-15
0x2055b0	0x1dec50	~CScriptArchive: registered by __sinit_bone_init.cpp; frees +0xc4 citing "bone_archive.cpp", UnloadAll, ~CZAR at +12, delete; three new vectors as well	apache-proto-check-g29	2026-12-15
0x54a540	0x481bc0	__sinit_bone_init.cpp: constructs the CZAR at +0xc and registers ~CScriptArchive; SOCOM 2 does it for two archives (0x563270 global, 0x563380 mission), each with three vectors	apache-proto-check-g29	2026-12-15
0x205570	0x1de9d0	CScriptArchive::LoadAll: missed pair; FetchAll on this+12 with a callback, the count stored at +0xd0; the tool's pair with zBoneLoadAll is wrong	apache-proto-check-g29	2026-12-15
0x205bb0	0x1decf0	zBoneUnloadAll: missed pair; cites "bone_init.cpp", deletes each script through vtable +8 over the vector at +4/+8, at the same place in ~CScriptArchive; now takes the archive and clears the new vectors	apache-proto-check-g29	2026-12-15
removed	0x1ded90	zBoneLoadAll: inlined into zBoneOpen	apache-proto-check-g29	2026-12-15
removed	0x1dede0	zBoneClose: inlined into zBoneOpen	apache-proto-check-g29	2026-12-15
removed	0x1dee90	zBoneInit: inlined into zBoneOpen; the tool's pair with 0x206080 is wrong	apache-proto-check-g29	2026-12-15
removed	0x1dea00	CScriptArchive::Fetch: its caller CZSIScript::Load is removed; no "null_anim" string is left; the tool's pair with 0x205520 is wrong	apache-proto-check-g29	2026-12-15
removed	0x1dea50	CScriptArchive::Fetch(name, script, bool): its caller CZSIScript::Load is removed	apache-proto-check-g29	2026-12-15
0x205520	new	reads the motion rdr into +0xd4 on first use (zrdr_read); not CScriptArchive::Fetch	apache-proto-check-g29	2026-12-15
0x205720	new	script archive field initialiser; callers the static initialiser and 0x205bb0	apache-proto-check-g29	2026-12-15
0x205770	new	getter of archive field +0xcc (SOCOM 1's gp global -0x7218), at the place where SOCOM 1's CCinematicState read it directly	apache-proto-check-g29	2026-12-15
0x205780	new	getter of archive field +0xc8 (SOCOM 1's gp global -0x721c)	apache-proto-check-g29	2026-12-15
0x205800	new	mission script archive loader ("motion_s.zar"); caller LoadWorld	apache-proto-check-g29	2026-12-15
0x205db0	new	destructor of the first new archive vector	apache-proto-check-g29	2026-12-15
0x205e20	new	swap of the first new archive vector	apache-proto-check-g29	2026-12-15
0x205e60	new	clear of the first new archive vector	apache-proto-check-g29	2026-12-15
0x205e70	new	constructor of the first new archive vector	apache-proto-check-g29	2026-12-15
0x205e90	new	destructor of the second new archive vector	apache-proto-check-g29	2026-12-15
0x205f00	new	swap of the second new archive vector	apache-proto-check-g29	2026-12-15
0x205f40	new	clear of the second new archive vector	apache-proto-check-g29	2026-12-15
0x205f50	new	constructor of the second new archive vector	apache-proto-check-g29	2026-12-15
0x205f70	new	destructor of the third new archive vector	apache-proto-check-g29	2026-12-15
0x205fe0	new	swap of the third new archive vector	apache-proto-check-g29	2026-12-15
0x206020	new	clear of the third new archive vector	apache-proto-check-g29	2026-12-15
0x206030	new	constructor of the third new archive vector	apache-proto-check-g29	2026-12-15
0x206050	new	returns the mission script archive (0x563380)	apache-proto-check-g29	2026-12-15
0x206070	new	sets the current script archive (gp -0x68e8)	apache-proto-check-g29	2026-12-15
0x206080	new	current script archive, else the global one (0x563270); not zBoneInit	apache-proto-check-g29	2026-12-15
0x24d420	0x21d1d0	CInput::CreatePad: callers agree (StartEngine); IsOpen and the pad constructor at their places	apache-proto-check-g29	2026-12-15
0x24d510	0x21d2c0	CInput::Flush: the call places agree; calls common	apache-proto-check-g29	2026-12-15
0x24d540	0x21d320	CInput::Tick: the call places agree; calls common	apache-proto-check-g29	2026-12-15
0x24d590	0x21d3a0	CInput::Uninit: caller StopEngine; calls in order, the keyboard end 0x24f500 added	apache-proto-check-g29	2026-12-15
0x24d680	0x21d450	CInput::IOPRebootHandler: its pointer is registered by Init; ClosePadIO and OpenPadIO in order; no longer recreates the pads	apache-proto-check-g29	2026-12-15
0x24d6d0	0x21d5b0	CPad::UpdateButton: the call places agree; calls common	apache-proto-check-g29	2026-12-15
0x24da60	0x21ee00	CPad::CheckStickVelocity: the call place agrees; calls common	apache-proto-check-g29	2026-12-15
0x24dd80	0x21f140	CPad::SetPreset: the call places agree; calls common	apache-proto-check-g29	2026-12-15
0x24deb0	0x21f260	CPad::GetSensitivity: the call places agree	apache-proto-check-g29	2026-12-15
0x24df50	0x21f300	CPad::SetSensitivity: the call places agree	apache-proto-check-g29	2026-12-15
0x24dfe0	0x21d820	CPad::Tick: 31 of 31 paired calls common	apache-proto-check-g29	2026-12-15
0x24f010	0x21f380	CPad::~CPad: the call places agree; calls common	apache-proto-check-g29	2026-12-15
0x24f080	0x21f3f0	CPad::Flush: 2 call places agree; 4 of 4 paired calls common	apache-proto-check-g29	2026-12-15
0x24f300	0x21f710	CInput::ClosePadIO: 2 call places agree (Uninit, IOPRebootHandler)	apache-proto-check-g29	2026-12-15
0x31b350	0x2e0200	CRemoteCtrl::PostMortemPreTick: CRemoteCtrl vtable slot +0x14 (0x5545d0; SOCOM 1 0x489db0)	apache-proto-check-g29	2026-12-15
0x31b440	0x2e02f0	CRemoteCtrl::PreTick: CRemoteCtrl vtable slot +0xc	apache-proto-check-g29	2026-12-15
0x31b940	0x2e0830	CRemoteCtrl::GetRemoteAiState (0.718): same body, now virtual at CRemoteCtrl slot +0xa4 (CSealCtrl's base 0x22c440 returns 0)	apache-proto-check-g29	2026-12-15
0x24d890	0x21d780	CPad::GetDoubleClick: sampled; the same -2.0 compare; the array moved from +0x84 to +0x74	apache-proto-check-g29	2026-12-15
0x24f1a0	0x21f4e0	CPad::IsOpen: missed pair; socket at +0xd8 >= 0; at IsOpen's place in CreatePad	apache-proto-check-g29	2026-12-15
0x4138e0	new	equal-byte accessor called only by the new 0x413160, in a run of new accessors (0x4138c0..0x413a70); the tool's exact pair with CPad::IsOpen is wrong	apache-proto-check-g29	2026-12-15
0x24f1b0	0x21f4f0	CPad::CPad(int, int): missed pair; caller CreatePad; scePad2CreateSocket at scePadPortOpen's place, ReadControlFile, Flush; the same float constants	apache-proto-check-g29	2026-12-15
0x24f360	new	USB keyboard query (sceUsbKbGetInfo, then sync; true when info byte +2 is set); caller TickSkb; zin_keyboard.cpp code	apache-proto-check-g29	2026-12-15
0x24f500	new	jump to sceUsbKbEnd; callers CInput::Uninit and IOPRebootHandler; zin_keyboard.cpp code	apache-proto-check-g29	2026-12-15
removed	0x21d7d0	CPad::GetSingleClick: no body with its -1.0 compare is left; CSealCtrl::PreTick no longer calls it	apache-proto-check-g29	2026-12-15
removed	0x2e0760	CRemoteCtrl::GetRemoteAiFollowMaster: no SOCOM 2 body like it; AllowCommandHOLDPOS and AllowCommandFOLLOW call the new 0x2b2140 and 0x2cd630 at its place	apache-proto-check-g29	2026-12-15
0x2535c0	0x2245e0	CQuat::Slerp: code order and call places agree	apache-proto-check-g29	2026-12-15
0x253820	0x224930	CQuat::Align: code order and call places agree	apache-proto-check-g29	2026-12-15
0x253ab0	0x224bd0	CQuat::Apply: code order and call places agree	apache-proto-check-g29	2026-12-15
0x253c50	0x224d80	CQuat::ToMatrix: code order and call places agree	apache-proto-check-g29	2026-12-15
0x253d50	0x224e70	CQuat::Normalize(): code order and call places agree	apache-proto-check-g29	2026-12-15
0x253dc0	0x224ee0	CQuat::Normalize(CQuat*) const: code order and call places agree	apache-proto-check-g29	2026-12-15
0x253e40	0x224f50	CQuat::MakeYXZRot: code order and call places agree	apache-proto-check-g29	2026-12-15
0x253f50	0x225050	CQuat::MakeYXRot: code order and call places agree	apache-proto-check-g29	2026-12-15
0x254120	0x225220	CBBox::GetIntersect: code order and call places agree	apache-proto-check-g29	2026-12-15
0x254620	0x225320	CBits::Resize: code order and call places agree	apache-proto-check-g29	2026-12-15
0x254cd0	0x2259c0	CMatrix::ToQuat: code order and call places agree	apache-proto-check-g29	2026-12-15
0x254e80	0x225b70	CMatrix::SetRotate: code order and call places agree	apache-proto-check-g29	2026-12-15
0x2552c0	0x225db0	CPnt3D::DistToVector (float out): code order and call places agree	apache-proto-check-g29	2026-12-15
0x2555c0	0x226080	CPnt3D::DistToVector (point out): code order and call places agree	apache-proto-check-g29	2026-12-15
0x2559b0	0x226450	CPnt3D::Reflect: code order and call places agree	apache-proto-check-g29	2026-12-15
0x255ee0	0x226940	init_trig_table: code order and call places agree	apache-proto-check-g29	2026-12-15
0x253110	new	CFRect from two points (top p1.z, bottom p2.z, left p1.x, right p2.x); caller CGrid::AddClutter; guess CFRect::CFRect(const CPnt3D&, const CPnt3D&), zmath_main.cpp	apache-proto-check-g29	2026-12-15
0x254fb0	new	identity-matrix test (translation 0, diagonal 1.0); callers the grid intersect code and CPipe::RenderNode / RenderNodeShadow before Multiply; guess CMatrix::IsIdentity, zmath_matrix.cpp	apache-proto-check-g29	2026-12-15
0x255040	new	VU0 batch transform of n points (matrix, source, destination, count); 16 callers, ai::LineTo among them; a CMatrix::Transform overload, zmath_matrix.cpp	apache-proto-check-g29	2026-12-15
0x255d40	new	VU0 out.xyz = a*t + b (w kept); callers CZBodyAnimBlend::GetVelocity and CSealAnim::AnimBlend, at Add's place after Scale; zmath_pnt3d.cpp	apache-proto-check-g29	2026-12-15
removed	0x2240e0	CQuat::Ln: its only caller _store_frame_data 0x1c87b0 is removed	apache-proto-check-g29	2026-12-15
removed	0x224840	CQuat::Div: its only caller _store_frame_data 0x1c87b0 is removed	apache-proto-check-g29	2026-12-15
0x41ffa0	0x3fdd70	CSaveManager::SaveRdr: the call place in CSaveModule::SaveRdr agrees; sprintf, CreateKey, Insert, CloseKey in order	apache-proto-check-g29	2026-12-15
0x420190	0x3fe770	CSaveManager::~CSaveManager: ~CMemCard calls it at both places; delete, erase, delete	apache-proto-check-g29	2026-12-15
0x420130	0x3fe670	CSaveManager::RegisterModule: missed pair; at its place in the CSaveModule constructor 0x41fe80, the same list insert 0x1b0e10; the name search is split out (0x41ff00)	apache-proto-check-g29	2026-12-15
0x41ff00	new	strcmp search of the module list at this+4, returns the module or 0; only caller 0x420130; guess CSaveManager::FindModule	apache-proto-check-g29	2026-12-15
removed	0x3fdf30	CSaveManager::Load: SOCOM 2's CMemCard load and save entry points are 8-byte stubs (0x368b50 and others); no "CSaveModuleList" string is left	apache-proto-check-g29	2026-12-15
removed	0x3fe2f0	CSaveManager::Save: the same stubs; no "CSaveModuleList" string is left	apache-proto-check-g29	2026-12-15
removed	0x3fe250	RemoveExtension: its only caller Load is gone	apache-proto-check-g29	2026-12-15
removed	0x3fe870	list sort: its callers Save and itself are gone	apache-proto-check-g29	2026-12-15
removed	0x3fea10	list merge: its only caller sort is gone	apache-proto-check-g29	2026-12-15
```

## Conflicts

- **0x210030 `deque<const void*>::push_back`** (removed in the map) against the settled row
  `0x242fb0 0x24a490` (apache-proto-check-g3, push_back of `deque<unsigned>`). SOCOM 2 has one
  `push_back` left for both deques:
  - 0x242fb0 sits in `game_state.cpp` at 0x210030's place (after the `__vector_imp` code of
    `CGameStateChangeCmd`, before its `erase` and `insert`), and its strings follow
    `game_main.cpp` in the data;
  - its callers are the SOCOM 1 callers of both functions: 0x210030's (`CGame::Pop`, `Push`,
    `Switch`, `CRdrEditor::push`) and 0x24a490's (`CPipe`, `CVisual::Init`).

  By place it is 0x210030; by the g3 row it is 0x24a490. Either way, the other SOCOM 1 instance is
  removed (merged). The row is left out of the block.

## Still unsure

- **0x242730 / 0x2101d0** (settled, missed pair): the `cdeque` `pop_front`. The pair rests on the
  body (size-1, start+1, wrap; the only such body on each side). The wrap changed from "subtract the
  capacity" to "reset to 0", and the callers moved from the `push_back`s to the deque `pop_front`s.
- **0x2528c0 / 0x2237e0 and 0x252d00 / 0x223c30** (settled): `compressed_pair` `first` and
  `second` of the map. They are 8-byte bodies paired by their one call place each; SOCOM 2 returns
  this+4 where SOCOM 1 returns this.
- The names of the small new helpers (vector accessors, growth helpers, the `IntersectStruct` flag
  bit) are guesses from their bodies and callers.

## Open questions

Placements for the user:

1. **game_main.cpp and game_state.cpp.** The list's ranges overlap (game_state 0x240f40-0x2429c0,
   game_main 0x241fa0-0x242760). Proposal: `game_main.cpp` from 0x241ed0 (it cites the name) to
   0x242760; `game_state.cpp` from `PopTo` 0x242810 to `~CPool` 0x2438f0, as in SOCOM 1.
2. **The `cdeque<const void*>` code 0x240b50..0x241670** (resize, push_back, reserve, the growth
   helpers, max_size, erase, insert) sits after the new `fts_msgEditor.cpp` unit (0x23fe40..0x240860)
   and before `game_main.cpp`. SOCOM 1 had it in `game_state.cpp`. Keep it in `game_state.cpp` or
   give it to `fts_msgEditor.cpp`, its first user?
3. **`cdeque::swap` 0x444a30** sits in `zNetMedius.cpp` (0x444020..0x444a80); the map's owner is
   `game_state.cpp`.
4. **CPnt3D(float, float, float) 0x221c50 and CPnt4D 0x3334f0** sit in `fts_mission.cpp` and
   `seal_ailines.cpp`; the map's owner is `int_bbox.cpp`.
5. **CBBox8::Build 0x250290** sits in `int_bbox.cpp`; the map's owner is `zrndr_pipe.cpp` (SOCOM 1).
6. **bone_archive.cpp and bone_init.cpp.** The ranges overlap (bone_init 0x205570-0x206080,
   bone_archive 0x205520-0x205800). Where is the boundary between the archive code
   (0x205520..0x205800) and `zBoneOpen` 0x2059b0, `zBoneUnloadAll` 0x205bb0 (cites `bone_init.cpp`)?
7. **0x41ff00** (the module-name search, guess `CSaveManager::FindModule`) sits at the end of
   `zsav_module.cpp`'s range, just before `SaveRdr` 0x41ffa0: `zsav_module.cpp` or
   `zsav_manager.cpp`?
8. **0x24f360** (the USB keyboard query) is the last row of `zin_main.cpp`'s range, just before
   `zin_keyboard.cpp` (0x24f3b0): which file?

## Hints for other checkers

- **0x206060** (zSoftImage list, unsure with `vector_pod<unsigned>::data` 0x1e0080) returns
  &0x563270, zBone's global script archive, beside 0x206050 (&0x563380). It is not `data()`;
  0x1e0080 has no out-of-line copy left in SOCOM 2.
- **0x205500** (unlisted new, just before the zBone ranges) sets the motion rdr at +0xd4 if empty;
  caller 0x205800. It is zBone archive code.
- **0x2593b0** (new, zNode area) is `~CNode`'s release loop over its `CDI`s: `CDI::Release`
  0x24f9f0, then the `CDI`'s virtual destructor, then flag bit 2 at +0x9a.
- **The map `find` / `find_or_insert` swap** touches the call-place checks of zSeal's body code
  (`BodyId` 0x2c9430, `SetupEyes` 0x2c7b70, `AddItem` 0x2c7fa0 and 0x2c8100) and zAnim's
  (`AnimSet::Load` 0x318140 and 0x318f00, `FindAnimType` 0x319df0): 0x252330 is `find`, 0x2521a0 is
  `find_or_insert`.
- **Deque code elsewhere.** 0x444020 is the lobby chat deque's push_back with its grow code (it
  holds the only `cdeque::swap` 0x444a30 and the growth helper 0x444a80); 0x240860 is the
  push_back of `fts_msgEditor.cpp`'s deque; 0x2791f0, 0x3759a0 and 0x445980 are deque range
  constructions ("deque::construction length error").
- **0x4138e0** belongs to the run of new, equal-shaped accessors 0x4138c0..0x413a70 called by
  0x413160.
- **0x2425f0** is the deque destructor, so 0x375630 (settled new by g8) wraps a deque destructor,
  as that row says.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 48 | 47 (3 emitted in another unit: 0x221c50, 0x3334f0, 0x444a30) | 1 (0x4138e0, equal bytes of another class's accessor) |
| deviating | 142 | 140 | 2 (0x2521a0, 0x252330: swapped) |
| unsure | 13 (listed) | 9 | 4 (0x2425f0, 0x205520, 0x205570, 0x206080) |
| new | 58 (zGame 16, zIntersect 12, zBone 20, zInput 4, zMath 4, zSave 2) | 49 (3 settled before) | 9 missed pairs (zGame 5, zBone 1, zInput 2, zSave 1) |
| removed | 48 (zGame 23, zIntersect 9, zBone 4, zInput 3, zMath 2, zSave 7) | 36 (1 settled before) | 11 missed pairs (zGame 7, zBone 2, zInput 1, zSave 1), and 1 conflict (0x210030) |

Plus two missed pairs outside the lists: the `cdeque` resize 0x240b50 and push_back 0x240da0 (new,
unlisted) pair with zGame's removed 0x210a20 and 0x211e80.

- Sample: 65 sampled rows (zGame 15, zIntersect 15, zBone 1, zInput 15, zMath 15, zSave 4), none
  wrong.
- Cross-check: 204 committed pairs were compared by callers, loaded addresses and calls through
  the map:
  - 130 agree, 64 agree in part, 10 differ;
  - 7 pairs are wrong in all (4 of them differ, 3 agree in part: 0x2425f0, 0x2521a0, 0x252330).

  The six that differ and are right are the three exact copies emitted in another unit (0x221c50,
  0x3334f0, 0x444a30), `CDI::Release` (its caller is the new 0x2593b0), `GetDoubleClick` (the same
  -2.0 compare; its one SOCOM 2 caller, 0x23d620, is new) and `ReadControlFile` (its SOCOM 1
  caller, the `CPad` constructor, was unpaired: missed pair 0x24f1b0).
- What the tool missed most:
  - deep library template code. The newer MSL outlines the deque and string code in layers, so
    one SOCOM 1 function now has two or three SOCOM 2 layers, or one SOCOM 2 function stands for
    two SOCOM 1 functions;
  - functions whose bodies were reshaped, though their call places are unchanged (`LoadAll`,
    `zBoneUnloadAll`, `RegisterModule`, the `CPad` constructor);
  - equal-sized pairs of the same template class used in the opposite way (`find` and
    `find_or_insert`).
