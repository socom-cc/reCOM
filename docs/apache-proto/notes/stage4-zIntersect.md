# Stage 4: gamez/zIntersect (SOCOM 2 prototype)

Files: `src/gamez/zIntersect/` (`int_main.cpp`, `int_bbox.cpp`, `int_material.cpp`, `zintersect.h`).
Map rows: 47 deviating, 13 new, 9 removed, 7 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new authored function
in the instructions and found no difference (the bodies of the constructors, destructors and `Release` only skimmed, the
two `Resolve` functions read in the target alone).

Method: every deviating and new authored function read in the instructions of `s2_proto.elf`, Ghidra read-only;
then the instructions run (see Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**A DI has no normal any more.** `DI_PARAMS` lost `m_nrm` and is 12 bytes (was 28). The "params" key of a DI in the
archives is 12 bytes too (`CDI::Read`, 0x24f820), so SOCOM 1's archives do not fit this source. `CDI` is 0x14 bytes,
`CDIBBox` 0x18. The normal comes from the first three corners: `CDI::LoadPolyVU0` (0x2506f0, new) loads them and
starts slot 14 of the VU0 microcode, which leaves it in vf3.

**The ray test runs in VU0 registers.** `DiIntersect::LoadTipAndTail` (0x2507d0) leaves the ray in vf1 and vf2 (was VU0
data memory). `CDIPoly::GetIntersect` (0x250710) and `CDIBBox::GetIntersect` (0x250360) load neither the ray nor the
normal and work on the points and the record in place. The order for a caller: `LoadTipAndTail` once per ray,
`LoadPolyVU0` for each DI that has points, `GetIntersect`; nothing else may use VU0 between them.
Neither sets the record's `m_poly` any more: the caller does.
A box is hit when the w of the answer is not 0 (was: is 1.0).

**`CDI::SetEdgeVecsAndNorm` (0x2505f0)** writes one file-level vector, `polyNormal` (0x58e3d0), not the DI.

**Five more flag bits** (were `m_reserved`): `m_reverbindex` (bit 27), `m_slidetype` (28-30, 4 from the constructor)
and `m_projectedmap` (31). `IntersectStruct::GetReverbIndex` (0x24f760, new) reads the first.

**`CDIBBox::SetCDIBBox` (0x24fd60)** takes the cube's corners from `CBBox8::Build`.

**Materials.** `CMaterialEx::GetName`, `GetDecalName`, `SetName` and `SetDecalName` are calls (were inline). The names use
`_zstrdup` and `_zfree`, and so do the DI's points and the ray's buffer (`_zfree`).

**Compiler only.** The edge functions, `intersect2d`, the constructors and destructors of `CDIPoly` and `CDIBBox`,
`Create`, `Release`, `GetRegion`, `GetMaterial`, `IsInside`, `GetWeaponAnimMaterialEx`, the two `Resolve...` functions.

## Guesses

- `m_reverbindex`: from the approved name of the function that reads it. It is one bit.
- `m_slidetype`: from its reader, `CZSealBody::HandleSliding` (0x291e90): 0 a seal always slides, 1 never, else by the slope.
- `m_projectedmap`: `SealProcessAltitude` (0x2ee820) copies it to the node of the seal that stands on the DI, and
  `CPipe::BuildProjectedMapList` (0x27ddc0) and `CPipe::RenderWorld` (0x27e660) test that copy.
- `polyNormal`: the name.

## Quirks of the target kept in the source

- `CDIPoly::GetAltitude` (0x250ea0) starts slot 14 for its own corners, does not read the answer and uses
  `polyNormal`, the normal of whichever DI `SetEdgeVecsAndNorm` was called for last. No caller was found: every
  call through a vtable entry of that offset is on another class (`CSTable`, the HUD).
- `CDIPoly::GetIntersect` loads the point after the last one.
- `GetIntersectedEdgePoints` and `...Y` make a second unit matrix nothing reads.
- `SetDefaultMaterial` does not copy IMPACT_RADIUS_MOD.

## Where the source stands apart from the map

- `bbox_poly` is "removed" in the data map, but the object is at 0x58e3e0. That address and 0x58e3d0 (`polyNormal`) have no
  row. The definition stands above its fence, which has the `removed` mark.
- The map has 0x2521a0 as `find_or_insert` and 0x252330 as `find`; both are the library's.
- GCC's `CDI` starts with the vtable pointer, so the members lie at other offsets in the port.
- `GetEdgeIntersects` keeps the port's limit of 32 points (the target writes past four).

## Touched outside the module

- `zGrid/grid_di.cpp`: the walks load the ray and the normal before each test and set `m_poly` on a hit. The behaviour is
  as before; the module's own work follows.

## Owed by other modules

- zCamera: `CAppCamera` calls `GetReverbIndex` (0x212500, 0x212a28, 0x213304, 0x2137d8, 0x215148).
- zSeal: `HandleSliding` and `SealProcessAltitude` read `m_slidetype` and `m_projectedmap`.
- zRender: `BuildProjectedMapList` and `RenderWorld` as above.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zIntersect`: ok; the modules worked before and the
  release lane's marks still ok.
- An emulated R5900 with VU0 (untracked), the target's instructions against our compiled source on random input. No
  difference in 12,190 runs. The answers, the whole hit records, the DI, the heap calls with their file and
  line, and the material list were compared:
  `LoadTipAndTail` + `LoadPolyVU0` + `CDIPoly::GetIntersect` (2,000), `CDIBBox::GetIntersect` (2,000),
  `SetEdgeVecsAndNorm` + `CDIPoly::GetAltitude` (1,000), `GetEdgeIntersectsY` (1,500), `GetEdgeIntersects` (1,500),
  `intersect2d` (1,500), `GetIntersectedEdgePointsY` (700), `GetIntersectedEdgePoints` (700), `Create` with `Read` (500),
  `SetCDIBBox` (40), the constructors, destructors and small functions of `CDI`, `CDIPoly`, `CDIBBox`, `DiIntersect` and
  `IntersectStruct` (600), and `ReadMaterials`, `CreateDefaultMaterials`, `SetDefaultMaterial`, `GetWeaponAnimMaterialEx`,
  the two `Resolve...` functions and `UnInit` in one run each (150), with the setters they call.
- By reading only: `CDIBBox::GetAltitude` (exact) and the library instances.
- Every unit of `src` compiles.

## Open points

- `port/test-hooks/actions/hook_actions.cpp` and `port/test-hooks/jump/hook_jump.cpp` read `CDI::m_nrm` and do not compile
  any more. They need the normal from the corners.
- Not run in PCSX2.
