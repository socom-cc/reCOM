# Stage 4: Apps/FTS/game (SOCOM 2 prototype)

Files: `src/Apps/FTS/game/`: `orders.cpp`, `orders.h`, `reco_ver2.cpp` (was `reco.cpp`), `reco_ver2.h` (new), `headset.cpp`, `thezoom.cpp`,
`thezoom.h` (new), `database.cpp`, `rating.cpp`, `rating.h` (new), `beachball.cpp`.
Map rows: 50 deviating, 33 new, 75 removed, 20 exact. Written 2026-12-24.

Second agent (2026-12-24): no fault in the module. `thezoom.cpp`, `rating.cpp` and `headset.cpp` read whole beside the target, `reco_ver2.cpp` and `database.cpp` in most. The rename lost no fence and no mark. With other seeds than the author's
`CRating::Compute` differs in 2 of 400 cases and `CRatingTeam::Update` in 1 of 120, by the last bit of a rating: the game's double-precision library rounds otherwise than our toolchain's. The night vision's zoom range, which
`thezoom.cpp` compares for equality, was one bit low in `seal.cpp`; it is 0x3f8147ae since zFTS part 2.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then compared by an emulated R5900 (see Checks).
Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**`orders.cpp` holds no code of its own any more.** SOCOM 1's menu is gone; its place is taken by `hud/ordersmenu*.cpp` (`stage4-hud.md`, part 3).
The 24 rows left are functions of zTwoD's classes and of the library's list, inline in their headers here. No function of the old menu lives
on under another name: the instructions of the new ones were compared by what they do, not one is SOCOM 1's.

**`reco_ver2.cpp`: one object** (`CReco`, 0x6081a0, 56 bytes) in the place of SOCOM 1's file-level words. The language, context and word files
stand in a folder by language ("run/reco//enu/enu3004b.lng"); the words come from `RL<n>.wr8`, else `.wrd`. `recoGrabMemory` is called by `main`,
`recoInit2` and `recoUnInit` by the HUD, outside a network game. What is recognised goes word by word to `OrdersMenu::OnRecoCmd` (was one phrase
with three numbers). The level is a fraction. The thresholds cannot be changed any more, no word is switched off.

**`headset.cpp`:** the headset remembers the line it played last and who spoke it (`GetLastSound`, 0x34b3f0), for the menu's "say again" and "nice one";
`ftsResetHeadset` (0x34c360) forgets it when a mission closes (state 4). Streams at 22050 Hz (was 11025). The lgAud library gets the game's memory.

**`thezoom.cpp`: the lens effects are anims.** Nine of them ("to_nvg_lens_fx" and so on, `LoadLensEffects` 0x4b4b40) take the place of the tints that
the kit set. `SetLensEffect` (0x4b4a10) starts one, `SuspendLensEffects` and `ResumeLensEffects` stop them for the menus, one bit for each caller.
`SeeFarther` moves the far plane for scopes and is called off by `RestoreSeeFarther`. The first person has a zoom of its own, 1.01.
`ResetZoom` (0x4b58e0) is new.

**`database.cpp`:** a fourth character set (`CHARSETCUSTOMNS`); `LoadWorld` opens the mission's motions (`zBoneOpenMission` with "run/sp/" or "run/mp/")
and `UnloadTheWorld` closes them; the universe is locked right after the load; the specular map goes with the light map; `FreeTickLights` (0x4afda0).

**`rating.cpp`** (new): the players' rating after a network game. Each team has an average; the expected score follows Elo's formula (a difference of
400 is ten to one), the players share it by their score as the best man. Its only caller, `GetNewRating` (0x4e53c0), is the exit state's.

## Guesses

- Names: `CReco`'s members, `theReco`, `g_apszRecoFolders` and `g_apszRecoFiles` as they stand in the file, `HeadsetLastSound`, the enumerators of
  `LENS_EFFECT`, the lens effects' variables in `thezoom.cpp`, the members of the three classes of the rating; the headers `thezoom.h`, `rating.h`,
  `reco_ver2.h`.
- Helpers of our own, for what the target has inline several times: `FindLine` (headset), the search of an anim (`thezoom.cpp`).

## Quirks of the target kept in the source

- `recoInit2` never starts the engine: it tests a flag that it sets itself at the end. `recoTick` is empty. So nothing listens, whatever the menu asks.
- `recoPrintResult` puts the words into two buffers of 2000 bytes without a test, and reads the hardware timer (0x4f7f60) for nothing.
- `ResumeLensEffects` flips its bit instead of clearing it: resuming without having suspended suspends.
- Nothing in the executable sets the night vision flag while the lens anims are on.
- The rating's `m_rounds`, `m_factor`, `m_share`, `m_new_rating` and `m_weights` are set by no constructor; the caller or `Compute` writes them before they are read.
- `CAppCamera` is built with the camera alone; its memory is not cleared.
- `recoGrabMemory` says whether a language was loaded; its caller in `main` (0x180dc0) drops the answer, ours gives none. `headset_audio_up` (0x5598e8) is written only.

For the port only (`SOCOM_PORT`): without the lens anims (SOCOM 1's data) `LoadLensEffects` switches them off and the tints of SOCOM 1 stay, set by a zoom step and
once after a pause; a specular map that is missing is skipped.

## Where the source stands apart from the map

- **The rename.** The map gives the live functions to `reco_ver2.cpp` (the user's decision of 2026-12-19) and the removed ones and one row of data
  (0x608170) to `reco.cpp`. The file is renamed with all its fences; `srcmarks.py` knows it (`RENAMED`). The tracker still names the old path.
- The map calls `soundname$1360`, `sound_mod$1363` and `m_oldview` removed; they live at 0x5c6fd0, 0x5589cc and 0x558bd0.
- 0x549348 is new in the function map and deviating in the data map: the string "reco_ver2.cpp".
- Rows of other modules' objects: twelve words of `CTexManager::TexPhase`, `CVisual`'s light map and the two environment maps; `theOrdersMenu`'s
  state and path (0x6073e0, 0x6073e4) in `reco_ver2.cpp`.
- `CSealCtrlAi::aiDeployList` is taken out: only the old menu read it.

## Touched outside

Without a mark; behaviour as before unless said.

- `Apps/FTS/main.cpp`, `state/st_core.cpp`, `state/st_load.cpp`: the recognition's calls with the object; `recoInit` is out of `st_load.cpp`, `CHUD::Init` does it.
- `gamez/zFTS`: `zfts.h` (the headset), `fts_mission.cpp` (`Headset::ftsResetHeadset`, `LoadLensEffects`, `UnloadLensEffects`, `OrdersMenu::Init`: four
  interims ended), `fts_action.cpp` (`GetUIString` and `GetVUIString` into a string are out).
- `gamez/zSeal`: `seal.cpp` (`ResetPlayerView`: `SetLensEffect(LENS_NONE)`), `seal_ai.cpp`, `zseal.h` (the list above).
- `port/compat`: `gsapi` and `lgaud`, for the changed calls. Both stay offline: nothing listens, no headset is found.

## Settled for other modules

zBone (`zBoneOpenMission`, `zBoneCloseMission`), zSound (the headset's rate, its last line and state 4, `ActExecCueScaryMusic`), zCamera (`ResetZoom` is written, its two calls are not),
zFTS (`OrdersMenu::Init`, the lens effects, `ftsResetHeadset`, the two string functions), zSeal (`UpdateTurretScope` has its caller; `aiDeployList`; the old names of orders).

## Owed by other parts

- The lens effects of the menus. All functions stand in `thezoom.cpp`, declared in `thezoom.h`: `HasLensAnims` (0x4b4950, the byte 0x558bdc), `SetLensEffect` (0x4b4a10), `SuspendLensEffects` (0x4b4960),
  `ResumeLensEffects` (0x4b49d0), `SeeFarther` (0x4b5580), `RestoreSeeFarther` (0x4b56e0), `SetLensEffectInstance` (0x4b4940), `ResetZoom` (0x4b58e0). Who calls them, each with its bit:
  - `SwitchMapToFullScreen` (0x4cb5d0, part 1), for a player: `if (!HasLensAnims()) Apply_LensEffects(false, NULL)`, `SuspendLensEffects(4)`, `SeeFarther(false, 0.0f)`, then `m_applyLensTint` and the heartbeat.
  - `SwitchToCompassMap` (0x4cb320, part 1): only if `!HasLensAnims()` the night block: with night vision the tint and `SetLensEffect(3)`, with a farther zoom the tint and `SetLensEffect(4)`. Behind it always
    `ResumeLensEffects(4)`, `RestoreSeeFarther()`.
  - `OpenPauseMenu` (0x4c60c4 to 0x4c60ec), for a player, and `ClosePauseMenu` (0x4c65d4), part 4: the same with bit 2. `PlayCamera` (0x4e9010) and `CleanupCamera` (0x4e92d8, 0x4e930c), part 4, with bit 1.
  `ResumeLensEffects` turns its bit over: one call without a `SuspendLensEffects` before it takes the effects off for good. So each pair goes in together. Until then an effect stays on behind the menu and the map.
- `ResetZoom`: `CHUD::ReInit_Init` (0x4be630) and `~CHUD` (0x4bea78), part 1.
- `SetLensEffectInstance(NULL)`: `CMPExitState::UnInit` (0x4e36f0), and the rating: `GetNewRating` (0x4e53c0), both `st_mpexit.cpp`.
- `mpconfig.rdr` is still read, for `st_load.cpp`.
- `CZSealBody`'s own body in first person (`seal.cpp`, two interims): no zoom step of the target's `HandleNewZoom` touches it, so they stay for whoever
  finds what hides it.

## SOCOM 2's data

The nine lens anims, `run/reco/<language>/`, the motions `run/sp|mp/<mission>/motion_s.zar`, HS in the sounds' ST blocks. Without them: SOCOM 1's tints, no
recognition (as before in the port), SOCOM 1's motions, no line on the headset.

## Checks

- `srcmarks.py --check Apps/FTS/game`: ok in the release's lane; in SOCOM 2's four findings, the two local words of `hud_actionbitmap.cpp` (interim, HUD part 2). The module's row waits for them.
- An emulated R5900 (untracked), the target's instructions against our compiled source, raw words, no tolerance, about 6100 cases, 0 different; answers, calls with their arguments, the objects and the file-level words are compared.
  - `thezoom.cpp`: 13 functions, 3 to 600 cases, all zoom states, no camera, no player, the lens anims present, missing in part and switched off; NaN and negative planes.
  - `database.cpp`: 5 functions, `LoadWorld` 240 cases: ten names of worlds and none, archives that are missing, libraries for every phase, textures without a handle.
  - `rating.cpp`: 8 functions, up to four teams, equal ids, no players, a team without a victory.
  - `headset.cpp`: 22 functions, 3 to 200 cases. Not reached: `ConnectedTick` 0x34bc28 and `DisconnectedTick` 0x34bd40 to 0x34bd4c (a headset in a network game), `DeQueue`'s list of lines to skip (the target never ends there;
    no caller gives one), `Queue` with no free place.
  - `reco_ver2.cpp`: 14 functions, 3 to 300 cases, with the text on the console. Not reached: the start of the engine in `recoInit2`, which the target never does.
  - The constructors of the headset, the rating and `CReco` on memory filled with two patterns.
- A fault found by the controls and corrected: `recoUnInit` answered with the engine's last word; the target's answer is not that, and nobody asks for it.
- Controls: about 2600 single instructions altered. The holes they showed (the tints' words, the seal's other bits, the words after the first in `cbrecoResult`) were closed and run again without a difference. Not noticed, and why:
  - memory that is freed; `end()` of a list; stack slots; the answers of constructors; zeros into the vectors' reserve
  - stores that a later one repeats: `LoadLensEffects`' nine zeros (0x4b4b50 to 0x4b4b94, and the nine after them), the headset's state that is set already (0x34b988, 0x34bc60, 0x34bcac), the flags of `CReco` one after another
  - objects of which one exists (`ZAnim`, `theArchive`), given to a stand-in
  - `lq` drops the low bits of its address (0x4b5630); the fourth word of the two tints (0x4b539c, 0x4b548c): `Apply_LensEffects` reads three
  - calls whose answer is dropped (`fabsf`, 0x4f7b3c, 0x4f7bc4); `headset_audio_up`, written only; an empty mask
- Stand-ins on both sides, so not tested: `Apply_LensEffects`, `NVG_Enabled`, `Binocs_Enabled`, `SetCurReticule`, `ZoomIn`, `ZoomOut`, `CZAnim::Stop` and `Activate`, `GetAnim`, `SetZoom`, `SetViewMode`, `SetMidClip`, the camera's `Update`, the thermal scopes' functions,
  `GetZoomLevel`, `GetZoomIncrement`, `GetMenuState`; `CSaveLoad`, `CZAR`, `CGSTexBuffer`, `CWorld`'s functions, `CAppCamera`'s constructor and destructor, `zBoneOpenMission` and `zBoneCloseMission`; `pow`; all of `lgAud`, `snd_DoExternCall`, the streams of
  `CSnd` and `CSndInstance`, `vagReadOffset`, `sprintf`; all of `gsapi`, `CFileIO`, `OnRecoCmd`, `printf`. The hardware timer (0x10000800) reads 0.
- Not run in PCSX2 or on a console.

## Open points

- The tracker knows nothing of the rename to `reco_ver2.cpp`.
- Whether SOCOM 1's data should get lens anims of its own in the port, or keep the tints as now.
