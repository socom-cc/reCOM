# Stage 2: the two third-person camera positions (2026-12-17)

SOCOM 1's `CAppCamera::GetThirdPersonCamPos` (release 0x1ec5c0) has two descendants in the SOCOM 2
prototype, 0x215d70 and 0x216070. The tool left 0x215d70 unsure and the first checkers settled
0x216070 as new; `leftovers.md` left the pair undecided. Read in Ghidra (`s2_proto.elf`, read-only)
and against `src/gamez/zCamera/camera.cpp` by the coordinator.

Both take the body's root bone position (the origin without one), shift it by the peek (2.5 left,
2.8 right per unit), raise it, move it back, write the aim point, rotate the offset by the seal's
look quaternion, set the aim's z from the look's pitch (-3 up, -8 down as literals in the
decompilation; not checked in the listing against SOCOM 1's two static floats -3 and -7), ease the
distance as the look tilts, and return the eye along the look direction. Both begin with a branch
SOCOM 1 does not have: when the member at +0x60 differs from `m_entity` (+0x5c) they return a
fixed offset from a global vector (0x5636a8 and 0x563698) and its length.

| | 0x215d70 | 0x216070 | SOCOM 1 0x1ec5c0 |
|---|---|---|---|
| Behind | 49.5 | 28 | 28 |
| Distance eased toward | 50 | 14 | 14 |
| Height above the root | 10 | 5.5 to 10 by the root's height (0 at 2.169155, 1 at 5.6) | 10 |
| Callers | `FirstToThirdPersonTransition`, the tether camera 0x212540 | `APTeatherCam`, the camera mode 0x212ac0, the second transition 0x2155e0 | `FirstToThirdPersonTransition`, `APTeatherCam` |

## Decision

- 0x216070 = SOCOM 1 0x1ec5c0 `GetThirdPersonCamPos`: it keeps the function's distances. This
  replaces g2's row `0x216070 new`.
- 0x215d70 is new: a far copy of it, although it holds SOCOM 1's place and is nearer to it
  instruction for instruction (it lacks the height code). Its name `GetFarThirdPersonCamPos` was
  proposed by the coordinator and accepted by the user on 2026-12-17; the row is flagged `guess`.

The decision is a judgement: the place and the opcode ratio speak for 0x215d70, the constants for
0x216070, and SOCOM 1's two callers split between them.

## Members

`CAppCamera` in SOCOM 2: `m_entity` +0x5c (SOCOM 1 +0x44), a new seal pointer at +0x60 compared
with it (meaning not established; the two could be the other way round), `m_skel_root` +0x68
(SOCOM 1 +0x48). `CZSealBody::m_fwdlook` is at +0x1060; the body used for `PartInSpace` is the
base at +0x160. `peekCur` is at gp-0x68bc.
