# Stage 4: gamez/zValve (pilot)

Files: `src/gamez/zValve/valve_main.cpp`, `valve_list.cpp`, `zvalve.h`. Map rows: 29 exact,
5 deviating, 2 removed, 0 new (`notes/small-3.md`). Worker `socom-release-stage4-v1`, 2026-11-28;
second agent `socom-release-stage4-check-k3`, 2026-11-28: matches the release.

Method: both programs' instructions side by side (Ghidra, read-only), every callee and data
address mapped through `function-map.tsv` and `data-map.tsv` (all callees and the `ZAnim`,
string and jump-table addresses pair; `ZAnim.m_CurAnim` is +0x38 on both sides). The release
build drops the whole valve-watch debug hook: every deviation below is that, plus one
compiler-level difference. Addresses without a tag are the prototype's.

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x30d7e0 | 0x2f60b0 | `CValve::MakeCallbacks` | the `debugValve(this, 1)` call (0x2f60c8) is gone; the rest is identical | source unchanged (the port already left the call out); comment and mark |
| 0x30ef00 | 0x2f77e0 | `CValve::CValve(const char *, u32, VALVE_TYPE)` | the walk of `valveWatch$1141` after the flag store (0x2f78d4..0x2f7914) is gone; returns at 0x30eff4 (release) | source unchanged (the port left the no-effect walk out); comment and mark |
| 0x30f010 | 0x2f7930 | `CValve::CmdParseCmp` | the four `debugValve(valve, 0)` calls after the inlined ParseValveName's Create are gone (Create's result stays in v0 instead of s1: registers only); the real operand is converted inline (`cvt.w.s`, 0x30f690 (release)) where the prototype calls `fptosi` (0x2f7fe4) | the `debugValve` call in the parse lambda deleted; the `(s32)` conversion is the same source for both (a compiler difference, a comment at the line) |
| 0x30f720 | 0x2f8070 | `VALVE_CMD_DATA::ParseValveName` | the watch walk after Create (0x2f80e4..0x2f8144) is gone; Create's valve is returned at once | source unchanged (the port left the walk out); comment and mark |
| 0x30f960 | 0x2f8310 | `VALVE_CMD_DATA::Compare` | `debugValve(valve, 0)` and the inline watch walk are gone; `GetValue` is inlined at 0x30f9f4..0x30fa6c (release) (flag 0x10: the valve named by m_value through the argument list (0x4), the anim (0x8) or as a pointer, its 16-bit value or 0; else the low half of m_value); frame 0x60 -> 0x40 | the operand computed in Compare as the release does; the call deleted; the change-test quirk is in both and keeps both addresses |

Sure: all five; each diff is complete (every other instruction is equal modulo addresses and
register choice).

## Removed

- `VALVE_CMD_DATA::GetValue` (0x2f8600): inlined into Compare, its only caller. Definition and
  its declaration in `zvalve.h` (inside the `14VALVE_CMD_DATA` region) deleted; fence kept.
- `debugValve(CValve *, bool)` (0x2f8730): the debug hook. Its callers (MakeCallbacks, four in
  CmdParseCmp, Compare) are all in this module and dropped their calls. Definition deleted; fence
  kept.
- `valveWatch$1141` (0x43a7e0, data map `removed`): the hook's table, read by the hook, the
  constructor, ParseValveName, GetValue and Compare in the prototype and by nothing in the
  release. It has no definition in `src/` (a function-local static the port never wrote), so it
  is named in debugValve's mark; its `@socom-artifact ... socom:data:0x43a7e0` line stays.

## Corrected on the way, not release changes

The same in both executables, wrong in the source before stage 4:

- `CmdParseCmp`: `_calloc(16, 1, ...)` had count and size swapped; both pass `_calloc(1, 0x10,
  "valve_main.cpp", 328)` (0x2f7964; 0x30f044 (release)). Now `_calloc(1, 16, ...)`.
- The constructor: `zstrdup(name)` expanded to `__FILE__, __LINE__`; both pass
  `_strdup(name, "valve_main.cpp", 438)` (0x2f789c..0x2f78ac; 0x30efbc..0x30efcc (release)). Now the
  literal tag, as `SetName` has it.
- `CmdTickCmp`: the comment said Compare is inlined; both tail-call it (`j Compare` with
  a0 + 4, 0x2f8160; 0x30f7b0 (release)). The code already called Compare; the comment is fixed.

## Exact pairs and callers

- No exact pair needs a source change.
- No other module calls GetValue or debugValve (prototype xrefs, `src/` and `port/`).
  `zvalve.h` changed (one declaration), so the whole port sweep was compiled.
- Callees that are deviating in other modules (`_strdup`, `_calloc`, `atol`, `CZAnim::AddValve`,
  `CZAnim::GetValve`) are those modules' work.

## Checks

- `python tools/release/srcmarks.py --check gamez/zValve`: ok, 5 deviating (3 source
  unchanged), 2 removed, 1 data row named.
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain): `units zValve` 2 of 2, `headers zValve` 1 of 1, the
  whole `units` sweep 241 of 241 (the header changed); after the corrections `units zValve` again.

## Open points

- Not run: the VALVE command parse and the compare in an emulator (the demo's m8 scripts are
  compiled, as the prototype comment says); stage 5 covers behaviour.
- The `VALVE_CMD_DATA` layout comment in `zvalve.h` still cites `GetValue (0x2f8600)`, a
  prototype function the release no longer has: kept, it is prototype evidence.
