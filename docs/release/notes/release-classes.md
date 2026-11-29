# The release's classes, from its own RTTI strings (reference)

A reference list for reading the function-name proposals (`new-function-names.md`,
`new-function-names-2.md`; "row N" below is a row of those sheets). Made read-only from both
executables, the function map and the live release program by `socom-release-classes-c1` on
2026-11-28 with `tools/release/rttinames.py` (rules in `RULES.md`, "Stage 3: class names from the
release's RTTI strings"). Nothing is applied yet; a review follows. Offsets are hexadecimal from the
vtable's start (+0x8 is the first slot, the destructor). A name `FUN_...` is an unnamed function.

## Counts

- The reader, proved on the prototype: all 469 `__RTTI__` symbols found as records, none other;
  of the 248 `__vt__` symbols, 240 groups found at their symbol (235 exact, 5 short only by trailing
  pure virtuals no reader can tell from padding), 8 have no RTTI word and so no record
  (`PersistentGameClone`, `BriefingRoomClone`, `BriefingRoom`, `PersistentGame`, `TransientGame`,
  `RoomGame`, `CTurret`, `CSaveModule`); 21 secondary tables, all inside their group's symbol.
- The release: 463 records, 251 vtables (230 primary, 21 secondary).
- Labelled with their own class: 449 records, 226 primary vtables. Labelled with another class:
  none (after the correction of 2026-11-27). Secondary tables: no label of their own, as in the
  prototype.
- Unlabelled: 14 records, 4 vtables.
  - 9 records are per-unit copies of prototype classes the data map did not pair: `CAiState`
    0x46e630, `UIVarMixin` 0x4715c0, `C2DFade` 0x4715d0, `std::list<C2D *, std::allocator<C2D *>>`
    0x471608, `C2Dlist` 0x471628, `C2DBitmap` 0x471698, `CPlainBmp` 0x4716e8, `CGameState` 0x480178
    and 0x480458.
  - 2 records have a data-map row of class `new` (code uses them, no pair): `C2D` 0x471658,
    `CUIListBox` 0x471730.
  - 3 records and 3 vtables belong to classes new in the release.
  - 1 vtable is a wrong pair: 0x48bb80 holds `CStickInertiaTuner`; the map pairs it with
    `__vt__23CStickAccelerationTuner` and withholds it (the `InitSystemTuners` group).
- Plan `build/release/rttinames/plan-all.json`: 18 labels (14 `__RTTI__`, 4 `__vt__`), 18 plates,
  nothing withheld, no readable second label (none of these classes has one in the prototype
  program that the release lacks). Dry run: 18 labels, 18 plates, no stop.

## New classes (4)

### `@unnamed@hud_scorepopup_cpp@::CHudPopups`

- Record 0x47ef00; bases: `C2D`, `C2Dlist`, `std::list<C2D *, std::allocator<C2D *>>` (all at +0).
- vtable 0x48c510, 22 slots, the C2D layout:
  - +0x8 `FUN_004215c0`: row 9 `~CHudPopups` (agrees)
  - +0xc `FUN_004201f0`: row 7 `Draw` (agrees)
  - +0x10 to +0x5c: `C2D`'s own (`Draw`, `Enable`, `Off`, `On`, +0x20 `FUN_00173940` row 4
    `C2D::SetNode`, `SetTrans`, `Tick`, `Parse`, `Reset`, `HandlePad`, `CanHandleInput`,
    `SetCanHandleInput`, `SetActive`, `SetNormal`, `SetUseFrameBufferAlpha`, `GetAssetLibs`,
    `ParseZAnimCmd`, `TickZAnimCmd`, `GetZAnimCmdType`, `SetMapOffset`)
- Constructor: none of its own; `FUN_00421550` (row 252 `hudGetHudPopups`, a free function)
  stores the vtable into the static object at 0x58d83c (its vptr, +0xc of the object).
- Destructor: slot +0x8, `FUN_004215c0`.

### `CShutdownState`

- Record 0x480190; base `CGameState` at +0.
- vtable 0x48c5d0, 8 slots:
  - +0x8 `FUN_00140980`: row 16 `~CShutdownState` (agrees)
  - +0xc `CGameState::PreInit`
  - +0x10 `FUN_00432780`: row 237 `Init` (agrees)
  - +0x14 `FUN_00432770`: row 236 `Tick` (agrees)
  - +0x18 `CGameState::PreUnInit`
  - +0x1c `FUN_00432760`: row 235 `UnInit` (agrees)
  - +0x20 `CGameState::OnPush`, +0x24 `CGameState::OnPop`
- Constructor `FUN_00432810` (row 558 `CShutdownState::CShutdownState`, agrees: it stores the
  vtable at this+0). `COurGame::~COurGame` also stores it (destroying a member in place).

### `CRebootState`

- Record 0x480470; base `CGameState` at +0.
- vtable 0x48c600, 8 slots:
  - +0x8 `FUN_00140760`: row 15 `~CRebootState` (agrees)
  - +0xc `CGameState::PreInit`
  - +0x10 `FUN_0043d480`: row 240 `Init` (agrees)
  - +0x14 `FUN_0043d470`: row 239 `Tick` (agrees)
  - +0x18 `CGameState::PreUnInit`
  - +0x1c `FUN_0043d460`: row 238 `UnInit` (agrees)
  - +0x20 `CGameState::OnPush`, +0x24 `CGameState::OnPop`
- Constructor `FUN_0043d500` (row 597 `CRebootState::CRebootState`, agrees). `COurGame::~COurGame`
  also stores it.

### `CStickInertiaTuner`

- Record 0x479f68 (labelled on 2026-11-27); bases `SystemTuner`, `UIVarMixin` (both at +0).
- vtable 0x48bb80, 2 slots:
  - +0x8 `FUN_003c1050`: row 202 `~CStickInertiaTuner` (agrees)
  - +0xc `FUN_003c0b30`: row 201 `UpdateUIVar` (agrees)
- Constructor: inlined in `InitSystemTuners` (it takes the vtable's address; the object is
  allocated there). Destructor: slot +0x8.

## Classes in both whose vtable changed (107 tables)

Paired by class name and this-offset; the prototype's slots mapped through the function map;
trailing pure virtuals not compared (the release's cannot be read). "now" is a slot whose function
is not the prototype's counterpart; the offset moves where a slot was inserted before it.

- `C2D` family, 42 tables with only `+0x20 FUN_00173940` (row 4 `C2D::SetNode`) inserted:
  `@unnamed@hud_newhudmap_cpp@::COverlayLine`, `@unnamed@hud_scorepopup_cpp@::CScoreBmp`,
  `@unnamed@hud_scorepopup_cpp@::CScorePopup`, `BitmapReticule`, `C2D`, `C2DBitmap`,
  `C2DBitmapPoly`, `C2DButton`, `C2DLine`, `C2DMessageString`, `C2DMessage_Q`, `C2DOrderItem`,
  `C2DPoly`, `C2DString`, `C2DTriFan`, `C3StateButton`, `CCheckBox`, `CCycleButton`, `CFader`,
  `CFlashFX`, `CHProgressBar`, `CHandlerButton`, `CHudBrightText`, `CInGameWeaponSel`,
  `CLensFlareSaturate`, `CLetterBox`, `CPlainBmp`, `CPopUpDialog`, `CRadioStrip`, `CTeamMateNames`,
  `CTeamNames`, `CUIListBox`, `CWeaponSel`, `CZActionBitmap`, `CZDynamicRadioBitmap`,
  `CZHudMissionCams`, `CZNewHudMap`, `CZObjectiveList`, `CZPauseTest`, `CZStaticRadioBitmap`,
  `CycleItem`, `PoseBitmap`.
- `CAiState` family, 22 tables with only `+0xc FUN_0025f050` (row 87 `OnNotify`) and
  `+0x30 FUN_0025f0a0`, `+0x34 FUN_0025f0b0` (rows 88 `CanAccept`, 89 `CanCheckStuck`) inserted:
  `CAiSAnimate`, `CAiSAvoid`, `CAiSCQBAttack`, `CAiSEvent`, `CAiSFlee`, `CAiSFollow`, `CAiSGoto`,
  `CAiSHold`, `CAiSHostage`, `CAiSNoAmmo`, `CAiSPathRecover`, `CAiSPickup`, `CAiSPursue`,
  `CAiSReload`, `CAiSRescued`, `CAiSRush`, `CAiSShotAt`, `CAiSStunResponse`, `CAiSSuspended`,
  `CAiSTarget`, `CAiSUnknown`, `CAiState`.
- The others, slot by slot:
  - `@unnamed@zui_2d_cpp@::CListItemArrayTypeImpl` 13 -> 14: +0x18 `FUN_003b23e0` (row 199) inserted
  - `@unnamed@zui_2d_cpp@::CListItemImageTypeImpl` 13 -> 14: +0x18 `FUN_003b1490` (row 196) inserted
  - `@unnamed@zui_2d_cpp@::CListItemStringTypeImpl` 13 -> 14: +0x18 `FUN_003b16d0` (row 197) inserted
  - `@unnamed@zui_2d_cpp@::CListItemTimedTextTypeImpl` 13 -> 14: +0x18 `FUN_003b16d0` (row 197) inserted
  - `CListItemTypeImpl` 13 -> 14: +0x14 a pure virtual (0) inserted
  - `@unnamed@zui_skb_cpp@::CBmpWithNode` 21 -> 22: +0x20 `FUN_003c3390` (row 200) inserted
  - `CUIMapCtrl` 21 -> 22: +0x20 `FUN_003b1760` (row 198) inserted; +0x24 `C2D::Tick` now +0x28
    `FUN_003a21f0` (row 187)
  - `C2DClock`, `C2DCounter`, `CRenderableString`, `CTickerTapeText` 29 -> 30: +0x20 row 4
    inserted; +0x74 `C2DString::GetSpacing` now +0x78 `FUN_003a1670` (row 184)
  - `CTeleType` 29 -> 30: +0x20 row 4 inserted; +0x74 `CTeleType::GetSpacing` now +0x78
    `FUN_003a1670` (row 184)
  - `CScrollText` 29 -> 30: +0x20 row 4 inserted; +0x4c/+0x50/+0x54 `CRenderableString::ParseZAnimCmd`,
    `TickZAnimCmd`, `GetZAnimCmdType` now +0x50 `FUN_003af170` (row 195), +0x54 `FUN_003aefe0`
    (row 194), +0x58 `FUN_003aee80` (row 192); +0x74 `CWrappedText::GetSpacing` now +0x78 row 184
  - `CWrappedText` 29 -> 30: as `CScrollText`, and +0x24 `CRenderableString::Tick` now +0x28
    `FUN_003aef80` (row 193)
  - `CSliderBar` 24 -> 25: +0x20 row 4 inserted; +0x24 `C2DButton::Tick` now +0x28 `FUN_003a8510`
    (row 188)
  - `CAiSAction` 10 -> 13: +0xc `FUN_002675c0` (row 102) inserted; +0x10/+0x14 `CAiState::GetStatus`,
    `CanPushAiState` now +0x14 `FUN_00267330` (row 101), +0x18 `FUN_002676f0` (row 108);
    +0x1c/+0x20/+0x24 `CAiState::CanAttack`, `CanScan`, `CanPursue` now +0x20 `FUN_002676c0`
    (row 105), +0x24 `FUN_002676e0` (row 107), +0x28 `FUN_002676d0` (row 106); +0x30 `FUN_00267650`
    (row 103), +0x34 `FUN_002676b0` (row 104) inserted
  - `CAiSBreach` 10 -> 13: the family's +0xc; +0x14 `CAiState::CanPushAiState` now +0x18
    `FUN_002ec8b0` (row 123); +0x30 `FUN_002ec870` (row 122), +0x34 row 89 inserted
  - `CAiSDeploy`, `CAiSRestrained`, `CAiSSurrender` 10 -> 13: the family's three, and
    +0x14 `CAiState::CanPushAiState` now +0x18 `FUN_00265e00` (row 100), `FUN_002fd030` (row 120),
    `FUN_002fdc90` (row 121)
  - `CAiSScript` 10 -> 13: +0xc `FUN_002ed130` (row 124) inserted; +0x14 `CanPushAiState` now +0x18
    `FUN_002ed1b0` (row 125); +0x30 row 88, +0x34 row 89 inserted
  - `CAiSGrenade` 10 -> 13: the family's three; +0x1c `CAiSGrenade::CanAttack` now +0x20
    `CAiState::CanAttack` (the override is gone)
  - `CEntity` 18 -> 21: +0x24 `FUN_001f38f0` (row 42), +0x34 `FUN_001efcf0` (row 44), +0x38
    `FUN_001efcd0` (row 43) inserted
  - `CZSealBody` 18 -> 21: +0x24 `FUN_0025a6d0` (row 85), +0x34 `FUN_0029dc10` (row 152), +0x38
    `FUN_0029db40` (row 151) inserted
  - `CZSealBody` secondary (this -272) 5 -> 7: +0x14 `FUN_0025ef90` (row 224) and +0x20
    `CZSealBody::BodySetState` inserted
  - `CBody` 3 -> 4: +0x14 `CBody::BodySetState` inserted
  - `CRemoteCtrl` 39: +0x5c/+0x60 `CSealCtrl::OnMissionStart`, `OnMissionEnd` now `FUN_002e01d0`
    (row 66), `FUN_002e01e0` (row 67)
  - `CSealCtrlAi` 40: +0x68 `CSealCtrlAi::Dump` now `CSealCtrl::Dump` (the override is gone)
  - `CLoadMenu` 4: +0xc `CLoadMenu::MyTick` now `CGameMenu::MyTick`; +0x14 `CLoadMenu::PrepControls`
    now `CGameMenu::PrepControls` (the overrides are gone)
  - `CSnd` 9 -> 10: +0x2c `FUN_0024bcf0` (row 41) inserted
  - `CSndGroup` 9 -> 10: +0x2c `FUN_00307350` (row 174) inserted
  - `zdb::CNodeEx`, `CNodeAction`, `CParticleEx`, `CSealEx` 7 -> 3: +0x10 to +0x20 (`OnMove`,
    `OnDelete`, `OnCopy`, `OnDoubleClick`, `OnSelect`) now +0x10 `FUN_001d0770` (row 26 `IsAlive`)
  - `CZAnimEx` 7 -> 3: the same five now +0x10 `FUN_001c9770` (row 25)
  - `zdb::CLight`, `zdb::CLightMap`, `zdb::CRenderMap` 15 -> 14: +0x40 `zdb::CLight::_Write` removed
  - `zdb::CMesh` 8 -> 7: +0x1c `zdb::CMesh::Write` removed
  - `zdb::CVisual`, `C2DVisual` 7 -> 6: +0x1c `zdb::CVisual::Write` removed
  - `zdb::CSubMesh` 7 -> 6: +0x1c `zdb::CSubMesh::Write` removed

## The proposal sheets against the vtables

- 56 rows name a function that sits in a release vtable slot. For every one the proposed class is
  a class whose own table holds the function, and a base (by the RTTI base lists) of every other
  table holding it: rows 4, 7, 9, 15, 16, 25, 26, 41-44, 66, 67, 85, 87-89, 100-108, 120-125,
  151, 152, 174, 184, 187, 188, 192-202, 224, 235-240.
- 3 rows name code that stores a new class's vtable: rows 558 and 597 (the constructors of
  `CShutdownState` and `CRebootState`, agree) and row 252 (`hudGetHudPopups`, a free function that
  builds the static `CHudPopups`; consistent).
- Contradictions between a row's class and the vtables: none.

## Corrections after the slot-by-slot rereading (2026-11-28)

`socom-release-layouts-l1` reread every paired vtable slot by slot with one reader for both
executables (`docs/release/changed-layouts.tsv`, `stage3-globaltypes.md`). This note's section on
changed vtables agrees with it, with three corrections:

- `CListItemTypeImpl`: the inserted pure virtual lies somewhere in the run of zero slots from +0x14
  to +0x2c; no single position can be proven. Read "+0x14" above as "one of +0x14 .. +0x2c".
- Trailing pure virtuals are now compared wherever the prototype has them; none changes a count.
- The `zdb::CNodeEx` family (`CNodeEx`, `CNodeAction`, `CParticleEx`, `CSealEx`, `CZAnimEx`): four
  slots were removed (`OnMove`, `OnDelete`, `OnCopy`, `OnDoubleClick`, `OnSelect` are removed
  functions in the map) and one new slot exists at +0x10; `CParticleEx` has at most 4 slots.
