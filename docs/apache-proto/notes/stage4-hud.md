# Stage 4: Apps/FTS/hud (SOCOM 2 prototype)

| part | files | state |
| --- | --- | --- |
| 1 | the layouts in `hud.h`; `hud_main`, `hud_linemap`, `hud_newhudmap`, `hud_mapcompass`, `hud_playermapitem`, `hud_claymoremapitem`, `hud_bombmapitem` | written and checked 2026-12-24 |
| 2 | `hud_actionbitmap`, `hud_bitmapreticule`, `hud_weaponsel`, `hud_weaponslot`, `hud_ingame_weaponsel`, `hud_ammo`, `hud_healthbar`, `hud_posebitmap` | see "Part 2" |
| 3 | `ordersmenu*`, `src/Apps/FTS/game/` | see its own note |
| 4 | `hud_objectives`, `hud_pausemenu`, `hud_scorepopup`, `hud_teamnames`, `hud_teammatenames`, `hud_spectatorinfo`, `hud_mpinfobox`, `hud_missioncams`, `hud_letterbox`, `hud_fader`, `hud_lensflare` | see "Part 4" |

# What the later parts owe

Every step stands in the source as `interim (part N)` at the place where the target has it. The functions around them are finished; a part replaces the marked lines.

**Part 2**
- `CAmmoDisplay` (`m_ammodisplay`): `Init` in `CHUD::Init`, `ReInit` in `ReInit_Uninit` and `ReInit_Init`, `On` and `Off` in `On`, `Off`, `ZoomOut`, `ZoomIn` and the two map switches, `SetTrans` and the set-up of each frame in
  `Tick`. `SetupAmmoCount` (0x4f5740) and `SetupFiremode` (0x4f59f0) are its functions in SOCOM 2. With that go: the weapon box, its texts, `m_firemode_icon`. The target's `Tick` sets the display up without an item too.
- `m_weaponexchange` (`CWeaponExchange`) in a network game: `Init`, `On`, `Off`, `ReInit_Uninit`, and `Tick(dT)` in place of `m_ingameweaponsel.HudTick`. `CWeaponSel::ResetSelectedIcon` in `Tick`.
- `PoseBitmap::ReInit` and `BitmapReticule::ReInit_Init` in `ReInit_Init`.
- `BitmapReticule::m_nvg_noise`: the constructor sets 64, `HudTick` (0x4d6a00) draws it. The script command `NVG_NOISE` writes it already.
- Constructors: `SlotList` clears `m_exchange` and `m_slots`, `CAmmoDisplay` clears `m_firemodetex`. Today nothing reads them.
- Callers of `ShowText`, `HideText`, `SetTextPos` (`ChangeReticule`, 0x4d4380), of `CHUD::SetRangeText` (`BitmapReticule::HudTick`) and of `C2DString::FormatTextInt` (`CWeaponSel::PlaceWeaponText`, 0x4d9570).
- The mark of `~BitmapReticule` (0x4d9290) in `hud.h`.

**Part 3** (its branch has most of it)
- `theOrdersMenu` (0x606ca0) for `m_ordermenu`. `Init`: `Setup(mode)`, `m_shutdown = true`, without a network the recogniser. `Tick`: `Tick(dT)` always, after the grenade bar and before the compass, then `HandlePad` when the menu's
  state is 0 or 2. `ReInit_Init`: `ReInit_Init()`. `ReInit_Uninit`: `Disable(false)`, `m_shutdown = true`, and `ReInit_Uninit()` last. `~CHUD`: `Clear()` after the action icons, then the recogniser's end.
- The lens effects around the map. `SwitchMapToFullScreen` (0x4cb5d0): `Apply_LensEffects(false)` only while the effects are no anims (0x4b4950), then `SuspendLensEffects(4)`, `SeeFarther(false, 0.0f)`.
  `SwitchToCompassMap` (0x4cb320): with lens effects that are anims the whole night block is skipped (0x4cb384; the test stands again before each `Apply_LensEffects`, 0x4cb3d8 and 0x4cb434); in the block `SetLensEffect(3)` after the tint of the night vision, `SetLensEffect(4)` after the other; then always `ResumeLensEffects(4)`, `RestoreSeeFarther()`.
- `ResetZoom` (0x4b58e0) in `~CHUD` and `ReInit_Init`.

**Part 4**
- `m_infobox` (`CMPInfoBox`), `m_spectatorinfo` (`CSpectatorInfo`): `Init`, `ReInit_Init`, `ReInit_Uninit`, `On`, `Off`, `Tick`. The two radio pictures are members of `m_infobox` in SOCOM 2. `CHealthBar`'s constructor sets +0x18 to -1 and clears +0x1c
  to +0x28 and +0x1b8 to +0x1c8, and its bitmaps start without a texture.
- `m_lensflares` (`CLensFlareManager`): `Init` first in `CHUD::Init`, `Release` in `ReleaseHUD`, `ReInit_Uninit`, `ReInit_Init`, `PreDITick`; `CHUD::PostDITick` is empty then. `m_LensFlareFade` goes.
- The team-mate names: made in every game, early in `CHUD::Init`; `ReInit` in `ReInit_Init`; ticked and shown without a network too. The class is `CMPTeammateNames`, eight names.
- **The names' positions divided by 16** (below): `CTeamMateNames::Tick` (0x4e6890) must go on passing pixels, as it does in the target.
- `CZPauseTest::ReInit` in `ReInit_Init`; the mark of `~CZPauseTest` (0x4c6720) in `hud.h`. `hudTickScorePopup(pad, menustate, dT)` (0x4bc200; 0x4eb680 uses all three).

**Apps/FTS/state** (`st_core.cpp`)
- The HUD has three draw phases in SOCOM 2 (0x4b1814, 0x4b1870, 0x4b18bc), each with a texture buffer of its own; our state draws two. The elements of phase 1 are therefore put into the first or the last (`HUD_PHASE_MIDDLE` in
  `hud_main.cpp`). When the state draws three, that constant becomes 1.
- It still calls `m_mapcompass.Draw`, which is empty.

# Part 1

Map rows: 193 functions (128 deviating, 31 new, 13 removed, 21 exact), 460 data rows. Written 2026-12-24.

Second agent (part 1, 2026-12-24): no fault in the behaviour. It read `CHUD`, the map, the lines, the compass and the marks beside the target, ran the tests with fresh seeds (32, 9, 12 and 41 functions; only
the differences named here) and compared the layouts of the classes of parts 2 and 4 that part 1 made. Of the 47 scenes of the line map's `Tick` left out, 23 are the target's own loop without an end (ours ends) and 24
ended before the comparison began and say nothing. Corrected after it: the text buffer of `UpdateKilledByText` (256 bytes, 0x4bc590), the comments of the grenade bar, two lines of the lists above.
Read by run only: `TickRegions`, `SetupPolygon`, `TickPolyline`, `Clip`, `TickFullScreenAnims`, `GetScrollPermissions`, `CalcNewMatrix`, the map's `Draw`, `PauseGame`. Not checked: `FormatTextInt`, the most of `~CHUD`.

To look at in the first boot: the compass is one element with the phase -1, so its texture library decides the phase of the marks too (SOCOM 1 drew it after HUDSETSMALL): do the marks show their pictures with SOCOM 1's
data? And `m_visible` is set by `Init` and the scripts' HUD_ON and HUD_OFF only, not by `ReInit_Init`: a mission restarted after a HUD_OFF without its HUD_ON has no HUD, in the target too.

Every function was read in the instructions of `s2_proto.elf`, then run against our compiled source (see "Checks"). Ghidra read-only. Addresses are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**`CHUD`** (0x1a000 bytes). It has no member for the orders menu. The map is a pointer (+0x110e0), made without a network only; in a network game there is no map at all. New: six lines of text for a dead player or a spectator, the range at
the reticule, the message line, the ammo display, the weapon exchange, the info boxes, the lens flares' manager. The scripts' `HUD_ON` and `HUD_OFF` switch a bit of its own (`m_visible`), which the drawing asks.

**Dead players and spectators.** `Tick` (0x4bb3e0) puts the six lines together in four functions: while watching a team mate (0x4bcfb0), in the own view (0x4bc970), killed by whom without a network (0x4bc590), as a spectator (0x4bc320). They fade out
after 20 seconds. A spectator's HUD shows the names, the info boxes and the messages only.

**Messages.** `Tick` takes the mission's ring of messages into the message queue and asks `ftsTickKeyboard` for the line in which a player types. A round begins with "STARTING ROUND %d OF %d" or "PLAYING TIEBREAKER ROUND".

**Texts** come by message number in the chosen language, at scale 0.9, in the font "font_text_01". The clock and the count of players of a network game stand elsewhere. The zoom is shown from 1.01 on (was 1.5).

**The compass** (`MapCompass`). 36 kinds of marks (were 34): 8 "who is talking", 9 the hostile one, so ABLE is 10, BRAVO 11 and the letters 12 to 35. It turns with the camera's body, not the player's. The mark "WhoIsTalking" goes to the speaker on the own channel.
In a network game most marks show at any distance. The compass is an element of the HUD now, `Draw` is empty.

**The map.** Its button comes from the player's configuration ("TACMAP"). No hash marks at the edge. The grid is brighter, the arrows for scrolling go up to full brightness and faster. It scrolls 24 a tick (was 20). `gopt.doRadar` is no longer asked: there is the
full map only. Steps that `UpdateExplosives` had in place are functions now: `FindClaymoreItem`, `FindMPBombItem`, `AddMPBombItem`, `RemoveItem`.

**The lines on the map.** Lines wider than 1 are one polyline through the cells (`TickPolyline`, 0x4cfbd0). The pen keeps its start point (`MoveTo` 0x4d06e0, `LineTo` 0x4d0ae0): a cell off the map leaves it where it was. A distant map has 0.3 of the opacity (was a quarter).
Names are 0.9 large (was 0.8), and after a name was moved the search goes on with the next one (was: from the start).

**Gone:** `CZHashLines` and what draws it; `TickCompassMap` (in place in `HudTick`); `SetupFiremode`, `SetupAmmoCount` of `CHUD` (the ammo display's); `~CLensFlareSaturate`. Each has a mark that says where its work is.

## Guesses

- `CHUD`: `m_piggyback_text`, `m_piggyback_time`, `m_piggyback_seal`, `m_piggyback_cam`, `m_retrangetext`, `m_visible`; the constants for places of texts.
- The parameters of `ShowText`, `HideText`, `SetTextPos`: they are known from this side only.
- The names of the enumeration of the compass marks, after SOCOM 1's texts. `g_`-names of three statics of the map (0x558c44, 0x558c48, 0x558c4c).
- Which class a member belongs to in the parts' classes, where only `CHUD` touches it: marked in `hud.h`.

## Quirks kept

- The places of names on the map and the test for overlapping names are divided by 16 a second time (0x4cea6c, 0x4ceb90, 0x4e6f88, 0x4e6f94), although they are pixels since SOCOM 2. Names that overlap are mostly not recognised; one that is moved lands at (x / 16, y / 16 + 3).
  Both halves are in, as in the target.
- `~CHUD` drops the text list "HudCommon"; the list that was loaded is "HudC". It stays loaded.
- A player's mark 8 takes its colour from behind the table: in the target two zeros and the letters of a text. Black here.
- `CZLineMap::TickAnchors` has no test for more than 36 marks; no caller can pass more kinds than 36. Under `SOCOM_PORT` the type is limited.
- `SetViewCone` gets the range of a seal's sight and does not use it: every cone is 400 long at scale 1.
- The target never leaves `TickWayPoints` when a name above the screen (y < 3) would be moved to where it is already (22 of 240 random scenes). Under `SOCOM_PORT` ours goes on with the next name there.
- `m_newmap` is asked for by the network flag, not by the pointer (`CMission::Close`, `CHUD::Tick`), as in the target. If the flag went off while a network game's HUD stands, the pointer would be NULL.

## Where the source stands apart

- **SELECT opens the map as well** (`SelectFalling`, `hud_newhudmap.cpp`, interim). SOCOM 1's `controller.rdr` has no "TACMAP", so with its data no button would. The step goes when SOCOM 2's data is loaded, where "TACMAP" lies on Select.
- `ftsTickKeyboard` (0x23d740) is zFTS part 2's; it is declared where `CHUD::Tick` calls it until its header has it.
- The members that go with the other parts stand behind the last of the target's in `CHUD`, so all others have the target's order.
- 0x4b4950 is paired as `GetMenuState__9CSealCtrlFv` in the map. It answers a word of the lens effects (0x558bdc). The map is unchanged.
- Seven data rows that the map calls removed, though the object is the same and the map has no row for its new address: `boxFallback` 0x47c4c0, `ld$2688` 0x47c958, `g_fShowTime` 0x48d058, `g_anchor_faderate` 0x48d068,
  `scalar_def` 0x48d080, `fArrowPulseTime` 0x48e98c, `transp_delta` 0x48e9b4 (release). Their marks give the new address; `srcmarks.py` reports them.
- It also reports `SetupFiremode` and `newstr` in `hud_main.cpp`, which stand until part 2 takes them out.
- `0x558be0` (200.0) belongs to `CameraZoom::HandleNewZoom`, not to the HUD.

## What needs SOCOM 2's data

SOCOM 1's data is loaded today; what is missing leaves an empty picture or text and stops nothing.
- Textures `hud_talk.tif`, `small_compass.tif` (the hostile mark takes the bomb's picture without it), `font_text_01.tif`; the font "font_text_01"; the sounds ".TCM_SELECT", ".TCM_SLIDE" of the map.
- The text list "HudC"; the texts 0xec46, 0xec4f, 0xec50 to 0xec56 show "(UNLOCALIZED)".
- "TACMAP" in `controller.rdr` (above).

## Settled from other notes

- `stage4-zSeal.md` and `stage4-zFTS.md`: the kinds of a compass mark from 8 on, in the pictures, the map, `CreateHostageAnchor`, `InitAiBrain`, `CreateCompassNavPoints`, all together; the hostile mark and "WhoIsTalking" are shown.
- `stage4-zFTS.md`: the reader of the message ring in `CHUD::Tick`; the message line is made, ticked, switched and fed; the objectives' list is reached through the pointer. Part 2's two points: `ftsTickKeyboard`, the TACMAP button.
- `stage4-zTwoD.md`, `stage4-zUI.md`: the two positions divided by 16; `SetGlyphOffsetY1`, `SetGlyphOffsetY2`; the font; `FormatTextInt` (0x4c0b50); `Add_Message` in `ReInit_Init`.
- `stage4-zNode.md`: the lens colours with four components in `hud_newhudmap.cpp`. `stage4-zLobby.md`: `ComeFromLan` in `CHUD::Tick`.

## Touched outside

Behaviour as the target's or unchanged:
- `fts_mission.cpp`: `m_visible`, `m_nvg_noise` in the reticule, the kinds of marks, the map's pointer. `seal.cpp`, `seal_ai.cpp`: the kinds of marks. `ztwod.h`: the declaration of `FormatTextInt`.
- `hud_actionbitmap.cpp`, `hud_pausemenu.cpp`: the map's pointer, with a test for NULL. `hud_teammatenames.cpp`: `WordIntersectionTest` (0x4e6f50), with its mark.
- Test hooks: `win/hook_win.cpp` line 1088 uses the map as an object and no longer compiles. `hudmp/hook_hudmp.cpp` and `win/hook_win.cpp` line 561 use `m_LensFlareFade` and `m_teamMateNames`, which still stand; they break with part 4.

## Checks

Both sides run in an emulator of the instructions, the target's bytes and our compiled objects, with the same random scenes; compared are the return value, every member, the calls with their arguments, and the elements added to the HUD. Raw words, no tolerance.

- **Constructors** on memory filled with two patterns: of `CHUD`'s 2518 values 11 differ, all of parts 2 and 4 (above); 184 are set by neither side, nothing of part 1 reads one before writing it. `CZNewHudMap`: 155 values, 13 set by neither.
- **`hud_main`**: 32 functions, 9 to 400 scenes each, 0 differ but for `UpdateZoomText` (22 of 300). `Tick` 968 of 973 instructions, `Init` 980 of 986. For a zoom that is no number the conversion to text of the two libraries differs ("nan"), nothing else.
  Not run: `~CHUD` and `FormatTextInt`, read only.
- **Compass**: 9 functions, 0 differ, every instruction run. **Lines**: 12 functions, 18 to 320 scenes, 0 differ but for one end point by 1 in the last place. Not covered: conversions of cell numbers of 2^31 and more, which 13 bits cannot hold.
- **Map and its marks**: 41 functions, 2 to 600 scenes. `HandleScrolling` 3 of 240, `TickFullScreenMap` 2 of 600: the centre by 1 in the last place, the order of a sum. `TickSealCone` 1 of 480: the colour of mark 8 (quirk).
- **Controls**: single instructions altered, same scenes, 12 or more for each. `hud_main` 3270 altered, 380 unnoticed; compass 930 and 130 (72 of them the address of the texture list, compared by name); lines 1690 and 165; map 2560 and 285. Each unnoticed one was looked at. The kinds: calls and members left out as interim; flags "done once" of
  statics whose value is the same again; components y of places on a flat map; constants that hold the value already in the register; vtables, names and the giving back of memory in constructors and destructors; an empty list's pointer; the depth layer of a place that nothing reads.
  About 1800 of the altered ones were noticed by an exception only, which does not count as noticed.
- **Replaced on both sides, so not tested here**: the elements of zTwoD, the objective list, the pause menu, the action icons, reticule, weapon menus, names, score pop-up and cameras of parts 2 and 4, the orders menu, `CCtrlrConfigs`, `CSealCtrl`, the kit's lens effects, sounds, textures,
  `CAiMap`'s cells, the texts' lists, `ftsTickKeyboard`, `atan2f`, the vector unit's matrix functions. The interim calls named above were left out of the target's log. The pad's SELECT was kept at rest, because only ours takes it.
- Compile sweeps, fail 0: `Apps` 39 units, `zCamera` 4, `zNode` 12, `zSeal` 31, `zFTS` 19; for the header of zTwoD also `zTwoD` 9, `zNetwork` 4, `zUI` 10, `zGame` 3, `zInput` 4, `zUtil` 9.
- `literals.py`: 1129 literals with their word, 0 off. The texts of every function compared by content (`strcmp.py`).
- `srcmarks.py --lane apache-proto --check Apps/FTS/hud` with a row for the module: of the files of part 1 only the rows named above. `--all` for both lanes: exit 0.
- `guard provider`, `audit docblocks`, `audit source-trace`, `audit docs --strict`: pass.

## Open points

- The map's class and the line map were not seen in the running game: the branch links only with zFTS part 2 joined.
- `CCtrlrConfigs`' button list has 13 entries in SOCOM 2 (the last is TACMAP). Before zFTS part 2 it has 12 here, and the map's button is read behind it.
