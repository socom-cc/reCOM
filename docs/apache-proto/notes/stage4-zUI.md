# Stage 4: gamez/zUI, part 1: the display objects, the UI variables, the tuners (SOCOM 2 prototype)

Files of this part: `src/gamez/zUI/zui_2d.cpp`, `zui_var.cpp`, `zui_tuner.cpp`, and what belongs to them in `zui.h`. Map rows of the three
files: 208 deviating, 59 new, 19 removed, 39 exact. Written 2026-12-23.

Second agent (part 1, 2026-12-23): no fault. Fresh seeds of all the tests here but the specs of LISTBOX and four more types, and a new one of the list box (`AddItem` with an index, `RemoveItem` of the
first, last and selected row): the differences are those named under "Checks", and two more that are explained: a row by itself (`ListItem(const char*)`, 0x3ef330) takes the list's colour where
the target reads a byte its constructor leaves unset (+0xc4), and the test's `~CPopUpDialog` is a stand-in that does not free `m_child` (the source does, as 0x1f7b10). `FADECURSOR` is read by the
specs too (0x404bb8). `Set` with an empty list on an empty list still updates the dependents (`zrdr_equals` 0x27a080 calls no two empty arrays equal), in both. A quirk kept: the pop-up cuts its
text into lines before it takes the command's `COLOR`, so they have the previous one (0x3f18d0, 0x3f1900).

Still SOCOM 1's: part 2 (`zui.cpp`, `zui_spec.cpp`, `zui_cleanup.cpp`: the menus and the readers of the dialogs' specs) and part 3 (the soft
keyboard, `zui_skb*.cpp`). The module has no row in `stage4-modules.tsv` until they are done.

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
The dialogs (`.rdr`) are read by part 2, still as SOCOM 1 does. What both games have loads from either game's file. What is new
in SOCOM 2 (`SECURETEXT`, the columns' `TEXTURES`, `WRAPPED_TEXT`, `WIDTH`) the objects can show, but the spec readers do not ask for it yet.
Only `AUTOSCROLL` and `HIGHLIGHT_OFFSET` are read already. With SOCOM 1's data a dialog with a ticker tape or a cycle button would lose it.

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
- `ListItem::~ListItem` (removed: inlined) stands in `zui_2d.cpp`, below the class it deletes. `srcmarks.py` takes a removed function that is inlined
  only in a header, so it reports it. The target's own free call names `zui_2d.cpp` as well.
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
  the one named above (`~ListItem`) and the uses of `_zrdr::GetInt`, a row of part 2.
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

- Part 2:
  - `InitButton` (0x3ed880) localizes the caption (`SetString(caption, 1)`); ours does not. So a button's `CAPTION "_..."` shows the id.
  - The events of `ActionItem`: `ON_SKB_APPLY2` is 15 and all later ones are one higher (`SLIDER_MOVED` 40, `ONSCROLL` 41, `ONFOCUS` 42,
    `ON_UPDATE_UIVAR` 45); 46 .. 51 are new, from `CLAN_MESSAGE_ID_ERR` to `MP_EIGHTY_READY`. Our enumeration has SOCOM 1's numbers.
  - `CUIListBoxSpec`'s constructor (0x401580): an image column's `SIZE` goes to the column's length and width, `TEXTURES`, `WRAPPED_TEXT` (kind 3),
    `MAXWIDTH` (1000 without it). `CSecureTextSpec` (0x40af50, 0x40afe0, 0x40c060, 0x40c180) and the type `SECURETEXT` in `GetObjectSpec`.
  - The marks of the functions that went with the cycle button and the ticker tape.
- hud: the two positions of `stage4-zTwoD.md` (`WordIntersectionTest`, `CZLineMap::TickWayPoints`) are untouched, and nothing here moves them.
- Setting an integer variable: the target leaves a variable alone that is an INTEGER with that value already. Still without the test here: `st_exit.cpp` and `st_mpexit.cpp` (`setInt`;
  0x4b6460, 0x4b66f0, 0x4b6d20, 0x4b7160, 0x4b747c, 0x4e47d4), and zLobby (0x43ade8, 0x43b0a8, 0x44917c, 0x436e90, 0x43ab48, 0x43af58). Only superfluous updates.
- Sound group 14 goes to SOCOM 1's sound module as it is (`port/compat/snd989.c`); whether that module knows it is not known.
