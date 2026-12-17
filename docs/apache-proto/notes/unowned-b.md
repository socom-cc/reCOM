# Stage 2: unowned SOCOM 2 rows, part b (2026-12-17)

List `build/apache-proto/wave10/unowned-b.md`: 201 SOCOM 2 rows without an owner, in 0x3e0000-0x44ffff,
0x4b0000-0x4dffff and the static initialisers from 0x500000 up. Checked by `apache-proto-check-g34`,
who did not write the tool, at HEAD 77b43971. The map is the lane's (`build/apache-proto/function-map.json`,
with the settled rows overlaid).

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g34/`
(callers from a scan of both images, `lui` pairs and `$gp` references with gp 0x55f9f0 / 0x494670,
vtable slots with RTTI names, the static-initialiser tables 0x553200 (181 entries) and 0x488ba0 (149),
and the registered object/destructor pairs). Ghidra was not needed.

## What the list covers

| block | SOCOM 2 range | rows | what | owner given |
|---|---|---|---|---|
| A | 0x3e13b0-0x3e1c40 | 10 | new CTurret code at the head of veh_turret.cpp | `veh_turret.cpp` |
| B | 0x3e76d0-0x3e8ed0 | 10 | the new CVehicle unit (placement A10) | none (A10) |
| C | 0x3ffa90-0x3ffbc0 | 13 | adjustor thunks of the zUI 2D classes: 12 below-line pairs, 1 new | none |
| D | 0x416910-0x41a300 | 44 | soft-keyboard server | `zui_skb_srv.cpp` |
| D | 0x41a340-0x41d280 | 47 | a separate text-entry unit (initialiser 0x54fea0) | none (name unknown) |
| E | 0x41e4b0, 0x41f538 | 2 | lgAud library: lgAudWriteVag, lgAudAWriteVag | none (library) |
| F | 0x444a80-0x446080 | 25 | lobby_chat.cpp's deque code (24) and a JoinAsSpectator test | `lobby_chat.cpp` for 24 |
| G | 0x4b0e60-0x4b9ea0 | 21 | options.cpp (2), st_core.cpp (8), thezoom.cpp (7), HUD helpers (4) | 18 of 21 |
| H | 0x549ce0-0x553180 | 29 | static initialisers | 5 |

202 settled rows: the 201 list rows and one SOCOM 1 row (0x3b2b80, removed). No row of the list was
in `settled-pairs.tsv` before.

## Findings

- **A, veh_turret.cpp's new head.** SOCOM 1's veh_turret.cpp starts right after `sceSifMCallRpc`
  (0x396d60). In SOCOM 2 the same place holds ten new functions (0x3e13b0-0x3e1c40, ending at
  0x3e1f94) before `SetTarget` 0x3e1fa0. Three are new last slots of the CTurret vtable
  (+0x60, +0x64, +0x68). The others are called only by CTurret code (constructor, destructor,
  `Tick`, the PreTick helper 0x3e29a0) or by `CZSealBody::Recoil` (turret recoil). The local statics
  of 0x3e16a0 and 0x3e18e0 (0x5df910, 0x5df8d0) lie in veh_turret's .bss block, after its
  initialiser's 0x5df8c0 and before the CVehicle unit's 0x5df990. All SOCOM 1 veh_turret rows that
  have no partner are already settled removed, so all ten are new.
- **B, the CVehicle unit.** Constructor 0x3e76d0 (vtable 0x555690, right after CTurret's), two
  loaders from `CMission::LoadVehicles`, the "VEHICLE" def reader from `CMission::Init`, and the
  def vector's template code and destructor (registered by 0x54f2d0). All new. The owner waits for
  placement A10.
- **C, adjustor thunks.** The 12 deviating pairs are all right: each SOCOM 2 thunk jumps to the
  partner of its SOCOM 1 thunk's target, and sits in the same secondary-vtable slots. Only the
  `this` adjustment changed (-140 to -148; -1040 to -1072 for CSliderBar and CCheckBox), which is
  why the similarity sits at 0.500. 0x3ffbc0 is the new CSecureText thunk. SOCOM 1's
  `@136@~CTickerTapeText` 0x3b2b80 has no partner (the class is gone) and is settled removed here.
  The run and its exact neighbours sit between zui_2d.cpp and zui_spec.cpp on both sides, and
  neither map gives them an owner.
- **D, two units, not one.** The table has two initialisers here, so the code is two files:
  - zui_skb_srv.cpp: 0x415cc0-0x41a300, initialiser 0x54f590 (slot 125). 0x417890 cites
    "zui_skb_srv.cpp" (0x52fff0); the string pool 0x52ff78..0x530400, the gp block
    0x559c24..0x559c88 and the initialiser's objects (array 0x5dfbd0, bitmaps 0x5e18c0..0x5e1e00,
    0x5e1ed0, CSaferStr 0x5e1fa0..0x5e20a0) are used by this code.
  - A text-entry unit: 0x41a340-0x41d280, initialiser 0x54fea0 (slot 126) with three
    CRenderableStrings 0x5e20c0..0x5e2260 (the edit lines). It has its own gp block
    0x559c8c..0x559ca8, its own .bss 0x5e20b0..0x5e22d0, and its own pool 0x530420..0x5306b0
    (full-width to half-width katakana table, the USB-keyboard shift tables, its own "vector::insert
    length error" and "Memory allocation failure"). It holds the edit buffer (UTF-8 insert, cursor
    setters, Korean composition hooks into the B1 unit, katakana conversion, key actions) and the
    word wrap 0x41c510, which `hudOpenHelpPopup` also calls. No file name is cited.
  - Placement B7 gives all of 0x415cc0-0x41d280 to zui_skb_srv.cpp and cites "zui_skb_srv.cpp" at
    0x41cd40 too. That second citation is a false `lui` pairing: 0x41cd40 loads `lui a1, 0x53` for
    its "vector::insert length error" (0x530690) and an unrelated `addiu a1, a1, -12` on an element
    pointer gives 0x52fff4.
- **E, lgAud.** Two new entries of the Logitech USB audio library, named by their own messages,
  each inserted after its older sibling (`lgAudWrite`, `lgAudAWrite`). Library code, no owner.
- **F, lobby_chat.cpp's range.** The chat code is `SendChat` 0x4432b0 to 0x443f70: it uses the chat
  gp words 0x559d5c / 0x559d60 and the chat pool ("FindChatPlayerID", "%s : %s", "%s: %s"). Its
  templates follow: the deque push_back 0x444020, the `MediusChatFwdMessage` vector insert 0x444440,
  and my rows 0x444a80-0x445f40. These are called only by the chat code, the chat initialiser
  0x5501e0 or one another, and two of them (0x444020, 0x445980) use the gp word 0x559d64 that
  follows chat's. So lobby_chat.cpp ends at 0x445f40 (0x446080 has its static in the next gp block
  0x559d68..0x559d78, with `RefreshDMEJoinedCount` 0x4460e0..0x446660). The start is 0x4432b0 or
  0x442880 (see Still unsure). The SOCOM 1 deque rows of zNetMedius.cpp are all settled removed, so
  the deque code is new.
- **G.**
  - 0x4b0e60 and 0x4b0ec0 sit between `process_arguments` and st_core.cpp's first function.
    0x4b0e60 frees the option map whose pointer (gp 0x559da8) only `process_arguments` and it use.
    0x4b0ec0 is called only by `process_arguments`. Owner options.cpp.
  - 0x4b3690-0x4b48c0 is the subtitle vector code of st_core.cpp: 0x4b48c0 is registered by
    `__sinit_st_core.cpp`, the others are called only by CCinematicState code and use st_core's pool
    (placement A21).
  - 0x4b4940-0x4b4b40 (without the paired `CSealCtrl::GetMenuState` 0x4b4950) and 0x4b58e0 use
    thezoom.cpp's .bss block 0x5fce90..0x5fceb0, its gp block 0x559dc0..0x559df4 and its pool
    ("init_lens_fx" ... at 0x545580). 0x4b58e0 is the last function before st_exit.cpp's `UnInit`
    (placement A24, which lacks 0x4b58e0).
  - 0x4b9e30-0x4b9ea0 are small C2D helpers used only by BitmapReticule, between st_load.cpp's last
    function 0x4b9e20 and `CHUD::UpdateClockText` 0x4b9f00. 0x4b9ea0 loads the empty literal
    0x545ce0, which `CHUD::UpdateClockText` and `CHUD::Init` also load, so it is hud_main.cpp's.
    The other three cite nothing.
- **H, the initialisers.** All 29 are new: the unpaired SOCOM 1 initialisers are `iostream`
  0x4814b0, `zrndr_init` 0x482f50, `pttserver` 0x488ae0 and `vparms` 0x488b40, and none fits by
  table position and work. Two are new initialisers of known files: 0x54b450 (int_bbox.cpp) and
  0x54eda0 (vis_bands.cpp) each set a 16-byte (0, 1, 0, 0) vector that only that file's code reads,
  and each sits in the table where its file's code sits in the code order. 0x549ce0 is library
  code (MSL's ctype table). 0x54bd20 holds only the `<iostream>` Init objects of the new unit at
  0x2812f0. The lobby initialisers 0x54ff70-0x550510 follow zNetMedius's in the table, one per
  lobby unit, in code order: room list, clan, ladder, chat, the BriefingRoom global, CAcctDB,
  buddies. The rest are described row by row.

Owners that rest on data blocks rather than a file-name string or an enclosing file (blank them if
only those two count): 0x3e13b0-0x3e1c40 (veh_turret.cpp), 0x444a80-0x445f40 (lobby_chat.cpp, from the
user's initialiser), 0x4b0e60 and 0x4b0ec0 (options.cpp), 0x4b4940-0x4b4b40 and 0x4b58e0 (thezoom.cpp),
0x4b9ea0 (hud_main.cpp), 0x54b450 (int_bbox.cpp) and 0x54eda0 (vis_bands.cpp).

## The 0.70 line

| band | pairs | confirmed | wrong |
|---|---|---|---|
| 0.50 to 0.70 | 12 | 12 | 0 |

All 12 are the adjustor thunks of block C. There are no pairs in other bands.

## Still unsure

- **0x549ce0 and `__sinit_iostream.cpp`.** lib-c also left this open. I settle 0x549ce0 as new:
  it fills the ctype mask table and follows locale's slot, while SOCOM 1's iostream initialiser
  only sets a guard byte and precedes locale's. A successor in a newer MSL is not ruled out.
- **lobby_chat.cpp's start.** 0x442880-0x442d50 (small helpers, `RecoverFromNetError`, `Bailout`,
  `LookupMediusCallbackStatus`) follow the previous unit's template tail (0x441730-0x442530) and
  have no chat data; `RecoverFromNetError`'s gp word 0x559d58 sits right before chat's 0x559d5c. They
  open lobby_chat.cpp or form a unit of their own without an initialiser.
- **0x4b9e30, 0x4b9e70, 0x4b9e80**: hud_main.cpp's head like 0x4b9ea0, or st_load.cpp's tail.
- **SOCOM 1 `SetInsertPt` 0x3c2ab0** (settled removed earlier): its work is now split between
  0x41c8a0 and the cursor setters 0x41ab00 / 0x41ace0 / 0x41b920 / 0x41bb20. Not a pair; no change.
- One-liners that only name the caller (no calls, no data): 0x3e1ae0, 0x417b50, 0x417c30, 0x4185d0,
  0x418770, 0x445df0.

## Conflicts

None. No settled row has any of these 201 addresses, and none of the SOCOM 1 sides used here is
settled elsewhere.

## Open questions

Placements for the user, each with the block and a best guess:

1. **The CVehicle unit** 0x3e66b0-0x3e8ed0 (rows 0x3e76d0-0x3e8ed0; initialiser 0x54f2d0): placement
   A10, `src/gamez/zVehicle/veh_vehicle.cpp`.
2. **The adjustor-thunk run** 0x3ffa90-0x3ffbc0 (with its exact neighbours): between zui_2d.cpp and
   zui_spec.cpp on both sides; guess `src/gamez/zUI/zui_2d.cpp`, or the G1 policy.
3. **The text-entry unit** 0x41a340-0x41d280 with initialiser 0x54fea0: a file of its own after
   zui_skb_srv.cpp; name unknown, guess an invented `src/gamez/zUI/zui_skb_edit.cpp` (B7 would need
   to stop at 0x41a300).
4. **The Korean initialiser 0x54f500**: placement B1 (`zui_skb_korean.cpp`).
5. **0x446080** (JoinAsSpectator test): the unit after lobby_chat.cpp (gp block 0x559d68..0x559d78,
   code from 0x446080 on). Guess: the same file as the BriefingRoom global of 0x550350 (item 11).
6. **0x4b9e30, 0x4b9e70, 0x4b9e80**: guess `src/Apps/FTS/hud/hud_main.cpp`, with 0x4b9ea0.
7. **0x54bd20 and the new unit 0x2812f0-0x2818e0** (a per-frame screen effect from
   `CCoreState::Tick`, between zrndr_pipe.cpp and char_type.cpp): name unknown, guess a new zRender
   file.
8. **0x54e1e0** (CAiGroup, placement C2) and **0x54e260** (CAiSUseVehicle 0x3401d0-0x340d30, still
   open in the sheet).
9. **0x54e600** (sound-queue classes 0x34c8a0-0x34db80): headset.cpp or a new zSound file, as the
   zArchive note asks. **0x54e890** (vector 0x5c7860): util_output.cpp or util_bufio.cpp, as the same
   note asks. **0x54e7f0** (vector 0x5c7710): a zTexture unit linked before ztex_manager.cpp; its
   helpers 0x356040 and 0x357530 lie in and after ztex_manager.cpp's range; guess ztex_manager.cpp's
   neighbour ztex_palette.cpp, weak.
10. **The lobby units 0x54ff70, 0x54ffb0, 0x5500a0**: placements A14 (lobby_roomlist.cpp), A1 and A2.
    With the user's `zLobby` module, should lobby_roomlist.cpp and these units move from `zNetwork`
    to `src/gamez/zLobby/`? I left 0x54ff70's owner empty for that reason.
11. **0x550350** (BriefingRoom global 0x5e9160): its users `JoinGame` 0x447330,
    `cbGetRandomGameList` 0x447e20 and `DoJoinRandomGame` 0x447fc0 lie in 0x446080-0x448d50 (game
    join, game creation, login), which also uses the .bss 0x5e9200..0x5e92a8. Name unknown, guess
    an invented zLobby file.
12. **0x5503f0** (CAcctDB): the unit of about 0x4495f0-0x44fce0 (its vtable slots end at 0x44fce0) of `CZUniversInformationServer::CAcctDB`
    (RTTI 0x5353c8): accounts kept on the memory card as a CSaveModule ("AcctInfo": HOST, NAME,
    TOWN, PASSWORD, PORT, GENDER, PROFILES; per-profile MISSION, SEAL, SKIN, weapons) and the
    universe list ("SOCOM Online", "SOCOM Backup Universe", UniverseNews). This is the only lobby
    file-reading code found, so it is the best candidate for the predecessor of `lobby_file.cpp` /
    `CLobbyFileIO`; that name comes from Fireteam Bravo 1 and is weak. No other trace of either.
13. **0x550510** (buddy, ignore and friend-confirmation lists): the buddy code up to 0x4517d0 (its start, near 0x44fe70, is open);
    name unknown, guess an invented zLobby file.
14. **The initialisers after st_shutdown's**: 0x5529e0, 0x552a30, 0x552a80 (table-only, B4),
    0x552ad0 (the command-menu global, A11), 0x552be0 and 0x552c70 (B2); and 0x552dd0, 0x552f90,
    0x553060, the units of the new HUD code 0x4f8db0-0x4fe500 (weapon select, reticule and team
    names, spectator info), which the 0x4e0000-0x4fffff checker sees.

## Hints for other checkers

- **0x445de0 is a wrong pair.** The map pairs it (deviating, 0.500, by position) with the Medius stub
  `MediusUniqueCallbackJoinChannelRequestHandler` 0x3cf678. 0x445de0 is `jr ra; move v0, a0`, called
  by the deque construction 0x445980; the stub returns 76. The same holds for the unsure rows
  0x44f4b0 and 0x44f640 (8-byte helpers of the CAcctDB vector code).
- **0x54bbb0 may be `__sinit_zrndr_init.cpp` 0x482f50** (settled new by g5). Both build only the
  `<iostream>` Init objects and sit right before zrndr_pipe's slot. In SOCOM 2 its gp pair
  0x559554 / 0x559558 comes after zrdr_local's 0x55954c / 0x559550 and before zrndr_pipe's 0x55955c,
  and `zRndrInit` 0x27ad60 lies between those two files in code. Units open their gp block with
  these objects, so the pair marks zrndr_init.cpp's start.
- **`<iostream>` initialisers mark unit starts.** Every unit that includes `<iostream>` gets its own
  initialiser that builds `__nInit` and `__wInit` (31 in SOCOM 2). The two gp words come first in the
  unit's gp block.
- **0x415cc0-0x416760** (`TickScaling` included) is zui_skb_srv.cpp by data, as B7 says; the map's
  owner column still gives zui_skb.cpp (the tool's position guess, not a settled owner).
- **SOCOM 1 `HandleUsbKbd`'s key tables** live on in the text-entry unit's pool (0x5305d0..0x530660,
  used by 0x41c3e0 and 0x41c410).
- **False string hits.** String scans that pair every `lui` with the next `addiu` on the same register
  give false names (0x41cd40 "skb_srv.cpp", 0x41bfc0 "FireRifleKickRandomDist").
- **SOCOM 1 `pttserver` 0x488ae0 and `vparms` 0x488b40** (iostream objects only) have no partner among
  SOCOM 2's last initialisers, which all build tables or pools; `iostream` 0x4814b0 is still open.
- **Lobby gp blocks**, for bounding units: lobby_chat 0x559d5c..0x559d64; the next unit
  0x559d68..0x559d78; CAcctDB 0x559d7c..0x559d90.

## Settled rows

```
release	prototype	basis	checker	date	owner	flags
0x3e13b0	new	CTurret vtable slot +0x60 (new virtual): copies the vector at +0x370 to the caller and returns 1; first of ten new functions that open veh_turret.cpp between the SIF library and SetTarget 0x3e1fa0, where SOCOM 1's veh_turret.cpp also starts	apache-proto-check-g34	2026-12-17	src/gamez/zVehicle/veh_turret.cpp	
0x3e13d0	new	CTurret vtable slot +0x64 (new virtual): returns the field +0x278	apache-proto-check-g34	2026-12-17	src/gamez/zVehicle/veh_turret.cpp	
0x3e13e0	new	CTurret vtable slot +0x68 (new virtual): copies the vector at +0x37c to the caller and returns 1	apache-proto-check-g34	2026-12-17	src/gamez/zVehicle/veh_turret.cpp	
0x3e1400	new	removes the turret from the turret list (find 0x3e5630, vector_pod erase); caller ~CTurret 0x3e3fe0	apache-proto-check-g34	2026-12-17	src/gamez/zVehicle/veh_turret.cpp	
0x3e1540	new	stores a recoil value at +0x3b0 and rebuilds the turret matrix (0x3e1560 with 0.0); caller CZSealBody::Recoil	apache-proto-check-g34	2026-12-17	src/gamez/zVehicle/veh_turret.cpp	
0x3e1560	new	builds the turret matrices (sceVu0UnitMatrix, rotation helpers 0x3e18e0 and 0x3e16a0, SetMatrix, BuildMTW); callers CTurret::Tick, the CTurret constructor, 0x3e1540	apache-proto-check-g34	2026-12-17	src/gamez/zVehicle/veh_turret.cpp	
0x3e16a0	new	rotation helper (cosf, sinf, asinf, Normalize) with a local static at 0x5df910 in veh_turret's .bss block; caller 0x3e1560	apache-proto-check-g34	2026-12-17	src/gamez/zVehicle/veh_turret.cpp	
0x3e18e0	new	rotation helper (sinf, cosf, Normalize) with a local static at 0x5df8d0 in veh_turret's .bss block; caller 0x3e1560	apache-proto-check-g34	2026-12-17	src/gamez/zVehicle/veh_turret.cpp	
0x3e1ae0	new	CTurret::Tick helper (344 bytes, no calls); only caller CTurret::Tick	apache-proto-check-g34	2026-12-17	src/gamez/zVehicle/veh_turret.cpp	
0x3e1c40	new	target search over the DiPool lists (0x3007b0, 0x300750, 0x300720, CEntity::GetNode, CPnt3D::Sub); caller the turret PreTick helper 0x3e29a0	apache-proto-check-g34	2026-12-17	src/gamez/zVehicle/veh_turret.cpp	
0x3e76d0	new	constructor of the new vehicle entity class (CEntity base constructor, vtable 0x555690, unit matrices, 0x3e7390); callers the vehicle creators 0x3e7060 and 0x3e7200; CVehicle unit (placement A10)	apache-proto-check-g34	2026-12-17		
0x3e77b0	new	loads the mission's vehicles by name (strcasecmp, creator 0x3e7060); caller CMission::LoadVehicles	apache-proto-check-g34	2026-12-17		
0x3e7930	new	loads the mission's vehicles from the vehicle defs (creator 0x3e7200); caller CMission::LoadVehicles	apache-proto-check-g34	2026-12-17		
0x3e79d0	new	calls the vehicle-def reader 0x3e79f0; caller CMission::Init	apache-proto-check-g34	2026-12-17		
0x3e79f0	new	reads the "VEHICLE" entries of a reader file into the def vector 0x5df990 (zrdr_read, zrdr_findtag, zrdr_free)	apache-proto-check-g34	2026-12-17		
0x3e7ba0	new	name prefix match (strlen, strncmp), a twin of CTurretDefVector::PrefixMatch; caller the creator 0x3e7200	apache-proto-check-g34	2026-12-17		
0x3e7e70	new	def-vector push (insert 0x3e85d0, element copy 0x3e7f30); caller the reader 0x3e79f0	apache-proto-check-g34	2026-12-17		
0x3e7f30	new	vehicle-def element copy (1688 bytes, no calls); caller 0x3e7e70	apache-proto-check-g34	2026-12-17		
0x3e85d0	new	vector insert of the vehicle defs ("vector::insert length error"); caller 0x3e7e70	apache-proto-check-g34	2026-12-17		
0x3e8ed0	new	destructor of the vehicle-def vector 0x5df990, registered by the CVehicle unit's initialiser 0x54f2d0	apache-proto-check-g34	2026-12-17		
0x3ffa90	0x3b2a70	@136@~C2DCounter adjustor thunk: both jump to the paired ~C2DCounter (0x3ffa20 / 0x3b2890); only the this adjustment changed (-140 to -148); C2DCounter's secondary vtable slot on both sides	apache-proto-check-g34	2026-12-17		
0x3ffaa0	0x3b2a80	@136@~CRenderableString adjustor thunk: both jump to the paired ~CRenderableString (0x3fd0c0 / 0x3afce0); adjustment -140 to -148	apache-proto-check-g34	2026-12-17		
0x3ffab0	0x3b2a90	@136@~CWrappedText adjustor thunk: both jump to the paired ~CWrappedText (0x3fc880 / 0x3af350); adjustment -140 to -148	apache-proto-check-g34	2026-12-17		
0x3ffad0	0x3b2ab0	@136@~CTeleType adjustor thunk: both jump to the paired ~CTeleType (0x3ff0d0 / 0x3b2060); adjustment -140 to -148	apache-proto-check-g34	2026-12-17		
0x3ffb00	0x3b2ae0	@1040@CSliderBar::UpdateUIVar adjustor thunk: both jump to the paired UpdateUIVar (0x3f4f30 / 0x3a8000); adjustment -1040 to -1072	apache-proto-check-g34	2026-12-17		
0x3ffb10	0x3b2af0	@1040@~CSliderBar adjustor thunk: both jump to the paired ~CSliderBar (0x3fef60 / 0x3b1c90); adjustment -1040 to -1072	apache-proto-check-g34	2026-12-17		
0x3ffb40	0x3b2b20	@1040@CCheckBox::UpdateUIVar adjustor thunk: both jump to the paired UpdateUIVar (0x3fee80 / 0x3b1bb0); adjustment -1040 to -1072	apache-proto-check-g34	2026-12-17		
0x3ffb50	0x3b2b30	@1040@~CCheckBox adjustor thunk: both jump to the paired ~CCheckBox (0x3fed70 / 0x3b1ab0); adjustment -1040 to -1072	apache-proto-check-g34	2026-12-17		
0x3ffb80	0x3b2b60	@136@~CScrollText adjustor thunk: both jump to the paired ~CScrollText (0x3feb90 / 0x3b18d0); adjustment -140 to -148	apache-proto-check-g34	2026-12-17		
0x3ffb90	0x3b2b90	@136@C2DClock::UpdateUIVar adjustor thunk: both jump to the paired UpdateUIVar (0x3ee530 / 0x3a16b0); adjustment -140 to -148	apache-proto-check-g34	2026-12-17		
0x3ffba0	0x3b2ba0	@136@~C2DClock adjustor thunk: both jump to the paired ~C2DClock (0x3feaa0 / 0x3a1570); adjustment -140 to -148	apache-proto-check-g34	2026-12-17		
0x3ffbb0	0x3b2b70	@136@CRenderableString::UpdateUIVar adjustor thunk: both jump to the paired UpdateUIVar (0x3fbd60 / 0x3ae7a0) and sit in six secondary vtables on each side; adjustment -140 to -148; moved after the C2DClock pair	apache-proto-check-g34	2026-12-17		
0x3ffbc0	new	@136@~CSecureText adjustor thunk (j 0x3ee3c0, -148), slot of CSecureText's secondary vtable 0x5557d8; CSecureText is new in SOCOM 2	apache-proto-check-g34	2026-12-17		
removed	0x3b2b80	@136@~CTickerTapeText adjustor thunk (vtable word 0x48ae48): CTickerTapeText is gone (settled removed in the zUI-a note) and no SOCOM 2 thunk jumps to a like destructor	apache-proto-check-g34	2026-12-17		
0x416910	new	reads the stick for the soft keyboard (UiGetDirStickMoved); caller SkbHandleInput	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x416ab0	new	moves the cursor node 0x5e1a20 (CNode::SetPosition); callers the cursor setters 0x41ab00, 0x41ace0, 0x41b920	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x416ad0	new	sets a key bitmap's UVs for a key state (C2DBitmap::SetUV); callers the key-state helper 0x40d750 and ShowSkb	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x416c80	new	clears the gp word gp-0x5db0; callers 0x41b380, 0x41b620	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x416c90	new	reads a tagged pair of reals from a reader node (zrdr_findtag); callers 0x40fb00, the property reader 0x417d10, 0x418520	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x416dd0	new	sets a C2DString's font and position; caller 0x41a6d0 (three times)	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x416ed0	new	lays out the keyboard's text nodes on show (GetKeyReadThisFrame, SetPosition, SetFont); caller ShowSkb	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x417250	new	builds the keyboards' display (node "AllSkbsRoot", "SkbHighlight.tif", sound lookups 0x419440); caller PrepSkbsForDisplay	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x4176a0	new	loads a keyboard bitmap and adds its 2D node (PrepTexture, C2DBitmap::Load, Add2dNode); callers PrepForDisplay, 0x40de90	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x417730	new	resets the server state on close; callers ShutdownBegin, 0x40e5a0, 0x40e5e0	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x417890	new	UI command loader reached through a data table: reads UiVar, MaxBytes, MaxChars and allocates with _calloc citing "zui_skb_srv.cpp"	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x417b50	new	key-state helper (220 bytes, no calls); callers 0x40eb80, 0x40f2b0	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x417c30	new	key-state helper (220 bytes, no calls); caller 0x40f2b0	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x417d10	new	per-keyboard property reader (Name, Background, ShiftBackground, Source ...); caller CreateSoftKeyboard	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x4184f0	new	stores a four-float rectangle in the keyboard's slot table (+0x70 + 16 * index); caller 0x417d10	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x418520	new	reads "Size" and "Pos" through 0x416c90; caller 0x417d10	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x418590	new	zrdr_flat_findtag_startidx with start index 0; caller 0x417d10	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x4185a0	new	builds a four-word rectangle from two pairs; callers 0x417d10, 0x418930	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x4185d0	new	keyboard helper (136 bytes, no calls); caller 0x40f2b0	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x418660	new	UTF-8 length helper over the edit text (0x367740); caller 0x41b620	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x418770	new	helper (84 bytes, no calls); caller 0x41a880	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x4187d0	new	returns whether the flag byte gp-0x5dbc is set; callers 0x40eee0, TickSkb	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x4187e0	new	returns whether the flag byte gp-0x5dc8 is clear; caller 0x41b620	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x4187f0	new	returns whether the mode byte gp-0x5dc4 is 2; caller 0x41b480	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x418800	new	returns whether the mode byte gp-0x5dc4 is 1; caller 0x41a910	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x418810	new	invalidates the keyboards' display (276 bytes); caller InvalidateSkbsDisplay	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x418930	new	reads CommonSoftKeyboardProps (RepeatDelay, RepeatSpeedStart, RepeatAccelTime ...) and the Korean rules (0x412730); caller ZuiInit	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x418e40	new	loads a bitmap, positions it and calls a member-function pointer; callers 0x40de50, 0x40e690	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x418ef0	new	parses UiGetTextFromUser's arguments ("MsgPlayer title too long!", "Action2 title too long!")	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x4190d0	new	returns the byte gp-0x6ee0; caller ShowNonScalingElements	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x4190e0	new	helper (60 bytes); callers 0x41b020, 0x41b480	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x419120	new	helper (44 bytes); caller PrepForDisplay	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x419150	new	returns the byte gp-0x5dc0; caller TickSkb	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x419160	new	creates a node (CNode::Create); caller PrepForDisplay	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x4191d0	new	positions and reloads the keyboard bitmaps while scaling (SetPosition, C2DBitmap::Load); caller TickScaling	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x419440	new	looks up the keyboard sounds (CSnd::GetSoundByName); caller 0x417250	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x419590	new	reads SCALE, COLOR, FONT and POSITION of a keyboard element; caller 0x417d10	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x419840	new	vector range copy and destroy for the property vector (0x419b50, 0x419930); caller 0x417d10	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x419930	new	vector element destroy loop (0x2770e0); caller 0x419840	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x419b50	new	vector insert of the property vector ("vector::insert length error"); caller 0x419840	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x41a170	new	string element copy (basic_string::reserve); caller 0x419b50	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x41a240	new	destructor of the array 0x5dfbd0, registered by the initialiser 0x54f590	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x41a2a0	new	element destructor of the array 0x5dfbd0 (__destroy_arr); callers 0x41a240, 0x54f590	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x41a300	new	element constructor of the array 0x5dfbd0, passed to __construct_array by 0x54f590	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x41a340	new	commits the Korean composition into the edit text (0x4122f0, 0x412320, 0x41a440, 0x41a480, 0x41b620); caller 0x41a9f0; text-entry unit 0x41a340-0x41d280 (initialiser 0x54fea0)	apache-proto-check-g34	2026-12-17		
0x41a3b0	new	resets the edit state on close (80 bytes); caller ShutdownBegin	apache-proto-check-g34	2026-12-17		
0x41a400	new	per-frame edit tick (60 bytes); caller TickSkb	apache-proto-check-g34	2026-12-17		
0x41a440	new	refreshes the edit text (0x41a480, 0x41b620); callers 0x41a340, 0x41b150, 0x41b380	apache-proto-check-g34	2026-12-17		
0x41a480	new	builds the displayed edit string (basic_string append, UTF-8 helper 0x367740)	apache-proto-check-g34	2026-12-17		
0x41a6d0	new	sets up the three edit lines on show (0x416dd0 three times, 0x41bcc0); caller ShowSkb	apache-proto-check-g34	2026-12-17		
0x41a7e0	new	adds the edit lines' three 2D nodes (Add2dNode); caller PrepSkbsForDisplay	apache-proto-check-g34	2026-12-17		
0x41a850	new	adds one character to the edit text (0x41b620, Korean 0x412e40); callers the key actions	apache-proto-check-g34	2026-12-17		
0x41a880	new	reads a UI variable into the edit (0x418770, 0x41a9f0); caller 0x40f2b0	apache-proto-check-g34	2026-12-17		
0x41a910	new	cursor move (0x418800, 0x41bb20); caller 0x40eee0	apache-proto-check-g34	2026-12-17		
0x41a960	new	cursor update (0x416270, 0x41bb20, C2DString::UpdatePos); caller 0x40f2b0	apache-proto-check-g34	2026-12-17		
0x41a9f0	new	ends the Korean composition (0x412530, 0x41a340, 0x412e40, 0x4143d0); callers 0x41a880, 0x41c460	apache-proto-check-g34	2026-12-17		
0x41aa70	new	cursor update (C2DString::UpdatePos, 0x41bb20, 0x416340); caller 0x40f2b0	apache-proto-check-g34	2026-12-17		
0x41ab00	new	cursor setter: measures the prefix (0x41c8a0) and moves the cursor node (0x416ab0); callers 0x40eb80, 0x40fe20	apache-proto-check-g34	2026-12-17		
0x41ace0	new	cursor setter like 0x41ab00; callers 0x40eb80, 0x40fe20	apache-proto-check-g34	2026-12-17		
0x41ae40	new	builds a string with the UTF-8 helper 0x3676a0; caller 0x40e5e0	apache-proto-check-g34	2026-12-17		
0x41af80	new	updates the three edit lines' positions (C2DString::UpdatePos); caller InvalidateSkbsDisplay	apache-proto-check-g34	2026-12-17		
0x41b020	new	loads the edit text from a UI variable (CUIVarManager::Find); caller 0x40e5e0	apache-proto-check-g34	2026-12-17		
0x41b150	new	edit step over UTF-8 characters (0x367740, 0x3676a0, 0x41a440, Korean 0x412e40); caller 0x40e5e0	apache-proto-check-g34	2026-12-17		
0x41b290	new	clears the edit (0x41bcc0, 0x41b920, Korean 0x412e40, 0x417730); caller 0x40f2b0	apache-proto-check-g34	2026-12-17		
0x41b360	new	clears the gp word gp-0x5d5c; caller 0x40eb80	apache-proto-check-g34	2026-12-17		
0x41b370	new	tail call to the Korean reset 0x412e40; caller ShutdownBegin	apache-proto-check-g34	2026-12-17		
0x41b380	new	Korean-aware edit step (0x412bd0, 0x41a440, 0x41a480, 0x416c80); callers 0x40eb80, 0x40eee0, 0x40f2b0	apache-proto-check-g34	2026-12-17		
0x41b480	new	writes the edit text to a UI variable (CUIVarManager::Add); callers 0x40e5e0, 0x40f2b0	apache-proto-check-g34	2026-12-17		
0x41b5f0	new	converts the text to half-width katakana (0x41bfc0), then inserts it (0x41b620); caller 0x40f2b0	apache-proto-check-g34	2026-12-17		
0x41b620	new	inserts text into the edit buffer within its byte limit (0x4187e0, 0x368290, UTF-8 helpers)	apache-proto-check-g34	2026-12-17		
0x41b920	new	cursor setter (0x41c8a0, 0x416ab0); callers 0x41a480, 0x41a6d0, 0x41b290	apache-proto-check-g34	2026-12-17		
0x41bb00	new	returns a <= b; caller 0x41b920	apache-proto-check-g34	2026-12-17		
0x41bb10	new	returns a < b; caller 0x41b920	apache-proto-check-g34	2026-12-17		
0x41bb20	new	cursor setter (0x41c8a0, 0x416ab0); callers 0x41a910, 0x41a960, 0x41aa70	apache-proto-check-g34	2026-12-17		
0x41bcc0	new	rewraps the edit text into lines (0x41c510) and updates the C2DStrings	apache-proto-check-g34	2026-12-17		
0x41be90	new	builds a string (append, UTF-8 helper 0x367740); caller 0x41a480	apache-proto-check-g34	2026-12-17		
0x41bfc0	new	full-width to half-width katakana conversion over the table 0x530440..0x5305c0	apache-proto-check-g34	2026-12-17		
0x41c3c0	new	key action: adds a space (0x41a850 with 32); caller 0x40eb80	apache-proto-check-g34	2026-12-17		
0x41c3d0	new	empty function (jr ra); caller InvalidateSkbsDisplay	apache-proto-check-g34	2026-12-17		
0x41c3e0	new	key action: digit row with shift (the USB-keyboard tables 0x530630 and 0x530660), adds the character; caller 0x40eb80	apache-proto-check-g34	2026-12-17		
0x41c410	new	key action: punctuation with shift (the USB-keyboard tables 0x530600 and 0x5305d0), adds the character; caller 0x40eb80	apache-proto-check-g34	2026-12-17		
0x41c440	new	key action: adds '-' or '_' by shift; caller 0x40eb80	apache-proto-check-g34	2026-12-17		
0x41c460	new	key action for letters (toupper, Korean jamo 0x412f40, katakana 0x41bfc0), adds the character; caller 0x40eb80	apache-proto-check-g34	2026-12-17		
0x41c510	new	word-wraps text into a vector of CSaferStr (lines measured by 0x41ca20); callers 0x41bcc0, hudOpenHelpPopup	apache-proto-check-g34	2026-12-17		
0x41c8a0	new	width of the first N UTF-8 characters of a string (C2DString measure); callers the cursor setters	apache-proto-check-g34	2026-12-17		
0x41ca20	new	measures a line with a temporary C2DString (Load, UpdatePos); caller 0x41c510	apache-proto-check-g34	2026-12-17		
0x41cc80	new	string reserve and copy helper; caller 0x41ca20	apache-proto-check-g34	2026-12-17		
0x41ccf0	new	string copy helper; caller 0x41ca20	apache-proto-check-g34	2026-12-17		
0x41cd40	new	vector<CSaferStr> insert ("vector::insert length error" from this unit's own pool at 0x530690); caller 0x41c510	apache-proto-check-g34	2026-12-17		
0x41d210	new	vector<CSaferStr> destructor; caller 0x41c510	apache-proto-check-g34	2026-12-17		
0x41d280	new	CSaferStr element destroy helper; callers 0x41cd40, 0x41d210	apache-proto-check-g34	2026-12-17		
0x41e4b0	new	lgAudWriteVag (named by its own strings): a new entry of the Logitech USB audio library after lgAudWrite (sceSifCallRpc under the semaphore); library code	apache-proto-check-g34	2026-12-17		
0x41f538	new	lgAudAWriteVag (named by its own strings): its asynchronous twin after lgAudAWrite; library code	apache-proto-check-g34	2026-12-17		
0x444a80	new	grows the chat deque's buffer for push_back (allocate, copy, delete); caller the push_back 0x444020	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x444cc0	new	cdeque construction and reserve ("cdeque::construction length error"); caller 0x444020	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x444db0	new	pops the front chat entry (0x445090, 0x444e90, delete); caller 0x443f70	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x444e90	new	chat entry destroy helper (504 bytes); callers 0x444db0, 0x445630	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445090	new	chat entry helper (316 bytes); callers 0x444db0, 0x445630, 0x445980	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x4451d0	new	destructor of the chat deques 0x5e9100 and 0x5e9130, registered by the lobby_chat initialiser 0x5501e0	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445240	new	returns whether the deque's +0x14 is zero; caller 0x5501e0	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445250	new	tail call to the pop 0x443f70; caller 0x5501e0	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445260	new	tail call to the push_back 0x444020; caller 0x5501e0	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445270	new	clears a deque (0x445630, delete); caller 0x5501e0	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x4452d0	new	constructs a deque (0x445300); caller 0x5501e0	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445300	new	deque construction (0x445370, 0x445df0, 0x445980); caller 0x4452d0	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445370	new	construction helper (0x4453e0, delete); caller 0x445300	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x4453e0	new	forwards to 0x445410; caller 0x445370	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445410	new	cdeque buffer set-up (0x4456c0); caller 0x4453e0	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x4455b0	new	forwards to 0x4455e0; caller 0x5501e0	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x4455e0	new	forwards to 0x445610; caller 0x4455b0	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445610	new	zeroes a four-word header and returns it; caller 0x4455e0	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445630	new	destroys a deque's entries and buffers (0x445090, 0x444e90, 0x445f40); callers 0x4451d0, 0x445270	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x4456c0	new	cdeque construction ("cdeque::construction length error"); caller 0x445410	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445980	new	deque construction ("deque::construction length error"; cdeque reserve, 0x445dd0, 0x445de0); caller 0x445300	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445dd0	new	tail call to cdeque::resize; caller 0x445980	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445df0	new	construction helper (324 bytes, no calls); caller 0x445300	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x445f40	new	frees a deque's buffers (three deletes); caller 0x445630	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x446080	new	returns whether the "JoinAsSpectator" valve is set (pointer cached in gp 0x559d78 by CValve::GetByName) or the byte gp 0x5593ac is set; ten callers in zFTS, zNetwork and the lobby code; a real function with its own static, not an inline copy	apache-proto-check-g34	2026-12-17		
0x4b0e60	new	deletes the option map held in gp 0x559da8 (map code 0x3698b0, delete); caller main; the pointer is shared only with process_arguments	apache-proto-check-g34	2026-12-17	src/Apps/FTS/options.cpp	
0x4b0ec0	new	copies a string option's value into the 64-byte buffer 0x55a3e8 (strncpy; the start-menu buffer read by UISetDefaultMenuScreen and CLoadState); caller process_arguments; sits between it and st_core.cpp	apache-proto-check-g34	2026-12-17	src/Apps/FTS/options.cpp	
0x4b3690	new	sorts the subtitle vector (0x4b4700, 0x4b4450); caller CCinematicState::SetMovie	apache-proto-check-g34	2026-12-17	src/Apps/FTS/state/st_core.cpp	
0x4b3e00	new	vector insert for the subtitle vector (st_core's pool strings 0x545540, 0x545560); caller 0x4b3580	apache-proto-check-g34	2026-12-17	src/Apps/FTS/state/st_core.cpp	
0x4b4250	new	vector reserve ("vector::reserve length error" 0x545520); caller 0x4b35b0	apache-proto-check-g34	2026-12-17	src/Apps/FTS/state/st_core.cpp	
0x4b43d0	new	clears the vector (size = 0); callers 0x4b2430, 0x4b24d0	apache-proto-check-g34	2026-12-17	src/Apps/FTS/state/st_core.cpp	
0x4b43e0	new	frees the vector's data; caller 0x4b2430	apache-proto-check-g34	2026-12-17	src/Apps/FTS/state/st_core.cpp	
0x4b4450	new	sort helper; caller 0x4b3690	apache-proto-check-g34	2026-12-17	src/Apps/FTS/state/st_core.cpp	
0x4b4700	new	sort helper; caller 0x4b3690	apache-proto-check-g34	2026-12-17	src/Apps/FTS/state/st_core.cpp	
0x4b48c0	new	destructor of the subtitle vector 0x5fce30, registered by __sinit_st_core.cpp 0x5506e0	apache-proto-check-g34	2026-12-17	src/Apps/FTS/state/st_core.cpp	
0x4b4940	new	stores its argument in thezoom's gp word gp-0x5c0c; caller CMPExitState::UnInit	apache-proto-check-g34	2026-12-17	src/Apps/FTS/game/thezoom.cpp	
0x4b4960	new	pushes a lens effect (CZKit::Apply_LensEffects, CZAnim::Stop) over thezoom's gp words; callers OpenPauseMenu, SwitchMapToFullScreen, PlayCamera	apache-proto-check-g34	2026-12-17	src/Apps/FTS/game/thezoom.cpp	
0x4b49d0	new	pops the lens effect (0x4b4a10); callers ClosePauseMenu, SwitchToCompassMap, CleanupCamera	apache-proto-check-g34	2026-12-17	src/Apps/FTS/game/thezoom.cpp	
0x4b4a10	new	restores the lens-effect animation (CZAnim::Stop, Activate) from thezoom's block 0x5fce90; callers OnDeath, ~CZSealBody, CameraZoom::HandleNewZoom, PlayCamera, CleanupCamera, SwitchToCompassMap, 0x4b49d0, 0x4b4b40, 0x4b58e0	apache-proto-check-g34	2026-12-17	src/Apps/FTS/game/thezoom.cpp	
0x4b4ac0	new	stops the lens-effect animations held in 0x5fce90..0x5fceb0; caller 0x224720	apache-proto-check-g34	2026-12-17	src/Apps/FTS/game/thezoom.cpp	
0x4b4b40	new	loads the lens-effect animations ("init_lens_fx", "to_thermal_lens_fx" ...) into 0x5fce90..0x5fceb0; caller CMission::OnMissionStart	apache-proto-check-g34	2026-12-17	src/Apps/FTS/game/thezoom.cpp	
0x4b58e0	new	resets the zoom (CAppCamera::SetZoom, 0x2168d0, 0x4b4a10) over thezoom's gp block 0x559dc0..0x559df4; callers CHUD::ReInit_Init, ~CHUD; last function before st_exit.cpp's UnInit	apache-proto-check-g34	2026-12-17	src/Apps/FTS/game/thezoom.cpp	
0x4b9e30	new	calls the object's virtual +0x18, then moves it off screen (position setter 0x3632c0 with -100, -100); caller BitmapReticule::ChangeReticule	apache-proto-check-g34	2026-12-17		
0x4b9e70	new	tail call to the object's virtual +0x1c; caller BitmapReticule::ChangeReticule	apache-proto-check-g34	2026-12-17		
0x4b9e80	new	converts two floats to ints and jumps to the position setter 0x3632c0; caller BitmapReticule::ChangeReticule	apache-proto-check-g34	2026-12-17		
0x4b9ea0	new	sets the object's text (virtual +0x70) to the argument when it is on, else to the empty literal 0x545ce0, which CHUD::UpdateClockText and CHUD::Init also load (hud_main.cpp's pool); caller BitmapReticule::HudTick	apache-proto-check-g34	2026-12-17	src/Apps/FTS/hud/hud_main.cpp	
0x549ce0	new	fills MSL's 16-bit ctype mask table 0x505bb2.. (read by ctype<char>'s constructor 0x18c630) under a guard byte, then sets a second guard; library code; not SOCOM 1's __sinit_iostream.cpp 0x4814b0, which only sets a guard and comes before locale's slot, while this one follows it	apache-proto-check-g34	2026-12-17		
0x54b450	new	__sinit of int_bbox.cpp: sets the vector 0x58e3d0 to (0, 1, 0, 0), read only by CDIPoly::GetAltitude 0x250ea0; table slot between grid_clutter's and int_material's, as int_bbox's code sits right before int_material's	apache-proto-check-g34	2026-12-17	src/gamez/zIntersect/int_bbox.cpp	
0x54bd20	new	builds only the <iostream> Init objects (gp 0x559574 and 0x559578, chain nodes 0x5bcb50 and 0x5bcb60) of the new unit at 0x2812f0, whose statics 0x55957c and 0x5bcb70 follow; table slot between zrndr_pipe's and char_type's	apache-proto-check-g34	2026-12-17		
0x54e1e0	new	builds a CSTable (0x5c1ee0) and the group list 0x5c1f10 (destructor 0x340170): the CAiGroup unit (placement C2)	apache-proto-check-g34	2026-12-17		
0x54e260	new	builds a CSTable (0x5c1f30) only: the unit of CAiSUseVehicle 0x3401d0-0x340d30, whose gp datum follows CAiGroup's	apache-proto-check-g34	2026-12-17		
0x54e600	new	builds the three sound vectors 0x5c7020, 0x5c7040, 0x5c7060 (destructor 0x34d0b0) of the sound-queue classes; slot between zsnd_jukebox's and zsys_sched's	apache-proto-check-g34	2026-12-17		
0x54e7f0	new	constructs the global vector 0x5c7710 (0x356040 with reserve; destructor 0x357530), used by CTexManager, CWorld, CCoreState and CMenuState; slot between valve_list's and ztex_manager's	apache-proto-check-g34	2026-12-17		
0x54e890	new	registers the destructor 0x366110 of the global vector 0x5c7860 (accessor 0x365960); slot between ztex_manager's and zvid_init's	apache-proto-check-g34	2026-12-17		
0x54eda0	new	__sinit of vis_bands.cpp: sets the vector 0x5d8a70 to (0, 1, 0, 0), read only by vector<CMaterial_band>::resize 0x37a450 in vis_bands.cpp; table slot between vis_main's and vis_decal's, as vis_bands' code sits right before vis_decal's	apache-proto-check-g34	2026-12-17	src/gamez/zVisual/vis_bands.cpp	
0x54f500	new	registers 0x415c60 for 0x5dfb80 and 0x415be0 for 0x5dfba0: the Korean input unit 0x411ea0-0x415c60 (placement B1)	apache-proto-check-g34	2026-12-17		
0x54f590	new	__sinit of zui_skb_srv.cpp: the array 0x5dfbd0 (0x41a300, 0x41a2a0; destructor 0x41a240), seven key bitmaps 0x5e18c0..0x5e1e00, a CRenderableString 0x5e1ed0 and nine CSaferStr 0x5e1fa0..0x5e20a0, all used by the code that cites "zui_skb_srv.cpp"	apache-proto-check-g34	2026-12-17	src/gamez/zUI/zui_skb_srv.cpp	
0x54fea0	new	builds three CRenderableStrings 0x5e20c0, 0x5e2190, 0x5e2260 (the edit lines) of the text-entry unit 0x41a340-0x41d280; slot right after zui_skb_srv's	apache-proto-check-g34	2026-12-17		
0x54ff70	new	registers ~BriefingRoomDB 0x436010 for the room DB 0x5e8df0: lobby_roomlist.cpp's initialiser (placement A14)	apache-proto-check-g34	2026-12-17		
0x54ffb0	new	registers ~InvitationsDB, ~ClanInvitationsDB, ~ClanMemberDB and 0x43a280 for 0x5e8f80..0x5e8fe0: the clan unit (placement A1)	apache-proto-check-g34	2026-12-17		
0x5500a0	new	registers ~LadderRankingDB twice and 0x43cea0 twice for 0x5e9000..0x5e9090: the ladder unit (placement A2)	apache-proto-check-g34	2026-12-17		
0x5501e0	new	__sinit of lobby_chat.cpp (the user's finding): constructs the two chat deques 0x5e9100 and 0x5e9130 (0x4455b0, 0x4452d0, 0x445270, 0x445260, 0x445240, 0x445250) and registers their destructor 0x4451d0	apache-proto-check-g34	2026-12-17	src/gamez/zLobby/lobby_chat.cpp	
0x550350	new	constructs the BriefingRoom global 0x5e9160 (0x434430, 0x4348f0; vector deleters at 0x5e91e0 and 0x5e91ec) and registers ~BriefingRoom 0x434900; the global is used by JoinGame 0x447330, cbGetRandomGameList 0x447e20 and DoJoinRandomGame 0x447fc0	apache-proto-check-g34	2026-12-17		
0x5503f0	new	builds CZUniversInformationServer::CAcctDB 0x5e9300 (a CSaveModule named "CAcctDB", vtable 0x5568f8, vector 0x44d860, destructor 0x44fc40) and two vectors 0x5e93e0 and 0x5e9400 (0x44f800, 0x44f650; destructors 0x44fbe0, 0x44fb60) used by the universe-list code 0x449990..0x44bbc0	apache-proto-check-g34	2026-12-17		
0x550510	new	builds the buddy list 0x5e9420, the ignore list 0x5e9440 and the friend-confirmation list 0x5e9460 (destructors 0x4517d0, 0x451750, 0x4516b0), used by the buddy code 0x44ff10..0x4517d0	apache-proto-check-g34	2026-12-17		
0x5529e0	new	builds a CSTable (0x606be0) only; no code reads its block; one of the table-only initialisers after ordersmenu_item's (placement B4)	apache-proto-check-g34	2026-12-17		
0x552a30	new	builds a CSTable (0x606c10) only; no code reads its block (placement B4)	apache-proto-check-g34	2026-12-17		
0x552a80	new	builds a CSTable (0x606c40) only; no code reads its block (placement B4)	apache-proto-check-g34	2026-12-17		
0x552ad0	new	builds a CSTable (0x606c70), the command-menu global 0x606ca0 (constructor 0x4f5380, destructor 0x4f5560) and the caches "mpCache" 0x608050 and "spCache" 0x6080b0 (destructor 0x4eed00) (placement A11)	apache-proto-check-g34	2026-12-17		
0x552be0	new	builds a CSTable (0x608110) and layout floats in gp 0x55a01c..0x55a028: the ammo-display unit (placement B2, first unit)	apache-proto-check-g34	2026-12-17		
0x552c70	new	builds a CSTable (0x608140) and layout floats in gp 0x55a038..0x55a068: the multiplayer info-box unit (placement B2, second unit)	apache-proto-check-g34	2026-12-17		
0x552dd0	new	builds a CSTable (0x6081f0) and the data 0x608210..0x608228 and gp 0x55a06c..0x55a0e0, used by the new weapon-select HUD code (0x4f8de0, 0x4f8f50, 0x4fa7b0, 0x4faee0)	apache-proto-check-g34	2026-12-17		
0x552f90	new	builds a CSTable (0x608300) and the data 0x608320..0x608368, used by 0x4fd370, 0x4fd700 and 0x4fda70 (reticule and team-name marker code)	apache-proto-check-g34	2026-12-17		
0x553060	new	builds a CSTable (0x608380) and the data 0x6083a0..0x6083f8 and gp 0x55a0ec..0x55a0fc, used by 0x4fdc70 ("Kill Count :", "Deaths :") and 0x4fe0b0 ("SPECTATOR INFO")	apache-proto-check-g34	2026-12-17		
0x553180	new	__sinit of mem_overload.cpp: constructs the six zmalloc pools 0x608400..0x6084f0 (0x4ff370, _zmalloc<twenty>, 0x4ff160, 0x4ff050, 0x4fef50, 0x4fee50), whose code cites "mem_overload.cpp" (placement A26)	apache-proto-check-g34	2026-12-17	src/Apps/FTS/mem_overload.cpp	
```
