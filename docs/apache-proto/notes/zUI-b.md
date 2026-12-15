# Stage 2: zUI list b, the files zui_skb, zui_cleanup and zui_var (2026-12-14)

List `gamez/zUI` list b, made with
`python tools/release/compare.py --lane apache-proto --lists gamez/zUI` (sheet with
`--sheet gamez/zUI --list b`) at HEAD e78eaa5d. The pairing is the lane's map (see
`comparison-start.md`). Checked by `g14`, who did not write the tool. List a (the other zUI files)
was checked at the same time by g13; none of its rows are settled here. Rows as the map has them
(owner file on either side):

| file | exact | deviating | unsure | new | removed |
|---|---|---|---|---|---|
| zui_var.cpp | 1 | 16 (15 `below-line`) | 0 | 15 | 4 |
| zui_cleanup.cpp | 13 | 43 (30 `below-line`) | 0 | 6 | 12 |
| zui_skb.cpp | 10 | 17 (11 `below-line`) | 3 | 64 | 59 |
| list b | 4 | 56 (7 `weak`) | 3 | 165 (80 of them owner-less rows inside the owner ranges) | 75 |

The list has 303 uncertain rows and 15 sampled of 69 deviating rows (14 of the sampled rows are also
uncertain rows), 304 rows in all.

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g14/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- call lists were compared through the map: for each pair, the paired callers' call lists were
  aligned to see whether SOCOM 1's call falls on the same call place;
- vtables were read slot by slot with RTTI names (vtable +0 to typeinfo to name); the 14 `Spec`
  classes both versions have pair slot for slot;
- the static initialisers' registered (object, destructor) pairs were traced;
- strings (file names, rdr tags, RTTI names) were searched in both images.

Ghidra was not needed. Every committed pair of the three files was cross-checked, not only the
sample.

## What changed between SOCOM 1 and SOCOM 2

- **zui_var: the variable manager.**
  - The manager's variable records are 48 bytes (were 28); the dormant flag moved from +0x18 to +0x24.
    `FindDormantVar`'s revive tail is out of line (0x409380) and `Add` now calls it, not
    `UnSerialize`, which is a thin wrapper over `Add` and `Set`.
  - `CUIVariable`'s mixin vector moved from +0x10 to +0x1c. Attach and detach of one mixin are out of
    line (0x4091f0, 0x408ef0), with ten iterator helpers of the newer library (0x409110..0x4091d0)
    and an out-of-line `find` (0x4092b0). `IsAttached` and `push_back<UIVarMixin*>` are inlined.
    `DetachAll` is a function again (0x408e60), called by `Destroy`; `Reset` calls `Destroy`.
  - `CSTable` gained a vtable (0x5554c0): `Clear` is virtual (0x367a20). The new class
    `CUIVarSTable` (vtable 0x556490, RTTI name at 0x52f188) adds the override 0x409550: guarded by a re-entry counter, it runs
    `CollectGarbage` before creating a string. `CollectGarbage` calls the new per-variable helper 0x408650,
    which re-creates the name and calls `_Refresh` (0x4086a0), then `Clear` through the vtable.
- **zui_cleanup: the dialog specs.**
  - New class `CSecureTextSpec` (vtable 0x556660, RTTI name 0x52f420, `GetType` "SECURETEXT";
    `GetObjectSpec` 0x4048d0 reads the same tag). Its display class `CSecureText` (RTTI 0x52dc80) is
    new too.
  - `CCycleButtonSpec` and `CTickerSpec` are gone: no vtable, no RTTI name, no "CYCLEBUTTON" or
    "TICKERTAPETEXT" string. `CTickerTapeText` and `CCycleButton` are gone as well.
  - The `Spec` destructors end in `~CDlgObjSpec`; the `CUIVariableSpec` copy constructor is inlined
    into the `CDlgObjSpec` copy constructor 0x40b6c0, and a `CTextSpec` copy constructor (guessed
    name) is out of line at 0x40ad50. The `CDesignDlgObj` vector copy (0x409ac0) and three
    `vector_pod` copy wrappers (0x409dd0, 0x40a730, 0x40a780) are new out-of-line helpers.
  - All other slots of the 14 shared `Spec` vtables pair one to one.
- **zui_skb: the soft keyboard, rewritten for Korean input.**
  - The code is split over three units: zui_skb.cpp (0x40d750..0x411e98), a new Korean input unit
    (0x411ea0..0x415cbc: jamo names, "KoreanInputRules"), and the new zui_skb_srv.cpp
    (0x415cc0..0x41d280, its name string 0x52fff0). Each has its own static initialiser: 0x54f4c0,
    0x54f500, 0x54f590.
  - `CreateSoftKeyboard` (0x40ff80, 804 bytes, was 5148) lost the key reader (0x40fb00), the
    property reader (0x417d10, in zui_skb_srv.cpp) and its many template calls. `ZuiInit` (0x40f540)
    hands `CommonSoftKeyboardProps` to 0x418930.
  - `HandleInput` (3640 bytes) is split: `SkbHandleInput` calls 0x416910 (the stick), 0x40fe20
    (navigation) and 0x40eee0 (buttons). `Tick` is inlined into `TickSkb` (0x40f790), and
    `TickScaling` moved into zui_skb_srv.cpp (0x416760). `HandleUsbKbd`, `OnAltKey`, `DoIt`,
    `AddCasedChar`, `SetInsertPt` and `SyncHighlightToGridPos` are gone.
  - `GetCurKey` (0x40d870) inlines `FindKeyProps`' map find; keys are 4 bytes (were 2).
  - `CBmpWithNode` left the anonymous namespace: its RTTI name is "CBmpWithNode", not
    "@unnamed@zui_skb_cpp@::CBmpWithNode".
  - The keyboard event ids passed to `RunEventAnim` shift by one (15 to 16, 28 to 29); SOCOM 2 has a
    fourth event name, ON_SKB_APPLY2.
  - `StrToSkbKey` (0x40f8f0) also reads "Switch", numbers and jamo names.
- **Font code in zui_skb's owner range.** 0x359a70..0x35fb80 is `C2DFont` code (Korean glyph layouts
  read by `C2DFont::Load`: Jamo, CharLayouts, Styles, VowelRangeLayouts, LeadRangeLayouts,
  LeadLayoutUsage, with their maps and vectors). Only the exact row 0x359a70 put it in zui_skb's
  range.

## The 0.70 line

The deviating pairs of the three files, every one checked (call places, calls, vtable slots,
registrations):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 25 | 25 | 0 |
| 0.30 to 0.50 | 17 | 17 | 0 |
| 0.50 to 0.70 | 14 | 14 | 0 |
| 0.70 and above, sampled | 1 | 1 | 0 |
| 0.70 and above, all (cross-check) | 20 | 19 | 1 (0x40af50 at 0.841, `CSecureTextSpec::CreateDisplayObj` paired with `CTickerSpec`'s) |

The 7 `weak` pairs are all right. The lowest right pair is `CWrapSpec::Copy` at 0.103 (vtable
slot). Low similarity measured the compiler change and the reworked keyboard, not identity.

The tool's errors gather outside the deviating class:

- `new` and `removed`: 34 rows are missed pairs: 16 pairs inside the list, plus `TickScaling` and
  the static initialiser, whose SOCOM 2 sides lie outside the list. The rewritten keyboard put most of SOCOM 1's functions among the
  removed rows and their successors among the new rows.
- `exact`: 3 of 24 are wrong: one-instruction functions with equal bytes but other callers.

## Checked rows

Every uncertain row of the list has its verdict and reason in [Settled pairs](#settled-pairs),
except 0x3c26e0 (see [Still unsure](#still-unsure)). Confirmed pairs give the call places that
agree ("k SOCOM 1 call places agree"), the paired calls both sides share, or the vtable slot or
registration. "Missed pair" marks a new or removed row that pairs with another row. A wrong pair is
written as a `new` line for its SOCOM 2 side plus a `removed` line or the line of the real pair.

The sampled deviating rows (15), all confirmed: 0x408430, 0x408bd0, 0x4097d0, 0x409b20, 0x40a4c0,
0x40a9a0, 0x40ac80, 0x40b910, 0x40bc30, 0x40bfa0, 0x40bfb0, 0x40c2f0, 0x40fd80, 0x410710, 0x410a20.

Ten rows were already settled by other checkers and are not repeated: 0x359a80, 0x359a90,
0x359ab0, 0x359ad0, 0x359af0, 0x359b70, 0x359bc0, 0x359e70 (g3, zTwoD), 0x35d730 (g1) and
0x40da00 (clib). The first nine agree; 0x40da00 does not (see Still unsure).

The block also settles rows outside the list that settle rows of the list or correct cross-checked
pairs: 0x416760 (`TickScaling`), 0x54f4c0 (`__sinit_zui_skb.cpp`), 0x367a20 (`CSTable::Clear`),
0x408650, 0x409550, 0x40af50 with 0x3be450, and 0x359a70 with 0x3c8210.

## Settled pairs

```
release	prototype	basis	checker	date	owner	flags
0x357f10	new	push_back of a pointer vector called by the five zTwoD GetAssetLibs (0x357e40, 0x35fc30, 0x360d40, 0x361810, 0x364340), which inline it in SOCOM 1; equal bytes to push_back<UIVarMixin*>, which SOCOM 2 inlines into 0x4091f0; the exact pair is wrong	g14	2026-12-14		
0x359a70	new	one-instruction constructor of the font code (only caller C2DFont::Load 0x359460); equal bytes to zui_skb CInit<int,0>(), which no SOCOM 2 keyboard code calls; the exact pair is dropped	g14	2026-12-14		
0x359fd0	new	new C2DFont code: glyph lookup in the font map; callers C2DString code (0x362c90, 0x362f20, 0x363d20) at the place of SOCOM 1 C2DFont::GetEntry	g14	2026-12-14		
0x35a060	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35acd0, 0x35bb40	g14	2026-12-14		
0x35a2a0	new	new C2DFont code (Korean glyph layouts, font map): reads "DispPos" "HorScale" "VertScale"; caller 0x35b250, 0x35b600	g14	2026-12-14		
0x35a390	new	new C2DFont code (Korean glyph layouts, font map): reads "VowelRangeLayouts" "Name" "Default" "NoTrail"; caller 0x35b010	g14	2026-12-14		
0x35a790	new	new C2DFont code (Korean glyph layouts, font map): reads "LeadRangeLayouts" "Name" "Default"; caller 0x35b010	g14	2026-12-14		
0x35aae0	new	new C2DFont code (Korean glyph layouts, font map): reads "LeadLayoutUsage" "Default"; caller 0x35b010	g14	2026-12-14		
0x35acd0	new	new C2DFont code (Korean glyph layouts, font map): reads "Styles" "Name"; caller 0x35b010	g14	2026-12-14		
0x35b010	new	new C2DFont code (Korean glyph layouts, font map): reads "Jamo" "texture" "baseline" "lKerning" "rKerning"; caller 0x359460	g14	2026-12-14		
0x35b1f0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x3eaf60	g14	2026-12-14		
0x35b250	new	new C2DFont code (Korean glyph layouts, font map): reads "CharLayouts" "Name" "Styles"; caller 0x35b010	g14	2026-12-14		
0x35b600	new	new C2DFont code (Korean glyph layouts, font map): reads "Elems"; caller 0x35b770	g14	2026-12-14		
0x35b770	new	new C2DFont code (Korean glyph layouts, font map): reads "texture" "Code" "baseline" "lKerning" "rKerning" "color"; caller 0x359460	g14	2026-12-14		
0x35bb40	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35b600, 0x35b770	g14	2026-12-14		
0x35bc20	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35b770	g14	2026-12-14		
0x35bea0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c110	g14	2026-12-14		
0x35bf30	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35bc20, 0x35c110, 0x35c450	g14	2026-12-14		
0x35bf40	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359bc0	g14	2026-12-14		
0x35bfc0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35acd0	g14	2026-12-14		
0x35c090	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359040	g14	2026-12-14		
0x35c110	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359e70, 0x35c530, 0x3ecd40, 0x3ed300 ...	g14	2026-12-14		
0x35c410	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c110	g14	2026-12-14		
0x35c420	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c110	g14	2026-12-14		
0x35c430	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c110	g14	2026-12-14		
0x35c440	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c110	g14	2026-12-14		
0x35c450	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c110	g14	2026-12-14		
0x35c520	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c110	g14	2026-12-14		
0x35c530	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359e70	g14	2026-12-14		
0x35c570	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359e70	g14	2026-12-14		
0x35c630	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359e70, 0x3ed440, 0x4103b0	g14	2026-12-14		
0x35c650	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359af0	g14	2026-12-14		
0x35c880	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c650	g14	2026-12-14		
0x35c890	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c650	g14	2026-12-14		
0x35c8a0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c650	g14	2026-12-14		
0x35c8b0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c650	g14	2026-12-14		
0x35c8c0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359b70	g14	2026-12-14		
0x35c8e0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359040, 0x35bb40	g14	2026-12-14		
0x35c9a0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35b250	g14	2026-12-14		
0x35ca80	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c9a0, 0x35e1e0, 0x35e3a0, 0x35fae0	g14	2026-12-14		
0x35cb00	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c9a0	g14	2026-12-14		
0x35cb30	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35a390	g14	2026-12-14		
0x35cbf0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35a790	g14	2026-12-14		
0x35ccd0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35a390, 0x35a790, 0x35acd0, 0x35b250 ...	g14	2026-12-14		
0x35d130	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x3591f0	g14	2026-12-14		
0x35d140	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359bc0, 0x362c90, 0x362f20, 0x3636d0 ...	g14	2026-12-14		
0x35d1b0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359e70	g14	2026-12-14		
0x35d220	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359e70	g14	2026-12-14		
0x35d290	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x359e70	g14	2026-12-14		
0x35d300	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35b010, 0x35b1f0, 0x41bcc0, 0x4eae40	g14	2026-12-14		
0x35d370	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35bc20, 0x35d6c0	g14	2026-12-14		
0x35d4e0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35bc20	g14	2026-12-14		
0x35d610	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35d4e0	g14	2026-12-14		
0x35d6c0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35d610	g14	2026-12-14		
0x35d750	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35d6c0	g14	2026-12-14		
0x35d760	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35d6c0	g14	2026-12-14		
0x35d780	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35d6c0	g14	2026-12-14		
0x35d790	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35bfc0	g14	2026-12-14		
0x35d8e0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c8e0	g14	2026-12-14		
0x35dbe0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c8e0	g14	2026-12-14		
0x35e1e0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c9a0	g14	2026-12-14		
0x35e3a0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35c9a0	g14	2026-12-14		
0x35e970	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35e3a0	g14	2026-12-14		
0x35ea30	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35cb30	g14	2026-12-14		
0x35ed10	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35cb30	g14	2026-12-14		
0x35f2d0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35cbf0	g14	2026-12-14		
0x35f560	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35cbf0	g14	2026-12-14		
0x35fae0	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35d1b0	g14	2026-12-14		
0x35fb70	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35d220	g14	2026-12-14		
0x35fb80	new	new C2DFont code (Korean glyph layouts, font map) (helper or template); caller 0x35d290	g14	2026-12-14		
0x367a20	0x31cf40	CSTable::Clear: now virtual, first slot of the new CSTable vtable 0x5554c0 and of CUIVarSTable's 0x556490; memset then free as in SOCOM 1; CollectGarbage calls it through that slot at SOCOM 1's Clear call place	g14	2026-12-14		
0x407e10	0x3bc0d0	CUIVarManager::UnSerialize: vtable slot 0x55648c = 0x48b83c; now a thin wrapper over Add and Set	g14	2026-12-14		
0x407e70	0x3bc2a0	CUIVarManager::Serialize: vtable slot 0x556488 = 0x48b838; 9 of 9 paired calls common	g14	2026-12-14		
0x407fc0	0x3bc3c0	CUIVarManager::Add: 77 SOCOM 1 call places agree	g14	2026-12-14		
0x408100	0x3bc630	CUIVarManager::Find: 11 SOCOM 1 call places agree	g14	2026-12-14		
0x4081d0	0x3bc6d0	CUIVarManager::FindDormantVar: same loop over the variable records, now 48 bytes (were 28), flag at +0x24 (was +0x18); the revive tail moved to 0x409380; its caller moved from UnSerialize to Add	g14	2026-12-14		
0x408260	0x3bc790	CUIVarManager::CollectGarbage: 3 SOCOM 1 call places agree; same loop over the records; the per-variable refresh is now 0x408650 and Clear is called through the new CSTable vtable	g14	2026-12-14		
0x408430	0x3bc910	CUIVarManager::Reset: sampled; 4 SOCOM 1 call places agree	g14	2026-12-14		
0x408590	0x3bcaa0	UIVarMixin::DetachUIVar: 27 SOCOM 1 call places agree; same m_var test; the erase moved to 0x408ef0	g14	2026-12-14		
0x4085f0	0x3bcb80	UIVarMixin::AttachUIVar: 18 SOCOM 1 call places agree; same m_var test, DetachUIVar, store, attach	g14	2026-12-14		
0x408650	new	per-variable refresh split out of CollectGarbage: CreateString of the name into the new table, then _Refresh 0x4086a0; the tool's pair with CSTable::Clear is wrong (Clear is 0x367a20)	g14	2026-12-14		
0x4086a0	0x3bcdc0	_Refresh(_zrdr*, CSTable*): missed pair; the same recursive walk (calls itself, tests the node type byte, re-creates strings with CreateString); reached from CollectGarbage through the new per-variable helper 0x408650	g14	2026-12-14		
0x4088f0	0x3bcfb0	CUIVariable::Format: 2 SOCOM 1 call places agree; 7 of 7 paired calls common	g14	2026-12-14		
0x408aa0	0x3bd170	CUIVariable::operator=(const char*): 35 SOCOM 1 call places agree	g14	2026-12-14		
0x408bd0	0x3bd260	CUIVariable::UpdateDependents: sampled; 26 SOCOM 1 call places agree	g14	2026-12-14		
0x408c60	0x3bd2d0	CUIVariable::Set(_zrdr*): 24 SOCOM 1 call places agree	g14	2026-12-14		
0x408e60	0x3bd400	CUIVariable::DetachAll: missed pair; same loop (DetachUIVar on each mixin, restart when one detaches, then size 0); the mixin vector moved from +0x10 to +0x1c; SOCOM 2 Destroy calls it, SOCOM 1 Destroy inlines it	g14	2026-12-14		
0x408ef0	new	detach of one mixin put out of line (find, then erase); caller DetachUIVar	g14	2026-12-14		
0x409110	new	iterator helper of the mixin vector (newer library), used by 0x408ef0 and 0x4091f0	g14	2026-12-14		
0x409120	new	stub to the vector erase, used by 0x408ef0	g14	2026-12-14		
0x409130	new	iterator helper of the mixin vector (newer library), used by 0x408ef0 and 0x4091f0	g14	2026-12-14		
0x409140	new	iterator helper of the mixin vector (newer library), used by 0x408ef0 and 0x4091f0	g14	2026-12-14		
0x409160	new	iterator helper of the mixin vector (newer library), used by 0x408ef0 and 0x4091f0	g14	2026-12-14		
0x409170	new	iterator helper of the mixin vector (newer library), used by 0x408ef0 and 0x4091f0	g14	2026-12-14		
0x409180	new	iterator compare of the mixin vector, used by 0x4091f0	g14	2026-12-14		
0x4091a0	new	iterator helper of the mixin vector (newer library), used by 0x408ef0 and 0x4091f0	g14	2026-12-14		
0x4091c0	new	iterator helper of the mixin vector (newer library), used by 0x408ef0 and 0x4091f0	g14	2026-12-14		
0x4091d0	new	iterator helper of the mixin vector (newer library), used by 0x408ef0 and 0x4091f0	g14	2026-12-14		
0x4091f0	new	attach of one mixin put out of line: finds it in the vector at +0x18 (find 0x4092b0) and inserts it when absent (IsAttached and push_back inlined)	g14	2026-12-14		
0x4092b0	0x3bcd90	find<UIVarMixin**>: missed pair; the same linear search with the newer library class iterator (returned through a0); called by 0x4091f0, where SOCOM 1 inlines IsAttached	g14	2026-12-14		
0x409300	0x3bd530	CUIVariable::Destroy: same body after the loop, fields shifted by 0xc; the loop is now the call to DetachAll 0x408e60	g14	2026-12-14		
0x409380	new	the revive tail of FindDormantVar put out of line (CreateString, Set)	g14	2026-12-14		
0x4093f0	0x3bd630	CUIVariable::CUIVariable: 6 SOCOM 1 call places agree	g14	2026-12-14		
0x409550	new	CUIVarSTable virtual (slot 5 of the new vtable 0x556490, overriding CSTable 0x367790): with a re-entry counter, runs CollectGarbage, then CreateString in the manager table	g14	2026-12-14		
0x409600	0x3bd740	CUIMapCtrlSpec::~CUIMapCtrlSpec: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x4097d0	0x3bd960	CUIVariableSpec(_zrdr*): sampled; 4 SOCOM 1 call places agree; 9 of 10 paired calls common	g14	2026-12-14		
0x409a30	0x3bdb20	CUIMapCtrlSpec::Copy: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x409ac0	new	vector<CDesignDlgObj> copy put out of line (calls init 0x40c2f0); caller Copy CUIMapCtrlSpec	g14	2026-12-14		
0x409b20	0x3bdcd0	CRadioStripSpec::~CRadioStripSpec: vtable slot (same slot of the same class, RTTI by name); sampled	g14	2026-12-14		
0x409d60	0x3bdf20	CRadioStripSpec::Copy: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x409dd0	new	vector_pod copy-constructor wrapper; caller Copy CRadioStripSpec	g14	2026-12-14		
0x409e00	0x3bdf90	CButtonSpec copy constructor: 3 SOCOM 1 call places agree; 10 of 12 paired calls common	g14	2026-12-14		
0x40a1f0	0x3be650	CHProgressBarSpec::Copy: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40a440	0x3be750	CSliderBarSpec::Copy: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40a4c0	0x3be7f0	CUIListBoxSpec::Copy: vtable slot (same slot of the same class, RTTI by name); sampled	g14	2026-12-14		
0x40a730	new	vector_pod copy-constructor wrapper; caller Copy CUIListBoxSpec	g14	2026-12-14		
0x40a780	new	vector_pod copy-constructor wrapper; caller Copy CUIListBoxSpec	g14	2026-12-14		
0x40a8b0	0x3becc0	CHandlerButtonSpec::~CHandlerButtonSpec: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40a9a0	0x3bee30	CHandlerButtonSpec::HasChildren: vtable slot (same slot of the same class, RTTI by name); sampled	g14	2026-12-14		
0x40aab0	0x3bef30	CScrollSpec copy constructor (SOCOM 1 sub_3bef30): its one call place, in Copy CScrollSpec, agrees	g14	2026-12-14		
0x40abc0	0x3bf0c0	CWrapSpec::CreateDisplayObj: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40ac80	0x3bf1b0	CWrapSpec::Copy: vtable slot (same slot of the same class, RTTI by name); sampled	g14	2026-12-14		
0x40ad50	new	CTextSpec copy constructor put out of line (guessed name): CSTable, strdup, _zrdr clone, two strings; callers Copy CWrapSpec, Copy CTtySpec, Copy CSecureTextSpec	g14	2026-12-14		
0x40af50	new	CSecureTextSpec::CreateDisplayObj (vtable 0x556660 slot 3): a CRenderableString with the base LoadSpec; the tool's pair with CTickerSpec::CreateDisplayObj (0.841) is a look-alike of a removed class	g14	2026-12-14		
0x40afe0	new	CSecureTextSpec::Copy (vtable 0x556660 slot 2): new, then 0x40ad50	g14	2026-12-14		
0x40b040	0x3bf350	CTtySpec::CreateDisplayObj: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40b170	0x3bf400	CTtySpec::Copy: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40b280	0x3bf5b0	CTextSpec::Copy: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40b320	0x3bf6b0	CImageSpec::Copy: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40b510	0x3bf780	CButtonSpec::Copy: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40b6c0	0x3bfb40	CDlgObjSpec copy constructor: 3 SOCOM 1 call places agree; it now also holds the CUIVariableSpec copy	g14	2026-12-14		
0x40b8f0	0x3bfcc0	CRadioStripSpec::HasChildren: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40b900	0x3bfcd0	CRadioStripSpec::NumChildren: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40b910	0x3bfce0	CRadioStripSpec::GetChild: vtable slot (same slot of the same class, RTTI by name); sampled above the line (0.800)	g14	2026-12-14		
0x40b940	0x3bff50	CCheckBoxSpec::~CCheckBoxSpec: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40bb00	0x3c0170	CHProgressBarSpec::~CHProgressBarSpec: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40bc30	0x3c0230	CSliderBarSpec::~CSliderBarSpec: vtable slot (same slot of the same class, RTTI by name); sampled	g14	2026-12-14		
0x40bd20	0x3c0390	CUIListBoxSpec::~CUIListBoxSpec: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40bfa0	0x3c0560	CHandlerButtonSpec::GetChild: vtable slot (same slot of the same class, RTTI by name); sampled	g14	2026-12-14		
0x40bfb0	0x3c0570	CScrollSpec::~CScrollSpec: vtable slot (same slot of the same class, RTTI by name); sampled	g14	2026-12-14		
0x40c060	new	~CSecureTextSpec (vtable 0x556660 slot 1, RTTI CSecureTextSpec)	g14	2026-12-14		
0x40c180	new	CSecureTextSpec::GetType ("SECURETEXT"; vtable 0x556660 slot 4)	g14	2026-12-14		
0x40c190	0x3c0660	CTtySpec::~CTtySpec: vtable slot (same slot of the same class, RTTI by name)	g14	2026-12-14		
0x40c2f0	0x3c0760	init<const CDesignDlgObj*>: sampled; 6 of 6 paired calls common; its caller is now the vector copy 0x409ac0	g14	2026-12-14		
0x40d870	0x3c54a0	CSoftKeyboard::GetCurKey: missed pair; the same guarded static default key and grid bounds checks, now with the FindKeyProps map find inlined (it returns the props); keys are 4 bytes (were 2)	g14	2026-12-14		
0x40d950	0x3c2460	CSoftKeyboard::ShutdownBegin: missed pair; same sequence (props of two keys, SetButtonState, ShowNonScalingElements, RunEventAnim) with event 16 where SOCOM 1 has 15; the other keyboard events shift the same way (28 to 29) and SOCOM 2 has a fourth ON_SKB_ name, ON_SKB_APPLY2	g14	2026-12-14		
0x40dae0	new	one-line accessor (returns the word at +4); callers ShowSkb 0x40da00 and 0x40e420	g14	2026-12-14		
0x40daf0	new	one-line accessor (returns the word at +0); callers ShowSkb 0x40da00 and 0x40e420	g14	2026-12-14		
0x40db00	new	one-line accessor (copies two words); callers ShowSkb 0x40da00 and 0x40e420	g14	2026-12-14		
0x40db20	new	one-line accessor (returns a0+0x54); callers ShowSkb 0x40da00 and 0x40e420	g14	2026-12-14		
0x40db30	0x3c2930	CSoftKeyboard::ShowNonScalingElements: missed pair; same CValve::GetByName then a walk of the key map (red-black increment); called by ShowSkb 0x40da00 and TickSkb 0x40f790, as SOCOM 1 by ShowSkb and TickScaling	g14	2026-12-14		
0x40dd20	new	adds a key and its props to the key map (find, new, insert_one 0x4107c0); split out of the key reader 0x40fb00	g14	2026-12-14		
0x40de50	new	key at a grid position, then FindKeyProps and 0x418e40; callers ShowSkb 0x40da00 and 0x40e420	g14	2026-12-14		
0x40de90	new	places the key nodes (key-map find, SetPosition); caller PrepForDisplay 0x40e060	g14	2026-12-14		
0x40e060	0x3c2bf0	CSoftKeyboard::PrepForDisplay: missed pair; called by PrepSkbsForDisplay 0x40fcf0 as in SOCOM 1; same SkbRecipState0/1 textures, FetchMissionFontsRdr and C2DFont::Load; the shared highlight (SkbHighlight.tif) moved to 0x417250	g14	2026-12-14		
0x40e3e0	new	runs keyboard event 29 (SOCOM 1 28) after 0x40d950; caller 0x40eb80	g14	2026-12-14		
0x40e420	new	input step (strcasecmp, ShowSkb accessors, 0x40de50); caller 0x40f2b0	g14	2026-12-14		
0x40e580	new	CValve::Create wrapper; callers 0x40eb80, 0x40f2b0	g14	2026-12-14		
0x40e5a0	new	runs keyboard event 29 after 0x40d950; callers 0x40e5e0, 0x40f2b0	g14	2026-12-14		
0x40e5e0	new	input step calling the new zui_skb_srv code (0x41b150, 0x41b020, 0x41ae40) and 0x40d950	g14	2026-12-14		
0x40e690	new	highlight move: props of two keys, SetButtonState, GetKeyAtGridPos, FindKeyProps; caller 0x40e980	g14	2026-12-14		
0x40e980	new	grid move wrapper (calls 0x40e690; Incr 0x40e9f0 is passed by address); caller 0x40f0d0	g14	2026-12-14		
0x40ea00	0x3c38b0	CSoftKeyboard::InvalidateDisplay: both callers agree (InvalidateSkbsDisplay 0x40fd80, CreateSoftKeyboard 0x40ff80)	g14	2026-12-14		
0x40eb80	new	button handling of the old HandleInput, now over the zui_skb_srv code (0x41a850, 0x41ab00, 0x41ace0); caller 0x40eee0	g14	2026-12-14		
0x40eee0	new	button part of the old HandleInput (SetButtonState, RunEventAnim event 29, ends with GetKeyReadThisFrame); caller SkbHandleInput 0x40fa80	g14	2026-12-14		
0x40f0d0	new	jump stub to 0x40e980	g14	2026-12-14		
0x40f0e0	0x3c53f0	CSoftKeyboard::GetKeyAtGridPos: same bounds checks and grid lookup; its SOCOM 2 callers call FindKeyProps 0x40f190 right after it, as SOCOM 1 ShutdownBegin and HandleInput do	g14	2026-12-14		
0x40f1e0	new	array element destructor (~vector<CSkbKey>, delete) for the keyboard constructor 0x4105b0	g14	2026-12-14		
0x40f250	new	array element destructor (~basic_string, delete) for the keyboard constructor 0x4105b0	g14	2026-12-14		
0x40f2b0	new	navigation step over the new zui_skb_srv code; caller 0x40fe20	g14	2026-12-14		
0x40f540	0x3c6070	ZuiInit: missed pair; CMission::Init calls it at the ZuiInit place; same UiParams.rdr, data/common and SoftKeyboards strings; zrdr_read, findtag, CreateSoftKeyboard per keyboard, zrdr_free; CommonSoftKeyboardProps moved to 0x418930	g14	2026-12-14		
0x40f620	0x3c65c0	UiGetTextFromUser: its caller OnGetTextFromUser agrees; same KEYBOARD and skb_done strings; it calls ShowSkb 0x40da00, CValve::Create and MakeCallbacks as SOCOM 1	g14	2026-12-14		
0x40f790	0x3c67a0	TickSkb: missed pair; CGameMenu::Tick calls it at the TickSkb place (its last call); same test of the active-keyboard global; Tick 0x3c1ca0 is inlined (it calls TickScaling 0x416760 and ShowNonScalingElements 0x40db30)	g14	2026-12-14		
0x40f8f0	0x3c67d0	StrToSkbKey: missed pair; called by the keyboard reader (0x40ff80, 0x40fb00) as by CreateSoftKeyboard in SOCOM 1; strlen and two strcasecmp kept, the same punctuation table; new: "Switch", numbers (strncasecmp, atoi) and jamo names (0x4126a0)	g14	2026-12-14		
0x40fa80	0x3c6910	SkbHandleInput: its caller HandlePad agrees; same active-keyboard test	g14	2026-12-14		
0x40fb00	new	key reader split out of CreateSoftKeyboard (KeyProps, Key, Size, Pos, ButtonSpec, StrToSkbKey)	g14	2026-12-14		
0x40fcf0	0x3c6b10	PrepSkbsForDisplay: its caller LoadFromDesign agrees; it calls PrepForDisplay 0x40e060	g14	2026-12-14		
0x40fd80	0x3c6cc0	InvalidateSkbsDisplay: sampled; its caller CGameMenu::Clear agrees; first call InvalidateDisplay, as in SOCOM 1	g14	2026-12-14		
0x40fe00	new	stub: active keyboard, then 0x40f0d0; caller 0x40fe20	g14	2026-12-14		
0x40fe20	new	navigation part of the old HandleInput; callers TickSkb 0x40f790 and SkbHandleInput 0x40fa80	g14	2026-12-14		
0x40ff80	0x3c6d40	CreateSoftKeyboard: missed pair; only caller ZuiInit 0x40f540, as in SOCOM 1; new, keyboard constructor 0x4105b0, InvalidateDisplay, vector_pod insert, resize calls as in SOCOM 1; the key reader 0x40fb00 and the property reader 0x417d10 split off; 804 bytes (were 5148)	g14	2026-12-14		
0x410370	new	construct_array wrapper (elements built by 0x4103b0); caller CreateSoftKeyboard 0x40ff80	g14	2026-12-14		
0x4103b0	new	array element constructor (calls the font-map constructor 0x35c630, zeroes the rest); used by 0x410370	g14	2026-12-14		
0x410440	new	bitmap element constructor (C2DBitmap constructor, SetColor); callers 0x40ff80, 0x41a300	g14	2026-12-14		
0x410510	new	construct_array wrapper; caller CreateSoftKeyboard 0x40ff80	g14	2026-12-14		
0x410550	new	one-byte zeroing constructor (the shape of CInit<bool,0>()), called twice by CreateSoftKeyboard 0x40ff80	g14	2026-12-14		
0x410560	new	key-map constructor wrapper (calls the tree constructor 0x4108c0); caller CreateSoftKeyboard 0x40ff80	g14	2026-12-14		
0x410590	new	three-word zeroing constructor; caller CreateSoftKeyboard 0x40ff80	g14	2026-12-14		
0x4105b0	new	keyboard object constructor (two construct_array calls, vector_deleter constructor 0x4106f0); caller CreateSoftKeyboard 0x40ff80	g14	2026-12-14		
0x4106b0	new	zeroing initialiser (floats 1.0, count 128); caller 0x4105b0	g14	2026-12-14		
0x4106f0	0x3c8380	vector_deleter<vector<CSkbKey>> constructor: equal bytes; called by the keyboard constructor 0x4105b0, split out of CreateSoftKeyboard, its SOCOM 1 caller	g14	2026-12-14		
0x410710	0x3c83a0	find<CSkbKey> of the key map: sampled; called by GetCurKey 0x40d870, FindKeyProps 0x40f190 and the key reader, as in SOCOM 1	g14	2026-12-14		
0x4107c0	0x3c84d0	insert_one of the key map: calls insert_node_at 0x410a90 (pair 0x3c8790); its caller 0x40dd20 is the key-map insert split out of CreateSoftKeyboard	g14	2026-12-14		
0x4108c0	0x3c85d0	key-map tree constructor: equal bytes; reached from CreateSoftKeyboard through 0x410560	g14	2026-12-14		
0x4108e0	0x3c8720	resize of vector_imp<CSkbKey>: missed pair; calls insert then erase (0x410d30, 0x410bd0) as SOCOM 1; caller CreateSoftKeyboard 0x40ff80	g14	2026-12-14		
0x410970	0x3c85f0	resize of vector_imp<vector<CSkbKey>>: same callees (insert 0x411310, erase 0x411180, ~vector_deleter 0x4119c0); caller CreateSoftKeyboard	g14	2026-12-14		
0x410a20	0x3c86b0	~vector<CSkbKey>: sampled; frees the buffer and deletes as SOCOM 1; callers 0x40f1e0 and 0x419b50	g14	2026-12-14		
0x410bd0	0x3c9130	erase of vector_imp<CSkbKey>: missed pair; called by resize 0x4108e0 after insert, as in SOCOM 1	g14	2026-12-14		
0x410d30	0x3c9200	insert of vector_imp<CSkbKey>: missed pair; called by resize 0x4108e0; allocation failure message, new, clear 0x411a30, delete as SOCOM 1	g14	2026-12-14		
0x411180	0x3c88d0	erase of vector_imp<vector<CSkbKey>>: its caller resize 0x410970 agrees; calls do_assign	g14	2026-12-14		
0x411310	0x3c8a70	insert of vector_imp<vector<CSkbKey>>: its caller resize 0x410970 agrees; init and do_assign calls common	g14	2026-12-14		
0x411910	new	buffer release of ~vector<CSkbKey> put out of line; caller 0x410a20	g14	2026-12-14		
0x411a30	0x3c96c0	__vector_deleter<CSkbKey>::clear: missed pair; now one store (size 0); called by insert 0x410d30 and ~__vector_deleter 0x4119c0, as SOCOM 1 by 0x3c9200 and 0x3c9650	g14	2026-12-14		
0x411b50	0x3c9830	do_assign<const CSkbKey*>: its callers erase 0x411180 and insert 0x411310 agree	g14	2026-12-14		
0x411e20	0x3c9ac0	~vector<CSoftKeyboard*>: registered by the static initialiser 0x54f4c0, as SOCOM 1 by __sinit_zui_skb.cpp	g14	2026-12-14		
0x411ea0	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x413160, 0x4134c0	g14	2026-12-14		
0x412190	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x413160	g14	2026-12-14		
0x412220	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x413160	g14	2026-12-14		
0x412230	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x413160, 0x4134c0	g14	2026-12-14		
0x412240	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x412230	g14	2026-12-14		
0x412260	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x412240, 0x4144b0, 0x4145a0	g14	2026-12-14		
0x4122f0	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x41a340	g14	2026-12-14		
0x412320	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x41a340	g14	2026-12-14		
0x412360	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x412f90	g14	2026-12-14		
0x4123a0	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x413160, 0x4134c0	g14	2026-12-14		
0x4124a0	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x413160	g14	2026-12-14		
0x4124c0	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x417d10	g14	2026-12-14		
0x4124f0	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x417d10	g14	2026-12-14		
0x412530	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x41a9f0	g14	2026-12-14		
0x4126a0	new	Korean input code (new unit after zui_skb.cpp): jamo name to code (strcasecmp over the jamo name table at 0x52fc30); caller StrToSkbKey 0x40f8f0	g14	2026-12-14		
0x412730	new	Korean input code (new unit after zui_skb.cpp): reads "KoreanInputRules" "Productions" "Name" "Sequences" "Seq" "Val" "Val2" "Complete; caller 0x418930	g14	2026-12-14		
0x412ba0	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x40f540, 0x40fb00, 0x40ff80	g14	2026-12-14		
0x412bd0	new	Korean input code (new unit after zui_skb.cpp) (helper or template); caller 0x41b380	g14	2026-12-14		
0x412d60	new	one-instruction setter of the Korean input code (callers 0x412bd0, 0x412e40, 0x412f90); equal bytes to CInit<int,0>::operator=, whose SOCOM 1 caller CreateSoftKeyboard has no such call in SOCOM 2; the exact pair is dropped	g14	2026-12-14		
0x416760	0x3c1ab0	CSoftKeyboard::TickScaling: missed pair; the same "skb_done" valve tail (CValve::GetByName, MakeCallbacks, SetFaderOpacity); called by TickSkb 0x40f790, as by Tick in SOCOM 1; now in the zui_skb_srv.cpp range	g14	2026-12-14		
0x54f4c0	0x486720	__sinit_zui_skb.cpp: missed pair; static-initialiser table slot after the pairs 0x54f3d0/0x486630 and 0x54f460/0x4866c0; registers ~vector<CSoftKeyboard*> 0x411e20 as SOCOM 1 registers 0x3c9ac0; the bitmap globals moved to 0x54f590	g14	2026-12-14		
removed	0x3bcd20	push_back<UIVarMixin*>: inlined; 0x4091f0 calls vector_pod insert directly	g14	2026-12-14		
removed	0x3bcd40	CUIVariable::IsAttached: inlined; 0x4091f0 does its test with find 0x4092b0 and the iterator compare 0x409180	g14	2026-12-14		
removed	0x3bd8b0	CUIVariableSpec copy constructor: inlined; its CSTable/strdup/_zrdr clone sequence is now inside the CDlgObjSpec copy constructor 0x40b6c0 and 0x40ad50	g14	2026-12-14		
removed	0x3bdc90	__vector_deleter<CDesignDlgObj>::data: inlined; Copy CUIMapCtrlSpec now calls the vector copy 0x409ac0	g14	2026-12-14		
removed	0x3bdca0	__vector_deleter<CDesignDlgObj> constructor: inlined; Copy CUIMapCtrlSpec now calls the vector copy 0x409ac0	g14	2026-12-14		
removed	0x3bdcc0	compressed_pair<allocator<CDesignDlgObj>>::first: inlined; Copy CUIMapCtrlSpec now calls the vector copy 0x409ac0	g14	2026-12-14		
removed	0x3be2f0	compressed_pair constructor: inlined into the CButtonSpec copy constructor	g14	2026-12-14		
removed	0x3be300	CCycleButtonSpec::CreateDisplayObj: the class is gone (no vtable, RTTI name or CYCLEBUTTON string in SOCOM 2)	g14	2026-12-14		
removed	0x3be3d0	CCycleButtonSpec::Copy: the class is gone (no vtable, RTTI name or CYCLEBUTTON string in SOCOM 2)	g14	2026-12-14		
removed	0x3be450	CTickerSpec::CreateDisplayObj: the class is gone (no vtable, RTTI name or TICKERTAPETEXT string in SOCOM 2)	g14	2026-12-14		
removed	0x3be4e0	CTickerSpec::Copy: the class is gone (no vtable, RTTI name or TICKERTAPETEXT string in SOCOM 2)	g14	2026-12-14		
removed	0x3bfd10	~CCycleButtonSpec: the class is gone (no vtable, RTTI name or CYCLEBUTTON string in SOCOM 2)	g14	2026-12-14		
removed	0x3bfe70	CCycleButtonSpec::GetType: the class is gone (no vtable, RTTI name or CYCLEBUTTON string in SOCOM 2)	g14	2026-12-14		
removed	0x3bfe80	~CTickerSpec: the class is gone (no vtable, RTTI name or TICKERTAPETEXT string in SOCOM 2)	g14	2026-12-14		
removed	0x3bff40	CTickerSpec::GetType: the class is gone (no vtable, RTTI name or TICKERTAPETEXT string in SOCOM 2)	g14	2026-12-14		
removed	0x3c1ca0	CSoftKeyboard::Tick: inlined into TickSkb 0x40f790	g14	2026-12-14		
removed	0x3c21f0	CSkbKey::operator<: inlined	g14	2026-12-14		
removed	0x3c2220	CSkbGrid::GetSkbKey: inlined; GetCurKey 0x40d870 and GetKeyAtGridPos 0x40f0e0 index the grid themselves	g14	2026-12-14		
removed	0x3c2340	SyncHighlightToGridPos: removed; its callers Tick, ShowSkb, OnAltKey and HandleInput are rewritten; highlight moves are now in 0x40e690	g14	2026-12-14		
removed	0x3c2440	key-map tree iterator constructor: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c2450	key-map tree tail: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c2650	key-map iterator operator->: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c2660	key-map iterator operator!=: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c2680	map<CSkbKey,CSkbKeyProps*>::end: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c2690	key-map tree const-iterator constructor: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c26a0	key-map tree end: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c26b0	map<CSkbKey,CSkbKeyProps*>::find: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c2a80	key-map tree front: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c2a90	CInit<int,0>::operator int: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c2aa0	compressed_pair<tree node allocator>::second: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c2ab0	SetInsertPt: removed; its callers DoIt, HandleUsbKbd and HandleInput are gone or rewritten	g14	2026-12-14		
removed	0x3c33a0	OnAltKey: removed; its caller DoIt is gone and no SOCOM 2 function stands at its place	g14	2026-12-14		
removed	0x3c3ab0	HandleUsbKbd: removed; the USB key tables ("!@#$%^&*()", "1234567890.") are now used by 0x23d740 in the zFTS range	g14	2026-12-14		
removed	0x3c45b0	HandleInput: removed, split; SkbHandleInput 0x40fa80 now calls 0x416910 (UiGetDirStickMoved, SOCOM 1 first call), 0x40fe20 (navigation) and 0x40eee0 (buttons, ending with GetKeyReadThisFrame)	g14	2026-12-14		
removed	0x3c55b0	__vector_deleter<CSkbKey>::data: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c55c0	__vector_deleter<vector<CSkbKey>>::data: inlined; SOCOM 2 keyboard code calls only find 0x410710, insert_one and increment of the key map	g14	2026-12-14		
removed	0x3c5620	AddCasedChar: removed; its callers DoIt and HandleUsbKbd are gone	g14	2026-12-14		
removed	0x3c58f0	CSkbKey::DoIt: removed; key actions now run through the new zui_skb_srv code	g14	2026-12-14		
removed	0x3c5fb0	CSkbGrid::MoveToNextPos: removed; the grid move is 0x40e690 through 0x40e980	g14	2026-12-14		
removed	0x3c6540	CInit<int,0> copy constructor: inlined or gone with the rewritten keyboard reader (CreateSoftKeyboard is now 0x40ff80 with 0x40fb00 and 0x417d10); no SOCOM 2 function at its call places	g14	2026-12-14		
removed	0x3c6550	UiSetSkbPurpose: removed with its only caller, the anim command OnSetSkbPurpose (zanim_menu), which SOCOM 2 lacks; the purpose is read from rdr ("Purpose", 0x417890)	g14	2026-12-14		
removed	0x3c6950	_zrdr::GetInt: inlined; hudReadHelpPopup 0x4ec7d0, its other caller, calls the new 0x4ead00 at its places	g14	2026-12-14		
removed	0x3c6990	_zrdr::Get: inlined; hudReadHelpPopup 0x4ec7d0 calls the new 0x4ead00 at its places	g14	2026-12-14		
removed	0x3c69e0	ReadIntPair: removed; the reader uses the new rdr helpers 0x4124c0, 0x4124f0	g14	2026-12-14		
removed	0x3c8160	CInit<int,0>::operator=: not called by SOCOM 2 keyboard code; the exact pair with 0x412d60 (Korean input code) is dropped	g14	2026-12-14		
removed	0x3c8170	GetRdrArrayInt: removed; the reader uses the new rdr helpers 0x4124c0, 0x4124f0 (zrdr_flat_findtag_startidx)	g14	2026-12-14		
removed	0x3c8210	CInit<int,0>(): not called by SOCOM 2 keyboard code; the exact pair with font code 0x359a70 is dropped	g14	2026-12-14		
removed	0x3c8220	__vector_imp<CSkbKey>::operator[]: inlined or gone with the rewritten keyboard reader (CreateSoftKeyboard is now 0x40ff80 with 0x40fb00 and 0x417d10); no SOCOM 2 function at its call places	g14	2026-12-14		
removed	0x3c8230	__vector_imp<vector<CSkbKey>>::operator[]: inlined or gone with the rewritten keyboard reader (CreateSoftKeyboard is now 0x40ff80 with 0x40fb00 and 0x417d10); no SOCOM 2 function at its call places	g14	2026-12-14		
removed	0x3c8250	__vector_deleter<vector<CSkbKey>>::data: inlined or gone with the rewritten keyboard reader (CreateSoftKeyboard is now 0x40ff80 with 0x40fb00 and 0x417d10); no SOCOM 2 function at its call places	g14	2026-12-14		
removed	0x3c8260	CIntPair::Get2nd: inlined or gone with the rewritten keyboard reader (CreateSoftKeyboard is now 0x40ff80 with 0x40fb00 and 0x417d10); no SOCOM 2 function at its call places	g14	2026-12-14		
removed	0x3c8270	CIntPair::Get1st: inlined or gone with the rewritten keyboard reader (CreateSoftKeyboard is now 0x40ff80 with 0x40fb00 and 0x417d10); no SOCOM 2 function at its call places	g14	2026-12-14		
removed	0x3c8280	CInit<unsigned char,0> copy constructor: inlined or gone with the rewritten keyboard reader (CreateSoftKeyboard is now 0x40ff80 with 0x40fb00 and 0x417d10); no SOCOM 2 function at its call places	g14	2026-12-14		
removed	0x3c8290	CInit<bool,0> copy constructor: inlined or gone with the rewritten keyboard reader (CreateSoftKeyboard is now 0x40ff80 with 0x40fb00 and 0x417d10); no SOCOM 2 function at its call places	g14	2026-12-14		
removed	0x3c82a0	pair<CSkbKey,CSkbKeyProps*> constructor: inlined or gone with the rewritten keyboard reader (CreateSoftKeyboard is now 0x40ff80 with 0x40fb00 and 0x417d10); no SOCOM 2 function at its call places	g14	2026-12-14		
removed	0x3c8710	compressed_pair<allocator<CSkbKey>,unsigned> constructor: inlined or gone with the rewritten keyboard reader (CreateSoftKeyboard is now 0x40ff80 with 0x40fb00 and 0x417d10); no SOCOM 2 function at its call places	g14	2026-12-14		
removed	0x3c8a20	operator= of vector_imp<CSkbKey>: inlined; the vector erase and insert call do_assign 0x411b50 directly	g14	2026-12-14		
removed	0x3c90e0	compressed_pair<allocator<vector<CSkbKey>>>::swap: inlined	g14	2026-12-14		
removed	0x3c9100	__vector_deleter<CSkbKey> constructor: inlined	g14	2026-12-14		
removed	0x3c9630	compressed_pair<allocator<CSkbKey>,unsigned>::swap: inlined	g14	2026-12-14		
removed	0x3c9ab0	compressed_pair<allocator<CSkbKey>,unsigned>::first: inlined	g14	2026-12-14		
```

## New and removed

- **Really new (149 of the list's 165 new rows, plus 4 outside: 0x359a70, 0x408650, 0x409550,
  0x40af50).**
  - Out-of-line library helpers: the mixin-vector iterators 0x409110..0x4091d0, `vector_pod` copy
    wrappers, constructor wrappers and array element constructors/destructors of the keyboard
    (0x410370..0x4106b0, 0x40f1e0, 0x40f250), 0x411910.
  - Split-out code: `CUIVariable` attach/detach (0x4091f0, 0x408ef0), the revive tail 0x409380,
    the per-variable refresh 0x408650, the key reader 0x40fb00 and key-map insert 0x40dd20, the
    input pieces 0x40e3e0..0x40f2b0, 0x40fe00, 0x40fe20.
  - New classes: `CSecureTextSpec` (0x40afe0, 0x40af50, 0x40c060, 0x40c180, with 0x40ad50),
    `CUIVarSTable` (0x409550).
  - The C2DFont Korean layout code 0x359fd0..0x35fb80 and the Korean input code 0x411ea0..0x412d60.
- **Really removed (57).**
  - The key-map and vector template members of the keyboard (inlined).
  - The rewritten keyboard's `Tick`, `HandleInput`, `HandleUsbKbd`, `OnAltKey`, `DoIt`,
    `AddCasedChar`, `SetInsertPt`, `SyncHighlightToGridPos`, `MoveToNextPos`, `GetSkbKey`,
    `ReadIntPair`, `GetRdrArrayInt`, `UiSetSkbPurpose` (its anim command is gone).
  - `CCycleButtonSpec` and `CTickerSpec` (8 functions), `IsAttached`, `push_back<UIVarMixin*>`,
    the `CUIVariableSpec` copy constructor (inlined).

## Still unsure

- **0x3c26e0 `ShowSkb` and 0x40da00 (left open).** 0x40da00 is `ShowSkb`:
  `UiGetTextFromUser` 0x40f620 calls it at `ShowSkb`'s place (after `strcasecmp`, before
  `CValve::Create`), and like `ShowSkb` it calls `ShowNonScalingElements` (0x40db30) and ends with
  `SetFaderOpacity`. The clib checker settled 0x40da00 as `new` (rightly: game code, not MSL), so
  the pair is not in this block, to keep 0x40da00 from appearing twice. The line to use if the
  earlier row is replaced:
  `0x40da00	0x3c26e0	CSoftKeyboard::ShowSkb: missed pair; UiGetTextFromUser 0x40f620 calls it at the ShowSkb place; it calls ShowNonScalingElements 0x40db30 and ends with SetFaderOpacity, as SOCOM 1`.
- **`CInit<int,0>` (0x359a70, 0x412d60).** Both equal SOCOM 1's `CInit<int,0>()` and
  `CInit<int,0>::operator=` byte for byte, but their callers are new font code (`C2DFont::Load`, also
  0x359990 with operator='s bytes) and new Korean input code, and no SOCOM 2 keyboard code calls
  them. They are settled as split. If `CInit` moved to a shared header (as `CBmpWithNode` left the
  anonymous namespace), they would be its instances in other units.
- **Split functions without one successor.** `HandleInput` 0x3c45b0 and `Tick` 0x3c1ca0 are settled
  removed; their work is in 0x416910 / 0x40fe20 / 0x40eee0 and in `TickSkb` 0x40f790.
- **Destructor pair 0x4119c0 / 0x3c9650** (above the line, kept). SOCOM 1 has one
  `~__vector_deleter<CSkbKey>`; SOCOM 2 has two bodies, 0x4119c0 (called by the outer resize) and
  0x411910 (called by `~vector<CSkbKey>`).
- **Guessed names**: attach/detach 0x4091f0 / 0x408ef0, `CTextSpec` copy constructor 0x40ad50,
  `CBmpWithNode` constructor 0x410440.

## Open questions: placements

- **0x359a70..0x35fb80** (the list's second zui_skb range, 77 new rows plus the exact 0x359a70): C2DFont
  code, called from `C2DFont::Load`. Its owner is SOCOM 1's `C2DFont::Load` file,
  ztwod_font.cpp, not zui_skb.cpp.
- **0x411ea0..0x415cbc**: a new Korean input unit after zui_skb.cpp. Own string pool (jamo names
  0x52fc30.., "KoreanInputRules" 0x52fdf0), static initialiser 0x54f500 registering 0x415be0 and
  0x415c60 at its end. No file-name string; name unknown. The list's zui_skb range runs to 0x412d60
  only because of the exact row there.
- **0x415cc0..0x41d280**: zui_skb_srv.cpp (name string 0x52fff0 used by 0x417890; a second
  "skb_done" at 0x52ff88; static initialiser 0x54f590 with the keyboard bitmaps). Caveat: 0x417d10,
  0x418520 and 0x418930 use the "Size" and "Pos" strings (0x52fbe0, 0x52fbe8) that 0x40fb00 uses, so
  the string pools do not separate the units cleanly.
- **0x40d750** (just before the owner range, not in the list) calls `SetButtonState` and looks like
  zui_skb.cpp's first function.
- **0x357f10** (`CLibList` push_back) belongs with its zTwoD callers; **0x409550** with zui_var.cpp;
  **0x367a20** with util_stable.cpp.

## Findings outside these lists

- **zUtil (util_stable.cpp).** `CSTable` has a vtable at 0x5554c0: 0x367a20 (`Clear`, settled
  here), 0x367b30 (frees twice; probably `Destroy`), `FindString`, 0x367690 and 0x367790. So:
  - 0x408650 is not `Clear` (the tool's `unsure` pair, 0.219); settled here as new;
  - 0x367690, a `CSTable` virtual, is doubtful as `CBeachBall::Uninit` 0x31cc90 (deviating 0.5);
  - 0x1fee40 as `CSTable::Destroy` 0x31d000 (`unsure` 0.145) looks wrong: its callers are zar code.
- **zTwoD.** 0x357f10 is a `CLibList` push_back called by the five `GetAssetLibs`. 0x359bc0,
  0x359fd0 and 0x35d140 sit at the places of SOCOM 1's `C2DFont::GetEntry` 0x316130 in
  `UpdatePos`, `AddCharacter` and `MakePacket` (g3 settled `GetEntry` removed and 0x359bc0 new);
  one of them may be its successor.
- **zFTS.** 0x23d740 (settled new by g9) uses SOCOM 1 `HandleUsbKbd`'s key tables
  ("!@#$%^&*()", "1234567890.").
- **HUD.** `hudReadHelpPopup` 0x4ec7d0 calls the new 0x4ead00 where SOCOM 1 calls `_zrdr::Get` and
  `_zrdr::GetInt`.
- **zUI list a.** `GetObjectSpec` 0x4048d0 reads "SECURETEXT"; `CSecureText` (RTTI 0x52dc80) is new;
  `CTickerTapeText` and `CCycleButton` have no RTTI names in SOCOM 2, so their rows should be
  removed rows.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 24 (4 in the list) | 21 | 3 (0x357f10, 0x359a70, 0x412d60: equal bytes, other callers) |
| deviating | 76 (56 `below-line` in the list, 15 sampled, 20 at 0.70 and above) | 75 | 1 (0x40af50) |
| unsure | 3 | 3 | 0 |
| new | 165 | 149 | 16 missed pairs (`_Refresh`, `DetachAll`, `find<UIVarMixin**>`, `GetCurKey`, `ShutdownBegin`, `ShowSkb`, `ShowNonScalingElements`, `PrepForDisplay`, `ZuiInit`, `TickSkb`, `StrToSkbKey`, `CreateSoftKeyboard`, and `resize`, `erase`, `insert`, `clear` of `vector<CSkbKey>`) |
| removed | 75 | 57 | 18 missed pairs (the 16 above, `TickScaling` 0x416760 and `__sinit_zui_skb.cpp` 0x54f4c0) |

- Sample: 15 sampled rows, all confirmed.
- Cross-check: all 103 committed pairs of the three files (24 exact, 76 deviating, 3 unsure) were
  compared by vtable slots, call places and calls through the map; 99 are right, 4 wrong (above).
- What the tool missed most:
  - a rewritten unit: SOCOM 1 functions whose bodies changed beyond recognition still sit at the
    same call places (`ZuiInit`, `CreateSoftKeyboard`, `TickSkb`, `ShowSkb`, `PrepForDisplay`);
  - helpers split out of a function, with their template callees renamed per type;
  - one-instruction functions with equal bytes in other units (the `exact` class).
