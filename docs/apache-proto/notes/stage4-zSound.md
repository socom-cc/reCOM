# Stage 4: gamez/zSound (SOCOM 2 prototype)

Files: `src/gamez/zSound/` (`zsnd_ambient.cpp`, `zsnd_dbg.cpp`, `zsnd_queue.cpp`, all three new; `zsnd_csnd.cpp`, `zsnd_csndgroup.cpp`,
`zsnd_csndinstance.cpp`, `zsnd_csndsequence.cpp`, `zsnd_jukebox.cpp`, `zsnd.h`) and 989snd's client `port/compat/snd989.c`.
Map rows: 104 deviating, 70 new, 24 removed, 18 exact. Written 2026-12-23.

Second agent: 2026-12-23. No fault in the module. Corrected in the port's 989snd client: with SOCOM 1's sound module the master volume goes to
its group 8 again (SOCOM 2's game says 16). Three things it found missing are in "Open points" (the menu's tick, the headset's rate, `ActExecCueScaryMusic`).

Method: every deviating and new authored function read in the instructions of `s2_proto.elf`, then nearly all of them run against our
compiled source (see Checks). Ghidra read-only. Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**Finding sounds.** The map `sound_map` is gone. A sound, or a group, has the CRC32 of its name (`CSMHash`, zUtil) in +0x20; `m_soundlist`
is kept sorted by it (`AddNewCSnd` 0x345770) and searched by halves (`FindSoundByHash` 0x346520, `GetSoundByName` 0x346570). A set's entry
may start with a number, which is then the hash itself. Names, streams and subtitles are no longer copied: they point into `sounds.rdr`,
which stays loaded.

**The tags** (`LoadCSnd` 0x344fd0). New: AMBIENT, LINK (another sound that plays first, at the same volume), HS in the ST block (a headset
line; was HN with a name of its own). DUP is gone: every sound takes a number in its bank. SUBTITLE is a key of the string table now.
The flags are bits of +0x24 (`CSnd`) and +0x18 (`CSndInstance`).

**Sets and groups.** The choice of the sets lies in zSound now: `LoadMissionSounds` (0x345b70) and `LoadMissionSoundGroups` (0x345f70) take the
mission's name. GROUPS in `sounds.rdr` holds named lists; `LoadSoundGroups` (0x349060) reads one of them.

**Voices by language.** `OpenVoiceArchives` (0x343ba0) opens `VAGS_<language>.ZAR` next to `VAGSTORE.ZAR`. `vagReadOffset` (0x343a70) says in
which of the two a stream lies (1 or 2), and `StreamSoundVolPan` (0x343e60) takes each of the two streams from its own archive.

**Reverb.** A mission has two lists, IndoorReverb and OutdoorReverb (`LoadReverbLists` 0x3431c0, up to 10 entries of Depth and Seconds).
`PostTick` (0x343390) takes the entry of the ground under the camera (`m_reverb`), indoors or outdoors. Only the second core has reverb.
`SetAutoReverb` (0x3432e0) and `GetReverbDepth` (0x343300) are for the movies.

**Ambient sounds** (`CSndAmbient`, `zsnd_ambient.cpp`). A bank sound with AMBIENT that is played in 3D is kept in a list. Every two seconds
`Tick` stops those out of hearing and starts those that came into hearing again.

**The voice queue** (`CSndQueue`, `CSndVocalQueue`, `zsnd_queue.cpp`). Lines that characters say one after the other: 30 entries, each with
the time it may wait at most. `CSnd::QueueVocal` (0x3443d0) and `RemoveVocal` (0x3443c0) are the way in.

**Jukebox.** Four playlists: STEALTH, FIGHT, MED_FIGHT, HEAVY_FIGHT. `IsInFight` (0x349bd0) takes the number of enemies who are aware of the player
and makes a level 0 to 3 of it; another level changes the music during the fight.

**989snd.** `snd_StartSoundSystem` has an argument, `snd_PlayVAGStreamByLoc_CB` one more; two calls are new (commands 100 and 78). Streams have
0xb000 bytes; in a net game there are four.

## Sound data

What was read: SOCOM 2's prototype data (one mission, M51). `SOUNDS/VAGSTORE.ZAR` (2715 keys, `.vag` and `.vpk`), `SOUNDS/BNKSTORE.ZAR` (banks HUDUI,
M51_am, M51_fx, M51_vc), `SOUNDRDR.ZAR` (`sounds.rdr`), `SP/M51/READERM.ZAR` (`sndjukeboxm.rdr` with all four playlists, the reverb lists).
- The finished code finds in it all sets and groups it asks for. The archive format is the one zArchive reads. There is no `VAGS_<language>.ZAR`
  in it: all voices come from `VAGSTORE.ZAR`, as in the target. This was checked by reading the files; nothing was played.
- Its `989SND.IRX` needs `SOCOM_PORT_SND989_SOCOM2` when `port/compat/snd989.c` is compiled; on by default since stage 5 (`port/CMakeLists.txt`).
  Without it the client speaks to SOCOM 1's module: a start command of 4 bytes, a stream command of 7 words, commands 78 and 100 not sent.
  SOCOM 2's module then reads the stream's flags from behind the command: voice lines loop or never end.
- With SOCOM 1's data, which our build loads today, the code runs but finds less:
  - no groups, because GROUPS is a flat list there;
  - the sets VOICE, WEAPONS and the missions' `_vce`, `_efx`, `_amb` are not loaded, so most of a mission's sounds are missing;
  - lines with HN and no HS do not go to the headset;
  - the mission's Reverb tag is not read, so there is no reverb;
  - no MED_FIGHT and HEAVY_FIGHT music: a fight of these levels starts no music.

## Guesses

Names made up here:
- `zsnd.h`: `m_voiceArchive`, `m_voiceoffset`, `m_linked`, `m_hash`, `m_isAmbient`, `m_played`, `m_fightChanged`, the members of `CSndBankRec`, `CSndAmbient`,
  `CSndQueueEntry`, `CSndVocalQueueEntry`, `CSndQueue`, `CSndVocalQueue`.
- `zsnd_csnd.cpp`: `g_iCurReverbDepth`, `g_iIndoorReverb`, `g_iIndoorReverbCount`, `g_iOutdoorReverb`, `g_iOutdoorReverbCount`, `g_IndoorReverbTimeVec`,
  `g_IndoorReverbDepthVec`, `g_OutdoorReverbTimeVec`, `g_OutdoorReverbDepthVec`, `g_VocalQueue`, `snd_reverb_off`, `snd_set_up_system`, `snd_middle`, `snd_tag_string`.
- `zsnd_ambient.cpp`: `g_AmbientVec`, `g_AmbientPlayingVec`, `g_AmbientStoppedVec`, `g_fAmbientTimer`, `snd_listener_distance_squared`, `snd_in_hearing`.
- `util_statemachine.h`: `CSMHash::m_hash`. `989snd.h`: `snd_SetOption100`, `snd_SetGroupVoiceRange`.

Not known: what `UpdateWorldBBox` (0x343340) is for; who reads `m_played` (nobody in zSound); what option 100 does.
`CSndAmbient::Unload1` and `Unload2` are static here because the caller passes nothing.

## Quirks of the target kept in the source

- An ambient sound that goes out of hearing is stopped and its instance let go, not released. A start that fails counts as playing.
- `CSndVocalQueue::Stop` lets its instance go as well, and `FreeEntries` leaves `m_instance`. `PlayNext` drops lines that waited too long only
  at the front of the queue.
- A bank's name of 15 characters has no end in `CSndBankRec` (`LoadBank`).
- The constructor of `CSnd` leaves `m_linked`, `m_isPriority` and `m_isLooping` unset.
- `AddNewCSnd` searches twice without using the result.
- `StreamSoundVolPan` starts at sector 0 of the archive when the voice archive's place is not known. `vagReadOffset` searches a second time
  when the name is in neither.
- `Close` leaves the reverb lists. `PlaySound3D` applies the sound's own and the master volume twice.
- A request for fight music at level 0 plays the stealth playlist.
- `CleanupInstances` never ends when the instance list is not empty, as in the release (caller: `CMission::Close`, zFTS). `RemoveFromList` compares
  with the list's end after it has passed it.
- `SetPan` and `SetPitch` wait without limit for the IOP's answer.
- `snd_parent_is` reads the type through a NULL pointer, so `Remove` by type and `AwarenessUpgrade` never stop anything.

## Where the source stands apart from the map

- `CSnd::CalcVol` and `CSndInstance::FadeTo` are gone in the target (in line in their callers); ours stand as inline functions.
  `InitInstance` and `CleanupLoading` are gone altogether.
- `CSndInstance::DebugSoundList` moved to `zsnd_dbg.cpp`.
- 0x558994 has a pair in the data map that is wrong: it is a word of 989snd (`gReturnValuesPtr[1]`). 0x5589b0 (`m_voiceoffset`) and 0x5598a0
  (`g_iCurReverbDepth`) have no row. 0x5c7970 is zUtil's `CFileIO::m_file_version`.
- `CSMHash`'s comparisons (0x3464d0, 0x3464e0) are rows of `zsnd_csnd.cpp`; ours stand in `util_statemachine.h`.

## Touched outside the module

No marks; the rest of each function is owed to the module's own work.
- `gamez/zUtil/util_statemachine.h`: `CSMHash` got its member, a constructor and the two comparisons.
- `gamez/zFTS/fts_mission.cpp`: `PreOpen` reads the reverb lists (0x2260ec); `Open` takes the sets and groups from zSound (0x2255dc). `TickInFirefight` gives
  the jukebox the number of aware enemies, again every second (0x21e038). Without the repeat the jukebox would take each tick for a new
  level and start the music over and over.
- `Apps/FTS/state/st_menu.cpp`: `SetupSoundGroups("UI")`, twice (0x4b8f4c, 0x4b8720).
- `Apps/FTS/game/headset.cpp`: the headset's streams by `m_stream1name` in either archive (0x34b870, 0x34baf0). An offset of 0 in the sector is still
  taken for "not there", as in the target.

## Checks

- Compile sweep: all 253 units of `src/` (174 of them see a changed header), 0 fail. `port/compat/snd989.c` compiles with and without
  `SOCOM_PORT_SND989_SOCOM2`. The program was not linked or started here.
- Test hooks, with and without the trace: 40 of 41 compile. `spawn/hook_spawn.cpp` does not: `CDynTexList`'s lists are private (zTexture's, not
  this module's).
- `srcmarks.py --lane apache-proto --check gamez/zSound`: ok; the other modules of `stage4-modules.tsv` ok; `srcmarks.py --all` exit 0, in both lanes.
  `literals.py`: 1029 literals, 0 off. `audit docblocks`, `audit source-trace`, `audit docs --strict`, `guard provider`: ok.
- `diff4.py` was read for every "compiler only" mark; `strcmp.py`: the strings differ only where the code does.
- Sub-word loads and stores: kind and offset of each compared between the target's functions and ours. What differs are flags that we read
  as a word's bits, the target as a byte's.
- Emulator, the target's instructions against our compiled source, each step's calls into 989snd and other modules, results, instances and the
  module's variables compared word for word. No tolerance is used anywhere, for floats neither. The first runs compared the listener's matrix
  rounded to three places; that was corrected and the runs were repeated.
  - Random mixtures of plays (2D, 3D, streamed, linked, one-shot, ambient, headset), answers of the IOP in and out of order, ticks, volumes,
    fades, reverb lists, the voice queue, jukebox: 176 runs, 28130 steps, 0 differ.
  - The jukebox by itself with long lists, long groups, group volumes, pause, reboot: 30 runs, 3947 steps, 0 differ (before that, 140 runs with
    18430 steps and the looser matrix).
  - One by one: 16 mission names, the sorted list and its search, `vagReadOffset`, eight languages with and without archives, fight levels 0 to 8, a full
    voice queue, ambient sounds near and far, the module switched off: 854 steps, 0 differ.
  - To see whether the test notices a fault, 26 single instructions of the target were changed, one at a time: three short random runs
    noticed 22. The other four are the choice of Italy's archive (the one-by-one test's), a call that has no effect (`Remove` by type), and two in
    library code.
- 87% of the module's instructions ran. No run reached:
  - `UpdateWorldBBox` beyond its first test, `IsInside` and the ground's reverb index, which the test sets itself;
  - `CleanupInstances`; the pause flags of an instance (`m_pauseASAP`, `m_continueASAP`), which nothing sets; the base versions of `CSndQueue`'s
    virtual functions and `CSndQueueEntry::Play`;
  - the reading of `sounds.rdr` in `UIOpen`, `Open` and `NetOpen` when it is not loaded yet; the static initialisers; the growth of long vectors and lists (library code).
  These were read.
- The edits in `headset.cpp`, `st_menu.cpp` and `fts_mission.cpp` were compared by reading only. 989snd's module, the archives and the CD are stand-ins.
- Where the last register of a stream command is never set in the target (no second stream), its lower half was left out of the comparison.

## Open points

- Apps/FTS, `st_menu.cpp`: the target loads the set UIVOICE too, twice, and its reboot handler sends option 100, the voice range of group 1 and the
  reverb type of the second core. Ours still sets the type of both cores.
- Apps/FTS, `st_menu.cpp`, `CMenuState::Tick`: the target calls `CSnd::PostTick` (0x4b82d4) and then `TickGroupVolTemp` (0x4b82dc); ours still calls
  `CSndInstance::PostTick`. So in the menu the jukebox, the waiting streams, the ambient sounds, the voice queue, the headset and the reverb are not
  ticked, and the fade of the groups only once instead of twice.
- Apps/FTS, `headset.cpp`: the headset's stream runs at 22050 Hz (0x34c61c, 0x34bc4c; `FindDevice` 0x34c650 asks for it too), ours at 11025: SOCOM 2's
  lines would play at half speed (not to be heard today, the port's headset is a stub). Our emulator test wrote the target's rate into both logs.
- Apps/FTS/hud: `ActExecCueScaryMusic` (0x4ed770) plays a piece through the jukebox; our source lacks it.
- Apps/FTS, `headset.cpp`: the target remembers the playing sound and entity (+0x38, +0x3c), has another state 4, and opens its stream only after
  a network test. `Headset::GetLastSound` (0x34b3f0), 0x34c360, 0x34c880 and 0x34c890 are not written.
- zCharacter `PlayAt` (0x281f48, 0x281fb0) calls `QueueVocal`, and zSeal `OnDeath` (0x28cff8) `RemoveVocal`. Ours do not yet, so the voice queue is empty
  in our build and characters' lines still play at once.
- zMPEG: the first core's reverb is not turned on any more, so nothing of it is left on after a movie. `Close` still clears
  `g_iCurReverbDepth`, as the target does.
- Not run in PCSX2. Only a boot with SOCOM 2's data and `989SND.IRX` can show whether commands 78 and 100 and the new arguments work.
