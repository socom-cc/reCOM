# Stage 4: gamez/zUI, part B (zui.cpp, zui_cleanup.cpp, zui_skb.cpp, zui_spec.cpp, zui_tuner.cpp, zui_var.cpp)

Part B of gamez/zUI: the rows of `zui.cpp` (22 deviating, 2 new, 1 removed), `zui_cleanup.cpp`
(14 deviating), `zui_skb.cpp` (18 deviating, 1 new), `zui_spec.cpp` (18 deviating, 1 new),
`zui_tuner.cpp` (6 deviating, 4 new, 2 removed) and `zui_var.cpp` (3 deviating; its new copy constructor 0x3bd630 came later, see
`stage4-followup-no-owner.md`), their data
rows, and part A's compile-only edits in these files (now marked). Part A (`zui_2d.cpp`) is
`stage4-zUI.md`. Worker `socom-release-stage4-w26`, 2026-12-04.

Second agent: `socom-release-stage4-check-k27`, 2026-12-04: matches the release; 0x3bef30 re-paired (new: CWrapSpec's copy constructor; the prototype's CTextSpec copy constructor removed, inlined), UpdateSystemTuners moved into address order, zAnim's owed LOAD_SCREEN / MENU_SCREEN recorded; the memory-card path holds no format, delete or write call.

Method: part A's slicing of both executables' objdump listings (`build/release/stage4-check-k8`)
per map row, diffed with offsets folded; callee multisets, immediates (lui / ori / li), global
loads per row, string literals and data words by bytes, jump tables (scratch
`build/release/stage4-w26/`: L.py, batch.py, consts.py, sdiff.py, datastr.py, jt.py, flags.py).
Addresses without a tag are the prototype's. Ghidra was not needed.

## Layouts

`CGameMenu` (declared in zgame.h, zGame): 2184 -> 2192 bytes (CLoadState::Init news 2192), the
vtable pointer +0x884 -> +0x88c.

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| (pad) | +0x246 | `bool m_loopMovie` (new; guess: the name): BACKGROUND TYPE MPEG_LOOPING | LoadFromDesign 0x39ef84, TickMPEG 0x39d76c (release) |
| - | +0x884 | `bool m_memCardInit` (new; guess): CMemCard::Init done for a USES_MEMCARD design | ctor 0x3a03ec, LoadFromDesign 0x39e3bc .. 0x39e40c (release) |
| - | +0x888 | `s32 m_switchDelay` (new; guess): -1, or the frames left of a delayed SwitchMenu (3 .. 0) | ctor 0x3a03f4, SwitchMenu 0x39c8bc, Tick 0x39c48c, DrawForeplane 0x39f7fc (release) |

`CGameDlgDesign` (zui.h): `m_useMpeg` (+0x18) is a byte 0 IMAGE / 1 MPEG / 2 MPEG_LOOPING
(LoadFromRdr 0x3b75e0 / 0x3b7600 (release)); new `bool m_usesMemcard` +0x51 (USES_MEMCARD,
0x3b7500 (release); guess: the name).

`CDblBufTextureRelocator` (zui.h): 28 -> 32 bytes; new `zdb::CTexHandle* _pLastTexHandle` +0x1c
(PreGetSprPacket 0x39c37c / 0x39c44c, CMenuState::Tick's clears 0x395d20 / 0x395dbc (release);
guess: the name).

`CSoftKeyboard` (zui_skb.cpp): 2224 -> 2240 bytes (CreateSoftKeyboard 0x3c6d74 (release)).

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| - | +0xa8 | `bool m_ignoreUnchanged` (new; guess): IgnoreUnchangedString | ctor 0x3c6e74, CreateSoftKeyboard 0x3c8130, ShowSkb 0x3c2910 (release) |
| +0xa8 .. +0xb0 | +0xac .. +0xb4 | m_root, m_purposeNode, m_userNode | TickScaling, PrepForDisplay, InvalidateDisplay (release) |
| +0x79c .. +0x880 | +0x7a4 .. +0x890 | m_purposeStr .. m_purposeFont (+8 / +16: CRenderableString is 180 bytes) | InvalidateDisplay, PrepForDisplay (release) |

Stick tuners (zui_tuner.cpp): `CStickSensitivityTuner`, `CStickDeadzoneTuner` and the new
`CStickInertiaTuner` are 12 bytes, the stick in `s32 m_stick` +0x8 (InitSystemTuners 0x3c15e4 ..
0x3c18e8 (release); guess: the name).

Spec sizes (part A's layouts; the CreateDisplayObj / Copy / GetControlSpec allocations, checked):
CWrapSpec 88 (was 48), CScrollSpec 92 (52), CSliderBarSpec 252 (248), CUIListBoxSpec 220 (216);
display objects CRenderableString / C2DClock 180 (172), C2DCounter 204 (196), CTickerTapeText 196
(188), CWrappedText 560 (184), CScrollText 592 (204), CUIListBox 1552 (1536), CUIMapCtrl 532
(528). The port's `new X()` needs no edit (source unchanged marks).

GCC lays the port's classes out on its own; the tables record the executables' offsets.

## Functions

Source changed (the release's behaviour):

| release | prototype | function | change |
|---|---|---|---|
| 0x39c350 | 0x380600 | `CDblBufTextureRelocator::PreGetSprPacket` | the last texture is kept: the same one again is not uploaded, only waited for |
| 0x39c470 | 0x380700 | `CGameMenu::Tick` | while a switch is delayed only SwitchMenu(the kept name); a command 2 (history and switch) ends the frame after HandleCommand |
| 0x39c8a0 | 0x380af0 | `CGameMenu::SwitchMenu` | three frames' delay (name kept, backplane hidden); then LOAD_SCREEN / MENU_SCREEN switch states, SHUTDOWN to theGame's new shutdown state, REBOOT calls Reboot (Apps/FTS); else the prototype's switch |
| 0x39ce70 | 0x380f50 | `ParseButtonAnim` | twelve new event names (33 .. 44); line tags 1668 / 1670, 1680 / 1682 |
| 0x39d6f0 | 0x381680 | `CGameMenu::TickMPEG` | at the end ONMPEGEND, CMPEG::Loop only for MPEG_LOOPING, no tick that frame; sceGsSyncPath after each tick |
| 0x39d7a0 | 0x381710 | `CGameMenu::RestartBackgroundMPEG(const char*)` | a new movie name (NULL: the same); a running movie is ended first, so it always restarts |
| 0x39db10, 0x39de90 | 0x381a10, 0x381d20 | `MakePrevButtonActive(bool)`, `MakeNextButtonActive(bool)` | the sound only when asked and the index changed; landing on the same control leaves it NORMAL; the recursion passes false |
| 0x39e380 | 0x382180 | `CGameMenu::LoadFromDesign` | CMemCard::Init / Uninit by USES_MEMCARD; SetNode through Add2dNode; MakeNextButtonActive(false); MPEG and MPEG_LOOPING |
| 0x39f1f0 | 0x382f00 | `CGameMenu::HandlePad` | only DOWN / UP and the stick's 4 / 3 move between controls (with the sound); a USB Enter (40 / 88) runs USBKBD_ENTER (42) |
| 0x39f7f0, 0x39f870 | 0x383500, 0x383550 | `DrawForeplane`, `Draw2dOnly` | during a delayed switch the fader opaque (node 0.99, bitmap 128) |
| 0x39f8f0, 0x3a0590 | 0x3835a0, 0x3842b0 | `Clear`, `ActionItem::operator=` | line tags 705 / 706, 411 .. 414 |
| 0x3a00c0 | 0x383df0 | `CGameMenu::CGameMenu` | m_memCardInit false, m_switchDelay -1 |
| 0x3a0d20, 0x3a0ee0 | 0x384a40, 0x384c20 | `DidStickMovePrev`, `DidStickMoveNext` | only 3 (up) / 4 (down) |
| 0x3a10a0 | 0x384e00 | `Add2dNode` | object->SetNode(node) after the node is made |
| 0x3b4750 | 0x3966b0 | `CUIListBoxSpec::CUIListBoxSpec` | the columns' RIGHT_JUSTIFIED / SCALE, SPEED (part A's compile-only lines, now marked); line tags 760 / 762 / 764 |
| 0x3b72b0 | 0x398f50 | `CGameDlgDesign::LoadFromRdr` | USES_MEMCARD; MPEG_LOOPING = 2 |
| 0x3b8520 | 0x399fe0 | `CTextSpec::CTextSpec(_zrdr*)` | RIGHT_JUSTIFIED (part A's lines; the clear moved to the start, as the release) |
| 0x3b8790 | 0x39a210 | `GetControlSpec` | SCROLLINGTEXT through the out-of-line CWrapSpec constructor; CENTER_VALUE in the inline CSliderBarSpec one (zui.h, part A's line) |
| 0x3bcfb0 | 0x39e610 | `CUIVariable::Format` | no " \n" after an array's elements |
| 0x3bd400, 0x3bd530 | 0x39ea70, 0x39ebc0 | `CUIVariable::DetachAll`, `Destroy` | the attached list emptied, its storage kept |
| 0x3bf0c0 | 0x3a0690 | `CWrapSpec::CreateDisplayObj` | LoadSpec with the relocator (part A's line, now marked); 560 bytes |
| 0x3c0dc0, 0x3c12d0 | 0x3a1d80, 0x3a2220 | `UninitSystemTuners`, `InitSystemTuners` | ten tuners: music 0.85 (was 0.5), sensitivity / inertia / dead zone per stick (the variables shared, STICK_INERTIA for STICK_ACCELERATION); TunerRebootHandler registered / unregistered |
| 0x3c0cb0, 0x3c0a00 | 0x3a27c0, 0x3a2a20 | `CSoundTuner::UpdateUIVar`, `CDialogTuner::UpdateUIVar` (inline, no fences) | groups 0, 3, 4, 5 / 2, 6 |
| 0x3c0bb0, 0x3c0aa0 | 0x3a28c0, 0x3a2980 | the sensitivity / dead-zone tuners' UpdateUIVar (inline, no fences) | the tuner's stick (was 1) |
| 0x3c26e0 | 0x3a36f0 | `CSoftKeyboard::ShowSkb` | nothing while a keyboard is shown; two USB reads (not until empty); m_ignoreUnchanged into the new static |
| 0x3c2930 | 0x3a3940 | `ShowNonScalingElements` | a set ChatRecipient shows recipient state 1 (the prototype's quirk gone) |
| 0x3c2bf0, 0x3c38b0, 0x3c6b10 | 0x3a3c00, 0x3a4820, 0x3a7720 | `PrepForDisplay`, `InvalidateDisplay`, `PrepSkbsForDisplay` | the bitmaps' nodes through SetNode (virtual) |
| 0x3c3ab0 | 0x3a4990 | `HandleUsbKbd` | key 51 (; :) types; Enter / keypad Enter: CancelIfUnchanged |
| 0x3c45b0 | 0x3a5310 | `HandleInput` | L1 + LEFT / RIGHT no longer move the insertion point; L2 / R2 do (at the chain's end); CIRCLE: CancelIfUnchanged |
| 0x3c58f0 | 0x3a65a0 | `CSkbKey::DoIt` | Enter: CancelIfUnchanged (not Apply) |
| 0x3c6d40 | 0x3a7940 | `CreateSoftKeyboard` | IgnoreUnchangedString last |

`CancelIfUnchanged` (port helper, no symbol; the release inlines it four times): with the
keyboard's IgnoreUnchangedString set and the UI variable's string equal to the text, the keyboard
closes as a cancel (ShutdownBegin, ON_SKB_CANCEL, the key-press sound) instead of accepting.

`0x3bef30` is new and the prototype's `__ct__9CTextSpecFR9CTextSpec` (0x3a0520) removed (the
coordinator's rows after the second agent's check; I had it as a position pair): 0x3bef30 is
**CWrapSpec's** compiler-made copy constructor, out of line: the CDlgObjSpec part (the UI variable
spec through 0x3bd8b0 (release)), the CTextSpec part inline (its table at 0x3bef9c, +0x8 .. +0x24
with the byte +0x12), then the CWrapSpec table (0x3bf018) and +0x24 .. +0x58, 88 bytes; its only
caller CScrollSpec::Copy (0x3beef8 (release)). The CTextSpec copy is inlined in every
CTextSpec-family Copy. The port's implicit copies serve: comment marks in zui_cleanup.cpp, no
source (0x3a0520 had no fence).

Source unchanged (offsets, slots, sizes; the marks say which): Init, dtor, MakeButtonActive,
InitButton (zui.cpp); the eight CreateDisplayObj / Copy rows of zui_spec.cpp, GetObjectSpec,
~CWrapSpec (zui.h); the eight of zui_cleanup.cpp, ~CScrollSpec; TickScaling, SetInsertPt,
OnAltKey, AddCasedChar, UiGetTextFromUser (addresses only). Compiler only (fptosi inline, other
registers): CSoftKeyboard::Tick, ReadIntPair, GetRdrArrayInt; `GetInt__5_zrdrCFv` 0x3c6950 has
no fence here (srcmarks: without source).

## New functions

| release | name | what | placed |
|---|---|---|---|
| 0x39e210 | `__vector_deleter` (the user's decision, row 183) | MSL vector base default constructor; caller 0x421620 (release) (Apps/FTS/hud) | comment mark, zui.cpp; compiler-made |
| 0x39fe90 | `LoadTtySound` (guess, sheet 2 row 398) | g_pTtySound = the TtySoundString sound | zui.cpp, after AddNode's fence |
| 0x3b8bf0 | `CWrapSpec::CWrapSpec(_zrdr*)` (guess, sheet 2 row 399) | the reader constructor out of line (moved from zui.h) | zui_spec.cpp, after CImageSpec::CreateDisplayObj |
| 0x3bef30 | `CWrapSpec::CWrapSpec(CWrapSpec &)` (guess) | compiler-made copy constructor (above) | comment mark, zui_cleanup.cpp; no source |
| 0x3c0b30 | `CStickInertiaTuner::UpdateUIVar` (guess, row 201) | inertia of the tuner's stick = 1 - value | zui_tuner.cpp (class from the release RTTI) |
| 0x3c1050 | `~CStickInertiaTuner` (guess, row 202) | detaches (implicit in the port) | comment mark at the class |
| 0x3c1a70 | `TunerRebootHandler` (the user's decision, row 203) | UIStoreOptions(0, 0), true | zui_tuner.cpp, file-local, before InitSystemTuners |
| 0x3c08d0 | `UpdateSystemTuners` (guess, sheet 2 row 400) | every set tuner's UpdateUIVar again; caller UIStoreOptions (zAnim) | zui_tuner.cpp, after UninitSystemTuners (the file's last) |

Row 203's first proposal `IOPRebootHandler` is also the name of st_menu.cpp's file-local
handler (Apps/FTS/state); the user chose `TunerRebootHandler` on 2026-12-04.
| 0x3c3390 | `CBmpWithNode::SetNode` (guess, row 200) | m_node = node (C2D's new virtual +0x20) | zui_skb.cpp, in the class |

## Removed

`CGameMenu::AddNode` (0x383b40): definition and declaration deleted, mark under its fence (its
caller CLoadMenu::PrepControls is gone). `CStickAccelerationTuner` (0x3a1fa0, 0x3a2920; no fences):
the class deleted, CStickInertiaTuner in its place. `CTextSpec(CTextSpec &)` (0x3a0520, no
fence): inlined in the release (above).

## Statics and data

Marked: the 24 new event names (zui.cpp 0x477af0 .. 0x477c00; zui_spec.cpp 0x4791a0 .. 0x4792b0,
the list box's never-matching lookup), "MENU_SCREEN" 0x477708 (new; "LOAD_SCREEN" 0x4776f8 lies
in `__RTTI__23CDblBufTextureRelocator`'s size range: a comment; zAnim's @5851 / @5853 are
removed), "SHUTDOWN" 0x477718, "REBOOT" 0x477728, theGame +548
0x48f0d4 (the shutdown state; zGame's member, this unit's row), RIGHT_JUSTIFIED 0x478b00,
CENTER_VALUE 0x478ce8, SPEED 0x4792c0, USES_MEMCARD 0x4793f8, MPEG_LOOPING 0x479430,
IgnoreUnchangedString 0x47a490; @1928 0x479dd8 ("STICK_INERTIA"), @2369 0x4798f8 ("", same bytes);
removed @2370 0x462980 (" \n"); c_arrUsb44Upper / Lower 0x47a0f0 / 0x47a100 (key 51's ':' / ';',
edited); the six member-function constants @2237 .. @2499 0x44c198 .. 0x44c1e8 (SetPressed /
SetNormal / SetActive one vtable slot further); `__vt__...CBmpWithNode` 0x48bbc0; the new
g_bSkbIgnoreUnchanged 0x48e858; the tuner words: new 0x48e830 .. 0x48e848 (s_pBrightnessTuner,
s_pStickTuners[2][3]; guess: the names), removed _pMusicTuner .. _pStickDeadZoneTuner (marks
under their fences, definitions deleted; s_pMusicTuner is 0x48e82c inside _pSoundTuner's row,
s_iTunerRebootCallback 0x48e850 inside _pDialogTuner's). Size-only: _pSoundTuner, _pDialogTuner,
init$1792.

Compared by bytes, every row of the six files (exact ones too): 1247 string-literal references
(every string both sides hold is byte-equal; the new ones above), 361 data-word / object
comparisons of the files' data rows (the differences: @1928, the two USB tables, vtable words),
the one jump table (DoIt @5928, 0x463230 / 0x47a190 (release): the same ten cases), every
lui / ori / li constant (the differences are the changes above: sizes, line tags, alpha 80,
60.0, 0.5, 0.85, 0.99, groups 3 .. 6, events, key 51 / 40 / 88). Global flag loads compared per
row (flags.py): the new ones are m_switchDelay, m_memCardInit, m_loopMovie, the design's bytes,
g_pActiveSkb in ShowSkb, the new skb static, theGame's selection sound (inline
PlaySelectionSound); all written.

## Exact pairs edited

- `CGameDlgDesign::CGameDlgDesign` (0x39cd30, zui.h): the port clears the new m_usesMemcard (the
  release leaves it; LoadFromRdr writes it).
- `CMenuState::RestartBackgroundMPEG` (0x395000, st_menu.cpp, Apps/FTS/state): compile only, below.

## Touched outside the module

- `src/gamez/zGame/zgame.h` (zGame, checked): CGameMenu's three new members, the two
  MakeXButtonActive(bool) and RestartBackgroundMPEG(const char*) signatures, AddNode's declaration
  deleted (comment); plain comments, no marks (zGame's check stays ok).
- `src/Apps/FTS/state/st_menu.cpp` (checked; its waiting lines finished): LoadTtySound in
  CMenuState::Init and IOPRebootHandler (with a menu), `_pLastTexHandle = NULL` after each Load
  in CMenuState::Tick, OnPop passes NULL, GetMenuEvent's twelve entries by name; marks 0x396330,
  0x395e10, 0x395c60, 0x3956d0 updated. Compile only: `CMenuState::RestartBackgroundMPEG()` passes
  NULL (the release's tail call passes its own a1, see below).
- Notes: "Done" added to the owed lines of stage4-Apps-FTS-state.md, stage4-zInput.md,
  stage4-zTwoD.md, stage4-zUtil.md, stage4-Apps-FTS.md.

## Other modules must follow

- **gamez/zAnim**: UIStoreOptions (0x1d3ba0 (release)) calls `UpdateSystemTuners` (declared in
  zui.h). LOAD_SCREEN / MENU_SCREEN moved from `UISwitchMenu` into `CGameMenu::SwitchMenu`: the
  release's UISwitchMenu (0x1d5db0) has no strcmp / theGame.Switch for them (the prototype's at
  0x1d5698 .. 0x1d580c), the only two strings are zui.cpp's 0x4776f8 / 0x477708, read by SwitchMenu
  alone (0x39c968, 0x39c99c (release)); the port's UISwitchMenu still switches at once for them,
  so SwitchMenu's branches are reached only from menu-stack commands until zAnim follows. Only the
  new zAnim function 0x1d2d20 (call 0x1d2dd8 (release)) passes a movie name to
  CMenuState::RestartBackgroundMPEG, which passes it on in the release (fts_state.h's declaration,
  st_menu.cpp's tail call: Apps/FTS/state / zFTS); UISetMission passes 0. UiApplyStickPreset's
  variable is "STICK_INERTIA" (0x463c18 (release)) = 1 - stick 1's inertia (pad +0x1ec), at
  0x1d3ab8 and 0x1d3dc4 (release); the port's still writes "STICK_ACCELERATION". Done (zAnim
  part C, 2026-12-04: `stage4-zAnim-c.md`); CGameMenu::HaltBackgroundMPEG (zui.cpp, zgame.h)
  now answers whether it ended a movie, which the release's UISetMission reads.
- **Apps/FTS/hud**: 0x421620 (release) calls 0x39e210 (compiler-made, no source).

## Behaviour risks for stage 5

- Every menu switch now waits three frames with the screen black (fader opaque, backplane hidden);
  the menu takes no pad input meanwhile.
- Background movies of TYPE MPEG no longer loop (only MPEG_LOOPING); OnPop restarts a running
  movie from its start.
- Designs with USES_MEMCARD run CMemCard::Init (the port's card layer), the next design without it
  Uninit.
- LEFT / RIGHT no longer move between a menu's controls; in the keyboard L2 / R2 move the cursor
  (L1 no longer); IgnoreUnchangedString keyboards cancel an unchanged text.
- PreGetSprPacket skips re-uploading the same texture: a texture changed in memory between two
  draws would show stale.
- Until zAnim follows: the port's stick presets write STICK_ACCELERATION, which no tuner listens
  to (the inertia preset is lost), and UISwitchMenu's LOAD_SCREEN / MENU_SCREEN switch without
  SwitchMenu's delay.
- Both sticks share STICK_SENSITIVITY / STICK_INERTIA / STICK_DEADZONE; music starts at 0.85; the
  sound and dialog tuners drive groups 3 .. 6 too.
- The release's CTeleType inline constructor leaves m_pause unset (the port 0); CUIVariable::Format
  gives array elements run together.

## Corrected on the way, not release changes

- CSliderBar::m_centerValue (zui.h, part A's comment): the inline constructor sets 0.5 in the
  release (CSliderBarSpec::CreateDisplayObj 0x3b440c (release)), not unset; the port's value was
  already 0.5 (comment only).
