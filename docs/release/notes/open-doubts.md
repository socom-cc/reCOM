# Open doubts of stage 4: where play-testing or a debugger can settle things

Collected by the coordinator from the "Doubts" and "Behaviour risks" sections of the stage-4 notes (the note is named at each group; read it there for the context). Each line is something the release's code alone did not settle, or a behaviour the port has that was deduced and never run. Addresses tagged `(release)` are in SCUS-971.34 and can be used as breakpoints in the release game; untagged addresses in these lines are the prototype's.

**How to answer:** write under a line, indented, what you saw (`  - seen: ...`), or strike it out if it is settled. Anything you write is taken as an observation, not as a decision about the source, unless you say so.

## stage4-Apps-FTS-game.md

**Behaviour risks for stage 5**

- A real USB headset is never found in the port (lgAudEnumerate stub): lines play on the TV as before, but every queued line runs FindDevice first.
- After the player's death (StopCurrent, once zSeal calls it) only death-damage / +0x21 lines play until the next Flush.
- Voice recognition is now set up as in the release: recoInit requests it, the OrdersMenu constructor's recoInit2 sets recoInited and then fails at gsapi_Init (offline stub), and recoUnInit (the OrdersMenu destructor) now runs the release (stop, unload, close) and deletes the headset (Headset::ftsDeleteHeadset), which ftsGetHeadset makes again on the next use.
- **With recoInited set, the simulation pauses while the orders menu listens.** recoStartRecognizing sets recoRecognizing even when gsapi_EngineStart fails (0x352b54 (release)), so recoIsRecognizing() is true from the orders button's press (DoOrdersMenuCalculations) on. CCoreState::Tick then skips the task scheduler (0x17c36c (release)) and the flash effects' tick (0x17c580 (release)), and the action bitmap shows the voice meter (0x3f64dc (release)). The release's only writers that clear recoRecognizing are recoStopRecognizing (and its inline copies in recoSetContextByCol and the four threshold setters, which restart at once), cbrecoResult (a recognition result, which a failed engine never sends) and recoUnInit. recoStopRecognizing's callers in the release: HandlePad (0x174fc8, 0x1753dc, 0x175480: the button released after a long hold, the close paths), Disable (0x176c8c), Enable's no-team close (0x177070) and EnableTuples (0x17a3ac, which restarts). So with an engine that does not start, the scheduler stops from the press until the menu closes or the held button is released; the HUD's tick (CHUD::Tick, which runs HandlePad) is outside the scheduler, so input keeps working and closing the menu resumes the game: no hang. The same code runs in the release with any start result (a successful start also sets recoRecognizing, and only a result or a stop clears it), so a console whose recogniser cannot start behaves the same; whether the release's gsapi_Init or gsapi_EngineStart fails on a console without the headset is not decided from the instructions (provider internals).
- The `--nodie` / `--nosee` test switches lose their last effect (testLoad no longer applies them).
- NVG now extends the clip planes by 200.
- The reply tuples: registered only with word IDs, which the offline engine never gives (recoGetWordID answers -1: no word counts), so no reply is ever recognised in the port. Where it runs, a reply answers instead of ordering (no IssueCommand), a deploy reply has no answer until zSeal's PlayUnitResponse is called, and in column 1 only the entry whose subject number is 0 can answer (the ELF quirk below).

## stage4-Apps-FTS-hud-b.md

**Behaviour risks for stage 5**

- The help popups are new and untested: they pause the game (pause menu state) until the action button after ForceOpenTime; hud.rdr must carry EventPopups / PopupDefinitions.
- The pause menu: six centred lines, HELP toggle, aim assist valves, the inverted pitch valve's meaning flipped; the line blink; no reopening after ABORT.
- DrawAutoReticle: the release's HudTick calls it every HUD tick with (this, seal) and draws while bit 0 of kit +2 is set (set by CheckDIShoot 0x2a7c70, cleared only by CHUD::Off 0x3d879c (release)), so the bracket stays at the last stored point until the HUD goes off; the stand-in draws only on frames where CheckDIShoot reaches the auto-aim.
- CTeamMateNames::Tick reads m_TimeSpentDead where the release calls GetTimeDead (0x2544c0 (release): 0 while alive, else the mission time, theMission +0x60, less seal +3800): equal unless the seal's tick and the mission clock run at different rates.
- The weapon menu closes itself after 5 s idle; equipment is limited to three items.
- Team names, the timer bar and the score box moved; the action icons' priority changed.

## stage4-Apps-FTS-hud.md

**Behaviour risks for stage 5**

- The full-screen map has no level map picture any more (as the release); the legend shows only while R2 is held; teammates' blips are hidden (only the player's blip and the ABLE / BRAVO anchors show them).
- The death texts and the clock's new background are drawn at the release's positions; the multiplayer ghost / cause line is untested.
- Until zSeal: the auto-aim flag is not cleared by CHUD::Off, the anchors' own colours are not used, and CleanupCamera flushes the caller's pad instead of the player's buttons.

## stage4-Apps-FTS-state.md

**Behaviour risks for stage 5**

- A single-player mission whose state is not running (and not held by m_DelayEndMission) now fades out over a second, stops ticking and pushes the exit state through the EndMission stand-in; with the prototype's zFTS still in place this can also happen after an exit state pops back without a restart.
- Cinematics: CROSS on release, no fade unless the caller asked; the first movie frame is not shown; Init waits for half a second of idle CD (a CD that never idles in the emulator would hang it); blankDisplay is now set by UnInit and cleared by CCoreState::Tick after a skipped swap.
- The debrief has new ratings and no per-seal counters (dlgExitState.rdr of the release disc expects the new variables). SetRoundStatUiVars divides by zero without primary objectives, as the release does (with no secondary ones it is an integer division).
- The menu's FIFO menu mode is on in the menus (zSystem's zSysFifoSetMenuMode).
- IOP reboots: the memory card is re-initialised in both phases (port/compat/libmc.c unchanged: it still refuses sceMcFormat); the sound is closed only while streaming.
- The load state reads mpconfig.rdr (not e3config.rdr): the release disc must have it.
- New states CShutdownState / CRebootState call LoadExecPS2 for real when reached.
- The multiplayer debrief's MVP list and team totals stay empty until zAnim's 0x1d7490 (release) exists: it is TickMpStats' only caller.
- SetRoundStatUiVars with fewer than four seal places: the port-only early `break` at the entity list's end leaves `stats[]` slots unset, which the ratings then read (the release reads garbage there too). The port now points the unset slots at a zeroed `CSealStats` (`#ifdef SOCOM_PORT`, `port:` comment in st_exit.cpp), so the missing seals count as all zero.
- Voice recognition is now set up in single player (Apps/FTS/game's reco.cpp, see its note): the simulation (task scheduler, flashes) pauses from the orders button's press until the menu closes, as in the release.

## stage4-Apps-FTS.md

**Behaviour risks for stage 5**

- A failed zVid_Assert (the seven debug allocators' out-of-memory checks) now tears down the IOP side, the pads, the CD and the SIF and calls the real LoadExecPS2 ("cdrom0:\SCUS_971.34;1" on a disc boot, else "host0:./ftsd0.elf"): the emulated machine leaves the port.
- The loading screen is no longer drawn by StartEngine (RebootIOP does it, zSystem).
- The pools changed: 16- and 20-byte allocations now come from pools; twelve_pool shrinks from 65536 to 8000 records, four_pool grows; the pool mark makes every heap address below it try the four page ranges first.
- Only `-m` is read from the command line (below).
- The main menu's skip path no longer restarts the sound after zSysInit.
- Two permanent valves R_NAME_SIZE and MAX_CHAT_TEXT_LENGTH hold 31 from the start.

## stage4-followup-no-owner.md

**Behaviour for stage 5**

- The copy constructor differs from a compiler-made copy: a copied variable has no value (the port's `_zrdr()` makes it NULL-typed; the release leaves the type and data words as the raw storage had them), no attached objects, and its own copy of the name. In the port the manager's vector is filled once by `resize(256)` (GCC default-constructs in place) and never grows, so the copy is not expected to run; in the release the resize copies its default variable into all 256 slots through it (the same end state: no name, dormant, room for 16).
- 256 attached lists now hold 64 bytes each from the start (as in the release).
- CAiMaps::WalkLine has no caller in the port until zSeal writes 0x25f260; FindOpenCells none until CAiSPathRecover::Tick is worked.
**Guesses and doubts**

- All three names are proposals (guess:). The copy constructor's name is forced by its role.
- `m_dir` / `m_pos` are invented names; whether CAiMap::WalkLine's record also reserves +0x28 is not visible (it leaves it unset).
- The CAiMaps::WalkLine map switch reads the record's map without a NULL test, as the ELF. Second agent: `socom-release-stage4-check-k34`, 2026-12-04: no fault; the three functions read in full in the release with their compare operands, the record MAP_LINEWALK_STRUCT (0x34 bytes) from every store and every callback read, both CAiMap::WalkLine overloads re-read against the changed walk_line, the caller sets by a scan of the release, the default constructor's reserve(16) from the release's resize: matches the release.

## stage4-zAI.md

**Behaviour risks for stage 5**

- Cross-map line visibility is always 1 (the release walks both lines and drops the results).
- The stealth planner's cover no longer counts shadows; grass (12) is cover. Soil 13 ("collision") costs 25 to step on and is turned back to default by ValidateCells/ResetCells; "grass" and "collision" are now parsed by GetSoilByName.
- GetLocation may now return a soil-10 cell when the first map's cell has no m_mes bit, and prefers walkable cells within half a unit.
- A cell more than 15 units above the start ends a direction of CountMapVisDir (ChooseLookDir); events last at least 0.1 s; lead shots aim without the drop; AI noise is the same in effect (a float product).
- The snake trail loses its loop when a seal walks back over one of its last three cells.
- GetCellRepelParams leaves depth unset when nothing pushes (the caller's own value stays).

## stage4-zAnim-b.md

**Behaviour risks for stage 5**

- TIMER: a command with none of HIDE / TIME / TEST is now a test (mode 0, `timer == 0`) that holds the sequence until the timer is 0; the prototype set the timer to 0. TIME is read as a real.
- SOUND pitch is read unsigned: a PITCH below 0.5 (a negative stored value) plays as a high pitch (32769 .. 65535) where the prototype played it low; the parser's formula is unchanged.
- Stop-on-exit and STOP sounds fade when the anim data gives FADEOUT; STOP of a sound without an instance reaches the headset only for a headset stream.
- FIRE_WEAPON in a network game: `m_isplayer` cleared and `m_animfired` set (zWeapon's tests).
- OBJECT_MOTION with IGNORE_CHARACTERS probes the world through the bool overloads; FROM_TO with NO_SNAP leaves the node where its last step put it.
- REMOVE_SATCHELS is the new last command of set 0 (after FIRE_WEAPON); no other command's index moves (the `ui::` commands are set 1).

## stage4-zAnim-c.md

**Behaviour risks for stage 5**

- The command ids changed from 0x8f on: anims of the prototype's data that store ids (binary UI commands) run the wrong command (SysPostInit's 0x8f is FadeAllSounds now); the port needs the release's archives (part A: ZAnim version 33).
- UIStoreOptions now selects the button configuration by SelectedControllerConfig: a design that never sets that valve gets "Default" at every store; it no longer changes the video mode.
- LOAD_SCREEN / MENU_SCREEN go through the menu queue and CGameMenu::SwitchMenu's delay.
- UIGameStatePopCommand now also switches to the menu state and sets the default menu.
- Saved-game descriptions: the release's format (rank digit, time); a prototype save lists with a wrong rank and date. Offline the time is the clock's own (no time zone).
- The network configuration screens see no configurations offline; DeleteAll, SaveIfc, SaveDev, AddCombo, AddIfc and AddDev answer 0, so a design waiting on them never goes on (as the release).
- STICK_INERTIA: designs that show STICK_ACCELERATION see nothing.
**Doubts**

- 0x44a280 (the mission table) has no data-map row; only its last word 0x44a2a4 does.
- Every new name is a guess (none in `approved-names.tsv`), and so are the ezNetCnf type and member names and the class name CWeaponListReader.
- UICheckTeamStatus, UINetCnfCurrCombo, UIRebootIOP, UIPruneUIVarSpaces carry flagged port guards where the release would fault or read out of bounds.

## stage4-zAnim.md

**Behaviour risks for stage 5**

- The ZAnim version is 33: an anim archive (`zanim.zar`) of version 30, the prototype's data, is refused (LoadZAR returns true and loads nothing). The port needs the release's archives.
- An action's anim now calls OnActionDone when it stops after its cleanup, so CNodeAction's IsReady / done count work.
- The first set start saves node states per anim (Start, FindClones, RestartClones) where CMission::ZAnimLoad saved them for both sets before.
- A stopped anim's sequences keep ticking while its particle sources run (SeqTick).
- Stop-on-exit sounds do not fade yet (part B's tick store); headset sounds without an instance are stopped on the headset.
- Re-rooting no longer skips a node that is the root already: the nodes are found again and the instance node made again each time.
- GetFractionalRotations: no NaN from acosf outside [-1, 1].
**Doubts for the coordinator**

- Data map: m_defuse 0x4761d4 is paired with 0x48e06c (exact) and 0x48e068 is new (seal_body.cpp); AnimSet::Load stores the defuse set at 0x48e068 and the restrained set at 0x48e06c, and seal_body's defuse states read 0x48e068. The marks follow the stores.
- Data map: FireStand 0x4750a8 (unsure) is 0x48cbb8; DeathStandChest03 / PistolDeathStandChest03 (removed) are 0x48cd7c / 0x48cd80 (new); the eight types 0x48ce5c .. 0x48ce78 have no rows (inside PistolLadderSlideLand's 34..36 bytes).
- The ZAnim version 33 against the port's disc data (above).
- The names of the 20 new AnimTypes, `m_restrained`, the end callback members and `fade_out_time` are guesses; `ClampedAcos` is a guessed inline.

## stage4-zBody.md

**Behaviour risks for stage 5**

- Overlays (BlendOverlayPreTick): Trigger and Tick no longer snap the body or start the interpolation; until zSeal's callers are worked an overlay starts and ends without the blend. The overlay's time now goes to SetTime without the `(n-1)/n` share, and SetTime clamps an unlooped anim at its last frame.
- CBlendOverlay::IsTriggerTime tests one bound only: an overlay callback whose time is anywhere before the step's end (forwards) fires at the first tick; it fires once (cleared after).
- IsDone needs the step to pass the quit time (strictly), one frame later in an exact hit.
- PopBlend now calls CZSealBody::BodySetState (it tells the seal's controller) where the prototype stored the state directly.
- BodyAddAnim for a ready common takes the base part from `m_root_part_id`; a common read through `CZSIScript::Read(CZAR&, int)` has byte 2 of the file's frame word there (normally 0, not -1; `stage4-zSoftImage.md`), so a later add without a "skel_root" object gets base part 0.

## stage4-zCamera.md

**Behaviour risks for stage 5**

- The camera's planes start at near 4 / far 300 regardless of CWorld::m_scale (the world's load normally sets them again: SetNearClip / SetFarClip from 0x1bf63c.. (release)); m_scrZ is taken from an unset m_vecClipVolume[0] in the constructor until the world sets the field of view (0x1bf5f4 (release)), as the release does.
- CAMERA_PARAMS' LOD_MULTIPLIER no longer changes the range scale at once: it takes effect at the next SetZoom (m_RangeScale = m_lod_multiplier / zoom).
- The third-person camera stays 0.5 (was 3) off walls and may now be stopped by camera-collide surfaces (the flag is on during the chord while the peek is 0).
- The first-person eye rises up to 6 when looking down.
- After a wiggle the screen offset keeps its last value (the release no longer zeroes it).
- The death camera: other flash timing, the heartbeat loops (once zFTS loads them), the orbit toward the killer without the old acos steering (multiplayer only), the tie point 8 lower for the dead player's seal before the death camera starts.
- The particles are fogged now (zParticle), through the release's VU0 routine and the camera's m_vu_fog; not yet seen in an emulator.

## stage4-zCharacter.md

**Behaviour risks for stage 5**

- The zSeal sound numbers now follow the release's table (above); the reader files name the sounds, so the loaded handles are right. The calls the release adds (CAiSEvent's 63 and 66) and PlayAiSound's second argument are still missing.
- Until zSound writes CSndGroup's override of the new virtual, a group sound marked type 3 gets it on the group itself while its members keep type 2; in the release the members get 3.
- AcquireSoundHandles now marks the teammate-down and player-down sounds type 3 too; the fallback sounds go to DAMAGE (58) and DEATH (59).
- ClearMultiplayerMessageSounds now keeps the message's first string (the prototype zeroed it) and drops the cached sound handle, which PlayRemoteMsg looks up again.

## stage4-zEntity.md

**Behaviour risks for stage 5**

- An entity's GetPosW is the position at the last refresh (PostTickAll, TeleportTo, DetachBody, a remote seal's PreTick), not the node's live translation: between a move and the next post-tick (and for a new entity before either, when it is 0, 0, 0) every reader sees the old value. The release's behaviour.
- Dropped weapons (60 s, from zSeal once it follows) and ammo boxes expire far from the point CMission::Tick passes, once Apps/FTS calls TickPickups; until then nothing expires.
- Three target lists are sorted per frame (was two), and the round robin's window covers short lists differently (the reversed CRobin test).
- An ammo box now goes when no entry has rounds left (was: when no entry had a weapon and ammo).
- A target update no longer survives a NULL entity (none is passed in the release's flow).
- An ammo box's animation is stopped on Destroy (zWeapon, 2026-12-03).

## stage4-zFTS.md

**Behaviour risks for stage 5**

- The single-player end: OnMissionComplete no longer starts the fade task; CCoreState::Tick's 1-second fade and EndMission end the mission. A death (the camera's FadeToEndMission) still uses the old task.
- Init allocates a 7.4 MB block (0x75e000, was 6.4 MB) and frees it itself right after the reader archives open (`_malloc` 0x1fb62c, `_free` 0x1fb68c (release)): the port's heap must have that much free at that moment.
- The AI parameters: respawn at least 10 s; recycle time / range equal the respawn values; the new light / limit parameters are read but nothing uses them yet.
- AI-map heights (ftsGetAltitudeApprox, ftsFixupAiMap) depend on zAI's `m_alt_quant` (set by CAiMap::Read): a map not read whole leaves it unset.
- Ladders: one per parent node, no normal; the demo's m8 has none.
- Nav point compass types +1 (10..33): the compass images must follow.
- m_load_ai is never set by Open any more; 0 is the release's own state, and with it the release's LoadVehicle loads every AI character (part B's behaviour risks).
- The win / loss timer stops while the player's controller is in a menu state 2-5 (CMission::Tick).
- Network: CMission::Tick clears the game timer valve on the session master only (0x1f900c (release)); the clients follow it through the game object.
- Save data: missions saved by the release carry the campaign valves; ai_difficulty is restored from "difficulty" (GameComplete), as the release does.
- m_load_ai 0 is the release's own state: only LoadVehicles writes it (`|= 8` when ftsPlayerCount >= 2, which never happens since nothing sets the count), so on a normal mission start the release loads every AI character, filtered only by `ai::isolate_character`. The port does the same (in the prototype 0 meant "player only"); the cheat bits 12 / 13 are never set.
- Breach actions: actions.rdr types are matched against "ACT_BREACH" now (see "Exact pairs edited").
- The controller: the pitch stick depends on AimMode's state; Init / SelectConfig write pad 0's response curves (pad 0 not tested for NULL, as the release).
- An action's IsReady stays false after its first run until zAnim calls OnActionDone (the callback is not hung on the anim yet); nothing in the port calls IsReady yet. Since zAnim part A (2026-12-04) the callback is hung and CZAnim::State calls it when the copy stops.
- Network only (not run): the vote rule (more than half), team chat, the join collision, the team unbalance valve gating the load, the per-field counters, the remote guy vector, the release's broadcast periods (the port builds no schedules).

## stage4-zGrid.md

**Behaviour risks for stage 5**

- The cells are placed from 0, not from the world's origin; nodes are still inserted relative to `m_origin` (as the release does).
- Clutter without DI (models with no DI in their tree) no longer collides, and the DI walks skip it; only the DI list is set up by InitDescendants*.
- The altitude ray is +-50000; nothing above 50000 is found.
- Character bbox hits are no longer recorded: the auto aim finds no character (zSeal follows).
- A sphere at an `m_NOTUSED` node is done there; GetBBox now gives a flagged node's parent box.

## stage4-zInput.md

**Behaviour risks for stage 5**

- The right stick (stick 1) now has power 3, the inertia step and the new presets; the left stick power 1, no curve. Dilate mostly scales by sqrt(2) and clamps (the truncated compare).
- A pad that fails to open is closed in place but stays allocated; CreatePad re-runs the constructor on it.
- The soft keyboard returns one key code per call from the library's report, no key repeat; in the port no keyboard is ever connected.
- Remote seals teleport through TeleportTo and ask for a new altitude instead of taking the received height.

## stage4-zMath.md

**Behaviour risks for stage 5**

- None from zMath itself: every function computes what it did. `NormalizeToTerrain` in zSeal now tilts by interpolated vectors rather than a scaled angle (a different curve for the same weight) and sets the root node's rotation, without the release's posture blend until zSeal is worked.
- The 16-byte alignment of `CQuat` and `CMatrix` (above) is compiled, linked and reasoned through, not run: nothing has been booted with it. The 64-bit accesses GCC now emits were checked only where raw data meets these types (two readers fixed), not one by one.

## stage4-zMPEG.md

**Behaviour risks for stage 5**

- A blocking movie now plays inside `CMPEG::Tick` with its own display loop, pad polling (CInput::Tick) and vsync pacing; "socom.pss" is always blocking.
- A decoder error longjmps out of the libmpeg callback into tickPss; the port's libmpeg (port/compat) must tolerate being left mid-call.
- The disc stream now needs the IOP's CD stream support (libcdvd `sceCdSt*`), not 989dstrm.
- fillBuff no longer waits for the background callback: IdleTick reads ahead every frame.
- The frame buffer is cleared to black (both pages) at every start.
- Other video modes (PAL) take NTSC's IdleTick pair in the port (the release reads uninitialised registers).

## stage4-zNetwork-b.md

**Behaviour risks for stage 5**

- zNetLoadIRX loads the modules on every call (no early return).
- network.rdr is no longer read. The connection type stays at the constructor's 0 (USB modem) and the world id at 10 when m_bNetCnfRequired is cleared.
- Offline, with a configuration required (the default), InitFromCombo raises MP_MEDIUS_ERROR with "The hardware "/" is not supported or not connected." once LoadConfigModules gets through, because the ezNetCtl stubs answer -1.
- zNetTick hands NetTick errors to the lobby, which can now reboot for an error of 32 or more (part A).
- Voice: a libptt that stops answering makes Tick report error 32 every tick, and UnInit reports 33. UnInit may sleep up to about 10 s waiting for the worker. theVoice now starts with channel 1 and net down (see below).
- The zAnim configuration screens do nothing until zAnim is worked (worked 2026-12-04; offline the list is empty). DeleteAll, SaveIfc, SaveDev, AddCombo, AddIfc and AddDev answer 0 (the command waits) as in the release.
**Doubts for the coordinator**

- Resolved after the check: 0x431a40 is the ezNetCnf client's bind (`ezNetCnfInit`, a new row); the earlier `AddEntry(` findings in zFTS no longer appear; m_isinit is one object.
- The data map's row 0x44c4b0 (`new`) names zanim_menu.cpp as owner; the object is defined and marked in zNetCnf.cpp.
- The new names are proposals or guesses (CloseInterface deliberately not the sheet's `Close`).
- ezNetCtlStatus's member names are guesses.

## stage4-zNetwork.md

**Behaviour risks for stage 5**

- Offline (the port): AuxInitNetwork still queues CONNECT_ERROR, but the release's ConnectErrorStateHandler now disconnects and raises MP_MEDIUS_ERROR "Unable to connect to server." on entry: the online menu shows that error instead of only "Connect Failure".
- The lobby encrypts (m_encryption): the key pair and the server key come from the offline stubs (zeros).
- RecoverFromNetError with an error of 32 or more reboots through theGame's CRebootState (once).
- The ladder positions count from 0 and show + 1; the clan ranks are asked for one member at a time.
- MediusLobbyWorldPlayerListResponse changed size: anything that still assumed 332 bytes is gone.
- The offline stub of the lobby player names request leaves `PlayerListRequestPending` set, exactly as the real library's failure returns do and as the prototype's stub did.
**Doubts for the coordinator**

- Settled by the coordinator: 0x3d2068 (release) is MediusVersionClient (the prototype's 0x3b2b00: a 40-byte copy of the version string, "...1.40.PRE8" at 0x47a800 (release)); 0x432590 (release) is a new function of the KM library, directly before KM_GetSoftwareID 0x432630 / KM_GetSoftwareKeyPair 0x43263c (release): it copies a 64-byte constant key (0x455c08 (release)) into the caller's buffer and returns -1 for NULL; its only caller is AuxInitNetwork 0x343f44, when theLobby +0x98 is set. Port name `KM_GetServerKey` (guess).
- Settled: rsaKeyPair is the same object in both (above).
- 0x341e40's name (row 69) and the PersistentGame constructor (row 70) are the user's; the other names are proposals.

## stage4-zNode.md

**Behaviour risks for stage 5**

- Character texture sets: a character's node now leaves only the first set that holds it, and empty sets are deleted every frame by RenderWorld (zRender already calls it).
- CRenderMap: the shadow range is 1.5 times the box (was 2) and the centre ignores the caster's rotation, while the box is still the caster's own until zSeal's GetWorldBounds exists: shadows of rotated or child-built casters may sit or scale differently from the release.
- Decals: removal is per instance id now (0 from the world and DeleteChild); a deleted child loses its decals; the decal pools are emptied by RemoveAll (zVisual, 2026-11-29).
- No CNodeEx hears moves any more (no override did anything with OnMove).
- CRipple::Init makes no pool: a ripple that ever ended would push into NULL; neither executable starts one.
- TickMPBomb / TickPickups (network only): the defusal node now comes from the last reticle hit (TickPickups), as the release.

## stage4-zParticle.md

**Behaviour risks for stage 5**

- (Done with zCamera, 2026-11-29: the particles are fogged now, by the release's VU0 routine; not yet seen in an emulator.) Was: no particle fog yet (F = 255). Untextured sprites have FGE with XYZ2 registers in both the release and the port: the GS fogs them with the last F it was given (the last XYZF2 or FOG write), not with the words they carry (the fog word, then 0).
- The particle depth, fades and source range are squared distances now (zAnim adapted here); the alpha / particle interleaving in CAlpha::Render follows the release's DrawRange quirk.
- DrawXZ, DrawStreaked and the rotated / sprite draws use the release's tighter screen guard bands (16000 .. 0xc180) and near limits; untextured quads are no longer skipped.
- Destruction shards: the split is now chance-driven by size; corner pieces share the middle's centre and motion. `ShardFix16` keeps the saturating conversion of the prototype's fptosi; the release's inline `cvt.w.s` saturates the same way on the R5900 (guess, not checked in an emulator).
- The box DI node now exists only for sources with a box (made on first use).

## stage4-zRender.md

**Behaviour risks for stage 5**

- `InterruptFromVIF1` now starts the GIF chain whenever the packet buffer has capacity; after `Flush` the swap leaves capacity 0, but a buffer emptied by `clear()` alone keeps its capacity with no chain: the port's `m_chainp != NULL` guard stays for that case.
- The texture-set deletion now runs every frame from RenderWorld (zNode not yet adapted: the wrappers still remove the node, so the behaviour is the release's). Done with zNode, 2026-11-29: the CAssetLib overload no longer removes the node and the wrappers remove it from the first set that holds it, as the release.
- The first grid walk takes ring 2 before the character textures are loaded; RenderNode no longer pushes identity node matrices (`m_mtx_is_identity` is now written every frame).
- The sort depth of transparent visuals is the scaled range squared (was z squared): the alpha order and its interleaving with the particles (whose depth is now the squared camera distance, zParticle) change.
- `numCharactersRendered` counts without reset (only the port's spawn hook prints it).
- The port runs the release's microcode now (it is uploaded and executed on the real VU0 / VU1): box hits no longer depend on a stale vf10.w (CDIBBox / CBBox::GetIntersect see exactly 1.0 on a hit), the polygon edge test's epsilon has the other sign (points on an edge count differently), the plane test's w threshold is set; the shadow-map pass no longer loops over a command's further shadow maps (whether the release's EE side still asks for more than one is zVisual's) and fades by the new factor. Slot 16 is not called yet (the fog stand-in).

## stage4-zSeal-a2.md

**Behaviour risks for stage 5**

- Crouch-to-prone moves 8 per anim loop; a zero TrueLoopTime would divide by zero (the release does not guard either).
- Bodies landing from a fall keep moving and probe walls; carried bodies with m_carry move unless stabbed / restrained / state 10; the altitude query flag survives standing still.
**Doubts**

- IsFalling / IsLandingFromFall inline rather than called (behaviour the same); the seal_body.cpp part should swap them in.
- The meaning of m_carry (carrier or carried) is taken from the existing source; the release only tests it for NULL here.

## stage4-zSeal-b.md

**Behaviour risks for stage 5**

- Landings now push the get-up from PopBlend (flag 0x2); falls, landings and jumps cut to the base; stunned seals can act unless falling. Remote seals skip CanCrouch / prone tests and land without popping.
- Crouched movement uses new sets and weights per quadrant; the fast crouch threshold is higher.
- Knife and restraint first align (sneak, homing) and act from the callback at fraction 3; only AI victims can be restrained. A blast's push is the in-air velocity alone, capped at 100.
- AIs stop at walls unless m_ai_no_wallstop (set by InitAiBrain); the bit is not cleared by the CSealCtrl ctor yet (seal_control's part).
- Resolved with part D (2026-12-05): HomingStep and Tick_0's end-of-homing block exist, so the callbacks AlignToStabBuddy, AlignToRestrainBuddy and a crouched CrouchToPickupBuddy set at fraction 3.0 fire when the homing ends (the second agent re-read the block in the release).
**Doubts for the coordinator**

- Settled (k37): +0xe70 is `m_crouchThrX` (the strafe throttle), +0xe74 `m_crouchThrZ` (the forward one); names swapped in zseal.h and seal_body.cpp, the compiled unit unchanged.
- RestrainBuddyCallback's class: the approved list says CZSealBody; written free, as PickupBuddyCallback (a tail jump with a0 / a1).
- FlingBody stores 50 x falloff only when the scaled dir.y is smaller (max) (0x27f9e8 .. 0x27f9f0 (release); corrected after k37).

## stage4-zSeal-c.md

**Behaviour risks for stage 5**

- SetWeaponInfoChanged resets the throw power on every item / ammo change (a throw held while a pickup arrives loses its power).
- Placing: C4 only on targets whose node extension is alive (breachables); claymores refused in deep water; the ground pick (GetPlacementPos) and the height check are new.
- The new fuse / removal times; the launcher's lob solve aims at the reticule's hit point.
- The player's grenade throw takes its trigger power from before the kit's power reset (fixed after k36: it had thrown with zero power every time); worth a boot check of throw range.
- Reload is not refused while climbing until IsClimbing / CanDoAction exist; the throw test still uses IsThrowing until IsReadyToFire exists; m_requested_from_pickup has no effect until ChangeWeapon takes it; the auto-aim point is never stored until CheckDIShoot is worked.
**Doubts for the coordinator**

- The names of the five new members and of the guessed functions; SolveLobAim declared static (HandleFireWeapon passes the body, not the kit, in $a0).
- The bit order of +1 bit 5 / bit 6: the new flag taken at bit 13 (the stores that set m_requested_item clear it; PickupAmmo's moved -33 -> -65 puts m_current_requested_ammo at 14).

## stage4-zSeal-d.md

**Behaviour risks for stage 5**

- (w37's, settled by w38) PostCheckDIDown no longer queries: the altitude is only the queued batch's (QueueAltitudeCheck in PostTick, the result in PostPostTick), so the ground lags one tick behind as in the release; a seal standing on a seal asks for a new query (SealProcessAltitude).
- The ladders work now: ImpactFront takes a ladder, CanTraverse refuses a used one (an AI only in mode 7, which the unworked seal_ai.cpp never sets: AI seals do not climb ladders until it is worked). UNTESTED (no ladder on the port's disc).
- GetCharacterHit only aims at AI seals that are targets of the player (m_targets, visible): remote players are never auto-aimed.
- CanChangeItem reads CSealCtrl::m_trigger through m_control for every seal.
- Reload: an unknown stance or an undefined anim now answers true (the kit then takes the rounds) where the prototype's NULL made the kit refuse.
- CRenderMap::Update's shadow box is now the caster's first child's subtree.
- WeaponHitAnim: remote seals play hits after 30 dead hits; no mirrored deaths; hits blocked during weapon changes.
- HandleGrenadeExplosion: no stun or damage outside the blast radius; the sight-line DI is kept from the constructor (HandleDamageExplosive, not worked yet, may still make its own).
- CreateNetWeaponPickup no longer removes the gun from the remote seal's kit.
- di0 / di1 allocate their 64 hits at static initialisation (as seal.cpp's chords).
- GetNearestBlockingHit takes the first blocking hit of each segment (the release's never-updated nearest; the flag is cleared per segment, 0x2a8828 (release)).
- A pistol picked up while a rifle is held hangs on the right thigh (m_rthigh), not the hips.
**Doubts for the coordinator**

- The guessed names (IsOnLadder, IsReadyToFire, IsClimbing, m_dropbombanim, m_fallwateranim, s_altitudeBatchAlloc, HandleStunFromHit's `strength`), DrawAutoReticle as a free function (BitmapReticule*, CZSealBody*).
- zseal.h's comment on m_deathHitCount says WeaponHitAnim "plays no more death anims from 30 on"; the release returns for a remote seal while the count is below 30 (part A's comment; not edited). w38: verified (0x29cd6c .. 0x29cd7c (release)) and corrected in zseal.h.
- w38: the guessed names AccumulateWorldBounds / GetWorldBounds (sheet 2) and the statics' names; the blend flag 2 tested by CanUseRestraint / CanUseCQB is the hit-reaction flag (WeaponHitAnim sets it on the hit blend it pushes, 0x29d900 .. 0x29d914 (release)); the CSealCtrlAi mode 7 (no name: the release's AI_MODE has a value past AIM_FOLLOW); HandleWater's fourth argument keeps the prototype's fence name (the release's mangled name is not known).
- w38: zAnim's ClampedAcos (zanim_sequence.cpp) returns `3.14159274f`, which this toolchain rounds toward zero to 0x40490fda (the release: 0x40490fdb); seal_env.cpp writes 3.14159275f. w37's HomingStep had the same literal; it calls ClampedAcos now.

## stage4-zSeal-e.md

**Doubts for the coordinator**

- AI_LOOK: TASK = 3 settled (nine pairings in seven functions); zai.h's enum unchanged.
- Menu state 5 unchanged (CZHudMissionCams::PlayCamera sets it in both executables; both test the range 2..5, ThrottlesPreTick 0x2924d8): stage4-Apps-FTS-game.md:51 closed.
- MenuStateIs's owner settled as seal_ctrl.cpp, flag owner-guess (it stands between the two files; its callers are only in zFTS).
- The new members' names (m_actionPressure, m_radio_channel, m_deep_sleeper, the task bits) are guesses.

## stage4-zSeal.md

**Behaviour risks for stage 5**

- A dead seal no longer comes back through SetHealth; Destroy clears the time of death.
- UpdateLODFlags: only three near seals lean / recoil / step, targets no longer get the player collision flag (this body does): crowds may clip.
- The zoom views run the "zoom_control" anim from the release's zanim data (absent in the prototype's archive: GetAnim returns NULL, harmless).
- The ladder index stays 0xffff until the seal_env part's ImpactFront stores it, so ReleaseLadder does nothing yet; the altitude batch stays empty until QueueAltitudeCheck exists.
- IsStanceBlocked is false until GetNearestBlockingHit exists (prone never refused).
- ComputeNextPosition: see `stage4-zSeal-a2.md`.
- AnnounceKill also runs from CQB kills now (network only).
**Doubts for the coordinator**

- The names of every new member and of the guessed functions above.
- Tick's kit flag (CZKit byte +1 bit 7): settled, it is `m_heartbeat_enabled`.
- GetFollowState's remote branch is dead in the release (written without it).
- Data map (settled by the regeneration for Tick's statics): CollidePlayers' 0x48d990 sits in curChord's row; s_rootUp's first word in l_int's row.
- `sed` was used once on seal.cpp (three call lines `StopZoomAnim(this)` etc.), against the "Edit tool only" rule; the change is three tokens on three lines.

## stage4-zSound.md

**Behaviour risks for stage 5**

- `CleanupInstances` hangs on a non-empty list (as the release would); nothing calls it yet.
- The four new 989snd commands go to the disc's 989SND.IRX; whether the prototype disc's module knows commands 22-24 and 80 is not checked. Pause / resume / stop-all now depend on them.
- A waiting PRIORITY stream keeps the caller's position pointer until the next PostTick.
- NetOpen now always streams (2 streams); HQ streams duck groups 0-5 until released.

## stage4-zSystem.md

**Behaviour risks for stage 5**

- Video now starts inside zSysInit (RebootIOP's first boot: zVid_Init, zSysReset, zVid_Open, the loading screen and a swap without FIFO start or frame kick), before C2D, textures and the renderer exist. zSysReset no longer calls sceSifInitRpc.
- zSysFifoEnd now kicks the brightness sprite whenever the brightness is not neutral: the tuner becomes visible in the port for the first time.
- In menu mode the FIFO kick waits for the ring to drain completely; nothing sets the mode yet (CMenuState waits for Apps/FTS), so the port keeps the old wait.
- CSched_Manager::ClearFreeList(true) reallocates every node of the task list.
- The headset audio calls reach the offline `lgAud*` stubs (Port stubs); LGAUD.IRX loads as an offline module.
- The power-off thread no longer prints; the DMAC bus-error handler is gone (a chain error is no longer trapped).

## stage4-zTexture.md

**Behaviour risks for stage 5**

- The texture upload depends on the zRender change above; until then the port uploads no batch through InterruptFromVIF1.
- `MakeChain` now writes into reserved but unsized room of a `std::vector` (as the release does with MSL's vector); with GCC's libstdc++ that works (the storage exists) but is outside the vector's contract.
- Select packets are rewritten only when they changed, and UpdateTextureSelects ends with `sync`.

## stage4-zTwoD.md

**Behaviour risks for stage 5**

- UpdatePos measures differently (rounded scaled glyph widths, no right kerning): string lengths, centring and the message queue's line cut change on screen.
- Add_Message drops a message it cannot cut at a space, and cuts 8 units earlier.
- Clear_Messages leaves the queue without a font: no message shows until Init runs again (as in the release).
- SetString's case-sensitive compare now reloads text that differs only in case.
- The right-aligned flag is never set until zUI's specs carry it.

## stage4-zUI-b.md

**Behaviour risks for stage 5**

- Every menu switch now waits three frames with the screen black (fader opaque, backplane hidden); the menu takes no pad input meanwhile.
- Background movies of TYPE MPEG no longer loop (only MPEG_LOOPING); OnPop restarts a running movie from its start.
- Designs with USES_MEMCARD run CMemCard::Init (the port's card layer), the next design without it Uninit.
- LEFT / RIGHT no longer move between a menu's controls; in the keyboard L2 / R2 move the cursor (L1 no longer); IgnoreUnchangedString keyboards cancel an unchanged text.
- PreGetSprPacket skips re-uploading the same texture: a texture changed in memory between two draws would show stale.
- Until zAnim follows: the port's stick presets write STICK_ACCELERATION, which no tuner listens to (the inertia preset is lost), and UISwitchMenu's LOAD_SCREEN / MENU_SCREEN switch without SwitchMenu's delay.
- Both sticks share STICK_SENSITIVITY / STICK_INERTIA / STICK_DEADZONE; music starts at 0.85; the sound and dialog tuners drive groups 3 .. 6 too.
- The release's CTeleType inline constructor leaves m_pause unset (the port 0); CUIVariable::Format gives array elements run together.

## stage4-zUI.md

**Behaviour risks for stage 5**

- SCROLLINGTEXT controls show nothing of their spec (the release's empty LoadSpec).
- The map control's stick zoom needs SetNode (part B); without it the port zooms nothing.
- Uninitialised in the release, zeroed in the port: C2DButton::m_currentState, the list box's and slider's repeat times, CWrappedText's arrow places; the list box arrows' alpha when no row is selected (a register left over in the release, 128 in the port).
- List box ANIMATIONS items with a STATE other than FALLING (held, released) now run.
- RIGHT_JUSTIFIED text and column SCALE now take effect (C2DString's right alignment, zTwoD).
- The list box's rows and arrows are fainter (80) and rows far outside the window are skipped.

## stage4-zUtil.md

**Behaviour risks for stage 5**

- Every refused card call now runs the menus' MEMCARD_ERROR animation; in the port the layer answers -100 for every call before a bound client (libmc.c), so a card call made before Init binds would show the error; a failed bind shows it four times on every Init (the four CheckCard asks).
- Init now polls the card four times on every call (not only the first) and waits once; CheckCard alternates the port between 0 and 1, so it asks slot `m_card_slot` of both ports in turn.
- mkdir and chdir answer true even when the card refused the result (the caller sees success, the error animation runs): a menu script that branches on chdir can write a save into the card's current directory (the release's own behaviour).
- A successful options load runs the LOADED_FROM_MEMCARD animation.
- The icon title reads "SOCOM: U.S. Navy SEALs" in the card browser.

## stage4-zVehicle.md

**Behaviour risks for stage 5**

- Turrets now see through any cell that is not inside regardless of their view cone, and fire as soon as the trigger and timer allow (`always_aimed` makes every turret count as aimed): the release's behaviour, but a visible change from the prototype.
- Until zSeal writes IsTargetValid, the alive test stands in. The release's check (0x300940) answers false for no entity, a dead one (+221 bit 3), or a seal (+16 == 2) whose controller (+0xc0) is an AI (its virtual +0x30 true) and whose AI object (virtual +0x38) has bit 0 or 1 of its +0x281 set. So the stand-in gives the same answer for every non-seal and every unflagged seal, and only wrongly accepts such flagged seals.
- No shot (and no new fire wait) when the projectile pool is empty.

## stage4-zVideo.md

**Behaviour risks for stage 5**

- Video starts inside zSysInit (RebootIOP's first boot), before C2D, textures and the renderer; its swap neither enables the FIFO nor kicks a frame. The port's first in-game swap is the first frame kick.
- Every frame packet now carries a ZBUF_1 and the clear sprite is sent separately; FrameRestore sends only the set-up part. The z-test packets have no context-2 registers: anything that drew with context 2 relied on the prototype's.
- The brightness sprite is drawn for the first time (from zSysFifoEnd), with the stronger 204.8 factor.
- DTV480P runs on a 31500 H-blank clock; the movie path in DTV480P copies the render buffer with finalcode, whose sprite corners only the cinematic state sets (not written yet).
- `procTime` lags one frame for the limiter and the dynamic LOD.
- The first swap divides by a `procTime` of 0 (limiter and dynamic LOD), as the release does.
- The port still has COurGame::StartEngine's `RestoreImage`, so the loading screen is read twice until Apps/FTS is worked, and that swap no longer flips (`(false, true)`), so the second copy is never shown. (Gone with Apps/FTS, 2026-11-28: StartEngine no longer reads it.)
- `blankDisplay` is set only by CCinematicState::UnInit and cleared only by CCoreState::Tick (and zVid_Init): neither writer is in the source yet, so the blanking path is not reached.
- zSysFifoEnd also runs inside zVid_Swap's movie path, so the brightness sprite can be kicked twice on movie frames, as in the release.
- Until the cinematic state calls `zVid_SetOffset` / `zVid_SetScissorRect`, finalcode's copy sprite keeps its full-screen defaults.
- CCinematicState::Tick passes `true` where the release passes `!flag` (Other modules must follow).
- A failed zVid_Assert does nothing in the port until Reboot exists (the release reboots). Reboot exists since Apps/FTS, 2026-11-28: a failed assertion now reboots (stage4-Apps-FTS.md).

## stage4-zVisual.md

**Behaviour risks for stage 5**

- Mesh decals are new and untested: the decal block layout (VIF codes, the program numbers 1 / 2 / 5 / 6 of the VU1 microcode) is written from the instructions only; a wrong word would draw garbage on skinned meshes hit by blood or bullet decals. The builder holds 296 groups and the `locals` table 296 vertex numbers; the 85-index limit keeps them within bounds as in the release.
- CVisual decals keep their position (CDecal::m_pos) without a known reader.
- AlphaEnable now turns the z-test-on-write off when alpha is on (the release's choice).
- GetChainData's shorter base chain changes what VuUpdate sends for visuals with subfaces.
- VuLightMap's scale colour changes light-map colours whenever m_applyScaleColor is set.

## stage4-zWeapon.md

**Behaviour risks for stage 5**

- Blasts now reach their proximity hits one per tick (up to 127), each after a line test from the blast through the materials (penetration scales the radius^2); a direct-fire DI is held per detonating projectile. With the 60 direct DIs taken a blast applies no hits at all.
- A projectile's slot is freed only through the to-be-removed state: HandleTimers never returns 1 now (the PostTick's result is false while the slot lives).
- AI accuracy is computed from the range (GetAccuracy was 1.0), with new AI range defaults.
- HandleImpact walks a person's node to the top without a NULL test of the first parent, and calls IsGrenadeLauncherAmmo on an unchecked dynamic_cast (both as the release).
- `m_nohit_time` has no writer found: if one exists elsewhere, hits are skipped while it runs.
- ClearTimer's callers in zSeal still pass nothing (NULL): they clear any registered timer.
- Tracers: every weapon but pistols, sniper rifles and the two silenced ones may fire them (was: every weapon from id 30 on, the sniper rifles included).
- Placed C4 / claymores detonate when the node they were placed on goes inactive; attached charges follow their node.
