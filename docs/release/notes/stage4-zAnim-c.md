# Stage 4: gamez/zAnim, part C (zanim_menu)

Part C of gamez/zAnim: the rows of `src/gamez/zAnim/zanim_menu.cpp` (73 deviating, 23 new,
124 exact), its data rows (the UI command table, the menu stack, the network configuration list
at 0x580500, the strings), CMenuStack in `zanim.h`, and what the other modules' notes owe this
file (part A's list "for part C" in `stage4-zAnim.md`). Part A (`stage4-zAnim.md`) did the
animation core, part B (`stage4-zAnim-b.md`) the command parsers and ticks.
Worker `socom-release-stage4-w31`, 2026-12-04.

Second agent: `socom-release-stage4-check-k31`, 2026-12-04: no fault; both command tables by bytes (162 / 147 entries), HandleCommand's ten cases, the largest changes and the new functions read in full with their compare operands followed through the control flow, the layouts against the port compiler's, the literals of all 220 rows, the ezNetCnf and libscf stand-ins against their callers: matches the release.

Method: part B's helpers (copied to the scratch folder `build/release/stage4-w31`): every
deviating pair diffed with branches, callees and data folded through the maps (`pd.py`), sorted
(`cls.py`); the allocation line tags (`tagseq.py`); the global loads (`flags.py`) and the compare
operands (`cmps.py`) of every deviating pair, each difference accounted for below; the two UI
command tables entry by entry (`cmdtab.py`); the module's new / deviating / removed data rows with
their bytes and users (`drows.py`). For all 197 paired functions of the file, exact ones included:
every string literal by bytes (`strs.py`, 190 references in the release; differences only in the
20 deviating functions below), every data row they load word by word (`tabs.py`, 16 rows, 744
words: only UICommandTable differs, and HandleCommand's jump table by address alone) and their
jump tables (`jt.py`: HandleCommand's ten cases have the same pattern in both; OnListSavedGames'
rank table 0x4640f0 is new). Every new function read in full in the release. Ghidra not needed.

## Layouts

### CMenuStack (2612 bytes, 3652 in the release)

| prototype | release | member | evidence |
|---|---|---|---|
| +0x0 | +0x0 | `m_cmds[20]` -> `m_cmds[40]` (52-byte commands) | FlushHistory `slti 40` 0x1d64ac, UIFlushMenuHistory 0x1d4788, ~CMenuStack 0x1d6f70 (release) |
| +0x410 | +0x820 | `m_count` | HandleCommand 0x1d6f14, PopUpDialog 0x1d6798, UISwitchMenu 0x1d5f04 (release) |
| +0x414 | +0x824 | `m_top` | HandleCommand 0x1d6e2c (release) |
| +0x418 | +0x828 | `m_history` | AddToHistory 0x1d6dc4, the history vectors 0x4b3c78 (release) |
| +0xa30 | +0xe40 | `m_popup` | GetPopUp 0x1d681c, __sinit 0x481ba8 (release) |

GCC lays CMenuStack out as both executables.

### ezNetCnf's list (port compatibility header)

`ezNetCnfCombinationList_t` / `ezNetCnfCombination_t` in `port/compat/include/eznetcnf.h`, from
the commands and the library's EE code: the list 1088 bytes (0x580500 .. 0x580940 (release)): the
count +0x0, the default's 1-based number +0x4 (ezNetCnfGetDefault 0x431d9c (release)), ten
104-byte records from +0x30; a record: +0x0 in use, +0x8 the name (32), +0x28 and +0x48 two
display names (32 each). All names guesses; +0x4 of a record and +0x8 .. +0x2f of the list are
read by nothing in the game.

CPopUpDialog (zUI's layout) and CZNetGame (zFTS's) are other modules' and were already written;
CCharacterType's m_weapons (+600, was +592) is zCharacter's.

## Deviating

Source unchanged (offsets, slots; the marks say which), 25: Advance, ExecuteChooseDefaultEquipment,
OnRemoveEquipment, OnIsEquipmentSelected (m_weapons +600); OnCloseAndSwitch, UIJoinGameServer,
UIReadyToLoad, UICheckForcedLaunch, UIForceMPLaunch, UISwitchSides, UIIsTerrorist (theMission's
m_pNetGame +0x594 and CZNetGame +16); UIRefreshGameList / RoomList / RoomPlayerList /
GamePlayerList and zAnimUIMenuTick (zdb::CVisual's Get2DVisual at +0x1c, C2D's TickZAnimCmd at
+0x54); ~CMenuStack, HandleCommand, AddToHistory, PopUpDialog, CleanPopup, KillPopUp (CMenuStack);
GetPopUp (2928-byte CPopUpDialog, CWrappedText's out-of-line constructor, SetString's slot);
~CPopUpDialog (fence-less, marked above its definition: zUI's layout, vtable 0x48af00).
Compiler only, 1: UITestUIVar (`cvt.w.s` for fptosi).

| release | prototype | function | the release | the source now |
|---|---|---|---|---|
| 0x1d0d20 | 0x1d04b0 | zAnimLoadUIMenu | line tag 4724 (4287); the inline GetUICommandType's 0xa4; the slots | `_calloc` with 4724 |
| 0x1d0ba0 | 0x1d0330 | zAnimLoadUIAppMenu | line tag 4754 (4317); 0xa4 | `_calloc` with 4754 |
| 0x1d0f80 | 0x1d0710 | GetUICommandType | NULL gives 0xa4 (`li v0,164`, 0x1d0fa0), the first id after the longer table | the same |
| 0x1d1740 | 0x1d0df0 | UIRebootIOP | the mode by the argument (INPUT_STRING too), case-insensitive: Singleplayer 1, Multiplayer 2, NetConfig 3, MainMenu 4, else 1 (was always 2) | the same; a missing argument gives 1 (port guard, flagged: the release compares NULL) |
| 0x1d1890, 0x1d19b0, 0x1d19c0, 0x1d19d0, 0x1d19f0, 0x1d1a00, 0x1d1a10, 0x1d1a20, 0x1d1a30, 0x1d1a40, 0x1d1b90 | | UINetCnfDeleteAll, GetIFCInfo, GetDevInfo, UpdateIFCVars, SaveIfc, GetDevIndex, SaveDev, AddCombo, AddIfc, AddDev, CnfGetDispNames | stubs: DeleteAll, SaveIfc, SaveDev, AddCombo, AddIfc, AddDev answer 0; the rest 1 | already so (zNetwork part B, compile-only); their statics, the `(void)` lines and the port helper UiVarString deleted; marked |
| 0x1d18a0 | 0x1d0ec0 | UINetSaveCombo | the valve's (Create, temporary) in-use combination, 0-based among the in-use ones, becomes the default: ezNetCnfSetDefault(m_path, its name); answers 1 | the same (helpers UiNetCnfValve, UiNetCnfCombo) |
| 0x1d1a50 | 0x1d1b10 | UINetGetInterfaceList | CNetCnf::GetInterfaceList(six records on the stack, 6), then the UI variable the argument names = a list of "%s/%s" vendor / product | the same |
| 0x1d1ba0 | 0x1d1ed0 | UINetCnfSelectCombo | as SaveCombo, ezNetCnfGetNetcnfifData(m_path, name, &CNetCnf::m_combo) | the same |
| 0x1d1cb0 | 0x1d1f20 | UINetCnfCurrCombo | d = ezNetCnfGetDefault(&list); the valve takes the 0-based place among the in-use records of the one named as d (set only when found; was 1-based) | the same; a NULL default returns at once (port guard, flagged: the release reads NULL + 8 when the list has records but no valid default) |
| 0x1d1e20 | 0x1d1fa0 | UINetCnfCount | the valve takes ezNetCnfGetCount(m_path, 0) | the same |
| 0x1d1ef0 | 0x1d2020 | UINetCnfClose | NETCNF_DB an empty list, m_path = "" (strncpy 256) | the same |
| 0x1d1f70 | 0x1d2050 | UINetCnfOpen | strncpy(m_path, argument, 256); n = ezNetCnfGetCombinationList: > 0 NETCNF_DB lists each in-use record (index + 1, +0x28, +0x48), 0 empty; < 0 an empty list, CValve::Create("NETCNF_ERRNO", -n, 2), RunEventAnim("NETCNF_ERROR", -15 ? 0x4639b0 : 0x463a20), answer 0 | the same |
| 0x1d2150, 0x1d2170 | 0x1d20a0, 0x1d20c0 | UINetCnfUninit, UINetCnfInit | Uninit without answer, Init without argument (zNetwork) | already so; marked |
| 0x1d2780 | 0x1d23d0 | UIHaveBeenBannedFromGame | `j IsVotedOut` | already so (zFTS, compile-only); marked |
| 0x1d26c0 | 0x1d23a0 | UIGameStatePopCommand | strncpy(menu state's m_DefaultMenu, argument (INPUT_STRING), 64), Pop(0), then Switch(&m_menuState, 0) | the same |
| 0x1d2790 | 0x1d23e0 | UISetMPMissionSeq | a first map 0 and a second / third map 13 become 255 | the same |
| 0x1d2860 | 0x1d2470 | UIAdvanceMPMission | AdvanceMissionSequence 255: a random entry 0..8 of the table 0x44a280 {1, 2, 5, 6, 7, 8, 9, 10, 11, 12} (`(int)(8.91 * rand() * 2^-31) % 10`), swapped with the last entry 0x44a2a4, is the mission; then an empty two-round loop | the same (`s_mpMissions`, guess: the name); the empty loop only in a comment |
| 0x1d2eb0 | 0x1d2830 | UIVagStreaming | OFF calls CSnd::Close first | the same |
| 0x1d3360 | 0x1d2c50 | UIPlayMPEG | SetMovie(.., 1) | already so (Apps/FTS/state, compile-only); marked |
| 0x1d3570, 0x1d35d0 | 0x1d2e60, 0x1d2ea0 | UIMC_ChSlot, UIMC_ChPort | then theMemCard's m_slot / m_port (+0xc / +0x8) take m_card_slot / m_card_port, also for a negative argument | the same |
| 0x1d3700 | 0x1d2fa0 | UIIsSpaceForSaveGameFile | free space > 170 (was 300) | the same |
| 0x1d3730 | 0x1d2fd0 | UIInitializeOptions | INVERT_PITCH_CONTROLLER = hackPitchFactor <= 0 (`c.le.s`; was == 1.0) | the same |
| 0x1d3a40 | 0x1d3310 | UISetStickPreset | "STICK_INERTIA" = 1 - pad +0x1ec | UiApplyStickPreset writes STICK_INERTIA |
| 0x1d3ba0 | 0x1d3470 | UIStoreOptions | video_mode made, not read (no zVid); STICK_INERTIA; SelectedControllerConfig 1 Default, 2 Reverse, 3 Config4, 4 Goldeneye, else Default (CCtrlrConfigs::SelectConfig), then UpdateSystemTuners | the same |
| 0x1d3f50 | 0x1d37c0 | UISwitchProgressiveVideo | NTSC / DTV set videoMode without a test | the same |
| 0x1d4750 | 0x1d3fd0 | UIFlushMenuHistory | 40 command arguments | the same |
| 0x1d5a90 | 0x1d5310 | UICheckJoinMP | with none joined, after the valve, CZNetGame `m_join_checked` = 1 (0x1d5b14) | the same |
| 0x1d5db0 | 0x1d5620 | UISwitchMenu | no LOAD_SCREEN / MENU_SCREEN switches (CGameMenu::SwitchMenu does them, zUI) | both deleted |
| 0x1d61a0 | 0x1d5a60 | UISetMission | a string UI variable of the argument's name gives the database; RestartBackgroundMPEG(0) only when HaltBackgroundMPEG answered that it ended a movie | the same |
| 0x1d6470 | 0x1d5ce0 | CMenuStack::FlushHistory | 40 | the same |
| 0x1d70f0 | 0x1d6790 | _SaveSavedGame | sceScfGetLocalTimefromRTC after the read; rank = permanent valve "GameComplete" (at most 9); "%-3s%d%d/%d/20%.2d %.2d:%.2d:%.2d" (database, rank, month, day, year, hour, minute, second, each decoded from BCD) | the same (UiFromBcd) |
| 0x1d77d0 | 0x1d6d70 | OnListSavedGames | a saved slot: number, description + 4 (date and time), the rank's title by description[3] - '0' (jump table: Ensign .. Vice Admiral, else Admiral), the mission number (char[3] "00", strncpy 3 of GetMissionNumber(description)); an empty one "--/--/---- --:--:--", "X", "XX" | the same |
| 0x1d84e0 | 0x1d71d0 | ExecuteChooseEquipment | answers whether any character took the item | the same |
| 0x1d87d0 | 0x1d74b0 | ChooseEquipmentForCharacter | returns bool (1 after a change); each equipment item one slot (no DOUBLE_AMMO_LOAD 0xbc / SATCHEL_CHARGE 0x98 weighting) | the same |

The global-flag loads (`flags.py`) and the compare operands (`cmps.py`) of every deviating pair:
all differences are the ones above (the network statics and HCnf gone, the list 0x580500 and the
argument reads new; m_pNetGame 0x4d4e04 -> 0x4d4e14; CMenuStack's moved members; theMemCard
+0x20 / +0x24 read in ChPort / ChSlot; zVid's reads gone from UIStoreOptions and
UISwitchProgressiveVideo; the constants 301 -> 171, 20 -> 40, == 1.0 -> <= 0, the new 255, 13, 10,
-15, 8 and the controller ids 1 .. 4). ChooseEquipmentForCharacter's `sltiu 3 / 9` are the
release's unrolled count loop.

## New functions (release address order; none in `approved-names.tsv`, all names guesses from the sheets)

| release | name | what | where |
|---|---|---|---|
| 0x1d1050 | `UIRefreshGameListInfo` (row 267) | theLobby.RefreshGameInfo(the command node's 2D object) | before GetMenuStack |
| 0x1d10f0 | `UICheckTeamStatus` (row 268) | 1, unless a client not the session master has m_net_team 0 (CZNetGame +0xa0): then m_join_collision = 1, answer 0 | before it |
| 0x1d1840 | `UIFadeAllSounds` (row 269) | CSndInstance::FadeSounds | after UIStopAllSounds |
| 0x1d21d0 | `UIClearUIVar` (row 270) | the named UI variable emptied by type (list, "", 0) | before UIAbortLoad |
| 0x1d2450 | `UIPruneUIVarSpaces` (row 271) | a string UI variable's leading / trailing spaces dropped (768-byte copy) | after UIGetLadderInfo |
| 0x1d2ab0 | `UIGetClanMessages` (row 272) | theLobby.GetClanMessages(true) | after UISendClanMessage |
| 0x1d2ae0 | `UIGetUsagePolicy` (row 273) | theLobby.GetUsagePolicy() | before it |
| 0x1d2d20 | `UIBackgroundMPEG` (row 274) | ON RestartBackgroundMPEG(0), OFF Halt, else RestartBackgroundMPEG(name) | after UIVagStreaming |
| 0x1d2e00 | `UIAutoAim` (row 275) | ON / OFF set _AutoAim (seal_env.cpp) | after UIVagStreaming |
| 0x1d32d0 | `UIPlayMPEGNoFade` (row 276) | UIPlayMPEG with SetMovie(name, false), its own flag 0x48d444 / guard 0x48d448 | after UIPlayMPEG |
| 0x1d36b0 | `UIMC_Changed` (row 277) | `j CheckCard` with true | after UIMC_Uninit |
| 0x1d69c0 | CWrappedText's constructor (row 278) | out-of-line copy of zui.h's inline constructor; no source of its own (mark only) | before GetPopUp |
| 0x1d7490 | `OnUpdateMpFinalStatsUiVars` (row 27) | TickMpStats() | after OnSetTtySpeedFactor |
| 0x1d7a30 | `GetMissionNumber` (row 28) | "m6 " .. "m16" (strncasecmp 3) -> "01" .. "12", else "UU" | before OnListSavedGames |
| 0x1d7db0 | `OnDoAllSelCharsHaveWeapon` (row 279) | the comma list of weapons into a byte vector; true when every selected character carries one of them | after OnCloseAndSwitch |
| 0x1d80b0 | `CWeaponListReader::Next` (row 280; the class name a guess too) | past spaces and commas, the word up to the next comma | before it |
| 0x1d8170, 0x1d91e0, 0x1d95b0, 0x1d9620, 0x1d9740 | compressed_pair ctor, vector insert, swap, ~__vector_deleter, destroy of the EQUIP_ITEM vector (rows 281, 283, 284, 30, 285) | compiler-made template instances; marks only | at the file's start / after OnCloseAndSwitch |
| 0x1d82b0 | `OnCleanupMissionMemory` (row 29) | CCharacterType::CleanupTemporary | after ExecuteChooseEquipment |
| 0x1d82d0 | `OnChooseDefaultEquipmentOnly` (row 282) | the original type's equipment back, keeping the chosen primary and secondary | after ExecuteChooseEquipment |

The UI command table (0x44a2b0 (release), 162 commands, was 147): FadeAllSounds takes id 0x8f,
SysPostInit .. InvitePlayerToClanWithArg move up one (0x90 .. 0x94), PlayMPEGNoFade 0x95,
VagStreaming 0x96 (was 0x94), the other new commands 0x97 .. 0xa3; names by bytes, functions
through the map (`cmdtab.py`).

No function is removed.

## Statics and data

- New: the combination list 0x580500 (`s_netcnfList`), the mission table 0x44a280 / 0x44a2a4
  (`s_mpMissions`, a guess; 0x44a280 has no row), UIPlayMPEGNoFade's flag and guard 0x48d444 /
  0x48d448, OnListSavedGames' "00" 0x48c828 (one 3-byte object; 0x48c82a is its third byte), and the new strings (each named in its
  function's mark: 0x463948 .. 0x463978, 0x463990, 0x4639a0 (the file's one ""), 0x4639b0,
  0x463a20, 0x463a60, 0x463a70, 0x463c90 .. 0x463cc8, 0x463fe0, 0x464030 .. 0x4640b0, 0x4640f0,
  0x464110 .. 0x4641d0). 0x44c4b0 is CNetCnf::m_path, zNetwork's object (defined in zNetCnf.cpp),
  named in UINetCnfOpen's mark because the map lists it under this file.
- Deviating: UICommandTable, g_MenuStack (3652 bytes), "STICK_INERTIA" 0x463c18, "X" / "XX"
  0x4640c8 / 0x4640d0, __vt__12CPopUpDialog 0x48af00 (marks at GetPopUp and ~CPopUpDialog); the
  others are size-only.
- Removed: HCnf, pDevInfo, pIFCInfo (definitions deleted, fences kept), the commands' ticking$ /
  init$ statics (marks under their fences), and the strings of the removed bodies (named in the
  marks of UINetSaveCombo, GetIFCInfo, GetDevInfo, UpdateIFCVars, SaveIfc, AddDev,
  GetInterfaceList, CnfGetDispNames, UISwitchMenu, _SaveSavedGame, OnListSavedGames).

## Exact pairs edited

None. The 124 exact rows' strings and tables are equal by bytes.

## Port

- `port/compat/include/eznetcnf.h`: the list types and ezNetCnfGetCount,
  GetCombinationList, GetDefault, SetDefault, GetNetcnfifData (release 0x431b88 .. 0x431ed0).
  `port/compat/eznetcnf_offline.c`: offline answers: GetCount 0, GetCombinationList an empty
  list and 0 (the release's unbound -1 would make UINetCnfOpen report a read error and wait), so
  UINetCnfOpen takes its "no configurations" path and SaveCombo / SelectCombo / CurrCombo find
  nothing; GetDefault as the release's (NULL for an empty list); SetDefault and GetNetcnfifData -1
  (unbound, unreachable with an empty list).
- `port/compat/include/libscf.h`, `port/compat/libscf_offline.c` (new): sceScfGetLocalTimefromRTC,
  which the release's _SaveSavedGame newly calls; offline the clock is left as read (no system
  configuration), 0.
- `port/compat/libmc.c` untouched; no memory card command formats.

## Touched outside the module

- `src/Apps/FTS/state/st_mpexit.cpp` (checked): TickMpStats stands outside the unnamed namespace
  (port comment) so zanim_menu.cpp's OnUpdateMpFinalStatsUiVars can call it; no mark.
- `src/Apps/FTS/state/st_menu.cpp`, `src/gamez/zFTS/fts_state.h` (checked; exact pairs):
  CMenuState::HaltBackgroundMPEG answers the menu's bool, RestartBackgroundMPEG(const char *)
  passes the name on (its waiting comment named zanim_menu.cpp).
- `src/gamez/zUI/zui.cpp`, `src/gamez/zGame/zgame.h` (checked; exact pair 0x39d890):
  CGameMenu::HaltBackgroundMPEG answers whether it ended a movie (both executables do).
- The waiting lines of `stage4-Apps-FTS-state.md`, `stage4-zFTS.md` (two), `stage4-zNetwork.md`,
  `stage4-zNetwork-b.md` (two), `stage4-zSound.md`, `stage4-zUI-b.md`, `stage4-zUtil.md`,
  `stage4-zInput.md`: marked done.

## Other modules must follow

- **gamez/zFTS**: 0x1d10f0's CZNetGame +0xa0 is `m_net_team` (UIIsTerrorist reads it there).

## Behaviour risks for stage 5

- The command ids changed from 0x8f on: anims of the prototype's data that store ids (binary UI
  commands) run the wrong command (SysPostInit's 0x8f is FadeAllSounds now); the port needs the
  release's archives (part A: ZAnim version 33).
- UIStoreOptions now selects the button configuration by SelectedControllerConfig: a design that
  never sets that valve gets "Default" at every store; it no longer changes the video mode.
- LOAD_SCREEN / MENU_SCREEN go through the menu queue and CGameMenu::SwitchMenu's delay.
- UIGameStatePopCommand now also switches to the menu state and sets the default menu.
- Saved-game descriptions: the release's format (rank digit, time); a prototype save lists with a
  wrong rank and date. Offline the time is the clock's own (no time zone).
- The network configuration screens see no configurations offline; DeleteAll, SaveIfc, SaveDev,
  AddCombo, AddIfc and AddDev answer 0, so a design waiting on them never goes on (as the release).
- STICK_INERTIA: designs that show STICK_ACCELERATION see nothing.

## Corrected on the way, not release changes

- CGameMenu::HaltBackgroundMPEG and CMenuState::HaltBackgroundMPEG answer a bool in both
  executables (the port had void; the release's UISetMission reads it).

## Doubts

- 0x44a280 (the mission table) has no data-map row; only its last word 0x44a2a4 does.
- Every new name is a guess (none in `approved-names.tsv`), and so are the ezNetCnf type and
  member names and the class name CWeaponListReader.
- UICheckTeamStatus, UINetCnfCurrCombo, UIRebootIOP, UIPruneUIVarSpaces carry flagged port guards
  where the release would fault or read out of bounds.

## Verification

- `python tools/release/srcmarks.py --check gamez/zAnim`: ok (the whole module). `--all`: every
  module ok but Apps/FTS/hud (being worked).
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`,
  `progress audit --strict`: pass.
- Port (pinned toolchain): see the report (the sweep's only failures are Apps/FTS/hud's, worked at
  the same time).

## From the second agent's check (2026-12-04)

- Two new literals have no data-map row: "GameComplete" 0x463fd0 (13 bytes; _SaveSavedGame, now
  named in its mark) and " " 0x463f50 (2 bytes; UISwitchMenu's fallback for an empty history,
  NULL in the prototype: every use sits behind an empty() test, so it is dead and the source
  needs no change).
- The map also has no row for 0x44a280 (40 bytes, `s_mpMissions`; 0x44a2a4 is its last word) and
  for "00" 0x48c828 (it lists 0x48c82a); the owner it gives 0x44c4b0 (CNetCnf::m_path) is wrong:
  that is `src/gamez/zNetwork/zNetCnf.cpp`. The data lane cannot settle new objects or owners
  yet (a tool follow-up).
- Sizes the map leaves open: UICommandTable 1956 (163 x 12 with the terminator), g_MenuStack
  3652, "STICK_INERTIA" 0x463c18 14.
- The random pick in UIAdvanceMPMission is no stage-5 risk: the release's rand (0x4281d8) is the
  31-bit generator, so 0..8 holds in both.
- The whole sweep is 243 of 243 and the link is clean at the check.
