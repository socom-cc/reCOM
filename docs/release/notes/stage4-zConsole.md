# Stage 4: gamez/zConsole

No change in the release: nothing in `src/gamez/zConsole/` is edited and no mark is needed.

Second agent: `socom-release-stage4-check-k33`, 2026-12-04: all 38 function rows of con_main.cpp, con_packet.cpp and con_ps2.cpp are exact and the same size; every pair diffed with offsets kept (the 735 instructions whose operands differ each map through the function or data map to the paired object at the same offset); the 21 strings and CheckEvent's jump table by bytes; the three vtables word for word; all 33 data rows exact; the layouts the code shows (CConsole, CPacket, CPacketMsg, CHandler, CAckList) unchanged; the callers outside the module are the same set in both executables, and the module's address run (0x1edfd0..0x1ef9cc (release)) has no gap and no unowned neighbour: no change in the release.

There was no worker: with only exact rows the module went straight to the second agent.
