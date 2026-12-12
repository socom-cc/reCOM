# Stage 4: gamez/zUI, part A (zui_2d.cpp)

Part A of gamez/zUI: the rows of `src/gamez/zUI/zui_2d.cpp` (117 deviating, 16 new, 2 removed,
70 exact) and the module's header `zui.h` as far as that file's classes go; also the C2DButton /
C3StateButton layout in `src/gamez/zTwoD/ztwod.h` (their functions are this file's). Part B
(`zui.cpp`, `zui_cleanup.cpp`, `zui_skb.cpp`, `zui_spec.cpp`, `zui_tuner.cpp`, `zui_var.cpp`)
writes `stage4-zUI-b.md`. Worker `socom-release-stage4-w23`, 2026-12-04.

Second agent: `socom-release-stage4-check-k26`, 2026-12-04: one fault (CUIListBox::HandlePad compared an ANIMATIONS item with FALLING where the release compares with the item's own state), corrected and rechecked; every vtable word for word and against the port compiler's, the layouts, all unchanged rows and the 70 exact pairs with 642 literal references: matches the release.

Method: both executables' objdump listings (`build/release/stage4-check-k8`) sliced per map row,
diffed with offsets folded; then per row the callee multisets, the virtual slots and data
references, the immediate constants (lui / ori / li), the comparisons against constants and
against loaded values (cmps.py; after the second agent found the list box's ANIMATIONS state
test) and every string literal and jump table read
by bytes (scratch `build/release/stage4-w23/`: L.py, batch.py, calls.py, vcalls.py, consts.py,
strs.py). Vtables aligned slot by slot (vt.py, rawvt.py). Addresses without a tag are the
prototype's. Ghidra was not needed.

## Layouts

Every C2D-family table has C2D's new slot +0x20 (SetNode, zTwoD), the later slots one further;
CRenderableString-family tables have CRenderableString::GetSpacing (new 0x3a1670 (release)) at
+0x78. C2DString is 140 bytes (zTwoD), so every class holding one moves. GCC lays the port's
classes out on its own (vtable pointer first, 4-byte std::string); recorded, not imitated.

`CRenderableString`: 172 -> 180 bytes (operator new 0x3b2c78 (release)).

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +0x88 .. +0xa0 | +0x8c .. +0xa4 | UIVarMixin, m_alternateFont, m_offset, m_specColor (+4) | LoadSpec 0x3ae840, Draw 0x3afb90 (release) |
| - | +0xb0 | `f32 m_spacing` (new; guess: the name) | ctor `sw zero,176` 0x3afdfc, GetSpacing 0x3a1670 (release); replaces CWrappedText's +0xb0 and CTeleType's +0x3cc |

`C2DClock`, `C2DCounter` (204 bytes, 0x3b7868 (release)), `CTickerTapeText` (196, 0x3be468
(release)), `CListItemStringTypeImpl` (188: m_colorSet +0xb0 -> +0xb8), `CListItemTimedTextTypeImpl`
(196: +0xb4 / +0xb8 -> +0xbc / +0xc0): every member 8 further.

`CWrappedText`: 184 -> 560 bytes, 16-aligned (operator new 0x3bf0e8 (release); its ctor out of
line, 0x1d69c0 (release), zAnim's row).

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +0xac | +0xb4 | m_width | LoadSpec 0x3af994 (release) |
| +0xb0 | - | `s32 m_spacing` (removed: CRenderableString::m_spacing, a float) | LoadSpec 0x3af9a0 (release) |
| +0xb4 | +0xb8 | m_height | LoadSpec 0x3af9b4 (release) |
| - | +0xbc | `m_unknownBC` (new; cleared by the ctor 0x1d6a04 (release), read nowhere) | |
| - | +0xc0 | `f32 m_scroll` (new) | Draw 0x3aeacc, TickZAnimCmd 0x3af038 (release) |
| - | +0xc4 / +0xc8 | `m_downTex`, `m_upTex` (new) | LoadSpec 0x3afb10 / 0x3afafc (release) |
| - | +0xcc .. +0xe8 | `m_downOffset`, `m_downSize`, `m_upOffset`, `m_upSize` (new IPNT2D) | LoadSpec 0x3afb18 .. 0x3afb58 (release) |
| - | +0xf0 / +0x190 | `CPlainBmp m_upArrow`, `m_downArrow` (new) | ctor 0x1d6a24 / 0x1d6ae8, dtor 0x3af448 (release) |

`CScrollText`: 204 -> 592 bytes; its members +376 (+0x234 .. +0x240; CreateDisplayObj 0x3bee8c
(release)). `CPopUpDialog`: 2544 -> 2928 bytes (GetPopUp 0x1d6828 (release)); m_text +0xa4 ->
+0xb0, every member after it +384 (m_font +0x2e0 .. m_protected +0xb60); nothing new.

`CTeleType`: still 1168 bytes (0x3bf370 (release)).

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +0xac .. +0x3c8 | +0xb4 .. +0x3d0 | m_text .. m_advance (+8) | Tick 0x3ad6e0, LoadSpec 0x3adf20 (release) |
| +0x3cc | - | `f32 m_spacing` (removed: CRenderableString's) | LoadSpec 0x3ae088 (release) |
| +0x3d0 / +0x3d4 | +0x3d4 / +0x3d8 | m_pulseRate, m_lineStart | the same |
| +0x3e0 | +0x3e0 | m_cursor | Draw 0x3ae490 (release) |
| +0x480 | - | `CSnd* m_sound` (removed: PlayCountSound plays zui.cpp's sound) | LoadSpec drops GetSoundByName |
| +0x484 / +0x488 | +0x480 / +0x484 | m_pause, m_showCursor | Tick 0x3ad708, LoadSpec 0x3ae12c (release) |

`C3StateButton` / `C2DButton` (ztwod.h; still 1040 bytes): the members after the caption +4 up to
+0x168; `_bmp` stays at +0x170 (16-aligned).

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +0xa8 .. +0x138 | +0xac .. +0x13c | _iTextX, _iTextY, _bCaptionCentered, the four ButtonStates (+4) | ctor 0x3ad2d0 .., dtor 0x3acfe0 (release) |
| - | +0x168 | `const ButtonState* m_currentState` (new; guess: the name) | SetPressed 0x3a6308, SetActive 0x3ac428, SetCanHandleInput 0x3acef8 (release); the ctor leaves it unset (port: NULL) |

`CUIListBox`: 1536 -> 1552 bytes (CreateDisplayObj 0x3b4558 (release)).

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| - | +0x180 | `f32 m_repeatTimer` (new) | HandlePad 0x3aa7e4, Tick 0x3aae70 (release) |
| - | +0x184 | `f32 m_speed` (new; the spec's SPEED) | LoadSpec 0x3abb44, ctor 0x3b466c (release) |
| +0x180 .. +0x188 | +0x188 .. +0x190 | m_downTex, m_upTex, m_selection (+8) | LoadSpec, SelectPrev 0x3a9f3c (release) |
| +0x190 .. +0x5f0 | +0x1a0 .. +0x600 | the four images, m_commands, m_numCommands (+16) | dtor 0x3ab5c0, HandlePad 0x3aa684 (release) |

The initial highlight alpha is 80 (was 50; CreateDisplayObj 0x3b45dc (release)).

`CUIMapCtrl`: 528 -> 532 bytes; new `zdb::CNode* m_node` at +0x210 (SetNode 0x3b1760, ctor
0x3a333c, HandlePad 0x3a2da8 (release)). `CSliderBar` (still 1248): new `f32 m_centerValue`
(+0x428, padding before) and `f32 m_repeatTimer` (+0x4d4, tail padding).

Specs (zui.h; their functions are part B's): `CTextSpec` new `bool m_rightJustified` (+0x12,
RIGHT_JUSTIFIED); `CWrapSpec` new arrow names (std::string +0x30 / +0x34) and places / sizes
(+0x38 .. +0x50); `CScrollSpec::m_displayableLines` +0x30 -> +0x58; `CSliderBarSpec` new
`f32 m_centerValue` +0xf4 (CENTER_VALUE, 0.5), m_intervals +0xf4 -> +0xf8; `CUIListBoxSpec` new
`f32 m_speed` +0xd8 (SPEED, 60); `ColumnData` 20 -> 28 bytes, new `m_rightJustified` (+0x14) and
`m_scale` (+0x18). `ActionItem::EVENT` gains 33..44 (names from ParseButtonAnim 0x39d394 ..
0x39d4d4 (release); ONFOCUS is 41).

`CListItemTypeImpl`: a new pure virtual at +0x18 (GetTrans, guess), the later slots one further;
the image, string (and timed-text) and array kinds override it.

## Functions

Source changed (the release's behaviour):

| release | prototype | function | change |
|---|---|---|---|
| 0x3a1f60 | 0x3858e0 | `CUIMapCtrl::TickZAnimCmd` | ZOOM_OUT is AdjustZoomedPos (rate 1); ZOOM_IN through LerpPos |
| 0x3a2b90 | 0x386840 | `CUIMapCtrl::HandlePad` | then the right stick's y zooms m_node (in like ZOOM_IN, x the stick; else AdjustZoomedPos with -stick). port: no node, no zoom |
| 0x3a3230 | 0x386da0 | `CUIMapCtrl::CUIMapCtrl` | m_node = NULL |
| 0x3a5920 | 0x389390 | `CScrollText::LoadSpec` | empty: the spec is no longer loaded |
| 0x3a5cc0 | 0x389770 | `CPopUpDialog::Load` | spacing 20.0 (float, the base's) |
| 0x3a6060 | 0x389b10 | `CPopUpDialog::HandlePad` | the selection sound after CROSS / TRIANGLE / a switch; LEFT / RIGHT only to a button with a width |
| 0x3a8000 | 0x38baa0 | `CSliderBar::UpdateUIVar` | the variable's 0..center..1 onto the knob's 0..0.5..1 |
| 0x3a80b0 | 0x38baf0 | `CSliderBar::HandlePad` | mapped through the centre; held LEFT / RIGHT repeat past 0.4 s; a press runs SLIDER_MOVED (39) on the current menu |
| 0x3a8b80 | 0x38c0a0 | `CSliderBar::LoadSpec` | CENTER_VALUE; the attached value through the virtual UpdateUIVar |
| 0x3a8cd0 | 0x38c200 | `CSliderBar::TickZAnimCmd` | SetValue sets m_value, then stores it unmapped |
| 0x3a9070 | 0x38c590 | `CUIListBox::TickZAnimCmd` | HIGHLIGHT_ON / OFF separate, all return true; Has_Items in *result; GetItemCount / GetFocusIndex (valves set) and SetFocusIndex (selects); jump table 0x478240 (release) |
| 0x3a9280 | 0x38c690 | `CUIListBox::ParseZAnimCmd` | the three valve commands (VALVE string -> argument) |
| 0x3a96e0 | 0x38c8e0 | `CUIListBox::GetZAnimCmdType` | +5 .. +7 for them, NULL +8 |
| 0x3a9810 | 0x38c9a0 | `CUIListBox::Draw` | SetTrans(128) on itself; scissor top +3; rows far outside skipped; the arrows at the selected row's GetTrans and only with rows |
| 0x3aa4d0 | 0x38d010 | `CUIListBox::HandlePad` | UP / DOWN through SelectPrev / SelectNext, held repeat past 0.4 s; the clamped selection moves the window; no press shown on a disabled row; an ANIMATIONS item runs when the pad is in its own STATE (was FALLING only; 0x3aa6a4 (release)). The row's own button still tests FALLING (0x3aa5dc (release)) |
| 0x3aab50 | 0x38d5e0 | `CUIListBox::Tick` | least speed m_speed (was 60); ONSCROLL (40) anims when the window scrolls; the repeat time |
| 0x3aaf00 | 0x38d8a0 | `CUIListBox::UpdateUIVar` | then ON_UPDATE_UIVAR (44) anims |
| 0x3aba10 | 0x38e2e0 | `CUIListBox::LoadSpec` | m_speed |
| 0x3b1ed0 | 0x393eb0 | `CUIListBox::SetNormal` | alpha 80 (was 50) |
| 0x3afe50, 0x3b01f0 | 0x391de0, 0x392180 | the string / array `DrawPrep` | alpha 80 elsewhere; the array: no glow on a disabled row, each cell its column's RIGHT_JUSTIFIED and SCALE |
| 0x3ac660 | 0x38ef20 | `C2DButton::TickZAnimCmd` | Caption returns true (CRadioStrip, CSliderBar inline it) |
| 0x3acb60 | 0x38f420 | `C2DButton::HandlePad` | the ANIMATIONS loop skips event items (was: button 0) |
| 0x3a3f70, 0x3a62c0, 0x3ac3e0, 0x3a8920, 0x3ac060, 0x3a6b00, 0x3aced0 | | C2DButton's state switch (SetNormal, SetPressed, SetActive, the Ticks) / `SetCanHandleInput` | store m_currentState; enabling an ACTIVE button leaves it ACTIVE (ztwod.h) |
| 0x3ad6e0 | 0x38fe80 | `CTeleType::Tick` | PlayCountSound past the first character (was its own TELETYPE sound) |
| 0x3adf20 | 0x3906e0 | `CTeleType::LoadSpec` | no sound lookup; RIGHT_JUSTIFIED; the spacing into the base |
| 0x3ae150 | 0x390920 | `CTeleType::Draw` | the cursor a pixel lower; GetSpacing |
| 0x3ae7a0 | 0x390f10 | `CRenderableString::UpdateUIVar` | a 10500-byte buffer, Format limited to 7680 (guess: the sizes as written) |
| 0x3ae840, 0x3a54d0 | 0x390fb0, 0x388f40 | `CRenderableString::LoadSpec`, `CTickerTapeText::LoadSpec` | RIGHT_JUSTIFIED into m_isRightAligned |
| 0x3ae9a0 | 0x391110 | `CWrappedText::Draw` | scrolled by m_scroll, font on the layout pass only, words outside 0..8000 not drawn, line feeds after the word, the two arrows |
| 0x3af5b0 | 0x391630 | `CWrappedText::SetString` | a word ends at a line feed and keeps the feeds; the word's spacing; UpdatePos (was the empty Update) |
| 0x3af970 | 0x3919a0 | `CWrappedText::LoadSpec` | a relocator argument; the arrows' textures, places, sizes and pulse |
| 0x3afdb0 | 0x391d50 | `CRenderableString::CRenderableString` | m_spacing cleared |

Line tags only (the release's numbers, the prototype's in a comment): ListItem dtor 5064 (4524),
CUIMapCtrl::ParseZAnimCmd 4823 / 4851 / 4858, CPopUpDialog::ParseZAnimCmd 4014 (3512),
CRenderableString::ParseZAnimCmd 3760 (3258), C2DButton 1745 (1562), CRadioStrip 3146 (2658),
CSliderBar 2703 (2294), CUIListBox 2533 .. 2557 (2198 .. 2222) and 2566 / 2575 / 2584 (new),
CTeleType 1339 (1179), C2DCounter 464 / 472 (452 / 460).

Source unchanged (62; offsets and slots, the marks say which), compiler only (2: CHProgressBar
Draw and UpdateUIVar, fptosi inline). Without a definition in zUI (the port inlines them, or
ztwod.h defines them; comments there): SetPulse 0x3a6dc0, SetFadeTimeMaxMin 0x3a6e20 (offsets),
C2DButton SetNormal, SetPressed, SetCanHandleInput, DrawBackground, SetBackgroundAlpha (ztwod.h).

## New functions (all guesses: rows 184-199 of the name sheet are not decided)

| release | name | what | placed |
|---|---|---|---|
| 0x3a1670 | `CRenderableString::GetSpacing` (row 184) | returns m_spacing | after SetMapOffset |
| 0x3a1ae0 | `CUIMapCtrl::AdjustZoomedPos(rate, dT, node)` (row 185) | the prototype's ZOOM_OUT with a rate | after GetZAnimCmdType |
| 0x3a2180 | `CUIMapCtrl::LerpPos` (row 186, static) | the point zoomed about (x, y) | before TickZAnimCmd |
| 0x3a21f0 | `CUIMapCtrl::Tick` (row 187) | keeps dT in 0x48e80c (release) (`g_fMapCtrlDT`, guess) | the same |
| 0x3a8510 | `CSliderBar::Tick` (row 188) | C2DButton::Tick, then the repeat time | before HandlePad |
| 0x3a9f20, 0x3aa1f0 | `CUIListBox::SelectPrev` / `SelectNext` (rows 189, 190) | move the selection, FOCUS_ANIM, the sound, ONFOCUS (41) anims; PADHOG's answer at the ends | before Draw |
| 0x3aaa20 | `CUIListBox::IsItemVisible(const char*)` (row 191) | 1 in the window, 0 scrolled off, -1 absent | before SetPressed |
| 0x3aee80, 0x3aef80, 0x3aefe0, 0x3af170 | `CWrappedText::GetZAnimCmdType`, `Tick`, `TickZAnimCmd`, `ParseZAnimCmd` (rows 192-195) | Scroll_Up / Scroll_Down (+3 / +4), else the base's Caption; Tick also ticks the arrows | before Draw |
| 0x3b1490, 0x3b16d0, 0x3b23e0 | the image, string, array kinds' `GetTrans` (rows 196, 197, 199) | the item's transparency (array: its first cell's, else 128) | by address |
| 0x3b1760 | `CUIMapCtrl::SetNode` (row 198) | m_node = node | after ~C2DVisual |

## Removed

`GetSpacing__12CWrappedTextFv` (0x389380) and `GetSpacing__9CTeleTypeFv` (0x390c70): no fences
(port stubs); definitions and declarations deleted, a comment where each stood;
CRenderableString::GetSpacing fills their slot.

## Statics and data

Marked: the vtables of zui_2d.cpp's classes (at the classes in zui.h / zui_2d.cpp; C2DButton,
C3StateButton and CPlainBmp in zui_2d.cpp, CWrappedText and CycleItem too though their tables are
emitted in zui_cleanup.cpp / zui_spec.cpp); 0x478240 (the new jump table); 0x478298, 0x4782a8,
0x4782b8, 0x478328 .. 0x478358 (the new command names); 0x4782f0 "%d", 0x478320 "%s" (same
bytes); 0x48e80c (new, g_fMapCtrlDT); 0x5735a0 (@2178, UpdateUIVar's zero template, 10500 bytes).
0x573290 is order-only; 0x48e808 size-only.

Compared by bytes, every zui_2d.cpp row (exact ones too): 457 string-literal references (every
string both sides hold is byte-equal; the new ones are listed above), the jump tables of
CalcAlternateZoomedPos (0x478090 / 0x461310: the same targets relative to the function) and
CUIListBox::TickZAnimCmd (new), the c_arrAnchors table (exact), every lui / ori / li constant
(the differences are the changes above: sizes 188 / 196, alphas 80, 10.0 / 4.0 / 1.0, 0.4, 0.01,
events 39 / 40 / 41 / 44, line tags). Global flags read: none new besides ZAnim (the valve
commands) and the dropped theGame (CTeleType's sound name).

## Touched outside the module

- `src/gamez/zTwoD/ztwod.h` (zTwoD, checked): C3StateButton / C2DButton layout (above), ShowState
  stores m_currentState, SetCanHandleInput's test, comments on the five inline C2DButton
  functions (zUI's rows; plain comments, so zTwoD's check stays ok).

## For part B (compile-only edits in its files, unmarked)

- `zui_spec.cpp`: CTextSpec reader ctor reads RIGHT_JUSTIFIED (each clears HCENTERED and the other);
  CUIListBoxSpec ctor reads SPEED (60) and the columns' RIGHT_JUSTIFIED / SCALE.
- `zui_cleanup.cpp`: CWrapSpec::CreateDisplayObj passes the relocator to LoadSpec.
- `zui.h` (shared): the CWrapSpec reader ctor reads the arrows (its row 0x3b8bf0 is new, part B:
  move it out of line and mark it); `~CWrapSpec` 0x3b8b30 (zui.h, part B's row) now destroys the
  two names; CSliderBarSpec's inline ctor reads CENTER_VALUE (GetControlSpec 0x3b8790's part).

## Other modules must follow

- **gamez/zUI part B**: SetNode calls (Add2dNode, CGameMenu::LoadFromDesign, PrepSkbsForDisplay)
  and CBmpWithNode::SetNode 0x3c3390 (without them a map control has no node: the port skips the
  stick zoom); the event names 33..44 in ParseButtonAnim's table (zui.cpp) and in st_menu.cpp's
  GetMenuEvent table (Apps/FTS/state, numbers there now); CScrollSpec / CWrapSpec /
  CTtySpec / CTickerSpec / CCounterSpec / CUIListBoxSpec / CUIMapCtrlSpec CreateDisplayObj sizes;
  everything owed by zInput, Apps/FTS, Apps/FTS/state, zMPEG / zVideo (all zui.cpp,
  zui_tuner.cpp).
- **gamez/zAnim**: 0x1d69c0 (release) is CWrappedText's out-of-line ctor (zui.h defines it
  inline); GetPopUp's CPopUpDialog is 2928 bytes; `__vt__12CPopUpDialog` 0x48af00 is its row.
- **gamez/zNetwork** (0x34a7b0 (release)): calls `CUIListBox::IsItemVisible`.

## Behaviour risks for stage 5

- SCROLLINGTEXT controls show nothing of their spec (the release's empty LoadSpec).
- The map control's stick zoom needs SetNode (part B); without it the port zooms nothing.
- Uninitialised in the release, zeroed in the port: C2DButton::m_currentState, the list box's
  and slider's repeat times, CWrappedText's arrow places; the list box arrows' alpha when no row
  is selected (a register left over in the release, 128 in the port).
- List box ANIMATIONS items with a STATE other than FALLING (held, released) now run.
- RIGHT_JUSTIFIED text and column SCALE now take effect (C2DString's right alignment, zTwoD).
- The list box's rows and arrows are fainter (80) and rows far outside the window are skipped.

## Corrected on the way, not release changes

None.
