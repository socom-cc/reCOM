# Stage 2: the game module zWeapon (2026-12-14)

List `gamez/zWeapon`, unsplit (list a), made with
`python tools/release/compare.py --lane apache-proto --lists gamez/zWeapon --split 1` (sheet with
`--sheet gamez/zWeapon --list a`) at HEAD 1d6a45c0. The pairing is the lane's map (`compare.py --lane
apache-proto`, see `comparison-start.md`). Checked by `apache-proto-check-g7`, who did not write the
tool. Rows as the map has them:

| module | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| zWeapon | 79 | 195 (156 `below-line`) | 17 | 101 in the list (10 of them unplaced new rows placed in the list) | 28 | 328 uncertain, 15 sampled of 175 (2 of them at or above 0.70, so 330 rows in all) |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g7/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- call lists were compared through the map;
- vtables were read slot by slot, with RTTI names (vtable +0 to typeinfo to name);
- the static initialisers' registered (object, destructor) pairs were traced;
- the tag string loaded before each setter call in the weapon readers was read on both sides;
- the field offsets of the one-instruction accessors were lined up against the setters.

Ghidra was not needed. Every committed pair of the module was cross-checked, not only the sample.

## What changed between SOCOM 1 and SOCOM 2

- **The weapon data became a reader file.** `ZWepReader::Read` (0x38a4f0) takes one argument and
  reads an rdr file with WEAPON_GLOBAL, ZAMMO and ZWEAPON blocks instead of a zar archive. The
  per-weapon part (0x38a730) and the per-ammo part (0x38b870) are new functions. The tags are spelled
  out (`KnockEntryStrength` where SOCOM 1 had `KES(%d)`). The AI parameters are read from the file
  (`optimal_range`, `hard_min`, ... in 0x38c3f0), so `CZWeapon::AI_PARAMS::SetDefaults` is gone.
  WEAPON_GLOBAL fills a static float table at 0x5d8cb0 (setter 0x38c260).
- **`CZWeapon` grew.**
  - A display name sits at +8. The description, icon, gear, model and decal-set names move 4 later.
  - A new `Gravity_Acceleration` at +0x48 sits between the muzzle velocity (+0x44) and the impact
    radius (now +0x4c).
  - New fields: ReloadDelay +0x5c, ReloadDelayAfterShot +0x60, Damage_Modifier +0x64,
    ArmingDistance +0x68, RecoilPct +0x6c, HasBackblast (byte +0xd5), two timers (+0xd8),
    fire sounds close/med/far (+0xe0 and +0xec arrays), MaxFireMode.
  - The anim block moved and grew. The hit-anim array went from +0x64 to +0x80, fire and zoomed fire
    from +0x68/+0x6c to +0x84/+0x88. A new `%s_zoom_TT` anim sits at +0x8c. Default special went from
    +0x70 to +0x90 and the special-material array from +0x74 to +0x94. The four anim names went from
    +0x80..+0x8c to +0xa8..+0xb4. The reload sound went from +0x7c to +0x9c, beside a new
    `ReloadAfterShotSound` (+0xa4).
  - The legal-ammo list went from +156 to +196.
- **`CZFTSWeapon`'s own fields are 0x48 later** (rumble, accuracy, the zoom-mode vector +0x1d8 now
  +0x220). A new `SlotCost` sits at +0x21c. The `CTargetMods` layout is unchanged.
- **`CZAmmo` grew.** A display name sits at +4, and the old fields move 4 later. New fields:
  NumProjectilesFired +0x20, AccelerationFactor +0x24, flag bits +0x28 (Volitile, IgnoreExplosionDI),
  Blowback falloff and end +0x34/+0x38, and ProximityDistance (stored squared) +0x3c. 0x3900f0
  turns the blowback pair into a damage scale.
- **The ID types were renumbered.**
  - `IsPrimary` tests {31, 51, 81, 91, 141, 101}, where SOCOM 1 tested {30, 50, 80, 90, 140, 100}.
  - `IsSecondary` tests type 4, where SOCOM 1 tested type 0.
  - `IsGrenadeLauncherAmmo` tests {171, 185}, where SOCOM 1 tested 170.

  Each test now has a second, static form that takes an ID type rather than an item: 0x38df10
  (primary), 0x38df00 (secondary), 0x38def0 (145). `CZKit::Fire` calls the static forms with
  `GetIDType()`. SOCOM 1 passed that type to the item forms.
- **Firing.**
  - Both non-virtual `CZWeapon::Fire` overloads are gone. `zAnimFireWeaponTick` and `CTurret::Fire`
    now call `Fire` through vtable slot +0xc.
  - `DoHit` is inlined into `CZProjectile::PostTick`. `HandleShotgunImpact` and `FireValidityCheck`
    are gone.
  - The pre-fire step (0x387f80, likely `PreFireProjectile`) also starts the fire anim and sets a
    node ex. It is called from `SetProjectile`.
- **New objects.**
  - A global id list `vector<unsigned>` 0x5d8c50, for remote explosives. It is built and registered
    by the zwep_weapon initialiser; its functions are 0x3904d0..0x390790.
  - A class `CProjectileNodeEx` (vtable 0x555600, RTTI name), made by the `CZProjectile` constructor.
  - A second timer block (gp -0x6f74) next to `CZWeapon`'s timer.
  - New projectile flags: bit 1 of +5 (0x3856d0, 0x3856f0), and the bytes +0xc1/+0xc2
    (0x3828c0..0x3828e0).
  - A scorch-mark step on delayed detonation (0x384fd0) and a projectile reset (0x388500).
- **Static initialisers.** The zWeapon `CSTable` objects are gone. zwep_explosive's initialiser,
  which only registered one, is gone. The initialiser where it was (0x54eee0) belongs to a new
  zAnim-side unit (0x37f100..0x380bd0).
- **UI.** `GetWeaponVUIName` and `GetWeaponUIName` went with `OrdersMenu`, and
  `CInGameWeaponSel` is gone. The new weapon-select UI (0x4f9bf0, 0x4fa7b0) uses
  `GetWeaponByIndex` and a new ID-type name function (0x38d930: PISTOL, SMG, ...).
- **The newer library.**
  - The list iterators and `compressed_pair` helpers are inlined (7 removed rows).
  - The `__list_deleter` destructor is now out of line (0x383e50), as are list begin/end (0x383ed0,
    0x383ee0).
  - A vector is cleared by swapping with an empty one, through out-of-line swap, size-reset and
    constructor helpers (0x38cc80..0x38ccd0, 0x38a0f0..0x38a140).
- **Placement.** In SOCOM 1 the `CFlyoutMachine` code sat between zwep_global and zwep_projectile. In
  SOCOM 2 it sits after zwep_ammo (0x3908b0..0x3914e0), behind the id list and `CProjectileNodeEx`
  (0x3904d0..0x3908a0).

## The 0.70 line

The deviating pairs of the list, every one checked:

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 26 | 26 | 0 |
| 0.30 to 0.50 | 48 | 45 | 3 (0x38df10 at 0.360, 0x38eb80 and 0x38eb90 at 0.333) |
| 0.50 to 0.70 | 82 | 75 | 7 (0x38e400, 0x38e570, 0x38e580, 0x38e950, 0x38e9b0, 0x38eb70 at 0.500; 0x38e530 at 0.643) |
| 0.70 and above, sampled | 2 | 2 | 0 |
| 0.70 and above, all (cross-check) | 39 | 37 | 2 (0x38ecb0 at 0.929, 0x3902f0 at 0.894) |

Low similarity measured the compiler change and the moved fields, not identity. The lowest right pair
is `CZAmmoPickupInstance::CZAmmoPickupInstance` at 0.048, and all 26 pairs below 0.30 are right.
Nine of the 10 wrong deviating pairs are of one kind: a short accessor or setter of `CZWeapon`,
paired with the neighbour of the same shape after a field was inserted. Similarity cannot tell those
apart, and neither can the line. The tenth, 0x38df10, is the new static form of `IsPrimary`. The two
wrong pairs above 0.70 are the display-name setters, paired with `SetDescription`, whose shape they
copy.

## Checked rows

Every row of the list has its verdict and reason in [Settled pairs](#settled-pairs). Confirmed
pairs give the callers that agree through the map, the paired calls both sides share, the vtable
slot, the registration, or the reader tag. "Missed pair" marks a new or removed row that pairs with
another row. "The tool paired X" marks a wrong pair, with what the row really is. A split row is
written as a `new` line and a `removed` line.

The block also carries 12 lines for rows outside the list (see
[Findings outside these lists](#findings-outside-these-lists)):
- 3 confirmations: the zwep_global and zwep_weapon initialisers, and `~ZWepReader`;
- 9 corrections that keep the zWeapon corrections consistent.

## Settled pairs

```
release	prototype	basis	checker	date
0x266f50	0x2340b0	~vector<CModel*>: missed pair; registered by the zwep_projectile initialiser on both sides with the model-pointer vector	apache-proto-check-g7	2026-12-14
0x286f50	new	the tool paired ClearEntry; a zSeal-side helper that tests a message byte (+0xc, 8 or 9) and walks GetNumEntries/GetEntry; caller HandlePickupAck	apache-proto-check-g7	2026-12-14
0x28a900	0x252ee0	CSealStats::IncrSecondaryRoundsFired: the tool paired IncrGrenadesUsed; CZKit::Fire calls it after the secondary test; counters are halfwords in SOCOM 2	apache-proto-check-g7	2026-12-14
0x28a940	0x252f00	CSealStats::IncrGrenadesUsed: the tool paired SetAnimInstance; CZKit::Fire calls it after the item == 121 test (SOCOM 1: == 120 then IncrGrenadesUsed); halfword +0x2a	apache-proto-check-g7	2026-12-14
0x2fba60	new	the tool paired IsGrenadeLauncherAmmo; a CZKit query (calls 0x2fda90 and 0x2fb380, tests >= 4)	apache-proto-check-g7	2026-12-14
0x381dd0	0x32d670	CZWeaponList::ClearAnimations: callers Close agree; walks the list clearing the same anim calls	apache-proto-check-g7	2026-12-14
0x381e30	0x32d6f0	CZWeaponList::InitializeWeapons: sampled; caller Open agrees; same call order (sounds, decal set, icon, anims)	apache-proto-check-g7	2026-12-14
0x3821d0	new	weapon pointer to list index or -1	apache-proto-check-g7	2026-12-14
0x382220	0x32da20	CZWeaponList::GetWeaponByIndex: missed pair; same index walk; callers are the new weapon-select UI 0x4f9bf0, 0x4fa7b0	apache-proto-check-g7	2026-12-14
0x382260	0x32dac0	CZWeaponList::GetWeapon(EQUIP_ITEM): 13 callers agree	apache-proto-check-g7	2026-12-14
0x3822b0	0x32db50	CZWeaponList::GetWeaponName: caller CZWeapon::GetWeaponName agrees	apache-proto-check-g7	2026-12-14
0x382330	0x32dc10	CZWeaponList::GetWeaponId: missed pair; calls GetWeapon(const char*) and returns the id byte or 255; caller CZWeapon::GetWeaponId 0x38db40	apache-proto-check-g7	2026-12-14
0x382360	0x32dce0	CZWeaponList::GetWeapon(const char*): the tool paired GetWeaponId; returns the pointer; callers zAnimFireWeaponTick and ftsFixupAiMap agree	apache-proto-check-g7	2026-12-14
0x382410	new	adds a weapon to the list (insert); caller the new per-weapon reader 0x38a730	apache-proto-check-g7	2026-12-14
0x382460	0x32dda0	~CZWeaponList: missed pair; registered by the zwep_weapon initialiser on both sides; deletes the weapons through vtable +8	apache-proto-check-g7	2026-12-14
0x3825a0	0x32df30	CZAmmoList::GetAmmoId: caller 0x390020 agrees (tail jump)	apache-proto-check-g7	2026-12-14
0x3825d0	0x32e010	CZAmmoList::GetAmmo(EQUIP_AMMO): callers agree	apache-proto-check-g7	2026-12-14
0x382650	0x32e0c0	CZAmmoList::GetAmmo(int): callers GetDefaultAmmo, GetDefaultAmmoId and CZWeapon::Fire agree	apache-proto-check-g7	2026-12-14
0x382690	0x32e160	CZAmmoList::GetAmmo(const char*): caller zAnimFireWeaponTick agrees	apache-proto-check-g7	2026-12-14
0x382740	0x32e230	CZAmmoList::AddAmmo: called by the ammo reader 0x38b870 (SOCOM 1: ZWepReader::Read)	apache-proto-check-g7	2026-12-14
0x382790	0x32e280	~CZAmmoList: registered by the zwep_ammo initialiser on both sides	apache-proto-check-g7	2026-12-14
0x3828c0	new	sets the new byte +0xc2 of the projectile; caller 0x2f48d0 (SOCOM 1 0x2b5ae0, places the explosive)	apache-proto-check-g7	2026-12-14
0x3828d0	new	reads the new byte +0xc1; callers 0x2f7ce0 and the projectile list 0x389070	apache-proto-check-g7	2026-12-14
0x3828e0	new	sets the new byte +0xc1; caller 0x2f48d0	apache-proto-check-g7	2026-12-14
0x382920	0x32e430	PlacedExplosive::SetPlacedOnNode: caller 0x2f48d0 agrees; stores beside SetAttachNode's +0xc4 as in SOCOM 1	apache-proto-check-g7	2026-12-14
0x382930	0x32e440	PlacedExplosive::PreTick: PlacedExplosive vtable slot on both sides	apache-proto-check-g7	2026-12-14
0x382a30	0x32e540	PlacedExplosive::PostTick: PlacedExplosive vtable slot on both sides	apache-proto-check-g7	2026-12-14
0x382db0	0x32e870	PlacedExplosive::RemoteDetonate: callers agree	apache-proto-check-g7	2026-12-14
0x382dc0	0x32e880	~PlacedExplosive: sampled; calls ~CZProjectile; callers agree	apache-proto-check-g7	2026-12-14
0x382eb0	0x32e960	PlacedExplosive::PlacedExplosive: calls the CZProjectile constructor and sets the PlacedExplosive vtable	apache-proto-check-g7	2026-12-14
0x382f10	new	returns the constant 14.0; callers 0x2db780, 0x2e5a60	apache-proto-check-g7	2026-12-14
0x382f40	new	SlotCost setter (+0x21c); tag SlotCost in the per-weapon reader	apache-proto-check-g7	2026-12-14
0x382f50	new	SlotCost getter (+0x21c); callers include 0x38f8a0	apache-proto-check-g7	2026-12-14
0x383040	0x32eac0	CTargetMods setter, identical copy: the same tag precedes its call in both readers (KES(%d) / KnockEntryStrength)	apache-proto-check-g7	2026-12-14
0x383050	0x32ead0	CTargetMods setter, identical copy: the same tag precedes its call in both readers (KC(%d) / KnockCount)	apache-proto-check-g7	2026-12-14
0x383080	0x32eb00	CTargetMods setter, identical copy: the same tag precedes its call in both readers (WR(%d) / WiggleReport)	apache-proto-check-g7	2026-12-14
0x3830a0	new	static EQUIP_ITEM set test {67, 33, 105, 62, 16}	apache-proto-check-g7	2026-12-14
0x383100	new	reads the weapon id byte +0x7c	apache-proto-check-g7	2026-12-14
0x383110	new	switch on a grenade kind (case 1 = SOCOM 1 IsGrenadeLauncherGrenade's set {176..179}); reached from FindNextGrenadeLauncherAmmo through 0x2fb380	apache-proto-check-g7	2026-12-14
0x383210	new	GetIDType == 185 test	apache-proto-check-g7	2026-12-14
0x383260	new	GetIDType == 185 test (second form)	apache-proto-check-g7	2026-12-14
0x383290	new	GetIDType == 145 test	apache-proto-check-g7	2026-12-14
0x3832c0	new	the tool paired IsGrenadeLauncherGrenade; the launcher ID set alone (inlined into 0x383370); caller GrenadeLauncherFull	apache-proto-check-g7	2026-12-14
0x383310	0x32eb60	CZFTSWeapon::IsGrenadeLauncherAmmo: missed pair; tests GetIDType in {171, 185} (SOCOM 1: == 170); at 5 of SOCOM 1's call places	apache-proto-check-g7	2026-12-14
0x383370	0x32eb90	CZFTSWeapon::IsGrenadeLauncherWeapon: the tool paired CZKit::unwrap; launcher ID set {52, 61, 142, 143, 63} or GetIDType == 145; 7 of SOCOM 1's call places	apache-proto-check-g7	2026-12-14
0x383400	new	the tool paired IsGrenadeLauncherWeapon; static {52, 61} test (likely a static IsM203); caller 0x1fd870	apache-proto-check-g7	2026-12-14
0x383430	0x32ebd0	CZFTSWeapon::IsM203Weapon: same set {52, 61} on the id byte +0x7c	apache-proto-check-g7	2026-12-14
0x383460	0x32ec10	CZFTSWeapon::AddZoommode: missed pair; same vector insert, +0x1d8 now +0x220; tag ZoomMode%d	apache-proto-check-g7	2026-12-14
0x3834a0	0x32ecd0	CZFTSWeapon::GetRumbleLow_Power: same field as its setter, 0x48 later; caller Recoil 0x2fa820 (SOCOM 1 0x2bb1b0) agrees	apache-proto-check-g7	2026-12-14
0x3834b0	0x32ece0	CZFTSWeapon::GetRumbleLow_Time: same field as its setter, 0x48 later; caller Recoil 0x2fa820 (SOCOM 1 0x2bb1b0) agrees	apache-proto-check-g7	2026-12-14
0x3834c0	0x32ecf0	CZFTSWeapon::GetRumbleLow_Enable: same field as its setter, 0x48 later; caller Recoil 0x2fa820 (SOCOM 1 0x2bb1b0) agrees	apache-proto-check-g7	2026-12-14
0x3834d0	0x32ed00	CZFTSWeapon setter: tag RumbleLowPower precedes its call in both readers; field 0x48 later	apache-proto-check-g7	2026-12-14
0x3834f0	0x32ed30	CZFTSWeapon setter: tag RumbleLowTime precedes its call in both readers; field 0x48 later	apache-proto-check-g7	2026-12-14
0x383510	0x32ed60	CZFTSWeapon::GetRumbleHigh_Time: same field as its setter, 0x48 later; caller Recoil 0x2fa820 (SOCOM 1 0x2bb1b0) agrees	apache-proto-check-g7	2026-12-14
0x383520	0x32ed70	CZFTSWeapon::GetRumbleHigh_Enable: same field as its setter, 0x48 later; caller Recoil 0x2fa820 (SOCOM 1 0x2bb1b0) agrees	apache-proto-check-g7	2026-12-14
0x383530	0x32ed80	CZFTSWeapon setter: tag RumbleHighTime precedes its call in both readers; field 0x48 later	apache-proto-check-g7	2026-12-14
0x383550	0x32edb0	CTargetMods::GetFireRifle_KickRandomDist, identical copy: same field as its setter, whose tag agrees; the CTargetMods layout is unchanged (constructor exact)	apache-proto-check-g7	2026-12-14
0x383560	0x32edc0	CTargetMods::GetFireRifle_KickBaseDist, identical copy: same field as its setter, whose tag agrees; the CTargetMods layout is unchanged (constructor exact)	apache-proto-check-g7	2026-12-14
0x383590	0x32edf0	CTargetMods setter, identical copy: the same tag precedes its call in both readers (FRKRD(%d) / FireRifleKickRandomDist)	apache-proto-check-g7	2026-12-14
0x3835a0	0x32ee00	CTargetMods setter, identical copy: the same tag precedes its call in both readers (FRKBD(%d) / FireRifleKickBaseDist)	apache-proto-check-g7	2026-12-14
0x3835b0	0x32ee10	CTargetMods setter, identical copy: the same tag precedes its call in both readers (FRKRR(%d) / FireRifleKickReturnRate)	apache-proto-check-g7	2026-12-14
0x3835c0	0x32ee20	CTargetMods setter, identical copy: the same tag precedes its call in both readers (FRKR(%d) / FireRifleKickRate)	apache-proto-check-g7	2026-12-14
0x3835e0	0x32ee40	CTargetMods setter, identical copy: the same tag precedes its call in both readers (SDR(%d) / SniperDecayRate)	apache-proto-check-g7	2026-12-14
0x383610	0x32ee70	CTargetMods setter, identical copy: the same tag precedes its call in both readers (SDLimitY(%d) / SniperDistLimitY)	apache-proto-check-g7	2026-12-14
0x383620	0x32ee80	CTargetMods setter, identical copy: the same tag precedes its call in both readers (SDLimitX(%d) / SniperDistLimitX)	apache-proto-check-g7	2026-12-14
0x383750	0x32efc0	CTargetMods setter, identical copy: the same tag precedes its call in both readers (RKMax(%d) / ReticuleKnockMax)	apache-proto-check-g7	2026-12-14
0x383770	0x32efe0	CTargetMods setter, identical copy: the same tag precedes its call in both readers (RK(%d) / ReticuleKnock)	apache-proto-check-g7	2026-12-14
0x383790	0x32f000	CZFTSWeapon setter: tag AccScalar_Max precedes its call in both readers; field 0x48 later	apache-proto-check-g7	2026-12-14
0x3837e0	0x32f060	CZFTSWeapon setter: tag AccScalar_Min precedes its call in both readers; field 0x48 later	apache-proto-check-g7	2026-12-14
0x383830	0x32f0c0	CZFTSWeapon setter: tag AccBurstCnt_Max precedes its call in both readers; field 0x48 later	apache-proto-check-g7	2026-12-14
0x383880	0x32f120	CZFTSWeapon setter: tag AccBurstCnt_Min precedes its call in both readers; field 0x48 later	apache-proto-check-g7	2026-12-14
0x3838d0	0x32f180	CZFTSWeapon::AccuracyBurstCnt_Max (getter): same field as its setter, 0x48 later; caller Recoil 0x2fa820 (SOCOM 1 0x2bb1b0) agrees	apache-proto-check-g7	2026-12-14
0x3838e0	0x32f190	CZFTSWeapon::AccuracyBurstCnt_Min (getter): same field as its setter, 0x48 later; caller Recoil 0x2fa820 (SOCOM 1 0x2bb1b0) agrees	apache-proto-check-g7	2026-12-14
0x3838f0	0x32f1a0	CZFTSWeapon::CZFTSWeapon: sets the CZFTSWeapon vtable (SOCOM 1 0x48a990, SOCOM 2 0x5555c0); callers agree	apache-proto-check-g7	2026-12-14
0x3839a0	0x32f250	CZWeapon::MakeWeaponEventCallbacks: callers agree (projectile hits)	apache-proto-check-g7	2026-12-14
0x383a30	0x32f300	CZWeapon::RemoveWeaponEventCallback: calls remove_if on the callback list on both sides	apache-proto-check-g7	2026-12-14
0x383b30	0x32f410	list remove_if: caller RemoveWeaponEventCallback agrees	apache-proto-check-g7	2026-12-14
0x383ca0	0x32f570	list insert: callers agree	apache-proto-check-g7	2026-12-14
0x383e50	new	out-of-line ~__list_deleter<WEAPON_CALLBACK_STRUCT> (the newer library)	apache-proto-check-g7	2026-12-14
0x383ed0	new	the tool paired the generic_iterator constructor; list end(): stores this+4	apache-proto-check-g7	2026-12-14
0x383ee0	new	the tool paired tail(); list begin(): stores the first node	apache-proto-check-g7	2026-12-14
0x383ef0	0x32f790	~CWepCallbackList: registered by the zwep_global initialiser on both sides	apache-proto-check-g7	2026-12-14
0x383f50	new	called only by the CProjectileNodeEx destructor 0x390840; calls CZProjectile::GetDamage and CZGrenadeState::UpdateLocalGrenade	apache-proto-check-g7	2026-12-14
0x384050	0x3304b0	CZProjectile::SetAnimFired: sampled; caller zAnimFireWeaponTick agrees (CZWeapon::Fire also calls it now)	apache-proto-check-g7	2026-12-14
0x384070	0x3304d0	CZProjectile::SetLaunch: callers 0x29d810, 0x29dad0 agree	apache-proto-check-g7	2026-12-14
0x384160	0x3305c0	CZProjectile::SetPos: caller 0x29d970 agrees	apache-proto-check-g7	2026-12-14
0x3841c0	0x330620	CZProjectile::SetPosStill: caller 0x29da20 agrees	apache-proto-check-g7	2026-12-14
0x384250	0x3306b0	CZProjectile::Reset: caller zAnimFireWeaponTick agrees; 4 of 4 calls common	apache-proto-check-g7	2026-12-14
0x384450	0x330890	CZProjectile::WasDetonated: caller 0x4c9b90 agrees	apache-proto-check-g7	2026-12-14
0x3844d0	0x3308f0	CZProjectile::UpdateGrenade: caller RemoteGrenadeUpdateCallback 0x238560 agrees	apache-proto-check-g7	2026-12-14
0x3845d0	new	stores a position at +0x60..+0x68 and moves the state byte +0xa; caller RemoteGrenadeUpdateCallback	apache-proto-check-g7	2026-12-14
0x384650	new	calls SetModelOrientation three times; caller RemoteGrenadeUpdateCallback	apache-proto-check-g7	2026-12-14
0x3846e0	0x330a60	CZProjectile::ReportGrenadeStatus: 4 callers agree	apache-proto-check-g7	2026-12-14
0x384970	0x330ba0	CZProjectile::ResolveDamage: caller 0x2dfcb0 agrees	apache-proto-check-g7	2026-12-14
0x384a00	0x330c40	CZProjectile::GetDamage(const CPnt3D*, float*, float*, float): caller 0x1ef9c0 agrees	apache-proto-check-g7	2026-12-14
0x384b70	0x330d80	CZProjectile::GetDamage(const CPnt3D*, float): callers 0x2dfe40, 0x2e5a60 and the other GetDamage agree	apache-proto-check-g7	2026-12-14
0x384fb0	0x331260	CZProjectile::SetInstance: callers 0x2f48d0 and CZProjectileList::Init agree	apache-proto-check-g7	2026-12-14
0x384fc0	0x331270	CZProjectile::GetInstance: 6 callers agree	apache-proto-check-g7	2026-12-14
0x384fd0	new	places a mark on detonation (GetAltitude, GetRegion, AddNewMark); caller HandleDelayedDetonate	apache-proto-check-g7	2026-12-14
0x385220	0x331280	PlacedExplosive::HandleProximityHit: caller PlacedExplosive::PostTick agrees	apache-proto-check-g7	2026-12-14
0x385320	0x331340	CZProjectile::BlastLOSTest: callers agree; 6 of 6 calls common	apache-proto-check-g7	2026-12-14
0x385510	0x331550	CZProjectile::InBlastRadius: callers agree; 4 of 4 calls common	apache-proto-check-g7	2026-12-14
0x3856d0	new	sets bit 1 of the projectile flag byte +5; caller zAnimFireWeaponTick	apache-proto-check-g7	2026-12-14
0x3856f0	new	reads bit 1 of the flag byte +5; caller HandleGrenadeExplosion	apache-proto-check-g7	2026-12-14
0x385710	0x3316f0	CZProjectile::HandleDelayedDetonate: callers agree; 12 of 16 calls common	apache-proto-check-g7	2026-12-14
0x3859f0	0x331a10	CZProjectile::Cleanup: 6 callers agree	apache-proto-check-g7	2026-12-14
0x385ba0	0x331ba0	CZProjectile::HandleImpact: caller HandleIntersections agrees; 11 of 14 calls common	apache-proto-check-g7	2026-12-14
0x3861d0	0x3321c0	CZProjectile::HandleBounce: caller HandleIntersections agrees; 15 of 15 calls common	apache-proto-check-g7	2026-12-14
0x386690	0x3327f0	CZProjectile::DoMiss: caller HandleIntersections agrees	apache-proto-check-g7	2026-12-14
0x386990	0x332a10	CZProjectile::HandleTimers: caller PostTick agrees	apache-proto-check-g7	2026-12-14
0x386b60	0x332c80	CZProjectile::HandleIntersections: caller PostTick agrees; 10 of 11 calls common	apache-proto-check-g7	2026-12-14
0x386fa0	0x333070	CZProjectile::PostTick: CZProjectile vtable slot on both sides	apache-proto-check-g7	2026-12-14
0x3875e0	0x333540	CZProjectile::PreTick: CZProjectile vtable slot on both sides	apache-proto-check-g7	2026-12-14
0x387bf0	0x333990	CZProjectile::SetModelOrientation: caller PostTick agrees; 19 of 19 calls common	apache-proto-check-g7	2026-12-14
0x387f00	0x333cb0	CZProjectile::SetVelW: callers 0x28ca80, 0x28cc10 agree	apache-proto-check-g7	2026-12-14
0x387f80	0x333de0	CZProjectile::PreFireProjectile (likely): same direct/indirect DI choice on byte +9 and flag updates on +5/+6, the only other caller of both DI getters; now also starts the fire anim and sets the node ex; called by SetProjectile	apache-proto-check-g7	2026-12-14
0x3880e0	0x333e70	CZProjectile::SetProjectile: callers 0x2f48d0 and CZWeapon::Fire agree	apache-proto-check-g7	2026-12-14
0x388500	new	resets the projectile fields (9999999.0 timers); callers the constructor, AcquireProjectile, GetNextFreeProjectile	apache-proto-check-g7	2026-12-14
0x3886c0	0x3341e0	~CZProjectile: callers ~PlacedExplosive, UnInit, Init agree	apache-proto-check-g7	2026-12-14
0x388780	0x3342a0	CZProjectile::CZProjectile: callers the PlacedExplosive constructor and CZProjectileList::Init agree	apache-proto-check-g7	2026-12-14
0x3887d0	0x334440	CZProjectileList::GetNumActiveExplosives: caller 0x2f8500 agrees	apache-proto-check-g7	2026-12-14
0x388a10	0x334620	CZProjectileList::Dump: caller 0x223fb0 agrees	apache-proto-check-g7	2026-12-14
0x388b40	0x334730	CZProjectileList::RemoveSatchels: caller CZWeapon::RemoveSatchels (a tail jump) agrees	apache-proto-check-g7	2026-12-14
0x388cd0	0x334850	CZProjectileList::AcquireProjectile: caller zAnimFireWeaponTick agrees	apache-proto-check-g7	2026-12-14
0x389070	0x334bc0	CZProjectileList::GetNumRemoteExplosives: sampled; callers 0x2f5ca0 and 0x2f6830 agree	apache-proto-check-g7	2026-12-14
0x389150	0x334c70	CZProjectileList::RemoveExplosive: caller NetRemoveProjectile agrees	apache-proto-check-g7	2026-12-14
0x389240	0x334d00	CZProjectileList::RemoveProjectile: sampled; caller CZWeapon::Fire agrees (SOCOM 1's other two callers, the removed Fire overloads, are gone)	apache-proto-check-g7	2026-12-14
0x389380	0x334e80	CZProjectileList::NetRemoveProjectile: caller 0x2384a0 agrees	apache-proto-check-g7	2026-12-14
0x389500	new	projectile-in-list test (searches the pool and a pointer vector); called at the start of NetRemoveProjectile	apache-proto-check-g7	2026-12-14
0x3895f0	0x334f90	CZProjectileList::PostTick: sampled; caller CZWeapon::PostTick agrees	apache-proto-check-g7	2026-12-14
0x389810	0x335110	CZProjectileList::PreTick: caller CZWeapon::PreTick agrees	apache-proto-check-g7	2026-12-14
0x389910	0x3352b0	CZProjectileList::GetNextFreeProjectile: callers CZKit::Fire and CTurret::Fire agree	apache-proto-check-g7	2026-12-14
0x389a30	0x3353b0	CZProjectileList::UnInit: callers Init, the destructor and 0x4b0f10 agree	apache-proto-check-g7	2026-12-14
0x389b00	0x3354a0	CZProjectileList::FreezeAll: caller 0x2235f0 agrees	apache-proto-check-g7	2026-12-14
0x389c00	0x335570	CZProjectileList::Clear(int): callers 0x2235f0 and 0x2d4830 agree	apache-proto-check-g7	2026-12-14
0x389ea0	0x335720	CZProjectileList::Clear(): callers UnInit and CZWeapon::Close agree	apache-proto-check-g7	2026-12-14
0x38a0f0	new	out-of-line vector swap (newer library), called by Clear()	apache-proto-check-g7	2026-12-14
0x38a130	new	out-of-line vector size reset (newer library), called by Clear()	apache-proto-check-g7	2026-12-14
0x38a140	new	out-of-line empty vector constructor (newer library), called by Clear()	apache-proto-check-g7	2026-12-14
0x38a160	0x3358e0	CZProjectileList::Init: caller the constructor agrees	apache-proto-check-g7	2026-12-14
0x38a390	0x335b40	~CZProjectileList: caller 0x38fa50 agrees	apache-proto-check-g7	2026-12-14
0x38a420	0x335bb0	CZProjectileList::CZProjectileList(int): caller 0x38fa90 agrees	apache-proto-check-g7	2026-12-14
0x38a4f0	0x335d80	ZWepReader::Read: called by CZWeapon::Init between the ZWepReader constructor and destructor on both sides; now reads an rdr file (WEAPON_GLOBAL, ZAMMO, ZWEAPON)	apache-proto-check-g7	2026-12-14
0x38a730	new	per-weapon reader: CZWeapon tags (InternalName, DisplayName, ...) then insert into the weapon list	apache-proto-check-g7	2026-12-14
0x38b870	new	per-ammo reader: new CZAmmo, tags, AddAmmo	apache-proto-check-g7	2026-12-14
0x38bc50	0x336e10	~ZWepReader: called after Read by CZWeapon::Init	apache-proto-check-g7	2026-12-14
0x38bcd0	0x336e90	CZAmmoPickupInstance::Compact: caller 0x2871f0 agrees; 3 of 3 calls common	apache-proto-check-g7	2026-12-14
0x38bdf0	0x336f40	CZAmmoPickupInstance::ClearEntry: missed pair; same zeroing of the +0x20, +0x14, +0x8 arrays; caller HandlePickupAck agrees	apache-proto-check-g7	2026-12-14
0x38bea0	0x337020	CZAmmoPickupInstance::GetNumEntries: 7 callers agree	apache-proto-check-g7	2026-12-14
0x38bf20	0x337060	CZAmmoPickupInstance::GetEntry: 7 callers agree	apache-proto-check-g7	2026-12-14
0x38bff0	0x337180	CZAmmoPickupInstance::SetEntry: caller 0x2f3b30 agrees	apache-proto-check-g7	2026-12-14
0x38c0a0	0x337280	CZAmmoPickupInstance::AddEntry: sampled; callers 0x220e70, 0x2d9580, 0x2f26b0 agree; 3 of 3 calls common	apache-proto-check-g7	2026-12-14
0x38c130	0x337320	CZAmmoPickupInstance::CZAmmoPickupInstance: callers 0x220e70, 0x2d9580, 0x2da7c0 agree	apache-proto-check-g7	2026-12-14
0x38c170	0x3373b0	CZWeapon::TimerCleared, identical copy: next to ClearTimer; the gp offsets of the timer block move together (+0x1c4)	apache-proto-check-g7	2026-12-14
0x38c1c0	0x337400	CZWeapon::TimerRegistered, identical copy: next to RetrieveTimerRegistration; same gp-offset shift	apache-proto-check-g7	2026-12-14
0x38c210	new	flag getter of a second timer block (gp -0x5f1c); caller the timer UI 0x4d6a00	apache-proto-check-g7	2026-12-14
0x38c220	new	retrieve of a second timer registration (gp -0x6f74); caller 0x4d6a00	apache-proto-check-g7	2026-12-14
0x38c240	new	register of a second timer (gp -0x6f74); caller 0x2fa780	apache-proto-check-g7	2026-12-14
0x38c260	new	static setter of the WEAPON_GLOBAL float table 0x5d8cb0; caller ZWepReader::Read	apache-proto-check-g7	2026-12-14
0x38c280	new	fire-sound name getter, indexed (+0xec array)	apache-proto-check-g7	2026-12-14
0x38c2a0	new	fire-sound name setter, indexed (+0xec array, strdup); tags FireSoundClose/Med/Far	apache-proto-check-g7	2026-12-14
0x38c320	new	fire-sound setter, indexed (+0xe0 array); caller InitializeWeapons	apache-proto-check-g7	2026-12-14
0x38c340	0x3375b0	CZWeapon::AI_PARAMS::GetAccuracy: caller 0x3002e0 agrees	apache-proto-check-g7	2026-12-14
0x38c3f0	new	reads ai_params (optimal_range, hard_min, ...) from the rdr; caller the per-weapon reader	apache-proto-check-g7	2026-12-14
0x38c510	new	tail call to OpenDecals with a fixed path; caller 0x2253f0 (SOCOM 1 0x1fa610 called OpenDecals itself)	apache-proto-check-g7	2026-12-14
0x38c560	0x3377d0	CZWeapon::Init: caller 0x226160 agrees; constructs ZWepReader, Read, destroys it	apache-proto-check-g7	2026-12-14
0x38c5b0	0x3378a0	CZDecalSet::ReadDecalEntry: caller ReadDecalSet agrees; 12 of 13 calls common	apache-proto-check-g7	2026-12-14
0x38c770	0x337a60	CZDecalSet::ReadDecalSet: caller OpenDecals agrees; 5 of 5 calls common	apache-proto-check-g7	2026-12-14
0x38c9b0	0x3376b0	CZWeapon::OpenDecals: sampled; calls ReadDecalSet and 0x273f30 on both sides; now reached through 0x38c510	apache-proto-check-g7	2026-12-14
0x38ca70	0x337c60	CZDecalSet::GetDecalSetByName: caller InitializeWeapons agrees	apache-proto-check-g7	2026-12-14
0x38cb10	0x337cf0	CZDecalSet::DestroyDecalSet: caller 0x223fb0 agrees	apache-proto-check-g7	2026-12-14
0x38cc10	0x337de0	~vector<CZDecalSet*>: registered by the zwep_weapon initialiser on both sides	apache-proto-check-g7	2026-12-14
0x38cc80	new	out-of-line vector swap (newer library), called by DestroyDecalSet	apache-proto-check-g7	2026-12-14
0x38ccc0	new	out-of-line vector size reset (newer library), called by DestroyDecalSet	apache-proto-check-g7	2026-12-14
0x38ccd0	new	out-of-line empty vector constructor (newer library), called by DestroyDecalSet	apache-proto-check-g7	2026-12-14
0x38ccf0	0x337e70	CZMarkList::AddNewMark: caller HandleImpact agrees; 12 of 12 calls common	apache-proto-check-g7	2026-12-14
0x38d110	0x338290	GetVisualNode: callers 0x2dd810, 0x2dd940 agree	apache-proto-check-g7	2026-12-14
0x38d150	0x3382d0	GetDecalNode: callers 0x2dd810, 0x2dd940 agree	apache-proto-check-g7	2026-12-14
0x38d1a0	0x338320	CZMarkList::ReadBloodDecals: caller ReadDecalNames agrees; 7 of 7 calls common	apache-proto-check-g7	2026-12-14
0x38d330	0x338480	CZMarkList::ReadWeaponDecals: caller ReadDecalNames agrees; 8 of 8 calls common	apache-proto-check-g7	2026-12-14
0x38d4e0	0x338600	CZMarkList::ReadDecalNames: caller CZMarkList::Init agrees; 15 of 15 calls common	apache-proto-check-g7	2026-12-14
0x38d810	0x338930	CZMarkList::Init: sampled; caller 0x2253f0 agrees; 4 of 5 calls common	apache-proto-check-g7	2026-12-14
0x38d930	new	the tool paired GetWeaponVUIName; returns the ID-type name (PISTOL, SMG, ASSLT RIFLE, ...); caller the new weapon-select UI 0x4fa7b0	apache-proto-check-g7	2026-12-14
0x38dbc0	0x338d30	CZWeapon::GetIDType(EQUIP_ITEM): 11 callers agree	apache-proto-check-g7	2026-12-14
0x38ddd0	0x338e90	CZWeapon::PackItemAndAmmoEnums: sampled; caller 0x287110 agrees	apache-proto-check-g7	2026-12-14
0x38de10	new	calls GetIDType(EQUIP_ITEM) and tests == 145	apache-proto-check-g7	2026-12-14
0x38de70	0x338f10	CZWeapon::IsPrimary(EQUIP_ITEM): missed pair; calls GetIDType(EQUIP_ITEM) and tests the set {31, 51, 81, 91, 141, 101} (SOCOM 1 {30, 50, ...}); 2 of SOCOM 1's 3 callers (zanim_menu) call it	apache-proto-check-g7	2026-12-14
0x38def0	new	tests an ID type == 145 (no GetIDType call)	apache-proto-check-g7	2026-12-14
0x38df00	new	the tool paired IncrSecondaryRoundsFired; tests an ID type == 4 (IsSecondary on a type); CZKit::Fire calls it with GetIDType()	apache-proto-check-g7	2026-12-14
0x38df10	new	the tool paired IsPrimary; the same set tested on an ID type already given (no GetIDType call); CZKit::Fire now calls it with GetIDType()	apache-proto-check-g7	2026-12-14
0x38df70	0x338f80	CZWeapon::GetIDType(): 22 callers agree; calls GetIDType(EQUIP_ITEM)	apache-proto-check-g7	2026-12-14
0x38df80	0x338f90	CZWeapon::IsDirectFire: 11 callers agree	apache-proto-check-g7	2026-12-14
0x38e000	0x338ff0	CZWeapon::GetDefaultAmmoId: caller 0x2855c0 agrees; calls GetAmmo(int)	apache-proto-check-g7	2026-12-14
0x38e060	0x339060	CZWeapon::GetDefaultAmmo: 4 callers agree; calls GetAmmo(int)	apache-proto-check-g7	2026-12-14
0x38e0f0	0x3390e0	CZWeapon::PreTick: caller 0x4b19e0 agrees; calls CZProjectileList::PreTick	apache-proto-check-g7	2026-12-14
0x38e160	new	RecoilPct getter (+0x6c)	apache-proto-check-g7	2026-12-14
0x38e170	new	RecoilPct setter (+0x6c); tag RecoilPct	apache-proto-check-g7	2026-12-14
0x38e180	new	HasBackblast setter (byte +0xd5); tag HasBackblast	apache-proto-check-g7	2026-12-14
0x38e190	new	ArmingDistance getter (+0x68)	apache-proto-check-g7	2026-12-14
0x38e1a0	new	ArmingDistance setter (+0x68); tag ArmingDistance	apache-proto-check-g7	2026-12-14
0x38e1b0	new	the tool paired zUI CListItemStringTypeImpl::GetTrans (equal bytes); Damage_Modifier getter (+0x64), called by both GetDamage	apache-proto-check-g7	2026-12-14
0x38e1c0	new	Damage_Modifier setter (+0x64); tag Damage_Modifier	apache-proto-check-g7	2026-12-14
0x38e1d0	new	the tool paired SetReloadSoundName; tag ReloadAfterShotSound, writes +0xa4	apache-proto-check-g7	2026-12-14
0x38e240	0x339140	CZWeapon::SetReloadSoundName: missed pair; tag ReloadSound on both sides (SOCOM 1 +0x7c, SOCOM 2 +0x9c)	apache-proto-check-g7	2026-12-14
0x38e2b0	0x3391b0	CZWeapon::SetDecalSetName: tag NODECAL on both sides; +0x1c now +0x20	apache-proto-check-g7	2026-12-14
0x38e320	0x339220	CZWeapon::GetDecalSetName: +0x1c now +0x20; caller InitializeWeapons agrees	apache-proto-check-g7	2026-12-14
0x38e330	0x339230	CZWeapon::ClearAnims: caller ClearAnimations agrees	apache-proto-check-g7	2026-12-14
0x38e3a0	new	timer getter: 9999999.0 for weapon 152 while a global is above zero, else +0xd8[i]; callers HandleRemotePlaceExplosive, CZKit::Fire, HandleDelayedDetonate, SetProjectile	apache-proto-check-g7	2026-12-14
0x38e3f0	new	timer setter (+0xd8[i]); tags Timer1, Timer2	apache-proto-check-g7	2026-12-14
0x38e400	new	the tool paired SetDefaultSpecialAnim; sets the new %s_zoom_TT anim (+0x8c)	apache-proto-check-g7	2026-12-14
0x38e410	0x3392a0	CZWeapon::SetZoomedFireAnim: sampled; set from the %s_zoom anim in InitializeWeapons on both sides	apache-proto-check-g7	2026-12-14
0x38e420	new	the tool paired GetSpecialMaterialAnimName (equal bytes); getter of the %s_zoom_TT anim (+0x8c); caller CZKit::Fire	apache-proto-check-g7	2026-12-14
0x38e430	0x3392b0	CZWeapon::GetFireAnim(bool): zoomed/normal anim fields (+0x88/+0x84); callers agree	apache-proto-check-g7	2026-12-14
0x38e450	0x3392d0	CZWeapon::GetDefaultSpecialAnim: reads +0x90, the field SetDefaultSpecialAnim 0x38e510 writes; callers agree	apache-proto-check-g7	2026-12-14
0x38e490	0x339310	CZWeapon::GetFireAnimName: first name read in InitializeWeapons on both sides	apache-proto-check-g7	2026-12-14
0x38e4a0	0x339320	CZWeapon::GetSpecialMaterialAnim: sampled; indexes the +0x94 array allocated by AllocateSpecialMaterialAnimMem	apache-proto-check-g7	2026-12-14
0x38e4d0	0x339350	CZWeapon::SetSpecialMaterialAnim: missed pair; indexed store into the +0x94 array, last pair of calls in InitializeWeapons as in SOCOM 1	apache-proto-check-g7	2026-12-14
0x38e510	0x339380	CZWeapon::SetDefaultSpecialAnim: the tool paired a list_deleter constructor; writes +0x90 after the default-special name in InitializeWeapons	apache-proto-check-g7	2026-12-14
0x38e520	0x339390	CZWeapon::SetFireAnim: set after GetFireAnimName in InitializeWeapons on both sides	apache-proto-check-g7	2026-12-14
0x38e530	0x3393a0	CZWeapon::SetHitAnim: the tool paired SetSpecialMaterialAnim; indexed store into the +0x80 array allocated by AllocateHitAnimMem, after the hit-anim name	apache-proto-check-g7	2026-12-14
0x38e570	0x3393d0	CZWeapon::GetSpecialMaterialAnimName: the tool paired GetDefaultSpecialAnimName; +0xb4, read before the SetSpecialMaterialAnim pair	apache-proto-check-g7	2026-12-14
0x38e580	0x3393e0	CZWeapon::GetDefaultSpecialAnimName: the tool paired GetHitAnimName; +0xb0, read before SetDefaultSpecialAnim	apache-proto-check-g7	2026-12-14
0x38e590	0x3393f0	CZWeapon::GetHitAnimName: the tool paired BriefingRoomClone::CloneIndex (equal bytes); +0xa8, read before the SetHitAnim pair	apache-proto-check-g7	2026-12-14
0x38e800	0x339660	CZWeapon::IsLegalAmmo: caller 0x33a460 agrees; legal-ammo list +156 now +196	apache-proto-check-g7	2026-12-14
0x38e8c0	0x339750	CZWeapon::GetIconTextureName: caller InitializeWeapons agrees	apache-proto-check-g7	2026-12-14
0x38e8d0	0x339760	CZWeapon::GetModelName: callers zAnimFireWeaponTick and others agree	apache-proto-check-g7	2026-12-14
0x38e8e0	0x339770	CZWeapon::GetAssociatedGearName: callers agree	apache-proto-check-g7	2026-12-14
0x38e8f0	0x339780	CZWeapon::AddLegalAmmo: missed pair; same list insert (SOCOM 1 +156/+160, SOCOM 2 +196/+200); called by the per-weapon reader after the ammo is found or made	apache-proto-check-g7	2026-12-14
0x38e930	new	Gravity_Acceleration getter (+0x48)	apache-proto-check-g7	2026-12-14
0x38e940	0x3397d0	CZWeapon::GetMuzzleVelocity: the tool paired GetImpactRadius (equal bytes); +0x44 is SOCOM 1's +0x40 four later; callers match GetMuzzleVelocity's	apache-proto-check-g7	2026-12-14
0x38e950	0x3397e0	CZWeapon::GetImpactRadius: the tool paired GetMuzzleVelocity; +0x4c (SOCOM 1 +0x44, pushed by the new +0x48); callers HandleImpact, HandleDelayedDetonate	apache-proto-check-g7	2026-12-14
0x38e960	0x3397f0	CZWeapon::GetEffectiveRange: callers agree	apache-proto-check-g7	2026-12-14
0x38e970	0x339800	CZWeapon::GetMaxRange: callers agree	apache-proto-check-g7	2026-12-14
0x38e980	0x339820	CZWeapon::GetNumMags: callers agree	apache-proto-check-g7	2026-12-14
0x38e990	0x339830	CZWeapon::GetAmmoCapacity: callers agree	apache-proto-check-g7	2026-12-14
0x38e9a0	0x339840	CZWeapon::GetDescription: +0xc (SOCOM 1 +8); callers agree	apache-proto-check-g7	2026-12-14
0x38e9b0	new	the tool paired GetName; DisplayName getter (+8)	apache-proto-check-g7	2026-12-14
0x38e9c0	0x339850	CZWeapon::GetName: missed pair; +4; 7 of 7 callers shared (GetWeaponId, GetWeapon(name), ...)	apache-proto-check-g7	2026-12-14
0x38eb20	new	Gravity_Acceleration setter (+0x48); tag Gravity_Acceleration	apache-proto-check-g7	2026-12-14
0x38eb30	0x3399b0	CZWeapon::SetMuzzleVelocity: the tool paired SetImpactRadius (equal bytes); tag MuzzleVelocity	apache-proto-check-g7	2026-12-14
0x38eb40	0x3399c0	CZWeapon::SetImpactRadius: missed pair; tag ImpactRadius	apache-proto-check-g7	2026-12-14
0x38eb50	0x3399d0	CZWeapon::SetEffectiveRange: the tool paired SetMuzzleVelocity; tag EffectiveRange	apache-proto-check-g7	2026-12-14
0x38eb60	0x3399e0	CZWeapon::SetMaxRange: the tool paired SetEffectiveRange; tag MaxRange	apache-proto-check-g7	2026-12-14
0x38eb70	0x3399f0	CZWeapon::SetEncumbrance: the tool paired SetMaxRange; byte store +0x38 (SOCOM 1 +0x34); tag Encumbrance	apache-proto-check-g7	2026-12-14
0x38eb80	0x339a00	CZWeapon::SetSoundRadius: the tool paired SetEncumbrance; tag SoundRadius	apache-proto-check-g7	2026-12-14
0x38eb90	0x339a10	CZWeapon::SetNumMags: the tool paired SetSoundRadius; tag NumMags	apache-proto-check-g7	2026-12-14
0x38eba0	0x339a20	CZWeapon::SetAmmoCapacity: the tool paired SetNumMags; tag AmmoCapacity	apache-proto-check-g7	2026-12-14
0x38ebb0	0x339a30	CZWeapon::SetHasFireMode: tags BurstMode, SingleMode, AutoMode precede its calls on both sides	apache-proto-check-g7	2026-12-14
0x38ec00	new	MaxFireMode setter; tag MaxFireMode	apache-proto-check-g7	2026-12-14
0x38ec40	0x339a90	CZWeapon::SetDescription: missed pair; +0xc; tag Description	apache-proto-check-g7	2026-12-14
0x38ecb0	new	the tool paired SetDescription; DisplayName setter (+8); tag DisplayName	apache-proto-check-g7	2026-12-14
0x38ed90	new	ReloadDelayAfterShot accessor (+0x60)	apache-proto-check-g7	2026-12-14
0x38eda0	new	ReloadDelayAfterShot accessor (+0x60); tag ReloadDelayAfterShot	apache-proto-check-g7	2026-12-14
0x38edb0	new	ReloadDelay accessor (+0x5c)	apache-proto-check-g7	2026-12-14
0x38edc0	new	ReloadDelay accessor (+0x5c); tag ReloadDelay	apache-proto-check-g7	2026-12-14
0x38edd0	new	distance test against the WEAPON_GLOBAL floats 0x5d8cb4/0x5d8cb8; caller CZKit::Fire	apache-proto-check-g7	2026-12-14
0x38eef0	0x339e30	CZWeapon::Fire (virtual): slot +0xc of the CZWeapon and CZFTSWeapon vtables on both sides	apache-proto-check-g7	2026-12-14
0x38f390	new	large new function without calls; caller the new 0x1fc9b0	apache-proto-check-g7	2026-12-14
0x38f8a0	new	slot cost of an item (GetWeapon(EQUIP_ITEM) then the SlotCost getter); callers 0x1fd3d0, 0x1fd640, 0x1fd870, 0x281810	apache-proto-check-g7	2026-12-14
0x38f910	0x339fc0	CZWeapon::DestroyMarkList: caller 0x4b0f10 agrees	apache-proto-check-g7	2026-12-14
0x38f9e0	0x33a0b0	CZWeapon::CreateMarkList: caller 0x4b0b70 agrees	apache-proto-check-g7	2026-12-14
0x38fa50	0x33a130	CZWeapon::DestroyProjectileList: caller 0x4b0f10 agrees; calls ~CZProjectileList	apache-proto-check-g7	2026-12-14
0x38fae0	0x33a1c0	~CZWeapon: CZWeapon vtable slot on both sides; caller ~CZFTSWeapon agrees	apache-proto-check-g7	2026-12-14
0x38fd90	0x33a3d0	CZWeapon::CZWeapon: caller the CZFTSWeapon constructor agrees	apache-proto-check-g7	2026-12-14
0x38ff00	0x33a500	~RTArray<CDecal>: caller CZMarkList::UnInit agrees	apache-proto-check-g7	2026-12-14
0x390040	new	IgnoreExplosionDI setter (bit 1 of +0x28); tag IgnoreExplosionDI	apache-proto-check-g7	2026-12-14
0x390060	new	IgnoreExplosionDI getter (bit 1 of +0x28); caller SetProjectile	apache-proto-check-g7	2026-12-14
0x390080	new	Volitile setter (bit 0 of +0x28); tag Volitile	apache-proto-check-g7	2026-12-14
0x3900a0	new	Volitile getter (bit 0 of +0x28); caller 0x387f80	apache-proto-check-g7	2026-12-14
0x3900b0	new	AccelerationFactor setter (+0x24); tag AccelerationFactor	apache-proto-check-g7	2026-12-14
0x3900c0	new	AccelerationFactor getter (+0x24); caller CZProjectile::PreTick	apache-proto-check-g7	2026-12-14
0x3900d0	new	ProximityDistance getter (squared, +0x3c); caller HandleRemotePlaceExplosive	apache-proto-check-g7	2026-12-14
0x3900e0	new	ProximityDistance setter (stores the square at +0x3c); tag ProximityDistance	apache-proto-check-g7	2026-12-14
0x3900f0	new	blowback scale for a squared distance: 1 inside the falloff (+0x34), 0 past the end (+0x38), linear between; callers RemoteWeaponDamageVictim, HandleDamageNonExplosive	apache-proto-check-g7	2026-12-14
0x390160	new	Blowback setter (squared, +0x34[i]); tags Blowback_Falloff, Blowback_End	apache-proto-check-g7	2026-12-14
0x390180	new	NumProjectilesFired getter (+0x20); caller 0x2f6830	apache-proto-check-g7	2026-12-14
0x390190	new	NumProjectilesFired setter (+0x20); tag NumProjectilesFired	apache-proto-check-g7	2026-12-14
0x3901a0	0x33a620	CZAmmo::GetExplosionRadius: +0x1c (SOCOM 1 +0x18); callers agree	apache-proto-check-g7	2026-12-14
0x3901b0	0x33a630	CZAmmo::GetExplosionDamage: callers agree	apache-proto-check-g7	2026-12-14
0x3901c0	0x33a640	CZAmmo::GetArmorPierce: sampled; callers agree	apache-proto-check-g7	2026-12-14
0x3901d0	0x33a650	CZAmmo::GetImpactDamage: callers agree	apache-proto-check-g7	2026-12-14
0x3901f0	new	DisplayName getter (+4)	apache-proto-check-g7	2026-12-14
0x390200	0x33a670	CZAmmo::SetExplosionRadius: missed pair; tag Explosion_Radius	apache-proto-check-g7	2026-12-14
0x390210	0x33a680	CZAmmo::SetExplosionDamage: the tool paired SetExplosionRadius (equal bytes); tag and field order	apache-proto-check-g7	2026-12-14
0x390220	0x33a690	CZAmmo::SetArmorPierce: the tool paired SetExplosionDamage; tag and field order	apache-proto-check-g7	2026-12-14
0x390230	0x33a6a0	CZAmmo::SetStun: the tool paired SetArmorPierce; tag and field order	apache-proto-check-g7	2026-12-14
0x390240	0x33a6b0	CZAmmo::SetImpactDamage: the tool paired SetStun; +0xc; tag and field order	apache-proto-check-g7	2026-12-14
0x390290	0x33a700	CZAmmo::SetDescription: missed pair; +8; tag Description; SOCOM 1 SetDescription's shape	apache-proto-check-g7	2026-12-14
0x3902f0	new	the tool paired SetDescription; DisplayName setter (+4); tag DisplayName	apache-proto-check-g7	2026-12-14
0x3903b0	0x33a7c0	~CZAmmo: caller ~CZAmmoList agrees	apache-proto-check-g7	2026-12-14
0x390460	0x33a850	CZAmmo::CZAmmo: missed pair; called right after new in the ammo reader	apache-proto-check-g7	2026-12-14
0x3904d0	new	element i of the id vector; caller the new 0x288ed0	apache-proto-check-g7	2026-12-14
0x3904f0	new	size of the id vector (+4); caller 0x288ed0	apache-proto-check-g7	2026-12-14
0x390500	new	removes an id from the vector object 0x5d8c50; callers the CZProjectileList removals	apache-proto-check-g7	2026-12-14
0x3905c0	new	adds an id to 0x5d8c50; caller HandleRemotePlaceExplosive	apache-proto-check-g7	2026-12-14
0x390600	new	clears 0x5d8c50; caller CZWeapon::Close	apache-proto-check-g7	2026-12-14
0x3906a0	new	the tool paired ~CZWeaponList; destructor of the new vector<unsigned> object 0x5d8c50 (built by 0x390790), registered by the zwep_weapon initialiser	apache-proto-check-g7	2026-12-14
0x390790	new	initialises 0x5d8c50; called by the zwep_weapon initialiser	apache-proto-check-g7	2026-12-14
0x390840	new	CProjectileNodeEx destructor (slot of the vtable 0x555600, RTTI CProjectileNodeEx); calls 0x383f50	apache-proto-check-g7	2026-12-14
0x390870	new	sets +4 of the CProjectileNodeEx; caller the CZProjectile constructor	apache-proto-check-g7	2026-12-14
0x390880	new	CProjectileNodeEx constructor (stores the vtable 0x555600); caller the CZProjectile constructor	apache-proto-check-g7	2026-12-14
0x3908a0	new	static setter (gp -0x5f18); caller SetModelOrientation	apache-proto-check-g7	2026-12-14
0x3908b0	0x32f860	CFlyoutMachine::Tick: caller CZProjectileList::PreTick agrees; 7 of 7 calls common	apache-proto-check-g7	2026-12-14
0x390b90	0x32fb10	CFlyoutMachine::ReleaseFlyout: caller Tick agrees; 4 of 4 calls common	apache-proto-check-g7	2026-12-14
0x391070	0x32ffb0	CFlyoutMachine::ReleaseAllActive: caller CZWeapon::Close agrees	apache-proto-check-g7	2026-12-14
0x3911c0	0x330100	CFlyoutMachine::HookupReset: caller CZWeapon::Open agrees	apache-proto-check-g7	2026-12-14
0x391370	0x330270	~CFlyoutMachine: registered by the zwep_weapon initialiser on both sides	apache-proto-check-g7	2026-12-14
0x391450	0x330330	CFlyoutMachine::CFlyoutMachine: missed pair; the zwep_weapon initialiser builds the flyout machine with it on both sides	apache-proto-check-g7	2026-12-14
0x3914e0	0x3303d0	CFlyout::CFlyout: caller CFlyoutMachine::Init agrees	apache-proto-check-g7	2026-12-14
0x54eee0	new	initialiser of a new zAnim-side unit (0x37f100-0x380bd0): builds the 3-list object 0x5d8bb0 with 0x380b40 and registers 0x380bd0	apache-proto-check-g7	2026-12-14
0x54ef20	0x485d10	zwep_global initialiser: registers the callback list 0x5d8bf0 with ~CWepCallbackList 0x383ef0	apache-proto-check-g7	2026-12-14
0x54ef60	0x485d50	zwep_projectile initialiser: registers a model-pointer vector with its destructor 0x266f50 on both sides; SOCOM 1's CSTable is gone	apache-proto-check-g7	2026-12-14
0x54efa0	0x485dd0	zwep_weapon initialiser: registers the weapon list with ~CZWeaponList, the flyout machine and the decal-set vector; SOCOM 1's CSTable is gone	apache-proto-check-g7	2026-12-14
0x54f060	0x485ea0	zwep_ammo initialiser: registers the ammo list 0x5d8cd0 with ~CZAmmoList 0x382790	apache-proto-check-g7	2026-12-14
removed	0x32eb20	CZFTSWeapon::IsGrenadeLauncherGrenade: removed; its set {176..179} is case 1 of the new kind switch 0x383110, reached through 0x2fb380	apache-proto-check-g7	2026-12-14
removed	0x32ec60	CZFTSWeapon::GetZoommode: removed; its caller UpdateViewCone (SOCOM 2 0x300390) no longer calls it	apache-proto-check-g7	2026-12-14
removed	0x32ef00	CTargetMods::GetTarget_DilateUponMovementSqrt: removed; its only caller CZSealBody::Recoil (SOCOM 2 0x2b8550) no longer calls it	apache-proto-check-g7	2026-12-14
removed	0x32f2f0	compressed_pair second(): removed; inlined by the newer library	apache-proto-check-g7	2026-12-14
removed	0x32f6c0	compressed_pair first(): removed; inlined by the newer library	apache-proto-check-g7	2026-12-14
removed	0x32f6d0	compressed_pair second(): removed; inlined by the newer library	apache-proto-check-g7	2026-12-14
removed	0x32f6e0	compressed_pair constructor: removed; inlined by the newer library	apache-proto-check-g7	2026-12-14
removed	0x32f830	__list_deleter generic_iterator constructor: removed; inlined by the newer library	apache-proto-check-g7	2026-12-14
removed	0x32f840	__list_deleter constructor: removed; inlined by the newer library	apache-proto-check-g7	2026-12-14
removed	0x32f850	__list_deleter::tail: removed; inlined by the newer library	apache-proto-check-g7	2026-12-14
removed	0x330b90	CZProjectile::SetAnimInstance: removed; its only call (CZKit::Fire) is gone and nothing stores +0x30 there	apache-proto-check-g7	2026-12-14
removed	0x331250	CZProjectile::GetExplosionDamage: removed; its caller CZSealBody::DamageHead is gone	apache-proto-check-g7	2026-12-14
removed	0x332040	CZProjectile::HandleShotgunImpact: removed; no SOCOM 2 caller of HandleIntersections or PostTick calls a replacement	apache-proto-check-g7	2026-12-14
removed	0x3326a0	CZProjectile::DoHit: removed; PostTick now calls HandleBounce and HandleImpact itself	apache-proto-check-g7	2026-12-14
removed	0x333d30	CZProjectile::FireValidityCheck: removed; its caller Fire(CZProjectile&) is gone; SetProjectile calls the grenade-state functions itself	apache-proto-check-g7	2026-12-14
removed	0x3351e0	CZProjectileList::FindLastUsed: removed; none of its four callers (RemoveProjectile, PostTick, both Clear) calls it in SOCOM 2	apache-proto-check-g7	2026-12-14
removed	0x335230	CZProjectileList::FreeIdx: removed; NetRemoveProjectile no longer calls it (the free-slot bookkeeping is gone)	apache-proto-check-g7	2026-12-14
removed	0x337450	CZWeapon::AI_PARAMS::SetDefaults: removed; the per-type defaults are replaced by ai_params read from the file (0x38c3f0)	apache-proto-check-g7	2026-12-14
removed	0x338a20	CZWeapon::GetWeaponVUIName: removed; item-to-name switch (Frag, ...) whose caller OrdersMenu::SetupTuples is gone	apache-proto-check-g7	2026-12-14
removed	0x338b50	CZWeapon::GetWeaponUIName: removed; its caller OrdersMenu::RefreshContext is gone	apache-proto-check-g7	2026-12-14
removed	0x339810	CZWeapon::GetEncumbrance: removed; its caller CZKit::GetTotalEnc is gone and no getter of +0x38 exists	apache-proto-check-g7	2026-12-14
removed	0x339b70	CZWeapon::Fire(CZProjectile&): removed; its caller zAnimFireWeaponTick now calls Fire through vtable slot +0xc	apache-proto-check-g7	2026-12-14
removed	0x339c80	CZWeapon::Fire(CNode*, CZWeapon*, ...): removed; its caller CTurret::Fire now calls Fire through vtable slot +0xc	apache-proto-check-g7	2026-12-14
removed	0x485cd0	zwep_explosive initialiser: registers only a CSTable; the zWeapon CSTables are gone in SOCOM 2	apache-proto-check-g7	2026-12-14
```

## New and removed

- **New.** 83 of the 101 new rows stay new. The SOCOM 2 sides of 18 wrong pairs are new as well
  (14 in the list, 4 outside). By kind:
  - The reader split: 0x38a730, 0x38b870, the static setter 0x38c260 and the AI-parameter reader
    0x38c3f0.
  - Accessors of the new fields:
    - `CZWeapon`: 0x38e160..0x38e1d0, 0x38e3a0, 0x38e3f0, 0x38e400, 0x38e420, 0x38e930, 0x38e9b0,
      0x38eb20, 0x38ec00, 0x38ecb0, 0x38ed90..0x38edc0, 0x38c210..0x38c320;
    - `CZAmmo`: 0x390040..0x390190, 0x3901f0, 0x3902f0;
    - `CZFTSWeapon`: 0x382f40, 0x382f50.
  - The ID-type tests 0x3830a0..0x383290, 0x383110, 0x38de10, 0x38def0, 0x38df00, 0x38df10, and the
    launcher helpers 0x3832c0, 0x383400.
  - The new objects: the id list 0x3904d0..0x390790 and 0x3906a0; `CProjectileNodeEx` 0x390840,
    0x390870, 0x390880; 0x383f50; 0x3908a0.
  - Projectile steps: 0x3845d0, 0x384650, 0x384fd0, 0x3856d0, 0x3856f0, 0x388500, 0x389500.
  - Library helpers: 0x383e50, 0x383ed0, 0x383ee0, 0x38a0f0..0x38a140, 0x38cc80..0x38ccd0.
  - Others: 0x3821d0, 0x382410, 0x382f10, 0x38c510, 0x38d930, 0x38edd0, 0x38f390, 0x38f8a0,
    0x286f50, 0x2fba60, 0x54eee0.

  All 10 unplaced rows (0x3904d0, 0x3904f0, 0x390500, 0x3905c0, 0x390600, 0x390790, 0x390840,
  0x390870, 0x390880, 0x3908a0) belong to zWeapon. The id-list functions serve the zwep_weapon
  initialiser's object 0x5d8c50, and the `CProjectileNodeEx` functions and 0x3908a0 serve
  `CZProjectile`.
- **Removed.** 18 of the 28 removed rows stay removed. The SOCOM 1 sides of 6 wrong pairs are
  removed as well (`GetWeaponVUIName`, `IsGrenadeLauncherGrenade`, `SetAnimInstance`, zwep_explosive's
  initialiser, and the two list helpers 0x32f830, 0x32f850). By kind:
  - The library helpers inlined by the newer MSL: seven rows, 0x32f2f0..0x32f850.
  - Gone with their callers:
    - `GetZoommode`;
    - `GetTarget_DilateUponMovementSqrt`;
    - `GetEncumbrance` (`CZKit::GetTotalEnc`);
    - `GetWeaponVUIName` and `GetWeaponUIName` (`OrdersMenu`);
    - `CZProjectile::GetExplosionDamage` (`DamageHead`);
    - `SetAnimInstance`;
    - both `Fire` overloads.
  - Folded into their callers: `DoHit`, `HandleShotgunImpact`, `FireValidityCheck`, `FreeIdx`,
    `FindLastUsed`.
  - Replaced by data: `AI_PARAMS::SetDefaults`.
  - `IsGrenadeLauncherGrenade`: its set is case 1 of the new switch 0x383110.
  - zwep_explosive's initialiser.
- **Missed pairs (18 new, 10 removed rows).**
  - Weapon list: `GetWeaponByIndex` 0x382220, `GetWeaponId` 0x382330, `~CZWeaponList` 0x382460.
  - `CZFTSWeapon`: `IsGrenadeLauncherAmmo` 0x383310, `AddZoommode` 0x383460.
  - `CZWeapon`:
    - `IsPrimary` 0x38de70, `SetReloadSoundName` 0x38e240, `SetSpecialMaterialAnim` 0x38e4d0;
    - `AddLegalAmmo` 0x38e8f0, `GetName` 0x38e9c0, `SetImpactRadius` 0x38eb40, `SetDescription`
      0x38ec40.
  - `CZAmmo`: `SetExplosionRadius` 0x390200, `SetDescription` 0x390290, the constructor 0x390460.
  - Others:
    - `CZAmmoPickupInstance::ClearEntry` 0x38bdf0;
    - `CFlyoutMachine`'s constructor 0x391450;
    - `PreFireProjectile` 0x387f80 (likely, see below).

  On the removed side:
  - 6 pair with new rows above: `GetWeaponByIndex`, `AddZoommode`, `PreFireProjectile`,
    `AddLegalAmmo`, the `CZAmmo` constructor, `CFlyoutMachine`'s constructor;
  - `SetHitAnim`, `SetAmmoCapacity` and `CZAmmo::SetImpactDamage` pair with rows the tool had paired
    one field off (0x38e530, 0x38eba0, 0x390240);
  - `GetWeapon(const char*)` pairs with the unsure 0x382360.

## Still unsure

- 0x387f80 as `CZProjectile::PreFireProjectile` (0x333de0). The pair is a best guess from the code,
  flagged in its basis line. It makes the same direct/indirect DI choice on byte +9 and the same
  flag updates on +5/+6. It is the only caller of both DI getters besides `BlastLOSTest`. But its
  only caller is `SetProjectile`, and it does more (fire anim, node ex). If it is a new helper,
  `PreFireProjectile` is removed.

## Findings outside these lists

These rows belong to other modules in the map, or lie at or above the line, outside the list. The
lines for 0x28a900, 0x38df00, 0x383370, 0x38e590, 0x38e1b0, 0x38e510, 0x266f50, 0x38ecb0 and
0x3902f0 are in the settled block.

- **zSeal `CSealStats` counters are halfwords in SOCOM 2.** `CZKit::Fire` calls them as follows:
  - after `IsPrimary`, 0x28a920 (`IncrPrimaryRoundsFired`, confirmed);
  - after the secondary test, 0x28a900 = `IncrSecondaryRoundsFired` 0x252ee0. The tool has
    `IncrGrenadesUsed`.
  - after the item == 121 test, 0x28a940 = `IncrGrenadesUsed` 0x252f00. The tool has
    `SetAnimInstance`.

  0x38df00 (the tool's `IncrSecondaryRoundsFired`) is the static secondary test. The zSeal checker
  should look again at the `IncrTimesSeen` pair 0x28a960 and the new 0x28a980.
- **0x383370 is `IsGrenadeLauncherWeapon`, not `CZKit::unwrap` 0x2b45e0.** SOCOM 1's `unwrap`
  callers no longer call anything for it in SOCOM 2 (inlined?). 0x2fc370 has its shape (0.762),
  but its only caller is the new 0x4dbea0. Left to zSeal.
- **Equal bytes in other modules.**
  - 0x38e590 is `CZWeapon::GetHitAnimName`, not zNetwork `BriefingRoomClone::CloneIndex` 0x34b830.
  - 0x38e1b0 is the Damage_Modifier getter, not zUI `CListItemStringTypeImpl::GetTrans` 0x3b16d0.
  - 0x38e510 is `SetDefaultSpecialAnim`, not the database `list_deleter` constructor 0x172d20.

  Those three SOCOM 1 rows need other partners.
- **0x266f50 = `~vector<CModel*>` 0x2340b0** (zNode). Both are registered by the zwep_projectile
  initialiser.
- **0x3847f0 is not `CAiCone::ContainsPoint` 0x2734c0.** `GetDamage` used to build a `CAiCone` on
  the stack and call `ContainsPoint`. It now calls 0x3847f0, a blast-cone test (explosion radius,
  `tan`). SOCOM 1's other six callers (AI) no longer share one callee, so the zAI checker should
  find `ContainsPoint`. The line is not in the block.
- **At or above 0.70, outside the list.** All 37 committed deviating pairs were cross-checked; 35 are
  right. The four anim-name setters (0x38e640 +0xb4, 0x38e6b0 +0xb0, 0x38e720 +0xac,
  0x38e790 +0xa8) confirm the anim-name getter corrections above, field by field.

## Open points

- 0x387f80 as `PreFireProjectile` (see [Still unsure](#still-unsure)).
- The owner file of the block after zwep_ammo: the id list and `CProjectileNodeEx` (0x3904d0..0x3908a0)
  and the `CFlyoutMachine` code (0x3908b0..0x3914e0, `zwep_projectile.cpp` in the map, after
  SOCOM 1). 0x383f50, used only by `CProjectileNodeEx`'s destructor, ends zwep_global's range.
- 0x38f390 (1296 bytes, no calls, called by the new 0x1fc9b0) is new but not identified.
- The new unit 0x37f100..0x380bd0 (initialiser 0x54eee0, the 3-list object 0x5d8bb0) is not zWeapon.
  Its users are `CMission`, `CCoreState::Tick` and the zAnim command code.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 26 | 16 | 10 (0x38e420, 0x38e940, 0x38eb30, 0x38eb50, 0x38eb60, 0x38eba0, 0x390210, 0x390220, 0x390230, 0x390240: equal bytes of the neighbouring field's accessor) |
| deviating | 158 | 148 | 10 (0x38df10, 0x38e400, 0x38e530, 0x38e570, 0x38e580, 0x38e950, 0x38e9b0, 0x38eb70, 0x38eb80, 0x38eb90) |
| unsure | 17 | 5 | 12 (0x286f50, 0x28a940, 0x2fba60, 0x382360, 0x3832c0, 0x383400, 0x383ed0, 0x383ee0, 0x38d930, 0x38e1d0, 0x3906a0, 0x54eee0) |
| new | 101 | 83 | 18 missed pairs |
| removed | 28 | 18 | 10 missed pairs |

The five right unsure rows: the `PlacedExplosive` constructor, `SetDecalSetName`,
`CFlyoutMachine::Tick` and `ReleaseFlyout`, and the zwep_ammo initialiser.

- Sample: 15 sampled rows (13 below the line, 2 above), 14 right, 1 wrong. The wrong one is
  0x38e530 at 0.643, which is `SetHitAnim`; the tool has it as `SetSpecialMaterialAnim`.
- Cross-check: 291 committed pairs of the module were compared by callers, loaded addresses and calls
  through the map.
  - 123 agree, 121 agree in part, 47 differ.
  - 34 are wrong: 6 that agree, 10 that agree in part, and 18 that differ.
  - 29 of those that differ are right. Their setters are now called by the new per-weapon reader
    rather than `Read`, or their callers moved (the DI getters to 0x387f80).
- What the tool got wrong most:
  - **Runs of one-instruction accessors over a structure that gained a field.** The tool pairs by
    bytes and position, so each pair lands one field off. That covers 22 of the 34 wrong pairs:
    `CZWeapon` and `CZAmmo` getters and setters, the anim accessors, and the name and display-name
    pairs. "exact" does not mean right there: 10 of 26 exact rows are wrong.
  - **A new function paired with a removed or moved one of a similar role or shape** (the other 12).
    - a new object's destructor (0x3906a0) and a new unit's initialiser (0x54eee0);
    - the newer library's begin/end (0x383ed0, 0x383ee0);
    - the new ID-type and launcher tests (0x38df10, 0x3832c0, 0x383400, 0x2fba60);
    - `GetWeapon(const char*)` as `GetWeaponId`;
    - 0x38d930, 0x286f50, and the zSeal counter 0x28a940.
  - **Same-shaped functions in other modules**, outside the list: zUI and zNetwork accessors with
    equal bytes, the database `list_deleter` constructor, the zSeal counters, and
    `CAiCone::ContainsPoint`.
- What the tool missed:
  - pairs that registrations show (`~CZWeaponList`, `CFlyoutMachine`'s constructor,
    `~vector<CModel*>`);
  - pairs that call places show when the item became a type (`IsPrimary`, the grenade-launcher
    tests);
  - setters that only the reader tags tell apart.
