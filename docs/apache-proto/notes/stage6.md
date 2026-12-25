# Stage 6: joint verification (SOCOM 2 prototype) - open

The user plays, reported defects are fixed, the user closes the pass (`docs/release/RULES.md`). Addresses are SOCOM 2's.

## Before the play: what modules still owed each other

Stage 4's notes list work that one module left to another. On 2026-12-25 every item that offline play can reach was looked up in the source
as it is, and every `interim` mark was read. All are done but these, corrected now:

- **The player's own body in first person.** `CZSealBody::SetCurZoomState` (0x289d20) still made the node transparent outside third person, as SOCOM 1
  did. In the target no zoom step touches the node: `CCoreState::Tick` switches it off while it draws the first-person camera's picture (0x4b16e8 to
  0x4b1744), which `st_core.cpp` did already. So the body vanished as soon as the zoom began, before the camera was there, and stayed away under
  any other camera until the zoom ended. The step for a running fade in `PreTick` went with it.
- **SELECT opened the map whatever the buttons said** (`hud_newhudmap.cpp`), so with "FIREMODE/TACMAP: ALTERNATE" it did so in place of the fire
  mode. The map's button is `TACMAP`'s alone (0x4caa40).
- **Team-mates by the first letter of their name** (H, B, D: SOCOM 1's Hutchins, Bailey, Dimone) are out of `seal_ai.cpp`; the names are able2,
  bravo1, bravo2.
- Stand-ins for pictures, texts and sounds that SOCOM 1's data lacks are out of `Apps/FTS/hud` and `seal_ctrl.cpp`. A boot asked the disc for each: all are there.

Still different, in a network game only (not in this pass): the late call of `LoadVehicles` (0x21fd28) and the objects of AI seals and turrets for the net.

Seen in the emulator (2026-12-25, one hook, with and without the corrections): before, the body's opacity was 0 while the camera still stood behind him, and
SELECT opened the map with the buttons swapped; now neither. Second agent (2026-12-25): every changed place equal to the target; one stale mark, corrected.
