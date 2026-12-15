# Stage 2: the module Apps/FTS/hud, list a (2026-12-14)

List `Apps/FTS/hud`, list a, made with
`python tools/release/compare.py --lane apache-proto --lists Apps/FTS/hud` (sheet with
`--sheet Apps/FTS/hud --list a`) at HEAD e78eaa5d. The pairing is the lane's map
(`compare.py --lane apache-proto`, see `comparison-start.md`). Checked by `apache-proto-check-g17`,
who did not write the tool. List a holds the owner files `hud_scorepopup.cpp`, `hud_weaponsel.cpp`,
`hud_ingame_weaponsel.cpp`, `hud_mapcompass.cpp`, `hud_lensflare.cpp`, `hud_pausemenu.cpp`,
`hud_fader.cpp`, `hud_teammatenames.cpp`, `hud_posebitmap.cpp`, `hud_letterbox.cpp` and
`hud_bombmapitem.cpp`; list b is left to another checker. Rows as the map has them for list a's
owner files:

| list | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| hud a | 11 | 77 (56 in the uncertain list, 5 of them weak) | 11 | 82 | 63 | 212 uncertain, 15 sampled of 72 |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g17/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words); call lists were compared through the map;
- **member offsets:** every call `CHUD::Init`, `CHUD::Tick`, `ReInit_Init`, `ReInit_Uninit`,
  `PreDITick` and the `CHUD` constructor make was traced for its `this` (`a0` = CHUD + offset). The
  members moved (`CWeaponSel` +5776 to +6592, `CInGameWeaponSel` +9120 to +9856, `MapCompass` +14048
  to +20176, `CZPauseTest` +82272 to +97408, the lens flare +84368 to +104924, the teammate names
  +79824 to +92480, `CZActionBitmap` +79648 to +92304), so a call on the same member at the same
  place names the function;
- vtables were read slot by slot with their RTTI names. SOCOM 2's `C2D` base has four more slots
  (+0x20..+0x2c), so SOCOM 1's `Tick` slot +0x28 is SOCOM 2's +0x38 in every hud class;
- **static-initialiser data blocks:** each initialiser's objects open its file's block in the
  `.bss` run 0x5fc000-0x607000, and the code that uses a block names the file. The blocks follow
  the code order (0x4b21c0, 0x4b4a10, 0x4b80e0, 0x4b9f00, 0x4c2e90, 0x4c42f0, 0x4c6ea0, 0x4ca300,
  0x4ce160, 0x4d1b20, 0x4d4380, 0x4d9570, 0x4ddaa0, 0x4e11c0, 0x4e2450, 0x4ea370, 0x4ed480,
  0x4ee9b0 for successive blocks), which settles the initialisers whose bodies are all the same
  `CSTable` code;
- the registration order of destructors in `__sinit_hud_scorepopup.cpp`, and the member-pointer
  table of the score getters.

Ghidra was not needed. Every committed pair of list a's owner files (99) was cross-checked, not only
the sample.

## What changed between SOCOM 1 and SOCOM 2

- **Weapon select.** `CWeaponSel` keeps its tick, but every step was re-cut: the scroll, open and
  arrow functions are new copies at new addresses (13 missed pairs), plus new steps 0x4da140,
  0x4da320, 0x4da640, 0x4db240. `CInGameWeaponSel` still exists (RTTI, vtable 0x556b10, constructor
  0x4e82c0, `Init` 0x4e78d0, `UnInit` 0x4e7760), but nothing ticks it: its 23 tick-side functions are
  gone and `CHUD::Tick` calls the new `SlotList` member (+14320, RTTI `SlotList` and `CWeaponSlot`,
  constructor 0x4fd0a0, `Init` 0x4fcfc0, tick 0x4fcb90, `UnInit` 0x4fceb0) at its place.
- **Lens flare.** The single `CLensFlareSaturate` bitmap became a manager (`CLensFlareManager`,
  the CHUD member; `Init` 0x4c1290, `PreDITick` 0x4c1060, release, re-init, un-init) holding a list
  of `CLensFlareEntry` bitmaps (constructor 0x4c2a30, `LoadRdr` 0x4c1eb0, `Tick` 0x4c1810) built one
  per "LightSourceDefinition" of `lensflare.rdr`.
- **Pause menu.** `CZPauseTest::Init` (40 bytes in SOCOM 1) grew to 5484 bytes and now builds the menu
  that `ReInit` built; `ReInit` (guess 0x4c4080) only sets the confirmation texts.
- **Teammate names.** `CTeamMateNames` was renamed `CMPTeammateNames` (vtable 0x557190); same member,
  same calls, a new `On/Off` slot 0x4e6820 and a separate re-init 0x4e7060.
- **Score popup.** `hudTickScorePopup` was split: the tick 0x4eb680 (input, game-name texts) and the
  set-up 0x4ebf40 (background box, spectators 0x4ea6b0, `SetupTeam` twice). The `CTeamDisplay`
  helpers kept their roles.
- **Small removals by inlining:** `CFader::SetBrightness`, `CWeaponSel::Increment`, the
  `compressed_pair` helpers of the `nav_package` vector; `MapCompass::Draw` is no longer called.
- **Static initialisers.** In the hud range the tool paired the identical `CSTable` initialisers by
  table position; SOCOM 2 interleaves state files there, so three of its position pairs are wrong
  (see below). `hud_fader.cpp` has no initialiser in SOCOM 2 (no data block between those of
  `hud_ingame_weaponsel.cpp` and `hud_scorepopup.cpp`, whose code encloses fader's).

## The 0.70 line

The deviating pairs of list a's owner files, every one checked (member offsets at CHUD call places,
vtable slots, callers, data blocks):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 19 | 19 | 0 |
| 0.30 to 0.50 | 19 | 19 | 0 |
| 0.50 to 0.70 | 18 | 17 | 1 (0x2405c0 at 0.667, paired with `CZPauseTest::Init`) |
| 0.70 and above, sampled | 5 | 4 | 1 (0x5507a0 at 0.909, `__sinit_hud_lensflare.cpp`) |
| 0.70 and above, all (cross-check) | 21 | 18 | 3 (0x550690, 0x5507a0, 0x550a60 at 0.909: static initialisers paired by table position) |

All but one of the 56 pairs below the line are right. Low similarity measured the compiler change
and reworked bodies, not identity: the lowest right pairs are `CLensFlareSaturate::PreDITick` at
0.058 (same call place on the same member, body without `RegIntersectDelayed`), `CZPauseTest::Clear`
at 0.129 and the `CZPauseTest` constructor at 0.139. The one wrong pair below the line, 0x2405c0, is
called on a global object, not on the `CZPauseTest` member.

## Checked rows

Every uncertain row of the list has its verdict and reason in [Settled pairs](#settled-pairs),
except 0x4ddaa0 (see [Still unsure](#still-unsure)). Confirmed pairs give the member offset at the
CHUD call place, the vtable slot, the callers, or the data block.

"Missed pair" marks a new row that pairs with another SOCOM 1 function. A wrong pair is written as a
`new` line for its SOCOM 2 side plus a `removed` line, or the line of the real pair, for its SOCOM 1
side. `guess` in the flags column marks the four pairs that rest on role and place in a reworked
class rather than on a call place or slot of their own: 0x4c1810, 0x4c2a30, 0x4c4080, 0x4dc5d0.

The sampled deviating rows (15): 14 confirmed (0x4c3130, 0x4c6520, 0x4cdbb0, 0x4d2760, 0x4d2810,
0x4e21b0, 0x4e7360, 0x4e7680, 0x4e7760, 0x4e8460, 0x4ea8e0, 0x4eb3b0, 0x4eb5b0, 0x5516e0) and one
wrong (0x5507a0).

The block also settles rows outside the list that settle rows of this list:

- the cross-check's static initialisers 0x550690 and 0x550a60;
- the SOCOM 1 sides of the wrong pairs: 0x3df270, 0x4030e0, 0x3ed430, 0x488100, 0x486ec0, 0x486f00,
  0x486f40;
- the owner-less 0x4e6820 and 0x4e6890 (the teammate-names class, beside `WordIntersectionTest`).

The cross-check (99 committed pairs) found 92 right and 7 wrong: the four deviating pairs above and
the unsure 0x234890, 0x4dce20 and 0x552840. The 11 exact pairs are all right; the tiny ones were
checked by place, not bytes (`AddLetterbox`/`RemoveLetterbox` by their callers, `MapCompass::SetScale`
at its `CHUD::Init` call place after `SetTrans`, `CFader::SetMinBrightness` and `CFlashFX::Flash` in
`CHUD::Flash`, `FadeIn` in `CHUD::Init`, the `Draw` and `Reset` slots); no member shift was found.

## Settled pairs

```
release	prototype	basis	checker	date	owner	flags
0x234890	new	not the nav_package vector clear: game code (callers 0x23e7e0, 0x23e940; strcmp, "SealObject"); MapCompass::Tick calls it after the clear (see open questions)	apache-proto-check-g17	2026-12-14		
0x2405c0	new	not CZPauseTest::Init: ReInit_Init calls it on the global object 0x583f50 (CHUD::Init calls 0x240600 and 0x23fe40 on it), not on the CZPauseTest member; game code beside 0x240600 (see open questions)	apache-proto-check-g17	2026-12-14		
0x4c0c20	0x3dd2e0	CLetterBox::Tick: slot +0x38 of the CLetterBox vtable 0x556bf0 (SOCOM 1 +0x28; SOCOM 2's C2D base has 4 more slots)	apache-proto-check-g17	2026-12-14		
0x4c0e70	0x3dd500	CLetterBox ctor: stores the CLetterBox vtable 0x556bf0; the CHUD ctor builds the member (+103520, SOCOM 1 +83888) at the same place	apache-proto-check-g17	2026-12-14		
0x4c0fc0	new	~CLensFlareManager (RTTI CLensFlareManager, vtable 0x556c60 slot +8); first function of the lens flare code, not letterbox (see open questions)	apache-proto-check-g17	2026-12-14	src/Apps/FTS/hud/hud_lensflare.cpp	
0x4c1060	0x3ddc40	CLensFlareSaturate::PreDITick: CHUD::PreDITick calls it at the same place on the lens flare member (+104924, SOCOM 1 +84368); body reworked (no RegIntersectDelayed)	apache-proto-check-g17	2026-12-14		
0x4c11c0	new	lens flare manager release: called by CHUD::ReleaseHUD, erases the entry list	apache-proto-check-g17	2026-12-14		
0x4c1290	0x3ddc90	CLensFlareSaturate::Init: missed pair; CHUD::Init calls it on the lens flare member (+104924, SOCOM 1 +84368); both load "lensflare.rdr"	apache-proto-check-g17	2026-12-14		
0x4c12d0	new	lens flare re-init: called by CHUD::ReInit_Init on the lens flare member	apache-proto-check-g17	2026-12-14		
0x4c13c0	new	lens flare un-init: called by CHUD::ReInit_Uninit on the lens flare member	apache-proto-check-g17	2026-12-14		
0x4c1450	new	reads lensflare.rdr (zrdr_read, "LightSourceDefinition", zrdr_free); called only by Init 0x4c1290; one 0x4c1590 per definition	apache-proto-check-g17	2026-12-14		
0x4c1590	new	builds one CLensFlareEntry per light source definition (strdup "hud_lensflare.cpp", new, ctor 0x4c2a30, list insert)	apache-proto-check-g17	2026-12-14		
0x4c1810	0x3dd730	CLensFlareSaturate::Tick: missed pair; slot +0x38 of CLensFlareEntry (vtable 0x556c70), the per-flare C2DBitmap class that replaces CLensFlareSaturate (slot +0x28); Normalize, fabsf	apache-proto-check-g17	2026-12-14		guess
0x4c1eb0	0x3dddb0	CLensFlareSaturate::LoadRdr: reads the same tags in the same order (active, max_angle, node, opacity, light_glare, color, max_brightness, lens_flare); the file read moved to 0x4c1450; called by the entry ctor	apache-proto-check-g17	2026-12-14		
0x4c27d0	new	helper of the CLensFlareEntry ctor 0x4c2a30 (its only caller; SetColor)	apache-proto-check-g17	2026-12-14		
0x4c28e0	new	~CLensFlareEntry (vtable 0x556c70 slot +8)	apache-proto-check-g17	2026-12-14		
0x4c2a30	0x3de590	CLensFlareSaturate ctor: missed pair; stores the CLensFlareEntry vtable 0x556c70 as SOCOM 1 stores CLensFlareSaturate's 0x48bf00; C2DBitmap ctor and Load in both; now called per definition by 0x4c1590	apache-proto-check-g17	2026-12-14		guess
0x4c2b80	new	helper of the entry Tick 0x4c1810 (its only caller; SetPos)	apache-proto-check-g17	2026-12-14		
0x4c2cd0	new	lens element reader called by LoadRdr 0x4c1eb0 (texture, color, position_scale, size, opacity, scale)	apache-proto-check-g17	2026-12-14		
0x4c2e90	new	name helper of 0x4c1590 (sprintf; uses the lens flare statics 0x5fd250-0x5fd280)	apache-proto-check-g17	2026-12-14		
0x4c2fb0	new	name helper of 0x4c1590 (strlen, sprintf; same statics)	apache-proto-check-g17	2026-12-14		
0x4c3130	0x3de680	sampled; CZPauseTest::TickOffState: only caller HudTick; calls OpenPauseMenu and CHUD::On as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4c3490	0x3de8e0	CZPauseTest::On: slot +0x1c of the CZPauseTest vtable (0x556ce0 / 0x48bf60)	apache-proto-check-g17	2026-12-14		
0x4c34a0	0x3de8f0	CZPauseTest::Off: slot +0x18 of the CZPauseTest vtable	apache-proto-check-g17	2026-12-14		
0x4c34b0	0x3de900	CZPauseTest::Draw: slot +0xc of the CZPauseTest vtable	apache-proto-check-g17	2026-12-14		
0x4c3590	0x3de9b0	CZPauseTest::HudTick: CHUD::Tick calls it on the member at the same place; calls TickOffState, PostTick, HandleSelectionInput	apache-proto-check-g17	2026-12-14		
0x4c3f10	0x3dee20	CZPauseTest::Clear: callers ReInit_Uninit (same member, same place) and ~CZPauseTest	apache-proto-check-g17	2026-12-14		
0x4c4080	0x3deeb0	CZPauseTest::ReInit: called by Init 0x4c42f0 and by ReInit_Init on the member; sits after Clear as in SOCOM 1; body is new (confirmation texts)	apache-proto-check-g17	2026-12-14		guess
0x4c42f0	0x3df270	CZPauseTest::Init: CHUD::Init calls it on the CZPauseTest member (+97408, SOCOM 1 +82272) where SOCOM 1 calls Init; it calls 0x4c4080 as Init calls ReInit; now holds the menu set-up (sounds, textures) that was ReInit's	apache-proto-check-g17	2026-12-14		
0x4c5860	0x3df2a0	CZPauseTest::HandleSelectionInput: only caller HudTick; INVERT_PITCH_CONTROLLER, AUTO_AIM_CONTROLLER; calls ClosePauseMenu	apache-proto-check-g17	2026-12-14		
0x4c5ee0	0x3df610	CZPauseTest::OpenPauseMenu: only caller TickOffState; StopRumbler, PauseAllSounds, PostTick, SwitchToCompassMap, CHUD::Off, SetMenuState in order	apache-proto-check-g17	2026-12-14		
0x4c6520	0x3df820	sampled; CZPauseTest::ClosePauseMenu: ReInit_Uninit calls it on the member at the same place; ResumeAllSounds, 4 SetButtonState, SetMenuState	apache-proto-check-g17	2026-12-14		
0x4c6a70	0x3df9d0	CZPauseTest ctor: the CHUD ctor builds the member (+97408, SOCOM 1 +82272) at the same place	apache-proto-check-g17	2026-12-14		
0x4c6be0	new	helper of the CZPauseTest ctor (its only caller; C2DString ctor)	apache-proto-check-g17	2026-12-14		
0x4cdbb0	0x3e7520	sampled; CZMPBombMapItem::Tick: CZMPBombMapItem vtable slot; 15 of 15 calls in order	apache-proto-check-g17	2026-12-14		
0x4cde90	0x3e7800	CZMPBombMapItem ctor: the same three calls (C2DBitmapPoly, C2DTriFan ctors, SetColor); single caller in the hud map code (0x4ca160)	apache-proto-check-g17	2026-12-14		
0x4d1b20	0x3eb4c0	MapCompass::Tick: CHUD::Tick calls it on the compass member at the same place; 20 of 21 calls in order	apache-proto-check-g17	2026-12-14		
0x4d2700	0x3ebfc0	MapCompass::SetTrans: CHUD::Init calls it on the compass member after InitHUD_Compass, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4d2760	0x3ec020	sampled; MapCompass::SetPos: CHUD::Init calls it on the compass member at the same place; calls Load	apache-proto-check-g17	2026-12-14		
0x4d2810	0x3ec0b0	sampled; MapCompass::Off: callers ZoomIn and SwitchMapToFullScreen as in SOCOM 1 (plus CHUD::Off and two new callers)	apache-proto-check-g17	2026-12-14		
0x4d2850	0x3ec0f0	MapCompass::On: callers ZoomOut and SwitchToCompassMap as in SOCOM 1 (plus CHUD::On)	apache-proto-check-g17	2026-12-14		
0x4d2b30	0x3ec2e0	swap<nav_package>: ~MapCompass calls it at swap's place, after the vector_deleter ctor and clear; swap<Ui> inlined	apache-proto-check-g17	2026-12-14		
0x4d2b70	new	tail jump to clear 0x4d3af0; only caller ~MapCompass	apache-proto-check-g17	2026-12-14		
0x4d2b80	0x3ec3a0	__vector_deleter<nav_package> ctor: missed pair; the same five instructions; ~MapCompass calls it first, as SOCOM 1's does	apache-proto-check-g17	2026-12-14		
0x4d2ba0	0x3ec3c0	MapCompass ctor: the CHUD ctor builds the member (+20176, SOCOM 1 +14048) at the same place; calls the anchor ctor and reserve	apache-proto-check-g17	2026-12-14		
0x4d2c60	0x3ec590	CHudCompassAnchor ctor: only caller the MapCompass ctor (construct_array, twice)	apache-proto-check-g17	2026-12-14		
0x4d2ca0	0x3ec5e0	MapCompass::InitHUD_Compass: CHUD::Init calls it on the compass member; the same ret_*.tif names; 41 of 45 calls	apache-proto-check-g17	2026-12-14		
0x4d33b0	0x3ecc60	__vector_imp<nav_package>::insert: only caller MapCompass::Tick, as in SOCOM 1; "Memory allocation failure"	apache-proto-check-g17	2026-12-14		
0x4d3940	0x3ed240	__vector_imp<nav_package>::reserve: only caller the MapCompass ctor, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4d3af0	0x3ed430	__vector_deleter<nav_package>::clear: missed pair; sits between reserve and ~__vector_deleter as in SOCOM 1; MapCompass::Tick calls it at clear's place; same tail (size = 0), the empty element loop is gone	apache-proto-check-g17	2026-12-14		
0x4d3b00	0x3ed480	~__vector_deleter<nav_package>: only caller ~vector<nav_package> 0x4d2ad0, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4d3b70	new	BitmapReticule code: ReInit_Init calls it on the BitmapReticule member (+70192); see open questions	apache-proto-check-g17	2026-12-14	src/Apps/FTS/hud/hud_bitmapreticule.cpp	
0x4d3be0	new	BitmapReticule code: only caller 0x4d6a00 (BitmapReticule); SetPos, GetTrans	apache-proto-check-g17	2026-12-14	src/Apps/FTS/hud/hud_bitmapreticule.cpp	
0x4d3db0	new	BitmapReticule code: only caller 0x4d6a00; IsReloading, SetPos, GetTrans	apache-proto-check-g17	2026-12-14	src/Apps/FTS/hud/hud_bitmapreticule.cpp	
0x4d9570	0x3f17c0	CWeaponSel::PlaceWeaponText: callers are the AfterOpenSecond, AfterScrollUp, AfterScrollDown successors; 12 of 14 calls	apache-proto-check-g17	2026-12-14		
0x4d9890	0x3f1b20	CWeaponSel::PlaceHotSwapLabels: missed pair; called by the successors of AfterOpenSecond, AfterScrollUp, AfterScrollDown and HandleOpenState, as in SOCOM 1; GetHUDOwner and four UpdatePos	apache-proto-check-g17	2026-12-14		
0x4d9ae0	new	SetPos helper of SetItemPos 0x4d9c20 and OnOpen	apache-proto-check-g17	2026-12-14		
0x4d9c20	0x3f1d80	CWeaponSel::SetItemPos: missed pair; called by HudTick (twice) and both HandleScroll*State successors, as in SOCOM 1; runs of SetPos	apache-proto-check-g17	2026-12-14		
0x4d9e20	0x3f2630	CWeaponSel::HudTick: missed pair; CHUD::Tick calls it on the CWeaponSel member (+6592, SOCOM 1 +5776) at the same place; calls OnOpen, AfterOpenSecond, HandleOpenState, HandleScrollDownState, HandleScrollUpState, AfterClose in SOCOM 1's order	apache-proto-check-g17	2026-12-14		
0x4da140	new	new step of CWeaponSel::HudTick (its only caller; IsOn, GetTrans)	apache-proto-check-g17	2026-12-14		
0x4da320	new	new step of CWeaponSel::HudTick (its only caller; GetSelectedItemNum, GetIcon, Load, UpdatePos)	apache-proto-check-g17	2026-12-14		
0x4da640	new	new CWeaponSel method: CHUD::Tick and ReInit_Init call it on the CWeaponSel member; no calls	apache-proto-check-g17	2026-12-14		
0x4da6c0	0x3f2b90	CWeaponSel::AfterOpenSecond: missed pair; HudTick calls it after SetItemPos as in SOCOM 1; two Loads, PlaceHotSwapLabels, PlaceWeaponText: the same four calls	apache-proto-check-g17	2026-12-14		
0x4da800	0x3f2d20	CWeaponSel::AfterScrollUp: missed pair; only caller HandleScrollUpState 0x4db920; GetHUDOwner, three Loads, PlaceWeaponText, PlaceHotSwapLabels	apache-proto-check-g17	2026-12-14		
0x4da9d0	0x3f3010	CWeaponSel::AfterScrollDown: missed pair; only caller HandleScrollDownState 0x4db600; same calls as AfterScrollUp	apache-proto-check-g17	2026-12-14		
0x4daba0	0x3f3300	CWeaponSel::AfterClose: callers CHUD::Tick, HudTick and OnOpen, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4dacf0	0x3f3470	CWeaponSel::OnScrollUp: missed pair; HandleOpenState calls it first, as SOCOM 1 calls OnScrollUp; the same 9 calls	apache-proto-check-g17	2026-12-14		
0x4daf50	0x3f3740	CWeaponSel::OnScrollDown: missed pair; HandleOpenState calls it second; the same 9 calls	apache-proto-check-g17	2026-12-14		
0x4db1a0	0x3f3a10	CWeaponSel::AfterCloseFirst: CHUD::Tick calls it on the CWeaponSel member between OnClose and AfterClose, as in SOCOM 1; no calls on either side	apache-proto-check-g17	2026-12-14		
0x4db240	new	new step of CWeaponSel::HudTick at the closing place (its only caller; SetItemPos)	apache-proto-check-g17	2026-12-14		
0x4db4e0	0x3f3ad0	CWeaponSel::OnClose: CHUD::Tick calls it on the member before AfterCloseFirst; GetHUDOwner, SetCurReticule	apache-proto-check-g17	2026-12-14		
0x4db600	0x3f3c00	CWeaponSel::HandleScrollDownState: missed pair; HudTick calls it after HandleOpenState; calls AfterScrollDown and SetItemPos	apache-proto-check-g17	2026-12-14		
0x4db920	0x3f3f70	CWeaponSel::HandleScrollUpState: missed pair; HudTick calls it next; calls AfterScrollUp and SetItemPos	apache-proto-check-g17	2026-12-14		
0x4dbc50	0x3f42f0	CWeaponSel::PulseSelectionArrows: missed pair; HandleOpenState calls it last; the same 8 calls (GetColor, Sub, SetColor)	apache-proto-check-g17	2026-12-14		
0x4dbea0	0x3f4570	CWeaponSel::HandleOpenState: missed pair; HudTick calls it after AfterOpenSecond; OnScrollUp, OnScrollDown, PlaceHotSwapLabels, PlayErrorSound, GetButtonState, SetCurItemByIndex, PulseSelectionArrows in SOCOM 1's order (OnClose inlined)	apache-proto-check-g17	2026-12-14		
0x4dc5d0	0x3f2a00	CWeaponSel::AfterOpenFirst: called by HudTick at AfterOpenFirst's place (after OnOpen, before AfterOpenSecond); loads bitmaps; now calls SetItemPos itself and sits before OnOpen	apache-proto-check-g17	2026-12-14		guess
0x4dc7e0	0x3f4940	CWeaponSel::OnOpen: only caller HudTick; 23 of 25 calls	apache-proto-check-g17	2026-12-14		
0x4dcc80	0x3f4f10	CWeaponSel::UnInit: ReInit_Uninit calls it on the member (+6592, SOCOM 1 +5776) at the same place	apache-proto-check-g17	2026-12-14		
0x4dce20	0x3f4fb0	CWeaponSel::Init, not CInGameWeaponSel::Init: CHUD::Init calls it on the CWeaponSel member (+6592, SOCOM 1 +5776); sits between CWeaponSel::UnInit and its ctor as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4dd830	0x3f5aa0	CWeaponSel ctor: the CHUD ctor builds the member (+6592, SOCOM 1 +5776); stores the CWeaponSel vtable 0x556fd0	apache-proto-check-g17	2026-12-14		
0x4e1e00	0x3fa0e0	PoseBitmap::Tick: PoseBitmap vtable slot; the stance texts moved to 0x4e1f40	apache-proto-check-g17	2026-12-14		
0x4e1f40	new	PoseBitmap stance text helper (STAND, CROUCH, PRONE); called by Tick, Init and 0x4e20f0	apache-proto-check-g17	2026-12-14		
0x4e20f0	new	PoseBitmap re-init: ReInit_Init calls it on the PoseBitmap member where SOCOM 1 calls Init again	apache-proto-check-g17	2026-12-14		
0x4e21b0	0x3fa360	sampled; PoseBitmap::Init: CHUD::Init calls it on the PoseBitmap member; the same stance_*.tif names	apache-proto-check-g17	2026-12-14		
0x4e22d0	0x3fa4e0	PoseBitmap ctor: the CHUD ctor builds the member (+69872) at the same place	apache-proto-check-g17	2026-12-14		
0x4e6820	new	CMPTeammateNames slot +0x1c (C2D On/Off); new	apache-proto-check-g17	2026-12-14	src/Apps/FTS/hud/hud_teammatenames.cpp	
0x4e6890	0x3fd410	CTeamMateNames::Tick: missed pair; slot +0x38 of CMPTeammateNames (vtable 0x557190; SOCOM 1 CTeamMateNames +0x28), the renamed class; the same calls (GetNode, Rendered, GetTimeDead, GetHeadParams, sceVu0CopyMatrix, UpdatePos, WordIntersectionTest)	apache-proto-check-g17	2026-12-14	src/Apps/FTS/hud/hud_teammatenames.cpp	
0x4e6f50	0x3fda60	WordIntersectionTest: callers TickWayPoints and the teammate-names Tick 0x4e6890, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4e6ff0	0x3fdae0	CTeamMateNames::UnInit: ReInit_Uninit calls it on the teammate-names member (+92480, SOCOM 1 +79824) at the same place	apache-proto-check-g17	2026-12-14		
0x4e7060	new	teammate-names re-init: ReInit_Init calls it on the member where SOCOM 1 calls Init again (SetColor, SetPos)	apache-proto-check-g17	2026-12-14		
0x4e7150	0x3fdb60	CTeamMateNames::Init: missed pair; CHUD::Init calls it on the same member (+92480); SetFont then list insert as in SOCOM 1, plus the DISPLAY_MP_TEAM_NAMES texts	apache-proto-check-g17	2026-12-14		
0x4e7360	0x3feb50	sampled; CInGameWeaponSel::UpdateCharacter: only caller UnInit; the same 5 calls	apache-proto-check-g17	2026-12-14		
0x4e7450	0x3ffa40	CInGameWeaponSel::SwitchOffText: only caller UnInit (SOCOM 1: and the removed tick code)	apache-proto-check-g17	2026-12-14		
0x4e7530	0x401040	CInGameWeaponSel::AfterClose: only caller UnInit; the same 3 calls	apache-proto-check-g17	2026-12-14		
0x4e7680	0x402e80	sampled; CInGameWeaponSel::Clear: only caller UnInit, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4e7760	0x402f70	sampled; CInGameWeaponSel::UnInit: ReInit_Uninit calls it on the member (+9856, SOCOM 1 +9120); calls SwitchOffText, UpdateCharacter, AfterClose, Clear	apache-proto-check-g17	2026-12-14		
0x4e78d0	0x4030e0	CInGameWeaponSel::Init: missed pair; CHUD::Init calls it on the CInGameWeaponSel member (+9856, SOCOM 1 +9120); sits between its UnInit and ctor; the same texture names (weapon_selection.tif, hud_arrow_off.tif)	apache-proto-check-g17	2026-12-14		
0x4e82c0	0x403b30	CInGameWeaponSel ctor: the CHUD ctor builds the member (+9856, SOCOM 1 +9120); stores the CInGameWeaponSel vtable 0x556b10	apache-proto-check-g17	2026-12-14		
0x4e8460	0x4048e0	sampled; ~CFlashFX: slot +8 of the CFlashFX vtable	apache-proto-check-g17	2026-12-14		
0x4e84e0	0x404960	CFlashFXVector::Reset: callers FadeToEndMissionTick, EndMission, OnMissionComplete, ReInit_Uninit, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4e8580	new	per-type vector helper called only by CFlashFXVector::Reset, where SOCOM 1 calls the shared vector_pod<Ui> functions	apache-proto-check-g17	2026-12-14		
0x4e85c0	new	per-type vector helper called only by CFlashFXVector::Reset (as 0x4e8580)	apache-proto-check-g17	2026-12-14		
0x4e85d0	new	per-type vector helper called only by CFlashFXVector::Reset (as 0x4e8580)	apache-proto-check-g17	2026-12-14		
0x4e8710	0x404b20	CFlashFX::Tick: CFlashFX vtable slot; now calls CFader::Tick	apache-proto-check-g17	2026-12-14		
0x4e89c0	0x404f50	CFader::Tick: CFader vtable slot (0x5572a8)	apache-proto-check-g17	2026-12-14		
0x4e8c00	0x405090	CFader ctor: callers CHUD::Flash and the CHUD ctor (member +103824, SOCOM 1 +84192)	apache-proto-check-g17	2026-12-14		
0x4e99c0	0x41fa20	CTeamDisplay::SetupTeam: missed pair; called twice by 0x4ebf40 (split from hudTickScorePopup) as SOCOM 1 calls it twice; GetTeamMembers then AddRow, __ptmf_scall of the score getters	apache-proto-check-g17	2026-12-14		
0x4e9e20	0x41fdc0	CTeamDisplay::AddRow: missed pair; only caller SetupTeam 0x4e99c0; sprintf rows	apache-proto-check-g17	2026-12-14		
0x4ea370	0x420030	CScorePopup::Draw: CScorePopup vtable slot	apache-proto-check-g17	2026-12-14		
0x4ea600	0x4201f0	CHudPopups::Draw: CHudPopups vtable slot	apache-proto-check-g17	2026-12-14		
0x4ea6b0	new	spectator list set-up ("SPECTATORS"); only caller 0x4ebf40	apache-proto-check-g17	2026-12-14		
0x4ea8e0	0x420280	sampled; SetupBackgroundBox: called by 0x4ebf40, the set-up part of hudTickScorePopup; 23 of 23 calls	apache-proto-check-g17	2026-12-14		
0x4ead00	new	zrdr_findtag helper of hudReadHelpPopup; replaces _zrdr::Get/GetInt	apache-proto-check-g17	2026-12-14		
0x4eae40	0x4206b0	hudOpenHelpPopup: callers hudHelpPopupObjective, hudHelpPopupAnimCmd, hudHelpPopupActionIcon and hudTickScorePopup, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4eb3b0	0x420a80	sampled; hudTurnOffScorePopup: callers CHUD::Init and ReInit_Uninit at the same places	apache-proto-check-g17	2026-12-14		
0x4eb4a0	0x420b30	hudHelpPopupObjective: only caller SwitchToCompassMap; calls hudOpenHelpPopup	apache-proto-check-g17	2026-12-14		
0x4eb5b0	0x420c20	sampled; hudHelpPopupAnimCmd: only caller HUDTriggerPopupTick; calls hudOpenHelpPopup	apache-proto-check-g17	2026-12-14		
0x4eb680	0x420ce0	hudTickScorePopup: missed pair; CHUD::Tick calls it at the same place; its set-up part moved to 0x4ebf40	apache-proto-check-g17	2026-12-14		
0x4ebf40	new	score popup set-up split from hudTickScorePopup (its only caller): SetupBackgroundBox, 0x4ea6b0, SetupTeam twice, "GAME DETAILS"	apache-proto-check-g17	2026-12-14		
0x4ec300	0x421190	CZNetGame::GetE3ScoreTeam08: the second entry of the member-pointer table (0x5132a8 / 0x455498); getter of +0x11c (SOCOM 1 +0x100)	apache-proto-check-g17	2026-12-14		
0x4ec310	0x4211a0	CZNetGame::GetE3ScoreTeam00: the first entry of the member-pointer table (0x513298 / 0x455488); getter of +0x118 (SOCOM 1 +0xfc)	apache-proto-check-g17	2026-12-14		
0x4ec320	0x4211b0	hudResetHelpPopups: callers CHUD::Init and ReInit_Init at the same places	apache-proto-check-g17	2026-12-14		
0x4ec400	0x421290	hudHelpPopupActionIcon: only caller CZActionBitmap::Open; calls hudOpenHelpPopup	apache-proto-check-g17	2026-12-14		
0x4ec580	0x4213c0	hudReadHelpPopupSettings: the same 8 tag names in order (TopMargin ... ClosingSound)	apache-proto-check-g17	2026-12-14		
0x4ec7d0	0x421620	hudReadHelpPopup: the same tag names in the same order (Trigger, Type, ActionIcon1stTime, Icons, Mission, AnimCmd, Name, ObjUnderRet1stTime ... LineInterval); caller the hudInit successor 0x4c0910, which also calls hudReadHelpPopupSettings	apache-proto-check-g17	2026-12-14		
0x4ecdb0	new	small template helper called only by hudReadHelpPopup	apache-proto-check-g17	2026-12-14		
0x4ecde0	new	small template helper called only by hudReadHelpPopup	apache-proto-check-g17	2026-12-14		
0x4ece10	new	small template helper called only by hudReadHelpPopup	apache-proto-check-g17	2026-12-14		
0x4ece30	new	small template helper called only by hudReadHelpPopup	apache-proto-check-g17	2026-12-14		
0x4ece40	new	small template helper called only by hudReadHelpPopup	apache-proto-check-g17	2026-12-14		
0x4ece80	0x421fc0	vector::end: only caller hudReadHelpPopup, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4eceb0	new	small template helper called only by hudReadHelpPopup	apache-proto-check-g17	2026-12-14		
0x4ecee0	new	small template helper called only by hudReadHelpPopup	apache-proto-check-g17	2026-12-14		
0x4ecf80	0x422050	GetTeamMembers: missed pair; only caller SetupTeam 0x4e99c0; GetSeal, Advance	apache-proto-check-g17	2026-12-14		
0x4ed120	0x422190	vector destructor: registered by __sinit_hud_scorepopup.cpp at the same place (last of the five, by registration order)	apache-proto-check-g17	2026-12-14		
0x4ed190	0x422220	vector destructor: registered fourth of the five, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4ed200	0x4222b0	vector destructor: registered third of the five, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4ed270	0x422340	vector destructor: registered second of the five, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4ed2e0	0x4223d0	vector destructor: registered first of the five, as in SOCOM 1	apache-proto-check-g17	2026-12-14		
0x4ed350	0x422460	~CTeamDisplay: registered twice right after the CScoreBmp runs, as in SOCOM 1; destroys an array and two C2D members	apache-proto-check-g17	2026-12-14		
0x4ed3d0	new	destructor of a new C2DString array global, registered once by __sinit_hud_scorepopup.cpp	apache-proto-check-g17	2026-12-14		
0x550690	new	not __sinit_hud_letterbox.cpp: its data block (0x5fcd98) lies before CCinematicState's, far from the hud files; the hud_main block is 0x5509c0's	apache-proto-check-g17	2026-12-14		
0x5506e0	new	static initialiser of the CCinematicState file: its data (0x5fcdd0-0x5fce5c) is used by CCinematicState::Init, Tick, UnInit	apache-proto-check-g17	2026-12-14		
0x5507a0	new	sampled; not __sinit_hud_lensflare.cpp: its data block (0x5fce60-0x5fceb8) is used by state code at 0x4b4a10-0x4b4b40	apache-proto-check-g17	2026-12-14		
0x550a60	0x486ec0	__sinit_hud_letterbox.cpp (not pausemenu): its data block lies between hud_main's (0x5509c0) and the lens flare's, as letterbox code lies between theirs	apache-proto-check-g17	2026-12-14		
0x550ab0	0x486f00	__sinit_hud_lensflare.cpp: missed pair; its data block (0x5fd200-0x5fd288) holds the statics the lens flare code uses (0x4c2e90, 0x4c2fb0)	apache-proto-check-g17	2026-12-14		
0x550b40	0x486f40	__sinit_hud_pausemenu.cpp: missed pair; it initialises the statics 0x5fd2c0-0x5fd2f8 that CZPauseTest::Init 0x4c42f0 reads	apache-proto-check-g17	2026-12-14		
0x551270	0x487480	__sinit_hud_bombmapitem.cpp: its data block (0x600090) lies between those of newhudmap and linemap, as its code lies between theirs; same neighbours in SOCOM 1's table	apache-proto-check-g17	2026-12-14		
0x5516e0	0x487a60	sampled; __sinit_hud_weaponsel.cpp: its data block (0x6002a0) is used by PlaceWeaponText 0x4d9570	apache-proto-check-g17	2026-12-14		
0x551a80	0x487df0	__sinit_hud_posebitmap.cpp: its data block lies between teamnames' and playermapitem's, as its code lies between theirs	apache-proto-check-g17	2026-12-14		
0x551ce0	0x488030	__sinit_hud_teammatenames.cpp: the same table neighbours (st_mpexit before, zsav_manager after); the only CSTable-only initialiser between them	apache-proto-check-g17	2026-12-14		
0x551d80	0x4880c0	__sinit_hud_ingame_weaponsel.cpp: its data block (0x602100) directly precedes hud_scorepopup's, whose code follows; same neighbour (zsav_manager) before it in both tables	apache-proto-check-g17	2026-12-14		
0x551dd0	0x488180	__sinit_hud_scorepopup.cpp: registers ~CScoreBmp 0x4ed3f0 (13 times), ~CTeamDisplay and the five vector destructors; its data block (0x602130-0x606968) is the one the score popup code uses	apache-proto-check-g17	2026-12-14	src/Apps/FTS/hud/hud_scorepopup.cpp	
0x552780	new	static initialiser (iostream init objects) of the file whose code starts at 0x4ed480 (uses its data 0x606990), after hud_scorepopup	apache-proto-check-g17	2026-12-14		
0x5527e0	new	static initialiser (iostream init objects only) of a file after hud_scorepopup	apache-proto-check-g17	2026-12-14		
0x552840	new	not __sinit_hud_fader.cpp: its data block (0x606ab0) lies among those of files whose code starts at 0x4ed480, after hud_scorepopup; hud_fader has no block between ingame_weaponsel's and scorepopup's	apache-proto-check-g17	2026-12-14		
0x552890	new	static initialiser (CSTable only) of a file after hud_scorepopup	apache-proto-check-g17	2026-12-14		
0x5528e0	new	static initialiser of the file whose code is 0x4ee9b0-0x4f4700 (uses its data 0x606b10-0x606b50)	apache-proto-check-g17	2026-12-14		
removed	0x3ebf50	MapCompass::Draw: SOCOM 2's CCoreState::Tick no longer calls it; no vtable slot	apache-proto-check-g17	2026-12-14		
removed	0x3ed210	compressed_pair::first: inlined; SOCOM 2's insert and reserve call nothing but new, delete, fprintf, abort	apache-proto-check-g17	2026-12-14		
removed	0x3ed220	compressed_pair::swap: inlined, as 0x3ed210	apache-proto-check-g17	2026-12-14		
removed	0x3ed530	compressed_pair ctor: SOCOM 2's __sinit_hud_mapcompass.cpp (0x5515b0) calls none	apache-proto-check-g17	2026-12-14		
removed	0x3f25d0	CWeaponSel::Increment: inlined; no SOCOM 2 caller keeps a call at its places	apache-proto-check-g17	2026-12-14		
removed	0x3fec40	IsSelected of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x3fecf0	CanSelectWeapon of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x3ff1c0	GetPrevItem of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x3ff2d0	GetNextItem of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x3ff400	PlaceWeaponText of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x3ffb30	SetItemPos of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x400300	Increment of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x400360	HudTick of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x4006e0	AfterOpenFirst of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x400850	AfterOpenSecond of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x400a50	AfterScrollUp of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x400d40	AfterScrollDown of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x401190	RePackEquipment of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x401320	SelectEquipment of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x401410	SelectWeapon of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x401680	OnScrollUp of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x401910	OnScrollDown of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x401b90	AfterCloseFirst of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x401c50	HandleScrollDownState of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x401fc0	HandleScrollUpState of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x402340	PulseSelectionArrows of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x4025c0	HandleOpenState of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x402800	OnOpen of CInGameWeaponSel: reached only from HudTick__16CInGameWeaponSel; SOCOM 2's CHUD::Tick calls no tick on that member (+9856): its place holds the new SlotList member (+14320, 0x4fcb90)	apache-proto-check-g17	2026-12-14		
removed	0x404e70	CFader::SetBrightness: inlined; SOCOM 2's CFader::Tick and CFlashFX::Tick no longer call it	apache-proto-check-g17	2026-12-14		
removed	0x488100	__sinit_hud_fader.cpp: SOCOM 2 has none (see 0x552840)	apache-proto-check-g17	2026-12-14		
```

## New and removed

- **Really new (44, plus 5 SOCOM 2 sides of wrong pairs: 0x2405c0, 0x234890, 0x550690, 0x5507a0,
  0x552840).**
  - Lens flare: `~CLensFlareManager` 0x4c0fc0, the manager's release, re-init and un-init
    (0x4c11c0, 0x4c12d0, 0x4c13c0), the file reader 0x4c1450 and per-definition builder 0x4c1590,
    `~CLensFlareEntry` 0x4c28e0 and the entry helpers 0x4c27d0, 0x4c2b80, 0x4c2cd0, 0x4c2e90,
    0x4c2fb0.
  - Weapon select: 0x4d9ae0, 0x4da140, 0x4da320, 0x4da640, 0x4db240.
  - Pause menu: the constructor helper 0x4c6be0. Map compass: the tail jump 0x4d2b70, and three
    BitmapReticule functions 0x4d3b70, 0x4d3be0, 0x4d3db0. Pose bitmap: the stance-text helper
    0x4e1f40 and re-init 0x4e20f0. Teammate names: re-init 0x4e7060 (and the slot 0x4e6820).
  - Fader: the per-type vector helpers 0x4e8580, 0x4e85c0, 0x4e85d0 of `CFlashFXVector::Reset`.
  - Score popup: the set-up 0x4ebf40, spectators 0x4ea6b0, the `zrdr_findtag` helper 0x4ead00, seven
    template helpers of `hudReadHelpPopup` (0x4ecdb0..0x4ecee0) and a C2DString array destructor
    0x4ed3d0.
  - Static initialisers of other files: 0x5506e0 (`CCinematicState`), 0x552780, 0x5527e0, 0x552890,
    0x5528e0 (files after `hud_scorepopup.cpp`).
- **Really removed (29, plus 1 SOCOM 1 side of a wrong pair, 0x488100).**
  - 23 `CInGameWeaponSel` tick-side functions (`HudTick` and everything only it reaches).
  - Inlined: `CWeaponSel::Increment`, `CFader::SetBrightness`, `compressed_pair::first/swap` and the
    `compressed_pair` constructor of the `nav_package` vector.
  - `MapCompass::Draw` (no longer called).
  - `__sinit_hud_fader.cpp`.

## Still unsure

- **0x4ddaa0** is `CZActionBitmap::HudTick` (SOCOM 1 0x3f63a0): `CHUD::Tick` calls it on the
  `CZActionBitmap` member (+92304, SOCOM 1 +79648) at the place of SOCOM 1's call, and it uses the
  data block of `hud_actionbitmap.cpp` (0x600320). Its SOCOM 1 side is a row of list b, so it is left
  out of the block. Line for list b or the user:
  `0x4ddaa0	0x3f63a0	CZActionBitmap::HudTick: missed pair; CHUD::Tick calls it on the CZActionBitmap member (+92304, SOCOM 1 +79648) at the same place; uses hud_actionbitmap's data block	apache-proto-check-g17	2026-12-14	src/Apps/FTS/hud/hud_actionbitmap.cpp	`
- **The four guesses** (flag `guess`): the `CLensFlareEntry` `Tick` and constructor as the successors
  of `CLensFlareSaturate`'s (the class was split, so they could also count as new with the SOCOM 1
  functions removed); 0x4c4080 as `CZPauseTest::ReInit` (place and callers fit, body is new); 0x4dc5d0
  as `CWeaponSel::AfterOpenFirst` (it stands at its call place in the tick, but sits before `OnOpen`).
- **0x551ce0 and 0x551d80** (`__sinit_hud_teammatenames.cpp`, `__sinit_hud_ingame_weaponsel.cpp`)
  rest on table order and shape only: their blocks hold just a `CSTable` and no code uses them. The
  neighbours agree with SOCOM 1 (st_mpexit, zsav_manager, then the score popup block), but the table
  also holds a new `CSTable` initialiser 0x551c70 beside them.

## Open questions for the user

The owner column of the block carries these proposals; please confirm or move them.

- **0x4c0fc0** (`~CLensFlareManager`): the list gives it to `hud_letterbox.cpp` (range
  0x4c0bc0-0x4c0fc0); it is the first function of the lens flare code: proposed `hud_lensflare.cpp`
  (range 0x4c0fc0-0x4c2fb0; letterbox keeps 0x4c0bc0-0x4c0e70).
- **0x4d3b70-0x4d3db0** (0x4d3b70, 0x4d3be0, 0x4d3db0): the list gives them to `hud_mapcompass.cpp`;
  they are BitmapReticule code (`ReInit_Init` calls 0x4d3b70 on the BitmapReticule member, 0x4d6a00
  calls the other two) and stand just before `SetGBarVal` 0x4d3fd0: proposed `hud_bitmapreticule.cpp`.
- **0x551dd0** (`__sinit_hud_scorepopup.cpp`): the list gives it to `hud_ingame_weaponsel.cpp`:
  proposed `hud_scorepopup.cpp`. **0x4e6820, 0x4e6890** (no owner): proposed `hud_teammatenames.cpp`.
- **Left without an owner, file unknown:** 0x2405c0 (a method of the global object 0x583f50, beside
  0x23fe40 and 0x240600, which `CHUD::Init` calls on the same object right after the three
  `C2DMessage_Q` queues 0x583ad0, 0x583c50, 0x583dd0: a fourth message object?); 0x234890 (game code
  with "SealObject", callers 0x23e7e0, 0x23e940 and `MapCompass::Tick`); the static initialisers
  0x550690, 0x5506e0 (`CCinematicState`'s file), 0x5507a0 (the file of state code 0x4b4a10-0x4b4b40),
  0x552780 (file of 0x4ed480), 0x5527e0, 0x552890, 0x5528e0 (file of 0x4ee9b0-0x4f4700).

## Findings outside this list

- **For list b:** `~CTeamMateNames` 0x3dc830 pairs with `~CMPTeammateNames` 0x4c0280 (slot +8 of
  0x48c310 / 0x557190). `~CLensFlareSaturate` 0x3dc5a0 has two successors, `~CLensFlareManager`
  0x4c0fc0 and `~CLensFlareEntry` 0x4c28e0 (both new here). `CZActionBitmap::HudTick`: see 0x4ddaa0
  above.
- **For list b: `__sinit_hud_main.cpp`** is 0x5509c0, not the unsure 0x5505d0: 0x5509c0's block
  (0x5fcfe0-0x5fd1c8) is used by `CHUD::Init`, `CHUD::Tick` 0x4bb3e0, `UpdateClockText`,
  `DoRangeText` and the shared hud constants 0x5fd010-0x5fd01c; 0x5505d0's block is used by code at
  0x4afe40. **`__sinit_hud_missioncams.cpp` (0x552990)** is likely wrong like fader's: missioncams'
  code lies before the score popup's, its block after.
- **For the state list:** 0x5506e0 is the initialiser of `CCinematicState`'s file (block
  0x5fcdd0-0x5fce5c, used by its `Init`, `Tick`, `UnInit`); the pairs of `__sinit_st_exit.cpp`
  (0x5507f0) and `__sinit_st_menu.cpp` (0x550880) sit in the hud stretch of the table; 0x550880's
  block is used by `CMenuState` and fits; the data-block method above can check 0x5507f0.
- **For the game list:** 0x4d26f0 (8 bytes, paired with `recoIsRecognizing`) sits inside
  `hud_mapcompass.cpp`'s code, between `MapCompass::Tick` and `SetTrans`, at the place of SOCOM 1's
  `MapCompass::Draw`.
- **For zWeapon:** the zWeapon note's "CInGameWeaponSel is gone" does not hold: its RTTI, vtable
  0x556b10, constructor, `Init` (0x4e78d0), `UnInit` and four helpers remain; only its tick side is
  gone.
- **Unowned new code:** the `SlotList`/`CWeaponSlot` weapon-slot menu (a CHUD member at +14320:
  constructor 0x4fd0a0, `Init` 0x4fcfc0, tick 0x4fcb90, `UnInit` 0x4fceb0, vtables 0x557840 and
  0x5577c0, with their callees below them) and the new code from 0x4ed480 on, after the score popup,
  have no owner yet.
- **Method:** in SOCOM 2 the static-initialiser table order is not file order in this stretch, but the
  `.bss` blocks the initialisers open do follow the code order; use the blocks, not table positions,
  for the identical `CSTable` initialisers.

## How the tool did

- `deviating`: 77 pairs, 4 wrong (3 static initialisers paired by table position, and 0x2405c0, a
  method of another object at the right call place).
- `unsure`: 11 rows, 3 wrong (0x234890 game code; 0x4dce20 is `CWeaponSel::Init`, not
  `CInGameWeaponSel::Init`; 0x552840 is not fader's initialiser). The other 8 are right.
- `exact`: 11, all right.
- `new`: 37 missed pairs among 82: 13 in the re-cut `CWeaponSel`, 13 in the score popup (tick,
  `CTeamDisplay` helpers, the two getters, six destructors, the initialiser), 3 lens flare, 2 pause
  menu, 2 map compass vector helpers, 2 static initialisers, `CInGameWeaponSel::Init` and the
  teammate-names `Init`; plus 0x4ddaa0 (list b's partner).
- `removed`: 34 of 63 pair with new rows; 29 are really gone.
- Owners: the map spread new code by address ranges, so a file's first or last new function often
  belongs to its neighbour (0x4c0fc0, 0x4d3b70..0x4d3db0, 0x4ddaa0), and initialisers were owned by
  table position (0x5506e0, 0x551dd0, 0x552780..0x5528e0).
