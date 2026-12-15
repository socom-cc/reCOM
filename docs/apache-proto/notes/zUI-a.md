# Stage 2: the game module zUI, list a (2026-12-14)

List `gamez/zUI-a` (owner files zui.cpp, zui_2d.cpp, zui_spec.cpp and zui_tuner.cpp), made with
`python tools/release/compare.py --lane apache-proto --lists gamez/zUI` (sheet with
`--sheet gamez/zUI --list a`) at HEAD e78eaa5d. List b (zui_skb.cpp, zui_cleanup.cpp, zui_var.cpp)
was checked at the same time by `apache-proto-check-g14`, in [zUI-b.md](zUI-b.md). This list was
checked by `apache-proto-check-g13`, who did not write the tool. Rows as the map has them:

| owner file | exact | deviating | unsure | new | removed |
|---|---|---|---|---|---|
| zui.cpp | 12 | 40 | 3 | 12 | 9 |
| zui_2d.cpp | 28 | 156 | 3 | 42 | 16 |
| zui_spec.cpp | 3 | 43 | 4 | 18 | 16 |
| zui_tuner.cpp | 2 | 18 | 0 | 0 | 0 |
| unplaced, placed in the list | - | - | - | 5 | - |
| list a | 2 | 198 (4 `weak`) | 10 | 77 | 41 |

328 uncertain rows, and 15 sampled deviating rows of 253; 14 of the sampled rows are uncertain rows
as well, so 329 rows were looked at one by one. The other 101 committed pairs of the four files were
cross-checked.

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g13/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- for each pair, every paired caller's two call lists were aligned with the pair masked, to see
  whether SOCOM 1's call falls on the same call place;
- vtables were read slot by slot with their RTTI names (primary and secondary vtables), and paired
  by name and aligned through the map;
- bodies were compared instruction by instruction where the evidence above was thin.

Ghidra was not needed. Vtable slots in the block are SOCOM 2 offsets.

## What changed between SOCOM 1 and SOCOM 2

- **Four new `C2D` virtuals.** `C2D` gained slots +0x20..+0x2c (its own 0x22de10, 0x22de30,
  0x22de50, 0x22de70; `C2DBitmap` overrides them with 0x364d20, 0x364cd0, 0x364c80, 0x364c30). Every
  later slot of the whole 2D family is 0x10 higher than in SOCOM 1. Calls through those slots move
  with them: `CPlainBmp::SetPulse` calls `SetTrans` at +0x34 (was +0x24).
- **`CGameMenu` has a new virtual +0x14** (0x3ebfa0: returns 1; `CExitMenu`, `CLoadMenu` and
  `CMPExitMenu` return 0). The empty `PrepControls` moves to +0x18 (0x3ebfb0; a guess, see the
  block).
- **List items can write their values back.** `CListItemTypeImpl` gained four virtuals +0x40..+0x4c
  (defaults 0x3ee680, 0x3eeef0, 0x3eeeb0, 0x3eee60):
  - the string type writes its value to a `CRdrEditor` as an integer, a real or a string
    (0x3fe9c0);
  - the array type wraps its items in `CRdrEditor` push and pop (0x3ff7d0) and passes the other
    three on to its items (0x3ff860, 0x3ff920, 0x3ff9a0);
  - a new type `CListItemWrappedTextTypeImpl` (vtable 0x5558e0) has its own versions (0x3fe8b0,
    0x3fe8d0, 0x3fe8f0, 0x3fe910) and destructor (0x3fe820).

  `ListItem` is now polymorphic (vtable 0x5559e0, four slots that forward to its type's new
  virtuals) and its methods are out of line (0x3ee940..0x3ef330); each makes a default string type
  when the item has none.
- **New and dropped classes.**
  - New: `CSecureText` (vtable 0x555740; destructor 0x3ee3c0; `SetString` 0x3ee480 shows one '*'
    per UTF-8 character): a password field. Its spec `CSecureTextSpec` ("SECURETEXT") is in list b.
  - Dropped: `CTickerTapeText` with `CTickerSpec`, and `CCycleButton` with `CCycleButtonSpec` and
    `CycleItem`. No RTTI name of theirs is left in SOCOM 2.
- **Dialog loading.** A new `CGameMenu` dialog loader (0x3eaf60) holds the `CGameDlgDesign`
  constructor and destructor inline, reads "data/common/zrdr/dialog/%s" (SOCOM 1:
  "data/common/dialog"), and calls `LoadFromRdr` and `LoadFromDesign`. `SwitchMenu` and `Init` call
  it where SOCOM 1 called the constructor and the destructor. `LoadFromDesign`'s 2D node block is
  split out (0x3ecb50, "Add2dNode").
- **Code split out of large functions.**
  - `CMenuState::Init`: three texture buffers Reloc0..Reloc2 (0x3e9110); SOCOM 1 added two
    ("CDblBufTextureRelocator 0/1") inline.
  - `GetObjectSpec`: the spec constructors of `CDlgObjSpec` (0x405ae0), `CHProgressBarSpec`
    (0x4010c0), `CClockSpec` (0x3ffe50) and `CCounterSpec` (0x404670) are out of line; the
    `CImageSpec` constructor (0x405960) was out of line before too. The `CImageSpec` copy
    constructor is out of line as well (0x40a260, in the zui_cleanup.cpp range).
  - `C2DButton`'s `SetNormal`, `SetPressed`, `Tick` and `SetActive` call `SetPulse` (0x3f1a60) and
    three small helpers (0x3f1ac0, 0x3f1b60, 0x3f1b70); SOCOM 1 inlined that button code into the
    `Tick` functions of `CRadioStrip`, `CSliderBar` and `CHandlerButton`. `CRadioStrip` now calls
    its buttons' `SetActive` and `SetNormal` virtuals from a loop (0x3f3ff0).
  - `CUIListBox`: an item clear (0x3f8de0, with `~ListItem` inlined) and an add-item helper
    (0x3f7240), for `TickZAnimCmd` and `UpdateUIVar`.
- **The newer compiler's library code.**
  - Outer `~vector` layers (0x3eb1a0, 0x3eb200, 0x3eb260) that call the `__vector_deleter`
    destructors, then delete.
  - Per-type vector constructors (0x3eb2c0..0x3eb320, 0x401530) where SOCOM 1 called
    `compressed_pair` constructors or `vector_pod<unsigned>`'s.
  - Copy wrappers and loops: 0x400c50, 0x400ca0, 0x400cd0, 0x406500, 0x406db0, 0x4072a0..0x407370,
    0x407550, 0x407c10, 0x407cc0. `CDesignDlgObj` is now 40 bytes (the copy stride).
  - `compressed_pair` `first`, `swap` and constructors, the `data()` accessors and the old
    reference-counted string's `CharArray` helpers are gone or inlined.
- **A shared 0x58-byte record** (0x3ed3f0: zeros, 1.0 at +0x30, +0x34, +0x54) is set up by the
  `CGameMenu` constructor, the `LoadSpec` of `CUIListBox`, `C2DButton` and `CRenderableString`, and
  `CHUD::Init`.
- No new file-name string: the new blocks name only zui_2d.cpp (the item clear's `_free`) and
  zui_cleanup.cpp (0x40a260).

## The 0.70 line

The deviating pairs of the list, every one checked (call places, calls, vtable slots, bodies):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 48 | 47 | 1 (0x406db0 at 0.000, a `CDesignDlgObj` copy loop paired with `basic_string::operator=`) |
| 0.30 to 0.50 | 77 | 77 | 0 |
| 0.50 to 0.70 | 73 | 73 | 0 |
| 0.70 and above, sampled | 1 | 1 | 0 |
| 0.70 and above, all (cross-check) | 59 | 58 | 1 (0x3eb1a0 at 0.720, the outer `~vector<ActionItem>` layer paired with `~__vector_deleter<ActionItem>`) |

Low similarity measured the compiler change and the 2D slot shift, not identity: 197 of the 198
pairs below the line are right, down to `CListItemStringTypeImpl::SetPos` at 0.000 (vtable slot).
Both wrong pairs are new layers of library code that stand where SOCOM 1 called the paired
function.

The tool's errors gather outside the deviating class:

- `unsure`: 10 rows, 6 wrong. The real partners were a nearby `new` or `removed` row, or none.
- `exact`: both list rows are wrong. They are 20-byte vector constructors that zero three words;
  identical bytes, different vectors.
- `new` and `removed`: 8 missed pairs, 6 new rows and 5 removed rows among them (see
  [New and removed](#new-and-removed)).

## Checked rows

Every uncertain row of the list has its verdict and reason in [Settled pairs](#settled-pairs), with
these exceptions:

- 0x3ba0c0 (`insert<CSaferStr>`, removed) pairs with list b's 0x35ccd0, which list b settled as
  new. It is left for the two lists to agree on (see [Hints](#hints-for-other-checkers)).
- 0x3f1b60 (new) is already in `settled-pairs.tsv` (`apache-proto-check-g3`, new, the same
  verdict), so the block leaves it out.

Confirmed pairs give the vtable slot, "k of m SOCOM 1 call places agree" (SOCOM 1's call sits at
the same place among the paired calls of the paired SOCOM 2 caller) and "a of b paired calls
common". "Missed pair" marks a new or removed row that pairs with another row. A wrong pair is
written as a `new` line for its SOCOM 2 side plus the line of the real pair, or a `removed` line.

The sampled deviating rows (15), all confirmed: 0x3e9a00, 0x3ec0c0, 0x3ec680, 0x3ed810, 0x3ede00,
0x3f0bb0, 0x3f4fe0, 0x3f7da0, 0x3f8260, 0x3fbd60, 0x3fe420, 0x3fe540, 0x3fe770, 0x400d60, 0x402e20.
The twins were told apart by their distinguishing instructions: `DidStickMovePrev`/`Next` (xori 3
and 4), `MakePrev`/`NextButtonActive` (-1 and +1, the index moved from +0x250 to +0x6c0) and
`SelectPrev`/`Next`.

The block also settles rows outside the list that settle rows of it: 0x3eb1a0 (committed above
the line, wrong: its SOCOM 1 side is the real partner of the unsure 0x3ee0a0), and 0x3ebfb0 with
SOCOM 1's 0x33c1f0 (`PrepControls`, a removed row of the `Apps/FTS/state` list).

## Settled pairs

```
release	prototype	basis	checker	date	owner	flags
0x2b5a50	0x3a40a0	basic_string::c_str: unsure, confirmed; rebuilt on the new MSL string (short-form flag test, 28 bytes against 12); SOCOM 1's only caller CPopUpDialog::TickZAnimCmd calls it on both sides; SOCOM 2 keeps one copy, emitted in the zSeal range by its first user	apache-proto-check-g13	2026-12-14		
0x35fb90	0x3a1360	clear<CSaferStr>: unsure, confirmed; 1 of 2 SOCOM 1 call places agree (CGameDlgDesign::LoadFromRdr); 12-byte element loop with the new MSL string destructor inlined; emitted in the zui_skb range	apache-proto-check-g13	2026-12-14		
0x3e8f60	0x39c350	CDblBufTextureRelocator::PreGetSprPacket: vtable slot CDblBufTextureRelocator +0x10; 3 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x3e9110	new	split out of CMenuState::Init: adds three texture buffers Reloc0..Reloc2 (CTexManager::doAddBuffer); SOCOM 1 added two ("CDblBufTextureRelocator 0/1") inline	apache-proto-check-g13	2026-12-14		
0x3e91f0	new	clears six words +0x8..+0x1c; called by CMenuState::UnInit after DestroyBuffers and by __sinit_st_menu.cpp	apache-proto-check-g13	2026-12-14		
0x3e9210	0x39c470	CGameMenu::Tick: 2 of 4 SOCOM 1 call places agree; 23 of 27 paired calls common	apache-proto-check-g13	2026-12-14		
0x3e96f0	0x39c8a0	CGameMenu::SwitchMenu: 2 of 3 SOCOM 1 call places agree; 17 of 22 paired calls common	apache-proto-check-g13	2026-12-14		
0x3e9a00	0x39ce70	ParseButtonAnim: sampled; 7 of 8 SOCOM 1 call places agree; 61 of 61 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ea280	0x39d540	CGameMenu::PrepModels: its SOCOM 1 call place agrees; 7 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ea530	0x39d7a0	CGameMenu::RestartBackgroundMPEG: 2 of 2 SOCOM 1 call places agree; 5 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ea690	0x39d8e0	CGameMenu::MakeButtonActive: its SOCOM 1 call place agrees; 1 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ea8a0	0x39db10	CGameMenu::MakePrevButtonActive: its SOCOM 1 call place agrees	apache-proto-check-g13	2026-12-14		
0x3eac00	0x39de90	CGameMenu::MakeNextButtonActive: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g13	2026-12-14		
0x3eaf60	new	new CGameMenu dialog loader: CGameDlgDesign constructor inlined, reads "data/common/zrdr/dialog/%s", LoadFromRdr, LoadFromDesign, destructor inlined; called by SwitchMenu and Init where SOCOM 1 called the CGameDlgDesign constructor and destructor	apache-proto-check-g13	2026-12-14		
0x3eb1a0	new	outer ~vector<ActionItem> layer: calls 0x3ee0a0, then delete; callers the dialog loader 0x3eaf60 and the CRadioStripSpec, CHandlerButtonSpec, CCheckBoxSpec and CSliderBarSpec destructors (SOCOM 1 called 0x3a1210 there); the tool's pair with 0x3a1210 (0.720) is wrong	apache-proto-check-g13	2026-12-14		
0x3eb200	new	outer ~vector<CDesignDlgObj> layer: 0x3ee110, then delete; caller 0x3eaf60	apache-proto-check-g13	2026-12-14		
0x3eb260	new	outer ~vector<CDlgDesignModel> layer: 0x3ee180, then delete; caller 0x3eaf60	apache-proto-check-g13	2026-12-14		
0x3eb2c0	new	vector constructor (zeroes three words) for the CDlgDesignModel vector of the CGameDlgDesign constructor inlined into 0x3eaf60; byte-identical with 0x39e210, which belongs to hudReadHelpPopup and is inlined there in SOCOM 2; the exact pair is wrong	apache-proto-check-g13	2026-12-14		
0x3eb2e0	new	vector constructor (zeroes three words) for the two CDesignDlgObj vectors of the inlined CGameDlgDesign constructor; caller 0x3eaf60	apache-proto-check-g13	2026-12-14		
0x3eb300	new	vector constructor (zeroes three words) for the ActionItem vector of the inlined CGameDlgDesign constructor; caller 0x3eaf60	apache-proto-check-g13	2026-12-14		
0x3eb320	new	vector constructor (zeroes three words) for the CSaferStr vector of the inlined CGameDlgDesign constructor; caller 0x3eaf60	apache-proto-check-g13	2026-12-14		
0x3eb340	0x39e230	CGameMenu::RunEventAnim: 8 of 14 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x3eb490	0x39e380	CGameMenu::LoadFromDesign: 47 of 71 paired calls common; called from the new dialog loader 0x3eaf60, which took the SOCOM 1 call places in SwitchMenu and Init; its 2D node block is split out (0x3ecb50)	apache-proto-check-g13	2026-12-14		
0x3ebfa0	new	new CGameMenu virtual +0x14: returns 1; CExitMenu, CLoadMenu and CMPExitMenu override it to return 0	apache-proto-check-g13	2026-12-14		
0x3ebfb0	0x33c1f0	CGameMenu::PrepControls: missed pair; empty body on both sides, the one CGameMenu slot no menu overrides (SOCOM 1 +0x14, SOCOM 2 +0x18); the new slot +0x14 before it is 0x3ebfa0; SOCOM 1 emitted it in st_exit.cpp	apache-proto-check-g13	2026-12-14		guess
0x3ebff0	0x39f070	CGameMenu::Init: 1 of 4 SOCOM 1 call places agree; 1 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ec0a0	0x39f1e0	CGameMenu::GetReaderFileName: vtable slot CGameMenu +0x10	apache-proto-check-g13	2026-12-14		
0x3ec0c0	0x39f1f0	CGameMenu::HandlePad: sampled; its SOCOM 1 call place agrees; 10 of 10 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ec680	0x39f7f0	CGameMenu::DrawForeplane: sampled; its SOCOM 1 call place agrees; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ec6d0	0x39f870	CGameMenu::Draw2dOnly: 3 of 3 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ec720	0x39f8f0	CGameMenu::Clear: 4 of 4 SOCOM 1 call places agree; 16 of 34 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ecb50	new	split out of CGameMenu::LoadFromDesign: makes a named 2D node "Add2dNode" (CNode::Create, new C2DVisual, AddVisual, SetPosition, SetName)	apache-proto-check-g13	2026-12-14		
0x3ecd00	0x39fe90	LoadTtySound: 2 of 2 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ecd40	0x39fec0	CGameMenu::~CGameMenu: vtable slot CGameMenu +0x8; 4 of 4 SOCOM 1 call places agree; 14 of 16 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ecfc0	0x3a00c0	CGameMenu::CGameMenu: 4 of 4 SOCOM 1 call places agree; 18 of 19 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ed300	new	array element destructor passed to __construct_array by 0x410370 (zui_skb range): 0x359e70, the string destructor and 0x35c110, then delete (the same tail as the +0xbc release in 0x3f8de0)	apache-proto-check-g13	2026-12-14		
0x3ed3f0	new	unplaced; initialises a 0x58-byte record (zeros, 1.0 at +0x30, +0x34, +0x54); called by the CGameMenu constructor, the LoadSpec of CUIListBox, C2DButton and CRenderableString, and CHUD::Init; sits among zui.cpp functions	apache-proto-check-g13	2026-12-14	src/gamez/zUI/zui.cpp	guess
0x3ed540	0x3a0660	UiGetDirStickMoved: same body (gp flag, 0.2 thresholds on both stick axes); caller C2DButton::HandlePad on both sides	apache-proto-check-g13	2026-12-14		
0x3ed810	0x3a0950	IsStickNearCenter: sampled; its SOCOM 1 call place agrees	apache-proto-check-g13	2026-12-14		
0x3ed880	0x3a09d0	InitButton: 1 of 4 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ed8e0	0x3a0a30	HookupLib: 1 of 2 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x3eda70	0x3a0b60	GetButton: its SOCOM 1 call place agrees; 14 of 14 paired calls common	apache-proto-check-g13	2026-12-14		
0x3edc60	0x3a0d20	DidStickMovePrev: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g13	2026-12-14		
0x3ede00	0x3a0ee0	DidStickMoveNext: sampled; 2 of 2 SOCOM 1 call places agree	apache-proto-check-g13	2026-12-14		
0x3ee0a0	0x3a1210	~__vector_deleter<ActionItem>: calls clear<ActionItem> 0x3ee1f0, then deletes the buffer, as 0x3a1210 does; callers the CButtonSpec, CUIMapCtrlSpec and CUIListBoxSpec destructors and the outer layer 0x3eb1a0; the tool's unsure pair with ~__vector_deleter<CSaferStr> 0x3a11a0 is wrong	apache-proto-check-g13	2026-12-14		
0x3ee260	0x3a1450	__vector_deleter clear<CDesignDlgObj>: 3 of 3 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ee2e0	0x3a14d0	__vector_deleter clear<CDlgDesignModel>: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g13	2026-12-14		
0x3ee3c0	new	unplaced; ~CSecureText (vtable 0x555740 +0x8: ~CRenderableString, then delete); CSecureText's SetString 0x3ee480 is in the zui_2d.cpp range just after it	apache-proto-check-g13	2026-12-14	src/gamez/zUI/zui_2d.cpp	guess
0x3ee440	0x3a1670	CRenderableString::GetSpacing: vtable slot C2DCounter +0x88 (and 5 more vtables)	apache-proto-check-g13	2026-12-14		
0x3ee450	0x3a1680	CRenderableString::SetMapOffset: vtable slot C2DCounter +0x6c (and 5 more vtables)	apache-proto-check-g13	2026-12-14		
0x3ee480	new	CSecureText::SetString (vtable +0x70): replaces each UTF-8 character with '*' (0x367740 gives the character length), then C2DString::SetString	apache-proto-check-g13	2026-12-14		
0x3ee530	0x3a16b0	C2DClock::UpdateUIVar: vtable slot C2DClock@sec +0x14; its SOCOM 1 call place agrees; 2 of 2 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ee660	new	ListItem virtual +0x8: forwards to its type (+0x28) virtual +0x40	apache-proto-check-g13	2026-12-14		
0x3ee680	new	CListItemTypeImpl new virtual +0x40, default (empty)	apache-proto-check-g13	2026-12-14		
0x3ee6a0	new	makes a CListItemWrappedTextTypeImpl (new, 0x3ee7c0, CWrappedText, setters 0x3ee7b0 and 0x3ee7a0); caller the CListItemArrayTypeImpl constructor 0x3fd890	apache-proto-check-g13	2026-12-14		
0x3ee720	0x3a17d0	CListItemStringTypeImpl::~CListItemStringTypeImpl: vtable slot CListItemStringTypeImpl +0x8; 1 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ee7a0	new	stores a1 at +0x4; caller 0x3ee6a0	apache-proto-check-g13	2026-12-14		
0x3ee7b0	new	stores $f12 at +0xbc; caller 0x3ee6a0	apache-proto-check-g13	2026-12-14		
0x3ee7c0	new	CListItemStringTypeImpl base constructor (C2DString, vtables 0x555890 then 0x5562b0); callers 0x3ee6a0 and 0x3ee8e0	apache-proto-check-g13	2026-12-14		
0x3ee8e0	new	makes a CListItemTimedTextTypeImpl (new, 0x3ee7c0, vtable 0x555840); caller 0x3fd890	apache-proto-check-g13	2026-12-14		
0x3ee940	new	ListItem text setter: makes the default string type when +0x28 is empty, then calls the string's vtable +0x78; callers CUIListBox TickZAnimCmd and UpdateUIVar and both CListItemArrayTypeImpl constructors	apache-proto-check-g13	2026-12-14		
0x3eea70	new	ListItem SetScale: default string type on demand, then the type's +0x28; callers 0x3eedb0, 0x3f7240, the CListItemArrayTypeImpl constructor, PrepListItem and SetScale	apache-proto-check-g13	2026-12-14		
0x3eeb80	new	ListItem SetPos: default string type on demand, then the type's +0x24; caller CListItemArrayTypeImpl::DrawPrep	apache-proto-check-g13	2026-12-14		
0x3eeca0	new	ListItem SetFont: default string type on demand, then the type's +0x20; callers 0x3eedb0, 0x3f7240, the CListItemArrayTypeImpl constructor, PrepListItem and SetFont	apache-proto-check-g13	2026-12-14		
0x3eedb0	new	ListItem prep for CUIListBox::LoadSpec: the type's +0x1c, then 0x3eeca0 and 0x3eea70	apache-proto-check-g13	2026-12-14		
0x3eee20	new	ListItem virtual +0x14: forwards to the type's +0x4c	apache-proto-check-g13	2026-12-14		
0x3eee60	new	CListItemTypeImpl new virtual +0x4c, default (empty); used by the Image, TimedText and String types	apache-proto-check-g13	2026-12-14		
0x3eee70	new	ListItem virtual +0x10: forwards to the type's +0x48	apache-proto-check-g13	2026-12-14		
0x3eeeb0	new	CListItemTypeImpl new virtual +0x48, default (empty)	apache-proto-check-g13	2026-12-14		
0x3eeec0	new	ListItem virtual +0xc: forwards to the type's +0x44, 1 without a type	apache-proto-check-g13	2026-12-14		
0x3eeef0	new	CListItemTypeImpl new virtual +0x44, default (returns 1)	apache-proto-check-g13	2026-12-14		
0x3eef10	new	ListItem DrawPrep: default string type on demand, then the type's +0xc; caller CUIListBox::Draw	apache-proto-check-g13	2026-12-14		
0x3ef050	new	ListItem constructor (zrdr form): ListItem vtable, default string type, then new CListItemArrayTypeImpl 0x3fd890; callers CUIListBox TickZAnimCmd and UpdateUIVar (SOCOM 1 inlined it into UpdateUIVar)	apache-proto-check-g13	2026-12-14		
0x3ef260	0x3a19e0	ListItem::ListItem: its SOCOM 1 call place agrees; 2 of 2 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ef330	new	ListItem constructor (string form): ListItem vtable, default string type with its text; caller the CListItemArrayTypeImpl constructor 0x3fdd70	apache-proto-check-g13	2026-12-14		
0x3ef480	0x3a1ae0	CUIMapCtrl::AdjustZoomedPos: 2 of 2 SOCOM 1 call places agree; 18 of 18 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ef840	0x3a1ea0	CUIMapCtrl::GetZAnimCmdType: vtable slot CUIMapCtrl +0x68; 8 of 8 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ef910	0x3a1f60	CUIMapCtrl::TickZAnimCmd: vtable slot CUIMapCtrl +0x64; 11 of 12 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f00d0	0x3a2750	CUIMapCtrl::IsCovered: 16 of 16 SOCOM 1 call places agree; 1 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f0260	0x3a2910	CUIMapCtrl::Draw: vtable slot CUIMapCtrl +0x10; 3 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f0340	0x3a2a10	CUIMapCtrl::LoadSpec: its SOCOM 1 call place agrees; 2 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f04e0	0x3a2b90	CUIMapCtrl::HandlePad: vtable slot CUIMapCtrl +0x44; 13 of 14 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f0870	0x3a2ee0	CUIMapCtrl::CalcAlternateZoomedPos: its SOCOM 1 call place agrees	apache-proto-check-g13	2026-12-14		
0x3f0a80	0x3a30e0	CUIMapCtrl::~CUIMapCtrl: vtable slot CUIMapCtrl +0x8; 5 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f0bb0	0x3a3230	CUIMapCtrl::CUIMapCtrl: sampled; its SOCOM 1 call place agrees; 3 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f0cd0	0x3a3420	CPopUpDialog::GetZAnimCmdType: vtable slot CPopUpDialog +0x68; 6 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f0d80	0x3a34c0	CPopUpDialog::TickZAnimCmd: vtable slot CPopUpDialog +0x64; 34 of 46 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f1980	new	deleting destructor of a heap basic_string (new MSL destructor, then delete); callers the CRadioStripSpec, CHandlerButtonSpec, CCheckBoxSpec and CSliderBarSpec destructors	apache-proto-check-g13	2026-12-14		
0x3f19e0	0x3a3f70	C2DButton::SetNormal: vtable slot CRadioStrip +0x54 (and 4 more vtables)	apache-proto-check-g13	2026-12-14		
0x3f1a60	0x3a6dc0	CPlainBmp::SetPulse: missed pair; same body (flag +0x88, value +0x8c, else SetTrans(128)), the SetTrans slot +0x24 now +0x34 after C2D's four new virtuals; called by C2DButton SetNormal, SetPressed, Tick and SetActive, whose code SOCOM 1 inlined into the Tick functions of CRadioStrip, CSliderBar and CHandlerButton	apache-proto-check-g13	2026-12-14		
0x3f1ac0	new	C2DButton state helper: colour +0x64..+0x6c, SetTrans(100) on the label at +0x1c, flag +0x84, values +0x78..+0x80; callers C2DButton SetNormal, SetPressed, Tick and SetActive	apache-proto-check-g13	2026-12-14		
0x3f1b70	new	tail call to C2DBitmap::Load(+0x190) with the size at +0x230/+0x234; callers C2DButton SetNormal, SetPressed, Tick and SetActive	apache-proto-check-g13	2026-12-14		
0x3f1b90	0x3a40b0	CPopUpDialog::ParseZAnimCmd: vtable slot CPopUpDialog +0x60; 92 of 92 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f2f20	0x3a5280	CRenderableString::GetZAnimCmdType: vtable slot CRenderableString +0x68 (and 1 more vtables); 4 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f2fd0	0x3a52f0	CRenderableString::TickZAnimCmd: vtable slot CRenderableString +0x64 (and 1 more vtables); 2 of 2 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f3150	0x3a53a0	CRenderableString::ParseZAnimCmd: vtable slot CRenderableString +0x60 (and 1 more vtables); 3 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f34d0	0x3a57b0	CScrollText::HandlePad: vtable slot CScrollText +0x44	apache-proto-check-g13	2026-12-14		
0x3f3590	0x3a5860	CScrollText::Tick: vtable slot CScrollText +0x38; 3 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f3660	0x3a5930	CScrollText::Draw: vtable slot CScrollText +0x10; 1 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f3920	0x3a5cc0	CPopUpDialog::Load: its SOCOM 1 call place agrees; 3 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f39a0	0x3a5d40	CPopUpDialog::Draw: vtable slot CPopUpDialog +0x10; 6 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f3c70	0x3a6060	CPopUpDialog::HandlePad: vtable slot CPopUpDialog +0x44; 10 of 10 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f3f00	0x3a62c0	C2DButton::SetPressed: vtable slot CRadioStrip +0x74 (and 4 more vtables)	apache-proto-check-g13	2026-12-14		
0x3f3f90	0x3a6b00	CRadioStrip::Tick: vtable slot CRadioStrip +0x38; 1 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f3ff0	new	CRadioStrip button loop: SetActive (+0x50) for the active index (+0x430), SetNormal (+0x54) for the others; callers CRadioStrip Tick, HandlePad and TickZAnimCmd (SOCOM 1 inlined the button code)	apache-proto-check-g13	2026-12-14		
0x3f4090	0x3a6e30	CRadioStrip::PressActive: 6 of 10 paired calls common; called by CRadioStrip::Tick on both sides	apache-proto-check-g13	2026-12-14		
0x3f4240	0x3a7020	CRadioStrip::HandlePad: vtable slot CRadioStrip +0x44; 6 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f43a0	0x3a7300	CRadioStrip::LoadSpec: its SOCOM 1 call place agrees; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f43b0	0x3a7310	CRadioStrip::TickZAnimCmd: vtable slot CRadioStrip +0x64; 2 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f4480	0x3a74b0	CRadioStrip::ParseZAnimCmd: vtable slot CRadioStrip +0x60; 3 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f4570	0x3a7630	CRadioStrip::GetZAnimCmdType: vtable slot CRadioStrip +0x68; 7 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f4680	0x3a7700	CCheckBox::Draw: vtable slot CCheckBox +0x10; 5 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f4830	0x3a7910	CCheckBox::LoadSpec: its SOCOM 1 call place agrees; 7 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f4960	0x3a7a40	CCheckBox::HandlePad: vtable slot CCheckBox +0x44; 6 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f4aa0	0x3a7b60	CHProgressBar::Draw: vtable slot CHProgressBar +0x10; 8 of 8 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f4cc0	0x3a7dc0	CHProgressBar::Tick: vtable slot CHProgressBar +0x38	apache-proto-check-g13	2026-12-14		
0x3f4cf0	0x3a7e00	CHProgressBar::LoadSpec: vtable slot CHProgressBar@sec +0x14; 5 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f4e80	0x3a7f70	CHProgressBar::UpdateUIVar: vtable slot CHProgressBar@sec +0x10; its SOCOM 1 call place agrees	apache-proto-check-g13	2026-12-14		
0x3f4f30	0x3a8000	CSliderBar::UpdateUIVar: vtable slot CSliderBar@sec +0x10; its SOCOM 1 call place agrees	apache-proto-check-g13	2026-12-14		
0x3f4fe0	0x3a80b0	CSliderBar::HandlePad: sampled; vtable slot CSliderBar +0x44; 16 of 16 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f54c0	0x3a8510	CSliderBar::Tick: vtable slot CSliderBar +0x38	apache-proto-check-g13	2026-12-14		
0x3f5500	0x3a8730	CSliderBar::Draw: vtable slot CSliderBar +0x10; 5 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f5690	0x3a8920	C2DButton::Tick: vtable slot C2DButton +0x38 (and 1 more vtables)	apache-proto-check-g13	2026-12-14		
0x3f57d0	0x3a8b80	CSliderBar::LoadSpec: its SOCOM 1 call place agrees; 5 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f5930	0x3a8cd0	CSliderBar::TickZAnimCmd: vtable slot CSliderBar +0x64; 3 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f5a70	0x3a8e20	CSliderBar::ParseZAnimCmd: vtable slot CSliderBar +0x60; 3 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f5b60	0x3a8fa0	CSliderBar::GetZAnimCmdType: vtable slot CSliderBar +0x68; 7 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f5c70	0x3a9070	CUIListBox::TickZAnimCmd: vtable slot CUIListBox +0x64; 9 of 11 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f6200	0x3a9280	CUIListBox::ParseZAnimCmd: vtable slot CUIListBox +0x60; 20 of 20 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f6960	0x3a96e0	CUIListBox::GetZAnimCmdType: vtable slot CUIListBox +0x68; 14 of 14 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f6b70	0x3a9810	CUIListBox::Draw: vtable slot CUIListBox +0x10; 11 of 15 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f7240	new	CUIListBox add-item helper: SetFont and SetScale on the item (0x3eeca0, 0x3eea70), then inserts it into two lists; callers TickZAnimCmd and UpdateUIVar	apache-proto-check-g13	2026-12-14		
0x3f7330	0x3a9f20	CUIListBox::SelectPrev: 2 of 2 SOCOM 1 call places agree; 10 of 15 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f7630	0x3aa1f0	CUIListBox::SelectNext: 2 of 2 SOCOM 1 call places agree; 10 of 15 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f7940	0x3aa4d0	CUIListBox::HandlePad: vtable slot CUIListBox +0x44; 16 of 17 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f7da0	0x3aa920	CUIListBox::SetPressed: sampled; vtable slot CUIListBox@sec +0x14; 2 of 2 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f7ea0	0x3b1d80	CUIListBox::SetActive: vtable slot CUIListBox +0x50; 3 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f8260	0x3aab50	CUIListBox::Tick: sampled; vtable slot CUIListBox +0x38; 13 of 15 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f8600	0x3aaf00	CUIListBox::UpdateUIVar: vtable slot CUIListBox@sec +0x10; its SOCOM 1 call place agrees; 8 of 24 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f8880	0x3ab5c0	CUIListBox::~CUIListBox: vtable slot CUIListBox +0x8; its SOCOM 1 call place agrees; 21 of 27 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f8de0	new	CUIListBox item clear: walks the item list at +0xc0 (list erase), destroys each ListItem inline (free, the type's virtual destructor, two ~ActionItem, delete), then releases the object at +0xbc; callers TickZAnimCmd and UpdateUIVar; the tool's unsure pair with ~ListItem 0x3a1930 is wrong (inlined here)	apache-proto-check-g13	2026-12-14		
0x3f8f90	0x3aba10	CUIListBox::LoadSpec: its SOCOM 1 call place agrees; 18 of 25 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f9590	0x3b1ed0	CUIListBox::SetNormal: vtable slot CUIListBox +0x54; 2 of 2 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f96a0	0x3ac060	CHandlerButton::Tick: vtable slot CHandlerButton +0x38	apache-proto-check-g13	2026-12-14		
0x3f9710	0x3ac2d0	CHandlerButton::HandlePad: vtable slot CHandlerButton +0x44	apache-proto-check-g13	2026-12-14		
0x3f9810	0x3ac3e0	C2DButton::SetActive: vtable slot CRadioStrip +0x50 (and 4 more vtables); 6 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f9980	0x3ac5f0	C2DButton::GetZAnimCmdType: vtable slot CHandlerButton +0x68 (and 2 more vtables); 4 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f9a30	0x3ac660	C2DButton::TickZAnimCmd: vtable slot CHandlerButton +0x64 (and 2 more vtables); 3 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f9b80	0x3ac700	C2DButton::ParseZAnimCmd: vtable slot CHandlerButton +0x60 (and 2 more vtables); 3 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3f9d00	0x3ac7d0	C2DButton::LoadSpec: 5 of 6 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fa0f0	0x3acb60	C2DButton::HandlePad: vtable slot C2DButton +0x44; 10 of 12 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fa460	0x3aced0	C2DButton::SetCanHandleInput: vtable slot CRadioStrip +0x4c (and 4 more vtables)	apache-proto-check-g13	2026-12-14		
0x3fa4d0	new	C2DButton spec helper: stores the spec at +0x18c, C2DBitmap::Load, colour and SetTrans(100) as 0x3f1ac0; caller C2DButton::SetCanHandleInput 0x3fa460	apache-proto-check-g13	2026-12-14		
0x3fa5f0	0x3acfe0	C2DButton::~C2DButton: vtable slot C2DButton +0x8; 7 of 8 SOCOM 1 call places agree; 13 of 15 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fa8b0	0x3ad270	C2DButton::C2DButton: 7 of 9 SOCOM 1 call places agree; 7 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fab30	0x3ad590	C3StateButton::Draw: vtable slot CRadioStrip +0x10 (and 3 more vtables); 2 of 2 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fac10	0x3ad6e0	CTeleType::Tick: vtable slot CTeleType +0x38; 20 of 20 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fb340	0x3adb70	CTeleType::GetZAnimCmdType: vtable slot CTeleType +0x68; 7 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fb450	0x3adc40	CTeleType::TickZAnimCmd: vtable slot CTeleType +0x64; 1 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fb4f0	0x3add20	CTeleType::ParseZAnimCmd: vtable slot CTeleType +0x60; 2 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fb5c0	0x3ade80	CTeleType::SetString: vtable slot CTeleType +0x70; 2 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fb690	0x3adf20	CTeleType::LoadSpec: its SOCOM 1 call place agrees; 1 of 8 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fb790	0x3ae150	CTeleType::Draw: vtable slot CTeleType +0x10; 6 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fbd60	0x3ae7a0	CRenderableString::UpdateUIVar: sampled; vtable slot CWrappedText@sec +0x14 (and 4 more vtables); its SOCOM 1 call place agrees; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fbdf0	0x3ae840	CRenderableString::LoadSpec: 3 of 3 SOCOM 1 call places agree; 7 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fbfb0	0x3ae9a0	CWrappedText::Draw: vtable slot CWrappedText +0x10; 6 of 10 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fc450	0x3aee80	CWrappedText::GetZAnimCmdType: vtable slot CWrappedText +0x68 (and 1 more vtables); 9 of 9 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fc590	0x3aef80	CWrappedText::Tick: vtable slot CWrappedText +0x38; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fc5f0	0x3aefe0	CWrappedText::TickZAnimCmd: vtable slot CWrappedText +0x64 (and 1 more vtables); 1 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fc730	0x3af170	CWrappedText::ParseZAnimCmd: vtable slot CWrappedText +0x60 (and 1 more vtables); 4 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fc880	0x3af350	CWrappedText::~CWrappedText: vtable slot CWrappedText +0x8; 3 of 3 SOCOM 1 call places agree; 6 of 11 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fca60	0x3af5b0	CWrappedText::SetString: vtable slot CWrappedText +0x70 (and 1 more vtables); 8 of 14 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fcec0	0x3af970	CWrappedText::LoadSpec: its SOCOM 1 call place agrees; 2 of 9 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fcfc0	0x3afb90	CRenderableString::Draw: vtable slot C2DCounter +0x10 (and 2 more vtables); 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fd0c0	0x3afce0	CRenderableString::~CRenderableString: vtable slot CRenderableString +0x8; 2 of 2 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fd1f0	0x3afdb0	CRenderableString::CRenderableString: 7 of 17 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fd290	0x3afe50	CListItemStringTypeImpl::DrawPrep: vtable slot CListItemTimedTextTypeImpl +0xc (and 1 more vtables)	apache-proto-check-g13	2026-12-14		
0x3fd3a0	0x3aff60	CListItemArrayTypeImpl::PrepListItem: vtable slot CListItemArrayTypeImpl +0x1c; 3 of 8 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fd610	0x3b01f0	CListItemArrayTypeImpl::DrawPrep: vtable slot CListItemArrayTypeImpl +0xc; 1 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fd870	0x3b0510	CListItemStringTypeImpl::SetScale: vtable slot CListItemTimedTextTypeImpl +0x28 (and 1 more vtables)	apache-proto-check-g13	2026-12-14		
0x3fd890	0x3b0540	CListItemArrayTypeImpl(_zrdr*, ...): unsure, confirmed; same keys (VALUE, COLOR, DISABLED) and call order (new, bitmap, findstring, findtag, findPNT3D, findtag, CUIVariable::Format, vector insert); the per-item constructions are now out of line (0x3ee6a0, 0x3ee8e0, 0x3ee940); its caller is the outlined ListItem constructor 0x3ef050, which stands where SOCOM 1's UpdateUIVar called it	apache-proto-check-g13	2026-12-14		
0x3fdd70	0x3b0ad0	CListItemArrayTypeImpl::CListItemArrayTypeImpl: its SOCOM 1 call place agrees; 2 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fdf10	0x3b0e10	C2DCounter::TickZAnimCmd: vtable slot C2DCounter +0x64; 2 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fe040	0x3b0f60	C2DCounter::Tick: vtable slot C2DCounter +0x38; 2 of 2 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fe170	0x3b1090	C2DCounter::ParseZAnimCmd: vtable slot C2DCounter +0x60; 4 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fe2c0	0x3b1280	C2DCounter::GetZAnimCmdType: vtable slot C2DCounter +0x68; 9 of 9 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fe420	0x3b13a0	CListItemImageTypeImpl::~CListItemImageTypeImpl: sampled; vtable slot CListItemImageTypeImpl +0x8; 3 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fe540	0x3b14c0	CListItemImageTypeImpl::SetPos: sampled; vtable slot CListItemImageTypeImpl +0x24; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fe5a0	0x3b1510	CListItemImageTypeImpl::VisualGratification: vtable slot CListItemImageTypeImpl +0x38	apache-proto-check-g13	2026-12-14		
0x3fe610	new	CListItemImageTypeImpl virtual +0x40 (empty)	apache-proto-check-g13	2026-12-14		
0x3fe620	0x3b1530	CListItemTimedTextTypeImpl::~CListItemTimedTextTypeImpl: vtable slot CListItemTimedTextTypeImpl +0x8; 2 of 2 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fe6a0	0x3b15c0	CListItemTimedTextTypeImpl::Finish: vtable slot CListItemTimedTextTypeImpl +0x10	apache-proto-check-g13	2026-12-14		
0x3fe6b0	0x3b15d0	CListItemTimedTextTypeImpl::SetSequenceTime: vtable slot CListItemTimedTextTypeImpl +0x30	apache-proto-check-g13	2026-12-14		
0x3fe6c0	0x3b15e0	CListItemTimedTextTypeImpl::Tick: vtable slot CListItemTimedTextTypeImpl +0x34; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fe720	0x3b1650	CListItemTimedTextTypeImpl::VisualGratification: vtable slot CListItemTimedTextTypeImpl +0x38; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fe760	new	CListItemTimedTextTypeImpl virtual +0x40 (empty)	apache-proto-check-g13	2026-12-14		
0x3fe770	0x3b16a0	CListItemStringTypeImpl::GetString: sampled; vtable slot CListItemTimedTextTypeImpl +0x14 (and 1 more vtables)	apache-proto-check-g13	2026-12-14		
0x3fe7a0	0x3b16d0	CListItemStringTypeImpl::GetTrans: vtable slot CListItemTimedTextTypeImpl +0x18 (and 1 more vtables)	apache-proto-check-g13	2026-12-14		
0x3fe7c0	0x3b16f0	CListItemStringTypeImpl::SetFont: vtable slot CListItemTimedTextTypeImpl +0x20 (and 1 more vtables); 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3fe7d0	0x3b1700	CListItemStringTypeImpl::SetPos: vtable slot CListItemTimedTextTypeImpl +0x24 (and 1 more vtables)	apache-proto-check-g13	2026-12-14		
0x3fe7e0	0x3b1720	CListItemStringTypeImpl::SetColor: vtable slot CListItemTimedTextTypeImpl +0x2c (and 1 more vtables)	apache-proto-check-g13	2026-12-14		
0x3fe820	new	~CListItemWrappedTextTypeImpl (vtable 0x5558e0 +0x8): ~CWrappedText, ~CRenderableString, ~CListItemTypeImpl, delete	apache-proto-check-g13	2026-12-14		
0x3fe8b0	new	CListItemWrappedTextTypeImpl +0x44: 1 unless +0x114 > 0	apache-proto-check-g13	2026-12-14		
0x3fe8d0	new	CListItemWrappedTextTypeImpl +0x48: stores float(a1) at +0x188	apache-proto-check-g13	2026-12-14		
0x3fe8f0	new	CListItemWrappedTextTypeImpl +0x4c: stores float(a1) at +0x18c	apache-proto-check-g13	2026-12-14		
0x3fe910	new	CListItemWrappedTextTypeImpl +0x38 (the VisualGratification slot): matrix setup with sceVu0UnitMatrix	apache-proto-check-g13	2026-12-14		
0x3fe9a0	0x3b21a0	CListItemStringTypeImpl::Tick: vtable slot CListItemStringTypeImpl +0x34	apache-proto-check-g13	2026-12-14		
0x3fe9c0	new	CListItemStringTypeImpl +0x40 (also the WrappedText type): writes the value to a CRdrEditor as an integer (strtol, addintnode), a real (strtod, 0x278430) or a string (addstringnode)	apache-proto-check-g13	2026-12-14		
0x3feaa0	0x3a1570	C2DClock::~C2DClock: vtable slot C2DClock +0x8; its SOCOM 1 call place agrees; 1 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x3feb10	0x3b1760	CUIMapCtrl::SetNode: vtable slot CUIMapCtrl +0x30	apache-proto-check-g13	2026-12-14		
0x3fed70	0x3b1ab0	CCheckBox::~CCheckBox: vtable slot CCheckBox +0x8; its SOCOM 1 call place agrees; 7 of 7 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ff0b0	0x3b2040	C3StateButton::Tick: vtable slot C3StateButton +0x38	apache-proto-check-g13	2026-12-14		
0x3ff0d0	0x3b2060	CTeleType::~CTeleType: vtable slot CTeleType +0x8; its SOCOM 1 call place agrees; 3 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ff1c0	0x3b21c0	CListItemStringTypeImpl::VisualGratification: vtable slot CListItemStringTypeImpl +0x38; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ff1e0	0x3b21e0	CListItemArrayTypeImpl::~CListItemArrayTypeImpl: vtable slot CListItemArrayTypeImpl +0x8; 4 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ff3c0	0x3b2390	CListItemArrayTypeImpl::GetString: vtable slot CListItemArrayTypeImpl +0x14	apache-proto-check-g13	2026-12-14		
0x3ff400	0x3b23e0	CListItemArrayTypeImpl::GetTrans: vtable slot CListItemArrayTypeImpl +0x18	apache-proto-check-g13	2026-12-14		
0x3ff450	0x3b2440	CListItemArrayTypeImpl::SetFont: vtable slot CListItemArrayTypeImpl +0x20	apache-proto-check-g13	2026-12-14		
0x3ff4e0	0x3b2540	CListItemArrayTypeImpl::SetScale: vtable slot CListItemArrayTypeImpl +0x28	apache-proto-check-g13	2026-12-14		
0x3ff730	0x3b2800	CListItemArrayTypeImpl::VisualGratification: vtable slot CListItemArrayTypeImpl +0x38	apache-proto-check-g13	2026-12-14		
0x3ff7d0	new	CListItemArrayTypeImpl +0x40: CRdrEditor push and pop around the items	apache-proto-check-g13	2026-12-14		
0x3ff860	new	CListItemArrayTypeImpl +0x44: the largest of the items' ListItem +0xc, at least 1	apache-proto-check-g13	2026-12-14		
0x3ff920	new	CListItemArrayTypeImpl +0x48: calls each item's ListItem +0x10	apache-proto-check-g13	2026-12-14		
0x3ff9a0	new	CListItemArrayTypeImpl +0x4c: calls each item's ListItem +0x14	apache-proto-check-g13	2026-12-14		
0x3ffa20	0x3b2890	C2DCounter::~C2DCounter: vtable slot C2DCounter +0x8; its SOCOM 1 call place agrees; 1 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ffd10	0x3b2ce0	CClockSpec::Copy: vtable slot CClockSpec +0xc; 4 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x3ffe50	new	CClockSpec(_zrdr*), now out of line: CTextSpec keys inlined (CAPTION, SCALE, FONT, HCENTERED, RIGHT_JUSTIFIED, COLOR), CClockSpec vtable; caller GetObjectSpec	apache-proto-check-g13	2026-12-14		
0x3fffe0	new	basic_string assign from const char* (new MSL: 0x18c8d0, the replace core 0x18ca30 for null); callers 0x3ffe50, 0x404670, GetObjectSpec, CWrapSpec, hudReadHelpPopup, 0x43ba50	apache-proto-check-g13	2026-12-14		
0x4000b0	0x3b2ed0	CUIMapCtrlSpec::CUIMapCtrlSpec: its SOCOM 1 call place agrees; 15 of 15 paired calls common	apache-proto-check-g13	2026-12-14		
0x400500	0x3b3700	CRadioStripSpec::CRadioStripSpec: 11 of 11 paired calls common	apache-proto-check-g13	2026-12-14		
0x4007e0	0x3b35e0	CButtonSpec::~CButtonSpec: vtable slot CButtonSpec +0x8; 8 of 9 paired calls common	apache-proto-check-g13	2026-12-14		
0x400910	0x3b3a30	CCheckBoxSpec::CreateDisplayObj: vtable slot CCheckBoxSpec +0x10; 5 of 11 paired calls common	apache-proto-check-g13	2026-12-14		
0x400ac0	0x3b3c20	CCheckBoxSpec::CCheckBoxSpec: its SOCOM 1 call place agrees; 5 of 13 paired calls common	apache-proto-check-g13	2026-12-14		
0x400c50	new	vector<ActionItem> copy wrapper: zeroes the vector, then init<const ActionItem*> 0x405ee0; callers the CCheckBoxSpec copy constructor and Copy of CUIMapCtrlSpec, CUIListBoxSpec and CButtonSpec (SOCOM 1 called the __vector_deleter<ActionItem> constructor 0x3b3fa0 there)	apache-proto-check-g13	2026-12-14		
0x400ca0	new	basic_string copy wrapper (copy constructor 0x18d170); callers eight spec copy functions	apache-proto-check-g13	2026-12-14		
0x400cd0	new	ActionItem copy constructor (string copy, then fields +0xc..+0x2c); callers the CCheckBoxSpec copy constructor and Copy of CButtonSpec	apache-proto-check-g13	2026-12-14		
0x400d60	0x3b3fd0	CCheckBoxSpec::CCheckBoxSpec: sampled; its SOCOM 1 call place agrees; 14 of 15 paired calls common	apache-proto-check-g13	2026-12-14		
0x400f30	0x3b41e0	CHProgressBarSpec::CreateDisplayObj: vtable slot CHProgressBarSpec +0x10; 3 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x4010c0	new	CHProgressBarSpec(_zrdr*), out of line: CImageSpec(_zrdr*) 0x405960, then FILENAME_IS_UIVAR and LEADING_EDGE_NODE; caller GetObjectSpec	apache-proto-check-g13	2026-12-14		
0x4011f0	0x3b4370	CSliderBarSpec::CreateDisplayObj: vtable slot CSliderBarSpec +0x10; 5 of 11 paired calls common	apache-proto-check-g13	2026-12-14		
0x401380	0x3b4530	CUIListBoxSpec::CreateDisplayObj: vtable slot CUIListBoxSpec +0x10; 11 of 13 paired calls common	apache-proto-check-g13	2026-12-14		
0x401530	new	vector constructor (zeroes three words) called only by CUIListBoxSpec::CreateDisplayObj, where SOCOM 1 called vector_pod<unsigned>'s constructor; byte-identical with the __vector_deleter<ActionItem> constructor 0x3b3fa0, which SOCOM 2 inlines into 0x400c50; the exact pair is wrong	apache-proto-check-g13	2026-12-14		
0x401550	new	list<const void*> constructor wrapper (__list_deleter constructor); caller CUIListBoxSpec::CreateDisplayObj, at SOCOM 1's place of that constructor	apache-proto-check-g13	2026-12-14		
0x401580	0x3b4750	CUIListBoxSpec::CUIListBoxSpec: its SOCOM 1 call place agrees; 112 of 125 paired calls common	apache-proto-check-g13	2026-12-14		
0x402ba0	0x3b5cd0	CHandlerButtonSpec::CHandlerButtonSpec: its SOCOM 1 call place agrees; 9 of 9 paired calls common	apache-proto-check-g13	2026-12-14		
0x402d90	0x3b5ee0	CButtonSpec::CreateDisplayObj: vtable slot CButtonSpec +0x10; 4 of 9 paired calls common	apache-proto-check-g13	2026-12-14		
0x402e20	0x3b6010	CButtonSpec::InitializeButton: sampled; 2 of 3 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x402f40	0x3b60f0	CButtonSpec::CButtonSpec: 5 of 7 SOCOM 1 call places agree; 76 of 81 paired calls common	apache-proto-check-g13	2026-12-14		
0x403bd0	0x3b6ff0	CGameDlgDesign::LoadModels: 11 of 11 paired calls common	apache-proto-check-g13	2026-12-14		
0x403e70	0x3b72b0	CGameDlgDesign::LoadFromRdr: 25 of 32 paired calls common; called from the dialog loader 0x3eaf60 (SOCOM 1: SwitchMenu and Init)	apache-proto-check-g13	2026-12-14		
0x404440	0x3b77f0	CCounterSpec::CreateDisplayObj: vtable slot CCounterSpec +0x10; 5 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x404590	0x3b7900	CCounterSpec::Copy: vtable slot CCounterSpec +0xc; 5 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x404670	new	CCounterSpec(_zrdr*), out of line: CTextSpec keys inlined, then StartTime, ValVar, EndTime, Duration; caller GetObjectSpec	apache-proto-check-g13	2026-12-14		
0x4048d0	0x3b7a10	GetObjectSpec: 3 of 3 SOCOM 1 call places agree; 45 of 67 paired calls common	apache-proto-check-g13	2026-12-14		
0x404ea0	0x3b8520	CTextSpec::CTextSpec: 3 of 5 SOCOM 1 call places agree; 10 of 12 paired calls common	apache-proto-check-g13	2026-12-14		
0x4050c0	0x3b8790	GetControlSpec: 3 of 3 SOCOM 1 call places agree; 30 of 32 paired calls common	apache-proto-check-g13	2026-12-14		
0x4054a0	0x3b8bf0	CWrapSpec::CWrapSpec: its SOCOM 1 call place agrees; 19 of 23 paired calls common	apache-proto-check-g13	2026-12-14		
0x4057f0	0x3b9050	CImageSpec::CreateDisplayObj: vtable slot CImageSpec +0x10; 6 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x405960	0x3b91e0	CImageSpec(_zrdr*): missed pair; same keys in the same order (UIVAR, FILENAME, SIZE, XSIZE, YSIZE, PULSE) and the same calls; stores the CImageSpec vtable; now also called by the CUIListBoxSpec constructor and by CHProgressBarSpec's 0x4010c0	apache-proto-check-g13	2026-12-14		
0x405ae0	new	CDlgObjSpec(_zrdr*), out of line: UIVAR key, new CUIVariableSpec(_zrdr*); callers GetObjectSpec, CWrapSpec, 0x3ffe50 and 0x404670	apache-proto-check-g13	2026-12-14		
0x405b60	0x3b9390	@unnamed@zui_spec_cpp@::LoadDlgObjects: 2 of 2 SOCOM 1 call places agree; 8 of 8 paired calls common	apache-proto-check-g13	2026-12-14		
0x405ee0	0x3b97e0	init<const ActionItem*>: both 284 bytes with the same calls; called by the new vector<ActionItem> copy wrapper 0x400c50 and the CButtonSpec copy constructor 0x409e00; the tool's unsure pair with resize<CSaferStr> 0x3b9900 is wrong	apache-proto-check-g13	2026-12-14		
0x406000	0x3b9900	resize<CSaferStr>: missed pair; CGameDlgDesign::LoadFromRdr calls it at SOCOM 1's place; calls insert (0x35ccd0, list b) and erase 0x4063c0, as 0x3b9900 calls insert and erase	apache-proto-check-g13	2026-12-14		
0x4060b0	0x3b9a90	__vector_imp resize<ActionItem>: 4 of 4 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g13	2026-12-14		
0x406160	0x3b9b20	__vector_imp resize<CDesignDlgObj>: 2 of 2 SOCOM 1 call places agree; 2 of 5 paired calls common	apache-proto-check-g13	2026-12-14		
0x4062a0	0x3b9dd0	__vector_imp resize<CDlgDesignModel>: its SOCOM 1 call place agrees; 2 of 6 paired calls common	apache-proto-check-g13	2026-12-14		
0x4063c0	0x3b9fa0	erase<CSaferStr>: missed pair; the only caller is resize<CSaferStr> on both sides; 12-byte elements; the assign loop is out of line (0x406500), the string destructor inlined	apache-proto-check-g13	2026-12-14		
0x406500	new	CSaferStr copy loop (string assign through the replace core 0x18ca30); caller erase<CSaferStr> 0x4063c0	apache-proto-check-g13	2026-12-14		
0x406720	0x3ba680	__vector_imp insert<ActionItem>: its SOCOM 1 call place agrees; 15 of 15 paired calls common	apache-proto-check-g13	2026-12-14		
0x406c10	0x3bab60	erase<CDesignDlgObj>: the only caller is resize<CDesignDlgObj> (0x406160 / 0x3b9b20) on both sides; operator= now inlined	apache-proto-check-g13	2026-12-14		
0x406db0	new	CDesignDlgObj copy loop, forward (operator= 0x4003c0, 40-byte stride); caller erase<CDesignDlgObj> 0x406c10; the tool's pair with basic_string::operator= 0x3bad40 (0.000) is wrong	apache-proto-check-g13	2026-12-14		
0x406e20	0x3bad50	insert<CDesignDlgObj>: the only caller is resize<CDesignDlgObj> 0x406160 on both sides ("Memory allocation failure"); elements now 40 bytes, copy loops out of line (0x4072a0, 0x407300, 0x407370); the tool's unsure pair with allocate<CharArray> 0x3b9d70 (80 bytes) is wrong	apache-proto-check-g13	2026-12-14		
0x4072a0	new	CDesignDlgObj copy loop, forward (operator= 0x4003c0, 40-byte stride); caller insert<CDesignDlgObj> 0x406e20	apache-proto-check-g13	2026-12-14		
0x407300	new	CDesignDlgObj copy loop, backward (operator= 0x4003c0); caller insert<CDesignDlgObj> 0x406e20	apache-proto-check-g13	2026-12-14		
0x407370	new	CDesignDlgObj copy construction: zeroes the object (1.0 at +0xc), then operator= 0x4003c0; caller insert<CDesignDlgObj> 0x406e20	apache-proto-check-g13	2026-12-14		
0x4073d0	0x3bb6e0	__vector_imp erase<CDlgDesignModel>: its SOCOM 1 call place agrees	apache-proto-check-g13	2026-12-14		
0x407550	new	CDlgDesignModel copy loop (0x407600 twice per element); caller erase<CDlgDesignModel> 0x4073d0	apache-proto-check-g13	2026-12-14		
0x407600	0x3bad40	basic_string::operator=(const basic_string&): missed pair; the new MSL body (short-form copy, else the replace core 0x18ca30) against SOCOM 1's tail call to assign(str, 0, npos); the only out-of-line copy in each image; callers changed with the inlining (SOCOM 1: erase and insert of CDesignDlgObj; SOCOM 2: CDlgDesignModel::operator= 0x407b70 and the copy loops 0x407550, 0x407c10)	apache-proto-check-g13	2026-12-14		guess
0x4076d0	0x3bb8d0	insert<CDlgDesignModel>: the only caller is resize<CDlgDesignModel> (0x4062a0 / 0x3b9dd0) on both sides; calls CDlgDesignModel::operator= as before, the copy loops out of line (0x407c10, 0x407cc0)	apache-proto-check-g13	2026-12-14		
0x407b70	0x3bb840	CDlgDesignModel::operator=: unsure, confirmed; two string assignments (0x407600 twice; SOCOM 1 assign twice); called by insert<CDlgDesignModel> 0x4076d0 on both sides	apache-proto-check-g13	2026-12-14		
0x407c10	new	unplaced; CDlgDesignModel copy loop, backward (0x407600 twice per element); caller insert<CDlgDesignModel> 0x4076d0, in the zui_spec.cpp range	apache-proto-check-g13	2026-12-14	src/gamez/zUI/zui_spec.cpp	guess
0x407cc0	new	unplaced; CDlgDesignModel copy construction (two string copies); caller insert<CDlgDesignModel> 0x4076d0, in the zui_spec.cpp range	apache-proto-check-g13	2026-12-14	src/gamez/zUI/zui_spec.cpp	guess
0x40a260	new	CImageSpec copy constructor, now out of line: the CDlgObjSpec part with the CUIVariableSpec copy inlined (new, CSTable, _strdup, _zrdr::Clone, "zui_cleanup.cpp"), CDlgObjSpec then CImageSpec vtables; callers Copy of CHProgressBarSpec 0x40a1f0 and CUIListBoxSpec 0x40a4c0, where SOCOM 1 called the CUIVariableSpec copy constructor 0x3bd8b0; sits in the zui_cleanup.cpp range; the tool's unsure pair with init<const ActionItem*> 0x3b97e0 is wrong	apache-proto-check-g13	2026-12-14		
0x40c660	0x3c0aa0	CStickDeadzoneTuner::UpdateUIVar: vtable slot CStickDeadzoneTuner +0xc; 1 of 1 paired calls common	apache-proto-check-g13	2026-12-14		
0x40c890	0x3c0cb0	CSoundTuner::UpdateUIVar: vtable slot CSoundTuner +0xc; 4 of 4 paired calls common	apache-proto-check-g13	2026-12-14		
0x40cf40	0x3c12d0	InitSystemTuners: its SOCOM 1 call place agrees; 40 of 40 paired calls common	apache-proto-check-g13	2026-12-14		
0x40d750	new	unplaced; soft-keyboard code: key states through 0x40d870 (twice), CSkbKeyProps::SetButtonState and 0x40db30 (twice); caller 0x40e420 (zui_skb); the list put it in zui_tuner.cpp, but it ends right where zui_skb.cpp's range starts (0x40d820)	apache-proto-check-g13	2026-12-14	src/gamez/zUI/zui_skb.cpp	guess
0x415e10	new	releases an owned object: clears +0x18, deletes +0x14 through its virtual destructor; called only by CSoftKeyboard::InvalidateDisplay (list b); the tool's unsure pair with swap<C2DFontEntry> 0x39fe10 is wrong	apache-proto-check-g13	2026-12-14		
removed	0x39cc00	inlined into the new dialog loader 0x3eaf60 (its vector destructors 0x3eb1a0, 0x3eb200, 0x3eb260 and the string destructors are called there), which took the call places in SwitchMenu and Init	apache-proto-check-g13	2026-12-14		
removed	0x39cd30	inlined into the new dialog loader 0x3eaf60 (vector constructors 0x3eb2c0..0x3eb320, string constructors)	apache-proto-check-g13	2026-12-14		
removed	0x39ce30	old MSL compressed_pair layer, inlined by the new MSL (stores the capacity word); 0x3eaf60 calls per-type vector constructors instead	apache-proto-check-g13	2026-12-14		
removed	0x39ce40	old MSL compressed_pair layer, inlined by the new MSL (stores the capacity word); 0x3eaf60 calls per-type vector constructors instead	apache-proto-check-g13	2026-12-14		
removed	0x39ce50	old MSL compressed_pair layer, inlined by the new MSL (stores the capacity word); 0x3eaf60 calls per-type vector constructors instead	apache-proto-check-g13	2026-12-14		
removed	0x39ce60	old MSL compressed_pair layer, inlined by the new MSL (stores the capacity word); 0x3eaf60 calls per-type vector constructors instead	apache-proto-check-g13	2026-12-14		
removed	0x39e210	vector constructor of hudReadHelpPopup (its only caller); SOCOM 2 zeroes those vectors inline in the hud_scorepopup object constructors 0x4ecdb0..0x4ecee0; the exact twin 0x3eb2c0 is another vector	apache-proto-check-g13	2026-12-14		
removed	0x39f030	basic_string::data of the old MSL string; inlined	apache-proto-check-g13	2026-12-14		
removed	0x39f060	__vector_deleter<ActionItem>::data; inlined	apache-proto-check-g13	2026-12-14		
removed	0x39fe10	the C2DFontEntry vector is gone (SOCOM 2 keeps font entries in a tree: 0x359e70 and 0x35c530..0x35c630); CGameMenu::Clear and CSoftKeyboard::InvalidateDisplay call those	apache-proto-check-g13	2026-12-14		
removed	0x39fe70	the C2DFontEntry vector is gone, as 0x39fe10	apache-proto-check-g13	2026-12-14		
removed	0x3a1930	inlined into the new CUIListBox item clear 0x3f8de0; ListItem now has a vtable without a destructor slot	apache-proto-check-g13	2026-12-14		
removed	0x3a2180	inlined into CUIMapCtrl::TickZAnimCmd and HandlePad (nothing stands at its two call places)	apache-proto-check-g13	2026-12-14		
removed	0x3a54d0	class CTickerTapeText dropped (no RTTI name in SOCOM 2; CSecureText is new)	apache-proto-check-g13	2026-12-14		
removed	0x3a5660	class CTickerTapeText dropped (no RTTI name in SOCOM 2; CSecureText is new)	apache-proto-check-g13	2026-12-14		
removed	0x3a56e0	operator+(const string&, ...): its only caller CTickerTapeText::SetString is dropped	apache-proto-check-g13	2026-12-14		
removed	0x3a5750	class CTickerTapeText dropped (no RTTI name in SOCOM 2; CSecureText is new)	apache-proto-check-g13	2026-12-14		
removed	0x3a5760	class CTickerTapeText dropped (no RTTI name in SOCOM 2; CSecureText is new)	apache-proto-check-g13	2026-12-14		
removed	0x3a63f0	class CCycleButton dropped (with CCycleButtonSpec and CycleItem)	apache-proto-check-g13	2026-12-14		
removed	0x3a64e0	class CCycleButton dropped (with CCycleButtonSpec and CycleItem)	apache-proto-check-g13	2026-12-14		
removed	0x3a6630	class CCycleButton dropped (with CCycleButtonSpec and CycleItem)	apache-proto-check-g13	2026-12-14		
removed	0x3a69c0	class CCycleButton dropped (with CCycleButtonSpec and CycleItem)	apache-proto-check-g13	2026-12-14		
removed	0x3aaa20	CUIListBox::IsItemVisible: its only caller RequestGameInfo is removed	apache-proto-check-g13	2026-12-14		
removed	0x3ab5b0	list iterator operator: inlined into CUIListBox::UpdateUIVar	apache-proto-check-g13	2026-12-14		
removed	0x3b0530	vector_pod<unsigned>::operator[] const: inlined (CListItemArrayTypeImpl::DrawPrep, the CZLineMap callers)	apache-proto-check-g13	2026-12-14		
removed	0x3b17e0	class CTickerTapeText dropped (no RTTI name in SOCOM 2; CSecureText is new)	apache-proto-check-g13	2026-12-14		
removed	0x3b2980	basic_string::append(const string&): its only caller operator+ 0x3a56e0 is dropped	apache-proto-check-g13	2026-12-14		
removed	0x3b3360	class CCycleButton dropped (with CCycleButtonSpec and CycleItem)	apache-proto-check-g13	2026-12-14		
removed	0x3b3fa0	__vector_deleter<ActionItem> constructor: inlined into the copy wrapper 0x400c50, which stands at its four SOCOM 1 call places; the exact twin 0x401530 is another vector	apache-proto-check-g13	2026-12-14		
removed	0x3b3fc0	old MSL compressed_pair layer, inlined by the new MSL (first)	apache-proto-check-g13	2026-12-14		
removed	0x3b77e0	__vector_deleter<CSaferStr>::data; inlined	apache-proto-check-g13	2026-12-14		
removed	0x3b9640	class CCycleButton dropped (with CCycleButtonSpec and CycleItem)	apache-proto-check-g13	2026-12-14		
removed	0x3b9cf0	reference-counted string CharArray constructor of the old MSL; the new MSL string has none	apache-proto-check-g13	2026-12-14		
removed	0x3b9d70	allocator<CharArray>::allocate of the old MSL string; the tool's unsure pair with 0x406e20 (insert<CDesignDlgObj>) is wrong	apache-proto-check-g13	2026-12-14		
removed	0x3b9dc0	allocator<CharArray> constructor of the old MSL string	apache-proto-check-g13	2026-12-14		
removed	0x3ba540	old MSL compressed_pair layer, inlined by the new MSL (swap)	apache-proto-check-g13	2026-12-14		
removed	0x3bab30	old MSL compressed_pair layer, inlined by the new MSL (first)	apache-proto-check-g13	2026-12-14		
removed	0x3bab40	old MSL compressed_pair layer, inlined by the new MSL (swap)	apache-proto-check-g13	2026-12-14		
removed	0x3bb6b0	old MSL compressed_pair layer, inlined by the new MSL (first)	apache-proto-check-g13	2026-12-14		
removed	0x3bb6c0	old MSL compressed_pair layer, inlined by the new MSL (swap)	apache-proto-check-g13	2026-12-14		
removed	0x3bc0a0	old MSL compressed_pair layer, inlined by the new MSL (swap)	apache-proto-check-g13	2026-12-14		
```

## New and removed

The missed pairs (8):

| SOCOM 2 | SOCOM 1 | how it was found |
|---|---|---|
| 0x3f1a60 (new) | 0x3a6dc0 `CPlainBmp::SetPulse` (removed) | same body, `SetTrans` slot shifted by the 2D family's 0x10 |
| 0x405960 (new) | 0x3b91e0 `CImageSpec(_zrdr*)` (removed) | same keys in the same order, same calls |
| 0x4063c0 (new) | 0x3b9fa0 `erase<CSaferStr>` (removed) | only caller `resize<CSaferStr>` on both sides |
| 0x406000 (new) | 0x3b9900 `resize<CSaferStr>` (the unsure 0x405ee0's side) | `LoadFromRdr`'s call place |
| 0x406e20 (unsure) | 0x3bad50 `insert<CDesignDlgObj>` (removed) | only caller `resize<CDesignDlgObj>` on both sides |
| 0x407600 (new) | 0x3bad40 `basic_string::operator=` (the deviating 0x406db0's side) | the only out-of-line copy in each image; a guess |
| 0x3ebfb0 (new) | 0x33c1f0 `CGameMenu::PrepControls` (removed, `Apps/FTS/state`) | empty body, the slot no menu overrides; a guess |
| 0x35ccd0 (new, list b) | 0x3ba0c0 `insert<CSaferStr>` (removed) | callers `resize<CSaferStr>` and the HUD code on both sides; not in the block |

The other 71 new rows are new code: the list-item and button helpers, the out-of-line spec
constructors and the library layers described above, each with a one-line reason in the block. The
other 36 removed rows are inlined (the `CGameDlgDesign` constructor and destructor, `~ListItem`,
`CUIMapCtrl::LerpPos`, the `compressed_pair` and `data()` helpers), belong to dropped classes
(`CTickerTapeText` with its `operator+` and `append`, `CCycleButton`, `CCycleButtonSpec`,
`CycleItem`), lost their only caller (`CUIListBox::IsItemVisible`: `RequestGameInfo` is removed), or
belong to containers that changed (the old string's `CharArray`, the `C2DFontEntry` vector).

## Open questions for the user

Placements, all guesses:

1. 0x3ed3f0, 68 bytes (the shared 0x58-byte record set-up, unplaced): zui.cpp, where it sits among
   zui.cpp functions?
2. 0x3ee3c0, 112 bytes (`~CSecureText`, unplaced): zui.cpp's range ends here and zui_2d.cpp's
   starts at 0x3ee430; `CSecureText::SetString` (0x3ee480) is in zui_2d.cpp. The block proposes
   zui_2d.cpp. Or does the new class get its own file?
3. 0x407c10 and 0x407cc0, up to 0x407e08 (two copy helpers of `insert<CDlgDesignModel>`, unplaced): zui_spec.cpp,
   inside its range.
4. 0x40d750, 200 bytes (soft-keyboard code, unplaced; the list put it in zui_tuner.cpp): zui_skb.cpp.
   It calls only soft-keyboard functions, and list b also starts zui_skb.cpp there.
5. Rows whose map owner follows SOCOM 1's place, while SOCOM 2 emitted them elsewhere:
   - 0x2b5a50 `c_str` (owner zui_2d.cpp) sits in the zSeal range;
   - 0x35fb90 `clear<CSaferStr>` (owner zui.cpp) sits right after zui_skb.cpp's range 0x359a70..0x35fb80;
   - 0x40a260, the `CImageSpec` copy constructor (owner zui_spec.cpp), sits in zui_cleanup.cpp's
     range 0x409600..0x40c2f0;
   - 0x415e10 (owner zui.cpp) sits in the zui_skb_srv.cpp range that list b found
     (0x415cc0..0x41d280).

   Should these follow the SOCOM 2 position?

## Hints for other checkers

- **List b (zui_skb, zui_cleanup, zui_var).** Two of its rows settled as new have SOCOM 1 partners
  in this list:
  - 0x35d300 is `~__vector_deleter<CSaferStr>` = SOCOM 1's 0x3a11a0: it calls `clear<CSaferStr>`
    0x35fb90 (paired with 0x3a1360 here), then deletes, as 0x3a11a0 does. The tool had given 0x3a11a0
    to 0x3ee0a0, which is `~__vector_deleter<ActionItem>` (0x3a1210).
  - 0x35ccd0 is `insert<CSaferStr>` = SOCOM 1's 0x3ba0c0: 12-byte elements, "Memory allocation
    failure"; its callers include `resize<CSaferStr>` 0x406000 and the HUD code (0x4ece80), as
    0x3ba0c0's are `resize` and `hudReadHelpPopup`.
  - 0x35b1f0, which the dialog loader 0x3eaf60 calls where SOCOM 1's `~CGameDlgDesign` called the
    `CSaferStr` vector destructor, looks like the outer `~vector<CSaferStr>` layer (as 0x3eb1a0,
    0x3eb200 and 0x3eb260 are for the other vectors), not font code.
- **`Apps/FTS/state`.** SOCOM 1's `CGameMenu::PrepControls` 0x33c1f0 is settled here with 0x3ebfb0
  (a guess); `MyTick` 0x33c1e0 is already exact with 0x3e96e0.
- **zTwoD.** The four new `C2D` virtuals shift every later slot of the 2D family by 0x10; calls
  through those slots in other modules shift with them (`SetTrans` +0x24 becomes +0x34).
- **HUD.** SOCOM 1's vector constructor 0x39e210 (`hudReadHelpPopup` is its only caller) is
  inlined in SOCOM 2 into the hud_scorepopup object constructors 0x4ecdb0..0x4ecee0.
- **zSeal.** SOCOM 2's only `c_str` is 0x2b5a50, in the zSeal range; it is SOCOM 1's 0x3a40a0.
- Identical 20-byte vector constructors are common in this code (0x3eb2c0..0x3eb320, 0x401530,
  0x1e8d20): an `exact` pair among them says nothing; use the callers.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 45 (2 in the list) | 43 | 2 (0x3eb2c0, 0x401530) |
| deviating | 257 (198 in the list, 1 sampled above the line, 58 cross-checked) | 255 | 2 (0x406db0, 0x3eb1a0) |
| unsure | 10 | 4 (0x2b5a50, 0x35fb90, 0x3fd890, 0x407b70) | 6 (0x3ee0a0, 0x3f8de0, 0x405ee0, 0x406e20, 0x40a260, 0x415e10) |
| new | 77 (72, plus 5 unplaced rows the list placed here) | 71 | 6 missed pairs (`SetPulse`, `CImageSpec(_zrdr*)`, `resize<CSaferStr>`, `erase<CSaferStr>`, `basic_string::operator=`, `PrepControls`) |
| removed | 41 | 36 | 5 missed pairs (`SetPulse`, `CImageSpec(_zrdr*)`, `erase<CSaferStr>`, `insert<CDesignDlgObj>`, `insert<CSaferStr>`) |

- Sample: 15 sampled rows, all confirmed.
- Cross-check: the 101 committed pairs of the four files outside the list were compared by vtable
  slots, call places and calls through the map. 94 agree by vtable slot or call place; one of them,
  0x3eb1a0, is wrong (it stands at three of SOCOM 1's call places as an outer layer). The 7 without
  that evidence were settled another way: identical bytes with one copy (0x3ed6f0, 0x4f8da0), their
  calls (0x3edfa0, 0x3ee180 by its `clear` call), the static initialisers' registrations
  (0x54f3d0, 0x54f460), and 0x4003c0 (`CDesignDlgObj::operator=`) by its callers, the copy loops of
  `insert<CDesignDlgObj>`.
- What the tool missed most:
  - new library layers (outer destructors, copy wrappers and loops) that stand where SOCOM 1 called
    the inner function: the tool pairs the layer and leaves the real function unsure or new;
  - functions whose callers changed with inlining (`SetPulse`, `basic_string::operator=`), found
    by their bodies;
  - byte-identical small constructors (`exact` with the wrong vector).
