# Stage 5: build and behaviour check (SOCOM 2 prototype)

The disc is the SOCOM 2 demo (SCUS-973.68), whose program is `support/s2_proto.elf`. It has one mission, m51.
Addresses are SOCOM 2's.

## The check

`port/tools/dev/gate.ps1 -Socom2` builds three test games of the commit and boots them side by side in PCSX2 (`SOCOM_GAME`: the disc's image):

| run | passes when |
| --- | --- |
| `default` | the main menu is reached without a pad |
| `replay` | "Replay mission" loads the mission again, the second play ends in success, the debrief leads back to the main menu |
| `roundtrip` | success, failure and abort, each followed by the menus and the mission again; memory in use after a mission does not grow |

The missions end by themselves (`port/test-hooks/outcome`). Copies of animations exist when they do, every release of memory is looked at and
the heap is walked as the mission is taken down. A stop, a TLB miss, a jump to a wild address, an assert or a fault of the heap fails the run.
It does not judge picture, sound or how the mission plays: that is the user's playthrough.

## Playthrough

2026-12-25: the user finished the mission on the port from start to finish (commit `af1095c8`): four of four primary objectives, the four
movies, the debrief, the menus again; no fault in the log.

## Found and corrected

- **Voice lines looped or never ended.** `989SND.IRX` of SOCOM 2 takes other words for two commands: `port/compat/snd989.c` (`stage4-zSound.md`).
- **The port crashed when a mission ended.** `CZAnim::Unload` deleted a node twice (`stage4-zAnim.md`).

## The same in the original: kept

- The scope's heartbeats play the wrong sounds: `sounds.rdr` lists 107 sounds for the bank M51_AM, which holds 111; `LoadCSnd` (0x345570)
  numbers them by counting, so the later ones are three off. The user heard it in the original too.
- Ambient sounds start at a speaking character: `CSndAmbient` keeps a pointer into a sound instance (0x34cfd4) that a voice line takes over.
  Heard in the original too (the river).
- The loading bar is a timer (`CHProgressBar::Tick`, 0x3f4cc0). The mission's reader sets `LOAD_PROGRESS` to 35 seconds; the port loads in
  about 15, so the bar ends at some 40 percent.
- Nothing can be saved: `CMemCard`'s functions (0x368a90 to 0x368b90) are bare returns. Only `CMemCard::Delete` (0x3689e0), for online
  patches, could reach a card.
- `989snd Error: cause 101`: a stream that is gone already is asked about.

## The port's own

- `989snd Error: cause 3 -> 314893946`: `CSnd::Close` calls the headset module (0x12c4e67a), which the port does not load. Harmless.
- Online play and the USB headset are not in the port (`port/compat/`): not checked.
