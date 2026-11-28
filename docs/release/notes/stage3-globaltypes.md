# Stage 3: types for named globals (running note)

Types for the named globals of `SCUS_971.34` that the globals step left untyped
(`stage3-globals.md`, `stage3-references.md` "Open"), from the prototype's debug data and from
release code that names a class: `tools/release/globaltypes.py`, rules in `RULES.md` ("Stage 3:
types for globals from the debug data"). Tool, plan and dry runs by `socom-release-globaltypes-t1`
on 2026-11-28; nothing is written to Ghidra yet. The user ordered the step ("type the globals from
the debug data"). Review and apply follow.

## What the sources hold

- 3,696 named globals; 796 already hold a data item at their address (the 250 types of the globals
  step, strings, other items), so 2,901 are untyped.
- The prototype ELF has 1,570 DWARF variable records with a fixed address (689 globals, 671 file
  statics, 210 function statics) at 962 addresses. Only 356 of the 2,901 untyped globals have one:
  the debug data does not describe most globals. `boneArchive` has none, and no type
  `CScriptArchive` exists in the debug data at all (hence the skeleton's `int[45]`).
- Release code names a class for 303 of them (a registered destructor, a stored vtable, a
  constructor call); 253 of those have no variable record.
- 601 more are defined by a `src/` annotation and have neither: `source only`. 1,075 have nothing.

## The plan (`plan-all`, sha256 `863efc437469fde587e679aa7e8bce18b2e3c053f0295bd2c4d24a69d7321e57`)

| Group | Kind | Block | Planned |
|---|---|---|---|
| dwarf | scalar (`int`, `float`, `schar` guard flags, `bool`, `uchar`) | uninitialised | 36 |
| dwarf | scalar | initialised | 2 |
| dwarf | array (`int[60]`, `uchar[256]`, `uint *[3]`, `int[10000]` ...) | initialised | 16 |
| dwarf | array | uninitialised | 4 |
| dwarf | pointer (`CAppCamera *`, `CNode *` ...) | uninitialised | 4 |
| dwarf | composite (`DiIntersect`, `CZAnimMain`, `CZOnlineLobby`, `std::locale` ...) | uninitialised | 12 |
| code | composite (`CSTable` 40, `DiIntersect` 50, `CSaferStr` 9, `CEntityList` 4 ...) | uninitialised | 108 |

182 types and 182 plate lines. 15 writes add an array or pointer type to the release table (no
composite). No planned type makes a reference: the initialised ones hold no pointer, or zeros. 611
references added on 2026-11-28 point into planned objects (432 into `ZAnim`); they stay and read as
members.

Withheld, by group:

| Reason | dwarf | code | neither |
|---|---|---|---|
| a data map flag (single-aligned 703, offset-changed 22, contradicted 19, size-changed 17, offset-outside 8, order-only 1) | 104 | 28 | 616 |
| the debug type does not resolve (84 anonymous: RTTI records and empty vtable structures; a function pointer, `uint128`, `void`, zero-length and `int[17][3]` arrays) | 91 | | |
| analysis data in the range: the clear list | 56 | | |
| holds a class whose layout the release changed | 22 | 1 | |
| the layout check (iostream file buffers whose types lack the vptr; `theVoice.m_channel` read as 2 bytes of an int) | 7 | | |
| the class code names is a placeholder (49), not in the table (31), empty (31) | | 111 | |
| only constructor calls name a class | | 5 | |
| name resolution (`LINE_DATA`: two types, case ignored) | 1 | | |
| a map withhold | 1 | | |
| source only / no source | | | 601 / 1,075 |

`boneArchive` (0x4b4320) gets no type: its pair is offset-changed (the first guard); it has no
variable record; release code registers it with `CScriptArchive`'s destructor, and
`CScriptArchive` is a placeholder in the release table and on the changed-layout list (its
destructor reaches +192 where the prototype's reaches +176). The other large instances stop at the
same guard, and their classes are on the list too: `theGame` (`COurGame`, the destructor reaches
+552 past the 528-byte prototype class), `archive` (`zar::CZAR`), `theMission` (`CMission`),
`g_MenuStack` (`CMenuStack`), `thePipe` (`CPipe`), `zVid` (`_zvid_public`).

## The clear list

56 objects in initialised data where analysis defined 121 untyped scalar items. A clear would drop no
reference (none of them is a pointer item); references to them, labels and plates stay. 33 of them
are among the 67 objects of the globals step's list (`stage3-globals.md`); together 90 objects. Not
built; the user's decision.

## Classes whose layout the release changed

`docs/release/changed-layouts.tsv`, 154 rows: 42 objects proven (a constructor or destructor
reaching past the prototype class, an `operator new` size other than the class's at a paired site, a
secondary vtable at another this-offset: `CPad` 404 -> 500 bytes, `C2DString` 136 -> 140,
`CSealCtrlAi`, `COurGame`, `zar::CZAR`, `zdb::CCamera`, `zdb::CWorld`, `CZSealState` from the
notes...), 25 objects likely (constructors or destructors whose accesses through `this` moved, the
data map's offset-changed pairs: `CScriptArchive`, `CMission`, `CHUD`, `CMenuStack`, `zdb::CNode`
+154 1 -> 2 bytes ...), 86 vtables (one slot more or fewer: the C2D widget family, the `CAiS*`
states, `CEntity`, the `zdb` render classes; `CListItem` from the coordinator's list), and
`CPnt3D` marked `unchanged` (its only evidence is the `zero__6CPnt3D` artefact of
`data-pairing.md`). Vtable rows withhold by default: 22 of the 23 globals withheld for a changed
class (HUD bitmaps and lines of `C2D`, `CScoreBmp`, `COverlayLine`, `CScorePopup`; the 23rd holds
`zar::CKeyRing`). A vtable change alone moves no member, so the user may mark those rows `unchanged`.

## The types laid already

The layout check over the 250 types of the globals step finds 10, all present in both executables,
so modelling gaps of the prototype's types rather than release changes: the eight iostream objects
(`cin`, `cout`, ... whose `basic_istream`/`basic_ostream` types have no component for the vptr at +0
or +4), `theUIVarManager` (the vptr of `CSaveModule` at +0), `m_BombStatus__11CZBombState` (a 1-byte
read of `HolderObjectIndex`, an `int`). For stage 4.

## Pilot (proposed)

From `plan-gamez-zCamera.json` (sha256 `fc4e193c45772faf228c428c66cd268c9684b5ed913f027c5b0bd552496701e6`,
6 entries), then single entries from `plan-all.json`, `--check-every 1`:

1. `0x48d4a8` `DeltaAim`: a scalar in `.bss` (`float`).
2. `0x48d488` `appCamera`: a pointer in `.bss` (`CAppCamera *`).
3. `0x4b44a0` `dilr0`: a class instance in `.bss` (`DiIntersect`, bitfields), 6 added references
   point into it: read `dilr0.m_Tip` and the like in the decompiler.
4. the rest of `gamez/zCamera`.
5. `0x455cf0` `tau$13` (`int[60]`, initialised, adds `/int[60]` to the table) and `0x44c0a8`
   `RecoGcdData` (`uint *[3]` in initialised data: pointers that are zero, so no reference). No
   structure with a non-zero pointer member is planned.
6. `0x4d46c0` `m_recycle__7CEntity`: the code group (`CEntityList`, registered destructor).
7. `0x4b31a0` `ZAnim` (`CZAnimMain`, 432 added references point into it).

## Open

- The clear list (90 objects with the globals step's), the vtable rows of the changed-layout list,
  and the 601 source-only globals: the user's decisions.
- Classes on the list need their release layout in stage 4 before their globals get a type.
