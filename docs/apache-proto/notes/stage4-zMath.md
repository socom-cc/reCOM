# Stage 4: gamez/zMath (SOCOM 2 prototype)

Files: `src/gamez/zMath/` (`zmath_main.cpp`, `zmath_matrix.cpp`, `zmath_pnt3d.cpp`, `zmath_pnt4d.cpp`,
`zmath_trig.cpp`, `zmath.h`), and the VU0 microcode it uploads, `src/gamez/zRender/zrndr_vu0.vsm`. Map
rows: 31 deviating, 4 new, 2 removed, 19 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new function
that has source in the instructions and found no difference in what they do. The microcode was assembled again
and equals the target's bytes; every `vcallms` in `src/` uses the right slot.

Method: every deviating and new function read in the instructions of `s2_proto.elf`, Ghidra read-only;
then the instructions run (see Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The VU0 microcode (0x4ff480, 418 instruction pairs; the release has 499).** The data map calls the object
exact, because it compares only the start; most of it moved.

- The slots stand in another order: 0 the particle fog, 2 the plane test, 4 the edge test, 6 the box, 8
  quaternion to matrix, 10 quaternion times points, 12 four vectors through a matrix, 14 and 16 new.
- The segment's tip and tail are taken from vf1 and vf2. They were read from VU0's data memory.
- The box routine sets the face normal as soon as a face is not skipped, and again after the test, as before.
  Only a miss can end with another normal than before.
- New: slot 14, the normal of a polygon's corners; slot 16, a ray through a matrix (the point moved, the
  direction rotated and divided by its old length).
- Gone: the routine that stored the tip and the tail, and the segment against an edge list in one call.

**`CBBox::GetIntersect` and `CQuat::Apply`** use the new slots; `GetIntersect` no longer writes VU0's
data memory.

**New functions.** `CMatrix::Transform` for `CPnt4D` (all four components), `CMatrix::IsIdentity`,
`CPnt3D::ScaleAdd`, and a `CFRect` from two points.

**Removed.** `CQuat::Div` and `CQuat::Ln`: their one caller, zAnim's `_store_frame_data`, is gone too.

**Compiler only: the other 28 deviating functions with source.** The order of loads, stores and moves, delay
slots, saved registers. The order of the float operations is the release's: both executables give the same
words for the same inputs. `__sinit_zmath_matrix.cpp` has no source of its own.

## Guesses

The names of the two new microcode routines (`vu0PolyNormal`, `vu0TransformRay`). The order of `ScaleAdd`'s
arguments (the scale travels in f12, so the instructions do not show its place). `bool` as the return type of
`CBits::Resize` (always 1) and `CQuat::SlerpFaster` (0 after `Slerp`); no caller in our source reads either.

## Quirks of the target kept in the source

- `CMatrix::IsIdentity` compares words, so a translation of -0.0 is not zero. It looks at the diagonal and the
  translation only.
- `CMatrix::Transform` tests the count after the first point.
- `CBits::Resize` as before: a shrink keeps the words, a fresh buffer is cleared only from the old count on.

## Where the source stands apart from the map

- `ScaleAdd` and `Transform` are written per component; the target uses VU0 macro instructions. The target's
  `ScaleAdd` needs all three points on 16 bytes, and puts back the word after the result.
- The port's compiler turns `1 / sqrtf(x)` into one instruction (`rsqrt.s`). `CQuat::Normalize`, `Slerp`'s near-parallel
  path and `Align`'s last case then differ from the target in the last one to three units of a float. The source is the
  target's; counted as two steps, the words are the same.

## Touched outside the module

- `zRender`: `zrndr_vu0.vsm`, rewritten to SOCOM 2's words.
- `zIntersect` (`int_bbox.cpp`): `CDIPoly::GetIntersect` and `CDIBBox::GetIntersect` load the tip and the tail back
  from VU0's data memory into vf1 and vf2; the box is slot 6. They keep the release's behaviour. SOCOM 2's own form,
  with slots 14 and 16, comes with `zIntersect` and `zGrid`.
- `zParticle` (`zparticle_buf.cpp`): the fog routine is slot 0. The comments there still say 16, which is right for
  the release.
- `zAnim` (`zanim_set.cpp`): `CQuat::Div` and `CQuat::Ln` stand there as file-level helpers (`QuatOver`, `QuatLog`)
  until the text path of the scripts goes.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zMath`: ok; the modules worked before and the
  release lane's marks still ok.
- The assembled microcode equals the target's 3,376 bytes at 0x4ff480.
- An emulated R5900 with its VU0 (untracked), random inputs, the results compared word by word: the release's
  instructions against SOCOM 2's for 26 deviating functions and the three trig tables (1,000 runs each); our compiled
  source against SOCOM 2's for the same and the four new functions; `CBits::Resize` with its allocation
  calls (`zMath_Init` and `CStack::Multiply` by reading only). No difference, except the `rsqrt.s` one above and the normal of a missed box in the release.
- zIntersect's two functions, compiled, with the new microcode, against the release's with the old: 1,500 segments
  each, no difference.
- Every unit of `src/gamez` and `src/Apps` compiles.

## Open points

- Not run in PCSX2.
- `zGrid` has the identity test as a helper of its own (`MatrixIsIdentity`, on floats, as the release). SOCOM 2 calls
  `CMatrix::IsIdentity` there and in `zRender`; it comes with those modules.
