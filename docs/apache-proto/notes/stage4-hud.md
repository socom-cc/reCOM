# Stage 4: Apps/FTS/hud (SOCOM 2 prototype)

| part | files | state |
| --- | --- | --- |
| 1 | the layouts in `hud.h`; `hud_main`, `hud_linemap`, `hud_newhudmap`, `hud_mapcompass`, `hud_playermapitem`, `hud_claymoremapitem`, `hud_bombmapitem` | written and checked 2026-12-24 |
| 2 | `hud_actionbitmap`, `hud_bitmapreticule`, `hud_weaponsel`, `hud_weaponslot`, `hud_ingame_weaponsel`, `hud_ammo`, `hud_healthbar`, `hud_posebitmap` | written and checked 2026-12-25 |
| 3 | `ordersmenu*`; `src/Apps/FTS/game/` has a note of its own, `stage4-game.md` | written and checked 2026-12-24 |
| 4 | `hud_objectives`, `hud_pausemenu`, `hud_scorepopup`, `hud_teamnames`, `hud_teammatenames`, `hud_spectatorinfo`, `hud_mpinfobox`, `hud_missioncams`, `hud_letterbox`, `hud_fader`, `hud_lensflare` | written and checked 2026-12-24 |

# What the later parts owe

Every open step stands in the source as `interim (part N)` at the place where the target has it. The functions around them are finished; a part replaces the marked lines.

**Part 2** is in: every step of it in `hud_main.cpp` is the target's (see "Part 2").

**Part 3** is in, with the lens effects around the map: `SwitchMapToFullScreen` and `SwitchToCompassMap` have the target's calls (`SuspendLensEffects(4)`, `ResumeLensEffects(4)`), `ResetZoom` stands in `ReInit_Init` (0x4be630) and `~CHUD`
(0x4bea78). `ResumeLensEffects` flips its bit (0x4b49e0): the map's `ReInit` resumes without a suspend before it, and only the `ResetZoom` after it gives the effects back.

**Part 4** is in: nothing of it is owed any more.

**Apps/FTS/state** (`st_core.cpp`)
- Done: the state draws the three phases (0x4b1814, 0x4b1870, 0x4b18bc). The elements of the middle one go into it when the data has a library for its texture buffer, SOCOM 1's data has none: `hud_middle_phase` in `hud_main.cpp`.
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
- Data rows that the map called removed though the object lives on, settled at the join (`settled-data.tsv`): `g_fShowTime`, `transp_delta`, `g_anchor_faderate`, `scalar_def`, `dist_reject` and the three `anchor_dist_scalar`. `boxFallback`, `ld` and `fArrowPulseTime` are named at their new addresses.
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

# Part 2

Map rows: 162 functions (66 deviating, 69 new, 24 removed, 3 exact), 580 data rows. Written 2026-12-24.

Second agent (part 2, 2026-12-25): no difference in behaviour from the target; 126 runs with fresh seeds, 7513 cases, the only differences the missing owner in `UpdateSelectedIcon` and the endless `GetNextCategory` (below). Not compared: the whole order of `CHUD::Init`, the rest of `CHUD::Tick`, the members' destruction in `~CHUD`. Nothing was played.

Every function was read in the instructions of `s2_proto.elf`, then run against our compiled source (see "Checks"). Ghidra read-only. Addresses are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The reticule** (`BitmapReticule`). The kinds have other numbers and pictures (`Init` 0x4d7a80, `ChangeReticule` 0x4d4380): 3 the rocket launcher with four corner pictures, 6 the scope (its outer part and its cross are two pictures
now), 7 the binoculars with two pictures a side, 8 the night vision, 9 the laser designator. The range stands at the reticule for the scope, the binoculars and the night vision. New: a bar for the reload of a turret (0x4d3db0), the
noise of the night vision (another picture every frame), a health bar for a friend or an escortee under the reticule. The grenade gauge is a disc that fills from its middle line up and down (0x4d3fd0). `UpdateColor` (0x4d6000) looks
at the item in hand first: without ammunition nothing is told; C4 is green where it can be put on (distance squared below 396). A seal counts within 320 only, 500 with the scope. The X of a miss fades in and out.

**The health bar** (`CHealthBar`, new, `hud_healthbar.cpp`): the health, what is lost, and the last loss in a colour of its own, which waits 0.6 s and then shrinks. A spectator's bar is grey. One stands in the reticule; the other is
`CMPInfoBox`'s (part 4).

**The stance** (`PoseBitmap`): the word comes from the lists of texts, is smaller, and stands at another place in a network game (`SetStanceText`, 0x4e1f40).

**The ammunition box** (`CAmmoDisplay`, new, `hud_ammo.cpp`): count, magazines, and the fire mode as pictures of a round: one, three for a burst, four for automatic fire; the mode's name is gone. SOCOM 1 had it in `CHUD`;
`SetupAmmoCount` and `SetupFiremode` are its functions now.

**The action pictures** (`CZActionBitmap`, `CActionTxtrMachine`): 22 actions (were 18); new are placing C4, manning and leaving a turret, and the victory dance. Every icon pulses in the colours of its set, grey when the reticule's
action is not for the seal's team. The bomb to drop has a picture of its own. The display of the voice recogniser is gone.

**The weapon selector** (`CWeaponSel`): the strip has two edges and is 160 wide, one highlight without a picture stands for four, Triangle closes it, a select asks `CZSealBody::CanChangeItem`. The steps of its states are functions.
New: after a hot swap the item's picture shows for a moment without the menu (`UpdateSelectedIcon` 0x4da320, `UpdateTransparency` 0x4da140). It stays shut for a seal on a turret.

**The weapon exchange** (`CWeaponExchange`, new, `hud_weaponslot.cpp`) takes the place of SOCOM 1's menu of a dead player (`CInGameWeaponSel`): five lines with the weapons of the next life, each stepped through by type and by weapon
(`CWeaponPicker`). A mission's valves `Enable_<weapon>` say by bits which side may take it (1 SEALs, 8 terrorists); C4 may be locked (16, 32). `CInGameWeaponSel` is still made and ticked by nothing: no function opens it.

**Gone:** 24 functions, 22 of them of `CInGameWeaponSel`. Each has a mark that says where its work is.

## Guesses

- Every member's name in `CAmmoDisplay`, `CHealthBar`, `CWeaponExchange`, `CWeaponPicker`, `SlotList`, `SelectedSlot`, `CategorySlot`; the classes and their functions have accepted names.
- `BitmapReticule`: `m_scopereticule`, `m_nvgnoise`, `m_nvgnoiseTex`, `m_nvg_noise`, `m_healthbar`, the five of the mounted weapon's reload, the colours of the gauge and of an empty weapon. `CActionTxtr::m_colorset`. The constants for
  places.
- `C2DBitmap::GetColor` (0x364a20): the map pairs its eight bytes with `CMatrix::GetTranslate`. `CWeaponPicker::On`, `Off`, `CWeaponExchange::FindSlot`, `RestoreSlot`: inline in the target, no symbol.

## Quirks kept

- Reticule: the seal's health bar is not switched off when the reticule goes from a team mate to an enemy. The scope's cross stays on in the binoculars' kind. The size of kind 3's picture is multiplied by 0.7 and divided again each
  frame. `UpdateAccuracy` reads past its table for the types 4 to 8 before it leaves. `m_maxval_frac` is not set by the constructor.
- `PoseBitmap::Clear` takes the text out of the element and `ReInit` does not put it back.
- `CHealthBar` can flash, nobody asks it to.
- Selector: `m_curcolor` pulses and nothing shows it. With the menu open, the item that waits for a swap takes the picture of line 1.
- Exchange: line 2 is asked for where line 3 is meant (`SetSlotWeapon`). The picker's third colour is the y of the second (y, y, z). `Open` calls `On` before the state is set, so that call does nothing. The picker asks for a weapon by
  its place and drops the answer.
- `CHUD::Init` calls `ZoomOut` before `CAmmoDisplay::Init`.

## Where the source stands apart

Under `SOCOM_PORT`, where the target reads or writes through NULL or does not end:
- `CAmmoDisplay` without a kit shows 0/0. `ChangeReticule` without the HUD's owner; `UpdateSelectedIcon` without the owner.
- Exchange: an empty line in the picker, in `ApplyWeapons` (it becomes "no weapon", so that lines and weapons keep their numbers) and in the third line of the F2000; a launcher's ammunition line that was changed (the target writes in
  front of the first line).
- For the texts 0xec40 and 0xec41 and the pictures of the turret, the scope and the rocket launcher, marked `interim (SOCOM 2's data)`: what SOCOM 1 has stands in until its data is there.
- The elements of the middle phase go into it by `hud_middle_phase`, as part 1 has it; `CAmmoDisplay` asks after `firemode.tif`'s library.

Kept, not guarded: `GetNextWeapon` does not end when it starts outside the list and nothing can be taken; `StepSlot` does not end when no line can be exchanged. By the second agent's reading our tree reaches neither.

Guarded in the port (`SOCOM_PORT`): `GetNextCategory` (0x4f9d30) goes from the pistols to the pistols (0x4f9e60) and calls itself without end (0x4fa038) when the player's side may take none; a network game's exchange can reach that with SOCOM 1's valves. The port answers `EQUIP_NONE`, all types.

As in the target: a selector opened while the hot-swap picture fades can miss the chosen picture until the next scroll (`UpdateTransparency` switches `m_weaponicon[1]` off).

## What needs SOCOM 2's data

Without it a picture or a word is missing, nothing stops; the reticule, the ammunition, the health and the change of weapons work with SOCOM 1's data.
- Reticule: `ret_rocket_01.tif`, `ret_rocket_02.tif`, `ret_scope_01.tif`, `ret_scope_02.tif`, `noise50.tif`. SOCOM 1's `ret_scope.tif` stands in for the scope.
- Actions: `action_drop_MP_bomb.tif`, `action_mount_turret.tif`, `action_dismount_turret.tif`, `action_place_c4.tif`, `action_victory_dance.tif`; the texts 0xec40, 0xec41.
- Selector and exchange: `hud_arrow_off2.tif`; the sounds ".TCM_SELECT", ".TCM_SLIDE"; the texts 0xec42, 0xec43, 0xec6d, 0xec6e; the bits in the missions' `Enable_<weapon>` valves. A valve of SOCOM 1 that is 1 allows the SEALs only.

## Settled from other notes

- `stage4-zSeal.md`: the numbers of the reticules (7 and 9 are the binoculars and the designator again), `UpdateColor`'s target with the scope and C4, the reader of the reload timer, the actions 18 to 21.
- `stage4-zFTS.md`: the noise of `NVG_NOISE` is drawn. `stage4-zVisual.md`: `m_lensTintByDistance` has a writer. `stage4-zNetwork.md`: `hud_actionbitmap.cpp` uses no voice class any more.
- Part 1's list for part 2: every step is in, and `HUD_PHASE_MIDDLE` is gone. Part 3's: the two local words in `hud_actionbitmap.cpp` are gone.

## Touched outside

- `hud_main.cpp` (part 1): the interim steps of part 2 replaced by the target's; the release's weapon box, texts and fire mode out of `Init`; `SetupFiremode` and `newstr` marked removed; `hud_middle_phase` no longer static. One fault
  corrected: `CHUD::Tick` asks `CZPersonaState::IsSpectator` for the camera's seal (0x4bb6a4 passes it to 0x239e00); ours asked for the own player.
- `hud.h`: of part 2's classes only, and in `CHUD` `m_firemode_icon`, `SetupFiremode`, `SetupAmmoCount` out.
- `ztwod.h`: `C2DBitmap::GetColor`, `PoseBitmap::ReInit`, `SetStanceText`, four friends of `C2DBitmap`. `zvis.h`, `vis_main.cpp`: comments of `m_lensTintByDistance`. `seal_env.cpp`: a mark for `DrawAutoReticle`.

## The map

Not changed; what cannot be right:
- 0x364a20 is `C2DBitmap`'s colour, not `CMatrix::GetTranslate`. 0x4f8da0 is `SelectedSlot::SetColor`, not `C2DString::SetFadeTimeMaxMin` (equal bytes).
- 0x4dc5d0 (`AfterOpenFirst`) takes the time and does the whole step of state 1. 0x4f5740 (`SetupAmmoCount`) has no parameter.
- 0x558ca0 lies inside the row of 0x558c9c (`base_trans`), 0x558d50 inside that of `posWeaponTakenStr`, 0x559f44 inside that of `BOMBTIMER_IMAGE_WIDTH`.

## Checks

The target's instructions and our compiled source on the same random scenes; compared are the answer, the calls with their arguments, every member and the file-level variables, raw words.

- 119 functions of the files, 6 to 500 scenes each, and sequences of 30 to 120 frames for the reticule, the health bar, the ammunition box, the action pictures, the selector and the exchange. 0 differ but for the ones below. No
  tolerance. Only read: the files' static initialisers, `CWeaponSel::Draw` (two instructions into `C2D::Draw`), the destructors that the compiler makes, except the reticule's and the ammunition box's.
  - `UpdateSelectedIcon`, 7 of 150: no owner of the HUD, the target reads near address 0, ours stops there. `BitmapReticule::HudTick`, 1 of 300: no seal in hand, both sides read near address 0, at different instructions.
  - `CWeaponPicker::HandlePad`, 1 of 300, and `SlotList::GetNextCategory`, 1 of 204: neither side ends (above).
  - The exchange: `ApplyWeapons`, `RefreshDisplay`, `ClearSlot`, `SetSlotWeapon` and sequences where the target dies at an empty line and ours has its guard; compared up to there.
- Constructors on memory filled with two patterns. Set by neither side, and written before ours reads it: `m_maxval_frac` of the reticule (`SetGBarVal`), `CActionTxtr::m_colorset` (`Init`), `m_state`, `m_replaced`, `m_replaced2` and
  the picker's numbers of the exchange (`Init`, `Open`), the places, pictures and sounds of `CInGameWeaponSel` (`Init`). In `C2DString`, SOCOM 2's constructor leaves the line and fade numbers; ours clears `m_msg_id` and
  `m_locale_changes` too.
- Part 1's test of `CHUD`, with this part's elements counted: 25 functions, 0 differ but the zoom that is no number (part 1). `Tick` 968 of 973 instructions, `Init` 980 of 986.
- Not reached: a picture that is missing where another test has found it (`Init` 0x4d7ed0 and twelve like it, `ChangeReticule` 0x4d50c4 and seven, `SetGBarVal` 0x4d401c to 0x4d404c); tests of a member's address for NULL; a HUD without
  an owner where the target has read him before; the exchange in a state above 3 (`Tick` 0x4fcbdc); conversions of numbers of 2^31 and more; `HEALTHBAR_FLASH` false.
- Controls: 10696 single instructions of the target altered, one at a time, with the seeds of the runs above (and the emulated stack filled anew before each run): 984 unnoticed, 2257 noticed by an exception only, which does not count,
  114 not tried for time (the longest functions).
  Altered and unnoticed: reticule 2793, 276; stance 172, 24; health bar 281, 20; ammunition box 354, 38; old respawn menu 662, 101; action pictures 2067, 192; exchange 2148, 152; selector 2219, 181.
  Each unnoticed one was looked at. The kinds:
  - addresses: of a member, off by one byte and still inside the same object; of a list's iterator on the stack; of the one weapon list and the one texture list; the constructors, destructors and vtables of members (what is freed is
    read, not compared)
  - the other flags of a byte of which one flag is compared (0x4d6eb8)
  - neighbours with the same value: the three parts of a grey, 200 and 200, 2 and 2, the icon's and the name's offsets, places both 0 after the constructor
  - a place or a text that a later call in the same function replaces
  - stores of what is there already: off after off, white over white, the constructor's texture coordinates, a texture word just copied from the word beside it, the flags of static objects and what they guard
  - loops one step longer over a list that has ended, or over lines that are on already; a buffer cleared before a text is written into it; the last bit of a limit
  - a text's length asked and dropped (0x428188); the last argument 1 of `Load` where the text is looked up in no list; a game type that is none (0x4d6544)
  Holes that the controls showed were closed, and the tests run again without a new difference: the pictures of the ammunition box, of the picker's lines and of the selector had no textures, so their places were not compared; the
  number in the range text was always 0; the kit's flag for a blocked reticule was not compared.
- Replaced on both sides, so not tested here: `C2DString::UpdatePos`, `CLocale`, the heap, the texture lists, `sprintf`, `CHUD::GetHUDOwner` and `Add2D`, the kit's questions, `CZSealBody`'s and `CSealCtrl`'s functions, `CZWeapon`'s
  timers, `CTargetList::FindTarget`, `CValve`, `CZWeaponList`, `CCharacterType::GetWeaponByIndex`, `CCharacterWeap::SetupCharacterWeapon`, `CCharacterWeapList::AddWeapon`, `CPickup`, `CNodeAction::GetUIString`, sounds,
  `CCtrlrConfigs::GetButtonState`, `CPad::SetButtonState`, `CZNetGame::OnTerrTeam`, `CZPersonaState::IsSpectator`, `rand`.
- Compile sweeps, fail 0: `Apps/FTS` 52 units; for `hud.h`, `ztwod.h` and `zvis.h` every other directory that includes one of them: `zTwoD` 9, `zSeal` 31, `zFTS` 19, `zVisual` 6, `zAI` 15, `zAnim` 9, `zNode` 12, `zUI` 10, `zWeapon` 9,
  `zCamera` 4, `zCharacter` 1, `zEntity` 5, `zGame` 3, `zInput` 4, `zSound` 8, `zVehicle` 3, `zNetwork` 4, `zLobby` 13, `zParticle` 4, `zRender` 3, `zSystem` 6, `zUtil` 9, `zBody` 2, `zGrid` 4.
- `literals.py`: 1195 literals with their word, 0 off. `diff4.py` and `strcmp.py` for each function marked "compiler only": members, slots and statics moved, nothing else.
- `srcmarks.py --lane apache-proto --check Apps/FTS/hud` with a row for the module: of the files of part 2 only the four functions of the radio pictures (part 4). `--all` for both lanes: exit 0. `guard provider`, `audit docblocks`,
  `audit source-trace`, `audit docs --strict`: pass.
- Not run in PCSX2 or on a console.

## Open points

- Test hooks: `hudmp/hook_hudmp.cpp` drives `m_weaponexchange` since the join. `kit/hook_kit.cpp` prints `m_rettype`, whose numbers have other meanings (7 the binoculars, 8 the night vision, 9 the designator).
- Not seen in the running game.

# Part 3: the menu of orders

Files: `src/Apps/FTS/hud/ordersmenu.h`, `ordersmenu.cpp`, `ordersmenu_actions.cpp`, `ordersmenu_cache.cpp`, `ordersmenu_draw.cpp`, `ordersmenu_input.cpp`,
`ordersmenu_item.cpp`, `ordersmenu_setup.cpp`, `ordersmenu_sound.cpp`, all new. 109 new functions. SOCOM 1's menu (`game/orders.cpp`) is gone; what became of the
rest of `Apps/FTS/game` stands in `stage4-game.md`. Written 2026-12-24.

Second agent (part 3 and `Apps/FTS/game`, 2026-12-24): no fault in the menu. All of its functions for ticking, the pad, talking, the path, building and clearing and every order's test and execution read beside the target; the 71 constant
calls of `AddCommandItem` and the 52 constant records of `BuildCommandTables` compared by a program; most of the author's tests run again with other seeds (t5, t6, t6c, t6d not). Read by run only: the drawing but `LayoutColumn`.
Doubtful, as in the target: `Clear` (0x4f50c0) resets neither `m_path` nor `m_state`: if the HUD goes while the menu is open, the next `Setup` begins with the old path.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then compared by an emulated R5900 (see Checks). Addresses are SOCOM 2's.

## What it is

**One object outside the HUD**, `theOrdersMenu` (0x606ca0), a tree of `OrdersMenuItem`. An item is a vector of its children, three pictures and two texts, and
points to a `CommandRecord`: a name, a function that gives the order and one that says whether the item is hidden now, each with a number. Two `CommandCache`
hold the records, one for the network game and one for the single player, filled once by `BuildCommandTables` (0x4f29a0) from `OrdersMenu::Init`.

**`Setup`** (0x4f1160), called by `CHUD::Init`, builds the tree for one of three modes. Single player: a unit (TEAM, ABLE, BRAVO and the hostages' and
turncoats'), under it its orders, under them the places or things. Network game: the node actions, tactical orders, taunts, messages, teammates (vote, mute), radio channels.
Spectator: the radio. The node actions are collected anew at each `ReInit_Init` (`BuildNodeActionItems`).

**The buttons** (`HandlePad`). A press of the menu button opens it; let go, or cross, takes the item: its order, or a step into its children. Triangle steps back, up and down
choose. Held for 0.3 s in a network game it opens the voice channel instead; held in single player the recognition listens without the picture.
The second weapon button may talk too (`bSwapWeapon2Talks`). `m_open_orders`, set by the action button at a node, opens the menu at the word `tcm` of `mission.rdr`.
`OnRecoCmd` goes down the tree by a spoken word.

**The picture**: up to eight columns side by side, each sliding in from the left; a given order blinks for a second (speed 12). Hidden items take no row.

## Who drives it

`CMission::Init`: `Init`. `CHUD::Init`: `Setup`, `m_shutdown`, `recoInit2`. `CHUD::Tick`: `Tick` always, `HandlePad` while the pad is the game's or the menu's. `CHUD::ReInit_Init`,
`ReInit_Uninit`, `~CHUD`: `ReInit_Init`; `Disable`, `m_shutdown`, `ReInit_Uninit`; `Clear`, `recoUnInit`. `OpenPauseMenu`: `Disable` (interim, part 4 has the rest of that function).
The lines in `hud_main.cpp` stand in part 1's functions.

`m_shutdown`: the next `OrdersMenu::Tick` with a dead player shuts the menu (0x4f4744 to 0x4f4758).

## Guesses

- The members' names of all classes, the callback's type `ORDER_CALLBACK`, `ORDERS_MODE`, `ORDERS_STATE`, the sounds' numbers, and all file-level names (`g_` + Hungarian).
- The byte 0x559e28 makes `CHUD::Init` take the network's mode (0x4bdfa8 to 0x4bdfb4); nothing sets it. It is only named in a comment.
- Helpers for what the target has inline: `AddTeamCommand`, `AddTargets`, `GetLabel`, the picture of a file that may be missing.

## Quirks of the target kept in the source

- `HandlePadClosed` asks for a network game in one owner test and for none in the other.
- `ActExecVoteAll` sends the own id, not the teammate's. `ActTestPlayer` counts spectators, `SelectPlayer` does not.
- `SlideColumn` spreads the columns by the place, not by the way gone.
- `SetLabel` copies into 128 bytes; a longest text above 127 would leave them. No caller asks for more than 18.
- `m_unknown_72c` and `m_unknown_d98` are set and never read.
- `ActTestNodeAction` and `ActExecNodeAction` read the current item before they test the player; ours after: no difference but for a NULL.
- `RemoveChild` stores to address 12 when its item is not there: left out in the port.
- `LayoutHelpBox` and `HandlePadOpen` use the current item untested; it is NULL only in an empty menu. `Setup` always leaves one item.
- The entity list is walked without a test for NULL, as everywhere.

## Where the source stands apart from the map

- `g_mpCache` and `g_spCache` (rows of `ordersmenu_setup.cpp`) and `theOrdersMenu` (a row of `hud_main.cpp`) are defined in `ordersmenu.cpp`, whose initialiser builds them.
- `srcmarks.py --check Apps/FTS/hud` has nothing to say about these nine files. For `Apps/FTS/game` it says four times that a removed function of SOCOM 1's class
  `OrdersMenu` is "still used" (`Tick`, `HandlePad`, `Enable`, the destructor): the new class has the same name and functions of the same form.

## Touched outside

- `hud.h`: the class and the member of SOCOM 1's menu. `hud_main.cpp`: only the calls named above. `hud_pausemenu.cpp`: one line. `hud_actionbitmap.cpp`: two local words in the
  place of `recoGetNumHeads` and `recoIsRecognizing`, interim (part 2): SOCOM 2's action picture has no meter.
- `zFTS/fts_remote.cpp` (`SendVoteMessage`, 0x231cc0): the own persona's vote is noted by `ActExecVote` (0x4edc70) alone now; the interim line there is out.
- `zAI/zai.h`: SOCOM 1's order names (interim) are out. `zTwoD/ztwod.h`: `C2DOrderItem` is out. `zFTS`: see `stage4-game.md`.
- Test hooks: `hud/hook_hud.cpp` does not compile any more (`OrdersMenu` is not declared by `hud.h`; the wrapped function has another meaning).
  `orders/hook_orders.cpp` and `fireteam/hook_fireteam.cpp` compile; they give their orders past the menu. `win/hook_win.cpp` (`m_newmap` is a pointer) is part 1's.

## Orders and what zSeal takes

The menu gives `FT_COMMAND` and `FT_TARGET` as `CSealUnit::IssueCommand` takes them. Which orders a unit offers comes from zSeal: `AllowCommand`, `HasCommands`, `GetFirstCommand`, `GetLastCommand`.
A place or a thing is offered while the unit allows it (`ActTestTarget`). "Cross hairs" is an order to the reticule's place, found by `IssueCommand` itself.

## SOCOM 2's data

- Pictures: `TCM.tif`, `TCMarrow.tif`, `action_talk.tif`. They lie in `HUD_TXR.ZED` and `HUD2_TXR.ZED` of SOCOM 2's data; whether SOCOM 1's
  disc has any of them was not looked at. Without a picture the boxes are drawn plain and the texts stand.
- Sounds: `.TCM_SLIDE`, `.TCM_SELECT`, `MUS_ALG_MOOD_6`, `COMPLIMENT`, the voices of the new orders. Missing ones are silent.
- `mission.rdr`'s `Tcm`, the word `tcm` of node actions: without them no node action opens the menu.
- `run/reco/`: without them (as with any data in the port, whose recogniser is a stand-in) nobody listens.

So with SOCOM 1's data the menu gives all orders, by the buttons, without sounds of its own.

## What the later parts owe

- Part 2: the two local words in `hud_actionbitmap.cpp`.
- Part 4: the rest of `OpenPauseMenu` and `ClosePauseMenu`.
- `CMission::Close` and the menus call nothing of the menu; `CMPExitState` neither.

## Checks

- `srcmarks.py --lane apache-proto --check Apps/FTS/hud`, with a row put in for the run: nothing about these nine files. `srcmarks.py --all`: SOCOM 2's lane exit 0; the release's lane exit 1, only for the 107 lines of the
  rename to `reco_ver2.cpp` (`stage4-game.md`), counted in `Apps/FTS` and in `Apps/FTS/game`; with the old name for a trial `Apps/FTS/game` is ok. `literals.py`: 1117, 0 off.
  `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.
- Every unit of `src/` compiles: 288, no failure. No function that one of them calls is without a body in `src/` or `port/compat/` but the C libraries of the recogniser and the headset that the port stands in for.
- An emulated R5900 (untracked), the target's instructions against our compiled source, on the same random menus: trees up to four deep, with hidden items, items for the voice only, no orders, empty
  lists, no player, a dead player, no pad, no network, not the master, ids that are not there, times below zero and far too long. Compared are the answer, every call with its arguments, and all of the menu, its items, pictures,
  texts, columns and file-level words, as raw words. No tolerance: there was no difference in any float.
  - All 109 functions but the static initialisers and the inline ones of a few instructions; 2 to 700 cases each, more than 9000 in all.
    Runs in which the target itself reads through NULL end at the same place on both sides. `PrevSelectable` and `NextSelectable` also got items that are not the open column: 3 of 160 runs then read wild
    memory and differ; with the column, 500 runs, no difference.
  - The constructors on memory filled with two patterns, the whole object. `BuildCommandTables`: all records of both tables. `Setup`: the whole tree of modes 0 to 3, with zSeal's own functions for the orders and names.
  - Sequences: `Setup`, then in each frame `Tick` and `HandlePad` with a pad that changes, orders carried out or refused, a second mission at two thirds; 400 frames, 6 seeds in single player and 8 in a network game, 300 frames and
    8 seeds as a spectator, and three seeds of each once more at the end. No difference. Two of the network runs end on both sides at the same read through NULL (0x4edbd0): the test's list of entities had an empty entry.
- Not reached: `LayoutColumn` 0x4ef028 to 0x4ef040 (a column number of 2^31 and more), `LayoutHelpBox` 0x4ef9e4 to 0x4efa2c (a screen of 2^31 and more), in `Setup` the loops over the places of orders that have none.
- Faults found by these tests and corrected: the products of the blinking, the columns' places and the slides were multiplied in another order than the target's (last bit); before that the ones the commits name.
- Controls: about 4500 single instructions of the target altered, one at a time, with the seeds of the run. Those that nothing noticed were read one by one; about ten holes in the tests were closed
  (among them the buttons of the closed menu, `AddCommandItem`, the talk box's lists, the children's pictures after `StepIn`) and run again without a difference. The rest:
  - the address of a stack slot for a returned iterator; `end()` of a list, asked only for emptiness; `this` as a constructor's or destructor's answer
  - what is freed (`~CommandCache`, `~OrdersMenuItem`, the vectors at the end of `AddItem` and `BuildNodeActionItems`): read, not compared; how much a vector reserves
  - stores that the next one repeats or overwrites: the text colour's fourth word (0x4ef22c, 0x4ef260, 0x4efaf0, then `SetTrans`), `GoToRoot`'s switching on of the pictures (0x4f3a44, `LayoutColumn` does it again), the
    constructor's black over black
  - neighbours with the same value: 120, 120 and 130, 130 of the colours (0x5132f4, 0x513304), 20 and 20, the slides' speeds of 600 both ways, the help boxes' colour
  - guards of static objects, set again to the same values (0x4ef1c4, 0x4f4938 to 0x4f4998)
  - tests that decide nothing: the length of a text whose first letter was just asked (0x4f34a8, 0x4f3ec4), a count that is not 0, the addresses of members, an empty mask (`andi zero`), the ninth of eight columns, whose word is 0;
    the index into `m_pads`, asked only when it is 0 (0x4f3874); a place left of the picture for a column without a visible item (0x4ef6f4, 0x4ef7d4)
  - arguments nobody reads: the seal of `StepIn`, `StepOut`'s fourth colour; the messenger, of which there is one (0x4ed884); the code name of a place, which is the order's own word (0x4f10f0)
  - in `Setup`: the first and last place of ten orders that have none (0x4f1dd4 to 0x4f25c8), and the loop over the one item that is called NODEACTION ROOT (0x4f27a4)
  An alteration that ended only in a crash was not counted as noticed.
- Stand-ins on both sides, so not tested here: `C2DString::UpdatePos`, `CLocale::GetId` and `Init`, `GetTexHandle`, `GetSoundByName`, `PlaySound`, `CNodeAction::CollectActions`, `GetReticuleAction`, `GetCommandData`,
  `GetUnitByTeam`, `IssueCommand`, `AllowCommand`, `PlayAiSound`, `FindTeammateInRange`, `GetEventRadius`, `GetTauntString`, `GetSOUPString`, the persona's, the voice's and the messages' functions, `CCtrlrConfigs::GetButtonState`, `CInput::Flush`, `GetHUDOwner`,
  `SetMenuState`, the items' callbacks where a menu function is tested alone, `_realloc`, `strlen` and `strcasecmp` in the long runs. zSeal's name functions are answered by the target's code for both sides.
- The target's memory was changed in one place: `RemoveChild` (0x4f0628) stores to address 12 for a child that is not there; that store is left out in its own test only.
- Not run in PCSX2 or on a console.

## Open points

- `hud/hook_hud.cpp`, the test hook, wants another way to press the menu's buttons.
- The lines in `hud_main.cpp`, `hud_pausemenu.cpp` and `hud_actionbitmap.cpp` stand in functions of parts 1, 2 and 4.

# Part 4: menu, objectives, pop-ups, names, boxes, cameras, fades, flares

Map rows: 197 functions (110 deviating, 62 new, 13 removed, 12 exact), 654 data rows. New units: `hud_spectatorinfo.cpp`, `hud_mpinfobox.cpp`. Written 2026-12-24.

Second agent (part 4, 2026-12-24): no fault, and no state in single player with SOCOM 1's data that the player cannot leave (read, not booted). All functions of the menu, the cameras, the objectives, the pop-ups, the names, the
boxes and the flares read beside the target; the author's tests with fresh seeds and the missing controls of the pop-ups run. Two tests (`CMPTeammateNames::Init`, `CSpectatorInfo::Init`) differ as shipped since `hud_middle_phase` looks for a library; with
its answer given they do not. The tests take phase 0 for phase 1; the phases were read (0x4bd3d0). Not run again: six functions of the pause menu, five of the objectives, four of the help pop-ups.
Doubtful, as in the target: in a network game the menu stays open and deaf when the player dies with it open and the camera goes to another seal; `CTeamNames::m_ally` keeps its seals over `Clear` (0x4e11c0).

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then compared by an emulated R5900 (see Checks). Addresses are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**Pause menu** (`CZPauseTest`). Nine lines of its own class, `CPauseSelection`, each with bits that say in which game it stands. Voice modulation and "run and talk" stand in a network game only (not for a spectator), HELP, AIM ASSIST and REPLAY MISSION in single player only.
**ABORT and REPLAY ask "Are you sure": YES (left) carries them out, NO goes back.** The pictures are made once by `Init`, `ReInit` sets up the lines. A network game no longer closes the menu after 3 seconds. The lens effects are off while a player has it open (bit 2).

**Objectives.** The full-screen map's frame, title, film box and legend are built by `RefreshStatics`. The list has no headings and no background of its own any more: those members are only wiped.

**Score pop-up.** Three boxes more: the game's name and type, the spectators, a bar behind each team's title. A line shows the clan ("[ABCD]"), and the columns are KILLS, DEATH, SCORE. It is set up again every second while the button is held.
The button comes from the configuration ("TACMAP"). `GetTeamMembers` asks `IsSeal` before it takes a man.

**Help pop-ups.** The text is one text number or name (`TextId`, was the lines of `TextLines`), wrapped by `WrapText`; a frame round the box; "AnimCmd", "ObjUnderRet1stTime" and "HudObjective" as before.

**Team panel** (`CTeamNames`): a health bar and a satchel's picture for each man in place of the coloured dot. **Names over the heads** (`CMPTeammateNames`): eight, a sign and an arrow over the one who talks, in every game, switched by "DISPLAY_MP_TEAM_NAMES".

**New:** `CSpectatorInfo`, the box about the watched player; `CMPInfoBox`, the own name, health and radio in a network game, with `CWhosTalking` and the two radio icons (their functions stand in `hud_actionbitmap.cpp`).

**Mission cameras** switch the player's controls off and on and the lens effects off (bit 1). The cross button's picture is a sign of the font ("\xa6 TO ABORT").

**Lens flares** (`CLensFlareManager`): `lensflare.rdr` lists light sources, each bound to a node of the world, or to a group of numbered nodes ("sun*"), with any number of elements. SOCOM 1's class was one saturating light. `CHUD::PreDITick` asks the occlusion test for each light, `CHUD::PostDITick` (0x4bb240) ticks them; it is not empty in SOCOM 2.

**Gone:** the option "NoAutoAim" and its valve (nothing in the target asks for it); the menu's fade-out time, a flag now; `m_num_selections`. Each removed function has a mark that says where its work is.

## Guesses

- All names of the new members and of the file-level words (marked in place), but for `CPauseSelection`, `CSpectatorInfo`, `CMPInfoBox`, `CWhosTalking` and `CLensFlare*`, which are approved.
- `HelpPopupHudObjective` and `HelpPopupObjUnderRet`: SOCOM 1 had one struct for both, `HelpPopupNamed`.
- `FirstNumberedName`, `NextNumberedName` (0x4c2fb0, 0x4c2e90) and their words: the names; that writing the digits was a function of its own.

## Quirks kept

- The game's name is passed to `Format` as the format: a name with a "%" shows rubbish.
- `BackgroundOpacity` of the help pop-ups is read and used by nothing; `WindowSize`'s second number is not kept; `g_iInfoBottomY` (0x559fb0) is written only.
- `g_bmpTeamDivider` (0x603030) is drawn and never loaded. `m_strXLabel` gets a transparency and no text.
- The flare's size takes one shrinking step only. A light source without a "mobile" word takes what stood on the stack (port: false).
- `CleanupCamera` (0x4e9428) resumes the lens effects always, and `ResumeLensEffects` flips its bit. `UnInit` does not clear the camera's handle: when the mission starts again on the same HUD while a camera runs, the next `HudTick`, after
  `ReInit_Init`'s `ResetZoom`, cleans up once more and the lens effects stay off until the next camera has ended. As in the target. A new mission has a new HUD, whose constructor clears the handle. The pause menu cannot do it: `ClosePauseMenu` returns unless the menu is open.
- 0x558024 (a row of `hud_scorepopup.cpp`) is the word of `CSealCtrlAi::PreTick`; `hudOpenHelpPopup` reads it too, nothing writes it, it is 1. Ours does not ask it.
- The team-mate names pass pixels to `WordIntersectionTest`, which divides them by 16 (part 1's quirk).

## Members that neither side sets before the first use

`m_wason` (set by `ReInit`), `m_teamnames`' font and `m_increment` (nothing reads it), `xMargin`, `m_show_names`, the spectators' radio picture (all by `Init`), `CFader::m_brightness` (by `FadeIn`), `CZHudMissionCams::m_lastmenustate` (by `PlayCamera`), `CLensFlareManager::m_active`
(by `Init`, 0x4c12a4), seven distances of `CLensFlareEntry` and its bits for them (read only when `LoadRdr` found them). `CLetterBox::m_slidedir` is read unset in the target; the port sets it.

## Where the source stands apart from the map

- 0x603220 is paired with `g_bmpTeamDivider`, a picture; it is a string, the game type's name. SOCOM 1's divider is 0x603030.
- 0x4f6bf0 is paired with `CZDynamicRadioBitmap::Init`; it is `CWhosTalking::Init`. 0x4c2b80 and 0x4c2cd0 are methods of the lens element, not of `CLensFlareEntry`. 0x4c0fc0 is the only virtual of `CLensFlareManager`.
- 0x558c14 and 0x558c18 (`hud_pausemenu.cpp`) are not in the data map. 0x5bcb40 belongs to zRender (`stage4-zRender.md`).
- Rows that the map calls removed though the object is the same: named in each file's last block with the new address.
- Port only: without the text list "HudC" the menu and the score pop-up write the words themselves; without `TextId` the lines of SOCOM 1's `TextLines` are joined; tests for a missing voice, seal or pad where the target reads through NULL; the clan's buffer has 24 bytes (16).

## SOCOM 2's data

With SOCOM 1's data the player can pause, look at the objectives, restart, quit and go on, and cameras end by themselves; missing pictures stay empty. What waits for SOCOM 2's data:
- The signs 0xa6, 0xa7, 0xac, 0xb7, 0xba, 0xbe of the font (buttons in texts); the texts 0xec60 to 0xec6b.
- `lensflare.rdr` with "LightSourceDefinition": SOCOM 1's file gives no flare at all. `HasLensAnims`' animations.
- `TextId` in `hud.rdr`; "TACMAP" in `controller.rdr`, without it no button opens the score pop-up; the option "DISPLAY_MP_TEAM_NAMES".
- Pictures: `action_ok_talk2.tif`, `hud_arrow_off2.tif`, `hud_satchel.tif`, `action_tune_spectators.tif`, `action_channel_busy.tif`. Sounds: ".TCM_SELECT", ".TCM_SLIDE".

## Settled from other notes

- `stage4-zFTS.md`, `stage4-state.md`: `GetClanDescription` in the score pop-up; `GetTeamMembers`. `stage4-zUI.md`: `WrapText`. `stage4-zLobby.md`: `ComeFromLan` in the score pop-up.
- `stage4-zSeal.md`: `SetControlsEnabled` in the mission cameras. `stage4-zTwoD.md`: the menu's background. `stage4-zAnim.md`: `bFireModeSwapped`. `stage4-zNetwork.md`: 0x4f6810, 0x4c5860, 0x4e6890, the spectators' radio icon.

## Touched outside

- `hud_main.cpp`: only the calls that waited for this part (the boxes, the flares, the names, `CZPauseTest::ReInit`, `hudTickScorePopup`). `ReInit_Uninit`: the orders menu is disabled after `hudTurnOffScorePopup`, as in the target (0x4be8d8).
- `hud_actionbitmap.cpp`: the four functions of the radio icons. `hud_healthbar.cpp`, class `CHealthBar` and `C2DBitmap::GetColor`: part 2's, taken unchanged, because the panel and the info box need them; part 2's side counts.
- `zTwoD/ztwod.h`: friends of `C2DBitmap` (`CMPInfoBox`, `CWhosTalking` and part 2's two).
- Test hooks (mended at the join): those that set the pause menu's line by its old number go by `hook_pausemenu.h` now (ABORT and REPLAY want a YES); `hudmp` and `win` read the new flares, and `hudmp` no longer starts the names itself.

## Checks

Emulated R5900, target against ours on the same scenes; answers, calls with arguments, every member and every word of the unit compared as raw words. **0 differ in all of these** (cases in brackets).

- Letterbox (Tick 300, Add 10, Remove 10, Draw 20), fader (Tick 400, 40, 40), flash (400, 400, 40, 20), the flash's vector (20, 40, 30).
- Mission cameras: PlayCamera 200 (11 end on NULL on both sides), CleanupCamera 200, HudTick 400, Draw 20, the small ones 3 to 10.
- Names over the heads: Tick 400, the rest 3 to 20. Team panel: Tick 150, entry 80, opacity 60, Init 12, Clear 5. Spectator's box: Tick 150, the rest 4 to 10. Info box: Tick 60; the talkers, the two icons: Tick 150 each.
- Lens flares: Entry Tick 400, Element Update 60, the two LoadRdr 80 and 200, constructor 12, ReadDefinitions 60, AddEntry 60, the names 40 and 80, the manager's others 20 to 60. Left out: "active", "node" and "group_node" that are no list, empty lists: the target reads through NULL.
- Pause menu: TickOffState 300, HudTick 500, HandleSelectionInput 400, Open 100, Close 200, Draw 30, Clear 30, ReInit 80, Init 30, the two constructors 4 each. Without seal or pad: left out, the target reads through NULL.
- Objectives: Tick 300, Next and Previous 150 each, RefreshList 150, SelectObjective and SetCurColor 100, GetCurrentObjective and AddObjective 80, the others 4 to 60.
- Pop-ups: hudTickScorePopup 1500, hudReadHelpPopup 250, GetTeamMembers 200, AddRow, hudOpenHelpPopup and ActionIcon 150, SetupTeam 120, Objective and AnimCmd 100, SetupScorePopup 60 (more than 8 spectators too), settings 60, the others 10 to 20. With a NULL net game both sides read through NULL (24 of the 1500).
- **Frames in real order** on one scene, the class's functions running for real, everything compared after each step: fader, flash (12 × 200), letterbox (12 × 180), mission cameras (12 × 220: cameras one after the other, with the letterbox), pause menu (12 × 220: open, move, confirm, close,
  `ReInit`; its members every eighth frame), pop-ups (16 × 130), names and team panel (24 × 60), spectator's box and info box (16 × 60), lens flares (30 × 120), objectives (12 × 60).
- Constructors on memory of 0xa5 and of 0x5a: `CHUD` 4495 members, 7 differ: five of part 2, one address of the heap, `m_slidedir` (the port sets it). `CZNewHudMap` 27 and `CZObjectiveList` 195: one address.
- Part 1's tests of `CHUD` again with my calls compared: 0 differ, but `UpdateZoomText` 22 of 300 (part 1: the text of a NaN) and `CHUD::Tick` with two answers of `IsSpectator` (Open points).
- **Controls**: single instructions of the target altered, more than 5000; the unnoticed ones explained from the instruction: addresses of stack slots, low halves of addresses that only a stand-in gets, other bits of a flag byte, constants of the division by 3, the library's own copies, an empty string put into an empty one.
  An alteration that ended only in a crash does not count as noticed: the calls of a missing object, mostly. One (0x4ecac4, the address of a list) never ended.
- Stand-ins: drawing, strings' and bitmaps' own functions, textures, texts and `WrapText`, the rdr readers, the UI's variables, valves, sounds, the pad's button names, the camera's projection, the occlusion test, nodes, the menu calls of zFTS, the heap.
- Compile sweeps, fail 0: `Apps/FTS` 52 units, `gamez` 240 (its header `ztwod.h`). `literals.py`: 1172, 0 off. Texts by content (`strcmp.py`): all there.
- `srcmarks.py --lane apache-proto --check Apps/FTS/hud` with a row for the module: no finding for the files of part 4. `--all`: both lanes without a finding. `guard provider`, `audit docblocks`, `audit source-trace`, `audit docs --strict`: pass.

## Open points

- `CHUD::Tick` (part 1) asked whether this player is a spectator where the target asks for **the camera's seal** (0x4bb6a0, `IsSpectator(seal)`, 0x239e00): a dead player who watches a living mate got the wrong text. Corrected at the join; no test of part 1 had seen it.
- `m_static_radio_loc` and `m_dynamic_radio_loc` of `CNetGame` (`znet.h`, `fts_mission.cpp`) are read by nobody any more.
- Not seen in the running game.
