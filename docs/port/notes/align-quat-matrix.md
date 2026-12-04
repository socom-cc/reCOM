# CQuat and CMatrix are 16-aligned

Decided by the user 2026-12-03; done by `socom-port-align-p1`. Its own change, so that it can be
reverted alone. Scratch (scripts, probe, scans; untracked): `build/port/align-p1/` (`dwarf_align.py`,
`members.py`, `probe.cpp` / `probe.sh`, `classdump.sh` / `classdiff.py`, `scan.sh`, `scan64.sh` /
`diff64.py`, `ctx.sh`, `fn.sh`, `qbase.sh`, `alloc.sh`).

## Evidence

From the executable's own debug data (`debug graph --rows`, read by `dwarf_align.py`):

- Every member of type `CQuat` or `CMatrix` sits at a multiple of 16, and where the member in
  front ends short of it, the gap is padding:

  | class | member | offset | member in front ends at | gap |
  |---|---|---|---|---|
  | `CEntity` | `m_quat` | +0x50 | +0x44 (`m_velR`) | 12 |
  | `CEntity` | `m_next_quat` | +0x70 | +0x6c (`m_next_velw`) | 4 |
  | `CZBodyPart` | `m_saved_rot` | +0x40 | +0x34 (`m_saved_pos`) | 12 |
  | `CCoreState` | `objMtx1` | +0x20 | +0x11 (`m_showingTB`) | 15 |
  | `zdb::CLightMap` | `m_worldToUV` | +0x110 | +0x104 (`m_pTex`) | 12 |
  | `zdb::CClutterAnimManager` | `m_matrix` | +0x10 | +0x1 (`m_CellAnimate`) | 15 |
  | `CZNewHudMap` | `m_matrix` | +0x90 | +0x88 (`m_radar_distance`) | 8 |
  | `CSealCtrl` | `m_remote_goal_quat` | +0x210 | +0x208 (`m_remote_goal_pos`) | 8 |

- Every class holding one has a size that is a multiple of 16 (also `CLook` 128,
  `zdb::tag_CAMERA_PARAMS` 144, `zdb::tag_NODE_PARAMS` 96, `CZSealBody` 4416, `CEntity` 272).
  The ten `CMatrix` locals with a frame slot are at `sp` + 48, 64, 112 or 160.
- Statics: `zero__5CQuat` 0x44f4b0, `identity__5CQuat` 0x44f4c0, `identity__7CMatrix` 0x44f4e0,
  `m_stack__6CStack` 0x4d7960, the four `dQlook*` tables 0x5086e0..0x508920: all 16-aligned.
- Not a size rule of the compiler: `CPnt4D`, also 16 bytes of floats, is 4-aligned in the same
  data (`CWind::m_Wind` +0x1c right after `m_Azimuth`, `CWind` 104 bytes, `C2DString` 136). DWARF 1
  has no alignment attribute, so it cannot show how the source spelled it; the alignment belongs
  to these two classes. `CPnt4D` and `CPnt3D` are left alone.
- `CSealAnim`'s pose stack: the constructor mallocs 8464 bytes (`li a0,8464`, 0x26e600), which
  is the size of `SEALANIM_STACK` with 16-aligned `CQuat`s (the port allocated 8264 before).

## The spelling

`} __attribute__((aligned(16)));` after each class body in `src/gamez/zMath/zmath.h`, with no
`SOCOM_PORT` guard: Metrowerks and GCC both take it (Sony's `libvu0.h` types use it), so one
spelling serves both compilers. `alignas` is C++11, which Metrowerks does not have.

Removed because of it: the two hand-written pads of `CAiSSuspended` (`zai.h`, `m_pad_28[8]`,
`m_pad_71[15]`, no other users); its layout is unchanged (128 bytes, the matrix at +0x30, the
bits at +0x70). No other hand-written pad next to a `CQuat` / `CMatrix` member exists in `src/`.

## Build flags

`-faligned-new=16` in every build entry point that compiles game code:

- `port/CMakeLists.txt` (`SOCOM_PORT_FLAGS`): used by `port/tools/link.sh`, `socom-run.ps1`,
  `port/docker/build-port.sh`, `gate.ps1` (through `fake.sh` / `hook.sh` / the test-hook
  `build.sh` files, which all configure this CMake project), `default.sh`, `fpbuild.sh`, and the
  test sources the CMake options add (`port/test/*.cpp`).
- `port/tools/sweep.sh` (its own command line).
- `port/tools/dev/env.sh` (`SOCOM_CXXFLAGS`): the hook objects `hook.sh` compiles itself, and
  `ccm.sh`, `ccs.sh`, `laycheck.sh`.

Not changed: the toolchain self-test in `tools/_socom/port_toolchain.py` (no game code) and the
`port/compat` sources (no game headers, no such class).

Why: GCC for this target has `__STDCPP_DEFAULT_NEW_ALIGNMENT__` 8 (`__BIGGEST_ALIGNMENT__` 8);
without the flag every `new` / `delete` of a 16-aligned class (`CEntity`, every node, the
cameras, ...) calls libsupc++'s `operator new(size_t, align_val_t)` and friends (checked on a
probe: `_ZnwjSt11align_val_t`, `_ZnajSt11align_val_t`, `_ZdlPvjSt11align_val_t`), past the game's
`operator new` (`Apps/FTS/main.cpp`, 0x140ef0). Metrowerks has no aligned new. With
`-faligned-new=16` the macro is 16 and GCC calls the plain `_Znwj` / `_Znaj`; the linked port has
no `align_val_t` symbol and no game object references one.

## Allocation

- The game's `operator new`: `twelve_pool` and `four_pool` serve only requests of exactly 12 and 4
  bytes (`_zmalloc::acquire`, `zsys.h`), never a class whose size is a multiple of 16; the rest
  goes to `_new`, which calls newlib's `malloc`. `operator new[]` is `_new_vec` (`malloc`);
  `_malloc` and `_calloc` are `malloc`; `_memalign` gives what it is asked.
- newlib's `malloc`: `MALLOC_ALIGNMENT` is 16 for `__mips__` in the pinned toolchain's
  `sys/config.h`, and the linked `_malloc_r` rounds the request with `+ 4 + 15` (`addiu a2,a1,19`
  at its head): 16-aligned blocks.
- `new[]` of a 16-aligned class with a destructor puts a 16-byte cookie first (probe), so the
  elements stay aligned. `delete` with a size goes to libsupc++'s `_ZdlPvj`, which jumps to the
  game's `_ZdlPv`.
- Statics: GCC aligns them. In the linked port `CQuat::identity` was 8 mod 16 (and the four
  `dQlook*` tables); all are 16-aligned now.
- Stacks: GCC keeps `sp` 16-aligned and aligns the slots. Two thread stacks had no alignment and
  are 16-aligned now, as `load_thread_stack` and the power-off thread's `g_stack` already were
  (`net_tick_thread_stack`, `game_main.cpp`, ELF 0x4c5d60; `net_init_thread_stack`,
  `zNetMedius.cpp`, ELF 0x513b30, which the port's link had at 8 mod 16), under `#ifdef
  SOCOM_PORT` like `load_thread_stack`. The voice thread's stack is a `new unsigned char[0x1f400]`
  (`malloc`); the stack sizes passed (0x10000, 0x19000, 8000) are multiples of 16.
- Placement new into game storage: `CZSealBody::ReCreate` rebuilds the seal in its own block;
  the other placement news (`Particle::Instance`, `CCharacterType`, `DiIntersect`,
  `ActionItem`) are of 4-aligned classes.

## Layouts (port, before -> after)

Measured with the port's compiler (`probe.cpp` for the members, `-fdump-lang-class` over every
unit for the sizes): 43 classes change size or alignment. Against the DWARF sizes:

| class | port before | port after | executable (DWARF) |
|---|---|---|---|
| `CZBodyPart` | 68, `m_saved_rot` +0x34 | 80, +0x40 | 80, +0x40 |
| `CCoreState` | 180, `objMtx1` +0x14 | 192, +0x20 / +0x60 | 192, +0x20 / +0x60 |
| `zdb::CClutterAnimManager` | 92, `m_matrix` +0x4 | 112, +0x10 | 112, +0x10 |
| `CLook` | 116 | 128, `m_quat0` +0x20, `m_dquat` +0x40 | 128, the same |
| `zdb::tag_CAMERA_PARAMS`, `zdb::tag_NODE_PARAMS` | 144, 96 (4-aligned) | the same, 16-aligned | 144, 96 |
| `zdb::CCamera`, `zdb::CCell`, `zdb::CLight`, `zdb::CModel`, `CLoadMenu` | 1260, 244, 240, 212, 3480 | 1312, 256, 256, 224, 3520 | the same sizes (offsets still differ: `CNode`, below) |
| `SEALANIM_PART` / `_FRAME` / `_STACK` (no DWARF) | 32 / 1032 / 8264 | 32 / 1056 / 8464 | 8464 (the malloc above) |
| `CAiSSuspended` (no DWARF) | 128, +0x30 (pads) | 128, +0x30 (no pads) | 128 (`new(128)` 0x2dc938) |
| `CPipe::tag_DelayedNode`, `zdb::CClutter`, `zdb::tag_GlobalLight` (no DWARF) | 112, 112, 128 | the same, 16-aligned | stride 0x70 (`CAlpha::Add`) |

Offsets now equal, size still different:

- `CEntity` 456 -> 480 (272): every offset from `m_quat` +0x50 to `m_SOPList` +0xe8 is now the
  executable's (they were 4 to 16 short); the size differs by the ten `CSaferStr` strings.
- `CZNewHudMap::m_matrix` +0x88 -> +0x90; size 3680 against 3760 (other members).
- `CSealCtrl::m_remote_goal_quat` +0x20c -> +0x210. Its size was 576, the executable's, by
  coincidence: GCC's four-byte enums put `m_look_data` at +0x28 (`m_look_mode` / `m_look_type`
  are one byte each in DWARF, `m_look_data` +0x24) and so `m_remote_goal_pos` at +0x200 (+0x1fc),
  and `m_camState` / `m_menustate` four bytes apart (+0x220 / +0x221 in DWARF); the 4-aligned
  quaternion made the differences cancel from `m_hotswapL1` (+0x224) on. Now `m_hotswapL1` is at
  +0x228 and the size 592, and `CSealCtrlAi` (1488 = DWARF before, `m_holdCover` +0x240) is 1504
  with its own members 4 after DWARF's (`m_holdCover` +0x244, in `CSealCtrl`'s tail padding). No
  code uses these offsets as numbers (the `+0x240` in `zseal.h` / `zinput.h` are comments);
  one-byte enum members in `CSealCtrl` would bring them back.

Still different (the classes' other port differences): `CTurret` 948 -> 976 (`m_mtw` +0x320
against +0x260: `CEntity`'s strings), `CZSealBody` 4600 -> 4656 against 4416 (`m_fwdlook` +0x1040
against +0xf60), `zdb::CNode` 188 -> 208 against 192 (GCC puts the vtable pointer first and the
now 16-aligned `tag_NODE_PARAMS` base after it at +0x10; Metrowerks has the base at 0), and so
`zdb::CLightMap` 368 against 384 (`m_worldToUV` +0x100 against +0x110), `zdb::CWorld`, `COurGame`,
the menus (`CGameMenu`, `CExitMenu`, ...), `CHUD`; `CBlink` 128 against 144 (GCC puts a derived
class's members in its base's tail padding, Metrowerks does not).

## Raw data read as these types

A 16-aligned type lets GCC copy with 64-bit `ld` / `sd`, an address error at a 4-aligned address
on the EE. Places where a `CQuat` / `CMatrix` comes from storage that is not 16-aligned, now
copied first:

- `CZSIObject::GetRotRaw` / `GetRotFast` (`si_object.cpp`): `Read(unsigned char *, ...)` (0x1dd740)
  leaves `m_rotations` inside the script data at 4 + 12 * positions; the keys are copied out
  byte-wise (`si_rot_key`, a `memcpy` from a `u8` pointer: `ldl` / `ldr` / `sdl` / `sdr` in the
  build). The archive path (`Read(CZSIScript *, CZAR &)`) mallocs the keys.
- `apply_script_frame` (`zanim_cmd_tick.cpp`, under `zAnimObjectMotionTick`): the record's
  quaternion is copied into a local before `CQuat::Mul` (the ELF passes the record itself).
- `Particle::Render` (`zparticle_instance.cpp`): the camera's `m_mtxSet` is passed as a `CMatrix`;
  in the port's `CCamera` it is at +0x2d8, 8 mod 16 (it was +0x2b0 before the change, by chance;
  the ELF's +0x2c0 is 16-aligned). The matrix is copied into a local `CMatrix` first.

Checked and left: the other casts to these types are `CClutter::Rotation()` / `AnimRotation()`
(rows 0 and 1 of a `CMatrix`), and no cast of file, command, network or save data to a class
holding one exists (`node_io.cpp` copies params by value, `CSaveLoad` reads with `Fetch` into the
objects, `seal_create.cpp`'s `buffer` is an entity pointer).

Not changed: `tag_ZCAM_MTX_SET` itself is 16-aligned in the executable too (`CCamera::m_RangeScale`
ends at +0x2bc, `m_mtxSet` is at +0x2c0, its size 0x110), as are `m_guardBand_min` (+0x480 after
+0x478); the port's are 4-aligned. Nothing in the port reads them with 128-bit accesses
(`libvu0.c` is C), so this is a lead, not a defect.

The comments of `CQuat::Apply` (`zmath_main.cpp`) and `Vu0MatrixInverseWithUniformScale`
(`zmath_matrix.cpp`) said GCC does not align these classes; they now say the copies into aligned
locals are kept (a `lqc2` from a misaligned operand reads the rounded-down address silently).
Older notes (`audit-small-c.md` #92, `collide.md`) describe the state before this change.

## 128-bit and 64-bit accesses (the CMake build's game objects, before and after)

- `lq` / `sq` / `lqc2` / `sqc2` with a base other than `sp`: 14 before, the same 14 after, none
  new: `CDIPoly::GetIntersect` (a5 = sp+48, a6 = sp+32), `CDIBBox::GetIntersect` (a2 = sp+32),
  `CBBox::GetIntersect` (v0 = sp+32), `CQuat::Apply` (v0 = sp+32, v1 = sp+16),
  `Vu0MatrixInverseWithUniformScale` (v0 = sp+64), each frame a multiple of 16: the aligned locals
  the hand-written VU0 blocks copy their operands into. GCC emits no `lq` / `sq` of its own.
- 64-bit `ld` / `sd` not on `sp`: 252 function / mnemonic counts grew (205 functions, 518 -> 758
  lines of `scan64.sh`), none fell. They are copies and paired word stores on objects GCC now
  knows to be 16-aligned (`this` of a holder, its members, the statics, `CNode`s from
  `CZAnim::GetNode`, the camera from `CWorld::m_world`). Every function reading raw data was
  looked at (`ctx.sh`: the zAnim command handlers `zAnimObjectMotionTick`,
  `CCamera::CmdBeginParams` / `CmdTickParams`, `CTGoto::End`, `CTMove::Begin`, `CTMacro::Tick`,
  `CTSetMode::Tick`, `CftsPlayer::CmdTickIndoorsTest`; the loaders `CNode::Read` /
  `CreateInstance`, `CLight::Read`, `CModel::Read`, `CSaveLoad::Load`, `CCoreState::Load`,
  `LoadThreadEntry`, `ReadMotionRdr`, `CMission::LoadVehicle`, `CVehicleRdrEntry::GetStartMatrix`,
  `InitNodeParams`; the network and event paths `CZSealState::IncrementalUpdateRemoteSeal`,
  `RemoteRespawn`, `RemoteWeaponDamage*`, `CRemoteCtrl::PreTick`, `CSealCtrlAi::HandleEvent`): the
  new `ld` / `sd` there read objects, `sp` locals or statics; the command, file and packet data
  stay `lw` / `lbu` / `ldl` / `ldr`. The raw readers above are the ones that needed a copy.

## Checks

Sweep `units total 241 ok 241 fail 0`; link `exit=0 undefined=0 multiple=0`; `audit docblocks`,
`guard provider`, `audit independence --strict`, `audit docs --strict`, `audit source-trace`: ok.

## What only a boot can show

Compiled, linked and reasoned through, not booted. Screens and actions that run the changed
code: every entity, seal and node (their layouts moved), the SI-object rotations (soft-image
scripts: cut-scene and menu object animation), the zAnim object motion command with a rotation
(`OBJECT_MOTION` scripts), the seal animation stack (any animated seal), particles (smoke,
explosions), the network tick and init threads (online / LAN only), and `CAiSSuspended` (an AI
suspended and resumed).
