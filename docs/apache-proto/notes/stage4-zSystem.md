# Stage 4: gamez/zSystem (SOCOM 2 prototype)

Files: `src/gamez/zSystem/` (`zsys_init.cpp`, `zsys_memory.cpp`, `zsys_sched.cpp`, `zsys_spr.cpp`,
`zsys_trc.cpp`, `zsys.h`). Map rows: 46 deviating, 13 new, 11 removed, 8 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every marked function in the
instructions. Taken in: the mask in `zSysVif1DmaSave` (it clears the upper half of the channel register
too); the scheduler's free list is used from its front (an old fault of our source: the SOCOM 1
prototype does the same); `_zsys_public` had a member too many, which shifted the ones after it by four bytes;
one read too many in `IopCheckVerify`; wording.

Method: every function of the module read in `s2_proto.elf` (decompilation, and the instructions
where arguments or the order of tests mattered), Ghidra read-only. Addresses here are SOCOM 2's
unless tagged.

## What SOCOM 2 changed

**Restarting the IOP (`CIOPManager::RebootIOP`).**

- The modes count from 1 (`FirstBoot` 1 ... `Shutdown` 6), and the manager keeps the one it is in
  (`m_mode`): asking for it again does nothing. `NetConfig`, `MainMenu` and the first boot leave
  `Singleplayer` in it, because they load the same modules; so only `Singleplayer` and `Multiplayer` can
  be passed over, and asking for `NetConfig` or `MainMenu` always restarts.
- The image is `IOPRP271`. The modules come from tables: `SIO2MAN` and `CDVDSTM` first; then, after the
  loading screen, `LIBSD`, `DBCMAN`, `SIO2D`, `DS2U_S1` (the pads; `PADMAN` is gone), `USBD`, `USBKB`,
  `DEV9`, `SOUND`, `989SND`, `989DSTRM`; `MCMAN` and `MCSERV` on the first boot.
- The headset modules are loaded for every mode; `Multiplayer` leaves out `HEADSETO`.
- The program options (`COptions::ProcessArgs`) are applied before and after the restart.
- The first boot sets the random seed from the clock and fades the loading screen in over ten frames.
- The power-off thread starts only when the answer for `DEV9` is not 1.

**One block given out in pieces (new, `CFirstFitHeap`).** A list of free pieces by address, joined again
when they touch; what does not fit comes from `_malloc`. The network's DME library uses it.

**The MFIFO ring has 512 KB** (256 KB). `zSysFifoKick` waits for room before it waits for the scratchpad
channels, and prints `D9 Busy` / `D8 Busy` while they run.

**Putting hardware aside (new).** `zSysVif1DmaSave` / `Restore` for reading the picture back,
`zSysVu0Save` / `Restore` for a thread's VU0 registers.

**A question to the IOP (new, `IopCheckBind` and three more).** RPC server 0xf111 is asked for two words,
which are looked up in eight ranges. The answer is not used. The server is `SOUND.IRX`, the driver of a USB
dongle by its own symbols (`DongleProbe`, `InitDongleRpcServer`; it imports `usbd`); the port leaves it out.

**Power off.** `TRC_PowerOffEverything` asks which modules are there; `m_hddStatus` is only written now.

**Smaller.** `CSched_Manager::AddTask` returns true. `zSysInit` no longer calls `recoGrabMemory` (`main`
does). `zSysPostInit` is a bare return. Removed: `_new`, `_new_vec`, `_delete`, `_delete_vec`,
`zSysUnloadIRX`, `zSysAddDMA`.

## Guesses

The names of: `CFirstFitHeap`'s members; `CIOPManager::m_mode`; `_zsys_public::sndErrors`; the module
tables, `headsetargs` and `headsetModuleId`; everything the IOP question uses; the variables of the
VIF1 and VU0 functions. `AddTask`'s return type. That 0x426058 is `puts` (it has the shape of newlib's). What `DEV9`'s answer 1 means.

## Quirks of the target kept in the source

- `CFirstFitHeap::Free` reads and writes at address 0 when no piece at all is free, and the block is lost.
  Ours makes the block the list in the
  port only.
- `CFirstFitHeap::Free` of a block that came from `_malloc` does not lower `m_count`.
- `CFirstFitHeap::Alloc` loses up to seven bytes when it takes a piece whole.
- `RebootIOP` tries a module that does not load for ever. `zSys.sndErrors` would load `989ERR.IRX`, which
  the prototype's disc lacks; nothing sets it.
- `IopCheckVerify` works out whether the answer is in a range and drops it.

## Where the source stands apart from the map

- Module loading, written out six times in `RebootIOP`, calls `zSysLoadIRX`; the three table loops are
  the inline helper `load_irx_files`.
- `_zfree` and `_zstrdup` (`mem_overload.cpp`) stay interim in `zsys.h`.

## Touched outside the module

- `zVideo`: `zVid_KickFinalPacket` (0x36ed60). It takes the smoothing from the release's `pcrtcDo` until
  `zVideo` has SOCOM 2's own flag.
- `zUtil`: `CIOPManager` in `zutil.h`. `zAnim`: `UIRebootIOP` names the modes instead of numbering them.
- `Apps/FTS/main.cpp`: calls `recoGrabMemory`; `operator new` and `delete` use `_malloc` and `_free`.
  SOCOM 2's have no pools there, and call `malloc` and `free` without the interrupt lock or the assert; that
  comes with the file.
- `port/compat`: `sceSifSearchModuleByName`, `sceUmount` (answers -1), a type name.
- Four test hooks (`ai`, `death`, `state`): the lines that wrapped `_new` and `_new_vec` are gone.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zSystem`: ok; `zReader`'s, `zUtil`'s
  and the release lane's marks still ok.
- `CFirstFitHeap` against the target's own instructions in an emulated CPU (untracked): 43,500 random
  allocations and frees, the same answers, counts and free list after each one.
- The whole tree compiles and links (no undefined, no double symbol).

## Open points

- Not run in an emulator (as `zReader` and `zUtil`).
- For the port, when it boots again: `RebootIOP` no longer loads `PADMAN`, which `port/compat/libpad.c`
  needs until `zInput` uses SOCOM 2's pad library.
- The ring takes 256 KB more of the port's memory, as in the target.
