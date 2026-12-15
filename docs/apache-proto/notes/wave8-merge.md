# Stage 2: merge of the eighth wave (2026-12-15)

The eighth wave checked the fifteen small game modules with three checkers:

| Checker | Modules | Note | Settled rows |
|---|---|---|---|
| apache-proto-check-g27 | zArchive, zSystem, zUtil | `zArchive-zSystem-zUtil.md` | 233 |
| apache-proto-check-g28 | zGraph, zSoftImage, zValve, zVideo, zMPEG, zConsole | `zGraph-small-a.md` | 248 |
| apache-proto-check-g29 | zGame, zIntersect, zBone, zInput, zMath, zSave | `zGame-small-b.md` | 202 |

One row of `zGame-small-b.md` (0x206070, new) was already settled with the same verdict; the
earlier row stays.

## The one conflict: the deque `push_back` at 0x242fb0

The third wave settled SOCOM 2 0x242fb0 as SOCOM 1 0x24a490 (`push_back` of `deque<unsigned>`).
`zGame-small-b.md` shows that SOCOM 2 keeps one `push_back` for both of SOCOM 1's instances: 0x242fb0
has the callers of 0x24a490 (`CPipe`, `CVisual::Init`) and of 0x210030 (`CGame::Pop`, `Push`,
`Switch`, `CRdrEditor::push`), and it stands in `game_state.cpp` at 0x210030's place.

Decision: the pair follows the place, as an owner follows the unit that emits the copy.

| SOCOM 2 | SOCOM 1 | |
|---|---|---|
| 0x242fb0 | 0x210030 | the instance kept, in `game_state.cpp` |
| removed | 0x24a490 | merged into 0x242fb0 |

The earlier row `0x242fb0 0x24a490` is dropped.
