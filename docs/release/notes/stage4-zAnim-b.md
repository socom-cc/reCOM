# Stage 4: gamez/zAnim, part B (zanim_cmd_parse, zanim_cmd_tick)

Part B of gamez/zAnim: the rows of `src/gamez/zAnim/zanim_cmd_parse.cpp` (49 deviating, 1 new,
7 exact) and `zanim_cmd_tick.cpp` (15 deviating, 1 new, 44 exact), their data rows, and the
per-command records of `zanim.h` these files read and write. Part A (`stage4-zAnim.md`) did the
animation core and the rest of `zanim.h`; part C (`zanim_menu.cpp`) writes `stage4-zAnim-c.md`.
Worker `socom-release-stage4-w29`, 2026-12-04.

Second agent: `socom-release-stage4-check-k30`, 2026-12-04: no fault in the source; the changed command records against the port compiler's layout, the TIMER, MESSAGE, SOUND and REMOVE_SATCHELS parsers and seven ticks read in full, InitCommands' 50 entries and the TIMER jump table, constants and flag loads of all 64 deviating pairs through the control flow, all 51 exact pairs and every literal; three comparison strings re-paired (they were listed removed + new) and one record size in this note corrected: matches the release.

Method: part A's listing helpers (copied to the scratch folder `build/release/stage4-w29`): every
deviating pair diffed with branches, callees and data folded through the maps (`pd.py`), sorted
into line tags, offsets, compiler and real changes (`cls.py`); the allocation calls of every pair
with their line tags in order (`tagseq.py`, `tagmap.py`: one consistent prototype -> release map,
no conflicts); the branch / compare / call sequence of every deviating pair (`brseq.py`), the
compare operands (`cmps.py`) and the global loads (`flags.py`), each difference accounted for
below. For all 115 paired functions of the two files, exact ones included: every string literal by
bytes (`strs.py`, 586 references), every data row they load word by word (`tabs.py`, 7 rows,
18 words, equal), and their jump tables (`jt.py`: the only one is the TIMER tick's new table).
Ghidra not needed.

## Layouts (the command records, `zanim.h`)

The records have no debug data; sizes from each parser's `_calloc`, fields from the parsers and
ticks. Records that changed:

| record | prototype | release | change | evidence |
|---|---|---|---|---|
| `_zanim_cmd_message` (MESSAGE) | 8 bytes | 16 | +0x8 `bool m_centered` (CENTER), +0xc `f32 m_scale` (SCALE, default 0) (guess: the names) | calloc(1, 16) 0x1ab714; `sb 8(s0)` 0x1ab86c / 0x1ab878, `swc1 12` / `sw zero,12` 0x1ab8a0 / 0x1ab8b0; the tick reads +8 / +12 (0x1c0cb4, 0x1c0ca8 (release)) |
| `_zanim_cmd_timer` (TIMER) | 8 bytes (`s32 seconds` +4) | 12 | +0x4 `u8 mode` (6 set, 0..5 the six tests), +0x8 `f32 value` (TIME now a real) (guess: the names) | calloc(1, 12) 0x1ab8f8; `sb 4(s0)` / `sw 8(s0)` throughout the parser; the tick's `lbu 4` / `lwc1 8` (0x1c0d04, 0x1c0d34 (release)) |
| `_zanim_cmd_sound` (SOUND) | 32 bytes | 32 (+4 per FADEOUT appended) | +0x12 `u16 fade_offset` (was padding): offset of a FADEOUT f32 appended after the record (guess: the name); `pan` / `pitch` (+0xc / +0xe) retyped s16 -> u16 | parser `sh v0,18(s0)` then the inline zAnimCmdAddData (0x1b5a00, 0x1b5abc); tick `lh 18`, `lwc1 0(cmd + off)` -> sound record +4 (0x1bf0f0 .. 0x1bf104); tick `lhu 12` / `lhu 14` where the prototype had `lh` (0x1bf15c, 0x1bf16c, 0x1bf35c, 0x1bf378 (release)) |
| `_zanim_cmd_motion` (OBJECT_MOTION) | 124 bytes | 124 | new flag 0x40000 IGNORE_CHARACTERS | parser `lui 4; or` 0x1ae14c; tick `and 0x40000` 0x1bc4f4 (release) |
| `_zanim_cmd_motion_from_to` (OBJECT_MOTION_FROM_TO) | 128 bytes | 128 | new flag 0x8000 NO_SNAP | parser `ori 0x8000` 0x1b3434; tick `andi 0x8000` 0x1bb358 (release) |
| `_zanim_cmd_remove_satchels` (REMOVE_SATCHELS) | - | 20 bytes | new record: +0x4 `CPnt3D location`, +0x10 `f32 radius` (guess: the names) | calloc(1, 20) 0x1ab1dc, findreal +4 x3 and +0x10 (0x1ab1fc, 0x1ab228); the tick passes +4 and +0x10 (0x1b8b5c (release)) |

Every other record keeps its size and fields (the same parser sizes: debug 20, child 8, the
index commands 8, call anim 24, LOD 8, health 12, fail 4, weight 8, range test 40, node tests 8,
if 8, break 4, while 8, wait 12, loop 12, opacity 24, translate / rotate state 20, blend mode 20,
light 64, camera 132, particle 220, destructor 80, motion 124, from-to 128, SI script 68 +
60 per object, expression 8). The fire-weapon tick reads CZProjectile's moved members (zWeapon's
layout; `zweapon.h` already has it): the tick's source is unchanged there.

## Deviating

Line tags only (the release's numbers, the prototype's in comments; `zcalloc` / `zfree` sites,
whose `__LINE__` cannot be the release's, written out as `_calloc` / `_free` with the number),
40 rows of zanim_cmd_parse.cpp: zAnimLoadDebug (4591; the inline zAnimDebugAddString's 4565 / 4569;
zAnimCmdAddData's 206), DeleteChild 4507, AddChild 4451, MotionSIScript 4309 .. 4384 (the inline
zAnimSIScriptAddObject's 4240 / 4246 / 4252), MotionSIScriptForObject 4124 / 4183 / 4217 / 4227,
StopSequence 3531 / 3543, CallSequence 3501 / 3513, InvalidateAnim 3466 / 3483, ResumeAnim
3436 / 3448, PauseAnim 3409, StopAnim 3379 / 3391, CallAnim 3291 / 3361, AnimLODTest 3241,
AnimHealthTest 3187 / 3217, Fail 3164, RandomWeight 3133, RangeTest 3018 / 3115, NodeRendered
2986, NodeActive 2921 / 2969, EndIf and Else 2875, ElseIf and If 2803, Break 2776, EndWhile
2732 / 125 / 2757, While 2672 / 96, AnimParseExpression 2629 / 2648, Loop 2377 / 2428,
OpacityFromTo 2321, RotateState 1918 / 1972, TranslateState 1831 / 1900, ActiveState 1765 / 1813,
BlendMode 1684 / 1747, Light 1520 / 1621 / 1644 / 1665, GetBlendValueSequence 1434 / 1454, Camera
978, ParticleSource 323 / 827 .. 938, Destructor 232, zAnimCmdAddData 206 (inlined in many
parsers), FireWeapon 4794; and NewCmd 4235 (zanim_cmd_tick.cpp). The prototype file's line
shifts: +12 before line 194, +33 from the SOUND parser on (its FADEOUT code), +39 from
OBJECT_MOTION_FROM_TO (NO_SNAP), +42 from OBJECT_MOTION (IGNORE_CHARACTERS), +78 after TIMER,
+87 after MESSAGE; REMOVE_SATCHELS at 4881 .. 4900.

Compiler only: GetBlendSequenceValue (0x1b4d60), GetBlendMode (0x1b5530), zAnimObjectBlendModeTick
(0x1be470), zAnimLightTick (0x1be6a0) (`cvt.w.s` for the float-to-int call); ComputeRunTime
(0x1bc020), zAnimObjectMotionFromToBegin (0x1bb550), zAnimObjectMotionBegin (0x1bd420) (sqrtf
inline). zAnimLoadWait (0x1b1fa0): line tags and the same `cvt.w.s`.

Source unchanged (CZAnim's members from +0x1c 8 bytes on, part A): zAnimInvalidateAnimTick
(0x1b8fd0, `m_invalid` +0x2c -> +0x34), zAnimObjectMotionScriptTick (0x1baa90, the same word).

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x1aa8b0 | 0x1a9f70 | `CZAnimMain::InitCommands` | `AddCmd("REMOVE_SATCHELS", 0x1ab1b0, NULL, 0x1b8b50, NULL)` after FIRE_WEAPON (0x1ab124 (release)): the command order is part of the ZAR data format | so |
| 0x1ab6f0 | 0x1aacb0 | `zAnimLoadMessage` | 16-byte record; CENTER sets +8, SCALE reads +0xc (else 0) after COLOR; tag 4737 | so |
| 0x1ab8d0 | 0x1aae30 | `zAnimLoadTimer` | 12-byte record; HIDE: value -1, mode 6; TIME: findreal (was findint) into +8, mode 6; new TEST [op value]: an array of at least two with a string and a real / integer: op "==" "!=" ">=" "<=" ">" "<" -> mode 0..5 (no match: 0), value converted to a real; tag 4679 | so |
| 0x1ad510 | 0x1ac7d0 | `zAnimLoadObjectMotion` | IGNORE_CHARACTERS (after DO_INTERSECTIONS) sets 0x40000; tags 3609 / 4084 | so |
| 0x1b2900 | 0x1b1b90 | `zAnimLoadObjectMotionFromTo` | NO_SNAP looked up inside the TRANSLATE_TO tag sets 0x8000; tag 2035 | so |
| 0x1b56a0 | 0x1b4920 | `zAnimLoadSound` | STOP and STOP_ON_EXIT: `findreal(tag, "FADEOUT")` inside each; a time found: +0x12 = the record's size, the float appended (inline zAnimCmdAddData); tags 1230 / 1357; cvt.w.s | so |
| 0x1b8b80 | 0x1b7c90 | `zAnimFireWeaponTick` | in a network game the projectile's `m_isplayer` is cleared (`andi v0,zero,1`, 0x1b8ec4; the prototype set it, `daddiu v1,zero,4` 0x1b7fdc) and after `CZWeapon::Fire` `SetAnimFired(true)` (0x1b8f08 (release)) | so |
| 0x1bb1e0 | 0x1ba2d0 | `zAnimObjectMotionFromToTick` | the final step's SetPosition skipped with 0x8000 (0x1bb358 (release)) | so |
| 0x1bc250 | 0x1bb330 | `zAnimObjectMotionTick` | `CWorld::GetAltitude(..., bool)` 0x231f00 and `GetIntersect(..., bool)` 0x2320d0 with `(flags & 0x40000) != 0` (0x1bc4ec, 0x1bc61c, 0x1bcaa4 (release)); sqrtf inline | so |
| 0x1bf060 | 0x1be170 | `zAnimSoundTick` | a FADEOUT offset (+0x12 > 0, signed) copies the time into the sound record's `fade_out_time` (+4); STOP: an instance with a fade time > 0 `FadeOut(t)` + `TerminateOnFinish()` (else Stop / Release), no instance: the headset only for a headset stream (`m_isHeadsetStream`, `lbu 31`); jukebox mode 1 for MUSIC_LOCAL; pan / pitch unsigned | so (the 0x400 site and the record were compile-only edits of zSound's pass: now marked) |
| 0x1bfde0 | 0x1bee80 | `zAnimParticleSourceTick` | flag 0x20: a missing node is skipped (`beqz v0` 0x1c0028 (release); the prototype called TransformToWorld on it); the fades and the distance stored squared; flag 0x40000000 `EnableBBox(true)` | so (the fades and EnableBBox were zParticle's compile-only edits: now marked; the 0x20 test new) |
| 0x1c0c60 | 0x1bfce0 | `zAnimMessageTick` | `Add_Message(text, r, g, b, centered, scale)` 0x202ce0 / `Add_Message(text, centered, scale)` 0x202ca0 with +8 and +0xc | so |
| 0x1c0d00 | 0x1bfd70 | `zAnimTimerTick` | by the mode (table 0x462190 (release), 7 entries): 6 stores the value as `theMission.m_winlosstimer` and is done; 0..5 return the timer `==`, `!=`, `>=` (`!(t < v)`), `<=`, `>` (`!(t <= v)`), `<` the value; other modes done | so |

Flag and constant checks: every new conditional branch above belongs to the listed changes; the
only new global load is FireWeaponTick's second `theNetwork.m_bNetwork` (+9) and TimerTick's
`theMission` +0x68 read; no comparison constant became a loaded value or the reverse.

## New

| release | function | name | placement |
|---|---|---|---|
| 0x1ab1b0 | `zAnimLoadRemoveSatchels(_zrdr *)`: NULL for no reader; a 20-byte record; LOCATION (3 reals, +4) and RADIUS (+0x10) both required, else freed (tag 4900) and NULL; calloc tag 4881 | guess: sheet -2 row 265 (not in `approved-names.tsv`) | zanim_cmd_parse.cpp after zAnimLoadFireWeapon (the release's address order), declared in zanim.h |
| 0x1b8b50 | `zAnimRemoveSatchelsTick`: `CZWeapon::RemoveSatchels(&cmd->location, cmd->radius)`, returns true | guess: sheet -2 row 266 | zanim_cmd_tick.cpp after zAnimFireWeaponTick, declared in zanim.h |

No removed functions.

## Statics and data

- New strings named in the marks: "REMOVE_SATCHELS" 0x461340 (InitCommands), "LOCATION" 0x461398,
  "RADIUS" 0x4613a8 (the new parser), "CENTER" 0x461478 (Message),
  "IGNORE_CHARACTERS" 0x4617f0, "NO_SNAP" 0x461ae0, "FADEOUT" 0x461c70; the
  TIMER tick's jump table 0x462190.
- Re-paired by the second agent (the map had them removed + new): "==" 0x4614a0 / 0x44a028, "<"
  0x4614c8 / 0x44a030, ">" 0x4614c0 / 0x44a040: AnimLODTest / RangeTest's comparison strings, which
  the TIMER parser now shares (the release pooled all six operators in the TIMER parser's order).
- Size-only (no mark): 0x4614a8 "!=", 0x4614b0 ">=", 0x4614b8 "<=", 0x461998 "P2", 0x4619d8 ")",
  0x462188 ")".
- Compared by bytes: 586 string references of the 115 paired functions: the only differences are
  the new strings above; 7 data rows (18 words) equal.
- Exact pairs edited: none for the release. `apply_script_frame` (exact) keeps zMath's port-only
  copy of the frame's quaternion (`memcpy` into a local `CQuat`, 16-aligned type): zMath's note
  names it under `zAnimObjectMotionTick`; it is in apply_script_frame.

## Touched outside the module

None. (`zanim.h` is the module's: the records above and the two new declarations.)

## Collected from the other notes (part A's list "for part B"): done

- zParticle: `EnableBBox(true)` and the squared fades / distance: marked.
- zSound: the jukebox MODE_1 site: marked; the fade time into `fade_out_time`: written (the
  parser's FADEOUT, the tick's copy, STOP's fade).
- zWeapon: `SetAnimFired(true)` in a network game; REMOVE_SATCHELS parser and tick calling
  `CZWeapon::RemoveSatchels`: done (`stage4-zWeapon.md`'s zAnim line).
- zTwoD / zFTS: the new `Add_Message` overloads with the scale: done (`stage4-zTwoD.md`'s line).
- zNode: the bool overloads of GetAltitude / GetIntersect: done (`stage4-zNode.md`'s line);
  zMath: the quaternion copy is apply_script_frame's (above).
- zAnimTimerTick 0x1c0d00 and the TIMER parser's tests: done.
- The user's command casts: the records were already structs in `zanim.h`; the changed ones above
  carry `release:` marks.

## Other modules must follow

None found: no file outside zAnim uses the changed records.

## Behaviour risks for stage 5

- TIMER: a command with none of HIDE / TIME / TEST is now a test (mode 0, `timer == 0`) that holds
  the sequence until the timer is 0; the prototype set the timer to 0. TIME is read as a real.
- SOUND pitch is read unsigned: a PITCH below 0.5 (a negative stored value) plays as a high
  pitch (32769 .. 65535) where the prototype played it low; the parser's formula is unchanged.
- Stop-on-exit and STOP sounds fade when the anim data gives FADEOUT; STOP of a sound without an
  instance reaches the headset only for a headset stream.
- FIRE_WEAPON in a network game: `m_isplayer` cleared and `m_animfired` set (zWeapon's tests).
- OBJECT_MOTION with IGNORE_CHARACTERS probes the world through the bool overloads; FROM_TO with
  NO_SNAP leaves the node where its last step put it.
- REMOVE_SATCHELS is the new last command of set 0 (after FIRE_WEAPON); no other command's index
  moves (the `ui::` commands are set 1).

## Corrected on the way, not release changes

None.

## Checks

- `python tools/release/srcmarks.py --check gamez/zAnim`: no finding in zanim_cmd_parse.cpp,
  zanim_cmd_tick.cpp or their data rows; the remaining findings are part C's (zanim_menu.cpp).
  `--all`: findings only in gamez/zAnim (part C) and Apps/FTS/hud (being worked).
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`,
  `progress audit --strict`: pass.
- Port (pinned toolchain): `units` sweep 243 of 243; link exit 0, undefined 0, multiple 0.
