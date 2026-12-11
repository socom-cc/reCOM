# Stage 4: gamez/zSeal, part A, second worker: CZSealBody::ComputeNextPosition

The one function part A (`stage4-zSeal.md`) left unworked: `CZSealBody::ComputeNextPosition(float)`,
0x256090 (release, 13160 bytes) / 0x250f40 (12780 bytes), in `src/gamez/zSeal/seal.cpp`.
Worker `socom-release-stage4-w34`, 2026-12-04.

Second agent: `socom-release-stage4-check-k35`, 2026-12-04: ComputeNextPosition read in full beside the release: the eight changes are right and the inline IsFalling / IsLandingFromFall are exactly 0x287470 / 0x2873e0 (release); no fault: matches the release.

Method: both listings (`build/release/stage4-check-k8`) sliced and diffed with part A's helpers
(`build/release/stage4-w32/L.py`, `dr.py`); chord registrations and VU transform loops folded
(`build/release/stage4-w34/cond.py`) and both executables read block by block; immediate constants
counted on both sides (`kc.py`); every `$gp` and `lui`/`lwc1` data load and every call compared by
name. Each compare operand traced to its load in both (the still / turning / landing flags in
s2 / s5 / s0 (release), the blend-state-8 test in v0 across the falling branch, the stance
height in $f21). Offsets checked against part A's shift table: all member offsets are shifts
(CEntity +12 for m_velM / m_velW / m_velR / m_node; dpos / m_my +32; chordStart / numChords /
m_carry +36; m_airborne +44; m_dT +48; m_descent / m_inAirHorizVel / m_fire +52;
m_curr_aimpos / firepos / firept +64; CSealCtrl's fudge velocities +8; GetRootPart's vtable slot
100 -> 116). No member is new; `zseal.h` is unchanged.

## Real changes

| release | finding | source now |
|---|---|---|
| 0x2560fc .. 0x256194 | Crouch2Prone: the shift is `(flags & 0x20 ? -8 : 8) / Top()->Representative()->TrueLoopTime()` (was -5 / 5) and is stored into the blend's m_dpos directly (the prototype turned it by the node's matrix) | so |
| 0x256314, 0x256320 | IsFalling (0x287470 (release), new) replaces the inline fall test; IsLandingFromFall (0x2873e0 (release), new) is asked too | both written inline (the same two-anim tests), waiting comment. Done with zSeal (2026-12-10): seal.cpp:ComputeNextPosition calls IsFalling / IsLandingFromFall. |
| 0x256784 .. 0x2567f8 | the stay test: state 8 stays; with m_carry set only state 10, Stabbed or ReceiveRestraints stay (the still test skipped; the prototype: state 10 with m_carry, else the still test) | so |
| 0x256814, 0x25684c | a body landing from a fall never stays (player and other bodies) | so |
| 0x256878 | BuddyCarryBody playing: always moves (overrides the above, state 8 included) | so |
| 0x2568a4, 0x25693c | staying and the ClimbOver / ClimbOffLadder ways out no longer clear m_get_new_altitude (the two -129 masks gone) | so |
| 0x256d24 | `ahead = dir * 1.1` computed before the chord branches (was inside the player branch; no effect) | moved |
| 0x256e18, 0x257a10 | falling and dying chords: the move gets the scaled direction (radius * 1.4) added after the gravity step | so |
| 0x257988 .. 0x257990 | the dying chord set also for a body landing from a fall | so |
| 0x2583b8 | MoveAwayFromWallFactor only when m_velM.z > 0.01 (0x3c23d70a; was > 0) | so |
| 0x258668, 0x25893c | the player's second chord: height = the head part's body-space y (PartInSpace(m_head)) + 2, no longer the stance height (19.1 / 15 / 6; that one stays for the prone step) | so |

Compiler only: IsCurrentBlend inline (BaseAnim against m_CurrentBlendAnimType: the `sltiu`s),
`CMatrix::operator()(3, 0)` inline (the ten `li a1,3` gone), `sqrtf` -> `sqrt.s` (five), the
stack frame (2512 -> 2576, s8 used).

Constants (all immediates; the function has no literal pool and no string): new -8, 8, 2 (twice),
0.01; gone -5, 5; unchanged 0.5, 1.4, 1.1, 0.6, 0.3, 1.2, 9.55, -0.2, 150, 0.0005, 0.001, 19.1, 15,
3.5, 8, 6, 2.25, -4, 4, 2, 1.1, -1, 1.75.

## Members added

None.

## Waiting calls

- `IsFalling` 0x287470 (release) and `IsLandingFromFall` 0x2873e0 (release) (seal_body.cpp, the
  user's names, rows 146 / 145): written inline with a waiting comment at 0x256314 (release); the
  seal_body.cpp part replaces the two lines with the calls. Done with zSeal (2026-12-10): seal.cpp:ComputeNextPosition.

## Statics and data

| release | prototype | name | row | note |
|---|---|---|---|---|
| 0x48d9b0 | 0x475d24 | MoveAwayFromWallFactor$3232 | exact | 1.75, guard below |
| 0x48d9b4 | 0x475d28 | init$3233 | deviating, size 1..16 | one byte as before; 0x48d9b8 / 0x48d9bc are PostComputeNextPosition's new statics (part A): size-only, not a change |
| 0x48d98c | 0x475d20 | curChord | deviating, size 4..36 | one word; 0x48d990 .. is CollidePlayers' (part A's note) |
| 0x44b0b0 | 0x43a2a0 | dilr | exact | |
| 0x467400, 0x520a60 | 0x44f530, 0x508470 | zero__6CPnt3D, theCharacterDynamics (+0, +0x1c) | | |
| 0x48cd00 .. 0x48cde8 | | ClimbOver, ProneR/LStrafe, Stabbed, ReceiveRestraints, BuddyCarryBody (AnimTypes) | exact | the last three newly read here |

Mispaired rows: none found for this function (the two size ranges above are part A's known
neighbours).

## Corrected on the way, not release changes

- A second `curChord >= 50` test and `m_Type = 2` store before the third player chord: neither
  executable has them (the chord helper does both); removed.

## Behaviour risks for stage 5

- Crouch-to-prone moves 8 per anim loop; a zero TrueLoopTime would divide by zero (the release
  does not guard either).
- Bodies landing from a fall keep moving and probe walls; carried bodies with m_carry move unless
  stabbed / restrained / state 10; the altitude query flag survives standing still.

## Doubts

- IsFalling / IsLandingFromFall inline rather than called (behaviour the same); the seal_body.cpp
  part should swap them in.
- The meaning of m_carry (carrier or carried) is taken from the existing source; the release only
  tests it for NULL here.

## Checks

- `srcmarks.py --check gamez/zSeal`: 1540 findings (1541 before); none in seal.cpp or naming
  ComputeNextPosition.
- `audit docblocks`, `audit source-trace`, `guard provider`: pass.
- Port (pinned toolchain): `units zSeal` 28 of 28, no warning in seal.cpp; link: exit 0,
  undefined 0, multiple 0.
