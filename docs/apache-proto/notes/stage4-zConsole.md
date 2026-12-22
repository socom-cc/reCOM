# Stage 4: gamez/zConsole (SOCOM 2 prototype)

Files: `src/gamez/zConsole/` (`con_main.cpp`, `con_packet.cpp`, `con_ps2.cpp`, `zconsole.h`); the class `CConsole` is
declared in `src/gamez/zSystem/zsys.h`. Map rows: 23 deviating, 3 new, 14 exact, 1 removed. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new function in
the instructions and found no difference in what they do.

Method: every deviating and new function read in the instructions of `s2_proto.elf`; then the instructions run (see
Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**Code moved out of line.** `CConsole::AddHandler` (0x217dd0) is the block `OnConnect` had three times: the handler of the
type takes the callback and its argument, else a new one joins the end of the list; it returns the type.
`CConsole::FindHandler(const char *)` (0x217e90) is the walk by name that stood in `RecvPacket`. `CAckList::Clear`
(0x219100) is the body of `~CAckList`.

**`CConsole`'s constructor** (0x2185c0) takes the name as characters and builds the string member from them first; it took
a string by value and assigned it last. The destructor (0x2184a0) no longer clears the name.

**`CConsole`** has 92 bytes (was 80): the string and the lists of SOCOM 2's library have 12 bytes each, and there is a new
byte at +0x2c.

**Statics.** The unused `level` of `RecvPacket` is gone with its guard; `l` of `CheckEvent` (0x557d78) is initialised data
without a guard.

**Compiler only or offsets only:** the other 16 deviating functions.

## Guesses

`m_unknown2c`, the new byte: the constructor sets it to 0, no reader was found; `bool` by the rule for one-byte flags. The
type `const char *` of the constructor's argument and the return type of `AddHandler` (the type is in the return register;
no caller uses it).

## Quirks of the target kept in the source

- `RecvPacket`: an error packet whose send fails stays allocated (as before).
- Nothing in the game puts a packet into the list of packets that wait for an answer: only the error packet could join it,
  and its flags are 0. `FindPacket` and `Clear` therefore work on an empty list.
- `m_timeout` (10.0) is still set and never read.

## Where the source stands apart from the map

- The data map lists 0x5636d0 twice, as `m_console` and as `theVoice` (gone in SOCOM 2). The mark checker takes `theVoice`'s
  name for that address, so no mark can stand under `m_console`'s fence; the address is named in the mark of 0x5636b8, the
  record of the console's destructor registration, just below it.

## Touched outside the module

- `src/gamez/zSystem/zsys.h`: the class `CConsole` only (two declarations, the constructor's argument, the new member, the
  offsets in the comments).

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zConsole`: ok; the modules worked before and the
  release lane's marks still ok.
- The module, compiled with the port's flags, against the target's own instructions in an emulated CPU with one scripted
  library for both (untracked): 300 consoles, 10,813 calls (construct, connect, add and find handlers, events, received
  packets of every flag and type, failing sends, disconnect, destroy). Packets were put into the waiting list by hand,
  since the game never does. The callbacks, the bytes sent, the lines printed, the packet counter, the waiting list and
  the packets left allocated are the same. Four functions broken on purpose were each noticed.
- The port's compiler takes all of `src/gamez` and `src/Apps`.
- Not booted. In the port `sceDeci2ReqSend` has no host on the other side, and `m_socket` is never opened, as before.

## Open points

- What +0x2c of `CConsole` is for.
