# Stage 4: gamez/zNetwork, part B

Files: `src/gamez/zNetwork/zNetCnf.cpp` (5 deviating, 4 new, 85 removed map rows),
`zNetDme.cpp` (11 deviating with `__sinit_zNetDme.cpp`, 15 exact, 1 removed) and `zNetVoice.cpp`
(9 deviating with `__sinit_zNetVoice.cpp`, 3 exact), with their parts of `znet.h`. Part A
(`stage4-zNetwork.md`) did zNetMedius.cpp and the rest of the header. Worker
`socom-release-stage4-w25`, 2026-12-04.

Second agent: `socom-release-stage4-check-k25`, 2026-12-04: one fault (CNetCnf::Init called sceNetcnfifSetup where the release binds the ezNetCnf client, 0x431a40), corrected and rechecked; the removal of the configuration editor verified in the release; the module-name literals, m_isinit and two strings re-paired: matches the release.

Method: both executables' instructions side by side (the objdump listings of
`build/release/stage4-check-k8/`), callees and data through `function-map.tsv` and `data-map.tsv`,
every deviating pair read in full in both; the new functions and the ezNetCnf / ezNetCtl library
functions they call read from the release alone. The comparison notes `zNetwork-a.md` and
`zNetwork-b.md` describe the removal of the configuration editor. Ghidra was not needed. Addresses
without a tag are the prototype's.

## What changed in the release

The network configuration editor is gone. The prototype read and wrote the "Your Network
Configuration" files on the memory card itself: ten state machines (`CCnfStateMachine` and its
`CSM*` subclasses) in one object `theNetCnf`, driven through the SDK's sceNetcnfif library by
the UINet* menu commands, with `SignalNetCnfError` for the errors. The release has none of it.
The disc's set-up program edits the configurations, and the game only lists and selects them
through Sony's ezNetCnf client (eznetcnf.irx, `provider:SCE ezNetCnf` 0x431a40..0x431ed0; its
bind 0x431a40, `ezNetCnfInit` (guess: the name), is a new row: the prototype's sceNetcnfifSetup
is removed with the rest of the sceNetcnfif library). It
brings the selected one up with ezNetCtl: InitFromCombo (now without arguments), the new
LoadConfigModules, PollStatus (every zNetUpdate) and CloseInterface (zNetClose). The voice
library takes the Medius world id, and the voice worker thread now does the session-master
changes itself. It retries libptt without blocking and reports a failed libptt to the lobby as
net errors 32 and 33.

## Layouts

### CNetCnfInterface (524 -> 576 bytes, znet.h)

| prototype | release | member | evidence |
|---|---|---|---|
| +0x8 | - | `m_installed` removed | GetInterfaceList 0x403e30 (release) has no combination test |
| +0xc | +0x8 | `m_vendor[256]` | sceInetInterfaceControl 2 into +8, 0x403efc (release) |
| +0x10c | +0x108 | `m_product[256]` | sceInetInterfaceControl 3 into +264, 0x403f20 (release) |
| - | +0x208..+0x240 | `m_rest[56]` (new; guess: what it holds) | memset 576 and stride 576, 0x403eb8 (release); UINetGetInterfaceList's six records 0x1d1a70 (release) |

### CZNetVoice (theVoice 0x52cb40 -> 0x545240 (release), znet.h)

| prototype | release | member | evidence |
|---|---|---|---|
| - | +0x1a | `bool m_ptt_failed` (new; guess: the name) | set by WorkerThread 0x34f4d8, 0x34f7a4 and UnInit 0x34fadc, read by Tick 0x34f9c0, cleared by Init 0x34fbd4 and the constructor 0x34fe5c (release) |

The class gets an out-of-line constructor (new row 0x34fe20, below). The size stays 72.

### CZNetwork (znet.h)

`__sinit_zNetDme.cpp` 0x485fa0 (release) builds theNetwork with 14 objects and no data stream
(m_NetObjectCount +0xc8, m_DataStreamCount +0xcc; were 12 and 2). The inline constructor says so,
as zNetLeaveAndDisconnect does. `zNetInit`'s declaration is deleted.

### CNetCnf and CHNetCnf (znet.h, zNetCnf.cpp)

CNetCnf keeps Init (no argument), Uninit (no result), InitFromCombo (no arguments), the libnet
statics and m_isinit (at a new place). It adds GetInterfaceList, PollStatus, CloseInterface,
LoadConfigModules, m_path, m_combo and m_status. Every editor member is deleted. CHNetCnf has no
members left: its two remaining functions (LibNETSetup, IOPRebootHandler) are static. The
`CCnfStateMachine` family is deleted.

## Deviating functions

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x33c300 | 0x321440 | zNetSendApplicationMessage | `_malloc` line 936 (was 856) | the same |
| 0x33c410 | 0x321550 | zNetLeaveAndDisconnect | defaults 14 objects, 0 streams (were 12, 2) | the same |
| 0x33c4f0 | 0x321630 | zNetConnect | a failed NetConnect: NetDisconnect(the out connection index) | the same |
| 0x33c7d0 | 0x321900 | zNetClose | then CNetCnf::CloseInterface() (0x404010 (release)) | the same |
| 0x33c8b0 | 0x3219e0 | zNetTick | was a tail call: a nonzero NetTick error to theLobby.RecoverFromNetError; with m_bMediusEnabled theLobby.Tick() | the same |
| 0x33c910 | 0x3219f0 | zNetUpdate | CNetCnf::PollStatus() after the Medius / DME update (result unused); `_free` lines 531, 550 (were 497, 516) | the same |
| 0x33cbd0 | 0x321ca0 | zNetInitialize | application id 97134 (0x17b6e; was 10020); NetSetBufferSize(8192, 32768) after NetInitialize (0x4173b8 (release), the library's own, also in the prototype); NetClose on an error | the same |
| 0x33ccb0 | 0x321d60 | zNetInitEx | no zNetInit: strcpy "socom2002-prod.pdonline.scea.com" (0x471380) into m_MediusIP and "10075" (0x4713a8 (release)) into m_MediusPort; 30 when the modules do not load or the lookup fails; a DME error returned without the lookup | the same (any nonzero result makes the lobby's AuxInitNetwork 0x343e84 (release) queue CONNECT_ERROR; DMEinit 0x204588 (release) ignores it) |
| 0x33cda0 | 0x321e20 | zNetLoadIRX | no gIRXLoaded early return; InitFromCombo() without "mc0:", -1; after inet.irx: netcnf.irx with "icon=<SYS_NET.ICO>" and "iconsys=<ICON.SYS>" built by CFileIO::PS2FileName and sprintf (length n1 + n2, the two terminators not counted: release quirk kept); no reg_handler | the same |
| 0x33d120 | 0x322150 | IOPRebootHandler (zNetDme.cpp's) | no unreg_handler | the same |
| 0x34f060 | 0x332ee0 | CZNetVoice::HandleNewIPBuf | no PTT_PermitWANAddress (only the session master's server permits) | the same |
| 0x34f1a0 | 0x333050 | CZNetVoice::Permit | empty | the same |
| 0x34f1f0 | 0x3330d0 | CZNetVoice::IAmNewSessionMaster | PTTServer_Start(theLobby.GetMediusWorldID(), ...); the text gives WAN and LAN (0x4727d0 (release)); RemoteSMUpdateCallback inline | the same |
| 0x34f350 | 0x333190 | CZNetVoice::RemoteSMUpdateCallback | only stores the new address and sets m_sm_changed (0x48e6c8 (release)); no leave / join / text | the same |
| 0x34f3d0 | 0x3332f0 | CZNetVoice::WorkerThread | PTT_JoinGame(world id, ...) and no text; the join's PTT_Sync(&joined, 4, 0) retried every 1/6 s while it answers 1, at most 62 times (then m_ptt_timeout, m_ptt_failed); m_isNetDown cleared after the wait whatever it gave; the inner loop also ends on m_sm_changed, then the game is left (the outer loop joins again); a receive also gives who is talking (status[7] & 0xf); the leaves and the server stop retried the same way (port helper `VoiceSyncGaveUp`, inline three times) | the same |
| 0x34f990 | 0x333660 | CZNetVoice::Tick | m_ptt_failed: theLobby.RecoverFromNetError(32) every tick | the same |
| 0x34fa60 | 0x333710 | CZNetVoice::UnInit | the wait for the worker sleeps 1/6 s, at most 62 times (then m_ptt_failed and the wait ends); m_ptt_timeout: RecoverFromNetError(33) instead of PTTServer_Shutdown / PTT_Destroy | the same |
| 0x34fb50 | 0x3337a0 | CZNetVoice::Init | no PTT_DebugForceVolume and PTT_Sync after PTT_Init; m_ptt_failed cleared; PTTServer_Start gets the world id; the worker's stack the static 0x545290 (release) (was a new block each time) | the same |
| 0x404050 | 0x3feb80 | CNetCnf::InitFromCombo | no arguments, no combination choice, no state machine: LoadConfigModules, eznetctl.irx, initEzNetCtl, ezNetCtlDownInterface(0), m_status.id = ezNetCtlSetProperties(&m_combo); below 0: "The hardware \"%s/%s\" is not supported..." (0x47e0f0 (release)) with m_combo's vendor / product to theLobby.m_event_handler("MP_MEDIUS_ERROR", ...), exitEzNetCtl, false; else ezNetCtlUpInterface(0), true | the same |
| 0x4043c0 | 0x3ff0f0 | CHNetCnf::LibNETSetup | static; netcnf (icons by zSys.isCdBoot), inet, inetctl "-no_auto", ppp, pppoe, smap (unchecked), an986 loaded first; no reg_handler | the same; the first three loads are the port helper `CnfLoadNetModules` (inline here and in LoadConfigModules) |
| 0x4045c0 | 0x3ff1b0 | CHNetCnf::IOPRebootHandler | when m_status.id > 0: ezNetCtlDownInterface(0), id 0, exitEzNetCtl; no unreg_handler | the same |
| 0x404610 | 0x3ff9f0 | CNetCnf::Uninit | void: when m_isinit, ezNetCnfExit (0x431b08 (release)) and m_isinit cleared; no module unloaded, no handle | the same |
| 0x404640 | 0x3ffa40 | CNetCnf::Init | no argument, no CSnd::Close: once, LibNETSetup (answer not read), eznetcnf.irx (its id in 0x48eb48 (release)), false when it fails, the ezNetCnf client bound (ezNetCnfInit 0x431a40 (release): module "eznetcnf", RPC service 0x75499128, its bound flag 0x48d130 (release), 1; not the prototype's sceNetcnfifSetup, whose service 0x80001101 the release lacks), m_isinit set | the same; `ezNetCnfInit` declared in `eznetcnf.h` |

Without a fence (compiler-made): `__sinit_zNetDme.cpp` 0x485fa0 (the constructor's 14 / 0,
above) and `__sinit_zNetVoice.cpp` 0x4863a0 (now a tail call of the out-of-line constructor).

Flag tests: every deviating pair was read whole in both executables. The tests the release added
are those in the table: m_bMediusEnabled in zNetTick, NetConnect's and NetInitialize's error,
m_status.id in PollStatus / CloseInterface / IOPRebootHandler, m_combo's ifc_type / dev_type /
pppoe in LoadConfigModules, m_ptt_failed in Tick, m_ptt_timeout in UnInit, m_sm_changed in the
worker, m_isinit in Uninit. The release dropped zNetLoadIRX's gIRXLoaded test.

## New functions

| release | function | name |
|---|---|---|
| 0x403e30 | `int CNetCnf::GetInterfaceList(CNetCnfInterface *, int)` | guess: the second name sheet's row 318 |
| 0x403f80 | `bool CNetCnf::PollStatus()` (its switch table 0x47e0b0 (release)) | guess: row 319 |
| 0x404010 | `bool CNetCnf::CloseInterface()` | guess: row 320 proposes `Close`, the name of the removed `CNetCnf::Close(void *)`, which the marks check requires gone from src/ |
| 0x404130 | `bool CNetCnf::LoadConfigModules()` | the user's decision, row 68 |
| 0x34fe20 | `CZNetVoice::CZNetVoice()` (no owner in the map; placed in zNetVoice.cpp after the statics) | guess: row 468 |

## Removed functions

- zNetDme.cpp: `CZNetwork::zNetInit` (network.rdr is not read: m_MediusIP / m_MediusPort come from
  zNetInitEx; the game server's address, the world id and the connection type keep their
  defaults).
- zNetCnf.cpp, 85 rows. The definitions are deleted, and the fences stay with their marks: the
  editor's CNetCnf members (Open, OpenTick, Close, NumCombos, NumIFC, NumDevs, GetIFC, GetDev,
  GetDefaultCombo, SelectCombo, the three display names, ReadInterfaceList(Tick), InterfaceCount,
  GetInterfaceEntry, AddDev(Tick), AddIFC(Tick), GetEnvData, GetMACAddr, GetDevIndex,
  SaveDev(Tick), SaveIFC(Tick), AddCombo(Tick), SaveCombo(Tick), GetComboData, DeleteAll(Tick)),
  SignalNetCnfError, and the fenceless state machines: CCnfStateMachine and CSMOpen constructors,
  Cleanup, StartState, IdleState, the CSM* states, CSMInterface::Start, `~CHNetCnf`,
  `__as__15sceNetcnfifData`, the deque / queue instances and `__sinit_zNetCnf.cpp`.

## Statics and data

- Removed, named in marks: theNetCnf 0x576ec0 and its destruction record @1682 0x576e80;
  m_selected_combo 0x4755cc; m_open_handle 0x476cd0; the netcnfif module id 0x476d08; the
  eleven CSM* vtables 0x4748f0..0x474990;
  default_bufsize_s 0x4684d8; the 28 state records @1226..@1570 0x43d318..0x43d4c8; GetEntry's
  and GetComboList's statics; every editor and error string (@1916, @2043, @2047, @2249, @2329,
  @2375, @2679..@2701 with "NETCNF_ERRNO" @2700 0x4682b0, @2841, @2987, @3339); zNetInit's
  strings @2183..@2189; "mc0:" @2141 0x45ab28 (zNetLoadIRX's literal, no longer passed); the
  voice texts @1470, @1495, @1559, @1560 and the zeroed array initializers @1254, @1255, @1319,
  @1320.
- Exact (the same unit's literals, moved with the code; no marks): @2326 netcnf -> 0x47e150,
  @2327 inet -> 0x47e170, @2328 inetctl -> 0x47e190, @2212 ppp -> 0x47e1b0, @2215 smap ->
  0x47e1e0, @2216 an986 -> 0x47e200 (release).
- CNetCnf::m_isinit is the same object (0x476ccc -> 0x48eb4c (release), the same three uses; the
  row differs in size only): its definition stays under its fence with a deviating mark.
- New: modid_EZNETCNF 0x48eb48 (eznetcnf.irx's id; the netcnfif id 0x476d08 is removed);
  CNetCnf::m_path 0x44c4b0, a 256-byte .data array of zNetCnf.cpp holding "mc0:" (before
  netcnf_arg_cd) that the UINetCnf* commands fill and pass to ezNetCnf (the data map's row is
  `new` with owner zanim_menu.cpp; the mark in zNetCnf.cpp is accepted by srcmarks);
  CNetCnf::m_combo 0x57f080 (its rows 0x57fe80, 0x57ff80, 0x580380, 0x58038c, 0x5803a5 are
  members); CNetCnf::m_status 0x5803c0 (rows 0x5803c4, 0x5803cc, 0x5803d0 are members);
  CZNetVoice::m_ptt_timeout 0x48e6c4 and m_sm_changed 0x48e6c8; the worker stack s_workerStack
  0x545290 (128000 bytes to 0x564690, 16-aligned); WorkerThread's zeroed initializers 0x48e6d0,
  0x48e6d8 (its arrays are aggregate-initialized from theVoice); every new string, named in its
  function's mark. All names guesses.
- Deviating: libnetBuffer 0x57e840 is 2048 bytes (was 5184); libnetCd 0x57f040 is unchanged in
  size. netcnf_arg_cd / netcnf_arg_ho (exact) are no longer
  Init's locals. The release's module loader reads them, so they are file statics; their fences
  stay in place.
- theVoice, g_status and m_done_with_thread are size-unconfirmed rows; theVoice's bytes are the
  class above.

String literals and tables: every literal load of every part-B function (exact ones included;
219 references; `build/release/stage4-w25/strcmp.py`) and every word of the module's paired data
rows (29; `datastr.py`) were compared by bytes. All differences are in deviating functions and
are in the table above. The exact pairs (ServerPermit, Channel, PreTick, the zNetDme getters,
the destructor) load the same bytes. The release's 0x47e0d0 is "run/irx/eznetctl.irx" (@2217,
exact); @2212 "run/irx/ppp.irx" is 0x47e1b0 (exact). The only jump table is PollStatus's new one, written as a
switch. No exact pair needed an edit.

## Touched outside the module

- `src/gamez/zAnim/zanim_menu.cpp` (compile-only, `port: compile-only (zNetwork part B)`
  comments, no marks):
  - UINetCnfInit and UINetCnfUninit call Init() / Uninit() and answer 1 (as the release).
  - The release's stubs: UINetGetIFCInfo, GetDevInfo, UpdateIFCVars, GetDevIndex and
    CnfGetDispNames answer 1; UINetSaveIfc, SaveDev, AddCombo, AddIfc, AddDev and
    CnfDeleteAll answer 0.
  - UINetCnfOpen, Close, Count, CurrCombo, SelectCombo, GetInterfaceList and SaveCombo
    answer 1 and do nothing (their release bodies use the ezNetCnf client: zAnim's work). Their
    `ticking` statics and fences stay.
- `port/compat/include/eznetctl.h`: `ezNetCtlStatus` (272 bytes, member names guessed),
  exitEzNetCtl, ezNetCtlGetStatus and ezNetCtlDownInterface declared. Their offline stubs are in
  `port/compat/libnet_offline.c`: exitEzNetCtl answers 0 (nothing bound); GetStatus and
  DownInterface answer -1 (the RPC server is not running, the status untouched). Its header
  comment is updated.
- `port/compat/include/eznetcnf.h` and `port/compat/eznetcnf_offline.c` (new): ezNetCnfInit
  (0x431a40) and ezNetCnfExit (0x431b08; guess: both names), each answering 0 (nothing bound;
  Init does not read the answer).
- Stale comments brought up to date: `port/compat/netcnfif_offline.c` and
  `port/compat/include/netcnfif.h` (the prototype's CNetCnf states; the release calls none of
  sceNetcnfif), `port/compat/include/libnet.h` (libnetBuffer 2048 bytes).
- `port/compat/include/dme.h`, `dme_offline.cpp`: NetSetBufferSize, answering 0.
- `port/compat/include/ptt.h`, `ptt_offline.cpp`: PTT_JoinGame and PTTServer_Start take the
  world id first (0x437ed0, 0x432c80 (release)).

## Other modules must follow

- **gamez/zAnim** (`zanim_menu.cpp`): done (zAnim part C, 2026-12-04: `stage4-zAnim-c.md`; the
  ezNetCnf declarations and offline stubs in `eznetcnf.h` / `eznetcnf_offline.c`):
  - The seven placeholder commands need their release bodies (all release addresses; all answer 1
    unless stated). The combination list at 0x580500 (zAnim's new data row): the count at +0,
    then 104-byte records from +0x30: +0 in use, +8 the name, +40 and +72 two display strings.
    "The valve" is `CValve::Create(<the argument's name>, 2)` (INPUT_STRING: the anim's first
    argument), set with MakeCallbacks only on a change:
    - `UINetCnfOpen` 0x1d1f70: strncpy(CNetCnf::m_path, the argument's name, 256);
      n = ezNetCnfGetCombinationList(m_path, &list). n > 0: a list with one node per in-use
      record (index + 1, the strings at +40 and +72); n == 0: an empty list; n < 0:
      CValve::Create("NETCNF_ERRNO", -n, 2) and the menu state's RunEventAnim("NETCNF_ERROR",
      0x4639b0 "Your Network Configuration file was created on another PlayStation 2 console and
      cannot be used." when n == -15, else 0x463a20 "An error occured while reading Your Network
      Configuration file."), answer 0. In every case the list becomes the UI variable "NETCNF_DB".
      (verified by w25 from 0x1d1f70)
    - `UINetCnfClose` 0x1d1ef0: an empty "NETCNF_DB" list; m_path = "" (strncpy 256).
    - `UINetCnfCount` 0x1d1e20: the valve takes ezNetCnfGetCount(m_path, 0).
    - `UINetCnfCurrCombo` 0x1d1cb0: d = ezNetCnfGetDefault(&list); the valve takes the 0-based
      index, among the in-use records, of the one whose name matches d + 8 (the prototype's was
      1-based). (verified by w25 from 0x1d1cb0)
    - `UINetCnfSelectCombo` 0x1d1ba0: the valve's v-th in-use record, then
      ezNetCnfGetNetcnfifData(m_path, record + 8, &CNetCnf::m_combo).
    - `UINetGetInterfaceList` 0x1d1a50: n = CNetCnf::GetInterfaceList(six local records, 6); the UI
      variable named by the argument becomes a list of sprintf("%s/%s", vendor, product).
    - `UINetSaveCombo` 0x1d18a0: the valve's v-th in-use record, then
      ezNetCnfSetDefault(m_path, record + 8).
  - The ezNetCnf declarations they need (ezNetCnfGetCount 0x431b88, GetCombinationList 0x431c48,
    GetDefault 0x431d88, SetDefault 0x431e08, GetNetcnfifData 0x431ed0) belong in `eznetcnf.h`,
    with offline stubs in `eznetcnf_offline.c`.
  - HCnf, pDevInfo and pIFCInfo are unused in the release.

## Behaviour risks for stage 5

- zNetLoadIRX loads the modules on every call (no early return).
- network.rdr is no longer read. The connection type stays at the constructor's 0 (USB modem) and
  the world id at 10 when m_bNetCnfRequired is cleared.
- Offline, with a configuration required (the default), InitFromCombo raises MP_MEDIUS_ERROR with
  "The hardware "/" is not supported or not connected." once LoadConfigModules gets through,
  because the ezNetCtl stubs answer -1.
- zNetTick hands NetTick errors to the lobby, which can now reboot for an error of 32 or more
  (part A).
- Voice: a libptt that stops answering makes Tick report error 32 every tick, and UnInit reports
  33. UnInit may sleep up to about 10 s waiting for the worker. theVoice now starts with channel 1
  and net down (see below).
- The zAnim configuration screens do nothing until zAnim is worked (worked 2026-12-04; offline the
  list is empty). DeleteAll, SaveIfc, SaveDev,
  AddCombo, AddIfc and AddDev answer 0 (the command waits) as in the release.

## Corrected on the way, not release changes

- theVoice had no constructor in the port: the prototype's `__sinit_zNetVoice.cpp` 0x46ec50 set
  m_channel 1 and m_isNetDown true. The release's out-of-line constructor now does this.

## Doubts for the coordinator

- Resolved after the check: 0x431a40 is the ezNetCnf client's bind (`ezNetCnfInit`, a new row);
  the earlier `AddEntry(` findings in zFTS no longer appear; m_isinit is one object.
- The data map's row 0x44c4b0 (`new`) names zanim_menu.cpp as owner; the object is defined and
  marked in zNetCnf.cpp.
- The new names are proposals or guesses (CloseInterface deliberately not the sheet's `Close`).
- ezNetCtlStatus's member names are guesses.
