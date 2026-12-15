# Stage 2: the game module zSeal, list a (2026-12-14)

List `gamez/zSeal`, list a, made with `python tools/release/compare.py --lane apache-proto --lists gamez/zSeal`
(sheet with `--sheet "gamez/zSeal" --list a`) at HEAD b8f7d5c3. The pairing is the lane's map
(`compare.py --lane apache-proto`, see `comparison-start.md`). Checked by `apache-proto-check-g21`,
who did not write the tool. The list covers `seal_kit.cpp` (CZKit), `seal_dyn.cpp`, `seal_aimoves.cpp`,
`seal_aifollow.cpp`, `seal_airesponse.cpp` and `ai_target.cpp`. Rows as the map has them in the list's
owner ranges:

| list | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| zSeal a | 17 | 171 | 14 | 71 | 39 | 281 uncertain, 15 sampled of 155 (14 of them also uncertain) |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g21/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- for each pair, every paired caller's two call lists were aligned through the map with the pair
  masked, to see whether SOCOM 1's call falls on the same call place;
- every vtable was found by its RTTI name on both sides; the `CAiS*` vtables were aligned slot by slot
  with the slot map below;
- the static initialisers' registrations and their `.bss` blocks were traced to the code that uses
  them;
- Ghidra (read only) gave the decompiled bodies of the rows whose call places were not enough.

## What changed between SOCOM 1 and SOCOM 2

- **CZKit grew.** Members were added before the screen offsets and the item tables:
  - kick +0x18/+0x1c -> +0x1c/+0x20; screen offset X/Y +0x50/+0x54 -> +0x54/+0x58;
  - firemodes +0x6f4 -> +0x6f8; selected item +0x814 -> +0x820; item count +0x81c -> +0x828;
    body +0x820 -> +0x82c; item-model vector +0x828/+0x82c -> +0x834/+0x838;
  - new: a float firing timer at +0x81c, items at +0xe0[i], ammo at +0x158[i], reloads at
    +0x1d0 + i*0x28 (ten ints), a reload index at +0x680;
  - the body's zoom-state byte moved +0x160 -> +0x1f0 and its values went up by one (binoculars 3 -> 4,
    NVG 2 -> 3, scope >= 4 -> >= 5).
  - The identical 8-byte getters `ScreenOffsetX`/`ScreenOffsetY` therefore pair one place off: the
    tool's exact pair 0x2f17a0 / 0x2b3af0 is wrong (0x2f17a0 is `ScreenOffsetX`, 0x2f1790 is
    `ScreenOffsetY`).
- **"Cur" wrappers.** Many current-item functions are now `j f(sel)` wrappers with `lw a1,0x820(a0)` in
  the delay slot: `GetCurItem`, `GetCurAmmoCount` 0x2fad50, `GetCurMaxAmmoCount` 0x2fb190,
  `GrenadeLauncherFull` 0x2f5850, `CurWeaponIsM203Mode` 0x2f5a70, `CurItemHasAmmo` 0x2f5b70 and the new
  0x2f5740, 0x2f44a0, 0x2fdc30. The tool left the wrappers new and the SOCOM 1 functions removed.
- **A firemode resolver.** SOCOM 1 tests `IsM203Weapon`/`IsGrenadeLauncherWeapon` and `fm > 3` inline
  in every ammo function. SOCOM 2 calls one resolver, 0x2fd8d0 (index and firemode to the item that
  holds the grenade ammo), from `ItemHasAmmo(int, FIREMODE)`, `GetItemByIndex`, `GetCurItemEnum` and the
  new 0x2fda90 (item) / 0x2fdbe0 (ammo). `GetWeapon(int, CZFTSWeapon**, CZAmmo**)` and `GetCurWeapon`
  are split into those two getters.
- **The grenade-launcher tests.** `IsGrenadeLauncherWeapon` is split: 0x3832c0 tests the ID set only
  (52, 61, 142, 143, 63), 0x383290 is `GetIDType == 145`, 0x383370 is both. The kit functions keep
  SOCOM 1's order, each now a pair (cur wrapper, indexed body):
  0x2f5740/0x2f5750 (ID set only, new), 0x2f5850/0x2f5860 (`GrenadeLauncherFull`,
  `WeaponIsGrenadeLauncherMode`), 0x2f5a70/0x2f5960 (`CurWeaponIsM203Mode`, new indexed body), then
  `ItemHasAmmo(int)` 0x2f5a80, `ItemHasAmmo(int, FIREMODE)` 0x2f5ae0, `CurItemHasAmmo` 0x2f5b70 and
  `ItemHasAmmo(EQUIP_ITEM)` 0x2f5b90.
- **CAiState has 18 slots (SOCOM 1: 13).** +8, +c, +10 stay; +14..+34 move to +18..+38; the
  destructor moves +38 -> +4c; +14 and +3c..+48 are new (bases 0x2989b0, 0x298a20, 0x298a30,
  0x298a40, 0x298a50). New overrides here: `CAiSEvent` +14 0x338b80, `CAiSReload` +14 0x33a8b0,
  `CAiSShotAt` +14 0x33b190, `CAiSHold` +40 0x33b920, `CAiSFollow` +3c 0x3314e0. `CAiSRestrained` has no
  SOCOM 2 vtable; its seven functions are removed.
- **Follow code moved into CAiSFollow.** SOCOM 1's `CSealCtrlAi::FollowTick` (8648 bytes) is split:
  the follow-state test and the fire-lane checks stay at its call place in `PreTick` (0x32ebb0); the
  rest, with `HandleFollowTickPointMode` and `HandleFollowTickMasterPath` inlined, is now
  `CAiSFollow::Tick` 0x32ed50 (4532 bytes, SOCOM 1 84). `HandleFollowTickStance` became a CAiSFollow
  helper (0x32ff50). The follow master keeps a follower count (+0x504 on the seal, +0x540 on the master).
- **The visibility code moved into ai_target's unit.** SOCOM 1's `seal_sensors.cpp` holds
  `ComputeVisibility` (both overloads), `GetConcealment`, `SampleCellCover` and the DiIntersect pool
  (its static initialiser mallocs it with "seal_sensors.cpp"). In SOCOM 2 the same code follows
  `CAiTarget`'s functions (0x33c660, 0x33cc40, 0x33cdd0), and the pool is built by the
  initialiser 0x54e070 with "ent_dipool.h" (6 x 0x48 `DiIntersect(0x20)`, destructor 0x33d8e0).
  `GetConcealment` is inlined twice into 0x33c660; turrets use it too (0x33cae0).

## The 0.70 line

The deviating pairs of the list, every one checked (call places, calls, vtable slots,
registrations, bodies where those failed):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 47 | 47 | 0 |
| 0.30 to 0.50 | 53 | 52 | 1 (0x2f5ae0 at 0.339, `ItemHasAmmo(int, FIREMODE)` paired with `ItemHasAmmo(int)`) |
| 0.50 to 0.70 | 47 | 47 | 0 |
| 0.70 and above, sampled | 1 | 1 | 0 |
| 0.70 and above, all in the owner ranges (cross-check) | 39 (22 deviating, 17 exact) | 38 | 1 (exact 0x2f17a0, one place off) |

146 of the 147 deviating pairs below the line are right; similarity measured the compiler change and
the CZKit layout shift, not identity. The lowest right pairs are `GetCurItem` 0x2fac40 at 0.000
(16 call places agree), `SetWeaponInfoChanged` 0x2f2020 at 0.000 and `CAiSFollow::Tick` 0x32ed50 at
0.014 (vtable slot). The one wrong deviating pair is in the grenade-launcher family, where SOCOM 2
added new functions between the old ones.

The 13 `unsure` pairs (not in the table): 7 right, 6 wrong.

## Checked rows

Every uncertain row of the list has its verdict and reason in [Settled pairs](#settled-pairs).
Confirmed pairs give:

- the call places that agree ("k of m SOCOM 1 call places agree": SOCOM 1's call sits at the same
  place among the paired calls of the paired SOCOM 2 caller);
- the paired calls both sides share;
- or the vtable slot (with the slot shift), the registration, or the body.

"Missed pair" marks a new or removed row that pairs with another row. A wrong pair is written as a
`new` line for its SOCOM 2 side plus the line of the real pair.

The sampled deviating rows (15), all confirmed: 0x2f17b0, 0x2f1f30, 0x2f2000, 0x2f2020, 0x2f3b30,
0x2f5f20, 0x2f6080, 0x2f6090, 0x2f60a0, 0x2f8420, 0x2fd7e0, 0x2fe7c0, 0x2ff1b0, 0x2ff260, 0x330710.

The block also settles rows outside the list that settle rows of this list:

- 0x2f17a0 (`ScreenOffsetX`, an exact row the tool paired one place off);
- 0x2f1620 (`SetItemModel`, in list c's range) and 0x2f0eb0 (`GetCurItemType`, outside the ranges);
- the SOCOM 1 sides 0x2c0570, 0x2bfe90 and 0x2c0e40 of the moved visibility code (`seal_sensors.cpp`
  rows in another list).

## Settled pairs

```
release	prototype	basis	checker	date
0x2d64f0	0x296140	CharacterDynamics::Load: 1 of 1 SOCOM 1 call places agree; 123 of 127 paired calls common	apache-proto-check-g21	2026-12-14
0x2d7930	0x297480	std::__vector_imp::insert: 5 of 5 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g21	2026-12-14
0x2d7eb0	0x2979d0	vector_imp<CCameraParams>::reserve: the call place in Load; the static initialiser reaches it through the new wrapper 0x2d8160; 6 of 6 paired calls common	apache-proto-check-g21	2026-12-14
0x2d80d0	0x297be0	vector_deleter<CCameraParams>::clear: called at clear's place by the vector_deleter destructor 0x2d8060; now only stores size 0 (jr ra; sw zero,4(a0))	apache-proto-check-g21	2026-12-14
0x2d80e0	0x297c30	CharacterDynamics::~CharacterDynamics: registered by __sinit_seal_dyn.cpp as SOCOM 1 registers 0x297c30; the vector_deleter destructor is inlined	apache-proto-check-g21	2026-12-14
0x2d8160	new	`j reserve` wrapper (an inline now out of line); called by __sinit_seal_dyn.cpp with a1 = 5 at reserve's place	apache-proto-check-g21	2026-12-14
0x2d8190	new	constructor of the parameter object at +0x198 (0.15, 600, 300, 0.6, 0.3); inline in SOCOM 1's static initialiser	apache-proto-check-g21	2026-12-14
0x2d81d0	new	constructor of the parameter object at +0x18c (22.0, 0.6, 0.1); inline in SOCOM 1's static initialiser	apache-proto-check-g21	2026-12-14
0x2f0eb0	0x2be890	CZKit::GetCurItemType: missed pair (the SOCOM 2 row lies outside the list); the current item's SEAL_ITEM type, now computed from the ID type (1 to 4); at all 7 SOCOM 1 call places (CheckDIShoot, UpdateAimDir, UpdateAimParams, GetNodePos, GetFirepointNode, GetFirepointPos, CHUD::Tick)	apache-proto-check-g21	2026-12-14
0x2f1620	0x2b3a00	CZKit::SetItemModel: missed pair (the SOCOM 2 row lies in list c's range); grows the item-model vector at +0x834/+0x838 by insert and stores at [i+1]; just before ClearItemModel on both sides; PickupItem 0x2d9c10 calls it between ClearItemModel and SetItemByIndex	apache-proto-check-g21	2026-12-14
0x2f16c0	0x2b3a20	CZKit::ClearItemModel: the item-model vector moved from +0x828/+0x82c to +0x834/+0x838; the call place in PickupItem	apache-proto-check-g21	2026-12-14
0x2f16f0	0x2b3a50	CZKit::GetItemModel: the item-model vector moved by +0xc; same shape	apache-proto-check-g21	2026-12-14
0x2f1720	0x2b3a80	CZKit::ClearSniperKick: clears +0x1c/+0x20 (SOCOM 1 +0x18/+0x1c); both call places in DecrZoomState agree	apache-proto-check-g21	2026-12-14
0x2f1730	0x2b3a90	CZKit::ResetScreenOffsetXY: zeroes +0x54/+0x58 (SOCOM 1 +0x50/+0x54); 1 of 1 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f1780	0x2b3ae0	CZKit::IncrScreenOffsetY: adds to +0x58 (SOCOM 1 +0x54); 1 of 1 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f1790	0x2b3af0	CZKit::ScreenOffsetY: returns +0x58 (SOCOM 1 +0x54); CSealCtrl::PreTick calls ScreenOffsetX then ScreenOffsetY on both sides (SOCOM 1 calls 74/75, SOCOM 2 83/84); the tool's exact pair 0x2f17a0/0x2b3af0 is one place off	apache-proto-check-g21	2026-12-14
0x2f17a0	0x2b3b00	CZKit::ScreenOffsetX: returns +0x54 (SOCOM 1 +0x50); the first of the two calls in CSealCtrl::PreTick on both sides; corrects the tool's exact pair with ScreenOffsetY (a member was added before the offsets, so the identical 8-byte getters pair one place off)	apache-proto-check-g21	2026-12-14
0x2f17b0	0x2b3b10	CZKit::IsUsingBinocs: sampled; zoom-state byte +0x1f0 (SOCOM 1 +0x160) with the value +1; 7 of 7 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f1840	0x2b3ba0	CZKit::InitializeSniperKick: 2 of 2 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g21	2026-12-14
0x2f1880	new	rifle-kick helper split out of CZKit::Fire (GetCurItem, GetStance, TargetMods, GetFireRifle_KickRandomDist/BaseDist, rand); SOCOM 1 does this inline in Fire	apache-proto-check-g21	2026-12-14
0x2f1940	0x2b3bd0	CZKit::SniperTick: 1 of 1 SOCOM 1 call places agree; 19 of 19 paired calls common	apache-proto-check-g21	2026-12-14
0x2f1e10	0x2b40e0	CZKit::IsUsingItem: 1 of 1 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g21	2026-12-14
0x2f1f30	0x2b4220	CZKit::IsUsingItem(EQUIP_ITEM): sampled; the only caller CTInView::Tick on both sides; calls IsUsingItem(int) on both sides	apache-proto-check-g21	2026-12-14
0x2f2000	0x2b42f0	CZKit::IsUsingScope: sampled; 8 of 10 SOCOM 1 call places agree (2 more in the same block)	apache-proto-check-g21	2026-12-14
0x2f2020	0x2b4310	CZKit::SetWeaponInfoChanged: sampled; the same stores without the TriggerPowerReset tail call; 1 of 1 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f2070	0x2b4370	CZKit::UpdateNumItems: the same place (after PendingPickupHandled, before RemoveItemAndAmmo); rewritten as an item-list compaction over +0xe0/+0x158/+0x1d0/+0x6f8 and the model vector; its calls moved from HandlePlaceMPBomb into RemoveItemAndAmmo and FillAmmoPickupInstance	apache-proto-check-g21	2026-12-14
0x2f2220	0x2b4410	CZKit::RemoveItemAndAmmo: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f2480	new	finds the first item with ID a1 that has ammo and calls RemoveItemAndAmmo; called by HandlePlaceMPBomb where SOCOM 1 calls GetItemIndex, EmptyAmmoCountTotal and UpdateNumItems	apache-proto-check-g21	2026-12-14
0x2f2570	0x2b4660	CZKit::RemoveAmmo: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f26b0	0x2b4790	CZKit::FillAmmoPickupInstance: 2 of 2 SOCOM 1 call places agree; 1 of 6 paired calls common	apache-proto-check-g21	2026-12-14
0x2f29d0	0x2b4a50	CZKit::AddAmmo: 4 of 4 SOCOM 1 call places agree; 3 of 11 paired calls common	apache-proto-check-g21	2026-12-14
0x2f2bb0	0x2b4d20	CZKit::CanAddAmmo: 1 of 2 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g21	2026-12-14
0x2f2d70	new	ammo-entry check split out of PickupAmmo(CPickup*) (CanAddAmmo, 0x382f50, IsLegalAmmo); SOCOM 1 does this inline	apache-proto-check-g21	2026-12-14
0x2f3230	0x2b4ec0	CZKit::PickupAmmo: 8 of 9 SOCOM 1 call places agree (1 more in the same block); 9 of 12 paired calls common	apache-proto-check-g21	2026-12-14
0x2f3b30	0x2b50f0	CZKit::PickupAmmo: sampled; 1 of 1 SOCOM 1 call places agree; 7 of 12 paired calls common	apache-proto-check-g21	2026-12-14
0x2f40b0	0x2b5470	CZKit::PickupMPBomb: 1 of 1 SOCOM 1 call places agree; 16 of 18 paired calls common	apache-proto-check-g21	2026-12-14
0x2f43a0	0x2b5700	CZKit::HandlePlaceMPBomb: 1 of 1 SOCOM 1 call places agree; 3 of 7 paired calls common	apache-proto-check-g21	2026-12-14
0x2f4440	new	8-byte accessor; only caller the new 0x4da320	apache-proto-check-g21	2026-12-14
0x2f4450	new	8-byte accessor; only caller the new 0x4da320	apache-proto-check-g21	2026-12-14
0x2f44a0	new	`j 0x2f44b0` with the current item; called by CHUD::SetupAmmoCount (reworked)	apache-proto-check-g21	2026-12-14
0x2f44b0	new	current-item ID-type query (GetCurItem, GetIDType); only caller 0x2f44a0	apache-proto-check-g21	2026-12-14
0x2f45b0	0x2b58d0	CZKit::SetItemByIndex: 2 of 8 SOCOM 1 call places agree (3 more in the same block); 4 of 5 paired calls common	apache-proto-check-g21	2026-12-14
0x2f4770	new	item setup with ammo capacity (SetItemByIndex, GetAmmoCapacity); only caller the new 0x28bb10	apache-proto-check-g21	2026-12-14
0x2f4840	0x2b5a50	CZKit::FillWeaponEnum: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f48d0	0x2b5ae0	CZKit::HandleRemotePlaceExplosive: 3 of 3 SOCOM 1 call places agree; 32 of 36 paired calls common	apache-proto-check-g21	2026-12-14
0x2f5190	0x2b6270	CZKit::SetCurAccuracy: 1 of 1 SOCOM 1 call places agree; 7 of 7 paired calls common	apache-proto-check-g21	2026-12-14
0x2f55b0	0x2b64a0	CZKit::CurMagHasAmmo: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f5740	new	`j 0x2f5750` with the current item (lw a1,0x820(a0)); only caller HandleFireWeapon	apache-proto-check-g21	2026-12-14
0x2f5750	new	item i in grenade-launcher mode by the ID-set-only test 0x3832c0 (IDs 52, 61, 142, 143, 63) and firemode >= 4; a new variant; the tool's pair with GrenadeLauncherFull is wrong (that is 0x2f5850)	apache-proto-check-g21	2026-12-14
0x2f5850	0x2b6670	CZKit::GrenadeLauncherFull (release-lane name): the current item's IsGrenadeLauncherWeapon && firemode >= 4, now `j 0x2f5860(sel)`; directly before WeaponIsGrenadeLauncherMode on both sides; SOCOM 2 Reload__CZSealBody no longer calls it	apache-proto-check-g21	2026-12-14
0x2f5860	0x2b6710	CZKit::WeaponIsGrenadeLauncherMode(int): wrap the index, the item, the full IsGrenadeLauncherWeapon 0x383370, firemode >= 4, as SOCOM 1 0x2b6710; CZKit::Tick calls it on both sides; the tool's pair with CurWeaponIsM203Mode is wrong (that is 0x2f5a70)	apache-proto-check-g21	2026-12-14
0x2f5960	new	indexed M203-mode test (GetItemByIndex, IsM203Weapon or GetIDType == 145, firemode >= 4); new; only caller its `cur` wrapper 0x2f5a70	apache-proto-check-g21	2026-12-14
0x2f5a70	0x2b6810	CZKit::CurWeaponIsM203Mode: `j 0x2f5960(sel)`; at every SOCOM 1 call place (CZSealBody::Reload, CanDoAction twice, UpdateAimDir)	apache-proto-check-g21	2026-12-14
0x2f5a80	0x2b68b0	CZKit::ItemHasAmmo(int): the same 10-slot reload loop over +0x1d0+i*0x28; SOCOM 1 call places in CanDeployItem, ChooseWeapon, AllowCommand and CanDeploy agree	apache-proto-check-g21	2026-12-14
0x2f5ae0	0x2b6910	CZKit::ItemHasAmmo(int, FIREMODE): the reload loop on the index from the firemode resolver 0x2fd8d0 (a2 passed through), where SOCOM 1 tests M203/GL and fm > 3 inline; its `cur` wrapper 0x2f5b70 passes fm[sel]; the order GL, M203, ItemHasAmmo(int), ItemHasAmmo(int,FIREMODE), CurItemHasAmmo matches SOCOM 1	apache-proto-check-g21	2026-12-14
0x2f5b70	0x2b6a70	CZKit::CurItemHasAmmo: `j ItemHasAmmo(sel, fm[sel])` (SOCOM 1 inlines that call); both SOCOM 1 call places in CSealCtrlAi::AttackTick agree	apache-proto-check-g21	2026-12-14
0x2f5b90	0x2b6b50	CZKit::ItemHasAmmo(EQUIP_ITEM): the item search by ID (byte +0x7c, SOCOM 1 enum +0x60) then the reload loop; 3 of 4 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f5ca0	0x2b6c00	CZKit::isSelectableItem: 4 of 4 SOCOM 1 call places agree; 2 of 3 paired calls common	apache-proto-check-g21	2026-12-14
0x2f5f20	0x2b6df0	CZKit::SetItemAmmo: sampled; 3 of 5 SOCOM 1 call places agree (1 more in the same block); 1 of 1 paired calls common	apache-proto-check-g21	2026-12-14
0x2f6080	0x2b6f50	CZKit::SetBody: sampled; 1 of 1 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f6090	0x2b6f60	CZKit::GetNumItems: sampled; 15 of 16 SOCOM 1 call places agree (1 more in the same block)	apache-proto-check-g21	2026-12-14
0x2f60a0	0x2b6f70	CZKit::GetSelectedItemNum: sampled; 2 of 2 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f60b0	new	current item's icon (+0xbc of the item at +0xe0[sel]); called by CHUD::SetupAmmoCount (reworked)	apache-proto-check-g21	2026-12-14
0x2f6170	0x2b6f80	CZKit::GetIcon: 5 of 5 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f6230	0x2b7100	CZKit::GetFiremodeGraphic: the same body (item at index, IsGrenadeLauncherAmmo, icon +0xbc), now without the index wrap	apache-proto-check-g21	2026-12-14
0x2f6350	0x2b72d0	CZKit::GetReticuleByIndex: 4 of 6 SOCOM 1 call places agree (1 more in the same block); 3 of 4 paired calls common	apache-proto-check-g21	2026-12-14
0x2f65b0	0x2b7500	CZKit::GetCurReticule: 1 of 1 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g21	2026-12-14
0x2f65c0	0x2b7510	CZKit::SetCurReticule: 5 of 5 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g21	2026-12-14
0x2f66a0	0x2b75c0	CZKit::UpdateCurItemReticule: 2 of 2 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g21	2026-12-14
0x2f67a0	0x2b76a0	CZKit::GetCurZoom: 2 of 4 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g21	2026-12-14
0x2f6800	0x2b7700	CZKit::IsZoomed: 2 of 3 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f6830	0x2b7730	CZKit::HandleFireWeapon: 1 of 2 SOCOM 1 call places agree (1 more in the same block); 20 of 33 paired calls common	apache-proto-check-g21	2026-12-14
0x2f74b0	0x2b7f40	CZKit::SolveLobAim: 1 of 1 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g21	2026-12-14
0x2f76c0	0x2b81a0	CZKit::TickLaserDesignator: 1 of 1 SOCOM 1 call places in the same block of the paired caller; 10 of 10 paired calls common	apache-proto-check-g21	2026-12-14
0x2f7a50	0x2b8540	CZKit::FetchLaseTarget: 1 of 1 SOCOM 1 call places in the same block of the paired caller; 3 of 3 paired calls common	apache-proto-check-g21	2026-12-14
0x2f7bf0	0x2b86d0	CZKit::HandlePlacingExlosive: 2 of 2 SOCOM 1 call places agree; 5 of 7 paired calls common	apache-proto-check-g21	2026-12-14
0x2f7ce0	0x2b88a0	CZKit::DetonateRemoteExplosives: 1 of 1 SOCOM 1 call places agree; 3 of 4 paired calls common	apache-proto-check-g21	2026-12-14
0x2f7e00	new	frees two buffers (operator delete twice); only caller CZProjectileList::Clear, at a place where SOCOM 1 runs vector_pod code inline	apache-proto-check-g21	2026-12-14
0x2f7e70	0x2b89a0	CZKit::FirstTickSetup: the call place in CZKit::PreTick agrees; grew (the rifle/pistol part moved to 0x2fc3f0); CycleFireMode and HasFireMode common	apache-proto-check-g21	2026-12-14
0x2f8370	new	shots per trigger pull from the current firemode (0, 1, 3 or 10000) after CurItemHasAmmo 0x2f5b70; inserted between FirstTickSetup and GetFireDelay; it sits at ItemHasAmmo(int, FIREMODE)'s call places in WillFireWeapon and Tick but is a new function (that pair is 0x2f5ae0)	apache-proto-check-g21	2026-12-14
0x2f8420	0x2b8b10	CZKit::GetFireDelay: sampled; 2 of 2 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2f8500	0x2b8c40	CZKit::WillFireWeapon: 3 of 4 SOCOM 1 call places agree (1 more in the same block); 15 of 18 paired calls common	apache-proto-check-g21	2026-12-14
0x2f8990	0x2b9140	CZKit::Tick: 1 of 1 SOCOM 1 call places agree; 15 of 25 paired calls common	apache-proto-check-g21	2026-12-14
0x2f8e20	0x2b9720	CZKit::PreTick: 1 of 1 SOCOM 1 call places agree; 3 of 4 paired calls common	apache-proto-check-g21	2026-12-14
0x2f8fc0	0x2b9820	CZKit::Apply_LensEffects: 5 of 15 SOCOM 1 call places agree (8 more in the same block); 2 of 2 paired calls common	apache-proto-check-g21	2026-12-14
0x2f9130	0x2b9cd0	CZKit::TickExplosives: 1 of 1 SOCOM 1 call places in the same block of the paired caller; 25 of 38 paired calls common	apache-proto-check-g21	2026-12-14
0x2f99a0	new	returns +0x81c > 0 (the new firing timer); only caller CZSealBody::IsReloading	apache-proto-check-g21	2026-12-14
0x2f99d0	0x2ba780	CZKit::GetPlacementPos: 1 of 1 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g21	2026-12-14
0x2f9c10	0x2ba9f0	CZKit::TickReticule: 1 of 1 SOCOM 1 call places in the same block of the paired caller; 6 of 7 paired calls common	apache-proto-check-g21	2026-12-14
0x2f9f90	0x2bad60	CZKit::Reload: 2 of 4 SOCOM 1 call places agree; 11 of 14 paired calls common	apache-proto-check-g21	2026-12-14
0x2fa4f0	new	grenade-launcher reload-index advance (0x2f5850, +0x680, CZSealBody::Reload); new call in CZKit::Tick	apache-proto-check-g21	2026-12-14
0x2fa780	new	sets the firing timer +0x81c (argument or from the current item through 0x38edc0/0x38eda0), calls 0x38c240 and sets bit 1 of byte +2; callers CSealCtrl::PreTick and Fire; not WeaponIsGrenadeLauncherMode (that is 0x2f5860)	apache-proto-check-g21	2026-12-14
0x2fa820	0x2bb1b0	CZKit::Recoil: 1 of 1 SOCOM 1 call places in the same block of the paired caller; 23 of 23 paired calls common	apache-proto-check-g21	2026-12-14
0x2fac00	0x2bb5e0	CZKit::GetItemByIndex: the item at the index from the resolver 0x2fd8d0 (SOCOM 1 wraps the index); 5 of 6 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2fac40	0x2bb680	CZKit::GetCurItem: now `j GetItemByIndex(sel)`; 16 of 25 SOCOM 1 call places agree (6 more in the same block)	apache-proto-check-g21	2026-12-14
0x2fac50	0x2bb6a0	CZKit::GetCurFireMode: 3 of 5 SOCOM 1 call places agree (1 more in the same block)	apache-proto-check-g21	2026-12-14
0x2fac70	0x2bb6c0	CZKit::SetCurFireMode: 5 of 6 SOCOM 1 call places agree; 2 of 6 paired calls common	apache-proto-check-g21	2026-12-14
0x2fad50	0x2bb820	CZKit::GetCurAmmoCount: `j GetAmmoCount(sel)`; the call place in CHUD::Tick; at GetCurAmmoCount's place in the definition order; also called by the reworked CHUD::SetupAmmoCount	apache-proto-check-g21	2026-12-14
0x2fad60	0x2bb940	CZKit::GetAmmoCount: 1 of 1 SOCOM 1 call places agree; 1 of 5 paired calls common	apache-proto-check-g21	2026-12-14
0x2fb0c0	new	total of item i's ten reload slots (+0x1d0+i*0x28); at EmptyAmmoCountTotal's position but sums instead of clearing; only caller the new 0x28b6a0	apache-proto-check-g21	2026-12-14
0x2fb190	0x2bbbb0	CZKit::GetCurMaxAmmoCount: `j GetMaxAmmoCount(sel)`; at its place in the definition order; called by CHUD::SetupAmmoCount, its only SOCOM 1 caller	apache-proto-check-g21	2026-12-14
0x2fb1a0	0x2bbce0	CZKit::GetMaxAmmoCount: 1 of 1 SOCOM 1 call places agree; 2 of 5 paired calls common	apache-proto-check-g21	2026-12-14
0x2fb380	new	grenade-launcher ammo search (0x383110, IsM203Weapon); callers FindNextGrenadeLauncherAmmo and the settled-new 0x2fba60	apache-proto-check-g21	2026-12-14
0x2fb920	0x2bbe60	CZKit::FindNextGrenadeLauncherAmmo: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2fba60	new	CZKit query on 0x2fda90 and 0x2fb380 (already settled new by apache-proto-check-g7)	apache-proto-check-g21	2026-12-14
0x2fbaa0	0x2bbff0	CZKit::CycleFireMode: 3 of 7 SOCOM 1 call places agree (4 more in the same block); 4 of 6 paired calls common	apache-proto-check-g21	2026-12-14
0x2fbcb0	new	stores a1 at +0x6f8 and +0x7e8; only caller CZSealBody::ReCreate	apache-proto-check-g21	2026-12-14
0x2fbcc0	new	returns +0x7e8; only caller CZSealBody::ReCreate	apache-proto-check-g21	2026-12-14
0x2fbcd0	0x2bc1d0	CZKit::GetNumMags: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2fbd10	0x2bc220	CZKit::GetCurNumMags: right after GetNumMags on both sides; the only caller CHUD::SetupAmmoCount on both sides	apache-proto-check-g21	2026-12-14
0x2fbe50	0x2bc330	CZKit::SetCurItemByIndex: 11 of 11 SOCOM 1 call places agree; 6 of 14 paired calls common	apache-proto-check-g21	2026-12-14
0x2fc310	0x2bc6b0	CZKit::CanChangeItem: 1 of 3 SOCOM 1 call places agree (2 more in the same block)	apache-proto-check-g21	2026-12-14
0x2fc3f0	new	item-state change: with a5 == 0 sets state bits in byte +1 per SEAL_ITEM type and calls UseItemModel 0x2fdc40; else ChangeToRifleMode/ChangeToPistolMode and SetPartAsGear; called at UseItemModel's places in SetCurItemByIndex and SetCurItemEnum and for FirstTickSetup's inline block	apache-proto-check-g21	2026-12-14
0x2fc680	0x2bc720	CZKit::Fire: 4 of 5 SOCOM 1 call places agree (1 more in the same block); 64 of 111 paired calls common	apache-proto-check-g21	2026-12-14
0x2fd7e0	0x2bdaa0	CZKit::FireCur: sampled; 1 of 1 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g21	2026-12-14
0x2fd800	new	index of the first item with ID a1 that has ammo; called by CHUD::SetupAmmoCount (reworked)	apache-proto-check-g21	2026-12-14
0x2fd8d0	new	item-index resolver for grenade-launcher firemodes (wrap, then the GL ammo item); replaces SOCOM 1's inline unwrap + IsGrenadeLauncherWeapon + fm > 3 tests	apache-proto-check-g21	2026-12-14
0x2fda90	new	item for index i through the resolver 0x2fd8d0 and IsGrenadeLauncherAmmo	apache-proto-check-g21	2026-12-14
0x2fdbe0	new	ammo for index i: +0x158[resolver(i)]; at GetWeapon's places (split, see GetWeapon)	apache-proto-check-g21	2026-12-14
0x2fdc30	new	`j 0x2fdbe0(sel)`; callers HandleFireWeapon and AI_FIREPARAMS::setup	apache-proto-check-g21	2026-12-14
0x2fdc40	0x2bdca0	CZKit::UseItemModel: the same body (item-model vector at +0x834/+0x838 [sel+1], CBody::FindPart on the body +0x160 with the name, vtable +0x34/+0x38 then +0x18, store at +0xc); its only caller 0x2fc3f0 sits at UseItemModel's places in SetCurItemByIndex and SetCurItemEnum	apache-proto-check-g21	2026-12-14
0x2fdd00	0x2bdd90	CZKit::ReParentToRifle: the call places in CZSealBody::ChangeWeapon and ChangeToRifleMode agree; now finds the primary, secondary and third item and reparents their models (parts +0x380, +0x384, +0x3d8)	apache-proto-check-g21	2026-12-14
0x2fe060	0x2bde50	CZKit::ReParentToPistol: the call places in CZSealBody::ChangeWeapon and ChangeToPistolMode agree; now finds three items by type and reparents their models	apache-proto-check-g21	2026-12-14
0x2fe3d0	0x2bdf40	CZKit::InitItemModel: 3 of 4 SOCOM 1 call places agree (1 more in the same block); 9 of 10 paired calls common	apache-proto-check-g21	2026-12-14
0x2fe560	0x2be0f0	CZKit::SetupBinocular: 1 of 1 SOCOM 1 call places in the same block of the paired caller	apache-proto-check-g21	2026-12-14
0x2fe5f0	new	item setup split out of AddAmmo and PostSetupItems (SetItem, GetUnitByTeam); SOCOM 1 does it inline with SetItemByIndex and CZWeaponList::GetWeapon	apache-proto-check-g21	2026-12-14
0x2fe7c0	0x2be1a0	CZKit::Setup2XAmmo: sampled; the only caller PostSetupItems on both sides, same place; GetIDType common	apache-proto-check-g21	2026-12-14
0x2fe9f0	0x2be330	CZKit::PostSetupItems: 1 of 1 SOCOM 1 call places agree; 5 of 15 paired calls common	apache-proto-check-g21	2026-12-14
0x2fee90	0x2be530	CZKit::UnInit: 1 of 1 paired calls common	apache-proto-check-g21	2026-12-14
0x2fefb0	0x2be600	CZKit::Init: 1 of 1 SOCOM 1 call places agree; 10 of 11 paired calls common	apache-proto-check-g21	2026-12-14
0x2ff1b0	0x2be8c0	CZKit::GetCurItemIDType: sampled; 1 of 1 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g21	2026-12-14
0x2ff1f0	0x2be900	CZKit::NVG_Enabled: 2 of 4 SOCOM 1 call places agree (2 more in the same block)	apache-proto-check-g21	2026-12-14
0x2ff260	0x2be960	CZKit::NVG_Enabled() const: sampled; the zoom-state byte at +0x1f0 (SOCOM 1 +0x160); 5 of 6 SOCOM 1 call places agree (2 more in the same block)	apache-proto-check-g21	2026-12-14
0x2ff280	0x2be980	CZKit::~CZKit: 1 of 1 SOCOM 1 call places in the same block of the paired caller; 1 of 2 paired calls common	apache-proto-check-g21	2026-12-14
0x2ff300	0x2be9f0	CZKit::CZKit: 1 of 1 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g21	2026-12-14
0x2ff680	0x2bef40	CZKit::HasSniperRifle: 2 of 2 SOCOM 1 call places in the same block of the paired caller; 1 of 2 paired calls common	apache-proto-check-g21	2026-12-14
0x2ff6f0	new	has an item with ID a1 that has ammo; callers OnActionButton, PerformProximityActions, CTeamNames::Tick and two new functions	apache-proto-check-g21	2026-12-14
0x2ff7a0	0x2befc0	CZKit::HasItem: 6 of 14 SOCOM 1 call places agree (3 more in the same block)	apache-proto-check-g21	2026-12-14
0x2ff800	0x2bf080	CZKit::GetAmmoIndex: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2ff920	0x2bf1d0	CZKit::GetItemIndex: 4 of 9 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2ff9e0	0x2bf230	CZKit::GetCurItemEnum: 3 of 6 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x2ffa30	0x2bf2c0	CZKit::SetCurItemEnum: 5 of 6 SOCOM 1 call places agree (1 more in the same block); 7 of 17 paired calls common	apache-proto-check-g21	2026-12-14
0x300150	0x2bf830	sealSaveFireModes: 1 of 1 SOCOM 1 call places agree; 1 of 2 paired calls common	apache-proto-check-g21	2026-12-14
0x32ea00	0x2f3410	CAiDodge::Destroy: 1 of 2 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g21	2026-12-14
0x32eaa0	0x2f3490	CAiDodge::CList::~CList: registered by __sinit_seal_aimoves.cpp for the CAiDodge list on both sides	apache-proto-check-g21	2026-12-14
0x32eb30	0x2f3530	CAiSFollow::~CAiSFollow: 1 of 2 paired calls common; slot +4c of the CAiSFollow vtable (SOCOM 1 +38; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x32ebb0	0x2f3590	CSealCtrlAi::FollowTick: the call place in CSealCtrlAi::PreTick agrees (between PathFollowTick and LadderClimbTick); tests the follow state and keeps the fire-lane checks (CheckFollowFireLane, PathFollowTick, AllStop); the rest of SOCOM 1's body moved into CAiSFollow::Tick 0x32ed50	apache-proto-check-g21	2026-12-14
0x32ed50	0x2f67a0	CAiSFollow::Tick: slot +10 of the CAiSFollow vtable on both sides; absorbs SOCOM 1's FollowTick body (4532 bytes against 84)	apache-proto-check-g21	2026-12-14
0x32ff10	new	AI map cell-type test (a bitmask on the low 5 bits); callers CAiSFollow::Tick and 0x331090	apache-proto-check-g21	2026-12-14
0x32ff50	0x2f5940	CSealCtrlAi::HandleFollowTickStance: the same stance choice (the master's GetStance mapped to a stance, the two flags, GetDuckStance 0x2a3360, rand, SetStanceDelayed 0x2a31c0), now taking the CAiSFollow state; at its place in the definition order; caller CAiSFollow::Tick, which holds FollowTick's body	apache-proto-check-g21	2026-12-14
0x330160	0x2f5ba0	CSealCtrlAi::HandleFollowTickHideCheck: right after the stance helper on both sides; caller FollowTick's body (CAiSFollow::Tick); Sub common	apache-proto-check-g21	2026-12-14
0x330310	0x2f5eb0	CZSealBody::GetStanceFromState: 3 of 4 SOCOM 1 call places agree (1 more in the same block)	apache-proto-check-g21	2026-12-14
0x330370	0x2f5f00	CZSealBody::UpdateFollowParams: SetSnakePathUpdate and three Normalize calls on both sides; caller FollowTick's body; same place	apache-proto-check-g21	2026-12-14
0x330620	0x2f61f0	CZSealBody::InvalidateFollowParams: 1 of 2 SOCOM 1 call places agree (1 more in the same block); 1 of 1 paired calls common	apache-proto-check-g21	2026-12-14
0x330710	0x2f6270	CSealCtrlAi::GetFollowMaster: sampled; the call place in CSealCtrlAi::PostTick agrees; the AllowCommandHOLDPOS/FOLLOW callers are gone	apache-proto-check-g21	2026-12-14
0x3308e0	new	returns +0xc0; only caller GetFollowMaster	apache-proto-check-g21	2026-12-14
0x3308f0	0x2f63a0	CSealCtrlAi::SetFollowMaster: stores the master at +0x504 unless it is the seal itself, now with a follower count at the master's +0x540; the call place in CZSealBody::AcquireRemoteAi agrees; CTState::Tick and OnCommand reach it through 0x330980	apache-proto-check-g21	2026-12-14
0x330980	new	CAiSFollow wrapper: SetFollowMaster 0x3308f0, then copies +0x504 to the state's +0x58; callers OnCommand and CTState::Tick	apache-proto-check-g21	2026-12-14
0x3309c0	new	sets the follow offset index and recomputes its length (0x3205e0, sqrt); callers OnCommand and 0x320410	apache-proto-check-g21	2026-12-14
0x330a20	0x2f6350	CSealCtrlAi::SetFollowOffset: 1 of 2 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x330a70	0x2f63c0	CSealCtrlAi::CheckFollowFireLane: InFireCone, GetWeaponState twice and tanf on both sides; caller FollowTick 0x32ebb0; right after SetFollowOffset on both sides	apache-proto-check-g21	2026-12-14
0x330d80	new	cell-centre helper (GetAiState, GetCellCenter, GetLocation); callers CheckFollowFireLane and 0x330f40	apache-proto-check-g21	2026-12-14
0x330f40	new	new call in CSealCtrlAi::CheckStuck (0x32a160, 0x330d80)	apache-proto-check-g21	2026-12-14
0x331000	new	new call in CSealCtrlAi::CheckStuck (0x32a160)	apache-proto-check-g21	2026-12-14
0x331090	0x2f6aa0	GetSnakeFollowLoc(CAiPath&, int, int, CAiMapLoc&, const CPnt3D&): the same shape (path point a2, step count a3 with sign flip, out location, direction) plus a flag; GetMapByIndex and PointInPath first on both sides; caller FollowTick's body (CAiSFollow::Tick)	apache-proto-check-g21	2026-12-14
0x3313d0	new	look-direction helper (SetLookDirW, GetMyLookDir, ChooseLookDir, ModifyLookFlags); callers FollowTick 0x32ebb0 and HideCheck	apache-proto-check-g21	2026-12-14
0x3314e0	new	CAiSFollow override of the new slot +3c	apache-proto-check-g21	2026-12-14
0x331520	new	new call at the start of CAiSFollow::Tick (GetAiState, SetFollowMaster 0x3308f0)	apache-proto-check-g21	2026-12-14
0x3316a0	0x2f6800	CAiSFollow::GetStatus: slot +18 of the CAiSFollow vtable (SOCOM 1 +14; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x331760	0x2f68b0	CAiSFollow::OnSignal: 6 of 7 paired calls common; slot +8 of the CAiSFollow vtable on both sides	apache-proto-check-g21	2026-12-14
0x3319c0	0x2f6fc0	InFireCone: 1 of 1 SOCOM 1 call places in the same block of the paired caller; 12 of 12 paired calls common	apache-proto-check-g21	2026-12-14
0x331c90	0x2f7290	PointInWedgeXZ: 3 of 3 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g21	2026-12-14
0x336370	0x2fa760	CAiSRush::Tick: 15 of 21 paired calls common; slot +10 of the CAiSRush vtable on both sides	apache-proto-check-g21	2026-12-14
0x336b90	0x2fb090	CAiSRush::SetTarget: 3 of 3 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x336bb0	0x2fb0b0	CAiSRush::OnSignal: 3 of 4 paired calls common; slot +8 of the CAiSRush vtable on both sides	apache-proto-check-g21	2026-12-14
0x336e40	0x2fb2e0	CAiSPathRecover::Tick: 15 of 19 paired calls common; slot +10 of the CAiSPathRecover vtable on both sides	apache-proto-check-g21	2026-12-14
0x337840	0x2fbc10	CAiSPathRecover::GetStatus: slot +18 of the CAiSPathRecover vtable (SOCOM 1 +14; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x3378e0	0x2fbc90	CAiSPathRecover::OnSignal: 1 of 3 paired calls common; slot +8 of the CAiSPathRecover vtable on both sides	apache-proto-check-g21	2026-12-14
0x3379b0	0x2fbd10	CAiSFlee::Tick: 11 of 14 paired calls common; slot +10 of the CAiSFlee vtable on both sides	apache-proto-check-g21	2026-12-14
0x337e20	0x2fc210	CAiSTarget::Tick: slot +10 of the CAiSTarget vtable on both sides (SOCOM 1 84 bytes, SOCOM 2 772)	apache-proto-check-g21	2026-12-14
0x3381b0	0x2fc2e0	CAiSEvent::Tick: 21 of 35 paired calls common; slot +10 of the CAiSEvent vtable on both sides	apache-proto-check-g21	2026-12-14
0x338a30	new	stance/animation helper split out of CAiSEvent::Tick (GetStance, 0x33b330, 0x2aedd0, 0x32a1e0); SOCOM 1 plays the animation inline there	apache-proto-check-g21	2026-12-14
0x338b80	new	CAiSEvent override of the new slot +14	apache-proto-check-g21	2026-12-14
0x338cd0	0x2fcc10	CAiSEvent::ComputeNextState: 3 of 3 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x338d80	0x2fcca0	CAiSEvent::GetStatus: 1 of 1 paired calls common; slot +18 of the CAiSEvent vtable (SOCOM 1 +14; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x338dd0	0x2fcce0	CAiSEvent::CanPursue: slot +2c of the CAiSEvent vtable (SOCOM 1 +28; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x338e00	0x2fcd10	CAiSEvent::OnSignal: 3 of 4 paired calls common; slot +8 of the CAiSEvent vtable on both sides	apache-proto-check-g21	2026-12-14
0x338fd0	0x2fd120	CAiSStunResponse::Tick: 4 of 5 paired calls common; slot +10 of the CAiSStunResponse vtable on both sides	apache-proto-check-g21	2026-12-14
0x339300	0x2fd3f0	CAiSStunResponse::OnSignal: 3 of 3 paired calls common; slot +8 of the CAiSStunResponse vtable on both sides	apache-proto-check-g21	2026-12-14
0x339410	0x2fd500	CAiSHold::Tick: 11 of 18 paired calls common; slot +10 of the CAiSHold vtable on both sides	apache-proto-check-g21	2026-12-14
0x339990	new	new call in CSealCtrlAi::ReleaseDatabaseHandles	apache-proto-check-g21	2026-12-14
0x3399f0	new	new call in CSealCtrlAi::AcquireDatabaseHandles (GetSoundByName)	apache-proto-check-g21	2026-12-14
0x339a50	0x2fd8b0	CAiSHold::OnSignal: 4 of 6 paired calls common; slot +8 of the CAiSHold vtable on both sides	apache-proto-check-g21	2026-12-14
0x339b40	new	state test on GetAiState; new calls in OnSeeCorpse and AttackTick	apache-proto-check-g21	2026-12-14
0x339bb0	0x2fd980	CAiSSurrender::Tick: 15 of 16 paired calls common; slot +10 of the CAiSSurrender vtable on both sides	apache-proto-check-g21	2026-12-14
0x339f60	0x2fdcd0	CAiSSurrender::OnSignal: 10 of 12 paired calls common; slot +8 of the CAiSSurrender vtable on both sides	apache-proto-check-g21	2026-12-14
0x33a1e0	0x2fdea0	CAiSNoAmmo::Tick: 10 of 12 paired calls common; slot +10 of the CAiSNoAmmo vtable on both sides	apache-proto-check-g21	2026-12-14
0x33a410	0x2fe490	CAiSNoAmmo::OnSignal: slot +8 of the CAiSNoAmmo vtable on both sides	apache-proto-check-g21	2026-12-14
0x33a460	0x2fe4e0	ai::find_closest_ammo: 1 of 1 SOCOM 1 call places agree; 10 of 10 paired calls common	apache-proto-check-g21	2026-12-14
0x33a630	0x2fe6a0	CAiSReload::Tick: slot +10 of the CAiSReload vtable on both sides; the CZKit::Reload call moved to the new slot +14 override 0x33a8b0	apache-proto-check-g21	2026-12-14
0x33a8b0	new	CAiSReload override of the new slot +14 (CZKit::Reload)	apache-proto-check-g21	2026-12-14
0x33aa40	0x2febc0	CAiSReload::OnSignal: slot +8 of the CAiSReload vtable on both sides	apache-proto-check-g21	2026-12-14
0x33aa50	0x2febd0	CAiSShotAt::Tick: 15 of 26 paired calls common; slot +10 of the CAiSShotAt vtable on both sides	apache-proto-check-g21	2026-12-14
0x33b190	new	CAiSShotAt override of the new slot +14	apache-proto-check-g21	2026-12-14
0x33b1f0	0x2ff560	CAiSShotAt::OnSignal: 4 of 5 paired calls common; slot +8 of the CAiSShotAt vtable on both sides	apache-proto-check-g21	2026-12-14
0x33b330	new	random stance/animation choice (rand); callers CAiSEvent::Tick, 0x338a30, CAiSShotAt::OnSignal	apache-proto-check-g21	2026-12-14
0x33b550	0x2ff730	CAiSRush::~CAiSRush: 1 of 2 paired calls common; slot +4c of the CAiSRush vtable (SOCOM 1 +38; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b650	0x2ff810	CAiSPathRecover::CanAttack: slot +24 of the CAiSPathRecover vtable (SOCOM 1 +20; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b660	0x2ff820	CAiSPathRecover::CanPursue: slot +2c of the CAiSPathRecover vtable (SOCOM 1 +28; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b670	0x2ff830	CAiSFlee::~CAiSFlee: 1 of 2 paired calls common; slot +4c of the CAiSFlee vtable (SOCOM 1 +38; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b6f0	0x2ff890	CAiSFlee::CanScan: slot +28 of the CAiSFlee vtable (SOCOM 1 +24; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b700	0x2ff8a0	CAiSFlee::CanPursue: slot +2c of the CAiSFlee vtable (SOCOM 1 +28; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b710	0x2ff8b0	CAiSTarget::~CAiSTarget: 1 of 2 paired calls common; slot +4c of the CAiSTarget vtable (SOCOM 1 +38; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b790	0x2ff910	CAiSEvent::~CAiSEvent: 1 of 2 paired calls common; slot +4c of the CAiSEvent vtable (SOCOM 1 +38; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b810	0x2ffa00	CAiSStunResponse::~CAiSStunResponse: 1 of 2 paired calls common; slot +4c of the CAiSStunResponse vtable (SOCOM 1 +38; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b890	0x2ffa60	CAiSStunResponse::CanAttack: slot +24 of the CAiSStunResponse vtable (SOCOM 1 +20; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b8a0	0x2ffa70	CAiSHold::~CAiSHold: 1 of 2 paired calls common; slot +4c of the CAiSHold vtable (SOCOM 1 +38; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b920	new	CAiSHold override of the new slot +40: returns !(+0x2c & 0x100)	apache-proto-check-g21	2026-12-14
0x33b940	0x2ffad0	CAiSSurrender::~CAiSSurrender: 1 of 2 paired calls common; slot +4c of the CAiSSurrender vtable (SOCOM 1 +38; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b9c0	0x2ffb30	CAiSSurrender::CanAttack: slot +24 of the CAiSSurrender vtable (SOCOM 1 +20; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b9d0	0x2ffb40	CAiSSurrender::GetScriptResponse: slot +30 of the CAiSSurrender vtable (SOCOM 1 +2c; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33b9e0	0x2ffb50	CAiSNoAmmo::~CAiSNoAmmo: 1 of 2 paired calls common; slot +4c of the CAiSNoAmmo vtable (SOCOM 1 +38; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33ba60	0x2ffbb0	CAiSNoAmmo::CanAttack: slot +24 of the CAiSNoAmmo vtable (SOCOM 1 +20; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33ba70	0x2ffbc0	CAiSReload::~CAiSReload: 1 of 2 paired calls common; slot +4c of the CAiSReload vtable (SOCOM 1 +38; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33baf0	0x2ffc20	CAiSReload::CanAttack: slot +24 of the CAiSReload vtable (SOCOM 1 +20; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33bb00	0x2ffc30	CAiSShotAt::~CAiSShotAt: 1 of 2 paired calls common; slot +4c of the CAiSShotAt vtable (SOCOM 1 +38; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33bb80	0x2ffc90	CAiSShotAt::CanPursue: slot +2c of the CAiSShotAt vtable (SOCOM 1 +28; the CAiState slots moved)	apache-proto-check-g21	2026-12-14
0x33bb90	0x2ffca0	ai::CheckLineOfFire: 1 of 2 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g21	2026-12-14
0x33bda0	0x2ffe90	CAiTarget::ModifyAimDir: 1 of 2 SOCOM 1 call places agree (1 more in the same block); 2 of 6 paired calls common	apache-proto-check-g21	2026-12-14
0x33bf90	0x2fff60	CAiTarget::OnSetVisible: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g21	2026-12-14
0x33c100	0x3000e0	CAiTarget::Tick: 1 of 2 SOCOM 1 call places in the same block of the paired caller	apache-proto-check-g21	2026-12-14
0x33c290	0x300360	CAiTarget::SetTarget: 1 of 4 SOCOM 1 call places agree (1 more in the same block)	apache-proto-check-g21	2026-12-14
0x33c340	0x3006c0	CAiTarget::UpdateTarget: 2 of 5 SOCOM 1 call places agree (1 more in the same block)	apache-proto-check-g21	2026-12-14
0x33c4b0	0x300940	CAiTarget::IsTargetValid: 43 of 73 SOCOM 1 call places agree (13 more in the same block)	apache-proto-check-g21	2026-12-14
0x33c5a0	0x300a30	CAiTarget::CAiTarget: 1 of 2 SOCOM 1 call places in the same block of the paired caller; 1 of 1 paired calls common	apache-proto-check-g21	2026-12-14
0x33c660	0x2c0570	CSealCtrl::ComputeVisibility(DiIntersect*, CTarget*): missed pair, moved into this unit (the SOCOM 1 row is in another list); the first call in CSealCtrl::SensorTick on both sides; the same call skeleton (GetNode, the node visibility 0x33cc40, GetRange, GetStance, the inlined GetConcealment: cell cover 0x33cdd0 and GetLightLevel twice, _saturate, then the line visibility 0x1d6690); also called by the turret helper 0x33cae0	apache-proto-check-g21	2026-12-14
0x33cae0	new	CTurret visibility wrapper (0x33c660, _saturate); only caller CTurret::AcquireTarget	apache-proto-check-g21	2026-12-14
0x33cc40	0x2bfe90	CSealCtrl::ComputeVisibility(DiIntersect*, CNode*): missed pair (the SOCOM 1 row is in another list); SortNearToFar, GetMaterial and _saturate, the first call of its parent on both sides; much smaller (396 bytes against 1752: the std::list of nodes is gone); CSealCtrlAi::SensorTick no longer calls it	apache-proto-check-g21	2026-12-14
0x33cdd0	0x2c0e40	SampleCellCover: missed pair (the SOCOM 1 row is in another list); GetMapByIndex and scanline GetCell; called by 0x33c660 right before GetLightLevel twice and _saturate, as GetConcealment calls it	apache-proto-check-g21	2026-12-14
0x33d150	new	visibility score from a sighting record (gp floats, team mask test); new first call in CSealCtrl::SensorTick	apache-proto-check-g21	2026-12-14
0x54ce90	0x4840b0	__sinit_seal_dyn.cpp: CSTable(0,1024) and its registration, the parameter stores, the CCameraParams vector built and reserved (5), ~CharacterDynamics registered, as in SOCOM 1	apache-proto-check-g21	2026-12-14
0x54dd20	0x485030	__sinit_seal_aimoves.cpp: CSTable and registration, the CAiDodge list built and registered with ~CList 0x32eaa0 (SOCOM 1 0x2f3490); the data block is used by CAiDodge::Destroy	apache-proto-check-g21	2026-12-14
0x54dda0	0x4850a0	__sinit_seal_aifollow.cpp: CSTable and registration; its data block is used by CAiSFollow::Tick; table slot after aimoves on both sides	apache-proto-check-g21	2026-12-14
0x54e020	0x485320	__sinit_seal_airesponse.cpp: CSTable and registration; its data block is used by CAiSPathRecover::Tick and 0x33b330; table slot after aiscan on both sides	apache-proto-check-g21	2026-12-14
0x54e070	0x485360	__sinit for ai_target.cpp (release-lane name __sinit_seal_unknown.cpp): table slot after airesponse on both sides; its .bss block holds the CSTable and the statics CheckLineOfFire uses (0x5c1e90..98, SOCOM 1 0x5221a0..a8 in 0x485360's block); also builds the DiIntersect pool (6 x 0x48) and registers 0x33d8e0	apache-proto-check-g21	2026-12-14
0x54e190	new	CSTable-only static initialiser of the unit after ai_target (its block 0x5c1ea0..0x5c1ed0 has no code users); the tool paired it with ai_target's initialiser by table position	apache-proto-check-g21	2026-12-14
removed	0x2979b0	compressed_pair::swap for the CCameraParams vector: inlined; insert and reserve call nothing at its place	apache-proto-check-g21	2026-12-14
removed	0x2b5830	CZKit::CurItemHasFiremodeGraphic: the only caller CHUD::SetupFiremode is removed	apache-proto-check-g21	2026-12-14
removed	0x2b61a0	CZKit::GetTotalEnc: CZWeapon::GetEncumbrance is removed; SetMoveWeaponEncumbMod calls 0x2fdbe0 and CZAmmo::GetExplosionDamage at its place	apache-proto-check-g21	2026-12-14
removed	0x2b7030	CZKit::GetFiremodeName: the only caller CHUD::SetupFiremode is removed	apache-proto-check-g21	2026-12-14
removed	0x2b9a20	CZKit::TickFlashlight: CZKit::Tick calls nothing at its place	apache-proto-check-g21	2026-12-14
removed	0x2bbac0	CZKit::EmptyAmmoCountTotal: HandlePlaceMPBomb calls the new 0x2f2480 (remove the item and its ammo) at its place; 0x2fb0c0 at its position sums the slots instead of clearing them	apache-proto-check-g21	2026-12-14
removed	0x2bdac0	CZKit::GetWeapon(int, CZFTSWeapon**, CZAmmo**): split; its call places now get the item (GetItemByIndex, GetCurItem) and the ammo from 0x2fdbe0 separately	apache-proto-check-g21	2026-12-14
removed	0x2bdbb0	CZKit::GetCurWeapon: most call places now call GetCurItem; AI_FIREPARAMS::setup calls 0x2fdc30	apache-proto-check-g21	2026-12-14
removed	0x2bf020	CZKit::GetItemIndex(SEAL_ITEM): the only caller CZSealBody::RemotePickupItem is removed	apache-proto-check-g21	2026-12-14
removed	0x2bf6d0	CZKit::SetCurItemState: SetCurItemByIndex and SetCurItemEnum call nothing at its place (binocular and light-map handling gone)	apache-proto-check-g21	2026-12-14
removed	0x2f5760	CSealCtrlAi::HandleFollowTickPointMode: inlined into CAiSFollow::Tick (GetMyPointOutTurnDir, SetLookDirW, DoHandSignal called there)	apache-proto-check-g21	2026-12-14
removed	0x2f5840	CSealCtrlAi::HandleFollowTickMasterPath: inlined into CAiSFollow::Tick (CAiPath::GetLength called there)	apache-proto-check-g21	2026-12-14
removed	0x2f6260	CZSealBody::HasFollower: CAiSGoto::Tick calls the stance-timer setter 0x2aed50 at its place; the follower count moved to +0x540 (see 0x3308f0)	apache-proto-check-g21	2026-12-14
removed	0x2fce70	CAiSRestrained::Tick: SOCOM 2 has no CAiSRestrained vtable	apache-proto-check-g21	2026-12-14
removed	0x2fd030	CAiSRestrained::CanPushAiState: SOCOM 2 has no CAiSRestrained vtable	apache-proto-check-g21	2026-12-14
removed	0x2fd050	CAiSRestrained::OnSignal: SOCOM 2 has no CAiSRestrained vtable	apache-proto-check-g21	2026-12-14
removed	0x2ff660	ClearTeamMask(uint, uint): CAiSSurrender::OnSignal calls nothing at its place	apache-proto-check-g21	2026-12-14
removed	0x2ff970	CAiSRestrained::~CAiSRestrained: SOCOM 2 has no CAiSRestrained vtable	apache-proto-check-g21	2026-12-14
removed	0x2ff9d0	CAiSRestrained::CanAttack: SOCOM 2 has no CAiSRestrained vtable	apache-proto-check-g21	2026-12-14
removed	0x2ff9e0	CAiSRestrained::CanScan: SOCOM 2 has no CAiSRestrained vtable	apache-proto-check-g21	2026-12-14
removed	0x2ff9f0	CAiSRestrained::GetScriptResponse: SOCOM 2 has no CAiSRestrained vtable	apache-proto-check-g21	2026-12-14
removed	0x300260	CAiTarget::GetTimeVisible: the only caller CSealCtrlAi::CanEngageTarget is removed	apache-proto-check-g21	2026-12-14
removed	0x300300	CAiTarget::GetTimeSinceLastSighting: its call places now call GetTimeAcquired 0x33c230 (or nothing)	apache-proto-check-g21	2026-12-14
removed	0x300500	CTarget::operator=: inlined; SetTarget only calls UpdateTarget	apache-proto-check-g21	2026-12-14
removed	0x300680	compare_target: inlined; SetTarget only calls UpdateTarget	apache-proto-check-g21	2026-12-14
```

## New and removed

- **Really new (51, plus 4 SOCOM 2 sides of wrong pairs: 0x2f5750, 0x2f8370, 0x2fa780, 0x54e190).**
  - Out-of-line inlines and wrappers: 0x2d8160 (`j reserve`), 0x2f5740, 0x2f44a0, 0x2fdc30, 0x2fbcb0,
    0x2fbcc0, 0x2f4440, 0x2f4450, 0x3308e0, 0x2f99a0.
  - The firemode resolver and its getters: 0x2fd8d0, 0x2fda90, 0x2fdbe0, 0x2fb380, 0x2fba60
    (settled new by `apache-proto-check-g7`), 0x2fa4f0, 0x2f5960, 0x2f5750.
  - Code split out of SOCOM 1 functions: 0x2f1880 (kick, from `Fire`), 0x2f2d70 (from
    `PickupAmmo(CPickup*)`), 0x2fe5f0 (from `AddAmmo`/`PostSetupItems`), 0x2fc3f0 (item state and
    rifle/pistol mode, from `FirstTickSetup` and the `UseItemModel` callers), 0x338a30 and 0x33b330
    (from `CAiSEvent::Tick`), 0x2d8190 and 0x2d81d0 (from the seal_dyn initialiser).
  - Ammo queries by ID: 0x2f2480, 0x2fd800, 0x2ff6f0, 0x2fb0c0 (a total, at `EmptyAmmoCountTotal`'s
    position), 0x2f60b0, 0x2f44b0, 0x2f4770, 0x2f8370 (shots per trigger pull).
  - AI: the new vtable overrides (see What changed), 0x32ff10, 0x330980, 0x3309c0, 0x330d80,
    0x330f40, 0x331000, 0x3313d0, 0x331520, 0x339990, 0x3399f0, 0x339b40, 0x33cae0, 0x33d150,
    0x2fa780 (the firing timer), 0x2f7e00.
- **Really removed (25).**
  - HUD firemode text: `CurItemHasFiremodeGraphic`, `GetFiremodeName` (their caller is gone).
  - `GetTotalEnc`, `TickFlashlight`, `EmptyAmmoCountTotal`, `SetCurItemState`,
    `GetItemIndex(SEAL_ITEM)`, `GetWeapon` and `GetCurWeapon` (split, see What changed).
  - Follow helpers inlined into `CAiSFollow::Tick`: `HandleFollowTickPointMode`,
    `HandleFollowTickMasterPath`; `HasFollower`.
  - `CAiSRestrained` (7 functions), `ClearTeamMask`.
  - `CAiTarget::GetTimeVisible`, `GetTimeSinceLastSighting`, `CTarget::operator=`, `compare_target`.
  - The CCameraParams `compressed_pair::swap`, inlined.

## Still unsure

- **0x33cc40 / 0x2bfe90** (`ComputeVisibility(DiIntersect*, CNode*)`). It is the first call of the
  moved `ComputeVisibility(CTarget*)` on both sides and opens with `SortNearToFar`, `GetMaterial`
  and `_saturate` as SOCOM 1 does, but it is 396 bytes against 1752 (no node list) and SOCOM 1's
  second caller, `CSealCtrlAi::SensorTick`, no longer calls it. Settled on the call place; a reworked
  body.
- **0x32ebb0 / 0x2f3590** (`FollowTick`). Settled on the call place in `PreTick` and the follow-state
  test; most of SOCOM 1's body now sits in `CAiSFollow::Tick`, which keeps its own slot partner.
- **0x2f2070 / 0x2b4370** (`UpdateNumItems`). Same position and role, but the body is now a compaction
  of the item tables and its call places moved into `RemoveItemAndAmmo` and
  `FillAmmoPickupInstance`.
- **GetWeapon / GetCurWeapon** stay removed, split into 0x2fda90 / 0x2fdbe0 / 0x2fdc30; pairing
  0x2fdbe0 with `GetWeapon` (it sits at all three call places) is the alternative.
- **Guessed names**: "shots per trigger pull" for 0x2f8370, "firing timer" for +0x81c / 0x2fa780,
  "firemode resolver" for 0x2fd8d0.

## Conflicts

None. The only list row already in `settled-pairs.tsv` is 0x2fba60 (new), settled the same way by
`apache-proto-check-g7`. No SOCOM 1 or SOCOM 2 address of this block is settled differently there.

## Open questions

- **The unit of the static initialiser 0x54e190.** Its `.bss` block (0x5c1ea0..0x5c1ed0) holds only a
  `CSTable`; no code uses it, and no file-name string names it (the only zSeal-area strings in SOCOM 2
  are seal_anim, seal_create, seal_env, seal_tasks and ent_dipool.h). It sits in the table between
  ai_target's initialiser 0x54e070 and 0x54e1e0, whose block is used by 0x33f8c0..0x33fa70, so its
  unit is probably the new code at 0x33da50..0x33f8b0 (the CSealCtrlAi constructor calls 0x33da50,
  which builds a `CAiTarget`). Left unplaced.
- **ai_target's range.** The unit of 0x54e070 runs at least to 0x33da30: `PostTick(float, void*)`
  0x33d240, `PrePostTick` 0x33d610, the list helpers 0x33d440..0x33d590, the pool destructor 0x33d8e0
  and 0x33da30 use its statics. Stage 4 should extend `ai_target.cpp` (or name the unit anew: in
  SOCOM 1 this code was `seal_sensors.cpp`).

## Hints for other checkers

Findings outside this list's rows:

- **List c (seal_ex range): 0x2f1620 is `CZKit::SetItemModel`** (SOCOM 1 0x2b3a00). It grows the
  item-model vector at +0x834/+0x838 and stores at [i+1]; `PickupItem` 0x2d9c10 calls it between
  `ClearItemModel` and `SetItemByIndex`. Settled here because the SOCOM 1 row is in this list.
- **0x2f0eb0 is `CZKit::GetCurItemType`** (SOCOM 1 0x2be890), at all seven SOCOM 1 call places.
  Settled here for the same reason.
- **seal_sensors.cpp rows (SOCOM 1 sides, removed in the map):** `ComputeVisibility(DiIntersect*,
  CTarget*)` 0x2c0570 -> 0x33c660, `ComputeVisibility(DiIntersect*, CNode*)` 0x2bfe90 -> 0x33cc40,
  `SampleCellCover` 0x2c0e40 -> 0x33cdd0 (settled here); `CZSealBody::GetConcealment` 0x2c0cc0 is
  inlined twice into 0x33c660 (removed); `~CDiPool` 0x2c5680 is 0x33d8e0, registered by 0x54e070 for
  the pool as SOCOM 1's seal_sensors initialiser registers it. `PostTick(float, void*)` 0x33d240 and
  `PrePostTick` 0x33d610 (unsure in the map) use the pool statics of 0x54e070 and moved with it.
- **SOCOM 2's seal_sensors initialiser 0x54d6e0** no longer builds the DiIntersect pool (SOCOM 1
  0x484990 does); compare its stores before confirming that pair.
- **0x2fe960 / 0x2a89d0** (`SetMoveWeaponEncumbMod`, unsure, in this list's range but not in its
  rows): 1 of 4 call places agree; `GetTotalEnc` and `GetEncumbrance` are gone and it now calls
  0x2fdbe0 and `CZAmmo::GetExplosionDamage`.
- **`CSealCtrlAi::PlayAnim(const char*, SEAL_STATE)`** (SOCOM 1 0x2737f0, removed): `CAiSEvent::Tick`
  calls 0x338a30 at its place, a stance/animation helper; check before confirming removed.
- **0x2fc370 / 0x2b45e0** (`CZKit::unwrap`, deviating 0.762): confirmed. The same body; SOCOM 2 inlines
  it everywhere except `CWeaponSel::HandleOpenState`, so its out-of-line copy moved next to
  `CanChangeItem`.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 17 (12 in the list) | 16 | 1 (0x2f17a0, one place off) |
| deviating | 149 (148 in the list, 1 sampled above the line) | 148 | 1 (0x2f5ae0) |
| unsure | 13 | 7 (0x2f6230, 0x2f7e70, 0x330160, 0x330a70, 0x54dd20, 0x54dda0, 0x54e020) | 6 (0x2f5750, 0x2f5860, 0x2f8370, 0x2fa780, 0x2fdc40, 0x54e190) |
| new | 70 | 51 | 19 missed pairs (0x2f1790, the five cur wrappers and bodies 0x2f5850, 0x2f5a70, 0x2f5a80, 0x2f5b70, 0x2fad50, 0x2fb190, `ReParentToRifle`/`ToPistol` 0x2fdd00/0x2fe060, the follow code 0x32ebb0, 0x32ff50, 0x3308f0, 0x331090, the `Tick` slots 0x337e20 and 0x33a630, the visibility code 0x33c660, 0x33cc40, 0x33cdd0, the initialiser 0x54e070) |
| removed | 39 | 25 | 14 missed pairs (`SetItemModel`, `ScreenOffsetX`, `CurItemHasAmmo`, `GetCurAmmoCount`, `GetCurMaxAmmoCount`, `UseItemModel`, `ReParentToPistol`, `GetCurItemType`, `FollowTick`, `HandleFollowTickStance`, `SetFollowMaster`, `GetSnakeFollowLoc`, `CAiSTarget::Tick`, `CAiSReload::Tick`) |

- Sample: 15 sampled rows, all confirmed.
- Cross-check: the 202 committed pairs of the owner ranges were compared by call places and calls
  through the map, and by vtable or table words:
  - 110 agree at a call place, 24 agree in part (same block), 58 are vtable or initialiser-table
    entries (every `CAiS` slot follows the slot map; the missed slots are `CAiSTarget::Tick` and
    `CAiSReload::Tick`), 10 have no evidence of that kind;
  - of the 8 wrong pairs, 0x2f8370 and 0x2fa780 agree at call places: SOCOM 2 put a new function
    where SOCOM 1 called the paired one (`ItemHasAmmo(int, FIREMODE)`, `WeaponIsGrenadeLauncherMode`).
    0x2f5ae0 and 0x2f17a0 agree in part; 0x2f5750, 0x2f5860, 0x2fdc40 have no call-place evidence;
    0x54e190 has 0 of 12 neighbouring table words in common;
  - the 10 without evidence were settled by bodies and positions (0x2f2070, 0x2f6230, 0x2fbd10,
    0x330160, 0x330370, 0x330a70, 0x2f4460) or are among the wrong pairs.
- What the tool missed most:
  - `j f(sel)` wrappers at the places of SOCOM 1 current-item functions (left new, the SOCOM 1 side
    removed);
  - a family whose members each gained a sibling: the tool paired by order and landed one off
    (`GrenadeLauncherFull`, `WeaponIsGrenadeLauncherMode`, `CurWeaponIsM203Mode`, `ItemHasAmmo`);
  - code that moved into another class or unit (`FollowTick` into `CAiSFollow::Tick`, the visibility
    code into ai_target);
  - `Tick` slots whose bodies grew past recognition (`CAiSTarget`, `CAiSReload`): the vtable slot
    decides them;
  - static initialisers paired by table position after a new one was inserted (0x54e070 / 0x54e190).
