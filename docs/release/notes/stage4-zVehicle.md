# Stage 4: gamez/zVehicle

Files: `src/gamez/zVehicle/zvehicle.h`, `veh_turret.cpp`, `vehicle_main.cpp`. Map rows: 44 exact,
15 deviating (`notes/small-3.md`). Worker `socom-release-stage4-w8`, 2026-11-28.

Second agent: `socom-release-stage4-check-k10`, 2026-11-29: matches the release (two wordings corrected).

Method: both executables' instructions side by side (objdump listings under
`build/release/stage4-w8/`), callees and data mapped through `function-map.tsv` and
`data-map.tsv`; a call-and-constant skeleton of each pair diffed, then the differing places
read in full; every `this` offset of the turret code collected on both sides. `$gp` in the
release is 0x494670 (target_delta 0x48e7c4 (release) = $gp - 24236). Addresses without a tag
are the prototype's.

## Layouts

### CTurret (784 -> 768 bytes)

No DWARF. `ScanForTurretDefinitionHookups` allocates 768 (0x3981b4 (release)). CEntity's own
size is unchanged (the turret's first member is at +0x110 on both sides); its inside changed
(zEntity, not worked: the node pointer moved from +0x1c to +0x28, a cached position at +0x1c,
`m_velW` from +0x2c to +0x38, three new virtuals). CAiTarget (zSeal) is 96 bytes in the release
(100 before), which moves every later member down by 4 until the 16-aligned `m_mtw`. Done with zSeal (2026-12-10): zseal.h:CAiTarget (96 bytes).

| prototype | release | member | evidence |
|---|---|---|---|
| +0x110..+0x16c | same | `m_activate` .. `m_trigger` | unchanged accesses (ctor, Init, Rotate) |
| +0x170 | +0x170 | `m_target` (CAiTarget, 100 -> 96 bytes) | `CAiTarget()` on +0x170 in both ctors; AcquireTarget clears a byte at +0x1cd (release) |
| +0x1d4 | +0x1d0 | `m_aiParams` | ctor defaults 464..520 (release), were 468..524; Init's copy; Fire reads accuracy +0x1d4 (release) |
| +0x210 | +0x20c | `m_cone` | ctor 540..552 (release), were 544..556; PreTick |
| +0x248 | +0x244 | `m_tan_half_fov` | Init's store 0x398648 (release); PreTick |
| +0x24c / +0x250 / +0x254 | +0x248 / +0x24c / +0x250 | `m_ammo`, `m_weapon`, `m_shots` | Init, Fire, the ctor |
| +0x260 .. +0x2f4 | same | `m_mtw`, `m_wtm`, `m_firepos`, `m_aimdir` | unchanged accesses (16-aligned matrix) |
| +0x2f8 | - | `m_aimdot` (removed) | no float access at +0x2f8 in the release; Rotate and Tick use bit 3 instead |
| +0x2fc | +0x2f8 | `m_holdfire` | ctor store 0x3989b8 (release); every enabled test |
| +0x300 (byte) | +0x2fc (word) | `m_active` bit 0, `m_enabled` bit 1, `m_triggered` bit 2: retyped to `u32` bits | `lw`/`sw` +0x2fc everywhere (0x397a3c, 0x397ecc (release)); the ctor clears the word (0x398914 (release)) |
| - | +0x2fc bit 3 | `m_aimed` (new): the barrel is on target | Rotate sets it (0x397678 (release)) or clears it (0x39766c (release)); Tick reads it (0x397c30 (release)) |

The header carries a `release:` mark at each moved, retyped, new member and a line for the removed
one. `CTurretDef` stays 400 bytes (Init's stride, the exact `CTurret::Init(const char*, const
char*)` pair).

Port size (socom-release-align-a1, 2026-11-29): with `CMatrix` 16-aligned (`stage4-zMath.md`,
"CQuat and CMatrix are 16-aligned") the port's CTurret is 960 bytes (was 956), `m_mtw` at +0x320
(was +0x31c), 16-aligned as in the executables; the offset differs from +0x260 by the port's larger
CEntity (480 bytes against 272: the 24-byte strings).

The turret's table `__vt__7CTurret` (0x473090 / 0x48aaf0 (release)) has 21 slots, was 18: the
three new CEntity virtuals (0x1f38f0 after PostTick, 0x1efcf0 and 0x1efcd0 after GetTargetPosW)
shift ComputeNextPosition to slot +0x28 and the later CEntity slots by 3. Named in the ctor's
mark (the table has no fence).

## Deviating

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x1a2e90 | 0x1a2e80 | `CVehicleRdr::Load` | compiler only: two float to int conversions inline (`cvt.w.s` 0x1a3084, 0x1a3610 (release)) | unchanged |
| 0x396dc0 | 0x37a2a0 | `CTurret::SetTarget` | the old target is tested with CAiTarget's new validity check 0x300940 (release) before the unused lookup | the prototype's alive test stands in (the check is zSeal's, not written). Done with zSeal (2026-12-10): veh_turret.cpp:CTurret::SetTarget. |
| 0x396e70 | 0x37a360 | `CTurret::AcquireTarget` | the sight test (inlined twice) drops the view cone, the walkable-shadow quarter and the moving double: cell not inside, chance 1 or a quarter on soils 2, 4, 5, 12, a draw of `Rfloat {0, 1}` (new ctor 0x17d9a0 (release)); the current and replaced targets go through 0x300940; a byte at m_target +0x5d is cleared at the end (0x39724c (release)) | the new `turret_sees(CEntity *)`; the alive test for 0x300940; the byte clear is a comment (the member is not in the source's CAiTarget). Done with zSeal (2026-12-10): veh_turret.cpp:CTurret::AcquireTarget (IsTargetValid; m_miss_count cleared). |
| 0x397280 | 0x37a9b0 | `CTurret::Rotate` | the aim runs from `m_firepos` (was the barrel's position through `m_mtw`) and is normalized (0x397308 (release)); the result is `m_aimed`: set when both limits hold or a new static switch 0x48e7bc (release) (set to 1 on first use, never cleared) is on; else the aim becomes the barrel's forward axis and the bit is cleared; no dot product | so (`always_aimed`, guess: the name); the dead copy of the wanted aim is kept as a comment |
| 0x3976a0 | 0x37ae70 | `CTurret::Fire` | no shot without a free projectile (0x397714 (release), also no new fire wait); the fire animation always gets `&m_velW`, the round `&CPnt3D::zero` (the prototype passed `use_vel ? &m_velW : &zero` to both); a new byte static 0x48e7b4 (guard 0x48e7b8 (release)) set to 0 and never read; the spread limit 0x3e89309c (about tan 15 degrees), was 0x3eba5a47 (tan 20) | so |
| 0x397880 | 0x37b070 | `CTurret::SampleDynamics` | `m_velW` +0x38 (release), was +0x2c | source unchanged (zEntity's layout) |
| 0x397a00 | 0x37cfc0 | `CTurret::GetPosW` | copies `m_mtw`'s translation into CEntity's cached position (+0x1c) and returns nothing (`jr ra` without v0), as CEntity's own slot 0x1effc0 (release) does | so, since zEntity's stage 4 (2026-11-29, `stage4-zEntity.md`): the override is `CTurret::UpdatePosW` (CEntity's slot 1, guess: the name) inline in `zvehicle.h`; still "without source" for the tool (src/ no longer defines a `CTurret::GetPosW`), so its comment carries no mark |
| 0x397a20 | 0x37b1f0 | `CTurret::Tick` | aimed is `m_aimed` (aimDotThreshold gone); Rotate runs first, then after the validity check the target must pass the same sight test (0x397b3c-0x397c00 (release)) before the line, the trigger and the shot; the trigger re-arm sums in float | so; the alive test for 0x300940 |
| 0x397e60 | 0x37b5d0 | `CTurret::PreTick` | the layout (cone -4, flags word) and `_is_active` inlined one level less | source unchanged |
| 0x398130 | 0x37b8c0 | `CTurret::ScanForTurretDefinitionHookups` | `new` of 768 bytes | source unchanged |
| 0x398250 | 0x37b9e0 | `CTurret::Init` | no "AK47" weapon override (the switch, its guard and the literal are gone); ammo before weapon; the layout | the override deleted |
| 0x398670 | 0x37be30 | `CTurret::CTurret` | the flags word cleared with the defaults; the layout; the re-arm sums in float | the four bits cleared |
| 0x398a80 | 0x37c250 | `CTurret::LoadTurrets` | CWorld's offsets (+16: the node list at +27548 (release), was +27532) | source unchanged |
| 0x398d80 | 0x37c550 | `CTurretDef::Parse` | compiler only: the re-arm sums in float | unchanged |
| 0x3994f0 | 0x37ccf0 | `CTurretDef::CTurretDef` | default accuracy 0.8 (0x3f4ccccd, 0x3996f8 (release)), was 0.6; the re-arm sums in float | 0.8 |

The float sums: the prototype adds the trigger's marker and down time in double (`fptodp`,
`dpadd`, `dptofp`), the release with `add.s`. Every game-code `dpadd` call of the prototype (26:
zSeal 18, zVehicle 6, zCamera, zInput) is gone in the release, also in unworked modules, so this
is the compiler's; the double sum of two floats rounds to the float sum, so `turret_rearm` now
adds in float and serves both.

## New and removed functions

None (GetPosW's stage 2 "new" row was corrected to the deviating pair above).

## Statics

| release | prototype | static | where marked |
|---|---|---|---|
| - | 0x476898 / 0x47689c | `weapon_override$2011` and its guard (removed with the override) | Init's mark and its fence |
| - | 0x460680 | `@3198`, `"AK47"` (removed) | Init's mark |
| - | 0x4768a0 / 0x4768a4 | `aimDotThreshold$2078` (0.95) and its guard (removed) | Tick's mark and its fence |
| - | 0x4768a8 / 0x4768ac | `use_vel$2120` (1) and its guard (removed) | Fire's mark and its fence |
| - | 0x4768b0 / 0x4768b4 | `_vel$localstatic3$is_moving` (900) and its guard (removed with the moving test) | AcquireTarget's mark |
| 0x48e7b4 / 0x48e7b8 | - | Fire's new byte static (0, never read; guess: the old velocity switch, `use_vel`) and its guard; 0x48e7b4 has its own map row since 2026-12-11 (a settled new row, 1 byte) | a new mark under the fence of `use_vel$2120`; the guard in Fire's mark |
| 0x48e7bc / 0x48e7c0 | - | Rotate's new `always_aimed` (1) and its guard (guess: the name) | Rotate's mark and its definition |
| 0x48e7b0 | 0x476894 | `turret_debug_mask`: an exact pair of 4 bytes since the new row at 0x48e7b4 bounds it (was size only) | none needed |
| 0x48e7c4 / 0x48e7c8 | 0x4768b8 / 0x4768bc | `target_delta` (exact) and its guard (`unsure`, order only: the same guard) | none |

Absolute offsets in the port: the port's `CEntity` is 456 bytes (the executables' is 272) and
the source's `CAiTarget` is still 100 bytes, so the turret's absolute offsets match neither
executable until zEntity and zSeal are worked; no code depends on an absolute offset (the
offsets in this note are the executables'). `GetRootPart`'s slot in the CZSealBody table moved
from +100 to +116 (zBody / zSeal), as NormalizeToTerrain's call shows (0x2547e4 (release)). Done with zSeal (2026-12-10): zseal.h:CAiTarget 96 bytes; GetRootPart slot.

## Touched outside the module

Nothing.

## Other modules must follow

- **gamez/zSeal**: `CAiTarget::IsTargetValid` (0x300940 (release), the user's name, row 77) is called by SetTarget,
  AcquireTarget (twice), Rotate and Tick; when zSeal writes it, these five places replace the
  alive test with it. CAiTarget's release layout (96 bytes; the bits at +0x5c..+0x5e) must give
  the byte at +0x5d that AcquireTarget clears at its end (0x39724c (release)). Done with zSeal (2026-12-10): veh_turret.cpp:SetTarget / AcquireTarget / Rotate / Tick; ai_target.cpp; zseal.h:CAiTarget::m_miss_count.
- **gamez/zEntity**: CEntity's layout and its three new virtuals; GetPosW's new form (fill the
  cached position at +0x1c, no return value) and CTurret's override with it. Done in zEntity's
  stage 4 (`stage4-zEntity.md`).
- **gamez/zAI** (`ai_main.cpp`): `Rfloat::Rfloat(float min, float max)` 0x17d9a0 (release), which
  the sight test uses; the port's `turret_sees` builds the `{0, 1}` pair directly. Done in zAI's
  stage 4 (`stage4-zAI.md`): `turret_sees` constructs it with `Rfloat(0.0f, 1.0f)`.

## Behaviour risks for stage 5

- Turrets now see through any cell that is not inside regardless of their view cone, and fire
  as soon as the trigger and timer allow (`always_aimed` makes every turret count as aimed): the
  release's behaviour, but a visible change from the prototype.
- Until zSeal writes IsTargetValid, the alive test stands in. The release's check (0x300940)
  answers false for no entity, a dead one (+221 bit 3), or a seal (+16 == 2) whose controller
  (+0xc0) is an AI (its virtual +0x30 true) and whose AI object (virtual +0x38) has bit 0 or 1 of
  its +0x281 set. So the stand-in gives the same answer for every non-seal and every unflagged
  seal, and only wrongly accepts such flagged seals. Done with zSeal (2026-12-10): veh_turret.cpp (IsTargetValid).
- No shot (and no new fire wait) when the projectile pool is empty.

## Corrected on the way, not release changes

None.
