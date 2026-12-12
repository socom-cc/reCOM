# Stage 4: gamez/zParticle

Files: `src/gamez/zParticle/zparticle.h`, `zparticle.cpp`, `zparticle_buf.cpp`,
`zparticle_instance.cpp`, `zparticle_source.cpp`. Map rows: 91 exact, 21 deviating, 5 new
(`notes/small-3.md`). Worker `socom-release-stage4-w9`, 2026-11-28; the untextured sprite's
register word, the fog's waiting line and the notes after the check `socom-release-stage4-w10`,
2026-11-29.

Second agent: `socom-release-stage4-check-k11`, 2026-11-29: one fault (the untextured draw's register list, 0x51), corrected by `socom-release-stage4-w10`; the fog is a stated stand-in until zCamera; with that, matches the release.

Method: as `stage4-zRender.md` (the same listings; the release's VU0 microcode disassembled
with dvp-objdump from 0x43ea80 (release) and 0x426480). Addresses without a tag are the
prototype's.

## Layouts

No data member of the module's classes moved: Particle::Source (308 bytes), Instance (108),
Destruction_Instance (112, `operator new(0x70)` in Create 0x23a340 (release)), BufferElement
(32), Props keep their offsets in every paired access. What changed are interfaces:

| class | change | evidence |
|---|---|---|
| `Particle::Destruction_Instance` | the constructor and `Create` take no visual; `Create` returns the shard; new `AddVisual(CVisual*)` | Create 0x23a340 (release): a0 pos, a1 vel, a2 spin, a3 scale, t0 props, returns `v0`; the constructor 0x23a430 (release) has no AddVisual block; 0x239e80 (release) does it |
| `Particle::Source` | new `EnableBBox(bool)`, `BuildDI()`; the box DI node, its polys and the CParticleEx start NULL | the constructor 0x23dc90 (release) stores 0 at +0x100..+0x118, +0x124, +0x11c |
| `Particle` | new statics `Flush()`, `SetLensTint(bool, const CPnt3D&)`; `CreateVisuals` gains four arguments (`CPnt3D*` centre, three `CVisual*`); `clipLimScreen`, `maxZ` gone | the calls in Create3Sided 0x236098 and CreateVisuals (release): stack words +48..+72 |
| `CParticleEx` (vtable, `changed-layouts.tsv`) | 7 slots -> 3 at 0x4899c0 (release): `OnMove` replaced, `OnDelete`, `OnCopy`, `OnDoubleClick`, `OnSelect` gone | it declares no virtuals of its own: zdb::CNodeEx's declarations (zNode) give its slots |

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x2363b0 | 0x232ea0 | `Particle::CreateVisuals` | the split test: f = 0.6 size / \|n\| (inline sqrt); with no visuals handed in, split when f <= 0.3 or rand >= f, else a single shard; a split computes the middle triangle's centre and recurses on the three corner triangles first (centre handed down), then the middle one with their three results; a non-NULL result of the middle is thrown from the middle's centre (Create, AddVisual); a single shard takes the handed centre and is returned unthrown; a triangle handed visuals throws its own and each handed one as separate shards with one velocity / spin / life; the fragment model's visual list and first visual are tested; counters 0x48d860 / 0x48d864; the vertex fields convert inline (`cvt.w.s`) | as the release; `ShardFix16` kept (see risks) |
| 0x235cc0 | 0x232a50 | `Particle::Create3Sided` | per triangle the two counters zeroed, CreateVisuals called with NULL, 0, 0, 0; a returned visual is thrown from the triangle's centre (the velocity / spin / life rands as in CreateVisuals) | as the release |
| 0x239790 | 0x235f50 | `Particle::DrawPrep` | the source boxes first; nothing queued -> 0.0 (no sort); else the VIF flush packet (Flush inlined) and the sort; the farthest depth is returned as it is (was squared) | as the release |
| 0x237ff0 | 0x234530 | `Particle::Draw` | the boxes; with particles queued only: Flush (0x2399f0 (release)), the sort; the cursor is stepped here after each DrawOne | as the release |
| 0x238260 | 0x234780 | `Particle::DrawOne` | no cursor step; returns the drawn element's depth (not squared) | as the release |
| 0x237ed0 | 0x234420 | `Particle::DrawRange` | the loop also stops at the first sorted entry; the range read is the element just drawn (before the step), not squared | as the release (quirk: one element past the limit is drawn) |
| 0x238330 | 0x234850 | `BufferElement::Draw` | near limit z 10 and screen 0 .. 0x10000 as literals (were maxZ, clipLimScreen 40000); the lens tint; VU0 slot 16 (`vcallms 0x80`) for the fog word; PRIM with FGE in both branches; the textured sprite's registers ST RGBAQ XYZF2 (0x412: z << 4, the fog in word 3); the untextured one keeps the prototype's RGBAQ XYZ2 (0x51, `li v0,81` at 0x238614 (release)), so its word 3 (the fog word, then 0 on the second corner) is not read as F and the GS fogs it with the last F it was given | as the release; the fog word see "Waiting" (done with zCamera, 2026-11-29) |
| 0x238710 | 0x234c90 | `BufferElement::DrawRotated` | the same literals (z 10, 0x10000); XRate / YRate gone; no texture test; the tint; FGE / XYZF2 with the fog | as the release |
| 0x238bf0 | 0x235260 | `BufferElement::DrawXZ` | rewritten: drawn from z 1000 with the centre in 16000 .. 0xc180; the four corners are world points (position +- m_size in x and z) through world-to-view (`sceVu0ApplyMatrix`) and view-to-screen (`sceVu0RotTransPers`) one by one; no texture test; the tint except on the fourth vertex; FGE / XYZF2 | as the release |
| 0x2390d0 | 0x235780 | `BufferElement::DrawStreaked` | both ends beyond z 999 (were 500 on the tail only); edges 16000 .. 0xc180 (were 0 .. 0x10000); the quad's z is the ends' mean (was 1.5 times the tail's); the streak factor computed before the edges; no texture test; the tint (the tail's alpha after it); the fog taken at the tail's position with the head's w; FGE / XYZF2 | as the release |
| 0x23a5a0 | 0x236a90 | `Instance::Render` | the depth is the squared distance from the world camera (`sceVu0InnerProduct` of the offset with itself), was the view-space z; the view matrix no longer read | as the release |
| 0x23aea0 | 0x237380 | `Instance::Tick` (zparticle.h, inline) | the wind 16 bytes further (CWorld) | source unchanged (no fence: see "Mark check") |
| 0x239f20 | 0x236390 | `Destruction_Instance::Tick` | the node is not turned while `m_age == m_dT` (the first tick, 0x239ff8) | as the release |
| 0x23a430 | 0x2368a0 | `Destruction_Instance` constructor | no visual (AddVisual) | as the release |
| 0x23a340 | 0x2367a0 | `Destruction_Instance::Create` | no visual; returns the shard | as the release |
| 0x23dc90 | 0x23a0d0 | `Source` constructor | no DI node set-up (1188 -> 144 bytes): the pointers and the box flag zeroed, then Default | as the release |
| 0x23da50 | 0x239eb0 | `~Source` | DeleteChild / delete of the DI node and the CParticleEx's free only when made | as the release |
| 0x23e000 | 0x23a860 | `Source::Default` | `m_distance` = far plane squared (0x23e094); the box node switched off only when made | as the release |
| 0x23cfa0 | 0x239410 | `Source::SetActive` | the box node switched only when made | as the release |
| 0x23c610 | 0x238af0 | `Source::GetBBox` | returns without a DI node (0x23c64c) | as the release |
| 0x23d020 | 0x239480 | `Source::Tick` | the range test compares the squared distance with `distanceFactor * range` (the range already squared: Default, zAnim, the Props far fade), was `(distanceFactor * range)^2`; `sqrtf` / `fptosi` inline | as the release (the compiler part in the mark) |

The element draws share the release's packet format through the file helpers
(`QuadPacketStart` GIF tag 0x3039c00000008006 / regs 0x412, `QuadPacketVertex` with the fog
word, `TintedColour`, `ParticleFogWord`).

## New

All five are the release's alone; names from the sheets where they fit, all provisional
(`guess:` in the marks; no sheet row decided).

| release | name | sheet | what it does |
|---|---|---|---|
| 0x2399f0 | `Particle::Flush` | -2 row 327 | an 11-qword MFIFO packet: DMA CNT 10 (address word 0x19191919), ten VIF FLUSH |
| 0x239b10 | `Particle::SetLensTint(bool, const CPnt3D&)` | -2 row 328 | the tint flag (0x48d880 (release)), the colour * 0.33 and 90.9 (0x518d10..0x518d1c (release)); callers CZKit::Apply_LensEffects (twice), CZKit::Init |
| 0x239e80 | `Destruction_Instance::AddVisual(CVisual*)` | -2 row 329 | the node takes the visual, its transparency (visual transparent, not bump-mapped), the shard's opacity, and SetActive(true) |
| 0x23cf30 | `Source::EnableBBox(bool)` | row 75, the user's decision (the sheet proposed `SetActive`, which `Source::SetActive(bool)` (0x23cfa0 (release)) already is) | the DI node made on first use, `m_hasbbox` stored and the node switched with it; caller zAnimParticleSourceTick (flag 0x40000000) |
| 0x23e1a0 | `Source::BuildDI` | row 76, the user's decision | the prototype constructor's DI node set-up (six CDIPoly, "PARTICLE DI NODE", AddChild, CParticleEx, SetNodeEx, has-DI, back faces) |

Owners: all five are settled in `settled-pairs.tsv` (0x239e80 before; 0x2399f0, 0x239b10
`zparticle_buf.cpp` and 0x23cf30, 0x23e1a0 `zparticle_source.cpp` by
socom-release-stage4-check-k11, 2026-11-29); the map rows carry them.

Names brought to the user's decisions on 2026-12-04 (rows 75, 76): `SetBBox` is now
`EnableBBox` (also its call in zAnim's `zanim_cmd_tick.cpp`), `CreateDINode` `BuildDI`.

## Statics and data

| data | release | mark |
|---|---|---|
| `clipLimScreen` (0x474e94), `maxZ` (0x474e98) | removed (the draws use literals) | at their fences |
| `XRate$1514`, `init$1515`, `YRate$1517`, `init$1518` (0x475c10..0x475c1c) | removed | at their fences in DrawRotated |
| 0x48d864 (new) and 0x48d860 (no row of its own; inside `particle_node_count`'s 4..12) | the shard and shard-visual counters (guess: the names `num_destruction_instances`, `num_destruction_visuals`; file statics); zeroed per triangle by Create3Sided; nothing reads them | at their definitions in `zparticle.cpp` |
| 0x518d14, 0x518d18, 0x518d1c (new; 0x518d10 has no row) and 0x48d880 | the tint colour and flag (guess: file statics `lens_tint_colour`, `lens_tint`) | at their definitions in `zparticle_buf.cpp` |
| `__vt__11CParticleEx` (0x4720d0 / 0x4899c0) | 3 slots | named in BuildDI's mark |

## Touched outside the module

- `src/gamez/zAnim/zanim_cmd_tick.cpp` (zAnim, not worked; `zAnimParticleSourceTick`, release
  0x1bfde0), no marks:
  - the box flag: `source->EnableBBox(true)` (the release calls 0x23cf30, 0x1c09e4 (release)) in
    place of `m_hasbbox = true; m_diNode->SetActive(...)` (the node no longer exists before);
  - the near and far fades are stored squared, their inverse from the squared values
    (0x1c0854..0x1c0924 (release)), and the source's distance squared (0x1c0940 (release)):
    the particle depth is a squared distance in the release.

## Waiting (other modules must follow)

- The fog of the four element draws: the release computes it in a new VU0 routine, slot 16
  (`vcallms 0x80`; at 0xf10 of the release's VU0 code, with a second new routine at slot 14,
  0xe68), from the camera's qwords at +0x510 / +0x520 (release): F = clamp(w / 16 * B.w +
  A.w, 0, 255) * clamp((position - A.xyz) . B.xyz, 0, 1). The routine is in place:
  `vu0ParticleFog` in `src/gamez/zRender/zrndr_vu0.vsm` (zRender's source; zMath only uploads
  the label in zMath_Init), assembled to the release's words (`stage4-zRender.md`). The port
  runs it on the real VU0 like the zIntersect blocks; `port/compat/libvu0.c` holds only the
  Sony library calls (sceVu0*) and need not follow. What waits is zCamera: CCamera's four new
  qwords at +0x510..+0x54f (release), written by CCamera::Update (0x1e9ad0.. (release)) and the
  new 0x1e9370 (release); the port's CCamera cannot be given them without zCamera's source.
  Until then `ParticleFogWord` returns F = 255 (no fog); then its body is the release's (lqc2
  vf20 = position with the screen w word, vf17 / vf18 from thePipe.m_camera +0x510 / +0x520,
  `vcallms 0x80`, `vnop`, `qmfc2.i` of vf14). The packets already carry the release's FGE /
  XYZF2 format. Done with zCamera, 2026-11-29 (`socom-release-stage4-w11`): the two qwords are
  `CCamera::m_vu_fog[2]` (`CCamera::InitAltFog`, new 0x1e9370 (release), and inline in
  `CCamera::Update`), and `ParticleFogWord` has the release's body (the vector and the camera's
  qwords through 16-byte aligned locals; see `stage4-zCamera.md`); the four draw marks say so.
- zNode: CNodeEx's virtual declarations must give the release's 3 slots (CParticleEx follows
  them): the third is a new function that returns 0; `OnWeaponHit` and `OnAction` return int
  (-1 and 0) in both executables while the source declares them void (an older inaccuracy);
  CWorld's wind 16 bytes further (by name here). Done with zNode, 2026-11-29: `znode.h`
  declares the release's 3 slots (`int OnWeaponHit`, `int OnAction`, the new `bool IsAlive()`,
  guess: the name), so CParticleEx's table follows; the wind is +0x4e4 (release) by name.
- zAnim: the fade / distance squaring above, done compile-and-behaviour-only; its own pass
  should mark it. Done (zAnim part B, 2026-12-04: the marks are in place).
- zSeal (`seal_kit.cpp`, CZKit): the calls of `Particle::SetLensTint` from
  CZKit::Apply_LensEffects (twice) and CZKit::Init. Done with zSeal (2026-12-10): seal_kit.cpp:Apply_LensEffects / Init.

## Mark check

`srcmarks.py --check gamez/zParticle`: one finding, `Tick__Q28Particle8InstanceFf (deviating,
release 0x23aea0): no fence at the base and none now, but src/ defines it at zparticle.h
without a mark`. The function is defined inline in the header with no skeleton fence, and a
deviating mark must sit under a fence; its source is unchanged (the wind offset only), said in a
plain comment there. A tool limitation, not a missing change.

## Behaviour risks for stage 5

- (Done with zCamera, 2026-11-29: the particles are fogged now, by the release's VU0 routine;
  not yet seen in an emulator.) Was: no particle fog yet (F = 255). Untextured sprites have FGE with
  XYZ2 registers in both the release and the port: the GS fogs them with the last F it was given
  (the last XYZF2 or FOG write), not with the words they carry (the fog word, then 0).
- The particle depth, fades and source range are squared distances now (zAnim adapted here);
  the alpha / particle interleaving in CAlpha::Render follows the release's DrawRange quirk.
- DrawXZ, DrawStreaked and the rotated / sprite draws use the release's tighter screen guard
  bands (16000 .. 0xc180) and near limits; untextured quads are no longer skipped.
- Destruction shards: the split is now chance-driven by size; corner pieces share the middle's
  centre and motion. `ShardFix16` keeps the saturating conversion of the prototype's fptosi;
  the release's inline `cvt.w.s` saturates the same way on the R5900 (guess, not checked in an
  emulator).
- The box DI node now exists only for sources with a box (made on first use).

## Corrected on the way, not release changes

None.
