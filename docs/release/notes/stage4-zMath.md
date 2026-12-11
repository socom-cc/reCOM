# Stage 4: gamez/zMath

Files: `src/gamez/zMath/zmath.h`, `zmath_main.cpp`, `zmath_matrix.cpp`, `zmath_pnt3d.cpp`,
`zmath_trig.cpp`. Map rows: 37 exact, 15 deviating, 1 removed (`notes/small-3.md`). Worker
`socom-release-stage4-w8`, 2026-11-28.

Second agent: `socom-release-stage4-check-k10`, 2026-11-29: three small faults (two data marks, ToEuler's literal, the rotation target of a stand-in in seal.cpp), corrected by the worker; with that, matches the release.

Method: both executables' instructions side by side (objdump listings under
`build/release/stage4-w8/`), callees and data mapped through `function-map.tsv` and
`data-map.tsv`; every caller of a library helper counted over the whole text of both images.
Addresses without a tag are the prototype's.

## Layouts

None changed. `CPnt3D`, `CQuat`, `CMatrix`, `CFRect`, `Rfloat` keep their layouts
(`changed-layouts.tsv` calls CPnt3D unchanged; the data map's offset change on `zero__6CPnt3D` is
an artefact, below). The port now declares `CQuat` and `CMatrix` 16-aligned, as both executables
have them ("CQuat and CMatrix are 16-aligned", below).

## How a compiler difference was told from a source difference

Three kinds occur. For each, the same source produces both executables' instructions, and the
release made the change in units nobody has touched as well:

| kind | concrete case | the whole image |
|---|---|---|
| `sqrtf` inline | `CPnt3D::Normalize()` 0x222d40 / 0x226660 (release): the same `lwc1`/`mul.s`/`adda.s`/`madd.s` sum of squares, the same zero test, `div.s`, three stores; the prototype `jal sqrtf` (so it keeps a frame and copies `this` into s0), the release `sqrt.s` (a leaf without a frame, `this` stays in a0) | game code calls `sqrtf` 151 times in the prototype (zSeal 63, zMath 18, zAnim 14, zCamera 11, zAI 10, ...) and 0 times in the release; the 5 calls left are the library's own |
| float to int inline | `exp_tl` 0x222f90 / 0x226890 (release): the clamp, `x * m_exp_scl`, the index `(s32)f`, the two table loads and the interpolation in the same order; `jal fptosi` against `cvt.w.s`/`mfc1`, so no frame and no saved $f20 | game code calls `fptosi` about 690 times in the prototype, 0 in the release (19 library calls left) |
| `fabs` of a float | `CMatrix::ToEuler` 0x221e30 / 0x2257d0 (release), the pole branch: both executables call the absolute value twice, once per branch, and negate once on one branch and once after; the prototype calls `fabs` on the double pi/2 and flips the sign in double before `dptofp`, the release calls `fabsf` and flips with `neg.s`. The `|m21| < 1` test on the double stays `fabs` in both | `fabs` callers fall from 33 to 10 and `fabsf` callers rise from 127 to 164 across the image (zInput's 9 `fabs` calls are `fabsf` calls in the release); the change follows the translation unit, not the site: every `fabs` of a float became `fabsf` in the converted units (zAnim, zCamera, zFTS, zGraph, zInput, zMath, zNode), none in `seal_body.cpp` (`FindValidReticleGotoLoc`, 0x2799b0, 0x2799d4 (release)) or `zui_2d.cpp` (`CScrollText::Tick` 0x3a58b4, `CUIListBox::Tick` 0x3aad94, 0x3aadd4 (release)), which keep `fptodp` / `fabs` / `dptofp`: a header or include effect (a `float fabs(float)` visible in some units only) |

So the rows below whose only differences are these are `deviating; compiler only`. The counts:
`sqrtf` 151 -> 0, `fptosi` 695 -> 0, `fabs` 33 -> 10, `fabsf` 127 -> 164. Convention (settled by
the checker `socom-release-stage4-check-k10`): a `fabs` of a float that became `fabsf` is the
unit's header effect, compiler only, and the source is written so that `fabs` takes a float
(it is `fabsf` where the unit sees the float overload, `fabs` on the promoted double where it
does not). `stage4-zGraph.md` wrote its case as a source change (`fabsf` in `graph_tree.cpp`);
both give the same result.

## Deviating

All fifteen are compiler only:

| release | prototype | function | what differs |
|---|---|---|---|
| 0x223c40 | 0x220170 | `zdb::CCircleClip::CircleSegmentClip` | two `sqrtf` inline (0x223cbc, 0x223d70 (release)); without the calls two arguments stay in a0/t1 and the frame is 32 bytes smaller, so every saved register shifts by one |
| 0x2240e0 | 0x220750 | `CQuat::Ln` | `sqrtf` inline (0x224140 (release)); the branch around the two `atan2f` calls is scheduled differently |
| 0x2241e0 | 0x220860 | `CQuat::Exp(const CPnt3D *, float)` | `sqrtf` inline; the angle argument stays in $f12; `CPnt3D::zero`'s address |
| 0x2242c0 | 0x220940 | `CQuat::Exp(const CPnt3D *)` | `sqrtf` inline; `CPnt3D::zero`'s address |
| 0x2245e0 | 0x220c60 | `CQuat::Slerp` | `sqrtf` inline in the near-parallel path (0x224780 (release)) |
| 0x224930 | 0x220fa0 | `CQuat::Align` | `sqrtf` inline (0x224b8c (release)); `CPnt3D::zero` |
| 0x224e70 | 0x2214e0 | `CQuat::Normalize()` | `sqrtf` inline |
| 0x224ee0 | 0x221540 | `CQuat::Normalize(CQuat *) const` | `sqrtf` inline |
| 0x2257d0 | 0x221e30 | `CMatrix::ToEuler` | the pole branch's `fabs` of the float pi/2 is `fabsf`, the sign flips in float (0x225890-0x2258c4 (release)). The source was `f64 half_pi = fabs(1.5707963705062866)`, a double that could only give `fabs`; it is now `p->x = -(f32)((f32)m21 < 0.0f ? -fabs(half_pi) : fabs(half_pi))` with `half_pi` a float 1.57079637f: the prototype's instructions (two `fabs` calls of the promoted double, the flip in double, `dptofp`, `neg.s`; 0x221ef0-0x221f40) and the release's (two `fabsf` calls, `neg.s`, `neg.s`) both follow from it; `m21` stays double (both keep `fptodp` / `fabs` / `_dpflt` for the `|m21| < 1` test) |
| 0x2259c0 | 0x222040 | `CMatrix::ToQuat` | both `sqrtf` inline; a leaf without a frame |
| 0x225db0 | 0x222490 | `CPnt3D::DistToVector(..., float *)` | both `sqrtf` inline; the zero return scheduled before the branch |
| 0x226080 | 0x222750 | `CPnt3D::DistToVector(..., CPnt3D *, float *)` | the same |
| 0x2265f0 | 0x222cb0 | `CPnt3D::Normalize(CPnt3D *) const` | `sqrtf` inline; a leaf |
| 0x226660 | 0x222d40 | `CPnt3D::Normalize()` | `sqrtf` inline; a leaf |
| 0x226890 | 0x222f90 | `exp_tl` | `fptosi` inline; a leaf |

The marks are under each fence (`deviating; compiler only; ...`).

## Removed

| prototype | function | why |
|---|---|---|
| 0x220610 | `CQuat::Pow(float, CQuat *)` | its only caller, `CZSealBody::NormalizeToTerrain` (0x24f9a0; 0x254500 (release)), no longer calls it: the release interpolates `CPnt3D::unit_y` toward the terrain normal by the weight (`CPnt3D::Interp`) before the inverse rotation and `Align`. Definition and declaration deleted; the fence stays with `release: removed` |

## Statics and data

- `zero__6CPnt3D` (0x44f530 / 0x467400 (release), data map `deviating`, `offset-changed`): not a
  release change. The 12 bytes are zero in both; the "offset change" comes from aligned-only
  witnesses in deviating functions outside zMath (`data-pairing.md`), and `changed-layouts.tsv`
  calls CPnt3D unchanged. A `deviating; source unchanged` mark at its definition
  (`zmath_pnt3d.cpp`) says so.
- `vu0_CodeSegment` (0x426480 / 0x43ea80 (release), `deviating`, `section-changed`): zMath only reads
  the label (`zMath_Init` uploads the microcode, an exact pair). The label is defined in
  `src/gamez/zRender/zrndr_vu0.vsm` (zRender); the microcode words after it do differ (the first
  words: its DMA tag 0x700000e5 -> 0x700000fa, 229 -> 250 qwords; the jump table entries
  0x40000119 -> 0x4000011d, ...), so the change belongs to zRender's microcode, not to zMath. The
  data map names `zmath_main.cpp` only because `zMath_Init` reads the label; a mark at the extern
  declaration there names 0x43ea80 and says the change is the `.vsm`'s. `srcmarks.py` rejects it
  as "not under the fence of vu0_CodeSegment": the label has no fence anywhere in `src/` (it is
  defined in the `.vsm`), so no mark can satisfy that rule here.

## Touched outside the module

- `src/gamez/zSeal/seal.cpp` (zSeal, not worked), `CZSealBody::NormalizeToTerrain`: the call
  `tilt.Pow(w, &GetRootPart()->m_rot)` would no longer compile. It now does the release's main
  path: `unit_y.Interp(&m_last_altitude.m_norm, w, &lerp)` before the inverse rotation,
  `Align(unit_y, n)`, and the result goes to the root part's node:
  `GetRootPart()->m_node->SetRotation(tilt)` (0x2547fc (release); `Pow` wrote the part's `m_rot`,
  +16). No stage 4 mark there.

## Other modules must follow

- **gamez/zSeal** (`CZSealBody::NormalizeToTerrain`, 0x254500 (release)): the rest of the release's
  rewrite: for posture 2 (byte +285) unless the base animation is 19 or 25, a second
  `Interp` by 0.2 from the vector at 0x51fee0 (release) toward the rotated normal. That vector is
  a new zSeal static: `CZSealBody::PostComputeNextPosition` copies the root part's node's +0x10..
  +0x18 into 0x51fee0..0x51fee8 (0x2557f4-0x25580c (release)); the data map has `new` rows at
  0x51fee4 and 0x51fee8 (`seal.cpp`) but none at 0x51fee0. (`GetRootPart` is slot +116 of the
  table, was +100.). Done with zSeal (2026-12-10): seal.cpp:NormalizeToTerrain / PostComputeNextPosition (s_rootUp).
- **gamez/zRender** (`zrndr_vu0.vsm`): the VU0 microcode changed (see above). Done there by
  socom-release-stage4-w10 (`stage4-zRender.md`, "VU microcode"): the file assembles to the
  release's words; the mark here says so.

## CQuat and CMatrix are 16-aligned

Decided by the user 2026-11-29; done by `socom-release-align-a1` the same day, its own change.
Scratch (scripts, probe, scans): `build/release/align-a1/`.

### Evidence

- Prototype DWARF (`build/port/dwarf-graph-rows.json`, `dwarf_align.py`): every member of type
  `CQuat` or `CMatrix` sits at a multiple of 16, and where the member before it ends short of
  that, the gap is padding: `CEntity` `m_quat` +0x50 (12 bytes after `m_velR`), `m_next_quat`
  +0x70 (4 after `m_next_velw`); `CZBodyPart` `m_saved_rot` +0x40 (12); `CCoreState` `objMtx1`
  +0x20 (15 after a bool); `zdb::CLightMap` `m_worldToUV` +0x110 (12); `zdb::CClutterAnimManager`
  `m_matrix` +0x10 (15); `CZNewHudMap` `m_matrix` +0x90 (8); `CSealCtrl` `m_remote_goal_quat`
  +0x210 (8). Seven classes in five modules, and every class holding one has a size that is a
  multiple of 16 (also `CLook` 128, `zdb::tag_CAMERA_PARAMS` 144, `zdb::tag_NODE_PARAMS` 96,
  `CZSealBody` 4416). The ten `CMatrix` locals with a frame slot are all at `sp` + a multiple of
  16. Arrays: the strides are the sizes (16, 64), so they prove nothing by themselves.
- Statics: `zero__5CQuat` 0x44f4b0, `identity__5CQuat` 0x44f4c0, `identity__7CMatrix` 0x44f4e0,
  `m_stack__6CStack` 0x4d7960, the four `dQlook*` tables 0x5086e0.. (prototype symbols): all
  16-aligned.
- Release: the members before `CEntity::m_quat` moved (the new `m_posW` at +0x1c) but `m_quat`
  stays at +0x50 and `m_next_quat` at +0x70 (constructor stores 0x1f034c / 0x1f038c (release),
  `sceVu0UnitMatrix(this + 0x80)` 0x1f01c0 (release)): the padding took the move. In `CTurret`
  the members before `m_mtw` moved down by 4 and `m_mtw` stays at +0x260 (12 bytes of padding
  now, 8 before; `stage4-zVehicle.md`). `CTurret` is allocated as 768 bytes, a multiple of 16.
- Not a compiler rule by size: `CPnt4D` (16 bytes of floats, like `CQuat`) is 4-aligned in the
  same DWARF: `CWind::m_Wind` +0x1c, `SequenceEntry::m_data` +0x4, and `CWind` 104 / `C2DString`
  136 / `Particle::Props` 104 bytes are not multiples of 16. DWARF 1 has no alignment attribute,
  so it cannot show how the source spelled it (an attribute on the classes, or for `CMatrix` an
  aligned member type flattened in the record: its member is a plain `float[4][4]`), but the
  alignment belongs to these two classes, not to 16-byte aggregates. `CPnt4D` is left as it is.

### The spelling

`} __attribute__((aligned(16)));` after each class body in `zmath.h`, with no `SOCOM_PORT`
guard: Metrowerks (as Sony's own `libvu0.h` types use it) and GCC both take it, so one spelling
serves both, as for the port's other aligned objects in `src/`. `alignas` is C++11, which
Metrowerks does not have.

### Layouts (port, before -> after; `probe.cpp`, `classdump.sh`)

Equal to the executables now (all members measured):

| class | port before | port after | executables |
|---|---|---|---|
| `CZBodyPart` | 68, `m_saved_rot` +0x34 | 80, +0x40 | 80, +0x40 |
| `SEALANIM_FRAME` / `SEALANIM_STACK` | 1032 / 8264, parts +0x4, frames +0x8 | 1056 / 8464, +0x10, +0x10 | 1056 / 8464 (the ELF's malloc and stride) |
| `CCoreState` | 180, `objMtx1` +0x14 | 192, +0x20, +0x60 | 192 in the prototype's DWARF (the release's is 208: its own change, not in `fts_state.h` yet) |
| `zdb::CClutterAnimManager` | 92, +0x4 | 112, +0x10 | 112, +0x10 |
| `CLook` | 116 | 128, +0x20 / +0x40 | 128 |
| `CAiSSuspended` (zAI) | 128, +0x30 (hand-written pads) | 128, +0x30 (pads removed) | 128 (`new(128)` 0x2dc938) |
| `zdb::tag_CAMERA_PARAMS`, `zdb::tag_NODE_PARAMS`, `zdb::CClutter`, `CPipe::tag_DelayedNode`, `zdb::tag_GlobalLight` | 144, 96, 112, 112, 128 | same sizes, now 16-aligned | same |

Offsets now equal, size still different:

- `CEntity`: 468 -> 480; every member offset from `m_quat` to `m_SOPList` (+0xe8) is now the
  executables'; the size differs by the ten 24-byte `std::string`s (+200, rounded to 16).
- `CZNewHudMap::m_matrix` +0x90 (was +0x88); size 3680 against 3760 (other members).
- `CSealCtrl::m_remote_goal_quat` +0x210 (was +0x20c); `m_remote_goal_pos` is at +0x200 against
  +0x1fc and the size 592 against 576: Metrowerks' one-byte enums (`m_look_mode`, `m_look_type`,
  `m_camState`, `m_menustate`), GCC's four.

Still different: `CTurret` (956 -> 960; `m_mtw` +0x320 against +0x260: `CEntity`'s strings),
`CZSealBody` (4612 -> 4656; `m_fwdlook` +0x1040 against +0xf60: the same and the release's own
changes), `zdb::CNode` (188 -> 208 against 192: GCC puts the vtable pointer first and the now
16-aligned `tag_NODE_PARAMS` base after it at +0x10; Metrowerks puts the base first and the
pointer at +0x60), and so `CLight`, `CLightMap` (`m_worldToUV` +0x100 against +0x110), `CRenderMap`,
`CModel`, `CCamera`, `CCell`, `CWorld`, `CLensFlare`; GCC also places a derived class's first members
in a base's tail padding (Itanium ABI), Metrowerks does not. 43 classes changed size or alignment in
all (`classes_changed.txt`); no code depends on the port's absolute offsets.

### Allocation

- GCC for this target: `__STDCPP_DEFAULT_NEW_ALIGNMENT__` is 8 (`__BIGGEST_ALIGNMENT__` 8, n32).
  With it, every `new` of a 16-aligned class (`CEntity`, every node, the cameras, ...) would call
  libsupc++'s `operator new(size_t, align_val_t)` (defined in the pinned libstdc++, so the link
  succeeds), past the game's `operator new` (`Apps/FTS/main.cpp`: the size pools, `_new`'s
  interrupts-off malloc and its assert). Metrowerks has no aligned new. So the port builds with
  `-faligned-new=16` (`port/CMakeLists.txt`): GCC calls the plain `operator new` / `new[]` for
  alignments up to 16, and `std::allocator` follows (the macro becomes 16). The linked ELF has no
  `align_val_t` symbol.
- The game's `operator new` gives 16-aligned blocks to these classes: their sizes are multiples
  of 16, so only the 16-byte pool can serve one (a `CQuat` alone; records at 16 * i in a page
  from `_calloc`), the 4 / 12 / 20-byte pools never; everything else goes to `_new` / `_new_vec`
  / `_malloc`, which call newlib's `malloc` (`MALLOC_ALIGNMENT` 16 for MIPS in the pinned
  toolchain's `sys/config.h`). `_memalign` gives what it is asked. `new[]` of a class with a
  destructor puts a 16-byte cookie first, so the elements stay aligned.
- Statics: GCC aligns them (in the linked port: `CQuat::identity` 0x468240, was 0x468938, 8 mod
  16; `CStack::m_stack`, `CMatrix::identity`, the `dQlook*` tables 16-aligned). Stack: the n32
  stack is 16-aligned and GCC aligns the slots; two thread stacks had no alignment and are given
  16 now (`net_tick_thread_stack`, `game_main.cpp`; `net_init_thread_stack`, `zNetMedius.cpp`,
  which the link had put at 8 mod 16; the executables have both 16-aligned), as
  `load_thread_stack` already was.
- Raw data: two readers took a `CQuat` straight out of file data, where a 16-aligned type lets
  GCC copy it with 64-bit loads (an address error at a 4-aligned address on the EE):
  `CZSIObject::GetRotRaw` / `GetRotFast` (`si_object.cpp`: `Read` leaves the keys at
  4 + 12 * positions in the script) now copy the key byte-wise (`memcpy` from a `u8` pointer; no
  64-bit access left there); `zAnimObjectMotionTick` (`zanim_cmd_tick.cpp`) copies the record's
  quaternion into a local before `CQuat::Mul`. No other cast of file or command data to either
  type or to a class holding one was found (`casts.txt`); buffers filled by `fread` / `Fetch`
  are aligned objects.

### 128-bit accesses (`scan.sh`, the CMake build's objects)

The same 18 before and after, none new: `lqc2` / `sqc2` in `CDIPoly::GetIntersect` (a5 = sp+48,
a6 = sp+32), `CDIBBox::GetIntersect` (a2 = sp+32), `CBBox::GetIntersect` (v0 = sp+32),
`CQuat::Apply` (v0 = sp+32, v1 = sp+16), `Vu0MatrixInverseWithUniformScale` (v0 = sp+64) and the
four `Particle::BufferElement::Draw*` (sp+32 / +64 / +64 / +80): each base is `sp` plus a multiple
of 16, a 16-aligned local the hand-written VU0 block copied its operands into. GCC emits no `lq` /
`sq` of its own. It does emit more 64-bit `ld` / `sd` (246 function / mnemonic counts grew,
`diff64.txt`): copies and paired word stores on objects it now knows to be 16-aligned; their
objects come from the storage above.

### Checks

`audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`,
`progress audit --strict`, `srcmarks.py --all`: ok. Sweep `units total 241 ok 241 fail 0`; link
`exit=0 undefined=0 multiple=0`; the VU microcode in the linked ELF: 0 words differ from the
release in all three segments.

## Behaviour risks for stage 5

- None from zMath itself: every function computes what it did. `NormalizeToTerrain` in zSeal now
  tilts by interpolated vectors rather than a scaled angle (a different curve for the same
  weight) and sets the root node's rotation, without the release's posture blend until zSeal is
  worked. Done with zSeal (2026-12-10): seal.cpp:NormalizeToTerrain.
- The 16-byte alignment of `CQuat` and `CMatrix` (above) is compiled, linked and reasoned
  through, not run: nothing has been booted with it. The 64-bit accesses GCC now emits were
  checked only where raw data meets these types (two readers fixed), not one by one.

## Corrected on the way, not release changes

- `CQuat` and `CMatrix` are 16-aligned types (section above): the same in both executables, so no
  stage-4 mark; the port had them 4-aligned.

Coordinator's check of the casts (2026-11-29): the casts of other storage to these two types in `src/` are three. `CClutter`'s `Rotation()` / `AnimRotation()` take rows 0 and 1 of a `CMatrix` (16-aligned). `Particle::Render` takes the camera's `m_mtxSet` as a `CMatrix`: the set itself is 4-aligned, but it sits at +0x2d0 of the 16-aligned `CCamera` in the port (measured with the port's compiler; +0x2c0 in the release). `CZSIObject`'s keys inside the script data are the case copied byte-wise above. The sweep script compiles with the same `-faligned-new=16` as the build.
