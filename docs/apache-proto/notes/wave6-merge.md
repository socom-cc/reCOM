# Sixth wave: what the merge decided

Eight notes went into `settled-pairs.tsv` on 2026-12-14: `zUI-a`, `zUI-b`, `zAnim-a`, `zAnim-b`,
`hud-a`, `hud-b`, `fts-state`, `fts-game-root`. Where two checkers disagreed, or a checker
contradicted an earlier settled row, the coordinator chose as below. The "Still unsure" and "Rows
left" sections of those notes are closed by this list unless it says otherwise.

| SOCOM 2 | SOCOM 1 | Decision | Replaces |
|---|---|---|---|
| 0x4c0910 | 0x3dcff0 | `hudInit` (hud-b: nine strings, call place in `CMission::Init`) | zSound-zBody wave's `new` |
| 0x4d10f0 | 0x3eace0 | `hudAddPolyType` (hud-b) | the same wave's `new` |
| 0x40da00 | 0x3c26e0 | `CSoftKeyboard::ShowSkb` (zUI-b) | the C library check's `new` |
| 0x5506e0 | 0x481640 | `__sinit_st_core.cpp` (fts-state) | hud-a's `new` (same file named) |
| 0x4ddaa0 | 0x3f63a0 | `CZActionBitmap::HudTick` (hud-a and hud-b agree) | nothing |
| 0x4d3be0 | 0x3ed540 | `BitmapReticule::TimerProgressTick` (hud-b) | hud-a's `new` |
| 0x35ccd0 | 0x3ba0c0 | `insert<CSaferStr>` (zUI-a) | zUI-b's `new` |
| 0x35d300 | 0x3a11a0 | `~__vector_deleter<CSaferStr>` (zUI-a) | zUI-b's `new` |
| 0x5507a0 | 0x485ee0 | `__sinit_thezoom.cpp` (fts-game-root) | hud-a's `new` |
| 0x550690 | 0x4815c0 | `__sinit_options.cpp` (fts-game-root) | hud-a's `new` |
| 0x5505d0 | 0x481510 | `__sinit_database.cpp` (fts-game-root) | hud-b's `new` |
| 0x4d26f0 | 0x3ebf50 | `MapCompass::Draw`, now empty but still called (fts-game-root) | hud-a's `removed` for 0x3ebf50 |

In every case the later verdict has a call place, a string set or a data block behind it and the
earlier one was a `new` given for want of a partner.

Left as it was, still open:

- 0x551d80: hud-a pairs it with `__sinit_hud_ingame_weaponsel.cpp` (0x4880c0), hud-b would pair it
  with `__sinit_hud_missioncams.cpp` (0x488140). Both rest on table order only; hud-a's row stands
  and 0x488140 has no partner yet.
- 0x35b1f0: zUI-a reads it as an outer `~vector<CSaferStr>` layer, zUI-b as font code.
- `CInit<int,0>` copies 0x359a70 and 0x412d60 (zUI-b): settled as new; they may be copies of a
  header function.
