# SOCOM 2 prototype lane: rules for the branch `apache-proto`

The branch `apache-proto` reconstructs a prototype build of SOCOM 2 from the SOCOM 1 release
that the branch `fts` finished. The user asked on 2026-12-13 for the same workflow as the move
from `fts-proto` to `fts`: the rules of [the release lane](../release/RULES.md) hold here, read
with "SOCOM 2 prototype" for "release" and "SOCOM 1 release" for "prototype". This file states
only what differs. `AGENTS.md` holds wherever neither file says otherwise.

## Target and reference

| | Target (SOCOM 2 prototype) | Reference (SOCOM 1 release) |
|---|---|---|
| Executable | `support/s2_proto.elf` | `support/SCUS_971.34` |
| SHA-256 | `2ef31ae1184dcf9d01f1b1fe000c9bdd39111c843018dec4e19e18ac45d0e34b` | `5111e776f64611ae1dcdc725f0ce9db660e90e1763e897e8f5b90f7402ce30d1` |
| Symbols and debug data | none (stripped) | none; named and typed by the release lane |
| Ghidra program | `s2_proto.elf`, project path `/s2_proto.elf` | `SCUS_971.34`, project path `/socom-release` |

- The executables are untracked; each checkout supplies its own copies under `support/`.
- The disc's content is user-local. Its location is never written into a tracked file.
- Read-only on this branch: the SOCOM 1 release and prototype executables, their Ghidra
  programs, the tracker, the debug data, the type archive and the record under `docs/release/`.
- Nothing from this branch is merged into `fts`. Changes travel the other way.

## What differs from the release lane

- **Both sides are stripped.** A name reaches the target only through a pairing with a
  reference function, whose own name came from the SOCOM 1 prototype's debug data (a fact) or
  from the release lane's name review (a reviewed proposal). A new function's name is a
  proposal and goes through the same review by the user.
- **The reference is two steps away from the debug data.** Where the SOCOM 1 release has no
  counterpart, the SOCOM 1 prototype (`support/socom.elf`) may be consulted as further evidence.
- **Far more code is new or changed** (see `notes/intake.md`). A weak pairing is not evidence:
  a pair below the comparison's settled threshold carries nothing over until it has been checked.
  The threshold is a similarity of **0.70** (the user's decision of 2026-12-13, as a first
  baseline whose accuracy the module checks measure): the tool flags a deviating pair under it
  `below-line`, and the check lists hold it as an uncertain row.

## The record

- `docs/apache-proto/function-map.tsv` and `docs/apache-proto/COMPARISON.md`, generated;
- one note per module under `docs/apache-proto/notes/`;
- the commits.

The tools are the release lane's, under `tools/release/`, given this lane's executables and
record folder (`tools/release/lane.py`; `compare.py --lane apache-proto`); their tests stay in
`tests/release/`. Scratch output goes under `build/apache-proto/`.

The tools keep the release lane's words. In the map's columns, the generated report and the
check sheets, `release` is this lane's target (the SOCOM 2 prototype) and `prototype` is its
reference (the SOCOM 1 release).

Stage 3's first step takes the lane the same way: `names.py --lane apache-proto` reads this
folder's map, notes and `approved-names.tsv`, reads names from `SCUS_971.34`, writes to
`s2_proto.elf` only and keeps its record in `ghidra-applied.tsv` here. A plan made for one lane
is refused under the other. The comment it writes at a function starts `SOCOM 2 prototype map:`
and calls the other side `SOCOM 1 release`. `starts.py` and `signatures.py` take the same option.
Signatures are read from `SCUS_971.34`; every type one names must be in `s2_proto.elf` first, and
no signature is derived from a mangled symbol, because the reference has none.

`rttinames.py --lane apache-proto` labels the class records and vtables from this executable's own
RTTI strings. Its reader is still proved on `socom.elf`, the only executable with symbols;
`SCUS_971.34` says which classes are new. It runs before the lane has a data map. A class name in
an RTTI string outranks the class name a pair carries over from SOCOM 1.

`datapair.py --lane apache-proto` pairs the data and writes `data-map.tsv` and `DATA.md` here. The
reference is stripped, so its objects are the committed rows of `docs/release/data-map.tsv` (name,
size, section, owner); a word of one is a pointer where the original object in `socom.elf` has a
relocation. `settled-data.tsv` here holds this lane's checked rows. `globals.py --lane apache-proto`
then carries names and types, and `references.py --lane apache-proto` adds the references from code
to data that Ghidra's analysis could not make. `typeedits.py --lane apache-proto` is this lane's last
step of stage 3: a short, hand-checked list (`type-edits.json`) of structures SOCOM 2 changed, of
objects typed from the start-up code, and of wrong `this` types. The release lane's step
(`globaltypes.py`, types from the debug data) has no lane option.

## Ghidra

- Three programs are open in the project. Every call names its program.
- Writes go to `s2_proto.elf` only. `SCUS_971.34` and `socom.elf` are never written.
- The user saves, or gives permission for one save of `s2_proto.elf` through the bridge
  (`save_program`). Ask before every save; one permission covers one save (the user's rule of
  2026-12-22). The no-scripts rule holds.

## Stages

The six stages of the release lane: intake, comparison, names and types, reconstruction, build
and behaviour check, joint verification, each done on the same condition.

### Stage 4 marks (provisional until the user confirms)

The release lane's marks and rules hold, with the word `s2_proto`:

- `/* s2_proto 0x<address>: deviating; <what changed> */` under a fence, `/* s2_proto: removed; <why> */`,
  `/* s2_proto 0x<address>: new; <what> */` above a new function. The SOCOM 1 `release` marks stay; this
  lane's mark goes beneath them.
- In comments an address without a tag is still the SOCOM 1 prototype's, `(release)` the SOCOM 1
  release's; a SOCOM 2 address carries `(s2)`.
- A function that moved to another file stays under its SOCOM 1 fence; its mark names the new file.
- Library code the compiler made for a unit (template instances), new string literals and tables get
  one mark line each in a block at the end of the unit.
- A change a module forces on another one (a layout read in many places) is made there with the same
  behaviour and no mark, and is listed in the note under "Touched outside the module".

`docs/apache-proto/stage4-modules.tsv` lists the modules worked.
`python tools/release/srcmarks.py --lane apache-proto --check <module>` checks the marks against this
folder's maps, and the fences against the commit stage 4 started from. It passes before a module goes
to its second agent.
