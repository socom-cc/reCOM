# Stage 6: joint verification (closed 2026-12-13)

The user played the port against the release disc over several sessions, in the emulator and
on a console, and closed the pass on 2026-12-13 ("the game is in a decent spot").

## What the pass found and how it ended

- Saving froze the game while writing to the memory card: the port's `sceMcInit` kept its first
  binding of the card server across the module's unload and reload. Fixed (`27308e83`).
- The player leaned right while running with the D-pad's up arrow: the controller sent UP and
  RIGHT in the same frame. The lean code agrees with the release instruction for instruction;
  no change.
- The player's body is black at the first mission's spawn: the same on the original release
  (the user compared). No change.
- The behaviour check (stage 5) passes on the release disc from the second mission's briefing
  (`be8644c9`).

## Real hardware

The port ran on a console from the internal hard disk: it boots and plays. The first image was
slow; the trace (about 75 lines a second in play, each one formatted and sent to the serial
port) was the cause, and a build with `-DSOCOM_PORT_TRACE=OFF` (`231e5c67`) runs at full speed
(the user's report).

The image was a sector copy of the user's disc with the port's executable appended and the boot
file's directory record pointed at it. An image rebuilt file by file did not work: the console
side could not open the files after the first I/O-processor reboot.

## Not covered

- A later pressing of the game (`SYSTEM.CNF` `VER = 3.00`, a different executable, four more
  files) exists. The port was reconstructed from 1.00 and was not run against the later data.
- The scripted playthrough covers one mission; the others rest on the user's play.
- No capture of the console's output was available: speed and behaviour on hardware are the
  user's observations.
