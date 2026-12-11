# Stage 4: Apps/FTS/hud, part A

Files: `src/Apps/FTS/hud/hud.h` (the classes below), `hud_main.cpp`, `hud_newhudmap.cpp`,
`hud_linemap.cpp`, `hud_mapcompass.cpp`, `hud_objectives.cpp`, `hud_missioncams.cpp`,
`hud_playermapitem.cpp`, `hud_bombmapitem.cpp`, `hud_claymoremapitem.cpp`, `hud_fader.cpp`,
`hud_lensflare.cpp`, `hud_letterbox.cpp`. Map rows: 109 deviating, 8 new (and 0x3d6e70, new without
an owner, written here), 3 removed, 121 exact. Part B (`hud_actionbitmap.cpp`, `hud_bitmapreticule.cpp`,
`hud_devtext.cpp`, the weapon menus, `hud_pausemenu.cpp`, `hud_posebitmap.cpp`, `hud_scorepopup.cpp`,
`hud_teammatenames.cpp`, `hud_teamnames.cpp`) has its own note, `stage4-Apps-FTS-hud-b.md`. Worker
`socom-release-stage4-w27`, 2026-12-04.

Second agent: `socom-release-stage4-check-k29`, 2026-12-04: four faults in three functions (TickFullScreenMap tested CROSS, CIRCLE and SQUARE on the press where the release reuses the TRIANGLE test's 3; MapCompass::Tick skipped far nav points and did not hide disabled anchors; SetViewCone grew every blip where only the hostage's grew), corrected and rechecked; CHUD::Tick read in full, the layouts of CHUD and the map classes from the release and against the port compiler's member order, the vtables, all 121 exact pairs with their data by bytes; the eight objective bitmaps and five destructor records re-paired (@2533 / @2534, @2551, @2552, @2559 were mispaired in the map): matches the release.

Method: the k8 listings of both executables sliced per map row and diffed (calls and data mapped
through both maps, offsets folded), the constants and the comparison operands of every deviating
row compared by script, the release listing read for every row with a real change; Ghidra not
needed. Addresses without a tag are the prototype's.

## Layouts

GCC lays these classes out with the vtable pointer first and four-byte enums; the offsets below are
the executables'. Every C2D-family table of the module is one slot larger (C2D's new slot +0x20,
zTwoD); every C2DString member is 140 bytes (was 136): offsets after one move by 4 each, which is
not listed again below.

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| CHUD - | +0x35d0 | `C2DBitmap m_timerbackground` (new; guess: the name), after `m_timertext` (+0x3540) | ctor 0x3dc310, ~CHUD 0x3dbab8, Init 0x3da8d0.., On / Off, UpdateClockText (release) |
| CHUD 84320 bytes | 85664 | the size (new member, strings, the classes below) | CCoreState::Init's new (zFTS/state) |
| CZNewHudMap - | +0xbac, +0xbb0, +0xbb4 | `CSnd* m_closesound, m_prevsound, m_nextsound` (new; guess: names) | ctor 0x3e6350.., InitMap 0x3e5668.., TickFullScreenMap (release) |
| CZNewHudMap 3760 | 3008 | the size: CZObjectiveList shrank (below) and the three sounds | ctor, CHUD ctor 0xea10 / 0xf5d0 |
| CZObjectiveList +0x600 [7] | +0x628 [1] | `C2DString m_arrAnchorStrings` (7 -> 1; the legend moved to SetupLegend) | ctor 0x3e2618, dtor 0x3dfb50, MissionEndCleanup (release) |
| CZObjectiveList +0x9b8.. | +0x6b4.. | `m_selected_objective`, `m_cur_selected_objective`, the texture handles, `m_increment` | every selection method |
| MapCompass +0x8 [33], +0x8c [33] | +0x8 [34], +0x90 [34] | `m_anchor_img`, `m_anchor_clr`: a new anchor type 8 (ABLE) | InitHUD_Compass, Tick (release) |
| MapCompass +0x4e0 [33], +0x5970 [33] | +0x4f0 [34], +0x5c10 [34] | `m_compass_anchors`, `m_compass_arrows` (656 bytes each) | ctor, dtor (`li 34`) |
| MapCompass 44544 | 45872 | the size | CHUD ctor |
| CZLineMap +0x30 [400] | +0x30 [500] | `C2DLine m_linelist` (160 bytes each) | ctor 0x3eabc8, LineTo, Draw, Clip (release) |
| CZLineMap +0xfa30.. | +0x138b0.. | `m_lastline`, `m_stringlist`, the vectors, `m_linetex` +0x14a60 | ctor, dtor, Tick, InitMap |
| CZLineMap 68464 | 84592 | the size | InitMap's new (0x3e56c8 (release)) |
| CZPauseTest +0x1c [5] | +0x1c [6] | `C2DString m_selections` (part B's class; the destructor is part A's row) | ~CZPauseTest 0x3dc710, ctor 0x3dfac8 (release) |
| CTeamNames - | +0x580 | `C2DBitmap m_background2` (new; guess: the name; part B's class) | ~CTeamNames 0x3dc974, Init 0x3f9674 (release) |

Unchanged apart from the strings: CZHudMissionCams (+16), CHudCompassAnchor (656), CFader,
CLensFlareSaturate, CLetterBox, CZPlayerMapItem, the map items.

## Deviating

| release | prototype | function | finding | source |
|---|---|---|---|---|
| 0x3d6fe0 | 0x3b7820 | CHUD::DoRangeText | m_posW inline (zEntity), sqrt.s | source unchanged |
| 0x3d7170, 0x3d74a0 | 0x3b79d0, 0x3b7ce0 | SetupAmmoCount, SetupFiremode | return at once while zoomed (CZKit::IsZoomed); the texts 40 right of the box (a guarded static 40, 0x48e900; was 60) | as the release |
| 0x3d7f30, 0x3d81a0 | 0x3b86a0, 0x3b8a50 | ZoomIn, ZoomOut | the clock no longer switched; with night vision ZoomIn only hides the weapon box (no green); the zoom text through the new UpdateZoomText | as the release |
| 0x3d87b0, 0x3d8560 | 0x3b90f0, 0x3b8ed0 | On, Off | the clock's background with the clock; Off keeps the clock in a network game; Off clears the camera seal's auto-aim flag (kit +2 bit 0: the store waits for zSeal) | as the release, the store a comment. Done with zSeal (2026-12-10): hud_main.cpp:CHUD::Off. |
| 0x3d8bb0 | 0x3b94e0 | CHUD::Tick | the death texts rewritten (multiplayer cause line, "KILLED BY" over the killer's name in capitals, centred); the orders menu hides the death texts and team-mate names; weapon menus only for the player's own seal; the queues' SetColor ×3; a changed weapon recolours the box; the clock in UpdateClockText; the fading texts' alpha from m_hud_textcolor.w | as the release (the two port helpers `hud_death_message`, `hud_piggyback_home` hold the doubled inline code) |
| 0x3d9df0 | 0x3ba040 | PauseGame | statePauseTestMenu instead of CZPauseTest::m_on | as the release |
| 0x3d9e50 | 0x3ba0b0 | CHUD::Init | the text colour from the world's WorldTextSpecs; the clock offline at 540,180 via m_pos; the clock's background; hudTurnOffScorePopup; no SetXSpacing; the help popups' reset (0x4211b0) | as the release |
| 0x3daed0 | 0x3bb050 | ReInit_Init | the three queues' m_font set again; the help popups' reset (0x4211b0) | as the release |
| 0x3db070 | 0x3bb1c0 | ReInit_Uninit | OrdersMenu::Disable(false) (Apps/FTS/game) | done before, marked now |
| 0x3dcff0 | 0x3bd010 | hudInit | the help popup settings and definitions read (part B's 0x4213c0, 0x421620); the HelpWindowsEnabled valve cached | as the release |
| 0x3dc090, 0x3db2d0 | 0x3bc180, 0x3bb420 | CHUD ctor, ~CHUD | the new member; the layout | ctor marked deviating; dtor source unchanged |
| 0x3dc6b0 | 0x3bc790 | ~CZPauseTest (hud.h) | calls Clear first; six strings | as the release |
| 0x3dc830, 0x3dc920, 0x3dca10, 0x3dcc80, 0x3dcdd0 | | the other inline destructors (hud.h) | layout; CTeamNames' new bitmap | source unchanged (marks above the definitions) |
| 0x3e10a0 | 0x3c0c90 | RefreshStatics | the legend gone (to SetupLegend); the analog-stick lines in lower case; "R2 button: LEGEND"; the anchors' divider gone; another order | as the release |
| 0x3e1aa0 | 0x3c1c40 | RefreshList | the objective selected when the map closed is selected again if still selectable | as the release |
| 0x3dfd00 | 0x3bf8e0 | MissionEndCleanup | one anchor string | as the release |
| 0x3e4380 | 0x3c4420 | TickFullScreenMap | TRIANGLE, CROSS, CIRCLE, SQUARE on their release (KEY_RISING: the 3 loaded for TRIANGLE at 0x3e4404 is reused); SELECT, DOWN, UP still falling; the three new sounds; CIRCLE through ZoomToCurrentObjective; zoom 24 a tick; R2 held shows the legend | as the release |
| 0x3e4690 | 0x3c48b0 | TickCompassMap | the player's own living seal only | as the release |
| 0x3e4760, 0x3e4e90 | 0x3c4950, 0x3c50f0 | HandleScrolling, GetScrollPermissions | AI map 0's box (was the viewer's map); a const fallback box in .rodata | as the release |
| 0x3e4ba0, 0x3e4980 | 0x3c4e20, 0x3c4c10 | SwitchMapToFullScreen, SwitchToCompassMap | no RefreshBackground; the close sound; CNodeAction::PauseActions(true / false) (zFTS); the retained objective's popup (0x420b30) | as the release |
| 0x3e55e0 | 0x3c5d90 | InitMap | no level map background; the new sounds; SetupLegend at the end | as the release |
| 0x3e5460 | 0x3c5c80 | UninitMap | nine strings emptied | as the release |
| 0x3e3f20 | 0x3c3fc0 | CZNewHudMap::HudTick | no RefreshBackground | as the release |
| 0x3e3b90 | 0x3c3c60 | CZNewHudMap::Draw | the legend while R2 is held | as the release |
| 0x3e6440 | 0x3c6a50 | SetupNorthIndicator | the centre a guarded static 40 + 60; rsqrt.s; the "N" in g_strNorthIndN[0] | as the release |
| 0x3e6160 | 0x3c6790 | CZNewHudMap ctor | the sounds cleared | as the release |
| 0x3e7e40 | 0x3c7a70 | TickWayPoints | no ABLE / BRAVO labels; names of type 5 only | as the release |
| 0x3e90c0 | 0x3c9220 | TickAnchors | 14 anchor types (0x47c920); 20 x 20 icons centred, UVs -0.01..1.02; nav icons pulse by m_navFlags; none on the objective anchor's spot | as the release |
| 0x3ea660, 0x3e78a0, 0x3e7ab0 | | LineTo, Draw, Clip | 500 lines | as the release |
| 0x3eab90, 0x3ea8d0 | 0x3ca850, 0x3c7210 | CZLineMap ctor, dtor | g_pLineMap set / cleared (0x48e9b0; nothing reads it) | as the release |
| 0x3ec5e0 | 0x3cc220 | InitHUD_Compass | type 8 ABLE ("ret_able.tif"), BRAVO 9, nav 10..33; icon UVs -0.01..1.02 | as the release |
| 0x3eb4c0 | 0x3cb160 | MapCompass::Tick | 34 types; ABLE / BRAVO never hidden by distance; an anchor with `m_enabled` clear is switched off and skipped like a NULL one (0x3eb6e8); a far nav point (10..33) is not skipped after its icon and arrow go off: the placement's far branch turns its arrow on and sets `m_show_arrow` (0x3eb96c..0x3eb97c); an anchor's own colour first (CCompassAnchor's new 0x252a10, zSeal: waits) | as the release, that call a comment. Done with zSeal (2026-12-10): hud_mapcompass.cpp:MapCompass::Tick. |
| 0x3fa6c0 | 0x3db9c0 | SetViewCone | the cone 400 long; the hostage blip (7) 20 x 20 (half side 0.5 x 20, was 8), the others 8 x 8 as before (half side 4, 0x3fa9ec); only the player's blip shown | as the release |
| 0x4051b0 | 0x403830 | PlayCamera | no orders-menu test; CZAnim::Refresh(false) first; m_currentcam once running; the title at y 35 | as the release |
| 0x405890 | 0x403f20 | CZHudMissionCams::HudTick | SELECT / CROSS on release; CAppCamera::UpdateRegions each tick (zCamera) | as the release |
| 0x405680 | 0x403d10 | CleanupCamera | CSealCtrl::ClearPadButtons (row 149, zSeal: waits) instead of the pad's Flush | the prototype's Flush kept meanwhile, the call a comment. Done with zSeal (2026-12-10): hud_missioncams.cpp:CleanupCamera. |
| 0x3dd480 | 0x3bd3c0 | CLetterBox::Draw | each bar drawn only while on | as the release |

Source unchanged (members moved, slots, m_posW, cvt.w.s): Add2D, SwitchToCompassMap /
SwitchToFullScreenMap (CHUD), IsOn, Pre / PostDITick, Flash, DrawPhase, ReleaseHUD, the objective
list's selection methods, Draw, Init, Tick, ctor, dtor, AddObjective, CalcNewMatrix,
TickFullScreenAnims (the same values through __sinit's statics 0x47c450 / 0x47c458 / 0x47c460),
UpdateExplosives, ~CZNewHudMap, SetupPolygon (m_alt_quant inline, zAI), Tick / TickLine /
TickRegions (CZLineMap), the MapCompass setters, ctor and dtor, CHudCompassAnchor's ctor,
TickSealCone, CZPlayerMapItem's ctor, the map items' Ticks, CFader, CFlashFXVector::Tick,
CLensFlareSaturate, CLetterBox's ctor, the mission cameras' Init / UnInit / Draw / ctor / dtor.

## New and removed

| release | function | name |
|---|---|---|
| 0x3d6e70 | CHUD::UpdateClockText: the clock once a second, shown / hidden for a dead viewer offline (no owner in the map) | guess (name sheet row 233) |
| 0x3d79c0 | CHUD::UpdateZoomText: the zoom by zoom state (jump table 0x47b6a0) at 20,420 | guess (row 5) |
| 0x3dcf50, 0x3dcfc0 | hudToggleHelpWindows, hudHelpWindowsEnabled (the HelpWindowsEnabled valve) | guess (sheet 2 rows 242, 243) |
| 0x3e5c60 | CZNewHudMap::ZoomToCurrentObjective | guess (row 6) |
| 0x3e66b0 | SetupLegend (anonymous namespace) | guess (sheet 2 row 244) |
| 0x3e72e0, 0x3e7300 | the legend arrays' __arraydtor (compiler-made) | marks at the arrays |
| 0x3eacc0 | hudResetTacMapPulse (empty) | the user's decision, row 241 |

Removed: RefreshBackground and MapWorldPointToUV (the level map background is gone);
`__arraydtor$2524` (g_arrAnchorIconBitmaps, no source of its own: a note).

## Statics and data

Every data row of part A's files is named in a mark (190). Map artefacts: the eight C2DBitmap
statics of hud_objectives.cpp are one object each though the map has them removed and new (the
dropped g_arrAnchorIconBitmaps moved them); 0x578650, paired by order with g_bmpAnchorsDiv, is
g_bmpTitlesDiv (RefreshStatics loads it at 0,57-640,60); g_bmpAnchorsDiv is gone. The release keeps
many float literals in shared pools (0x47b5c0 365, 0x47b5c8 60, 0x47b5d8 20, 0x47b5e0 10) and
several guarded function-local statics where the prototype had literals; their addresses are in the
function marks. UpdateZoomText's buffer 0x44c330 (.data, "uninit") lies inside threadsafeSema's map
row; g_pLineMap 0x48e9b0 and g_bShowLegend 0x48e954 lie inside the m_explosionV1 rows (of
CZMPBombMapItem and CZClaymoreMapItem): none has a row of its own.

## Literals and tables compared

Every row of part A (230 pairs, 8 new): the C strings, the strings behind `static const char *`,
the float pool words and the jump tables each loads, both executables, by bytes
(`build/release/stage4-w27/lits.py`, `fpool.py`). Differences only in deviating rows, each in the
source now: ZoomIn / ZoomOut ("ZOOM: %0.1fX" gone), Tick (the death texts; "KILLED BY:" ->
"KILLED BY"), hudInit (4 new names), RefreshStatics (@4229 / @4230 now lower case, the legend
strings moved, "R2 button: LEGEND"), InitMap (levelmap.tif gone, two thunk sounds), TickWayPoints
(ABLE / BRAVO gone), InitHUD_Compass (ret_able.tif). The exact rows' strings, pools and tables are
equal; no exact pair needed an edit. Tables compared: c_arrTypes$2525 (equal), _blips (equal, now
const), SetupLegend's 0x47c430 and TickAnchors' 0x47c920 (new), UpdateZoomText's jump table.

## Flag tests and comparison constants

Per deviating row the comparison operands of both executables were compared by script
(`cmp.py`); every difference is accounted for above: the key state 1 -> 3 for TRIANGLE, CROSS,
CIRCLE, SQUARE in TickFullScreenMap (the second checker found CROSS / CIRCLE / SQUARE: their 3 is
the register loaded for TRIANGLE, invisible to the linear compare) and for SELECT / state 9 in the
mission cameras' HudTick; MapCompass::Tick's new m_enabled test and nav-point fall-through
(also the second checker's); the R2 test (== 2), PauseGame's menu
state 3 / 4 (was m_on), Tick's death causes 253 / 154 / 156 and the menu state < 2, the type limits
33 -> 34 and 9 -> 10, 400 -> 500, TickAnchors' table and 34, TickCompassMap's ftsGetPlayer test.

## Touched outside the module

None (part B's classes CZPauseTest and CTeamNames in hud.h: see "for part B").

## Other modules must follow

- **gamez/zSeal**: CHUD::Off clears the camera seal's kit byte +2 bit 0 (the auto-aim point's flag,
  0x3d8780 (release)); CZHudMissionCams::CleanupCamera calls `CSealCtrl::ClearPadButtons` (row 149,
  0x405844 (release)); MapCompass::Tick calls CCompassAnchor's new 0x252a10 (its current colour,
  0x3ebaec (release)). The three wait as comments at their places. CCompassAnchor grows in the
  release: 0x252a10 reads +0x18 (the current colour index), +0x1c (the last index) and +0x28 (an
  array of 12-byte colours); CCompass::CreateAnchor 0x2527d0 (release) is where to check its size.
  The waiting colour call depends on that layout. Done with zSeal (2026-12-10): hud_main.cpp:CHUD::Off; hud_missioncams.cpp:CleanupCamera; hud_mapcompass.cpp:MapCompass::Tick.
- **Apps/FTS/hud part B**: see below.

### For part B

- hud.h: `CZPauseTest::m_selections[6]` and `~CZPauseTest() { Clear(); }` (written with the
  destructor's mark), the sixth line is the help-windows toggle; `CTeamNames::m_background2`
  (written; Init / SetOpacity use it, 0x3f9674, 0x3f9de0 (release)).
- `hudToggleHelpWindows` / `hudHelpWindowsEnabled` are declared in hud.h (hud_main.cpp) for
  CZPauseTest::HandleSelectionInput / ReInit and the popup opener.
- Part B wired the calls into its new functions (0x4211b0 from CHUD::Init and ReInit_Init,
  0x4213c0 / 0x421620 from hudInit, 0x420b30 from CZNewHudMap::SwitchToCompassMap, dT to
  hudTickScorePopup) and removed StatusLine / GetAssetReport / DefuseTick from hud.h.

## Behaviour risks for stage 5

- The full-screen map has no level map picture any more (as the release); the legend shows only
  while R2 is held; teammates' blips are hidden (only the player's blip and the ABLE / BRAVO
  anchors show them).
- The death texts and the clock's new background are drawn at the release's positions; the
  multiplayer ghost / cause line is untested.
- Until zSeal: the auto-aim flag is not cleared by CHUD::Off, the anchors' own colours are not
  used, and CleanupCamera flushes the caller's pad instead of the player's buttons. Done with zSeal (2026-12-10): hud_main.cpp:CHUD::Off; hud_mapcompass.cpp:MapCompass::Tick; hud_missioncams.cpp:CleanupCamera.

## Corrected on the way

None.
