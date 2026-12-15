# Seventh wave: what the merge decided

Six notes went into `settled-pairs.tsv` on 2026-12-15: `zSeal-a` to `zSeal-f` (the whole of
gamez/zSeal, 1,667 rows). Where two checkers disagreed, or a checker contradicted an earlier settled
row, the coordinator chose as below.

| SOCOM 2 | SOCOM 1 | Decision | Replaces |
|---|---|---|---|
| 0x329e70 | 0x2eeeb0 | `CSealCtrlAi::PopToAiState`, now a forwarder to the state stack's pop-to method 0x32bae0 (zSeal-c: its place in `OnCommand`, SOCOM 1's only caller; zSeal-b doubted the `new` too) | the zAI check's `new` |
| 0x322990 | 0x2e97c0 | `CSealUnit::IsMemberOfUnit(uint, CZSealBody*, bool)` (zSeal-f: three call places) | zSeal-c's `new` |
| 0x2f0eb0 | 0x2be890 | `CZKit::GetCurItemType` (zSeal-a) | zSeal-c's `new` |
| 0x2f1620 | 0x2b3a00 | `CZKit::SetItemModel` (zSeal-a; zSeal-c's own row names the same call place) | zSeal-c's `new` |
| 0x2de130 | 0x29e720 | `~vector<CZDecalDef>` (zSeal-d; read again by the coordinator: it calls the deleter 0x2f0370 with flag 0, then deletes) | zSeal-e's pair with the deleter 0x2b3080 and its `removed` for 0x29e720 |

0x2f0370 stays `__vector_deleter<CZDecalDef>::~__vector_deleter` (0x2b3080), as zSeal-d settled it.

In the first four cases the later verdict has a call place behind it and the earlier one was a `new`
given for want of a partner. The fifth was decided by reading both bodies.

## The four HUD initialisers (a correction to the sixth wave)

Found while the placement sheet was written. 0x551c70, 0x551ce0, 0x551d30 and 0x551d80 are four
identical initialisers (one `CSTable` each) between st_mpexit's and hud_scorepopup's. The sixth wave
paired 0x551ce0 with hud_teammatenames and 0x551d80 with hud_ingame_weaponsel, left 0x551d30 to the
tool's pair with zsav_manager, and gave hud_fader none. But zsav_manager.cpp's code moved to
0x41ffa0-0x420270, far from the HUD, and no initialiser of that kind stands there. By code order
(teammatenames 0x4e6820, ingame_weaponsel 0x4e7360, fader 0x4e8460, missioncams 0x4e8cd0), as SOCOM 1's
table follows its code order:

| SOCOM 2 | SOCOM 1 | File |
|---|---|---|
| 0x551c70 | 0x488030 | hud_teammatenames.cpp |
| 0x551ce0 | 0x4880c0 | hud_ingame_weaponsel.cpp |
| 0x551d30 | 0x488100 | hud_fader.cpp |
| 0x551d80 | 0x488140 | hud_missioncams.cpp |
| removed | 0x488070 | zsav_manager.cpp's initialiser |

The evidence is order only: the four blocks are identical. This closes the open point about 0x551d80
in `wave6-merge.md`.

Left open:

- 0x303de0 / 0x2c5650: an exact twin of a 16-byte `compressed_pair_imp` constructor (zSeal-d); which
  copy is which cannot be told from the code.
- The DRAIN command class (SOCOM 1's DOOR with the bodies of End and Tick kept): its class name
  (zSeal-b).
