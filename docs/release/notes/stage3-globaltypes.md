# Stage 3: types for named globals (running note)

Types for the named globals of `SCUS_971.34` that the globals step left untyped
(`stage3-globals.md`, `stage3-references.md` "Open"), from the prototype's debug data and from
release code that names a class: `tools/release/globaltypes.py`, rules in `RULES.md` ("Stage 3:
types for globals from the debug data"). Tool, plan and dry runs by `socom-release-globaltypes-t1`
on 2026-11-28; review and check script by `socom-release-globaltypes-review-r7`; applied, saved and
confirmed by the coordinator the same day (section "Applied"). The user ordered the step ("type the
globals from the debug data").

## What the sources hold (first plan)

- 3,696 named globals; 796 already hold a data item at their address (the 250 types of the globals
  step, strings, other items), so 2,901 are untyped.
- The prototype ELF has 1,570 DWARF variable records with a fixed address (689 globals, 671 file
  statics, 210 function statics) at 962 addresses. Only 356 of the 2,901 untyped globals have one:
  the debug data does not describe most globals. `boneArchive` has none, and no type
  `CScriptArchive` exists in the debug data at all (hence the skeleton's `int[45]`).
- Release code names a class for 303 of them (a registered destructor, a stored vtable, a
  constructor call); 253 of those have no variable record.
- 601 more are defined by a `src/` annotation and have neither: `source only`. 1,075 have nothing.

## The plan (`plan-all`, sha256 `787f3c98614e6253d11b41110c4f8e112c0c536f5aa45a21f6adb5b1aeb61d2d`)

After the review (below) and the pilot: 2,895 untyped named globals (the six pilot entries now hold
their types), 351 with a variable record, 302 with release code evidence.

| Group | Kind | Block | Planned |
|---|---|---|---|
| dwarf | scalar (`int`, `float`, `schar` guard flags, `bool`, `uchar`) | uninitialised | 87 |
| dwarf | scalar | initialised | 2 |
| dwarf | array (`int[128]`, `uchar[256]`, `uint *[3]`, `int[10000]` ...) | initialised | 14 |
| dwarf | array | uninitialised | 4 |
| dwarf | pointer (`CNode *`, `OrdersMenu *` ...) | uninitialised | 5 |
| dwarf | composite (`CZOnlineLobby`, `std::locale` ...) | uninitialised / initialised | 9 / 1 |
| code | composite (`CSTable` 40, `CSaferStr` 9, `CEntityList` 4 ...) | uninitialised | 66 |

188 types and 188 plate lines; 66 of them are `single-aligned` pairs taken by rule A (9) or rule B
(57). 10 writes add an array or pointer type to the table (no composite). No planned type makes a
reference. 164 references added on 2026-11-28 point into planned objects.

Withheld, by group:

| Reason | dwarf | code | neither |
|---|---|---|---|
| a data map flag (offset-changed 22, contradicted 19, size-changed 17, offset-outside 8, single-aligned with another flag 5, order-only 1) | 14 | 5 | 31 |
| single-aligned, rule B not met (no release access) | 6 | | |
| the debug type does not resolve (85 anonymous: RTTI records and empty vtable structures; a function pointer, `uint128`, `void`, zero-length and `int[17][3]` arrays, `_zmalloc` twice) | 93 | | |
| analysis data in the range: the clear list | 76 | | |
| holds a class whose layout the release changed (`zdb::DiIntersect` 56, vtable rows 26, `zar::CKeyRing` 1) | 30 | 53 | |
| the layout check (iostream file buffers whose types lack the vptr; `theVoice.m_channel` read as 2 bytes of an int; `m_goal__10CameraZoom`, a float copied through a GPR) | 8 | | |
| the class code names is a placeholder (51), not in the table (31), empty (39) | | 121 | |
| code evidence unclear (only constructor calls, a registration without a paired destructor) | | 7 | |
| name resolution (`LINE_DATA`: two types, case ignored) | 1 | | |
| a map withhold | 1 | | |
| source only / no source | | | 1,097 / 1,164 |

`boneArchive` (0x4b4320) gets no type: its pair is offset-changed (the first guard); it has no
variable record; release code registers it with `CScriptArchive`'s destructor, and
`CScriptArchive` is a placeholder in the release table and on the changed-layout list (its
destructor reaches +192 where the prototype's reaches +176). The other large instances stop at the
same guard, and their classes are on the list too: `theGame` (`COurGame`, the destructor reaches
+552 past the 528-byte prototype class), `archive` (`zar::CZAR`), `theMission` (`CMission`),
`g_MenuStack` (`CMenuStack`), `thePipe` (`CPipe`), `zVid` (`_zvid_public`).

## The clear list

76 objects in initialised data where analysis defined 145 untyped scalar items (56 before rule B). A
clear would drop no reference (none of them is a pointer item); references to them, labels and
plates stay. 45 of them are among the 67 objects of the globals step's list (`stage3-globals.md`);
together 98 objects. Not built; the user's decision.

## Classes whose layout the release changed

`docs/release/changed-layouts.tsv`, 163 rows: 51 objects proven, 30 objects likely, 79 vtables
proven and `CListItem` noted (changed); `CPnt3D` and `std::__list_imp<const void *, ...>`
unchanged. Proven objects: a constructor or destructor reaching past the prototype class, an
`operator new` size other than the class's at a paired site (`CPad` 404 -> 500, `C2DString` 136 ->
140, `CZLineMap` 68,464 -> 84,592), a secondary vtable at another this-offset, a bit mask that cuts a
bitfield of the class record (`zdb::DiIntersect`, `zdb::CDI`), accesses moved by one constant in two
or more paired methods (`CZAnim` +8 from +32, seen in 12 `CZAnimMain` methods through `m_CurAnim`;
`CZNetGame` +16 from +144; `CNetClock`; `CSndInstance`; `CSealCtrl`; `CPickup`), and `CZSealState`
and `CZGameState` from the notes. Vtable rows withhold by default (26 globals); a vtable change alone
moves no member, so the user may mark those rows `unchanged`. `CListItem` and `CZGameState` match no
type of the release table and withhold nothing (said in their rows).

## Review r7 and the pilot

`socom-release-globaltypes-review-r7` found the plan safe for a pilot on a subset, with two defects;
the coordinator applied six entries from the reviewed plan (`863efc43`): `DeltaAim`, `appCamera`,
`tau$13`, `RecoGcdData`, `g_strSkbUiVar`, `ZAnim` (reports `plan-all.apply-001..006`), saved and
confirmed. Fixed after it:

- `zdb::DiIntersect` changed at the bit level: the release constructor sets a fourth flag in byte +2
  (bit 3), which the prototype type gives to `m_Unused uint:13`. The tool now follows
  read-modify-writes of storage units and checks their bits against the debug data's bitfields; the
  row is on the list (proven, the reviewer's evidence). 54 entries planned before are withheld; the
  user is asked whether a type that shows the new flag as `m_Unused` is acceptable. The same check
  found `zdb::CDI` (a new bit in `m_reserved`).
- The changed-layout guard missed `std::__list_imp<...>`: the demangler and the archive spell
  `const void *` differently. Names are now matched in one spelling. The reviewer read every list
  helper as an exact pair and every member function of the nine holders accessing `this` identically
  in both executables, so the row is `unchanged` and the nine stay planned.
- Methods: changed classes are also derived from deviating member-function pairs whose accesses
  through `this` or through a pointer member move by one constant from some offset on. The
  reviewer's `_zsequence` is not on the list: `SeqValid` (0x1c3c50 / 0x1c4c30) reads `+0x54/+0x58`
  through `v1`, the word at `this+0x38` (`m_CurAnim`, a `CZAnim *`), not through `m_CurSeq` at
  `this+0x3c`, and those offsets lie past `_zsequence`'s 28 bytes; it is `CZAnim` that grew
  (`m_seq_data` at +84 -> +92, the same +8 shift as in `CZAnim`'s own `Copy`).
- Rule A (9) and rule B (57) plan `single-aligned` pairs, with the rule on the plate; the opcode-class
  check holds for every scalar of the debug group (a float is also stored as a constant's bit
  pattern from a GPR: `lui v1,0x3fa6; ori v0,v1,0x6666; sw v0`). 2 of the expected 11 rule-A entries
  hold `DiIntersect` and stay withheld.
- The apply reads the type table around every write, stops on a label made inside the range after
  the plan, and records a write sent before a stop as `unsaved`; `m_isDisabled__4CSnd` and the like
  say `bool by the prototype's stores` where the release only reads them.

Neither the six applied types nor the 250 of the globals step contradict the new checks.

## Applied

194 types, each with one plate line that names its source: 127 from the prototype's debug data
(record kind `data-type-dwarf`) and 67 from the release's own registrations (`data-type-code`).

| Type | Count |
|---|---|
| `CSTable` | 49 |
| `schar` (the compiler's `init$` guards, as the debug data has them) | 46 |
| `float` | 25 |
| `int` | 10 |
| `CSaferStr` | 9 |
| `bool` | 6 |
| `CEntityList` | 4 |
| other scalars, pointers and arrays | 31 |
| other class instances (`CZAnimMain`, `CZOnlineLobby`, the lists, `std::locale`, ...) | 14 |

| Run | Types | Outcome |
|---|---|---|
| pilot, one entry at a time | 6 | a float, a pointer, an array that adds a table row, a pointer array in initialised data, a class instance from code evidence, `ZAnim` with 432 references pointing into it; each checked, read back, saved, confirmed |
| batch 1 | 25 | no stop; check clean; saved, confirmed |
| batch 2 | 50 | no stop; saved, confirmed |
| batch 3 | 50 | no stop; saved, confirmed |
| batch 4 | 63 | no stop; saved, confirmed |

No run stopped and analysis answered no write. The reviewer's check compared the whole program
with a baseline after each run: functions, signature lines, data items, labels, the type table,
bookmarks, the references to and from every planned object, and the decompiler text of fifteen
functions. Stored state matched every time: the only additions are the planned data items and the
planned array rows of the type table. The check's items were all decompiler text, of the kinds a
type is meant to produce: the line `WARNING: Globals starting with '_' overlap smaller symbols`
gone from functions that use a typed object, a constant read with the object's type
(`(OrdersMenu *)0x0`), a local taking the type of the global assigned to it.

Read back in the decompiler: `DeltaAim = DeltaAim + dT;`, `RecoGcdData[col]`,
`ZAnim.m_cmd_if.data_type`. A fresh plan has nothing left to apply.

With the 250 of the globals step, 444 of the 3,696 named globals hold a type.

## Still untyped, and why

| Reason | Count |
|---|---|
| no debug record and no code evidence | 1,164 |
| only the reconstructed source declares a type | 1,091 |
| the class the code names is a placeholder, missing or empty in the release's type table | 121 |
| the debug type does not resolve to a table type | 93 |
| holds a class whose layout the release changed (`DiIntersect` 56, vtable rows 26, one other) | 83 |
| analysis already defined untyped data in the range (the clear list) | 76 |
| the pairing is flagged (contradicted, offset-changed, size-changed and the like) | 50 |
| smaller cases | 23 |
## The types laid already

The layout check over the 250 types of the globals step and the six of the pilot finds 10, all
present in both executables, so modelling gaps of the prototype's types rather than release
changes: the eight iostream objects (`cin`, `cout`, ... whose `basic_istream`/`basic_ostream` types
have no component for the vptr at +0 or +4), `theUIVarManager` (the vptr of `CSaveModule` at +0),
`m_BombStatus__11CZBombState` (a 1-byte read of `HolderObjectIndex`, an `int`). For stage 4.

## For stage 4

- The ten gaps above.
- `CZOnlineLobby.m_curr_seq_idx` (an `int` at +148) is read with `lbu` in exact methods: a gap in the
  prototype type. The planned `theLobby` passes, because the plan's layout check reads fixed-address
  accesses only and these methods read the member through `this`.
- Classes on the changed-layout list need their release layout before their globals get a type.

## The decisions of 2026-11-28 (tool, plan and dry runs)

The user decided all four open points ("Do all four of the changes up there."); rules in `RULES.md`
("Stage 3: types for globals, the decisions of 2026-11-28"). Tool, tests, plan and dry runs by
`socom-release-globaltypes-t2`; a review follows before anything is applied. Plan `plan-all`,
sha256 `6410d378fab89b90e17c31c51f0c9d0e824a311c1fe8481da29ecc8033b5f82f` (the fresh plan before
the change is kept as `plan-all.338267fb.json`). 885 types planned: 646 without a clear, 239 over one.

- `zdb::DiIntersect` is `changed-accepted` in `changed-layouts.tsv` (new column `note`, quoted on the
  plate); its 56 holders are planned (52 code, 4 dwarf). `zdb::CDI` stays `changed`.
- Vtable-only rows: eight classes met (`C2D`, `C2DBitmap`, `C2DBitmapPoly`, `C2DLine`, `C2DPoly`,
  `COverlayLine`, `CScoreBmp`, `CScorePopup`, all 22 slots against 21); for each, every paired member
  function touching `this` accesses the same offsets in both executables (C2D 10, C2DBitmap 15,
  C2DBitmapPoly 11, C2DLine 9, C2DPoly 10, the three unnamed classes their destructor) and the
  `operator new` sizes agree, so none withholds. Of the 26 globals they withheld, 9 are planned; 15 stop
  at the layout check (a 4-byte store at +12 over `C2D`'s 1-byte bitfields, in both executables: a
  modelling gap of the prototype type) and 2 hold `C2DString`, an object row (proven).
- Group `source` (`tools/release/srcdecl.py`): 1,114 entries; 723 planned (scalars 589, pointers 67,
  arrays 53, class instances 14; 142 of them over a clear); withheld: 113 compiler `init$N` guards
  (no declaration), 84 skeleton placeholders (an integer array of exactly the symbol's size), 95
  declarations not usable (no declaration found, ambiguous, a template, a placeholder or missing
  table type, `_word128`), 62 layout disagreements, 23 map flags, 9 pointer targets analysis could
  define, 2 without a release access, 2 sizes, 1 rule B.
- The clear: 239 objects planned (dwarf 80, globals 17, source 142), 387 items (`undefined4` 245,
  `undefined2` 62, `undefined *` 34, `undefined1` 31, `pointer` 12, `undefined8` 3), 46 references
  from the ranges, every one made again by the new type, none to re-add; 1,758 references point into
  the ranges and stay. Of the 98 objects of the list, 95 are planned (78 dwarf, 17 globals) and 3
  withheld (two layout disagreements, one offset-changed pair); 144 planned clears are new (142
  source, 2 dwarf). 7 clears withheld (a pointer value at undefined bytes).
- The types laid already against the source: 282 compared, 264 agree, 18 differ only as `bool` and
  `uchar`, 46 source declarations are skeleton placeholders (the `CSTable` objects), no contradiction.

## The decisions of 2026-11-28, applied

The user approved all four decisions, and after the review the clears beyond the first list
(`docs/release/clear-approved.tsv`: the 98 objects plus the group lines `source` and `dwarf`).
Review by `socom-release-globaltypes-review-r8`: clear safe, source group safe apart from one entry,
accepted layout and vtable cases safe. Fixed after it: clears run only where approved; an `int` the
floating-point unit uses as a float is withheld; a `name$N` symbol must be a static local; a
declaration whose comment calls its type unproven is withheld; analysis must be idle before every
clear write.

During the review the reviewer sent one write by mistake (0x48d098, `pointer` to `char *`, never
saved). The user undid it in the Ghidra window; the whole program then matched the reviewer's
baseline, and only then was the plan made again (68e3a4d0: the reviewed plan minus the five
entries the fixes withhold).

881 types, applied by the coordinator, each run checked against a baseline, saved and confirmed:

| Group | Without a clear | Over a clear |
|---|---|---|
| debug data (`data-type-dwarf`) | 13 | 80 |
| release registrations (`data-type-code`) | 52 | - |
| reconstructed source (`data-type-source`) | 577 | 142 |
| the globals step's own decisions (`data-type`) | - | 17 |

| Run | Types | Outcome |
|---|---|---|
| pilot, 14 steps | 16 | `dilr0` with the accepted difference on its plate; a vtable-only class; `COverlayLine[60]`; four source entries; seven clears, among them a pointer item whose reference came back, a clear right before a labelled neighbour and a 2,332-byte table; every check clean |
| debug data and registrations | 62 | no stop; check clean |
| source, three batches (50, 150, 372) | 572 | no stop; check clean |
| clears: debug data (20, 54), globals step (16), source (20, 122) | 232 | no stop; check clean |
| `dilr` (0x44b0b0), `DiIntersect *[50]` | 1 | plannable once its 50 targets were typed; its 50 references made as predicted; check clean |

No run stopped and analysis answered no write. The reviewer's check found stored state equal to
the baseline after every run apart from the planned items: no LOOK in any of the 20 runs.

The clears: 239 objects, 387 analysis-made items removed (`undefined4` 245, `undefined2` 62,
`undefined *` 34, `undefined1` 31, `pointer` 12, `undefined8` 3), each with a `data-clear` row.
The 46 references the cleared pointer items held were all made again by the new types. Read back
on the pilot: the neighbours of a cleared item unchanged, the references to it unchanged (8 of 8),
`DAT_00446ee6` now `gopt.enableAi`. A replan of `tools/release/globals.py` plans nothing.

One reporting gap fixed by the coordinator afterwards: an object of the globals step's clear list
that already holds its decided type was listed as "clear not allowed" in a fresh plan; it counts
as typed now (no write is affected).

With all steps, 1,325 of the 3,696 named globals hold a type laid by this lane (267 from the
prototype program's data items, 220 from the debug data, 119 from release registrations, 719 from
the reconstructed source). A fresh plan has nothing left to apply.

### Still untyped after this round: 2,352

| Reason | Count |
|---|---|
| no debug record, no code evidence and no source annotation | 1,510 |
| the debug type does not resolve to a table type | 229 |
| the class the code names is a placeholder, missing or empty in the release's type table | 121 |
| the source declaration is a skeleton placeholder or unusable | 98 |
| the layout check (an access that does not fit the type) | 86 |
| the pairing is flagged | 84 |
| smaller cases | 24 |

### A defect found in the reconstructed source

`g$4392` (0x48db84): `src/gamez/zSeal/seal_ai.cpp:5402` declares `static int g = 0x42c40000;`, but
the release loads the word with `lwc1` and divides by it without a conversion: it is the float
98.0. Not typed; the source is not touched by this lane.
## Open

- `C2D`'s bitfields at +12 (a word store over 1-byte bitfields, the same in both executables: a gap
  in the prototype type) hold 15 globals back; `zdb::CDI`; `C2DString` (2). For stage 4.
- The 121 globals whose class is only a placeholder in the release's type table get a type once the
  class is grown in place.
- The source defect above.

## The objects that hold `C2D`, and `g$4392` (2026-11-28)

The four bytes at +12 of `C2D` are its vtable pointer; the prototype's type shows them as four
unnamed one-byte members, so a word store or load there failed the layout check for 15 objects.
Both executables store the derived class's own vtable there and load it before a virtual call. The
layout check now accepts an access wider than one member when it covers whole members exactly and
the paired function in the other executable makes the same access; built with and without the
rule, the plan differs in exactly these 15 (reviewed by `socom-release-classes-review-r9`).

Applied, checked against a baseline, saved and confirmed: `COverlayLine` x3, `CScoreBmp` x10,
`popup$2637` as `CScorePopup`, `ActionTxtrPool` as `CActionTxtr[18]`, and `g$4392` as `float` from
the source group after the source was corrected (commit 89e11510). 1,341 named globals hold a type
laid by this lane. Fresh plans of the three data tools have nothing left.

For stage 4: give `C2D` a real vtable pointer member at +12.

## Vtable rows read slot by slot (2026-11-28)

A checker found `zdb::CDI`'s row wrong ("6 slots in the prototype, 3 in the release": both tables
hold the same 6 slots, two of them pure virtuals). Cause, in `derive_layouts`: the two sides were
read differently by `vtables.find_tables`. The prototype's count was its `__vt__` symbol's size,
which also covers the group's secondary tables (`C2DClock` 35 = 29 slots + its secondary table);
the release's run stopped at two zero words in a row (`CDI`, `CDlgObjSpec` 7 -> 1,
`CListItemTypeImpl` 13 -> 3).

The rule now (`globaltypes.vtable_pairs`, `compare_tables`): both executables are read by
`rttinames.find_tables`; the prototype's table runs to the next table of its group or its symbol's
end, zero words included; the release's run is followed by its zero words up to the next object
(a table, an RTTI record, an address code takes, a data-map start), and those count as pure
virtuals only where the prototype has one at the paired place (the tables of both start
16-aligned, so a zero there may be padding). The two lists are aligned through the function map;
a row is written only where a slot was inserted or removed, with the slots named in its evidence.
A function replaced in its slot (`CRemoteCtrl`, `CSealCtrlAi`, `CLoadMenu`) moves nothing and makes
no row.

Counts: 111 tables with a different count before (38 with fewer slots in the release, 73 with
more), now 104 (103 classes and `CZSealBody`'s secondary table, this -272: 5 -> 7). Of the 38:
8 artefacts (the four `std::basic_istream` / `basic_ostream` instances, `CZAnimArg`,
`UIVarMixin`, `CDlgObjSpec`, `zdb::CDI`); 18 real but with more slots, not fewer (the counts were
wrong: `CZSealBody` 18 -> 21, the text widgets 29 -> 30, `C3StateButton` 24 -> 25,
`CListItemTypeImpl` 13 -> 14 and eight more, 21 -> 22 or 24 -> 25); 12 really fewer:
`zdb::CNodeEx`, `CNodeAction`, `CParticleEx`, `CSealEx`, `CZAnimEx` 7 -> 3 (`OnMove`, `OnDelete`,
`OnCopy`, `OnDoubleClick`, `OnSelect` removed from the release, a new slot +0x10; `CParticleEx`'s
table is followed by one zero word and the next table, so at most 4), `zdb::CLight`, `CLightMap`,
`CRenderMap` 15 -> 14 (`_Write` removed; the next table follows), `zdb::CMesh` 8 -> 7,
`zdb::CVisual`, `C2DVisual`, `zdb::CSubMesh` 7 -> 6 (`Write` removed, the later slots shifted).
All 73 with more slots are real, with the same counts as before; every inserted slot is a function
the map has as new, or `BodySetState` of `CBody` and `CZSealBody` (virtual only in the release);
18 inserted functions were read in the release program (setters, `return 1`, empty bodies, a
this-adjusting thunk, `CSndGroup`'s new slot calling slot +0x2c of each `CSnd`, which is `CSnd`'s
new slot).

`changed-layouts.tsv`: 163 -> 156 rows, vtable rows 79 -> 72 (and `CListItem`, noted); the seven
artefact rows that were vtable-only are removed; `zdb::CDI` keeps its object evidence (bit 2 of
the unit at +27). Hand-set rows unchanged. One more fix: "the release reaches +N past the class"
named a random access (a set's order); it names the first now (`CPad`, `CZFTSWeapon` and others
re-derived).
