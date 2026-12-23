# Stage 4: gamez/zValve (SOCOM 2 prototype)

Files: `src/gamez/zValve/` (`valve_list.cpp`, `valve_main.cpp`, `zvalve.h`). Map rows: 31 deviating, 10 new, 3
exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new function
that has source in the instructions and found no difference in what they do. The open point about the
numbers of the commands comes from that reading.

Method: every deviating and new function read in the instructions of `s2_proto.elf`, Ghidra read-only; then the
instructions run (see Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**Bit operators.** `CValve::ParseOperator` knows eight more: `|`, `&`, `|~`, `&~` ask whether the result is not 0;
`|=`, `&=`, `|=~`, `&=~` store it. The first four took the numbers 7 to 10, so `=`, `+=`, `-=`, `*=` moved from 7-10
to 11-14; the last four are 15 to 18. `VALVE_CMD_DATA::Compare` follows.

**Two script commands (new).** `VBIT` takes a valve, `get`, `set` or `clr`, and bit numbers; its record is `VALVE`'s
with `&`, `|=` or `&=~`. `VWATCH` sets a new bit in the valve (`m_watched`, bit 26 of the word at +4). No instruction
that reads that bit was found in this build.

**`CValve::Uninit`** gives every valve back, of whatever type; it was empty. `StopEngine` calls it.

**Code moved out of line.** Both `Create` call `GetByName`; `Parse` calls `Create`; `Reset` and `Close` call
`FlushNames`; `~CValvePool`'s body is `Clear`, the loop of `CValveSaveManager::Serialize` is `WriteValves`. Behaviour as
before.

**Names of valves** are allocated by `_zstrdup` and freed by `_zfree` (line tags 560, 570). `CmdParseCmp` allocates with
line tag 363.

**Compiler only:** `DeleteCallbacks`, `AddCallback`, `MakeCallbacks`, `Open`, `GetByName`, `Acquire`, `FlushNames`,
`ParseValveName`.

## Guesses

`m_watched`; the member `m_type` of `CValveOpDelete` (the class name stands in the release's symbol for `remove_if`); the
names of the new operators in `OP_TYPE`. In that enum `OP_CMP_EQUAL` and `OP_CMP_NOTEQUAL` stood the wrong way round;
nothing used them. That `WriteValves` is a static member (it gets no `this`).

## Quirks of the target kept in the source

- `~` works on 32 bits of a 16-bit operand: `|~` is always true, and `|=~` calls the callbacks for "set" every
  time, also when the stored 16 bits stay the same or are 0.
- `VBIT` and `VWATCH` with `INPUT_VALVE<n>` give no record at all, though the code after the test provides for it.
- `VBIT` with a word other than the three makes a record with operator 0, which is always true. A bit number from 16
  on has no effect on a valve.
- `CValveSaveManager::UnSerialize` leaves a missing `VAL` as it finds it on the stack; ours is 0 (as before).

## Where the source stands apart from the map

- `CValvePool::Release` (0x351cb0): in SOCOM 2 this address is the call operator of `CValveOpDelete`: it gets the
  predicate and the valve, tests the type, and has `Release`'s body inline. Ours keeps `Release` and has the
  predicate as a class of its own, `CValveOpDelete`. The map's pair is right as far as the body goes.
- `Uninit`, `Reset` and `Close` share the file-local helper `ReleaseValves`; the target writes the lines out three times.
- `ParseOperator` keeps its two tables; the target compares one string after another, in the same order.

## Touched outside the module

- `zSeal` (`seal_tasks.cpp`): `CTParam::Tick` tests for `OP_EQUAL` (11) in place of 7, because `CTParam::Parse` stores
  what `ParseOperator` gives. SOCOM 2 does the same (0x30a5ac). Behaviour kept; the rest of the function is the release's.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zValve`: ok; the modules worked before and the
  release lane's marks still ok.
- An emulated R5900 (untracked): 400 random sequences of 60 calls, SOCOM 2's instructions against our compiled source:
  `Open`, both `Create`, `GetByName`, `AddCallback`, `Destroy`, `Reset`, `Close`, `Uninit`, `Compare` with the
  operators 0 to 20 and every way of naming a valve, `ParseOperator`, the parsers and ticks, `Serialize`, `UnSerialize`,
  `~CValvePool`. The valves, the pool, the callbacks, the allocation calls with their tags, the answers and the
  records are the same in all of them. A wrong number put into our operator table on purpose is found.
- Every unit of `src/gamez` and `src/Apps` compiles.

## Open points

- Not run in PCSX2.
- Compiled scripts carry the operator numbers. A SOCOM 1 archive with `=`, `+=`, `-=` or `*=` in a `VALVE` command
  now means a bit test; SOCOM 2's data is needed.
- Compiled scripts also name a command by its place in the order of registration (`anim_main.cpp`). `VBIT` and
  `VWATCH` move every command registered after `VALVE` (camera, player, wind, HUD, image recorder) two places up,
  as in SOCOM 2, so SOCOM 1's scripts of those commands no longer fit. SOCOM 2's do not fit yet either: its
  0x2d57d0 registers `RESET_BODY_PARTS` just before `VALVE`, which ours lacks; the whole list stands in
  `stage4-zAnim.md`. That comes with zSeal and zFTS (zAnim's own 60 commands are done).
- `CValve::RegisterCommands` is called by `HUDRegisterCommands` (0x224a60) in SOCOM 2; in ours still by
  `CMission::Init`. It comes with `zFTS`.
