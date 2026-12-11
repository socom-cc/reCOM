# Stage 4: gamez/zCharacter

Files: `src/gamez/zCharacter/char_type.cpp`, `zchar.h`. Map rows: 45 exact, 20 deviating, 3 new
(`notes/small-3.md`). Worker `socom-release-stage4-w7`, 2026-11-28.
Second agent: `socom-release-stage4-check-k9`, 2026-11-28: matches the release.

Method: both executables' instructions side by side (the objdump listings of the comparison,
`build/release/check-zArchive`; word diffs for the 16 equal-length rows), every callee and data
address mapped through `function-map.tsv` and `data-map.tsv`; the sound names read from both
switch tables (0x4509d0; 0x4688d0 (release)), the allocator line tags from every `_strdup` /
`_free` call in the module's range. Addresses without a tag are the prototype's.

## The change behind most rows

The release has one more character sound: `CHRSND_PLAYER_DOWN`, the new 57, between
`CHRSND_TEAMMATE_DOWN` (56) and `CHRSND_DAMAGE` (57, now 58); the old 57-65 are 58-66. Both sound
arrays of CCharacterType grow by one entry, and every member after them moves by 8 bytes. Most
of the 20 deviating rows (the map's `imm-only` ones) are only those offsets, the bounds 66 -> 67
and the allocators' line tags.

## Layouts

### CCharacterType (764 bytes, 772 in the release)

Proven by `operator new(772)` in Create (0x24df8c (release)) and Open (0x24e89c (release)), the
constructor and destructor (67 CSaferStr built and destroyed), and every member access.

| prototype | release | member | evidence |
|---|---|---|---|
| +0x14 `CSaferStr[66]` | +0x14 `CSaferStr[67]` | `m_arrSoundNames` | constructor `li t0,67` (0x24d38c (release)), destructor `li a3,67` (0x24d344 (release)), the copy loop `sltiu 67` (0x24da98 (release)) |
| +0x11c `CSnd*[66]` | +0x120 `CSnd*[67]` | `m_sounds` | AcquireSoundHandles `sw v0,288` (0x24bbdc (release)); memset of 268 bytes in Release (0x24c2c0) and the constructor (0x24d5d0 (release)), were 264 |
| +0x224 .. +0x2fb | +0x22c .. +0x303 | `m_LODs` and every later member (`m_anim_sets`, `m_texture_asset`, `m_model`, `m_gear`, `m_weapons`, `m_strength`, `m_recovery_factor`, `m_controller_id`, `m_istemporary`, `m_aiParams`, `m_healthParams`, `MultiplayerMessages`) | +8 in every paired method (`changed-layouts.tsv`): CreateLODs `lw 564` (0x24c300), Acquire `sw 584` (0x24c454), DeleteTemporaryCharType `lbu 624` (0x24df1c), InitMultiplayerMessages `addiu 760` (0x24b84c (release)), ... |

`zchar.h`: the two arrays and `m_LODs` carry `release:` marks; the members after `m_LODs` follow
by declaration order.

### CSnd (zSound)

One new virtual: slot +0x2c of the CSnd table (0x48a4a0 (release), 9 slots -> 10), whose base
body (0x24bcf0 (release)) the release places in this module's text. Declared in `zsnd.h` after
the class's fenced region; defined in `char_type.cpp` (see New). CSnd's data layout (its byte at
+0x24, 72 bytes) is zSound's.

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x24bd80 | 0x248190 | `GetCharacterSoundTypeString` | the switch has 67 cases (`sltiu 67`, table 0x4688d0 (release)); case 57 is the new string `CHRSND_PLAYER_DOWN` (0x468130 (release)) | the 67-name table |
| 0x24bd00 | 0x248110 | `GetCharacterSoundType` | `slti 67` (was 66) | the bound |
| 0x24bb80 | 0x247fc0 | `CCharacterType::AcquireSoundHandles` | 67 sounds; type 2 stored at CSnd +0x24 (was +0x20); then, for `i - 57 < 4` or `i == 56` (56-60), the new virtual slot +0x2c (was: 57-59 stored type 3 directly); the fallbacks are sounds 58 (`MALE_DAMAGE`) and 59 (`DEATH_SOUNDS`), were 57 and 58, each followed by the same virtual (was a store of 3) | as the release: `EnableDialog()` (renamed by zSound to the user's name, row 41) |
| 0x24b770 | 0x247bb0 | `CCharacterType::ClearMultiplayerMessageSounds` | `sw zero,16` (0x24b79c (release)): word +0x10 of each message, was `sw zero,4`; MultiplayerMessages +8 | `m_words[4] = 0` (was `m_words[1]`) |
| 0x24b5f0 | 0x247a70 | `CCharacterType::PlayAt` | `slti 67`; `m_sounds` at +0x120 | the bound |
| 0x24d380 | 0x249790 | `CCharacterType::CCharacterType` | 67 names built and copied; offsets +8; `_strdup` tags 817 / 836 / 837 / 838 (were 765 / 784 / 785 / 786); the AI-parameter copy is scheduled differently (the same stores) | the bound, the literal tags |
| 0x24d160 | 0x249570 | `CCharacterType::~CCharacterType` | `_free` tags 870 / 875 / 876 / 877 (were 818 / 823 / 824 / 825); 67 names destroyed; offsets +8 | the literal tags |
| 0x24c5b0 | 0x2489c0 | `CCharacterType::Parse` | offsets +8; tags 1486 (the pooled anim-set name), 1021 / 126 (model, its name helper), 1033 / 1034 (texture `_free` / `_strdup`); were 1433, 969 / 93, 981 / 982 | the literal tags |
| 0x24e0b0 | 0x24a4c0 | `CCharacterType::Open` | `operator new(772)`; the gear's tags 349 / 351 and the helper's 126 (were 316 / 318, 93) | the literal tags |
| 0x24df50 | 0x24a360 | `CCharacterType::Create` | `operator new(772)` | source unchanged |
| 0x24df10 | 0x24a320 | `DeleteTemporaryCharType` | `lbu 624` (was 616) | source unchanged |
| 0x24c1e0 | 0x2485f0 | `CCharacterType::Release` | memset 268 (was 264); offsets +8 | source unchanged |
| 0x24c150 | 0x248560 | `CCharacterType::CreateInstance` | `m_model` +0x248 (was +0x240) | source unchanged |
| 0x24c2e0 | 0x2486f0 | `CCharacterType::CreateLODs` | `m_LODs` +8 | source unchanged |
| 0x24c430 | 0x248840 | `CCharacterType::Acquire` | `m_model`, `m_gear` +8 | source unchanged |
| 0x24b7f0 | 0x247c30 | `CCharacterType::InitMultiplayerMessages` | MultiplayerMessages +8 | source unchanged |
| 0x24e990 | 0x24ada0 | `CCharacterType::UnPack` | `m_weapons` +8 | source unchanged |
| 0x24ea90 | 0x24aea0 | `CCharacterType::KorusGetPackedWeapons` | `m_weapons` +8 | source unchanged |
| 0x24b320 | 0x2477a0 | `CCharacterType::GetWeaponByIndex` | `m_weapons` +8 | source unchanged |
| 0x24efd0 | 0x1da930 | `list_imp<PCv>::do_assign` | calls `init` where it called `alloc` (`small-3.md`) | no fence (an MSL instance; its annotation is zArchive's) |

Sure: all twenty; the equal-length rows by word diff, the other three read whole.

The allocator tags: the source called the `zstrdup` / `zfree` macros (the port's own
`__FILE__` / `__LINE__`); the fifteen calls whose release numbers differ now pass the literal
`"char_type.cpp"` and the release's line, the prototype's in a comment, as zValve's constructor
does. `ModelNameOf` (the inline helper of line 93, 126 in the release) the same.

## New

| release | name | what it does | source |
|---|---|---|---|
| 0x24b6c0 | `CCharacterType::GetSound(CHARACTER_SOUND) const` (guess: the name, `new-function-names-2.md` row 289, not decided) | the argument sign-extended from 8 bits; `m_sounds[i]` for 0..66, else NULL. Callers CSealCtrlAi::OnStunDamage (0x273efc, 0x273fa8 (release)) | between ClearMultiplayerMessageSounds and PlayAt (descending file order) |
| 0x24bcf0 | `CSnd::EnableDialog()` (name: the user's decision, row 41; was the provisional `SetDialogMode`, renamed when zSound was worked) | `sb 3` at CSnd +0x24, which is `m_type` in the release (LoadCSnd 0x304260 (release): the prototype's three stores to +0x20 are stores to +0x24, and `m_soundmode` moved from +0x1f to +0x23, as found by the second agent): the body sets `m_type = SND_DEATH_DAMAGE`; `EnableDialog` is the user's name (row 41), and the mark says so. A CSnd virtual (slot +0x2c); CSndGroup's override 0x307350 (release) passes it to every member | written in `char_type.cpp` (the release's text order: between AcquireSoundHandles and GetCharacterSoundType), declared in `zsnd.h` |
| 0x24edd0 | `CCharacterType::ResetAll()` static (guess: the name, `new-function-names-2.md` row 290, not decided; a loose one: the body resets the shared gear cache) | walks `m_gear_list` (0x51e910 (release); the name sheet says `m_char_list`, which is only the inner walk): every gear entry gets `m_model = NULL`, `m_ref_count = 0` (all of them, not only those in use); at the first entry still referenced an empty walk over `m_char_list` (0x24ee3c..0x24ee6c (release)), kept as a loop. Caller CMission::Close 0x1f9aa0 (release), after CleanupTemporary | between remove_if and FindGear: first in the file's functions |

## Statics and data

| release | prototype | object | what changed | where marked |
|---|---|---|---|---|
| 0x468130 | - | the string `"CHRSND_PLAYER_DOWN"` | new | GetCharacterSoundTypeString's mark |
| 0x4688d0 | 0x4509d0 | GetCharacterSoundTypeString's switch table (`@3770`) | 67 entries (was 66) | GetCharacterSoundTypeString's mark |

The other data rows pair exact.

## Touched outside the module

- `src/gamez/zSound/zsnd.h` (zSound, worked since): `virtual void EnableDialog();` after
  CSnd's fenced region, with a `release:` mark (the new slot; its body is this module's).
- zSeal (not yet worked; compile-level follow-ups, the literal only, no marks): the ten sound
  numbers from 57 on take the release's value (one higher), the prototype's in a comment. Source
  value -> release value, the release's address (the second agent's list):
  - `seal_ai.cpp:1744` CSealCtrlAi::OnSetHealth 0x39 -> 58 (0x273c38)
  - `seal_ai.cpp:1787` CSealCtrlAi::OnDeath, types 1-3: 59 -> 60 (0x2739e4, 0x273a04)
  - `seal_ai.cpp:1791` CSealCtrlAi::OnDeath, default: 58 -> 59 (0x273aac)
  - `seal_control.cpp:387` CSealCtrl::OnSetHealth 0x39 -> 58 (0x2937f4)
  - `seal_control.cpp:409` 59 -> 60 (0x293758)
  - `seal_control.cpp:411` 58 -> 59 (0x293774)
  - `seal_airesponse.cpp:383` CAiSReload 61 -> 62 (0x2fea90)
  - `seal_airesponse.cpp:1266` CAiSEvent 63 -> 64 (0x2fc474)
  - `seal_airesponse.cpp:1484` CAiSFlee 65 -> 66 (0x2fbea4)
  - `seal_airesponse.cpp:1845` CAiSRush 64 -> 65 (0x2fac14). Done with zSeal (2026-12-10): seal_ai.cpp, seal_control.cpp, seal_airesponse.cpp (the ten literals).

  Every other sound literal in `src/` is 56 or lower.

## Other modules must follow

- **gamez/zSeal**: the ten sound literals are done (above); still zSeal's: `PlayAiSound`
  (vtable +0x24) takes a second argument in the release (a2 = 0 at the OnDeath sites); CAiSReload
  (0x2fea90 (release)) makes a virtual call where the prototype called PlayAt; CAiSEvent adds
  calls with 63 (0x2fc584 (release)) and 66 (0x2fc600 (release));
  CSealCtrlAi::OnStunDamage calls GetSound (0x273efc, 0x273fa8 (release)) where it looked the
  sounds up by name. Done with zSeal (2026-12-10): seal_ai.cpp:OnDeath / OnStunDamage (GetSound); seal_airesponse.cpp:CAiSReload / CAiSEvent (PlayAiSound 63, 66).
- **gamez/zFTS**: CMission::Close calls `CCharacterType::ResetAll()` after CleanupTemporary
  (0x1f9aa0 (release)).
- **gamez/zSound**: CSnd's layout (`m_type` at +0x24, `m_soundmode` at +0x23, the class 72 bytes,
  `changed-layouts.tsv`), the new slot's place in the table, and CSndGroup's override 0x307350
  (release), which forwards slot +0x2c to every member; the port has none yet. The data map's
  row `0x48a4a0 __vt__4CSnd` gives 44 bytes; the release's table is 48 (the new slot), wrong by
  the map's size arithmetic (for the data-map tool).

## Behaviour risks for stage 5

Nothing was run in an emulator.

- The zSeal sound numbers now follow the release's table (above); the reader files name the
  sounds, so the loaded handles are right. The calls the release adds (CAiSEvent's 63 and 66)
  and PlayAiSound's second argument are still missing. Done with zSeal (2026-12-10): seal_airesponse.cpp:CAiSEvent (63, 66); PlayAiSound's second argument (zseal.h).
- Until zSound writes CSndGroup's override of the new virtual, a group sound marked type 3 gets
  it on the group itself while its members keep type 2; in the release the members get 3.
- AcquireSoundHandles now marks the teammate-down and player-down sounds type 3 too; the fallback
  sounds go to DAMAGE (58) and DEATH (59).
- ClearMultiplayerMessageSounds now keeps the message's first string (the prototype zeroed it)
  and drops the cached sound handle, which PlayRemoteMsg looks up again.

## Corrected on the way, not release changes

None.

## Checks

- `python tools/release/srcmarks.py --check gamez/zCharacter`: ok; marked 19 deviating (10
  source unchanged), 3 new, 2 data; one note (do_assign is an MSL instance without a fence).
  `--all`: ok for every listed module.
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain): `units` 241 of 241; the port link
  (`link: exit=0 undefined=0 multiple=0`).
