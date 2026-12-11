# Stage 4: float constants audit (w41)

The port's GCC (15.2, `mips64r5900el-ps2-elf`) converts decimal float literals and folds float
expressions toward zero; the executables' compiler rounds to nearest (see
`docs/port/notes/float-constants.md`). This audit checked every function of `src/` that
`docs/release/function-map.tsv` pairs with the release or lists as new (exact, deviating, new),
against the RELEASE's float words, after stage 4 rewrote 40 modules. Out of scope (their own parts):
`seal_ai.cpp`, `seal_aistate.cpp`, `seal_airesponse.cpp`, `seal_aievent.cpp`, `seal_sensors.cpp`,
`seal_aifollow.cpp`, `seal_ailines.cpp`, `ai_target.cpp`, `seal_aiscan.cpp` (not scanned, not edited).
`seal_env.cpp`, `seal_body.cpp`, `seal_weapon.cpp`, `seal_control.cpp`, `seal_ctrl.cpp`,
`seal_command.cpp`, `seal_unit.cpp`, `seal_tasks.cpp` were scanned: no near miss in them.

## Method

Scratch: `build/release/stage4-w41/` (`cs.sh`, `scan.py`, `lits.py`, `data.py`, `spell.py`,
`readback.py`, `at.py`).

1. Every unit (243) compiled to assembly with the sweep's flags plus `-g1` (line table only; the
   constants are those of the sweep's objects).
2. GCC side, per function: the float words it loads (`.LC` pools and named data through `%lo`,
   whole tables through `addiu %lo`, `lui`/`li`/`ori` immediates; 8- and 16-byte loads give every
   word), each with its `.loc` line.
3. Release side, per function (objdump listing of `support/SCUS_971.34`): `lui` and `lui`/`ori`
   pairs (also across a branch delay slot), loads through `$gp` or `lui` from data, whole data
   objects whose address is formed (to the next data-map row, at most 1 KB).
4. Each GCC function is mapped to its release function by the region its lines fall in (the
   skeleton fence, its `release 0x...` mark, or a `release 0x...: new` mark; data fences are
   transparent). A near miss: a GCC word the release function does not have, with a release word
   1 or 2 apart. A second pass pools every word of the unit against every word of the unit's
   release functions (catches inlined code, compiler-made functions and statics read elsewhere).
   Doubles were compared as 8-byte values (float ulps and double ulps): none differ.
5. Source side: every float literal token of `src/` in scope whose toward-zero word differs from
   its nearest word (71 at the start), with the GCC word at its line and the release function's
   words (sees folded-away and dead literals the compiled pass cannot).
6. Static data: the 73 data objects of the units that hold float words, 52 paired by name with
   the data map, compared word by word with the release's bytes: no near miss (the 21 unpaired
   hold exact values or are switch tables of `seal_env.cpp`).
7. Repairs by the rule: the nine-significant-digit decimal rounded UP from the release word's
   exact value, the word in a comment; read back from the recompiled assembly (`readback.py`): 54
   sites at their line or in their function, 7 in the unit's assembly (4 statics; 3 loads the line
   table puts on a neighbouring line); the 3 sites GCC does not emit were compiled in a probe
   (`probe3.cpp`) and give the release's word. A rescan of the recompiled tree finds no near miss.

Compared: 234 units, 1159 GCC functions with float words against their release functions (4932
GCC word loads, 8877 release word loads), and 6457 release functions in the unit-level pass.

## Totals per module (literal tokens changed)

| module | sites |
|---|---|
| Apps/FTS/hud | 15 |
| Apps/FTS/state | 2 |
| gamez/zAI | 3 |
| gamez/zAnim | 3 |
| gamez/zCamera | 4 |
| gamez/zInput | 5 |
| gamez/zMPEG | 1 |
| gamez/zMath | 2 |
| gamez/zNode | 1 |
| gamez/zParticle | 4 |
| gamez/zSeal (seal.cpp, seal_kit.cpp) | 13 |
| gamez/zSound | 1 |
| gamez/zUI | 7 |
| gamez/zVehicle | 1 |
| gamez/zVideo | 2 |
| total | 64 |

Every other module: scanned, no near miss.

Kinds: 37 literals printed below the word's exact value (the comment already named the right
word; `0.000151f` among them); 20 short literals (`0.4f`, `0.99f`, `0.6f`, `0.85f`, `0.2f`, `204.8f`, `0.001f`,
`0.05f`, `0.025f`, `-0.1f`, `0.330000013f` without a comment); 6 of one value one ulp HIGH
(`1.44000006f` with the comment 0x3fb851eb: it is 0x3fb851ec under both roundings); 1 named
constant (`PI` in `zmath.h`: `3.141593f` gives 0x40490fdc under both roundings; the prototype
lane's note says 0x40490fdb, which is wrong; its one use, TickCameraWiggle, loads 0x40490fdb in
both executables). Static data among them: six function statics the release sets by code at
their guarded first use (`forest_density`, `nearPush`, `adren_incr3`, `slide_scale`,
`unused_scale`, `step`).

## Sites changed

Old / new port word: the word GCC built before / after; all new words equal the release's.

| file:line | function | old literal | new literal | port's old word | release word (address) |
|---|---|---|---|---|---|
| Apps/FTS/hud/hud_main.cpp:507 | CHUD::Init | 38.4000015f | 38.4000016f | 0x42199999 | 0x4219999a (0x3da9a8) |
| Apps/FTS/hud/hud_pausemenu.cpp:317, 321, 325, 333, 338, 342 | CZPauseTest::ReInit | 1.44000006f | 1.43999994f | 0x3fb851ec | 0x3fb851eb (0x3deebc, 0x3def28, 0x3def70) |
| Apps/FTS/hud/hud_pausemenu.cpp:488, 489 | CZPauseTest::HudTick | 6.28318548f | 6.28318549f | 0x40c90fda | 0x40c90fdb (0x3dec60) |
| Apps/FTS/hud/hud_pausemenu.cpp:502 | CZPauseTest::HudTick | 0.100000001f | 0.100000002f | 0x3dcccccc | 0x3dcccccd (0x3ded10) |
| Apps/FTS/hud/hud_scorepopup.cpp:813, 820, 827 | CTeamDisplay::AddRow | 0.719999969f | 0.71999997f | 0x3f3851ea | 0x3f3851eb (0x41febc, 0x41ff4c, 0x41ffc4) |
| Apps/FTS/hud/hud_scorepopup.cpp:859, 860 | CTeamDisplay::SetupTeam | 0.719999969f | 0.71999997f | 0x3f3851ea | 0x3f3851eb (0x41fba4, 0x41fbd8) |
| Apps/FTS/state/st_exit.cpp:215 | SetRoundStatUiVars | 0.449999988f | 0.449999989f | 0x3ee66665 | 0x3ee66666 (0x33bf38) |
| Apps/FTS/state/st_exit.cpp:216 | SetRoundStatUiVars | 0.100000001f | 0.100000002f | 0x3dcccccc | 0x3dcccccd (0x33bf6c) |
| gamez/zAI/ai_events.cpp:241, 242 | CAiEvent::Create | 0.100000001f | 0.100000002f (comment added at 242) | 0x3dcccccc | 0x3dcccccd (0x17eaf0) |
| gamez/zAI/ai_mapwalk.cpp:195 | _VisLineCallback (static forest_density) | 0.980000019f | 0.98000002f | 0x3f7ae147 | 0x3f7ae148 (0x1a9028) |
| gamez/zAnim/zanim_anim.cpp:2252 | CZAnim::GetSoundRef | -0.1f | -0.100000002f | 0xbdcccccc | 0xbdcccccd (0x1cb26c) |
| gamez/zAnim/zanim_menu.cpp:2573 | UIAdvanceMPMission | 4.65661287e-10f | 4.65661288e-10f | 0x2fffffff | 0x30000000 (0x1d2908) |
| gamez/zAnim/zanim_sequence.cpp:64 | ClampedAcos in GetFractionalRotations | 3.14159274f | 3.14159275f | 0x40490fda (folded: 0x3ffffffe) | 0x40490fdb (0x1de558, 0x1de604, 0x1de71c) |
| gamez/zCamera/camera.cpp:1578 | CAppCamera::GetTetherCamPoints | -2.51327419f | -2.5132742f | 0xc020d97b (not emitted) | 0xc020d97c (0x1ea4a4) |
| gamez/zCamera/zcam_update.cpp:184 | zdb::CCamera::Update (static nearPush) | 0.05f | 0.0500000008f | 0x3d4ccccc | 0x3d4ccccd (0x1e994c) |
| gamez/zCamera/zcam_update.cpp:235, 237 | zdb::CCamera::InitAltFog | 0.001f | 0.00100000005f (comment added at 237) | 0x3a83126e | 0x3a83126f (0x1e940c) |
| gamez/zInput/zin_main.cpp:228 | CPad::GetSensitivity | 0.714285731f | 0.714285732f | 0x3f36db6d | 0x3f36db6e (0x21f2d4) |
| gamez/zInput/zin_main.cpp:260 | CPad::SetPreset | 0.649999976f | 0.649999977f | 0x3f266665 | 0x3f266666 (0x21f154) |
| gamez/zInput/zin_main.cpp:269, 276 | CPad::SetPreset | 0.159999996f | 0.159999997f | 0x3e23d709 | 0x3e23d70a (0x21f1b0, 0x21f1f0) |
| gamez/zInput/zin_main.cpp:674 | CPad::Tick | 0.129999995f | 0.129999996f | 0x3e051eb7 | 0x3e051eb8 (0x21e668) |
| gamez/zMPEG/playpss.cpp:244 | tickPss | 0.000151f | 0.000151000001f | 0x391e55c0 | 0x391e55c1 (0x351b34) |
| gamez/zMath/zmath.h:55 | PI (TickCameraWiggle, camera.cpp:908) | 3.141593f | 3.14159275f (comment corrected) | 0x40490fdc | 0x40490fdb (0x1ebfc0) |
| gamez/zMath/zmath_matrix.cpp:244 | CMatrix::ToEuler | 1.57079637f | 1.57079638f | 0x3fc90fda | 0x3fc90fdb (0x225898) |
| gamez/zNode/node_saveload.cpp:377 | zdb::CSaveLoad::Load | 0.610865235f | 0.610865236f | 0x3f1c61a9 | 0x3f1c61aa (0x22d8bc) |
| gamez/zParticle/zparticle_buf.cpp:796, 797, 798 | Particle::SetLensTint | 0.330000013f | 0.330000014f (comment added) | 0x3ea8f5c2 | 0x3ea8f5c3 (0x239b28) |
| gamez/zParticle/zparticle_buf.cpp:799 | Particle::SetLensTint | 90.9090881f | 90.9090882f | 0x42b5d173 | 0x42b5d174 (0x239b38) |
| gamez/zSeal/seal.cpp:1863 | CZSealBody::Tick (static adren_incr3) | 0.0500000007f | 0.0500000008f | 0x3d4ccccc | 0x3d4ccccd (0x25b9c4) |
| gamez/zSeal/seal.cpp:2306, 2338 | CZSealBody::CollidePlayers | 0.0500000007f | 0.0500000008f | 0x3d4ccccc | 0x3d4ccccd (0x259ab8, 0x259c88) |
| gamez/zSeal/seal.cpp:2438 | CZSealBody::CollidePlayers (static slide_scale) | 0.949999988f | 0.949999989f | 0x3f733332 | 0x3f733333 (0x25a1cc) |
| gamez/zSeal/seal.cpp:3628 | CZSealBody::NormalizeToTerrain | 0.2f | 0.200000003f (comment added) | 0x3e4ccccc | 0x3e4ccccd (0x254794) |
| gamez/zSeal/seal_kit.cpp:1306, 1334 | CZKit::Fire | 3.0999999f | 3.09999991f | 0x40466665 | 0x40466666 (0x2bd324, 0x2bd390, 0x2bd5e0) |
| gamez/zSeal/seal_kit.cpp:1306 | CZKit::Fire | 5.0999999f | 5.09999991f | 0x40a33332 | 0x40a33333 (0x2bd318 / 0x2bd33c, a `lui` in a delay slot) |
| gamez/zSeal/seal_kit.cpp:1328 | CZKit::Fire | 1.60000002f | 1.60000003f | 0x3fcccccc | 0x3fcccccd (0x2bd5a0) |
| gamez/zSeal/seal_kit.cpp:2452 | CZKit::TickExplosives | 0.0500000007f | 0.0500000008f | 0x3d4ccccc | 0x3d4ccccd (0x2ba468) |
| gamez/zSeal/seal_kit.cpp:3217 | CZKit::SolveLobAim (static unused_scale) | 0.85f | 0.850000024f (comment added) | 0x3f599999 (not emitted: never read) | 0x3f59999a (0x2b7fe8) |
| gamez/zSeal/seal_kit.cpp:3219 | CZKit::SolveLobAim (static step) | 0.025f | 0.0250000004f (comment added) | 0x3ccccccc | 0x3ccccccd (0x2b801c) |
| gamez/zSeal/seal_kit.cpp:3443 | CZKit::HandleFireWeapon | 0.899999976f | 0.899999977f | 0x3f666665 | 0x3f666666 (0x2b7df0) |
| gamez/zSound/zsnd_csnd.cpp:1327 | CSnd::StreamSoundVolPan | 0.6f | 0.600000024f (comment added) | 0x3f199999 | 0x3f19999a (0x3035f0) |
| gamez/zUI/zui.cpp:591 | CGameMenu::Draw2dOnly | 0.99f | 0.99000001f | 0x3f7d70a3 | 0x3f7d70a4 (0x39f890) |
| gamez/zUI/zui.cpp:607 | CGameMenu::DrawForeplane | 0.99f | 0.99000001f | 0x3f7d70a3 | 0x3f7d70a4 (0x39f810) |
| gamez/zUI/zui_2d.cpp:2934, 2943 | CUIListBox::HandlePad | 0.4f | 0.400000006f (comment added) | 0x3ecccccc | 0x3ecccccd (0x3aa808, 0x3aa880) |
| gamez/zUI/zui_2d.cpp:3503, 3532 | CSliderBar::HandlePad | 0.4f | 0.400000006f (comment added) | 0x3ecccccc | 0x3ecccccd (0x3a81f4, 0x3a83f4) |
| gamez/zUI/zui_tuner.cpp:269 | InitSystemTuners | 0.85f | 0.850000024f (comment added) | 0x3f599999 | 0x3f59999a (0x3c1468) |
| gamez/zVehicle/veh_turret.cpp:715 | CTurret::Fire | 0.267948985f | 0.267948986f | 0x3e89309b | 0x3e89309c (0x3977b0) |
| gamez/zVideo/zvid_video.cpp:66, 74 | CVideo::Brightness | 204.8f | 204.800004f (comment added) | 0x434ccccc | 0x434ccccd (0x31ebdc) |

Run time in the release:
- `GetFractionalRotations` divides the clamped arc cosine by pi/2 at run time; GCC folds the
  clamped path's `pi / 1.5707964f` (it was 0x3ffffffe with the low pi). With pi at 0x40490fdb
  the fold is 2.0 exactly, the release's run-time quotient: the expression is kept.
- `TickCameraWiggle` computes `(2.0 * t) * pi` at run time; GCC loads PI's word too (read back at
  camera.cpp:908): the expression is kept.
- `SetRoundStatUiVars` weighs the four ratings at run time (each word loaded): kept.

## Sites left

- `zCharacter/zchar.h` 254-260 (`1.483f`, `0.349f` three times, `0.785f`): the CharacterDynamics
  defaults, the prototype lane's open lead (they differ from the inlined constructor by far more
  than ulps, and `dynamics.rdr` overwrites them); no paired function, not a rounding.
- `zSeal/seal_kit.cpp:2476` `57.29578f`: in a `SOCOM_PORT` trace (port-only).
- `11.487f` (seal_anim.cpp 648, 653, 655; seal_body.cpp 531; seal_env.cpp 2586) and `15.3f`
  (seal_body.cpp 531): truncation gives the release's own word; untouched.
- Integer immediates the pass shows as near words (STL size masks 0x3fffffff / 0x40000000, flag
  words, `1000000000`): not floats.
- `port/test-hooks/` (out of scope, not edited; the coordinator's lead shows `3.1415927f` in
  hook_actions (3), hook_combat, hook_events, hook_jump, hook_leftovers, hook_pickstance,
  hook_pickups, hook_shapes, hook_states, hook_wall, hook_win (two tokens per line in most),
  `6.2831853f` in hook_kit (2) and hook_wall, `3.14159265` in hook_lpc10.c (2)). `port/compat/`:
  nothing in the lead.

## Found on the way (not changed)

- `docs/port/notes/float-constants.md` ("Kept as they are") says `PI = 3.141593f` truncates to
  0x40490fdb; it gives 0x40490fdc under both roundings (fixed here in `zmath.h`).
- Settled by this audit: the ClampedAcos item of `open-doubts.md` (w38) and
  `stage4-zSeal-d.md`, and the `0.0500000007f` item of `stage4-zSeal-f1.md` (seal.cpp's other
  uses).
- `CAppCamera::GetTetherCamPoints`: GCC drops the dead-seal spin branch (as its mark says, the
  death camera has started by then); the literal was repaired anyway and checked by probe.

## Checks

- Sweep: `units total 243 ok 243 fail 0`. Link: `link: exit=0 undefined=0 multiple=0` (the
  first try failed in the library build on `seal_ai.cpp`, another worker's file in progress; the
  retry passed).
- `srcmarks.py --all`: every module ok but gamez/zAI (4 malformed marks in `zai.h`, another
  worker's uncommitted edit) and gamez/zSeal (799 findings of its unworked files); none from this
  audit's edits.
- `audit docblocks`, `audit source-trace`, `guard provider`: ok.

Second agent: `socom-release-stage4-check-k40`, 2026-12-05: no fault; every one of the 64 sites read from the release with its own decoder and from its own compile of the units (54 at their line, 7 in the unit's pool, 3 not emitted and proved by a probe), each new literal giving the release's word under both roundings; its own scan of all 234 units in scope finds no word 1 or 2 ulps from a release word, including the 64-bit immediates this audit's method could not see; the folds and run-time sites give the release's results; nothing but literals and comments changed: matches the release.

## From the second agent's check (2026-12-05)

- Method gap, no fault behind it: GCC often stores two adjacent float members as one 64-bit
  immediate (`li` / `ori` / `dsll` / `daddiu`, then `sd`); step 2 above lists only `lui` / `li` /
  `ori` and pool loads, so those words were invisible to this audit's rescan. The second agent
  decoded them: the one near word, in `zdb::CCamera::CCamera` (zcam_main.cpp:175-176, 0x3edaef20
  against the release's 0x3edaef21 at 0x1e8d34), is a dead store in the release, overwritten at
  0x1e8d9c by a run-time `448 * m_hfov / 640` that gives 0x3edaef20: right as it is.
- A real value fault left for its own pass (not rounding): the CharacterDynamics defaults in
  `src/gamez/zCharacter/zchar.h` 253-265. `__sinit_seal_dyn.cpp` holds the same 86 float words in
  both executables (release 0x4840b0, prototype 0x46ca00, an exact pair); the source's defaults are
  guessed values thousands of ulps away. The words: 0x3fbde44e (85 degrees) and its negative,
  0x3eb2b8c2 (20 degrees) and its negative, 0x3f490fdb (45), 0x3fc6d3f2 (89), 0x3e0efa35 (8),
  0xbe23d58e; by the rule: `1.48352981f`, `0.349065841f`, `0.785398186f`, `1.55334306f`,
  `0.13962634f`, `-0.159994334f`, once the member mapping is settled. Whether `dynamics.rdr`
  overwrites every default at run time is not known without a run.
- PI: the old `3.141593f` gave 0x40490fdc under both roundings; neither executable contains that
  word anywhere; the release uses 0x40490fdb in 25 functions. `docs/port/notes/float-constants.md`
  is corrected.
- The srcmarks counts under "Checks" were taken while another worker's edit was moving: at the
  commit every module passes but gamez/zSeal (in work).

## CharacterDynamics defaults (2026-12-10)

Done: `src/gamez/zCharacter/zchar.h`'s thirteen aim / look defaults (+0x54 .. +0x84) and
`m_DamageToNewtons` (+0x4, 120.0) now hold the words the static initialiser of seal_dyn.cpp stores
(release 0x4840b0, prototype 0x46ca00, the same in both), each read at its member's offset by the
second agent k52; the literals read back from the port compiler. `m_minEyelookPitch` is
0xbe7a35dd (-14 degrees), not the negative of the maximum. The members without a source default
(+0x88 .. +0x90, +0xc4 .. +0xd8, +0xf4 .. +0x1a8) are stored by the initialiser too: not written.
