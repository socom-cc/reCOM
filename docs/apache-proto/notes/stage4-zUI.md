# Stage 4: gamez/zUI (SOCOM 2 prototype)

Part 1: the display objects, the UI variables, the tuners. Part 2 (below): the menus and the specs of the dialogs. Part 3 (at the end): the soft keyboard.

Files of this part: `src/gamez/zUI/zui_2d.cpp`, `zui_var.cpp`, `zui_tuner.cpp`, and what belongs to them in `zui.h`. Map rows of the three
files: 208 deviating, 59 new, 19 removed, 39 exact. Written 2026-12-23.

Second agent (part 1, 2026-12-23): no fault. Fresh seeds of all the tests here but the specs of LISTBOX and four more types, and a new one of the list box (`AddItem` with an index, `RemoveItem` of the
first, last and selected row): the differences are those named under "Checks", and two more that are explained: a row by itself (`ListItem(const char*)`, 0x3ef330) takes the list's colour where
the target reads a byte its constructor leaves unset (+0xc4), and the test's `~CPopUpDialog` is a stand-in that does not free `m_child` (the source does, as 0x1f7b10). `FADECURSOR` is read by the
specs too (0x404bb8). `Set` with an empty list on an empty list still updates the dependents (`zrdr_equals` 0x27a080 calls no two empty arrays equal), in both. A quirk kept: the pop-up cuts its
text into lines before it takes the command's `COLOR`, so they have the previous one (0x3f18d0, 0x3f1900).

Method: every deviating and new authored function read in the instructions of `s2_proto.elf`, then nearly all of them run against our
compiled source (see Checks). Ghidra read-only. Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**Command records.** A UI command's record is 16 bytes: the object's type and number, the first name at +0xa, a value in 16 bits at +0xc.
A list box's has 20 (a second name at +0x10), the map's `PAN` 32, the pop-up's 236.

**Valves.** Texts, buttons and what is made from them have a second command, `VALVE`: it shows a valve's value, "0" without one. It leaves
`*result` alone. The commands of the derived classes (`Scroll_Up`, `Continue`, `Selection`, `SetValue`, `Start`) are numbered one higher for it.

**Languages.** A `CAPTION` that is a message id ("_...") is kept as its number (`CLocale`) in the record of a text and of the pop-up. Several
strings in a `CAPTION` are one text.

**Wrapped text** (`CWrappedText`). `SetString` (0x3fca60) cuts the text into lines, each a string of its own: at the last space that fits, at a
line feed, and after `#C` with three colour bytes. SOCOM 1 had one string for each word. The text stands three pixels higher, has a clip box
of its own, and is drawn only where it is on the screen (`zVid.renderHeight`). `AUTOSCROLL`: a text higher than its box ends at the lower edge.

**Teletype** (`CTeleType`). Its text can have any length. The cursor is opaque while the text is typed and pulses in a pause; it is 8 wide (was
20). `FADECURSOR` fades it when the text is done. A step types a whole UTF-8 character.

**Secure text** (`CSecureText`, new). It shows a `*` for each character. Its spec is part 2's.

**List box.**
- Four new commands: `AddItem`, `RemoveItem`, `GetContents` (writes the rows into a UI variable), `RemoveAllItems`. `Highlight_on` and
  `Highlight_off` are 2 and 3 now.
- A row is a `ListItem` with virtual functions (48 bytes), made from the entry itself. A column can be a text, an image (the entry is a number,
  the index into the column's textures), a timed text or a wrapped text. A row is as high as its cell with the most lines.
- `HIGHLIGHT_OFFSET` puts the bar lower; the bar is clipped to the window.
- When the list becomes active, the selected row's `FOCUS_ANIM` and the list's `ONACTIVATE` anims run. These and `ONFOCUS` get the row's
  `USERDATA`, else its text. They are looked for in the global anims only.
- A list that takes no input leaves the pad to the others.

**Pop-up.** Each button has `HCENTERED` and a `SCALE`; the text's scale and width come before the text, which wraps when it is set.

**Buttons.** A state is shown by functions (`LoadStateBitmap`, `SetCaptionScale`, `SetStateColor`, `SetPulse`), in place in SOCOM 1. A slider
that is moved to the value its variable has already changes nothing.

**Gone:** the ticker tape (`CTickerTapeText`), the cycle button (`CCycleButton`), and their specs.

**UI variables** (`zui_var.cpp`). A variable is a `UIVarMixin` too, so it can hang on another variable. It can have a function that is called when
its value changes (+0x28; no function of this part sets it). `Set` compares first and does nothing when the value is the one it has;
`SetReal` and `operator=` do so too. When the string table is full, `OnOverflow` (0x409550) moves the strings in use to the other table and
adds the new one there.

**Tuners** (`zui_tuner.cpp`). Music starts at 1.0 (was 0.85). A default is set only when the variable does not have it. The sound volume
applies to group 14 too.

## Which data it can load

The commands in the archives are finished records. Those of SOCOM 2's prototype have the sizes above (see Checks); SOCOM 1's do not, and
the port's zAnim takes none of SOCOM 1's archives (`stage4-zAnim.md`). So the objects take SOCOM 2's commands only.
The dialogs (`.rdr`) are part 2's (below).

## Guesses

Names made up here:
- `zui.h`: `m_onchange`, `m_onchange_arg`, `CUIVariable::SetReal`; `m_autoScroll` (the wrapped text and its spec), `m_fadeCursor`,
  `m_highlightOffset`; `ColumnData`'s `m_textures`, `m_textureNames`, `m_strings`; `CUIListBoxAnimCmdHdr` and its `m_uivar_index`.
- `zui_2d.cpp`: `m_width`, `m_height`, `m_tex` of the image cell, `m_text`, `m_wrapped`; `g_nWrapClipOffset`, `g_nTtyCursorWidth`,
  `g_nTtyCursorOffset`, `g_nListClipOffset`; the pop-up record's `text_number`, `hcentered`, `scale`, `unused40`, `unused41`; the file's helpers
  `PopUpParseCaption` and `PopUpSetButton`.
- `zui_var.cpp`: `s_nOverflow`.

The type of `m_onchange_arg` (`void *`) is a guess. The buffer of `CSecureText::SetString` has 256 bytes here; the stack frame allows 253 to 268.

## Quirks of the target kept in the source

- A cell with an empty text is written by `GetContents` as the number 0.
- The wrapped text drops empty lines. The three colour bytes of `#C` are read as signed numbers.
- `CTeleType::SetString` takes no notice of its `localize` argument.
- An image cell loads its picture twice.
- `AddItem` with an index puts the row before the selected one, whatever the index is.
- `ClearItems` deletes the spec's font though `m_font` may still point to it; the port keeps the font.
- The number of a list box's second name is cut to 8 bits when it is stored.
- In the pop-up's record the `SCALE` of `NO` is read but never used. A `YES` without a `CAPTION` clears the name of `NO`'s. A button that is
  missing sets the dialog's own vertical text offset to 0. With a message id the byte of the name is what a register held.
- A `Valve` command of a button leaves `_szCaption` on a buffer that is gone afterwards.
- A row of several lines is skipped as a whole when its first line is above the window.
- `CRenderableString::ParseZAnimCmd` reads the first entry without looking whether there is one.
- `CSecureText::SetString` does not cut a text that is longer than its buffer.
- `Destroy` leaves a variable's value word and its callback.

Where the port differs (`SOCOM_PORT`, or a comment "port:"): it clears members that the target's constructors leave unset (a text's message number,
a copied variable's callback, `m_colorSet`); a column without textures (the target divides by 0), `RemoveItem` with a number that is not
there and an event anim that is not found do nothing; with no row selected the arrows are opaque (an unset register).

## Where the source stands apart from the map

- The buttons' new functions and `CPlainBmp::SetPulse` stand in `ztwod.h` (zTwoD's file, zUI's rows); their marks are at the end of `zui_2d.cpp`.
- `ListItem::~ListItem` (removed: inlined) stands in `zui.h` since part 3, below the class it deletes (`CListItemTypeImpl`, which moved there with it).
- `CUIListBox::IsItemVisible` is gone in the target. Its only caller, `RequestGameInfo` (zNetwork), dropped it there and, since zNetwork, here.
- The SOCOM 1 mark of `CTickerTapeText`'s destructor (0x3b17e0 (release)) had no fence and no function to stand on any more. It is a plain comment
  now, with the same text; the release check would not pass otherwise.

## Touched outside this part

Same behaviour, no marks.
- `gamez/zUI/zui_spec.cpp`: `AUTOSCROLL` and `HIGHLIGHT_OFFSET` are read; the types `CYCLEBUTTON` and `TICKERTAPETEXT` and `CCycleButtonSpec`'s
  constructor are gone, with their classes.
- `gamez/zUI/zui_cleanup.cpp`: the functions of `CCycleButtonSpec` and `CTickerSpec` are gone. Their fences stay, for part 2's marks.
- `gamez/zTwoD/ztwod.h`: the button's functions (above).

## Checks

- Compile sweep, no failure: `gamez/zUI` 7 units, `gamez/zTwoD` 9, `gamez/zAnim` 9, `Apps/FTS` 39 and every other directory with units under
  `src/gamez`. The program was not linked or started.
- `srcmarks.py --all`: exit 0, with and without `--lane apache-proto`. zUI with a row for it in memory only: the three files have no finding but
  the one named above (`~ListItem`) and the uses of `_zrdr::GetInt`, a row of part 3.
- `literals.py`: 1020 literals, 0 off. `audit docblocks`, `audit source-trace`, `audit docs --strict`, `guard provider`: ok.
- `diff4.py` was read for every "compiler only" mark; the strings differ only where the code does.
- Record sizes: every UI command in the prototype's six `*ZANIM*.ZAR`: the objects' records have 16 bytes, the list
  box's 30 have 20, the map's 144 `Pan` records 32, the 1155 pop-ups 236, all as our structures.
- Emulator, the target's instructions against our compiled source; members, answers, calls, records and GS packets compared as whole words:
  - all 15 kinds of objects with random members and calls: 1550 runs, and 330 more for what those
    seldom reach (the typing teletype, pictures named by a variable, rows with anims). The differences left: a list whose selected row does not exist (above),
    and `RemoveItem` of a row that is not there, where only the target stops, and twice a row without cells
    (its text is read from address 0; ours does not ask for it when the anim is not found). The
    pop-up record's name byte beside a message id was left out (what a register held);
  - specs from random dialog data through `CreateDisplayObj` and `LoadSpec`, 14 types: 790 runs, 0 differ;
  - a list's row by itself (constructors, all kinds of columns, every function): 200 runs, 0 differ;
  - the variables and their manager (among them saving, loading, a full table): 150 runs, 0 differ; the tuners: 40 runs, 0 differ;
  - `C2DVisual::Render` at four opacities: 0 differ.
- Stand-ins on both sides, so not tested: the memory manager, the C library's text and number functions; `CZAnim`, `CZAnimMain`, `CZAnimSet` and
  `CZAnimArgList`; `CValve`'s `Create`, `GetByName` and `MakeCallbacks`; `CLocale`; `CAssetList::GetTexHandle`; the relocator; `FetchMissionFontsRdr`;
  `CNode`'s and `CVisual`'s functions; `CSaveModule`; `zVid_Scissor`; and of part 2 `GetLocalAnims`, `GetUICommandType`, `PlaySelectionSound`,
  `PlayCountSound`, `DidStickMovePrev`, `DidStickMoveNext`, `UiGetDirStickMoved`, `GetStickDir`, `IsStickNearCenter`, `UiGetCurMenu`,
  `CGameMenu::RunEventAnim`, `GetMenuStack`, `CMenuStack::KillPopUp`; for the tuners `CSnd::SetGroupVol`, `CPad::SetDeadZone`,
  `CPad::SetSensitivity`, `CVideo::Brightness`, `UIStoreOptions` and the two registration functions of the IOP manager.
- Members that the target's constructors leave unset got the same number on both sides.
- Not run, only read, apart from single branches: `CUIListBox::AddItem` with an index, an own font of a button or a text, `~CUIVarManager`, `~C2DVisual`, `~CScrollText`, `~C3StateButton`, `C3StateButton::Tick`, `CUIMapCtrl::SetNode`, `Get2DVisual`, the two
  speed factors, the empty virtual functions, the thunks and the library's vector functions.
- The test hooks compile with and without the trace, but for `spawn/hook_spawn.cpp`: it uses members of `zdb::CDynTexList` that are private;
  that class is zTexture's and was not touched here.

## Open points

- Part 2's points are done (below).
- hud: the two positions of `stage4-zTwoD.md` (`WordIntersectionTest`, `CZLineMap::TickWayPoints`) are untouched, and nothing here moves them.
- Setting an integer variable: the target leaves a variable alone that is an INTEGER with that value already. Still without the test here: `st_exit.cpp` and `st_mpexit.cpp` (`setInt`;
  0x4b6460, 0x4b66f0, 0x4b6d20, 0x4b7160, 0x4b747c, 0x4e47d4), and zLobby (0x43ade8, 0x43b0a8, 0x44917c, 0x436e90, 0x43ab48, 0x43af58). Only superfluous updates.
- Sound group 14 goes to SOCOM 1's sound module as it is (`port/compat/snd989.c`); whether that module knows it is not known.

# Part 2: the menus and the specs of the dialogs

Files of this part: `src/gamez/zUI/zui.cpp`, `zui_spec.cpp`, `zui_cleanup.cpp`, and what belongs to them in `zui.h` and to `CGameMenu` in
`zgame.h`. Map rows of the three files: 134 deviating, 42 new, 38 removed, 26 exact. Written 2026-12-23.

Second agent (part 2, 2026-12-23): no fault. Fresh seeds of the tests here, and new ones: the pad with a pop-up open (20 menus), a missing font texture (10 menus, 42 missing), the fade frame
by frame with a second switch, `POP_TO_MENU_STATE` and `Clear` (21 scenarios): 0 differ (`stage4-zUI-2/checker/emu/t_chk.py`). Read against the instructions: what the author had only read
(below), the 52 event numbers against the target's table (0x3e9a00), `st_menu.cpp`'s order of making, resetting and freeing the buffers. Three comments corrected.

## What SOCOM 2 changed

**Dialogs.**
- `CGameMenu::LoadDialog` (0x3eaf60, new) reads a dialog and builds the menu. `Init` and `SwitchMenu` call it, also without an archive of anims.
  A dialog that is in no archive is read from `data/common/zrdr/dialog` (was `data/common/dialog`).
- All libraries of a dialog are loaded with one call (`LoadDesignLibs`), so one that the last dialog had too stays loaded. A library's name can come
  from a UI variable (`UIVAR` and the variable's name in `LIBRARIES`).
- A control or object has an `OPACITY`, which its node gets (`CGameMenu::AddNamed2dNode`, 0x3ecb50, new; in place three times before).
- The anim script is loaded from the archive or from its file, no longer from both.
- A font texture that is missing is reported and left out.

**Changing the menu.** The menu fades out for half a second first, if an anim has opened the fader; only when the fader is full do the three frames of the delay count.
Meanwhile the pad does nothing. The name `POP_TO_MENU_STATE` leaves the running state for the menus.

**Input.** While `m_input_suspend_time` (the command `SuspendMenuInput`) runs down, `Tick` keeps the pad away. The on-screen keyboards are used only
in a menu whose `AllowSkbInput` (0x3ebfa0, new, virtual) says so.

**Textures** (`CDblBufTextureRelocator`). Three buffers of 40, 40 and 20 percent of the texture area (were two halves), each with the texture it holds. A
texture that is still in any of them is not sent again. A texture larger than the area less one megabyte goes to the first two in turn, all others to the
third. `AddBuffers` and `ResetBuffers` are new.

**Events.** `ON_SKB_APPLY2` is 15 and every later event is one higher; 46 to 51 are new, from `CLAN_MESSAGE_ID_ERR` to `MP_EIGHTY_READY`.

**Specs.**
- `SECURETEXT` (`CSecureTextSpec`, new).
- A list box's column: an image has `SIZE` and `TEXTURES` (`LENGTH` and `WIDTH` are gone) and nothing else; a text can be `WRAPPED_TEXT` and has
  `MAXWIDTH`, 1000 without it. A `POSITION` that is missing is 0 now.
- A button's caption that is a message id ("_...") shows the message.
- `CYCLEBUTTON` and `TICKERTAPETEXT` are gone.

**Not in it any more:** the fader is not set full when a menu is drawn. `Clear` empties the texture buffer and keeps its storage.

## Which data the finished code can load

Every dialog of SOCOM 2's prototype that lies in its archives: 105 `dlg*.rdr` (`UI/READERC.ZAR`, `UI/READERX.ZAR`, `READERC.ZAR`, `SP/M51/READERM.ZAR`;
`UI/READERM.ZAR` is an empty file). Each went through the target's instructions and through our source: read, built, used, torn down, nothing different.
They hold 3 `SECURETEXT`, 1099 `OPACITY`, 32 image columns, 48 timed columns, 1 wrapped one, 18 `HIGHLIGHT_OFFSET`, 6 `AUTOSCROLL`; two take a library's
name from a UI variable. No object type of theirs is unknown to us.

SOCOM 1's dialogs still load, with these losses: ticker tapes and cycle buttons are left out (a trace line says so); the image columns of a list have no
textures, for they name none, and have no size. The commands in SOCOM 1's anim archives do not fit (part 1).

## Guesses

Names made up here: `CDesignDlgObj::m_opacity`, `CDblBufTextureRelocator::_arrLastTexHandles`, `s_szMessage` in `LoadDialog` (0x5df9f0; nothing
found reads it) and its size, 256. The names of the new functions are the approved ones.

0x400cd0 was called `ActionItem::ActionItem` in the map until 2026-12-23. It copies a string at +0, a texture (+0xc), floats, a byte (+0x18), a colour (+0x24) and a scale
(+0x30): it is the copy constructor of `C2DButton::ButtonState`.

## Quirks of the target kept in the source

- `LoadFromDesign` has room for 12 library names and does not check it. The port stops at 12.
- `UIVAR` in `LIBRARIES` whose variable holds no text asks for a library called `UIVAR`.
- An image column without `SIZE` has the size of the image column before it (the first one: an unset local; 0 here).
- `SPEED` without a value leaves the list's speed unset.
- `CRadioStrip` takes every option for a `CCheckBox`; with another type it would read behind the object.
- The limit for a big texture is compared without sign: with an area of less than one megabyte no texture is big.
- `Tick` fades with `g_pFaderNode` without a test: with a switch pending after `Clear` it has none. The game does not get
  there: only `SwitchMenu`, `LoadFromDesign`, `Init` and the destructor call `Clear`, and they leave the fader full or make a new one.
- `SwitchMenu` prints an empty text for `dlgHype` and `dlgNetLogin`.

Where the port differs: `MakeButtonActive` and the commands 7 and 8 do nothing for a node without a 2D object (the target calls through a leftover
register). `MakeButtonActive` with a name that is not found changes nothing; the target looks that register up in the list, so right after a command
8 the control of that command becomes the active one. Members the target's constructors leave unset are cleared, and `snprintf` fills `s_szMessage`.

## Where the source stands apart from the map

- `CUIVariableSpec`'s copy constructor (removed: inlined) stands in `zui.h`; its fence is in `zui_cleanup.cpp`.
- The specs' destructors and constructors that the target has out of line stand in `zui.h`, as before; the constructors' marks are at the end of the
  three files, as those of `C2DFont`'s destructor and `InitDefaults` (`ztwod.h`).
- `CSecureTextSpec` has its functions in `zui_cleanup.cpp`, where the target has them.

## Touched outside this part

No marks.
- `zui.h`, part 1's `ColumnData`: it has the destructor that `~CUIListBox` holds in place (0x3f8a0c): the names of a column's textures were
  never freed.
- `gamez/zGame/zgame.h`: `CGameMenu`'s new functions; `m_ReaderName` stands where the target has it.
- `gamez/zNode/node_assetlib.cpp`: a comment (`LoadDesignLibs` has its caller now).
- `Apps/FTS/state/st_menu.cpp`: forced by the relocator. `Init` calls `AddBuffers`, `UnInit` `ResetBuffers`, `Tick` forgets all three textures. Checked against
  0x4b8608, 0x4b83a4 and 0x4b843c. The rest of the file is still SOCOM 1's ("Open points").

## Checks

- Compile sweep: every directory with units under `src/`, 253 units, no failure. Not linked, not started. The test hooks compile with and without the
  trace, but for `spawn/hook_spawn.cpp` (part 1's checks say why).
- `srcmarks.py --lane apache-proto --check gamez/zUI`, with a row in memory only: nothing is left of these three files' rows. Left are `~ListItem` (part 1)
  and the use of `_zrdr::GetInt` in `zui_spec.cpp`, a row of `zui_skb.cpp`. `--all`: exit 0, with and without the lane.
- `literals.py`: 0 off. `audit docblocks`, `audit source-trace`, `audit docs --strict`, `guard provider`: ok.
- `diff4.py` was read for every "compiler only" mark, `strcmp.py` for the strings.
- Emulator, the target's instructions against our compiled source; answers, members, records, UI variables and the log of calls compared as whole words:
  - whole menus from random dialogs (read, built, then 8 to 18 steps of pad, commands, switches, movies, drawing, destroyed): about 300. One differs: the name
    that is not found (above);
  - all 105 dialogs of the prototype in the same way, twice, the second time with half of the controls disabled: 0 differ;
  - specs from random data, 15 types: read, copied, deleted, object made, used: 10 to 50 runs for each type, some with extreme numbers (the biggest and
    smallest 32-bit ones among them): 0 differ. `CCounterSpec` ran in the menus;
  - what stays allocated after a spec and its copy (120 runs) and after a menu (12 runs): the same on both sides;
  - the relocator: 150 runs, the stick's functions: 150 sequences, `ParseButtonAnim` and `GetButton`: 356 cases: 0 differ.
- Changed instructions in the target as a control: 200, and each that nothing noticed was looked at. Found that way: the test did not compare a list's
  columns, the UI variables a spec names and the control inside a handler button; it does now. The others cannot be noticed: a pointer tested against NULL
  twice, a base class's table that is overwritten, a jump to the next instruction, a value written twice, sizes given to `new`, a member that nobody sets,
  signed against unsigned at a small count, a table that always compares "ONACTIVATE", and in `DidStickMoveNext` and `DidStickMovePrev` the part that answers 5.
- Left out of the comparison: `m_width` of a column when the list has no `SPACING` (the target's is an unset local's).
- Stand-ins on both sides, so not tested: those of part 1 but for this part's own functions, which ran here; `CNode`'s functions,
  `CAssetMgr::GetLoadedLibRef` and `ReleaseLibRef`, `CGameMenu::LoadDesignLibs` (its libraries are logged), `CAssetList::Clear`, `CDynTexList::Add` and
  `Clear`, `CGSTexBuffer`'s functions (but the relocator's own test counts them), `CTexManager::doAddBuffer` and `WipePktBuf`; `CMPEG`'s functions; `CSched_Manager`'s;
  `CGame::Pop` and `Switch`; `CMenuStack`'s functions, `GetMenuStack`; `CZAnimMain::LoadZAR`, `Load`, `GetAnimSet`, `CZAnimSet::Start`, `Stop`, `Unload`; `CMemCard::Init` and
  `Uninit`; `CSnd::GetSoundByName`; `RegisterMenuNode`, `UnRegisterMenuNode`, `CPipe::RenderUiNode`; `zrdr_read` and `zrdr_free` (the dialog's data is handed in);
  `Reboot`, `Unload_MissionReader`, `zSysFifoEnable`, `zSysFifoDisable`, `zSysFifoEnd`, `GetKeyReadThisFrame`; and the keyboards' `SkbHandleInput`, `TickSkb`, `PrepSkbsForDisplay`,
  `InvalidateSkbsDisplay`.
- Not run, only read: `HandlePad` with a pop-up open, `RestartBackgroundMPEG` when the movie does not start, a
  font texture that is missing (0x3eb6f8), `TakeDrawPacket`, `Add2dNode`, `~C2DFont`, the default `GetChild`, `__sinit_zui.cpp` and what is left of
  the library's vector and string functions.

## Open points

- Part 3's points are done (below).
- Apps/FTS:
  - `CExitMenu` (0x4b79a0), `CLoadMenu` (0x4b9e20) and `CMPExitMenu` (0x4e5f20) have an `AllowSkbInput` of their own that answers no. Ours use
    `CGameMenu`'s, which answers yes, as SOCOM 1 behaved.
  - `st_menu.cpp`'s table of event names (for the command that raises an event) lacks the seven new ones. It uses the names, so the new numbers fit.
  - The target's `CMenuState::Tick` does not call `PreGetSprPacket(NULL)` before it loads the buffers; ours still does.
- zMPEG / Apps/FTS: `st_core.cpp` still calls `CMPEG::Run` with three arguments.
- zAnim's list (`stage4-zAnim.md`, "Owed by other modules") is settled for the pop-up's record and `CRenderableString::TickZAnimCmd` (part 1) and the reader of
  `m_input_suspend_time` (here).
- Apps/FTS, `st_menu.cpp`, also: `CMenuState::Tick` empties a message queue after the menu's tick (0x4b82fc to 0x4b8354, queue 0x584090, each to the state's virtual at +0x28); `Init`
  (0x4b84b0) loads the locale "UIMn", `UnInit` (0x4b80e0) unloads it; the branch of `m_skip` no longer sets up a net game.
- With SOCOM 1's data: its archives of anims are not read (version), so in a dialog with `ANIMATIONS` nothing opens the fader and the menu stays black, as before this part; a switch still works.
  A texture above 278,528 bytes needs a buffer of about 530 KB (SOCOM 1's halves held about 663 KB), so a larger picture is not sent; the target has the same limits.
- Port hooks: `CGameMenu::m_ReaderName` holds the coming dialog during the fade; `port/test/fake_pad_anchors.cpp`, `hook_memcard.cpp` and `hook_state.cpp` take it for the present one and may
  press while the pad is kept away.

# Part 3: the soft keyboard

Files of this part: `src/gamez/zUI/zui_skb.cpp`, `zui_skb_edit.cpp` (the typed text), `zui_skb_korean.cpp` (Korean letters), `zui_skb_srv.cpp` (what all keyboards share, and the
command `GetTextInput`), and their header `zui_skb.h`. Map rows: `zui_skb.cpp` 34 deviating, 35 new, 46 removed, 9 exact; new 48, 78 and 55, and `ReadIntPair`. Written 2026-12-23.

Second agent (part 3, 2026-12-23): one difference that the note did not name: `WrapText` at bytes above 127 (below, "Where the port differs"); kept. `ReadIntPair` is SOCOM 1's function, not a new one; the map is
corrected. Again with fresh seeds, 0 differ: keyboards at random, two lines, changed keyboards, 516 Korean sequences; new, 0 differ: the USB keyboard's codes 0 to 109 with each modifier, 1632 sequences of pad
buttons, Caps Lock with Shift and L1. Read: about 65 functions, all callers from outside, the tables, the 29 records of `GetTextInput` in the prototype's archives. Not compared: the static initialisers, the library's functions.

## What SOCOM 2 changed

**One set of things for all keyboards.** Texts, cursor, highlight, legend, the lights of Caps Lock and Shift and the background belong to the unit now and hang below one
common node. A keyboard keeps its grid, its keys, its pictures and its places. "srv" is this shared part; it talks to nothing outside the game.

**The command.** `GetTextInput` has a record of 172 bytes with its own parser (0x417890, in `UICommandTable`): variable, purpose, name of the keyboard ("KEYBOARD" without one), limits in bytes
and in characters, titles for the keys `MsgPlayer` and `Action2`, `UiVar2`, `NoDQuote`. `SetSkbPurpose` and the valve `SkbMaxChars` are gone.

**Keys.** A key is a kind and a character of 16 bits. New: `Switch<n>` (to another keyboard of `SwitchTargets`, at once, the text stays), `MsgPlayer` (a second text, a player's name),
`Action2` (Enter raises `ON_SKB_APPLY2`), `WideNarrow`, `Dakuten`, `Handakuten`, Korean letters. `Alt` is gone. A number in the grid is a character.

**The text** is UTF-8, in one or two lines (`UserStringLineHeight`), broken at spaces. A character that is too wide or beyond a limit is refused with the negative sound.
Enter with nothing but spaces, or with an unchanged text where `IgnoreUnchangedString` is set, is a cancel.

**Pad and USB keyboard.** Not only a held direction repeats now, faster and faster (`RepeatDelay` and the three other values), but CROSS, L2 and R2 as well. `TickSkb` takes
the menu for that, and shows the USB keyboard's sign after `IsKeyboardConnected`.

**Korean letters** are put together by rules from the data (`KoreanInputRules`): a syllable that is not finished changes with each letter, and Backspace takes one letter from it.

**Backgrounds** can be made of up to 10 pieces, in four kinds (plain or with Shift, with one or two text boxes).

## Which data the finished code can load

- SOCOM 2's prototype: all 12 keyboards of `/UiParams.rdr` (`READERC.ZAR`), 74 to 79 keys in 7 rows each, went through the target's instructions and through our source: nothing different.
  The data has no `KoreanInputRules`, no Korean, kana or `WideNarrow` key and none of `UsbKbdOn`, `UsbKbdMode`: that code ran with made-up data only.
- SOCOM 1's data: checked with keyboards in its form (only the tags its executable reads, a key `Alt`). They load, open, type and close, as in the target. `Alt` is no key any more.
  The port reads none of SOCOM 1's anims, so with that data no command opens a keyboard. Were one to come, with its shorter record, the port takes defaults for what is missing: no limits, no titles, the
  keyboard "KEYBOARD"; if that is not in the data, `skb_done` is set at once and nothing waits.
- `SkbWidth` without a value is the screen's width (`zVid.renderWidth`; was 640).

## Guesses

- `zui_skb.h`'s name; the members' names; the names of the unit's variables, the structures and the enumerations. Class and function names are the approved ones.
- 0x41c3d0, an empty function called after `InvalidateUserStrings`, has no name in the lists: `InvalidateUserStrings2`.
- `g_szSkbStartText` (0x5dfb10): the text a keyboard starts with. Nothing found writes it, so it starts empty.
- `ComposeRange` in the port (below): that the part's own place was meant.

## Quirks of the target kept in the source

- `UpdateSkbBackground` after a `Switch` key gets the old keyboard.
- `SetupUserStrings` counts bytes, not characters, for the insertion point.
- With Shift, a big kana becomes the small one in front of it.
- The letters of a Korean keyboard ignore Caps Lock.
- The kana modes and `FlushRomaji` are never reached: nothing sets `g_iSkbRomajiPending`.

Where the port differs, each at an `SOCOM_PORT` or a comment in place:
- CROSS on a place without a key types the character 0: the insertion point moves on, the text stays. The next character then goes behind the text's end, and the target ends with the
  string's exception. The port takes the end of the text.
- `MoveHighlight` never ends in the target when the row or column has no other key. The port stops after 1000 steps.
- `ComposeRange` never ends in the target once the first part of a pattern of several fits (0x4137e8). The port looks for the next part behind it.
- `RemoveLastJamo` reads in front of the stack when the letters left make no syllable; the port answers 0.
- Characters outside 0 to 255 are no spaces; the target looks them up outside the C library's table.
- `WrapText` (0x41c510) takes the bytes of a longer UTF-8 character for letters. The target loads a byte signed and looks those above 127 up in front of the table (0x531208), where other data lies: 38 of
  them count as spaces there, among them 0xc3, the first byte of most accented letters. So the target breaks a line behind that byte, within the letter, and goes on in the second line, where ours refuses
  letters once the word fills the line (run: a word of 26 letters, an accented one, 52 letters). The comparisons below set those 128 bytes to 0 on the target's side, except for that run.

## Where the source stands apart from the map

- `SetInsertPt` (0x41b920) is new and has the name of a function of SOCOM 1's unnamed namespace that is gone. The marks name each other's addresses; `srcmarks.py` accepts that since 2026-12-23 for new
  functions outside the namespace too. `ReadIntPair` (0x416c90) is defined in `zui_skb_srv.cpp`, its fence and mark are in `zui_skb.cpp`.
- The copy constructors, destructors and vector functions the compiler made have marks at the end of each unit, no source.
- `_zrdr::GetInt` (a row of `zui_skb.cpp`) stands in `zrdr.h`, with the mark of its copy at 0x27a4b0.
- `CListItemTypeImpl` and `~ListItem` (part 1) moved from `zui_2d.cpp` to `zui.h`.

## Touched outside this part

- `gamez/zAnim/zanim_menu.cpp`: the parser in `GetTextInput`'s row of `UICommandTable` (0x509cec). The mark of the table is zAnim's.
- `gamez/zReader/zrdr.h`: a comment.
- `gamez/zUI/zui.cpp`: `TickSkb` gets the menu (0x3e9688).

## Checks

- Compile sweep: every directory with units under `src/`, no failure. Linked as a program at the merge; not started.
- `srcmarks.py --all`: exit 0 in both lanes. `literals.py`: 0 off. `audit docblocks`, `audit source-trace`,
  `audit docs --strict`, `guard provider`: ok. `diff4.py` was read for the one "compiler only" mark, `strcmp.py` for the strings.
- Emulator, the target's instructions against our compiled source; the state of the unit, keyboards, texts, UI variables, answers and the log of calls compared as whole words:
  - the prototype's 12 keyboards read and built: 0 differ; used at random (pad, stick, USB keyboard, ticks, the command again): 320 runs of 60 steps, and 120 that type much and
    press every kind of key: 0 differ;
  - keyboards changed at random (all tags, odd values, missing ones, kana, Korean letters, more than 10 pieces), read, built and used: 38 sets, 128 runs. One differs: a text that is only U+FF4E, which
    the target takes for a space (the table's end, above; 17438 characters are like that);
  - two lines, the insertion point across them, Korean typing, Backspace, Clear, `MsgPlayer`, L1 held: 49 keyboards, 2888 steps, 0 differ; from the end of the second line to the first and back, step by step: the same;
  - Korean composition with made-up rules, 14 sets: every sequence of up to 3 letters and samples up to 5 through `ComposeJamo`, then `RemoveLastJamo` until nothing is left: 15132 sequences, of which 11402
    make syllables. 1235 do not end in the target (`ComposeRange`); up to there, and in all others: 0 differ. `KorPartition`: every split of 0 to 13 letters into 0 to 10 parts, 8253: 0 differ;
  - `ConvertChar`, all 65536 characters in the four modes; the names of all keys and letters; `WrapText`, 400 texts; the command's parser, 400 records; `ReadSkbStick`, 4000 pads; `TickSkbDisplay` and
    `TickScaling`, 1500 cases with odd times: 0 differ;
  - keyboards in SOCOM 1's form, 12 runs: 0 differ; its bare record, on our side, with three kinds of bytes behind it.
- In 37 of the keyboards' runs the target ended or went round for ever (CROSS without a key, `MoveHighlight`, `ComposeRange`); ours went on in the 17 that were checked for it.
- Changed instructions in the target as a control: 230. 98 were noticed, 53 only by an exception (not counted), 79 by nothing. Each of the 79 was looked at; the open ones ran
  again with other seeds or in a test of their own. Found that way: the test had no letter widths (its font lacked the keyboards' face), so no text was ever too wide; the zoom always ended in one tick; the
  made-up rules lacked an element in front of `Name`. All repeated since. The second agent tried six of the others: four are noticed with other seeds or tests (0x40f030, 0x418618, 0x4165ac, 0x41c4cc), and ours is right there. The first reading's reasons for the rest: signed against unsigned at a small count, a member set twice, a string's emptiness read from a
  byte beside it, memory that is zero already, a node this data does not have, a jump onto an equal path, the first-use guard, what is freed (not compared), growth of the library's vectors, a limit of exactly
  11 pieces (read: `slti` 11, as ours).
- Stand-ins on both sides, so not tested: `CNode`'s functions, `Add2dNode`'s relocator, `CAssetList::GetTexHandle`, `CSnd::GetSoundByName` and `PlaySound`, `CValve::Create`, `GetByName` and `MakeCallbacks`,
  `CGameMenu::RunEventAnim`, `SetFaderOpacity`, `IsKeyboardConnected`, `GetKeyReadThisFrame`, `UiGetDirStickMoved`, `CZAnim::GetName` and `AddName`, `CZAnimArgList::GetCharP`, `FetchMissionFontsRdr` (a made-up
  font), `zrdr_read` and `zrdr_free` (the data is handed in), `CLocale`, the memory manager, the C library's text and number functions, and in the changed keyboards `zrdr_findtag`.
- Not run, only read: the static initialisers, `FlushRomaji` behind its first test, the destructors of the lists of pieces, and parts of the library's vector and map functions (erase, assignment, growth).

## Open points

- `port/test-hooks/zui/hook_zui.cpp` (`SOCOM_HOOK_SKB`) compiles with and without the trace, but looks for the texts below the keyboard's own node. They hang below the common node now, so
  its trace will show "-" for both. It also expects `MPPLAYERNAME`, which SOCOM 1's record cannot name any more.
- `st_menu.cpp`'s table of event names (Apps/FTS) lacks `ON_SKB_APPLY2`; the keyboard raises it by number, so only a command that names it would miss it.
- `hudOpenHelpPopup` (Apps/FTS, 0x4eae40, call at 0x4eafb8) wraps its text with `WrapText`; ours in `hud_scorepopup.cpp` does not yet.
