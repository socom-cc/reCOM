# Stage 2: the module Apps/FTS/state, list a (2026-12-14)

List `Apps/FTS/state`, list a, made with
`python tools/release/compare.py --lane apache-proto --lists Apps/FTS/state` (sheet with
`--sheet Apps/FTS/state --list a`) at HEAD e78eaa5d. The pairing is the lane's map
(`compare.py --lane apache-proto`, see `comparison-start.md`). Checked by `apache-proto-check-g19`,
who did not write the tool. List a holds the whole module: `st_core.cpp`, `st_exit.cpp`,
`st_menu.cpp`, `st_load.cpp`, `st_mpexit.cpp`, `st_shutdown.cpp` and `st_reboot.cpp`. Rows as the map
has them for these owner files:

| list | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| Apps/FTS/state a | 16 (2 in the uncertain list) | 58 (41 `below-line`, all in the uncertain list) | 2 | 43 (2 of them without an owner) | 31 | 119 uncertain, 15 sampled of 56 |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g19/`
(some copied from check-g13 and adapted):

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- **vtables** were read slot by slot with their RTTI names, for all eight state classes, the four menus
  and the six `zdb::CNode` family classes; every constructor was checked for the vtable it stores;
- **call places**: for each pair, every paired caller's two call lists were aligned with the pair
  masked, to see whether SOCOM 1's call falls on the same call place;
- **static initialisers**: each initialiser's objects open its file's block in `.bss`, and the blocks
  follow the code order, so the code that uses a block names the file (the hud checker uses the same
  method);
- **member-pointer constants** (`{0, -1, fn}` entries passed to `__ptmf_scall`) were joined by the
  call place that passes them;
- strings such as "st_core.cpp" in the debug allocator calls (`_memalign`, `_free`, `_strdup`).

Ghidra was not needed. Every committed pair of the module (76) was cross-checked, not only the
sample.

## What changed between SOCOM 1 and SOCOM 2

- **No game state is new or gone.** The eight state classes (`CCoreState`, `CCinematicState`,
  `CExitState`, `CMenuState`, `CLoadState`, `CMPExitState`, `CShutdownState`, `CRebootState`) and the
  menus `CExitMenu`, `CLoadMenu`, `CMPExitMenu`, `CMenuStateMenu` all keep their vtables and slots.
  - `CGameState` has a **new virtual at +0x28** (default 0x180ec0, empty). `CCoreState` (0x4b2110)
    and `CMenuState` (0x4b8940) override it with chat handlers: 0x4b2110 builds
    sender + ": " + message for `C2DMessage_Q::Add_Message`, 0x4b8940 handles
    `MediusChatFwdMessage`s (`BriefingRoomDB::FindRoom`, "[Message too long]", `CUIVariable::Set`).
    Proposed name `OnChatMessage` (guess).
  - The menus override the new `CGameMenu` slot +0x14 with `return 0` (0x4b79a0, 0x4b9e20, 0x4e5f20),
    as zUI-a found for the other menus.
  - The state objects are now built by the new `COurGame` constructor 0x180650; in SOCOM 1
    `__sinit_main.cpp` (0x481300) built them. That is why every state constructor scores low.
- **st_load: the E3 configuration is gone.** `CLoadState::Init` no longer parses `CE3Config`, `Tick`
  no longer looks up `CE3MissionPlayers` in the `map<CSaferStr, CE3MissionPlayers>`, and `UnInit` and
  the destructor no longer destroy the map. All 17 E3 and map functions are removed. The tool paired
  three of them with `CVehicle` code that happens to sit where st_load's map code sat in SOCOM 1:
  0x3e66b0 is `~CVehicle` and 0x3e6f10, 0x3e6f20, 0x3e6f40 are `CVehicle` vtable slots (vtable
  0x555690, RTTI "CVehicle"; the zVehicle note says the same).
- **st_core: subtitles for cinematics.** `CCinematicState::SetMovie` (0x4b3120) now takes
  `(name, bool, _zrdr*)`, reads a subtitle block (FILENAME, SCALE, POS, COLOR, SPACING, WIDTH,
  LEFT/CENTER/RIGHT_JUSTIFIED, SUBTITLES, PRINT) into an 8-byte `{float time, word}` vector and moves
  its flag from +0x20 to +0x28. The vector brings its template code (0x4b3550..0x4b35b0 and the
  unplaced 0x4b3690..0x4b48c0), and st_core's static initialiser registers its destructor 0x4b48c0.
  `CCoreState::Load` split its thread start out (0x4b12f0), and the clean-up 0x4b12b0 frees a `$gp`
  buffer allocated in st_core.cpp.
- **st_exit: the round statistics were split.** `SetRoundStatUiVars` (0x4b6120) keeps its call place
  and its ending (StatOverallPct, TimeInGame; "000:00:00" was "00:00:00"), and its sections became
  helpers: objectives 0x4b7440, stealth 0x4b7160 (scoring_alarm, radio, camera), accuracy and kills
  0x4b6d20, teamwork 0x4b66f0, and 0x4b5f20. The objective-camera check of `CExitState::Init` is
  out of line (0x4b77a0). `CEntityItr` gained two helpers (0x4b5db0, 0x4b5e50) between `GetSeal` and
  `Advance`.
- **st_menu.** `ActionItem::GetEvent` is inlined into `CMenuState::RunEventAnim`; `OnPop` now calls
  `RunEventAnim`. 0x4b79b0 (new) serves the new `SuspendMenuInput` UI command.
- **st_mpexit: the leaderboard shrank from six columns to three.** SOCOM 1's initialiser copies six
  `CSealStats` member pointers (`GetKills`, `GetHeadShots`, `GetHitPct`, `GetTimesWasHit`,
  `GetRescues`, `GetBasesDestroyed`); SOCOM 2's copies three new 16-bit getters: 0x4e5ee0 (+0x3c, the
  score), 0x4e5ed0 (+0xc) and 0x4e5ec0 (+0x12, deaths). `CSealStats`' counters are 16-bit now, and
  `CompareSeals` sorts by the score, then by +0xc, then by name (SOCOM 1: score, then name).
  `TickMpStats` keeps its entry, but its body moved to 0x4e56d0, which `CMPExitState::Tick` also calls.
- **st_shutdown and st_reboot now sit together**, right after hud_scorepopup's code (0x4ed460..0x4ed6d8;
  in SOCOM 1 they were apart). `CShutdownState::Init` still loads "cdrom0:\NTGUI.ELF;1" and gained a
  `host0:` path built in a new static buffer 0x606990; `CRebootState::Init` loads
  "cdrom0:\SCUS_973.68;1" where SOCOM 1 loaded "cdrom0:\SCUS_971.34;1".

## The 0.70 line

The pairs of the uncertain list (deviating and unsure), every one checked:

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 13 | 12 | 1 (0x54f2d0 at 0.258, the vehicle unit's initialiser paired with `__sinit_st_load.cpp`) |
| 0.30 to 0.50 | 14 (1 unsure) | 14 | 0 |
| 0.50 to 0.70 | 15 | 11 | 4 (0x3e66b0 at 0.667, 0x3e6f10 and 0x3e6f40 at 0.500: `CVehicle` code; 0x4ed5d0 at 0.657: `CRebootState::Init`) |
| 0.70 and above, sampled | 4 | 4 | 0 |
| 0.70 and above, all (cross-check) | 18 (1 unsure) | 18 | 0 |
| exact pairs in the uncertain list | 2 | 0 | 2 (0x48f1a0, 0x48f1c0) |

Low similarity measured the compiler change, the new constructor caller and split bodies, not
identity: the lowest right pairs are `CEntityItr::Advance` at 0.127 (list helpers inlined) and
`TickMpStats` at 0.167 (its body moved to 0x4e56d0). The vtables settle 27 of the 42 pairs by slot
or stored vtable.

The tool's errors are all of one kind: a function paired by position or bytes where SOCOM 2 put
other code.

- The three `CVehicle` rows sit where st_load's map code sat; the vtable 0x555690 names them.
- 0x4ed5d0 sits in `CRebootState`'s vtable at +0x10, so it is `CRebootState::Init` (SOCOM 1 0x43d480,
  listed as removed); `CShutdownState::Init` is the unplaced 0x4ed480.
- The two exact pairs are 8-byte library stubs with the same bytes as `CShutdownState::UnInit` and
  `Tick`; the real ones are the unplaced 0x4ed460 and 0x4ed470 (slots +0x1c and +0x14 of
  `CShutdownState`'s vtable 0x5574a0).
- 0x54f2d0 builds a vector the vehicle code uses; st_load's initialiser is the unplaced 0x550930.

## Checked rows

Every uncertain row of the list has its verdict and reason in [Settled pairs](#settled-pairs), except
the two in [Still unsure](#still-unsure) (0x481640) and 0x33c1f0, which zUI-a already settled
(`CGameMenu::PrepControls` with 0x3ebfb0). Confirmed pairs give the vtable slot, the stored vtable,
the call places that agree, the member-pointer table or the data block that settles them.

"Missed pair" marks a new row that pairs with a SOCOM 1 function. A wrong pair is written as a `new`
line for its SOCOM 2 side plus a `removed` line, or the line of the real pair, for its SOCOM 1 side.

The sampled deviating rows (15), all confirmed: 0x4b13d0, 0x4b1450, 0x4b1e10, 0x4b2c10, 0x4b35c0,
0x4b5cd0, 0x4b5ea0, 0x4b81e0, 0x4b84b0, 0x4b90e0, 0x4e3420, 0x4e42b0, 0x4e4300, 0x4ed530, 0x551b70.

The block also settles rows outside the list that settle rows of this list:

- 0x4ed460, 0x4ed470, 0x4ed480 (`CShutdownState::UnInit`, `Tick`, `Init`) and 0x550930
  (`__sinit_st_load.cpp`), the real partners of wrong pairs;
- 0x28b050, `CZSealBody::GetRoundStats` (SOCOM 1 0x3fcb90, listed as removed);
- 0x4b9e20, `CLoadMenu`'s override of the new `CGameMenu` slot, unplaced, after
  `CLoadMenu::GetReaderFileName`.

The cross-check (76 committed pairs: callers, callees and data words through the map) found 38 that
agree, 38 that partly agree (callers or callees missing on one side, as expected after the splits and
inlining above), and none that differ. It did not catch the seven wrong pairs; the vtables and the
static-initialiser data order did.

## Settled pairs

```
release	prototype	basis	checker	date	owner	flags
0x1bb760	0x17d2f0	__vector_pod<unsigned>::reserve: the same 6 calls in order; 51 of 63 SOCOM 1 call places agree (24 at the same place, 27 in the same changed block); SOCOM 2 emits it among ai_mapio.cpp's functions	apache-proto-check-g19	2026-12-14		
0x1d9840	0x17c660	zdb::CNode::SetActive: slot +0x38 of all six CNode family vtables (CNode, CCamera, CCell, CLensFlare, CModel, CWorld); SOCOM 1 +0x34, shifted by the new slot +0x2c 0x25b240; SOCOM 2 emits it before zanim_cmd_tick.cpp's functions	apache-proto-check-g19	2026-12-14		
0x28b050	0x3fcb90	CZSealBody::GetRoundStats: missed pair; SetMpStatUiVars passes its member pointers (0x513220, 0x513230) where SOCOM 1 passes GetRoundStats' (0x44c440, 0x44c450); returns a0+0x5ac (SOCOM 1 +0x4d0); SOCOM 2 emits it among CSealStats' functions	apache-proto-check-g19	2026-12-14		
0x3e66b0	new	~CVehicle: slot +8 of the CVehicle vtable 0x555690 (RTTI "CVehicle"); stores that vtable, calls ~CEntity, then delete; not st_load's E3 map destructor 0x39adc0	apache-proto-check-g19	2026-12-14		
0x3e6710	new	CVehicle motion code called by CVehicle's Tick slot 0x3e6f50 (calls 0x3e6c30); not st_load code	apache-proto-check-g19	2026-12-14		
0x3e6c30	new	helper of the CVehicle motion code 0x3e6710; not st_load code	apache-proto-check-g19	2026-12-14		
0x3e6df0	new	called by CVehicle's PreTick slot 0x3e6fc0; not st_load code	apache-proto-check-g19	2026-12-14		
0x3e6f10	new	CVehicle vtable slot +0x28, empty; not st_load's compressed_pair::first 0x39c020	apache-proto-check-g19	2026-12-14		
0x3e6f20	new	CVehicle vtable slot +0x10 (CTurret's GetPosW slot): copies +0x1a0..+0x1a8 to +0x1c; not st_load code	apache-proto-check-g19	2026-12-14		
0x3e6f40	new	CVehicle vtable slot +0x20, empty; not st_load's compressed_pair::first 0x39c030	apache-proto-check-g19	2026-12-14		
0x48f1a0	new	empty library stub (jr ra; nop), one of eight 8-byte stubs 0x48f188..0x48f1d0 before the voice codec's analys_ 0x48f1d8; caller 0x454980 (network library); not CShutdownState::UnInit, which is 0x4ed460	apache-proto-check-g19	2026-12-14		
0x48f1a8	new	library stub returning -1 in the same run 0x48f188..0x48f1d0; no reference found; not st_shutdown.cpp code	apache-proto-check-g19	2026-12-14		
0x48f1b0	new	empty library stub in the same run 0x48f188..0x48f1d0; no reference found; not st_shutdown.cpp code	apache-proto-check-g19	2026-12-14		
0x48f1b8	new	empty library stub in the same run 0x48f188..0x48f1d0; no reference found; not st_shutdown.cpp code	apache-proto-check-g19	2026-12-14		
0x48f1c0	new	library stub returning 0 in the same run; caller 0x454308 (network library); not CShutdownState::Tick, which is 0x4ed470	apache-proto-check-g19	2026-12-14		
0x4b11f0	0x17c010	CCoreState::Load: CLoadState::Tick calls it twice on both sides; its thread start moved out to 0x4b12f0	apache-proto-check-g19	2026-12-14		
0x4b12b0	new	CCoreState load clean-up: sets +0xb0 to -1, frees the $gp buffer -0x5c34 (_free cites "st_core.cpp", line 1868) and clears it; only caller CLoadState::UnInit, after Unload	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_core.cpp	
0x4b12f0	new	CCoreState::Load's thread start, out of line: _memalign of the stack (cites "st_core.cpp"), CreateThread, StartThread with LoadThreadEntry 0x4b13d0; only caller Load 0x4b11f0	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_core.cpp	
0x4b13d0	0x17c160	sampled; LoadThreadEntry: the thread entry Load starts (SOCOM 2 through 0x4b12f0); 5 of 6 calls common	apache-proto-check-g19	2026-12-14		
0x4b1450	0x17c1f0	sampled; CCoreState::UnInit: slot +0x1c of the CCoreState vtable (0x556930, SOCOM 1 0x4891a0)	apache-proto-check-g19	2026-12-14		
0x4b14f0	0x17c270	CCoreState::Tick: slot +0x14 of the CCoreState vtable	apache-proto-check-g19	2026-12-14		
0x4b1e10	0x17ca20	sampled; ~CCoreState: slot +8 of the CCoreState vtable	apache-proto-check-g19	2026-12-14		
0x4b1f20	0x17cae0	CCoreState constructor: stores the CCoreState vtable 0x556930 (SOCOM 1 0x4891a0) and "CoreState"; now called by the COurGame constructor 0x180650 instead of __sinit_main.cpp	apache-proto-check-g19	2026-12-14		
0x4b2110	new	CCoreState override of the new CGameState slot +0x28 (default 0x180ec0, empty): sender + ": " + message to C2DMessage_Q::Add_Message; proposed name CCoreState::OnChatMessage	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_core.cpp	guess
0x4b21c0	0x17ccf0	CCinematicState::UnInit: slot +0x1c of the CCinematicState vtable (0x556960, SOCOM 1 0x4891d0)	apache-proto-check-g19	2026-12-14		
0x4b2430	new	frees the subtitle vector by swapping it with an empty one, then its destructor 0x4b43e0; only caller CCinematicState::UnInit	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_core.cpp	
0x4b24d0	new	8-byte tail call to the subtitle vector's clear 0x4b43d0; only caller CCinematicState::UnInit	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_core.cpp	
0x4b24e0	0x17ce40	CCinematicState::Tick: slot +0x14 of the CCinematicState vtable	apache-proto-check-g19	2026-12-14		
0x4b2c10	0x17cfc0	sampled; CCinematicState::Init: slot +0x10 of the CCinematicState vtable	apache-proto-check-g19	2026-12-14		
0x4b3120	0x17d1d0	CCinematicState::SetMovie: missed pair; UIPlayMPEG and UIPlayMPEGNoFade call it at SOCOM 1's places, at SetMovie's code place; the same _free/_strdup of +0xc; now (name, bool, _zrdr*), reads a subtitle block (FILENAME ... SUBTITLES, PRINT), the bool moved from +0x20 to +0x28	apache-proto-check-g19	2026-12-14		
0x4b3550	new	subtitle vector end(); only caller SetMovie 0x4b3120	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_core.cpp	
0x4b3570	new	subtitle vector begin(); only caller SetMovie 0x4b3120	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_core.cpp	
0x4b3580	new	subtitle vector insert of one entry (calls 0x4b3e00); only caller SetMovie 0x4b3120	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_core.cpp	
0x4b35a0	new	subtitle entry constructor (float time, word); only caller SetMovie 0x4b3120	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_core.cpp	
0x4b35b0	new	8-byte tail call to the subtitle vector's reserve 0x4b4250; only caller SetMovie 0x4b3120	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_core.cpp	
0x4b35c0	0x17d240	sampled; ~CCinematicState: slot +8 of the CCinematicState vtable	apache-proto-check-g19	2026-12-14		
0x4b5b20	0x33b370	CExitState::Init: slot +0x10 of the CExitState vtable (0x556990, SOCOM 1 0x48a9d0)	apache-proto-check-g19	2026-12-14		
0x4b5cd0	0x33b600	sampled; CExitState constructor: stores the CExitState vtable 0x556990 (SOCOM 1 0x48a9d0) and "ExitState"; now called by the COurGame constructor 0x180650	apache-proto-check-g19	2026-12-14		
0x4b5db0	new	CEntityItr helper between GetSeal and Advance: tests the current seal (type 2) with 0x239e00 and returns a bool; callers CMPExitState::Init, SetStatLbUiVar, SetFinalTeamTotalsUiVar and the new MP exit helpers	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_exit.cpp	guess
0x4b5e50	new	CEntityItr helper: returns 1 when the current entity's type is 2 (a seal); callers CMPExitState::Init and UnInit and GetTeamMembers 0x4ecf80; proposed name CEntityItr::IsSeal	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_exit.cpp	guess
0x4b5ea0	0x33b710	sampled; CEntityItr::Advance: the same loop with the list helpers inlined; the same paired callers (CMPExitState::Init, SetStatLbUiVar, SetFinalTeamTotalsUiVar)	apache-proto-check-g19	2026-12-14		
0x4b5f20	new	section of the split SetRoundStatUiVars (ftsGetPlayer); only caller 0x4b6120	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_exit.cpp	
0x4b6120	0x33b7e0	SetRoundStatUiVars: missed pair; the same call place in CExitState::Init (between ReOpen_Unload1 and ReOpen_Unload2) and the same ending (StatOverallPct, TimeInGame); its sections moved to 0x4b5f20, 0x4b66f0, 0x4b6d20, 0x4b7160, 0x4b7440	apache-proto-check-g19	2026-12-14		
0x4b66f0	new	SetRoundStatUiVars section: teamwork statistics; only caller 0x4b6120	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_exit.cpp	
0x4b6d20	new	SetRoundStatUiVars section: accuracy and kills; only caller 0x4b6120	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_exit.cpp	
0x4b7160	new	SetRoundStatUiVars section: stealth (scoring_alarm, radio, camera); only caller 0x4b6120	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_exit.cpp	
0x4b7440	new	SetRoundStatUiVars section: objectives; only caller 0x4b6120	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_exit.cpp	
0x4b77a0	new	the objective-camera check of CExitState::Init, out of line (SOCOM 1 inlines the list loop at the start of Init); only caller Init	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_exit.cpp	
0x4b79a0	new	CExitMenu override of the new CGameMenu slot +0x14 (returns 0), right after CExitMenu::GetReaderFileName 0x4b7990	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_exit.cpp	
0x4b79b0	new	CMenuState method: stores f12 at +0x8f0 of the object at +8; only caller the new SuspendMenuInput UI command 0x1f2ae0, on the global 0x55a3b8 that RunEventAnim's callers use; just before st_menu.cpp's first function; proposed name CMenuState::SuspendMenuInput(float)	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_menu.cpp	guess
0x4b79f0	0x395020	CMenuState::RunEventAnim: the same callers (UINetCnfOpen, UILobbyEventHandler, the CMemCardIO functions); ActionItem::GetEvent is inlined into it	apache-proto-check-g19	2026-12-14		
0x4b81e0	0x395670	sampled; ~CMenuStateMenu: slot +8 of the CMenuStateMenu vtable (0x556a10, SOCOM 1 0x48aad0)	apache-proto-check-g19	2026-12-14		
0x4b8240	0x3956d0	CMenuState::OnPop: slot +0x24 of the CMenuState vtable (0x5569e0, SOCOM 1 0x48aaa0); calls RunEventAnim where SOCOM 1 calls GetEvent and CGameMenu::RunEventAnim	apache-proto-check-g19	2026-12-14		
0x4b82a0	0x395c60	CMenuState::Tick: slot +0x14 of the CMenuState vtable; 14 of 15 calls common	apache-proto-check-g19	2026-12-14		
0x4b84b0	0x395e10	sampled; CMenuState::Init: slot +0x10 of the CMenuState vtable	apache-proto-check-g19	2026-12-14		
0x4b8940	new	CMenuState override of the new CGameState slot +0x28: MediusChatFwdMessage vector, BriefingRoomDB::FindRoom, CRdrEditor, "[Message too long]", CUIVariable::Set; proposed name CMenuState::OnChatMessage	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_menu.cpp	guess
0x4b8e90	0x396330	IOPRebootHandler: CMenuState::Init loads its address on both sides; 15 of 15 calls common	apache-proto-check-g19	2026-12-14		
0x4b90e0	0x39aca0	sampled; CLoadState::AbortLoad: 2 of 2 SOCOM 1 call places agree (0x1f3900, CMission::_RecoverFromNetError)	apache-proto-check-g19	2026-12-14		
0x4b9120	0x39ace0	CLoadState::UnInit: slot +0x1c of the CLoadState vtable (0x556a30, SOCOM 1 0x48ab50); the E3 map destructor call is gone	apache-proto-check-g19	2026-12-14		
0x4b9230	0x39ae80	CLoadState::Tick: slot +0x14 of the CLoadState vtable; the E3 player lookup is gone	apache-proto-check-g19	2026-12-14		
0x4b99f0	0x39b750	CLoadState::Init: slot +0x10 of the CLoadState vtable; the E3 config parse is gone	apache-proto-check-g19	2026-12-14		
0x4b9cb0	0x39b990	~CLoadState: slot +8 of the CLoadState vtable	apache-proto-check-g19	2026-12-14		
0x4b9d90	0x39ba80	CLoadState constructor: stores the CLoadState vtable 0x556a30 (SOCOM 1 0x48ab50) and "LoadState"; now called by the COurGame constructor 0x180650	apache-proto-check-g19	2026-12-14		
0x4b9e20	new	CLoadMenu override of the new CGameMenu slot +0x14 (returns 0), right after CLoadMenu::GetReaderFileName 0x4b9e10	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_load.cpp	
0x4e3420	0x3fb7f0	sampled; CMPExitState::UnInit: slot +0x1c of the CMPExitState vtable (0x557140, SOCOM 1 0x48c2c0)	apache-proto-check-g19	2026-12-14		
0x4e37b0	0x3fb9d0	CMPExitState::Tick: slot +0x14 of the CMPExitState vtable	apache-proto-check-g19	2026-12-14		
0x4e3a80	0x3fbc50	CMPExitState::Init: slot +0x10 of the CMPExitState vtable; 25 of 27 calls common	apache-proto-check-g19	2026-12-14		
0x4e4200	0x3fc090	CMPExitState constructor: stores the CMPExitState vtable 0x557140 (SOCOM 1 0x48c2c0) and "MPExitState"; now called by the COurGame constructor 0x180650	apache-proto-check-g19	2026-12-14		
0x4e42b0	0x3fc170	sampled; TickMpStats: the entry OnUpdateMp 0x1faf70 calls on both sides; calls SetFinalTeamTotalsUiVar twice, as in SOCOM 1; the rest of its body moved to 0x4e56d0	apache-proto-check-g19	2026-12-14		
0x4e4300	0x3fc370	sampled; SetStatLbUiVar: SetMpStatUiVars calls it four times on both sides; SOCOM 2's CMPExitState::Tick calls it too	apache-proto-check-g19	2026-12-14		
0x4e4720	0x3fc610	SetMpStatUiVars: only caller CMPExitState::Init on both sides; passes the GetRoundStats and GetGameStats member pointers in the same order	apache-proto-check-g19	2026-12-14		
0x4e4c90	0x3fcae0	CNetClock::GetTimeInGameSec: missed pair; the member pointer (entry 0x513270) given to __ptmf_scall for "TimeInGame" where SOCOM 1 gives 0x3fcae0's; float-to-unsigned conversion inlined	apache-proto-check-g19	2026-12-14		
0x4e4d20	0x3fcb30	CNetClock::GetTimeInRoundSec: missed pair; the member pointer (entry 0x513260) given to __ptmf_scall for "TimeInRound" where SOCOM 1 gives 0x3fcb30's; float-to-unsigned conversion inlined	apache-proto-check-g19	2026-12-14		
0x4e4db0	new	CMPExitState::Init helper over the seal iterator (GetSeal, 0x4b5db0, Advance); only caller Init	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_mpexit.cpp	
0x4e5110	0x3fcb80	CZSealBody::GetGameStats: missed pair; SetMpStatUiVars passes its member pointers (0x513240, 0x513250) where SOCOM 1 passes GetGameStats' (0x44c460, 0x44c470); returns a0+0x564 (SOCOM 1 +0x47c)	apache-proto-check-g19	2026-12-14		
0x4e5120	new	CMPExitState::Init helper (ftsGetPlayer, 0x4485b0, 0x4483f0); only caller Init	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_mpexit.cpp	
0x4e53c0	new	CMPExitState::UnInit helper (seal iterator, 0x4f7ea0); only caller UnInit	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_mpexit.cpp	
0x4e56d0	new	TickMpStats' body, out of line; callers TickMpStats 0x4e42b0 and CMPExitState::Tick	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_mpexit.cpp	
0x4e5990	new	CMPExitState::Init helper: a CRdrEditor with eleven sprintf("%d") string nodes set into a UI variable; only caller Init	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_mpexit.cpp	
0x4e5bb0	0x3fcba0	SetFinalTeamTotalsUiVar: TickMpStats calls it twice on both sides; uses the GetHitPct member pointer (0x5131d0, SOCOM 1 0x44c430)	apache-proto-check-g19	2026-12-14		
0x4e5e30	0x3fce30	CSealStats::GetHitPct: missed pair; 100*x+0.5 on +0x44 (SOCOM 1 +0x28); its member pointer is the one SetFinalTeamTotalsUiVar uses (0x5131d0, SOCOM 1 0x44c430)	apache-proto-check-g19	2026-12-14		
0x4e5ec0	new	CSealStats getter of the 16-bit +0x12 (deaths: CSealStats::Death adds to it); the third leaderboard column, copied by __sinit_st_mpexit.cpp from 0x5131c0	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_mpexit.cpp	
0x4e5ed0	new	CSealStats getter of the 16-bit +0xc; the second leaderboard column (0x5131b0) and CompareSeals' second key	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_mpexit.cpp	
0x4e5ee0	new	CSealStats getter of the signed 16-bit +0x3c, the score (Kill, DeductKill, Rescue and Bomb add to it; CompareSeals sorts by it); the first leaderboard column (0x5131a0)	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_mpexit.cpp	
0x4e5f20	new	CMPExitMenu override of the new CGameMenu slot +0x14 (returns 0), after CMPExitMenu::GetReaderFileName 0x4e5ef0	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_mpexit.cpp	
0x4e5f30	0x3fcea0	sort<CZSealBody**, compare>: only caller SetStatLbUiVar on both sides; calls __sort132 and __selection_sort	apache-proto-check-g19	2026-12-14		
0x4e64c0	0x3fd240	__sort132<CZSealBody**, compare>: only caller sort on both sides; three indirect compare calls on both sides	apache-proto-check-g19	2026-12-14		
0x4e6680	0x3fd340	__selection_sort<CZSealBody**, compare>: only caller sort on both sides; one indirect compare call on both sides	apache-proto-check-g19	2026-12-14		
0x4ed460	0x432760	CShutdownState::UnInit: slot +0x1c of the CShutdownState vtable 0x5574a0 (SOCOM 1 0x48c5d0), which the constructor 0x4ed530 stores; the same 8 bytes; the tool's exact pair 0x48f1a0 is a library stub	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_shutdown.cpp	
0x4ed470	0x432770	CShutdownState::Tick: slot +0x14 of the CShutdownState vtable 0x5574a0; the same 8 bytes; the tool's exact pair 0x48f1c0 is a library stub	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_shutdown.cpp	
0x4ed480	0x432780	CShutdownState::Init: slot +0x10 of the CShutdownState vtable 0x5574a0; zSysShutdown, sceCdInit, sceSifExitCmd, then LoadExecPS2 of "cdrom0:\NTGUI.ELF;1" as in SOCOM 1; now also builds a host0: path in the buffer 0x606990	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_shutdown.cpp	
0x4ed530	0x432810	sampled; CShutdownState constructor: stores the CShutdownState vtable 0x5574a0 (SOCOM 1 0x48c5d0) and "ShutdownState"	apache-proto-check-g19	2026-12-14		
0x4ed5d0	0x43d480	CRebootState::Init: slot +0x10 of the CRebootState vtable (0x5574d0, SOCOM 1 0x48c600); LoadExecPS2 of "cdrom0:\SCUS_973.68;1" where SOCOM 1 loads "cdrom0:\SCUS_971.34;1"; the tool had it as CShutdownState::Init	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_reboot.cpp	
0x54f2d0	new	static initialiser of the new vehicle unit: builds the vector 0x5df990 (destructor 0x3e8ed0) that the vehicle code 0x3e7200, 0x3e77b0 and 0x3e79d0 uses; follows __sinit_veh_turret.cpp 0x54f170; not __sinit_st_load.cpp, which is 0x550930	apache-proto-check-g19	2026-12-14		
0x5507f0	0x485f20	__sinit_st_exit.cpp: nInit, wInit and a CSTable as in SOCOM 1; its data block 0x5fceb8-0x5fcef0 lies between 0x5507a0's (code 0x4b4a10) and st_menu's, as st_exit's code lies between theirs	apache-proto-check-g19	2026-12-14		
0x550880	0x4863f0	__sinit_st_menu.cpp: its data block 0x5fcf10-0x5fcf80 is used by CMenuState::Init, Tick and UnInit	apache-proto-check-g19	2026-12-14		
0x550930	0x4865b0	__sinit_st_load.cpp: missed pair; nInit, wInit and a CSTable as in SOCOM 1; its data block 0x5fcf88-0x5fcfd8 lies between st_menu's and hud_main's (0x5509c0), as st_load's code lies between theirs	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_load.cpp	
0x551b70	0x487ec0	sampled; __sinit_st_mpexit.cpp: copies the leaderboard column member pointers into the table SetStatLbUiVar and SetFinalTeamTotalsUiVar read (SOCOM 2 three from 0x5131a0, SOCOM 1 six from 0x44c3d0)	apache-proto-check-g19	2026-12-14		
removed	0x17ca10	compressed_pair<allocator<unsigned>,unsigned>::second: inlined; SOCOM 2 has no copy	apache-proto-check-g19	2026-12-14		
removed	0x33c190	list<CEntity*>::generic_iterator constructor: inlined; its only caller was SetRoundStatUiVars	apache-proto-check-g19	2026-12-14		
removed	0x33c1b0	CSealStats::NumPrimaryRoundsFired: only in SOCOM 1's round-stat member-pointer table (0x44c060); SOCOM 2 has no getter of the field (now 16-bit +0x2e)	apache-proto-check-g19	2026-12-14		
removed	0x33c1c0	CSealStats::GetKills: only in SOCOM 1's member-pointer tables (0x44c050, the leaderboard 0x44c3d8); SOCOM 2 has no getter of the kills field (now 16-bit +0x16)	apache-proto-check-g19	2026-12-14		
removed	0x395740	ActionItem::GetEvent: inlined into CMenuState::RunEventAnim 0x4b79f0; its only caller OnPop now calls RunEventAnim	apache-proto-check-g19	2026-12-14		
removed	0x39a330	CE3MissionPlayers::Parse: the E3 configuration is gone; its caller CE3Config::Parse is removed	apache-proto-check-g19	2026-12-14		
removed	0x39a7c0	CE3Config::Parse: CLoadState::Init 0x4b99f0 no longer parses the E3 configuration	apache-proto-check-g19	2026-12-14		
removed	0x39aac0	pair<CSaferStr,CE3MissionPlayers> destructor: E3 map code, gone with the E3 configuration	apache-proto-check-g19	2026-12-14		
removed	0x39ab60	CE3MissionPlayers copy constructor: E3 map code, gone with the E3 configuration	apache-proto-check-g19	2026-12-14		
removed	0x39ac20	~CE3MissionPlayers: E3 map code, gone with the E3 configuration	apache-proto-check-g19	2026-12-14		
removed	0x39adc0	E3 map tree destructor: CLoadState::UnInit and ~CLoadState no longer call it; the tool's 0x3e66b0 is ~CVehicle	apache-proto-check-g19	2026-12-14		
removed	0x39b6e0	CSaferStr::operator=(const char*): its only caller CLoadState::Tick lost the E3 block that used it	apache-proto-check-g19	2026-12-14		
removed	0x39bb30	E3 map find_or_insert: CLoadState::Tick no longer looks up E3 players	apache-proto-check-g19	2026-12-14		
removed	0x39bd90	E3 map tree destroy: E3 map code, gone with the E3 configuration	apache-proto-check-g19	2026-12-14		
removed	0x39c020	compressed_pair::first of the E3 map's node allocator: E3 map code; the tool's 0x3e6f10 is a CVehicle vtable slot	apache-proto-check-g19	2026-12-14		
removed	0x39c030	compressed_pair::first of the E3 map's pair allocator: E3 map code; the tool's 0x3e6f40 is a CVehicle vtable slot	apache-proto-check-g19	2026-12-14		
removed	0x39c040	E3 map insert_one: E3 map code, gone with the E3 configuration	apache-proto-check-g19	2026-12-14		
removed	0x39c1b0	E3 map tree constructor: E3 map code, gone with the E3 configuration	apache-proto-check-g19	2026-12-14		
removed	0x39c1d0	E3 map insert_node_at: E3 map code, gone with the E3 configuration	apache-proto-check-g19	2026-12-14		
removed	0x39c330	_EmptyMemberOpt<allocator<basic_string::CharArray>> copy constructor: callers the E3 insert_node_at and insert 0x3bb8d0; SOCOM 2's insert 0x4076d0 no longer calls it (inlined)	apache-proto-check-g19	2026-12-14		
removed	0x3fce00	CSealStats::GetBasesDestroyed: a SOCOM 1 leaderboard column (0x44c428); SOCOM 2's leaderboard has three columns with new getters	apache-proto-check-g19	2026-12-14		
removed	0x3fce10	CSealStats::GetRescues: a SOCOM 1 leaderboard column (0x44c418); SOCOM 2's leaderboard has three columns with new getters	apache-proto-check-g19	2026-12-14		
removed	0x3fce20	CSealStats::GetTimesWasHit: a SOCOM 1 leaderboard column (0x44c408); SOCOM 2's leaderboard has three columns with new getters	apache-proto-check-g19	2026-12-14		
removed	0x3fce60	CSealStats::GetHeadShots: a SOCOM 1 leaderboard column (0x44c3e8); SOCOM 2's leaderboard has three columns with new getters	apache-proto-check-g19	2026-12-14		
```

## New and removed

- **Really new (37 of the list's 43 new rows, plus 6 SOCOM 2 sides of wrong pairs and the unplaced
  0x4b9e20).**
  - The two chat handlers 0x4b2110, 0x4b8940 and the menu overrides 0x4b79a0, 0x4b9e20, 0x4e5f20.
  - Split-out code: 0x4b12f0, 0x4b12b0 (st_core); 0x4b5f20, 0x4b66f0, 0x4b6d20, 0x4b7160, 0x4b7440,
    0x4b77a0 (st_exit); 0x4e4db0, 0x4e5120, 0x4e53c0, 0x4e56d0, 0x4e5990 (st_mpexit).
  - The subtitle vector's code (0x4b2430, 0x4b24d0, 0x4b3550..0x4b35b0, and the unplaced
    0x4b3690..0x4b48c0), the `CEntityItr` helpers 0x4b5db0, 0x4b5e50, `SuspendMenuInput`'s 0x4b79b0, the
    three leaderboard getters 0x4e5ec0, 0x4e5ed0, 0x4e5ee0.
  - Not state code: the `CVehicle` rows 0x3e66b0, 0x3e6710, 0x3e6c30, 0x3e6df0, 0x3e6f10, 0x3e6f20,
    0x3e6f40, the vehicle unit's initialiser 0x54f2d0, and the library stubs 0x48f1a0..0x48f1c0.
- **Really removed (21 of the list's 31, plus 3 SOCOM 1 sides of wrong pairs: 0x39adc0, 0x39c020,
  0x39c030).**
  - The E3 configuration: 17 functions of `CE3Config`, `CE3MissionPlayers`, their map and
    `CSaferStr::operator=`.
  - Inlined: `compressed_pair::second` 0x17ca10, the `generic_iterator` constructor 0x33c190,
    `ActionItem::GetEvent` 0x395740, `_EmptyMemberOpt`'s copy constructor 0x39c330.
  - `CSealStats` getters without a SOCOM 2 use: 0x33c1b0, 0x33c1c0, 0x3fce00, 0x3fce10, 0x3fce20,
    0x3fce60.
- The other ten removed rows pair: 0x17d1d0, 0x33b7e0, 0x3fcae0, 0x3fcb30, 0x3fcb80, 0x3fcb90,
  0x3fce30, 0x43d480 (in the block), 0x33c1f0 (zUI-a) and 0x481640 (below).

## Still unsure

- **0x5506e0 is `__sinit_st_core.cpp` (SOCOM 1 0x481640), but hud-a has it as `new`.** Its body
  builds the `CSTable` first and then nInit and wInit, the order of SOCOM 1's `__sinit_st_core.cpp`
  (the other state initialisers build the `CSTable` last); its data block 0x5fcdd0-0x5fce38 is the one
  `CCinematicState::Init`, `Tick`, `UnInit` and the new `SetMovie` use; it also registers the subtitle
  vector 0x5fce30 with its destructor 0x4b48c0. The hud checker's line (`0x5506e0 new`, "static
  initialiser of the CCinematicState file") agrees on the file but not on the pair, so both rows are
  left out of the block. The line to use if the hud-a line `0x5506e0 new ...` is replaced:
  `0x5506e0	0x481640	__sinit_st_core.cpp: missed pair; CSTable first, then nInit and wInit, as SOCOM 1's; its data block 0x5fcdd0-0x5fce38 is used by CCinematicState::Init, Tick, UnInit and SetMovie; also registers the subtitle vector 0x5fce30 (destructor 0x4b48c0)	apache-proto-check-g19	2026-12-14	src/Apps/FTS/state/st_core.cpp	`.
- **The leaderboard getters.** 0x4e5ec0, 0x4e5ed0, 0x4e5ee0 are new and SOCOM 1's six column
  getters removed, because the columns changed (the score and the deaths had no SOCOM 1 column
  getter). What +0xc counts is not known.
- **Guessed names** (flag `guess`): `OnChatMessage` for the new `CGameState` slot (0x4b2110,
  0x4b8940), `CMenuState::SuspendMenuInput(float)` for 0x4b79b0 (named after the UI command that
  calls it), `CEntityItr::IsSeal` for 0x4b5e50; 0x4b5db0's test 0x239e00 is not identified.

## Open questions for the user

The owner column of the block carries the proposals for rows in the block; please confirm or move them.

- **0x4b3690..0x4b48c0** (unplaced, 8 rows: the subtitle vector's insert 0x4b3e00, reserve 0x4b4250,
  clear 0x4b43d0, destructor 0x4b43e0, sort 0x4b3690 with 0x4b4450 and 0x4b4700, and 0x4b48c0, the
  destructor st_core's initialiser registers): proposed `st_core.cpp`. They follow
  `~CCinematicState` 0x4b35c0; only `CCinematicState` code calls them. Not in the block (the list did
  not include them).
- **0x4b79a0** to `st_exit.cpp` and **0x4b79b0** to `st_menu.cpp` (the list gave them no owner):
  0x4b79a0 follows `CExitMenu::GetReaderFileName`; 0x4b79b0 is a `CMenuState` method right before
  `RestartBackgroundMPEG` 0x4b79d0, st_menu's first function in SOCOM 1.
- **0x4ed460..0x4ed5a8** to `st_shutdown.cpp` and **0x4ed5b0..0x4ed6d8** to `st_reboot.cpp`; the list
  had `CRebootState::Init` 0x4ed5d0 in st_shutdown.cpp.
- **Static initialisers**: 0x550930 to `st_load.cpp` (in the block); 0x5506e0 to `st_core.cpp` (above).
  The hud checker's 0x552780 and 0x5527e0 (iostream objects only, no owner) are probably
  `st_shutdown.cpp`'s and `st_reboot.cpp`'s: 0x552780's block 0x606968-0x606988 ends just before
  0x606990, the buffer `CShutdownState::Init` uses, and 0x5527e0's block starts at 0x606a90, 256
  bytes later; their code (0x4ed460, 0x4ed5b0) follows hud_scorepopup's, as their blocks follow
  hud_scorepopup's.
- **Not state code, owner left empty in the block**: the `CVehicle` rows 0x3e66b0..0x3e6f40 and the
  initialiser 0x54f2d0 belong with the new `CVehicle` code (the zVehicle note leaves that unit open);
  the stubs 0x48f1a0..0x48f1c0 belong to the library run 0x48f188..0x48f1d0 before the voice codec.
  The map still gives them `st_load.cpp` and `st_shutdown.cpp` as owner guesses, which should go.
- **Inline functions emitted elsewhere in SOCOM 2**: `reserve` 0x1bb760 (in ai_mapio.cpp's range),
  `CNode::SetActive` 0x1d9840 (before zanim_cmd_tick.cpp's functions) and `GetRoundStats` 0x28b050
  (among `CSealStats`' functions). Keep the SOCOM 1 owner (`st_core.cpp`, `st_mpexit.cpp`) or move to
  the unit that now emits them? The block leaves their owner empty.

## Findings outside this list

- **zVehicle.** 0x54f2d0 is the new vehicle unit's static initialiser (vector 0x5df990, destructor
  0x3e8ed0), after `__sinit_veh_turret.cpp` 0x54f170. The `CVehicle` rows the state list had are
  settled here as new without owner: 0x3e66b0 (destructor), 0x3e6f10, 0x3e6f20, 0x3e6f40 (slots +0x28,
  +0x10, +0x20), 0x3e6710 and 0x3e6c30 (motion, from the Tick slot), 0x3e6df0 (from PreTick).
- **zSeal.** `CSealStats` has 16-bit counters in SOCOM 2 and is 0x48 bytes (`GetGameStats` +0x564,
  `GetRoundStats` 0x28b050 +0x5ac; SOCOM 1 +0x47c and +0x4d0). Moved fields, by the mutators: head
  shots +0x0 (was +0x0), times hit +0x10 (+0x14), deaths +0x12 (+0x18), kills +0x16 (+0x10), bombs
  +0x1a (+0x20), rescues +0x1c (+0x24), score +0x3c (+0x48), hit percentage float +0x44 (+0x28),
  the MVP counter +0x3e. `DeductKill` writes its own +0x14 where SOCOM 1's changed the kills (+0x10).
  `CompareSeals` 0x4e5e60 (0.722) is right.
- **hud.** 0x5506e0 pairs with `__sinit_st_core.cpp` 0x481640 (see Still unsure); 0x552780 and
  0x5527e0 are probably st_shutdown's and st_reboot's initialisers. `GetTeamMembers` 0x4ecf80 calls
  the st_exit helper 0x4b5e50. 0x4b9e30..0x4b9ea0 (unplaced, called by `ChangeReticule` and 0x4d6a00)
  sit between st_load's last function and hud_main's `UpdateClockText` 0x4b9f00.
- **game (thezoom).** 0x4b4940..0x4b4b40 (unplaced; callers `HandleNewZoom`, `CZSealBody::OnDeath`,
  `CMission::OnMissionStart`, `CMPExitState::UnInit`) stand between st_core's template code and
  `CameraZoom::Tick` 0x4b4d50, with the data block of 0x5507a0: not st_core code; probably
  thezoom.cpp's or a new file's.
- **main.** The state constructors (and `CShutdownState`'s, `CRebootState`'s) are called by the new
  `COurGame` constructor 0x180650, where SOCOM 1's `__sinit_main.cpp` 0x481300 built them. `Reboot`
  0x4ed6e0 (unsure in main.cpp's list) follows `CRebootState`'s constructor directly.
- **Network and voice library.** The eight 8-byte stubs 0x48f188..0x48f1d0 are called from network
  code at 0x454258..0x454980 and 0x46d6b0; two of them have the same bytes as `CShutdownState::UnInit`
  and `Tick`, so byte matching will keep pairing them wrongly.
- **zAI, zAnim, zNode.** `__vector_pod<unsigned>::reserve` 0x1bb760 sits in ai_mapio.cpp's range and
  `CNode::SetActive` 0x1d9840 before zanim_cmd_tick.cpp's functions: these are inline template and
  class functions, not those files' own. The CNode family's new slot +0x2c (0x25b240) moves `IsCell`,
  `Read`, `SetActive` and the later slots by 4.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 16 (2 in the list) | 14 | 2 (0x48f1a0, 0x48f1c0: library stubs with the bytes of `CShutdownState::UnInit` and `Tick`) |
| deviating | 58 (41 `below-line` in the list, 15 sampled) | 53 | 5 (0x3e66b0, 0x3e6f10, 0x3e6f40: `CVehicle`; 0x4ed5d0: `CRebootState::Init`; 0x54f2d0: the vehicle initialiser) |
| unsure | 2 | 2 (0x4b11f0, 0x5507f0) | 0 |
| new | 43 | 37 | 6 missed pairs (`SetMovie`, `SetRoundStatUiVars`, `GetTimeInGameSec`, `GetTimeInRoundSec`, `GetGameStats`, `GetHitPct`); 7 more have a wrong owner guess (the four `CVehicle` rows, three library stubs) |
| removed | 31 | 21 | 10 pair (8 in the block, 0x33c1f0 by zUI-a, 0x481640 still unsure) |

- Sample: 15 sampled rows, all confirmed.
- What the tool missed most:
  - code that moved in: SOCOM 2 put `CVehicle` code where st_load's E3 map code was, and the tool
    paired by position; the vtable the function sits in settles it at once;
  - identical small bodies: the two 8-byte `CShutdownState` slots were paired with library stubs of
    the same bytes, and `CShutdownState::Init` with `CRebootState::Init` (the two differ only in the
    executable they load);
  - static initialisers with the same body: only the data block order told st_load's from the vehicle
    unit's;
  - split functions: when SOCOM 2 split a function (`SetRoundStatUiVars`, `SetMovie`) the tool called
    the original new, and paired the member-pointer getters only when their bodies stayed equal.
