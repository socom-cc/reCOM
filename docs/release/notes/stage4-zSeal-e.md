# Stage 4: gamez/zSeal, part E (seal_control, seal_ctrl, seal_command, seal_unit, seal_tasks)

Part E of gamez/zSeal: the rows of `src/gamez/zSeal/seal_control.cpp` (31 deviating, 1 new, 1
removed), `seal_ctrl.cpp` (8 deviating, 1 removed), `seal_command.cpp` (5 deviating),
`seal_unit.cpp` (14 deviating, 5 new, 1 removed), `seal_tasks.cpp` (40 deviating, 1 new), their
data rows, the layouts of CSealCtrl and CSealUnit, and the census's four owner-less functions
0x28f120, 0x2e0880, 0x2e0a80, 0x2e0c10. Worker `socom-release-stage4-w39`, 2026-12-04 / 05.
Every row of the five files has its mark.

Second agent: `socom-release-stage4-check-k39`, 2026-12-05: one fault (CSealUnit::IssueCommand passed the caller's quiet flag on to the sub-units where the release orders them quietly), corrected and rechecked; CSealCtrl's layout at more than 50 offsets with every flag bit and its 41-slot vtable, CSealUnit's (168 bytes), both against the port compiler's; PreTick, the throttles, the unit's commands, OnCommand and the task ticks read in full; the compiled float words; 278 strings and 246 words of the exact pairs; AI_LOOK's task value settled (3); four owners and one data row settled: matches the release.

Method: part D's helpers copied to `build/release/stage4-w39` (folded diffs, a shift-aware
triage, `konst.py` / `k2.py`, `strs.py`, `refs.py`, `vt.py`). Every written function read in the
release beside the prototype. Ghidra not needed.

## Layouts

| Class | Change (release) | Evidence |
| --- | --- | --- |
| CSealCtrl | new `f32 m_actionPressure` +0xf4 (the eased Action button pressure); m_throwwait .. m_aimYaw +4; `m_pitchStick` +0x13c; m_highrumbletime .. m_remote_goal_pos +8; size 0x240 unchanged | ctor 0x294000 .. (release), PreTick, OnActionButton |
| CSealCtrl | flag word +0x170: bit 16 `m_no_aimap_collide` (ctor sets 1), bit 17 `m_ai_no_wallstop` (ctor clears), `m_unused : 14`; +0xec is `m_trigger` | ctor 0x294068 .. 0x294074 (release); CanChangeItem |
| CSealCtrl | methods: `MenuStateIs` (new), `ClearPadButtons` (new); `InitMPBomb`, `GetThrowAverage` removed; `PlayAiSound(CHARACTER_SOUND, bool event = false)` (also CSealCtrlAi's) | callers listed below |
| CSealUnit | new `u32 m_radio_channel` +0xa4; 168 bytes (was 164); `GetAwareCounter` removed; `IsTargetSeenByOther`, `GetMaxDistSq`, `GetCenter`, `PlayUnitResponse`, `CanExtractEscortee` new | Create, CreateSinglePlayerUnits / CreateMultiPlayerUnits (li 168) |
| CSealCtrlAi (only what part E needs) | +0x280 word: `m_unknown_13 : 2` (bits 13-14, not used by part E), new `m_deep_sleeper` bit 15 (+0x281 bit 7), `m_unused : 16` | CTParam::Tick 0x2ca0cc, 0x2ca6e0 (release) |
| AiSig (zseal.h) | new value `AISIG_AUTOSTOP` 6 | GetSignalByName 0x2c8940 (release) |
| task records (seal_tasks.cpp only) | TASK_SOUND `m_event : 7` (bits 25-31); TASK_SETMODE one bit word (`m_mode : 16`, `m_always`, `m_respawn_only`); TASK_PLAY one u32 bit word (`m_keep_state`, `m_count : 8`, new `m_stance : 8`, 11 = none) | Parse / Tick of each |

Free declarations added after AddBreachMember: `CanUseAction`, `CanDeployAtAction`,
`CanDeploy` (declared only), `SetupActionCommand`. CZSealBody and CZKit: not changed.

## The census's four functions

0x28f120 `CSealCtrl::MenuStateIs` in seal_ctrl.cpp (guess: the file; sheet row 225 the name);
0x2e0880 `CSealUnit::GetCenter`, 0x2e0a80 `GetMaxDistSq`, 0x2e0c10 `IsTargetSeenByOther` at the
end of seal_unit.cpp (AllowCommand's breach range tests use the first two).

## Deviating (done)

- Source unchanged / compiler only (marks only): StopRumbler, TickRumbler, GetThrottleFromSpeed,
  GetSpeedFromThrottle, PerturbAimVector, MPBomb_TimerAvailable, OnWeaponEvent, Initalize,
  OnWeaponHit, CanPlaceBomb, PerformProximityActions, TriggerPowerReset, the zoom and rumble
  setters, AllowCommandHOLDPOS, IssueCommand (CZSealBody), GetMyPointOutAnimStart,
  CAiState::Reset (zai.h), CTValve::Parse, CTRegion / CTRange::Tick, CTSetAnimSet::Tick,
  CTMove::Begin, CTFireWeapon::Begin, CTDebug::Parse.
- Debug / Output removed, PushAiState(.., false), AI_LOOK 3 for the task look: OnCommand,
  CTState::Tick, CTPursue::Begin, CTAction::Tick, CTFireWeapon::Tick, CTLookAt::Tick, CTGoto,
  CTComm, CTDebug::Tick (the debug bit only cleared), CTSpecial. CTMacro::Tick pushes true.
- Behaviour changes (the hard ones first): CSealCtrl::PreTick (abort valve, binoculars, eased
  Action pressure, new stance tables, aim recentre, throw only when ready), ThrottlesPreTick,
  TickAimPitch, OKToPeek, CSealUnit::IssueCommand (radio channels, CLEARAREA, SetupActionCommand
  breaches, PlayUnitResponse(54); the final hand-out to the sub-units passes quiet = true,
  0x2e4330 (release), where the prototype passed the caller's flag: with the old value the
  sub-units hand-signalled and sent CommandNotifyFromChild to their parent for every order a
  unit passed down; the members loop before it, 0x2e42c8, still passes quiet; corrected after
  the second agent k39), CSealUnit::Tick (man-down call-outs 56 / 57),
  CSealCtrlAi::OnCommand (DEPLOY, CLEARAREA, moving orders fall into ACTION), AllowCommand (both),
  VoiceHandSignal, CTParam::Tick (deepsleeper), CTPlay (stance, skip_end, blends only; Begin sets
  the keep-state bit), CTSetMode (always / respawn_only), CTSound (aware, event, a broadcast
  without a speaker), CTInView (a player viewer's view cone), CTInState (a remote seal's net
  state), CTEvent (0.15 s / 75 defaults), CTFireMode::Begin (no SetCurFireMode), CTGoto (path mode
  every tick, ClearLook at Begin), GetSignalByName, get_param.

## New and removed

New: MenuStateIs 0x28f120, ClearPadButtons (row 149), CanExtractEscortee, CanUseAction
0x2e6b70, CanDeployAtAction 0x2e6880, SetupActionCommand 0x2e6620, PlayUnitResponse 0x2e5150,
IsTargetSeenByOther, GetMaxDistSq, GetCenter, taskParamCompare 0x2caa90 (row 170; the port's
helper became the real function). Removed: InitMPBomb (PreTick inlines it), GetThrowAverage,
GetAwareCounter, the targetOffset static of IssueCommand.

## Statics and data

New: s_aimRecentre 0x48dd58; EasePressure's fall / rise 0x48dd5c / 0x48dd64; binoculars 0.2
0x48ddac; 1/255 0x48ddbc; ESCORT range 0x48dd20; man-down range 0x48e0dc / 0x48e0e0; CTEvent's
defaults 0x48e050 .. 0x48e05c; strings 0x46b738, 0x46b7b8, 0x46b858, 0x46b8a0, 0x46b8c0, 0x46bac8,
0x469c88; CTParam's jump tables 0x46b900 .. 0x46ba40. The saturate bounds moved (0x475088 /
0x47508c -> 0x48cb98 / 0x48cb9c). GetCommandName's table entries 32 / 33 (radio channel);
"CMD_VOTE_ON" @3676 (prototype 0x452ec0) is removed (no text in the release; entry 33 names
CMD_RADIO_CHANNEL_ONOFF; 0x46a2a0 is @3675 "CMD_TAUNT7"), named in the table's mark in
seal_command.cpp. The removed Debug strings named in their functions' marks.

## Touched outside the part's files

- `Apps/FTS/hud/hud_missioncams.cpp` CleanupCamera and `Apps/FTS/state/st_core.cpp`:
  ClearPadButtons calls made real, marks reworded.
- `zFTS/fts_mission.cpp` ftsReticuleAllowed: `MenuStateIs`.
- `Apps/FTS/game/orders.cpp` HandleRecoCmd: `PlayUnitResponse(54)`.
- `zBody/zbody.h`: CZBodyPart befriends OKToPeek (reads the root part's position).
- `zSeal/seal_ai.cpp`: `CSealCtrlAi::PlayAiSound(CHARACTER_SOUND, bool)` signature only.
- `zAI/zai.h`: CAiState::Reset's mark.

## Other parts must follow

- seal_ai.cpp: CSealCtrlAi::PlayAiSound's event (the bool), FindDeployLoc 0x25f260,
  SetStanceTimer 0x269ed0, PostSoundEvent 0x267f60 (CTSound::Tick waits), CAiWepHint's new
  bits 14-31 (CTFireMode::Parse clears them). CSealCtrlAi's +0x280 bits 13 and 14 are two
  separate one-bit fields (the constructor 0x275350 and InitAiBrain clear bit 13 alone; nothing
  touches bit 14); part E's `m_unknown_13 : 2` is to be split. `aiDeployList` 0x468fd0 changed
  from {121, 122, 123, 124, 125, 171, 172, 173, 174, 152} to {121, 122, 123, 126, 171, 173,
  175, 152} (CSealCtrlAi::AllowCommand(DEPLOY) in seal_command.cpp iterates it).
- ai_target.cpp: CAiTarget::IsTargetValid 0x300940 (CTFireWeapon::Tick, CTComm::Tick and
  seal_command wait; the alive flag stands in).
- seal_aistate.cpp / zai.h: CanPushAiState's second argument; CAiSDeploy in the release has no
  +0x40 word (part E no longer writes m_unk_40; the header keeps it).
- zai.h: the release's AI_LOOK numbering (part E writes `(AI_LOOK)3` for the task look). TASK =
  3 is settled (nine pairings in seven functions); the other pairings the checker found, for
  zai.h's later edit: 6 -> 5 (CAiSShotAt), 8 -> 7 (ConfirmAiState), 3 -> 4 (CAiSEvent::Tick),
  9 -> 9 (CAiSDeploy).

## Behaviour risks for stage 5

CTPlay::Begin's keep-state bit means End never stands the seal up (a release quirk, kept). The
IsTargetValid stand-in accepts a live target the release may reject. PostSoundEvent not sent.

## Doubts for the coordinator

- AI_LOOK: TASK = 3 settled (nine pairings in seven functions); zai.h's enum unchanged.
- Menu state 5 unchanged (CZHudMissionCams::PlayCamera sets it in both executables; both test
  the range 2..5, ThrottlesPreTick 0x2924d8): stage4-Apps-FTS-game.md:51 closed.
- MenuStateIs's owner settled as seal_ctrl.cpp, flag owner-guess (it stands between the two
  files; its callers are only in zFTS).
- The new members' names (m_actionPressure, m_radio_channel, m_deep_sleeper, the task bits) are
  guesses.

## Finishes these items of other notes

stage4-zSeal.md:92, 235, 241, 242, 243 (seal_command), 247 (MenuStateIs), 251;
stage4-zSeal-b.md:139-141; stage4-zSeal-c.md:167; stage4-zSeal-d.md:122, 127-128 (+0xec is
m_trigger); stage4-Apps-FTS-game.md:51 (menu state 5 unchanged), 64, 144, 180, 216; stage4-Apps-FTS-hud.md:85, 154;
stage4-Apps-FTS-state.md:68, 154; stage4-zAI.md:222, 224.

## Checks

- `python tools/release/srcmarks.py --check gamez/zSeal`: 1319 at the start, 907 at the end
  (other parts moving too); no finding names a row of the five files, CSealCtrl or CSealUnit.
- Port: `units zSeal` 26 of 26; the whole sweep 243 of 243; link: exit 0, undefined 0, multiple 0.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit source-baseline --strict`: pass.
- After the k39 corrections: srcmarks 880 (other parts moving too), none for the five files
  or their data rows.
- Constants (`k2.py`) and strings (`strs.py`) compared for every deviating row: the differences
  are the ones written; float literals checked with f9.py.
