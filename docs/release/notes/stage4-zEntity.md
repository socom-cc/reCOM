# Stage 4: gamez/zEntity

Files: `src/gamez/zEntity/zentity.h`, `ent_control.cpp`, `ent_entity.cpp`, `ent_main.cpp`,
`ent_target.cpp`, `pickup_main.cpp`. Map rows: 65 exact, 36 deviating, 10 new, 1 removed
(`notes/small-1.md`, zEntity section). Worker `socom-release-stage4-w12`, 2026-11-29.

Second agent: `socom-release-stage4-check-k13`, 2026-11-29: one fault (NetworkCreate marked unchanged where the release tests m_isOpen and the result of Create), corrected by the worker, and two cache refreshes added; layouts and the whole vtable order confirmed; with that, matches the release.

Method: both executables' instructions side by side (objdump listings under
`build/release/stage4-w12/`), callees and data mapped through `function-map.tsv` and
`data-map.tsv`; a call-and-constant skeleton of each pair diffed, then the differing places read
in full; the three tables that hold CEntity slots compared slot by slot; the port's layouts
measured with the pinned compiler (`offsetof` probes). `$gp` in the release is 0x494670.
Addresses without a tag are the prototype's.

## Layouts

### CEntity (272 bytes in both executables)

DWARF in the prototype; the release from the constructor 0x1f0190, the accessors and the virtuals
(release). The release inserts a cached world position at +0x1c; the node and the three
velocities move 12 bytes on into what was the padding before the 16-aligned `m_quat`, so the size
and everything from +0x50 on are unchanged. Port: the offsets the pinned GCC gives, before and after
this stage.

| prototype | release | port before | port now | member | width | evidence |
|---|---|---|---|---|---|---|
| +0x00 | +0x00 | +0x00 | +0x00 | vtable pointer | 4 | ctor store (0x1f01a8 (release)) |
| +0x04 | +0x04 | 4 | 4 | `m_id` | 4 | ctor `nextEntityId++` (0x1f04c0 (release)); DeleteInvalid reads it |
| +0x08 | +0x08 | 8 | 8 | `m_index` | 4 | CreateEntity, ClearInvalid (0x1f11bc (release)) |
| +0x0c | +0x0c | 12 | 12 | `m_vehicle_index` | 4 | unchanged |
| +0x10 | +0x10 | 16 | 16 | `m_type` | 1 (port 4) | ctor `sb` (0x1f01b0 (release)); Metrowerks sizes the enum to a byte, GCC to a word, inside padding |
| +0x14 | +0x14 | 20 | 20 | `m_display_name` | 4 | SetDisplayName, dtor |
| +0x18 | +0x18 | 24 | 24 | `m_UnitsSeenBy` | 4 | ctor `sw zero,24` |
| - | +0x1c | - | 28 | `m_posW` (new; guess: the name) | 12 | UpdatePosW writes it (0x1effc8 (release)), the ctor zeroes it (0x1f045c (release)), GetTargetPosW / GetHeadPosW / GetNeckPosW and every inline target update read it; CTurret's slot 1 writes it (0x397a04 (release)) |
| +0x1c | +0x28 | 28 | 40 | `m_node` | 4 | GetNode (0x1f00c4 (release)), GetEntity, TeleportTo, UpdatePosW |
| +0x20 | +0x2c | 32 | 44 | `m_velM` | 12 | ctor 0x1f03fc, ComputeNextPosition (release) |
| +0x2c | +0x38 | 44 | 56 | `m_velW` | 12 | UpdateNextPosition, ComputeNextPosition, CTurret::SampleDynamics (release) |
| +0x38 | +0x44 | 56 | 68 | `m_velR` | 12 | ctor 0x1f042c, ComputeNextPosition 0x1f383c (release) |
| +0x44 | - | - | - | padding to 16 | 12 | filled by the move |
| +0x50 | +0x50 | 68 | 80 | `m_quat` | 16 | ctor, TeleportTo |
| +0x60 | +0x60 | 84 | 96 | `m_next_velw` | 12 | ctor, ComputeNextPosition |
| +0x6c | +0x6c | - | - | padding to 16 | 4 | |
| +0x70 | +0x70 | 96 | 108 | `m_next_quat` | 16 | ctor, TeleportTo |
| +0x80 | +0x80 | 112 | 124 | `m_next_matrix` | 64 | `sceVu0UnitMatrix(this + 128)` in the ctor |
| +0xc0 | +0xc0 | 176 | 188 | `m_control` | 4 | ctor, OnDeath |
| +0xc4 | +0xc4 | 180 | 192 | `m_team` | 4 | JoinTeam, SetTeamMask (exact) |
| +0xc8 | +0xc8 | 184 | 196 | `m_max_target_range_sq` | 4 | ctor (25000000), OnUpdateTargetList |
| +0xcc | +0xcc | 188 | 200 | `m_targets` | 12 | the vector ctor (0x1f01dc (release)) |
| +0xd8 | +0xd8 | 200 | 212 | `m_aware_counter` | 4 | ctor, RefreshAwareCounters (exact) |
| +0xdc | +0xdc | 204 | 216 | the twelve flag bits (`m_noshoot` .. `m_isAlive` in byte +0xdd) | 4 | ctor, OnDeath |
| +0xe0 | +0xe0 | 208 | 220 | `m_mapLoc` | 4 | ctor |
| +0xe4 | +0xe4 | 212 | 224 | `m_mapLocValid` | 4 | ctor |
| +0xe8 | +0xe8 | 216 | 228 | `m_SOPList` (10 `CSaferStr`) | 40 (port 240) | ctor `__construct_array(this + 232, ..., 4, 10)` |
| 0x110 | 0x110 | 456 | 468 | size | | |

Why the port's CEntity is 456 bytes (now 468), not 272:

- `CSaferStr` derives from `std::string`. MSL's string is one pointer (4 bytes; the array is
  built with element size 4); libstdc++'s is 24 (pointer, length, 16-byte local buffer). The ten
  strings take 240 bytes instead of 40: +200. Inherent to the port's library; not forced.
- `CQuat` and `CMatrix` are 16-aligned in the Metrowerks build (the DWARF shows the 12 and 4
  padding bytes before `m_quat` and `m_next_quat`, though `CQuat` holds only floats), 4-aligned
  in the port (zMath declares neither with an alignment): -16 (12 before `m_quat`, 4 before
  `m_next_quat`; `m_next_matrix` then follows directly). The DWARF cannot tell whether the
  original source gave the two classes an alignment or the compiler aligned 16-byte aggregates
  by itself; zMath's types, used everywhere, so not changed here (a decision for the
  coordinator; docs/port/notes/collide.md already works around it for VU0).
- `m_type`: one byte against four, inside padding: no shift.
- 272 + 200 - 16 = 456. The new `m_posW` filled padding in the executables, but GCC has no padding
  there: 468. No code depends on an absolute offset (the offsets in this note are the
  executables').
- 2026-11-29 (socom-release-align-a1): zMath now declares `CQuat` and `CMatrix` 16-aligned
  (`stage4-zMath.md`, "CQuat and CMatrix are 16-aligned"): the port's CEntity is 480 bytes and
  every member offset from `m_quat` (+0x50) to `m_SOPList` (+0xe8) is the executables'; the
  strings alone make the size differ (272 + 200, rounded to 16).

### CEntity's table (18 -> 21 slots)

`__vt__7CEntity` 0x471b30 / 0x489450 (release), marked in `zentity.h` above the class (no fence).
The header now declares the virtuals once, in this order (GCC lays a table out in declaration
order; it gives the destructor two slots where Metrowerks has one).

| release slot | prototype slot | function | release body |
|---|---|---|---|
| +0x08 | +0x08 | `~CEntity` | 0x1f00d0 |
| +0x0c | +0x0c | `UpdatePosW` (was `GetPosW`; guess: the name) | 0x1effc0 |
| +0x10 .. +0x20 | same | PreTick, Tick, PostPreTick, PrePostTick, PostTick | 0x1f3940 .. 0x1f3900 |
| +0x24 | - | `PostPostTick(float)` (new; the user's name, row 42) | 0x1f38f0 |
| +0x28, +0x2c, +0x30 | +0x24, +0x28, +0x2c | ComputeNextPosition, UpdateNextPosition, GetTargetPosW | |
| +0x34 | - | `GetHeadPosW(CPnt3D *)` (new; the user's name, row 44) | 0x1efcf0 |
| +0x38 | - | `GetNeckPosW(CPnt3D *)` (new; the user's name, row 43) | 0x1efcd0 |
| +0x3c .. +0x58 | +0x30 .. +0x4c | TeleportTo (point, quat), TeleportTo (matrix), ResetToInitialState, UpdateAiMapLoc, OnMissionStart, OnMissionEnd, OnRecycleEntity, OnDeath | |

Which derived classes override the changed and new slots in the release. Only three tables hold
CEntity's slots (every word of the release image equal to the destructor, slot 1 or one of the
three new base virtuals lies in
`__vt__7CEntity`, `__vt__10CZSealBody` 0x4899f0 or `__vt__7CTurret` 0x48aaf0 (release)):

| slot | CZSealBody (zSeal) | CTurret (zVehicle) |
|---|---|---|
| +0x0c UpdatePosW | inherits 0x1effc0 | overrides 0x397a00: `m_mtw`'s translation into `m_posW` |
| +0x24 PostPostTick | overrides new 0x25a6d0 (name sheet row 85) | inherits |
| +0x34 GetHeadPosW | overrides new 0x29dc10 (row 152: the part at +0x28c) | inherits |
| +0x38 GetNeckPosW | overrides new 0x29db40 (row 151: the part at +0x290) | inherits |

### CPickup (28 -> 32 bytes)

DWARF (database.cpp) in the prototype; the release's `new` of 32 bytes in Create (0x251238
(release)). A new float at +0; every other member is 4 further on. Marked member by member in
the header.

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x00 | `m_timer` (new; guess: the name), f32 | Create sets 9999999 (0x4b18967f, 0x251358 (release)); TickPickups counts it; zSeal's weapon drop sets 60 (0x299ffc (release)) |
| +0x00 | +0x04 | `m_node` | GetPosW 0x250460 (release) |
| +0x04 | +0x08 | `m_data` | Destroy, CleanupAmmoPickup |
| +0x08 | +0x0c | the type / locked / secondary bits | GetMPBomb, GetNext, Create |
| +0x0a | +0x0e | `m_id` | FindPickup |
| +0x0c | +0x10 | `m_netid` | FindNetPickup, IsNetIdUsed, NetworkCreate |
| +0x10 | +0x14 | `m_bits` (CBits) | Create, Destroy, Close (`__dt__5CBitsFv` on +0x14) |
| +0x18 | +0x1c | `m_visible_by_units` | Get/SetVisibleByUnit |

`CTarget` (40 bytes) and `CEntityCtrl` (and its table, exact) are unchanged.

## Deviating

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x1effc0 | 0x177290 | `CEntity::GetPosW` -> `UpdatePosW` | slot 1 copies the node's translation into `m_posW` and returns nothing; the readers read +0x1c inline | `UpdatePosW` in ent_main.cpp at the release's place; `GetPosW` a non-virtual inline returning `&m_posW` (zentity.h). The mark stands above `GetPosW`'s definition, the name the map row has (the tool links the mark by that name) |
| 0x1efd10 | 0x1ee3f0 | `CEntity::GetTargetPosW` | copies `m_posW` (was a virtual GetPosW call) | so |
| 0x1efd30 | 0x1ee440 | `CEntity::TeleportTo(pnt, quat)` | ends with the slot 1 call; the layout | so |
| 0x1efea0 | 0x1ee5a0 | `CEntity::TeleportTo(matrix)` | ends with the slot 1 call; the discarded quat length keeps only the InnerProduct call (sqrtf inline and dropped: compiler); the layout | so (the discarded length was never written) |
| 0x1f0010 | 0x1ee6f0 | `CEntity::SetDisplayName` | line tags 477 / 478 (were 407 / 408) | the tags |
| 0x1f00d0 | 0x1ee7b0 | `CEntity::~CEntity` | line tag 440 (was 370) | the tag |
| 0x1f0190 | 0x1ee870 | `CEntity::CEntity` | `m_posW` zeroed after `m_velR`; the layout | so |
| 0x1f05c0 | 0x1eec70 | `CEntity::PostTickAll` | behind a non-empty test: the first entity's PrePostTick once, every PostTick, then a second loop calling every entity's PostPostTick (with dt) and UpdatePosW | so |
| 0x1f07d0 | 0x1eedb0 | `CEntity::TickAll` | the first entity's PostPreTick once before the loop behind the non-empty test (was a flag in the loop); the same calls | so |
| 0x1f1d70 | 0x1f0180 | `CRobin::setup` | the window test reversed: `m_wrap = count` when `count >= total` (was `total >= count`) | so; defined out of the struct so the mark can stand above it |
| 0x1f1770 | 0x1efbf0 | `CEntity::UpdateTargetList` | CTarget::Update inline (cached positions, no NULL test); UpdateAiMapLoc slot +0x48 | the inline Update |
| 0x1f1f70 | 0x1f0380 | `CEntity::OnUpdateTargetList` | its three inline updates the same way (no 1e6 branch) | the lambda calls the inline Update |
| 0x1f2350 | 0x1f0930 | `CEntity::ReplaceTargetList` | the same inline update: no NULL test of the new entity (DoRecycleEntity always passes the placeholder) | calls the inline Update |
| 0x250520 | 0x24c4c0 | `CPickup::CleanupAmmoPickup` | through two new CZAmmoPickupInstance members (0x336e90, 0x337020 (release)): entries whose count is 0 leave the three vectors (was: those without weapon and ammo), and the box goes when no entry with a count is left | calls Compact and GetNumEntries (done with zWeapon, 2026-12-03; were written inline) |
| 0x250ea0 | 0x24ccb0 | `CPickup::Destroy` | an ammo box: its record's new +0x24 (0x336e70 (release), CZAnim) is read before the record is deleted and stopped (`CZAnim::Stop`, 0x2510b4 (release)) once the node left its parent; the layout | as the release (the box's "drop_item" animation through GetDropAnim and its Stop: done with zWeapon, 2026-12-03); the bomb branch calls DestroyMPBombNode (inline in the release) |
| 0x251420 | 0x24d200 | `CPickup::NetworkCreate` | tests `m_isOpen` itself first (`lbu -28008($gp)` 0x251430 (release)) and returns NULL when closed; NULL-tests Create's result (0x251458 (release)) and then skips the net id and the IsNetIdUsed loop (the prototype, 0x24d228 .. 0x24d3a4, wrote the net id through its pointer even when closed); Create is called (the prototype had it inline: compiler); the net id at +0x10 | so (the prototype's quirk, writing through NULL, is gone) |
| 0x2511f0 | 0x24cfe0 | `CPickup::Create` | `new` 32 bytes; `m_timer` = 9999999 after the net id; the layout | so |
| 0x251550 | 0x24d4a0 | `CPickup::Close` | the GetMPBomb / Destroy(bomb) branch is gone (it searched the emptied list: dead in the prototype too); the bare bomb node deleted | DestroyMPBombNode() |
| 0x1f1610 | 0x1ef920 | `CTarget::GetRange` | compiler only: sqrtf inline | unchanged |

Source unchanged (the layouts and table slots only): GetEntity 0x1efb70 (the node), GetNode
0x1f00c0, DoRecycleEntity 0x1f0c40 (OnRecycleEntity +0x54), ComputeNextPosition 0x1f37e0,
UpdateNextPosition 0x1f3790, and in CPickup GetPickupNetEntityID 0x250450, GetPosW 0x250460,
GetMPBomb 0x250480, FindNetPickup 0x2505b0, IsNetIdUsed 0x250660, FindPickup 0x250740, GetClosest
0x2507e0 and GetNext(point) 0x250990 (also the node's row 3 read inline, was a call of
`CMatrix::operator()(3, 0)`: compiler), GetNext 0x250ac0, DestroyNetPickups 0x250be0,
SetVisibleByUnit 0x2513a0, GetVisibleByUnit 0x251400.

The flag bits of an inline target update are cleared in one word (`and -31`) where the prototype
cleared each in a byte: compiler.

## New and removed functions

Names from the name sheets; since 2026-12-04 the CEntity and CPickup names and remove_copy_if are the user's decisions (`approved-names.tsv`); remove_if (row 291) is not decided.

| release | function | where | what |
|---|---|---|---|
| 0x1f38f0 | `CEntity::PostPostTick(float)` (row 42) | ent_entity.cpp | empty; slot +0x24; PostTickAll calls it in its second loop (the name sheet's "third loop" should read "second loop") |
| 0x1efcf0 | `CEntity::GetHeadPosW(CPnt3D *)` (row 44) | ent_main.cpp | the cached position to the out point; slot +0x34 |
| 0x1efcd0 | `CEntity::GetNeckPosW(CPnt3D *)` (row 43) | ent_main.cpp | the same; slot +0x38 |
| 0x1f1100 | `CEntity::ClearInvalid()` (row 45), static | ent_main.cpp | `m_list.erase(remove_if(.., DeleteInvalid), end)`, then renumbers `m_index`; caller CMPExitState::Tick |
| 0x1f1210 | `CEntity::DeleteInvalid(CEntity *)` (row 46), static | ent_main.cpp | an entity with `m_id == invalidId` is deleted, true |
| 0x1f1310 / 0x1f1470 | `std::remove_if` / `std::remove_copy_if` over `list<CEntity *>` (rows 291, 47) | marks above OpenRecycler | compiler-made template instances of ClearInvalid's call; no source of their own |
| 0x250b80 | `CPickup::DestroyMPBombNode()` (row 48), static | pickup_main.cpp | the bomb node out of its parent and the texture sets, deleted, cleared; caller zSeal's new 0x298220 |
| 0x250c90 | `CPickup::TickPickups(const CPnt3D *, float)` (name: the user's decision, row 49), static | pickup_main.cpp | dropped weapons and ammo boxes count `m_timer` down (not 9999999); run out: destroyed when farther than 300 from the point, else 60 more; caller CMission::Tick |
| 0x250e30 | `CPickup::CleanupMPBomb()` (row 50), static | pickup_main.cpp | while `m_mpbombcleanup` is set: DestroyMPBombNode, then the switch cleared; callers CMission::Tick, ftsNetworkGameUninit |

Removed: `CTarget::Update` 0x1ef980, inlined (the removed mark says so). Its body stays in the
class in `zentity.h`, with the release's form (the cached positions, no NULL test); its calls
stay.

All ten new rows already have their owner in the map (`owner-guess`); the bodies confirm them
(each sits in its file's run between two paired functions of that file). Rows for
`settled-pairs.tsv`, should the coordinator want the guesses settled, are in the report.

Names brought to the user's decisions on 2026-12-04 (rows 42 to 46, 48, 50): `PurgeInvalid` is
now `ClearInvalid`, `DeleteIfInvalid` `DeleteInvalid` (also in CMPExitState::Tick, Apps/FTS/state).

## Statics

| release | prototype | static | where marked |
|---|---|---|---|
| 0x48c86c | 0x474dc8 | `CEntity::rrTargetListCount`: 3, was 2 | its fence (ent_target.cpp) |
| 0x489450 | 0x471b30 | `__vt__7CEntity`: 21 slots | above the class in zentity.h (no fence) |
| 0x48d904 | - | `CPickup::m_mpbombcleanup` (new; guess: the name and bool), inside m_mpbombnode's bounded size; only cleared in the release, never set | a comment at its definition (pickup_main.cpp) and CleanupMPBomb. The convention's `/* release 0x48d904: new; ... */` is refused by srcmarks (the data map has no row for 0x48d904: "no release address of the function or data map"), so the address is named in a deviating mark of 0x48d900 under m_mpbombnode's fence |
| 0x48d900 | 0x475cb0 | `CPickup::m_mpbombnode`: size-only for the tool (the object is unchanged; its bounded size 4..8 holds the new byte) | under its fence, naming 0x48d904 |

0x48c870 (10.0, in rrTargetListCount's bounded size) is read only at 0x1f9510.. (release), outside
this module: not this module's.

## Touched outside the module

- `src/gamez/zVehicle/zvehicle.h` (zVehicle is checked; its waiting line): CTurret's slot 1
  override is now `virtual void UpdatePosW()` copying `m_mtw`'s translation into `m_posW` (the
  release's 0x397a00), was `GetPosW() const` returning it; the slot comment above the class names
  the three new virtuals. No mark (the map row is `GetPosW__7CTurretCFv`, which src/ no longer
  defines; srcmarks keeps it "without source"). `stage4-zVehicle.md`: that row and the must-follow
  line updated.

- `src/gamez/zSeal/seal_body.cpp` (`CZSealBody::DetachBody`): `UpdatePosW()` right after the
  node's `SetPosition`, as the release (0x27ac94, after SetPosition at 0x27ac84 (release)). The
  call only, no mark; the rest of DetachBody is zSeal's. Done with zSeal (2026-12-10): seal_body.cpp:DetachBody.
- `src/gamez/zInput/remote_control.cpp` (`CRemoteCtrl::PreTick`, the smoothing branch):
  `seal->UpdatePosW()` right after `SetPosition`, as the release (0x2e0500, after SetPosition at
  0x2e04f0 (release)); the jump branch goes through TeleportTo there (slot +0x3c, 0x2e0478
  (release)), which refreshes too. The call only, no mark; the rest is zInput's.

Nothing else needed a change to compile: no code called the removed zero-argument virtuals, and
`GetPosW()` keeps its signature for its readers (about 30 files).

## Other modules must follow

- **gamez/zSeal**: CZSealBody's overrides of the new slots: PostPostTick 0x25a6d0, GetHeadPosW
  0x29dc10, GetNeckPosW 0x29db40 (release), each to be declared with exactly the base's signature
  (`void PostPostTick(float)`, `CPnt3D * GetHeadPosW(CPnt3D *)`, `CPnt3D * GetNeckPosW(CPnt3D *)`);
  CZSealBody inherits UpdatePosW. DetachBody's refresh call (above) is in; the rest of the
  function is zSeal's. `zseal.h` still
  declares `void OnRecycleEntity() {}` and `void TeleportTo(const CMatrix &) {}` in CZSealBody: they
  overrode CEntity's removed zero-argument virtuals and are now plain members nothing calls. The
  weapon drop (0x299ffc (release)) sets a dropped pickup's `m_timer` to 60 unless the byte 0x52a5a9
  (release) is set; new 0x298220 calls DestroyMPBombNode. `CZAmmoPickupInstance` (declared in
  zseal.h) has a new member at +0x24 in the release. Done with zSeal (2026-12-10): zseal.h (overrides; stale members removed); seal_env.cpp:DropItem (m_timer 60), DeleteMPBombPickup (DestroyMPBombNode); zseal.h:CZAmmoPickupInstance::m_drop_anim.
- **gamez/zWeapon**: CZAmmoPickupInstance's new members 0x336e70 (returns the record's `CZAnim *`
  at +0x24, which Destroy stops at 0x2510b4 (release); the name sheet's proposal `GetOwner`
  misdescribes it), 0x336e90 (guess Compact) and 0x337020 (guess GetNumEntries): when written,
  Destroy's anim stop (now a comment) and CleanupAmmoPickup's inline bodies become those calls.
  Done with zWeapon, 2026-12-03 (stage4-zWeapon.md): +0x24 is the box's running "drop_item"
  animation instance (`m_drop_anim`, set by DropAmmo); Destroy reads it through GetDropAnim
  (guess: the name; the sheet proposed GetOwner) and stops it, CleanupAmmoPickup calls Compact
  and GetNumEntries.
- **gamez/zInput**: CRemoteCtrl::PreTick's refresh call (above) is in; the rest of its release
  changes (it reads the cache at 0x2e04d0, the jump through TeleportTo) are zInput's. Done with
  zInput, 2026-11-29 (stage4-zInput.md): the call marked with the function, the jump through
  TeleportTo, the position read through GetPosW (the cache).
- **Apps/FTS and zFTS** (CMission::Tick, ftsNetworkGameUninit, CMPExitState::Tick in the
  release): the calls of TickPickups, CleanupMPBomb and ClearInvalid.
- Every reader of an entity position: GetPosW now returns the cache, refreshed in the release at
  four places: after PostTick (PostTickAll's second loop), at the end of both TeleportTo, in
  CZSealBody::DetachBody and in CRemoteCtrl::PreTick after their SetPosition (a scan of every slot
  +0xc call finds no other caller on an entity). A release reader that reads the node instead is
  for its module to follow.

## Behaviour risks for stage 5

- An entity's GetPosW is the position at the last refresh (PostTickAll, TeleportTo, DetachBody,
  a remote seal's PreTick), not the node's live
  translation: between a move and the next post-tick (and for a new entity before either, when it
  is 0, 0, 0) every reader sees the old value. The release's behaviour.
- Dropped weapons (60 s, from zSeal once it follows) and ammo boxes expire far from the point
  CMission::Tick passes, once Apps/FTS calls TickPickups; until then nothing expires. Done with zSeal (2026-12-10): seal_env.cpp (m_timer 60 at the weapon drop).
- Three target lists are sorted per frame (was two), and the round robin's window covers short
  lists differently (the reversed CRobin test).
- An ammo box now goes when no entry has rounds left (was: when no entry had a weapon and ammo).
- A target update no longer survives a NULL entity (none is passed in the release's flow).
- An ammo box's animation is stopped on Destroy (zWeapon, 2026-12-03).

## Corrected on the way, not release changes

- `CEntity`'s header declared zero-argument virtuals OnRecycleEntity, PreTick, PostPreTick,
  PrePostTick, Tick, PostTick and `TeleportTo(const CMatrix &)`, and OnMissionStart,
  OnMissionEnd and OnDeath ahead of the destructor: neither executable's table has them, so the
  port's table order was wrong in both. Removed; each virtual is declared once, in the release's
  slot order.
- `CRobin::setup` is defined out of its struct (it was inline in it), as the executables emit it
  in ent_target.cpp; no behaviour change.
