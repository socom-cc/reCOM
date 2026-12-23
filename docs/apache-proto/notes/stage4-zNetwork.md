# Stage 4: gamez/zNetwork (SOCOM 2 prototype)

Files: `src/gamez/zNetwork/`: `zNetDme.cpp`, `zNetVoice.cpp`, `zNetCnf.cpp`, `zNetMedius.cpp`, `znet.h`. Map rows: 44 deviating, 101 new,
81 removed, 6 exact functions. Written 2026-12-23.

Second agent: pending.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then compared by an emulated R5900 (see Checks).
Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The voice chat is another class.** `CZNetVoice` (0x10dc bytes) no longer uses libptt and has no server, thread or addresses of its own. It uses the voice
channels of the DME library, a USB headset (`lgAud*`) and a speech coder (`sase*`: 160 samples to 8 bytes). `theVoice` is a pointer, made by `zNetEnableVoice`
(0x393170). `Tick` (0x393990) has the talk button's four states: free, asked for, talking, let go, with a beep at begin and end. The game session's master
hands out the twelve radio channels (`RadioHandler` 0x393690, messages of 3 and 24 bytes) and takes one back after a time. New: muting, voice
fonts, the whispering and the robot voice.

**The network starts on a thread.** `NetThreadEntry` (0x3916f0) reads `network.rdr` (`zNetReadConfig` 0x392f10), loads the IOP modules
(`zNetLoadIRX` 0x392b60) and, when that fails, puts the lobby into its error state. DME has a heap of its own. `zNetInitEx` only looks a name up now;
`zNetShutdown` (0x392450) closes the library.

**LAN games.** `zNetHost` (0x391eb0) opens a game between the machines, two UDP messages look for one and answer (0x391890, 0x391820, 0x391780, 0x391750),
and the password's CRC32 is compared through the connection's flags.

**The join** has one callback for players who come and go (0x391e10) and gives the player's name. `zNetConnect` marks spectators and clan games in the flags.
100 network objects, was 14.

**A text of the server** arrives in pieces and goes to the game's state (`OnChatMessage`) when it is complete.

**The lobby.** `Open` (0x430310) takes the server's name and port and asks for the connection itself; `Init`, `RegisterStateHandlers` and `RegisterUIVariables` are
functions of their own. The list variables are members. `Tick` and `SyncGameClock` write the clock's variable only when its value changes.

**The interface** (`zNetCnf.cpp`) is polled and closed by `PollStatus` and `CloseInterface`.

## Guesses

Names: `g_pNetHeap`, `g_pNetThreadStack`, `g_NetThreadId`, `m_password_flags`, `m_link_up`, `m_server_message`, the members of `LanGameInfo` and `LanQuery`, of
`VoiceCodec` and of the DME, `lgAud` and `sase` records, all `sase*` names, the new `m_uiv_*` members, `LobbyServerHost`, `AccessKey`, `ThreadId`,
`JoinedGamePlayerCount`, `ClanLadderVec`, `ClanLadderLeadersVec`, `LobbyConnectionType`, `LobbyConnectCallback`, `g_bForceSpectator`, and the voice's statics
(`g_iFramesCoded`, `g_iRecordFill`, `g_iPlayFill`, `g_iNoHeadsetTicks`, `g_HeadsetDevice`, `g_RecordBuffer`, `g_PlayBuffer`, `g_RadioBeep`).

- `zNetClose` is 0x4300b0, as the map pairs them (settled 2026-12-14 by two of three callers). The object is `theLobby` (0x5e8c40) at all four callers (0x1f0c3c, 0x1f9534,
  0x442c34, 0x442d00), and the function tests the lobby's +0x7d and calls two of the lobby's functions on it: it is rather `CZOnlineLobby::Close`, and `zNetClose` is
  gone. The map and the Ghidra name are unchanged; the behaviour is the same either way.
- `g_PlayBuffer` has 0x500 bytes; one frame of 0x140 is used.

## Quirks of the target kept in the source

- The closing beep is read backwards from one byte behind the table and leaves out the first. Our table has that byte (0x18) as its last element.
- `Tick` reads the "may talk" answer, and `JoinChannel` (0x394ab0) its channel, whether the call worked or not.
- `VoiceCodecCreate` does not test its buffers; a missing one is written to.
- `zNetReadConfig` does not test the texts it finds; `zNetLoadIRX` gives a module an argument length that does not come from the argument. More in the comments.
- `cbConnect` begins a session after a failed connection too.
- Not kept: `Open` clears another buffer than the address's (0x4304a0), so after a failed lookup the target connects to what the stack holds. Ours is empty.
- Port only (`SOCOM_PORT`): `network.rdr` may be missing; the heap is made once; `zNetConnect` and `zNetHost` work without a voice; `LanSetGameValves` without a game.

## Where the source stands apart from the map

- `Init`, `UnInit`, `Channel`, `Tick` and the constructor of `CZNetVoice` are "removed" rows (SOCOM 1's functions), and new functions have the same approved names.
  `srcmarks.py` accepts that since 2026-12-23 because one of the two marks names the other function's address (listed as notes).
- Functions with zLobby's owner stand at the end of `zNetMedius.cpp` for now (`LobbyConnect`, `LobbyUpdate`, `LobbyDisconnect`, `LobbyInitialize`, `RegisterStateHandlers`, `PushState`,
  `IsJoiningAsSpectator`, `IsClanGame`, `ResetTeamGame`, `GetAccountName`, `LanSetGameValves`), with the statics they need.
- The menus open the lobby with the chosen server's host and port (`UILobbyConnect` 0x1f2360) and close it with `zNetClose`, as SOCOM 2's do.

## Touched outside the module

No marks unless said; behaviour as before.

- `gamez/zLobby/lobby_lan.cpp`, `zlobby.h`: new, the same text as in the commit of the zAnim menus.
- `gamez/zFTS/fts_state.h`: `OnChatMessage` (0x180ec0, marked), an empty virtual function.
- `gamez/zFTS/fts_network_dme.cpp`: `DMEinit` calls `zNetLoadIRX` and `zNetInitialize`; the voice starts with the game (as 0x230400), ends with it (0x2303b0) and registers
  its messages (0x2305f0).
- `gamez/zFTS/fts_net_persona.cpp`: no voice addresses; the two address fields of a persona are always 0.
- `gamez/zFTS/fts_network.cpp`, `fts_remote.cpp`, `zfts.h`: the voice's end; two unused calls and the voice server's change of master are gone; comments.
- `gamez/zSeal/seal_unit.cpp`: the radio channel: 5 (off) is `CHANNEL_OFF`, the terrorists' bit is 4 (was 8), as 0x239a70.
- `Apps/FTS`: `game/orders.cpp`, `hud/hud_actionbitmap.cpp`, `options.cpp`, `state/st_mpexit.cpp`: the new voice class, tested for NULL; no ladder rating is sent at the end
  of a game; `state/st_load.cpp`: an empty character type counts as "0", which the constructor no longer writes.
- `port/compat/`: new stubs `lgaud.h`, `sase.h`, `sase_offline.c`, more in `dme.h`, `medius.h`, `dme_offline.cpp`, `medius_offline.cpp`, `lgaud_offline.c`. They fail as the others do.

Offline the game never makes a voice (`zNetEnableVoice` needs a started library), so every use of `theVoice` outside tests for NULL. `Open()` still ends in the lobby's
connection error.

## Checks

- An emulated R5900 (`build/apache-proto/stage4-zNetwork/emu/`): SOCOM 2's instructions against our compiled source, random calls and random answers of the
  libraries. Compared after each call: the answer, every call outside with its arguments and the blocks it is given, all members, the statics, the memory in use.
  DME and voice (`t1.py`, every function of the two units with a row but destructors): 43255 steps, 0 differ. The lobby (`t2.py`: `Init`, `Open`, `Tick`, the clock, the
  handlers' registration, the connection, `LanSetGameValves`): 20719 steps, 0 differ. `zNetEnableVoice` (`t3.py`): 480 steps, 0 differ.
- Found while it was written and run: the byte behind the beep's table, `calloc` (was `malloc`) for the coder, the first value of `myConnectionIndex` (-1).
- Controls: 140 single instructions altered, 105 noticed. The 35 others: three lie in the voice's constructor, which runs before the alteration; 23 change nothing
  (saved registers, low address bits, unused bits, values equal anyway); nine have an effect these runs do not show (second agent, below).
- Not reached: `Init`'s copy of an empty clan name, the volume's branch for a whole number, the branch of 0x395120 that nothing takes (all dead there), `SaseFree`.
- Stand-ins on both sides, so not tested: the DME, Medius, `lgAud`, `sase` and SIF library, `zSysLoadIRX`, the reader (`zrdr_*`), `CFirstFitHeap`, `CUIVarManager`, `CUIVariable`,
  `CRdrEditor`, `CValve`'s calls, `CSnd`'s three, `CNetCnf`'s three, the KM library, `CSMHash::CRC32`, `ComeFromLan`, `zRemoteDelayedAction`, `RecoverFromNetError`, `SetConnectionInfo`,
  `IsTeamGame`, `GetRoomList`, the sixteen state handlers, and the thread calls. `EncodeGameStats` is left out of the comparison.
- Read only, not run: `zNetCnf.cpp`, the lobby's lists and callbacks, `ReleaseUIResources` with filled lists, the destructors, all edits outside the module.
- Compile sweeps: every unit of `gamez/` and `Apps/`, 256 of 256, fail 0; the four `port/compat` files compile. Test hooks, with and without the trace: 40 of 41 compile;
  `spawn/hook_spawn.cpp` does not, as before this change.
- `srcmarks.py --all`: 0 findings in both lanes. The release marks 0x343950, 0x349b00 and 0x343650 stay above the line that says SOCOM 2 dropped their functions.
- `literals.py`: 0 off. `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: exit 0.

Data: `network.rdr` is only in SOCOM 2's data; without it the network does not start, as with SOCOM 1's. Nothing else is read.

## Open points

- zLobby: the state handlers and callbacks are SOCOM 1's still. `EndSessionStateHandler` closes on leaving, the target's (0x43e1d0) does nothing there.
  `cbBuddyGetPermission` (0x44ff10) is no longer empty. `EncodeGameStats` (0x446bf0) into the LAN record is missing, and `LanCreateGame` (0x452040), which fills the rest of it.
  `SetClanGame` (0x439770) stores the clan's id as it is; ours stores it negative for the terrorists, so `IsClanGame` is false for them.
- zAnim, zFTS, zSeal and Apps/FTS: these use the voice in the target and are not all written: 0x4edd60, 0x4eddc0, 0x4ee120, 0x1f9160, 0x4f6810, 0x4c5860, 0x4b99f0, 0x28cfb0,
  0x4f3600, 0x4f3d70, 0x4f43e0, 0x4d1b20, 0x4e6890, 0x1f4ae0, 0x1f7e20, 0x1f7c30, 0x2339d0, 0x233f20, 0x23e550, 0x23e540, 0x234890, 0x22fda0, 0x44bc50, 0x1f2850, 0x230530.
- `OnChatMessage` of the core state (0x4b2110) and the menu state (0x4b8940).
- The radio icon for channel 10, the spectators' (0x4f7060).
- The character's type for the net is read from the game object there (0x5845a8, +0x124); ours stays in `theNetwork`.
- zLobby, before going online: `RecoverFromNetError` (0x442a30) goes to the reboot state for an error of 32 and more without asking `m_net_error_handler`, and its texts
  are the numbers 0x42b and 0x42c; `GetRoomList` (0x433b00) always asks (page 1, 999 entries); `cbRoomList` (0x433b60) does not show the list; `cbGameList` decodes the
  statistics and the mission (0x446d30, 0x4320a0); `LobbyReadyToConnectStateHandler` (0x43ece0) is much changed; `EndSessionStateHandler` (0x43e1d0) without a session
  only pushes state 0.

## Second agent (2026-12-23)

No fault in the module. Fresh seeds: DME and voice 3273 steps, the lobby 8324, 0 differ. Single player neither starts nor waits for the network or the voice (read).
The nine altered instructions with an effect the runs did not show: 0x3927f0 (other seeds do notice it), 0x394638, 0x392cbc, 0x4519a4, 0x4519d4, 0x42fbe4, 0x42fc3c,
0x430354, 0x430878; ours agrees there by reading, except `ComeFromLan`'s argument (0x42fc3c), which ours does not have. Wrong comments corrected (the address of
`zNetEnableVoice`, `m_combo`'s parts, `ezNetCtl`'s `event`, the off channel in `seal_unit.cpp`, the stand-ins' heads).
Corrected with it: the menus' `Open` and `Close` above; the stand-ins `Open()` and `Close()` are gone.
