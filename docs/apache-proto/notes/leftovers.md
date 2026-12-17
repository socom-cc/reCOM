# Stage 2: the leftovers list (tenth wave, 2026-12-17)

List `leftovers` (`build/apache-proto/wave10/leftovers.md`): 272 uncertain rows of the map that no
checker had settled (221 new, 48 removed, 2 unsure, 1 deviating). Checked by
`apache-proto-check-g36` at HEAD 77b43971; the checker did not write the tool.

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is
the SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Block rows give the SOCOM 2 address
first.

Result: 262 rows are settled in 251 block lines (eleven pairs inside the list each take one line).
The block holds 14 missed pairs, 1 deviating pair confirmed below the line, 31 removed rows and 205
new rows. Four list rows were settled by other checkers while this list was open; this note agrees
with them and leaves them out of the block. Five rows contradict settled rows (see "Conflicts")
and one is still unsure.

## What the list covers

| module (owner in the list) | rows | outcome |
|---|---|---|
| no owner, removed | 7 | 6 removed; `@136@~CTickerTapeText` 0x3b2b80 was settled by unowned-b |
| Apps/FTS game: orders.cpp, reco.cpp | 5 | 0x176a10 removed; four new reco helpers |
| Apps/FTS hud: hud_linemap.cpp | 2 | one missed pair (FindValid) |
| Apps/FTS main.cpp | 46 | two missed zmalloc pairs, a new 24-byte pool (to mem_overload.cpp); MD5 (2 new) and SHA (3 missed pairs), library; 34 rows that are data, not code; 0x1422c0 was settled by unowned-c |
| Apps/FTS state: st_mpexit.cpp | 2 | one missed pair (CompareSeals) |
| zAI: ai_astar, ai_events, ai_mapio | 6 | two missed pairs (ReadCellTable), two new |
| zCamera: camera.cpp | 1 | still unsure |
| zEntity: pickup_main.cpp | 1 | settled by unowned-a (0x286ca0) |
| zFTS: fts_mission, fts_player | 3 | one missed pair, one new |
| zGrid: grid_clutter.cpp | 1 | removed |
| zNetwork: zNetMedius.cpp | 65 | all new: two chat-deque templates and the CAcctDB unit; owners kept (see "Open questions") |
| zParticle | 23 | 22 removed (inlined); `CPnt4D::CPnt4D()` was settled by unowned-a |
| zReader: zrdr_edit.cpp | 1 | deviating pair confirmed below the line |
| zRender: zrndr_init, zrndr_pipe | 3 | all three in "Conflicts" |
| zSeal | 7 | one missed pair, one removed, two new; two rows in "Conflicts" |
| zUI: zui_cleanup, zui_skb | 73 | three missed pairs; 57 new rows of the Korean input unit, 10 new rows of zui_skb_srv.cpp |
| zVisual: vis_ripplefx.cpp | 26 | all new |

## Findings

### Missed pairs

- **0x4cfd80 = 0x3e8f90 `CAiLinePtItr::FindValid`** (hud_linemap.cpp): the same calls
  (`CAiMap::GetCellCenter`, then `WorldToDraw` through the new wrapper 0x4cfe70), right before
  `IsValid` 0x4cfe40 (paired with 0x3e9060) as in SOCOM 1.
- **0x4ff050 = 0x1423a0 and 0x4ff160 = 0x142480**, `_zmalloc<twelve>` and `_zmalloc<sixteen>`
  constructors: each calls its own `init_page` (paired); the caller moved from `__sinit_main.cpp`
  to the mem_overload initialiser 0x553180 (the reasoning of unowned-c for `_zmalloc<four>`).
  0x4ff370 and 0x4ff3c0 are a new 24-byte pool and its `init_page`; the name
  `_zmalloc<twentyfour>` is a guess from the siblings (flag `guess`).
- **0x4e5e60 = 0x3fcdc0 `CompareSeals`** (st_mpexit.cpp): only caller `SetStatLbUiVar` and a
  `strcmp` on both sides, opcode similarity 0.83; fts-state reached the same pair.
- **0x1bb310 = 0x1899c0 and 0x1bb3c0 = 0x189b10, `ReadCellTable<links>` and `<regions>`**
  (ai_mapio.cpp): each calls the same paired `vector_imp<...>::resize`; SOCOM 1's caller
  `CAiMap::Read` became four version readers 0x1b9ec0..0x1ba550.
- **0x22c740 = 0x200ac0 `~__list_deleter<CSpawners::spawn_map>`** (fts_player.cpp): the same
  node walk with two deletes, SOCOM 1's two `compressed_pair::second` calls inlined.
- **0x31dcf0 = 0x2e0d60**, seal_unit.cpp's copy of `compressed_pair<...>::second` (returns a0):
  emitted in seal_unit's range on both sides, sharing the caller `GetLeader`, right before it.
- **0x409730 = 0x3bd810 `~CUIVariableSpec`** (zui_cleanup.cpp): the same calls (the free is now
  mem_overload's 0x4fe630), the string "zui_cleanup.cpp", the caller `CMission::PreOpen` and the
  same place before the `CUIVariableSpec(_zrdr*)` constructor. SOCOM 2's derived spec
  destructors inline it, so the tool saw one caller against eleven.
- **0x4118f0 = 0x3c90d0 and 0x411900 = 0x3c9120**, the two `compressed_pair::first` copies of
  zui_skb.cpp's key vectors: both called by the outer `insert` 0x411310 (= 0x3c8a70) as in
  SOCOM 1, taken in SOCOM 1's order (the bodies are equal).
- **SHA-1, library**: 0x537ca0 = 0x4136f8 `SHSTransform` (round constant 0x5a827999),
  0x539c10 = 0x415fb4 `longReverse`, 0x539c40 = 0x416444 `SHAtoByte`; their callers are SHAUpdate
  0x47f068 and SHAFinal 0x47f210 as on SOCOM 1's side. The SOCOM 1 partners are in another list
  (see "Hints").

### Removed

- **Inlined at every call place**: `list_deleter<const void*>::end` 0x1dc380,
  `CMatrix::operator const float(*)[4]` 0x226a60, `vector_pod<unsigned>::cap` 0x235960,
  `CPnt4D::Sub` 0x23a2c0. The SOCOM 2 partners of their callers call nothing like them.
- **Particle drawing**: `DrawOne` 0x238260 and `Flush` 0x2399f0 are inlined into
  `Particle::Draw` 0x269fa0, which now calls the BufferElement draws, `zSysSprGetPacket` and
  `zSysFifoKick` itself.
- **Particle sequence templates** (18 rows): `Props::Branch` now copies its three vectors through
  the new copy constructors 0x26db90/0x26dbe0/0x26dc40 (settled), which inline begin, end,
  alloc and the `__vector_deleter` constructor; `Branch` calls `~__vector_imp` directly, so the
  three `~vector` go; the `~__vector_deleter` and `swap` copies are inlined into their paired
  callers. This confirms the zGrid-zParticle verdicts.
- **Gone with their class or file**: the `@128@~CycleItem` thunk 0x3bc0c0 (CycleItem dropped
  with CCycleButton), `__sinit_pttserver.cpp` 0x488ae0 (pttserver.cpp is gone),
  `__sinit_vparms.cpp` 0x488b40 (SOCOM 2's LPC-10 is the rebuilt rt_lpc10 of the voice library,
  lib-sound-rsa; unowned-b found no SOCOM 2 initialiser to pair with it), orders.cpp's
  identity copy 0x176a10 (orders.cpp is gone).
- **Folded into new code**: the `list<C2D*>` copy constructor 0x315890 (inlined into the new
  C2DPoly copy constructor 0x3618e0), `~CClutterAnim` 0x21c640 (the manager destructor now calls
  `ClearAnimations`), and the `compressed_pair_imp` constructor 0x2c5650 (inlined into
  `insert` 0x303f50; the byte-equal 0x303de0 is an iterator copy of the new sorted insert in
  `CSealCtrlAi::PreTick`, which SOCOM 1's never called).

### New

- **reco**: 0x4f8440 and 0x4f84b0 are the per-language file-name and folder switches of
  `recoGrabMemory`; 0x4f8530 and 0x4f85b0 set flag bits of byte +0x34 for the command menu.
- **MD5** 0x5365d0 and 0x537380 are library code in the read-only range (owner empty).
- **Data, not code (flag `not-code`)**: 34 rows from 0x539f68 to 0x549970 are RTTI records and
  base lists (CInGameWeaponSel, CZActionBitmap, CLensFlareManager, CWeaponSel, CMPExitState,
  CMPExitMenu, CShutdownState, CRebootState), jump tables (LoadWorld, cbrecoNotify, the language
  switch, CZPauseMenu), strings and codec tables. The tool cut them as functions. They are settled
  `new` with owner empty and the new flag `not-code`, so later stages can skip them.
- **zAI**: 0x1b2f50 returns the map's +0xe4; 0x1b13c0 is the shared deleting destructor of
  `list<const void*>` (six container destructors call it).
- **zFTS**: 0x224720 is the anim-set unload that SOCOM 1's `CMission::Close` did inline.
- **zSeal**: 0x323d50 tests whether two seal bodies are in the same unit (caller
  `AllowCommandHOLDPOS`); it is not `GetRemoteAiState`, which is settled to 0x31b940.
- **zNetwork**: 0x443f70 and 0x444020 are the chat deque's pop and push_back (lobby_chat's range
  in unowned-b). 0x4495f0..0x44fce0 is the `CZUniversInformationServer::CAcctDB` unit
  (initialiser 0x5503f0; RTTI names CAcctDB and CSMGetServerList): the account database kept as
  a CSaveModule ("AcctInfo"), the server list 0x5e93e0 and the universe list 0x5e9400, the
  "GetServerList" command and its state machine, and their vector templates. 0x44fcf0 is a tail
  call to `MediusCloseBare` right after it.
- **zUI, Korean input unit** (placement B1, 0x411ea0-0x415c60, initialiser 0x54f500): 57 rows,
  owner left empty until B1 is decided. Compose, the pending-jamo buffer, the rules reader and
  their vector templates.
- **zUI, zui_skb_srv.cpp** (0x415cc0-0x4163d0): 10 rows, owner zui_skb_srv.cpp by data, as B7 and
  unowned-b say (the map's zui_skb.cpp was the tool's position guess).
- **vis_ripplefx.cpp**: 26 rows of the new ripple effect, owner from the coordinator's range row.
  SOCOM 1's `CRipple` functions are all paired (node_wave), so none of these is a missed pair.

## Still unsure

- **0x215d70 / 0x1ec5c0 `CAppCamera::GetThirdPersonCamPos`** (unsure, 0.434). SOCOM 2 has two
  similar functions, 0x215d70 and 0x216070. 0x215d70 holds SOCOM 1's place and has the better
  opcode ratio (0.78 against 0.69), but SOCOM 1's constants 28 and 14 survive only in 0x216070,
  and the SOCOM 1 callers' partners split between the two. Not in the block.

## Open questions

1. **zLobby** (the brief: record, do not change owners). The chat-deque rows 0x443f70 and 0x444020
   lie in lobby_chat.cpp's range (unowned-b), and the CAcctDB unit 0x4495f0..0x44fce0 is a lobby
   unit of its own (initialiser 0x5503f0, gp block 0x559d7c..0x559d90). The block keeps the map's
   `src/gamez/zNetwork/zNetMedius.cpp` for all 65 rows. Should they move to `src/gamez/zLobby/`
   (`lobby_chat.cpp`, and a name for the CAcctDB unit; no file-name string; unowned-b's candidate
   `lobby_file.cpp` comes from Fireteam Bravo 1 and is weak)? Which unit holds 0x44fcf0?
2. **Korean input unit** (B1): 57 rows have no owner until B1 is decided
   (recommended `src/gamez/zUI/zui_skb_korean.cpp`, a guessed name).
3. **The flag `not-code`**: keep it for the 34 data rows, or drop those rows from the map?
4. **mem_overload.cpp** for 0x4ff050..0x4ff3c0, as unowned-c's question 16.
5. **The MD5 and SHA rows** (owner empty): Medius library code, as SOCOM 1's SHA was?

## Hints for other checkers

- **The SHA-1 family is in SOCOM 2**, outside this list: 0x47efa0 = SHAInit 0x413660, 0x47f068 =
  SHAUpdate 0x416080, 0x47f210 = SHAFinal 0x416284, and 0x47f338 is probably endianTest 0x416554.
  The SOCOM 1 rows are in the unchecked list "(provider Medius)-c". This contradicts
  lib-sound-rsa's "S2 has MD5 and no SHA initial words".
- **0x2a0fc0 = 0x17d9a0 `Rfloat::Rfloat`** (outside this list): the same body plus `return this`,
  emitted next to `Rfloat::operator float` 0x2a0f50 (see "Conflicts"). It contradicts g11's
  `removed 0x17d9a0` and g22's `0x2a0fc0 new`.
- **CAiTarget fields moved by +0x14** in SOCOM 2 (times +0x4c/+0x50/+0x54, last known position
  +0x58..+0x60), by SetTarget, OnSetVisible and UpdateLastKnownPosW.
- **0x303d20..0x303e00** are the iterator helpers of `CSealCtrlAi::PreTick`'s new sorted insert;
  their bytes equal SOCOM 1 container helpers, so do not pair them by bytes.
- **0x1b2f50 is not `CAiMap::dummy_cell`** 0x1871a0 (settled removed) although they share callers:
  it returns +0xe4 of the map, not a gp address.
- **The tool counts data as functions** in the read-only range from 0x5365d0: only the MD5 and SHA
  rows there are code.

## The 0.70 line

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 0 | 0 | 0 |
| 0.30 to 0.50 | 1 | 0 (0x215d70 0.434, still unsure) | 0 |
| 0.50 to 0.70 | 1 | 1 (0x2795c0 0.636, flag `below-line`) | 0 |
| 0.70 and above, all | 1 | 0 | 1 (0x33c230 0.800: its partner is 0x300300, see "Conflicts") |

0x2795c0 is the `cdeque` iterator constructor of zrdr_edit.cpp: the deque copy reaches it on both
sides (SOCOM 1 copy constructor, `make_iterator`, 0x245010; SOCOM 2 copy constructor 0x2788c0,
0x278940, 0x2791f0, 0x2795c0). It copies six words where SOCOM 1's copies three because the
iterator grew in the newer library.

## Conflicts

These rows are left out of the block. Each line below can replace the settled row named.

- **0x54bbb0 = 0x482f50 `__sinit_zrndr_init.cpp`**, against g5's `0x54bbb0 new`. Both build only
  the iostream Init objects. Both sit between zrdr_parse's and zrndr_pipe's initialisers (SOCOM 1
  slot 62, SOCOM 2 slot 61). Their objects follow zrdr_parse's (SOCOM 1 0x51e030/0x51e040 after
  0x51e000..0x51e020; SOCOM 2 0x5bc2d0/0x5bc2e0 after 0x5bc2b0/0x5bc2c0). `zRndrInit` (0x27ad60 =
  0x245370) lies between those files' code. unowned-b's hint says the same. Line:
  `0x54bbb0	0x482f50	__sinit_zrndr_init.cpp: missed pair; iostream objects only, the same table slot between zrdr_parse and zrndr_pipe and the same .bss place after zrdr_parse's	apache-proto-check-g36	2026-12-17	src/gamez/zRender/zrndr_init.cpp	`.
- **0x2800a0 = 0x249ac0 and 0x280110 = 0x249b50**, the `clear` of `vector_imp<CTexPalette*>` and
  of `vector_imp<CTexHandle*>`, against g3's `removed 0x249ac0` and `removed 0x249b50` ("done by
  0x27ffe0's stores"). Each has the same 8 bytes and sits between the `swap` and the constructor
  of its `vector_imp`, as in SOCOM 1. Their caller 0x27fff0 is called by `CGameMenu::Clear` and
  `CPipe::Flush`, two of SOCOM 1's three callers. Lines:
  `0x2800a0	0x249ac0	vector_imp<CTexPalette*>::clear: missed pair; same body, between its swap and constructor as in SOCOM 1; reached from CGameMenu::Clear and CPipe::Flush through 0x27fff0	apache-proto-check-g36	2026-12-17	src/gamez/zRender/zrndr_pipe.cpp	` and
  `0x280110	0x249b50	vector_imp<CTexHandle*>::clear: missed pair; same body, between its swap and constructor as in SOCOM 1; reached from CGameMenu::Clear and CPipe::Flush through 0x27fff0	apache-proto-check-g36	2026-12-17	src/gamez/zRender/zrndr_pipe.cpp	`.
- **0x33c230 = 0x300300 `CAiTarget::GetTimeSinceLastSighting`**, against g21's `removed
  0x300300`; the list's unsure pair with `GetTimeAcquired` 0x3002e0 is wrong. CAiTarget's fields
  moved by +0x14 (see "Hints"), and 0x33c230 reads +0x54, the field SOCOM 1's
  `GetTimeSinceLastSighting` reads (+0x40); `GetTimeAcquired` reads +0x38. Six of its 13 callers
  are partners of 0x300300's callers (OnSeeCorpse, AcquireAiAware, AttackTick, PreTick,
  HandleEvent, CAiSRush::Tick). Only one, `CTurret::AcquireTarget`, is a partner of
  GetTimeAcquired's caller. No other SOCOM 2 function has this shape. Lines:
  `0x33c230	0x300300	CAiTarget::GetTimeSinceLastSighting: reads +0x54 (SOCOM 1 +0x40; CAiTarget fields moved by +0x14); 6 of its 13 callers are partners of 0x300300's	apache-proto-check-g36	2026-12-17	src/gamez/zSeal/ai_target.cpp	` and
  `removed	0x3002e0	CAiTarget::GetTimeAcquired: no SOCOM 2 function reads the acquired time (+0x4c) this way; its only caller CTurret::AcquireTarget now calls 0x33c230	apache-proto-check-g36	2026-12-17		`.
- **0x2a0f50 = 0x17d930 `Rfloat::operator float`**, against g22's `0x2a0f50 new`. The bodies
  match instruction for instruction apart from one moved nop (opcode similarity 0.96): the
  `rand` call and the 2^-31 scale.
  SOCOM 2 emits this inline function out of line in the new unit around 0x2a0bf0, next to
  `Rfloat::Rfloat` 0x2a0fc0 (see "Hints"). Line:
  `0x2a0f50	0x17d930	Rfloat::operator float: missed pair; the same body (rand times 2^-31 over the range), an out-of-line copy of the inline function in the new unit around 0x2a0bf0	apache-proto-check-g36	2026-12-17		`.

## Settled rows

```
release	prototype	basis	checker	date	owner	flags
removed	0x1dc380	list_deleter<const void*>::end: no SOCOM 2 function has its body, and the partners of its 11 callers (CEntityItr::Advance, CCharacterType::Parse, the st_exit and st_mpexit helpers, GetTeamMembers, CAiSBreach::Tick, Particle::Render) call nothing like it; inlined	apache-proto-check-g36	2026-12-17	||	
removed	0x226a60	CMatrix::operator const float(*)[4] (returns a0): the SOCOM 2 partners of its three callers (ComputeFacadeMatrix 0x25d520, CLensFlareSaturate::Tick 0x4c1810, __sinit_seal_ailines.cpp 0x54de40) call no 8-byte function; inlined	apache-proto-check-g36	2026-12-17	||	
removed	0x315890	list<C2D*> copy constructor: its only caller reserve<C2DPoly> (SOCOM 2 0x361aa0) now calls the new C2DPoly copy constructor 0x3618e0, which inlines the list copy (settled)	apache-proto-check-g36	2026-12-17	||	
removed	0x3bc0c0	@128@~CycleItem adjustor thunk: CycleItem was dropped with CCycleButton and CCycleButtonSpec (zUI-a: no RTTI name left; no "CycleItem" string in SOCOM 2)	apache-proto-check-g36	2026-12-17	||	
removed	0x488ae0	__sinit_pttserver.cpp (iostream Init objects only): pttserver.cpp is gone (lib-sound-rsa: no pttserver string, the PTT modules are not loaded)	apache-proto-check-g36	2026-12-17	||	
removed	0x488b40	__sinit_vparms.cpp (iostream Init objects only): the libptt build of vparms.cpp is gone; SOCOM 2's LPC-10 is the rebuilt rt_lpc10 of the voice library (lib-sound-rsa) and unowned-b found no SOCOM 2 initialiser to pair with it	apache-proto-check-g36	2026-12-17	||	
removed	0x176a10	orders.cpp's copy of compressed_pair<allocator<node>,node_base>::second (returns a0): orders.cpp is gone (fts-game-root) and its other template copies moved to other units; no SOCOM 2 identity copy sits in its place and the busiest one (0x1b6ce0, settled new) shares 2 of its 135 callers	apache-proto-check-g36	2026-12-17	||	
0x4f8440	new	per-language .lng file-name switch (jump table 0x549360, seven cases); caller recoGrabMemory	apache-proto-check-g36	2026-12-17	src/Apps/FTS/game/reco.cpp ||	
0x4f84b0	new	per-language folder-code switch, the twin of 0x4f8440; caller recoGrabMemory	apache-proto-check-g36	2026-12-17	src/Apps/FTS/game/reco.cpp ||	
0x4f8530	new	sets and clears flag bits of byte +0x34 of the object in a0 (no calls); callers the command menu 0x4ee9b0, 0x4eeac0, 0x4f3840	apache-proto-check-g36	2026-12-17	src/Apps/FTS/game/reco.cpp ||	
0x4f85b0	new	flag-bit setter of byte +0x34, the shorter twin of 0x4f8530; caller the menu input 0x4f3730	apache-proto-check-g36	2026-12-17	src/Apps/FTS/game/reco.cpp ||	
0x4cfd80	0x3e8f90	CAiLinePtItr::FindValid (hud_linemap.cpp): missed pair; the same calls (CAiMap::GetCellCenter, then WorldToDraw, now through the new wrapper 0x4cfe70) and it sits just before IsValid 0x4cfe40 (paired with 0x3e9060), as in SOCOM 1	apache-proto-check-g36	2026-12-17	src/Apps/FTS/hud/hud_linemap.cpp ||	
0x4ff050	0x1423a0	_zmalloc<twelve>::_zmalloc(unsigned): missed pair; calls its own init_page (paired) like SOCOM 1's; the caller moved from __sinit_main.cpp to the mem_overload initialiser 0x553180 (the pools' init_pages cite "mem_overload.cpp")	apache-proto-check-g36	2026-12-17	src/Apps/FTS/mem_overload.cpp ||	
0x4ff160	0x142480	_zmalloc<sixteen>::_zmalloc(unsigned): missed pair; calls its own init_page (paired); caller the mem_overload initialiser 0x553180	apache-proto-check-g36	2026-12-17	src/Apps/FTS/mem_overload.cpp ||	
0x4ff370	new	constructor of a new 24-byte zmalloc pool (name _zmalloc<twentyfour> guessed from its siblings); calls its init_page 0x4ff3c0; caller the mem_overload initialiser 0x553180	apache-proto-check-g36	2026-12-17	src/Apps/FTS/mem_overload.cpp	guess
0x4ff3c0	new	init_page of the new 24-byte pool (_calloc citing "mem_overload.cpp"); caller 0x4ff370	apache-proto-check-g36	2026-12-17	src/Apps/FTS/mem_overload.cpp ||	
0x5365d0	new	MD5 transform (the 64 MD5 sine constants 0xd76aa478..); library code in the read-only range; caller 0x46d240	apache-proto-check-g36	2026-12-17	||	
0x537380	new	MD5 encode (words to bytes), library code in the read-only range; caller 0x46d3a0	apache-proto-check-g36	2026-12-17	||	
0x537ca0	0x4136f8	SHSTransform: missed pair; SHA-1 round constant 0x5a827999; called by SOCOM 2's SHAUpdate 0x47f068 and SHAFinal 0x47f210 as SOCOM 1's by SHAUpdate and SHAFinal; library code (8048 bytes, SOCOM 1 10428)	apache-proto-check-g36	2026-12-17	||	
0x539c10	0x415fb4	longReverse: missed pair; the SHA byte swap, called by SHAUpdate 0x47f068 and SHAFinal 0x47f210 on the SOCOM 2 side as on SOCOM 1's; library code	apache-proto-check-g36	2026-12-17	||	
0x539c40	0x416444	SHAtoByte: missed pair; the digest copy, called only by SHAFinal 0x47f210 as on SOCOM 1's side; library code	apache-proto-check-g36	2026-12-17	||	
0x539f68	new	not code: the build-date string "Jul 28 2003" used by the build-stamp formatter 0x481918	apache-proto-check-g36	2026-12-17		not-code
0x539f78	new	not code: the build-time string "12:33:46" and the date formats of 0x481918	apache-proto-check-g36	2026-12-17		not-code
0x53bb48	new	not code: the word table {2, 4, 8, 16} of the LPC-10 decode_	apache-proto-check-g36	2026-12-17		not-code
0x541930	new	not code: a codebook descriptor (20 bytes: two counts and three table pointers) of the voice codec's libquan.c, used by 0x4a3ce8 and 0x4a3fb8	apache-proto-check-g36	2026-12-17		not-code
0x542910	new	not code: the assert text "iLength >= 1" of the voice codec, used by 0x4a79b8	apache-proto-check-g36	2026-12-17		not-code
0x542920	new	not code: a halfword table of the voice codec, used by 0x4a87a8	apache-proto-check-g36	2026-12-17		not-code
0x545190	new	not code: the format "run/%s/models.zar" used by LoadWorld	apache-proto-check-g36	2026-12-17		not-code
0x5451b0	new	not code: LoadWorld's jump table (13 code addresses)	apache-proto-check-g36	2026-12-17		not-code
0x546260	new	not code: CInGameWeaponSel's RTTI base list	apache-proto-check-g36	2026-12-17		not-code
0x546280	new	not code: CInGameWeaponSel's RTTI record (name, base list; vtable 0x556b10), followed by the name string "CZActionBitmap"	apache-proto-check-g36	2026-12-17		not-code
0x5462a0	new	not code: CZActionBitmap's RTTI base list	apache-proto-check-g36	2026-12-17		not-code
0x5462d0	new	not code: CZActionBitmap's RTTI record (vtable 0x556b80)	apache-proto-check-g36	2026-12-17		not-code
0x546388	new	not code: CLensFlareManager's RTTI base list	apache-proto-check-g36	2026-12-17		not-code
0x546398	new	not code: CLensFlareManager's RTTI record (vtable 0x556c60), followed by "lensflare.rdr"	apache-proto-check-g36	2026-12-17		not-code
0x5467b0	new	not code: a two-entry jump table of CZPauseMenu::HandleSelectionInput	apache-proto-check-g36	2026-12-17		not-code
0x5473f0	new	not code: CWeaponSel's RTTI base list	apache-proto-check-g36	2026-12-17		not-code
0x547410	new	not code: CWeaponSel's RTTI record (vtable 0x556fd0), then "%d/%d" and a jump table	apache-proto-check-g36	2026-12-17		not-code
0x5477a8	new	not code: the string "UNDEFINED" used by CZActionBitmap::Init	apache-proto-check-g36	2026-12-17		not-code
0x5477c0	new	not code: the strings "PLACE C4 CHARGE", "SATCHEL", "USE " used by CZActionBitmap::Init	apache-proto-check-g36	2026-12-17		not-code
0x547b08	new	not code: CMPExitState's RTTI base list	apache-proto-check-g36	2026-12-17		not-code
0x547b18	new	not code: CMPExitState's RTTI record (vtable 0x557140), followed by "seals_team_score"	apache-proto-check-g36	2026-12-17		not-code
0x547d58	new	not code: CMPExitMenu's RTTI base list	apache-proto-check-g36	2026-12-17		not-code
0x547d68	new	not code: CMPExitMenu's RTTI record (vtable 0x557170)	apache-proto-check-g36	2026-12-17		not-code
0x548418	new	not code: CShutdownState's RTTI record (vtable 0x5574a0), followed by its boot-file string	apache-proto-check-g36	2026-12-17		not-code
0x5484c8	new	not code: CRebootState's RTTI base list	apache-proto-check-g36	2026-12-17		not-code
0x5484d8	new	not code: CRebootState's RTTI record (vtable 0x5574d0), followed by its boot-file string	apache-proto-check-g36	2026-12-17		not-code
0x5492e8	new	not code: the format "%s   %s" of the reco printer 0x4f7ed0	apache-proto-check-g36	2026-12-17		not-code
0x549300	new	not code: the format "%d (type %d - %s)" of the reco printer 0x4f7ed0	apache-proto-check-g36	2026-12-17		not-code
0x549318	new	not code: the format "%d" of the reco printer 0x4f7ed0	apache-proto-check-g36	2026-12-17		not-code
0x549320	new	not code: cbrecoNotify's jump table (nine code addresses)	apache-proto-check-g36	2026-12-17		not-code
0x549348	new	not code: the file-name string "reco_ver2.cpp" used by recoGrabMemory	apache-proto-check-g36	2026-12-17		not-code
0x549360	new	not code: the jump table of the language switch 0x4f8440	apache-proto-check-g36	2026-12-17		not-code
0x549950	new	not code: the valve name "Enable_F2000FRAG" used by 0x4f9210, 0x4fbe20, 0x4fc530	apache-proto-check-g36	2026-12-17		not-code
0x549970	new	not code: the valve names "Enable_F2000SMK", "Enable_F2000HE" and "ALL " used by 0x4f9210, 0x4fbe20, 0x4fc530	apache-proto-check-g36	2026-12-17		not-code
0x4e5e60	0x3fcdc0	CompareSeals (st_mpexit.cpp): missed pair; the only caller is SetStatLbUiVar on both sides, it calls strcmp on both, opcode similarity 0.83; fts-state confirms it	apache-proto-check-g36	2026-12-17	src/Apps/FTS/state/st_mpexit.cpp ||	
0x1b2f50	new	CAiMap accessor: returns +0xe4 (the map index); callers GetCellRepelParams, ValidateCells, CountMapTravelDir, GetNeighbor, CountMapVisDir, 0x1c76c0	apache-proto-check-g36	2026-12-17	src/gamez/zAI/ai_astar.cpp ||	
0x1b13c0	new	shared deleting destructor of list<const void*> (0x1b1440, 0x1b1210, erase, delete); callers ~CAiEventList, ~CPickupList, ~Particle::Instance::List, CGTree::Destroy, ~CNodeAction::Container, ~CValveList	apache-proto-check-g36	2026-12-17	src/gamez/zAI/ai_events.cpp ||	
0x1bb310	0x1899c0	ReadCellTable<CAiMap::links, CAiMap::link>: missed pair; reads a cell table through the same vector_imp<link>::resize (paired); SOCOM 1's caller CAiMap::Read became four version readers 0x1b9ec0..0x1ba550	apache-proto-check-g36	2026-12-17	src/gamez/zAI/ai_mapio.cpp ||	
0x1bb3c0	0x189b10	ReadCellTable<CAiMap::regions, CAiMap::region>: missed pair; the same vector_imp<region>::resize (paired); callers the four readers 0x1b9ec0..0x1ba550	apache-proto-check-g36	2026-12-17	src/gamez/zAI/ai_mapio.cpp ||	
0x224720	new	anim-set unload split out of CMission::Close: stops and unloads the "common" and "mission" anim sets, FreeNetworkPacketBuffer, CZBodyAnimCallbackList::Clear, vectors, the zoom stop 0x4b4ac0; SOCOM 1's CMission::Close did this inline; caller CMission::Close	apache-proto-check-g36	2026-12-17	src/gamez/zFTS/fts_mission.cpp ||	
0x22c740	0x200ac0	~__list_deleter<CSpawners::spawn_map>: missed pair; the same node walk with two deletes (SOCOM 1's two compressed_pair::second calls inlined)	apache-proto-check-g36	2026-12-17	src/gamez/zFTS/fts_player.cpp ||	
removed	0x21c640	~CClutterAnim: already inlined in SOCOM 1's ClearAnimations; SOCOM 2's ~CClutterAnimManager 0x24c170 now calls ClearAnimations instead of destroying each anim, and no SOCOM 2 body matches	apache-proto-check-g36	2026-12-17	||	
0x443f70	new	pops the front entry of the chat deque (0x444db0, delete, cdeque::pop_front); callers cbFilterChat, 0x443460, 0x445250	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x444020	new	push_back of the chat deque ("deque::push_back length error"; cdeque reserve, push_back, swap; 0x444cc0, 0x444a80); gp word 0x559d64; callers SendChat, 0x443460, 0x445260	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x4495f0	new	CZUniversInformationServer::CAcctDB destructor (sets the vtables 0x5568f0/0x5568f8, destroys the account entries 0x44e8e0, ~CSaveModule, delete); reached through the thunk 0x44fce0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x449680	new	the "GetServerList" command (table entry 0x50a530): creates the CSMGetServerList state machine and its valve and waits (zSysSleep)	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x4497a0	new	CSMGetServerList state handler (table 0x50d5a0): starts the connect 0x44bc50	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x4498c0	new	CSMGetServerList state handler (table 0x50d590): fills the universe list 0x44a0d0 and signals the valve	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x449990	new	CSMGetServerList state handler (table 0x50d580): frees a buffer (0x44e950), hands 0x44b7f0 and 0x44bbc0 to 0x49b8d0, calls 0x442d30 and signals the valve	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x449ac0	new	profile lookup by name in the account (strcmp, strcasecmp); caller the menu command 0x1f15a0 (weapon and character selections)	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x449cb0	new	adds or replaces a profile of the account (memset, memcpy, vector insert 0x44bf20); callers 0x1f15a0, 0x44a510	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x449ff0	new	persona lookup by name (strcmp); caller the persona-list command 0x1f2660	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44a0d0	new	builds the universe list ("SOCOM Online", "SOCOM Backup Universe", UniverseNews, the "Unable to reach the Medius Universe Information Server" text; 0x44b7f0, 0x44e2b0); caller 0x4498c0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44a210	new	account lookup (strcmp over the account vector); caller the account command 0x1f11e0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44a300	new	account removal (strcmp, vector erase 0x44ca30); caller the account command 0x1f1de0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44a420	new	account lookup (strcmp); caller the host and port command 0x1f2160	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44a510	new	reads one account's profiles from a reader node (MISSION, SEAL, SKIN, PRIMARY, SECONDARY, EQUIP1..3, TERR; 0x449cb0, vector 0x44cc50); callers Load 0x44a960, 0x44aea0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44a960	new	CAcctDB::Load: reads HOST, NAME, TOWN, PASSWORD, PORT, GENDER, PROFILES (vtable slot 0x556918, thunk 0x44fcc0)	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44aae0	new	CAcctDB::Save: writes the "AcctInfo" tree with CRdrEditor and CSaveModule::SaveRdr (vtable slot 0x556914, thunk 0x44fcd0)	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44ae40	new	destroys an account vector (0x44e8e0, delete); caller 0x44fc40	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44aea0	new	creates the "SecurePassword" valve and reads the account (0x44a510); caller the login command 0x1f0fe0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44af50	new	account field lookup by name (strcmp on entry +0x8c), first of four 260-byte variants; callers the account commands 0x1f11e0, 0x1f1de0, 0x1f2360	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44b060	new	account field lookup, second of the four variants of 0x44af50; same callers	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44b170	new	account field lookup, third of the four variants of 0x44af50; same callers	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44b280	new	account field lookup, fourth of the four variants of 0x44af50; callers 0x1f11e0, 0x1f1de0, 0x1f2360, 0x1f2660	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44b390	new	server-list lookup (strcmp over the 584-byte entries of 0x5e93e0); caller the PatchServerURL command 0x1f2290	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44b480	new	builds the patch-server string ("v0001", basic_string, 0x276ee0); caller 0x1f2290	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44b5b0	new	server-list lookup by name (strcmp over 0x5e93e8); caller 0x1f2360	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44b680	new	server-list lookup by name, the twin of 0x44b5b0; caller 0x1f2360	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44b750	new	server i's news text (entry +288 of 0x5e93e8, 584-byte entries; empty string when out of range); caller the SERVER_NEWS command 0x1f0ab0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44b7a0	new	server i's name (entry +28), the twin of 0x44b750; caller 0x1f0ab0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44b7f0	new	parses the universe status list into SERVER_LIST UI variables (strstr, strtok, CRdrEditor, CUIVarManager::Add, "UniverseStatusList"); callers 0x449990, 0x44a0d0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44ba70	new	tail call to 0x18c8d0; caller 0x44b7f0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44ba80	new	parse helper of 0x44b7f0 (240 bytes, no calls)	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44bb70	new	zeroes a three-word vector header; caller 0x44b7f0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44bb90	new	universe i's name (entry +28 of 0x5e9408, 288-byte entries); caller 0x1f0ab0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44bbb0	new	returns the universe count 0x5e9404; caller 0x1f0ab0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44bbc0	new	copies the universe news into UniverseNews (0x442d20, 0x44e2b0, list 0x5e9400); caller 0x449990	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44bc50	new	connects to the universe information server (zNetInitEx, MediusSetDefaultConnectInfo, KM_GetServerKey, 0x44fda0, 0x393170; callback 0x44be90); caller 0x4497a0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44be90	new	connect callback of 0x44bc50: sets the gp byte 0x559d84 by the result's sign	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44beb0	new	CSMGetServerList's only virtual (vtable 0x556920, RTTI name in the executable): adds its states (0x240860 with the tables 0x50d568, 0x50d598)	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44bf20	new	profile vector insert ("vector::insert length error"); caller 0x449cb0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44c800	new	profile vector reserve ("vector::reserve length error"); caller 0x44a510	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44ca30	new	account vector erase (0x44eca0); caller 0x44a300	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44cc50	new	account vector insert ("vector::insert length error"; copy 0x44ead0, assign 0x44eca0, destroy 0x44ea20); caller 0x44a510	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44d860	new	account vector reserve (30 entries for the global 0x5e9300); caller the initialiser 0x5503f0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44db00	new	server vector insert (basic_string copy and assign, 0x44f4c0); caller 0x44b7f0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44e2b0	new	universe vector insert ("vector::insert length error"); callers 0x44a0d0, 0x44bbc0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44e870	new	destroys a profile vector (delete); caller 0x44a510	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44e8e0	new	destroys a range of account entries (0x44ea20 each, delete); callers 0x4495f0, 0x44ae40	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44e950	new	frees a buffer (delete); caller 0x449990	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44ea20	new	destroys one account entry (its profile vector, delete); callers 0x44cc50, 0x44d860, 0x44e8e0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44ead0	new	copies a range of account entries ("vector length error"); callers 0x44cc50, 0x44d860	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44eca0	new	profile vector assign ("vector::assign length error"); callers 0x44ca30, 0x44cc50	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44f4c0	new	destroys a range of server entries (delete); callers 0x44db00, 0x44f800, 0x44fb00	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44f5d0	new	destroys a range of universe entries (delete); caller 0x44e2b0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44f650	new	universe vector reserve (16 entries for 0x5e9400); caller the initialiser 0x5503f0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44f800	new	server vector reserve (16 entries for 0x5e93e0; placement new 0x1bca60, 0x44f9b0); caller the initialiser 0x5503f0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44f9b0	new	copy-constructs a server entry (basic_string reserve, 0x18ca30); caller 0x44f800	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44fb00	new	destroys the server vector's entries (0x44f4c0, delete); caller 0x44fbe0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44fb60	new	destructor of the universe list 0x5e9400, registered by 0x5503f0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44fbe0	new	destructor of the server list 0x5e93e0, registered by 0x5503f0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44fc40	new	destructor of the CAcctDB object 0x5e9300 (vtables 0x5568f0/0x5568f8, 0x44ae40, ~CSaveModule), registered by 0x5503f0	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44fcc0	new	this-adjusting thunk (-12) to CAcctDB::Load 0x44a960, vtable word 0x556908	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44fcd0	new	this-adjusting thunk (-12) to CAcctDB::Save 0x44aae0, vtable word 0x556904	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44fce0	new	this-adjusting thunk (-12) to the CAcctDB destructor 0x4495f0, vtable word 0x556900	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
0x44fcf0	new	tail call to MediusCloseBare; callers CZOnlineLobby::Bailout, RecoverFromNetError	apache-proto-check-g36	2026-12-17	src/gamez/zNetwork/zNetMedius.cpp ||	
removed	0x235960	vector_pod<unsigned>::cap: the SOCOM 2 partners of its five callers (Particle::ReleaseInstance, GetFreeInstance, Init, the two CDynTexList::Add) call no unpaired function; inlined	apache-proto-check-g36	2026-12-17	||	
removed	0x238260	Particle::DrawOne: inlined into Particle::Draw 0x269fa0, which now calls the four BufferElement draw functions itself	apache-proto-check-g36	2026-12-17	||	
removed	0x2399f0	Particle::Flush: inlined into Particle::Draw 0x269fa0, which now calls zSysSprGetPacket and zSysFifoKick itself (0x280330, which looks like it, is settled new with another caller)	apache-proto-check-g36	2026-12-17	||	
removed	0x23a2c0	CPnt4D::Sub: the partners of its two callers (Destruction_Instance::Tick, clip3DLine) call no unpaired function and no SOCOM 2 body matches; inlined	apache-proto-check-g36	2026-12-17	||	
removed	0x23bc50	vector_imp<SequenceEntry<float>>::end: Branch's vector copies are the new copy constructors 0x26db90/0x26dbe0/0x26dc40 (settled), which inline these helpers	apache-proto-check-g36	2026-12-17	||	
removed	0x23bc70	vector_imp<SequenceEntry<float>>::begin: inlined into the new copy constructor 0x26db90	apache-proto-check-g36	2026-12-17	||	
removed	0x23bc80	__vector_deleter<SequenceEntry<float>> constructor: inlined into the new copy constructor 0x26db90	apache-proto-check-g36	2026-12-17	||	
removed	0x23bca0	__vector_deleter<SequenceEntry<float>>::alloc: inlined into the new copy constructor 0x26db90	apache-proto-check-g36	2026-12-17	||	
removed	0x23bcd0	vector_imp<SequenceEntry<CPnt4D>>::begin: inlined into the new copy constructor 0x26dbe0	apache-proto-check-g36	2026-12-17	||	
removed	0x23bd00	__vector_deleter<SequenceEntry<CPnt4D>>::alloc: inlined into the new copy constructor 0x26dbe0	apache-proto-check-g36	2026-12-17	||	
removed	0x23bd10	vector_imp<SequenceEntry<CTexHandle*>>::end: inlined into the new copy constructor 0x26dc40	apache-proto-check-g36	2026-12-17	||	
removed	0x23bd30	vector_imp<SequenceEntry<CTexHandle*>>::begin: inlined into the new copy constructor 0x26dc40	apache-proto-check-g36	2026-12-17	||	
removed	0x23bd60	__vector_deleter<SequenceEntry<CTexHandle*>>::alloc: inlined into the new copy constructor 0x26dc40	apache-proto-check-g36	2026-12-17	||	
removed	0x23bd70	~vector<SequenceEntry<CTexHandle*>>: SOCOM 2's Branch 0x26d9d0 calls ~__vector_imp (paired) directly	apache-proto-check-g36	2026-12-17	||	
removed	0x23bdd0	~vector<SequenceEntry<CPnt4D>>: SOCOM 2's Branch calls ~__vector_imp (paired) directly	apache-proto-check-g36	2026-12-17	||	
removed	0x23be30	~vector<SequenceEntry<float>>: SOCOM 2's Branch calls ~__vector_imp (paired) directly	apache-proto-check-g36	2026-12-17	||	
removed	0x23c350	~__vector_deleter<SequenceEntry<CTexHandle*>>: inlined into the paired ~__vector_imp and insert; no SOCOM 2 body matches	apache-proto-check-g36	2026-12-17	||	
removed	0x23c3c0	~__vector_deleter<SequenceEntry<CPnt4D>>: inlined into the paired ~__vector_imp and insert; no SOCOM 2 body matches	apache-proto-check-g36	2026-12-17	||	
removed	0x23c430	~__vector_deleter<SequenceEntry<float>>: inlined into the paired ~__vector_imp and insert; no SOCOM 2 body matches	apache-proto-check-g36	2026-12-17	||	
removed	0x23eab0	compressed_pair::swap (Source vector): its only caller, the paired insert, calls nothing unpaired in SOCOM 2; inlined	apache-proto-check-g36	2026-12-17	||	
removed	0x23efc0	compressed_pair::swap: its only caller, the paired insert, calls nothing unpaired in SOCOM 2; inlined	apache-proto-check-g36	2026-12-17	||	
removed	0x23f400	compressed_pair::swap: its only caller, the paired insert, calls nothing unpaired in SOCOM 2; inlined	apache-proto-check-g36	2026-12-17	||	
0x2795c0	0x245010	cdeque<const void*> const_iterator constructor: confirmed below the line (0.636); the deque copy reaches it in both (SOCOM 1 copy constructor, make_iterator, 0x245010; SOCOM 2 copy constructor 0x2788c0, 0x278940, 0x2791f0, 0x2795c0); the iterator grew from 3 to 6 words in the newer library, hence the longer body	apache-proto-check-g36	2026-12-17	src/gamez/zReader/zrdr_edit.cpp	below-line
removed	0x2c5650	compressed_pair_imp constructor (copies one word): SOCOM 2's insert 0x303f50 inlines it; 0x303de0 has the same 16 bytes but serves the new sorted insert in CSealCtrlAi::PreTick, which SOCOM 1's never called	apache-proto-check-g36	2026-12-17	||	
0x303de0	new	iterator copy (one word) among the new sorted-insert helpers 0x303d20..0x303e00 of CSealCtrlAi::PreTick; caller PreTick	apache-proto-check-g36	2026-12-17	src/gamez/zSeal/seal_sensors.cpp ||	
0x31dcf0	0x2e0d60	seal_unit.cpp's copy of compressed_pair<allocator<node>,node_base>::second (returns a0): missed pair; same body, emitted in seal_unit's range in both, the shared caller GetLeader, and it sits right before GetLeader	apache-proto-check-g36	2026-12-17	src/gamez/zSeal/seal_unit.cpp ||	
0x323d50	new	true when two seal bodies are non-null and their +0xc0 objects share the same non-null +0x10c (same unit); caller CSealCtrl::AllowCommandHOLDPOS	apache-proto-check-g36	2026-12-17	src/gamez/zSeal/seal_unit.cpp ||	
0x409730	0x3bd810	~CUIVariableSpec: missed pair; the same calls (_zrdr::DeleteChildren, ~_zrdr, ~CSTable, delete; free is now mem_overload's 0x4fe630), the string "zui_cleanup.cpp", the caller CMission::PreOpen, and the same place between CUIMapCtrlSpec::GetType and the CUIVariableSpec(_zrdr*) constructor; SOCOM 2's derived spec destructors inline it	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_cleanup.cpp ||	
0x4118f0	0x3c90d0	compressed_pair<...>::first (returns a0) of the vector<vector<CSkbKey>> code: missed pair; called by the outer insert 0x411310 (paired with 0x3c8a70) as in SOCOM 1, and first of the two identity copies after it, in SOCOM 1's order	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_skb.cpp ||	
0x411900	0x3c9120	compressed_pair<...>::first (returns a0) of the vector<CSkbKey> code: missed pair; called by the same insert 0x411310 as in SOCOM 1, second of the two copies, in SOCOM 1's order	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_skb.cpp ||	
0x412d70	new	Korean input unit (placement B1): zeroes a three-word vector header; callers Backspace 0x412bd0, 0x412e40, 0x412f90, 0x414160	apache-proto-check-g36	2026-12-17	||	
0x412d90	new	Korean input unit: frees a vector's buffer (delete); callers 0x412bd0, 0x412e40, 0x412f90	apache-proto-check-g36	2026-12-17	||	
0x412e10	new	Korean input unit: address of 12-byte element i plus 4; callers 0x412bd0, 0x412e40, 0x412f90	apache-proto-check-g36	2026-12-17	||	
0x412e30	new	Korean input unit: returns the first word (begin); callers 0x412bd0, 0x412e40, 0x412f90	apache-proto-check-g36	2026-12-17	||	
0x412e40	new	Korean input unit: clears the pending jamo and the composing state 0x5dfbb0 (B1's ClearPending); callers 0x40f2b0 and the text-entry unit (0x41a6d0..0x41b370, eight functions)	apache-proto-check-g36	2026-12-17	||	
0x412f40	new	Korean input unit: maps a typed Latin letter to a jamo key through two tables in the unit's pool (a..z, else the other table); caller 0x41c460	apache-proto-check-g36	2026-12-17	||	
0x412f90	new	Korean input unit: appends a jamo to the pending buffer 0x5dfbb4 and recomposes (insert 0x413ed0, 0x4140f0, 0x412360); caller AddJamo 0x412530	apache-proto-check-g36	2026-12-17	||	
0x413160	new	Korean input unit: Compose, matches the CompleteCharacter patterns 0x5dfb80 against the productions 0x5dfba0, else splits the buffer (0x4134c0); callers 0x412530, 0x412bd0	apache-proto-check-g36	2026-12-17	||	
0x4134c0	new	Korean input unit: splits the jamo buffer in two and composes each part; caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x413820	new	Korean input unit: returns the word before the end pointer; caller 0x4134c0	apache-proto-check-g36	2026-12-17	||	
0x413830	new	Korean input unit: iterator to the end of a word vector (data + 4 x size); caller 0x4134c0	apache-proto-check-g36	2026-12-17	||	
0x413870	new	Korean input unit: address of word i of the data at +8; caller 0x4134c0	apache-proto-check-g36	2026-12-17	||	
0x413880	new	Korean input unit: tail call to vector_pod<unsigned>::resize with the gp zero word; caller 0x4134c0	apache-proto-check-g36	2026-12-17	||	
0x413890	new	Korean input unit: zeroes a three-word vector header; caller 0x4134c0	apache-proto-check-g36	2026-12-17	||	
0x4138b0	new	Korean input unit: iterator constructor (stores a1, returns a0); caller 0x4134c0	apache-proto-check-g36	2026-12-17	||	
0x4138c0	new	Korean input unit: returns word +4 (size); caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x4138d0	new	Korean input unit: returns word +4 (size), a second copy; caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x4138f0	new	Korean input unit: byte +0xc of 16-byte element i; caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x413910	new	Korean input unit: signed byte i of the data at +8; caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x413920	new	Korean input unit: address of byte i of the data at +8; caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x413930	new	Korean input unit: returns word +4 (size), a third copy; caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x413940	new	Korean input unit: word i of the array at +0xc; caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x413960	new	Korean input unit: pattern helper of Compose (208 bytes, no calls); caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x413a30	new	Korean input unit: returns word +0x10; caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x413a40	new	Korean input unit: address of word i of the data at +8; caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x413a50	new	Korean input unit: word j of the vector in 16-byte element i; caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x413a70	new	Korean input unit: Compose helper that resizes a vector_pod<unsigned> (392 bytes); caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x413c00	new	Korean input unit: word +4 of 16-byte element i; caller 0x413160	apache-proto-check-g36	2026-12-17	||	
0x413c20	new	Korean input unit: reads the CompleteCharacter patterns ("Seq", "Val2", zrdr_flat_findtag_startidx, strcasecmp, 0x414260); caller LoadKoreanInputRules 0x412730	apache-proto-check-g36	2026-12-17	||	
0x413ed0	new	Korean input unit: vector<unsigned char>::insert ("vector::insert length error"); callers 0x4123a0, 0x412530, 0x412730, 0x412f90, 0x4140f0	apache-proto-check-g36	2026-12-17	||	
0x4140f0	new	Korean input unit: insert wrapper (0x413ed0, 0x414520); caller 0x412f90	apache-proto-check-g36	2026-12-17	||	
0x414160	new	Korean input unit: copies a vector of 16-byte entries (zeroed header, insert 0x4146d0, 0x4145a0, delete); callers 0x412220, 0x4134c0	apache-proto-check-g36	2026-12-17	||	
0x414230	new	Korean input unit: identity helper (returns a0); callers 0x414160, 0x4150e0, 0x415750	apache-proto-check-g36	2026-12-17	||	
0x414240	new	Korean input unit: identity helper (returns a0), a second copy; callers 0x414160, 0x4150e0, 0x415750	apache-proto-check-g36	2026-12-17	||	
0x414250	new	Korean input unit: clears a halfword and returns it; caller 0x414160	apache-proto-check-g36	2026-12-17	||	
0x414260	new	Korean input unit: appends a sequence to a pattern (insert 0x414c90, 0x414b20, delete); caller 0x413c20	apache-proto-check-g36	2026-12-17	||	
0x414310	new	Korean input unit: appends to the productions (insert 0x415280, 0x4150e0, delete); caller LoadKoreanInputRules 0x412730	apache-proto-check-g36	2026-12-17	||	
0x4143d0	new	Korean input unit: destroys a vector (0x4144b0, delete); callers Backspace 0x412bd0, 0x4146d0, 0x41a9f0	apache-proto-check-g36	2026-12-17	||	
0x414440	new	Korean input unit: destroys a vector (0x415750, delete); caller 0x415280	apache-proto-check-g36	2026-12-17	||	
0x4144b0	new	Korean input unit: element destroy loop (0x412260); caller 0x4143d0	apache-proto-check-g36	2026-12-17	||	
0x414520	new	Korean input unit: copies elements (memcpy); caller 0x4140f0	apache-proto-check-g36	2026-12-17	||	
0x4145a0	new	Korean input unit: copy-constructs a range of 16-byte entries (0x415820, 0x412260); caller 0x414160	apache-proto-check-g36	2026-12-17	||	
0x4146d0	new	Korean input unit: insert into a vector of 16-byte entries ("vector::insert length error"); caller 0x414160	apache-proto-check-g36	2026-12-17	||	
0x414b20	new	Korean input unit: sequence assignment (vector_pod<unsigned>::operator=, 0x22dd20, 0x22dd10, delete); caller 0x414260	apache-proto-check-g36	2026-12-17	||	
0x414c90	new	Korean input unit: insert into a vector of 16-byte sequences ("vector::insert length error", vector_pod copy and assign); caller 0x414260	apache-proto-check-g36	2026-12-17	||	
0x4150e0	new	Korean input unit: copies a vector of 20-byte entries (0x415820, delete); caller 0x414310	apache-proto-check-g36	2026-12-17	||	
0x415280	new	Korean input unit: insert into a vector of 20-byte entries ("vector::insert length error"); caller 0x414310	apache-proto-check-g36	2026-12-17	||	
0x415750	new	Korean input unit: element destroy loop (delete); caller 0x414440	apache-proto-check-g36	2026-12-17	||	
0x415820	new	Korean input unit: element copy (0x415aa0); callers 0x4145a0, 0x4146d0, 0x4150e0, 0x415280	apache-proto-check-g36	2026-12-17	||	
0x415870	new	Korean input unit: element copy (0x4159f0); callers 0x4146d0, 0x415280	apache-proto-check-g36	2026-12-17	||	
0x4158c0	new	Korean input unit: element destroy (0x415930, delete); callers 0x414c90, 0x415b80	apache-proto-check-g36	2026-12-17	||	
0x415930	new	Korean input unit: destroys a sequence entry (0x22dd20, 0x22dd10, delete); caller 0x4158c0	apache-proto-check-g36	2026-12-17	||	
0x4159f0	new	Korean input unit: allocates and copies a buffer ("Memory allocation failure", memcpy); caller 0x415870	apache-proto-check-g36	2026-12-17	||	
0x415aa0	new	Korean input unit: reallocates and copies a buffer (delete, new, memcpy); caller 0x415820	apache-proto-check-g36	2026-12-17	||	
0x415b80	new	Korean input unit: destroys a production's sequences (0x4158c0, delete); caller 0x415c60	apache-proto-check-g36	2026-12-17	||	
0x415be0	new	Korean input unit: destructor of the CompleteCharacter table 0x5dfb80, registered by the unit's initialiser 0x54f500	apache-proto-check-g36	2026-12-17	||	
0x415c60	new	Korean input unit: destructor of the productions vector 0x5dfba0 (0x415b80), registered by 0x54f500	apache-proto-check-g36	2026-12-17	||	
0x415cc0	new	zui_skb_srv.cpp by data (placement B7): shows or hides the node at +0x18 (its slot +0x38); caller CSoftKeyboard::ShowNonScalingElements	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp ||	
0x415d00	new	news a CButtonSpec from a reader node; caller 0x40fb00	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp ||	
0x415d80	new	adds a 2D node (Add2dNode) and positions it; caller CSoftKeyboard::PrepForDisplay	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp ||	
0x415e60	new	hides the keyboard's bitmaps (0x5e1960, 0x5e1d20, 0x5e1c60, 0x5e1a20, ...) and resets its gp state; caller CSoftKeyboard::ShutdownBegin	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp ||	
0x415f50	new	updates the keyboard array 0x5dfbd0 (676 bytes, no calls); callers 0x40eee0, 0x40f2b0	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp ||	
0x416200	new	shows or hides the bitmap 0x5e1d20 by its flag; caller 0x40f2b0	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp ||	
0x416270	new	positions the bitmaps 0x5e1790 and 0x5e1ed0 (SetPosition); caller 0x41a960	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp ||	
0x416310	new	shows or hides the bitmap 0x5e1960 by its flag (tail call through slot +0x38); callers 0x40eee0, 0x40f2b0	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp ||	
0x416340	new	positions the bitmaps 0x5e1810, 0x5e1750 and 0x5e1ed0 (SetPosition); caller 0x41aa70	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp ||	
0x4163d0	new	lays out the keyboard's nodes for the current scale (SetPosition, eleven gp layout words); caller TickSkb	apache-proto-check-g36	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp ||	
0x37e420	new	resets a rippled node's vertex data (CVisData::Clear, 0x378850, 0x378290); caller the clean-up 0x380250	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37e6a0	new	wave height at a point: distance to the ripple centre and a cosine (Sub, Normalize, fabsf, cosf); caller 0x380710	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37e870	new	brings a node's box into the ripple's space (TransformToWorld, CMatrix::Transform, GetBBox, 0x257540); caller 0x380850	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37ed30	new	per-ripple update arithmetic (544 bytes, no calls); caller 0x380980	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37ef50	new	collects the rendered nodes a ripple reaches (Rendered, CNodeVector::Exists, vector_pod reserve and insert); caller 0x380980	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37f100	new	small helper of the RIPPLE command (104 bytes, no calls); caller 0x1e0890	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37f170	new	RIPPLE command: clears a node's vertex data (0x257540, CVisData::Clear, 0x378850); caller 0x1e0890	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37f310	new	RIPPLE command helper on a named group (strcmp; the mem_overload free 0x4fe630 and allocation 0x4fe590, citing "vis_ripplefx.cpp"); caller 0x1e0890	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37f3b0	new	fills a ripple record (404 bytes, no calls); callers 0x37f550, 0x37f690	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37f550	new	creates a ripple record (0x37f3b0) and inserts it into the ripple list 0x5d8bb0; callers 0x37f990, 0x37fb50	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37f690	new	the twin of 0x37f550 for the other ripple kind; caller 0x37fe20	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37f7d0	new	RIPPLE_NODE_GROUP: adds a node to a group if missing (CNodeVector::Exists, reserve, insert); caller 0x1e0720	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37f850	new	RIPPLE_NODE_GROUP: finds or creates a named group (strcmp, new, allocation citing "vis_ripplefx.cpp", list insert); caller 0x1e0720	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37f990	new	RIPPLE command: starts a ripple at a node (TransformToWorld, Sub, Normalize, new, 0x37f550); caller 0x1e0890	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37fb50	new	RIPPLE command: starts ripples for a named group (strcmp, TransformToWorld, fabsf, new, 0x37f550); caller 0x1e0890	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x37fe20	new	RIPPLE command: starts the other ripple kind (TransformToWorld, fabsf, new, 0x37f690); caller 0x1e0890	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x380090	new	finds a named group (strcmp); caller 0x1e0890	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x380150	new	frees all named groups (list erase, the free citing "vis_ripplefx.cpp", delete); caller 0x3803b0 (from CMission::Close)	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x380250	new	ends all ripples and resets the nodes they touched (erase, 0x37e420); caller 0x3803b0	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x3803e0	new	applies the active ripples to each touched node's vertices (0x380850, 0x380710, CVisData::Clear, 0x378850, 0x378290); caller 0x380ab0	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x380710	new	sums the ripples' displacement at a vertex (0x37e6a0, CPnt3D::Add); caller 0x3803e0	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x380850	new	builds a node's world matrix and inverse (BuildMTW, Vu0MatrixInverseWithUniformScale, 0x37e870); caller 0x3803e0	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x380980	new	ages the ripples and drops expired ones (0x37ef50, 0x37ed30, erase, delete); caller 0x380ab0	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x380ab0	new	the ripple tick (0x380980, 0x3803e0); caller CCoreState::Tick	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x380b40	new	constructs the ripple lists (list_deleter constructor); caller the initialiser 0x54eee0	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
0x380bd0	new	destructor of a ripple list (0x1b13c0, delete), registered by 0x54eee0	apache-proto-check-g36	2026-12-17	src/gamez/zVisual/vis_ripplefx.cpp ||	
```
