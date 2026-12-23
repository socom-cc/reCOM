# Stage 4: gamez/zGame (SOCOM 2 prototype)

Files: `src/gamez/zGame/`: `game_main.cpp`, `game_state.cpp`, `game_engine.cpp`, `zgame.h`. Map rows: 33 deviating, 13 new, 16 removed,
5 exact functions. Written 2026-12-23.

Second agent: pending.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then compared by an emulated R5900 (see Checks).
Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The network's thread while a state loads.** `StartNetTickThread` (0x241ed0, was in line in `CGame::Tick`) takes its stack from the heap (0x11000
bytes, line 196) and fills the memory before, in and behind it. `Tick` frees it when the thread has ended (line 236). The static stack of 69632 bytes is gone.

**The voice is not ticked by the game any more.** `CGame::Tick` lost `theVoice.PreTick()` and `theVoice.Tick(dT)`: `CZNetVoice` is gone in SOCOM 2
(zNetwork).

**The engine's start.** One pad is made, was two (both are still given back). The texture effects are told their count, 20. The start ends with
`ai::ReservePathPlanner` (0x1b3b10). The seal's animation object is made, stored and destroyed inside `CSealAnim`'s functions (0x2b3270, 0x2b31f0).

**The state stack** does the same: `PopTo` calls `Pop`, and `Pop`, `Push` and `Switch` call `Acquire` (were in line). `CGame` is 120 bytes (was 124), by the
library's smaller deque; our members now stand in the target's order.

## Guesses

- `net_tick_thread_stack` as the name of the pointer 0x559438: SOCOM 1's name of the array.
- That nothing reads the filling (0xfa, 0xea): it looks like a measure of the stack's use.
- `NetTickThreadRunState` is volatile: the target reads it back from memory right after storing it (0x241fbc, 0x2422c4).

## Quirks of the target kept in the source

- `Tick` waits without end if `CreateThread` fails while the run flag is set.
- `PopTo` searches the stack without a lower bound.

## Where the source stands apart from the map

- The unit's two stream objects (0x48d790, 0x48d794 (release)) are "removed" in the map and 0x559444, 0x559448 "new": the same objects. Likewise the record of
  `m_pool`'s destructor (0x58db00) and two strings.
- The largest sizes of the library's containers (0x51cba8, 0x51cbf0, 0x51cc50) are marked in `game_state.cpp`; other modules' instances use them too.
- `deque` and `vector` instances, `__sinit` and vector destructors are made by the compiler.

## Touched outside the module

- `gamez/zFTS/fts_state.h`: the declaration of `~CGameStateChangeCmd`, an empty function that is gone.

## Checks

- An emulated R5900 (`build/apache-proto/stage4-zGame/emu/`): SOCOM 2's instructions against our compiled source; random calls of `Switch`, `Push`,
  `Pop`, `PopTo`, `Tick` (with and without a network), `StartPlay`, `StopPlay`, `StartEngine`, `StopEngine`, `CreatePool`, `Acquire`, `Release`, and the thread's function 0x241fa0. Every member, the
  pool, the queue's effect and every call outside with its arguments were compared: 0 of 6563 steps differ. The first runs showed that the port's
  compiler dropped `Tick`'s last store to the run flag; hence `volatile`.
- Every instruction of the authored functions was reached but padding. Controls: 60 single instructions altered, 44 noticed; the 16 others
  change nothing (low address bits of 16-byte loads, unused bits, equal results).
- Stand-ins on both sides, so not tested: all states, `zNetUpdate`, `CConsole::Tick`, the thread calls (the thread is played by the test: it runs at once and ends
  when told), memory, and every function `StartEngine` and `StopEngine` call. The missing call of `ai::ReservePathPlanner` is left out of the comparison.
- Compile sweeps: every unit of `gamez/` and `Apps/`, 255 of 255, fail 0.
- Test hooks, with and without the trace: 40 of 41 compile. `spawn/hook_spawn.cpp` does not, as before this change (private members of `CDynTexList`).

Data: the module reads none.

## Open points

- zAI: `ai::ReservePathPlanner` (0x1b3b10) reserves two static vectors of the A* planner, 1024 nodes and 24576 places. Ours has the vectors in each
  planner and reserves there; `StartEngine` says so in a comment.
- zSeal: `CSealAnim::CSealAnim` (0x2b3270) and its destructor make, store and free the object themselves; ours is made by `StartEngine`.
- Offline nothing ticked in `theVoice`: `m_isOn` is only set by `Init`, which a game without network does not call.

## Second agent (2026-12-23)

No fault. The emulator test with fresh seeds: 3245 steps, 0 differ.
