# Stage 2: Apps/FTS game files and root files, lists a (2026-12-14)

Lists `Apps/FTS/game` a and `Apps/FTS` a, made with
`python tools/release/compare.py --lane apache-proto --lists ...` (sheets with
`--sheet Apps/FTS/game --list a` and `--sheet Apps/FTS --list a`) at HEAD e78eaa5d. Checked by
`apache-proto-check-g20`, who did not write the tool. The game list holds the owner files
`orders.cpp`, `reco.cpp`, `database.cpp`, `headset.cpp`, `thezoom.cpp` and `beachball.cpp`; the root
list holds `main.cpp`, `options.cpp` and `getopt.cpp`. Rows as the map has them for these owner files:

| list | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| Apps/FTS/game a | 20 | 42 (29 `below-line`, in the list) | 5 | 15 | 78 | 127 uncertain, 15 sampled of 40 |
| Apps/FTS a (root) | 10 | 22 (11 `below-line`, in the list) | 3 | 11 | 15 | 40 uncertain, 15 sampled of 22 |

Every uncertain and every sampled row is finished; no row is left. Every committed pair at 0.70 and
above was cross-checked as well.

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/` and scratch scripts in `build/apache-proto/check-g20/`:

- callers come from a scan of both images (`jal`/`j`, `lui` pairs, data words); for each pair, every
  paired caller's call list was aligned with the pair masked, to see whether SOCOM 1's call falls on
  the same call place;
- vtables were read slot by slot with their RTTI names (SOCOM 2's `C2D` has four more slots, at +0x20
  to +0x2c, so SOCOM 1's slot +0x20 and later is SOCOM 2's slot + 0x10);
- both static-initialiser tables (SOCOM 1 0x488ba0, SOCOM 2 0x553200) were read in order, with each
  initialiser's data block and the code that uses it;
- file-name strings (`orders.cpp`, `reco.cpp`, `reco_ver2.cpp`, `ordersmenu_item.cpp`, `main.cpp`,
  `mem_overload.cpp`, `zgame.h`, `int_material.cpp`) and the `gsapi` call sequences tied the speech
  code across its rewrite.

Ghidra was not needed.

## What changed between SOCOM 1 and SOCOM 2

- **The orders menu was rewritten.** SOCOM 2 has no `orders.cpp` string, no `OrdersMenu`,
  `C2DOrderItem`, `CSubMenu` or `CMD_TABLE` RTTI, and no `OrdersMenu` call in `CHUD`. A new command
  menu takes its place at 0x4ed770-0x4f5560: command callbacks 0x4ed770-0x4ee930, the command table
  built by 0x4f29a0, the set-up 0x4f1160 (called by `CHUD::Init` where `OrdersMenu::Load` and
  `LoadTextures` stood), the tick path 0x4f43e0 / 0x4f4700, items citing `ordersmenu_item.cpp`
  (0x4f0690, 0x4f0a30), sounds `.TCM_SLIDE` / `.TCM_SELECT` (0x4f0f10), and a global built by the
  initialiser 0x552ad0 (constructor 0x4f5380, destructor 0x4f5560). No function there keeps an old
  member's calls or strings, so all 34 orders-menu rows are removed, and `C2DOrderItem::SetTrans` with
  them.
- **reco.cpp became reco_ver2.cpp** (0x4f7ed0-0x4f8cb0). Recognition is set up once:
  `recoInit2` (0x4f8700) inlines `recoSetupLanguage`, `recoSetContextByCol` and
  `recoStartRecognizing`, and is called by `CHUD::Init` (0x4bd3d0); `recoUnInit` (0x4f8600) by `~CHUD`
  (0x4be9d0); `recoGrabMemory` (0x4f8940) by `main` instead of `zSysInit`. Only 0x4f8600 and 0x4f8700
  call `gsapi`. The word, threshold and start/stop functions went with the orders menu. A reco object
  at 0x6081a0 (built by the initialiser 0x552d60) holds the state: `recoTick`'s place now calls an
  empty member 0x4f8520, `recoIsRecognizing` is a bit test of byte 0x6081d4 (object + 0x34), and the
  new command menu sets bits of that byte through 0x4f8530 and 0x4f85b0.
- **main.cpp** now builds `COurGame` out of line (0x180650; SOCOM 1 inlines it into
  `__sinit_main.cpp`). It builds `CMenuState` and `CCinematicState` inline and calls the other
  state constructors; `CMenuState`'s base goes through a `CGameState(const char*)` constructor
  0x180ce0 that inlines `SetName`. `CGameState` gained an empty
  virtual at slot +0x28 (0x180ec0). `operator new`, `delete`, `new[]` and `delete[]` are now the
  library's (the throwing `new` with `std::bad_alloc`, 0x181910-0x1819f0) instead of SOCOM 1's debug
  allocator versions. The old reference-counted string is gone (`CharArray`, `allocator<char>` with
  the zmalloc pools); the new string's default constructor is 0x180cc0 and its `reserve` 0x180ed0.
- **The zmalloc pools moved to `mem_overload.cpp`.** The constructors and `init_page` members
  (0x4fee50-0x4ff2b0) cite `mem_overload.cpp` where SOCOM 1 cites `main.cpp`, are built by their own
  initialiser 0x553180, and gained an 8-byte pool (0x4fef50 / 0x4fefa0; another new pool at 0x4ff370
  is outside these lists). `__sinit_main.cpp` (0x549c00) only builds `COurGame` now.
- **getopt.cpp is gone.** `process_arguments` fills a new option map (0x369510, 0x369430, 0x369630;
  map code 0x368e40-0x369be0 reads "RELEASE" through zrdr).
- **CSTable became virtual** (vtable 0x5554c0, also `CUIVarSTable` 0x556490). Its empty slot +0x14
  (0x367690) sits where SOCOM 1 had `CBeachBall::Uninit`, beachball.cpp's only function, so the tool
  paired them by position.
- **database.cpp:** `UnloadTheWorld` now calls a one-argument clear-and-free helper for the
  `CTickLight` vector (0x4afda0) instead of `swap`; the vector's `clear` (0x25ce40) lost its empty
  element loop.
- **headset.cpp:** `HeadsetAudioShutdown` is now empty; a queue reset 0x34c360 is new.
- **thezoom.cpp:** unchanged members; a new wrapper 0x4b56e0 re-applies `SeeFarther`. New lens and
  zoom-animation code 0x4b4940-0x4b4b40 sits just before `CameraZoom::Tick` and uses the data block of
  the initialiser 0x5507a0.

## List Apps/FTS/game a

### The 0.70 line

The deviating pairs of the list, every one checked (vtable slots, call places, initialisers):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 7 | 7 | 0 |
| 0.30 to 0.50 | 7 | 7 | 0 |
| 0.50 to 0.70 | 16 (15 in the list, 0x25cdd0 sampled) | 14 | 2 (0x367690 at 0.500, 0x4fd2e0 at 0.625) |
| 0.70 and above, sampled | 3 | 2 | 1 (0x549c00 at 0.837) |
| 0.70 and above, all (cross-check) | 31 (11 deviating, 20 exact) | 30 | 1 (0x549c00) |
| unsure, any similarity | 5 | 2 | 3 (0x286ba0 at 0.286, 0x4afda0 at 0.233, 0x4d26f0 at 0.444) |

Low similarity measured the compiler change, not identity: the four `C2D` virtuals sit at the shifted
slots (0.20 to 0.48), the headset members keep their call places down to 0.141
(`ftsDeleteHeadset`), and `HeadsetAudioShutdown` is right at 0.154 although its body is now empty.
The two wrong deviating pairs were paired by position or by a global, not by a caller or a slot:
0x367690 is an empty `CSTable` virtual, 0x4fd2e0 is `CHealthBar::SetTrans` (slot +0x34 of
`CHealthBar` 0x5578b0; `C2DOrderItem` is gone). The wrong pair above the line is an initialiser
paired by its calls: 0x549c00 and SOCOM 1's `__sinit_database.cpp` both build `nInit`, `wInit`, a
`CSTable` and one object, but 0x549c00 is entry 0 of the table and builds `COurGame`; it is
`__sinit_main.cpp`. The tiny exact template pairs (`tail`, `second`, `begin`, `end`) have one to three
call places each; none is contradicted.

### Checked rows

| rows | verdict | basis |
|---|---|---|
| `C2D` 0x1fa3a0, 0x22dee0, 0x22df40, `C2DBitmap` 0x364340 | confirmed | vtable slots, shifted by 0x10 |
| headset, 15 pairs | confirmed | call places (1 to 7 per pair), `~Headset` only called by `ftsDeleteHeadset` |
| `UnloadTheWorld`, `LoadWorld`, `testLoad`, `reserve<CTickLight>`, `~CNodeVector`, list `insert` | confirmed | call places |
| `CameraZoom` Tick, OnGoal, HandleNewZoom, HandleZoomIn, `SeeFarther` | confirmed | call places |
| `recoUnInit` 0x4f8600 (unsure) | confirmed | the same `gsapi` shutdown sequence; caller moved to `~CHUD` |
| 0x286ba0 (unsure, `compile_assert<1>`) | wrong | a three-word constructor called by `__sinit_char_type.cpp`; `compile_assert` is inlined |
| 0x4afda0 (unsure, `swap`) | wrong | a one-argument clear-and-free helper; `swap` is inlined into it |
| 0x4d26f0 (unsure, `recoIsRecognizing`) | wrong | `MapCompass::Draw`, now empty (see Still unsure) |
| 0x367690, 0x4fd2e0 | wrong | see above |
| 0x549c00 (sampled) | wrong | `__sinit_main.cpp`, see above |
| new 0x1b11c0, 0x1b1210, 0x1b1220 | agreed | already settled by `apache-proto-check-g11` |
| new 0x1ff7c0-0x1ff8a0 (10) | confirmed new | iterator helpers used by `zar::CKey` code, not game code |
| new 0x34c360, 0x4b56e0 | confirmed new | headset queue reset; `SeeFarther` wrapper |
| removed, orders menu (34) | confirmed | rewritten, see above |
| removed, template helpers (21) | 20 confirmed, 1 wrong | inlined (empty call places); `clear` 0x173160 is 0x25ce40 |
| removed, reco (21) | 15 confirmed, 6 wrong | `recoInit2`, `recoGrabMemory`, `cbrecoResult`, `cbrecoNotify`, `recoTick` and `__sinit_reco.cpp` have SOCOM 2 partners |
| removed `AttachSeal` 0x33b1e0 | wrong | 0x4b58d0, the same one-store body at 3 of 3 call places |
| removed `__sinit_thezoom.cpp` 0x485ee0 | still unsure | 0x5507a0, against `hud-a.md` |

## List Apps/FTS a (root files)

### The 0.70 line

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 11 (10 in the list, 0x181130 sampled) | 11 | 0 |
| 0.30 to 0.50 | 0 | - | - |
| 0.50 to 0.70 | 1 (`main`) | 1 | 0 |
| 0.70 and above, sampled | 6 | 6 | 0 |
| 0.70 and above, all (cross-check) | 20 (10 deviating, 10 exact) | 20 | 0 |
| unsure, any similarity | 3 | 2 | 1 (0x252000 at 0.929) |

The seven game and state destructors below 0.30 sit at slot +8 of the vtables with the same RTTI names
on both sides;
`operator new` (0.109) and `delete` (0.048) stand at hundreds of SOCOM 1 call places but are now the
library's versions. The one wrong pair is the most similar: 0x252000 has `CGameState::SetName`'s body
but cites `int_material.cpp` and is called by `CMaterialExArray::SetDefaultMaterial`; the real `SetName`
is inlined into 0x180ce0. The six sampled pairs above the line (`delete[]` and five zmalloc members)
are right, but the zmalloc code is no longer in `main.cpp` (see the open questions).

### Checked rows

| rows | verdict | basis |
|---|---|---|
| destructors of `COurGame`, `CRebootState`, `CShutdownState`, `CMPExitState`, `CExitState`, `CMenuState`, `CGameState` | confirmed | slot +8 of the same-named vtables |
| `~CSaferStr`, `main`, `operator new`, `delete`, `delete[]` | confirmed | shared callers, call places, entry point |
| `process_arguments`, `Reboot` (unsure) | confirmed | call places in `main`; 2 of 2 |
| 0x252000 (unsure, `CGameState::SetName`) | wrong | material name setter; `SetName` inlined into 0x180ce0 |
| new 0x180650, 0x180cb0, 0x180ce0, 0x180ec0, 0x181910, 0x181990, 0x1819f0, 0x4fef50, 0x4fefa0 | confirmed new | see the block |
| new 0x1818f0 | wrong | `operator new[]` 0x141920 |
| new 0x180cc0 | wrong | the string default constructor, SOCOM 1 0x1421e0 (guess on the overload) |
| removed `reserve` 0x141cb0 | wrong | 0x180ed0, the same checks and calls |
| removed `__sinit_main.cpp` 0x481300 | wrong | 0x549c00 |
| removed `CMenuState` constructor, `CharArray` members, `allocator<char>`, four `acquire`, `getopt` (10) | confirmed | inlined or gone with the old string; no caller left |
| removed `__sinit_options.cpp` 0x4815c0 | still unsure | 0x550690, against `hud-a.md` |

## Settled pairs

One row per settled address for both lists. Rows already settled elsewhere and agreed with are left
out: 0x1b11c0, 0x1b1210, 0x1b1220 (`apache-proto-check-g11`), 0x25cdd0 (`apache-proto-check-g6`) and
0x181130 (`apache-proto-check-clib`).

```
release	prototype	basis	checker	date	owner	flags
0x1b0e10	0x17bbb0	__list_deleter<const void*>::insert: SOCOM 1 calls it at the same place in 28 paired callers and in the matching call block in 161 more; the new insert-at-end step 0x1b0b50 calls it	apache-proto-check-g20	2026-12-14		
removed	0x17bcf0	compressed_pair_imp first (insert's node allocator): inlined; one call place empty, the other now calls the new insert-at-end step 0x1b0b50	apache-proto-check-g20	2026-12-14		
removed	0x17bd00	compressed_pair_imp second (insert's node allocator): inlined into insert, alloc_ptr and push_back	apache-proto-check-g20	2026-12-14		
removed	0x17bd10	alloc_ptr<list node>::~alloc_ptr: inlined; at its 2 SOCOM 1 call places (list init) SOCOM 2 calls insert instead	apache-proto-check-g20	2026-12-14		
removed	0x17bd80	compressed_pair_imp constructor (insert's node allocator): inlined; its one call place is empty	apache-proto-check-g20	2026-12-14		
removed	0x172de0	compressed_pair_imp<allocator> first: inlined; 13 call places empty, 7 callers unpaired	apache-proto-check-g20	2026-12-14		
removed	0x172df0	compressed_pair_imp<allocator> second: inlined; 13 call places empty, 7 callers unpaired	apache-proto-check-g20	2026-12-14		
0x1dab30	0x172d70	zdb::CNodeVector::~CNodeVector: its only caller is __sinit_zparticle.cpp on both sides (a settled pair)	apache-proto-check-g20	2026-12-14		
0x1fa3a0	0x173980	C2D::SetCanHandleInput: slot +0x4c of the C2D and C2DBitmap vtables (SOCOM 1 +0x3c; SOCOM 2's C2D has 4 more slots before +0x30)	apache-proto-check-g20	2026-12-14		
0x22dee0	0x173970	C2D::CanHandleInput: slot +0x48 of the C2D, C2DBitmap and CHealthBar vtables (SOCOM 1 +0x38)	apache-proto-check-g20	2026-12-14		
0x22df40	0x173880	C2D::GetAssetLibs: slot +0x5c of the C2D vtable (SOCOM 1 +0x4c)	apache-proto-check-g20	2026-12-14		
0x364340	0x173770	C2DBitmap::GetAssetLibs: slot +0x5c of the C2DBitmap vtable (SOCOM 1 +0x4c)	apache-proto-check-g20	2026-12-14		
0x1ff7c0	new	vector_pod<unsigned> iterator operator== (two loads, compare); callers zar::CKey code (_countKeys 0x1ff4f0, fixupKey 0x1ff8c0, CountKeys 0x202f30); not game code	apache-proto-check-g20	2026-12-14		
0x1ff7e0	new	iterator pre-increment (+4, returns this); callers zar::CKey code (0x1ff4f0, 0x1ff8c0, 0x202f30, 0x2031b0)	apache-proto-check-g20	2026-12-14		
0x1ff800	new	iterator copy constructor (one word, returns this); callers zar::CKey code (0x1ff4f0, 0x1ff8c0)	apache-proto-check-g20	2026-12-14		
0x1ff810	new	iterator operator!=; callers zar::CKey code (0x1ff4f0, 0x1ff8c0, 0x202f30, 0x2031b0)	apache-proto-check-g20	2026-12-14		
0x1ff830	new	end() of a vector of 4-byte elements (data + size * 4); callers zar::CKey code (0x1ff4f0, 0x1ff8c0, 0x202f30, 0x2031b0)	apache-proto-check-g20	2026-12-14		
0x1ff850	new	iterator post-increment (returns the old value, adds 4); callers zar::CKey code (0x1ff4f0, 0x1ff8c0)	apache-proto-check-g20	2026-12-14		
0x1ff870	new	iterator dereference (returns the word it points at); callers zar::CKey code (0x1ff4f0, 0x1ff8c0, 0x202f30, 0x2031b0)	apache-proto-check-g20	2026-12-14		
0x1ff880	new	begin() of the vector (its data word +8); callers zar::CKey code (0x1ff4f0, 0x1ff8c0, 0x202f30, 0x2031b0)	apache-proto-check-g20	2026-12-14		
0x1ff890	new	stores the third argument's word as the result iterator; callers zar::CKey code (0x1ff4f0, 0x202f30)	apache-proto-check-g20	2026-12-14		
0x1ff8a0	new	iterator copy constructor of a second instantiation (same body as 0x1ff800); callers zar::CKey code (0x1ff4f0, 0x202f30)	apache-proto-check-g20	2026-12-14		
removed	0x173a10	OrdersMenu::Tick: the orders menu was rewritten (no orders.cpp string, no OrdersMenu or C2DOrderItem RTTI); its only caller HandlePad went with it	apache-proto-check-g20	2026-12-14		
removed	0x173d20	OrdersMenu::ScrollBack: removed with the old orders menu (rewritten as the command menu 0x4ed770-0x4f5560)	apache-proto-check-g20	2026-12-14		
removed	0x174300	OrdersMenu::ScrollForward: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x1748e0	OrdersMenu::AllCollapse: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x174b60	OrdersMenu::RefreshDisplay: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x174e70	OrdersMenu::HandlePad: removed with the old orders menu; SOCOM 2's CHUD tick path calls the new menu code 0x4f43e0 / 0x4f4700 instead	apache-proto-check-g20	2026-12-14		
removed	0x175c00	basic_string::data (old reference-counted string): inlined or gone with the old string; 3 call places empty, 11 callers unpaired	apache-proto-check-g20	2026-12-14		
removed	0x175c10	OrdersMenu::PlayScrollSound: removed with the old orders menu (the new menu's sounds are .TCM_SLIDE / .TCM_SELECT, loaded by 0x4f0f10)	apache-proto-check-g20	2026-12-14		
removed	0x175c80	OrdersMenu::DoOrdersMenuCalculations: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x175d80	OrdersMenu::HandleRecoCmd: removed with the old orders menu; both callers removed	apache-proto-check-g20	2026-12-14		
removed	0x176500	OrdersMenu::LoadTextures: removed with the old orders menu; CHUD::Init calls the new menu set-up 0x4f1160 at its place	apache-proto-check-g20	2026-12-14		
removed	0x17b5c0	C2DOrderItem::HandleMoving: C2DOrderItem is gone (no RTTI, no vtable)	apache-proto-check-g20	2026-12-14		
removed	0x17b920	C2DOrderItem::Draw: C2DOrderItem is gone (no RTTI, no vtable)	apache-proto-check-g20	2026-12-14		
removed	0x17ba50	CMD_TABLE::~CMD_TABLE: removed with the old orders menu (the new command table is built by 0x4f29a0)	apache-proto-check-g20	2026-12-14		
removed	0x17bac0	OrdersMenu::OnRecoCmd: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x178100	OrdersMenu::SetupContextDisplay: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x178510	OrdersMenu::SetupCommandDisplay: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x178be0	OrdersMenu::SetupTeamDisplay: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x1790c0	OrdersMenu::SetupTuples: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x17a0f0	OrdersMenu::SetupTuple: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x17a370	OrdersMenu::EnableTuples: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x17a4a0	OrdersMenu::RefreshContext: removed with the old orders menu (it cited orders.cpp; no SOCOM 2 code does)	apache-proto-check-g20	2026-12-14		
removed	0x17b170	list_deleter<const void*> generic_iterator constructor: inlined; 43 call places empty, the rest hold unrelated code	apache-proto-check-g20	2026-12-14		
removed	0x17b180	list_deleter<const void*> generic_iterator constructor: inlined; 26 call places empty, the rest hold unrelated code	apache-proto-check-g20	2026-12-14		
removed	0x172350	__vector_deleter<CTickLight> constructor: inlined; both call places empty	apache-proto-check-g20	2026-12-14		
0x286ba0	new	three-word zeroing constructor of the object at 0x5bcc20, called by __sinit_char_type.cpp; not compile_assert<1> (an 8-byte return-this); the tool's pair was wrong	apache-proto-check-g20	2026-12-14		
removed	0x172e00	compile_assert<1>::compile_assert: empty constructor, inlined; 17 of its 23 SOCOM 1 call places are empty, no out-of-line copy	apache-proto-check-g20	2026-12-14		
removed	0x176a20	OrdersMenu::Load: removed with the old orders menu; CHUD::Init calls the new menu set-up 0x4f1160 at its place	apache-proto-check-g20	2026-12-14		
removed	0x176a60	OrdersMenu::ClearText: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x176bc0	CSubMenu::~CSubMenu: removed with the old orders menu (it cited orders.cpp)	apache-proto-check-g20	2026-12-14		
removed	0x176c50	OrdersMenu::Disable: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x176e10	OrdersMenu::Enable: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x1771b0	OrdersMenu::~OrdersMenu: removed with the old orders menu; its call to recoUnInit moved to ~CHUD	apache-proto-check-g20	2026-12-14		
removed	0x177310	OrdersMenu::OrdersMenu: removed with the old orders menu; its call to recoInit2 moved to CHUD::Init	apache-proto-check-g20	2026-12-14		
removed	0x177f10	C2DOrderItem::C2DOrderItem: C2DOrderItem is gone (no RTTI, no vtable)	apache-proto-check-g20	2026-12-14		
removed	0x177fa0	CMD_TABLE::CMD_TABLE: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x17b1a0	CSubMenu::CSubMenu: removed with the old orders menu	apache-proto-check-g20	2026-12-14		
removed	0x17b1c0	C2DOrderItem::Tick: C2DOrderItem is gone (no RTTI, no vtable)	apache-proto-check-g20	2026-12-14		
0x34b4d0	0x309b20	Headset::StopSound: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g20	2026-12-14		
0x34b630	0x309c50	Headset::StopCurrent: 1 of 1 SOCOM 1 call place agrees (sampled)	apache-proto-check-g20	2026-12-14		
0x34b670	0x309c90	Headset::Remove: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g20	2026-12-14		
0x34b870	0x309e50	Headset::ConnectedTick: 1 of 1 SOCOM 1 call place agrees (sampled)	apache-proto-check-g20	2026-12-14		
0x34baf0	0x30a050	Headset::DisconnectedTick: 1 of 1 SOCOM 1 call place agrees (sampled)	apache-proto-check-g20	2026-12-14		
0x34bed0	0x30a390	Headset::SoundSysCallback: 1 of 1 SOCOM 1 call place agrees (sampled)	apache-proto-check-g20	2026-12-14		
0x34bfd0	0x30a480	Headset::DeQueue: 3 of 4 SOCOM 1 call places agree (sampled)	apache-proto-check-g20	2026-12-14		
0x34c1a0	0x30a620	Headset::Queue: 2 of 2 SOCOM 1 call places agree (sampled)	apache-proto-check-g20	2026-12-14		
0x34c360	new	resets the global headset's queue fields (+0x38 = 0, +0x3c = -1) when a headset exists; caller CMission::ReOpen_Unload1 0x225090	apache-proto-check-g20	2026-12-14		
0x34c380	0x30a7c0	Headset::ftsDeleteHeadset: 4 SOCOM 1 call places agree, 1 more in the same block; calls ~Headset 0x34c3c0 as before	apache-proto-check-g20	2026-12-14		
0x34c3c0	0x30a8a0	Headset::~Headset: its only caller is ftsDeleteHeadset on both sides	apache-proto-check-g20	2026-12-14		
0x34c500	0x30a9a0	Headset::Headset: 1 of 1 SOCOM 1 call place agrees (sampled)	apache-proto-check-g20	2026-12-14		
0x34c650	0x30ab10	Headset::FindDevice: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g20	2026-12-14		
0x34c770	0x30ac30	Headset::ftsGetHeadset: 7 SOCOM 1 call places agree, 2 more in the same blocks (sampled)	apache-proto-check-g20	2026-12-14		
0x34c850	0x30ad00	HeadsetAudioShutdown: 2 of 3 SOCOM 1 call places agree; the body is now empty (jr ra)	apache-proto-check-g20	2026-12-14		
0x34c860	0x30ad30	HeadsetAudioInit: its one SOCOM 1 call place agrees (sampled)	apache-proto-check-g20	2026-12-14		
0x367690	new	empty virtual (jr ra) at slot +0x14 of the CSTable vtable 0x5554c0 and of CUIVarSTable 0x556490 (CSTable has no vtable in SOCOM 1); paired with CBeachBall::Uninit by position only	apache-proto-check-g20	2026-12-14		
removed	0x31cc90	CBeachBall::Uninit: its only caller ~CWorld (SOCOM 2 0x264ff0) has no call or flag clear at its place; it was beachball.cpp's only function	apache-proto-check-g20	2026-12-14		
removed	0x3523f0	recoGetWordID: both callers (orders menu) removed; reco_ver2.cpp has no word lookup	apache-proto-check-g20	2026-12-14		
0x4f81c0	0x352510	cbrecoResult: missed pair; the result callback that recoInit2 passes to gsapi_Init on both sides; reads and formats the result; rewritten	apache-proto-check-g20	2026-12-14		guess
0x4f80e0	0x352690	cbrecoNotify: missed pair; the callback that recoSetupLanguage (now inlined into recoInit2) passes to gsapi_NotifySetCallback on both sides; rewritten, prints through 0x4f7ed0	apache-proto-check-g20	2026-12-14		guess
removed	0x3527d0	recoGetNumHeads: its caller CZActionBitmap::HudTick is removed	apache-proto-check-g20	2026-12-14		
removed	0x3527e0	recoStopRecognizing: its 4 callers (orders menu) removed; SOCOM 2 calls gsapi_EngineStop only in recoUnInit	apache-proto-check-g20	2026-12-14		
removed	0x352850	recoGetNextWordID: its caller recoEnableWord removed	apache-proto-check-g20	2026-12-14		
removed	0x352940	recoGetFirstWordID: its caller cbrecoResult no longer calls it	apache-proto-check-g20	2026-12-14		
removed	0x352a00	recoEnableWord: its caller (orders menu) removed; nothing in SOCOM 2 calls gsapi_EngineEnableWords from game code	apache-proto-check-g20	2026-12-14		
removed	0x352a90	recoDisableAllWords: its caller (orders menu) removed	apache-proto-check-g20	2026-12-14		
removed	0x352ae0	recoStartRecognizing: inlined into recoInit2 0x4f8700 (gsapi_EngineStart); its other callers (orders menu, thresholds) removed	apache-proto-check-g20	2026-12-14		
0x4f8520	0x352b70	recoTick: missed pair; stands at its place in CCoreState::Tick under the same guard; the body is now empty and takes the reco object 0x6081a0 (gsapi_ExecServer is called once, in recoInit2)	apache-proto-check-g20	2026-12-14		guess
removed	0x352ba0	recoThresholdDown: its caller OrdersMenu::HandlePad removed	apache-proto-check-g20	2026-12-14		
removed	0x352c90	recoThresholdUp: its caller OrdersMenu::HandlePad removed	apache-proto-check-g20	2026-12-14		
removed	0x352d80	recoSpeechThresholdDown: its caller OrdersMenu::HandlePad removed	apache-proto-check-g20	2026-12-14		
removed	0x352e60	recoSpeechThresholdUp: its caller OrdersMenu::HandlePad removed	apache-proto-check-g20	2026-12-14		
removed	0x352f50	recoSetContextByCol: inlined into recoInit2 0x4f8700 (gsapi_EngineSetImmediateContext, then EngineStart); its other caller SetupTuples removed	apache-proto-check-g20	2026-12-14		
removed	0x353070	recoSetupLanguage: inlined into recoInit2 0x4f8700 (LanguageLoadBuffer, EngineOpen, NotifySetCallback, EngineSetMode in the same order)	apache-proto-check-g20	2026-12-14		
0x4f8940	0x353110	recoGrabMemory: missed pair; loads the language, context and word files from run/reco/ through CFileIO, _malloc and fread as before, citing reco_ver2.cpp where SOCOM 1 cites reco.cpp; now called by main instead of zSysInit	apache-proto-check-g20	2026-12-14		
0x4f8700	0x353310	recoInit2: missed pair; gsapi_Init, the inlined recoSetupLanguage and recoSetContextByCol, three EngineSetParam calls, ErrorGetString, ExecServer, in SOCOM 1's order; caller moved from OrdersMenu's constructor to CHUD::Init 0x4bd3d0	apache-proto-check-g20	2026-12-14		
removed	0x3534c0	recoInit (sets a flag from ftsGetHeadset): its call place in CLoadState::Init is empty in SOCOM 2	apache-proto-check-g20	2026-12-14		
removed	0x172200	__vector_imp<CNode*>::~__vector_imp: inlined; 4 of its 5 call places empty	apache-proto-check-g20	2026-12-14		
0x4afc90	0x1720f0	UnloadTheWorld: 2 of 2 SOCOM 1 call places agree; the same call sequence (landmarks, lights, recycle bin, asset list, CTickLight vector, CPipe::Flush)	apache-proto-check-g20	2026-12-14		
removed	0x1722d0	swap<unsigned>: inlined (the word swaps in 0x4afda0 and the other vector swaps)	apache-proto-check-g20	2026-12-14		
0x4afda0	new	clears and frees the CTickLight vector: calls clear 0x25ce40, swaps with an empty temporary inline, destroys it (~__vector_imp 0x25cdd0); one argument, at the place where UnloadTheWorld called swap; not swap	apache-proto-check-g20	2026-12-14		
removed	0x172270	__vector_deleter<CTickLight>::swap: inlined into the new clear-and-free helper 0x4afda0	apache-proto-check-g20	2026-12-14		
removed	0x172d20	list_deleter<const void*> generic_iterator constructor: inlined; 253 call places empty	apache-proto-check-g20	2026-12-14		
removed	0x172d30	__vector_imp<CGSTexBuffer*>::operator[]: inlined; 6 call places empty, 1 holds unrelated code	apache-proto-check-g20	2026-12-14		
removed	0x172d40	vector_pod<unsigned>::operator[]: inlined; 57 call places empty, the rest hold unrelated code	apache-proto-check-g20	2026-12-14		
removed	0x172d50	list_deleter<const void*> generic_iterator constructor: inlined; 204 call places empty	apache-proto-check-g20	2026-12-14		
0x4afe40	0x172370	LoadWorld: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g20	2026-12-14		
removed	0x172f50	vector_pod<unsigned>::data: inlined; 289 call places empty	apache-proto-check-g20	2026-12-14		
removed	0x173130	compressed_pair_imp first (CTickLight vector): inlined with swap into 0x4afda0	apache-proto-check-g20	2026-12-14		
removed	0x173140	compressed_pair_imp swap (CTickLight vector): inlined with swap into 0x4afda0	apache-proto-check-g20	2026-12-14		
0x25ce40	0x173160	__vector_deleter<CTickLight>::clear: missed pair; sets the size to 0 (SOCOM 1's element loop is empty); called at its SOCOM 1 place in the clear-and-free sequence (now 0x4afda0) and by ~__vector_imp 0x25cdd0	apache-proto-check-g20	2026-12-14		
removed	0x1731b0	__vector_deleter<CTickLight>::~__vector_deleter: inlined into ~__vector_imp 0x25cdd0 (as settled for 0x25cdd0)	apache-proto-check-g20	2026-12-14		
0x4b0b70	0x172e60	testLoad: 2 of 2 SOCOM 1 call places agree (sampled)	apache-proto-check-g20	2026-12-14		
0x4b0c20	0x172f60	__vector_imp<CTickLight>::reserve: at its SOCOM 1 call place in LoadWorld	apache-proto-check-g20	2026-12-14		
removed	0x1736b0	C2DOrderItem::~C2DOrderItem: C2DOrderItem is gone (no RTTI, no vtable)	apache-proto-check-g20	2026-12-14		
0x4b4d50	0x33a870	CameraZoom::Tick: at its SOCOM 1 call place in CCoreState::Tick	apache-proto-check-g20	2026-12-14		
0x4b4e80	0x33a9b0	CameraZoom::OnGoal: 1 of 1 SOCOM 1 call place agrees (sampled)	apache-proto-check-g20	2026-12-14		
0x4b4f90	0x33aad0	CameraZoom::HandleNewZoom: 1 of 1 SOCOM 1 call place agrees	apache-proto-check-g20	2026-12-14		
0x4b5580	0x33aee0	SeeFarther: 3 of 3 SOCOM 1 call places agree; SOCOM 2 adds callers (the wrapper 0x4b56e0 among them)	apache-proto-check-g20	2026-12-14		
0x4b56e0	new	re-applies the saved SeeFarther state (tail call with a $gp flag byte and float); callers CZPauseTest::ClosePauseMenu, CZNewHudMap::SwitchToCompassMap, CZHudMissionCams::CleanupCamera	apache-proto-check-g20	2026-12-14		
0x4b56f0	0x33b050	CameraZoom::HandleZoomIn: at its SOCOM 1 call place in the same caller block	apache-proto-check-g20	2026-12-14		
0x4b58d0	0x33b1e0	CameraZoom::AttachSeal: missed pair; the same single store to a $gp global (jr ra / sw a0), at 3 of 3 SOCOM 1 call places; right after SetGoal and AttachHud as before	apache-proto-check-g20	2026-12-14		
removed	0x353500	recoIsRecognizing: inlined; SOCOM 2's CCoreState::Tick tests bit 1 of the reco object's byte 0x6081d4 at its place after PreDITick	apache-proto-check-g20	2026-12-14		
0x4f8600	0x353520	recoUnInit: the same gsapi shutdown sequence (EngineStop, ErrorGetString, context, EngineClose, LanguageUnLoad); caller moved from ~OrdersMenu to ~CHUD 0x4be9d0	apache-proto-check-g20	2026-12-14		
0x4fd2e0	new	CHealthBar::SetTrans: slot +0x34 (C2D's SetTrans slot) of the CHealthBar vtable 0x5578b0; not C2DOrderItem's, which has no RTTI or vtable in SOCOM 2	apache-proto-check-g20	2026-12-14		
removed	0x17b550	C2DOrderItem::SetTrans: C2DOrderItem is gone (no RTTI, no vtable)	apache-proto-check-g20	2026-12-14		
removed	0x481600	__sinit_orders.cpp: orders.cpp is gone; the new menu's global is built by another initialiser (0x552ad0)	apache-proto-check-g20	2026-12-14		
0x552d60	0x4863b0	__sinit_reco.cpp (now reco_ver2.cpp): missed pair; the same CSTable(0, 1024) construction and registration, then the new reco object 0x6081a0 (constructor 0x4f8cb0, destructor 0x4f8c60) used by the reco_ver2 code; the tool's partner __sinit_vparms.cpp 0x488b40 builds the iostream nInit/wInit objects; the file was renamed, so the pair is by role	apache-proto-check-g20	2026-12-14		guess
0x549c00	0x481300	__sinit_main.cpp: entry 0 of both static-initialiser tables; constructs COurGame (0x180650, which builds the game states) and registers ~COurGame 0x1801e0 as SOCOM 1 registers 0x1401e0; not __sinit_database.cpp (sampled, wrong pair)	apache-proto-check-g20	2026-12-14		
0x1801e0	0x1401e0	COurGame::~COurGame: slot +8 of the COurGame vtable on both sides; registered by __sinit_main.cpp on both sides	apache-proto-check-g20	2026-12-14		
0x180650	new	COurGame::COurGame (guess): CGame constructor, CMenuState and CCinematicState built inline (their vtables, "MenuState", "Cinematic", dlgIntroScreen.rdr), the CLoadState, CCoreState, CExitState, CMPExitState, CShutdownState and CRebootState constructors called; SOCOM 1 does all of this in __sinit_main.cpp; caller 0x549c00	apache-proto-check-g20	2026-12-14		
0x1807d0	0x140760	CRebootState::~CRebootState: slot +8 of the CRebootState vtable on both sides	apache-proto-check-g20	2026-12-14		
0x180880	0x140980	CShutdownState::~CShutdownState: slot +8 of the CShutdownState vtable on both sides	apache-proto-check-g20	2026-12-14		
0x180930	0x140ba0	CMPExitState::~CMPExitState: slot +8 of the CMPExitState vtable on both sides	apache-proto-check-g20	2026-12-14		
0x180a00	0x140dd0	CExitState::~CExitState: slot +8 of the CExitState vtable on both sides	apache-proto-check-g20	2026-12-14		
0x180ad0	0x141000	CMenuState::~CMenuState: slot +8 of the CMenuState vtable on both sides	apache-proto-check-g20	2026-12-14		
0x180bb0	0x141240	CSaferStr::~CSaferStr: the CEntity constructor and destructor call it on both sides (its other callers are unpaired); body now the new string destructor and delete	apache-proto-check-g20	2026-12-14		
0x180c10	0x141420	CGameState::~CGameState: slot +8 of the CGameState vtable on both sides	apache-proto-check-g20	2026-12-14		
0x180cb0	new	copies a name into a 64-byte buffer at +0x30 (tail call to strncpy); its only caller is the COurGame constructor 0x180650	apache-proto-check-g20	2026-12-14		
0x180cc0	0x1421e0	basic_string default constructor: missed pair; zeroes the 12-byte new-library string; stands at 8 SOCOM 1 call places of the allocator constructor in paired callers (CEntity constructor, CGameMenu constructor, CUIListBox and C2DButton LoadSpec); the overload changed	apache-proto-check-g20	2026-12-14		guess
0x180ce0	new	CGameState::CGameState(const char*) (guess): stores the CGameState vtable, then SetName's body inline (free, strdup citing zgame.h); its only caller builds CMenuState inside the COurGame constructor 0x180650	apache-proto-check-g20	2026-12-14		
0x180d70	0x141630	main: the entry point on both sides	apache-proto-check-g20	2026-12-14		
0x180ed0	0x141cb0	basic_string::reserve: missed pair; the same length checks with fprintf and abort, new, memcpy and delete; at SOCOM 1's call place in the CGameMenu constructor; rebuilt for the new string library	apache-proto-check-g20	2026-12-14		
0x180ec0	new	new empty CGameState virtual at slot +0x28 (jr ra), in the CGameState vtable and 6 state vtables that keep it	apache-proto-check-g20	2026-12-14		
removed	0x1426c0	CMenuState::CMenuState: inlined into the COurGame constructor 0x180650 (it stores the CMenuState vtable 0x5569e0 and "MenuState")	apache-proto-check-g20	2026-12-14		
0x1818f0	0x141920	operator new[]: missed pair; stands at the call places of 25 of its 29 SOCOM 1 callers; now calls operator new where SOCOM 1 jumped to the game's debug array allocator	apache-proto-check-g20	2026-12-14		
0x181580	0x141780	operator delete: at 702 of its SOCOM 2 call places SOCOM 1 calls 0x141780; now the library's delete instead of the game's debug one	apache-proto-check-g20	2026-12-14		
0x181560	0x141750	operator delete[]: 22 SOCOM 1 call places agree (sampled)	apache-proto-check-g20	2026-12-14		
0x181910	new	throws std::bad_alloc (stores the bad_alloc vtable, calls __throw, __unexpected path); no callers, referenced from exception data 0x505b80; library code	apache-proto-check-g20	2026-12-14		
0x181990	new	std::bad_alloc::~bad_alloc: in the bad_alloc vtable 0x553550; library code	apache-proto-check-g20	2026-12-14		
0x1819f0	new	std::bad_alloc::what: returns "bad_alloc"; in the bad_alloc vtable 0x553550; library code	apache-proto-check-g20	2026-12-14		
0x181a00	0x141930	operator new: at 439 of its SOCOM 2 call places SOCOM 1 calls 0x141930; now the library's throwing new (bad_alloc) instead of the game's debug one	apache-proto-check-g20	2026-12-14		
removed	0x1429a0	basic_string::CharArray::reserve (old reference-counted string): gone with the old string; its only caller (CMenuState constructor) is inlined	apache-proto-check-g20	2026-12-14		
removed	0x142ac0	basic_string::CharArray::makeUnique (old reference-counted string): gone with the old string	apache-proto-check-g20	2026-12-14		
removed	0x142bf0	allocator<char>::allocate (pool allocator through the zmalloc pools): 4 of 5 callers unpaired, the fifth's place holds unrelated code	apache-proto-check-g20	2026-12-14		
removed	0x142cf0	_zmalloc<twenty>::acquire: its only caller allocator<char>::allocate is removed	apache-proto-check-g20	2026-12-14		
removed	0x142d80	_zmalloc<sixteen>::acquire: its only caller allocator<char>::allocate is removed	apache-proto-check-g20	2026-12-14		
removed	0x142e10	_zmalloc<twelve>::acquire: its only caller allocator<char>::allocate is removed	apache-proto-check-g20	2026-12-14		
removed	0x142ea0	_zmalloc<four>::acquire: its only caller allocator<char>::allocate is removed	apache-proto-check-g20	2026-12-14		
removed	0x142f30	allocator<char> copy constructor: empty, inlined; 4 of 5 callers unpaired	apache-proto-check-g20	2026-12-14		
0x252000	new	name setter of the material code (free and strdup citing int_material.cpp, lines 64 and 65); caller CMaterialExArray::SetDefaultMaterial, where SOCOM 1 inlines the same code; not CGameState::SetName	apache-proto-check-g20	2026-12-14		
removed	0x142650	CGameState::SetName: inlined into the new CGameState(const char*) constructor 0x180ce0 (free / strdup citing zgame.h)	apache-proto-check-g20	2026-12-14		
removed	0x173260	getopt: gone; SOCOM 2's process_arguments fills a new option map (0x369510, 0x369430, 0x369630) and no "Error in argument" string is left	apache-proto-check-g20	2026-12-14		
0x4b0dc0	0x1735e0	process_arguments: at its SOCOM 1 call place in main	apache-proto-check-g20	2026-12-14		
0x4ed6e0	0x1416d0	Reboot: 2 of 2 SOCOM 1 call places agree (zVid_Assert, CGameMenu::SwitchMenu)	apache-proto-check-g20	2026-12-14		
0x4fef50	new	constructor of a new 8-byte zmalloc pool (guess _zmalloc<eight>; the four/twelve/sixteen/twenty constructors' body with element size 8); called by the initialiser 0x553180	apache-proto-check-g20	2026-12-14		
0x4fefa0	new	init_page of the new 8-byte zmalloc pool (calloc citing mem_overload.cpp); caller 0x4fef50	apache-proto-check-g20	2026-12-14		
0x4feea0	0x142300	_zmalloc<four>::init_page: called by its constructor 0x4fee50 as before; calloc now cites mem_overload.cpp, not main.cpp (sampled)	apache-proto-check-g20	2026-12-14		
0x4ff0a0	0x1423e0	_zmalloc<twelve>::init_page: called by its constructor 0x4ff050 as before; cites mem_overload.cpp (sampled)	apache-proto-check-g20	2026-12-14		
0x4ff1b0	0x1424c0	_zmalloc<sixteen>::init_page: called by its constructor 0x4ff160 as before; cites mem_overload.cpp (sampled)	apache-proto-check-g20	2026-12-14		
0x4ff260	0x142560	_zmalloc<twenty>::_zmalloc: element size 20, calls its init_page 0x4ff2b0 as before; called by the initialiser 0x553180 (sampled)	apache-proto-check-g20	2026-12-14		
0x4ff2b0	0x1425a0	_zmalloc<twenty>::init_page: called by its constructor 0x4ff260 as before; cites mem_overload.cpp (sampled)	apache-proto-check-g20	2026-12-14		
```

## Still unsure

These contradict rows settled in `hud-a.md`, or belong to another checker's list, so they are left out
of the block. Each has the line to use if its owner agrees.

- **0x5507a0 is `__sinit_thezoom.cpp`** (SOCOM 1 0x485ee0, a row of the game list). `hud-a.md` settled
  0x5507a0 `new` after finding it is not `__sinit_hud_lensflare.cpp`; the table order and its data
  block name it. Line:
  `0x5507a0	0x485ee0	__sinit_thezoom.cpp: CSTable only, right before __sinit_st_exit.cpp in both tables (SOCOM 1 entries 111/112, SOCOM 2 138/139, st_exit already paired); its data block 0x5fce60-0x5fceb8 is used only by the new zoom code 0x4b4a10-0x4b4b40 just before CameraZoom::Tick	apache-proto-check-g20	2026-12-14		`
- **0x550690 is `__sinit_options.cpp`** (SOCOM 1 0x4815c0, a row of the root list). `hud-a.md` settled
  it `new` after finding it is not `__sinit_hud_letterbox.cpp`. Line:
  `0x550690	0x4815c0	__sinit_options.cpp: CSTable only, right after __sinit_database.cpp in both tables (SOCOM 1 entries 3/4, SOCOM 2 135/136); its data block 0x5fcd98-0x5fcdd0 follows database's and, like SOCOM 1's (0x496718-0x496750, the same 0x38 bytes), no code uses it; options code 0x4b0dc0 follows database code	apache-proto-check-g20	2026-12-14		`
- **0x4d26f0 is `MapCompass::Draw`** (SOCOM 1 0x3ebf50), not `recoIsRecognizing` (settled `removed`
  in the block). `hud-a.md` settled 0x3ebf50 `removed` ("SOCOM 2's CCoreState::Tick no longer calls
  it"); it does, at `CCoreState::Tick` +0x3dc. SOCOM 1 calls `MapCompass::Draw` and then
  `recoIsRecognizing` there; SOCOM 2 inlines the second, so the tool gave its name to the first. Line:
  `0x4d26f0	0x3ebf50	MapCompass::Draw: now empty (jr ra); CCoreState::Tick still calls it at its SOCOM 1 place, after the last DrawPhase, with the compass object (CHUD + 0x4ed0) and the camera; it sits between MapCompass::Tick 0x4d1b20 and MapCompass::SetTrans 0x4d2700 as in SOCOM 1	apache-proto-check-g20	2026-12-14		`
- **0x5505d0 is `__sinit_database.cpp`** (SOCOM 1 0x481510). 0x5505d0 is a row of list
  `Apps/FTS/hud` b (the tool pairs it with `__sinit_hud_main.cpp` 0x486de0; `hud-a.md` puts hud_main's
  initialiser at 0x5509c0). With 0x549c00 settled to `__sinit_main.cpp`, 0x481510 waits for this line:
  `0x5505d0	0x481510	__sinit_database.cpp: the same calls (nInit, wInit, CSTable, the CZAR global); its data block 0x5fcc80-0x5fcd98 is used only by LoadWorld, as SOCOM 1's 0x496600-0x496718 is	apache-proto-check-g20	2026-12-14		`
- **Guesses** (flag `guess` in the block): the reco callbacks 0x4f81c0 / 0x4f80e0 and `recoTick`
  0x4f8520 are paired by role (the same registration or call place, rewritten bodies);
  `__sinit_reco.cpp` 0x552d60 by role across the file rename; 0x180cc0 as the string default
  constructor where SOCOM 1 called the allocator overload. If rewrites should count as new, these
  become `new` / `removed` pairs.

## Open questions for the user

1. **The new command menu** (SOCOM 2 0x4ed770-0x4f5560, initialisers 0x5528e0 and 0x552ad0): one
   or two source files under `Apps/FTS/game` (for example `ordersmenu.cpp` and `ordersmenu_item.cpp`,
   the name SOCOM 2 cites), or keep the name `orders.cpp`?
2. **reco_ver2.cpp:** rename `reco.cpp` for SOCOM 2 (0x4f7ed0-0x4f8cb0, initialiser 0x552d60)?
3. **mem_overload.cpp:** move the zmalloc pools (0x4fee50-0x4ff2b0 in these lists, the new pools
   0x4fef50 and 0x4ff370, initialiser 0x553180) from `main.cpp` to a new `Apps/FTS/mem_overload.cpp`?
4. **Library code in main.cpp's range** (0x180cc0, 0x180ed0-0x181a00: the new string's constructor,
   `reserve` and destructor, `operator new` / `delete` / `new[]` / `delete[]`, `std::bad_alloc`): give it
   to the MSL provider? In SOCOM 1 `main.cpp` defined debug versions of the operators; SOCOM 2 uses the
   library's.
5. **thezoom.cpp's start:** does the new zoom and lens code 0x4b4940-0x4b4b40 (it uses the data block
   of 0x5507a0) belong to `thezoom.cpp`? `fts-state.md` reaches the same open point from the state
   side; 0x4b48c0 just before it is st_core's (registered by st_core's initialiser 0x5506e0).
6. **The option map** 0x368e40-0x369be0 that replaces `getopt`: `options.cpp` or a new file?
7. **Template helpers inside zar code** (0x1ff790-0x1ff8b0, including the exact `vector_pod<unsigned>`
   `begin` 0x1ff8b0 and `end` 0x1ff7a0 that the tool gives to the game list): owner the zar file
   around them (between `_countKeys` 0x1ff4f0 and `fixupKey` 0x1ff8c0)?

## Hints for other modules' checkers

- **Apps/FTS/hud b:** 0x5505d0 is `__sinit_database.cpp` (line above), not `__sinit_hud_main.cpp`.
- **Apps/FTS/hud (CHealthBar):** 0x4fd2e0 is settled here as `CHealthBar::SetTrans`; the class's
  vtable is 0x5578b0 (destructor 0x4fd9a0, `Tick` 0x4fd700 at +0x38).
- **Speech middleware / iostream initialisers:** `__sinit_vparms.cpp` 0x488b40 (only `nInit` and
  `wInit`) loses its tool partner 0x552d60, which is reco's initialiser.
- **The owner of CSTable (and zUI for CUIVarSTable):** `CSTable` is virtual in SOCOM 2: vtable 0x5554c0 with 0x367a20,
  0x367b30, `FindString` 0x367940, the empty 0x367690 and 0x367790; `CUIVarSTable` 0x556490 overrides
  slot +0x18 with 0x409550. SOCOM 1 has no `CSTable` vtable.
- **Material code:** 0x252000 is a name setter citing `int_material.cpp` (settled `new` here); its
  owner is the material file, not `main.cpp`.
- **zCharacter:** 0x286ba0 is the three-word constructor of `__sinit_char_type.cpp`'s object at
  0x5bcc20 (settled `new`).
- **C library:** 0x180ed0 (`reserve`) and 0x180cc0 (default constructor) are settled to SOCOM 1's old
  string members; the tool's pair of 0x180ed0 with 0x2234b0 `CharArray::addRef` is replaced.
- **Any C2D subclass:** SOCOM 1's C2D slot +0x20 and later is SOCOM 2's slot + 0x10; the four new
  slots +0x20 to +0x2c are 0x22de10-0x22de70 in `C2D`.
- **Lists:** `build/apache-proto/lists/Apps-FTS-b.md` is older than the other Apps/FTS lists, is not
  in `Apps-FTS.json` and repeats 22 rows of list a with the old owner ranges; it looks stale.

## How the tool did

Apps/FTS/game a:

| class | rows | right | wrong |
|---|---|---|---|
| exact | 20 (cross-checked) | 20 | 0 |
| deviating | 42 (29 in the list, 15 sampled, the rest cross-checked) | 39 | 3 (0x367690, 0x4fd2e0, 0x549c00) |
| unsure | 5 | 2 | 3 (0x286ba0, 0x4afda0, 0x4d26f0) |
| new | 15 | 15 | 0 |
| removed | 78 | 69 | 8 missed pairs (0x173160, 0x33b1e0, five reco functions, `__sinit_reco.cpp`), 1 still unsure (0x485ee0) |

Apps/FTS a (root):

| class | rows | right | wrong |
|---|---|---|---|
| exact | 10 | 10 | 0 |
| deviating | 22 (11 in the list, 15 sampled, the rest cross-checked) | 22 | 0 (8 zmalloc rows have the wrong owner file) |
| unsure | 3 | 2 | 1 (0x252000) |
| new | 11 | 9 | 2 missed pairs (0x1818f0, 0x180cc0) |
| removed | 15 | 10 | 4 missed pairs (0x141cb0, 0x1421e0, 0x141920, 0x481300), 1 still unsure (0x4815c0) |

- Samples: game 14 of 15 confirmed (0x549c00 wrong); root 15 of 15.
- What the tool missed most:
  - **moved callers:** when a rewrite moved the call (`recoInit2` from the orders menu to `CHUD::Init`,
    `recoGrabMemory` from `zSysInit` to `main`), the tool found no call place and wrote `removed`;
    callee sequences and file-name strings pair them;
  - **pairing by position or by a global:** `CBeachBall::Uninit` with an empty `CSTable` virtual,
    `C2DOrderItem::SetTrans` with `CHealthBar::SetTrans`, `CGameState::SetName` with a same-shaped
    material setter (0.929);
  - **initialisers paired by their calls:** every file's initialiser builds a `CSTable`, many also
    `nInit` / `wInit`; table order and the data blocks' code users decide them (`__sinit_main.cpp`,
    `__sinit_database.cpp`, `__sinit_options.cpp`, `__sinit_thezoom.cpp`, `__sinit_reco.cpp`);
  - **inlining across the pair:** `swap` taken for the clear-and-free helper that inlines it;
    `recoIsRecognizing` for the now-empty `MapCompass::Draw` at the next call place.
