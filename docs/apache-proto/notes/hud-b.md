# Stage 2: the HUD module Apps/FTS/hud, list b (2026-12-14)

List `Apps/FTS/hud-b` (owner files hud_main, hud_objectives, hud_linemap, hud_newhudmap,
hud_actionbitmap, hud_bitmapreticule, hud_claymoremapitem, hud_missioncams, hud_playermapitem and
hud_teamnames), made with `python tools/release/compare.py --lane apache-proto --lists Apps/FTS/hud`
(sheet with `--sheet Apps/FTS/hud --list b`) at HEAD e78eaa5d. List a of the module was checked at the
same time by `apache-proto-check-g17`; its rows are not touched here. This list was checked by
`apache-proto-check-g18`, who did not write the tool. Rows as the map has them:

| owner file | exact | deviating | unsure | new | removed |
|---|---|---|---|---|---|
| hud_main.cpp | 2 | 35 | 1 | 15 | 8 |
| hud_objectives.cpp | 2 | 22 | 0 | 14 | 14 |
| hud_linemap.cpp | 4 | 20 | 1 | 9 | 8 |
| hud_newhudmap.cpp | 3 | 25 | 0 | 1 | 5 |
| hud_actionbitmap.cpp | 0 | 11 | 2 | 5 | 5 |
| hud_bitmapreticule.cpp | 2 | 10 | 1 | 2 | 4 |
| hud_claymoremapitem.cpp | 5 | 5 | 0 | 0 | 0 |
| hud_missioncams.cpp | 1 | 9 | 1 | 0 | 0 |
| hud_playermapitem.cpp | 4 | 10 | 0 | 0 | 0 |
| hud_teamnames.cpp | 0 | 8 | 0 | 0 | 0 |
| unplaced, placed in the list | - | - | - | 15 | - |
| list b | 23 | 155 (20 `weak`) | 6 | 61 | 44 |

231 uncertain rows, and 15 sampled deviating rows of 135; 8 of the sampled rows are uncertain rows as
well, so 238 rows were looked at one by one. The other 51 committed pairs of the ten files were
cross-checked.

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g18/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- for each pair, every paired caller's two call lists were aligned with the pair masked (and with the
  pairs found here applied), to see whether SOCOM 1's call falls on the same call place;
- vtables were read slot by slot with their RTTI names, paired by name and aligned through the map;
  constructors were compared by the vtables they store;
- static initialisers were compared by content and by their order, which follows the code order on
  both sides;
- bodies were compared instruction by instruction where the evidence above was thin.

Ghidra was not needed. Vtable slots in the block are SOCOM 2 offsets.

## What changed between SOCOM 1 and SOCOM 2

- **`CHUD::Tick` (0x4bb3e0) was split.** The tool left it `new` and SOCOM 1's `Tick` (0x3d8bb0)
  `removed`; it is the same function (the same caller place in `CCoreState::Tick`, the same
  sub-ticks). The killed-by text is out of line (0x4bc590), and the new multiplayer messages
  ("You are a spectator", "You are a ghost") are new helpers (0x4bc320, 0x4bc970, 0x4bcfb0).
- **Renamed classes.** CHUD's constructor stores `CRadioIcon_Dynamic`, `CRadioIcon_Static` and
  `CMPTeammateNames` where SOCOM 1 stores `CZDynamicRadioBitmap`, `CZStaticRadioBitmap` and
  `CTeamMateNames`. Their destructors (0x4c01a0, 0x4c0210, 0x4c0280) keep SOCOM 1's place in
  hud_main.cpp's destructor run; the radio icons' `HudTick`s became the virtual `Tick` (+0x38).
- **New HUD classes**: `CMPInfoBox`, `CWhosTalking`, `CategorySlot`, `SlotList`, `SelectedSlot` (their
  destructors are in hud_main.cpp's run, 0x4bf510..0x4c0010). `CLensFlareSaturate` is gone (its
  destructor 0x3dc5a0 is removed); the lens-flare file now has `CLensFlareManager` and
  `CLensFlareEntry`.
- **A new HUD block 0x4f50c0..0x4f7348** holds CHUD's ammo and fire-mode display
  (`SetupAmmoCount` moved there as 0x4f5740; 0x4f5e10 with "AMMO"/"MAGS"), `CMPInfoBox` and
  `CWhosTalking` members, the radio icon set-up 0x4f6620 and the `CRadioIcon_*` methods
  (0x4f6bf0..0x4f71d0). See the open questions.
- **Objective list.** `NextObjective`/`PreviousObjective` (0x4c7ee0, 0x4c7d00) inline
  `IsAnySelectable` and `ResolveIndex`; `GetObjective(int)` is gone (the index is set, then
  `GetCurrentObjective` is called). The member vectors use per-type `std::vector` code (0x4c83d0..
  0x4c85d0) where SOCOM 1 calls the shared `__vector_pod<unsigned>` functions.
- **Map.** `WorldToDraw` (0x4c9f80) is emitted at the head of hud_newhudmap.cpp (SOCOM 1: inside
  hud_linemap.cpp) and has `CalcDrawPos` inlined. `UpdateExplosives` (0x4ca1e0) has a claymore lookup
  (0x4ca000) and its bomb part (0x4ca160) out of line. `TickCompassMap` is inlined into
  `CZNewHudMap::HudTick`.
- **Line map.** `TickLine` (0x4cf100) has its polyline part out of line (0x4cfbd0). The point
  `LineTo` (0x4d08b0) is now called through a new wrapper taking a map location (0x4d0ae0), with a
  move-to twin (0x4d06e0); the tool paired the wrapper with `LineTo`.
- **Moved destructors.** `~CZPauseTest` (0x4c6720) and `~BitmapReticule` (0x4d9290) are no longer in
  hud_main.cpp's destructor run; SOCOM 2 emits them with their classes' code (pause menu, reticule).
  The block gives them those owners.
- **Static initialisers.** hud_main.cpp's is 0x5509c0 (its C2DBitmap global 0x5fd010 is used by
  `CHUD::Init`, `Tick`, `UpdateClockText`, `DoRangeText`), not the tool's 0x5505d0. The tool's
  hud_missioncams pair 0x552990 is also wrong (see the hints).

## The 0.70 line

The deviating pairs of the list, every one checked (call places, calls, vtable slots and stores,
bodies):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 31 | 27 | 4 (0x4c7ee0 at 0.182, 0x4c8020 at 0.163, 0x4cfbd0 at 0.124, 0x4d0ae0 at 0.104) |
| 0.30 to 0.50 | 52 | 52 | 0 |
| 0.50 to 0.70 | 34 | 34 | 0 |
| 0.70 and above, in the list | 2 | 2 | 0 |
| 0.70 and above, sampled | 7 | 7 | 0 |
| 0.70 and above and `exact`, outside the list (cross-check) | 51 (29 deviating, 22 exact) | 51 | 0 (0x245a80 is the right pair, with a wrong owner range; see the open questions) |

All pairs above 0.30 are right. The four wrong pairs below the line are the same mistake: SOCOM 2
put part of a function out of line or added a layer, and the tool paired the neighbour:

- 0x4c7ee0 is `NextObjective` (with `IsAnySelectable` inlined at its head), not `IsAnySelectable`;
- 0x4c8020 is `SetCurColor` (same body), not `ResolveIndex` (inlined);
- 0x4cfbd0 is `TickLine`'s polyline part; `TickLine` is 0x4cf100;
- 0x4d0ae0 is a wrapper around `LineTo`; `LineTo` is 0x4d08b0.

The tool's other errors:

- `unsure`: 6 rows, 2 wrong, both static initialisers (0x5505d0, 0x552990: CSTable-only twins, only
  the order tells them apart).
- `exact`: the one list row (0x4e3150 `CZPlayerMapItem::Clip`) is right by its vtable slot.
- `new` and `removed`: 27 missed pairs (23 new rows and 24 removed rows among them), plus 2 that
  contradict settled rows (see [Still unsure](#still-unsure)) and 2 whose partners are list a rows
  (see [Rows left](#rows-left)).

## Checked rows

Every uncertain row of the list has its verdict and reason in [Settled pairs](#settled-pairs), with
these exceptions:

- 0x4c0910 / 0x3dcff0 (`hudInit`) and 0x4d10f0 / 0x3eace0 (`hudAddPolyType`) contradict rows
  already in `settled-pairs.tsv`; see [Still unsure](#still-unsure).
- 0x3ed540 (`TimerProgressTick`), 0x3f63a0 (`CZActionBitmap::HudTick`) and 0x488140 (the SOCOM 1
  side of the wrong unsure pair 0x552990) pair with list a rows; see [Rows left](#rows-left).
- 0x4d1320 (new) is already in `settled-pairs.tsv` (`apache-proto-check-g12`, new, the same
  verdict), so the block leaves it out.

Confirmed pairs give the vtable slot, the vtables a constructor stores, "k of m SOCOM 1 call places
agree" (SOCOM 1's call sits at the same place among the paired calls of the paired SOCOM 2 caller;
"in the same changed stretch" when it falls inside a stretch the two callers do differently) and "n
paired calls common". "Missed pair" marks a new or removed row that pairs with another row. A wrong
pair is written as a `new` line for its SOCOM 2 side plus the line of the real pair, or a `removed`
line.

The sampled deviating rows (15), all confirmed: 0x4ba820, 0x4bb270, 0x4bd3d0, 0x4be340, 0x4be9d0,
0x4c04c0, 0x4c7820, 0x4c9e90, 0x4cb320, 0x4cc520, 0x4d9510, 0x4e0a70, 0x4e0e50, 0x4e11c0, 0x4e30b0.

The block also settles rows outside the list that settle rows of it:

- 0x5509c0 with SOCOM 1's 0x486de0 (`__sinit_hud_main.cpp`; the real partner of the unsure 0x5505d0's
  SOCOM 1 side);
- 0x4f5740 with SOCOM 1's 0x3d7170 (`SetupAmmoCount`, removed in the list; 0x4f5740 is in the new HUD
  block, a guess);
- `removed` lines for SOCOM 1's 0x3e0e00 and 0x3e0e90, the SOCOM 1 sides of the wrong pairs 0x4c7ee0
  and 0x4c8020.

The 4 new rows 0x4d1ae0..0x4d1b10 and SOCOM 1's two `compressed_pair::first` (0x3eb4a0, 0x3eb4b0)
are written new and removed: SOCOM 2's tree `destroy` calls four helpers per node where SOCOM 1 calls
two, and the byte-equal 0x4d1b10 has no call-place proof.

## Settled pairs

```
release	prototype	basis	checker	date	owner	flags
0x4b9f00	0x3d6e70	CHUD::UpdateClockText: CHUD::Tick calls it on both sides; same "%02d:%02d" text from CMission::GetGameTime and sprintf	apache-proto-check-g18	2026-12-14		
0x4ba080	0x3d6fe0	CHUD::DoRangeText: 1 in the same changed stretch (CHUD::Tick); 5 paired calls common	apache-proto-check-g18	2026-12-14		
0x4ba240	0x3d79c0	CHUD::UpdateZoomText: 2 in the same changed stretch (CHUD::ZoomIn, CHUD::ZoomOut); 3 paired calls common	apache-proto-check-g18	2026-12-14		
0x4ba370	0x3d7ad0	CHUD::Add2D: 20 of 39 SOCOM 1 call places agree; 14 in the same changed stretch (CHUD::Init); 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4ba530	0x3d7c30	CHUD::SwitchToCompassMap: 1 of 1 SOCOM 1 call places agree (CZNewHudMap::SwitchToCompassMap); 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4ba6a0	0x3d7d80	CHUD::SwitchToFullScreenMap: 2 of 2 SOCOM 1 call places agree (CHUD::On, CZNewHudMap::SwitchMapToFullScreen)	apache-proto-check-g18	2026-12-14		
0x4ba820	0x3d7f30	sampled; CHUD::ZoomIn: 6 of 6 SOCOM 1 call places agree (CHUD::On, CHUD::SwitchToCompassMap, CameraZoom::HandleZoomIn); 5 paired calls common	apache-proto-check-g18	2026-12-14		
0x4baa20	0x3d81a0	CHUD::ZoomOut: 4 of 8 SOCOM 1 call places agree; 3 in the same changed stretch (CHUD::Init, CHUD::On, CHUD::SwitchToCompassMap); 7 paired calls common	apache-proto-check-g18	2026-12-14		
0x4bac70	0x3d8550	CHUD::IsOn: 2 of 5 SOCOM 1 call places agree (CZActionBitmap::HudTick, DrawAutoReticle)	apache-proto-check-g18	2026-12-14		
0x4bac90	0x3d8560	CHUD::Off: 2 of 4 SOCOM 1 call places agree (CZHudMissionCams::PlayCamera, CZPauseTest::OpenPauseMenu)	apache-proto-check-g18	2026-12-14		
0x4baf10	0x3d87b0	CHUD::On: 2 of 5 SOCOM 1 call places agree; 1 in the same changed stretch (CHUD::ReInit_Init, CZHudMissionCams::CleanupCamera, CZPauseTest::TickOffState); 3 paired calls common	apache-proto-check-g18	2026-12-14		
0x4bb270	0x3d8a50	sampled; CHUD::Flash: 7 of 9 SOCOM 1 call places agree; 1 in the same changed stretch (CAppCamera::UpdateDeathCamState, CMission::FadeToEndMissionTick); 6 paired calls common	apache-proto-check-g18	2026-12-14		
0x4bb3e0	0x3d8bb0	CHUD::Tick: missed pair; CCoreState::Tick calls it at SOCOM 1's place; calls the same sub-ticks (UpdateClockText, DoRangeText, SetGBarVal, SetOpacity, the map, reticule, action-bitmap and mission-camera HudTicks); SOCOM 2 puts the killed-by text and the new spectator and ghost messages out of line (0x4bc320, 0x4bc590, 0x4bc970, 0x4bcfb0)	apache-proto-check-g18	2026-12-14		
0x4bc320	new	spectator message of CHUD::Tick ("You are a spectator.  Use the directional ..."), new in SOCOM 2; only caller 0x4bb3e0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_main.cpp	
0x4bc590	new	killed-by text of CHUD::Tick put out of line ("???", strcpy, strlen, toupper, AddLetterbox; SOCOM 1 has it inline in Tick); only caller 0x4bb3e0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_main.cpp	
0x4bc970	new	ghost and death messages of CHUD::Tick ("You are a ghost.  You will play the next ..."; On/Off, MapCompass::Off), new in SOCOM 2; only caller 0x4bb3e0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_main.cpp	
0x4bcfb0	new	ghost message for living teammates ("... living teammates."), calls 0x4f5d00; new in SOCOM 2; only caller 0x4bb3e0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_main.cpp	
0x4bd370	0x3d9df0	CHUD::PauseGame: 1 of 3 SOCOM 1 call places agree; 2 in the same changed stretch (CAppCamera::GetTetherCamPoints, CCoreState::Tick)	apache-proto-check-g18	2026-12-14		
0x4bd3d0	0x3d9e50	sampled; CHUD::Init: 1 of 1 SOCOM 1 call places agree (CCoreState::Init); 66 paired calls common	apache-proto-check-g18	2026-12-14		
0x4be340	0x3daed0	sampled; CHUD::ReInit_Init: 2 of 2 SOCOM 1 call places agree (CCoreState::OnPop, CMission::OnMissionStart); 9 paired calls common	apache-proto-check-g18	2026-12-14		
0x4be680	0x3db070	CHUD::ReInit_Uninit: 2 of 2 SOCOM 1 call places agree (CMission::OnMissionStart, CMission::ReOpen_Unload1); 14 paired calls common	apache-proto-check-g18	2026-12-14		
0x4be960	0x3db290	CHUD::DrawPhase: 2 of 2 SOCOM 1 call places agree (CCoreState::Tick)	apache-proto-check-g18	2026-12-14		
0x4be9d0	0x3db2d0	sampled; ~CHUD: 1 of 1 SOCOM 1 call places agree (CHUD::ReleaseHUD); 81 paired calls common	apache-proto-check-g18	2026-12-14		
0x4bf400	new	CHUD destructor helper (destroys C2D, C2DBitmapPoly and C2DString arrays, calls ~CategorySlot 0x4bf510); only caller ~CHUD 0x4be9d0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_main.cpp	
0x4bf510	new	~CategorySlot (vtable CategorySlot+8; no such class in SOCOM 1)	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_main.cpp	
0x4bf5b0	new	~SlotList (vtable SlotList+8; no such class in SOCOM 1)	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_main.cpp	
0x4bf610	new	~SelectedSlot (vtable SelectedSlot+8; no such class in SOCOM 1)	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_main.cpp	
0x4bf6f0	new	~CWhosTalking (vtable CWhosTalking+8; no such class in SOCOM 1)	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_main.cpp	
0x4bf810	0x3dbf20	CHUD::ReleaseHUD: 1 of 1 SOCOM 1 call places agree (CCoreState::auxUnload); 6 paired calls common	apache-proto-check-g18	2026-12-14		
0x4bfa00	0x3dc080	CHUD::GetHUDOwner: 23 of 50 SOCOM 1 call places agree; 4 in the same changed stretch (BitmapReticule::HudTick, BitmapReticule::UpdateAccuracy, BitmapReticule::UpdateColor)	apache-proto-check-g18	2026-12-14		
0x4bfa10	0x3dc090	CHUD constructor: stores the UIVarMixin, CPlainBmp, CPlainBmp@sec, CHudBrightText, CZActionBitmap vtable on both sides; 1 of 1 SOCOM 1 call places agree (CCoreState::Init); 42 paired calls common	apache-proto-check-g18	2026-12-14		
0x4bff20	new	per-type vector destructor (deletes the buffer, then itself when flagged); CFlashFXVector::Reset 0x4e84e0 calls it where SOCOM 1 calls the shared ~__vector_pod<unsigned> 0x14d9b0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_main.cpp	
0x4c0010	new	~CMPInfoBox (vtable CMPInfoBox+8; no such class in SOCOM 1); first new member of the destructor run after ~CLetterBox	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_main.cpp	
0x4c01a0	0x3dc750	~CRadioIcon_Dynamic = ~CZDynamicRadioBitmap: missed pair, renamed class; CHUD's constructor stores CRadioIcon_Dynamic where SOCOM 1 stores CZDynamicRadioBitmap; vtable +8 on both sides; same 112-byte body (C2D dtor, delete); same place in the destructor run; its Init 0x4f6bf0 loads the same textures	apache-proto-check-g18	2026-12-14		
0x4c0210	0x3dc7c0	~CRadioIcon_Static = ~CZStaticRadioBitmap: missed pair, renamed class; CHUD's constructor stores CRadioIcon_Static where SOCOM 1 stores CZStaticRadioBitmap; vtable +8; same 112-byte body; next in the destructor run	apache-proto-check-g18	2026-12-14		
0x4c0280	0x3dc830	~CMPTeammateNames = ~CTeamMateNames: missed pair, renamed class; CHUD's constructor stores CMPTeammateNames where SOCOM 1 stores CTeamMateNames; vtable +8; next in the destructor run (C2DString, C2D arrays, delete); its Tick 0x4e6890 makes CTeamMateNames::Tick's calls (GetHeadParams, WordIntersectionTest, GetTimeDead)	apache-proto-check-g18	2026-12-14		
0x4c04c0	0x3dcbf0	sampled; ~PoseBitmap: vtable PoseBitmap+0x8 on both sides; 3 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c0690	0x3dcdd0	~CWeaponSel: vtable CWeaponSel+0x8 on both sides; 14 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c0b50	new	sprintf helper of CWeaponSel::PlaceWeaponText 0x4d9570 (its only caller); last function before the letterbox code	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_main.cpp	
0x4c6720	0x3dc6b0	~CZPauseTest: vtable CZPauseTest+8 on both sides; SOCOM 2 emits it among the pause-menu code (after ClosePauseMenu 0x4c6520, before the constructor 0x4c6a70), not in hud_main.cpp's destructor run	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_pausemenu.cpp	
0x4c6a10	new	C2DString deleting destructor used by CZPauseTest's destructor 0x4c6720 and constructor 0x4c6a70, between the two	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_pausemenu.cpp	
0x4c6ce0	0x3dfb50	~CZObjectiveList: vtable CZObjectiveList+0x8 on both sides; 16 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c6ea0	0x3e10a0	CZObjectiveList::RefreshStatics: missed pair; RefreshList calls it on both sides; same texts ("TACTICAL MAP", "OBJECTIVES", "LEFT ANALOG STICK = MOVE MAP" for "left analog stick = MOVE MAP")	apache-proto-check-g18	2026-12-14		
0x4c7820	0x3dfce0	sampled; CZObjectiveList::IsPlayingAnimation: 2 of 2 SOCOM 1 call places agree (CZNewHudMap::Draw, CZNewHudMap::TickFullScreenMap); 1 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c7840	0x3dfd00	CZObjectiveList::MissionEndCleanup: 1 of 1 SOCOM 1 call places agree (CZNewHudMap::UninitMap)	apache-proto-check-g18	2026-12-14		
0x4c7960	0x3e0170	CZObjectiveList::GetCurrentObjectiveRetainer: 2 of 2 SOCOM 1 call places agree (CMission::TickObjectives, CZNewHudMap::SwitchToCompassMap)	apache-proto-check-g18	2026-12-14		
0x4c7970	0x3e0180	CZObjectiveList::GetCurrentObjective: 2 of 4 SOCOM 1 call places agree; 2 in the same changed stretch (CZLineMap::SetupPolygon, CZLineMap::TickAnchors, CZLineMap::TickLine)	apache-proto-check-g18	2026-12-14		
0x4c7a40	0x3e0270	CZObjectiveList::Draw: vtable CZObjectiveList+0xc on both sides; 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c7af0	0x3e0370	CZObjectiveList::SelectObjective: 1 of 1 SOCOM 1 call places agree (CZNewHudMap::TickFullScreenMap); 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c7c30	0x3e0400	CZObjectiveList::SelectPreviousObjective: missed pair; steps the index (+0x6fc, SOCOM 1 +0x6b4) down and wraps, GetCurrentObjective and CMission::TickObjectives after each step as in SOCOM 1; only caller PreviousObjective 0x4c7d00	apache-proto-check-g18	2026-12-14		
0x4c7d00	0x3e05c0	CZObjectiveList::PreviousObjective: missed pair; TickFullScreenMap calls it on the second pad test, where SOCOM 1 calls PreviousObjective; calls SelectPreviousObjective 0x4c7c30 and SetCurColor 0x4c8020	apache-proto-check-g18	2026-12-14		
0x4c7e40	0x3e0870	CZObjectiveList::SelectNextObjective: missed pair; steps the index up and wraps to 0; only caller NextObjective 0x4c7ee0	apache-proto-check-g18	2026-12-14		
0x4c7ee0	0x3e0a60	CZObjectiveList::NextObjective: TickFullScreenMap calls it on the first pad test, where SOCOM 1 calls NextObjective; the IsAnySelectable loop is inlined at its head; calls SelectNextObjective 0x4c7e40 and SetCurColor 0x4c8020; the tool's pair with IsAnySelectable is wrong	apache-proto-check-g18	2026-12-14		
0x4c8020	0x3e0d70	CZObjectiveList::SetCurColor: same body (bounds test, copies the three colour floats of item[arg] into the current item; +0x48/+0x4c/+0x50 for +0x54/+0x58/+0x5c), operations 0.92; callers NextObjective and PreviousObjective; the tool's pair with ResolveIndex is wrong	apache-proto-check-g18	2026-12-14		
0x4c80c0	0x3e0ec0	CZObjectiveList::FreeList: 2 of 2 SOCOM 1 call places agree (CZNewHudMap::SwitchToCompassMap, ~CZNewHudMap); 4 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c83d0	new	vector destructor called by ~CZNewHudMap where SOCOM 1 inlines num_words and delete	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_objectives.cpp	
0x4c8430	0x3dffa0	~__vector_imp<C2DBitmap*>: missed pair; FreeList destroys its swapped-out +36 vector with it (SOCOM 1: the +40 C2DBitmap* vector in MissionEndCleanup); same shape (two null tests, delete the buffer, delete self when flagged)	apache-proto-check-g18	2026-12-14		
0x4c84a0	new	swap of the C2DBitmap* vector (+36); FreeList calls it where SOCOM 1 calls the shared __vector_pod<unsigned>::swap	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_objectives.cpp	
0x4c84e0	new	clear of the C2DBitmap* vector; FreeList calls it where SOCOM 1 calls the shared __vector_pod<unsigned>::clear	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_objectives.cpp	
0x4c84f0	new	constructor of the C2DBitmap* vector temporary; FreeList calls it where SOCOM 1 calls the shared __vector_pod<unsigned> constructor	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_objectives.cpp	
0x4c8510	0x3e0010	~__vector_imp<C2DString*>: missed pair; the same for the +24 vector (SOCOM 1 +28, C2DString*)	apache-proto-check-g18	2026-12-14		
0x4c8580	new	swap of the C2DString* vector (+24), as 0x4c84a0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_objectives.cpp	
0x4c85c0	new	clear of the C2DString* vector, as 0x4c84e0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_objectives.cpp	
0x4c85d0	new	constructor of the C2DString* vector temporary, as 0x4c84f0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_objectives.cpp	
0x4c85f0	0x3e1aa0	CZObjectiveList::RefreshList: 1 of 1 SOCOM 1 call places agree (CZNewHudMap::SwitchMapToFullScreen); 8 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c88f0	0x3e1ff0	CZObjectiveList::Tick: vtable CZObjectiveList+0x38 on both sides (SOCOM 1 +0x28); 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c8a70	0x3e2180	CZObjectiveList::AddObjective: 1 in the same changed stretch (CZObjectiveList::RefreshList); 14 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c8e30	0x3e2450	CZObjectiveList constructor: stores the CZObjectiveList vtable on both sides; 1 in the same changed stretch (CZNewHudMap constructor); 15 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c8f30	0x3e2680	vector<bool>::test_bit: 4 of 14 SOCOM 1 call places agree; 8 in the same changed stretch (CZObjectiveList::NextObjective, CZObjectiveList::PreviousObjective, CZObjectiveList::RefreshList)	apache-proto-check-g18	2026-12-14		
0x4c8fa0	0x3e26f0	vector<bool>::insert: 1 of 1 SOCOM 1 call places agree (CZObjectiveList::AddObjective); 1 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c9010	0x3e2780	vector<bool>::insert: 1 of 1 SOCOM 1 call places agree (vector<bool>::insert); 12 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c9230	0x3e2f10	vector<bool>::max_size: missed pair; insert 0x4c9010 calls it at SOCOM 1's place	apache-proto-check-g18	2026-12-14		
0x4c9240	0x3e2990	vector<bool>::set: 2 of 2 SOCOM 1 call places agree (vector<bool>::insert)	apache-proto-check-g18	2026-12-14		
0x4c94e0	0x3e2c60	vector<bool>::copy_bits: 2 of 2 SOCOM 1 call places agree (vector<bool>::insert)	apache-proto-check-g18	2026-12-14		
0x4c95d0	0x3e2d80	vector<bool>::shift_out: 1 of 1 SOCOM 1 call places agree (vector<bool>::insert)	apache-proto-check-g18	2026-12-14		
0x4c9a60	new	array destructor (C2DString) used by __sinit_hud_objectives.cpp 0x550c10 (SOCOM 1's builds no arrays)	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_objectives.cpp	
0x4c9a80	new	array destructor (C2DBitmap) used by __sinit_hud_objectives.cpp 0x550c10	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_objectives.cpp	
0x4c9b90	0x3e3010	CZClaymoreMapItem::Tick: vtable CZClaymoreMapItem+0xc on both sides; 18 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c9e90	0x3e3310	sampled; CZClaymoreMapItem constructor: stores the CZMapItem, CZClaymoreMapItem vtable on both sides; 1 of 1 SOCOM 1 call places agree (CZNewHudMap::UpdateExplosives); 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4c9f80	0x3e89b0	CZNewHudMap::WorldToDraw: missed pair; transforms by the matrix at +144, then the draw-position fix SOCOM 1 calls CalcDrawPos for (inlined in SOCOM 2); called by the line-map code on both sides (SOCOM 1: TickRegions, TickLine, FindValid, Advance; SOCOM 2: FindValid through 0x4cfe70, the helpers 0x4d06e0 and 0x4d08b0, TickAnchors, SetupPolygon); SOCOM 2 emits it at the head of hud_newhudmap.cpp, SOCOM 1 inside hud_linemap.cpp	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_newhudmap.cpp	
0x4ca000	new	finds the CZClaymoreMapItem of a projectile in the map-item list (dynamic_cast to CZClaymoreMapItem); only caller UpdateExplosives 0x4ca1e0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_newhudmap.cpp	
0x4ca0b0	0x3e3410	CZNewHudMap::FindMPBombItem: missed pair; walks the map-item list with dynamic_cast to CZMPBombMapItem as SOCOM 1 does; caller 0x4ca160, the bomb part of UpdateExplosives	apache-proto-check-g18	2026-12-14		
0x4ca160	new	bomb part of UpdateExplosives put out of line (FindMPBombItem 0x4ca0b0, new, CZMPBombMapItem constructor, list insert); only caller 0x4ca1e0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_newhudmap.cpp	
0x4ca1e0	0x3e34d0	CZNewHudMap::UpdateExplosives: missed pair; CHUD::Tick calls it on both sides; GetEntityById, new, the CZClaymoreMapItem constructor 0x4c9e90, list insert	apache-proto-check-g18	2026-12-14		
0x4ca300	0x3e36e0	CZNewHudMap::TickFullScreenAnims: 1 of 1 SOCOM 1 call places agree (CZNewHudMap::HudTick); 7 paired calls common	apache-proto-check-g18	2026-12-14		
0x4ca700	0x3e3b90	CZNewHudMap::Draw: vtable CZNewHudMap+0xc on both sides; 13 paired calls common	apache-proto-check-g18	2026-12-14		
0x4caa40	0x3e3f20	CZNewHudMap::HudTick: 1 of 1 SOCOM 1 call places agree (CHUD::Tick); 11 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cae00	0x3e4380	CZNewHudMap::TickFullScreenMap: 1 in the same changed stretch (CZNewHudMap::HudTick); 10 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cb120	0x3e4760	CZNewHudMap::HandleScrolling: 1 of 1 SOCOM 1 call places agree (CZNewHudMap::TickFullScreenMap); 1 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cb320	0x3e4980	sampled; CZNewHudMap::SwitchToCompassMap: 1 of 3 SOCOM 1 call places agree; 2 in the same changed stretch (CZNewHudMap::ReInit, CZNewHudMap::TickFullScreenMap, CZPauseTest::OpenPauseMenu); 11 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cb5d0	0x3e4ba0	CZNewHudMap::SwitchMapToFullScreen: SOCOM 1's caller TickCompassMap is inlined in SOCOM 2's HudTick 0x4caa40, which calls it; 12 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cb8b0	0x3e4e90	CZNewHudMap::GetScrollPermissions: 1 of 1 SOCOM 1 call places agree (CZNewHudMap::TickFullScreenAnims); 1 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cbc40	0x3e5210	CZNewHudMap::CalcNewMatrix: 2 of 2 SOCOM 1 call places agree (CZNewHudMap::HudTick, CZNewHudMap::ZoomToCurrentObjective); 6 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cbdd0	0x3e53a0	CZNewHudMap::CalcDrawPos: 21 of 26 SOCOM 1 call places agree; 1 in the same changed stretch (CZClaymoreMapItem::Tick, CZMPBombMapItem::Tick, CZPlayerMapItem::SetViewCone)	apache-proto-check-g18	2026-12-14		
0x4cbdf0	0x3e53c0	CZNewHudMap::SetWorldWidth: 1 of 1 SOCOM 1 call places agree (CHUD::Init)	apache-proto-check-g18	2026-12-14		
0x4cbe10	0x3e53e0	CZNewHudMap::SetMapScreenPos: 1 of 1 SOCOM 1 call places agree (CHUD::Init)	apache-proto-check-g18	2026-12-14		
0x4cbe90	0x3e5460	CZNewHudMap::UninitMap: 1 in the same changed stretch (CHUD::ReleaseHUD); 4 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cbfe0	new	list remove (remove_if with binder2nd<equal_to>) put out of CZNewHudMap::HudTick 0x4caa40, its only caller; SOCOM 1 has it inline	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_newhudmap.cpp	
0x4cc080	0x3e55e0	CZNewHudMap::InitMap: 1 of 2 SOCOM 1 call places agree (CHUD::Init); 25 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cc520	0x3e5c40	sampled; CZNewHudMap::GetZoomOut: 1 of 1 SOCOM 1 call places agree (CZPlayerMapItem::SetViewCone)	apache-proto-check-g18	2026-12-14		
0x4cc540	0x3e5c60	CZNewHudMap::ZoomToCurrentObjective: 1 of 1 SOCOM 1 call places agree (CZNewHudMap::TickFullScreenMap); 7 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cc730	0x3e5e60	~CZNewHudMap: vtable CZNewHudMap+0x8 on both sides; 18 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cc950	0x3e6160	CZNewHudMap constructor: stores the CZNewHudMap vtable on both sides; 4 paired calls common	apache-proto-check-g18	2026-12-14		
0x4ccb20	0x3e6440	(anonymous)::SetupNorthIndicator: 1 of 1 SOCOM 1 call places agree (CZNewHudMap::SwitchMapToFullScreen); 7 paired calls common	apache-proto-check-g18	2026-12-14		
0x4ccd80	0x3e66b0	@unnamed@hud_newhudmap_cpp@::SetupLegend: 1 in the same changed stretch (CZNewHudMap::InitMap); 19 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cda80	0x3e73f0	COverlayLine constructor: stores the @unnamed@hud_newhudmap_cpp@::COverlayLine vtable on both sides; 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cdf10	0x3e78a0	CZLineMap::Draw: vtable CZLineMap+0x10 on both sides	apache-proto-check-g18	2026-12-14		
0x4ce160	0x3e7ab0	CZLineMap::Clip: vtable CZLineMap+0x18 on both sides; 3 paired calls common	apache-proto-check-g18	2026-12-14		
0x4ce630	0x3e7e40	CZLineMap::TickWayPoints: 2 of 2 SOCOM 1 call places agree (CZLineMap::Tick); 6 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cec20	0x3e8550	CZLineMap::TickRegions: 2 of 2 SOCOM 1 call places agree (CZLineMap::Tick); 4 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cf000	0x3e8a80	CZLineMap::TickLines: 2 of 2 SOCOM 1 call places agree (CZLineMap::Tick); 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cf100	0x3e8b60	CZLineMap::TickLine: TickLines 0x4cf000 calls it at SOCOM 1's place; find<int>, GetCurrentObjective, LineTo, C2DLine::SetColor as SOCOM 1; its polyline part is out of line in 0x4cfbd0	apache-proto-check-g18	2026-12-14		
0x4cf3e0	0x3e90c0	CZLineMap::TickAnchors: 1 of 1 SOCOM 1 call places agree (CZLineMap::Tick); 8 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cf880	0x3e9650	CZLineMap::Tick: vtable CZLineMap+0xc on both sides; 13 paired calls common	apache-proto-check-g18	2026-12-14		
0x4cfbd0	new	TickLine's polyline part put out of line (CAiLinePtItr vtable store, FindValid, C2DWidePolyline::SetSegments, C2DBitmapPoly::SetColor); only caller TickLine 0x4cf100; the tool's pair with TickLine is wrong	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_linemap.cpp	
0x4cfe70	new	WorldToDraw forwarder (loads +0x20, jumps to 0x4c9f80); caller FindValid 0x4cfd80	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_linemap.cpp	
0x4cfe80	new	16-byte copy constructor used by the polyline part 0x4cfbd0 (byte-equal to SOCOM 1's tree iterator 0x3e90b0, but not used at a map lookup)	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_linemap.cpp	
0x4cfe90	new	CPtItr constructor (stores the CPtItr vtable 0x556f20; SOCOM 1 has no CPtItr class); caller 0x4cfbd0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_linemap.cpp	
0x4cfeb0	0x3e9a10	CZLineMap::SetupPolygon: 1 of 1 SOCOM 1 call places agree (CZLineMap::TickLines); 14 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d06e0	new	move-to helper taking a map location (cell lookups, GetCellAction, GetDirVec, WorldToDraw 0x4c9f80); TickRegions and TickLine call it where SOCOM 1 calls GetCellCenter, WorldToDraw and the PNT3D assignment	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_linemap.cpp	
0x4d08b0	0x3ea660	CZLineMap::LineTo(const CPnt3D*): missed pair; same body (WorldToDraw, which holds SOCOM 1's inline Transform and CalcDrawPos, then C2DLine::Load and SetUV), operations 0.74 (0x4d0ae0: 0.19); SOCOM 2 calls it through the new wrapper 0x4d0ae0	apache-proto-check-g18	2026-12-14		
0x4d0ae0	new	LineTo wrapper taking a map location (cell lookups, GetCellAction, GetDirVec, then LineTo 0x4d08b0); TickRegions (4 times) and TickLine call it where SOCOM 1 calls GetCellCenter and LineTo; the tool's pair with LineTo is wrong	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_linemap.cpp	
0x4d0cb0	0x3ea8d0	~CZLineMap: vtable CZLineMap+0x8 on both sides; 6 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d0fe0	0x3eab90	CZLineMap constructor: stores the CZMapItem, CZLineMap vtable on both sides; 1 of 1 SOCOM 1 call places agree (CZNewHudMap::InitMap); 6 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d11c0	0x3eadb0	hudAddLineType: missed pair; hudInit 0x4c0910 calls it after "Lines" where SOCOM 1 calls hudAddLineType; same keys ("Type", "Color", "Opacity", "Width"), 196 bytes each, similarity 0.98; calls find_or_insert<int, LINE_DATA> 0x4d1540	apache-proto-check-g18	2026-12-14		
0x4d1290	0x3eae80	CAiLinePtItr::Advance: vtable @unnamed@hud_linemap_cpp@::CAiLinePtItr+0x8 on both sides	apache-proto-check-g18	2026-12-14		
0x4d1540	0x3eaf70	__tree<LINE_DATA map>::find_or_insert: 2 of 2 SOCOM 1 call places agree (hudAddLineType, hudAddPolyType); 1 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d1650	0x3eb070	__tree<LINE_DATA map>::find: 1 of 2 SOCOM 1 call places agree; 1 in the same changed stretch (CZLineMap::SetupPolygon, CZLineMap::TickLine)	apache-proto-check-g18	2026-12-14		
0x4d18b0	0x3eb2e0	__tree<LINE_DATA map>::destroy: 1 of 1 SOCOM 1 call places agree (~map); 3 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d1ae0	new	allocator deallocate (jumps to delete) of the LINE_DATA map; only caller the tree destroy 0x4d18b0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_linemap.cpp	
0x4d1af0	new	allocator helper returning this+4, of the LINE_DATA map; only caller the tree destroy 0x4d18b0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_linemap.cpp	
0x4d1b00	new	empty allocator destroy of the LINE_DATA map; only caller the tree destroy 0x4d18b0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_linemap.cpp	
0x4d1b10	new	accessor returning this, of the LINE_DATA map; only caller the tree destroy 0x4d18b0	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_linemap.cpp	
0x4d3fd0	0x3ed890	BitmapReticule::SetGBarVal: 3 of 5 SOCOM 1 call places agree (BitmapReticule::ChangeReticule, CHUD::Tick); 10 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d4380	0x3edd30	BitmapReticule::ChangeReticule: 2 of 5 SOCOM 1 call places agree; 3 in the same changed stretch (BitmapReticule::HudTick, BitmapReticule::Init); 25 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d56a0	0x3ee9d0	BitmapReticule::UpdateAccuracy: 2 of 2 SOCOM 1 call places agree (BitmapReticule::ChangeReticule, BitmapReticule::HudTick); 45 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d6000	0x3ef280	BitmapReticule::UpdateColor: missed pair; the reticule HudTick 0x4d6a00 calls it at SOCOM 1's place (its last call); GetReticuleSeal, GetCurItem, FindTarget and 8 C2DBitmapPoly::SetColor as SOCOM 1, with more target code inlined	apache-proto-check-g18	2026-12-14		
0x4d6a00	0x3ef6d0	BitmapReticule::HudTick: missed pair; CHUD::Tick calls it on both sides; ChangeReticule, UpdateAccuracy, ThreatDirTick, DrawAutoReticle and the CZWeapon timer calls as SOCOM 1	apache-proto-check-g18	2026-12-14		
0x4d7040	0x3efa70	BitmapReticule::ThreatDirTick: 1 of 1 SOCOM 1 call places agree (BitmapReticule::HudTick); 9 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d7740	0x3f0130	DrawAutoReticle: 1 of 1 SOCOM 1 call places agree (BitmapReticule::HudTick); 8 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d7a80	0x3f04c0	BitmapReticule::Init: CHUD::Init calls it on both sides; the same reticule texture list ("ret_sidearm_01.tif", "ret_rifle_01.tif", "ret_shotgun_01.tif", ... "nvg_part.tif"), SOCOM 2 adding rocket and scope variants	apache-proto-check-g18	2026-12-14		
0x4d8f60	0x3f12a0	BitmapReticule::UnInit: 1 of 1 SOCOM 1 call places agree (CHUD::ReInit_Uninit)	apache-proto-check-g18	2026-12-14		
0x4d8ff0	0x3f1330	BitmapReticule constructor: stores the BitmapReticule vtable on both sides; 1 of 1 SOCOM 1 call places agree (CHUD constructor); 30 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d9290	0x3dca10	~BitmapReticule: vtable BitmapReticule+8 on both sides; SOCOM 2 emits it after the constructor 0x4d8ff0 in the reticule code, not in hud_main.cpp's destructor run	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_bitmapreticule.cpp	
0x4d9510	0x3f1780	sampled; hudStartDefuseTimer: 1 of 1 SOCOM 1 call places agree (HUDStartDefuseTimerTick); 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d9560	new	CWeaponSel::Draw override (vtable CWeaponSel+0xc; jumps to C2D::Draw; SOCOM 1's slot is C2D::Draw itself); just before CWeaponSel::PlaceWeaponText	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_weaponsel.cpp	guess
0x4ddf90	0x3f6970	CZActionBitmap::UnInit: 2 of 2 SOCOM 1 call places agree (CHUD::ReInit_Uninit, ~CHUD)	apache-proto-check-g18	2026-12-14		
0x4de010	0x3f69f0	CZActionBitmap::Init: 1 of 1 SOCOM 1 call places agree (CHUD::Init); 67 paired calls common	apache-proto-check-g18	2026-12-14		
0x4df3e0	new	called only by CZActionBitmap::Init 0x4de010 and placed after it	apache-proto-check-g18	2026-12-14	src/Apps/FTS/hud/hud_actionbitmap.cpp	
0x4df4d0	0x3f7a30	CActionTxtrMachine::Render_ver_2: missed pair; the action-bitmap HudTick 0x4ddaa0 calls it at SOCOM 1's place, before TickTransparencyFade; calls SpecializeActionString 0x4e0590; placed after Init on both sides	apache-proto-check-g18	2026-12-14		
0x4dfa90	0x3f7ec0	CActionTxtrMachine::Open: the action-bitmap HudTick 0x4ddaa0 calls it at SOCOM 1's places; calls Add and UpdateDriverPickup as SOCOM 1; operations 0.72	apache-proto-check-g18	2026-12-14		
0x4e0300	0x3f8540	CActionTxtrMachine::TickTransparencyFade: missed pair; the action-bitmap HudTick 0x4ddaa0 calls it at SOCOM 1's place, after Render_ver_2; IsOn and GetTrans as SOCOM 1; placed after Open on both sides	apache-proto-check-g18	2026-12-14		
0x4e0590	0x3f87a0	CActionTxtrMachine::SpecializeActionString: missed pair; Render_ver_2 0x4df4d0 calls it at SOCOM 1's place; same texts ("UNUSED", "%s %s")	apache-proto-check-g18	2026-12-14		
0x4e0a70	0x3f8b40	sampled; CActionTxtrMachine::UpdateDriverPickup: 3 in the same changed stretch (CActionTxtrMachine::Open, CZActionBitmap::HudTick); 4 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e0d40	0x3f8df0	~CActionTxtrMachine: used by __sinit_hud_actionbitmap.cpp on both sides; 9 paired calls common; after Add on both sides	apache-proto-check-g18	2026-12-14		
0x4e0e50	0x3f8ef0	sampled; __arraydtor$2566: used by __sinit_hud_actionbitmap.cpp on both sides for the CActionTxtr array; calls ~CActionTxtr and __destroy_arr on both sides	apache-proto-check-g18	2026-12-14		
0x4e0ee0	0x3f8f80	CActionTxtr constructor: same body (C2DBitmap at +16, zero +0 and +4, strcpy to +144, zero byte at +0xd0/+0xd1); used by __sinit_hud_actionbitmap.cpp on both sides; after ~CActionTxtr on both sides	apache-proto-check-g18	2026-12-14		
0x4e0f30	0x3f8fd0	CTeamNames::Tick: vtable CTeamNames+0x38 on both sides (SOCOM 1 +0x28); 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e11c0	0x3f9520	sampled; CTeamNames::Clear: ReInit_Uninit calls it on both sides; the same three calls (two C2DString::SetString, list erase); after Tick on both sides	apache-proto-check-g18	2026-12-14		
0x4e1280	0x3f95e0	CTeamNames::Init: 1 of 2 SOCOM 1 call places agree (CHUD::Init); 28 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e18e0	0x3f9b00	CTeamNames::SetupTeamNameEntry: 4 of 4 SOCOM 1 call places agree (CTeamNames::Init); 5 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e1b30	0x3f9d70	CTeamNames::SetOpacity: 1 of 3 SOCOM 1 call places agree; 2 in the same changed stretch (CHUD::Tick); 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e1cd0	0x3f9f00	CTeamNames constructor: stores the CTeamNames vtable on both sides; 1 in the same changed stretch (CHUD constructor); 12 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e1db0	0x3fa090	CHudBrightText constructor: stores the CHudBrightText vtable on both sides; 1 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e2480	0x3fa6c0	CZPlayerMapItem::SetViewCone: 5 of 5 SOCOM 1 call places agree (CZPlayerMapItem::TickSealCone); 12 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e2950	0x3fabe0	CZPlayerMapItem::TickSealCone: 1 of 1 SOCOM 1 call places agree (CZPlayerMapItem::Tick); 9 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e2e10	0x3fb150	CZPlayerMapItem::GetBlipID: 1 of 1 SOCOM 1 call places agree (CZPlayerMapItem::TickSealCone); 1 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e3090	0x3fb400	CZPlayerMapItem::PostDraw: vtable CZPlayerMapItem+0x14 on both sides	apache-proto-check-g18	2026-12-14		
0x4e30b0	0x3fb420	sampled; CZPlayerMapItem::Draw: vtable CZPlayerMapItem+0x10 on both sides	apache-proto-check-g18	2026-12-14		
0x4e3150	0x3fb4c0	CZPlayerMapItem::Clip: vtable CZPlayerMapItem+0x18 on both sides	apache-proto-check-g18	2026-12-14		
0x4e3160	0x3fb4d0	CZPlayerMapItem::Tick: vtable CZPlayerMapItem+0xc on both sides; 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e3230	0x3fb5b0	CZPlayerMapItem constructor: stores the CZMapItem, CZPlayerMapItem vtable on both sides; 1 of 1 SOCOM 1 call places agree (CZNewHudMap::HudTick); 9 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e3360	0x3fb730	CZPlayerMapItem::UnInitStaticItems: 1 of 1 SOCOM 1 call places agree (~CZNewHudMap); 2 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e8cd0	0x4051a0	CZHudMissionCams::IsPlaying: 4 of 5 SOCOM 1 call places agree; 1 in the same changed stretch (CZObjectiveList::Draw, CZObjectiveList::IsPlayingAnimation, CZObjectiveList::SelectObjective)	apache-proto-check-g18	2026-12-14		
0x4e8ce0	0x4051b0	CZHudMissionCams::PlayCamera: 2 of 2 SOCOM 1 call places agree (CZHudMissionCams::PlayCamera, CZObjectiveList::SelectObjective); 12 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e9160	0x4055c0	CZHudMissionCams::Draw: vtable CZHudMissionCams+0xc on both sides	apache-proto-check-g18	2026-12-14		
0x4e9210	0x405680	CZHudMissionCams::CleanupCamera: 1 of 1 SOCOM 1 call places agree (CZHudMissionCams::HudTick); 12 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e94d0	0x405890	CZHudMissionCams::HudTick: 1 of 1 SOCOM 1 call places agree (CHUD::Tick); 6 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e96b0	0x405a70	CZHudMissionCams::UnInit: 1 in the same changed stretch (CHUD::ReInit_Uninit)	apache-proto-check-g18	2026-12-14		
0x4e9730	0x405af0	CZHudMissionCams::Init: 1 of 1 SOCOM 1 call places agree (CHUD::Init); 3 paired calls common	apache-proto-check-g18	2026-12-14		
0x4e98e0	0x405d00	CZHudMissionCams constructor: stores the CZHudMissionCams vtable on both sides; 1 in the same changed stretch (CHUD constructor); 5 paired calls common	apache-proto-check-g18	2026-12-14		
0x4f5740	0x3d7170	CHUD::SetupAmmoCount: moved into the new HUD block 0x4f50c0-0x4f7340; CHUD::Tick (at SOCOM 1's place) and ZoomOut call it as in SOCOM 1; texts "%d/%d" and "%d MAG%c" (SOCOM 1 "%d MAGS"), GetCurNumMags; it also loads the fire-mode graphic SOCOM 1 does in SetupFiremode	apache-proto-check-g18	2026-12-14		guess
0x4f6bf0	0x3f6050	CRadioIcon_Dynamic::Init = CZDynamicRadioBitmap::Init: same textures ("action_channel_busy.tif", "action_ok_talk2.tif"); SOCOM 2 calls it from the new 0x4f6620, which CHUD::Init calls, SOCOM 1 from CHUD::Init; it calls the static Init 0x4f71d0	apache-proto-check-g18	2026-12-14		
0x4f6ed0	0x3f5e60	CRadioIcon_Dynamic::Tick = CZDynamicRadioBitmap::HudTick: same texts ("none", "talk texture", "listen texture"), Load, TickFade and IsOn; the HudTick became the virtual Tick (vtable CRadioIcon_Dynamic+0x38)	apache-proto-check-g18	2026-12-14		
0x4f7060	0x3f6110	CRadioIcon_Static::Tick = CZStaticRadioBitmap::HudTick: missed pair; the virtual Tick (vtable CRadioIcon_Static+0x38) beside the dynamic one; Load, TickFade and IsOn as SOCOM 1	apache-proto-check-g18	2026-12-14		
0x4f71d0	0x3f62a0	CRadioIcon_Static::Init = CZStaticRadioBitmap::Init: same textures ("action_no_talk2.tif", "action_tune_team.tif", "action_tune_offense.tif", "action_tune_defense.tif", "action_dead_zone.tif"; SOCOM 2 adds "action_tune_spectators.tif"); SOCOM 2 calls it from the dynamic Init 0x4f6bf0	apache-proto-check-g18	2026-12-14		
0x5505d0	new	static initialiser of another file (nInit, wInit, CSTable and a zar::CZAR global used by LoadWorld 0x4afe40), not hud_main.cpp's (that is 0x5509c0); the tool's unsure pair is wrong	apache-proto-check-g18	2026-12-14		
0x5509c0	0x486de0	__sinit_hud_main.cpp: missed pair; the C2DBitmap global 0x5fd010 it constructs is used by CHUD::Init, Tick, UpdateClockText and DoRangeText	apache-proto-check-g18	2026-12-14		
0x550c10	0x486f80	__sinit_hud_objectives.cpp: the same globals (CSTable, C2DBitmapPoly, C2DBitmaps, C2DStrings), SOCOM 2 building two of them as arrays (0x4c9a60, 0x4c9a80); the same place in the initialiser order	apache-proto-check-g18	2026-12-14		
0x5512c0	0x4874c0	__sinit_hud_linemap.cpp: constructs and registers the LINE_DATA map (tree constructor 0x4d1820, map destructor 0x4d1840) as SOCOM 1	apache-proto-check-g18	2026-12-14		
0x551630	0x487990	__sinit_hud_bitmapreticule.cpp: the same six float constants (0x42ac, 0x427c, 0x41d8, 0x41c0, 0x4348, 0x4230)	apache-proto-check-g18	2026-12-14		
0x551770	0x487ae0	__sinit_hud_actionbitmap.cpp: the CActionTxtr array (constructor 0x4e0ee0, __arraydtor$2566 0x4e0e50) and CActionTxtrMachine as SOCOM 1	apache-proto-check-g18	2026-12-14		
0x552990	new	CSTable-only initialiser of a file after the score popup (whose initialiser is 0x551dd0); hud_missioncams.cpp's is 0x551d80 by code order; the tool's unsure pair is wrong	apache-proto-check-g18	2026-12-14		
removed	0x3d74a0	CHUD::SetupFiremode: no counterpart; the fire-mode graphic is now loaded by 0x4f5740 and 0x4f59f0 (through 0x4f5d00) in the new HUD block	apache-proto-check-g18	2026-12-14		
removed	0x3dc5a0	~CLensFlareSaturate: SOCOM 2 has no CLensFlareSaturate class (no RTTI name); its lens-flare file has CLensFlareManager and CLensFlareEntry	apache-proto-check-g18	2026-12-14		
removed	0x3dff50	vector<bool>::tear_down: SOCOM 2's MissionEndCleanup calls only ClearAndWipe and FreeList	apache-proto-check-g18	2026-12-14		
removed	0x3dff80	allocator<unsigned long> copy constructor: no SOCOM 2 caller in the objectives code	apache-proto-check-g18	2026-12-14		
removed	0x3e0080	CZObjectiveList::GetObjective(int): SOCOM 2 sets the index and calls GetCurrentObjective 0x4c7970 instead; no counterpart	apache-proto-check-g18	2026-12-14		
removed	0x3e0a50	vector<bool>::reference constructor: inlined in SOCOM 2	apache-proto-check-g18	2026-12-14		
removed	0x3e0e00	CZObjectiveList::IsAnySelectable: inlined in SOCOM 2 (the test_bit loop at the head of NextObjective 0x4c7ee0); no separate copy	apache-proto-check-g18	2026-12-14		
removed	0x3e0e90	CZObjectiveList::ResolveIndex: inlined in SOCOM 2 (the bounds test in NextObjective and PreviousObjective)	apache-proto-check-g18	2026-12-14		
removed	0x3e1090	vector<bool>::num_words: inlined in SOCOM 2 (FreeList, ~CZNewHudMap)	apache-proto-check-g18	2026-12-14		
removed	0x3e4690	CZNewHudMap::TickCompassMap: inlined in SOCOM 2's HudTick 0x4caa40 (its GetHUDOwner, ftsGetPlayer and SwitchMapToFullScreen calls stand there)	apache-proto-check-g18	2026-12-14		
removed	0x3e7320	__arraydtor$2550: SOCOM 2's __sinit_hud_newhudmap.cpp no longer builds the COverlayLine array (no COverlayLine constructor, destructor or __construct_array call)	apache-proto-check-g18	2026-12-14		
removed	0x3e9090	tree iterator constructor: SOCOM 2's TickLine and SetupPolygon call find<int> without it	apache-proto-check-g18	2026-12-14		
removed	0x3e90a0	tree tail: SOCOM 2's TickLine and SetupPolygon call find<int> without it	apache-proto-check-g18	2026-12-14		
removed	0x3e90b0	tree iterator copy constructor: SOCOM 2's TickLine and SetupPolygon call find<int> without it	apache-proto-check-g18	2026-12-14		
removed	0x3eb4a0	compressed_pair::first of the LINE_DATA tree: SOCOM 2's destroy calls four other helpers per node (0x4d1b10, 0x4d1b00, 0x4d1af0, 0x4d1ae0); 0x4d1b10 is byte-equal, with no proof of identity	apache-proto-check-g18	2026-12-14		
removed	0x3eb4b0	compressed_pair::first of the LINE_DATA tree's allocator: as 0x3eb4a0	apache-proto-check-g18	2026-12-14		
removed	0x3ed720	BitmapReticule::UpdateGBarColor: SOCOM 2's SetGBarVal 0x4d3fd0 makes no colour update at SOCOM 1's place; no counterpart	apache-proto-check-g18	2026-12-14		
removed	0x3fabc0	_TransformPointXYZ: SetViewCone 0x4e2480 no longer calls it	apache-proto-check-g18	2026-12-14		
```

## New and removed

The missed pairs (27):

| SOCOM 2 | SOCOM 1 | how it was found |
|---|---|---|
| 0x4bb3e0 (new) | 0x3d8bb0 `CHUD::Tick` (removed) | caller place in `CCoreState::Tick`, the same sub-ticks |
| 0x4c01a0, 0x4c0210, 0x4c0280 (new) | 0x3dc750, 0x3dc7c0, 0x3dc830 (removed) | renamed classes: the vtables CHUD's constructor stores, slot +8, the destructor run's order |
| 0x4c6ea0 (new) | 0x3e10a0 `RefreshStatics` (removed) | caller `RefreshList`, the same texts |
| 0x4c7c30, 0x4c7d00, 0x4c7e40 (new) | 0x3e0400, 0x3e05c0, 0x3e0870 `SelectPreviousObjective`, `PreviousObjective`, `SelectNextObjective` (removed) | the pad tests of `TickFullScreenMap`, index steps |
| 0x4c7ee0 (deviating) | 0x3e0a60 `NextObjective` (removed) | the first pad test of `TickFullScreenMap` |
| 0x4c8020 (deviating) | 0x3e0d70 `SetCurColor` (removed) | same body |
| 0x4c8430, 0x4c8510 (new) | 0x3dffa0, 0x3e0010 `~__vector_imp` (removed) | member offsets of the vectors they destroy |
| 0x4c9230 (new) | 0x3e2f10 `vector<bool>::max_size` (removed) | call place in `insert` |
| 0x4c9f80 (new) | 0x3e89b0 `WorldToDraw` (removed) | same job, the line-map callers |
| 0x4ca0b0, 0x4ca1e0 (new) | 0x3e3410 `FindMPBombItem`, 0x3e34d0 `UpdateExplosives` (removed) | `dynamic_cast` to `CZMPBombMapItem`; caller `CHUD::Tick` |
| 0x4cf100 (new) | 0x3e8b60 `TickLine` (the deviating 0x4cfbd0's side) | call place in `TickLines` |
| 0x4d08b0 (new) | 0x3ea660 `LineTo` (the deviating 0x4d0ae0's side) | same body, operations 0.74 |
| 0x4d11c0 (new) | 0x3eadb0 `hudAddLineType` (removed) | call place in `hudInit` after "Lines", same keys |
| 0x4d6000, 0x4d6a00 (new) | 0x3ef280 `UpdateColor`, 0x3ef6d0 `BitmapReticule::HudTick` (removed) | call places in `CHUD::Tick` and the reticule `HudTick` |
| 0x4df4d0, 0x4e0300, 0x4e0590 (new) | 0x3f7a30 `Render_ver_2`, 0x3f8540 `TickTransparencyFade`, 0x3f87a0 `SpecializeActionString` (removed) | call places in the action-bitmap `HudTick` and `Render_ver_2`, texts |
| 0x4f7060 (new) | 0x3f6110 `CZStaticRadioBitmap::HudTick` (removed) | the renamed class's virtual `Tick` |
| 0x4f5740 (not in a list) | 0x3d7170 `SetupAmmoCount` (removed) | call places in `Tick` and `ZoomOut`, the ammo texts; a guess, it also took over fire-mode work |
| 0x5509c0 (not in a list) | 0x486de0 `__sinit_hud_main.cpp` (the unsure 0x5505d0's side) | the global it builds is used by CHUD |

The other 35 new rows are new code: the new multiplayer messages, the destructors of the new
classes, the per-type vector members, the split-off parts (`TickLine`'s polyline, `UpdateExplosives`'
claymore and bomb parts, `HudTick`'s list remove), the line-map location wrappers and the tree
allocator helpers, each with a one-line reason in the block. The other 16 removed rows are inlined
(`IsAnySelectable`, `ResolveIndex`, `TickCompassMap`, `_TransformPointXYZ`, the `vector<bool>` and tree
helpers), lost their work (`GetObjective(int)`, `UpdateGBarColor`, `SetupFiremode`, the COverlayLine
array) or belong to a dropped class (`~CLensFlareSaturate`). The block also has `removed` lines for
SOCOM 1's `IsAnySelectable` and `ResolveIndex`, the SOCOM 1 sides of the wrong pairs 0x4c7ee0 and
0x4c8020.

## Still unsure

Two rows contradict `settled-pairs.tsv` (`apache-proto-check-g5`), so the block leaves them out. The
replacement lines, if the coordinator agrees:

```
0x4c0910	0x3dcff0	hudInit: missed pair; CMission::Init calls it at SOCOM 1's place (slot); the same nine strings in the same order ("hud.rdr", "data/common", "TacMap", "Polygons", "Lines", "EventPopups", "Common", "PopupDefinitions", "HelpWindowsEnabled") and the same calls (zrdr_read, zrdr_findtag, then the polygon parser after "Polygons" and the line parser after "Lines"); 10 paired calls common	apache-proto-check-g18	2026-12-14		
0x4d10f0	0x3eace0	hudAddPolyType: missed pair; hudInit 0x4c0910 calls it after "Polygons" where SOCOM 1 calls hudAddPolyType; 196 bytes each; the same keys ("Type", "Color", "Opacity", "Width") and calls (zrdr_findint, find_or_insert<int, LINE_DATA> 0x4d1540, zrdr_findPNT3D, zrdr_findreal twice); its twin hudAddLineType 0x4d11c0 follows "Lines"	apache-proto-check-g18	2026-12-14		
```

The settled rows read 0x4c0910 as a new hud.rdr reader called "right after hudInit". At SOCOM 1's
`hudInit` call place in `CMission::Init`, SOCOM 2 calls four new functions: 0x3e4790 (settled as a
def-vector wrapper), 0x3e79d0, 0x40f540 (reads "UiParams.rdr", "SoftKeyboards") and 0x4c0910. Only
0x4c0910 reads hud.rdr, with every string and call of SOCOM 1's `hudInit`: it is `hudInit`. With it,
0x4d10f0 is `hudAddPolyType`, not a new parser.

## Rows left

Three SOCOM 1 rows pair with rows of list a (`apache-proto-check-g17`), so they are left to that
list:

- 0x3ed540 `BitmapReticule::TimerProgressTick` (removed) = 0x4d3be0 (new): the reticule `HudTick`
  0x4d6a00 calls it where SOCOM 1's calls `TimerProgressTick`; operations 0.79.
- 0x3f63a0 `CZActionBitmap::HudTick` (removed) = 0x4ddaa0 (new): `CHUD::Tick` calls it; it calls
  `Open`, `UpdateDriverPickup`, `Render_ver_2` 0x4df4d0 and `TickTransparencyFade` 0x4e0300 at SOCOM
  1's places.
- 0x488140 `__sinit_hud_missioncams.cpp` (the SOCOM 1 side of the wrong unsure pair 0x552990) =
  0x551d80 by the initialiser order (see the hints); 0x551d80 is list a's unsure row with SOCOM 1's
  0x4880c0.

## Open questions for the user

The owner column of the block carries these proposals; please confirm or move them.

1. **The new HUD block 0x4f50c0..0x4f7348** (unplaced except the radio icons): CHUD's ammo and fire-mode
   display (0x4f5740 `SetupAmmoCount`, 0x4f59f0, 0x4f5c90, 0x4f5d00, 0x4f5e10 "AMMO"/"MAGS"),
   `CMPInfoBox` members (0x4f6230..0x4f6310), `CWhosTalking::Tick` 0x4f6810, the radio icon set-up
   0x4f6620 and the `CRadioIcon_*` methods 0x4f6bf0..0x4f71d0, with CHUD helpers called from its
   constructor, destructor, `ReInit_Init` and `ReInit_Uninit`. The map gives the radio icons
   hud_actionbitmap.cpp and `SetupAmmoCount` hud_main.cpp (SOCOM 1's places), but in SOCOM 2 they sit
   far from those files. One new file for the block? Which name?
2. **0x5505d0** (a static initialiser with a `zar::CZAR` global used by `LoadWorld` 0x4afe40): which
   file? It sits before hud_main.cpp's 0x5509c0 among state-file initialisers; owner left empty.
3. **0x4d9560** `CWeaponSel::Draw` (8 bytes, jumps to `C2D::Draw`): the list ends hud_bitmapreticule.cpp
   on it; proposed hud_weaponsel.cpp (a guess: it sits between `hudStartDefuseTimer` 0x4d9510, the
   reticule file's last function, and `CWeaponSel::PlaceWeaponText` 0x4d9570).
4. **0x245a80** `allocator<unsigned long>` constructor (exact with SOCOM 1's 0x3dff90): SOCOM 2 keeps
   one copy, in the zGraph code (callers `CGTree::Destroy` 0x245880, 0x2a2220, 0x32b4d0 and
   `FreeList`). The list's hud_objectives.cpp range 0x245a80..0x245a80 comes from SOCOM 1's place;
   should it follow 0x245880's file?
5. **0x4c9f80..0x4ca1e0** (`WorldToDraw`, the claymore lookup, `FindMPBombItem`, the bomb part,
   `UpdateExplosives`): the list's owner ranges stretch hud_claymoremapitem.cpp up to 0x4ca1e0; the
   block puts them in hud_newhudmap.cpp, as SOCOM 1's owners of `FindMPBombItem` and `UpdateExplosives`
   (the first functions after the claymore code on both sides).

## Hints for other checkers

- **List a (`apache-proto-check-g17`).**
  - The three rows left above: 0x4d3be0 = SOCOM 1's 0x3ed540, 0x4ddaa0 = SOCOM 1's 0x3f63a0,
    0x551d80 = SOCOM 1's 0x488140.
  - `CMPTeammateNames` is SOCOM 1's `CTeamMateNames` renamed: 0x4e6890 (new, reached only through a
    data word) = `CTeamMateNames::Tick` 0x3fd410 (removed), with the same calls (`GetHeadParams`,
    `WordIntersectionTest`, `GetTimeDead`).
  - Static initialisers follow the code order. SOCOM 2's code runs teammatenames (to 0x4e7150),
    ingame_weaponsel (from 0x4e7360), fader (from 0x4e8460), missioncams (0x4e8cd0..0x4e98e0),
    scorepopup (from 0x4e9960); after st_mpexit's 0x551b70 the initialisers are 0x551c70, 0x551ce0,
    0x551d30, 0x551d80 and 0x551dd0 (2480 bytes; SOCOM 1's scorepopup 0x488180 has 2400). The tool's
    unsure pairs 0x551ce0 teammatenames, 0x551d30 zsav_manager, 0x551d80 ingame_weaponsel and 0x552840
    fader look shifted by one or more; by the order, missioncams' is 0x551d80, so this list settles
    0x552990 as new. Worth checking by content.
  - SOCOM 1 puts letterbox, lensflare and pausemenu right after hud_main's initialiser. In SOCOM 2
    hud_main's is 0x5509c0 and the next three are 0x550a60, 0x550ab0 and 0x550b40, while the tool
    pairs letterbox and lensflare with 0x550690 and 0x5507a0, which sit before st_exit's and st_menu's.
    Worth checking by content.
  - `~CZPauseTest` 0x4c6720 and the C2DString deleting destructor 0x4c6a10 sit in the pause-menu code;
    the block gives them hud_pausemenu.cpp.
- **`Apps/FTS/state` and the files before hud_main.cpp.** 0x5505d0, 0x550690 and 0x5507a0 are
  initialisers of files before hud_main.cpp; 0x5505d0 builds a `zar::CZAR` global used by `LoadWorld`
  0x4afe40.
- **zGraph.** 0x245a80 (`allocator<unsigned long>` constructor) is SOCOM 2's single copy, placed in
  the zGraph code; see open question 4.
- **zAI.** Where SOCOM 1's line map calls `CAiMap::GetCellCenter`, SOCOM 2's calls the new helpers
  0x4d06e0 and 0x4d0ae0, which do cell lookups, `GetCellAction` and `GetDirVec`.
- Byte-equal tiny helpers are common here (8-byte accessors, 16-byte copy constructors, the tree
  allocator helpers): an `exact` or high pair among them says nothing; use the callers.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 23 (1 in the list, 22 cross-checked) | 23 | 0 (0x245a80 right, owner range wrong) |
| deviating | 155 (119 in the list, 7 sampled above the line, 29 cross-checked) | 151 | 4 (0x4c7ee0, 0x4c8020, 0x4cfbd0, 0x4d0ae0) |
| unsure | 6 | 4 (0x4cf3e0, 0x4d7040, 0x4dfa90, 0x4f6bf0) | 2 (0x5505d0, 0x552990) |
| new | 61 (46, plus 15 unplaced rows the list placed here) | 36 (with 0x4d1320, already settled) | 23 missed pairs, 2 contradicting settled rows |
| removed | 44 | 16 | 24 missed pairs, 2 contradicting settled rows, 2 paired with list a rows |

- Sample: 15 sampled rows, all confirmed.
- Cross-check: the 51 committed pairs of the ten files outside the list agree by vtable slot, call
  place or caller (`PostDITick` 0x4bb240 by its only caller `CCoreState::Tick`, beside `PreDITick`).
- What the tool missed most: functions SOCOM 2 split, wrapped or renamed. 23 of the 61 `new` rows
  had a partner among the `removed` rows or the sides of wrong pairs, and each of the four wrong pairs
  below 0.30 had its real partners among the `new` and `removed` rows next to it.
