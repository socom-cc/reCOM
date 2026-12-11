# Stage 4: Apps/FTS/hud, part B

Files: `src/Apps/FTS/hud/hud_actionbitmap.cpp`, `hud_bitmapreticule.cpp`, `hud_devtext.cpp`,
`hud_ingame_weaponsel.cpp`, `hud_pausemenu.cpp`, `hud_posebitmap.cpp`, `hud_scorepopup.cpp`,
`hud_teammatenames.cpp`, `hud_teamnames.cpp`, `hud_weaponsel.cpp`, and `hud.h` for their classes;
DrawAutoReticle's fence in `src/gamez/zSeal/seal_env.cpp` (the map's owner is
hud_bitmapreticule.cpp). Map rows: 115 deviating, 16 new, 5 removed (and DrawAutoReticle, moved
from zSeal). Part A (the main HUD, the maps, the objectives) has its own note,
`stage4-Apps-FTS-hud.md`. Worker `socom-release-stage4-w30`, 2026-12-04.

Second agent: `socom-release-stage4-check-k32`, 2026-12-04: one fault (CActionTxtrMachine::Open kept the prototype's order of the action list where the release tests the masks in a new one), corrected and rechecked; the pause menu, the reticule, the weapon menus, the team names and the 16 new popup functions read in full, the layouts against the port compiler's member order, the vtables, the exact pairs with their literals; 23 data pairs corrected (the reticule's colours and threat directions, Render_ver_2's four colours and guards): matches the release.

Method: as part A (the k8 listings sliced per map row and diffed through both maps, offsets
folded; `build/release/stage4-w30/`): per deviating row the callees, the constants (lui / ori
floats, pooled lwc1 floats, li / slti integers: `konst2.py`), the comparison operands (`cmp.py`),
the global loads (`flags.py`) and the literals (`lits.py`, `fpool.py`) of both executables; the
release listing read for every row where one of them differs, and for the 16 new functions.
Ghidra not needed. Addresses without a tag are the prototype's.

## Layouts

GCC lays the classes out with the vtable pointer first; the offsets below are the executables'.
Every C2D-family table is one slot larger (zTwoD) and every C2DString 140 bytes (was 136): the
members after the strings move by 4 per string, which is not listed again.

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| CZPauseTest +0x1c [5] | +0x1c [6] | `m_selections` (part A wrote it; the sixth is HELP) | ctor 0x3dfa3c `li 6`, ReInit 0x3df020 (release) |
| CTeamNames - | +0x580 | `m_background2` (part A wrote it; Init and SetOpacity use it) | Init 0x3f9674, SetOpacity 0x3f9de0 (release) |
| Action 2 bytes | 3 bytes | `bFlash` +2 (new; guess: the name): the chosen pause line blinks | c_arrInputsToActions 0x47bee0, HandleSelectionInput 0x3df5d0 (release) |
| enum Selection 0..5 | 0..6 | SEL_HELP = 3 new, REPLAY 4, AUTOAIM 5, NUM 6 | HandleSelectionInput's dispatch 0x3df370.. (release) |
| CActionTxtrMachine (1152) | 1152 | m_action_string 140 bytes; the later members in place (the prototype had 4 bytes of padding after the string) | ActionTxtrMachine_HUD +0x74 / +0xa0 (release) |
| CWeaponSel | +28 | the members after the seven strings | ctor 0x3f5aa0 (offsets only) |
| CInGameWeaponSel | +12 .. +64 | the members after the fifteen strings (C2DBitmap 8-aligned: +16 after m_icon_selected) | ctor 0x403b30 |
| BitmapReticule | +4 / +8 | after m_lase_update / m_detonation_update | ctor 0x3f1330 |
| CTeamMateNames | +60 | xMargin +0x850 | Init 0x3fdb60 |
| CTeamDisplay (3936) | 4036 | 27 CHudBrightText of 140 bytes | __sinit_hud_scorepopup.cpp `li 140` |

No other class of part B moved. CInGameWeaponSel::RePackEquipment takes the list index now
(`RePackEquipment(int)`, hud.h).

## Deviating

| release | prototype | function | finding | source |
|---|---|---|---|---|
| 0x3de9b0 | 0x3be880 | CZPauseTest::HudTick | the chosen line pulses by alpha (100 + 28 sin, a guarded static phase 0x48e918), the others alpha 60; "NoAutoAim" drops the aim assist line; the blink after a selection (0x48d048) | as the release |
| 0x3deeb0 | 0x3bec30 | CZPauseTest::ReInit | six centred lines at 1.44, x 320 every 25 from 180: RESUME, ABORT, INVERT PITCH, HELP, REPLAY MISSION, AIM ASSIST; three in a network game; the THUNK08 / THUNK07 sounds | as the release |
| 0x3df2a0 | 0x3bef50 | HandleSelectionInput | 6 x 3 table of 3-byte actions; HELP toggles HelpWindowsEnabled; AIM ASSIST also sets the "AutoAim" valve; INVERT_PITCH_CONTROLLER is 1 while inverted (was 1 upright); ABORT sets g_bAborted | as the release |
| 0x3df610 | 0x3bf210 | OpenPauseMenu | lines alpha 60; the select sound | as the release |
| 0x3de680 | 0x3be590 | TickOffState | no reopening after ABORT, in the pause menu state or for another seal than the player; fade from 60 | as the release |
| 0x3dee20 | 0x3beba0 | CZPauseTest::Clear | clears g_bAborted; six lines | as the release |
| 0x3df9d0, 0x3de900, 0x3de8e0, 0x3de8f0, 0x3df270, 0x3df820 | | ctor, Draw, On, Off, Init, ClosePauseMenu | layout | source unchanged |
| 0x3ef6d0 | 0x3cf070 | BitmapReticule::HudTick | DrawAutoReticle first (waits, below); the defuse countdown here (DefuseTick removed) while ftsReticuleAllowed and no menu: at 0 ClearTimer(NULL) and the valve reset; miss X off for types 3, 4, 9 | as the release |
| 0x3efa70 | 0x3cf360 | ThreatDirTick | a diagonal pair shares 50 alpha between side and diagonal by the angle (fabsf, mod 90, a guarded 1/90); fade 120 a second (was 180) | as the release (helper `ThreatDiagonal`, port: no symbol) |
| 0x3ef280 | 0x3ced20 | UpdateColor | teammate (24, 200, 44), enemy (200, 24, 44), else (200, 200, 24); item 151: the grenade gauge coloured by the reticle node extension's IsAlive (the new CNodeEx slot +0x10) | as the release |
| 0x3ee9d0 | 0x3ce4e0 | UpdateAccuracy | half the size in third person (zoom state 0); with the scope the miss X clamped to 200 instead of hidden | as the release |
| 0x3edd30 | 0x3cd930 | ChangeReticule | type 8 like 0-3; types 5, 6 call SetGBarVal(0) and switch the gauge off | as the release |
| 0x3f1780 | 0x3d0aa0 | hudStartDefuseTimer | the count-up flag; registers g_fDefuseTime as CZWeapon's timer unless it already is | as the release |
| 0x3f0130 | 0x29b650 | DrawAutoReticle | moved from zSeal; a bracket (two 20-long lines 10 left / right, 4-long ticks) instead of four ticks; only while the HUD is on | body as the release; still called by CheckDIShoot with the point (zSeal's kit members wait). Done with zSeal (2026-12-10): hud_bitmapreticule.cpp:BitmapReticule::HudTick calls DrawAutoReticle(this, seal); seal_env.cpp:CheckDIShoot stores the point. |
| 0x3f04c0, 0x3f12a0, 0x3f1330, 0x3ed890, 0x3ed720, 0x3ed540 | | Init, UnInit, ctor, SetGBarVal, UpdateGBarColor, TimerProgressTick | layout, slots, the pooled 364, cvt.w.s | source unchanged |
| 0x3f63a0 | 0x3d5870 | CZActionBitmap::HudTick | no night-vision green; the bar in color_base; the pool icons off after Open(0) while the recogniser listens | as the release |
| 0x3f6970 | 0x3d5e30 | CZActionBitmap::UnInit | then the 18 pool icons transparent and off | as the release |
| 0x3f69f0 | 0x3d5e40 | CZActionBitmap::Init | the bomb bar in color_base | as the release |
| 0x3f7a30 | 0x3d6ea0 | Render_ver_2 | no night-vision tint | as the release |
| 0x3f7ec0 | 0x3d7380 | CActionTxtrMachine::Open | the priority order changed (masks tested 0x800, 0x400, 0x1000, 0x80, 0x10000, 0x2, 0x4, 0x2000, 0x20000, 0x8 .. 0x8000: restraint, knife, CQB, MP bomb, then ladder slide, cancel, climb, action, satchel, talk, pickups, drop bomb, body carry, drop body, the orders; 0x3f7ef0..0x3f8460 (release)); the first entry decides the icon shown and MPBomb_TimerAvailable; each listed icon calls hudHelpPopupActionIcon | as the release (order table 11, 10, 12, 7, 16, 1, 2, 13, 17, 3, 4, 5, 6, 8, 9, 14, 15; corrected after the second agent) |
| 0x3f87a0 | 0x3d7b90 | SpecializeActionString | planting (no dropped bomb) shows 5 less the time | as the release |
| 0x3f6110 | 0x3d55f0 | CZStaticRadioBitmap::HudTick | channel & 7: 5 radio off, 3 dead zone | as the release |
| 0x3f5e60, 0x3f6050, 0x3f62a0, 0x3f8540, 0x3f8b40, 0x3f8c70 | | radio Init / HudTick, TickTransparencyFade, UpdateDriverPickup, Add | slots, theVoice / CPickup layouts | source unchanged |
| 0x3f4fb0 | 0x3d4430 | CWeaponSel::Init | THUNK08 / THUNK07 sounds; the strip's 173 / 359 through two computed statics | as the release |
| 0x3f4570, 0x3f4940 | 0x3d39f0, 0x3d3d70 | HandleOpenState, OnOpen | the open menu closes after 5 s idle (g_fIdleTime 0x48eacc) | as the release |
| 0x3f2b90 | 0x3d2030 | AfterOpenSecond | the select sound; the statics | as the release |
| 0x3f1b20 | 0x3d0e40 | PlaceHotSwapLabels | "QUICK 1" / "QUICK 2" | as the release |
| 16 other CWeaponSel rows | | | layout, slots, cvt.w.s, the jump table | source unchanged |
| 0x401190, 0x401320 | 0x3fa760, 0x3fa7c0 | RePackEquipment, SelectEquipment | the removal moved into RePackEquipment(index), which also moves a hot swap button off the emptied slot; at most three equipment items | as the release |
| 0x3fecf0 | 0x3f8170 | CanSelectWeapon | FNP90 by "Enable_FNP" | as the release |
| 0x3feb50 | 0x3f8000 | UpdateCharacter | an added entry also set up unless EQUIP_NONE | as the release |
| 0x4030e0 | 0x3fc5c0 | CInGameWeaponSel::Init | THUNK08 / THUNK07 sounds | as the release |
| 22 other CInGameWeaponSel rows | | | layout, slots, cvt.w.s | source unchanged |
| 0x3f95e0, 0x3f9b00, 0x3f8fd0, 0x3f9d70, 0x3f9f00 | 0x3d8a00, 0x3d8dc0, 0x3d83d0, 0x3d9020, 0x3d91a0 | CTeamNames Init, SetupTeamNameEntry, Tick, SetOpacity, ctor | the box in two halves around two dividers (a new g_lnDivider2, a computed row 399); rows from 380, Bravo 9 lower; brackets at 390 / 429; names and orders fade with the text alpha; m_arrOrderFadeTimes no longer written | as the release |
| 0x3fd410 | 0x3de6a0 | CTeamMateNames::Tick | team bit 0x20000 skips the mate; the time dead through zSeal's new GetTimeDead (waits) | as the release, GetTimeDead a comment. Done with zSeal (2026-12-10): hud_teammatenames.cpp:CTeamMateNames::Tick. |
| 0x3fa360, 0x3fa0e0 | 0x3d9610, 0x3d93a0 | PoseBitmap Init, Tick | the words in capitals; y 380 (was 382) | as the release |
| 0x420ce0 | 0x421df0 | hudTickScorePopup | takes dT; then the help popup: closes on the action button after ForceOpenTime, else the ObjUnderRet1stTime trigger | as the release |
| 0x41fa20, 0x41fdc0 | 0x421140, 0x421510 | SetupTeam, AddRow | "KILLS" (was "FRAGS"), columns 120 / 60; members sorted by name | as the release |
| 0x420280 | 0x421920 | SetupBackgroundBox | the computed statics (the same values) | as the release |
| 0x422050 | 0x422140 | GetTeamMembers | seals that left the game skipped | as the release |
| 0x420030, 0x420a80 | | CScorePopup::Draw, hudTurnOffScorePopup | layout | source unchanged |

Compiler-made rows without source: the sinits of hud_bitmapreticule / weaponsel / teamnames /
scorepopup, GetE3ScoreTeam08 / 00 (the getters read +0x10 further: zNetwork's layout),
~CTeamDisplay. The CScoreBmp objects are made at alpha 76.8 now: an inline constructor
(`CScoreBmp() { SetTrans(76.8f); }`).

## New and removed

| release | function | name |
|---|---|---|
| 0x4201f0, 0x4215c0 | CHudPopups::Draw, ~CHudPopups (table 0x48c510) | RTTI name and slots |
| 0x4206b0 | hudOpenHelpPopup(HelpPopupDef*) | guess (sheet row 8) |
| 0x420b30 | hudHelpPopupObjective(CMissionObjectiveCam*) (matches the popup's Valve with m_valvename) | guess (sheet 2 row 247) |
| 0x420c20 | hudHelpPopupAnimCmd(const char*) | guess (sheet 2 row 248) |
| 0x4211b0 | hudResetHelpPopups | guess (sheet 2 row 249) |
| 0x421290 | hudHelpPopupActionIcon(zdb::CTexHandle*) (offline; matches the icon's texture name) | guess (sheet 2 row 250) |
| 0x4213c0 | hudReadHelpPopupSettings(_zrdr*) | guess (sheet 2 row 251) |
| 0x421550 | hudGetHudPopups | guess (sheet 2 row 252) |
| 0x421620 | hudReadHelpPopup(_zrdr*) | guess (sheet 2 row 253) |
| 0x421fc0, 0x422190, 0x422220, 0x4222b0, 0x422340, 0x4223d0 | vector end() and the five vector destructors | compiler-made; marks at the vectors |

None of these addresses is in `approved-names.tsv`. The record types (HelpPopupDef 36 bytes,
HelpPopupActionIcon 56, HelpPopupAnimCmd 44, HelpPopupNamed 48) and every popup static are named
by guess; their release offsets are in hud_scorepopup.cpp.

Removed: BitmapReticule::DefuseTick (HudTick counts down, the weapon timer bar shows it,
"DEFUSING: %d" gone); the whole hud_devtext.cpp unit (StatusLine, DrawTaskLine, GetAssetReport,
its sinit and 103 data rows): the file keeps only its fences, each with a removed mark; the
declarations of DefuseTick, StatusLine and GetAssetReport left hud.h.

## Statics and data

Every data row of part B's files is named in a mark (srcmarks: 398 data marked in the module
after the second agent's 23 data pairs). The reticle colour statics (BLOCKED_*, TRUE_RED / GRN,
SCOPED_*), dirE / N / W, nudge_y and Render_ver_2's four colours with their guards are exact data
pairs (moved; plain comments); TRUE_BLU (.bss 0 -> .sdata 24), dirS and BOMBTIMER_SCALAR
(0x475554 -> 0x48d0f8 (release)) are deviating pairs with marks. The score box's
c_szCornerBoxesTx is one pointer the hud units share (0x47b608 (release)). Six new objects sit
inside other map rows: 0x48d048 (the pause line blink time; its -1 is the release's .sdata word),
0x48e918 (the pause pulse phase), 0x48d0a0 (g_fAutoReticleSize), 0x48d118 (BottomMargin),
0x48eb58 (the popup open flag, in zSystem's `tid` row) and 0x48eb78 (the OpeningSound string).
Changed values: TIMER_BKGRD 532,185-586,201 (were
580,345-630,360), BOMBTIMER_BKGRD_POSX1 / X2 585 / 635 (were 580 / 630; __sinit_hud_actionbitmap.cpp,
an exact pair, follows), TRUE_BLU 24 (was 0 in .bss). New: color_alive (24, 200, 44), g_lnDivider2,
g_fDividerY, the weapon strip's two statics, g_fIdleTime, g_bAborted, the blink time, the score
box's computed statics, and the help popup state, strings, vectors, box and drawer.

## Literals and tables compared

Every row of part B (135 pairs, 16 new): the C strings, the strings behind pointers, the float
pool words and the jump tables, both executables, by bytes (`lits.py`, `fpool.py`, `konst2.py`).
Differences only in deviating rows, each in the source now: the pause menu's lines and sounds,
"NoAutoAim" / "AutoAim", "hud_defuse_timer" (HudTick), "QUICK 1" / "QUICK 2", the THUNK sounds of
both weapon menus, the stance words, "Enable_FNP", "KILLS". Exact pairs edited: the
`__sinit_hud_actionbitmap.cpp` pair through its statics (585 / 635). Tables: CWeaponSel::SetItemPos'
jump table (0x47cfc0 (release), five cases, equal), c_arrInputsToActions (rewritten),
CanSelectWeapon's cases (one new). A count of constants cannot see a re-ordering: the order of
CActionTxtrMachine::Open's mask tests changed with the same constants (found by the second agent);
the order of each unrolled test sequence has to be compared too.

## Flag tests and comparison constants

Per deviating row the comparison operands and global loads of both executables were compared by
script (`cmp.py`, `flags.py`); every difference is accounted for above: TickOffState's g_bAborted
and menu state 3, HudTick's blink thresholds, Clear's 6, hackPitchFactor <= 0, _AutoAim against
the AutoAim valve, ChangeReticule's 8, the scope clamp 40012.8, g_fDefuseTime, the radio channel 7
/ 5 / 3, the 18 pool icons, CPickup's type at +12, GetTimeDead < 5, CanSelectWeapon's 34,
SelectEquipment's 4, RePackEquipment's hot swap 1, the weapon menu's idle 5, the popup's
ForceOpenTime.

## Touched outside the module

- `src/gamez/zSeal/seal_env.cpp` (zSeal, not worked): DrawAutoReticle's fence is there (this
  module's row): its mark and the release's drawing; it reads `g_fAutoReticleSize` /
  `g_fAutoReticleTick` (hud_bitmapreticule.cpp, declared in hud.h) and keeps taking the point,
  as CheckDIShoot still calls it (compile-only bridge). Done with zSeal (2026-12-10): seal_env.cpp:CheckDIShoot stores the point; hud_bitmapreticule.cpp:HudTick calls DrawAutoReticle.
- `src/gamez/zFTS/fts_mission.cpp` (checked): HUDTriggerPopupTick calls hudHelpPopupAnimCmd(name).
- `src/Apps/FTS/state/st_core.cpp` (checked): CCoreState::Tick draws `hudGetHudPopups()`; its mark's
  "waits" wording.
- Part A's files: hudInit reads the popups, CHUD::Init and ReInit_Init call hudResetHelpPopups,
  CHUD::Tick passes dT, CZNewHudMap::SwitchToCompassMap calls hudHelpPopupObjective for the
  retained objective; their marks' "waits" wording.

## Other modules must follow

- **gamez/zSeal**: `CZSealBody::GetTimeDead` 0x2544c0 (the user's decision, row 83;
  CTeamMateNames::Tick reads m_TimeSpentDead meanwhile); the kit's auto-aim point +4..+0xc and its
  flag bit 0 of +2: CheckDIShoot stores them instead of calling DrawAutoReticle, which
  BitmapReticule::HudTick then calls with the HUD owner (0x3ef6fc (release)); distOff / retLen
  (0x475024, 0x475028) are removed rows of seal_env.cpp. Done with zSeal (2026-12-10): hud_teammatenames.cpp:Tick (GetTimeDead); seal_env.cpp:CheckDIShoot; distOff / retLen removed marks.
- The waiting lines this part finishes in other notes (not edited here; the edit was refused):
  stage4-zFTS.md (HUDTriggerPopupTick, hudStartDefuseTimer, ftsReticuleAllowed),
  stage4-Apps-FTS-state.md (the pop-ups' Draw), stage4-Apps-FTS.md and stage4-zSystem.md
  (StatusLine), stage4-zNode.md (UpdateColor's IsAlive), stage4-zTwoD.md (BitmapReticule,
  CTeamNames, CTeamMateNames), stage4-zWeapon.md (ClearTimer(NULL)).
- port: `port/compat/net_bandwidth_offline.c` (NetGetBandwidthInfo) has no caller left.

## Behaviour risks for stage 5

- The help popups are new and untested: they pause the game (pause menu state) until the action
  button after ForceOpenTime; hud.rdr must carry EventPopups / PopupDefinitions.
- The pause menu: six centred lines, HELP toggle, aim assist valves, the inverted pitch valve's
  meaning flipped; the line blink; no reopening after ABORT.
- DrawAutoReticle: the release's HudTick calls it every HUD tick with (this, seal) and draws
  while bit 0 of kit +2 is set (set by CheckDIShoot 0x2a7c70, cleared only by CHUD::Off
  0x3d879c (release)), so the bracket stays at the last stored point until the HUD goes off; the
  stand-in draws only on frames where CheckDIShoot reaches the auto-aim. Done with zSeal (2026-12-10): hud_bitmapreticule.cpp:HudTick; seal_env.cpp:CheckDIShoot.
- CTeamMateNames::Tick reads m_TimeSpentDead where the release calls GetTimeDead (0x2544c0
  (release): 0 while alive, else the mission time, theMission +0x60, less seal +3800): equal
  unless the seal's tick and the mission clock run at different rates. Done with zSeal (2026-12-10): hud_teammatenames.cpp:Tick calls GetTimeDead.
- The weapon menu closes itself after 5 s idle; equipment is limited to three items.
- Team names, the timer bar and the score box moved; the action icons' priority changed.

## Corrected on the way

None.
