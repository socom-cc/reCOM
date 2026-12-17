# Stage 2: merge of the tenth wave (2026-12-17)

The tenth wave checked the game code that had no owner file and the rows that earlier checkers of
finished modules had left. The network library area (SOCOM 2 0x450000-0x4b0000: Medius internals
and the libraries beside them) is deferred by the user's decision and is not part of it.

| Checker | List | Note | Settled rows |
|---|---|---|---|
| apache-proto-check-g33 | unowned code below 0x3e0000 | `unowned-a.md` | 243 |
| apache-proto-check-g34 | unowned code 0x3e0000-0x44ffff, 0x4b0000-0x4dffff, static initialisers | `unowned-b.md` | 202 |
| apache-proto-check-g35 | unowned code 0x4e0000-0x4fffff (the command menu's area) | `unowned-c.md` | 189 |
| apache-proto-check-g36 | leftovers of checked modules | `leftovers.md` | 251 |

The lists were not made by `compare.py --lists` (it lists by module): they are the map's uncertain
rows without a settled row, taken by address.

`leftovers.md` adds a flag, `not-code`: 34 rows are data that the tool cut as functions (strings,
word tables). They stay in the map as rows and are settled `new` with that flag, so that the later
start reconciliation can drop them.

## Earlier rows replaced

Each replacement was held back by its checker under "Conflicts" and is taken here because its
evidence is a call place, a field or a body, where the earlier row had reasoned from a missing
caller or from neighbours.

| SOCOM 2 | SOCOM 1 | Replaces | Evidence |
|---|---|---|---|
| 0x54bbb0 | 0x482f50 | `0x54bbb0 new` (g5) | `__sinit_zrndr_init.cpp`: the same slot between zrdr_parse's and zrndr_pipe's initialisers and the same .bss place (`leftovers.md`; `unowned-b.md` says the same) |
| 0x2800a0 | 0x249ac0 | `removed 0x249ac0` (g3) | `vector_imp<CTexPalette*>::clear`: the same 8 bytes between its swap and constructor |
| 0x280110 | 0x249b50 | `removed 0x249b50` (g3) | `vector_imp<CTexHandle*>::clear`: the same |
| 0x33c230 | 0x300300 | `removed 0x300300` (g21) | `CAiTarget::GetTimeSinceLastSighting`: reads the field SOCOM 1 read (+0x40, now +0x54); 6 of 13 callers are partners. `GetTimeAcquired` 0x3002e0 is the one removed |
| 0x2a0f50 | 0x17d930 | `0x2a0f50 new` (g22) | `Rfloat::operator float`: the same body, emitted out of line |
| 0x4f9210 | 0x3fecf0 | `removed 0x3fecf0` (g17) | `CInGameWeaponSel::CanSelectWeapon`, moved into the weapon-slot unit: 39 of 41 `Enable_*` valve names in the same order (`unowned-c.md`) |

`unowned-a.md` also pairs SOCOM 1 0x23a2e0 `CPnt4D::CPnt4D()` with 0x22f980 (the same
`__construct_array` call in the vis_main initialisers); the zGrid-zParticle note had called it
removed, but no settled row said so, so nothing was replaced.

## Left open

- 0x4f8da0: its exact pair with `SetFadeTimeMaxMin` looks like equal bytes of a different function
  (`unowned-c.md`, Hints). Not rechecked.
- 0x445de0: paired with the wrong Medius stub according to `unowned-b.md`. Belongs to the deferred
  Medius rows.
- The basis text of the settled row 0x5528e0 gives too wide a range: the initialiser belongs to
  0x4eef50-0x4effa0 (`unowned-c.md`).
- 0x240860 is a deque `push_back` shared by util_statemachine and the lobby code, not part of
  `fts_msgEditor.cpp` as `zGame-small-b.md` says (`unowned-a.md`).
- 0x215d70 / SOCOM 1 0x1ec5c0: still unsure (`leftovers.md`).
- Owners that `unowned-b.md` gave on the strength of a data block only are kept as written; the note
  lists them, and the second placement round reviews them with the open questions (33 in
  `unowned-a.md`, 14 in `unowned-b.md`, 16 in `unowned-c.md`, 5 in `leftovers.md`).
- Placement question B7 of the first sheet cites 0x41cd40 as naming `zui_skb_srv.cpp`; that was a
  false string match. 0x41a340-0x41d280 is a text-entry unit of its own (initialiser 0x54fea0).
