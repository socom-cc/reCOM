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
an artefact, below).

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
  table, was +100.)
- **gamez/zRender** (`zrndr_vu0.vsm`): the VU0 microcode changed (see above). Done there by
  socom-release-stage4-w10 (`stage4-zRender.md`, "VU microcode"): the file assembles to the
  release's words; the mark here says so.

## Behaviour risks for stage 5

- None from zMath itself: every function computes what it did. `NormalizeToTerrain` in zSeal now
  tilts by interpolated vectors rather than a scaled angle (a different curve for the same
  weight) and sets the root node's rotation, without the release's posture blend until zSeal is
  worked.

## Corrected on the way, not release changes

None.
