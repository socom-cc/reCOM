# Stage 4: gamez/zParticle (SOCOM 2 prototype)

Files: `src/gamez/zParticle/` (`zparticle.cpp`, `zparticle_buf.cpp`, `zparticle_instance.cpp`,
`zparticle_source.cpp`, `zparticle.h`). Map rows: 83 deviating, 6 new, 25 removed, 9 exact. Written
2026-12-22.

Second agent: pending.

Method: every function that is not the same once addresses are left out was read in the instructions
of `s2_proto.elf`; Ghidra was not used. Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The lens tint.** The release has one tint colour in `Particle`. SOCOM 2 keeps four in `zdb::CVisual`,
each with a target it fades to, and a source says which one it takes (`Source::m_tint_index`).
`Particle::SetLensTint` (0x26bd20) stores only the switch. The four draws ask `GetLensTint` for the
source's colour and hand it to `ApplyLensTint`, which mixes grey with the colour as before, multiplies by
the screen's own colour scale and adds 0.5 to round. A colour without a tint gets the 0.5 too.

**The random velocity in the source's own space.** With `Source::m_perturb_local` set, `Source::Tick`
(0x26e930) turns the random part of position, velocity and acceleration by the source node's matrix. The
offset goes through that matrix as a point.

**Corners against the screen.** `DrawRotated` (0x26a700) and `DrawXZ` (0x26ae20) test each of the four corners
and drop the quad when one lies outside; the release tests the middle. `DrawXZ` projects its corners with the
matrix it is given.

**Shards (`CreateVisuals`, 0x268060).** The corners are stored relative to the fragment model's vertex
offset; the normal is scaled by 32767.5 (32768). A shard is transparent when `CTexture::IsTransparent` says so,
and its alpha-blend flag is no longer set.

**Lists.** `Open` (0x269d50) reserves the node pool itself. `FlushDynTexList` gives the storage of both texture
lists back: `zdb::CTexPalList::FreeStorage` (0x269960) and `zdb::CTexList::FreeStorage` (0x2699e0), both new. The
two lists' destructors call `Uninit` instead of repeating it.

**Smaller.** `Instance::Render` and `Destruction_Instance::Render` take no view matrix. `CheckExtents`
compares with `<=`. `BuildDI` returns at once when the box is there. The draws' fog routine is slot 0 of the VU0
program (16 in the release). `DrawOne` and `Flush` are gone: `DrawPrep`, `Draw`, `DrawRange` and `DrawFlush`
write them out.

The other deviating functions differ through the compiler, the C++ library or a member that lies elsewhere;
their marks say which.

## Guesses

The names `m_tint_index`, `m_perturb_local`, `CVisual::m_lensTint`, `m_lensTintTarget`, `m_lensTintRate`,
`m_lensTintTime`, `m_applyLensTint`, `m_trueColorScale`, `m_trueColorScales`, and those of the file's own helpers.
What the colour scales are for is read from `zAnimTrueColorScaleTick` (0x1e0bf0), which fills them.

## Quirks of the target kept in the source

- `DrawRotated` compares the depth shifted by four with 1000, so it drops quads only below depth 63.
- `DrawXZ` writes its fourth vertex with the colour as it was before the tint.
- With nothing queued, `Draw` leaves the cursor where the last frame left it.
- `Instance::Render` clears a flag when the buffer is full and says nothing.
- `DestructionManager` never frees its `Props` when no shard is made.

In `CreateVisuals` two w components that the target leaves unset are 0 in ours.

## Where the source stands apart from the map

- `DrawCursorElement`, `QueueVifFlush` and `CornerOutside` are written once and used by several functions
  that have the code written out in the target.
- `FreeStorage` of the two lists stands in `zparticle.cpp`, where the target has it, although the classes are
  `zTexture`'s.
- The six lens tint functions are one block at the end of `vis_main.cpp`.

## Touched outside the module

- `zVisual` (`zvis.h`, `vis_main.cpp`): the lens tint group, written here by agreement with the coordinator, with
  `new` marks: `GetLensTint` (0x374fe0), `ApplyLensTint` (0x373720, 0x373790), `SetLensTint` (0x375070,
  0x375280), `TickLensTint` (0x374be0) and their data. Argument types come from the callers, `CPipe::RenderWorld`
  (0x27e660) included. **The call of `TickLensTint` is not here: it comes with `zRender`.**
- `zTexture` (`ztex.h`): the two declarations of `FreeStorage`.
- `zSeal` (`seal_kit.cpp`): `CZKit::Init` and `Apply_LensEffects` set the colour in `CVisual` and the switch in
  `Particle`. They still do what the release does; no mark.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zParticle`: one finding, a limit of
  the checker. The header has two `~List`, of `Source` (0x270e10) and of `Instance` (0x26d460); the checker takes the
  first for both, so the second has a comment in place of its mark. The marks of the other modules are ok.
- `python tools/release/srcmarks.py --all`: this module has two findings, both for `Instance::Tick`
  (0x23aea0 (release)). It has no fence, and the checker does not look past SOCOM 2's mark, which now stands between the
  release mark and the definition. With that one step added to a copy of the checker, both are gone.
- Compile sweep, no failure: this module and every directory that includes a changed header (`zparticle.h`,
  `zvis.h`, `ztex.h`), `Apps` included. Not linked and not run in an emulator.
- The test hooks that include these headers compile, except `spawn/hook_spawn.cpp`: it reads a member of
  `CDynTexList` that was private before this change too.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.
- Compared by running both, the target's instructions and our compiled source, in an emulated CPU (untracked)
  on the same random input. What they wrote and what they called was the same to the bit, except where noted:

  | Functions | Runs |
  | --- | --- |
  | `Source::Tick`, with the instance constructor | 1,500 (68,479 particles) |
  | `Instance::Tick`, `Destruction_Instance::Tick` | 3,000 |
  | `Instance::Render`, `CheckExtents`, `GetBBox` | 1,200 (6 instances each) |
  | the four `Props` getters | 3,000 (6 times each) |
  | `Draw`, `DrawRotated`, `DrawXZ`, `DrawStreaked` of an element, with the tint and the fog | 6,000 (5,031 drawn) |
  | `DrawPrep`, `DrawRange`, `DrawFlush`, `Particle::Draw` | 1,200 (7,937 packets) |
  | `zqsort`, `bufferPtrCompare` | 1,500 |
  | `CreateVisuals` (the calls into `zVisual` answered by the test) | 1,200 (1,754 triangles) |
  | the six lens tint functions | 1,500 (12 steps each); up to 0.00002 or 0.00004 of the value apart |

- Only read: everything else, among it `BuildDI`, `Default`, `Open`, `Close`, `FreeStorage`, `Create3Sided`,
  `DestructionManager`, the sequences, the constructors and destructors except the instance's.

## Open points

- `zRender`: until `RenderWorld` calls `TickLensTint`, the tint switch in `CVisual` never goes off again once
  `CZKit` has set it, and particles stay grey. `RenderVisual` must sort by `m_transparent` (0x27c22c); ours reads
  `m_alpha_blend`, which shards no longer set.
- `zAnim`: `zAnimParticleSourceTick` (0x1e30d0) sets `m_tint_index` (flag 0x100000) and `m_perturb_local`
  (flag 0x80000); `zAnimTrueColorScaleTick` (0x1e0bf0) and `zAnimScaleColorTick` (0x1e0e80) are to be written.
- `zSeal`: in SOCOM 2 `Apply_LensEffects` (0x2f8fc0) fades to white in 0.25 s when the effects go off, and
  the particles' switch is on then and off when they go on. `Init` does not set it.
- `zVisual`: its own use of the colour scales is still the release's.
- `CZPauseTest`, `CZNewHudMap` and `CZHudMissionCams` also write the switch at 0x559a10.
