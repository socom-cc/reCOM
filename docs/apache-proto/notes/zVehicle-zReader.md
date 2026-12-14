# Stage 2: the game modules zVehicle and zReader (2026-12-14)

Lists `gamez/zVehicle` and `gamez/zReader`, each unsplit (list a), made with
`python tools/release/compare.py --lane apache-proto --lists <module> --split 1` (sheets with
`--sheet <module> --list a`) at HEAD c2c31415. The pairing is the lane's map (`compare.py --lane
apache-proto`, see `comparison-start.md`). Checked by `apache-proto-check-g5`, who did not write the
tool. Rows as the map has them:

| module | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| zVehicle | 3 | 24 (19 `below-line`) | 13 | 39 | 19 | 96 uncertain (4 of them unplaced new rows placed in the list), 15 sampled of 22 |
| zReader | 2 | 56 (48 `below-line`) | 8 | 59 | 36 | 195 uncertain (41 of them unplaced new rows placed in the list), 15 sampled of 52 |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g5/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- call lists were compared through the map;
- vtables were read slot by slot, with RTTI names (vtable +0 to typeinfo to name);
- the static initialisers' registered (object, destructor) pairs were traced;
- the stored node type bytes were read at the call sites.

Ghidra was not needed. Every committed pair of the two modules was cross-checked, not only the
sample.

## What changed between SOCOM 1 and SOCOM 2

- **zVehicle.** `CTurret` was reworked into a turret that a person can man and aim:
  - `CTurretDef::Parse` reads new tags (MANUAL, AUTOSCAN, MOUNTABLE_RANGE/ANGLE, THERMAL), and
    `CTurretDef` grew to 412 bytes;
  - seal AI aims a turret through new helpers (0x3e29f0, 0x3e2c90), and new scope and thermal-scope
    views exist (0x3e3ce0..0x3e3e60);
  - target logic moved out of `Tick` into helpers, and `PostTick` now runs `AcquireTarget`;
  - turrets sit on a global list (0x5df8c0) that the destructor maintains.

  `CEntity` lost one tick slot and gained new slots, which `CTurret` overrides. A new `CVehicle`
  entity class (vtable 0x555690, RTTI "CVehicle") is modelled on `CTurret`. `CVehicleRdrEntry`
  gained a second (respawn) start list:
  - the entry is 0x160 bytes, was 0x10c;
  - `GetStart` was replaced by two queries;
  - the start-list reader was split out of `Load`;
  - the default and copy constructors are now out of line, while `operator=` and the `AI_PARAMS`
    helpers are inlined.
- **zReader.** The same reader API, recompiled around a new node layout. A node is 8 bytes: type
  byte, flag byte, 16-bit count, value; an array no longer keeps its length in its first element.
  That brought small out-of-line accessors (type 0x271dd0, count 0x271490, element 0x2714c0,
  IsString 0x2714b0) and a node-array allocator in a unit SOCOM 2 names `zrdr_util.cpp`
  (0x27a950, beside `zrdr_freearray`).
  - **The resolver was redone.** `CRdrFile::Resolve(bool)` (0x271900) now picks one of two
    recursive passes: `_resolveB` (0x271a30, adds the base) or `_resolveA` (0x271b50, subtracts
    it). It also sets a resolved bit. A new 0x2715b0, split out of `Load`, builds the `CRdrFile`.
  - **Pack** gained a pre-pass that frees duplicate subtrees (0x279c40, a guess) and a pointer set.
  - **The preprocessor.** SOCOM 1's per-token preprocessor and its `CBufferIO` file stack are gone.
    One pass over the whole text, built on `std::string` (0x274ce0), replaces them; it adds
    `#define`/`#undef` and `;; RDR_INCLUDE:` markers. It reads through a new stream class `CRdrIO`
    derived from `CBufferIO`.
  - **The editor.** Its adders became push / add-node / pop wrappers, with a new float-node adder.
    The text writer `_zrdr::Write` / `_OutputASCII` is gone.

## The 0.70 line

The deviating pairs of the two modules, every one checked (callers, calls, vtable slots,
registrations):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 27 (zVehicle 5, zReader 22) | 26 | 1 (0x271900, `_resolveB` for `Resolve`) |
| 0.30 to 0.50 | 22 (zVehicle 3, zReader 19) | 22 | 0 |
| 0.50 to 0.70 | 18 (zVehicle 11, zReader 7) | 15 (1 left unsure: 0x2795c0) | 2 (0x1bca60 at 0.500, 0x3e65b0 at 0.655) |
| 0.70 and above, sampled | 7 (zVehicle 4, zReader 3) | 7 | 0 |
| 0.70 and above, all (cross-check) | 13 (zVehicle 5, zReader 8) | 12 | 1 (0x54bbb0 at 0.739) |

Low similarity measured the compiler change, not identity. The lowest right pair is
`_zrdr::DeleteChildren` at 0.116, and 26 of 27 pairs below 0.30 are right. The wrong deviating
pairs are of three kinds:

- a one-instruction accessor paired with another one of the same shape (0x1bca60);
- a destructor of a new object of the same shape (0x3e65b0);
- the redone resolver (0x271900);
- a static initialiser of another unit (0x54bbb0).

The tool's errors gather outside the deviating class:

- `unsure`: 21 rows, 12 wrong;
- `new` and `removed`: 29 missed pairs, mostly `CTurret`'s virtuals, found by their vtable slots.

## Checked rows

Every uncertain row of both lists has its verdict and reason in [Settled pairs](#settled-pairs).
Confirmed pairs give the callers that agree through the map, the paired calls both sides share, or
the vtable slot or registration. "Missed pair" marks a new or removed row that pairs with another
row. A split row is written as a `new` line and a `removed` line.

The sampled deviating rows:

- **zVehicle (15).** 0x1bca60 (wrong), 0x1d1120, 0x1d1160, 0x1d11a0, 0x1d12f0, 0x1d1a80, 0x1d1ad0,
  0x1d2160, 0x1d2520, 0x1d2750, 0x3e3010, 0x3e3300, 0x3e6330, 0x3e65b0 (wrong), 0x54f170.
  13 confirmed.
- **zReader (15).** 0x270e80, 0x2710f0, 0x271330, 0x271430, 0x271de0, 0x272060, 0x272270, 0x272ab0,
  0x273f30, 0x274160, 0x276bb0, 0x278040, 0x2782d0, 0x2795c0 (left unsure, see below), 0x279b50.
  14 confirmed.

The `CTurret` slots used below are read from the vtable at 0x555620 (RTTI "CTurret"):

- +8 destructor;
- +0x14 PreTick, +0x18 Tick, +0x1c the inherited PrePostTick, +0x20 PostTick;
- +0x28 ComputeNextPosition;
- new overrides at +0xc, +0x48, +0x4c, +0x5c, +0x60, +0x64.

SOCOM 2's `CEntity` (0x553aa0) added a slot at +0xc and dropped `PostPreTick`.

## Settled pairs

```
release	prototype	basis	checker	date
0x1d0e70	0x1a2be0	CVehicleRdrEntry::GetStartMatrix: caller 0x2d3c60 agrees; 5 of 5 paired calls common	apache-proto-check-g5	2026-12-14
0x1d1120	0x1a2d30	CVehicleRdrEntry::GetStartDir: caller 0x22b0c0 agrees; the start index is now bits of +0x15c, the array at +0x74	apache-proto-check-g5	2026-12-14
0x1d1160	0x1a2d70	CVehicleRdrEntry::GetStartPos: caller 0x22b0c0 agrees; same index and array	apache-proto-check-g5	2026-12-14
0x1d11a0	0x1a2de0	CVehicleRdrEntry::Randomize: callers 0x22b0c0 and DoRespawn agree	apache-proto-check-g5	2026-12-14
0x1d12f0	0x1a2e60	CVehicleRdrEntry::SetCharacterName: sampled; callers and calls agree	apache-proto-check-g5	2026-12-14
0x1d14d0	0x1a2e90	CVehicleRdr::Load: caller Open agrees; 17 of 31 paired calls common; the start lists are now read by 0x1d1bc0	apache-proto-check-g5	2026-12-14
0x1d1880	0x1a3710	CVehicleRdr::GetEntryByName: callers agree	apache-proto-check-g5	2026-12-14
0x1d1950	0x1a37a0	CVehicleRdr::Open: callers agree; zrdr_read, Load, zrdr_free in order	apache-proto-check-g5	2026-12-14
0x1d1a80	0x1a3800	CVehicleRdr::Close: sampled; swap, clear and the vector_deleter destructor at the same places	apache-proto-check-g5	2026-12-14
0x1d1ad0	0x1a5340	__vector_deleter<CVehicleRdrEntry>::~__vector_deleter: Close's call place +0x34	apache-proto-check-g5	2026-12-14
0x1d1b30	0x1a3850	swap<CVehicleRdrEntry>: Close's call place +0x28	apache-proto-check-g5	2026-12-14
0x1d1ba0	0x1a38d0	CVehicleRdr::CVehicleRdr: missed pair; called right after new in CMission::Init at SOCOM 1's place; the compressed_pair constructor is inlined	apache-proto-check-g5	2026-12-14
0x1d2160	0x1a3be0	AI_PARAMS::Parse: sampled; callers and calls agree	apache-proto-check-g5	2026-12-14
0x1d2440	0x1a3e50	__vector_imp<CVehicleRdrEntry>::resize: insert and erase in order; its caller moved from Load to Open	apache-proto-check-g5	2026-12-14
0x1d2520	0x1a3ff0	_saturate<unsigned>: sampled; its caller moved from Load into the new start-list reader 0x1d1bc0	apache-proto-check-g5	2026-12-14
0x1d2570	0x1a4040	__vector_imp<CVehicleRdrEntry>::erase: only caller resize on both sides	apache-proto-check-g5	2026-12-14
0x1d2750	0x1a42a0	__vector_imp<CVehicleRdrEntry>::insert: caller resize; each copy construction is now placement new plus 0x1d2e60	apache-proto-check-g5	2026-12-14
0x1d3160	0x1a52e0	__vector_deleter<CVehicleRdrEntry>::clear: missed pair (the tool has 0x1d3160 as zTwoD's first); stores zero at +4; Close's first clear place, and its second through the stub 0x1d1b70	apache-proto-check-g5	2026-12-14
0x1bca60	new	operator new(size_t, void*), placement (returns a1): 16 callers, each right before a copy construction; the tool's pair with compressed_pair::first (returns a0) is wrong	apache-proto-check-g5	2026-12-14
removed	0x1a51b0	compressed_pair<allocator<CVehicleRdrEntry>,...>::first: inlined	apache-proto-check-g5	2026-12-14
0x1d10a0	new	direction of the current entry of the second (respawn) start list (+0xdc + 20*i); caller DoRespawn	apache-proto-check-g5	2026-12-14
0x1d10e0	new	name of the current entry of the second start list (count +0xc8, entries +0xcc, index bits of +0x15d); caller DoRespawn; the tool's pair with GetStart is wrong	apache-proto-check-g5	2026-12-14
removed	0x1a2da0	CVehicleRdrEntry::GetStart: DoRespawn now calls 0x1d10e0 and 0x1d10a0, with no index or out arguments	apache-proto-check-g5	2026-12-14
0x1d1330	new	CVehicleRdrEntry default constructor, out of line (guess): two 4-entry start arrays, AI_PARAMS defaults inline at +0x11c, bitfield word +0x15c; the entry is now 0x160 bytes (was 0x10c)	apache-proto-check-g5	2026-12-14
0x1d1b70	new	stub `j 0x1d3160` at Close's second clear place	apache-proto-check-g5	2026-12-14
0x1d1bc0	new	start-list reader split out of Load (count saturated by _saturate<unsigned>, names by strncpy); Load calls it twice	apache-proto-check-g5	2026-12-14
0x1d1d60	new	byte-identical twin of ParseTeamBlock 0x22bc50 (team bitmask 1<<n from a reader array); callers CTurretDef::Parse, CTRegion::Parse, CNodeAction::Open, zAnimLoadObjectBlendMode	apache-proto-check-g5	2026-12-14
0x1d1e40	new	blends cos 10 deg and cos 2 deg, held in local statics, by the value at +0x34; caller turret 0x3e2120; the tool's pair with the CVehicleRdr constructor is wrong	apache-proto-check-g5	2026-12-14
0x1d2e60	new	CVehicleRdrEntry copy constructor, out of line (member-wise, no return value); insert's six construction places after placement new; the tool's pair with operator= is wrong	apache-proto-check-g5	2026-12-14
removed	0x1a41a0	CVehicleRdrEntry::operator=: inlined into erase and insert	apache-proto-check-g5	2026-12-14
removed	0x1a51c0	compressed_pair swap: inlined into insert	apache-proto-check-g5	2026-12-14
removed	0x1a51e0	AI_PARAMS copy constructor: inlined into 0x1d2e60	apache-proto-check-g5	2026-12-14
removed	0x1a5260	AI_PARAMS::AI_PARAMS(): inlined into 0x1d1330 (+0x11c) and the CTurretDef constructor	apache-proto-check-g5	2026-12-14
removed	0x1a3910	compressed_pair constructor: inlined into 0x1d1ba0	apache-proto-check-g5	2026-12-14
0x3e1fa0	0x396dc0	CTurret::SetTarget: called by AcquireTarget on both sides; the same calls plus one IsTargetValid	apache-proto-check-g5	2026-12-14
0x3e23b0	0x396e70	CTurret::AcquireTarget: missed pair; the only caller of SetTarget on each side; IsTargetValid, target-age test, SetTarget, UpdateTarget; now called from PostTick	apache-proto-check-g5	2026-12-14
0x3e25c0	0x397280	CTurret::Rotate: missed pair; Tick's first call; IsTargetValid, Sub, Normalize; the matrix part moved to 0x3e29f0	apache-proto-check-g5	2026-12-14
0x3e2de0	0x3976a0	CTurret::Fire: only caller Tick; 6 of 6 calls in order	apache-proto-check-g5	2026-12-14
0x3e3010	0x397880	CTurret::SampleDynamics: callers PreTick and the constructor; 9 of 9 calls	apache-proto-check-g5	2026-12-14
0x3e32f0	0x3979e0	CTurret::ComputeNextPosition: equal bytes, confirmed by CTurret's vtable slot +0x28	apache-proto-check-g5	2026-12-14
0x3e3300	0x397a00	CTurret::GetPosW: sampled; callers agree	apache-proto-check-g5	2026-12-14
0x3e3320	0x3979f0	CTurret::PostTick: missed pair; vtable slot +0x20; empty in SOCOM 1, now runs AcquireTarget	apache-proto-check-g5	2026-12-14
0x3e33a0	0x397a20	CTurret::Tick: missed pair; vtable slot +0x18; first call Rotate, last Fire	apache-proto-check-g5	2026-12-14
0x3e3560	0x397e60	CTurret::PreTick: missed pair; vtable slot +0x14; calls SampleDynamics and 0x3e29a0	apache-proto-check-g5	2026-12-14
0x3e3730	0x398130	CTurret::ScanForTurretDefinitionHookups: PrefixMatch, new, constructor, CreateEntity; caller LoadTurrets	apache-proto-check-g5	2026-12-14
0x3e3900	0x398250	CTurret::Init(zdb::CNode*, const CTurretDef&): missed pair; at Init's call place in the constructor; SetTeamMask, JoinTeam, GetWeapon, GetAmmo (now by enum), "scope"/"thermal_scope"	apache-proto-check-g5	2026-12-14
0x3e3fe0	0x396d60	CTurret::~CTurret: missed pair; vtable slot +8; also takes the turret off the list 0x5df8c0 and empties it with the last turret	apache-proto-check-g5	2026-12-14
0x3e4180	0x398670	CTurret::CTurret: stores vtable 0x555620 (RTTI "CTurret"); CEntity constructor, rand, Rfloat, CAiTarget constructor, unit matrices, Init 0x3e3900 in order	apache-proto-check-g5	2026-12-14
0x3e4630	0x398a80	CTurret::LoadTurrets: missed pair; calls Scan twice; caller LoadVehicles	apache-proto-check-g5	2026-12-14
0x3e47b0	0x398b10	CTurret::Init(const char*, const char*): missed pair; zrdr_read, "TURRET", resize, Parse, zrdr_free; reached through the new wrapper 0x3e4790	apache-proto-check-g5	2026-12-14
0x3e4940	0x398cb0	CTurretDefVector::PrefixMatch: called by Scan; its twin 0x3e7ba0 serves CVehicle	apache-proto-check-g5	2026-12-14
0x3e4a20	0x398d80	CTurretDef::Parse: the same tag strings plus MANUAL, AUTOSCAN, MOUNTABLE_RANGE/ANGLE, THERMAL; caller 0x3e47b0	apache-proto-check-g5	2026-12-14
0x3e52d0	0x3994f0	CTurretDef::CTurretDef: caller resize; the same AI defaults	apache-proto-check-g5	2026-12-14
0x3e5580	0x399710	__vector_imp<CTurretDef>::resize: missed pair; constructor, insert, erase in order	apache-proto-check-g5	2026-12-14
0x3e56a0	0x3997d0	__vector_imp<CTurretDef>::erase: missed pair; at resize's call place	apache-proto-check-g5	2026-12-14
0x3e5a10	0x399b00	__vector_imp<CTurretDef>::insert: caller resize; "Memory allocation failure"; copy constructor at six places; CTurretDef is now 412 bytes	apache-proto-check-g5	2026-12-14
0x3e6330	0x399ff0	CTurretDef copy constructor: sampled; at insert's places	apache-proto-check-g5	2026-12-14
0x3e6630	0x39a2c0	CTurretDefVector::~CTurretDefVector: missed pair; the veh_turret static initialiser registers the def vector 0x5df8a0 with it (the tool has 0x3e6630 as st_load's ~CE3MissionPlayers)	apache-proto-check-g5	2026-12-14
0x54f170	0x4864c0	__sinit_veh_turret.cpp: registers the def vector (0x5df8a0, was 0x5731a8) as before, plus a CSTable 0x5df870 (destructor 0x368160) and the turret list 0x5df8c0	apache-proto-check-g5	2026-12-14
0x3e65b0	new	destructor of the new turret list 0x5df8c0 (registered by the static initialiser); the tool's pair with ~CTurretDefVector is wrong	apache-proto-check-g5	2026-12-14
0x3e4160	new	constructor of the temporary turret-list vector in ~CTurret; the tool's exact pair with 0x398af0 is wrong	apache-proto-check-g5	2026-12-14
removed	0x398af0	__vector_deleter<CTurretDef> constructor: inlined into the static initialiser	apache-proto-check-g5	2026-12-14
0x3e7390	new	CVehicle's Init (guess; "healthy"), called by the CVehicle constructor 0x3e76d0 (vtable 0x555690, RTTI "CVehicle"); the tool's pair with CTurret::Init is wrong	apache-proto-check-g5	2026-12-14
0x4c0910	new	reads hud.rdr in data/common (TacMap Polygons/Lines, EventPopups, PopupDefinitions, HelpWindowsEnabled); caller CMission::Init right after hudInit; the tool's pair with CTurret::Init is wrong	apache-proto-check-g5	2026-12-14
0x4d10f0	new	TacMap element parser ("Type", "Color", "Opacity", "Width"); caller 0x4c0910; the tool's pair with resize<CTurretDef> is wrong	apache-proto-check-g5	2026-12-14
0x3e2090	new	AI query: turret target valid and recently seen; caller 0x304b20	apache-proto-check-g5	2026-12-14
0x3e2120	new	CAiTarget::Tick plus the line-of-fire trigger part split out of Tick; reached through 0x3e29a0 from PreTick	apache-proto-check-g5	2026-12-14
0x3e29a0	new	PreTick helper calling 0x3e1c40 and 0x3e2120	apache-proto-check-g5	2026-12-14
0x3e29f0	new	barrel aim matrix with yaw and pitch limits (_saturate); callers Rotate, 0x3e2c90 and seal AI 0x340250	apache-proto-check-g5	2026-12-14
0x3e2c90	new	aims the turret at a point; used by seal AI (manned turrets)	apache-proto-check-g5	2026-12-14
0x3e3180	new	CTurret's override of the new CEntity slot +0x5c	apache-proto-check-g5	2026-12-14
0x3e36e0	new	CTurret's override at slot +0x48; calls GetLocation (an AI map location update, guess)	apache-proto-check-g5	2026-12-14
0x3e38e0	new	CTurret's override at slot +0x4c (a mission-start hook, guess)	apache-proto-check-g5	2026-12-14
0x3e3ce0	new	scope / thermal-scope view; used by seal-body code and IncrZoomState	apache-proto-check-g5	2026-12-14
0x3e3df0	new	scope view helper, same family as 0x3e3ce0	apache-proto-check-g5	2026-12-14
0x3e3e60	new	scope view helper, same family as 0x3e3ce0	apache-proto-check-g5	2026-12-14
0x3e3ee0	new	second create-turret-by-name path; caller 0x23e940	apache-proto-check-g5	2026-12-14
0x3e40a0	new	helper of the temporary turret vector in ~CTurret	apache-proto-check-g5	2026-12-14
0x3e4110	new	swap of the temporary turret vector in ~CTurret	apache-proto-check-g5	2026-12-14
0x3e4150	new	clear of the temporary turret vector in ~CTurret	apache-proto-check-g5	2026-12-14
0x3e46d0	new	refills turret ammunition over the list (GetAmmoCapacity, GetNumMags); caller CMPExitState::Tick	apache-proto-check-g5	2026-12-14
0x3e4790	new	24-byte wrapper passing the def vector 0x5df8a0 to 0x3e47b0; caller CMission::Init	apache-proto-check-g5	2026-12-14
0x3e5630	new	find in the turret pointer vector; caller 0x3e1400	apache-proto-check-g5	2026-12-14
0x3e5770	new	copy over CTurretDef ranges (operator= inlined)	apache-proto-check-g5	2026-12-14
0x3e59d0	new	copy of six floats	apache-proto-check-g5	2026-12-14
0x3e5e80	new	fill_n over CTurretDef (operator= inlined)	apache-proto-check-g5	2026-12-14
0x3e60d0	new	copy_backward over CTurretDef (operator= inlined)	apache-proto-check-g5	2026-12-14
0x3e6f50	new	CVehicle's Tick slot	apache-proto-check-g5	2026-12-14
0x3e6fc0	new	CVehicle's PreTick slot	apache-proto-check-g5	2026-12-14
0x3e7060	new	creates a CVehicle by name; caller 0x3e77b0	apache-proto-check-g5	2026-12-14
0x3e7200	new	scans for vehicle definitions (the CVehicle counterpart of ScanForTurretDefinitionHookups)	apache-proto-check-g5	2026-12-14
removed	0x398050	_is_active: no body like it in SOCOM 2; PreTick, its only caller, no longer calls it	apache-proto-check-g5	2026-12-14
removed	0x3994a0	CTurretDef::~CTurretDef: inlined	apache-proto-check-g5	2026-12-14
removed	0x399930	CTurretDef::operator=: inlined into 0x3e5770, 0x3e5e80 and 0x3e60d0	apache-proto-check-g5	2026-12-14
removed	0x399fc0	compressed_pair first (CTurretDef vector): inlined	apache-proto-check-g5	2026-12-14
removed	0x399fd0	compressed_pair swap (CTurretDef vector): inlined	apache-proto-check-g5	2026-12-14
removed	0x39a210	__vector_deleter<CTurretDef> destructor: inlined into 0x3e6630	apache-proto-check-g5	2026-12-14
0x270e80	0x23f560	CRdrArchive::FindRdr: 2 of 2 callers agree; 8 of 11 paired calls common	apache-proto-check-g5	2026-12-14
0x271020	0x23f6f0	CRdrArchive::AddArchive: 6 of 6 callers agree; now checks the name through 0x271270	apache-proto-check-g5	2026-12-14
0x2710f0	0x23f840	CRdrArchive::RemoveArchive: 9 of 9 callers agree	apache-proto-check-g5	2026-12-14
0x271270	new	looks an archive up by name (strcasecmp over the list at 0x5bc1a4); caller AddArchive	apache-proto-check-g5	2026-12-14
0x271330	0x23f9e0	CRdrArchive::CloseAll: 3 of 3 callers agree	apache-proto-check-g5	2026-12-14
0x2713b0	0x23fa70	CRdrArchive::OpenAll: 5 of 5 callers agree	apache-proto-check-g5	2026-12-14
0x271430	0x23fb10	CRdrArchiveList::~CRdrArchiveList: registered for 0x5bc1a0 by the archive static initialiser 0x54bb30, as in SOCOM 1	apache-proto-check-g5	2026-12-14
0x271510	0x23fbb0	CRdrFile::ReadPacked: caller agrees; 2 of 3 calls	apache-proto-check-g5	2026-12-14
0x2715b0	new	builds a CRdrFile around a fetched buffer (new, CSTable constructor, Resolve(false); frees and deletes on failure); split out of Load	apache-proto-check-g5	2026-12-14
0x2717b0	0x23fca0	CRdrFile::Insert: caller agrees; 3 of 4 calls	apache-proto-check-g5	2026-12-14
0x271820	0x23fd80	CRdrFile::Load: caller agrees; the building part moved to 0x2715b0	apache-proto-check-g5	2026-12-14
0x271900	0x23fed0	CRdrFile::Resolve(bool): missed pair; called at every place where SOCOM 1 calls Resolve, _resolveA or _resolveB; on its flag calls 0x271b50, otherwise 0x271a30; sets a resolved bit at +2; then LoadTable; the tool's pair with _resolveB is wrong	apache-proto-check-g5	2026-12-14
0x271a30	0x240080	_resolveB: missed pair; recursive, adds the base (addu)	apache-proto-check-g5	2026-12-14
0x271b50	0x2401d0	_resolveA: missed pair; recursive, subtracts the base (subu); uses the new node accessors	apache-proto-check-g5	2026-12-14
0x271dd0	new	_zrdr type getter (lbu v0,0(a0))	apache-proto-check-g5	2026-12-14
0x271de0	0x240310	CRdrFile::Pack(): caller agrees; CSTable::Pack, zrdr_countarray (0x27a990), Relocate, Pack(node), freearray, ~_zrdr in SOCOM 1's order, plus the new pre-pass 0x279c40 and the pointer set	apache-proto-check-g5	2026-12-14
0x272060	0x2406c0	_fixup: caller agrees	apache-proto-check-g5	2026-12-14
0x272270	0x240850	CRdrFile::Pack(_zrdr*, _zrdr*, int): caller agrees; enters each node in the pointer set through 0x272630	apache-proto-check-g5	2026-12-14
0x2723f0	0x240a00	CRdrFile::~CRdrFile: 2 of 3 callers agree (Load's call moved into 0x2715b0)	apache-proto-check-g5	2026-12-14
0x2724a0	0x240aa0	CRdrFile::CRdrFile: 3 of 3 callers agree	apache-proto-check-g5	2026-12-14
0x272590	0x240b20	zrdr_free: 21 of 24 callers agree	apache-proto-check-g5	2026-12-14
0x272630	new	enters a node pointer in the red-black-tree set used by Pack(node) (calls 0x272980)	apache-proto-check-g5	2026-12-14
0x2726f0	new	destroys that set at the end of Pack() (node walk through 0x272920..0x272950)	apache-proto-check-g5	2026-12-14
0x272920	new	tree-node step of 0x2726f0 (8 bytes)	apache-proto-check-g5	2026-12-14
0x272930	new	tree-node step of 0x2726f0 (8 bytes)	apache-proto-check-g5	2026-12-14
0x272940	new	tree-node step of 0x2726f0 (8 bytes)	apache-proto-check-g5	2026-12-14
0x272950	new	tree-node step of 0x2726f0 (8 bytes)	apache-proto-check-g5	2026-12-14
0x272960	new	sets up the set's header at the start of Pack()	apache-proto-check-g5	2026-12-14
0x272980	new	red-black-tree insert (new node, balance_insert, "Memory allocation failure")	apache-proto-check-g5	2026-12-14
0x272af0	new	zrdr_findtag_startidx then the conversion 0x273460; caller 0x1f61a0 (zAnim menu) for DEST_RECT and SOURCE_RECT: a rectangle finder (guess)	apache-proto-check-g5	2026-12-14
0x272b30	0x240be0	zrdr_findIPNT2D: 7 of 7 callers agree	apache-proto-check-g5	2026-12-14
0x272c30	0x240cb0	zrdr_findPNT2D: 6 of 6 callers agree	apache-proto-check-g5	2026-12-14
0x272d30	0x240d80	zrdr_findPNT3D: 13 of 13 callers agree	apache-proto-check-g5	2026-12-14
0x272e30	0x240e50	zrdr_findSTRING: 5 of 5 callers agree	apache-proto-check-g5	2026-12-14
0x272f50	0x240f00	zrdr_toREAL: caller agrees	apache-proto-check-g5	2026-12-14
0x273020	0x240fc0	zrdr_toINT: 1 of 2 callers agree (zrdr_finduint now inlines it)	apache-proto-check-g5	2026-12-14
0x273100	0x241090	zrdr_tobool: 3 of 3 callers agree; 4 of 4 calls	apache-proto-check-g5	2026-12-14
0x2732b0	new	the Rfloat conversion split out of zrdr_findRfloat (zrdr_toRfloat, guess); callers zrdr_findRfloat and CTHold::Parse	apache-proto-check-g5	2026-12-14
0x273460	new	the conversion behind 0x272af0 (no calls)	apache-proto-check-g5	2026-12-14
0x273680	0x2411c0	zrdr_finduint: 6 of 7 callers agree	apache-proto-check-g5	2026-12-14
0x273790	0x241210	zrdr_findRfloat: 6 of 6 callers agree; the conversion moved to 0x2732b0	apache-proto-check-g5	2026-12-14
0x2737d0	0x2413e0	zrdr_findint: 27 of 29 callers agree	apache-proto-check-g5	2026-12-14
0x2738e0	0x2414d0	zrdr_findreal: 37 of 38 callers agree	apache-proto-check-g5	2026-12-14
0x2739e0	new	tests whether element i of an array node (type 4) has type t; callers CTSignal::Parse, CTSelect::Parse, CTParam::Parse and new parsers	apache-proto-check-g5	2026-12-14
0x273a80	new	string lookup over a reader array (strcmp); callers new lip-sync layout code (VowelRangeLayouts) and 0x412730	apache-proto-check-g5	2026-12-14
0x273c70	0x2415b0	zrdr_findstring: 65 of 73 callers agree	apache-proto-check-g5	2026-12-14
0x273df0	0x241690	_zrdr_nexttag: caller zrdr_nexttag agrees	apache-proto-check-g5	2026-12-14
0x273f30	0x241790	zrdr_findtag: 89 of 90 callers agree	apache-proto-check-g5	2026-12-14
0x273f40	0x2417a0	zrdr_findtag_startidx: 11 of 11 callers agree	apache-proto-check-g5	2026-12-14
0x274060	0x241980	zrdr_flat_findtag_startidx: 2 of 2 callers agree	apache-proto-check-g5	2026-12-14
removed	0x241880	zrdr_flat_nexttag: its only caller, CZAnimMain::AnimLoadAnimList, is gone	apache-proto-check-g5	2026-12-14
0x2741b0	0x241a90	_zrdr::DeleteChildren: 17 of 20 callers agree	apache-proto-check-g5	2026-12-14
removed	0x241c40	_zrdr::_zrdr(_zrdr*, CSTable*): inlined; its callers (CUIVariable::Set and others) now call new and Clone themselves	apache-proto-check-g5	2026-12-14
0x2741f0	0x241c90	_zrdr::Clone: the paired caller agrees, the others are the callers of the inlined _zrdr(_zrdr*, CSTable*); arrays are now made by 0x278f20	apache-proto-check-g5	2026-12-14
removed	0x241e80	_zrdr::_zrdr(): arrays are now allocated with calloc through 0x278f20 / 0x27a950, with no constructor	apache-proto-check-g5	2026-12-14
0x27a830	0x241ec0	zrdr_freearray: 3 of 3 callers agree; SOCOM 2 names its file zrdr_util.cpp	apache-proto-check-g5	2026-12-14
0x27a990	0x2405a0	zrdr_countarray: missed pair; called by Pack() and zrdr_pack at SOCOM 1's places (plus by the new 0x279c40); recursive over IsArray, count, Get	apache-proto-check-g5	2026-12-14
0x2744a0	0x242040	zrdr_read: 21 of 24 callers agree	apache-proto-check-g5	2026-12-14
0x274980	new	helper of zrdr_read (only caller); part of its CRdrIO / std::string set-up	apache-proto-check-g5	2026-12-14
0x2749f0	new	helper of zrdr_read (only caller)	apache-proto-check-g5	2026-12-14
0x274a00	new	helper of zrdr_read (only caller); calls 0x2772d0 (symbol-record vector)	apache-proto-check-g5	2026-12-14
0x274a40	new	helper of zrdr_read (only caller)	apache-proto-check-g5	2026-12-14
0x274a60	new	helper of zrdr_read (only caller)	apache-proto-check-g5	2026-12-14
0x274a80	new	helper of zrdr_read (only caller)	apache-proto-check-g5	2026-12-14
0x274a90	new	helper of zrdr_read (only caller)	apache-proto-check-g5	2026-12-14
0x274ab0	new	string append stub (j 0x277200); callers zrdr_read, 0x274ce0, 0x2765a0	apache-proto-check-g5	2026-12-14
0x274ac0	new	helper of 0x274ce0: destroys a symbol record (two strings, delete)	apache-proto-check-g5	2026-12-14
0x274b30	new	helper of 0x274ce0 (calls the symbol-vector insert 0x2774c0)	apache-proto-check-g5	2026-12-14
0x274b60	new	helper of 0x274ce0: assigns a symbol record's two strings	apache-proto-check-g5	2026-12-14
0x274be0	new	string assign stub; callers 0x274ce0 and the symbol-vector code	apache-proto-check-g5	2026-12-14
0x274bf0	new	helper of 0x274ce0 (calls 0x276ee0)	apache-proto-check-g5	2026-12-14
0x274ce0	new	the preprocessor: one pass over the whole text, built on std::string; directives through 0x276410 (#ifdef, #else, #endif, #define, #include, #undef); includes read and marked ";; RDR_INCLUDE: "; symbols kept in the list 0x5bc2c0; called by zrdr_read; replaces _preproc_filter, _eval_defined, _get_pptoken and the file stack	apache-proto-check-g5	2026-12-14
0x276290	new	helper of 0x274ce0 (no calls)	apache-proto-check-g5	2026-12-14
0x276410	new	directive matcher (strncmp against #ifdef, #else, #endif, #define, #include, #undef); caller 0x274ce0	apache-proto-check-g5	2026-12-14
0x276520	new	CRdrIO::Open(void*, unsigned): the slot of CBufferIO::Open(void*, unsigned) in CRdrIO's vtable 0x554170 (RTTI "CRdrIO")	apache-proto-check-g5	2026-12-14
0x2765a0	new	CRdrIO::Open(const char*, unsigned): the slot of CBufferIO::Open(const char*, unsigned) in CRdrIO's vtable; finds and opens the file	apache-proto-check-g5	2026-12-14
0x2766f0	new	CRdrIO's last slot: frees the buffer and two strings, then deletes (the destructor, guess)	apache-proto-check-g5	2026-12-14
0x2767d0	0x242290	CRdrFile::ReadArray: only caller zrdr_read on both sides	apache-proto-check-g5	2026-12-14
0x2769b0	0x242460	CRdrFile::ReadToken: only caller ReadArray on both sides; the MakeUnion call is kept	apache-proto-check-g5	2026-12-14
0x276cb0	new	small helper of zrdr_read (12 bytes)	apache-proto-check-g5	2026-12-14
0x276cc0	new	std::string at() range check ("basic_string::at index out of range"); caller 0x274ce0	apache-proto-check-g5	2026-12-14
0x276d60	new	std::string search by C string (strlen, 0x277bd0); callers zrdr_read, 0x274ce0, 0x2765a0	apache-proto-check-g5	2026-12-14
0x276dc0	new	std::string search by C string (strlen, 0x277c90); callers zrdr_read, 0x274ce0, 0x2765a0	apache-proto-check-g5	2026-12-14
0x276e20	new	std::string search by C string (strlen, 0x277d60); caller 0x274ce0	apache-proto-check-g5	2026-12-14
0x276e80	new	std::string search by C string (strlen, 0x277e30); caller 0x274ce0	apache-proto-check-g5	2026-12-14
0x276ee0	new	std::string helper (calls 0x252430); callers 0x274bf0, 0x274ce0, 0x44b480	apache-proto-check-g5	2026-12-14
0x276f70	new	symbol-list helper of zrdr_read (calls 0x277f00)	apache-proto-check-g5	2026-12-14
0x277060	new	std::string search wrapper (0x277d60); caller 0x274ce0	apache-proto-check-g5	2026-12-14
0x2770a0	new	std::string search wrapper (0x277bd0); caller 0x274ce0	apache-proto-check-g5	2026-12-14
0x2770e0	new	std::string helper; callers 0x274ce0 and three new functions (0x419930, 0x419b50, 0x41b620)	apache-proto-check-g5	2026-12-14
0x277200	new	std::string append (reserve, copy); behind the stub 0x274ab0	apache-proto-check-g5	2026-12-14
0x2772d0	new	destroys the vector of 28-byte symbol records (/7 division by 28); caller 0x274a00	apache-proto-check-g5	2026-12-14
0x277440	new	symbol-record assignment (two strings); caller 0x2772d0	apache-proto-check-g5	2026-12-14
0x2774c0	new	insert into the vector of 28-byte symbol records ("Memory allocation failure"); caller 0x274b30	apache-proto-check-g5	2026-12-14
0x277940	new	symbol-record assignment step of 0x2774c0	apache-proto-check-g5	2026-12-14
0x2779b0	new	symbol-record assignment step of 0x2774c0	apache-proto-check-g5	2026-12-14
0x277a30	new	symbol-record move step of 0x2774c0	apache-proto-check-g5	2026-12-14
0x277bd0	new	std::string find (no calls)	apache-proto-check-g5	2026-12-14
0x277c90	new	std::string find (no calls)	apache-proto-check-g5	2026-12-14
0x277d60	new	std::string find (no calls)	apache-proto-check-g5	2026-12-14
0x277e30	new	std::string find (no calls)	apache-proto-check-g5	2026-12-14
0x277f00	new	symbol-record assignment; caller 0x276f70	apache-proto-check-g5	2026-12-14
0x277fd0	new	innermost layer of the symbol list's destructor (erase 0x278040, then frees the node at +8); the tool's pair with list<zrdr_sym>::~list is wrong	apache-proto-check-g5	2026-12-14
0x278040	0x243720	__list_deleter<zrdr_sym>::erase: reached through the symbol list's destructor on both sides; ~zrdr_sym inlined (it frees two strings)	apache-proto-check-g5	2026-12-14
0x278110	new	middle layer of the symbol list's destructor; the tool's pair with ~CFileStack is wrong	apache-proto-check-g5	2026-12-14
removed	0x243570	CFileStack::~CFileStack: the file stack is gone; no static initialiser registers it any more	apache-proto-check-g5	2026-12-14
0x278170	0x2434e0	list<zrdr_sym>::~list: missed pair; registered for the symbol list 0x5bc2c0 by zrdr_parse's static initialiser 0x54bb70, as SOCOM 1's is for 0x51e020; the tool's pair with deque<const void*>::back is wrong	apache-proto-check-g5	2026-12-14
removed	0x242780	_preproc_filter: replaced by the whole-text preprocessor 0x274ce0	apache-proto-check-g5	2026-12-14
removed	0x242bd0	_eval_defined: replaced by 0x274ce0 (symbols in the list 0x5bc2c0)	apache-proto-check-g5	2026-12-14
removed	0x242de0	_get_pptoken: replaced by 0x274ce0 and the directive matcher 0x276410	apache-proto-check-g5	2026-12-14
removed	0x2431e0	CFileStack::pop: the file stack is gone (0x274ce0 reads includes inline)	apache-proto-check-g5	2026-12-14
removed	0x242f40	CRdrFile::ValidateFormat: zrdr_read no longer calls such a check; its work was not found	apache-proto-check-g5	2026-12-14
removed	0x242d60	zrdr_sym::~zrdr_sym: inlined into erase 0x278040	apache-proto-check-g5	2026-12-14
removed	0x242770	compressed_pair second (CBufferIO list): gone with the file stack	apache-proto-check-g5	2026-12-14
removed	0x242bb0	constructor of a class nested in __list_deleter<CBufferIO>: gone with the file stack	apache-proto-check-g5	2026-12-14
removed	0x242bc0	__list_deleter<CBufferIO>::tail: gone with the file stack	apache-proto-check-g5	2026-12-14
removed	0x242d40	compressed_pair second (zrdr_sym list): inlined by the newer library	apache-proto-check-g5	2026-12-14
removed	0x242d50	__list_deleter<zrdr_sym>::tail: inlined by the newer library	apache-proto-check-g5	2026-12-14
removed	0x243260	__list_deleter<CBufferIO>::erase: gone with the file stack	apache-proto-check-g5	2026-12-14
removed	0x243330	__list_deleter<CBufferIO>::insert: gone with the file stack	apache-proto-check-g5	2026-12-14
removed	0x243470	compressed_pair first (CBufferIO list node): gone with the file stack	apache-proto-check-g5	2026-12-14
removed	0x243480	compressed_pair second (CBufferIO list node): gone with the file stack	apache-proto-check-g5	2026-12-14
removed	0x243490	compressed_pair constructor (CBufferIO list node): gone with the file stack	apache-proto-check-g5	2026-12-14
removed	0x2434a0	__list_deleter<CBufferIO> constructor: gone with the file stack	apache-proto-check-g5	2026-12-14
removed	0x2434c0	__list_deleter<zrdr_sym> constructor: inlined (zrdr_parse's static initialiser 0x54bb70 only zeroes four words)	apache-proto-check-g5	2026-12-14
removed	0x243610	constructor of a class nested in __list_deleter<CBufferIO>: gone with the file stack	apache-proto-check-g5	2026-12-14
removed	0x243620	__list_deleter<CBufferIO>::erase (destructor's): gone with the file stack	apache-proto-check-g5	2026-12-14
0x54bb70	0x482ee0	__sinit_zrdr_parse.cpp: missed pair; registers the symbol list 0x5bc2c0 (used by zrdr_read and 0x274ce0) with 0x278170; SOCOM 1's registered the file stack and the symbol list	apache-proto-check-g5	2026-12-14
0x54bbb0	new	static initialiser of a following unit holding only the <iostream> Init objects (31 such initialisers in SOCOM 2); the tool's pair with __sinit_zrdr_parse.cpp is wrong	apache-proto-check-g5	2026-12-14
0x2781d0	0x244060	CRdrEditor::addSTRING: 2 of 3 callers agree; now push, addstringnode, pop	apache-proto-check-g5	2026-12-14
0x278220	0x244190	CRdrEditor::addPNT3D: missed pair; push, three float nodes from the PNT3D (+0, +4, +8), pop; its callers are new stat-leaderboard UI code (SOCOM 1's only caller, UpdateLadderRanking, is gone)	apache-proto-check-g5	2026-12-14
0x278280	0x244360	CRdrEditor::addint: caller CMission::Serialize agrees; push, int node 0x2784a0, pop	apache-proto-check-g5	2026-12-14
0x2782d0	0x244480	CRdrEditor::addrdrnode: 2 of 2 callers agree	apache-proto-check-g5	2026-12-14
0x278360	0x243ff0	deque<CRdrEditor::CRDRNodeVec*>::back: missed pair; returns the address of the last element of the block deque at this+52; every node adder uses it	apache-proto-check-g5	2026-12-14
removed	0x244560	cdeque<const void**>::operator[]: inlined into 0x278360	apache-proto-check-g5	2026-12-14
0x2783b0	0x244570	CRdrEditor::addstringnode: 16 of 18 callers agree	apache-proto-check-g5	2026-12-14
0x278430	new	float-node adder (type 2, value from $f12, appended to the back node vector; addfloatnode, guess); callers 0x278220 and 0x3fe9c0; the tool's pair with addintnode is wrong	apache-proto-check-g5	2026-12-14
0x2784a0	0x244650	CRdrEditor::addintnode: missed pair; type 1, int value at +4, appended as in SOCOM 1; callers UINetCnfOpen and UpdateRoomListDisplay agree; the tool's pair with deque back is wrong	apache-proto-check-g5	2026-12-14
removed	0x243f60	deque<const void*>::back: the name stack is now a deque<unsigned> (push calls its push_back); no back is left	apache-proto-check-g5	2026-12-14
0x278510	0x244720	CRdrEditor::pop: 26 of 29 callers agree	apache-proto-check-g5	2026-12-14
removed	0x244980	deque<const void*>::pop_back: the name stack is a deque<unsigned>; pop calls 0x279760 instead	apache-proto-check-g5	2026-12-14
0x278740	0x244a90	CRdrEditor::push: 24 of 27 callers agree	apache-proto-check-g5	2026-12-14
0x278870	0x244c20	CRdrEditor::CRdrEditor: 25 of 27 callers agree; CRdrFile constructor, deque(allocator) constructor, deque copy constructor, deque destructor at SOCOM 1's places	apache-proto-check-g5	2026-12-14
0x2788c0	0x244c80	deque<const void*> copy constructor: its call place in CRdrEditor's constructor (a row of another list: the tool pairs 0x2788c0 with cdeque's destructor 0x20f2b0)	apache-proto-check-g5	2026-12-14
0x278940	new	deque helper of the copy constructor 0x2788c0 (calls 0x2791f0)	apache-proto-check-g5	2026-12-14
0x278a60	new	deque helper of 0x2788c0 (calls 0x279840)	apache-proto-check-g5	2026-12-14
0x278ac0	new	deque helper of 0x2788c0 (calls 0x279840)	apache-proto-check-g5	2026-12-14
0x278b20	new	deque helper of 0x2788c0, also used by stack<unsigned>'s destructor 0x375750	apache-proto-check-g5	2026-12-14
0x278b90	new	deque helper (0x278b20 to 0x278bd0)	apache-proto-check-g5	2026-12-14
0x278bd0	new	deque helper (0x278b90 to 0x278c50)	apache-proto-check-g5	2026-12-14
0x278c50	new	deque helper calling the range construction 0x278f70	apache-proto-check-g5	2026-12-14
0x278d20	new	deque helper of 0x278bd0 (no calls)	apache-proto-check-g5	2026-12-14
0x278dc0	new	deque helper of 0x278bd0 (no calls)	apache-proto-check-g5	2026-12-14
0x278e30	new	small deque accessor (24 bytes); callers 0x278bd0, 0x36cdc0, 0x430d90	apache-proto-check-g5	2026-12-14
0x278e50	new	small deque accessor (8 bytes)	apache-proto-check-g5	2026-12-14
0x278e60	new	small deque accessor (24 bytes)	apache-proto-check-g5	2026-12-14
0x278e80	new	small deque accessor (8 bytes)	apache-proto-check-g5	2026-12-14
0x278e90	new	small deque accessor (8 bytes)	apache-proto-check-g5	2026-12-14
0x278ea0	new	at the call place of SOCOM 1's deque<const void*>(const allocator&) (0x20f520) in CRdrEditor's constructor: a second instance (the tool pairs 0x20f520 with 0x2424b0)	apache-proto-check-g5	2026-12-14
0x278ed0	new	deque constructor helper (0x278ea0, 0x375940)	apache-proto-check-g5	2026-12-14
0x278f00	new	small deque accessor (24 bytes)	apache-proto-check-g5	2026-12-14
0x278f20	new	makes a node an array of n (allocates through 0x27a950, type 4, count at +2); caller Clone	apache-proto-check-g5	2026-12-14
0x278f70	new	deque range construction from two 20-byte iterators (newer library); reached from the copy constructor 0x2788c0 through 0x278b20..0x278c50; the tool's pair with the copy constructor is wrong	apache-proto-check-g5	2026-12-14
0x2791f0	new	deque construction ("deque::construction length error", "Memory allocation failure"); reached through 0x278940	apache-proto-check-g5	2026-12-14
0x279600	new	deque helper of 0x2791f0	apache-proto-check-g5	2026-12-14
0x279620	new	deque helper of 0x2791f0 and 0x3759a0	apache-proto-check-g5	2026-12-14
0x279680	new	deque helper of 0x2791f0	apache-proto-check-g5	2026-12-14
0x2796e0	new	deque helper of 0x2791f0	apache-proto-check-g5	2026-12-14
0x279750	new	small deque accessor of 0x2791f0 and 0x3759a0	apache-proto-check-g5	2026-12-14
0x279760	new	pop_back of a deque<unsigned> (guess), shared by CRdrEditor::pop and CPipe's render functions	apache-proto-check-g5	2026-12-14
0x279840	new	deque helper of 0x278a60 and 0x278ac0 (also 0x375880, 0x3758e0)	apache-proto-check-g5	2026-12-14
0x279980	new	deque helper of 0x2791f0 and 0x3759a0	apache-proto-check-g5	2026-12-14
removed	0x243fd0	__vector_imp<_zrdr*> constructor: inlined or gone with the newer editor	apache-proto-check-g5	2026-12-14
removed	0x244ec0	cdeque const_iterator::operator++: inlined by the newer library	apache-proto-check-g5	2026-12-14
removed	0x244f00	deque<const void*>::make_iterator: inlined by the newer library	apache-proto-check-g5	2026-12-14
removed	0x245030	cdeque const_iterator constructor (second form): inlined by the newer library	apache-proto-check-g5	2026-12-14
0x279ac0	0x243e80	zrdr_IsComplex: its only caller, CButtonSpec::CButtonSpec, agrees	apache-proto-check-g5	2026-12-14
removed	0x2437e0	_zrdr::Write: the text writer is gone; SOCOM 2's ChatPacketHandler no longer writes a node	apache-proto-check-g5	2026-12-14
removed	0x243810	_OutputASCII: gone with Write	apache-proto-check-g5	2026-12-14
removed	0x243d90	_NeedQuotes: gone with Write	apache-proto-check-g5	2026-12-14
removed	0x244190	see 0x278220 (CRdrEditor::addPNT3D, missed pair)	apache-proto-check-g5	2026-12-14
0x279b50	0x245050	zrdr_pack: caller agrees; zrdr_countarray (0x27a990), then zrdr_relocate	apache-proto-check-g5	2026-12-14
0x279c10	new	list push helper of 0x279c40 and 0x279da0	apache-proto-check-g5	2026-12-14
0x279c40	new	Pack()'s new pre-pass: walks the tree with a list work queue and frees subtrees equal to an earlier one (guess; compare 0x27a550, freearray)	apache-proto-check-g5	2026-12-14
0x279da0	new	the pre-pass's inner walk	apache-proto-check-g5	2026-12-14
0x27a030	new	small node accessor of 0x279da0 (20 bytes)	apache-proto-check-g5	2026-12-14
0x27a050	new	small node accessor of 0x279da0 (12 bytes)	apache-proto-check-g5	2026-12-14
0x27a060	new	small node accessor of 0x279da0 (20 bytes)	apache-proto-check-g5	2026-12-14
0x27a080	new	deep comparison of two nodes (type bytes, counts, strcmp of strings); callers 0x279da0, 0x27a550, 0x27abb0	apache-proto-check-g5	2026-12-14
0x27a490	new	node value accessor used by the comparisons (also 0x4086a0)	apache-proto-check-g5	2026-12-14
0x27a4b0	new	node value accessor used by the comparisons	apache-proto-check-g5	2026-12-14
0x27a4f0	new	node value accessor used by the comparisons	apache-proto-check-g5	2026-12-14
0x27a530	new	small node accessor of 0x279da0 (12 bytes)	apache-proto-check-g5	2026-12-14
0x27a540	new	small node accessor of 0x279da0 (12 bytes)	apache-proto-check-g5	2026-12-14
0x27a550	new	compares two arrays element by element (0x27a080); callers 0x279c40, 0x279da0	apache-proto-check-g5	2026-12-14
0x27a750	0x2451f0	zrdr_relocate: only caller zrdr_pack on both sides	apache-proto-check-g5	2026-12-14
```

## New and removed

- **zVehicle: really new.**
  - `CVehicleRdrEntry`'s second start list: 0x1d10a0, 0x1d10e0, plus the reader 0x1d1bc0.
  - Out-of-line constructors: 0x1d1330, 0x1d2e60.
  - The placement `operator new` 0x1bca60 and the clear stub 0x1d1b70.
  - The `ParseTeamBlock` twin 0x1d1d60 and the cosine blend 0x1d1e40.
  - The turret's new AI, aim and scope helpers: 0x3e2090..0x3e2c90, 0x3e3ce0..0x3e3ee0, 0x3e46d0.
  - Its new slot overrides: 0x3e3180, 0x3e36e0, 0x3e38e0.
  - The turret list and its helpers: 0x3e65b0, 0x3e4160, 0x3e40a0..0x3e4150, 0x3e5630.
  - The `CTurretDef` range helpers: 0x3e5770, 0x3e59d0, 0x3e5e80, 0x3e60d0.
  - The new `CVehicle` class: 0x3e7390, 0x3e6f50..0x3e7200.
  - Two HUD readers placed here by the tool: 0x4c0910, 0x4d10f0.
- **zVehicle: really removed.**
  - Library helpers and `AI_PARAMS` / `CTurretDef` members, inlined: `operator=`, copy
    constructors, `first`, `swap`, destructors.
  - `GetStart`, replaced by 0x1d10e0 / 0x1d10a0.
  - `_is_active`, no longer called.
- **zReader: really new.**
  - The node accessors and the resolver's build step 0x2715b0.
  - Pack's pointer set (0x272630..0x272980) and pre-pass (0x279c10..0x27a550).
  - Three finders or conversions: 0x272af0, 0x2732b0, 0x273460.
  - Two array queries: 0x2739e0, 0x273a80.
  - The whole-text preprocessor 0x274ce0 with its `std::string` and symbol-vector template code
    (0x274980..0x274bf0, 0x276290, 0x276410, 0x276cb0..0x277f00).
  - The class `CRdrIO` (0x276520, 0x2765a0, 0x2766f0).
  - The two inner layers of the symbol list's destructor: 0x277fd0, 0x278110.
  - The float-node adder 0x278430.
  - The newer library's deque code: 0x278940..0x278f70, 0x2791f0..0x279980.
  - The array maker 0x278f20 and the iostream static initialiser 0x54bbb0.
- **zReader: really removed.**
  - The per-token preprocessor, `ValidateFormat` and the whole `CBufferIO` file stack with its list
    helpers.
  - The text writer (`Write`, `_OutputASCII`, `_NeedQuotes`).
  - `zrdr_flat_nexttag`, whose caller is gone.
  - Both `_zrdr` constructors, inlined or replaced by calloc'd arrays.
  - The editor's old deque helpers (`back`, `pop_back`, `operator[]`, iterator helpers), from the
    newer library or the new deque<unsigned> stack.

## Still unsure

- **0x274aa0 / 0x242030** (exact): `compressed_pair_imp<allocator<CBufferIO>, ...>::second`.
  - The bytes are equal: `jr ra; move v0,a0`.
  - The caller `zrdr_read` agrees.
  - But SOCOM 2 has no `CBufferIO` list, so the template argument cannot be confirmed.
- **0x2795c0 / 0x245010** (deviating 0.636): the `cdeque` `const_iterator` constructor.
  - SOCOM 2's copies 6 words, SOCOM 1's copies 3 words.
  - SOCOM 2's deque iterators are 5 words (0x278f70 takes two of them).
  - The callers are unpaired on both sides: SOCOM 1's three `make_iterator`s are removed, and
    SOCOM 2's callers (0x2791f0, 0x3759a0) are new.

## Findings outside these lists

- **zEntity.** By `CTurret`'s slots, SOCOM 2's `CEntity::PreTick` is 0x21d1b0 and `Tick` is
  0x21d1a0. The tool has 0x21d1b0 as `Tick` and 0x21d1a0 as `PostPreTick`.
- **st_load.** Several tool pairs there are wrong:
  - 0x3e6630 is `CTurretDefVector::~CTurretDefVector`, not `~CE3MissionPlayers` 0x39ac20;
  - 0x3e66b0 is `CVehicle`'s destructor, not the st_load tree destructor 0x39adc0;
  - 0x3e6f10 and 0x3e6f40 are `CVehicle` vtable slots, not st_load `first`s.
- **zTwoD.** 0x1d3160 is `__vector_deleter<CVehicleRdrEntry>::clear` (it stores zero at +4). It is
  not zTwoD's `first` 0x318a30, which returns a0.
- **Twins.** 0x1d1d60 and 0x22bc50 (`ParseTeamBlock`) are byte-identical, and both are called.
- **Unplaced.** 0x1d3170 is new and in no list: the inner `vector_deleter` destructor (size 0,
  frees +8), called by 0x1d1ad0.
- **CRdrEditor's deque.** 0x2788c0 is `deque<const void*>`'s copy constructor (see the block). Its
  `cdeque` destructor pair with 0x20f2b0 is wrong. 0x2425f0 is that deque's destructor
  (`tear_down` plus the `cdeque` destructor); its callers are `~CGame`, `~CRdrEditor`, `CRdrEditor`
  and `~CVisBase`.
- **A new unit name.** SOCOM 2 has a unit named `zrdr_util.cpp` (string at 0x51db08), used by
  `zrdr_freearray` 0x27a830 and by the node-array allocator 0x27a950 (calloc of 8-byte nodes, type
  in byte 0). 0x27a950 and `zrdr_countarray` 0x27a990 are in no list here. Which unit 0x54bbb0
  belongs to is left to stage 4.
- **CBufferIO.** Its vtable (0x5553d0) has three new slots after
  `fwrite(const void*, int)`: 0x274470, 0x274480, 0x274490. `CRdrIO`'s vtable is 0x554170
  (RTTI "CRdrIO"), and its base classes are `CFileIO` and `CIO` through `CBufferIO`.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 5 | 3 (1 more left unsure: 0x274aa0) | 1 (0x3e4160, equal bytes of another vector's constructor) |
| deviating | 80 | 75 (1 more left unsure: 0x2795c0) | 4 (0x1bca60, 0x3e65b0, 0x271900, 0x54bbb0) |
| unsure | 21 | 9 | 12 (zVehicle 6: 0x1d10e0, 0x1d1e40, 0x1d2e60, 0x3e7390, 0x4c0910, 0x4d10f0; zReader 6: 0x277fd0, 0x278110, 0x278170, 0x278430, 0x2784a0, 0x278f70) |
| new | 98 (zVehicle 39, zReader 59) | 82 | 16 missed pairs (zVehicle 12: `CVehicleRdr`'s constructor and 11 `CTurret` members; zReader 4: `_resolveB`, `_resolveA`, `addPNT3D`, `deque::back`) |
| removed | 55 (zVehicle 19, zReader 36) | 42 | 13 missed pairs (zVehicle 9, zReader 4: `Resolve`, `_resolveA`, `zrdr_countarray`, `addPNT3D`) |

Plus 45 unplaced new rows that the lists placed in these modules: 44 really new, and 0x54bb70 is the
missed `__sinit_zrdr_parse.cpp`.

- Sample: 30 sampled rows (zVehicle 15, zReader 15), 2 wrong and 1 left unsure. The 2 wrong are
  zVehicle pairs in the 0.50 to 0.70 band: 0x1bca60 and 0x3e65b0. The unsure one is zReader's
  0x2795c0.
- Cross-check: 106 committed pairs (zVehicle 40, zReader 66) were compared by callers, loaded
  addresses and calls through the map:
  - 27 agree, 74 agree in part, 5 differ;
  - 17 pairs are wrong in all, and 2 are left unsure.

  The four that differ and are wrong are 0x1d1e40, 0x278170, 0x3e4160 and 0x3e7390. The fifth,
  `_saturate<unsigned>` (0x1d2520), is right: its caller moved into the new 0x1d1bc0. The other
  13 wrong pairs agree in part and were found by the row checks:
  - registrations (0x54bbb0, 0x3e65b0);
  - return registers (0x1bca60);
  - node type bytes (0x278430, 0x2784a0);
  - call places (0x271900, 0x278f70 and the rest).
- What the tool missed most:
  - virtual functions it could not see through a vtable whose base gained and lost slots;
  - functions recompiled beyond its similarity reach, though their call places are unchanged;
  - deep library template code. The newer library outlines the deque, list and string code in many
    layers, so one SOCOM 1 function now has two or three SOCOM 2 layers.
