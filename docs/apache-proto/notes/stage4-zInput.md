# Stage 4: gamez/zInput (SOCOM 2 prototype)

Files: `src/gamez/zInput/` (`zin_main.cpp`, `zin_keyboard.cpp`, `remote_control.cpp`, `zin_cheats.cpp`, `zinput.h`).
Map rows: 36 deviating, 3 new, 2 removed, 11 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new function in
the instructions and found no difference in what the module does. Taken in after that reading: `playPss` and
`CSealCtrl::PreTick` test the buttons exactly as SOCOM 2 does (the difference is in `libpad2.c` now), the meaning and
name of `m_can_be_pushed`, and the port's choice of pad driver.

Method: every deviating and new function read in the instructions of `s2_proto.elf`, and the library code behind the
pad calls (0x4527c0 .. 0x454068); then the pad and keyboard functions run (see Checks). Addresses here are SOCOM 2's
unless tagged.

## What SOCOM 2 changed

**The pad library.** Sony's libpad (`PADMAN`) is replaced by libpad2 with libdbc and libvib (`DBCMAN`, `SIO2D`,
`DS2U_S1`). The library now does the set-up that `CPad::Tick` did in steps (analog mode, motors, pressure mode).

- `CPad` is 724 bytes (500): the port and slot are a socket (`m_SocketParam`, `m_socket`), the raw data the library's
  record (`m_ButtonState`), with a profile each for buttons and motors.
- `Tick`: a stable pad has its profiles read once, then its data every tick (every second tick before), and the motors
  are set after each read. Without data the tick ends and everything stays as it was. The sticks, buttons and
  pressures come from `scePad2GetButtonInfo`. The stick arithmetic is the release's.
- `Flush` takes an argument: the constructor's call runs three ticks first, a frame apart.
- The constructor goes on when no socket opens; `IsOpen` tests the socket's number.

**One pad.** `m_pads` has one entry and the library's buffer 256 bytes. `CreatePad` and `DeletePad` act for pad 0 only.
`OpenPadIO` opens it; `Uninit` deletes it (it stayed allocated).

**Keyboard.** The key repeat is set (20, 6). `UninitKeyreadStuff` (new) ends the library in `Uninit` and before an IOP
restart; `IOPRebootHandler` starts it again after. `IsKeyboardConnected` (new) is for the soft keyboard's tick.
`InitKeyreadStuff` has no result.

**Remote seals (`CRemoteCtrl`).** `PreTick` sets two flags of the seal each frame: it collides with players, and
a collision never moves it. A seal on a mounted object fires from that object's fire position
along its aim. `OnCommand` sends the order without its point. `GetRemoteAiState` is virtual (slot +0xa4).
`IsInVehicle` is new. `GetRemoteAiFollowMaster` and `CPad::GetSingleClick` are gone.

**Compiler only.** Four function-local statics lost their first-call guards.

## Guesses

- `CPad`: the names `m_SocketParam`, `m_socket`, `m_ButtonState`, `m_VibProfile`, `m_ButtonProfile`, and `Flush`'s
  `settle`. `m_State` and `m_Phase` keep the old names for the same roles. What the socket's option 2 asks for is not
  known (the library adds 1 to it).
- `CEntity::m_can_be_pushed` (+0xdc bit 7) from its two readers in `ResolveCollision`; `CZSealBody::m_mounted` (+0xebc).
- The parameters and the `bool` of `CEntity::GetFirePos` and `GetAimDir`: the bodies return 0, the one caller read
  passes a `CPnt3D` and drops the result.
- `pressureScale`. The names of the pad libraries' functions, types and constants (`libpad2.h`, `libdbc.h`, `libvib.h`).

## Quirks of the target kept in the source

- `m_IsAnalog` still tests bytes 4 to 7 of the raw data, but the data now starts two bytes later: they are the left
  stick and the pressures of right and left, no longer the four stick bytes.
- `Tick` takes a failed read (a negative result) for data.
- A digital pad has no sticks in libpad2; the answer -1 becomes 255, the stick at its end.
- `Flush` copies the old `m_RightStickDilated[1]` into the other three, as before.

## Where the source stands apart from the map

- `min_sensitivity` and `which_dilation` have a `removed` and a `new` mark: the data map did not pair them, they are the
  same objects.
- `pressureScale` (0x557e80) lies inside the row 0x557e7c and has no mark of its own.

## The port

`port/compat/libpad2.c` (new) carries the three libraries on the port's libpad calls, over ps2sdk's libpad.

- **Mapped:** init and end, sockets, state, read, button info, the motors. The set-up steps that `CPad::Tick` had run inside
  `scePad2GetState`. Both profiles are made up from the pad's mode and its number of motors.
- **Driver:** `sceDbcInit` loads `PADMAN.IRX` from the disc, else the BIOS's `XPADMAN`, else its `PADMAN`; `DBCMAN`, `SIO2D` and `DS2U_S1` are on
  `sce_iop.c`'s list of modules the port does not load, because no client for them exists there. Without a driver the
  game runs without a pad. SOCOM 2's disc has no `PADMAN.IRX`, and its `SIO2MAN` exports version 2.04 only; the
  BIOS's old `PADMAN` probably asks for 1.x and cannot be linked to it. That `XPADMAN` can is a guess. If a boot shows
  neither works, ps2sdk's `rpadman.irx` (it asks for 2.03) is the next thing to try. A scripted pad
  (`SOCOM_PORT_FAKE_PAD`) works without any driver.
- **Different from Sony's:** until the pad has been read once, `scePad2GetButtonInfo` answers 0 for a button and -1 for a
  stick or a pressure. Sony's answers -1 until the profile has been read, and then reads a cleared record as every
  button held. `scePad2Read` answers 0 when there is no data, Sony's -1 (0x453aa8), which `CPad::Tick` takes for data.
- **Stubs:** `sceDbcEnd` and `scePad2Init` do nothing; the socket's option, number and name are ignored.
  `sceUsbKbSetRepeat` and `sceUsbKbEnd` do nothing, like the rest of the port's offline keyboard library.

It has not been booted. A boot must test: that `PADMAN` loads and answers beside this disc's `SIO2MAN`; that the pad
comes up (trace `PAD: socket 0 set up`, which says whether pressure mode is on; without it the motors are not set up either); sticks, buttons, lean by pressure and rumble; pulling the pad
out and in; and the pad after an IOP restart (into and out of a mission).

Reads now happen every tick. The scripts and hooks of `port/test-hooks` time by fields, not reads; only the old script
form `<read>` runs twice as fast (said in its README).

## Touched outside the module

Behaviour kept unless said.

- One pad, `m_padid < 2` is `m_padid == 0`: `Apps/FTS/game/orders.cpp`; `Apps/FTS/hud/` (`hud_ingame_weaponsel`, `hud_main`,
  `hud_newhudmap`, `hud_pausemenu`, `hud_weaponsel`); `zCamera/camera.cpp`; `zSeal/` (`seal_control`, `seal_ctrl`,
  `seal_squirm`); the test hook `hudmp`.
- `Flush(false)`: `orders.cpp`, `seal_control.cpp`.
- The raw data through `scePad2GetButtonInfo`, with the button numbers SOCOM 2 has at the same places:
  `CCtrlrConfigs::GetFireButtonPressure` (0x23d4f0), `playPss` (0x397028), `CSealCtrl::PreTick` (0x2d0fe0 .. 0x2d10c4). The last
  two count the library's -1 (no profile read yet) as pressed, as SOCOM 2 does.
- `zSeal/seal_control.cpp` has `GetSingleClick`'s body, `zSeal/seal_command.cpp` `GetRemoteAiFollowMaster`'s.
- `zEntity`: `GetFirePos` and `GetAimDir` (marked `new`), the flag `m_can_be_pushed`.
- `zSeal`: `CZSealBody::m_mounted`, NULL from the constructor.

The headset has no path in this module's rows.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zInput`: ok; the modules worked before and the release
  lane's marks still ok.
- `zin_main.cpp` and `zin_keyboard.cpp`, compiled with the port's flags, against the target's own instructions in an
  emulated CPU with one scripted library for both (untracked): 14,801 calls on 150 pads, the pad's 724 bytes and the
  library calls the same after each; 3,750 calls of `CInput`'s functions; 6,000 keyboard reads. No difference.
- `libpad2.c` on the PC over a scripted libpad (untracked): set-up, buttons, motors, unplugging, no driver.
- The port's compiler takes all of `src/gamez` and `src/Apps`, the changed files of `port/compat` and the test hooks
  that use the pad.
- `remote_control.cpp` was compared by reading only.

## Open points

- `zSeal`: nothing sets `m_mounted` yet (the mounting functions); `m_can_be_pushed` is written here but read only by
  `ResolveCollision`, which is not written; `CSealCtrl::GetRemoteAiState` (0x22c440, returns 0), the base of the virtual;
  the two bodies kept there.
- `zEntity`: the slots `IsUsable` (0x219440) and `GetFirepointNode` (0x219460). `zVehicle`: the turret's own `GetFirePos`
  and `GetAimDir` (done, `stage4-zVehicle.md`).
- `zCamera`: `APSpectatorCam` (0x212ac0) reads two pressures that our source does not read yet.
- `zGame`: `StartEngine` and `StopEngine` still call `CreatePad(1)` and `DeletePad(1)`, which do nothing now.
- `Apps/FTS`: `scePadEnd` in `main.cpp`, `st_reboot.cpp` and `st_shutdown.cpp`; SOCOM 2 ends the pad only in `ClosePadIO`.
- `zUI`: the soft keyboard's tick calls `IsKeyboardConnected` (done, `stage4-zUI.md`, part 3).
