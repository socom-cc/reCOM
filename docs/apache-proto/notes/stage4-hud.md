# Stage 4: Apps/FTS/hud (SOCOM 2 prototype)

| part | files | state |
| --- | --- | --- |
| 1 | the layouts in `hud.h`; `hud_main`, `hud_linemap`, `hud_newhudmap`, `hud_mapcompass`, `hud_playermapitem`, `hud_claymoremapitem`, `hud_bombmapitem` | written and checked 2026-12-24 |
| 2 | `hud_actionbitmap`, `hud_bitmapreticule`, `hud_weaponsel`, `hud_weaponslot`, `hud_ingame_weaponsel`, `hud_ammo`, `hud_healthbar`, `hud_posebitmap` | see "Part 2" |
| 3 | `ordersmenu*`; `src/Apps/FTS/game/` has a note of its own, `stage4-game.md` | written and checked 2026-12-24 |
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

**Part 3** is in, with the lens effects around the map: `SwitchMapToFullScreen` and `SwitchToCompassMap` have the target's calls (`SuspendLensEffects(4)`, `ResumeLensEffects(4)`), `ResetZoom` stands in `ReInit_Init` (0x4be630) and `~CHUD`
(0x4bea78). `ResumeLensEffects` flips its bit (0x4b49e0): the map's `ReInit` resumes without a suspend before it, and only the `ResetZoom` after it gives the effects back.

**Part 4**
- `m_infobox` (`CMPInfoBox`), `m_spectatorinfo` (`CSpectatorInfo`): `Init`, `ReInit_Init`, `ReInit_Uninit`, `On`, `Off`, `Tick`. The two radio pictures are members of `m_infobox` in SOCOM 2. `CHealthBar`'s constructor sets +0x18 to -1 and clears +0x1c
  to +0x28 and +0x1b8 to +0x1c8, and its bitmaps start without a texture.
- `m_lensflares` (`CLensFlareManager`): `Init` first in `CHUD::Init`, `Release` in `ReleaseHUD`, `ReInit_Uninit`, `ReInit_Init`, `PreDITick`; `CHUD::PostDITick` is empty then. `m_LensFlareFade` goes.
- The team-mate names: made in every game, early in `CHUD::Init`; `ReInit` in `ReInit_Init`; ticked and shown without a network too. The class is `CMPTeammateNames`, eight names.
- **The names' positions divided by 16** (below): `CTeamMateNames::Tick` (0x4e6890) must go on passing pixels, as it does in the target.
- `CZPauseTest::ReInit` in `ReInit_Init`; the mark of `~CZPauseTest` (0x4c6720) in `hud.h`. `hudTickScorePopup(pad, menustate, dT)` (0x4bc200; 0x4eb680 uses all three).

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
