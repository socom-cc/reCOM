# Stage 2: placement and naming, decided with the user

The functions without an owner file are taken run by run in address order (the table of runs is in
the coordinator's report of 2026-12-17; `build/apache-proto/cleanup/owners.py` prints it). For each
run the code is shown as typed code, then the user decides the owner and the names. This note
records the decisions; the rows are in `settled-pairs.tsv`.

## Row 1: 0x2031b0-0x203780, `zar_search.cpp` (2026-12-17)

`zar::CKey` gained a recursive release of its children. The destructor now calls it
(`Release(false)`), and `Release(true)` deletes the whole subtree; SOCOM 1 did neither. One level of
the recursion is inlined into the function itself. Eleven out-of-line copies of library inlines
follow it (allocator deallocate, one-word swaps, `for_each`, clear-and-free, `clear`), called by
nothing else.

Owner: in SOCOM 1 `CKey::InsertKey` and the two `CKey` constructors stand one after another in
`zar_search.cpp`, and `~CKey` is among `zar_main.cpp`'s code. In SOCOM 2 the new code and `~CKey`
stand between `InsertKey` (0x203170) and the constructors (0x203810, 0x203830). The user agreed:
all 14 new functions and `~CKey` belong to `zar_search.cpp`.

Names (the coordinator's, accepted by the user; the image has none): `zar::CKey::Release(bool)`
0x2031b0, `DeleteKey(CKey*)` 0x203710, `ReleaseKey(CKey*)` 0x203750. Whether the last two are
functors or static functions is not known.

```tsv
0x2031b0	new	zar::CKey::Release(bool) (name proposed by the coordinator, accepted by the user 2026-12-17): releases a key's children recursively, deleting them when the flag is set; one level of the recursion inlined (920 bytes; iterator helpers 0x1ff7e0..0x1ff880, the per-type vector helpers); callers 0x1fee40, 0x203710, 0x203750, ~CKey 0x203780	coordinator	2026-12-17	src/gamez/zArchive/zar_search.cpp	guess
0x203710	new	DeleteKey(zar::CKey*) (name proposed by the coordinator, accepted by the user 2026-12-17; functor or static function): if the key is not null, Release(true), then delete; caller 0x2031b0; the tool's pair with CKey::CKey() is wrong: the constructor is 0x203810	coordinator	2026-12-17	src/gamez/zArchive/zar_search.cpp	guess
0x203750	new	ReleaseKey(zar::CKey*) (name proposed by the coordinator, accepted by the user 2026-12-17; functor or static function): if the key is not null, Release(false); its address is passed to the for_each 0x203680 inside Release	coordinator	2026-12-17	src/gamez/zArchive/zar_search.cpp	guess
0x2031b0-0x203780	-	the user's decision 2026-12-17: CKey::Release, its out-of-line helpers and CKey::~CKey stand between CKey::InsertKey and the CKey constructors, which are zar_search.cpp's in SOCOM 1 and adjacent there; ~CKey moved here from zar_main.cpp	coordinator	2026-12-17	src/gamez/zArchive/zar_search.cpp	
```

## Row 2: the zBone unit, 0x205410-0x206080 (2026-12-17)

`CScriptArchive` grew from 196 to 252 bytes and there are two of them: `boneArchive` (0x563270,
the prototype's) and a mission archive (0x563380, loaded from `motion_s.zar`), with a pointer to
the current one (gp-0x68e8). The prototype's two globals of `bone_init.cpp` moved into the class:

| Offset | Member | Evidence |
|---|---|---|
| +0xc8 | `pBuffer_MotionRdr` | `zBoneOpen` 0x2059b0 and the mission loader 0x205800 store `m_archive.ReleaseDataBuffer()` there, the prototype's statement; `zBoneUnloadAll` frees it citing `bone_init.cpp` line 135; `CCinematicState` reads it through the getter 0x205780 where SOCOM 1 read the global |
| +0xcc | `Sizeof_MotionRdr` | both loaders store the archive's data-buffer size there, the prototype's statement; getter 0x205770 |

The user decided that the two members keep the prototype's global names. The first sketch shown
to the user had invented names for them; the prototype's source settled it. Rule taken from this:
before a member or function of a SOCOM 2 body is named or described, look for what the same data
was in the prototype (symbols, `src/`).

New members, names the coordinator's and not decided: +0xd0 script count (16 bits), +0xd2 flag
byte (bit 2 = archive open), +0xd4 the motion rdr, +0xd8 and +0xe4 two vectors of the same element
type (the elements of the first are deleted by 0x207080), +0xf0 a vector of blocks freed with
`operator delete`.

Row 2 itself (0x205db0-0x206080) is twelve out-of-line vector helpers (destructor, swap, clear,
constructor for each of three vector types; callers `zBoneUnloadAll` and the static initialiser)
and four functions: 0x206050 returns the mission archive, 0x206060 `boneArchive`, 0x206070 sets
the current archive, 0x206080 returns the current archive or `boneArchive`. 0x206080 stands where
the prototype's `zBoneInit` stood, directly before `si_object.cpp`.

The boundary between the two files (the user's decision, on the coordinator's proposal): no file
name is cited between `~CScriptArchive` 0x2055b0 (`bone_archive.cpp`) and `zBoneOpen` 0x2059b0.
The field initialiser 0x205720 works on `this` and goes with the class's members; from 0x205770
on the functions take no object and hard-wire one of the two globals, as the prototype's
`zBoneClose` and `zBoneLoadAll` did. The string pool follows the code order and draws no line.

```tsv
0x205770	new	returns boneArchive.Sizeof_MotionRdr (+0xcc; the prototype's global of bone_init.cpp, now a member, name kept by the user's decision 2026-12-17); caller CCinematicState::Init, which discards the result	coordinator	2026-12-17	src/gamez/zBone/bone_init.cpp	
0x205780	new	returns boneArchive.pBuffer_MotionRdr (+0xc8; the prototype's global of bone_init.cpp, now a member, name kept by the user's decision 2026-12-17); callers CCinematicState::Init and UnInit at the places where SOCOM 1 read the global for WriteGsMemory and ReadGsMemory	coordinator	2026-12-17	src/gamez/zBone/bone_init.cpp	
0x205410-0x205720	-	the user's decision 2026-12-17: the CScriptArchive members (the script search, the motion-rdr helpers, LoadAll, the destructor that cites bone_archive.cpp, the field initialiser 0x205720, which works on this) are bone_archive.cpp; no file name is cited after 0x2055b0, so the end of the range is by the member / free-function split	coordinator	2026-12-17	src/gamez/zBone/bone_archive.cpp	guess
0x205770-0x206080	-	the user's decision 2026-12-17: the free functions on the two archive globals (getters, mission close and load, zBoneOpen, zBoneUnloadAll, which cites bone_init.cpp), the vector helpers only they and the static initialiser call, and the four archive accessors up to si_object.cpp are bone_init.cpp; the start of the range is by the member / free-function split	coordinator	2026-12-17	src/gamez/zBone/bone_init.cpp	guess
```

## Row 3: the persona unit, 0x239670-0x23b260 (2026-12-17)

**Owner (the user's decisions).** The "Blather" block 0x239670-0x239980, row 3 itself
0x239a70-0x23a110, `CZNetGame::NetworkTeam` 0x23a140, `CZNetGame::SetE3Index` 0x23a300 and
0x23a310 are all `fts_net_persona.cpp`. Evidence:

- Code: they stand between `CZPersonaState::ClearPersonaList` (0x239a00) and `IsVotedOut`
  (0x23a360), both that file's. `NetworkTeam` and `SetE3Index` left `fts_mission.cpp`: their SOCOM 1
  neighbours `MPMajorGameState` and `SetE3RoundCount` are at 0x220120 and 0x2201a0 with nothing
  between them.
- Data: the uninitialised small data lies unit by unit in code order (game state 0x559330..,
  `fts_net_bomb.cpp` 0x559390-0x5593a4, persona 0x5593a8-0x5593f4, then `fts_controller.cpp` from
  0x559400). The persona block holds the eleven field ids of `zNetRegisterPersona`, the team counts,
  the E3 index word 0x5593f0 (`SetE3Index`) and the team word 0x5593f4 (SOCOM 1's
  `CZNetGame::m_net_team`, read by the team queries, written by `NetworkTeam`).
- The Blather block's two statics (0x5593f8, 0x5593fc) follow the persona statics although its
  code precedes the persona code, so it is not a unit of its own between bomb and persona. The
  user first proposed a new file `fts_net_blather.cpp` and then agreed: it is persona data (the
  five SOP strings were `PersonaSoup1..5` in SOCOM 1) in the persona file. That a unit's statics
  lie together is assumed, not proven.

**The swap byte.** gp-0x66b4 (0x55933c, in the game-state unit's data) says the sides are
exchanged. Default 0. Writers: 0x2370e0 (from `GameSignalPacketHandler` and from 0x2328d0, which
flips it for the UI command `ClanGameSwapSides` "FINISH") and `RemoteGameUpdateCallback` (bit 4 of
game-state byte +0x1b, which `UpdateLocalGame` fills from the byte). On a change `NetworkTeam`
is applied again, then `UpdateLocalGame` and `UpdateLocalPersona`. With the byte 0 the masks are
SOCOM 1's (SEAL 0x40000001, terrorist 0x80000100); with it set they are exchanged.

**`OnSealTeam` is 0x239fc0.** The coordinator first proposed 0x239eb0 and the user agreed on that
claim; reading the writers showed it was the wrong one of the twins. Proof: `UIIsTerrorist`
(SOCOM 1: `(m_net_team & 1) == 0`) is `!0x239fc0()` in SOCOM 2, and `CLoadState::Tick` takes
`GetCustomCharTypeName(0)` when 0x239fc0 answers true, as SOCOM 1 did for `OnSealTeam()`. With
the swap byte 0, 0x239fc0 compares the team word with 0x40000001 and 0x239eb0 with 0x80000100.
So 0x239eb0 is the terrorist twin (new). The same reading for the others: 0x239ff0 SEAL test of
a body, 0x239ee0 terrorist test of a body, 0x23a0f0 SEAL mask, 0x23a0d0 terrorist mask, 0x23a110
"is this the terrorist mask".

**The persona record** (72 bytes, was 728; from `UpdateLocalPersona` 0x23bfc0 against the
prototype's source, and the registration 0x23c6a0): +0x00 `TeamBlock`, +0x04 a word from the
player-stats refresh 0x4485b0, +0x08 16 bits (carried over), +0x0a `PersonaName[32]`, +0x2a 16
characters from the UI variable "Clan_Description", +0x3a `E3Index`, +0x3b a byte of the word
0x5593a8, +0x3c `MajorPersonaState`, +0x3d `MinorPersonaState`, +0x3e the rank from 0x43ac80 (4
when the name is "oop9"), +0x3f a signed byte set by 0x239b90 (sent), +0x40 a local word, +0x46 the
local spectator-vote flag. The team queries read `TeamBlock`, not SOCOM 1's local `Team`.

```tsv
0x239fc0	0x1f5790	CZNetGame::OnSealTeam: UIIsTerrorist is !0x239fc0() where SOCOM 1 tested (m_net_team & 1) == 0, and CLoadState::Tick takes GetCustomCharTypeName(0) on true as SOCOM 1 did for OnSealTeam(); the body is reworked: the team word gp-0x65fc (SOCOM 1's m_net_team) equals 0x40000001, or 0x80000100 when the swap byte gp-0x66b4 is set	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	
0x239eb0	new	the terrorist twin of OnSealTeam 0x239fc0: the team word gp-0x65fc equals 0x80000100, or 0x40000001 when the swap byte gp-0x66b4 is set; callers the chat handlers, MessagePacketHandler, CMPExitState::Init, CreateHostageAnchor	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	
0x239670-0x23a310	-	the user's decision 2026-12-17: the Blather block, the persona and team queries, CZNetGame::NetworkTeam and SetE3Index stand between two fts_net_persona.cpp functions and their statics lie in that unit's small-data block (0x5593a8-0x5593fc); NetworkTeam and SetE3Index left fts_mission.cpp	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	
```

### Row 3 names (the coordinator's proposals, accepted by the user 2026-12-17; guesses, the image has no names)

- 0x239a70 `CZPersonaState::SetRadioChannel(int channel)`: the game's own words ("Set radio channel
  to TEAM / OFFENSE / DEFENSE" = 0, 1, 2 from the command menu; 3 forced when bit 4 of the player's
  body byte +0xdd is clear; 9 the menus; 10 a spectator); a terrorist's value gets bit 2 added.
- persona +0x3f `JoinRound` (signed, sent): `m_mpe3_round_count` at the moment a late joiner's game
  object arrives (`RemoteGameCreationCallback`, when `m_was_late_joiner`), else -1; read by the MP
  exit helper 0x4e53c0. 0x239b90 `CZPersonaState::SetJoinRound(int)`, 0x239c00
  `CZPersonaState::GetJoinRound(CZSealBody*)`.
- SOCOM 2 `CZNetGame` offsets confirmed by paired functions: `m_late_joiner` +0xc4,
  `m_was_late_joiner` +0xc5, `m_mpe3_round_count` +0x114, `m_my_major_game_state` +0x10c,
  `m_mp_minor_game_state` +0x10d (SOCOM 1 release + 0x20).

### Row 3: the spectator vote (names the user's, 2026-12-17)

Spectators are voted out together, by a vote of their own beside the player vote (`"Voter"`,
`IsVotedOut`, persona byte +0x44, more than half of the target's own team, decided by the target's
client). The spectator vote: message `"Spec Vote"` -> handler 0x231870 (in fts_remote.cpp's range)
sets the voter's byte, counts, prints " %s voting against/for spectators: %d votes against.", and
on the session master, when the test passes, sends the message whose handler 0x2319f0 prints
"Spectators EJECTED from this game.". No code was found that then makes a spectator leave (the UI
event MP_EJECT_SPECTATOR is raised only by GameSignalPacketHandler's join refusals); the disc's UI
scripts were not checked. `UpdateTeamNums` now fills four counts: `m_NumSeal` 0x5593e0,
`m_NumTerr` 0x5593e4, the spectators 0x5593e8 (`TeamBlock & 0x10000`), `m_NumNone` 0x5593ec.

Names decided by the user (all three functions are `CZPersonaState`'s): 0x239d80
`SetSpecKickVote`, 0x239d20 `CountSpecVoteKicks`, 0x239c70 `IsSpecsVotedOut`, persona +0x46 `HasVotedSpecKicks`, static 0x5593e8 `m_NumSpec` (beside the
prototype's `m_NumSeal`, `m_NumTerr`, `m_NumNone`).

```tsv
0x239a70	new	CZPersonaState::SetRadioChannel(int) (name proposed by the coordinator, accepted by the user 2026-12-17; the class is a guess): chooses the local player's radio channel (0 TEAM, 1 OFFENSE, 2 DEFENSE by the command menu's strings; 3 forced when bit 4 of the player's body byte +0xdd is clear; 10 for a spectator; 9 the menus), adds bit 2 for a terrorist and hands it to the voice object (0x3949f0); callers UISetMenuState, CreateLocalPersona, CLoadState::Init, 0x31bd30, 0x4ee170	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x239b90	new	CZPersonaState::SetJoinRound(int) (name proposed by the coordinator, accepted by the user 2026-12-17): stores the signed byte +0x3f (JoinRound) of the local client's persona; RemoteGameCreationCallback passes m_mpe3_round_count for a late joiner (m_was_late_joiner), else -1; UISetMenuState passes -1; the tool's unsure pair with PermitAllVoice is wrong	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x239c00	new	CZPersonaState::GetJoinRound(CZSealBody*) (name proposed by the coordinator, accepted by the user 2026-12-17): the JoinRound byte +0x3f of the body's persona (client index body +0xfcc), -1 without one; caller the MP exit helper 0x4e53c0	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x239c70	new	CZPersonaState::IsSpecsVotedOut (the user's name 2026-12-17): UpdateTeamNums, then the personas with the spectator-vote byte +0x46 counted; true when the count is above 0.6 times the number of spectators (static 0x5593e8); caller the "Spec Vote" handler 0x231870 on the session master	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	
0x239d20	new	CZPersonaState::CountSpecVoteKicks (the user's name 2026-12-17): the number of personas of the 24-slot table with the spectator-vote byte +0x46 set; caller the "Spec Vote" handler 0x231870	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	
0x239d80	new	CZPersonaState::SetSpecKickVote (the user's name 2026-12-17): stores a1 in the spectator-vote byte +0x46 (HasVotedSpecKicks) of client a0's persona; caller the "Spec Vote" handler 0x231870	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	
```

### Row 3: the spectator queries (names proposed by the coordinator, accepted by the user 2026-12-17)

0x239dd0 `CZPersonaState::IsSpectator()` returns the lobby's test 0x446080 (the "JoinAsSpectator"
valve, or the byte 0x5593ac, for which no writer was found). 0x239e00
`CZPersonaState::IsSpectator(CZSealBody*)` gives the same for the local player and bit 0x10000 of
`TeamBlock` for anyone else. Both are new checks (`CanZoom`, `DropAllItems` and the others have
nothing at these places in SOCOM 1). A spectator is not the release's ghost (`m_am_a_ghost`, a late
joiner who watches until the next round).

Correction to `SetRadioChannel` 0x239a70: the release has the counterpart inline in
`CSealUnit::IssueCommand` (unit 24: `base = terrorist ? 8 : 0`, `channel = m_am_a_ghost ? 3 :
m_radio_channel`, `value = base | channel`, then `CZNetVoice::Channel`). SOCOM 2 lifted it into
this function; the team offset is 4, channel 3 is the ghost channel, and the word 0x31bd30 keeps
at +0xc0 is very likely `CSealUnit::m_radio_channel`.

```tsv
0x239a70	new	CZPersonaState::SetRadioChannel(int) (name proposed by the coordinator, accepted by the user 2026-12-17; the class is a guess): the radio-channel choice the release made inline in CSealUnit::IssueCommand (base | channel, ghost channel 3, then CZNetVoice::Channel), now a function: 0 TEAM, 1 OFFENSE, 2 DEFENSE by the command menu's strings; 3 forced when bit 4 of the player's body byte +0xdd is clear; 10 for a spectator; 9 the menus; bit 2 added for a terrorist (the release added 8); handed to the voice object (0x3949f0); callers UISetMenuState, CreateLocalPersona, CLoadState::Init, 0x31bd30, 0x4ee170	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x239dd0	new	CZPersonaState::IsSpectator() (name proposed by the coordinator, accepted by the user 2026-12-17): returns the lobby's spectator test 0x446080 (the "JoinAsSpectator" valve); 23 callers (chat handlers, CHUD, CLoadState, CZPauseTest, ftsNetworkPlayerInit)	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x239e00	new	CZPersonaState::IsSpectator(CZSealBody*) (name proposed by the coordinator, accepted by the user 2026-12-17): for the local player the lobby's test 0x446080, for another body bit 0x10000 of its persona's TeamBlock (client index body +0xfcc); 28 callers (CanZoom, DropAllItems, the piggy-back camera, RefreshTeamValves)	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
```

### Row 3: the SEAL and terrorist tests and masks (names proposed by the coordinator, accepted by the user 2026-12-17)

The release's `OnSealTeam` compared `m_net_team` with the constant; the masks are functions now
because of the swap byte. "Terr" is the prototype's short form (`m_NumTerr`, `FindNextTerrIndex`).
The class follows `OnSealTeam` and `NetworkTeam`, which stand beside them.

```tsv
0x239eb0	new	CZNetGame::OnTerrTeam() (name proposed by the coordinator, accepted by the user 2026-12-17): the terrorist twin of OnSealTeam: the team word (m_net_team, 0x5593f4) equals the terrorist mask after the swap byte	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x239ee0	new	CZNetGame::OnTerrTeam(CZSealBody*) (name proposed by the coordinator, accepted by the user 2026-12-17): the terrorist test of a body: the player by the team word, another body by its persona's TeamBlock, against the terrorist mask	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x239ff0	new	CZNetGame::OnSealTeam(CZSealBody*) (name proposed by the coordinator, accepted by the user 2026-12-17): the SEAL test of a body: the player by the team word, another body by its persona's TeamBlock, against the SEAL mask	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x23a0d0	new	CZNetGame::GetTerrTeam() (name proposed by the coordinator, accepted by the user 2026-12-17): the terrorist mask after the swap byte 0x55933c (0x80000100, exchanged 0x40000001); GameSignalPacketHandler passes it to NetworkTeam for side 2	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x23a0f0	new	CZNetGame::GetSealTeam() (name proposed by the coordinator, accepted by the user 2026-12-17): the SEAL mask after the swap byte 0x55933c (0x40000001, exchanged 0x80000100); GameSignalPacketHandler passes it to NetworkTeam for side 1	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x23a110	new	CZNetGame::IsTerrTeam(unsigned int) (name proposed by the coordinator, accepted by the user 2026-12-17): true when the given mask equals the terrorist mask; caller 0x220130 (picks a string by side)	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
```

### Row 3: the persona's rating (names proposed by the coordinator as a guess at the meaning, accepted by the user "for now" 2026-12-17)

Persona +0x04 `Rating`: word +4 of the lobby's record of the local player (0x5e8900, copied by
0x4485b0), stored by `UpdateLocalPersona` and sent; the MP exit helper 0x4e53c0 puts it on each
player's row of the results. The user: SOCOM 2 has a ranking/rating system. The meaning is not
proven; to be checked when the lobby record is read (the zNetwork rows).

```tsv
0x23a310	new	CZPersonaState::GetRating(CZSealBody*) (name proposed by the coordinator, accepted by the user for now 2026-12-17; the meaning of the field is a guess): the word +0x04 (Rating) of the body's persona (client index body +0xfcc), 0 without one; caller the MP exit helper 0x4e53c0, which puts it on the player's results row	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
```

### Row 3: the Blather block (class decided by the user 2026-12-17; names proposed by the coordinator)

`CZBlatherState` did not exist before this discussion; it follows the prototype's scheme
("GameState" / `CZGameState`, "BombState" / `CZBombState`, "PersonaState" / `CZPersonaState` with
`TypePersonaState` and `m_NetStructIndexPersonaObject`). The class stays in `fts_net_persona.cpp`
(row 3's owner decision); record type `TypeBlatherState` (460 bytes: five standing-order texts and
five taunts; the `Type...State` record names are this project's own, written during the
functional port, not debug types: the prototype has no type for these structures); statics `CZBlatherState::m_NetStructIndexBlatherObject` 0x5593f8 and
`m_BlatherFieldID` 0x5593fc. A stripped image cannot tell these from statics of `CZPersonaState`.

```tsv
0x239670	new	CZBlatherState::CreateLocalBlather() (class CZBlatherState: the user's decision 2026-12-17, a guess from the prototype's scheme; name proposed by the coordinator): creates the local "BlatherObject" network object and fills its 460 bytes with ten texts from the UI variables MPLOCALSOP1..5 and MPTAUNTMSG1..5; -1 when the object is refused; caller CreateLocalPersona	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x2398c0	new	CZBlatherState::RemoteBlatherDeletionCallback(int, int) (class CZBlatherState: the user's decision 2026-12-17, a guess from the prototype's scheme; name proposed by the coordinator): fourth callback of zNetRegisterBlather (by argument position, as zNetRegisterPersona's); looks the object up and does nothing	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x2398f0	new	CZBlatherState::RemoteBlatherPostUpdateCallback(int, int, int) (class CZBlatherState: the user's decision 2026-12-17, a guess from the prototype's scheme; name proposed by the coordinator): third callback of zNetRegisterBlather (by argument position); looks the object up and does nothing	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x239920	new	CZBlatherState::RemoteBlatherUpdateCallback(int, int, int) (class CZBlatherState: the user's decision 2026-12-17, a guess from the prototype's scheme; name proposed by the coordinator): second callback of zNetRegisterBlather (by argument position); looks the object up and does nothing	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x239950	new	CZBlatherState::RemoteBlatherCreationCallback(int, int) (class CZBlatherState: the user's decision 2026-12-17, a guess from the prototype's scheme; name proposed by the coordinator): first callback of zNetRegisterBlather (by argument position); looks the object up and does nothing	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x239980	new	CZBlatherState::zNetRegisterBlather() (class CZBlatherState: the user's decision 2026-12-17, a guess from the prototype's scheme; name proposed by the coordinator): registers the 460-byte "BlatherState" structure (one field) and its four remote-object callbacks; caller DMERegister	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
```

### Row 3 follow-up: the player-vote functions were paired one off (found 2026-12-17 while reading the bodies)

The earlier pair 0x23a710 = `SetVotedAgainst` rested on a call place only. The bodies and the
order say otherwise: SOCOM 2 keeps all five of the release's vote functions, in the release's
order, and none is removed. Persona +0x44 `VotedAgainstMe`, +0x45 `MyVote` (the release's names).

```tsv
0x23a710	0x20b090	CZPersonaState::NumVotesAgainst: counts the personas with the byte +0x44 (VotedAgainstMe) set, as SOCOM 1's body; VoterPacketHandler calls it second, at SOCOM 1's place (set, then count); the five vote functions stand in SOCOM 1's order (IsVotedOut, NumVotesAgainst, GetVote, SetVote, SetVotedAgainst). Replaces the pair with SetVotedAgainst, which the body contradicts	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	
0x23a770	0x20b140	CZPersonaState::GetVote: returns the byte +0x45 (MyVote) of client a0's persona, 0 without one, as SOCOM 1's body; third of the five vote functions in SOCOM 1's order; its callers are the new menu functions 0x4eda50, 0x4edc70, 0x4edcf0 (OrdersMenu is gone). Replaces the removed row	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	
0x23a7c0	0x20b200	CZPersonaState::SetVote: stores a1 in the byte +0x45 (MyVote) of client a0's persona, as SOCOM 1's body; fourth of the five in SOCOM 1's order; callers 0x4eda50, 0x4edc70 (SendVoteMessage no longer calls it). Replaces the removed row	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	
0x23a810	0x20b2c0	CZPersonaState::SetVotedAgainst: stores a1 in the byte +0x44 (VotedAgainstMe) of client a0's persona, as SOCOM 1's body; VoterPacketHandler calls it first, at SOCOM 1's place; fifth of the five in SOCOM 1's order	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	
```

### Row 3: the taunt and clan getters, the Blather record (names proposed by the coordinator, accepted by the user 2026-12-17)

Persona +0x08 `BlatherIndex` (the network object index of the player's Blather object), +0x2a
`ClanDescription` (16 characters; "Clan_Description" is the UI variable's name, the only
evidence). `TypeBlatherState`, 460 bytes: `BlatherSoup1..5` at +0 (46 bytes each, from
MPLOCALSOP1..5; the release kept them in the persona as `PersonaSoup1..5`) and `BlatherTaunt1..5`
at +230 (from MPTAUNTMSG1..5). `GetTauntString` stays in `CZPersonaState` beside its twin
`GetSOUPString`, a prototype symbol.

```tsv
0x23a8b0	new	CZPersonaState::GetClanDescription(int) (name proposed by the coordinator, accepted by the user 2026-12-17): the 16 characters at +0x2a (ClanDescription, from the UI variable "Clan_Description") of client a0's persona, an empty string without one; callers the score popup's AddRow, SetStatLbUiVar, 0x4e56d0	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
0x23a900	new	CZPersonaState::GetTauntString(CZSealBody*, int) (name proposed by the coordinator, accepted by the user 2026-12-17): twin of GetSOUPString 0x23a9d0: string i (i < 5) of the second set of five 46-byte texts (+230) of the body's Blather object (object index persona +0x08, BlatherIndex; the name must begin with 'B'); callers PlayRemoteMsg, the custom-message menu 0x4ee270	coordinator	2026-12-17	src/gamez/zFTS/fts_net_persona.cpp	guess
```

### Row 3: the swap byte, the rank, and persona +0x3b (2026-12-17)

Accepted by the user (the coordinator's proposals): static 0x55933c `m_swap_sides` (after the UI
command `ClanGameSwapSides`; the owning class, `CZGameState` or `CZNetGame`, is not settled),
persona +0x3e `Rank`.

Persona +0x3b has no reader and no meaning yet: it is a registered, sent field (one byte, field id
static 0x5593d4), filled by `UpdateLocalPersona` from the low byte of the static word 0x5593a8.
That word has one access in the whole image, this read; nothing writes it (no gp-relative store,
no address taken), so the field is always 0 in this build. No function that reaches the persona
table loads offset 0x3b, and the field id is used only by its registration. Left unnamed.

### The swap byte lies in the game-state unit's block (2026-12-17)

`.sbss` by the functions that touch each word: 0x5592c0-0x5592f8 fts_net_seal.cpp; 0x5592fc-0x559378
fts_net_game.cpp (sixteen field ids, the swap byte 0x55933c, fifteen more words); 0x55937c-0x55938c
fts_net_grenade.cpp; 0x559390-0x5593a4 fts_net_bomb.cpp; from 0x5593a8 fts_net_persona.cpp. The
byte stands in the middle of `CZGameState`'s statics, so it is `CZGameState::m_swap_sides`. Its
setter 0x2370e0 (stores the byte, then NetworkTeam, UpdateLocalGame, UpdateLocalPersona) and
0x237130 stand directly before `CZGameState::UpdateLocalGame` 0x237190, the first function mapped
to fts_net_game.cpp, and after fts_net_seal.cpp's last (0x237060); their owner is not decided yet.

### 0x2370e0 and 0x237130 open fts_net_game.cpp (the user's decision 2026-12-17)

Owner by position (directly before `CZGameState::UpdateLocalGame`, after fts_net_seal.cpp's last
function) and by the swap byte's place in the game-state unit's `.sbss` block. 0x237130 keeps no
name yet.

```tsv
0x2370e0	new	CZGameState::SetSwapSides(bool) (name proposed by the coordinator, accepted by the user 2026-12-17): when the value differs from the swap byte 0x55933c (CZGameState::m_swap_sides) stores it and applies the team switch (NetworkTeam with m_net_team, UpdateLocalGame, UpdateLocalPersona); callers GameSignalPacketHandler and the ClanGameSwapSides stub 0x2328d0	coordinator	2026-12-17	src/gamez/zFTS/fts_net_game.cpp	guess
0x237130	new	caller MasterStartGame; zNetGetObject; owner by position, directly before CZGameState::UpdateLocalGame (the user's decision 2026-12-17)	coordinator	2026-12-17	src/gamez/zFTS/fts_net_game.cpp	
```

### 0x237130 is CZGameState::GetVersion (the user's name 2026-12-17)

Returns the 16 bits at +0x16 of the game record (`TypeGameState`; the release's `VersionNo` is a
word at +0x14) of the net game's object (index at net game +0xa8). `MasterStartGame` compares it
with the word +4 of the object at gp-0x6530 and raises "MP_VERSION_NUMBER_ERROR" when they differ
(a new check). SOCOM 2's registration of the game record was not read: whether the field is 16
bits at +0x16 or the upper half of the word is open.

```tsv
0x237130	new	CZGameState::GetVersion(CZNetGame*) (the user's name 2026-12-17): the 16 bits at +0x16 of the game record (the release's VersionNo area) of the net game's object (index +0xa8), 0 without one; caller MasterStartGame, which raises MP_VERSION_NUMBER_ERROR when it differs from the client's own; owner by position, directly before CZGameState::UpdateLocalGame	coordinator	2026-12-17	src/gamez/zFTS/fts_net_game.cpp	
```

### The game record's +0x14 and +0x16 are two 16-bit fields; 0x237130 returns the node count (2026-12-17, on the user's question)

`zNetRegisterGame` 0x238060 registers the 92-byte record with two 2-byte fields at +0x14 and +0x16
where the release had the 4-byte `VersionNo` at +0x14. +0x14 is still `VersionNo`:
`UpdateLocalGame` stores 57 (2057 at the show; the release 106 / 2106) and
`RemoteGameUpdateCallback` compares it with `lhu` at the release's place, raising
MP_VERSION_NUMBER_ERROR. +0x16 is new: `UpdateLocalGame` stores `zdb::NodeUniverse`'s element
count (the word +4 of the object at gp-0x6530, which `CNode`'s constructor passes to
`CNodeUniverse::AddNode`), 0 without a universe. 0x237130 returns that field, and
`MasterStartGame` compares it with the local universe's count: a check that both sides loaded the
same world, reported through the version error.

```tsv
0x237130	new	CZGameState::GetVersion(CZNetGame*) (the user's name 2026-12-17, given before the field was identified): returns the 16-bit field +0x16 of the game record of the net game's object (index +0xa8), 0 without one; the field is zdb::NodeUniverse's element count as UpdateLocalGame stored it, not VersionNo (+0x14); caller MasterStartGame, which raises MP_VERSION_NUMBER_ERROR when it differs from the local universe's count; owner by position, directly before CZGameState::UpdateLocalGame	coordinator	2026-12-17	src/gamez/zFTS/fts_net_game.cpp	
```

Decided by the user 2026-12-17, knowing the finding above: 0x237130 stays
`CZGameState::GetVersion(CZNetGame*)`; the game record's field +0x16 is `NumNodes`; +0x14 stays
`VersionNo` (16 bits).

### Row 2 names: zBone, built on the prototype's names (accepted by the user 2026-12-17)

The user: the zBone names should use the prototype's (`boneArchive`, `pBuffer_MotionRdr`,
`Sizeof_MotionRdr`, `zBoneOpen` / `zBoneClose` / `zBoneInit`). Global 0x563380
`boneArchiveMission` (motion_s.zar); pointer gp-0x68e8 `pBoneArchive`; `CScriptArchive` +0xd4
`MotionRdr`. Functions (written into their settled rows): 0x205770 `zBoneGetSizeof_MotionRdr()`,
0x205780 `zBoneGetpBuffer_MotionRdr()`, 0x205790 `zBoneCloseMission()`, 0x205800
`zBoneOpenMission()`, 0x205720 `CScriptArchive::Init()`, 0x206050 `zBoneGetMissionArchive()`,
0x206060 `zBoneGetArchive()`, 0x206070 `zBoneSetArchive(CScriptArchive*)`, 0x206080
`zBoneGetCurrentArchive()`. Not named: +0xd0 (script count), +0xd2 (flags), the three new vectors.

## Row 4, first part: the turret replication unit, 0x23e460-0x23f190 (2026-12-17)

Row 4 (0x23e460-0x23fc00) is two unrelated new groups, each with its own static initialiser and no
calls between them: the network replication of turrets (object "TurretObject", structure
"PlatformState") and the multiplayer mission list (0x23f210-0x23fc00, not decided yet).

The turret group is one translation unit, `fts_net_platform.cpp`, class `CZPlatformState` (the
coordinator's proposal, taken by the user 2026-12-17 after asking whether the turret-object code
should be a file of its own; a guess from the prototype's habit of naming class and file after the
registered structure). Why it cannot be split:

- the creator of the "TurretObject" (0x23e6e0) stands between functions that share the pending
  vector 0x58da50 (0x23e460, 0x23e530 before it; the callbacks 0x23e7e0, 0x23e940 after it), and
  it shares its one static, the structure index 0x559420, with the registration 0x23ea10;
- the object is created with the structure index that "PlatformState" is registered under, as a
  "PersonaObject" is with "PersonaState": one thing under two names;
- one static initialiser (0x54b0f0): one string table of the header kind (`static CSTable
  MultiplayerMsgStrings` in the prototype) at 0x58da20, then the pending vector (reserve 20);
- the seven statics are one block, 0x559408-0x559420 (six field ids, the structure index), after
  fts_controller.cpp's and before fts_msgEditor.cpp's, as the code stands.

The record, 28 bytes, six sent fields: +0x00 and +0x04 (4 bytes, type 6), +0x08 (4 bytes: the
turret node's index in `zdb::NodeUniverse`), +0x0c, +0x0e, +0x10 (2 bytes each; +0x10 from the
turret's word +0x298); local: +0x14, +0x18 the `CTurret`. Callbacks by argument position: creation
0x23e940, update 0x23e7e0, post-update 0x23e7d0, deletion 0x23e7c0 (the last two empty).

```tsv
0x23e460-0x23f190	-	the user's decision 2026-12-17 (the coordinator's proposal): the turret replication unit ("TurretObject" objects of the "PlatformState" structure: pending list, send, create, the four remote callbacks, the registration, the pending vector's helpers; one static initialiser 0x54b0f0, statics 0x559408-0x559420) is one file, named after the registered structure as the prototype names fts_net_bomb.cpp after "BombState"; class CZPlatformState	coordinator	2026-12-17	src/gamez/zFTS/fts_net_platform.cpp	guess
```

### Row 4, first part, renamed: fts_net_turret.cpp, CZTurretState (the user's decision 2026-12-17)

Replaces `fts_net_platform.cpp` / `CZPlatformState` above (the owner row in that block is
superseded; settled-pairs.tsv carries the new owner). The user's reasoning: the file's subject is
the networked turret itself. What the image says: "PlatformState" is its only platform word (the
other hits are the rt_crypt library's file names), the prototype has no platform concept, and
seventeen strings say turret. The prototype's scheme cannot decide, because there the object and
the structure share one word ("PersonaObject" / "PersonaState") and here they do not.

Names (the user's naming, the prototype's scheme for the rest; in the settled rows): 0x23ea10
`zNetRegisterTurret()`, 0x23e6e0 `CreateLocalTurret(CTurret*)`, 0x23e550
`UpdateLocalTurret(CTurret*, bool)`, 0x23e940 / 0x23e7e0 / 0x23e7d0 / 0x23e7c0
`RemoteTurret{Creation,Update,PostUpdate,Deletion}Callback`, 0x23e460 `ProcessPendingTurrets()`,
0x23e530 `ClearPendingTurrets()`; static 0x559420 `m_NetStructIndexTurretObject`. The record keeps
the registered structure's word, `TypePlatformState` (the coordinator's choice, to keep the
image's one fact visible; open to the user).

The record type is `TypeTurretState` (the user's decision 2026-12-17; replaces `TypePlatformState`
in the paragraph above). The registered structure string stays "PlatformState", as the image has it.

Further evidence for the turret naming (the user's point, checked 2026-12-17): `DMERegister`
0x2305f0 opens with the object registrations in this order: `zNetRegisterSeal`,
`zNetRegisterPersona`, `zNetRegisterBlather` 0x239980, `zNetRegisterGrenade`, `zNetRegisterGame`,
`zNetRegisterBomb`, then 0x23ea10. The new call stands as one more game object type in the row of
the prototype's five (Blather directly after the persona it belongs to, the turret appended at the
end), before the application messages are registered. In play the object is driven by a seal:
mounting is a request for the object's ownership (0x23e540 from the action-button helper
0x28b980), and the ownership change mounts or dismounts the body.

### The turret unit: RequestTurret and three record fields (names proposed by the coordinator, accepted by the user 2026-12-17)

`TypeTurretState`: +0x08 `NodeIndex` (the turret node's index in `zdb::NodeUniverse`, sent), +0x14
`User` (the body of the player using the turret, local), +0x18 `Turret` (the `CTurret`, local).
Not named yet: +0x00 and +0x04 (floats; sent from turret +0x3a0 / +0x3a8, received into +0x3a4 /
+0x3ac), +0x0c and +0x0e (16 bits each, no writer found), +0x10 (turret word +0x298); they wait for
`CTurret`'s members. Turret +0x04 is its network object index. 0x23e6d0 (a `CTurret` virtual, slot
+0xc, returns the matrix at +0x2b0) is left for the `CEntity` / `CTurret` discussion.

```tsv
0x23e540	new	CZTurretState::RequestTurret(CTurret*) (name proposed by the coordinator, accepted by the user 2026-12-17): passes the turret's network object index (+0x04) through the zNetDme forwarder 0x391d10 to the DME's NetRequestObjectPrivateOwnership (a tail call); caller the action-button helper 0x28b980 in seal.cpp, in a network game where single player mounts at once (0x28bb10)	coordinator	2026-12-17	src/gamez/zFTS/fts_net_turret.cpp	guess
```

## Row 4, second part: the mission list, 0x23f210-0x23fc00 (2026-12-17)

Owner and class names: the user's choice of the coordinator's candidates (column A):
`fts_mpmission.cpp`, list class `CMissionList` (the global 0x58da70, a vector of entry pointers,
with its own static initialiser 0x54b180), entry class `CMissionEntry`. All three are invented; no
file name is cited in the range and the prototype has no counterpart (the release's
`UIAdvanceMPMission` called nothing).

`CMissionEntry`, 24 bytes: +0x00 the name (a string, "NAME"), +0x0c the MULTIPLAYER tag as a
byte, +0x10 "NUMBER", +0x14 "TYPE" as the prototype's `MP_GAME_TYPE`, unchanged in number: BREACH 1
(the prototype's MP_GAME_DEFUSE), DEMOLITION 2, ESCORT 3, EXTRACTION 4 (MP_GAME_EXTRACT),
SUPPRESSION 5 (MP_GAME_JAILBREAK). The list holds every mission, not only the multiplayer ones;
the loader 0x23f5c0 (from `CMission::Init`) counts the multiplayer entries into the valve
"NumMultiMissions".

```tsv
0x23f210-0x23fc00	-	the user's decision 2026-12-17 (the coordinator's candidate): the mission list (random and ordered next-mission choice, type and name lookups, the loader with the "NumMultiMissions" valve, the entry's parser and destructor, the list's destructor; own static initialiser 0x54b180, global 0x58da70) is one new file between the turret unit and fts_msgEditor.cpp; classes CMissionList and CMissionEntry; all names invented	coordinator	2026-12-17	src/gamez/zFTS/fts_mpmission.cpp	guess
```

### Row 4 names: the mission list (2026-12-17)

The coordinator's proposals accepted by the user, with two names the user chose (`NextMission`,
`RandomMission`); written into the settled rows: 0x23fa50 `CMissionEntry::CMissionEntry(_zrdr*)`,
0x23f940 `~CMissionEntry()`, 0x23fc00 `CMissionList::~CMissionList()`, 0x23f5c0
`CMissionList::Load(_zrdr*)`, 0x23f530 `GetType(int)`, 0x23f3b0 `GetType(const char*)` (the number
is atoi(name + 2)), 0x23f490 `GetName(int, bool)`, 0x23f750 `NextMission(int, bool)` (the next
entry in list order with the same multiplayer flag, wrapping), 0x23f210 `RandomMission(bool)`.
Global 0x58da70 `theMissionList`. `CMissionList`, 36 bytes: the vector of entry pointers at +0x00
and two vectors of indices, +0x0c the multiplayer entries, +0x18 the others (rebuilt by
`RandomMission` when out of date). `CMissionEntry` fields: `m_name` +0x00, `m_multiplayer` +0x0c,
`m_number` +0x10, `m_type` +0x14 (`MP_GAME_TYPE`).

## Rows 5 and 6: the tail of zrdr_parse.cpp, 0x276cb0-0x277fd0 (2026-12-17)

The user's decision (the coordinator's proposal): the 24 functions on both sides of the one
`basic_string::assign` 0x277140 are one block of `src/gamez/zReader/zrdr_parse.cpp`; the `assign`,
which the tool had under `char_type.cpp`, goes with them. 23 of the 24 are library template code
emitted for the reader's new preprocessor (0x274ce0), identified from their bodies and written
into the settled rows: ten `basic_string` find members (the four cores `find_first_of`,
`find_last_of`, `find_first_not_of`, `find_last_not_of` with (s, pos, n), their C-string forms and
two string forms), `operator==`, a `replace`, the `at` range check, an append, and the algorithms
and containers over the symbol record (`remove_if`, `remove_copy_if`, `copy`, the vector's destroy
and insert with its steps, `__list_deleter<zrdr_sym>`'s destructor).

The record is the prototype's `zrdr_sym` rebuilt on `std::string`, 28 bytes:

| Offset | Member | Evidence |
|---|---|---|
| +0x00 | `deleted` (a byte; the user's name) | `#undef` sets it on the found record, or inserts a record with it set (0x274ce0 at +0xd6c..+0xdb4); `#define` clears it (+0xafc, +0xc2c); the lookup 0x274bf0 skips records that have it unless asked otherwise; `remove_if` is called with the predicate 0x276cb0, which returns it |
| +0x04 | `name` (the prototype record's name, a `char*` there) | the lookup 0x274bf0 compares it with the wanted name through `operator==` |
| +0x10 | `value` (the prototype record's) | `#define` assigns the rest of the line to it |

The record's constructor is 0x274b60 (record, name, value, defined: `deleted = !defined`); the
table is the object at 0x5bc2c0 (count +4, data +8, a start index +0xc used by the lookup).

```tsv
0x276cb0-0x277fd0	-	the user's decision 2026-12-17 (the coordinator's proposal): the block of basic_string members, algorithms and containers over zrdr_sym records and the predicate 0x276cb0, emitted for the reader's preprocessor 0x274ce0, is the tail of zrdr_parse.cpp; includes the basic_string::assign 0x277140 that the tool had under char_type.cpp	coordinator	2026-12-17	src/gamez/zReader/zrdr_parse.cpp	
```

### zrdr_parse.cpp: four names (proposed by the coordinator, accepted by the user 2026-12-17)

In the style of the prototype's `_preproc_filter`, `_eval_defined`, `_get_pptoken`: 0x276cb0
`_sym_deleted(const zrdr_sym&)`, 0x274b60 `zrdr_sym::zrdr_sym(const std::string&, const
std::string&, bool)`, 0x274bf0 `_find_sym`, 0x274ce0 `_preprocess` (the one-pass preprocessor that
replaces `_preproc_filter`, `_eval_defined`, `_get_pptoken` and the file stack).

## Row 7: the start of zrndr_pipe.cpp, 0x27afc0-0x27b7a0 (2026-12-17)

The user's decision (the coordinator's column A, after the file was settled by evidence): all
fourteen functions are `src/gamez/zRender/zrndr_pipe.cpp`; the new class in them is
`COcclusionTest`, its entries `COcclusionPoint` (both names invented).

What settles the file: one static initialiser (0x54bc10) constructs `thePipe` (0x5bc410, the
constructor 0x280770; the prototype defines `CPipe thePipe` in zrndr_pipe.cpp) and, after it, the
class's global 0x5bcb40 (flag cleared, vector zeroed, destructor 0x281270 registered). One
initialiser is one translation unit. The run also holds a `CPipe` member (0x27b5a0, called on
`thePipe`) and ends in two functions that cite "zrndr_pipe.cpp".

`COcclusionPoint`, 24 bytes: +0x00 bits 0 (in use), 1 (enabled), 2 (visible, the result); +0x04 the
point (`CPnt3D`); +0x10 the fourth screen component of the last test; +0x14 the distance the test
point is pulled toward the camera. `COcclusionTest` (global 0x5bcb40): +0x00 a byte set once an
entry exists; +0x04 the vector of entry pointers.

- 0x27afc0 (from `CCoreState::Tick`, directly after `zVid_Swap`): for every entry in use and
  enabled, visible = `thePipe`.0x27b5a0(point, offset, &screen).
- 0x27b5a0 (`CPipe`): pulls the point toward the camera (+0x628) by the offset, projects it
  (0x20cee0, sceVu0RotTransPers), reads the Z buffer's value at that pixel (0x36ef20, inside the
  visible rectangle only) and compares the point's depth with it.
- 0x27b3e0 adds a point and returns its index (reuses a free entry); 0x27b260 frees one; 0x27b2b0
  returns visible and optionally the depth; 0x27b310 / 0x27b370 move a point (the second also sets
  the offset); 0x27b0d0 deletes every entry (end of `CPipe::Flush`), with the vector's helpers
  0x27b180-0x27b240. Users: `CLensFlareSaturate::LoadRdr` / `PreDITick` and new UI code (0x4c12d0,
  0x4c13c0).
- 0x27b710, 0x27b7a0: the growable array of nodes with alpha below 0.99, out of line from the
  release's `RenderDelayedNodes`.

```tsv
0x27afc0-0x27b7a0	-	the user's decision 2026-12-17 (the coordinator's proposal): the occlusion-test class (global 0x5bcb40, built by the same static initialiser 0x54bc10 that constructs thePipe), the CPipe member 0x27b5a0 and the two delayed-node functions that cite "zrndr_pipe.cpp" are the start of zrndr_pipe.cpp; class COcclusionTest, entries COcclusionPoint (names invented)	coordinator	2026-12-17	src/gamez/zRender/zrndr_pipe.cpp	guess
0x281270	new	COcclusionTest::~COcclusionTest() (class name the coordinator's, accepted by the user 2026-12-17): destructor of the global 0x5bcb40, registered by the zrndr_pipe initialiser 0x54bc10 directly after thePipe's	coordinator	2026-12-17	src/gamez/zRender/zrndr_pipe.cpp	guess
```

### Row 7: names (proposed by the coordinator, accepted by the user 2026-12-17; all invented)

`COcclusionTest` (global `theOcclusionTest`, 0x5bcb40): 0x27afc0 `Tick()`, 0x27b3e0
`Add(const CPnt3D*, float)`, 0x27b260 `Remove(int)`, 0x27b2b0 `IsVisible(int, float* distance)`,
0x27b310 `SetPosition(int, const CPnt3D*)`, 0x27b370 `SetPosition(int, const CPnt3D*, float)`,
0x27b0d0 `Clear()`, 0x281270 the destructor; 0x27b180-0x27b240 are the vector's library code.
Members: `m_active` +0x00, `m_points` +0x04.

`COcclusionPoint`: bits `m_in_use` (0), `m_enabled` (1; nothing read here clears it alone, so its
separate meaning is a guess), `m_visible` (2); `m_pos` +0x04; `m_distance` +0x10; `m_offset` +0x14.

`m_distance`, not depth: it is the fourth component of the projected point, which
`sceVu0RotTransPers` leaves undivided (the distance in front of the camera). The reader agrees:
`CLensFlareSaturate::PreDITick` (0x4c1060) copies it to the flare's +0x90 and `Tick` (0x4c1810)
compares it with a start distance (+0xc8) and scales by the excess (+0xcc, +0xd8, capped at 1).

`CPipe`: 0x27b5a0 `IsPointVisible(const CPnt3D*, float, CPnt4D*)` (the user's reading: world point
to screen point, then a test against the depth buffer); 0x27b7a0 `DelayNode`, 0x27b710
`AddDelayedNode` (argument lists not read yet).

Correction: the callers 0x4c12d0 and 0x4c13c0 are the lens flare's own re-init and un-init
(hud_lensflare.cpp), not other UI code; the lens flare is the class's only user in this build.

## Row 8: the start of char_type.cpp, 0x2817b0-0x2818e0 (2026-12-17)

The user's decision (the coordinator's column A): the eight functions are
`src/gamez/zCharacter/char_type.cpp`; the prototype's `CCharacterWeapList::RemoveWeapon` and
`AddWeapon` follow them directly. All names invented.

`CVoiceFont`, 24 bytes, the member `m_voice_font` at `CCharacterType` +0x338: six floats that
`CCharacterType::Parse` reads under the tag "VoiceFont" (keys "SetPitchOffset",
"SetSpectralFactor", "SetSpectralLedge", "SetRoboOffset", "SetRoboSquash", "SetWhisperFactor"):
`m_pitch_offset` +0x00, `m_spectral_factor` +0x04, `m_spectral_ledge` +0x08, `m_robo_offset` +0x0c,
`m_robo_squash` +0x10, `m_whisper_factor` +0x14. Getters 0x281800 `GetPitchOffset`, 0x2817f0
`GetSpectralFactor`, 0x2817e0 `GetSpectralLedge`, 0x2817d0 `GetRoboOffset`, 0x2817c0
`GetRoboSquash`, 0x2817b0 `GetWhisperFactor`. Only caller: `UIChangeCharacterType` (new tail):
copies the six, zeroes both robo values when either is negative (sets byte +0x50 of the object at
gp-0x5eec), replaces a negative whisper factor by 0.5 (byte +0x4f), and hands them to 0x393450
(not read; in the unplaced run after zNetDme.cpp).

`CCharacterWeapList`: 0x2818e0 `InsertWeapon(u32, EQUIP_ITEM)` builds an entry (ammo capacity,
magazines and default ammo from the weapon; `AMMO_NONE` and zero without one), swaps it down the
list from the index and inserts the carried entry at the end. 0x281810 `FillSlots()`: after each
item whose slot count (0x38f8a0: `CZWeapon` +0x21c, 1 without a weapon) is 2 or more, inserts
count-1 `EQUIP_END` (254) entries; callers `ExecuteChooseDefaultEquipment`, `CreateCustomCharTypes`.

Open: `_decay<f>` 0x281760 (paired with seal.cpp's in SOCOM 1) stands directly before this run,
between zrndr_pipe.cpp's code and char_type.cpp's; a template instance, its owner needs a look.

```tsv
0x2817b0-0x2818e0	-	the user's decision 2026-12-17 (the coordinator's proposal): six getters of the voice-font record at CCharacterType +0x338 and two CCharacterWeapList functions, directly before the prototype's RemoveWeapon and AddWeapon; class CVoiceFont (name invented)	coordinator	2026-12-17	src/gamez/zCharacter/char_type.cpp	guess
```

## Row 9: CAiSAction and CAiSPlan are seal_aistate.cpp, 0x324340-0x326290 (2026-12-17)

The user's decision (the coordinator's candidate A): row 9 (0x325040-0x326290, eleven functions)
is `src/gamez/zSeal/seal_aistate.cpp`, and `CAiSAction`'s twelve functions before it
(0x324340-0x324ff0, `seal_ai.cpp` in SOCOM 1) move to that file as well.

Evidence: the small constants (.sdata, read through gp) lie in reverse order of the code inside
one translation unit. 0x5587b8-0x5587d8 `CAiSGoto::Tick` (0x3288b0), 0x5587dc/e0
`CAiSBreach::Tick` (0x3269b0), 0x5587e4/e8 `CAiSUnknown::Tick` (0x326490), 0x5587ec
`CAiSPlan::Tick` (0x325af0), 0x5587f0 the cover search (0x325670), 0x5587f4/f8
`CAiSAction::Tick` (0x3243c0), then 0x5587fc on `CSealCtrlAi::EventTick` / `HandleEvent` (the
next file): one descending sequence from `CAiSGoto` to `CAiSAction`. A separate file before the
states would have its constants before theirs. Also: SOCOM 1's seal_ai.cpp continues after
`CAiSAction` with `CSealCtrlAi::FindCoverLoc`, which is at 0x2a00b0 here. Not exact:
`CAiSSuspended::Tick`'s constants (0x5587b0/b4) lie before `CAiSGoto`'s though its code is earlier.

The row: 0x325040 a `CSealCtrlAi` member that pushes state 24 (0x32bea0) and fills the new top
state (route location through 0x3260a0, flags +0x2c |= 0x80000000 | flags, +0x108 the stack's
owner, +0x110, +0x114); 0x325190, 0x325330, 0x3254d0 the same after a cover-position search
(0x325670), attaching a new 20-byte object at +0x100 with kind 2 at +0x104; `CAiSPlan` (RTTI name,
vtable 0x554710; state 24): `Tick` 0x325af0, path set-up 0x325f00, `OnSignal` 0x326150 (signal 4
resets +0x100..+0x11c), `GetStatus` 0x326290; 0x326140 sets +0x100 and +0x104. Names not decided.

```tsv
0x324340-0x326290	-	the user's decision 2026-12-17 (the coordinator's proposal): CAiSAction's functions, the CSealCtrlAi plan pushes and CAiSPlan are one translation unit with the states that follow; their .sdata constants continue seal_aistate.cpp's descending sequence (CAiSGoto, CAiSBreach, CAiSUnknown, CAiSPlan, CAiSAction), so CAiSAction moved out of seal_ai.cpp	coordinator	2026-12-17	src/gamez/zSeal/seal_aistate.cpp	guess
```

### Row 9: names and meanings (accepted by the user 2026-12-17)

Correction to the section above: the object the pushes store at +0x108 is the AI's current top
state (the global default state 0x5c19d0 when the stack is empty), not a "stack owner"; `CAiSPlan`
is pushed onto that state's own sub-stack and sets the parent's step when it ends.

`CSealCtrlAi`: 0x325040 `PushPlan(const CAiMapLoc* loc, u32 flags, int success_step, int
fail_step)`; 0x325190 `PushHidePlan` (caller `CAiSHold`; planner flag 0), 0x325330
`PushHidePlanGrenade` (caller `CAiSGrenade`), 0x3254d0 `PushHidePlanThreat` (callers `CAiSHostage`,
`CAiSShotAt`, `CAiSReload`); the last two are byte-identical, all three names are weak (by caller)
and their first argument is unread; 0x325670 `FindHideLoc` (unread). The object they attach is a
`CAiHidePlanner` (RTTI name; 20 bytes, vtable 0x5546f0, derived from `CAiPlanner`).

`CAiSPlan` (RTTI name; state 24): `Tick` 0x325af0, `OnSignal` 0x326150, `GetStatus` 0x326290 (by
their vtable slots), `PlanPath(CSealCtrlAi*)` 0x325f00, `AppendLoc(const CAiMapLoc&)` 0x3260a0,
`SetPlanner(CAiPlanner*, u8)` 0x326140. Members: `m_planner` +0x100 (handed to the path in
`PlanPath`), `m_planner_type` +0x104 (2 for a hide planner), `m_parent` +0x108, `m_path_limit`
+0x10c (weak: copied into the path at +0x84 when positive), `m_success_step` +0x110 and
`m_fail_step` +0x114 (the parent's step on success / failure, -1 for none), `m_speed` +0x118 (weak:
float, default 1.0, passed to 0x2aed50 before walking), `m_arrive_dist` +0x11c (int, -1 means 15).
Flags (+0x2c): bit 2 the state walks the path itself, bit 3 the route is a ready path (no
planning), bits 0 and 1 passed on to the AI (0x2ab980; +0x264 bit 3), bit 31 set by every push.

The step (the base state's +0x34, timer +0x38 zeroed on change) as `CAiSPlan` uses it: the user's
enum `PLAN_MODE` with `PLAN_START` 0 (calls `PlanPath`), `PLAN_WAIT` 1 (waits while the path's
`PATH_STATE` is INQUEUE, PLANNING or ABORT; takes it when COMPLETE), `PLAN_RUN` 2 (until
`GetRouteComplete`, then the distance to the route's last location against `m_arrive_dist`),
`PLAN_FAILED` 3 (the coordinator's value in place of the user's `PLAN_DONE`, accepted: set only
when the path set-up fails; Tick then returns 4). Tick's result (+0x28): 0 running, 3 done, 4
failed; probably a status enum shared by all states, not looked up yet. The sense of the last
comparison (distance <= limit is success) is the coordinator's reading.

## Row 10: three new files after seal_sensors.cpp, 0x33da30-0x340d30 (2026-12-17)

Evidence for the split: after seal_sensors.cpp's initialiser (0x54e070, registers `~CDiPool`)
SOCOM 1 goes on to zsnd_csnd.cpp; SOCOM 2 has three more initialisers before it: 0x54e190
(nothing of its own), 0x54e1e0 (registers 0x340170, the destructor of the static group list
0x5c1f10), 0x54e260 (nothing of its own). One initialiser is one translation unit. The constant
0x558970 is read only by group functions (0x33ea00, 0x33f9e0), 0x558974 only by 0x3409e0, then
the sound library's begin. No file-name strings; the file names are invented.

The user's decisions:
- 0x33da30 (empty-list constructor called by the seal_sensors initialiser): seal_sensors.cpp.
- 0x33dc90-0x340170 (55 functions): `src/gamez/zSeal/seal_aigroup.cpp`: `CAiGroup`,
  `CAiGroup::action`, `act_camera`, `act_zanim`, `act_anim`, `act_sound` (RTTI names), with the
  two `CSealCtrlAi` accessors 0x33faf0 and 0x33fb10.
- 0x3401d0-0x340d30 (14 functions): `src/gamez/zSeal/seal_aiturret.cpp` (the user's name over the
  coordinator's seal_aivehicle.cpp): `CAiSUseVehicle` (RTTI name; declared empty in the prototype's
  zai.h) and the aim helpers of a mounted seal.
- 0x33da50, 0x33dc70 (the member set-up of `CSealCtrlAi`'s constructor): the first of the three
  units; its file is not decided. The boundary between it and the group file is placed by content
  (everything from 0x33dc90 on is `CAiGroup`), not proven.

```tsv
0x33da30	new	empty-list constructor (head, links, count) called by the seal_sensors initialiser 0x54e070; the user's decision 2026-12-17: seal_sensors.cpp	coordinator	2026-12-17	src/gamez/zSeal/seal_sensors.cpp	
0x33dc90-0x340170	-	the user's decision 2026-12-17: the CAiGroup code (RTTI names CAiGroup::action, act_camera, act_zanim, act_anim, act_sound), the second of three new translation units after seal_sensors.cpp (its initialiser 0x54e1e0 registers the group list's destructor 0x340170); file name invented	coordinator	2026-12-17	src/gamez/zSeal/seal_aigroup.cpp	guess
0x3401d0-0x340d30	-	the user's decision 2026-12-17 (the user's file name): CAiSUseVehicle (RTTI name) and the aim helpers of a mounted seal, the third of three new translation units after seal_sensors.cpp (initialiser 0x54e260); file name invented	coordinator	2026-12-17	src/gamez/zSeal/seal_aiturret.cpp	guess
```

### Row 10, part 1: SEAL_AI_PARAMS, seal_aiparams.cpp (the user's decision 2026-12-17)

0x33da50 is `SEAL_AI_PARAMS::SEAL_AI_PARAMS()`. The class name is a fact: `CSealCtrlAi`'s RTTI
record (0x51ed20, base list 0x51ed00) lists `SEAL_AI_PARAMS` at +0x250, `CEntityCtrl` at +0,
`CSealCtrl` at +0, so `class CSealCtrlAi : public CSealCtrl, public SEAL_AI_PARAMS` (multiple
inheritance; `CSealCtrl` first by the layout). `SEAL_AI_PARAMS`'s own record (0x51ecf8) has no
bases, and the only pointer to it in the image is that base list. Its constructor stores no vtable
pointer. `CSealCtrlAi::CSealCtrlAi` calls it on this + 0x250 after `CSealCtrl`'s constructor and
before the vtable store; SOCOM 1 had the same set-up inline in the constructor, in the same order.

Consequence: every `CSealCtrlAi` member from +0x250 on is `SEAL_AI_PARAMS`'s (the state stack read
at `CSealCtrlAi` +0x40c in row 9 is `SEAL_AI_PARAMS` +0x1bc), and a `CSealCtrlAi*` converted to
`SEAL_AI_PARAMS*` is 0x250 higher.

File `src/gamez/zSeal/seal_aiparams.cpp` (name invented, the coordinator's proposal): the first of
the three new units (initialiser 0x54e190). 0x33dc70 is the empty-list constructor of the member at
+0x328, library template code emitted with it.

```tsv
0x33da50-0x33dc70	-	the user's decision 2026-12-17 (the coordinator's proposal): SEAL_AI_PARAMS::SEAL_AI_PARAMS() (class name from CSealCtrlAi's RTTI base list: SEAL_AI_PARAMS at +0x250) and the list constructor of its member +0x328; the first of three new translation units after seal_sensors.cpp (initialiser 0x54e190); file name invented	coordinator	2026-12-17	src/gamez/zSeal/seal_aiparams.cpp	guess
```

### seal_aiturret.cpp: names (accepted by the user 2026-12-17)

Count correction for row 10: this file has 13 functions (not 14) and seal_aigroup.cpp 56 (not 55).

`CAiSUseVehicle` (RTTI name; state 7 in SOCOM 2, vtable 0x554f50): `~CAiSUseVehicle` 0x3401d0,
`Tick` 0x340250, `OnSignal` 0x340860, `CanPushAiState` 0x340850 (slot +0x1c, returns true),
`Mount(CSealCtrlAi*)` 0x3406e0, `SetUseTime(float)` 0x340840 (caller `CTState::Tick`). Members:
`m_loc` +0x58 (the walkable cell next to the turret, `FindTraversableNeighbor`), `m_vehicle_id`
+0x5c (entity id), `m_use_time` +0x60 (base, random range, current value). Step enum `USE_MODE`:
`USE_GOTO` 0 (`PushPlan(&m_loc, 4, 1, 3)`), `USE_MOUNT` 1, `USE_ACTIVE` 2, `USE_DONE` 3.

`USE_ACTIVE`: counts `m_use_time` down; with a valid target seen within 3 s looks and aims at its
position, else clears the look and every 3 s aims in a random direction (x in -0.707..0.707);
then, when the seal's mounted object (body +0xebc) is entity type 3, asks it for two stick values
that reach the remembered aim (0x3e2c90 for a point, 0x3e29f0 for a direction; both in
veh_turret.cpp) and feeds them to the controller's virtual +0x20 as inputs 2 and 3.

`CSealCtrlAi`: `UseVehicle(u32 id)` 0x340940 (pushes state 7, sets `m_vehicle_id`),
`CheckUseVehicle()` 0x3409e0 (from PreTick: byte +0x275 == 2 and not in state 7: the first free
type-3 entity among the body's sensed entities within 500 units), `IsMounted()` 0x340ba0,
`GetAimDot()` 0x340bb0, `SetAimDirR(const CPnt3D*)` 0x340bf0, `SetAimPointW(const CPnt3D*)`
0x340c90, `SetAim(u8, const CPnt3D*)` 0x340d30. `SEAL_AI_PARAMS` +0x480 `m_aim_type` (1 point,
2 direction), +0x474 `m_aim` (`CSealCtrlAi` +0x6d0, +0x6c4).

Open: SOCOM 2's `AI_STATE` numbering differs from the prototype's (7 is `STATE_RESTRAINED` and 24
`STATE_CORPSE` there; here 7 is this state and 24 `CAiSPlan`): the enum is not rebuilt. "Dismount"
in `OnSignal` (0x28b6a0 on the body) is a reading; that function is recorded as dropping or
stowing the held item.

### seal_aigroup.cpp, piece 1: the action classes (accepted by the user 2026-12-17)

Facts: the class names `CAiGroup::action`, `act_camera`, `act_zanim`, `act_anim`, `act_sound`
(RTTI), three virtual slots (+8 destructor, +0xc, +0x10), the sizes (16, 48, 20, 28, 24 bytes).
Invented: `Tick(float time, CSealCtrlAi* member)` for +0xc (returns the state), `Stop()` for +0x10,
the `Add...` names, every member name, `pos_ref`, `ACTION_STATE`.

`action`: `m_member` +0x04 (index into the group's members, -1 for none), `m_time` +0x08 (start
time), `m_state` +0x0c with `ACTION_STATE` `ACT_WAIT` 0, `ACT_RUN` 1, `ACT_DONE` 2.
`m_member` stays: the user asked to rename it `m_unused` (after the coordinator's remark that
`act_zanim` does nothing with its member), but the action runner 0x33dd20 reads it for every
action (lw 0x4 of the action, bounds check against the group's count +0x20, the member from the
array +0x24) and passes that member as Tick's second argument. What is unused is that argument in
`act_zanim::Tick` and `act_camera::Tick`. Not applied; the user can overrule.

`CAiGroup::pos_ref` (16 bytes): `m_v` +0x00 (`CPnt3D`), `m_flags` +0x0c (0x100 set, 0x200 the
vector holds angles, 0x400 relative to the member whose index is the low byte, 0x800 relative to
the group's position +0x0c). `Resolve` 0x33f3f0.
`act_camera`: `m_pos` +0x10, `m_look` +0x20 (both `pos_ref`); Tick 0x33f150 places the camera node
(global gp-0x68d8, +0x54) once at the start time: position from `m_pos`, orientation from
`m_look`'s angles (RotY, RotX, RotZ) or by `_look_at` 0x33f2b0 at its point.
`act_zanim`: `m_anim` +0x10 (`CZAnim*`); Tick 0x33f500 activates it at the start time.
`act_anim`: `m_ctrl` +0x10, `m_duration` +0x14, `m_anim` +0x18 (s16); Tick 0x33f5c0 `PlayAnim`
(SEAL_STATE 11 or 7 by `m_duration` <= 0; which is which not read), ends when the animation stops
or after `m_duration`; Stop 0x33f580 calls `CSealCtrlAi::StopAnim` 0x2aee20.
`act_sound`: `m_sound` +0x10, `m_instance` +0x14; Tick 0x33f720 plays at the member's position or
unpositioned, ends when the instance stops; Stop 0x33f6e0 releases the instance.
Creators (callers: the script command ai::GROUP 0x30f040; each appends to the list at group
+0x40): `AddCamera(const pos_ref*, const pos_ref*, float time)` 0x33ed30 (group flags |= 1),
`AddZAnim(int member, const char*, float time)` 0x33ee30, `AddAnim(int member, s16 anim, float
duration, float time)` 0x33eee0, `AddSound(int member, const char*, float time)` 0x33ef90,
`AddSound(const char*, float time)` 0x33ebf0 (group flags |= 2).

For the next piece (read, not named): the runner 0x33dd20 works on the current entry of a list at
group +0x28 (current node +0x30); an entry holds a list of actions and a state byte (1 first pass:
time +0x38 = 0, every action ticked, the first member whose action runs becomes the one the others
look at; 2: time += dt, all ticked, 3 when all are done). The group tick 0x33dfa0 has steps 0..5 at
+0x34 and returns whether the step is 5.

### seal_aigroup.cpp: action +0x04 is `m_member_idx` (the user's decision 2026-12-17)

Replaces `m_member` in the piece 1 section above (the user's first suggestion `m_groupIdx` reads as
the index of a group; the value indexes a member inside one group). The first parameter of
`AddZAnim`, `AddAnim` and `AddSound(int, ...)` is `int member_idx`. The `m_unused` request is
withdrawn by this decision.

### Four functions passed over in the decided files (the user's decisions 2026-12-17)

- 0x276290 = `CRdrIO::ValidateFormat()`, paired with SOCOM 1's `CRdrFile::ValidateFormat`
  0x242f40 (was: new helper / removed). The same balance check (parentheses outside quotes and ';'
  comments). The class: zrdr_read builds a local object with the vtable 0x554170 (RTTI `CRdrIO` :
  `CIO`, `CFileIO`, `CBufferIO`), opens it, passes it to 0x274ce0, which passes it on; the slots
  used (+0x20 fseek, +0x24 fread) are `CBufferIO`'s, inherited.
- 0x274ce0 is therefore recorded as `CRdrIO::Preprocess()` (replaces `_preprocess`): its only
  argument is that object. Member against free function is not provable from the code.
- 0x276410 = `_get_pptoken(const char*)`, paired with SOCOM 1's 0x242de0 (was: new / removed).
  Results are bits: `pptoken_define` 1, `pptoken_undef` 2, `pptoken_ifdef` 4, `pptoken_else` 8,
  `pptoken_endif` 16, `pptoken_include` 32.
- 0x324a10 = `CAiSAction::SetAction(CSealCtrlAi*, CNodeAction*, int value)`; `CAiSAction` +0x74
  `m_stand_loc` (invented); `m_action`, `m_value`, `m_loc` are the prototype's members.
- 0x274be0: library (one jump to `basic_string::assign`).

Still without exact `std::` identities (library template code beside its users): 12 vector helpers
in zBone (0x205db0-0x206030), 5 in fts_net_turret.cpp (0x23eb50-0x23f190), 5 in zrdr_parse.cpp
(0x2772d0, 0x2774c0, 0x277940, 0x2779b0, 0x277a30), 4 in zrndr_pipe.cpp (0x27b180-0x27b240).

## Library groups for the unplaced runs in the network and codec region (2026-12-17)

The coordinator's work at the user's request. The earlier checkers had already identified these
functions in their bases; what was missing was the library group (owner `provider:<library>`), so
the runs counted as unplaced. An earlier count in this discussion (16 library runs, 917 functions)
was too high: it ignored the 635 functions checkers had already given a library group. Really
unplaced were seven runs and three single functions, 418 functions.

Groups follow the checkers' precedent: the SCE-RT libraries (rt_comm, rt_msg_client, rt_audio and
its codec.c, rt_lpc) are `provider:Medius`, as rt_audio's 0x4541c8-0x456c80 already is. New groups:
`provider:GSM 06.10 codec`, `provider:Sase voice codec`, `provider:SCE libdbc`,
`provider:SCE libpad2`.

- 0x467b78-0x46a100 (37) and 0x46ea70-0x46ef48 (29): rt_audio ("rt_audio version: 1.08.0003").
- 0x487598-0x4878c0 (7) rt_msg_client.c; 0x487918-0x488e50 (24) rt_audio's codec.c;
  0x488f28-0x4890d0 (3) after codec.c without a string (counts the interrupt handlers): placed
  with it as a guess.
- 0x489758 libinet (guess sceInetPoll); 0x48a448, 0x48aa18 libnet RPC wrappers.
- 0x48bd58-0x48efe8 (39): the GSM 06.10 codec (codec.c type 34), with its three MMI helpers.
- 0x4947b0-0x495ba0 (11): the rt_lpc codec.
- 0x49b650-0x49be10 (14): Medius requests for new packet types (0x49b650 is SOCOM 1's
  sub_3d4ea0).
- 0x4a1160-0x4afc78 (241): the Sase voice codec: SaseEncVad (encoder and voice activity
  detection; asserts with "NellyNull" and file names BitPackC.c .. VoicLD.c), the shared FFT
  objects (fftIf.c, fft4CFG.c, rFft2G.c), SaseDec (DecSC.c, SetAmps.c, SWSynth.c) and the six hook
  setters after it. Its game callers are at 0x3950e0-0x395190 (the unplaced run after zNetDme.cpp).
- 0x452768-0x453650 (17) libdbc and 0x453678-0x454068 (15) libpad2, the tail of the run after
  zNetMedius.cpp. The head of that run, 0x44ffa0-0x452710 (47 functions: friends list, ignore
  list, LAN play), is game code and stays for the user's placement.

Left unplaced: the ten 8-byte stubs 0x48f188-0x48f1d0 between the GSM codec and libptt (called
from rt_audio; no string, twins undecidable).

```tsv
0x467b78-0x46a100	-	rt_audio voice library (SCE-RT; grouped with Medius as the checkers grouped rt_audio's 0x4541c8-0x456c80)	coordinator	2026-12-17	provider:Medius	
0x46ea70-0x46ef48	-	rt_audio voice library: the version getter, the public forwarders and the clock (SCE-RT; grouped with Medius)	coordinator	2026-12-17	provider:Medius	
0x487598-0x4878c0	-	rt_msg_client.c helpers (SCE-RT)	coordinator	2026-12-17	provider:Medius	
0x487918-0x488e50	-	rt_audio's codec.c (SCE-RT; grouped with Medius)	coordinator	2026-12-17	provider:Medius	
0x488f28-0x4890d0	-	three functions after codec.c without a string (interrupt-handler count); placed with it	coordinator	2026-12-17	provider:Medius	guess
0x489758-0x489758	-	libinet RPC wrapper (guess sceInetPoll)	coordinator	2026-12-17	provider:SCE libinet	
0x48a448-0x48a448	-	libnet RPC wrapper (function 0x35)	coordinator	2026-12-17	provider:SCE libnet	
0x48aa18-0x48aa18	-	libnet RPC wrapper (function 0x23)	coordinator	2026-12-17	provider:SCE libnet	
0x48bd58-0x48efe8	-	the GSM 06.10 codec (codec.c type 34) with its three R5900 MMI helpers; a new library	coordinator	2026-12-17	provider:GSM 06.10 codec	
0x4947b0-0x495ba0	-	the rt_lpc codec (SCE-RT, new; grouped with Medius)	coordinator	2026-12-17	provider:Medius	
0x49b650-0x49be10	-	Medius requests for the new packet types	coordinator	2026-12-17	provider:Medius	
0x4a1160-0x4afc78	-	the Sase voice codec: SaseEncVad, the shared FFT objects, SaseDec and the hook setters; a new library	coordinator	2026-12-17	provider:Sase voice codec	
0x452768-0x453650	-	libdbc (strings sceDbc...: rpc error)	coordinator	2026-12-17	provider:SCE libdbc	
0x453678-0x454068	-	libpad2 (string libpad2: buffer addr is not 64 byte align)	coordinator	2026-12-17	provider:SCE libpad2	
```

### seal_aigroup.cpp, piece 2: the group (accepted by the user 2026-12-17)

`CAiGroup` (about 92 bytes; all member names invented): `m_flags` +0x00 (1 has a camera action,
2 has a group sound, 4 changes how members walk in), `m_id` +0x04 (from the static counter
gp-0x7080), `m_loc` +0x08 (centre cell), `m_pos` +0x0c (centre position), `m_radius` +0x18
(default 10.0), `m_members` +0x1c (vector of `CSealCtrlAi*`: count +0x20, data +0x24),
`m_entries` +0x28 (list; front node +0x30), `m_state` +0x34, `m_time` +0x38 (the entry's clock),
`m_pause` +0x3c, `m_cur_entry` +0x40 (the entry the script fills; replaces piece 1's `m_actions`),
`m_member_locs` +0x44 (vector of `CAiMapLoc`), `m_release_anim` +0x54. +0x50 and +0x58 are zeroed
by the constructor and not read by anything examined.
`CAiGroup::entry` (invented type name): `m_actions` (list of `action*`), `m_state` +0x0c with
`ENTRY_START` 1, `ENTRY_RUN` 2, `ENTRY_DONE` 3.
`GROUP_STATE`: `GROUP_IDLE` 0, `GROUP_GATHER` 1 (each member gets AI state 8 with its place: its
`m_member_locs` entry, else the cell at centre + radius on a circle), `GROUP_MOVING` 2 (until no
member's top state is 8), `GROUP_RUN` 3 (`TickEntry`; an entry done: erased, `m_pause` 0.5,
`GROUP_PAUSE` 4; no entries: `GROUP_DONE` 5).
`TickEntry` 0x33dd20: `ENTRY_START`: clock 0, every action ticked with its member
(`m_member_idx` into `m_members`), the first member whose action runs is looked at by the others
(the centre when none), then `ENTRY_RUN`: clock += dt (gp-0x61d8), all ticked, `ENTRY_DONE` when
all are done.
Functions: `CAiGroup()` 0x33ea00, `~CAiGroup()` 0x33e910, `Start()` 0x33e3d0, `Tick()` 0x33dfa0,
`TickEntry()` 0x33dd20, `AddMember(CSealCtrlAi*)` 0x33e6f0 (wakes the seal, pushes state 2, stores
`m_id` in the seal), `RemoveMember(CSealCtrlAi*)` 0x33e580, `SetMemberLoc(u32, const CAiMapLoc&)`
0x33e480, `BeginEntry()` 0x33e510, `EndEntry()` 0x33e500, `Release()` 0x33e880 (stops every
action, erases the entries, activates `m_release_anim`, removes every member; callers
`CSealCtrlAi::OnWeaponHit`, `OnWeaponEvent`), `entry::Stop()` 0x33eb80,
`CSealCtrlAi::SetGroup(CAiGroup*)` 0x33faf0; `SEAL_AI_PARAMS` +0x1dc `m_group_id` (`CSealCtrlAi`
+0x42c). Library: 0x33eaa0 (for_each), 0x33fca0 (remove_copy).
Weak: the AI state numbers 2, 8 and 18 are named only by use (SOCOM 2 renumbered `AI_STATE`). [2026-12-19: not renumbered; 2, 8 and 18 are SOCOM 1's HOLD, GOTO and SUSPENDED, see the end of this note.]

Remaining in the file (piece 3, 21 functions): the static list of groups (0x33f830-0x33fb10
without 0x33faf0, 0x340170), the list code (0x33f040, 0x33fd10-0x3400b0, 0x340090) and the
iterator helpers 0x33eb30-0x33ebe0.

### seal_aigroup.cpp, piece 3: the static list of groups (accepted by the user 2026-12-18)

All names invented. Statics of `CAiGroup`: `m_groups` 0x5c1f10 (list of `CAiGroup*`), `m_next_id`
gp-0x7080, `m_dt` gp-0x61d8. Functions: `Create(int member_count)` 0x33fa70 (new, 0x5c bytes,
appended to `m_groups`, `m_members` reserved; caller the ai::GROUP begin), `Find(u32 id)` 0x33f8c0,
`TickAll(float dt)` 0x33f9f0 (end of `CSealCtrlAi::PreTick`: stores `m_dt`, remove_if with
`TickGroup`, erases the tail), `TickGroup(CAiGroup*)` 0x33f870 (`Tick`; when finished `Finish`),
`Finish(CAiGroup*)` 0x33f840 (`Release`, delete), `Delete(CAiGroup*)` 0x33f830 (delete only),
`DeleteAll()` 0x33f940 (caller `ReleaseDatabaseHandles`), `ResetIds()` 0x33f9e0 (`m_next_id` = 1;
caller `AcquireDatabaseHandles`), `CSealCtrlAi::GetGroup()` 0x33fb10 (`Find(m_group_id)`),
`CAiGroup::entry::~entry()` 0x33f040. Static member against free function is not provable for
0x33f830-0x33f9f0.
Library (recorded 2026-12-17): the list iterator helpers 0x33eb30, 0x33eb40, 0x33eb60, 0x33ebe0,
`remove_if` 0x33fd10, `remove_copy_if` 0x3400b0, the `list<entry>` constructor 0x340090, insert
0x33ff60, erases 0x33fe00 and 0x33fed0, and the destructor of `m_groups` 0x340170.
The file is complete: 56 functions.

## Row 11: the sound queue classes are zsnd_queue.cpp, 0x34d120-0x34db80 (2026-12-18)

The run 0x34c8a0-0x34db80 (34 new functions between headset.cpp and zsys_sched.cpp, no file-name
string) has two blocks. Block A, 0x34c8a0-0x34d0b0 (9 functions): a static store of playing 3D
sounds in three vectors (0x5c7020, 0x5c7040, 0x5c7060), whose destructor 0x34d0b0 is registered by
the one new initialiser 0x54e600 (between zsnd_jukebox.cpp's and zsys_sched.cpp's). Block B,
0x34d120-0x34db80 (25 functions): `CSndQueue`, `CSndQueueEntry`, `CSndVocalQueue : CSndQueue`,
`CSndVocalQueueEntry : CSndQueueEntry` (RTTI names); no initialiser of its own, its one
`CSndVocalQueue` object is built by zsnd_csnd.cpp's initialiser.

The user's decision: the queue classes go into `src/gamez/zSound/zsnd_queue.cpp` (file name the
coordinator's, invented). Block A's file is not decided yet. Whether the two blocks are one
translation unit is not provable from the code.

Read so far (names proposed by the coordinator, not decided): `CSndQueue` (32 bytes, vtable
0x555000) has a vector of waiting entries +0x04, a pool of entries +0x10 and the playing instance
+0x1c; virtual slots +0x08 stop 0x34d390, +0x0c called when an entry starts 0x34d1e0, +0x10 makes
30 pool entries 0x34d700, +0x14 frees them 0x34d530; tick 0x34d460, play-next 0x34d210, pool
allocation 0x34d3d0. An entry's float +0x04 is a time limit: a waiting entry whose limit ran out is
dropped unplayed. `CSndVocalQueue` adds the owner of the playing line +0x20; add 0x34d9b0 (caller
`CCharacterType::PlayAt`), remove by owner 0x34d890 (caller `CZSealBody::OnDeath`).
`CSndVocalQueueEntry` (40 bytes): owner +0x14, position +0x18, has-position byte +0x24.
0x34d7d0 (`CSndQueueEntry`'s slot +0x08) is not a function in Ghidra yet and was not read.

```tsv
0x34d120-0x34db80	-	the user's decision 2026-12-18: the sound queue classes CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry (RTTI names) and the library vector code beside them; file name invented (the coordinator's)	coordinator	2026-12-18	src/gamez/zSound/zsnd_queue.cpp	guess
```

### Row 11, block A: `CSndAmbient`, zsnd_ambient.cpp, 0x34c8a0-0x34d0b0 (the user's decision 2026-12-18)

The user's decision: because block A has its own initialiser (0x54e600, which only zeroes the three
vectors and registers their destructor 0x34d0b0), it is a new class of static functions,
`CSndAmbient`, in `src/gamez/zSound/zsnd_ambient.cpp`. Class name and file name are the user's and
invented: the image has no RTTI record, vtable or string for it, and no function takes an object.

What the block does: a distance manager for 3D bank sounds. Record (12 bytes): position pointer
+0x00, `CSnd*` +0x04, `CSndInstance*` +0x08. Statics: 0x5c7060 every registered record (reserve
50), 0x5c7020 the records playing now (reserve 15), 0x5c7040 scratch for the records stopped in a
pass (reserve 15), 0x5598f4 a float timer, gp-0x60fc a word zeroed by the set-up.
- 0x34ced0 (caller `CSnd::PlaySound3D`, only for a bank sound whose flag bit 1 of `CSnd` +0x24 is
  set): registers the instance unless the same sound at the same position is registered; the new
  record goes into the all and the playing vectors.
- 0x34ca80 (caller `CSnd::PostTick`, argument dt): every 2 seconds stops the playing records whose
  position is at or beyond 1.15 x `m_range.y` from the listener (`CSnd::m_listenermatrix`
  0x5c6d90), then starts again (the sound's virtual +0x14, volume 1.0) every registered record that
  is not playing and is inside that distance.
- 0x34d060 (caller `CSnd::Init`): the three reserves. 0x34c9d0 (callers `CSnd::UnloadAllSounds`,
  `CSnd::Close`): deletes the records, zeroes the three counts.
- Do-nothing functions: 0x34c8a0 and 0x34c8b0 (empty; caller `UnloadAllSounds`), 0x34c900 (walks
  the playing and the all vectors; called at the start of each pass), 0x34c8c0 (walks
  `CSndInstance`'s list 0x5c6ec4; called from `PlaySound3D` and `PlaySoundVolPanPitch` when 30 or
  more instances play). 0x34c8c0 is not SOCOM 1's `CSndInstance::CleanupInstances` (paired with
  0x3489e0); SOCOM 1's `CSndInstance::DebugSoundList` has no pair in SOCOM 2, but a `CSndInstance`
  function would not stand inside this unit, so 0x34c8c0 stays with `CSndAmbient`.
- 0x34d0b0: library, the destructor of a vector of pointers (same body as 0x34d620).
Guess: flag bit 1 is the loop flag (`m_isLooping` packed into bits), which would make these the
looping ambient sounds; not checked against the loader. Function names are not decided yet.

```tsv
0x34c9d0-0x34d0b0	-	the user's decision 2026-12-18 (the user's class and file names, invented): CSndAmbient, static functions over three static vectors of 3D sound records (stops registered sounds beyond 1.15 x their range from the listener and restarts them inside it); a new translation unit by its initialiser 0x54e600; the run's head 0x34c8a0-0x34c900 went to zsnd_dbg.cpp	coordinator	2026-12-18	src/gamez/zSound/zsnd_ambient.cpp	guess
```

### Row 11: 0x34c8c0 is `CSndInstance::DebugSoundList` (found 2026-12-18 on the user's question)

A correction to the block A section above, which kept 0x34c8c0 with `CSndAmbient`. SOCOM 1's
`CSndInstance::DebugSoundList` (0x306170 in the release; the prototype's symbol) is called from
exactly `CSnd::PlaySound3D` and `CSnd::PlaySoundVolPanPitch`, each when 30 or more sounds play, and
walks the instance list with the listing compiled out. 0x34c8c0 has the same body and the same two
call places. The pair is a fact; the settled rows 'new' (0x34c8c0) and 'removed' (0x306170) are
replaced by it.

What follows from it: a `CSndInstance` function stands after headset.cpp, away from the other
`CSndInstance` functions, so the four do-nothing functions at the head of the run (0x34c8a0 and
0x34c8b0 empty, called first thing in `CSnd::UnloadAllSounds`; 0x34c8c0; 0x34c900, the walk over
the ambient vectors) look like one group of debug listings with their bodies compiled out, of more
than one class. Whether they are the head of zsnd_ambient.cpp or a file of their own before it is
not provable (the group has no static object, so it would have no initialiser either way). The
range row of block A still gives all nine to zsnd_ambient.cpp; the user decides.
Not matches for the two empty functions: SOCOM 1's `CSnd::CleanupLoading` (empty there too, but
called from `CMission::Open`, not from `UnloadAllSounds`).

### Row 11: the debug listings are zsnd_dbg.cpp, 0x34c8a0-0x34c900 (the user's decision 2026-12-18)

The four do-nothing functions at the head of the run go into `src/gamez/zSound/zsnd_dbg.cpp` (the
user's file name, invented). `CSndAmbient` stays in zsnd_ambient.cpp and now starts at 0x34c9d0:
the initialiser 0x54e600 belongs to the unit that defines its three vectors. The block A row above
was narrowed to 0x34c9d0-0x34d0b0 (5 functions: 0x34c9d0, 0x34ca80, 0x34ced0, 0x34d060 and the
library destructor 0x34d0b0). zsnd_dbg.cpp holds functions of more than one class:
`CSndInstance::DebugSoundList` 0x34c8c0 and the walk over `CSndAmbient`'s vectors 0x34c900; the
two empty functions 0x34c8a0 and 0x34c8b0 have no class evidence. The split is a decision, not
provable: a unit without static objects has no initialiser.

```tsv
0x34c8a0-0x34c900	-	the user's decision 2026-12-18 (the user's file name, invented): four debug listings with their bodies compiled out: two empty functions called first in CSnd::UnloadAllSounds, CSndInstance::DebugSoundList 0x34c8c0 (paired with SOCOM 1's), and the walk over CSndAmbient's vectors 0x34c900; no static object, so no initialiser; the split from zsnd_ambient.cpp is not provable	coordinator	2026-12-18	src/gamez/zSound/zsnd_dbg.cpp	guess
```

### `CSndAmbient`: names (proposed by the coordinator, accepted by the user 2026-12-18; all invented)

`Init()` 0x34d060, `Add(CSndInstance*)` 0x34ced0, `Tick(float dt)` 0x34ca80, `Clear()` 0x34c9d0,
and in zsnd_dbg.cpp `DebugList()` 0x34c900. Statics: `m_all` 0x5c7060, `m_playing` 0x5c7020,
`m_stopped` 0x5c7040, `m_timer` 0x5598f4. Library: the vectors' destructor 0x34d0b0.
The two empty functions keep the coordinator's placeholders "for now" (the user): `Unload1()`
0x34c8a0 and `Unload2()` 0x34c8b0, written as `CSndAmbient`'s; neither the names nor the class has
evidence (`UnloadAllSounds` calls 0x34c8b0 first). Not named: the record type and gp-0x60fc.

### zsnd_queue.cpp: names (proposed by the coordinator, accepted by the user 2026-12-18)

Facts: the four class names (RTTI), the vtables and their slots, the sizes. Invented: every function
and member name.

`CSndQueue` (32 bytes, vtable 0x555000): `m_queue` +0x04 (vector of waiting entries), `m_pool`
+0x10 (vector of all entries), `m_instance` +0x1c (the sound playing). `CSndQueue()` 0x34d7a0;
virtuals `Stop()` +0x08 0x34d390, `OnPlay(CSndQueueEntry*)` +0x0c 0x34d1e0 (only the two empty
walks), `CreateEntries()` +0x10 0x34d700 (30 entries when the pool is empty), `FreeEntries()` +0x14
0x34d530 (shared with the vocal queue; not read in detail); `Tick(float dt)` 0x34d460 (nothing
playing: `PlayNext`; instance finished: released; every waiting entry's `m_timeout` -= dt, not
below 0), `PlayNext()` 0x34d210 (drops front entries whose time ran out, plays the first live one,
`OnPlay`, entry back to the pool; a failed play tries the next), `AllocEntry()` 0x34d3d0,
`DumpQueue()` 0x34d180 and `DumpPool()` 0x34d120 (walks with nothing in them).
`CSndQueueEntry` (20 bytes, vtable 0x555018): `m_timeout` +0x04 (float: a waiting entry is dropped
unplayed when it runs out), `m_sound` +0x08 (`CSnd*`), `m_volume` +0x0c (an int, converted to
float as the play volume; always 1 in this build: the constructor's value and `PlayAt`'s),
`m_used` +0x10 (bool). `CSndQueueEntry()` 0x34d820, `Play()` +0x08 0x34d7d0 (a tail call of the
sound's virtual +0x10 with (float)m_volume, 0, 0xff; read from the image's words, Ghidra has no
function there), `SetUsed(bool)` 0x34d800, `Set(float timeout, CSnd*, int volume)` 0x34d810.
`CSndVocalQueue : CSndQueue` (vtable 0x555030; the one object 0x5c6e40, built by zsnd_csnd.cpp's
initialiser): `m_owner` +0x20 (whose line plays, -1 for none). `CSndVocalQueue()` 0x34db40,
`Stop()` 0x34d980, `OnPlay` 0x34d850 (takes the entry's owner), `CreateEntries()` 0x34da90,
`Add(float timeout, CSnd*, u32 owner, const CPnt3D* pos, int volume)` 0x34d9b0 (through the
forwarder 0x3443d0 from `CCharacterType::PlayAt` 0x281e90, which passes 3.0 and 1, and only for a
sound whose flag bit 3 is clear; with the bit set it plays at once), `Remove(u32 owner)` 0x34d890
(through 0x3443c0 from `CZSealBody::OnDeath`).
`CSndVocalQueueEntry : CSndQueueEntry` (40 bytes, vtable 0x555048): `m_owner` +0x14, `m_pos`
+0x18, `m_has_pos` +0x24. `Play()` 0x34db80 (the sound's virtual +0x14 at `m_pos`, else +0x10).
Library: the vector code 0x34d620, 0x34d690, 0x34d6d0, 0x34d6e0.

## Row 12: the new glyph code is ztwod_font.cpp, 0x359960-0x35cbf0 (2026-12-18)

56 new functions directly after `C2DFont::Load` (0x359460, ztwod_font.cpp's in SOCOM 1), which
calls into the run: loaders for new font-file tags of Korean glyph composition ("Jamo",
"LeadRangeLayouts", "VowelRangeLayouts", "LeadLayoutUsage", "CharLayouts", "Styles", "Elems",
"DispPos", "HorScale", "VertScale"), the glyph lookup 0x359fd0 (called by the `C2DString` code
where SOCOM 1 called `C2DFont::GetEntry`), the destructor work 0x359e70, and map and vector
helpers.

The user's decision (the user's assumption, the coordinator's proposal): the run is not another
translation unit; it is `src/gamez/zTwoD/ztwod_font.cpp`. Checked against the initialiser table: no
initialiser registers or constructs anything in 0x359960-0x35cbf0 (the neighbours are 0x54e7f0,
whose vector's functions are 0x356040 and 0x357530, and `__sinit_ztex_manager.cpp`). That agrees
with one unit and does not prove it: a unit without static objects has no initialiser. The bodies
are not read yet.

```tsv
0x359960-0x35cbf0	-	the user's decision 2026-12-18: the new C2DFont glyph code (Korean glyph layouts, the font map) continues ztwod_font.cpp after C2DFont::Load, which calls into it; no initialiser of its own	coordinator	2026-12-18	src/gamez/zTwoD/ztwod_font.cpp	
```

### Row 12: first reading (2026-12-18; nothing named or decided)

Read so far: 0x359fd0, 0x359990, 0x35b1f0, 0x35a2a0, 0x35b010, 0x35acd0, 0x35b600.
- 0x35b010 (font, reader node; caller `C2DFont::Load`): the "Jamo" block. For each of 51 jamo names
  (the string table 0x526fd0, first "Kiyeok") calls 0x35acd0; then 0x35b250 ("CharLayouts"),
  0x35a390 ("VowelRangeLayouts"), 0x35a790 ("LeadRangeLayouts"), 0x35aae0 ("LeadLayoutUsage"), each
  taking the name list the one before built (four local vectors of strings, freed by 0x35d300);
  then four ints into the font: +0x6ac (tag 0x5270d0, minus 1), +0x6b0 (0x527210), +0x6b4
  (0x527220), +0x6b8 (0x527230): "texture", "baseline", "lKerning", "rKerning" by the checker's
  list, order not matched to the tags yet.
- 0x35acd0 (font, style-name list, jamo node, jamo index): the font holds 51 records of 0x20 bytes
  from +0x00; a record is 16 bytes read by 0x35a060 from the tags 0x5271f0 / 0x5271f8, then at
  +0x10 a map from style index to another 16 bytes (0x35bfc0 find-or-insert); the "Styles" entries
  (0x527200) are named by tag 0x5271a8 and new names are appended to the list (insert<CSaferStr>
  0x35ccd0).
- 0x35b600 (target, node, name list): the "Elems" list (0x527250); for each element 0x35bb40 gives
  a record from the tags 0x5271f0 / 0x5271f8, and 0x35a2a0 fills its +0x08..+0x13.
- 0x35a2a0: reads a pair of 16-bit values (tag 0x527160, "DispPos"; the second stored negated) and
  two floats defaulting to 1.0 (0x527168 "HorScale", 0x527178 "VertScale") into a 12-byte record.
- 0x359fd0 is not a map lookup (the checker's row): over a vector of 20-byte elements (count +0x08,
  data +0x0c) it returns the largest value of short +0x08 + short +0x02 * float +0x0c, a composed
  glyph's extent; the decompiler drops the result.
- 0x359990 stores a word; 0x35b1f0 is a deleting destructor of a string vector (0x35d300).
Not read: the other 49 functions.

### Row 12: second reading, the other 49 functions (2026-12-18; nothing named or decided)

All 56 are read now. Bodies from the Ghidra program; callers from a `jal` scan of the ELF.
0x35cb00 has no function in Ghidra (its only use is as a constructor address handed to 0x1812d0
by 0x35c9a0); read from its ten instructions.

**The glyph map (key: 16-bit character code).** The font starts with a tree map: root +0x04,
compare byte +0x08, leftmost +0x0c. A node has the key at +0x10 and the glyph at +0x20.
- 0x359bc0 (font, handle, code): the glyph lookup, the place of SOCOM 1's `C2DFont::GetEntry`
  (callers 0x362630, 0x362c90, 0x362f20, 0x363d20, the `C2DString` code; the first row-12 note
  gave that role to 0x359fd0). The handle is two words: the glyph and a glyph it owns, freed on
  every path. Found: the map's glyph. Code 0x0d: null. Code 0xac00-0xd7a3 (a Hangul syllable)
  with the jamo block (font +0x38) present: a new 0x30-byte glyph, composed by 0x3591f0, owned by
  the handle. Otherwise the glyph of `'A' + code % 26`, and failing that the map's first glyph.
- 0x35bf40 find; 0x35bc20 find-or-insert (inserts through 0x35d4e0; returns the pair);
  0x35c110 frees a subtree (recursive; glyph destructors 0x35c450 and 0x35bea0); 0x35c530 clear;
  0x35c570 swap; 0x35c630 constructor; 0x35bf30, 0x35c410, 0x35c420, 0x35c520 return their
  argument; 0x35c430 frees a node; 0x35c440 returns this + 4.
- Glyph, 0x30 bytes: code +0x00; vector of elements +0x04 (count +0x08, data +0x0c); a short
  +0x10, -1 by default and 8 for code 0x20; baseline +0x12; lKerning +0x14; rKerning +0x16;
  texture index +0x18; has-colour byte +0x1a; colour as four ints +0x20 (the fourth is 0x80).
- Element, 20 bytes: UL.x +0x00; LR.x - UL.x +0x02; texture height - UL.y - 1 +0x04; texture
  height - LR.y +0x06; DispPos x +0x08 and negated y +0x0a; HorScale +0x0c; VertScale +0x10.
  0x35c8e0 resizes the element vector (new elements zero with both scales 1.0).

**Character loading.**
- 0x35b770 (font, character node; caller `C2DFont::Load`): one character. "texture" (minus 1)
  picks a texture from the font's list (count +0x14, data +0x18) for its height. With a "Code"
  tag: the glyph of that code, elements by 0x35b600 ("Elems"). Without: the code is the node's
  first value (the first character of a string, or an int) and one element by 0x35bb40 from the
  node's second and third values: SOCOM 1's form. Then "baseline", "lKerning", "rKerning" and
  "color" into the glyph. It ends with the extent sum of 0x359fd0, inline, result unused.
- 0x35bb40 (glyph, UL node, LR node, texture height): appends an element and fills its first four
  shorts. 0x35a060 reads the two pairs (four ints: UL.x, UL.y, LR.x, LR.y).
- 0x3599a0: the value at an index of a reader list as an int. 0x359a60: 0x274060(node, tag, 0).

**The jamo block (font +0x38).** 51 records of 0x20 bytes (16 bytes and a map from style index to
16 bytes), then three vectors and a table; the four ints of the first note follow at +0x6ac.
- 0x35b250 "CharLayouts" (+0x660, elements of 0x48 bytes): per layout three parts by the name
  table 0x5270b8 ("Lead", "Vowel", "Trail"), each 0x18 bytes: the 12-byte record of 0x35a2a0 and
  a vector of style indexes ("Styles", looked up in the style-name list).
- 0x35a390 "VowelRangeLayouts" (+0x66c, 28 shorts each): "Default" or "NoTrail" first, then one
  per trailing consonant (27, index table 0x526d90); the values are indexes into the CharLayouts
  name list, the default where a jamo has no entry.
- 0x35a790 "LeadRangeLayouts" (+0x678, 21 shorts each): one per vowel (table 0x526d70), indexes
  into the VowelRangeLayouts name list, "Default" where absent.
- 0x35aae0 "LeadLayoutUsage" (+0x684, 19 shorts): one per lead consonant (table 0x526d50),
  indexes into the LeadRangeLayouts name list.
- Every loader but the last appends its entries' "Name" to its own list (0x35ccd0).
- 0x35c9a0, 0x35cb30, 0x35cbf0 resize the three vectors (new shorts are -1); 0x35cb00 and
  0x35ca80 construct and destroy a CharLayouts part.
- The record's map (key: int): 0x35bfc0 find-or-insert, 0x35c090 find, 0x35c650 frees a subtree,
  0x35c8c0 constructor; 0x35c880, 0x35c890, 0x35c8a0, 0x35c8b0 as the glyph map's stubs.
  0x359b70 and 0x359af0 construct and destroy a record.

**Font reset.** 0x359e70: clears the glyph map (swap with an empty one), resets the member at
+0x10 (0x280120, 0x280110, 0x2800d0), destroys the jamo block (its three vectors by 0x35d290,
0x35d220, 0x35d1b0, the 51 records, then the block), zeroes +0x1c to +0x50 and sets the floats
+0x30, +0x34, +0x54 to 1.0.

**Small ones (callers `C2DFont::Load` and 0x35a2a0).** 0x359960 copies two words; 0x359980 stores
a word at +4; 0x359a50 zeroes two words; 0x359a70 zeroes one; 0x359a80 sets a short to -1;
0x359a90, 0x359ab0, 0x359ad0 zero three words (empty vectors).

**For the placement.** Some of the run is called from outside zTwoD's font code: 0x359e70 from
0x3ec720, 0x3ecd40, 0x3ed300, 0x3f8880, 0x3f8de0, 0x3fa5f0, 0x3fd0c0, 0x40ea00, 0x4bf810;
0x35c110 from seven of those; 0x35c630 from 0x3ed440 and 0x4103b0; 0x35b1f0 from 0x3eaf60. In the
other direction 0x35c090 and 0x35c8e0 are called by 0x359040, which lies before `C2DFont::Load`.
Not looked into; it does not contradict the row's decision by itself (a font destroyed or built
inline elsewhere gives the same picture).

### Row 12: names (proposed by the coordinator, accepted by the user 2026-12-18)

Facts: `GetEntry` and the member spellings `m_charlist`, `m_offset`, `m_width`, `m_top`,
`m_bottom`, `m_baseline`, `m_lKerning`, `m_rKerning` are SOCOM 1's (the same role here); the load
function names are the font file's tags. Invented: every type name but `C2DFontEntry`, every
other function and member name. `C2DFontElement` is the user's spelling (the proposal was
`C2DFontElem`); `LoadElements`, `AddElement` and `m_elements` follow it (the coordinator's choice).

`C2DFont`: `m_charlist` +0x00 (now a map from 16-bit code to `C2DFontEntry`), `m_textures` +0x10
(vector), `m_korean` +0x38 (`C2DFontKorean*`). `GetEntry(C2DFontEntryPtr&, u16 code)` 0x359bc0,
`Unload()` 0x359e70, `LoadChar(_zrdr*)` 0x35b770.
`C2DFontEntryPtr` (two words): `m_entry`, `m_owned`.
`C2DFontEntry` (0x30 bytes): `m_code` +0x00, `m_elements` +0x04, `m_baseline` +0x12, `m_lKerning`
+0x14, `m_rKerning` +0x16, `m_texture` +0x18, `m_has_color` +0x1a, `m_color` +0x20.
`GetDisplayWidth()` 0x359fd0, `LoadElements(_zrdr*, s16 texheight)` 0x35b600,
`AddElement(_zrdr* ul, _zrdr* lr, s16 texheight)` 0x35bb40.
`C2DFontElement` (20 bytes): `m_offset` +0x00, `m_width` +0x02, `m_top` +0x04, `m_bottom` +0x06,
`m_disp` +0x08 (`C2DFontDisp`).
`C2DFontDisp` (12 bytes): `m_x` +0x00, `m_y` +0x02, `m_hor_scale` +0x04, `m_vert_scale` +0x08.
`Load(_zrdr*)` 0x35a2a0.
`C2DFontKorean`: `m_jamo[51]` +0x00 (`C2DFontJamo`, 0x20 bytes), `m_char_layouts` +0x660 (vector
of `C2DFontCharLayout`, 0x48 bytes: three `C2DFontCharPart` of 0x18), `m_vowel_range_layouts`
+0x66c, `m_lead_range_layouts` +0x678, `m_lead_layout_usage[19]` +0x684. `Load(_zrdr*)` 0x35b010,
`LoadJamo(names, _zrdr*, int index)` 0x35acd0, `LoadCharLayouts` 0x35b250,
`LoadVowelRangeLayouts` 0x35a390, `LoadLeadRangeLayouts` 0x35a790, `LoadLeadLayoutUsage` 0x35aae0.
File helpers: `FontBox(s32 box[4], _zrdr* ul, _zrdr* lr)` 0x35a060, `FontIntAt(_zrdr*, u32 index)`
0x3599a0.
The other functions of the run (maps, vectors, their stubs, constructors, destructors) have no
invented names; their rows say what each is.

Not named: the entry's short +0x10 (-1 by the constructor, 8 for the space; its readers are the
`C2DString` code, not read), the rest of `C2DFont` (+0x1c to +0x54), the four ints at
`C2DFontKorean` +0x6ac, the members of `C2DFontJamo` and `C2DFontCharPart`; 0x3591f0 (composes a
syllable) and 0x359040, before `C2DFont::Load`, are not read.

The user's remark on member names, the same day: invented member schemes may vary from class to
class; the classes mostly follow Hungarian notation, some camel case, some snake case. The members
above were accepted as written.

### Row 12: `C2DFont::Load`, the composition and the entry's width (read 2026-12-18)

Read: `C2DFont::Load` 0x359460, 0x359040, 0x3591f0, `C2DString::AddCharacter` 0x362f20, 0x363d20.

**`C2DFont` keeps SOCOM 1's member order** (no vptr at +0x00 in these functions; `GetAssetLibs`
in this build is not looked for). By `Load`'s tags, SOCOM 1's spellings where the role is the
same (entered under the user's bulk rule for names that follow the prototype):
`m_charlist` +0x00; `m_textures` +0x10 ("texture" or the list "textures", SOCOM 1's one
`m_pTexHandle`); `m_pGlowTexHandle` +0x1c ("glowtexture"); `m_displaytop` +0x20 ("topy");
`m_displaybottom` +0x24 ("boty"); `XPadding` +0x28 ("xspacing"); `m_avgWidth` +0x2c (the sum of
`LoadChar`'s results over the character count: `LoadChar` returns the display width, so its
closing extent loop is used; the earlier note called it unused); `m_opacity` +0x30 ("opacity");
`m_scale_factor` +0x34 ("scale", 1.0 without the tag); `m_korean` +0x38 (a 0x6bc-byte block,
made when the face has "Korean").
New and not named yet: a byte +0x3c set when the face has "dropshadow"; two ints +0x40 (its
"offset"); three floats +0x48 (its "color", by 0x272d30); a float +0x54 (its "opacity", default
1.0); the face name +0x58 (a string, set first).

**`C2DFontEntry` +0x10 is `m_displaywidth`** (SOCOM 1's name and use): `AddCharacter` adds it to
the line length unless it is -1, when it takes `GetDisplayWidth()` scaled; then `XPadding` (now
the font's, SOCOM 1 added the entry's `m_xspacing`) and `m_rKerning`. 0x363d20 (new function,
the place of the prototype's scaled-width loop body) returns
`(GetDisplayWidth() - 1) * scales + 0.5 + XPadding`.

**Composition.** 0x3591f0 (block, entry, code, font; caller `GetEntry`): constructs the entry,
splits code - 0xac00 into lead (/ 588), vowel (% 588 / 28) and trail (% 28); lead ->
`m_lead_layout_usage` -> a LeadRangeLayouts row, by vowel -> a VowelRangeLayouts row, by trail
(column 0 without one) -> a CharLayouts element; any index below 0 returns 0. Then one element
per part by 0x359040 (jamo index from the tables 0x526d50, 0x526d70, 0x526d90), the trail only
when there is one, and the entry's baseline, lKerning and rKerning from the block's +0x6b0,
+0x6b4, +0x6b8; the texture for the height is the font's `m_textures[block +0x6ac]`. So the four
ints are texture index, baseline, lKerning, rKerning, in the tags' order.
0x359040 (block, entry, part 0-2, jamo index, layout, texture height): appends an element; the
jamo's box is the one of the first of the part's styles found in the jamo's style map, else the
jamo's own; the element's `m_disp` is the part's.
So `C2DFontJamo` is a box of four ints (UL.x, UL.y, LR.x, LR.y) +0x00 and a map from style index
to such a box +0x10; `C2DFontCharPart` is a `C2DFontDisp` +0x00 and a vector of style indexes
+0x0c.

### Row 12: the remaining names (proposed by the coordinator, accepted by the user 2026-12-18)

All invented but the three spellings taken from the entry (`m_baseline`, `m_lKerning`,
`m_rKerning`).
`C2DFontKorean::Compose(C2DFontEntry*, u16 code, C2DFont*)` 0x3591f0;
`C2DFontKorean::AddPart(C2DFontEntry*, int part, u8 jamo, C2DFontCharLayout*, s16 texheight)`
0x359040; `LoadChar` 0x35b770 returns an int (the display width).
`C2DFont`: `m_dropshadow` +0x3c (bool), `m_dropshadow_offset` +0x40 (two ints),
`m_dropshadow_color` +0x48 (three floats), `m_dropshadow_opacity` +0x54, `m_name` +0x58.
`C2DFontKorean`: `m_texture` +0x6ac, `m_baseline` +0x6b0, `m_lKerning` +0x6b4, `m_rKerning` +0x6b8.
`C2DFontJamo`: `m_box` +0x00 (four ints), `m_styles` +0x10 (map from style index to a box).
`C2DFontCharPart`: `m_disp` +0x00, `m_styles` +0x0c (vector of style indexes).
With `m_displaywidth` (entry +0x10) every member the row's functions touch is named. Not read:
0x362630 and `C2DString::UpdatePos` 0x362c90, the other two users of `GetEntry`.

## Row 13: 0x361e10-0x362ab0, between ztwod_poly.cpp and c2dstring.cpp (read 2026-12-18; nothing decided)

9 new functions, 3580 bytes, ending directly before `C2DString::SetFont` 0x362c40. All read;
callers and data users from a scan of the ELF.

**The text table, five functions.** The object 0x5c7840 (a localization table; its methods
0x36a380 "by message id" and 0x36a340 "localized form or (UNLOCALIZED)" are in the run after
util_memcard.cpp) and the counter gp-0x6088. Outside these five, the table is addressed only by
0x363310, 0x363580 and 0x364070 and the counter is read only by 0x363310, 0x363580, 0x363ac0 and
0x363b70: all inside c2dstring.cpp's range.
- 0x361e10: counter + 1. Only caller 0x36b110 (the language change).
- 0x361e20 (id): 0x36a380(table, id, 0). Callers 0x3f1b90, 0x3f3150.
- 0x361e40 (text): 0x36a340(table, text, 0). 30 calls from 13 functions (dialogs, HUD, lobby).
- 0x361e60 (text): 0x36a380 first; a result above 0 goes through 0x36a340, otherwise the
  argument comes back. 5 callers.
- 0x361ec0: returns the table's address. 13 callers (0x36b110, UI and HUD code).

**The glyph walk, three functions; only caller `C2DString::MakePacket` 0x3636d0** (0x362630 also
from the other two). A 40-byte record: the string +0x00; x +0x04; y +0x08; the text position
+0x0c; a `C2DFontEntryPtr` +0x10; the element index +0x18; the element +0x1c; a shadow-pass byte
+0x20; the colour to fill (four ints) +0x24.
- 0x362ab0 (record, string, colour): constructor. Start position from the string's +0x7c/+0x8c
  and +0x80/+0x90, text from +0x1c plus +0x6c; with the string's byte +0x69 (centred) or +0x6a
  (right-aligned) `UpdatePos` and x less half or all of the length +0x3c; then 0x362630; the
  string's colour (+0x48 to +0x54) unless the shadow pass is on.
- 0x362630: moves to the next character that has elements. A newline resets x and adds the line
  height (the string's virtual +0x88, vptr at +0x0c) to y, skipping one
  following space. Otherwise decodes UTF-8 (0x3676a0), `GetEntry`, and at an entry with elements
  takes element 0; when the font has `m_dropshadow` and the entry no colour of its own, turns
  the shadow pass on and sets the colour to `m_dropshadow_color` with alpha the smaller of the
  string's and `m_dropshadow_opacity` * 128.
- 0x362870: one step. Shadow pass on: off, the string's colour (the same element is drawn
  again). Else the next element of the entry, with the shadow as above. Past the last element:
  x plus the character's width (0x363d20), the next character, 0x362630.

**The sprite writer, 0x361ed0 (writer, walk record); only caller `MakePacket`.** Writer: the
texture relocation manager +0x00; the string +0x04; z +0x08; a byte +0x0c (sets bit 0x40 of
0x5589f0 in the GIF tag); the colour +0x10; packet start +0x14; GIF tag place +0x18; limit +0x1c;
cursor +0x20; vertex count +0x24; current texture index +0x28. When the entry's `m_texture`
differs from the current one it closes the packet (DMA and GIF tags, the manager's virtual
+0x18), selects `m_textures[m_texture]` (virtual +0x10) and opens a packet (0x350570). Then one
sprite: the entry's `m_color` when `m_has_color`, else the writer's; two corners from the
element's `m_offset`, `m_width`, `m_top`, `m_bottom` and `m_disp`, the entry's `m_baseline`, the
font's `m_scale_factor` and the string's scales (+0x40, +0x78); the shadow pass adds
`m_dropshadow_offset`. A full packet is closed the same way.

For the placement: the four glyph functions serve `MakePacket` alone and end where `SetFont`
begins; the five text functions and their data are used by C2DString code and wrap the
localization object for everyone else.

### Row 13: the initialiser check on the text table 0x5c7840 (2026-12-18, asked by the user)

Every reference to 0x5c7830-0x5c7870 in the image's code was listed. The table is built by the
static initialiser 0x54e830: it zeroes 16 bytes at 0x5c7840, calls 0x1bb760(table, 12) (the
`__vector_pod<unsigned>` reserve) and registers the destructor 0x3642c0.

**Two pairs of the record were one initialiser off** (corrected in `settled-pairs.tsv`, checker
`coordinator`). The record held 0x54e830 as `__sinit_ztex_manager.cpp` and 0x3642c0 as
`~CTexManager`. SOCOM 1's `__sinit_ztex_manager.cpp` 0x4857b0 copies four `CTexture` statics into
`m_texmanager`, sets `TexBufParams` to 0.2, 0.6, 0.4, 0.8, calls reserve(0x80) and registers
`~CTexManager`. In this build that is the initialiser before, 0x54e7f0, with the constructor out
of line: 0x356040 has the four statics, the same four floats and reserve(0x80), on the object
0x5c7710, and the destructor registered is 0x357530. So: 0x54e7f0 = `__sinit_ztex_manager.cpp`,
0x357530 = `~CTexManager`, 0x5c7710 = `m_texmanager`, 0x356040 the `CTexManager` constructor
(new as a function); 0x54e830 and 0x3642c0 are new and belong to the text table.

**What it says for the row.** The destructor 0x3642c0 lies after `C2DString::C2DString`
0x363f70, 0x364070 and the four `CTextureRelocMgr` stubs (0x364280-0x3642b0), which follow the
C2DString code in SOCOM 1 as well, and before `C2DBitmap`'s code. The initialiser's slot is
between ztex_manager's and the next new one (0x54e890, whose destructor 0x366110 is after
util_output.cpp's code): the slots follow the code order. Both agree with the table being a
static object of the unit that holds the C2DString code, the unit row 13 proposes for the five
text functions. 0x3642c0 and 0x54e830 have no owner until the row is decided.

### Row 13: decided, c2dstring.cpp begins at 0x361e10 (the user's decision 2026-12-18)

Owner of the nine functions, the initialiser 0x54e830 and the destructor 0x3642c0:
`src/gamez/zTwoD/c2dstring.cpp` (the coordinator's proposal, accepted after the initialiser
check). The initialiser is `__sinit_c2dstring.cpp` by SOCOM 1's scheme.

```tsv
0x361e10-0x362ab0	-	the user's decision 2026-12-18: the five text-table functions and the glyph walk and sprite writer of C2DString::MakePacket open c2dstring.cpp, which continues with SetFont 0x362c40; the unit's static table 0x5c7840 has the initialiser 0x54e830 and the destructor 0x3642c0	coordinator	2026-12-18	src/gamez/zTwoD/c2dstring.cpp	
```

Names (proposed by the coordinator, accepted by the user 2026-12-18; all invented;
`C2DStringView` is the user's name, the proposal was `C2DStringWalk`; `C2DString` as the class of
the five text functions is a guess, they could be free functions):
`C2DString` statics: `LocalizeID(int id)` 0x361e20, `Localize(const char*)` 0x361e40,
`LocalizeAny(const char*)` 0x361e60, `GetLocTable()` 0x361ec0, `LocaleChanged()` 0x361e10;
`m_loc_table` 0x5c7840 (16 bytes; its class is the localization code's, not named),
`m_locale_serial` gp-0x6088.
`C2DStringView` (40 bytes, declared in c2dstring.cpp: the coordinator's choice): `m_string` +0x00,
`m_x` +0x04, `m_y` +0x08, `m_text` +0x0c, `m_entry` +0x10 (`C2DFontEntryPtr`), `m_element_idx`
+0x18, `m_element` +0x1c, `m_shadow_pass` +0x20, `m_color` +0x24.
`C2DStringView(C2DString*, int* color)` 0x362ab0, `Seek()` 0x362630, `Next()` 0x362870.
`C2DStringPacket` (the writer; members not named): `AddSprite(C2DStringView&)` 0x361ed0.
Not named: the writer's members, 0x363d20 (a character's scaled width), 0x363580 and 0x364070
(text-table users inside the unit), the table's class and its destructor.

## Row 14: 0x368ca0-0x36a830, between util_memcard.cpp and util_localization.cpp (read 2026-12-18; nothing decided)

28 new functions, 6892 bytes, in three groups. Read by the coordinator: 0x368ca0, 0x368d40,
0x368e40, 0x3691f0, 0x369430, 0x369510, 0x369540, 0x369630, 0x369d80, 0x369f70, 0x36a110,
0x36a340, 0x36a380, 0x36a3c0, 0x36a500, 0x36a570; the map and tree code (0x3694b0, 0x369650 to
0x369be0) and 0x36a830 stand on the checker's rows.

**CRC-32, 0x368ca0 and 0x368d40.** 0x368ca0 (string): 0 for null; else strlen, the table built
once by 0x368d40 (0x5c7990, polynomial 0x04c11db7 reflected, flag gp-0x6040), the usual update,
complement. Its only user is the jump 0x36c600, called by `CSnd::LoadCSnd`,
`CSnd::GetSoundByName`, `CSndGroup::LoadCSndGroup`, zNetDme 0x391eb0, `CZNetwork::zNetConnect`.

**Command-line options, 0x368e40-0x369be0 (17).** A map from option name to a handler and
flags (node: name +0x0c, handler +0x18, flags +0x1c; the low byte is the value type: 0 none,
1 int, 2 float, 3 string, 4 reader node).
- 0x369430 (map, name, handler, flags): registers; flag 0x200 is added unless 0x100 is given.
  0x369510 constructs the map. Both called by `process_arguments` 0x4b0dc0 (options.cpp).
- 0x368e40 (map, argc, argv, mask): per argument, leading '-' skipped. A registered option whose
  flags meet the mask: the handler with no value, or with the next argument as int (0x420f90),
  float (0x420f50), or string. An unknown argument equal to the string 0x527618 walks the map;
  any other is read as a reader file (0x2744a0) and applied by 0x3691f0, its first value and
  its "RELEASE" tag. Returns the number applied.
- 0x3691f0 (map, list): for each string of the list that names an option, the handler with the
  following list item as the value (none for type 0).
- 0x369630 stores (map, argc, argv, file) in gp statics; 0x369540 (flags; caller
  `CIOPManager::RebootIOP`) runs 0x368e40 on them, and without flag 0x100 falls back to the
  stored file and then clears the statics.
- 0x3698b0 destroys the map (caller 0x4b0e60, options.cpp).

**Localization, 0x369d80-0x36a830 (9), ending where 0x36a850 begins, which cites
"util_localization.cpp".** The object (the 16-byte table 0x5c7840 of c2dstring.cpp): a vector
of table sets (count +0x04, data +0x08) and the entry found last +0x0c. A table set (0x140
bytes): +0x00 -1, a `CSTable` +0x04, a vector +0x24, its name +0x30, a word +0x70, 17 vectors
of 12 bytes +0x74. An entry: a 16-bit id +0x00, the MSG_ID string +0x04, the text +0x08.
- 0x369d80 (object, msg id string, set name): null unless the string starts with '_'; the last
  entry when its MSG_ID is the same string; else the binary search 0x36ae60 in the named set or
  in every set. 0x36a380 returns the found entry's 16-bit id, or 0.
- 0x369f70 (object, 16-bit id, set name): the same by number (0x36b010). 0x36a340 returns the
  found entry's text, or "(UNLOCALIZED)".
- 0x36a570 (object, set name, language): loads a set unless one of that name is loaded:
  "DATA\COMMON\ZRDR\LOCRDR\<language>\<name>LOC.rdr", or from the archive "<name>LOC.zar" under
  "RUN\LOCALE\<language>" when the byte gp-0x6ff8 is set; a new set, parsed by 0x36a850.
  0x36a3c0 unloads the sets of a name. 0x36a110 (object, language) empties and reloads every
  set. 0x36a500 and 0x36a830 destroy and construct one of the 17 vectors.

**Row 13's three lookup names rest on a wrong reading** (the checker's rows had the two methods
the other way round, and the coordinator did not read them then): 0x361e20 (`LocalizeID(int)`)
takes a MSG_ID string and returns its number; 0x361e40 (`Localize(const char*)`) takes the
number and returns the text; 0x361e60 (`LocalizeAny`) takes a string and returns its text when
it is a known MSG_ID, else the string itself. To be put to the user.

### Rows 13 and 14: four decisions of the user (2026-12-18)

1. Row 13's three lookup names are corrected (the coordinator's proposals): 0x361e20
   `C2DString::GetMsgID(const char*)` (was `LocalizeID(int)`), 0x361e40
   `C2DString::GetText(u16 id)` (was `Localize(const char*)`), 0x361e60
   `C2DString::Localize(const char*)` (was `LocalizeAny`). The rows are changed.
2. The option class of row 14 is `COptions` (the user's name; the coordinator's placeholder was
   `Options`).
3. The pointer to the option map that `process_arguments` 0x4b0dc0 makes and 0x4b0e60 deletes
   (gp-0x5c48) is `theOptions` (the user's name).
4. The localization class of row 14 is `CLocale` (the user's name; the placeholder was `Loc`);
   `C2DString::m_loc_table` 0x5c7840 is a `CLocale`.

`process_arguments` read on the user's question: it no longer parses. It sets three defaults,
makes `theOptions` (16 bytes, 0x369510), registers the one option "menu_state" (handler
0x4b0ec0, type 3 = string; the successor of SOCOM 1's `-m`) and stores (theOptions, argc, argv,
"ftsxp.rdr") by 0x369630. The parse 0x368e40 runs later from 0x369540, called by
`CIOPManager::RebootIOP`; the unknown-argument word that walks the map is "help".

Open: the owners of row 14's three groups and the method names of `COptions` and `CLocale`.

5. (the same day) 0x361ec0 is `C2DString::GetLocale()` (was `GetLocTable()`; the coordinator's
   suggestion once the class was `CLocale`, accepted by the user). `m_loc_table` keeps its name.

### Rows 14 and 15: util_localization.cpp is 0x369d80-0x36c420 (the user's decision 2026-12-18)

22 functions: row 14's nine `CLocale` functions, 0x36a850 (which cites the file) and the first
twelve of row 15. Before recording, the coordinator read 0x36ad50, 0x36ae60, 0x36b010, 0x36b0d0,
0x36b110, 0x36c040 and 0x36c090 and scanned the callers of all twelve; the five large templates
(0x36b1b0, 0x36b950, 0x36be60, 0x36c140, 0x36c420) were checked by callers only: each is called
from this stretch alone (0x36a850, 0x36a570, each other).

```tsv
0x369d80-0x36c420	-	the user's decision 2026-12-18: the CLocale code is util_localization.cpp, the file 0x36a850 cites: the lookups, Load, Unload and Reload before it, and after it the language detection, the two set searches, the start-up and language change and the sort and vector templates made for it; it ends before the CRC-32 jump 0x36c600	coordinator	2026-12-18	src/gamez/zUtil/util_localization.cpp	
```

- 0x36ad50 (name): the language number. Without a name or for "SYSTEM" (0x527788) by
  `sceScfGetLanguage` (0x41d338): 2 -> 2, 3 -> 4, 4 -> 3, 5 -> 5, everything else 1; otherwise the
  index of the name in the nine-name table 0x50b690 ("STATES" first), 1 when unknown.
- 0x36b0d0: when the current language byte (gp-0x602c) is still 'c', sets it from "SYSTEM";
  returns it. 0x36b110 (language): on a change stores it, `CLocale` reload on
  `C2DString::GetLocale()`, `C2DString::LocaleChanged()`, the sound side 0x343ba0; then sets the
  valve "LanguageChoice" (0x5277b0) to it and runs its callbacks when the value changed.
- 0x36ae60 and 0x36b010, a table set's two searches, are not binary searches (the checker's
  rows): the first walks one of 17 buckets chosen by (first character + middle character) % 17,
  the second walks the entries by number. Both keep the last hit at set +0x70. So the set's 17
  vectors are hash buckets of entries by MSG_ID, the vector at +0x24 the entries, +0x00 the
  count of numbers.
- 0x36c040 empties and 0x36c090 destroys the entry vector.

**The CRC-32 (the user's question).** `COptions` does not use it. Every use goes through the
one-instruction jump 0x36c600: `CSnd::LoadCSnd` 0x344fd0, `CSnd::GetSoundByName` 0x346570,
`CSndGroup::LoadCSndGroup` 0x348e40, zNetDme 0x391eb0, `CZNetwork::zNetConnect` 0x392070. No
other call, jump or stored pointer reaches 0x368ca0 or 0x368d40. SOCOM 1's `GetSoundByName`
looked the name up in a map of strings; no CRC there.

### Row 14: two new files and the names (the user's decisions 2026-12-18)

```tsv
0x368ca0-0x368d40	-	the user's decision 2026-12-18: the CRC-32 pair is a file of its own, util_crc.cpp (the name invented by the coordinator); COptions does not use it, its users are zSound and zNetwork through the jump 0x36c600, which stays unplaced	coordinator	2026-12-18	src/gamez/zUtil/util_crc.cpp	
0x368e40-0x369be0	-	the user's decision 2026-12-18: the option map code (class COptions, the user's name) is a new file util_options.cpp (the name invented by the coordinator); users process_arguments and 0x4b0e60 (options.cpp) and CIOPManager::RebootIOP	coordinator	2026-12-18	src/gamez/zUtil/util_options.cpp	
```

Names (proposed by the coordinator, accepted by the user; all invented):
util_crc.cpp: `crc32(const char*)` 0x368ca0, `crc32_init()` 0x368d40.
`CLocale` (util_localization.cpp): `FindByMsgId(const char* msgid, const char* set)` 0x369d80,
`GetId(const char* msgid, const char* set)` 0x36a380, `FindById(u16 id, const char* set)`
0x369f70, `GetText(u16 id, const char* set)` 0x36a340, `Load(const char* set, u8 language)`
0x36a570, `Unload(const char* set)` 0x36a3c0, `Reload(u8 language)` 0x36a110.
Open: the `COptions` method names (the user asked what the two "deferred" names mean).

`CIOPManager::RebootIOP` calls 0x369540 twice: with 0x100 near its start and with 0x200 at its
end. With `COptions::Register` giving every option the flag 0x200 unless 0x100 is asked for, an
option is applied either before the IOP reboot (0x100) or after it (0x200, the default); the
second call also falls back to the stored file ("ftsxp.rdr") and forgets the stored arguments.

### Row 14: `COptions` names (proposed by the coordinator, accepted by the user 2026-12-18; all invented)

`Register(const char* name, Handler, u32 flags)` 0x369430, `Parse(int argc, char** argv, u32
phase)` 0x368e40, `ApplyList(_zrdr* list)` 0x3691f0, statics `SetArgs(COptions*, int argc, char**
argv, const char* file)` 0x369630 and `ProcessArgs(u32 phase)` 0x369540 (the first proposals
`SetDeferred` and `RunDeferred` were replaced after the user asked what they meant). The other
twelve functions of util_options.cpp are the map's own code and have no invented names. Row 14
is closed. Not named: the option record's members, the four gp statics, the handler 0x4b0ec0.

### The user's name lists and the `CSM` prefix (2026-12-18)

The user pointed to `build/apache-proto/placements/` (`classes.txt`, `functions.txt`,
`source_files.txt`, `header_files.txt`; their own lists of SOCOM 2 names, most of them strings of
the image, a few from elsewhere). Checked against rows 12 to 14: `c2dstring.cpp`,
`util_localization.cpp`, `util_statemachine.cpp` and `ztex_manager.cpp` are listed;
`util_crc.cpp`, `util_options.cpp`, `CLocale`, `COptions` and the `C2DFont` and `C2DString`
helper types are not, and no listed name fits them; the image has no "crc" or "hash" string.

The user's reading: the listed classes `CSMDNASAuthenticate`, `CSMDownloadPatch` and
`CSMDownloadPatchUsingHTTP` (not strings of the image) carry the prefix `CSM` of the state
machine of util_statemachine.cpp. What the image has: the class of that file is
`CSimpleStateMachine` by RTTI (vtable 0x555528: destructor 0x36c920, event queueing 0x36c730;
constructor 0x36ca30; thread start 0x36c610; its only user so far zNetMedius 0x449680, which
fits DNAS authentication and patch download). 0x50b6c0 and 0x50d560 are not vtables (the
checker's row): they are tables of 16-byte records holding the two handlers 0x36c8d0 and
0x36c910 of this file, state tables as far as read; no RTTI name.

### 0x36c600 is `CSMHash::CRC32`, util_statemachine.cpp (the user's decision 2026-12-18)

The one-jump wrapper of `crc32`. Name and file are the user's. The class `CSMHash` has no
evidence in the image (the prefix follows the user's reading of `CSM` as the state machine's);
the file is a placement by position and not confirmed: the wrapper has no string, no static
object, no data and no caller in either neighbour, so nothing separates "first function of
util_statemachine.cpp" from "a small file of its own". Flags `guess,owner-guess`. To look at
again in a build with symbols or a file string for this place.

```tsv
0x36c600	new	CSMHash::CRC32(const char*): the user's name and placement 2026-12-18	coordinator	2026-12-18	src/gamez/zUtil/util_statemachine.cpp	guess,owner-guess
```

## Row 16: 0x36ca30-0x36dc90, between util_statemachine.cpp and zvid_video.cpp (read 2026-12-18; nothing decided)

32 new functions, 4868 bytes. Read: 0x36ca30, 0x36cab0, 0x36cca0, 0x36cd80, 0x36d8a0, 0x36dac0
and, before the run, 0x36c610 to 0x36c920; the callers and stored pointers of every function
from 0x36c600 to 0x36dc90 were scanned.

- 0x36ca30 is the `CSimpleStateMachine` constructor (vtable 0x555528; caller zNetMedius
  0x449680): an empty queue at +0x14 copied from a temporary, the current state +0x08 set from
  the 12-byte record 0x50b6d8 (the empty handler 0x36c910), thread +0x04 and stack +0x30 null.
- The other 31 are the queue's code (a deque of 12-byte member-function pointers, 42 to a
  block, over a `cdeque` of block pointers) and its helpers. Each is called only from inside
  0x36c780-0x36dc90; none has a stored pointer or an outside caller.
- The string "zvid_capture.cpp" (on the user's list) is loaded by `CVideo::RestoreImage`
  0x36fb40 only, beyond this run; "util_statemachine.cpp" by 0x36c610 and 0x36c920.

The class as read (0x38 bytes): vptr +0x00; thread id +0x04; the current state +0x08 (a
member-function pointer, 12 bytes); the queue of next states +0x14 (0x18 bytes); a done byte
+0x2c; the thread's stack +0x30; a priority +0x34.
- 0x36c610 (stack size, priority): allocates the stack once (`_memalign(16, size)`, line 0x97),
  `CreateThread` with the entry 0x36c6c0, `StartThread` with this.
- 0x36c6c0, the thread: the virtual +0x08, then until the done byte is set 0x36c780 and
  `RotateThreadReadyQueue(priority)`; clears the thread id, `ExitDeleteThread`.
- 0x36c730 (virtual +0x08): pushes a state on the queue (0x240860), clears the done byte.
- 0x36c780: with an empty queue calls the current state with 1; otherwise calls it with 2,
  takes the front of the queue as the current state, pops it (0x36d8a0) and calls it with 0. So
  a state function gets 0 on entry, 1 each step, 2 on exit.
- 0x36c870: the done byte when no thread runs, else 0. 0x36c890: without a thread 0x36c780,
  with one `RotateThreadReadyQueue`.
- 0x36c8d0 and 0x36c910 are two state functions, held in the tables 0x50b6c0 and 0x50d560
  (0x36c8d0 sets the done byte in a three-way switch, 0x36c910 is empty); no function in Ghidra.
- 0x36c920: the destructor: with a live thread pushes a state (unless done) and yields until the
  thread has gone; frees the stack (line 0x25) and the queue.

Aside for a later row (the user's remark 2026-12-18: zvid_capture.cpp may be for capturing the
frame buffer's contents and changing them, not screenshots or recordings): the one function
that cites "zvid_capture.cpp" is `CVideo::RestoreImage` 0x36fb40, which SOCOM 1 has in
zvid_draw.cpp, directly after `CVideo::WriteGsMemory` 0x36f9b0 and `ReadGsMemory` 0x36fa70 and
before the two unowned new functions 0x36fcd0 and 0x36feb0. Reading and writing GS memory
agrees with the user's remark; where zvid_draw.cpp ends and zvid_capture.cpp begins is not
looked at yet.

### Row 16: decided, util_statemachine.cpp runs to 0x36dc90 (the user's decisions 2026-12-18)

```tsv
0x36ca30-0x36dc90	-	the user's decision 2026-12-18: the CSimpleStateMachine constructor and the code of its state queue continue util_statemachine.cpp up to zvid_video.cpp	coordinator	2026-12-18	src/gamez/zUtil/util_statemachine.cpp	
```

`CSimpleStateMachine` (0x38 bytes, vtable 0x555528; the class name is the RTTI string, every
other name invented, proposed by the coordinator and accepted by the user): `m_thread` +0x04,
`m_state` +0x08 (a member-function pointer), `m_queue` +0x14 (`std::deque` of states), `m_done`
+0x2c, `m_stack` +0x30, `m_priority` +0x34. Constructor 0x36ca30, destructor 0x36c920, virtual
`Init()` +0x08 0x36c730, `Start(int stackSize, int priority)` 0x36c610, static
`ThreadProc(void* self)` 0x36c6c0, `Step()` 0x36c780, `IsDone()` 0x36c870, `Tick()` 0x36c890,
the state functions `StateDone(int msg)` 0x36c8d0 and `StateIdle(int msg)` 0x36c910.

The user accepted "no invented names" for the 31 queue functions on the condition that they
are sensibly the C++ library's `std::deque`. Checked: the queue code calls
`Metrowerks::cdeque<const void*>::pop_front` (0x242730, paired with SOCOM 1's symbol) and the
shared deque helpers 0x240860, 0x2411e0, 0x242470 and 0x278e30; SOCOM 1's symbols have the same
library pair, `std::deque<T>` over `Metrowerks::cdeque<T*>`, with `make_iterator`, `tear_down`,
`push_back`, `pop_front` and `grow_buf_back`, the roles found here (0x36d950 and 0x36dc90
iterator arithmetic, 0x36dac0 teardown, 0x36d8a0 and 0x36dc00 pop_front); and the strings
"deque::construction length error" and "cdeque::construction length error" are the library's.
The element is 12 bytes, 42 to a 504-byte block. The condition holds; the individual template
names are not worked out.

Not pinned down: which state `Init` and the destructor push, and the record layout of the state
tables 0x50b6c0 and 0x50d560.

## Row 17: 0x3932f0-0x395670, between zNetDme.cpp and zmpeg.cpp (first reading 2026-12-18; nothing decided)

40 new functions, 8876 bytes: the voice code. Read by the coordinator: 0x3932f0 to 0x3935a0
(nine), 0x394460, 0x394990 to 0x394b60, 0x394c10, 0x394d90, 0x394f20, 0x394ff0 and, before the
run, 0x393170. On the checker's rows only: the radio handlers 0x393690 and 0x393900 (no function
in Ghidra for the second), the tick 0x393990 (2520 bytes), 0x394370, the two loops 0x394560 and
0x3946f0, and the sixteen codec wrappers 0x3950e0 to 0x395670.

**The place is SOCOM 1's zNetVoice.cpp.** SOCOM 1 has `CZNetVoice` there, between
`CZNetwork::~CZNetwork` (zNetDme.cpp's last, 0x393270 here) and `CMPEG` (zmpeg.cpp, 0x395680
here); all sixteen SOCOM 1 functions of that file are `removed` rows of the map, and the run
stands in their place. No file string names it and "zNetVoice.cpp" is not on the user's lists
(their "headset.cpp" is cited by 0x34c880 and 0x34c890 in the sound code, not here).

**The object** (0x10dc bytes, made and deleted by 0x393170 in zNetDme.cpp's range, pointer
gp-0x5eec; SOCOM 1's `theVoice` was a static object of 0x3c bytes): a state byte +0x00; the
channel +0x24, +0x28 and the channel asked for +0x2c; times +0x30 and +0x34; the headset handle
+0x38 (-1 none); playback volume +0x3c (50) and recording volume +0x40 (60, or the UI variable
"headset_controller" times 100); bytes recording +0x48, playing +0x49, a talk byte +0x4a, +0x4b,
started +0x4c, +0x4e, +0x4f, +0x50; the two message ids +0x60 ("Radio") and +0x64 ("Channel
Status"); twelve 8-byte channel slots +0x70 (first word 0x100 = nobody); the valve "can_talk"
+0x1074; codec kind +0x1078 (1), codec +0x107c, six words of codec settings +0x1084; a byte per
client +0x10a4 (24); the audio formats +0x10bc (1 and 2 channels, 16 bits, 8000 Hz, 2000).
- 0x394ff0 constructor. 0x394d90 (time; caller `DMEJoinGameServer`): the start: slots, volumes,
  the valve, the codec (0x395530 and its set-up wrappers), the headset 0x394c10. 0x394b60 (caller
  `DMEDisconnectFromGameServer`): stops recording and playback, closes the headset, releases the
  codec.
- 0x3949f0 (channel, flags; caller `CZPersonaState::SetRadioChannel`): stores the channel asked
  for, joins channel | flags (0x467060) unless already there, returns it: the role and the
  arguments of SOCOM 1's `CZNetVoice::Channel(int, unsigned int)`. 0x394ab0 (channel; caller
  `DMEJoinGameServer`) the same without the stored value and the flags.
- 0x394990 (a connection record; callers `zNetConnect`, 0x391eb0): puts the two loops 0x3946f0
  and 0x394560 and the audio formats into it. 0x394f20 (caller `DMERegister`): registers the
  two application messages with their handlers.
- 0x3935a0: empties the twelve slots and sends them as the "Channel Status" message.
- 0x394c10 opens the headset (lgAudEnumerate, lgAudOpen) and sets both volumes; 0x394460 writes
  playback data in pieces of 0x400.
- Small ones: 0x3932f0 channel != 11; 0x393490 sets the talk byte, 0 on channel 11; 0x393300 and
  0x393330 read and write a client's byte (1 for a client outside 0..23); 0x393350 (flag)
  switches the codec's three parts off or back on by the bytes +0x4f and +0x50; 0x393450 copies
  six words of codec settings and applies them (caller `UIChangeCharacterType`); 0x3934c0 sets
  the valve to "state byte is 3"; 0x393540: the current channel's slot holds a client other
  than this one.

### Row 17: decided, zNetVoice.cpp; second reading (2026-12-18)

The user's decisions: all 40 are `src/gamez/zNetwork/zNetVoice.cpp`; the class is `CZNetVoice`;
the pointer gp-0x5eec is `theVoice` (SOCOM 1's names, proposed by the coordinator). The user
asked where the codec functions sit in the file, and for the other 19 bodies to be read before
names; all 40 are read now (0x393900, 0x395660 and 0x395670 from listings: no function in Ghidra).

```tsv
0x3932f0-0x395670	-	the user's decision 2026-12-18: the voice code is zNetVoice.cpp, SOCOM 1's file at the same place; class CZNetVoice, pointer theVoice	coordinator	2026-12-18	src/gamez/zNetwork/zNetVoice.cpp	
```

**Where the sixteen codec functions sit.** They are the file's last functions, after the
constructor 0x394ff0, in address order: 0x3950e0, the two set-ups 0x395120 and 0x395190, six
switches 0x395200 to 0x395300, the settings 0x395330, decode 0x3953a0, encode 0x395450, destroy
0x3954d0, create 0x395530, and the two callbacks 0x395660 (j free) and 0x395670 (j calloc) that
create hands to the library. They are written like C: a 0x38-byte record from `malloc`, null
checks on the record and its handle, `memcpy`, `free`; none takes the voice object. Earlier
functions of the file call them, so they are declared before use and defined at the end. The
constructor is called from zNetDme.cpp (0x393170), so it is this file's own function and not a
header copy: the file's order is methods, constructor, codec functions. Nothing shows a file
boundary before them; a C file of their own cannot be excluded by the image (no string).
The codec record: encoder +0x00, decoder +0x04, input samples +0x08 (count +0x0c), encoded
output +0x10 (size +0x14, used +0x1a, a carry byte +0x1c), decoded samples +0x20 (count +0x24),
decoder input +0x28 (size +0x2c).

**The radio protocol.** `m_state` (+0x00): 1 idle, 2 asking, 3 talking, 4 waiting after a
release. The "Radio" message is three bytes (client, channel, kind): 1 ask, 2 release, 3
granted, 4 cleared. A channel slot is the talking client (0x100 nobody) and an expiry time.
- 0x393690, the "Radio" handler: kind 1 on the session master with a free slot gives it to the
  sender (expiry now + +0x34) and sends the slots; kind 2 on the master frees the sender's slot
  and sends the slots; kind 3 stores talker and expiry; kind 4 frees the slot. Returns 3.
- 0x393900, the "Channel Status" handler: copies twelve 16-bit talkers into the slots, returns 24.
- 0x393990, the tick (from the record loop): nothing before the start byte +0x4c. Polls the
  headset (re-opens it on a change). With the talk byte +0x4a clear: releases a slot it holds
  (kind 2, to itself when master, else to the master); in state 3 stops recording and plays
  the end tone (the 2000-byte table 0x50c140 backwards), state 1. With it set: state 1 -> 2 and
  kind 1 sent, again every 1000 ms; state 2 with the slot granted: the tone forwards, recording
  started, state 3 with the limit now + +0x30; state 3 past the limit or without the slot: stop,
  tone, kind 2, state 4; state 4 past the time: state 1. Last, on the master, expired slots are
  freed and the slots sent.
- 0x3946f0, the record loop (given to the network layer by 0x394990): the tick; in state 3
  reads the headset (lgAudRead) into a 0x500-byte buffer, encodes four frames of 0x140 bytes
  (0x395450) and every fifth time moves the recording volume by 5 between 20 and 100 on the
  codec's hint (0x3950e0); without the codec passes the samples through.
- 0x394560, the receive loop: a packet of the current channel from a client whose byte +0x10a4
  is clear is decoded 8 bytes at a time (0x3953a0) and played (0x394370); sets the receiving
  byte +0x01 and the talker +0x08. So the per-client byte mutes that client.
- 0x394370: doubles each 16-bit sample (mono to both sides), 256 at a time, into 0x394460.

### Row 17: names (proposed by the coordinator, accepted by the user 2026-12-18)

SOCOM 1's names in the same role: `CZNetVoice()` 0x394ff0, `Init` 0x394d90, `UnInit` 0x394b60,
`Tick` 0x393990, `Channel(int, unsigned int)` 0x3949f0, and the members `m_isReceiving`,
`m_whosTalking`, `m_channel`, `m_isPushed`. Everything else is invented; the members follow the
class's SOCOM 1 scheme (camel case, `m_is...`).

`CZNetVoice`: `Init(int talkTime)`, `UnInit()`, `Tick()`, `Channel(int channel, unsigned int
flags)`, `JoinChannel(int channel)` 0x394ab0, `RegisterMessages()` 0x394f20, statics
`RadioHandler` 0x393690 and `ChannelStatusHandler` 0x393900, `ResetChannels()` 0x3935a0,
`SetupConnection(void* params)` 0x394990, statics `RecordCallback(void*)` 0x3946f0 and
`PlaybackCallback(void*)` 0x394560, `Play(const s16* samples, int size)` 0x394370,
`WritePlayback(void* data, int size)` 0x394460, `OpenHeadset()` 0x394c10, `SetPushed(bool)`
0x393490, `IsMuted(int client)` 0x393300, `SetMuted(int client, bool)` 0x393330, `Pause(bool)`
0x393350, `SetCodecSettings(const void*)` 0x393450, `UpdateTalkingValve()` 0x3934c0,
`IsChannelBusy()` 0x393540, `IsChannelOpen()` 0x3932f0 (`m_channel != 11`; channel 11 not known).
Members: `m_state` +0x00, `m_isReceiving` +0x01, `m_whosTalking` +0x08, `m_channel` +0x24,
`m_talkTime` +0x30, `m_slotTime` +0x34, `m_headset` +0x38, `m_playVolume` +0x3c, `m_recVolume`
+0x40, `m_isRecording` +0x48, `m_isPlaying` +0x49, `m_isPushed` +0x4a, `m_isInited` +0x4c,
`m_radioMsg` +0x60, `m_statusMsg` +0x64, `m_slots[12]` +0x70, `m_codec` +0x107c,
`m_codecSettings` +0x1084, `m_isMuted[24]` +0x10a4.
Codec functions: `VoiceCodecCreate` 0x395530, `VoiceCodecDestroy` 0x3954d0, `VoiceCodecEncode`
0x395450, `VoiceCodecDecode` 0x3953a0; the other twelve keep their descriptions.
Not named: the members +0x28, +0x2c, +0x44, +0x4b, +0x4e to +0x50, +0x54, +0x68, +0x6c, +0xd0,
+0x1074, +0x1078, +0x109c, +0x10a0, the audio formats +0x10bc, the codec record's members, the
statics 0x559b04 to 0x559b10 and gp-0x5edc. Row 17 is closed.

## Name review of the decided-but-unnamed items (2026-12-18)

The coordinator proposed names in four blocks; the user's answers:

**Block A, util_localization.cpp (accepted; A1, A2 and A4 are the user's names).**
`CLocale::GetLang(const char* name)` 0x36ad50 (static; the proposal was `LanguageFromName`),
`CLocale::Init()` 0x36b0d0 (static; was `InitLanguage`), `CLocale::SetLanguage(u8 language)`
0x36b110 (static), `CLocale::~CLocale()` 0x3642c0 (in c2dstring.cpp). The 0x140-byte table set
is `CLocaleList` (was `CLocaleSet`): `Parse(const char* name, _zrdr* file)` 0x36a850,
`FindByMsgId(const char*)` 0x36ae60, `FindById(u16)` 0x36b010; members `m_count` +0x00,
`m_strings` +0x04 (`CSTable`), `m_entries` +0x24, `m_name` +0x30, `m_last` +0x70,
`m_buckets[17]` +0x74. `CLocaleEntry` (12 bytes): `m_id` +0x00, `m_msgid` +0x04, `m_text` +0x08.
`CLocale`: `m_sets` +0x00 (vector of `CLocaleList*`), `m_last` +0x0c, static `m_language`
(gp-0x602c). The seven sort and vector functions stay library code.

**Block B, c2dstring.cpp (all accepted).** `C2DString::GetCharWidth(u16 code)` 0x363d20,
`C2DString::SetStringID(int id)` 0x363580, static `C2DString::FormatText(char* out, int size,
u16 id, const char** args, int count)` 0x364070. `C2DStringPacket`: `m_reloc` +0x00, `m_string`
+0x04, `m_z` +0x08, `m_alpha_blend` +0x0c (sets bit 0x40, ABE, of the GS primitive word),
`m_color` +0x10, `m_packet` +0x14, `m_giftag` +0x18, `m_limit` +0x1c, `m_cursor` +0x20,
`m_vertex_count` +0x24, `m_texture` +0x28.

**Block C, options (C2 and C3 accepted; C1 open: the user asked whether 0x4b0ec0 is a helper).**
`COptions::Option`: `m_name`, `m_handler`, `m_flags`. Statics `COptions::m_options`, `m_argc`,
`m_argv`, `m_file` (gp-0x6030, -0x603c, -0x6038, -0x6034).

**Block D, zNetVoice.cpp (D1, D2 and D7 accepted).** `CZNetVoice`: `m_joinedChannel` +0x28,
`m_baseChannel` +0x2c, `m_headsetStatus` +0x44, `m_isCodecOn` +0x4e, `m_askTime` +0x68,
`m_stateTime` +0x6c, `m_tone` +0xd0, `m_toneBuf` +0xd4, `m_talkValve` +0x1074, `m_codecType`
+0x1078, `m_audioFormat[8]` +0x10bc; statics `m_frameCount` 0x559b08, `m_recordFill` 0x559b0c,
`m_playFill` 0x559b10, `m_noHeadsetTicks` gp-0x5edc. `VoiceCodec` (0x38 bytes): `m_encoder`
+0x00, `m_decoder` +0x04, `m_in` +0x08, `m_in_count` +0x0c, `m_out` +0x10, `m_out_size` +0x14,
`m_out_used` +0x1a, `m_dec_out` +0x20, `m_dec_count` +0x24, `m_dec_in` +0x28, `m_dec_in_size`
+0x2c.

### The voice font and the codec functions (found for the user's questions on D3 to D6)

The library is SaseEncVad (the record's rows): an encoder with a voice-activity detector. The six
words `SetCodecSettings` 0x393450 copies are row 8's `CVoiceFont` of the character type
(`UIChangeCharacterType` 0x1f4ae0 reads them with the six getters): pitch offset, spectral
factor, spectral ledge, robo offset, robo squash, whisper factor. The seven switches by the
encoder setters they call:
- the font as a whole: on 0x395300 (sets the encoder's enable word), off 0x3952d0 (clears it);
  0x395330 sets pitch offset, spectral factor and spectral ledge (three setters);
- whisper: 0x395230 sets the whisper factor (font +0x14), 0x395200 clears its flag;
- robo: 0x395290 sets robo offset and squash (font +0x0c, +0x10), 0x395260 clears its flag.
`Pause(bool)` 0x393350 therefore turns the voice font off (font, whisper, robo) or back on
(font on and set; whisper and robo set unless their off bytes are set).
0x395120 (codec, flag): flag 0 creates the detector and enables it, otherwise destroys and
disables it. 0x395190 (codec, value): four detector settings: 30, 150, 0 and the value.
0x3950e0: reads the detector's decision (unused) and returns its halfword +0x14, the hint the
record loop uses to move the recording volume. 0x395670 and 0x395660 are the allocation
callbacks (j calloc, j free). All sixteen are free functions on the codec record, not members;
0x4b0ec0 is the handler `process_arguments` registers for "menu_state", a function of
options.cpp used only through its address.

### The six members without a meaning (the user's request: every write and read)

Scanned: every load and store at these offsets in the voice file and in every function that
loads `theVoice`; the hits in other objects (CZSealBody +0x109c, the pause test's own +0x10a0,
CTeamMateNames +0x54) were checked by their base registers and are not the voice object.
- +0x4b: written 0 by the constructor and 1 by `Init`. Never read.
- +0x4f: 0 by the constructor, `Init` and `UISetMenuState`; 1 by `UIChangeCharacterType` when
  the character's whisper factor is negative (0.5 is used instead). Read by `Pause(false)`: set
  keeps whisper off.
- +0x50: 0 by the same three; 1 by `UIChangeCharacterType` when the robo offset or squash is
  negative (both become 0). Read by `Pause(false)`: set keeps robo off.
- +0x54 (12 bytes): `Tick` hands its address with `m_channel` to the network library's
  voice-channel call 0x4671b0 every tick. The game never reads it.
- +0x109c: -1 by the constructor and `Init`. Never read.
- +0x10a0: 180 by the constructor; `Init` reads it, writes it back and, it seems, passes it to
  0x395190 as the detector's fourth setting (the decompiler drops the argument; the load is
  directly before the call). Not written elsewhere.

**Proposed, not decided yet** (to be put to the user):
C1 `OnMenuStateOption(const char* name, _zrdr* value)` 0x4b0ec0; D3 `VoiceCodecGetGainHint`
0x3950e0; D4 `VoiceCodecSetVad(codec, bool off)` 0x395120 and `VoiceCodecConfigureVad(codec,
u16)` 0x395190; D5 `VoiceCodecAlloc` 0x395670, `VoiceCodecFree` 0x395660; D6 `VoiceCodecFontOn`
0x395300, `VoiceCodecFontOff` 0x3952d0, `VoiceCodecSetPitch` 0x395330, `VoiceCodecSetWhisper`
0x395230, `VoiceCodecWhisperOff` 0x395200, `VoiceCodecSetRobo` 0x395290, `VoiceCodecRoboOff`
0x395260; the members `m_isStarted` +0x4b, `m_isWhisperOff` +0x4f, `m_isRoboOff` +0x50,
`m_channelInfo` +0x54, `m_unused` +0x109c, `m_vadSetting` +0x10a0; and three renames of accepted
names that the voice font makes clearer: `Pause(bool)` -> `DisableVoiceFont(bool)`,
`SetCodecSettings` -> `SetVoiceFont(const CVoiceFont*)`, `m_codecSettings` -> `m_voiceFont`,
`m_isCodecOn` -> `m_isVoiceFontOn`.

### CZNetVoice: the last members and three renames (the user, 2026-12-18)

The user's names: `m_inited` +0x4b, `m_whisperOff` +0x4f, `m_roboOff` +0x50. Accepted as
proposed: `m_channelInfo` +0x54, `m_unused` +0x109c, `m_vadSetting` +0x10a0 (the last one's
meaning is inferred from a load before the call), and the renames `Pause(bool)` ->
`DisableVoiceFont(bool)` 0x393350, `SetCodecSettings` -> `SetVoiceFont(const CVoiceFont*)`
0x393450, `m_codecSettings` -> `m_voiceFont` +0x1084, `m_isCodecOn` -> `m_isVoiceFontOn` +0x4e.
Note: `m_inited` +0x4b (set by `Init`, never read) stands beside the earlier `m_isInited` +0x4c
(the byte `Tick` tests); the two names are close and one may want a change.
Still open: C1 `OnMenuStateOption` 0x4b0ec0 and the codec function names D3 to D6 above.

The user 2026-12-18: because `m_inited` would stand beside `m_isInited` +0x4c, the byte +0x4b is
`m_active` instead (the user's name; set by `Init`, never read). `m_isInited` +0x4c stays.

The user 2026-12-18 accepted the pending names: `OnMenuStateOption(const char* name, _zrdr*
value)` 0x4b0ec0 (options.cpp) and the codec functions `VoiceCodecGetGainHint` 0x3950e0,
`VoiceCodecSetVad` 0x395120, `VoiceCodecConfigureVad` 0x395190, `VoiceCodecAlloc` 0x395670,
`VoiceCodecFree` 0x395660, `VoiceCodecFontOn` 0x395300, `VoiceCodecFontOff` 0x3952d0,
`VoiceCodecSetPitch` 0x395330, `VoiceCodecSetWhisper` 0x395230, `VoiceCodecWhisperOff` 0x395200,
`VoiceCodecSetRobo` 0x395290, `VoiceCodecRoboOff` 0x395260. All invented. The name review is
closed; all sixteen codec functions of zNetVoice.cpp are named.

## Row 18: 0x3e66b0-0x3e8ed0, between veh_turret.cpp and zui.cpp (first reading 2026-12-18; nothing decided)

23 new functions, 10244 bytes: the `CVehicle` entity (vtable 0x555690, RTTI "CVehicle") and its
definitions, built as a twin of `CTurret`, `CTurretDef` and `CTurretDefVector`. Read by the
coordinator: 0x3e6710, 0x3e6c30, 0x3e6df0, 0x3e6f50, 0x3e6fc0, 0x3e7060, 0x3e7200, 0x3e7390 and
0x3e7c80. The other fourteen on the checker's rows only.

**A unit of its own (the checker's rows):** the def vector 0x5df990 has its destructor 0x3e8ed0
(the run's last function) registered by an initialiser 0x54f2d0 that is not
`__sinit_veh_turret.cpp` (0x54f170). No file string names the unit, the image has no vehicle file
name, and the user's lists have none. SOCOM 1's vehicle_main.cpp (`CVehicleRdr`) is at 0x1d0e70
and is not this code.

- **The definition** (0x68 bytes read; the copy 0x3e7f30 may show more): name +0x00 (32 chars);
  "ACTIVATE" node name +0x20 (32); "COLLISION_BBOX" node name +0x40 (32) and its "RECURSIVE" byte
  +0x60; "TEAM" +0x64 (through 0x1d1d60). Parser 0x3e7c80; the "VEHICLE" reader 0x3e79f0 (caller
  0x3e79d0, from `CMission::Init`); prefix match 0x3e7ba0; push 0x3e7e70, copy 0x3e7f30, insert
  0x3e85d0, vector destructor 0x3e8ed0.
- **The object** (0x240 bytes, `CEntity` base): the node +0x164 found by the ACTIVATE name
  (default "healthy"); nodes +0x168 and +0x16c; a matrix +0x170 (position +0x1a0, returned by the
  vtable slot 0x3e6f20); half the box diagonal +0x1f0 and its square +0x1f4; four corner points
  of the collision box +0x1f8 to +0x224; the dot product of the old and new matrix row +0x228;
  the movement of the last tick +0x22c; flags +0x238 (1 = the node +0x16c is active, 4 = has a
  collision box). Constructor 0x3e76d0, Init 0x3e7390, destructor 0x3e66b0.
- **The ticks.** PreTick slot 0x3e6fc0 sets the active flag and calls 0x3e6df0 (dt), which reads
  the node's matrix and sets the movement and the entity's velocity +0x38 (movement / dt). Tick
  slot 0x3e6f50 calls the slot +0x28 (empty 0x3e6f10) and, with a collision box, 0x3e6710.
- **0x3e6710, people in the way** (guess at the two effects): when the vehicle moves (speed above
  0.01) or turns, each character of the entity's neighbour list within the radius is tested
  against the box's four corners widened by 8 (12 for one character kind), by 0x3e6c30 (point
  inside a quad, with the nearest edge point). Inside the widened box the character is pushed
  away (0x2bbc30, then 0x2df8c0 with 2.5); inside the real box 0x2e60a0(1.0) and 0x2df9c0(3, 7)
  are called first, which look like the hit.
- **The creators.** 0x3e7060 (name, def, node, recursive): walks the node tree for a node of that
  name; 0x3e7200 (node, recursive): walks it for nodes whose name a def prefixes. Both make the
  0x240 object while the count gp-0x5e5c is below the limit gp-0x6f24. Loaders 0x3e77b0 (by name)
  and 0x3e7930 (by defs), both from `CMission::LoadVehicles`.

### Row 18: does it move? (2026-12-18, asked by the user)

The user: "vehicle" in Zipper's code is the player/NPC definition left from earlier titles
(`CVehicleRdr`, vehicle_main.cpp), so a moving `CVehicle` needs evidence. Read for it: the
constructor 0x3e76d0 and the callees' rows.

- The class has no code that moves it. The constructor stores the def +0x160, the world node it
  was made for +0x168 and that node's topmost ancestor below the world +0x16c. 0x3e6df0 calls
  `CNode::BuildMTW` on +0x168 each PreTick and takes the difference between the node's position
  and the entity's as the movement. It follows a node of the level; what moves that node is not
  in this unit and is not read.
- That it is meant to move: the movement and the turn (+0x228) are measured every tick, and
  0x3e6710 runs only when the speed is above 0.01 or the row changed.
- Correction of the first reading's guess: inside the real box the calls are 0x2e60a0 (integrates
  six floats of the body, with 1.0) and `CZSealBody::UpdateHealth(3, 7)`; inside the widened box
  the pending fling 0x2bbc30 (strength by the speed towards the character; not while
  `IsFalling` or `IsLandingFromFall`) and 0x2df8c0 (index 5, 2.5).
- The objects are nodes of the world and of the world's list +0x6ba4, found by name; team from
  the def (`SetTeamMask`, `JoinTeam(0x1a)`). Not a player or NPC record.

### Row 18: the tank of mission 71 (2026-12-18; the user's release archive, strings only)

The user: SOCOM 2 has a tank in one campaign mission and an enemy helicopter. In the release's
mission 71 archive (supplied by the user, not kept in the repository; only its strings were read,
the archive was not unpacked):

- The model `t72_tankyellow` has the children `healthy` (wheels, treads, `tank_hull`,
  `t72_turret`, `cannon`) and `destroyed` (`tank_dest_hull`, `parts`). "healthy" is the default
  node name of `CVehicle`'s Init 0x3e7390.
- The instance `tank1` is moved by animation: a script `tank1move` with `tank_move`,
  `tankmoving`, track and turret sounds and the path `data/m71/zanim/tank_path1.anm`. That is the
  mover the class itself does not have.
- The words `VEHICLE`, `COLLISION_BBOX`, `ACTIVATE` and `RECURSIVE` do not occur in the archive.
  Either the release reads the definitions from another file or the release changed the format;
  not known. `vehicles.rdr` is among the archive's file names.
- `vehicles.rdr` (asked by the user; read from the archive's string table of the reader files):
  it is the people. `player` SPECTER, `able2` JESTER, `bravo1` WARDOG, `bravo2` VANDAL, the
  soldiers (`NW_Soldier1` "APF Soldier" and so on), `CHA_worker`, the snipers, with `character`,
  `setup`, `team`, `ai_params`, `sensors`, `respawn`: `CVehicleRdr`'s file as in SOCOM 1. No tank
  entry.
- Where the `VEHICLE` defs come from (the coordinator's inference; the call's arguments are not
  read): 0x3e79d0 takes a file name and a path as `CTurret::Init(const char*, const char*)` does
  (SOCOM 1: "ai_turrets.rdr", "data/common"), and the image has one string `ai_vehicles.rdr`
  beside `ai_turrets.rdr`. A file of data/common would not be in a mission archive, which
  explains the missing words.

### Row 18: confirmed by ai_vehicles.rdr (2026-12-18; the user's data sets, strings only)

The user supplied the data of the prototype and of the release (not kept in the repository). The
common reader archive READERC.ZAR of both names `ai_vehicles.rdr` and holds, as strings in order:

- prototype: `VEHICLE`, `tank`, `COLLISION_BBOX`, `t72tankdi`, `HEALTH`, `TEAM`, `drugplane`,
  `planedi_inv`;
- release: `VEHICLE`, `tank1`, `COLLISION_BBOX`, `t72tankdi`, `HEALTH_ROOT_NAME`, `healthy`,
  `HEALTH`, `TEAM`, `drugplane`, `planedi_invis`.

So `CVehicle` is the tank of mission 71 and a drug plane: `t72tankdi` is a node of the
`t72_tankyellow` model, the name `tank` prefixes the instance `tank1` (the creator 0x3e7200
matches by prefix), and the inference about the file holds. Two differences from the prototype's
parser 0x3e7c80, not explained: the data has `HEALTH`, which the parser does not read, and no
`ACTIVATE` (the code then takes "healthy"; the release data names it `HEALTH_ROOT_NAME`). The
records were not decoded, so which values belong to which key is not read.

### Row 18: decided, veh_vehicle.cpp (the user's decision 2026-12-18)

The run is one new unit, `src/gamez/zVehicle/veh_vehicle.cpp` (the file name invented by the
coordinator after veh_turret.cpp; no string, not on the user's lists). Classes: `CVehicle` (the
RTTI string), `CVehicleDef` and `CVehicleDefVector` (invented after `CTurretDef` and
`CTurretDefVector`). Function and member names are not proposed yet.

```tsv
0x3e66b0-0x3e8ed0	-	the user's decision 2026-12-18: the CVehicle entity (RTTI "CVehicle"; the tank and the drug plane of ai_vehicles.rdr, level nodes moved by animation), CVehicleDef and CVehicleDefVector are a new unit veh_vehicle.cpp after veh_turret.cpp; its own initialiser 0x54f2d0; no file name in the image	coordinator	2026-12-18	src/gamez/zVehicle/veh_vehicle.cpp	guess
0x54f2d0-0x54f2d0	-	static initialiser of veh_vehicle.cpp: builds the def vector 0x5df990 and registers its destructor 0x3e8ed0	coordinator	2026-12-18	src/gamez/zVehicle/veh_vehicle.cpp	guess
```

### Row 18: names, first part (2026-12-18)

The vtable 0x555690 beside `CTurret`'s 0x555620 gives the slots: +0x08 destructor, +0x10
`UpdatePosW`, +0x14 `PreTick`, +0x18 `Tick`, +0x20 `PostTick`, +0x28 `ComputeNextPosition`; the
other slots are `CEntity`'s.

**0x3e6710 is `CVehicle::CollideCharacters(float)`** (the user's decision; invented). The user
first gave `OnCollision` and asked whether it tracks. In SOCOM 1's symbols `On...` is a callback
for something detected elsewhere (`OnDeath`, `OnNotify`, `OnActionDone`, `OnSeeCorpse`); code
that detects has a verb (`CZSealBody::CollidePlayers`, `CheckDIShoot`,
`CZProjectile::HandleIntersections`). This function detects, each tick, and does not use the DI
system (it tests four stored corner points), so it is named after `CollidePlayers`.

By the bulk rule for names that follow the reference's scheme (twins of `CTurret`,
`CTurretDef`, `CTurretDefVector`, or the vtable slot): `~CVehicle()` 0x3e66b0, `UpdatePosW()`
0x3e6f20, `PreTick(float)` 0x3e6fc0, `Tick(float)` 0x3e6f50, `PostTick(float)` 0x3e6f40,
`ComputeNextPosition(float)` 0x3e6f10, `SampleDynamics(float)` 0x3e6df0,
`CVehicle(zdb::CNode*, const CVehicleDef&)` 0x3e76d0, `Init(zdb::CNode*, const CVehicleDef&)`
0x3e7390, static `ScanForVehicleDefinitionHookups(zdb::CNode*, bool)` 0x3e7200, static
`LoadVehicles()` 0x3e7930, static `Init(const char*, const char*)` 0x3e79d0 (the 24-byte wrapper,
as 0x3e4790 is for turrets), `CVehicleDef::Parse(const char*, _zrdr*)` 0x3e7c80,
`CVehicleDefVector::PrefixMatch(const char*)` 0x3e7ba0, `~CVehicleDefVector()` 0x3e8ed0, the
library's `std::vector<CVehicleDef>` `resize` 0x3e7e70 and `insert` 0x3e85d0. Members by twin:
`CVehicleDef` `m_name` +0x00, `m_activate` +0x20, `m_team` +0x64; `CVehicle` `m_activate` +0x164,
`m_root` +0x16c, `m_mtw` +0x170, bit `m_active` (+0x238 bit 0); static `m_vehicle_def` 0x5df990.
Not read by the coordinator: 0x3e66b0, 0x3e7ba0, 0x3e7e70, 0x3e85d0, 0x3e8ed0 (the checker's rows
and the twin pattern). The invented names are still open.

### Row 18: names, second part (the user's decisions 2026-12-18)

Accepted as proposed (invented): the file-local `_point_in_quad(const CPnt3D* quad, const
CPnt3D* pnt, CPnt3D* nearest)` 0x3e6c30, static `CVehicle::ScanForVehicleHookups(const char*
name, const CVehicleDef&, zdb::CNode*, bool)` 0x3e7060, static `CVehicle::LoadVehicle` 0x3e77b0
(its argument is a record of a node name +0x00 and a def name +0x20; the type is not known,
`CMission::LoadVehicles` is not read), `CVehicleDefVector::Load(const char* name, const char*
path)` 0x3e79f0.

**0x3e7f30, read on the user's request, is `std::vector<CVehicleDef>::erase(first, last)`**, not
an element copy: (vector, first, last); first == last returns first; else the elements from last
to the end (data + size * 0x68) are assigned down onto first (operator= inlined: three 32-char
arrays, the byte +0x60, the word +0x64; unrolled eight at a time, hence 1688 bytes), the size
drops by the count and first is returned. Its caller 0x3e7e70 is `resize(n)`: growing inserts
n - size copies of a default `CVehicleDef` at the end (0x3e85d0), shrinking erases from element n
to the end. The inlined default constructor clears `m_name[0]`, `m_activate[0]`, `m_bbox[0]` and
`m_team`; it does not set `m_recursive`. The same three (`resize`, `erase`, `insert`) are named by
symbol in the turret unit.

Members, the user's names and decisions:
- `CVehicleDef`: `m_bbox` +0x40 (the user's name; the coordinator had `m_collision_bbox`),
  `m_recursive` +0x60.
- `CVehicle`: `m_def` +0x160; **`m_node` +0x168** (the user's name; it hides `CEntity::m_node`,
  which the base constructor sets from the same argument: legal, to be looked at when the class is
  written); `m_wtm` +0x1b0; `m_radius` +0x1f0; `m_radius_sq` +0x1f4; `m_bbox` +0x1f8; `m_dir_dot`
  +0x228; `m_move` +0x22c; bits `m_enabled` and `m_has_bbox` (+0x238 bits 1 and 2).
- Statics `m_num_vehicles` gp-0x5e5c and `m_max_vehicles` gp-0x6f24.

**`m_bbox` +0x1f8 stays `CPnt3D m_bbox[4]`, not `CBBox`** (the user asked to consider `CBBox`
unless the evidence says otherwise). `CBBox` is two points, 24 bytes; the member is 48 bytes that
`Init` 0x3e7390 fills with four separate points and `CollideCharacters` treats as an array of
four: each is widened on its own and both sets go through `CMatrix::Transform(in, out, 4)`, then
`_point_in_quad` walks them as a quad. The `CBBox` is in `Init`: the six floats copied from the
collision node's box (`zdb::CNode::GetBBox`, or the node's own at +0x40) are a local `CBBox`,
its eight corners are built on the stack with `CPnt3D(float, float, float)`, and the four with
the lowest y (max.x min.y max.z; max.x min.y min.z; min; min.x min.y max.z) are stored.

### Row 18: `LoadVehicle` takes a `CVehicleRdrEntry` (read 2026-12-18 on the user's request)

`CMission::LoadVehicles` 0x22b610 walks the mission's `CVehicleRdr` (+0xc84; elements of 0x160
bytes) and switches on a new byte of the entry at +0x70, directly after `m_display_name`
(+0x50, 32 chars): 1 makes a character (0x22b0c0), 2 calls 0x3e77b0 with the entry. So it is
static `CVehicle::LoadVehicle(const CVehicleRdrEntry*)`: the entry's `m_name` (+0x00) is the node
name the creator looks for and its `m_character` (+0x20) the name of the `CVehicleDef` (exact
strcmp over `m_vehicle_def`). The roster of vehicles.rdr can therefore name a vehicle as well as
a person. The function returns 0 in every path; the caller takes the result as the entity and
stores the entry's index at +0x0c of it when it is not null, so for a vehicle that store never
happens. The byte +0x70 is not named. Before the entries, with a flag byte 0x5d8cf1 clear,
`LoadVehicles` calls `CVehicle::LoadVehicles()` 0x3e7930 (the hookups by def prefix), after
`CTurret::LoadTurrets`.

## Row 19: 0x3ffa90-0x3ffbc0, between zui_2d.cpp and zui_spec.cpp (2026-12-18; nothing decided)

Not new code: 20 adjustor thunks of 8 bytes, the compiler's, for the second base of the zUI
display classes (`@136@`, `@128@`, `@1040@` destructors and `UpdateUIVar`). 19 are paired with
SOCOM 1's symbols (7 exact; in 12 only the this adjustment changed, -140 to -148 or -1040 to
-1072); the last, 0x3ffbc0, is new: the destructor thunk of the new `CSecureText` (jumps to
0x3ee3c0, slot of its secondary vtable 0x5557d8). They stand where SOCOM 1's stand: after
zui_2d.cpp's last function (`~C2DCounter`) and before zui_spec.cpp's first (`~CClockSpec`). The
run is in the table only because thunks have no owner file: the SOCOM 1 map classes them
compiler-generated with owner "-", and all 31 thunk rows of this map are without an owner.

### Row 19: decided, the thunks have no owner file (the user's decision 2026-12-18)

The user asked whether ownerless thunks go into holding files. No: nobody wrote them. The
compiler emits one for each virtual a class overrides through a second base, the SOCOM 1 source
has no line or mark for any, and they land with the unit whose code they follow (zui_2d.cpp in
both builds). The coordinator then leaned to recording zui_2d.cpp as the emitting unit; the user
chose to leave them without an owner, as the SOCOM 1 record does. The new thunk 0x3ffbc0 is
`@136@__dt__11CSecureTextFv` by the compiler's scheme. The table of runs
(`build/apache-proto/cleanup/owners.py`) now skips thunk rows (a symbol or a settled basis that
begins `@<n>@`). For the order stage: the thunks trail zui_2d.cpp's code.

## Row 20: 0x41a340-0x41d280, after zui_skb_srv.cpp (first reading 2026-12-18; nothing decided)

47 new functions, 11876 bytes: the text the soft keyboard edits. Read by the coordinator:
0x41a340, 0x41a3b0, 0x41a400, 0x41a440, 0x41a6d0 and 0x41a850; the rest on the checker's rows.

**A unit of its own (the checker's rows):** the initialiser 0x54fea0, in the slot right after
`__sinit` of zui_skb_srv.cpp (0x54f590), builds three `CRenderableString` objects 0x5e20c0,
0x5e2190 and 0x5e2260 that only this run uses; zui_skb_srv.cpp's own statics end with the array
destructor 0x41a240, directly before the run. No file string names it; the image's zUI names are
zui_2d.cpp, zui_cleanup.cpp, zui_skb_srv.cpp and zui_spec.cpp, and the user's lists have no other
keyboard file. SOCOM 1 had all of this in zui_skb.cpp (`AddCasedChar`, `SetInsertPt`,
`HandleUsbKbd`, `OnAltKey`, all removed here).

- **Statics:** the three strings (0x5e2190 and 0x5e2260 the two edit lines, 0x5e20c0 a third
  set up with other arguments and its own node), their nodes 0x559ca0, 0x559ca4, 0x559ca8, a
  word 0x559c8c cleared on show, gp-0x5d5c. The functions are free functions or statics: they
  take the keyboard as an argument and keep their state in these globals.
- **Show and hide:** 0x41a6d0 (keyboard, a second argument, text; caller `ShowSkb`) sets the
  three strings up (0x416dd0), wraps the text (0x41bcc0), puts the cursor at its end (0x41b920),
  resets the Korean composition (0x412e40). 0x41a3b0 (caller `ShutdownBegin`) switches the three
  nodes off; 0x41a400 (caller `TickSkb`) switches two on: the checker's "resets the edit state"
  and "per-frame edit tick" are these. 0x41a7e0 adds the three 2D nodes; 0x41af80 updates their
  positions.
- **Editing:** insert within a byte limit 0x41b620; add one character 0x41a850 (insert, then the
  Korean reset); clear 0x41b290; steps over UTF-8 characters 0x41b150 and 0x41b380; four cursor
  setters 0x41ab00, 0x41ace0, 0x41b920, 0x41bb20 over the prefix width 0x41c8a0; the Korean
  composition's commit 0x41a340 and end 0x41a9f0; UI variable in and out 0x41a880, 0x41b020,
  0x41b480.
- **Key actions** (caller the button handler 0x40eb80 of zui_skb.cpp): space 0x41c3c0, digits
  and punctuation with shift over USB-keyboard tables 0x41c3e0 and 0x41c410, '-' or '_' 0x41c440,
  letters 0x41c460; full-width to half-width katakana 0x41bfc0 and 0x41b5f0.
- **Word wrap:** 0x41c510 wraps text into a vector of `CSaferStr` (line width by 0x41ca20 with a
  temporary `C2DString`); also called by `hudOpenHelpPopup`. The vector's insert 0x41cd40,
  destructor 0x41d210 and element destroy 0x41d280 end the run.

### Row 20: decided, zui_skb_edit.cpp (the user's decision 2026-12-18)

One new unit, `src/gamez/zUI/zui_skb_edit.cpp` (the file name invented by the coordinator after
zui_skb_srv.cpp; no string, not on the user's lists). Names are not proposed yet. Noted beside
it, not decided: the Korean input unit 0x411ea0-0x415c60 has its own initialiser 0x54f500 too
and stands in the map under zui_skb.cpp.

```tsv
0x41a340-0x41d280	-	the user's decision 2026-12-18: the soft keyboard's edit text (three edit strings, cursor, insert, key actions, katakana conversion, word wrap) is a new unit zui_skb_edit.cpp after zui_skb_srv.cpp; its own initialiser 0x54fea0; no file name in the image	coordinator	2026-12-18	src/gamez/zUI/zui_skb_edit.cpp	guess
0x54fea0-0x54fea0	-	static initialiser of zui_skb_edit.cpp: builds the three CRenderableStrings 0x5e20c0, 0x5e2190 and 0x5e2260	coordinator	2026-12-18	src/gamez/zUI/zui_skb_edit.cpp	guess
```

### Row 20: second reading (2026-12-18; names proposed, nothing decided)

Read by the coordinator now: 35 of the 47 (not 0x41bcc0, 0x41c510, 0x41c8a0, 0x41ca20, the two
tiny ones 0x41b370 and 0x41c3d0, the two comparisons, and the four library helpers at the end).
Eight of the checker's descriptions do not hold (0x41a3b0, 0x41a400, 0x41a480, 0x41a880,
0x41ae40, 0x41b020, 0x41b150, 0x41bfc0); what the code does:

- **State** (gp words, also reached by absolute address): 0x559c8c a byte, the second field is
  the one edited; 0x559c90 a count 0x41b150 tests (its writer not found in this run); 0x559c94 a
  mode word (1 lets 0x41b150 turn a trailing "n" into U+3093; cleared by 0x41b360); 0x559c98 the
  insert point's line (0 or 1); 0x559c9c its column in characters; 0x559ca4, 0x559ca8, 0x559ca0
  the nodes of the strings 0x5e2190 (line 1), 0x5e2260 (line 2), 0x5e20c0 (the second field).
  The text is line 1 followed by line 2; the second field is one line.
- 0x41b620 (char, keyboard) inserts one character at the insert point: '"' becomes '\'' unless
  0x4187e0 allows it, UTF-8 by 0x368290, the limit check 0x418660, the rewrap 0x41bcc0; on
  success the insert point moves on (0x41b920) and sound 3 plays, else sound 5 and 0x416c80.
  0x41a850 is that plus the composition reset. 0x41a480 deletes the character before the insert
  point (0x41be90 gives its byte size); 0x41a440 deletes it and inserts another; 0x41b380 is the
  backspace key (a pending composition is replaced, else delete, else at the start 0x416c80);
  0x41b290 empties the text and returns whether it had any.
- Insert point: 0x41b920 (index, keyboard, strict) splits the index into line and column and
  moves the cursor node; 0x41bb20 puts it at the end; 0x41ab00 one right (into line 2 at the end
  of line 1); 0x41ace0 one left.
- The second field: 0x41a910 switches between the text and the field when 0x418800 (mode byte
  gp-0x5dc4 is 1); 0x41a960 takes the flag from 0x416270 and shows the field's node; 0x41aa70
  leaves it. 0x41b480 (a `CGameMenu`) writes the text to the UI variable 0x4190e0(0) and the
  second field to 0x4190e0(1), then `RunEventAnim` 14, or 15 in mode 2.
- 0x41ae40 returns whether the text has a character without the ctype bit 8; 0x41b020 whether
  the text equals the UI variable's string; 0x41af80 (caller `InvalidateSkbsDisplay`) forgets the
  three nodes and resets the strings.
- Composition: 0x41a9f0 (keyboard, jamo) feeds the Korean composer 0x412530 and applies its
  result with 0x41a340; 0x41a880 first maps the character through seven pairs at 0x530420 when
  0x418770 says so.
- 0x41bfc0 (char, shift, full width) is the character conversion of the key actions: shift makes
  Latin capitals and large kana from small; then full-width ASCII and katakana to half width (the
  tables 0x530440 and 0x5305b0), or ASCII to full width ('\\' to U+FFE5). Key actions take the key
  record (code byte +0x00, shift +0x04, caps +0x14) and the keyboard.

### Row 20: names, text editing and insert point (the user's decisions 2026-12-18)

All invented; free functions, PascalCase as SOCOM 1's soft keyboard code. The user's names:
`Insert(u16 ch, kb)` 0x41b620, `Add(u16 ch, kb)` 0x41a850, `Delete(kb)` 0x41a480,
`Replace(u16 ch, kb)` 0x41a440, `Clear(kb)` 0x41b290 (the coordinator had `InsertChar`, `AddChar`,
`DeleteLastChar`, `ReplaceLastChar`, `ClearText`). Accepted as proposed: `Backspace(kb)`
0x41b380, `SetText(const char*, kb)` 0x41bcc0 (not read), `CharSizeAt(int offset)` 0x41be90,
`HasNonBlankText()` 0x41ae40, `IsTextUnchanged()` 0x41b020, `StoreText(CGameMenu*)` 0x41b480,
`SetInsertPt(int index, kb, bool strict)` 0x41b920 (SOCOM 1 had `CSoftKeyboard::SetInsertPt`),
`SetInsertPtToEnd(kb)` 0x41bb20, `InsertPtRight(kb)` 0x41ab00, `InsertPtLeft(kb)` 0x41ace0,
`GetPrefixWidth(C2DString*, int chars)` 0x41c8a0, `LessEqual(int, int)` 0x41bb00,
`Less(int, int)` 0x41bb10.

Read on the user's request:
- 0x41ae40 uses `isspace` (the user's suggestion, confirmed): the table 0x531208 is newlib's
  `_ctype_` (tab, newline and return 0x28, space 0x88, digits 0x04, 'A' 0x41, 'a' 0x42, '!' 0x10),
  read at +1 with the mask 8, newlib's `_S`. The function returns 1 at the first character that
  is not white space, 0 for an empty or all-space text. It indexes the table with the 16-bit
  character of 0x3676a0 without a range check.
- 0x41bb00 is three instructions, `!(b < a)`; 0x41bb10 two, `a < b`; both (int, int).
  `SetInsertPt` calls one of them through a pointer with (index, characters in line 1) to decide
  whether the insert point is in line 2: `LessEqual` when strict is 0, `Less` otherwise.
- 0x41c8a0 (string, n) returns a float: it copies the string's text, sets the string to the
  first n characters (virtual +0x70, `SetString`), `UpdatePos`, takes the width at +0x3c, then
  sets the full text back and `UpdatePos` again. The measured string is changed and restored.

**0x41ae40 is `IsValidText()`** (the user's name 2026-12-18, replacing `HasNonBlankText`; the user
found that too long and first offered `IsSpace`, which has the opposite sense). Read for it: the
only caller 0x40e5e0 (zui_skb.cpp) is the keyboard's done step. It calls 0x41b150 and stops if
that returns 1; else, when the text is unchanged (0x41b020, only with the byte gp-0x5ddc set) or
0x41ae40 returns 0, it takes the reject path 0x40e5a0; else `StoreText` 0x41b480, 0x40d950 and
sound 4. An empty or all-space text is refused, so "valid" is how the result is used.

### Row 20: names, the other groups; the word wrap read (2026-12-18)

Accepted by the user as proposed (all invented): `SetupUserStrings` 0x41a6d0,
`AddUserStringNodes` 0x41a7e0, `ShowUserStrings` 0x41a400, `HideUserStrings` 0x41a3b0,
`InvalidateUserStrings` 0x41af80, `ToggleField` 0x41a910, `SyncSecondField` 0x41a960,
`CloseSecondField` 0x41aa70, `AddComposedChar` 0x41a9f0, `ApplyComposition` 0x41a340,
`AddMappedChar` 0x41a880, `FlushRomaji` 0x41b150, `ResetKanaMode` 0x41b360, `ResetComposition`
0x41b370, `ConvertChar` 0x41bfc0, `AddConvertedChar` 0x41b5f0, `KeySpace` 0x41c3c0, `KeyDigit`
0x41c3e0, `KeyPunct` 0x41c410, `KeyDash` 0x41c440, `KeyLetter` 0x41c460, `WrapText` 0x41c510,
`MeasureLine` 0x41ca20. The empty function 0x41c3d0 gets no name (the user's decision). The
statics are not decided.

The user asked for the five helpers at the end to be analysed. Read: all five, and their callers
0x41c510 and 0x41ca20. **The vector is not of `CSaferStr`** (the checker's rows): its element is
a 12-byte record without constructor or destructor, a token of the text: a kind byte +0x00
(0 word, 1 white space, 2 newline), the first character +0x04, one past the last +0x08.
- 0x41c510 (font, float width, lines, text, an argument passed on, flag) returns 1 for an empty
  text; else it cuts the text into tokens in a local vector (with the flag: words only, a new
  token where white space ends; without it: words, runs of white space by `isspace`, newlines),
  calls 0x41ca20 and destroys the vector.
- 0x41ca20 (font, width, lines, tokens, the passed argument) builds the lines: from each line's
  first token it takes tokens while the text up to the token's end fits the width (a temporary
  `C2DString`: constructor 0x363f70, load 0x3632e0, `UpdatePos`, width +0x3c), stops at a
  newline, returns 0 when a single word does not fit, and appends the line to `lines` (resize
  0x406000 by one, then 0x41ccf0 on the last element). `lines` has 12-byte elements assigned as
  strings: a `std::vector<std::string>`. It does more than measure one line.
- 0x41cd40 is `std::vector<token>::insert(token* pos, unsigned n, const token& value)` (capacity
  +0x00, size +0x04, data +0x08; the limit 0x15555555 is 2^32 / 12; the element copied as a
  byte and two words; "vector::insert length error"). 0x41d210 is the vector's destructor
  (`std::__vector_deleter<token>`: clear, delete the data, delete this by the flag) and 0x41d280
  its `clear()` (size = 0, two instructions, nothing to destroy).
- 0x41cc80 is `std::string::basic_string(const char* s, size_type n)` (zeroes the 12 bytes,
  `reserve(n)`, then the replace core 0x18ca30 with s and s + n) and 0x41ccf0
  `std::string::assign(const char* s, size_type n)` (the current size from the short or long
  form, then the same core over the whole string). Both called only by 0x41ca20.

### Row 20: the last names (the user's decisions 2026-12-18); the row is closed

- 0x41ca20 is `BuildLines` (the user's choice of the coordinator's second proposal; `MeasureLine`
  is withdrawn).
- The token record is `SkbToken` with `m_type` +0x00, `m_begin` +0x04, `m_end` +0x08 (invented,
  accepted).
- The statics (invented, accepted; the `s_` prefix is the coordinator's choice, SOCOM 1 gives no
  model for file-level names here): `s_line1` 0x5e2190, `s_line2` 0x5e2260, `s_field2` 0x5e20c0,
  `s_line1_node` 0x559ca4, `s_line2_node` 0x559ca8, `s_field2_node` 0x559ca0, `s_field2_active`
  0x559c8c, `s_insert_line` 0x559c98, `s_insert_col` 0x559c9c, `s_kana_mode` 0x559c94,
  `s_pending` 0x559c90.

46 of the 47 settled rows carry their name or library role (`build/apache-proto/cleanup/
row20_names.py`); where the checker's description did not hold, the basis is replaced by the
reading. Not known: what the second field is for, who writes `s_pending`, and the purpose of
`AddMappedChar`'s seven pairs. Not read: `SetText` 0x41bcc0 and `ResetComposition` 0x41b370.

### Row 20: the open points gone over (2026-12-18, on the user's request; renames not decided)

Read: 0x41bcc0, 0x41b370, 0x4190e0, 0x418770, 0x416270, 0x416340, 0x418ef0; the accesses to the
gp words found by a scan of the code (`build/apache-proto/cleanup/gprefs.py`; Ghidra holds no
references for them).

- **The second field is the "MsgPlayer" field of `UiGetTextFromUser`.** 0x418ef0 (zui_skb_srv.cpp)
  takes that command's argument record: the variable name into the string 0x5e2080, a second
  variable name (+0x78) into 0x5e1890, the title (+0x10) into 0x5e1750 and the label 0x5e1ed0,
  and two more titles by string id, +0x50 into 0x5e1790 and +0x54 into 0x5e1810, with the errors
  "MsgPlayer title too long!" and "Action2 title too long!". The mode byte 0x559c2c (gp-0x5dc4;
  cleared on show by 0x416ed0) is 0 plain, 1 MsgPlayer, 2 Action2: 0x416270 switches 0 and 1 and
  sets the label to the MsgPlayer title or back; 0x416340 switches 0 and 2 with the Action2
  title. So `SyncSecondField` 0x41a960 switches MsgPlayer mode (and edits the field while it is
  on), `CloseSecondField` 0x41aa70 leaves the field and switches Action2 mode, `ToggleField`
  0x41a910 moves between the text and the field in MsgPlayer mode, and `StoreText` writes the
  field to the second variable and runs event 15 in Action2 mode, 14 otherwise. What a menu does
  with the two (a recipient for a message, by the name) is not read.
- **`s_pending` is never written.** The scan finds one access in the whole image, the read in
  `FlushRomaji`; the word is zero from the start, so `FlushRomaji` returns 0 without doing
  anything. `s_kana_mode` has one read (there) and one write, the clear in `ResetKanaMode`. The
  romaji step is dead code in this build.
- **The seven pairs are shifted jamo (inference).** 0x530420 holds byte codes, not characters:
  0x19 to 0x17, 0x01 to 0x1c, 0x04 to 0x1d, 0x10 to 0x15, 0x0b to 0x14, 0x12 to 0x16, 0x03 to
  0x13. 0x418770 (key) is "shifted": the key's byte +0x0d is 1 or 2, inverted when the node
  0x5e1d20 is active (a caps indicator, by the pattern). The two-set Korean keyboard has exactly
  seven keys that shift changes (five doubled consonants, two vowels), and the result goes to the
  composer. The codes are not checked against the Korean unit's jamo table.
- **`SetText` 0x41bcc0 read:** it wraps the text (`WrapText` with the string's width +0x40 times
  the font's scale, words only) for the second field when that is edited, else for line 1;
  returns 0 when the wrap fails or gives more lines than allowed (1 for the field; for the text 2
  when the keyboard's +0xc4 is not 0, else 1); else sets line 1 and line 2 (or the field) and
  returns 1. **`ResetComposition` 0x41b370** is one jump to the Korean unit's reset 0x412e40.

### Row 20: what the menus do with the two values (2026-12-18, the prototype's UI data, strings only)

On the user's request. The menu scripts of the prototype's data (UI/READERC.ZAR; the lobby, the
game lobby, the friend list and the clan screens) call the text input the same way: `GetTextInput`
with `SkbName` `ChatSkb`, `UiVar` `CHATTEXT` or `CHATMESSAGE`, `Purpose`
`_361_EnterChatMessage_MSG` (or `_330_EnterChat_MSG`, `_497_EnterMessageClan_MSG`),
`MsgPlayerTitle` `_331_EnterName_MSG`, `Action2Title` `_332_EnterIgnore_MSG`, `MaxBytes2`,
`MaxChars2` and `UiVar2` `MsgPlayer_Recipient`. After the keyboard:
- the chat is sent with the recipient: `SendChatText` or `SendMediusChat` with `RECIP_UIVAR`
  `MsgPlayer_Recipient`. **MsgPlayer is a private message: the second field is the name of the
  player it goes to** (its title "enter name").
- `CopyUIVar` ... to `PLAYER_IGNORE_NAME`, then `AddToIgnore`. **Action2 is "ignore": the typed
  text is a player's name put on the ignore list** (its title "enter ignore").

The keyboard definitions (READERC.ZAR, the common reader archive) give the designers' words for
this: `TwoEditsBgPieces`, `TwoEditsShiftBgPieces`, `TwoEditsGrowUp`, `CursorY2nd`,
`MsgPlayerStringProps`, `UserStringLineHeight`, the keys `MsgPlayer`, `Action2` and
`SwitchTargets`, and the keyboards `ChatSkb`, `PlayerChatSkb`, `ClanSkb` with their second
layouts. So the two fields are "edits", the second is the MsgPlayer string, and the key that
moves between them is `SwitchTargets`. The records were not decoded: which script line sets which
value is read from the order of the strings.

### Row 20: seven renames (the user's decision 2026-12-18; these replace the names above)

- 0x41a910 `ToggleField` is **`SwitchTargets(kb)`** (the data's key name).
- 0x41a960 `SyncSecondField` is **`ToggleMsgPlayer(kb)`** (after the key `MsgPlayer`).
- 0x41aa70 `CloseSecondField` is **`ToggleAction2(kb)`** (after the key `Action2`).
- 0x41a880 `AddMappedChar` is **`AddJamo(kb, u8 jamo, key)`** (invented; the shifted jamo are an
  inference).
- The statics `s_field2` 0x5e20c0, `s_field2_node` 0x559ca0 and `s_field2_active` 0x559c8c are
  **`s_msg_player`**, **`s_msg_player_node`** and **`s_msg_player_active`** (after
  `MsgPlayerStringProps`).

Still as noted: `FlushRomaji`, `ResetKanaMode`, `s_pending` and `s_kana_mode` keep their names
though the romaji step cannot run in this build; the jamo codes are not checked against the
Korean unit's table.

### Row 20: the jamo codes checked (2026-12-18)

The Korean unit's 33 jamo names stand in the image in alphabetical order before
"KoreanInputRules" (A_Hang, Ae, Chieuch, Cieuc, E_Hang, Eo, Eu, Hieuh, I_Hang, Ieung, Khieukh,
Kiyeok, Mieum, Nieun, O_Hang, Phieuph, Pieup, Rieul, Sios, SsangCieuc, SsangKiyeok, SsangPieup,
SsangSios, SsangTikeut, Thieuth, Tikeut, U_Hang, Ya, Yae, Ye, Yeo, Yo, Yu). Numbered from 0, all
seven pairs of 0x530420 are a jamo and its shifted form: 0x19 Tikeut to 0x17 SsangTikeut, 0x01 Ae
to 0x1c Yae, 0x04 E_Hang to 0x1d Ye, 0x10 Pieup to 0x15 SsangPieup, 0x0b Kiyeok to 0x14
SsangKiyeok, 0x12 Sios to 0x16 SsangSios, 0x03 Cieuc to 0x13 SsangCieuc. `AddJamo`'s reading is
no longer an inference (that the codes number the names in this order is shown by the seven
fits, not by reading the unit's table). Strings seen beside them, for zui_skb_srv.cpp's names
later: "IgnoreUnchangedString" (the byte gp-0x5ddc that gates `IsTextUnchanged`, by the role),
"SkbRecipState0.tif" and "SkbRecipState1.tif", "skb_done", "Switch".

### Row 20: free functions, their argument types, the initialiser (the user's decisions 2026-12-18)

The user: the functions are free functions, not a class's (little evidence for a class; the UI
and keyboard files declare such functions freely); the dead romaji step keeps its names (it may
serve when the release's localisation is filled in); the empty 0x41c3d0 stays unnamed until the
release shows what it does.

**The unit has a static initialiser, 0x54fea0** (read now): three times the `CRenderableString`
constructor 0x3fd1f0 and a registration (0x181de0) of the destructor 0x3fd0c0
(`~CRenderableString`) with a 12-byte record, for 0x5e20c0 (record 0x5e20b0), 0x5e2190 (0x5e2180)
and 0x5e2260 (0x5e2250): `s_msg_player`, `s_line1`, `s_line2`, in that order. It builds nothing
else; the other statics are plain words.

Argument types, from the callers 0x40eb80 and 0x40f2b0 (zui_skb.cpp):
- `kb` is the **`CSoftKeyboard*`**: the same pointer the callers read the keyboard's own members
  from (+0x174 the Korean byte, +0x1c0, +0x270), and this unit its text properties (+0xc0 the
  width, +0xc4 the line height, +0xc8 and +0xcc the two cursor heights, the string positions from
  +0xe0 in steps of 0x24). The class is used by three units here, so it can no longer be local to
  one file (in SOCOM 1 it was in zui_skb.cpp's unnamed namespace); where it is declared is not
  known.
- The key actions take a **`const KeyInput*`** (zInput's record, as in SOCOM 1: `m_key` +0x00 a
  USB usage id, `m_shift` +0x04, `m_capsLock` +0x14, `m_numLock` +0x18). Their caller 0x40eb80 is
  the USB keyboard handler: letters 0x04 to 0x1d to `KeyLetter`, digits 0x1e to 0x27 to
  `KeyDigit`, 0x31 to 0x38 to `KeyPunct`, 0x2d `KeyDash`, 0x2c `KeySpace`, 0x2a `Backspace`, 0x4f
  and 0x50 `InsertPtRight` and `InsertPtLeft`, 0x28 and 0x58 the done step, the keypad with
  `m_numLock`. `KeySpace` takes the keyboard only.
- `AddJamo`'s third argument is a **`const CPad*`** (inference): 0x40f2b0 passes its own third
  argument on, SOCOM 1's `HandleInput` took (`const CPad&`, `CGameMenu*`), and 0x418770 tests a
  byte of it for 1 or 2, `KEY_FALLING` or `KEY_DOWN`, a button held. Which button is not
  identified (the byte is +0x0d; SOCOM 1's `m_state` began at +0x13). The jamo comes from the
  soft key (`CSkbKey`: a kind byte and a 16-bit value at +2).
- `WrapText(float scale, float width, std::vector<std::string>* lines, const char* text,
  C2DFont* font, bool wordsOnly)` and `BuildLines(float scale, float width, lines, tokens, font)`:
  `SetText` passes the string's +0x40 times the font's scale, the keyboard's width +0xc0 and the
  string's font +0x18; `BuildLines` gives scale and font to the temporary string's load and
  compares its width with `width`. (The first reading had the first argument as the font.)
- `SetupUserStrings(CSoftKeyboard*, int y, const char* text)`: the second argument is used as a
  position and with 200 added for the MsgPlayer string; its meaning is a guess.
  `AddUserStringNodes`' two arguments are not typed.

26 settled rows carry these types (`build/apache-proto/cleanup/row20_types.py`).

### Row 20: `AddUserStringNodes`' body (2026-12-18, asked by the user)

28 instructions: three calls of `Add2dNode(C2D*, zdb::CTextureRelocMgr*, zdb::CNode*)` (zui.cpp,
by symbol) with `&s_line1`, `&s_line2`, `&s_msg_player` as the `C2D`, the function's second
argument as the relocation manager and its first as the parent; the returned nodes go to
`s_line1_node`, `s_line2_node`, `s_msg_player_node`. So it is
`AddUserStringNodes(zdb::CNode* parent, zdb::CTextureRelocMgr* reloc)`, the first two arguments
of its caller `PrepSkbsForDisplay(parent, reloc, font)`, and the three node statics are
`zdb::CNode*`.

What it shows beyond the types: in SOCOM 1 each `CSoftKeyboard` had its own `m_userStr` and
`m_userNode`, made in `CSoftKeyboard::PrepForDisplay`, once per keyboard. Here the typed text is
one set of strings and nodes for all keyboards, added to the parent once by
`PrepSkbsForDisplay`; the keyboard only supplies positions and sizes when it is shown
(`SetupUserStrings`). That is why this unit has statics and takes the keyboard as an argument.
The scan of the three node words agrees: written here and cleared in `InvalidateUserStrings`
(the counterpart of SOCOM 1's `InvalidateDisplay`), read by `ShowUserStrings`,
`HideUserStrings`, `SetupUserStrings`, and the MsgPlayer node by `ToggleMsgPlayer` and
`ToggleAction2`. Not checked: whether `CSoftKeyboard` still has string members of its own.

### `CSoftKeyboard` in SOCOM 2 (read 2026-12-18 on the user's request; no names decided)

Read: `CreateSoftKeyboard` 0x40ff80 and the member constructors 0x4105b0, 0x410370, 0x410440,
0x410510, 0x410560; the rest from the map's rows. **It has no string members any more.** The
object is 0x710 bytes (SOCOM 1's release: 2240), allocated and built in `CreateSoftKeyboard`:

| offset | what the constructor builds | reading |
| --- | --- | --- |
| +0x000 | 0x158 bytes by 0x4105b0, mostly zeroed words | the properties block |
| +0x024 | four 12-byte elements, constructor `__vector_deleter<vector<CSkbKey>>` | four key grids |
| +0x0c0 to +0x0cc | words this row's unit reads | text width, line height, the two cursor heights (the data's `UserStringLineHeight`, `CursorY2nd`) |
| +0x0e0 | three 0x24-byte elements (a string, floats 1.0, a count 128) | the string properties: 0 the user string, 2 the MsgPlayer string (this row's unit indexes them so), 1 by elimination the purpose string |
| +0x158 | a vector (0x410590), grown per key row by the reader loop | the grid being read |
| +0x164 | a tree (0x4108c0) | the key properties map |
| +0x174, +0x175 | two bytes (0x410550) | +0x174 the Korean byte the USB handler passes to `KeyLetter`; +0x175 set from a reader tag |
| +0x184 | four 12-byte pointer vectors | not read |
| +0x1c0 to +0x5df | six objects of 0xb0 bytes (0x410440: `C2DBitmap` constructor, then the vtables up to 0x556800) | six `CBmpWithNode` (SOCOM 1 had nine) |
| +0x5e0 to +0x70b | three 100-byte elements (0x4103b0: the font-map constructor 0x35c630; destructor 0x3ed300 with `C2DFont`'s 0x359e70) | three `C2DFont`, one per string kind (the font grew from 48 bytes with row 12's glyph code) |

SOCOM 1's `m_userStr` and `m_purposeStr` (`CRenderableString`) are gone from the object: a
`CRenderableString` is 0xc0 bytes here and nothing of that size or with its constructor 0x3fd1f0
is built in it. The strings are statics: the two user lines and the MsgPlayer string in
zui_skb_edit.cpp, the purpose label 0x5e1ed0 in zui_skb_srv.cpp. `CreateSoftKeyboard` ends with
`InvalidateDisplay` 0x40ea00 as in SOCOM 1. The member names of this class are zui_skb.cpp's
business and are not proposed here.

## The count of remaining runs corrected (2026-12-18)

The user asked whether Medius is not external to the engine. It is (`provider:Medius`), and the
question showed a fault of the table of runs: `owners.py` did not count a provider group settled
by range (the map's `neighbour_group` column, `provider:<library>`) as placed, so the library
runs placed on 2026-12-17 were still listed. Corrected, the table has 490 functions without an
owner in 129 runs, nine of them of 8 or more (229 functions): row 21's game code, the ten stubs
0x48f188-0x48f1d0 and seven runs of the FTS application. The counts reported before that (27,
then 24 runs of 8 or more) were too high.

## Row 21: 0x44ffa0-0x452710, after zNetMedius.cpp (first reading 2026-12-18; nothing decided)

44 new functions, 9840 bytes, game code that calls Medius; the 35 after them (libdbc, libpad2)
are provider code and not part of the row. Read by the coordinator: 0x44ff10, 0x44ffa0, 0x450020,
0x450e90, 0x451850, 0x4523b0, 0x4524d0, 0x452510, 0x452710; the rest on the checker's rows.

**Part A, friends and ignore lists, 0x44ffa0-0x4517d0 (34).** A unit of its own by its
initialiser 0x550510, the last before `__sinit_database.cpp`: it builds the buddy list 0x5e9420,
the ignore list 0x5e9440 and the list of pending friend requests 0x5e9460 and registers their
destructors 0x4517d0, 0x451750, 0x4516b0, the part's last functions. Requests to Medius each with
a callback (add, remove, get the buddy list; find a player, ask and answer permission; find, add,
remove, get the ignore list), three builders of UI variables (`FriendListVar`, `IgnoreListVar`,
`FriendConfirmationListVar`), and the lists' own functions, which take the list as first
argument (0x450e90 finds an entry by the name at +0x20; 0x450f40 drops one; 0x451020, 0x451160,
0x4512a0 append).
- The start is not sure: `cbBuddyGetPermission` 0x44ff10, zNetMedius.cpp's by its SOCOM 1 symbol
  and directly before the part, already uses the pending list 0x5e9460 and calls 0x451020.
  Either it moved into this unit or the lists are visible to zNetMedius.cpp.

**Part B, LAN play, 0x451850-0x452710 (10).** No initialiser of its own. Functions over a
pointer to a pointer to a `BriefingRoom`: 0x452510 makes the room (0xa0 bytes, the `BriefingRoom`
constructor 0x434430 and vtable) and registers the callback 0x4525d0; 0x4524d0 deletes it;
0x4523b0 refreshes the list and starts the query 0x452480; 0x451850 a room's password bit;
create 0x452040, join 0x451ad0, valves 0x4518a0. 0x452710 is the "ComeFromLan" test (a valve
looked up once and kept in a gp word), with 19 UI callers. Whether B is the tail of A's unit or a
unit without static objects cannot be told from the initialisers.

File names: the image has `lobby_roomlist.cpp` only; the user's lists add `lobby_file.cpp`; the
user placed `src/gamez/zLobby/lobby_chat.cpp`. The neighbours with initialisers of their own (the
room list 0x54ff70, the clans 0x54ffb0, the ladders 0x5500a0, the briefing room 0x550350, the
account DB 0x5503f0) stand in the map under zNetMedius.cpp; no range decision exists for them.

### Row 21: decided, lobby_buddies.cpp and lobby_lan.cpp (the user's decisions 2026-12-18)

Part A is `src/gamez/zLobby/lobby_buddies.cpp` (the user's name; the coordinator had
`lobby_buddylist.cpp` and `lobby_friends.cpp`). Part B is its own unit,
`src/gamez/zLobby/lobby_lan.cpp` (the coordinator's name, accepted). Neither name is in the image
or on the user's lists. The split between the two is by theme (B has no initialiser), and the
start of A is the first function without an owner: `cbBuddyGetPermission` 0x44ff10 stays with
zNetMedius.cpp as its SOCOM 1 symbol has it. Names are not proposed yet.

```tsv
0x44ffa0-0x4517d0	-	the user's decision 2026-12-18: the friends list, the ignore list and the pending friend requests (Medius requests and callbacks, three UI variable builders, the three lists) are a new unit lobby_buddies.cpp after zNetMedius.cpp; its own initialiser 0x550510; no file name in the image	coordinator	2026-12-18	src/gamez/zLobby/lobby_buddies.cpp	guess
0x550510-0x550510	-	static initialiser of lobby_buddies.cpp: builds the buddy list 0x5e9420, the ignore list 0x5e9440 and the pending friend requests 0x5e9460 and registers their destructors 0x4517d0, 0x451750, 0x4516b0	coordinator	2026-12-18	src/gamez/zLobby/lobby_buddies.cpp	guess
0x451850-0x452710	-	the user's decision 2026-12-18: the LAN play code (a LAN BriefingRoom made, refreshed and deleted; create, join, valves; the "ComeFromLan" test) is a new unit lobby_lan.cpp; no initialiser and no file name in the image, split from lobby_buddies.cpp by theme	coordinator	2026-12-18	src/gamez/zLobby/lobby_lan.cpp	guess
```

### Row 21: names (2026-12-18; proposed, one decided so far)

The model is SOCOM 1's zNetMedius.cpp: lobby requests are `CZOnlineLobby` members, Medius
callbacks free functions `cb...`, a list is a class `<Thing>DB` with `m_items` (a vector of
`<Thing>Item*`) and a global `<Thing>Vec`; file-level variables are `g_` with a Hungarian prefix
(`g_bNeedTop10`, `g_iLastMemberRanked`; zui_skb.cpp `g_iSkbInsertPt`, `g_pActiveSkb`). The last
point shows that row 20's `s_` statics are off the scheme (the coordinator had said SOCOM 1 gave
no model there; it does); their renaming is proposed and not decided.

Decided: the valve pointer gp-0x5c58 that `ComeFromLan` 0x452710 caches is **`g_pLanValve`** (the
user's name; the coordinator had `g_pComeFromLanValve`).

**All names accepted by the user as proposed (2026-12-18; all invented).** Read by the
coordinator: 17 of the 44 (0x44ffa0, 0x450020, 0x450090, 0x450160, 0x4502d0, 0x450340, 0x4503b0,
0x450920, 0x4509d0, 0x450e90, 0x450f40, 0x451020, 0x451850, 0x4523b0, 0x4524d0, 0x452510,
0x452710); the others are named from the checker's rows, the request labels in the code and the
pattern.

The lists: `BuddyDB BuddyVec` 0x5e9420 (items `BuddyItem`), `IgnoreDB IgnoreVec` 0x5e9440
(`IgnoreItem`), `BuddyConfirmationDB BuddyConfirmationVec` 0x5e9460 (`BuddyConfirmationItem`,
0x3c bytes, a copy of the Medius request: the account id +0x18, the name +0x1c). Each is a
12-byte vector of item pointers.

lobby_buddies.cpp. The requests are `CZOnlineLobby` members that do not use `this` (they fill a
request with the session key 0x5e86a0 and pass a callback): `ConfirmBuddy(int accountId)`
0x44ffa0, `DeclineBuddy(int)` 0x450010, `AddToBuddyList(int)` 0x450020,
`AddToIgnoreList(const char* name)` 0x450160, `GetIgnoreList()` 0x4502d0,
`RemoveFromIgnoreList(int)` 0x4503b0, `SetFriendInfo` 0x4504d0 (arguments not read),
`InviteBuddy(const char* name)` 0x450640, `RemoveFromBuddyList(int)` 0x450920, `GetBuddyList()`
0x4509d0. The callbacks carry the code's request labels: `cbBuddyListConfirmation` 0x450090,
`cbAddToBuddyList` 0x450120, `cbFindIgnoreListPlayerID` 0x4501e0, `cbAddToIgnoreList` 0x450290,
`cbGetIgnoreList` 0x450340, `cbRemoveFromIgnoreList` 0x450490, `cbFindBuddyListPlayerID`
0x450850, `cbRemoveFromBuddyList` 0x450990, `cbGetBuddyList` 0x450a20. The lists' functions are
methods (the list is the first argument; SOCOM 1's free `UpdateClanMemberList` was the
alternative for the three builders): `UpdateUIVar()` of `BuddyConfirmationDB` 0x450a90,
`IgnoreDB` 0x450bb0, `BuddyDB` 0x450d00; `BuddyDB::Find(const char* name)` 0x450e90 (its caller
0x43f7c0 passes `BuddyVec`); `BuddyConfirmationDB::Remove(int)` 0x450f40 and `Add` 0x451020;
`IgnoreDB::Add` 0x451160; `BuddyDB::Add` 0x4512a0; `Clear()` 0x451410, 0x4514f0, 0x4515d0 and
the destructors 0x4516b0, 0x451750, 0x4517d0, each in the order `BuddyConfirmationDB`,
`IgnoreDB`, `BuddyDB`. 0x451730 is the library's vector constructor.

lobby_lan.cpp, free functions: `LanGameHasPassword` 0x451850, `LanSetGameValves` 0x4518a0,
`LanJoinGame` 0x451ad0, `LanCreateGame` 0x452040, `LanRefreshGameList` 0x4523b0,
`LanQueryAddress` 0x452480, `LanCloseGameList` 0x4524d0, `LanOpenGameList` 0x452510,
`cbLanGameList` 0x4525d0, `ComeFromLan()` 0x452710. Their arguments are not typed; the ones read
take a pointer to a `BriefingRoom*`.

### Row 20: the statics renamed to the `g_` scheme (the user's decision 2026-12-18)

These replace the `s_` names above: `g_strSkbUserLine1` 0x5e2190, `g_strSkbUserLine2` 0x5e2260,
`g_strSkbMsgPlayer` 0x5e20c0, `g_pSkbUserLine1Node` 0x559ca4, `g_pSkbUserLine2Node` 0x559ca8,
`g_pSkbMsgPlayerNode` 0x559ca0, `g_bSkbMsgPlayerActive` 0x559c8c, `g_iSkbInsertLine` 0x559c98,
`g_iSkbInsertPt` 0x559c9c (SOCOM 1's own name for the insert point), `g_iSkbKanaMode` 0x559c94,
`g_iSkbPending` 0x559c90. The `str` prefix for a `CRenderableString` is the coordinator's choice;
SOCOM 1's keyboard code shows `f`, `i`, `e`, `p`, `b`, `bmp` and `arr`.

## Row 22: 0x4ed770-0x4effc0, between main.cpp and ordersmenu_item.cpp (2026-12-18; listed, nothing read or decided)

45 new functions, 10416 bytes: the front part of SOCOM 2's command menu, the rewrite of SOCOM
1's orders menu (`OrdersMenu`, `C2DOrderItem` and orders.cpp are gone). Everything here is from
the checker's rows; the coordinator has read no body yet.

- 0x4ed770-0x4ee930 (31): command callbacks, each used only by the table builder 0x4f29a0 (in
  the next run): actions (music mood, unit responses, compliment, the reticule's node action,
  confirm command, taunt and team messages), votes, mute, radio, teammate pick, and the label
  functions beside them ("VOTE RETAIN", "MUTE ON", "RADIO OFF", the custom messages).
- 0x4ee9b0-0x4eec30 (4): menu navigation (step back, step into an item, set and clear the
  current-item word 0x559fd8 that the callbacks read).
- 0x4eec40-0x4eedc0 (3): the command cache (find a record by name, destructor, add a 0x70-byte
  record); the caches "mpCache" 0x608050 and "spCache" 0x6080b0 are built by the initialiser
  0x552ad0.
- 0x4eef50-0x4efcb0 (6): menu drawing (a column of items, the explanation box, the redraw by
  menu state).
- 0x4effa0: element constructor of the eight slots 0x606b50 that the initialiser 0x5528e0
  builds; 0x4effc0: an item's recursive availability test.

The run is one of three pieces of the same feature: ordersmenu_item.cpp 0x4f0130-0x4f0a30 (named
by its string) follows it, and the next run 0x4f0c00-0x4f5560 has the item constructor, the
table builder 0x4f29a0 and the menu object (constructor 0x4f5380, destructor 0x4f5560, global
0x606ca0). The initialisers after hud_scorepopup's, in order: 0x552780, 0x5527e0, 0x552840,
0x552890 (iostream or CSTable only), **0x5528e0** (the slots and the data 0x606b10-0x606b50),
0x552990, 0x5529e0, 0x552a30, 0x552a80 (CSTable only), **0x552ad0** (the menu global and the two
caches), then the ammo display and the info box. So at least nine units lie between the reboot
code and the ammo display, most of them with nothing but a CSTable, and the boundaries inside
the three pieces are open: the checker has 0x5528e0's file as 0x4ee9b0-0x4f4700, which would run
across ordersmenu_item.cpp, and the cache destructor 0x4eed00 lies in that range though the
later initialiser registers it.

### Row 22: the 31 callbacks 0x4ed770-0x4ee930 read (2026-12-18; nothing decided)

All 31 bodies read by the coordinator (0x4ee110 and 0x4ee920 from the disassembly rows; Ghidra
has no function there), and the 58 calls of the record adder 0x4eedc0 in the builder 0x4f29a0
listed with their arguments (scratch `build/apache-proto/cleanup/cmdtable.py`). A record is
(cache, name, execute callback, its argument, second callback, its argument). Both callbacks are
called as (CZSealBody* seal, int arg). The second one answers "is the item unavailable": it
returns 1 to hide the item and 0 to show it, and several of them also write the item's label.

The words the callbacks share (small data): the current item 0x559fd8 (label string at +0x600,
node action at +0x73c, timer flag +0x738), the chosen team byte 0x559fdc, the chosen command
byte 0x559fe0, the chosen player 0x559fe4, the vote-all toggle 0x559fe8.

Single player, "spCache" 0x6080b0:

| Record name | Execute | Second | What the bodies do |
| --- | --- | --- | --- |
| six names from 0x2c9940 (team bytes at gp-0x6bc8) | 0x4ee920 | 0x4ee930 | execute stores the team byte in 0x559fdc; the test wants that team's unit (GetUnitByTeam) and the seal's bit of +0xdd, and stores the team too |
| `INTIMIDATE` | 0x4ee4f0 | 0x4ee540 | virtual +0x24 of the seal's +0xc0 object with (1.0f, 5, 1); the test wants a seal in range (0x2a8cd0, radius 0x1b0810(1)) |
| the 23 names of CSealCtrl::GetCommandName | 0x4ee6f0 | 0x4ee7b0 | stores the command in 0x559fe0; a command without a sub-choice (0x2c9b80 false) is given to the unit at once (0x31fb20, then its virtual +8); the test asks the unit's virtual +0xc and for command 1 writes the node action's text on the item |
| 44 names from 0x2ca640 (1 to 44) | 0x4ee5a0 | 0x4ee650 | the sub-choice: gives the stored command with this argument to the unit; the test asks the unit's virtual +0xc |
| `NICE ONE` | 0x4ed870 | - | message "COMPLIMENT" (C2DMessage_Q::Add_Message) and unit response 0x46 |
| `WHASSUP` | 0x4ed7e0 | - | unit response 0x47 |
| `REPORT STATUS` | 0x4ed7b0 | - | 0x31fc20 for the player's unit |
| `CUE SCARY MUSIC` | 0x4ed770 | - | plays "MUS_ALG_MOOD_6" |
| `SAY AGAIN` | 0x4ed820 | - | virtual +0xc of the object 0x34b3f0 returns (repeats the last speech, by the name) |

Multiplayer, "mpCache" 0x608050:

| Record name | Execute | Second | What the bodies do |
| --- | --- | --- | --- |
| `NODEACTION ROOT`, `TAUNTS`, `RADIO` | - | 0x4ee0a0 | shown when the seal's bit of +0xdd is set, or when 0x5d8cf1 is set and 0x239dd0 is true |
| `NODEACTION 01` to `08` | 0x4ed9c0 | 0x4ed8d0 | the item's node action (+0x73c): the test wants CanPerformAction, the team mask and 0x22ce60; execute calls CNodeAction::ExecuteAction and stores the action's +0x10 in the seal's +0x558 |
| `TACTICAL ORDERS`, `MESSAGES` | 0x4ee920 | 0x4ee930 | as the single-player team records, with 0x1f |
| `MP HOLD FIRE`, `MP FIRE AT WILL`, `MP CLEAR AREA`, `MP COVER ME`, `MP DEFUSE BOMB`, `MP PROTECT`, `MP POINT`, `CUSTOM MSG 1` to `5`, `CUSTOM TAUNT 01` to `05` | 0x4ee3f0 | 0x4ee270 | execute sends the message number (SendMessageMessage, 0x31d1a0) and starts the item's 5-second timer; the test hides `MP DEFUSE BOMB` and `MP PROTECT` by the game type byte (0x5845a8 +0x109) and labels the custom ones with the player's own text or "<NONE>" |
| `CHARACTER TAUNT` | 0x4ee1b0 | - | sends one of seven taunts at random (0x3a + rand % 7) and starts the timer |
| `RADIO ONOFF` | 0x4ee110 | 0x4ee120 | execute is empty (returns 0); the second writes "RADIO ON" / "RADIO OFF" from 0x3932f0 |
| `TEAM`, `OFFENSE`, `DEFENSE` | 0x4ee170 | - | 0x239a70 with 0, 2, 1 when 0x5d8cf1 is set (the active voice channel, by the names) |
| `ACTIVE CHANNEL`, `TEAMMATES`, `SPECTATORS` | - | - | headings only |
| `PLAYER 1` to `8` | 0x4ede40 | 0x4edf70 | both find the n-th other seal of the player's team in the list 0x583764 and keep it in 0x559fe4; the second writes its name (+0x14) on the item |
| `VOTE RETAIN:REMOVE` | 0x4edc70 | 0x4edcf0 | flips the chosen player's vote (0x23a770 / 0x23a7c0) and sends it; label "VOTE RETAIN" / "VOTE REMOVE" |
| `MUTE ON:OFF` | 0x4edd60 | 0x4eddc0 | flips the chosen player's mute (0x393300 / 0x393330); label "MUTE ON" / "MUTE OFF" |
| `VOTE ALL ON:OFF` | 0x4eda50 | 0x4edb60 | flips 0x559fe8 and sets every spectator's vote to it; label "VOTE ALL RETAIN" / "VOTE ALL REMOVE" |

Corrections to the checker's rows: 0x4ee120 writes "RADIO ON" as well as "RADIO OFF"; 0x4eda50
and 0x4edb60 walk the seals for which 0x239e00 is true (the same test `PLAYER n` uses to skip a
seal), so "spectator" is the record names' word, not a reading of 0x239e00. Not read: 0x239e00,
0x239dd0, 0x2c9b80, 0x2c9940, 0x2ca640 and the unit's two virtuals.

### Row 22: the record adder 0x4eedc0 (reading accepted by the user 2026-12-18)

The cache names "mpCache" (0x548ef0, cache 0x608050) and "spCache" (0x548ef8, cache 0x6080b0)
are strings the initialiser 0x552ad0 copies into the caches at +12 (checked against the image);
"sp" and "mp" as single player and multiplayer is read from the contents. The names are lookup
keys only: 0x4f4ff0 finds a record by name in the active cache (pointer 0x6073f0) and hands it
to the item maker 0x4f4d10. Nothing of them goes on the wire: SendMessageMessage 0x232870 sends
six bytes (sender id, target -1/-2/-3, message number, each 16 bits).

Accepted names, all invented (nothing on the user's lists): record **`CommandRecord`** (0x70
bytes: `m_name[0x60]` +0, `m_execute` +0x60, `m_test` +0x64, `m_execute_arg` +0x68, `m_test_arg`
+0x6c; both callbacks `int (*)(CZSealBody* seal, int arg)`, the test returning 1 to hide the
item; its inlined constructor sets the name "No Cache Name" and zeroes the rest), cache
**`CommandCache`** (`std::vector<CommandRecord*> m_records` +0, `m_name` +0xc), and
**`CommandCache::Add(const char* name, execute, int executeArg, test, int testArg)`** 0x4eedc0
returning `CommandRecord*`. It refuses a name of 0x60 characters or more; a name already present
(strcasecmp, the find 0x4eec40 inlined) adds nothing and returns NULL; else it news the record,
fills it and appends it (the vector's insert at end, count 1). Open: member function or free
function with the cache first; whether "No Cache Name" is also the cache's own default.

Checked afterwards and accepted by the user (2026-12-18):

- "No Cache Name" 0x5485e8 has one user in the image, the adder; it is the record's default
  only. The caches get their names from the initialiser, so the cache's constructor is inline
  and takes the name.
- 0x4eed00 is **`CommandCache::~CommandCache()`**, out of line, with the compiler's delete flag
  as second argument: it deletes the records from the back of the vector, frees the vector's
  storage and deletes the object when the flag is positive. So the cache is a class; whether
  `Add` is a member or a free function with the cache first still cannot be told from the code.
- Alignment 4 for both classes by their members (words, pointers and characters only). The
  placement proves nothing: every global and every registration node lies on a 16-byte boundary
  (the buddy lists, 12-byte vectors, do too, each with 4 bytes of padding).
- Size of the cache: rounded up to 16 it is 0x50, so 0x41 to 0x50 bytes, and the name buffer
  0x35 to 0x44. `char m_name[0x40]` (size 0x4c) is a guess inside that range; nothing read
  indexes the buffer's end, and no cache is allocated with `new`.
- Only the initialiser 0x552ad0, the builder 0x4f29a0 and the menu set-up 0x4f1160 (not read)
  address the caches.

**Members (the user's decision 2026-12-18):** `Add` and the find function stay members,
`CommandCache::Add` 0x4eedc0 and **`CommandCache::Find(const char* name)`** 0x4eec40 (returns
the record or NULL; strcasecmp over `m_records`). A guess that the code cannot prove; the hints:
the destructor lies between the two in the code order (find, destructor, `Add`); neither tests
the cache pointer for NULL though both test the name; the cache is always the first argument;
the class has an out-of-line destructor and an inline constructor.

### Rows 22 and 23: the boundaries, evidence (2026-12-18; nothing decided)

Scratch `build/apache-proto/cleanup/datarefs.py` lists, for the read-only data 0x548400-0x548f40,
the small data 0x559fb0-0x55a030 and the bss 0x606980-0x606cb0, the functions that address each
word. All three follow the code order, so they bound the units.

Read-only data in order: shutdown's strings (0x4ed480, 0x4ed530); "cdrom0:\SCUS_973.68;1" and
"host0:" used by both CRebootState::Init 0x4ed5d0 and Reboot 0x4ed6e0, then "RebootState";
0x548510-0x5485b0 the callbacks' strings (0x4ed770-0x4ee270); 0x5485e8 "No Cache Name" (Add);
0x548600 the jump table of the redraw 0x4efcb0; 0x548620 "ordersmenu_item.cpp" (0x4f0690,
0x4f0a30); 0x548638 ".TCM_SLIDE", ".TCM_SELECT" (0x4f0f10); 0x548658-0x548e80 the command names
and help texts, one pool shared by the set-up 0x4f1160 and the table builder 0x4f29a0; 0x548e90
the jump table of 0x4f43e0; 0x548eb0 a second "NODEACTION ROOT" (0x4f4530), "No Cache Available"
(0x4f4c90, 0x4f50c0, 0x4f5380), a second "TCM.tif" and "TCMarrow.tif" (0x4f4d10), "mpCache" and
"spCache" (initialiser 0x552ad0); then the ammo display's "%d/%d".

Small data in order: 0x559fc8/cc (initialiser 0x552780), 0x559fd0/d4 (0x5527e0); 0x559fd8-fe8
the callbacks' five words (0x559fd8 also set by 0x4eec20 / 0x4eec30); 0x559fec/ff0 the drawing
scales (0x4ef7d0, 0x4efcb0, set by 0x5528e0), 0x559ff4 (0x4efcb0), 0x559ff8 (0x4eef50);
0x559ffc-0x55a008 (0x4f3600, 0x4f3d70); 0x55a00c-0x55a018 (0x4f4700); then the ammo display.

Bss in order: 0x606990 (shutdown), the blocks of 0x5527e0, 0x552840, 0x552890; 0x606b10 the
CSTable of 0x5528e0, 0x606b40-0x606b4c the box floats (0x4ef970, 0x4efb60, 0x4eeac0), 0x606b50
the eight slots (0x4ee9b0, 0x4eeac0, 0x4eef50, 0x4efcb0 and from the menu 0x4f3730, 0x4f3840,
0x4f4700), 0x606b90-98 (0x4eef50); the CSTables of 0x552990, 0x5529e0, 0x552a30, 0x552a80; then
0x552ad0's CSTable and the menu global 0x606ca0.

What follows firmly:

- A duplicated string proves a unit boundary (one unit pools its strings: 0x4f1160 and 0x4f29a0
  share theirs): "NODEACTION ROOT" and "TCM.tif" exist twice, so the set-up and table builder
  0x4f1160-0x4f29a0 are a different unit from 0x4f4530-0x4f5560, which shares its strings with
  the initialiser 0x552ad0.
- "ordersmenu_item.cpp" lies between the drawing's jump table and the sound strings, so the item
  unit lies between the drawing and the sound set, as the code does.
- The initialiser 0x5528e0 belongs to the drawing code (its floats, slots and scales), and the
  element constructor 0x4effa0 it uses ends that unit.
- So the checker's single file 0x4ee9b0-0x4f4700 is refuted: it would cross ordersmenu_item.cpp
  and the duplicated-string boundary.
- The same test says Reboot 0x4ed6e0 shares CRebootState::Init's strings, so by this build it is
  in st_reboot's unit, against its present owner main.cpp (SOCOM 1 symbol). Not this row's
  question; noted.

The pooling premise tested on SOCOM 1's release (2026-12-18): there "cdrom0:\SCUS_971.34;1" with
"host0:./ftsd0.elf" exists three times, once for Reboot (main.cpp, at the start of the code),
once for st_shutdown and once for st_reboot, so units do not share strings and each keeps its
own copy. In SOCOM 2 Reboot moved from the start of the code to 0x4ed6e0, directly after
CRebootState's functions, and its own copy of the strings is gone: it uses CRebootState::Init's.
So the premise holds, and Reboot is in st_reboot's unit in this build.

(The paragraph below was written before the earlier analysis in unowned-c.md and the user's fact
of 2026-12-15 were reread; the decision after it supersedes it.)

What stays open: how many units each piece is. Seven initialisers follow st_reboot's (0x552840,
0x552890, **0x5528e0**, 0x552990, 0x5529e0, 0x552a30, 0x552a80, **0x552ad0** is the eighth), six
of them a CSTable only, which every unit including some header gets; a unit without that header
has none, so the count bounds nothing exactly. Soft splits with no proof either way: callbacks
from navigation, cache and drawing (0x4ee9b0 or 0x4eec40; one or two CSTable-only initialisers
stand before 0x5528e0); the item constructor 0x4f0c00 (after the item destructor 0x4f0a30, the
last function citing the file); the sound set 0x4f0e30-0x4f0f70 from the set-up; the menu's
input half 0x4f3400-0x4f4520 from 0x4f4530-0x4f5560 (their small data are two groups).

### Rows 22 and 23: decided, eight files under hud (the user's decision 2026-12-18)

The user recalled the fact of 2026-12-15: Fireteam Bravo 1 names a TCM file
`hud/hmod_tcm_menu.cpp`, and "It may not be named hmod, but tcm_*.cpp may be considered". The
coordinator had not reread it, nor the earlier analysis in unowned-c.md ("Open questions" 1 to
8), and had proposed four `ordersmenu_*` files. With Reboot in st_reboot's unit (initialiser
0x5527e0), the eight initialisers 0x552840 to 0x552ad0 match the eight pieces one to one, in
order, which supports the splits the coordinator had called soft.

Decision: eight files, all under `src/Apps/FTS/hud/` (callers CHUD::Init, Tick, ~CHUD,
ReInit_Init and ReInit_Uninit; a 2D overlay; HUD neighbours; FTB1's directory), and
`ordersmenu_item.cpp` moves there from `src/Apps/FTS/game/` (its 22 settled rows changed; that
placement was a guess after SOCOM 1's `game/orders.cpp`). The seven `tcm_*` names are invented
after the user's hint (`tcm_actions`, `tcm_cache`, `tcm_draw`, `tcm_setup` from unowned-c.md;
`tcm_sound`, `tcm_input`, `tcm_menu` the coordinator's). Firm: the drawing unit with 0x5528e0,
the item file's position, the set-up unit apart from the menu (duplicated strings), the menu
with 0x552ad0. By count and order only: the callbacks, cache, sound and input units and the
initialisers given to them and to the item file. The state setter 0x4f4520 lies on the cut
between input and menu; it is put with the input. Reboot's owner is not changed here.

Correction: the callbacks 0x4ed770-0x4ee930 are 30 functions, not 31 as the sections above say
(counted from the map after the decision: tcm_actions.cpp has 30 callbacks, 4 navigation
functions and its initialiser). The map's counts per file, initialisers included:
tcm_actions 35, tcm_cache 4, tcm_draw 8, ordersmenu_item 25, tcm_sound 5, tcm_setup 4,
tcm_input 13, tcm_menu 15; 109 rows, 87 of them newly placed.

### Reboot 0x4ed6e0: where it lies (2026-12-18; owner not decided)

Reboot is the last function of st_reboot's unit: 0x4ed5b0-0x4ed660 are CRebootState's four
functions, Reboot follows at 0x4ed6e0, tcm_actions.cpp starts at 0x4ed770. main.cpp's other
code is at 0x1801e0-0x181a00 (COurGame, main, the state destructors) and 0x4fee50-0x4ff2b0
(_zmalloc), nowhere near. Evidence for the unit: Reboot and CRebootState::Init 0x4ed5d0 are the
same code instruction for instruction (zSysShutdown, sceCdInit(5), sceSifExitCmd, LoadExecPS2 of
"cdrom0:\SCUS_973.68;1" or of "host0:" plus the path at gp-0x6058) except the argument array
(0x5132d0 for Reboot, 0x5132e0 for Init) and Init's return of 1, and both use the one copy of
the two strings at 0x5484e0 / 0x5484f8; st_shutdown keeps its own "host0:" (0x548438). The
argument arrays lie in the order shutdown 0x5132c0, Reboot 0x5132d0, Init 0x5132e0, the reverse
of the code order of the last two, which two separate units could not give.

**Decided (the user, 2026-12-18):** Reboot's owner is `src/Apps/FTS/state/st_reboot.cpp`, no
longer main.cpp.

```tsv
0x4ed770-0x4eec30	-	the user's decision 2026-12-18: the command callbacks and the menu navigation (their five small-data words 0x559fd8-0x559fe8) are tcm_actions.cpp; boundary to the cache by the initialiser count only	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_actions.cpp	guess
0x552840-0x552840	-	CSTable-only initialiser given to tcm_actions.cpp by order (first after st_reboot's 0x5527e0)	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_actions.cpp	guess
0x4eec40-0x4eedc0	-	the user's decision 2026-12-18: CommandCache (Find, destructor, Add) is tcm_cache.cpp; an own unit by the initialiser count only	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_cache.cpp	guess
0x552890-0x552890	-	CSTable-only initialiser given to tcm_cache.cpp by order	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_cache.cpp	guess
0x4eef50-0x4effa0	-	the user's decision 2026-12-18: the menu drawing and the slot element constructor are tcm_draw.cpp, the unit of the initialiser 0x5528e0 (its floats, slots and scales)	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_draw.cpp	guess
0x5528e0-0x5528e0	-	static initialiser of tcm_draw.cpp: CSTable 0x606b10, the box floats 0x606b40-0x606b4c, the eight slots 0x606b50 (element constructor 0x4effa0), the scales 0x559fec / 0x559ff0	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_draw.cpp	guess
0x4effc0-0x4effc0	-	the user's decision 2026-12-18: the item's availability test starts ordersmenu_item.cpp (an item method directly after the function that ends the drawing unit)	coordinator	2026-12-18	src/Apps/FTS/hud/ordersmenu_item.cpp	guess
0x4f0c00-0x4f0c00	-	the user's decision 2026-12-18: the item constructor ends ordersmenu_item.cpp (it follows the item destructor; this code writes constructors last: sound set, menu, cache)	coordinator	2026-12-18	src/Apps/FTS/hud/ordersmenu_item.cpp	guess
0x552990-0x552990	-	CSTable-only initialiser given to ordersmenu_item.cpp by order (first after tcm_draw.cpp's)	coordinator	2026-12-18	src/Apps/FTS/hud/ordersmenu_item.cpp	guess
0x4f0e30-0x4f0f70	-	the user's decision 2026-12-18: the menu sound set (".TCM_SLIDE", ".TCM_SELECT") is tcm_sound.cpp; an own unit by the initialiser count only	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_sound.cpp	guess
0x5529e0-0x5529e0	-	CSTable-only initialiser given to tcm_sound.cpp by order	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_sound.cpp	guess
0x4f0f90-0x4f29a0	-	the user's decision 2026-12-18: the menu set-up and the command table builder (one string pool, 0x548658-0x548e80) are tcm_setup.cpp; a different unit from the menu by the duplicated strings "NODEACTION ROOT" and "TCM.tif"	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_setup.cpp	guess
0x552a30-0x552a30	-	CSTable-only initialiser given to tcm_setup.cpp by order	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_setup.cpp	guess
0x4f3400-0x4f4520	-	the user's decision 2026-12-18: the menu's input half (voice command, pad shortcuts, open, close, highlight, per-frame input; small data 0x559ffc-0x55a008) is tcm_input.cpp; an own unit by the initialiser count and the small-data groups; the setter 0x4f4520 on the cut is put here	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_input.cpp	guess
0x552a80-0x552a80	-	CSTable-only initialiser given to tcm_input.cpp by order	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_input.cpp	guess
0x4f4530-0x4f5560	-	the user's decision 2026-12-18: the menu (node-action items, update and draw, path, cache choice, item building, constructor and destructor of the global 0x606ca0) is tcm_menu.cpp; shares its strings with the initialiser 0x552ad0	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_menu.cpp	guess
0x552ad0-0x552ad0	-	static initialiser of tcm_menu.cpp: CSTable 0x606c70, the menu global 0x606ca0 and the caches "mpCache" 0x608050 and "spCache" 0x6080b0	coordinator	2026-12-18	src/Apps/FTS/hud/tcm_menu.cpp	guess
```

### "TCM" is the assets' word since SOCOM 1 (2026-12-18; the user's doubt, checked)

The user: "what if we're not dealing with TCM yet, but `OrdersMenu` still?" Checked in both
images. SOCOM 1's release already holds "TCM", "TCM.tif", "TCMArrow.tif" and "TCM_ECHO", and its
code for them is the class `OrdersMenu` in `game/orders.cpp` (debug data of the prototype). So
"TCM" names the textures, sounds and data tags, not the code, and was there before any `tcm`
source file. SOCOM 2's image has the same kind of words (".TCM_SLIDE", ".TCM_SELECT", "TCM.tif",
"TCMarrow.tif", "TCM_ECHO", "tcm::nodeaction_root") and one code-side name,
"ordersmenu_item.cpp". Nothing in this build says the code was renamed to `tcm`; Fireteam
Bravo 1's `hud/hmod_tcm_menu.cpp` is a later game. The seven `tcm_*` file names and the `hud`
directory were decided before this check; whether they change is the user's decision.

### The command menu: the functions that need names (2026-12-18; proposed, nothing decided)

92 functions (the 101 code functions less CommandCache's three and six library vector copies; the
coordinator had said 105). Class names proposed: `OrdersMenu` (SOCOM 1's class; the file name
ordersmenu_item.cpp implies it lives on) and `OrdersMenuItem`; `TcmSounds` and `TcmSlot` invented.
Only the 30 callbacks are read; every other name is formed from the checker's row.

**tcm_actions.cpp, callbacks (read; free functions, `tcm` prefix after hud_scorepopup's `hud...`; `Do` = execute, `Check` = the hide test)**

| # | Address | What it does | Proposed |
| --- | --- | --- | --- |
| 1 | 0x4ed770 | CUE SCARY MUSIC: plays MUS_ALG_MOOD_6 | `tcmDoCueScaryMusic` |
| 2 | 0x4ed7b0 | REPORT STATUS: the player's unit reports | `tcmDoReportStatus` |
| 3 | 0x4ed7e0 | WHASSUP: unit response 0x47 | `tcmDoWhassup` |
| 4 | 0x4ed820 | SAY AGAIN: virtual +0xc of a sound object | `tcmDoSayAgain` |
| 5 | 0x4ed870 | NICE ONE: "COMPLIMENT" message, unit response 0x46 | `tcmDoNiceOne` |
| 6 | 0x4ed8d0 | NODEACTION n: hide unless the seal can perform the item's action | `tcmCheckNodeAction` |
| 7 | 0x4ed9c0 | NODEACTION n: executes the item's node action | `tcmDoNodeAction` |
| 8 | 0x4eda50 | VOTE ALL: flips the toggle, sets every matching seal's vote | `tcmDoVoteAll` |
| 9 | 0x4edb60 | VOTE ALL: label RETAIN / REMOVE | `tcmCheckVoteAll` |
| 10 | 0x4edc70 | VOTE: flips the chosen player's vote, sends it | `tcmDoVote` |
| 11 | 0x4edcf0 | VOTE: label RETAIN / REMOVE | `tcmCheckVote` |
| 12 | 0x4edd60 | MUTE: flips the chosen player's mute | `tcmDoMute` |
| 13 | 0x4eddc0 | MUTE: label ON / OFF | `tcmCheckMute` |
| 14 | 0x4ede40 | PLAYER n: keeps the n-th teammate as the chosen player | `tcmDoSelectPlayer` |
| 15 | 0x4edf70 | PLAYER n: the same search, writes the name on the item | `tcmCheckPlayer` |
| 16 | 0x4ee0a0 | NODEACTION ROOT, TAUNTS, RADIO: shared hide test | `tcmCheckOnline` |
| 17 | 0x4ee110 | RADIO ONOFF: empty, returns 0 | `tcmDoRadioOnOff` |
| 18 | 0x4ee120 | RADIO ONOFF: label ON / OFF | `tcmCheckRadioOnOff` |
| 19 | 0x4ee170 | TEAM, OFFENSE, DEFENSE: sets the channel (0, 2, 1) | `tcmDoSetChannel` |
| 20 | 0x4ee1b0 | CHARACTER TAUNT: sends one of seven at random, starts the timer | `tcmDoCharacterTaunt` |
| 21 | 0x4ee270 | MP orders, CUSTOM MSG, CUSTOM TAUNT: hide by game type, label custom text | `tcmCheckMessage` |
| 22 | 0x4ee3f0 | MP orders, CUSTOM MSG, CUSTOM TAUNT: sends the message number, starts the timer | `tcmDoSendMessage` |
| 23 | 0x4ee4f0 | INTIMIDATE: virtual +0x24 of the seal's controller | `tcmDoIntimidate` |
| 24 | 0x4ee540 | INTIMIDATE: hide unless a seal is in range | `tcmCheckIntimidate` |
| 25 | 0x4ee5a0 | sub-choice: gives the stored command with this argument to the unit | `tcmDoCommandArg` |
| 26 | 0x4ee650 | sub-choice: asks the unit whether it can | `tcmCheckCommandArg` |
| 27 | 0x4ee6f0 | command: stores it, gives it at once when it has no sub-choice | `tcmDoCommand` |
| 28 | 0x4ee7b0 | command: asks the unit; command 1 gets the node action's text | `tcmCheckCommand` |
| 29 | 0x4ee920 | team: stores the team byte | `tcmDoSelectTeam` |
| 30 | 0x4ee930 | team: hide unless that team's unit exists | `tcmCheckTeam` |

**tcm_actions.cpp, navigation (not read; from the checker's rows)**

| # | Address | What it does | Proposed |
| --- | --- | --- | --- |
| 31 | 0x4ee9b0 | steps back one level (children off, greys the item, pops the path) | `tcmStepBack` |
| 32 | 0x4eeac0 | steps into an item (pushes its index, children on, sound) | `tcmStepInto` |
| 33 | 0x4eec20 | clears the current-item word 0x559fd8 | `tcmClearCurrentItem` |
| 34 | 0x4eec30 | sets the current-item word 0x559fd8 | `tcmSetCurrentItem` |

**tcm_draw.cpp (not read)**

| # | Address | What it does | Proposed |
| --- | --- | --- | --- |
| 35 | 0x4eef50 | lays out one column of items (1940 bytes) | `tcmDrawColumn` |
| 36 | 0x4ef6f0 | a column for the item at a depth | `tcmDrawColumnAtDepth` |
| 37 | 0x4ef7d0 | a column with the scales 0x559fec / 0x559ff0 | `tcmDrawScaledColumn` |
| 38 | 0x4ef970 | the explanation box from the floats 0x606b40-0x606b4c | `tcmDrawHelpBox` |
| 39 | 0x4efb60 | fades the box, then draws it | `tcmFadeHelpBox` |
| 40 | 0x4efcb0 | redraws by menu state (jump table) | `tcmRefreshDisplay` (SOCOM 1: OrdersMenu::RefreshDisplay) |
| 41 | 0x4effa0 | element constructor of the eight slots {1.0f, 0} | `TcmSlot::TcmSlot()` |

**ordersmenu_item.cpp, class `OrdersMenuItem` (not read; 6 library vector copies 0x4f0360, 0x4f0380, 0x4f0390, 0x4f03a0, 0x4f03b0, 0x4f03c0 need no name)**

| # | Address | What it does | Proposed |
| --- | --- | --- | --- |
| 42 | 0x4effc0 | recursive availability test (calls the record's test, result in +0x730) | `UpdateAvailable` |
| 43 | 0x4f0130 | switches a three-level item tree off | `HideChildren` |
| 44 | 0x4f0370 | returns the item's C2D group (+0x14) | `GetGroup` |
| 45 | 0x4f03d0 | collects the children with a given label, optionally recursive | `FindChildren` |
| 46 | 0x4f0510 | adds a child | `AddChild` |
| 47 | 0x4f0560 | deletes all children | `DeleteChildren` |
| 48 | 0x4f05c0 | removes a child | `RemoveChild` |
| 49 | 0x4f0670 | sets the text of the string at +0x698 | `SetDescription` |
| 50 | 0x4f0690 | sets the name at +0x694 (pooled strdup) | `SetName` |
| 51 | 0x4f0710 | sets the label string at +0x600, cut to a length | `SetLabel` |
| 52 | 0x4f07d0 | stores the command record at +0x10 | `SetCommand` |
| 53 | 0x4f07e0 | raises the timer +0x734, clears +0x738 | `StartTimer` |
| 54 | 0x4f0800 | recursive timer count-down | `TickTimers` |
| 55 | 0x4f0a00 | "no children" test (same body as 0x4f0a20) | `IsLeaf` |
| 56 | 0x4f0a10 | timer-running test (+0x738 == 0) | `IsTimerRunning` |
| 57 | 0x4f0a20 | "no children" test | `HasNoChildren` |
| 58 | 0x4f0a30 | destructor (cites the file, line 61) | `~OrdersMenuItem` |
| 59 | 0x4f0c00 | constructor (0x740 bytes) | `OrdersMenuItem` |

**tcm_sound.cpp, class `TcmSounds` (16 bytes at the menu's +0xda8; not read)**

| # | Address | What it does | Proposed |
| --- | --- | --- | --- |
| 60 | 0x4f0e30 | plays the slide (0) or select (1, 2) sound | `Play` |
| 61 | 0x4f0ef0 | reset | `Reset` |
| 62 | 0x4f0f10 | loads ".TCM_SLIDE" and ".TCM_SELECT" | `Load` |
| 63 | 0x4f0f70 | constructor | `TcmSounds` |

**tcm_setup.cpp (not read)**

| # | Address | What it does | Proposed |
| --- | --- | --- | --- |
| 64 | 0x4f0f90 | adds the unit-command items | `tcmAddUnitCommands` |
| 65 | 0x4f1160 | builds the item tree from the command names (caller CHUD::Init; 6196 bytes) | `tcmSetup` |
| 66 | 0x4f29a0 | builds the command records in the two caches | `tcmBuildCommandTables` |

**tcm_input.cpp, class `OrdersMenu` (not read)**

| # | Address | What it does | Proposed |
| --- | --- | --- | --- |
| 67 | 0x4f3400 | acts on a recognised voice command (caller cbrecoResult) | `OnRecoCmd` (SOCOM 1's name, same call place) |
| 68 | 0x4f3600 | pad shortcuts | `HandleShortcuts` |
| 69 | 0x4f3730 | closes the menu | `Disable` (SOCOM 1's name) |
| 70 | 0x4f3840 | opens the menu | `Enable` (SOCOM 1's name) |
| 71 | 0x4f3950 | back to the root, sound, redraw | `GoToRoot` |
| 72 | 0x4f3ac0 | moves the highlight | `MoveHighlight` |
| 73 | 0x4f3b40 | previous selectable sibling | `PrevSelectable` |
| 74 | 0x4f3c50 | next selectable sibling | `NextSelectable` |
| 75 | 0x4f3d70 | input while closed | `HandlePadClosed` |
| 76 | 0x4f4100 | input while open | `HandlePadOpen` |
| 77 | 0x4f43e0 | per-frame input by state (caller CHUD::Tick) | `HandlePad` (SOCOM 1's name) |
| 78 | 0x4f4520 | sets the state byte +0x740 | `SetState` |

**tcm_menu.cpp, class `OrdersMenu` (not read)**

| # | Address | What it does | Proposed |
| --- | --- | --- | --- |
| 79 | 0x4f4530 | builds the node-action items under "NODEACTION ROOT" | `BuildNodeActionItems` |
| 80 | 0x4f4700 | per-frame update and draw (caller CHUD::Tick) | `Tick` (SOCOM 1's name) |
| 81 | 0x4f4a40 | clamps the float at +0xda4 | `ClampScroll` |
| 82 | 0x4f4a90 | the item at a depth of the path | `GetItemAtDepth` |
| 83 | 0x4f4b10 | the item at the end of the path | `GetCurrentItem` |
| 84 | 0x4f4c90 | sets the current cache (+0x750) and its name | `SetCache` |
| 85 | 0x4f4d10 | adds an item under every item with a given label | `AddItem` |
| 86 | 0x4f4ff0 | adds the item of a named command from the current cache | `AddCommandItem` |
| 87 | 0x4f50c0 | clears itself (caller ~CHUD) | `Clear` |
| 88 | 0x4f5190 | puts its 2D objects back (caller CHUD::ReInit_Init) | `AddToDisplay` |
| 89 | 0x4f5300 | removes its 2D list (caller CHUD::ReInit_Uninit) | `RemoveFromDisplay` |
| 90 | 0x4f5340 | builds the command tables, reserves the path (caller CMission::Init) | `Init` |
| 91 | 0x4f5380 | constructor of the global 0x606ca0 | `OrdersMenu` |
| 92 | 0x4f5560 | destructor | `~OrdersMenu` |

### The command menu's files renamed to ordersmenu_* (the user's decision 2026-12-18)

After the check above the user decided: the seven invented files take the build's own stem,
and all eight stay under `src/Apps/FTS/hud/`. `tcm_actions.cpp` is `ordersmenu_actions.cpp`,
`tcm_cache.cpp` `ordersmenu_cache.cpp`, `tcm_draw.cpp` `ordersmenu_draw.cpp`, `tcm_sound.cpp`
`ordersmenu_sound.cpp`, `tcm_setup.cpp` `ordersmenu_setup.cpp`, `tcm_input.cpp`
`ordersmenu_input.cpp`, `tcm_menu.cpp` `ordersmenu.cpp`. The settled rows are changed (owner
cells and the file names in their basis texts); the tsv block and the name table above keep the
old names as written. The `tcm` prefix of the free functions proposed in the table has lost its
basis and is to be proposed anew.

### The orders menu: function names, decisions as they come (from 2026-12-18)

Read before naming: StepIn 0x4eeac0 is called as (seal, item) and returns 0 or 1 like an execute
callback (the default action of an item with children); StepOut 0x4ee9b0 takes the item and
works on its parent; both address the menu as the global 0x606ca0 and call its members on it,
so they are free functions. The drawing functions take the menu first and use its members:
`OrdersMenu` members in their own file. Prefixes ruled out by the user: `tcm` (the assets'
word), `cb` (SOCOM 1 uses it for replies of outside libraries only: 68 Medius, 29 speech, 2
reco), `Cmd` (zAnim's `CmdParse...` / `CmdTick...`). Proposed and open: `Exec<Name>` /
`Test<Name>` for the 30 callbacks; the class names `OrdersMenu` and `OrdersMenuItem`.

- 0x4ee9b0 **`StepOut(OrdersMenuItem* item)`** (the user's name; the coordinator had `StepBack`)
- 0x4eeac0 **`StepIn(CZSealBody* seal, OrdersMenuItem* item)`** (the user's name; `StepInto`)
- The 30 callbacks: the user, "We can prefix these with Act". Taken by the coordinator as `Act` in front
  of the proposed `Exec<Name>` / `Test<Name>` (an assumption; the other reading is `Act<Name>` alone):
  0x4ed770 `ActExecCueScaryMusic`, 0x4ed7b0 `ActExecReportStatus`, 0x4ed7e0 `ActExecWhassup`, 0x4ed820 `ActExecSayAgain`, 0x4ed870 `ActExecNiceOne`, 0x4ed8d0 `ActTestNodeAction`, 0x4ed9c0 `ActExecNodeAction`, 0x4eda50 `ActExecVoteAll`, 0x4edb60 `ActTestVoteAll`, 0x4edc70 `ActExecVote`, 0x4edcf0 `ActTestVote`, 0x4edd60 `ActExecMute`, 0x4eddc0 `ActTestMute`, 0x4ede40 `ActExecSelectPlayer`, 0x4edf70 `ActTestPlayer`, 0x4ee0a0 `ActTestOnline`, 0x4ee110 `ActExecRadioOnOff`, 0x4ee120 `ActTestRadioOnOff`, 0x4ee170 `ActExecSetChannel`, 0x4ee1b0 `ActExecCharacterTaunt`, 0x4ee270 `ActTestMessage`, 0x4ee3f0 `ActExecSendMessage`, 0x4ee4f0 `ActExecIntimidate`, 0x4ee540 `ActTestIntimidate`, 0x4ee5a0 `ActExecCommandArg`, 0x4ee650 `ActTestCommandArg`, 0x4ee6f0 `ActExecCommand`, 0x4ee7b0 `ActTestCommand`, 0x4ee920 `ActExecSelectTeam`, 0x4ee930 `ActTestTeam`.
  Signature of all: `(CZSealBody* seal, int arg)`. Not prefixed: StepOut, StepIn and the two setters.
- Accepted by the user: the class names **`OrdersMenu`** (SOCOM 1's class; the menu, global 0x606ca0) and
  **`OrdersMenuItem`** (from the file name; 0x740 bytes, no virtual table of its own, the 2D group a member at
  +0x14), and 0x4eec20 **`ClearCurrentItem()`**, 0x4eec30 **`SetCurrentItem(OrdersMenuItem* item)`** (free functions).
- Drawing read (0x4ef6f0, 0x4ef7d0, 0x4ef970, 0x4efb60, 0x4efcb0; 0x4eef50 by its calls only): all take the menu first.
  0x4efcb0(float dT) switches on the state byte +0x740: 0 opening (box fades in, column slides in, then state 1),
  1 / 5 / 6 open (box and column laid out), 2 / 3 closing (waits for the eight slots, then box out and column out;
  2 goes to 3, otherwise to 4 with the path count +0x748 reset and the root's children hidden), 4 closed (0x4ef6f0).
  It calls the item's 0x4f0130 on the menu itself, and the menu's constructor runs the item constructor on
  itself: `OrdersMenu` derives from `OrdersMenuItem` (the root item, 0x740 bytes; the menu's own members from +0x740).
  A slot (8 bytes) is a direction +0 (1.0 or -1.0) and a progress +4 (0 = at rest).
- Accepted by the user (ordersmenu_draw.cpp, `OrdersMenu` members): 0x4eef50 `LayoutColumn`, 0x4ef6f0
  `ResetColumn(OrdersMenuItem*)`, 0x4ef7d0 `SlideColumn(float dT, OrdersMenuItem*, bool out)`, 0x4ef970
  `LayoutHelpBox(OrdersMenuItem*)`, 0x4efb60 `FadeHelpBox(float dT, OrdersMenuItem*, bool in)`, 0x4efcb0
  `RefreshDisplay(float dT)` (SOCOM 1's name, by role), 0x4effa0 `ColumnAnim::ColumnAnim()` (struct `ColumnAnim`).
- Accepted by the user 2026-12-19 (ordersmenu_item.cpp, `OrdersMenuItem` members; 0x4f0130, 0x4f0560 and 0x4f0a30
  not read): 0x4effc0 `UpdateHidden(bool recurse)`, 0x4f0130 `HideChildren()`, 0x4f0370 `Get2D()`, 0x4f03d0 `FindChildren(const char* label, std::vector<OrdersMenuItem*>* out, bool recurse)`, 0x4f0510 `AddChild(OrdersMenuItem* child)`, 0x4f0560 `DeleteChildren()`, 0x4f05c0 `RemoveChild(OrdersMenuItem* child)`, 0x4f0670 `SetDescription(const char* text)`, 0x4f0690 `SetName(const char* name)`, 0x4f0710 `SetLabel(const char* text, int maxChars)`, 0x4f07d0 `SetCommand(CommandRecord* record)`, 0x4f07e0 `StartTimer(float seconds)`, 0x4f0800 `TickTimers(float dT)`, 0x4f0a10 `IsTimerRunning()`, 0x4f0a30 `~OrdersMenuItem()`, 0x4f0c00 `OrdersMenuItem()`.
  0x4f0a00 and 0x4f0a20 are library `vector::empty` copies like the six `size` / `operator[]` copies; no name.
  The object at +0x14 is a plain `C2D` (the constructor calls `C2D::C2D()` and inserts the three C2DBitmapPoly
  +0x30, +0x220, +0x410 and the two C2DString +0x600 label, +0x698 description into its list); `Get2D` replaced
  the coordinator's `GetGroup`. Layout from the constructor: children vector +0, parent +0xc, record +0x10, name
  pointer +0x694, +0x72c = -1, hidden +0x730 = 1, timer +0x734, ready +0x738 = 1, a flag +0x739, node action
  +0x73c. RemoveChild 0x4f05c0 has an original bug: a store of zero to address 0xc (`found->m_parent = NULL`
  before `found` is set, by the look of it); kept as it is.
- Accepted by the user 2026-12-19: class **`OrdersMenuSounds`** (16 bytes at the menu's +0xda8; replaces `TcmSounds`)
  with 0x4f0e30 `Play(char which)`, 0x4f0ef0 `Reset()`, 0x4f0f10 `Load()`, 0x4f0f70 the constructor; static members
  of `OrdersMenu` 0x4f0f90 `AddUnitCommands`, 0x4f1160 `Setup`, 0x4f29a0 `BuildCommandTables()` (they address the
  menu global by its fixed address or take no menu pointer; static member against free function is not provable);
  0x4f4520 **`OrdersMenuState::Set(unsigned char state)`**, a member of the one-byte state object at +0x740 (it is
  called with a pointer to that byte, not with the menu).
- Accepted by the user 2026-12-19 (ordersmenu_input.cpp and ordersmenu.cpp, `OrdersMenu` members): 0x4f3400 `OnRecoCmd(const char* name)`, 0x4f3600 `TickPushToTalk(float dT)`, 0x4f3730 `Disable(bool animate)`, 0x4f3840 `Enable()`, 0x4f3950 `GoToRoot()`, 0x4f3ac0 `HighlightNext()`, 0x4f3b40 `PrevSelectable(OrdersMenuItem* item)`, 0x4f3c50 `NextSelectable(OrdersMenuItem* item)`, 0x4f3d70 `HandlePadClosed()`, 0x4f4100 `HandlePadOpen()`, 0x4f43e0 `HandlePad(float dT)`, 0x4f4530 `BuildNodeActionItems()`, 0x4f4700 `Tick(float dT)`, 0x4f4a40 `AddInputDelay(float seconds)`, 0x4f4a90 `GetItemAtDepth(unsigned int depth)`, 0x4f4b10 `GetCurrentItem()`, 0x4f4c90 `SetCache(CommandCache* cache)`, 0x4f4d10 `AddItem`, 0x4f4ff0 `AddCommandItem`, 0x4f50c0 `Clear()`, 0x4f5190 `ReInit_Init()`, 0x4f5300 `ReInit_Uninit()`, 0x4f5340 `Init()`, 0x4f5380 `OrdersMenu()`, 0x4f5560 `~OrdersMenu()`.
  Reused from SOCOM 1: `OnRecoCmd` (same call place), `Disable`, `Enable`, `HandlePad`, `Tick` (by role only).
  `AddCommandItem` is static. Not read: 0x4f3c50, 0x4f3d70, 0x4f4100, 0x4f4530, 0x4f4b10, 0x4f4d10, 0x4f50c0,
  0x4f5560. Read: +0xda4 is an input delay (HandlePad counts it down; AddInputDelay sets or extends it); the
  state byte: 0 opening, 1 open, 2 / 3 closing, 4 closed, 5 / 6 button-hold states.
- 0x4f5190 / 0x4f5300 and the user's question whether "display list" meant `C2D::MakePacket`: no. `MakePacket` builds
  the graphics packets at draw time; these two insert two `C2DBitmapPoly` (+0xfc0 dark red, +0x11b0 black) into the
  child list of a third (+0xdd0; every `C2D` is a `C2Dlist`) and erase them again. Tick places the three each frame,
  sizes the red one from the reco value 0x4f7ec0 and switches +0xdd0 on or off: a level meter (the microphone level
  is an inference; 0x4f7ec0 not read). Named after their only callers, as SOCOM 1 does (`CZNewHudMap::ReInit`).
- With this all 92 functions of the orders menu are named; 13 of them are named without the coordinator having
  read the body (marked "not read" in their settled rows).

## The stub run 0x48f188-0x48f1d0: rt_audio's stubbed video codec (2026-12-19)

The user: "You can work on the GSM codec and libptt", the run of ten 8-byte functions between the
two that was left unplaced on 2026-12-17 (no string, equal bytes, "twins undecidable"). Read from
the five callers: they are the video side of rt_audio (SCE-RT), stubbed out. rt_audio's session
keeps a width and a height (+0x9c, +0xa0, from the configuration) and six planes, a full-size one
and two of half the width and height for the capture side (+0xa4, +0xa8, +0xac) and the same for
the playback side (+0xb0, +0xb4, +0xb8): YUV 4:2:0 frames. The stubs in address order:

| Address | Returns | Role, from the call |
| --- | --- | --- |
| 0x48f188 | -1 | encode a frame: (width, height, Y, U, V, out) |
| 0x48f190 | -1 | decode a frame: (width, height, Y, U, V, in) |
| 0x48f198 | 0 | allocate a plane: (width, height) |
| 0x48f1a0 | nothing | free a plane: empty |
| 0x48f1a8 | -1 | returns -1 |
| 0x48f1b0 | nothing | empty |
| 0x48f1b8 | nothing | empty |
| 0x48f1c0 | 0 | make the output image of a stream: (width, height) |
| 0x48f1c8 | nothing | free that output image: empty |
| 0x48f1d0 | -1 | convert the decoded planes into the output image: (Y, U, V, image) |

Every one fails or does nothing, so no video is ever encoded, decoded or shown: the allocation
returns no plane, and the capture path 0x454258 needs its callback (+0x50) to be set at all. The
three without a caller (0x48f1a8, 0x48f1b0, 0x48f1b8) are the rest of the same interface. Which
of two equal stubs is which was undecidable by bytes; by the calls each has one role. The callers
were recorded as "rt_audio (audio.c)" voice code; 0x454258 and 0x454308 are its video steps.

Placement: provider code like its callers, grouped with Medius as rt_audio is (the coordinator's
grouping, flagged a guess: the run could as well be a separate codec library linked between the
GSM codec and the LPC-10 code). No names: nothing names them.

```tsv
0x48f188-0x48f1d0	-	rt_audio's stubbed video codec (ten 8-byte stubs between the GSM 06.10 codec and the LPC-10 code: encode, decode, plane allocation and release, output image, conversion; all fail or do nothing); grouped with Medius as rt_audio is	coordinator	2026-12-19	provider:Medius	guess
```

## Row 24: 0x4f59f0-0x4f69c0, the ammo display and the info box (decided by the user 2026-12-19)

The earlier sheet (PLACEMENTS.md B2, never decided; unowned-c.md questions 9 and 10) had two
units here; the coordinator checked it with the data map. Unit 1, initialiser 0x552be0:
0x4f5740-0x4f61c0, strings "%d/%d", "%d MAG%c" (CHUD::SetupAmmoCount 0x4f5740), "AMMO", "MAGS",
small data 0x55a01c-0x55a030. Unit 2, initialiser 0x552c70: 0x4f6230-0x4f71d0, strings from
"newweapnbkrnd.tif" (0x4f6620) through the radio icons' textures, small data 0x55a034-0x55a068
(0x55a038-0x55a048 shared by 0x4f69c0, CZDynamicRadioBitmap::Init 0x4f6bf0 and the initialiser).
"newweapnbkrnd.tif" is stored once per unit (0x548f00, 0x548f90).

Decided: `src/Apps/FTS/hud/hud_ammo.cpp` (invented; the class has no name) and
`src/Apps/FTS/hud/hud_mpinfobox.cpp` (after the first class of the unit; `CMPInfoBox`,
`CWhosTalking`, `CRadioIcon_Dynamic`, `CRadioIcon_Static` are RTTI names on the user's class
list). CHUD::SetupAmmoCount moves from hud_main.cpp to the first. The four radio icon functions
move from hud_actionbitmap.cpp to the second: the user asked why radio icons would belong in the
file of the node action icons; they do not, SOCOM 1 had them there, and in this build they are
members of `CWhosTalking` in the info box's unit, while hud_actionbitmap.cpp (CZActionBitmap,
CActionTxtrMachine) stands at 0x4ddaa0-0x4e0ee0 with its own initialiser 0x551770. Names are
not decided; the sheet's class sketch (`CAmmoDisplay` invented) is a proposal only.

```tsv
0x4f59f0-0x4f61c0	-	the user's decision 2026-12-19: the HUD ammo display (fire-mode graphic, fade, Off, On, reset, Init "AMMO" / "MAGS", destructor, constructor; no virtual table, no class name) is a new unit hud_ammo.cpp with CHUD::SetupAmmoCount 0x4f5740 before it; its own initialiser and its own copy of "newweapnbkrnd.tif"	coordinator	2026-12-19	src/Apps/FTS/hud/hud_ammo.cpp	guess
0x552be0-0x552be0	-	static initialiser of hud_ammo.cpp: CSTable 0x608110 and the layout floats gp 0x55a01c-0x55a028	coordinator	2026-12-19	src/Apps/FTS/hud/hud_ammo.cpp	guess
0x4f6230-0x4f69c0	-	the user's decision 2026-12-19: CMPInfoBox (Off, On, Tick), CWhosTalking (Tick, the placing of the radio icon parts) and the three CHUD helpers are a new unit hud_mpinfobox.cpp, named after its first class; the four radio icon functions 0x4f6bf0-0x4f71d0 after it belong to the same unit	coordinator	2026-12-19	src/Apps/FTS/hud/hud_mpinfobox.cpp	guess
0x552c70-0x552c70	-	static initialiser of hud_mpinfobox.cpp: CSTable 0x608140 and the layout floats gp 0x55a038-0x55a068	coordinator	2026-12-19	src/Apps/FTS/hud/hud_mpinfobox.cpp	guess
```

### Row 24: the radio icons put back (the user's decision 2026-12-19)

The user, on the move of the four radio icon functions: "I think I made a mistake here ... Put
those back." 0x4f6bf0, 0x4f6ed0, 0x4f7060 and 0x4f71d0 are again owned by
`src/Apps/FTS/hud/hud_actionbitmap.cpp`, SOCOM 1's file for them. hud_mpinfobox.cpp is
0x4f6230-0x4f69c0 with the initialiser 0x552c70 (9 rows). The evidence of the data map is
unchanged and stands against this owner (shared small data with 0x4f69c0 and 0x552c70, strings
in the info box's pool, hud_actionbitmap.cpp's own code and initialiser elsewhere); it is kept
in the four rows' basis texts. So the map now shows hud_actionbitmap.cpp in two places.

### Row 24: the radio icons in hud_mpinfobox.cpp after all, provisionally (the user 2026-12-19)

The user's reason for putting them back was single responsibility: if the translation units had
not changed, the icons stay in SOCOM 1's file. Asked whether `CWhosTalking` is part of
hud_actionbitmap.cpp: no. `CWhosTalking` and `CMPInfoBox` are new (their names are in this
image's type names and not in SOCOM 1's release); SOCOM 1's file held `CZActionBitmap`,
`CActionTxtrMachine` and the two radio bitmaps under their old names `CZDynamicRadioBitmap` and
`CZStaticRadioBitmap`, which this build calls `CRadioIcon_Dynamic` and `CRadioIcon_Static`. The
info box's init 0x4f6620 calls the dynamic icon's Init, and `CWhosTalking::Tick` 0x4f6810 works
on a member at +0x20. The user: "Your explanation fits, for now. But we'll see if it contradicts
something else in the future." So 0x4f6bf0, 0x4f6ed0, 0x4f7060 and 0x4f71d0 are owned by
`src/Apps/FTS/hud/hud_mpinfobox.cpp`, flagged a guess and provisional; a later contradiction
reopens it.

### Row 24: function names (accepted by the user 2026-12-19)

Class **`CAmmoDisplay`** (invented, from the earlier sheet; no name in the image): 0x4f5740
`SetupAmmoCount(CZSealBody* seal)` (SOCOM 1's `CHUD::SetupAmmoCount`; here its `this` is the
display, it works on +0x1f0, +0x288, +0x31c), 0x4f59f0 `SetupFiremode(char mode,
zdb::CTexHandle* tex)` (SOCOM 1's `CHUD::SetupFiremode`, listed as removed, lives on in it),
0x4f5bb0 `SetTrans(float trans)`, 0x4f5c90 `Off()`, 0x4f5d00 `On()`, 0x4f5dc0 `ReInit()` (both
CHUD::ReInit_Init and ReInit_Uninit call it), 0x4f5e10 `Init`, 0x4f60d0 the destructor,
0x4f61c0 the constructor. `CMPInfoBox`: 0x4f6230 `Off()`, 0x4f62a0 `On()`, 0x4f6310
`Tick(f32 dT)` (the three in its virtual table, overriding `C2D`'s), 0x4f6410
`ReInit_Uninit()`, 0x4f64c0 `ReInit_Init()`, 0x4f6620 `Init` (the checker's "CHUD helpers": they
work on the box's own members). `CWhosTalking`: 0x4f6810 `Tick(f32 dT)` (virtual), 0x4f69c0
`ReInit_Init()`. The radio icons' four functions were named by the checkers
(`CRadioIcon_Dynamic::Init` / `Tick`, `CRadioIcon_Static::Init` / `Tick`).

The user accepted them "mainly because they override whatever was defined in `C2D`". That holds
for `CMPInfoBox` and `CWhosTalking`, which have virtual tables of their own. `CAmmoDisplay` is
built on a `C2DBitmapPoly` base but has no virtual table of its own (the earlier sheet; the
constructor stores none), so its `Off`, `On` and `SetTrans` hide the base's functions and are
called directly by the HUD; they do not override them. Not read: 0x4f60d0, 0x4f64c0, 0x4f6810,
0x4f69c0; 0x4f5e10 and 0x4f6620 by their calls only.

## Row 25: 0x4f7350-0x4f7ec0, the team rating (decided by the user 2026-12-19)

Twelve functions 0x4f7350-0x4f7ea0 are an Elo-style team rating (read: 0x4f73d0 the step, the
constructor 0x4f7ea0, 0x4f7d50 and 0x4f7c10 that make the team and player records): an object
with two team pointers, team records of 0x24 bytes (a player list, team id +0xc, rating +0x10,
new rating +0x20), player records of 0x18 bytes. The helper 0x4e53c0 of CMPExitState::UnInit
(st_mpexit.cpp) is the only user: it news the object, makes the two teams, adds every seal with
its persona rating, computes, looks the player up and deletes it. No string, no static data, no
initialiser: the unit cannot be proven (it lies after hud_mpinfobox.cpp and before the
recognition file and belongs to neither by content). unowned-c.md question 11 had it the same.

Decided: `src/Apps/FTS/game/rating.cpp` (invented name, in the style of that folder; `game`
the coordinator's choice over `state`), a guess for unit, name and directory. 0x4f7ec0, the
getter of the reco object's float +0x2c, goes to the recognition file. And that file's owner
path is renamed from `src/Apps/FTS/game/reco.cpp` to **`reco_ver2.cpp`**, the name this image
cites and the user's source list has (fts-game-root.md already said "reco.cpp became
reco_ver2.cpp"; the owner path had not followed): 7 mentions in the settled rows changed.
Names are not decided.

Seen on the way: the initialised-data pool 0x558e9c-0x558ecc is shared by the radio icon
functions 0x4f6ed0, 0x4f7060, 0x4f6bf0, by 0x4f69c0 and by the initialiser 0x552c70, which
agrees with their provisional place in hud_mpinfobox.cpp.

```tsv
0x4f7350-0x4f7ea0	-	the user's decision 2026-12-19: the team rating calculator (an Elo step with expected score 1 / (1 + 10^(diff / 400)) and a floor of 200; two 0x24-byte team records with player lists; only user the CMPExitState::UnInit helper 0x4e53c0) is a new unit rating.cpp; no string, no static data and no initialiser, so unit, name and directory are guesses	coordinator	2026-12-19	src/Apps/FTS/game/rating.cpp	guess
0x4f7ec0-0x4f7ec0	-	the user's decision 2026-12-19: the getter of the float +0x2c of the reco object 0x6081a0 (caller OrdersMenu::Tick) is put at the head of the recognition file	coordinator	2026-12-19	src/Apps/FTS/game/reco_ver2.cpp	guess
```

### Row 25: the rating's names (accepted by the user 2026-12-19)

All twelve bodies read. Classes, invented: **`CRating`** (0x14 bytes: two team pointers, a
mode flag +8, a computed flag +9, the game type +0xc, the factor +0x10), **`CRatingTeam`**
(0x24: the player list, team +0xc, average +0x10, a score +0x14, a flag +0x18, weight sum +0x1c,
new rating +0x20), **`CRatingPlayer`** (0x18: id +0, team +4, weight +8, rating +0xc, share
+0x10, new rating +0x14). Functions: 0x4f7350 `CRatingTeam::GetNewRating(int id, float* rating)`; 0x4f73d0 `CRatingTeam::Update(float opponent, float score, bool asTeam, int factor)`; 0x4f7560 `CRatingTeam::ShareScore(float score)`; 0x4f7650 `CRatingTeam::ComputeAverage()`; 0x4f7700 `CRatingTeam::SumWeights()`; 0x4f7770 `CRatingTeam::~CRatingTeam()`; 0x4f7880 `CRating::GetNewRating(int id, float* rating)`; 0x4f7920 `CRating::Compute()`; 0x4f7c10 `CRating::AddPlayer(float rating, int team, int id, int weight)`; 0x4f7d50 `CRating::AddTeam(float rating, int team, int score, bool flag)`; 0x4f7e20 `CRating::~CRating()`; 0x4f7ea0 `CRating::CRating()`.

`Compute`: sums the weights and averages both teams (mode flag clear), takes half the two
player counts as the pool, gives the side chosen by the other team's flag +0x18 the part
`rate * pool * score` with the rate 0.05, 0.07, 0.1, 0.16 or 0.35 for the game type 11, 9, 7, 5
or 3, shares both parts by weight, sets the factor to three times the player count (50 with the
mode flag) and runs `Update` for each team against the other's average. Not traced: what the
caller 0x4e53c0 passes as score, flag and weight, and who sets the mode flag and the game type.

### Row 25: the caller 0x4e53c0 and the getter 0x4f7ec0 read (2026-12-19)

0x4e53c0 (st_mpexit.cpp) returns the local player's new rating, 0 for a spectator
(`CZPersonaState::IsSpectator`). It news a `CRating`, copies the game object's (*0x5845a8) word
+0x114 into +0xc and clears the mode flag +8 (this caller, the only one, never sets it, so the
team-as-one-unit branches are dead here). `AddTeam(1118.0, 0, game +0x118, game +0x120 == 0)`
and `AddTeam(982.0, 8, game +0x11c, game +0x120 != 0)`: team ids 0 (SEAL) and 8 (terrorist);
the two start ratings are overwritten by the average. Every seal with byte +0xfd5 clear that
`OnSealTeam` or `OnTerrTeam` accepts is added with `GetRating`, the seal pointer as id and the
short seal +0x5a0 (floored at 0) as weight. `Compute` runs only when both teams have players.
The player's new rating is rounded; when `GetJoinRound` is not -1 only half the change is
kept. Best reading, a guess: +0x114 the number of rounds (11, 9, 7, 5, 3), +0x118 / +0x11c the
rounds each team won, +0x120 the winning team; the loser's part of the pool is then
rate * rounds it won (at most 0.25 to 0.35). What seal +0x5a0 counts is not known.

0x4f7ec0 is a member returning the float +0x2c of the reco object (0x6081cc). Its only writer
is `cbrecoNotify` 0x4f80e0 on notify type 5: (value + 6000) / 7000 clamped to 0..1, the
microphone input level. `OrdersMenu::Tick` sizes the level meter's bar with it. Not named yet.

Accepted by the user 2026-12-19: `CRating::AddTeam(float rating, int team, int roundsWon,
bool won)` (the two argument names a guess) and `GetLevel()` for 0x4f7ec0; the reco object's
class stays unnamed.

### Row 25: seal +0x5a0 is the MVP score (2026-12-19)

Every 16-bit access at +0x5a0 in the image: CZSealState::UpdateLocalSeal (read),
IncrementalUpdateRemoteSeal (write), CZSealBody::RemoteRespawn (saved and restored),
CMPExitState::Init (`+0x5a0 += +0x5e8`), 0x4e53c0, and the score popup's AddRow and
GetTeamMembers. CMPExitState::Init adds the round's stats record into the game's member by
member, as SOCOM 1's source does (`game.m_sMvpScore += round.m_sMvpScore`): in this build the
game record `m_mp_stats` is at seal +0x564 and the round record `m_stats` at +0x5ac, their
counters are 16-bit now, and +0x3c is the only signed one, as `s16 m_sMvpScore` is in SOCOM 1.
The writers of stats +0x3c are CSealStats::UpdateMvpScore, Kill, DeductKill, Rescue, Bomb and
Reset. So seal +0x5a0 is `m_mp_stats.m_sMvpScore`, and a player's weight in the rating is the
MVP score of the game (floored at 0): a team's rating change is shared among its players in
proportion to it.

Accepted by the user 2026-12-19 ("sounds good", read by the coordinator as covering the
rename): `CRating::AddPlayer(float rating, int team, int id, int mvpScore)`.

### The reco object 0x6081a0 (read 2026-12-19)

No name in the image: the class has no virtual table, so no RTTI, and no string names it; the
user's lists have none. Its constructor 0x4f8cb0 and trivial destructor 0x4f8c60 are
registered by the unit's initialiser 0x552d60 after the CSTable 0x608170 (SOCOM 1's
`MultiplayerMsgStrings`). The object is SOCOM 1's file-level reco variables gathered into one
class, in 0x38 bytes:

| Offset | SOCOM 1 variable | Use here |
| --- | --- | --- |
| +0x00 | `g_hEngine` | the engine handle: gsapi_EngineOpen writes it, every engine call takes it |
| +0x04 | `RecoLngData` | the language file's buffer (recoGrabMemory; gsapi_LanguageLoadBuffer) |
| +0x08 | `RecoCtxData[3]` | "%s_RL%d.ctx" buffers |
| +0x14 | `RecoGcdData[3]` | never loaded, as in SOCOM 1; passed as zero |
| +0x20 | `RecoWrdData[3]` | "%s_RL%d.wr8", else "%s_RL%d.wrd" |
| +0x2c | new | the input level 0..1 (cbrecoNotify type 5), `GetLevel` |
| +0x30 | `recoActiveColumn` | 0xdeadbeef until recoInit2 sets 0; indexes the three arrays for gsapi_EngineSetImmediateContext |
| +0x34 | `recoInited`, `recoRecognizing`, ... | bit fields: bit 0 inited, bit 1 recognizing (EngineStart / EngineStop), bits 2-4 set and cleared by 0x4f8530, 0x4f85b0 and cbrecoResult, bits 5-7 cleared by the constructor |

The former free functions take the object as `this` now: recoGrabMemory 0x4f8940, recoInit2
0x4f8700, recoUnInit 0x4f8600, recoTick 0x4f8520, 0x4f8530, 0x4f85b0 and `GetLevel` 0x4f7ec0.
The two callbacks 0x4f80e0 and 0x4f81c0 use the global's fixed address; the printer 0x4f7ed0
gets the callbacks' first argument (whether that is the object was not checked).
The class name is not decided.

Accepted by the user 2026-12-19: the class is **`CReco`** (invented). Members, after their
SOCOM 1 variables: `m_hEngine` +0x00, `m_pLngData` +0x04, `m_pCtxData[3]` +0x08,
`m_pGcdData[3]` +0x14, `m_pWrdData[3]` +0x20, `m_fLevel` +0x2c, `m_ActiveColumn` +0x30, and
the bit fields `m_bInited` (bit 0) and `m_bRecognizing` (bit 1) at +0x34; bits 2-7 unnamed.
The functions paired with SOCOM 1 symbols keep those names in the record (recoInit2,
recoGrabMemory, recoUnInit, recoTick), noted as members now; renaming them is left open.
Named: `CReco::CReco()` 0x4f8cb0, `CReco::~CReco()` 0x4f8c60, `CReco::GetLevel()` 0x4f7ec0.
The global 0x6081a0 and the two flag setters 0x4f8530 and 0x4f85b0 are not named.

### CReco: the flag bits by their users (read 2026-12-19)

Every access to the flag byte 0x6081d4 (+0x34). Bit 0: set at the end of recoInit2, cleared by
recoUnInit, tested by both. Bit 1: set after gsapi_EngineStart, cleared after gsapi_EngineStop;
the start in recoInit2 stands under "bit 0 set" inside a body entered only with bit 0 clear, so
nothing sets it in this build. Its readers are CCoreState::Tick (twice: with the bit set the
scheduler tick and the flash effects are skipped, as with CHUD::PauseGame) and OrdersMenu::Tick.
Bit 4: read only by OrdersMenu::Tick, which works the level meter when bit 1 or bit 4 is set.
Bits 2 and 3: written only, no reader in the image. Bits 5-7: cleared by the constructor only.

Writers of bits 2-4: recoInit2's tail and 0x4f85b0 (caller OrdersMenu::Disable) do
`bit 3 = 1, bit 2 = 0, bit 4 = 0`; 0x4f8530 (callers OrdersMenu::Enable, StepIn, StepOut) does
the same and then `bit 4 = 1, bit 2 = 1`; cbrecoResult sets all three when the menu's state
byte is 1 or 6. So 0x4f85b0 switches listening off and 0x4f8530 restarts it; bit 4 is "the
menu is listening" (the level meter shows), bit 2 follows it and bit 3 is set by every change.

Accepted by the user 2026-12-19, all invented: 0x4f8530 `CReco::StartListening()`, 0x4f85b0
`CReco::StopListening()`; the bit fields `m_bActive` (bit 2) and `m_bChanged` (bit 3), both
weak since nothing reads them, and `m_bListening` (bit 4); the global 0x6081a0 `g_Reco`. The
functions paired with SOCOM 1 symbols keep those names (recoInit2, recoGrabMemory, recoUnInit,
recoTick), noted as members of `CReco`.

## Row 26: 0x4f8db0-0x4fe590, weapon slots, health bar, spectator info (decided by the user 2026-12-19)

Three units, each with an initialiser and data of its own (every static 0x6081d8-0x6083f0 and
every constant 0x558f48-0x558ff0 is used by one group and its initialiser only): the weapon
slots 0x4f8db0-0x4fd290 (0x552dd0; `CWeaponSlot`, `SelectedSlot`, `CategorySlot`, `SlotList`),
`CHealthBar` 0x4fd2e0-0x4fda70 (0x552f90) and `CSpectatorInfo` 0x4fdc70-0x4fe500 (0x553060).
All six class names are RTTI names; no file name is in the image or on the user's lists.
Decided: `src/Apps/FTS/hud/hud_weaponslot.cpp`, `hud_healthbar.cpp`, `hud_spectatorinfo.cpp`
(invented names, unowned-c.md questions 13-15). `CInGameWeaponSel::CanSelectWeapon` 0x4f9210
moves into hud_weaponslot.cpp, provisional: its Enable_* strings exist once and are shared with
six slot functions, while hud_ingame_weaponsel.cpp keeps 0x4e7360-0x4e82c0 and its initialiser
0x551ce0 (22 of its SOCOM 1 functions are removed). 0x4fe590 goes to mem_overload.cpp.
0x4f8da0 stays with zui_2d.cpp as paired, flagged: it may be the SelectedSlot virtual +0x78.
Names are not decided.

```tsv
0x4f8db0-0x4f9200	-	the user's decision 2026-12-19: the weapon-slot unit (CWeaponSlot, SelectedSlot, CategorySlot, SlotList, all RTTI names; initialiser 0x552dd0; own statics 0x6081d8-0x6082a0 and strings 0x5494a0-0x5499d0) is hud_weaponslot.cpp, an invented file name after the base class	coordinator	2026-12-19	src/Apps/FTS/hud/hud_weaponslot.cpp	guess
0x4f9bf0-0x4fd290	-	the user's decision 2026-12-19: the weapon-slot unit, as 0x4f8db0-0x4f9200	coordinator	2026-12-19	src/Apps/FTS/hud/hud_weaponslot.cpp	guess
0x552dd0-0x552dd0	-	the user's decision 2026-12-19: the weapon-slot unit's initialiser (statics 0x6081d8-0x608228)	coordinator	2026-12-19	src/Apps/FTS/hud/hud_weaponslot.cpp	guess
0x4fd2e0-0x4fda70	-	the user's decision 2026-12-19: CHealthBar (RTTI; vtable 0x5578b0; initialiser 0x552f90; own statics 0x6082f0-0x608360) is hud_healthbar.cpp, an invented file name	coordinator	2026-12-19	src/Apps/FTS/hud/hud_healthbar.cpp	guess
0x552f90-0x552f90	-	the user's decision 2026-12-19: CHealthBar's initialiser	coordinator	2026-12-19	src/Apps/FTS/hud/hud_healthbar.cpp	guess
0x4fdc70-0x4fe500	-	the user's decision 2026-12-19: CSpectatorInfo (RTTI; vtable 0x557920; initialiser 0x553060 with the CSTable 0x608380; own statics 0x6083a0-0x6083f0) is hud_spectatorinfo.cpp, an invented file name	coordinator	2026-12-19	src/Apps/FTS/hud/hud_spectatorinfo.cpp	guess
0x553060-0x553060	-	the user's decision 2026-12-19: CSpectatorInfo's initialiser	coordinator	2026-12-19	src/Apps/FTS/hud/hud_spectatorinfo.cpp	guess
0x4fe590-0x4fe590	-	the user's decision 2026-12-19: the pooled strdup stands directly before mem_overload.cpp's first function	coordinator	2026-12-19	src/Apps/FTS/mem_overload.cpp	guess
```

### Row 26: 0x4fe590, engine strdup or wrapper (the user's question, read 2026-12-19)

A wrapper, and the game-wide stand-in for the engine's function. The engine's own `_strdup`
is 0x34e680 (paired with SOCOM 1's `_strdup(const char*, const char*, int)`; it locks,
mallocs, copies and asserts citing zsys_memory.cpp line 719). 0x4fe590 takes the same three
arguments: a string of up to 23 characters gets a block of (strlen + 4) & ~3 bytes from the
pool allocator 0x4fe940 and a strcpy, with file and line unused; a longer one goes to
`_strdup` with file and line passed on. It has no assertion of its own. By direct calls:
0x4fe590 has 141 callers across the game (zwep_weapon.cpp 15, main.cpp 13, char_type.cpp 13,
...) and `_strdup` has one, 0x4fe590. The same holds for free: 0x4fe630 has 334 callers and
the engine's `_free` 0x34e8e0 only the two inside it. 0x4fe940 has one caller, 0x4fe590.

So mem_overload.cpp "overloads" the engine's `_strdup` and `_free` for the whole game (a macro
or a replaced declaration, by the look of the call places), putting short strings into the
fixed-size pools that SOCOM 1 kept in main.cpp for operator new and delete (`_zmalloc<four>`,
`<twelve>`, `<sixteen>`, `<twenty>`); this build has six pools, 4 to 24 bytes. Operator new
itself is still at 0x181a00. Names are not decided.

### Row 26: function names (accepted by the user 2026-12-19)

What the reading changed. The object the HUD owns is not a `SlotList`: it has no virtual table
and starts with a state byte (0 closed, 2 exchange panel, 3 picker); at +0x220 it holds a
second object, the picker. Neither has a name in the image: **`CWeaponExchange`** and
**`CWeaponPicker`**, invented. `SlotList` is a small C2D list of slot pointers; the exchange
holds two (four `CategorySlot` of 0x140 bytes, five `SelectedSlot` of 0xb4). Slot +0xc of the
four tables is `C2D::Draw(zdb::CCamera*)`; the slot classes add three virtuals: +0x70
`SetWeapon(CZWeapon*)`, +0x74 `SetPos(float, float)`, +0x78 `SetColor(float, float, float)`.
0x4f8da0 is `SelectedSlot::SetColor` (table slot +0x78, called by the layout functions with
colour triples); its exact pair with `C2DString::SetFadeTimeMaxMin` is a coincidence of
identical bodies (the row is an automatic pair and is left as it is). `CanSelectWeapon`
0x4f9210 is a `SlotList` member here, with two more arguments.

Names: 0x4f8db0 `SelectedSlot::SetPos(float x, float y)`; 0x4f8de0 `SelectedSlot::SetWeapon(CZWeapon*)`; 0x4f8ef0 `SelectedSlot::Draw(zdb::CCamera*)`; 0x4f8f50 `CategorySlot::SetWeapon(CZWeapon*)`; 0x4f90a0 `CategorySlot::Draw(zdb::CCamera*)`; 0x4f9120 `CategorySlot::SetColor(float r, float g, float b)`; 0x4f9130 `CategorySlot::SetPos(float x, float y)`; 0x4f91d0 `CWeaponSlot::SetPos(float x, float y)`; 0x4f91e0 `CWeaponSlot::GetWeapon()`; 0x4f91f0 `CWeaponSlot::SetWeapon(CZWeapon*)`; 0x4f9200 `CWeaponSlot::Draw(zdb::CCamera*)`; 0x4f9bf0 `SlotList::GetNextWeapon(bool forward, int index, uchar category, uchar kind)`; 0x4f9d30 `SlotList::GetNextCategory(bool forward, uchar category, uchar kind)`; 0x4fa080 `SlotList::StepCategory(bool forward, uchar category)`; 0x4fa1a0 `SlotList::Draw(zdb::CCamera*)`; 0x4fa210 `CWeaponPicker::Init()`; 0x4fa3b0 `CWeaponPicker::HandlePad(const CPad*)`; 0x4fa560 `CWeaponPicker::TickPulse(float dT)`; 0x4fa6e0 `CWeaponPicker::SetWeapon(CZWeapon*)`; 0x4fa7b0 `CWeaponPicker::RefreshDisplay()`; 0x4fae40 `CWeaponExchange::IsWeaponLocked(CZWeapon*)`; 0x4faee0 `CWeaponExchange::RefreshDisplay()`; 0x4fb260 `CWeaponExchange::LoadCharacter()`; 0x4fb4b0 `CWeaponExchange::ApplyWeapons()`; 0x4fb5d0 `CWeaponExchange::Off()`; 0x4fb6d0 `CWeaponExchange::On()`; 0x4fb7d0 `CWeaponExchange::CanExchange(int slot)`; 0x4fb8e0 `CWeaponExchange::StepSlot(int step)`; 0x4fbc80 `CWeaponExchange::HandlePad(float dT, const CPad*)`; 0x4fbe20 `CWeaponExchange::ClearSlot(int slot)`; 0x4fc530 `CWeaponExchange::SetSlotWeapon(int slot, CZWeapon* weapon)`; 0x4fcb90 `CWeaponExchange::Tick(float dT, const CPad*)`; 0x4fcd00 `CWeaponExchange::SetState(char state)`; 0x4fceb0 `CWeaponExchange::ReInit_Uninit()`; 0x4fcfc0 `CWeaponExchange::Init()`; 0x4fd0a0 `CWeaponExchange::CWeaponExchange()`; 0x4fd1e0 `SelectedSlot::SelectedSlot()`; 0x4fd230 `CWeaponSlot::~CWeaponSlot()`; 0x4fd290 `CategorySlot::CategorySlot()`; 0x4fd2e0 `CHealthBar::SetTrans(f32)`; 0x4fd350 `CHealthBar::SetPos(float x, float y)`; 0x4fd360 `CHealthBar::SetSize(float w, float h)`; 0x4fd370 `CHealthBar::Update(CZSealBody*, bool)`; 0x4fd700 `CHealthBar::Tick(f32 dT)`; 0x4fd9a0 `CHealthBar::~CHealthBar()`; 0x4fda70 `CHealthBar::CHealthBar()`; 0x4fdc70 `CSpectatorInfo::Tick(f32 dT)`; 0x4fdf40 `CSpectatorInfo::Off()`; 0x4fdf50 `CSpectatorInfo::On()`; 0x4fdfb0 `CSpectatorInfo::ReInit_Uninit()`; 0x4fe020 `CSpectatorInfo::ReInit_Init()`; 0x4fe0b0 `CSpectatorInfo::Init`; 0x4fe420 `CSpectatorInfo::~CSpectatorInfo()`; 0x4fe500 `CSpectatorInfo::CSpectatorInfo()`; 0x4fe590 `_zstrdup(const char* str, const char* file, int line)`; 0x4fe630 `_zfree(void* ptr, const char* file, int line)`; 0x4fe940 `_zalloc(unsigned int size)`.

mem_overload.cpp: the coordinator first offered `_zstrdup` / `_zfree` / `_zalloc`, then
withdrew them for `mem_*` because zsys.h has `zstrdup`, `zfree` and `zmalloc` macros. The
user: those macros are the user's own, written before this work, not names from the game. So
the first names stand.

Not read: 0x4f9d30, 0x4fa7b0, 0x4faee0, 0x4fb260, 0x4fb8e0 and all of CHealthBar and
CSpectatorInfo (named from the checkers' descriptions and the virtual tables).

### Row 26: the remaining bodies read (2026-12-19)

All of 0x4f9d30, 0x4fa7b0, 0x4faee0, 0x4fb260, 0x4fb8e0, CHealthBar and CSpectatorInfo are
read now (the small ones in the listing); every name holds. Refined: `StepSlot(char
direction)` (2 forward, -2 back), `CHealthBar::Update(CZSealBody* seal)` (a third argument
one caller passes is unused), `CSpectatorInfo::Init(C2DFont* font)`. Corrected descriptions:
`CHealthBar::Tick` fades a flash colour and shrinks the lost-health part after a delay (the
CPnt3D calls work on colours; it does not place the bar in the world); the health is the float
at seal +0x1040. `SetColor` is confirmed: a slot that cannot be exchanged gets 40, 40, 40.
`CSpectatorInfo::Tick` prints "Kill Count :", "Deaths :", "Headshots :" and "Score :" as the
sums of the game and round CSealStats members +0xc, +0x12, +0x0 and +0x3c: the game calls
`m_sMvpScore` the score, which agrees with row 25's reading of the rating weight.
`LoadCharacter` 0x4fb260 also shows the panel and sets state 2; it is what SetState(2) calls
from the closed state.

The user 2026-12-19: 0x4fb260 is `CWeaponExchange::Open()`, not `LoadCharacter`.

## The bodies left unread in rows 7 to 24, read (2026-12-19, the user's request)

Every function the note marked "not read" outside row 22's `Setup`. The readings are on the
settled rows; what changes something:

- **0x4f6bf0 is `CWhosTalking::Init(C2DFont* font)`**, not the dynamic radio icon's Init: its
  `this` is the box's +0x390 (CMPInfoBox::Init calls it and then adds that object to the HUD).
  It sets up the talker's name string, calls 0x4f71d0 on the static icon (+0x20, six
  textures), sets up the dynamic icon (+0xc0, two textures) inline, the box and the channel
  string. The pair with SOCOM 1's `CZDynamicRadioBitmap::Init(CHUD*)` holds only for that
  inlined part. This makes the radio icons' place in hud_mpinfobox.cpp firmer: the function is
  a member of a class that file defines. `CWhosTalking`: static icon +0x20, dynamic icon +0xc0,
  name string +0x1d0, channel string +0x264, box +0x300.
- **Row 7, 0x27b710 / 0x27b7a0** (`AddDelayedNode` / `DelayNode`): 0x27b710 pushes `f * top`
  onto a growing float stack (CPipe +0x668, +0x66c, +0x670); 0x27b7a0 returns
  `node +0x9c < 0.99` and calls it when so. A multiplying stack keyed on a node's float is an
  opacity stack by its look, not a list of delayed nodes: the two names are doubtful.
- **Row 18**: `CMission::LoadVehicles` 0x22b610 walks the mission's 0x160-byte spawn records
  (type byte +0x70: 2 a vehicle, 1 a character), so `CVehicle::LoadVehicle`'s argument is that
  record. 0x3e7ba0 finds a 0x68-byte vehicle definition by a name prefix; 0x3e7e70, 0x3e85d0
  and 0x3e8ed0 are std::vector library code for those records; 0x3e66b0 is a destructor.
- **Orders menu**: `AddItem(CommandRecord*, const char* parentLabel, const char* label, const
  char* name, const char* description, bool disabled)` and `AddCommandItem(const char*
  command, parentLabel, label, name, description, bool disabled)` are static;
  `AddUnitCommands(const char* parentLabel)`; `NextSelectable` returns a child index;
  `HandlePadClosed(float dT)`, `HandlePadOpen(float dT, const CPad*)`; `BuildNodeActionItems`
  fills the children of "NODEACTION ROOT". Item members seen: hidden +0x730, disabled +0x739,
  node action +0x73c, description +0x694; the item's textures are "TCM.tif" and "TCMarrow.tif".
- **Row 24**: `CAmmoDisplay::Init(C2DFont*)`, `CMPInfoBox::Init(C2DFont*)`.
  `CWhosTalking::Tick` shows who is talking on the voice channel and the channel number.
- **Row 20**: `SetText` wraps into one or two lines and returns whether it fits;
  `ResetComposition` is a thunk into the Korean input unit. **Row 21**: `SetFriendInfo(int
  accountId)`. **Row 13**: 0x363580 sets a string's text from a localization id, 0x364070
  formats a localized text with "$1s".."$9s" arguments, 0x363d20 is a text's scaled width.
  **Row 11**: 0x34d530 empties the queue; 0x34d7d0 is a one-call forwarder. **Row 12**:
  0x359040 appends one glyph entry.

Every other name holds as recorded.

`OrdersMenu::Setup` 0x4f1160, read in the listing (2026-12-19): `Setup(char mode)`. Mode 2
uses the mpCache and adds only RADIO with RADIO ONOFF; mode 1 uses the mpCache and builds the
full online menu (NODEACTION ROOT with 01 to 08, TACTICAL ORDERS, TAUNTS, RADIO with ACTIVE
CHANNEL, TEAMMATES with PLAYER 1 to 8 each with VOTE RETAIN:REMOVE and MUTE ON:OFF, SPECTATORS,
MESSAGES); mode 0 uses the spCache: INTIMIDATE, nineteen `AddUnitCommands` calls, twenty
command items, and NICE ONE, WHASSUP, REPORT STATUS, CUE SCARY MUSIC, SAY AGAIN. It ends with
`BuildNodeActionItems`, two textures and `ReInit_Init`. The descriptions of the node-action
items say where their text comes from: "mission.rdr, 'tcm::nodeaction_root'" and "actions.rdr,
'descriptor'". With this no function of rows 7 to 26 is marked unread.

Row 7's two functions settled in the listing (2026-12-19): they are CPipe's opacity stack, not
delayed nodes. SOCOM 1's debug data has the members `m_opacity_stack`, `m_opacity_stack_size`
and `m_opacity_stack_index` (here +0x668, +0x66c, +0x670), and its source has this code inline
in `RenderNode` and `RenderUiNodeRecursive`: `if (node->m_Opacity < 0.99) { index++; grow;
stack[index] = opacity * stack[index - 1]; }`. 0x27b710 is the push (float opacity), 0x27b7a0
the test on a node that returns whether it pushed (callers RenderUiNodeRecursive, RenderMesh,
RenderNode; RenderDelayedNodes calls the push directly). The accepted names `AddDelayedNode` /
`DelayNode` do not fit; proposed `CPipe::PushOpacity(float opacity)` and
`CPipe::PushNodeOpacity(zdb::CNode* node)`, not decided. The paragraph above on "an opacity
stack by its look" is superseded by this.

Row 9's `CSealCtrlAi::FindHideLoc` 0x325670 read: (const CPnt3D* pos, packed grid location*
out) returning bool; it maps a position to an AI-map cell and, failing that, walks the line to
the seal's position for a valid cell. Nothing in it says "hide"; the name rests on its caller.

The user 2026-12-19: 0x27b710 is `CPipe::PushAlpha(float alpha)` and 0x27b7a0
`CPipe::PushNodeAlpha(zdb::CNode* node)` (the user's names; they replace `AddDelayedNode` and
`DelayNode`, and the coordinator's `PushOpacity` / `PushNodeOpacity`).

### Name review C1 closed (the user 2026-12-19)

0x4b0ec0, read in the listing: `text = value->type == 3 ? value->string : NULL;
strncpy(0x55a3e8, text, 64)`; the first argument is unused, and a value that is not a string
gives strncpy a null source. It has no direct caller: `process_arguments` 0x4b0dc0 creates the
options object, registers the one option `"menu_state"` with this function as its handler and
the flags 3, and runs the options over argc / argv and `"ftsxp.rdr"`; 0x4b0e60 deletes the
object. So it is the option's handler, not a helper, and the name
`OnMenuStateOption(const char* name, _zrdr* value)` stays. Of the name review only the codec
function names D3 to D6 are open.

### Name review D3 to D6 closed (2026-12-19)

The user: "You can make up the codec function names. Approve them." The names proposed on
2026-12-18 stand, all invented, free functions on the `VoiceCodec` record in zNetVoice.cpp: 0x3950e0 `VoiceCodecGetGainHint(VoiceCodec* codec)`; 0x395120 `VoiceCodecSetVad(VoiceCodec* codec, bool off)`; 0x395190 `VoiceCodecConfigureVad(VoiceCodec* codec, u16 setting)`; 0x395670 `VoiceCodecAlloc`; 0x395660 `VoiceCodecFree`; 0x395300 `VoiceCodecFontOn(VoiceCodec* codec)`; 0x3952d0 `VoiceCodecFontOff(VoiceCodec* codec)`; 0x395330 `VoiceCodecSetPitch(VoiceCodec* codec, const CVoiceFont* font)`; 0x395230 `VoiceCodecSetWhisper(VoiceCodec* codec, const CVoiceFont* font)`; 0x395200 `VoiceCodecWhisperOff(VoiceCodec* codec)`; 0x395290 `VoiceCodecSetRobo(VoiceCodec* codec, const CVoiceFont* font)`; 0x395260 `VoiceCodecRoboOff(VoiceCodec* codec)`.
With this the name review of 2026-12-18 has nothing open.

The user 2026-12-19, asked what "the codec" is: the image has three (the Sase library with
SaseEncVad and SaseDec, and rt_audio's GSM 06.10 and LPC codecs), and the twelve functions wrap
the Sase one, so their prefix is `Sase`, not `VoiceCodec`: 0x3950e0 `SaseGetGainHint`; 0x395120 `SaseSetVad`; 0x395190 `SaseConfigureVad`; 0x395200 `SaseWhisperOff`; 0x395230 `SaseSetWhisper`; 0x395260 `SaseRoboOff`; 0x395290 `SaseSetRobo`; 0x3952d0 `SaseFontOff`; 0x395300 `SaseFontOn`; 0x395330 `SaseSetPitch`; 0x395660 `SaseFree`; 0x395670 `SaseAlloc`.
The record type keeps its accepted name `VoiceCodec`. That the library is Nellymoser's is the
coordinator's inference from the assert constant `NellyNull` and the term "voice font"; not
confirmed.

### Row 9: 0x325670 is `CSealCtrlAi::GetValidLoc` (the user 2026-12-19)

Reviewed on the user's request. The body: the map of the seal's area
(`CAiMaps::GetMapByIndex`), then the prototype's inline `CAiMap::GetLocation(pos, loc)`; when
that succeeds it returns true at once. Otherwise it walks from `pos` toward the seal's position
in steps of 10.0 (the constant gp-0x7200) and returns true at the first point whose location
has a cell (0x1b2e30) that passes the cell-action test (0x1b2df0). The first case does not test
the cell; the walk does. It is not a cover or hide search (no visibility test, threat direction
or range), and `CSealCtrlAi::FindCoverLoc` is a function of its own at 0x2a00b0. The "hide" of
the three callers stands: they attach a `CAiHidePlanner` (RTTI), give it this location and
keep their names. Renamed from `FindHideLoc` to `GetValidLoc(const CPnt3D* pos, CAiMapLoc&
loc)`, after the prototype's `GetLocation` and its removed `CAiMap::IsValidLoc`; invented.

### Row 24: 0x4f6bf0 is `CWhosTalking::Init(C2DFont* font)` (the user 2026-12-19)

The user asked why this function is among the SOCOM 1 pairs. A checker paired it with
`CZDynamicRadioBitmap::Init(CHUD*)` 0x3f6050 on the two textures both load
("action_channel_busy.tif", "action_ok_talk2.tif") and named it `CRadioIcon_Dynamic::Init`.
The observation holds, the conclusion does not: SOCOM 1's function is 184 bytes (off, fade
values, colour, two textures, parent), this one 732, and its `this` is `CMPInfoBox` +0x390,
the `CWhosTalking` object. It sets up all of that class's parts (name string, static icon
through 0x4f71d0, dynamic icon inline, box, channel string), and its second argument is a
font. Decided: the name is `CWhosTalking::Init(C2DFont* font)`; the row stays a pair, as the
link to the SOCOM 1 lines that live on inside it. The neighbour 0x4f71d0 =
`CZStaticRadioBitmap::Init` is a sound pair (same five textures and one new; still a function
of the icon). Not checked: that +0x20 is the static and +0xc0 the dynamic icon rests on the
texture counts and the Tick functions, not on the constructors.

## The members left without names, gone over (from 2026-12-19)

Of the ten entries listed as unnamed on 2026-12-19, four were already named in later sections
(row 9 `CAiSPlan`, row 12 `C2DFont`, row 14 the option record, row 17 `CZNetVoice`). Open: row 3
persona +0x3b, row 4 the turret record, row 18 the spawn record's byte +0x70, rows 22 / 23 the
orders menu's layouts, row 25 `CReco` bits 5 to 7.

### Row 2: `CScriptArchive`'s new members (accepted by the user 2026-12-19)

The class's own SOCOM 1 members are `m_scripts`, `m_archive`, `m_buffer`; the new names follow
that. All invented except `is_init`.

| Offset | Member | Evidence |
|---|---|---|
| +0xd0 (u16) | `m_script_count` | `LoadAll` stores `m_archive.FetchAll`'s result and returns count > 0; `Init` zeroes it; no other reader found |
| +0xd2 bits 0-1 | `m_archive_id` | 0 from `Init`, 2 set by `zBoneOpenMission`; 0x205370 stamps it into the seal animation table's entries (0x31a900) for each element of `m_commons`, 0x205320 clears those entries (0x31a990); 1 not seen |
| +0xd2 bit 2 | `is_init` | the prototype's global of bone_init.cpp moved into the class, as `pBuffer_MotionRdr` and `Sizeof_MotionRdr` were; set on first open, the file is opened only when set |
| +0xd8 | `m_commons` | `std::vector<CZSIScriptCommon*>`: reserved to the archive's key count, searched by name against `m_pName` (0x205410), each element deleted (0x207080) by `zBoneUnloadAll` |
| +0xe4 | `m_anims` | `std::vector<CZSIScriptCommon*>`: 0x2044a0 pushes one element per entry of motion.rdr's "animations" (null when no script has the "anim_name"); cleared, not deleted |
| +0xf0 | `m_transitions` | vector of pointers to 12-byte records (animation index, "transition_speed_A", "transition_speed_B" as integers), added when one of the two is non-zero; each freed at unload; its reader not found |

### Row 4: `TypeTurretState` and the `CTurret` members it uses (accepted by the user 2026-12-19)

The record follows SOCOM 1's records (`GrenadePosition`, `pProjectile`); all names invented.

| Offset | Member | Evidence |
|---|---|---|
| +0x00 (f32) | `TurretYaw` | sent from the turret's `m_yaw`; the update callback writes it to `m_yaw_target` |
| +0x04 (f32) | `TurretPitch` | the same with `m_pitch` / `m_pitch_target` |
| +0x08 (int) | `NodeIndex` | the turret node's index in `zdb::NodeUniverse`; the creation callback finds its turret by it (0x3e3ee0) |
| +0x0c, +0x0e (u16) | `Unused1`, `Unused2` | registered and sent, zero from creation, copied through; nothing sets or reads them |
| +0x10 (u16) | `Ammo` | the turret's `m_rounds`; sent on a forced update, written back on receipt |
| +0x14 (local) | `pGunner` | the owner's seal (0x234890): set on ownership and switched to the turret view (0x28bb10), put back (0x28b6a0) and cleared when it ends; `UpdateLocalTurret` sends only when it is the local player |
| +0x18 (local) | `pTurret` | the `CTurret` |

Field ids: `m_TurretYawFieldID` 0x559408, `m_TurretPitchFieldID` 0x55940c, `m_NodeIndexFieldID`
0x559410, `m_Unused1FieldID` 0x559414, `m_Unused2FieldID` 0x559418, `m_AmmoFieldID` 0x55941c.

`CTurret` (SOCOM 1's lower-case scheme; invented): `m_rounds` +0x298, `m_yaw_rate` +0x398,
`m_pitch_rate` +0x39c, `m_yaw` +0x3a0, `m_yaw_target` +0x3a4, `m_pitch` +0x3a8,
`m_pitch_target` +0x3ac. By position, with SOCOM 1's names: `m_ammo` +0x294, `m_weapon` +0x29c,
`m_shots` +0x2a0 (`Fire` increments it). +0x3b0 (zeroed by the matrix builder and the refill)
is not read.

`m_rounds`, every access (the user asked for `Fire`): `CTurret::Fire` 0x3e2de0 does not touch
it, so a turret firing by itself has no limit. The constructor and `Init` set it; the refill
0x3e46d0 (caller `CMPExitState::Tick`) sets capacity * magazines; the seal's 0x28bb10 adds a
kit item from the turret's weapon, ammo and this count when a seal mans the turret; the seal's
0x28b6a0 writes the item's reload total (0x2fb0c0) back and removes the item; the network code
sends and receives it. The count is lent to the gunner.

### Row 3: persona +0x3b is `Unused3b` (accepted by the user 2026-12-19)

Registered and sent, always 0 (its source word 0x5593a8 is never written), no reader. Named
`Unused3b` beside `E3Index` +0x3a and `Rank` +0x3e; its field id 0x5593d4 is
`m_Unused3bFieldID`. Invented.

### Row 18: `CVehicleRdrEntry::m_type` +0x70 (accepted by the user 2026-12-19)

The byte `CMission::LoadVehicles` switches on (1 a character, 2 a vehicle for
`CVehicle::LoadVehicle`). Invented, after `m_name`, `m_display_name`, `m_character`. The parser
that fills it is not read, so its key in the data is unknown.

### Rows 22 / 23: `OrdersMenuItem`'s members (accepted by the user 2026-12-19)

Scheme: SOCOM 1's `OrdersMenu` (`m_circle_down_time`, `m_fade_time`). All invented. `m_cmd`,
`m_2D` and `m_action` are the user's names (the coordinator had `m_command`, `m_2d`,
`m_node_action`).

| Offset | Member | Evidence |
|---|---|---|
| +0x000 | `m_children` | `std::vector<OrdersMenuItem*>` |
| +0x00c | `m_parent` | |
| +0x010 | `m_cmd` | the `CommandRecord*`, set by `SetCommand` |
| +0x014 | `m_2D` | the plain `C2D` `Get2D` returns; the five below are in its list |
| +0x030 | `m_back_left` | `C2DBitmapPoly`: left part of the row's background (`LayoutColumn` lays it out and colours it) |
| +0x220 | `m_back_right` | `C2DBitmapPoly`: right part, corners 0 and 1 faded |
| +0x410 | `m_arrow` | `C2DBitmapPoly`: on only when the item has children and the column is not the last |
| +0x600 | `m_label` | `C2DString` |
| +0x694 | `m_name` | allocated copy (`SetName`) |
| +0x698 | `m_description` | `C2DString`, on for the current item only |
| +0x72c | `m_unused` | -1 from the constructor and the destructor; no other access in the unit |
| +0x730 | `m_hidden` | byte, `UpdateHidden` |
| +0x734 | `m_timer` | `StartTimer`, `TickTimers` |
| +0x738 | `m_ready` | byte, false while the timer runs |
| +0x739 | `m_disabled` | byte, set by `AddItem` |
| +0x73c | `m_action` | the node action, set by `BuildNodeActionItems`, read by `ActExecNodeAction` / `ActTestNodeAction` |

### Rows 22 / 23: `OrdersMenu`'s members (accepted by the user 2026-12-19)

`OrdersMenu` derives from `OrdersMenuItem`; its own members begin at +0x740. SOCOM 1's scheme;
invented except the four marked as SOCOM 1's.

| Offset | Member | Evidence |
|---|---|---|
| +0x740 | `m_state` | the one-byte `OrdersMenuState` (0 opening, 1 open, 2 / 3 closing, 4 closed, 5 talking, 6 listening) |
| +0x744 | `m_path` | vector of child indexes, one per open column (+0x748 size, +0x74c data) |
| +0x750 | `m_cache` | `CommandCache*`, `SetCache` |
| +0x754 | `m_cache_name` | strcpy of the cache's name or "No Cache Available" (0x548ec0); 0x5d to 0x6c bytes, `char[0x60]` a guess |
| +0x7c0 | `m_shade` | `C2DBitmapPoly`, black, screen-sized (`LayoutHelpBox`), corners 1 and 2 at zero opacity, 0 and 3 faded with the help box (`FadeHelpBox`) |
| +0x9b0, +0xba0 | `m_help_left`, `m_help_right` | `C2DBitmapPoly`, "TCM.tif": the two halves of the help box |
| +0xd90, +0xd94 | `m_help_fade`, `m_help_fade_dir` | 0..1 at 2 per second (`Tick`); +1 from `Enable`, -1 from `Disable`; times 80 it is the description's opacity |
| +0xd98 | `m_unused` | zeroed by the constructor only |
| +0xd9c, +0xda0 | `m_pulse`, `m_pulse_dir` | bounces between 0 and 1 at 8 per second; `LayoutColumn` colours the highlighted row with it |
| +0xda4 | `m_input_delay` | `AddInputDelay`, counted down by `HandlePad` |
| +0xda8 | `m_sounds` | `OrdersMenuSounds` (16 bytes) |
| +0xdb8 | `m_talk_time` | zeroed while the button is up and by `Enable`, grows every `Tick`; online, over 0.3 `HandlePadClosed` enters state 5 (push-to-talk), over 10 `HandlePad` leaves it |
| +0xdbc | `m_circle_was_up` | byte: set when the button is seen up; a release or a hold counts only with it |
| +0xdbd | `m_close_on_death` | byte: `Tick` calls `Disable(false)` once when it is set and the player's flag (seal +0xdd bit 4, the flag `HandlePadClosed` needs to open offline) is clear; nothing sets it (the state setter 0x4f4520 is one byte store): dead code |
| +0xdbe | `m_shutdown` | SOCOM 1's name, by role: set by `Disable(true)`; `RefreshDisplay` flashes the column while it is set |
| +0xdc0 | `m_fade_time` | SOCOM 1's name, by role: the time that flash has run (counts up; SOCOM 1 counted down) |
| +0xdc4 | `m_circle_down_time` | SOCOM 1's name: grows in `HandlePadClosed` while the button is down (offline), zeroed otherwise |
| +0xdc8 | `m_circle_down_max` | SOCOM 1's name: its limit, 0.2 from the constructor; beyond it `Enable`, the 2D off and state 6 |
| +0xdd0 | `m_level_meter` | `C2DBitmapPoly`, "action_talk.tif": the meter's group |
| +0xfc0, +0x11b0 | `m_level_bar`, `m_level_back` | the red bar sized by `CReco::GetLevel`, its black backing |

Which timer is SOCOM 1's (the user's question): SOCOM 1 had one, `m_circle_down_time`, for the
tap, the push-to-talk hold and its 10-second end, with the limit `m_circle_down_max` read from
the key "PTT_circle_down_time". Here the jobs are split. +0xdc4 / +0xdc8 keep the mechanics
(grown in the pad handler while the button is down, a member as limit, declared in SOCOM 1's
order) and so the names; +0xdb8 took the online job with SOCOM 1's 10 seconds but grows every
tick against constants. The key string is not in this image; only the constructor writes +0xdc8.

The action callbacks' five statics (tcm_actions' block 0x559fd8-0x559fe8; `g_` scheme,
invented): `g_pCurrentItem` 0x559fd8 (`SetCurrentItem` / `ClearCurrentItem`; eleven readers),
`g_SelectedTeam` 0x559fdc (byte; `ActTestTeam` stores its argument when the team exists,
`ActExecSelectTeam` writes it too, by the listing only), `g_SelectedCommand` 0x559fe0 (byte;
`ActExecCommand` stores its argument and gives the command to the selected team),
`g_pSelectedPlayer` 0x559fe4 (`ActExecSelectPlayer`: the n-th other human of the player's
side; used by the vote and mute callbacks), `g_bVoteAll` 0x559fe8 (`ActExecVoteAll` flips it
and applies it as the vote against everyone).

Still a guess: the lengths of `m_cache_name` and of `CommandCache::m_name` (0x40 in 0x35..0x44).

## The unexplained findings gone over (2026-12-19, the user's request)

Three of the six listed were already answered in later sections: the game record's +0x16 is
the 16-bit `NumNodes` beside `VersionNo` +0x14 (row 3); the keyboard's second field is the
recipient of a private message, `s_pending` is never written and `AddMappedChar` is `AddJamo`
(row 20). `CReco::m_bRecognizing` is a finding, not a question: no code sets the bit.

**`AI_STATE` is not renumbered (rows 9 and 10).** `CAiState::Create` 0x32a630 switches on the
state number and stores a vtable whose RTTI name gives the class. Against SOCOM 1's enum:

| No. | SOCOM 1 | class here | | No. | SOCOM 1 | class here |
|---|---|---|---|---|---|---|
| 0 | STATE_UNKNOWN | CAiState (0x58) | | 15 | STATE_FLEE | CAiSFlee |
| 1 | STATE_SCRIPT | CAiSScript | | 16 | STATE_PATHRECO | CAiSPathRecover |
| 2 | STATE_HOLD | CAiSHold | | 17 | STATE_RESCUED | CAiSRescued |
| 3 | STATE_AVOID | CAiSAvoid | | 18 | STATE_SUSPENDED | CAiSSuspended |
| 4 | STATE_DEPLOY | CAiSDeploy | | 19 | STATE_SHOTAT | CAiSShotAt |
| 5 | STATE_LASING | none (the default) | | 20 | STATE_RELOAD | CAiSReload |
| 6 | STATE_SURRENDER | CAiSSurrender | | 21 | STATE_NOAMMO | CAiSNoAmmo |
| 7 | STATE_RESTRAINED | **CAiSUseVehicle** | | 22 | STATE_PICKUP | CAiSPickup |
| 8 | STATE_GOTO | CAiSGoto | | 23 | STATE_HOSTAGE | CAiSHostage |
| 9 | STATE_FOLLOW | CAiSFollow | | 24 | STATE_CORPSE | **CAiSPlan** |
| 10 | STATE_BREACH | CAiSBreach | | 25 | STATE_EVENT | CAiSEvent |
| 11 | STATE_ACTION | CAiSAction | | 26 | STATE_TARGETING | CAiSTarget |
| 12 | STATE_PURSUE | CAiSPursue | | 27 | STATE_GRENADE | CAiSGrenade |
| 13 | STATE_ANIMATE | CAiSAnimate | | 28 | STATE_STUNNED | CAiSStunResponse |
| 14 | STATE_CQB | CAiSCQBAttack | | 29 | STATE_RUSH | CAiSRush |

Two slots were reused, nothing moved: 7 is the vehicle state and 24 the plan state. The names
`CAiSRestrained` is gone from this image's RTTI strings and there is no corpse state class;
`CAiSUseVehicle` and `CAiSPlan` are new strings (SOCOM 1's header already declares both, empty,
from the prototype's debug data). Accepted by the user 2026-12-19 (the coordinator's names, invented): `STATE_USEVEHICLE` for 7 and
`STATE_PLAN` for 24; they replace `STATE_RESTRAINED` and `STATE_CORPSE` in this build's enum. This also settles the "weak" numbers of row 10: 2 is `STATE_HOLD`, 8
`STATE_GOTO`, 18 `STATE_SUSPENDED`. "5 has no class" holds for SOCOM 1 too (not checked there).

**Voice channel 11 is the radio-off channel (row 17).** Every call that sets a channel:
`DMEJoinGameServer` calls `JoinChannel(11)` right after `Init(10000)`; `SetRadioChannel` gets 9
from `UISetMenuState` (the menus), 0 to 2 from `ActExecSetChannel`, 2 or
3 from 0x31bd30 and `CLoadState::Init`, and itself forces 3 for a dead player and 10 for a
spectator. Nothing passes 11 to `SetRadioChannel`. While the channel is 11 `IsChannelOpen` is
false: the static icon shows "action_no_talk2.tif", the menu item's label is "RADIO ON" (else
"RADIO OFF") and `SetPushed` stores 0. `ActExecRadioOnOff` 0x4ee110 is empty in this build
(returns 0), so the item's label works but choosing it does nothing. The channels, corrected: 0 TEAM,
1 DEFENSE, 2 OFFENSE, 3 the dead, 9 the menus, 10 spectators, 11 off. `BuildCommandTables` adds
the command "TEAM" with argument 0, "OFFENSE" with 2 and "DEFENSE" with 1, and the icon agrees
(its textures in load order: no_talk +0x80, team +0x84, offense +0x88, defense +0x8c, dead_zone
+0x90, spectators +0x94; channel 1 takes +0x8c, 2 takes +0x88). The row of `SetRadioChannel`
said "1 OFFENSE, 2 DEFENSE" from the order of the strings; corrected there.

**The vehicle's `HEALTH` key (row 18).** `CVehicleDef::Parse` 0x3e7c80 reads four tags:
"ACTIVATE" (name, 31 characters), "COLLISION_BBOX" (name, and the flag "RECURSIVE"), "TEAM".
`CVehicleDef` is 0x68 bytes: `m_name`, `m_activate`, the box name, the flag, `m_team`; there is
no health member, so the key is ignored: the data is ahead of this build's code. The release
data's `HEALTH_ROOT_NAME` is the later name of what this build reads as "ACTIVATE" (default
"healthy"), which this build's data does not have. `CTurretDef::Parse` is the only reader of
"HEALTH" in this image.

Seal +0xdd bit 4, met three times today: `SetRadioChannel` forces the dead channel 3 when it is
clear, `HandlePadClosed` needs it to open the menu offline, `OrdersMenu::Tick` closes on it. It
is the alive flag (SOCOM 1's `m_isAlive` by role).

## The provisional placements reviewed (2026-12-19, the user: "These verdicts are good")

Kept, and no longer provisional: the swap functions 0x2370e0 / 0x237130 in fts_net_game.cpp as
`CZGameState` members; the four radio icon functions in hud_mpinfobox.cpp (0x4f6bf0 is
`CWhosTalking::Init`; shared constant pool). Kept as decided: the thunks of row 19 without an
owner (the user's decision); `game/rating.cpp` (not provable, stays a guess);
`SlotList::CanSelectWeapon` 0x4f9210 in hud_weaponslot.cpp (its two callers are `SlotList`
functions of that file).

Changed: 0x4f8da0 is `SelectedSlot::SetColor(float, float, float)` of hud_weaponslot.cpp, not
`C2DString::SetFadeTimeMaxMin`. No code calls it; the one reference in the image is the word
0x557738, slot +0x78 of `SelectedSlot`'s virtual table 0x5576c0, the slot `CategorySlot` fills
with its `SetColor`. Both bodies store three floats, hence the equal bytes. SOCOM 1's
`SetFadeTimeMaxMin` 0x3a6e20 has no function here.

```tsv
0x4f8da0	new	SelectedSlot::SetColor(float r, float g, float b) (the user's decision 2026-12-19): three float stores; the only reference in the image is slot +0x78 of SelectedSlot's virtual table 0x5576c0 (word 0x557738), no direct call; the tool's exact pair with C2DString::SetFadeTimeMaxMin 0x3a6e20 is a coincidence of bytes	coordinator	2026-12-19	src/Apps/FTS/hud/hud_weaponslot.cpp
removed	0x3a6e20	C2DString::SetFadeTimeMaxMin: no function of this build is it; its exact partner 0x4f8da0 is SelectedSlot::SetColor (reached only through that class's virtual table); inlined or dropped, not looked for	coordinator	2026-12-19
```

## zrndr_iris.cpp, 0x2812f0-0x281760, and where `_decay<T>` goes (the user's decision 2026-12-19)

`_decay<f>` 0x281760 is a template instance (the prototype's symbol is weak; no debug record
names a header; `src/` does not define it): `_decay<float>(float& value, const float& goal,
float rate, float dT)`. The compiler emits it with the first unit in link order that uses it:
seal.cpp's tail in SOCOM 1, here the tail of the four functions before it, whose 0x2812f0
calls it (the seal callers, `CZSealBody::Tick` and `CSealCtrlAi::Tick`, come later).

Those functions are a unit of their own: the initialiser 0x54bd20 (only `<iostream>` Init
objects) stands between zrndr_pipe.cpp's and char_type.cpp's, and the statics 0x55957c,
0x559580 and 0x5bcb70 are used by 0x2812f0 only. It is the iris effect: an object that is a
member of `CPipe` (+1672; constructor 0x2816e0 called by the `CPipe` constructor, destructor
0x281690 by `~CPipe`), an on/off setter 0x281680 called by the tick of the zAnim command
`IRIS_EFFECT` (0x1e0f10), and the per-frame step 0x2812f0 called by `CCoreState::Tick`: it
takes the average of the capture thread's samples (0x36fcd0), turns it into a target between
two limits, eases a value toward it with `_decay`, averages the last three and writes an
overlay strength into the pipe. "Brightness" for the samples is the coordinator's reading;
the capture thread and the destructor were not read. No class name in the image.

Decided: `src/gamez/zRender/zrndr_iris.cpp` (invented, after the command and zrndr_pipe.cpp)
owns 0x2812f0-0x281760 and 0x54bd20; `_decay<f>` leaves seal.cpp. The template's source home
is noted as `zmath.h`: zRender does not include zSeal's headers, so the header must be one
both see; which one is a guess. Function and class names are not decided.

```tsv
0x2812f0-0x281760	-	the user's decision 2026-12-19 (the coordinator's proposal): the iris effect unit: the per-frame step, the setter, the destructor and the constructor of a CPipe member, and the template instance _decay<f> in its tail (emitted with the first unit that uses it; seal.cpp in SOCOM 1); own initialiser 0x54bd20 and statics 0x55957c, 0x559580, 0x5bcb70; file name invented after the zAnim command IRIS_EFFECT	coordinator	2026-12-19	src/gamez/zRender/zrndr_iris.cpp	guess
0x54bd20-0x54bd20	-	the user's decision 2026-12-19: the iris unit's static initialiser	coordinator	2026-12-19	src/gamez/zRender/zrndr_iris.cpp	guess
```

### zrndr_iris.cpp: class `CCamIris` and the bodies (2026-12-19)

The user: the class is `CCamIris` (the coordinator had `CIris`; no class name in the image).
The function names are the coordinator's, shown under `CIris` and taken as accepted with the
rename: 0x2812f0 `CCamIris::Tick()`, 0x281680 `CCamIris::SetEnabled(bool on)`, 0x281690
`CCamIris::~CCamIris()` (empty body), 0x2816e0 `CCamIris::CCamIris()`. 0x281760 stays
`_decay<f>`: `value = goal + (value - goal) * expf(rate * dT)` (expf 0x1a8e90 by the formula).

The object is `thePipe` +0x688. Members by the constructor's defaults and `Tick`'s use, not
named: +0x00 a mode (2; copied to the pipe +0x6d8, 0 when off), +0x04 the middle level (0.35),
+0x08 the low level (0), +0x0c the largest strength (100), +0x10 a curve factor (0; above 0 a
cosine curve is used), +0x14 a colour (0x80808080; pipe +0x6dc), +0x18 and +0x1c the decay
rates down (-5.0) and up (-0.667), +0x20 the sample count (16), +0x24 a byte (0), +0x28 a word
(0x69; pipe +0x6d0 with the strength as alpha), +0x2c (0x80), +0x30 the enabled byte, +0x31 a
byte handed to the capture thread (gp 0x5599e0), +0x34 the current value, +0x44 (0).
`Tick`: average of the capture samples (0x36fcd0), a goal from the two levels, `_decay` toward
it, the mean of the last three values (0x5bcb70), times the largest strength, capped at 255.
Not traced: the pipe's drawing of the overlay (so whether it brightens or darkens), the
`IRIS_EFFECT` command's writes to the members. `goal` is used unset when the average equals
the middle level (original).

### `CCamIris`'s members and `CScreenBlend` (accepted by the user 2026-12-19)

Read for this: the `IRIS_EFFECT` tick 0x1e0f10 (it writes every member from a field of the
command under its own flag bit; the command has no text parser here, so no key names), the
pipe's 0x27fb70 and 0x27fb30, the video functions 0x36ee20 / 0x36eee0 / 0x36ef00 with their
packet 0x50bac0, the capture thread 0x36feb0, the `CPipe` constructor 0x280770. Names in
SOCOM 1's lower-case scheme for `CPipe`; all invented; `m_weighted` is the user's (the
coordinator had `m_center_weighted`).

`CCamIris`, 0x58 bytes, `thePipe` +0x688:

| Offset | Member | Type | Default | Evidence |
|---|---|---|---|---|
| +0x00 | `m_passes` | int | 2 | copied to `m_blend`; 0x36ee20 kicks the packet that many times |
| +0x04 | `m_level_mid` | f32 | 0.35 | the luminance at which the goal is 0 |
| +0x08 | `m_level_low` | f32 | 0 | the luminance at which it is 1 |
| +0x0c | `m_max_alpha` | f32 | 100 | scales the mean value; the result is capped at 255 |
| +0x10 | `m_curve` | f32 | 0 | above 0 a cosine curve replaces the line |
| +0x14 | `m_color` | u32 | 0x80808080 | |
| +0x18 | `m_close_rate` | f32 | -5.0 | `_decay` rate when the value falls; the command stores -1 / seconds |
| +0x1c | `m_open_rate` | f32 | -0.667 | the rate when it rises |
| +0x20 | `m_samples` | int | 16 | capture values averaged (0x36fcd0) |
| +0x24 | `m_two_sided` | bool | false | also react above the middle level; with `m_level_low` 0 the goal is then negative and the strength is capped only from above (original) |
| +0x28 | `m_alpha_reg` | u64 | 0x80'00000069 | the GS ALPHA value: A = Cd, B = 0, C = FIX, D = Cd; `Tick` replaces FIX by the strength |
| +0x30 | `m_enabled` | bool | false | `SetEnabled` |
| +0x31 | `m_weighted` | bool | false | the capture thread's pattern: clear an even grid, set a pattern dense in the middle |
| +0x34 | `m_value` | f32 | 0 | the eased value |
| +0x38..+0x40 | not accessed | | | |
| +0x44 | `m_unused` | int | 0 | the constructor only |
| +0x48 | `m_blend` | `CScreenBlend` | | filled by `Tick`, read by `CPipe`'s 0x27fb70 each frame |

`CScreenBlend` (16 bytes; type name invented): `m_alpha_reg` +0x00 (u64), `m_passes` +0x08
(0 = off), `m_color` +0x0c. Three instances with the same three video calls: `CCamIris::m_blend`
(`CPipe` +0x6d0; the `CPipe` constructor does not touch it, which is why it is the iris's),
`CPipe::m_blur_blend` +0x6e0 (the `BLUR3D` tick 0x1e1340; reader 0x27fb30) and
`CPipe::m_unused_blend` +0x6f0 (constructor only). Corrects the note above, which had the
three words at +0x6d0 as `CPipe` members and the object as 0x48 bytes.

The effect: per pass the packet first copies the picture at half size into an off-screen
buffer (FBP 0x8c; the capture thread reads it back), then draws a blended sprite. With the
default ALPHA value the result is Cd * (1 + FIX / 128): a dark picture is brightened, slowly
up (1.5 s) and quickly down (0.2 s). `_decay`'s second float is the frame time 0x5c80dc
(written by `zVid_Swap`). expf, cosf and sinf are exact pairs.

## The short runs: 254 functions in 118 runs (from 2026-12-19)

Sorted by the coordinator into five kinds: A follows from a decision already made (10 runs, 18
functions), B static initialisers (12, 22), C tiny emitted inlines interleaved between two
files (about 45, 80), D small functions at a file boundary (about 35, 70), E groups that look
like a unit of their own (about 16, 64). The user accepted that order. The table of runs:
`build/apache-proto/cleanup/shortruns.py all`.

### Batch A (accepted by the user 2026-12-19)

Owners as in the rows below. Names: 0x2405c0 `CMsgEditor::Clear()`, 0x2856b0
`CCharacterWeap::CCharacterWeap()`, 0x286f50 `CPickup::Dump()` (weak: a walk over the ammo
pickup's entries with no effect, called in each branch of `HandlePickupAck`; read as a debug
print compiled out), 0x2044a0 `CScriptArchive::ReadMotionRdr()` (SOCOM 1's removed free
function), 0x205320 `CScriptArchive::ClearAnimTable()`, 0x205370
`CScriptArchive::SetAnimTable()`, 0x54b0f0 `__sinit_fts_net_turret.cpp`. Without a name:
0x445de0 (an 8-byte library inline) and 0x549ce0 (MSL's ctype table initialiser; its file is
not known). 0x364280-0x3642b0 keep SOCOM 1's `CTextureRelocMgr` names.

```tsv
0x2405c0-0x2405c0	-	the user's decision 2026-12-19 (batch A of the short runs): CMsgEditor::Clear, that file on both sides	coordinator	2026-12-19	src/gamez/zFTS/fts_msgEditor.cpp	
0x2856b0-0x2856b0	-	the user's decision 2026-12-19 (batch A of the short runs): the CCharacterWeap constructor, that file on both sides	coordinator	2026-12-19	src/gamez/zCharacter/char_type.cpp	
0x286f50-0x286f50	-	the user's decision 2026-12-19 (batch A of the short runs): CPickup::Dump, that file on both sides (an earlier checker called it a zSeal-side helper; its object is the pickup)	coordinator	2026-12-19	src/gamez/zEntity/pickup_main.cpp	
0x364070-0x3642b0	-	the user's decision 2026-12-19 (batch A of the short runs): C2DString::FormatText and four emitted 8-byte CTextureRelocMgr inlines, that file on both sides	coordinator	2026-12-19	src/gamez/zTwoD/c2dstring.cpp	
0x445de0-0x445de0	-	the user's decision 2026-12-19 (batch A of the short runs): an emitted library inline used by the chat unit's deque only, that file on both sides	coordinator	2026-12-19	src/gamez/zLobby/lobby_chat.cpp	
0x2044a0-0x205370	-	the user's decision 2026-12-19 (batch A of the short runs): three CScriptArchive members directly before the range 0x205410-0x205720 of that file	coordinator	2026-12-19	src/gamez/zBone/bone_archive.cpp	
0x359040-0x3591f0	-	the user's decision 2026-12-19 (batch A of the short runs): C2DFontKorean::AddPart and Compose, directly before that file's code	coordinator	2026-12-19	src/gamez/zTwoD/ztwod_font.cpp	
0x54b0f0-0x54b0f0	-	the user's decision 2026-12-19 (batch A of the short runs): the turret replication unit's static initialiser (its CSTable and pending vector)	coordinator	2026-12-19	src/gamez/zFTS/fts_net_turret.cpp	
0x18d200-0x18d370	-	the user's decision 2026-12-19 (batch A of the short runs): basic_string replace and assign between MSL code	coordinator	2026-12-19	provider:MSL	
0x549ce0-0x549ce0	-	the user's decision 2026-12-19 (batch A of the short runs): the initialiser of MSL's ctype mask table	coordinator	2026-12-19	provider:MSL	
```

### A defect in the record found and repaired (2026-12-19)

215 settled rows of the tenth wave (checker g36, commit 62cc336c) had a stray "||" in the owner
cell: 122 as a suffix of a real path ("...zNetMedius.cpp ||", 65 rows; vis_ripplefx.cpp 26;
zui_skb_srv.cpp 10; others) and 93 as the whole cell. The map showed those strings as owners,
so the suffixed files were split in two and the 93 looked placed. Repaired by
`build/apache-proto/cleanup/fix_pipes.py` (suffix stripped, bare cell emptied); the map has no
"||" left. The count of unowned functions did not change: the 93 now take the tool's guess by
position (flag `owner-guess`: a new function between two paired functions of one file), 59 of
them zui_skb.cpp. That guess is not a decision: the Korean input code 0x411ea0-0x415c60 has
its own initialiser 0x54f500, so it is a unit of its own inside zui_skb.cpp's span (the
earlier placement B1 proposed `zui_skb_korean.cpp`); open.

### Batch B, first part: ten static initialisers (accepted by the user 2026-12-19)

Each is placed in the unit whose statics it builds and named `__sinit_<file>.cpp`, SOCOM 1's
scheme. The file names are SOCOM 1's (ztwod_messageq, st_shutdown, st_reboot), the user's list's
(fts_msgEditor, fts_patch) or invented earlier in this lane (fts_mpmission, seal_aiparams,
seal_aigroup, seal_aiturret, zsnd_ambient). 0x54b250 and 0x54e190 are placed by order only
(weak). No SOCOM 1 initialiser was found paired for the three SOCOM 1 files. Held back, the
unit itself undecided: 0x54f500 (Korean input), 0x54e890 (a zUtil global vector), and the five
lobby initialisers 0x54ff70, 0x54ffb0, 0x5500a0, 0x550350, 0x5503f0.

```tsv
0x54ac80-0x54ac80	-	the user's decision 2026-12-19 (batch B of the short runs): static initialiser, builds the message queue's array	coordinator	2026-12-19	src/gamez/zTwoD/ztwod_messageq.cpp	
0x54b180-0x54b180	-	the user's decision 2026-12-19 (batch B of the short runs): static initialiser, registers the mission list's destructor 0x23fc00, which that file owns	coordinator	2026-12-19	src/gamez/zFTS/fts_mpmission.cpp	
0x54b1e0-0x54b1e0	-	the user's decision 2026-12-19 (batch B of the short runs): static initialiser, sets the two floats CMsgEditor::Init reads	coordinator	2026-12-19	src/gamez/zFTS/fts_msgEditor.cpp	
0x54b250-0x54b250	-	the user's decision 2026-12-19 (batch B of the short runs): static initialiser, by order only, the last unit before game_main.cpp: weak	coordinator	2026-12-19	src/gamez/zFTS/fts_patch.cpp	
0x54e190-0x54e190	-	the user's decision 2026-12-19 (batch B of the short runs): static initialiser, by order only, the unit between ai_target.cpp and seal_aigroup.cpp: weak	coordinator	2026-12-19	src/gamez/zSeal/seal_aiparams.cpp	
0x54e1e0-0x54e1e0	-	the user's decision 2026-12-19 (batch B of the short runs): static initialiser, builds the group list	coordinator	2026-12-19	src/gamez/zSeal/seal_aigroup.cpp	
0x54e260-0x54e260	-	the user's decision 2026-12-19 (batch B of the short runs): static initialiser, the unit of CAiSUseVehicle	coordinator	2026-12-19	src/gamez/zSeal/seal_aiturret.cpp	
0x54e600-0x54e600	-	the user's decision 2026-12-19 (batch B of the short runs): static initialiser, registers the destructor 0x34d0b0 of the three sound vectors, which that file owns	coordinator	2026-12-19	src/gamez/zSound/zsnd_ambient.cpp	
0x552780-0x552780	-	the user's decision 2026-12-19 (batch B of the short runs): static initialiser, uses that file's data 0x606990	coordinator	2026-12-19	src/Apps/FTS/state/st_shutdown.cpp	
0x5527e0-0x5527e0	-	the user's decision 2026-12-19 (batch B of the short runs): static initialiser, the next file in order	coordinator	2026-12-19	src/Apps/FTS/state/st_reboot.cpp	
```

### The Korean input unit: zui_skb_korean.cpp (the user's decision 2026-12-19)

0x411ea0-0x415c60 (77 functions, all new) is a unit of its own between zui_skb.cpp and
zui_skb_srv.cpp: its initialiser 0x54f500 stands between theirs, and its data block
0x5dfb70-0x5dfbb4 (the CompleteCharacter table, the productions vector) lies between theirs
and has no other users. No file name in the image; `zui_skb_korean.cpp` is invented (the
earlier placement B1's proposal, accepted).

```tsv
0x411ea0-0x415c60	-	the user's decision 2026-12-19: the Korean input unit (own initialiser 0x54f500 and data block 0x5dfb70-0x5dfbb4 between zui_skb.cpp's and zui_skb_srv.cpp's); file name invented	coordinator	2026-12-19	src/gamez/zUI/zui_skb_korean.cpp	
0x54f500-0x54f500	-	the user's decision 2026-12-19: __sinit_zui_skb_korean.cpp (SOCOM 1's scheme, after an invented file name)	coordinator	2026-12-19	src/gamez/zUI/zui_skb_korean.cpp	
```

## The lobby span 0x42f910-0x44ffa0: ten units, not one (worked out 2026-12-19; nothing decided)

The map has 443 functions here, nearly all as zNetMedius.cpp (by their SOCOM 1 symbols or by
position). The span holds seven static initialisers, so SOCOM 1's file was split. Evidence
used: (1) the initialisers and what each builds; `FUN_00181de0(object, destructor, record)`
is the registration, and the "CSTable" blocks the earlier rows name before each object are
its 16-byte records, not tables; (2) each unit's code ends with its template instances,
in-class functions and registered destructors (the weak tail), and ordinary code after a tail
starts the next unit; (3) the small-data statics 0x559cbc-0x559d98 follow the text order
(`gpuse.py`); (4) the callers of the functions at each boundary (`refs.py`): a function whose
first caller by link order is an earlier unit is not an emitted inline. SOCOM 1's function
order is not kept inside the pieces (`s1order.py`), so it marks nothing.

| unit | range | functions | initialiser | content | tail |
| --- | --- | --- | --- | --- | --- |
| A | 0x42f910-0x4300b0 | 11 | none | SyncGameClock, MediusConnectionIndex, UnInit, the UI variable registration 0x42fa50, ReleaseUIResources | six vector frees 0x42fdb0-0x430030 |
| B | 0x4300b0-0x431f80 | 41 | 0x54ff30, the lobby object 0x5e8c40 (paired with SOCOM 1's __sinit_zNetMedius.cpp) | CZNetwork::zNetClose, the handler dispatch 0x4300f0, Tick, Open, cbConnect, Init, GetKeyPair | ~CZOnlineLobby, the deque<LOBBY_STATE> code |
| C | 0x431f80-0x436090 | 62 | 0x54ff70, the room DB 0x5e8df0 | RoomGame makers, GAME_INFO_DETAILS, game list and filters, rooms and room list, BriefingRoom, the two sorts | vector deleters, ~BriefingRoomDB; `lobby_roomlist.cpp` (the string, used by ~BriefingRoom) |
| D | 0x436090-0x43a480 | 79 | 0x54ffb0, four clan lists | clan messages, roster, invitations, clan stats, the team-game globals | sort instance, four DB destructors |
| E | 0x43a480-0x43cfa0 | 36 | 0x5500a0, four ladder lists | clan ladder and player ladder requests and displays | sort instances, two DB destructors |
| F | 0x43cfa0-0x442880 | 46 | none | the handler table fill 0x43cfa0, the LOBBY_STATE handlers and their callbacks, the player info screen, the room player list | sort and insert of MediusLobbyWorldPlayerListResponse |
| G | 0x442880-0x446080 | 48 | 0x5501e0, the two chat deques | two empty functions, number-list formatting, RecoverFromNetError, Bailout, LookupMediusCallbackStatus, SendChat and the chat | the chat deque code, its destructor |
| H | 0x446080-0x4495f0 | 48 | 0x550350, the BriefingRoom object 0x5e9160 | JoinAsSpectator, the joined count, game player list, announcements, policy, game valves, mission sequence, JoinGame, random game, CreateGame, stats, Register, Login, PasswordSecurity | none (its templates were emitted by C) |
| I | 0x4495f0-0x44fcf0 | 64 | 0x5503f0, CAcctDB 0x5e9300, server and universe lists | CZUniversInformationServer::CAcctDB (RTTI name), CSMGetServerList, the universe list, account lookups | vector code, three destructors, three thunks |
| J | 0x44fcf0-0x44ffa0 | 8 | none | the Medius wrappers (close, disconnect, update, connect, InitializeBare), cbErrorMessage, cbBuddyGetPermission | none |

Not sure: a unit without templates has no tail, so H may be more than one unit, and J may be
the head of lobby_buddies.cpp (cbBuddyGetPermission uses its pending list) rather than a unit.
G's front (0x442880-0x4432b0, errors and status) and its chat part are one unit only because
no tail separates them. The user's lobby_chat.cpp range starts at 0x444a80, inside G's tail.
`CLobbyFileIO` and `lobby_file.cpp` have no trace in the image (the only class names here:
RoomGame, BriefingRoom, CZUniversInformationServer::CAcctDB, CSMGetServerList).

### The lobby span: the weak spots tested with the string pools (2026-12-19; nothing decided)

New evidence, `lobby_strs.py`, `lobby_links.py`, `fnrefs.py` (scratch): the read-only data each
function uses. Each unit has its own block of string literals, in the order of the text
(0x533028-0x535a28 for this span, the units' blocks disjoint and in link order). Inside a unit
an ordinary function's literal is pooled (one copy, shared by its users: `%d` by five functions
of D, `MP_PLAYER_NOT_FOUND` by four); units D, C, F and K (79, 62, 46 and 34 functions) have no
literal twice. So a literal shared by two ordinary functions puts them in one unit, and a
literal that exists twice separates its users. Template instances carry their own copies
(`Memory allocation failure` six times), so they prove nothing. No tie is not a boundary.

Corrections to the table above:
- **A and B are one unit.** `CZOnlineLobby::Init` 0x430720 uses the empty string 0x5330a8,
  which lies inside the literal run of the UI variable registration 0x42fa50 (between
  "MEDIUS_MOTD" and "MEDIUS_CLAN_MESSAGES"). So the six vector frees 0x42fdb0-0x430030 stand
  in the middle of a unit: template instances are not always at a unit's end, and a "tail"
  alone is weak evidence. (The earlier line naming `cbConnect` 0x430710 as the user was a
  fault of `absuse.py`, which is one row early there.)
- **H is at least two units.** "BSEALLISTVAR", "BTERRLISTVAR", "BSPECLISTVAR" exist twice:
  0x534ec8.. used by cbGameWorldPlayerListCallback 0x446360 and 0x535108.. used by JoinGame
  0x447330. The game valve function 0x446bf0 shares six literals with JoinGame, and 0x446660
  shares three statics with 0x446220 and 0x446360. So the cut lies at 0x4466c0, 0x4469a0 or
  0x446bf0 (before GetAnnouncements, before GetUsagePolicy, or before the valves); nothing
  narrows it further. The first part (the joined count and the game player list) has no
  initialiser; it is a unit of its own or the end of G.
- 0x5336a0 (16 zero bytes at the end of C's block, used by C, by lobby_lan.cpp and by H's
  initialiser) is a global object, not a literal.

Boundaries and what holds them:

| boundary | evidence | strength |
| --- | --- | --- |
| B/C near 0x431f80 | two initialisers; C's block holds the string `lobby_roomlist.cpp`; the four RoomGame functions 0x431f80-0x4320b0 are C's by theme only | sure within four functions |
| C/D 0x436090, D/E 0x43a480, E/F 0x43cfa0 | the destructors each initialiser registers are the unit's last functions; literals twice across each pair | sure |
| F/G 0x442880 | "MP_MEDIUS_ERROR" twice (ConnectErrorStateHandler 0x43e110, RecoverFromNetError 0x442a30); the first literal of G's block is used by 0x442890; 0x442880 and 0x442a20 are not emitted inlines (their first callers are earlier units) | sure within 0x442880-0x442a30 |
| inside G at 0x4432b0 | none: no tie and no double literal between the error code and the chat | open |
| G/H 0x446080 | two initialisers; but H's first part may be G's end | open |
| inside H | the three double literals | sure a cut exists; three candidate places |
| inside H at 0x4483f0 (stats, Register, Login) | none; PasswordSecurity 0x449580 shares the empty string 0x535288 with 0x449310, so 0x448630-0x449580 hang together | open |
| H/I 0x4495f0 | two initialisers; "$~" twice | sure |
| I/J 0x44fcf0 | I's registered destructors and thunks end there; "MP_MEDIUS_ERROR" a third time in cbErrorMessage | sure |
| J/K 0x44ffa0 | none: J's two literals stand directly before K's block; cbBuddyGetPermission uses K's pending list | open |

### The lobby span: first decisions (the user 2026-12-19)

- AB, 0x42f910-0x431f80, stays `src/gamez/zNetwork/zNetMedius.cpp` (the lobby object, Tick, Open,
  Init; its initialiser 0x54ff30 is SOCOM 1's pair). The seven functions without an owner in it
  (the six vector frees and the handler dispatch 0x4300f0) and `CZNetwork::zNetClose` 0x4300b0
  (zNetDme.cpp by its SOCOM 1 symbol, here inside this unit) go with it.
- G is cut by theme at 0x4432b0, though nothing in the image separates the parts: the front,
  0x442880-0x4432b0 (two empty functions, the number-list formatting, RecoverFromNetError,
  Bailout, the two result checks, LookupMediusCallbackStatus), is `lobby_status.cpp` (the user's
  name, invented); the chat, 0x4432b0-0x446080 with the initialiser 0x5501e0, is lobby_chat.cpp,
  which so starts at 0x4432b0 and not at 0x444a80.
- I, 0x4495f0-0x44fcf0 with the initialiser 0x5503f0, is `lobby_file.cpp` (the user's list;
  a guess: the only lobby unit that loads and saves a file).
C, D, E, F, H and J are not decided.

```tsv
0x42f910-0x431f70	-	the user's decision 2026-12-19: the first lobby unit (SyncGameClock to the deque<LOBBY_STATE> code) is one unit by the shared empty string 0x5330a8 (0x42fa50 and Init) and stays zNetMedius.cpp; CZNetwork::zNetClose 0x4300b0 stands inside it	coordinator	2026-12-19	src/gamez/zNetwork/zNetMedius.cpp	
0x442880-0x4432a0	-	the user's decision 2026-12-19 (the user's file name, invented): error recovery and status lookup, cut from the chat by theme (no evidence separates them)	coordinator	2026-12-19	src/gamez/zLobby/lobby_status.cpp	guess
0x4432b0-0x446070	-	the user's decision 2026-12-19: the chat (SendChat to the chat deque code), the unit of the initialiser 0x5501e0	coordinator	2026-12-19	src/gamez/zLobby/lobby_chat.cpp	
0x4495f0-0x44fce0	-	the user's decision 2026-12-19 (file name from the user's list, a guess): CZUniversInformationServer::CAcctDB, CSMGetServerList, the server and universe lists	coordinator	2026-12-19	src/gamez/zLobby/lobby_file.cpp	guess
0x5503f0-0x5503f0	-	the user's decision 2026-12-19: __sinit_lobby_file.cpp (SOCOM 1's scheme): builds CAcctDB 0x5e9300 and the server and universe lists	coordinator	2026-12-19	src/gamez/zLobby/lobby_file.cpp	guess
```

### The lobby span: H is three units (2026-12-19; nothing decided)

Asked by the user for more evidence on H. Found: H holds **two pooled empty strings**. 0x5350d8
is used by JoinGame 0x447330 and DoJoinRandomGame 0x447fc0; 0x535288 by the stats decoder
0x448630, Register 0x448ae0, Login 0x448d50, cbGetPlayerStats 0x449090, the stats encoder
0x449310 and PasswordSecurity 0x449580. One unit pools the empty string (zNetMedius.cpp: one
copy for 0x42fa50 and Init), so the game code and the stats and account code are two units.
With the three double UI variable names found before, H is three:

| part | range | holds | fixed by |
| --- | --- | --- | --- |
| Ha | 0x446080 to cut 1 | JoinAsSpectator, the joined count, the game player list | three statics shared by 0x446220, 0x446360, 0x446660 |
| Hb | cut 1 to cut 2 | the game valves, mission sequence, JoinGame, the random game, CreateGame; the initialiser 0x550350 (its BriefingRoom object is used by 0x447330, 0x447e20, 0x447fc0) | six literals shared by 0x446bf0 and JoinGame, one by CreateGame |
| Hc | cut 2 to 0x4495f0 | stats, Register, Login, player description, PasswordSecurity | the empty string 0x535288 from 0x448630 to 0x449580; the buffers 0x5e9200-0x5e92a8 (used by 0x448630-0x448d50) lie after Hb's object and before lobby_file.cpp's |

Cut 1 is 0x4466c0, 0x4469a0 or 0x446bf0 (GetAnnouncements and its callback, GetUsagePolicy and
its callback are tied to neither side). Cut 2 is between CreateGame 0x448170 and 0x448630:
BanSelfFromGame 0x448350 and its callback, the end-of-game stats update 0x4483f0, the stats
record fill 0x448490 and the stats refresh 0x4485b0 are tied to neither side by literals; by
content 0x4483f0-0x4485b0 are stats code (they use the records 0x5e8900.. that 0x449090 and
0x449310 use), which puts cut 2 at 0x4483f0. Tried without result: padding and non-text items
in the read-only data (`rogaps.py`: literals are aligned by their size, no unit marker), the
small statics (they are globals used across units).

### The lobby span: the rest decided (the user 2026-12-19)

The user accepted H's three parts with the cuts 0x4466c0 and 0x4483f0 and the coordinator's
names; the answer is read as covering the coordinator's picks for C, D, E, F and J as well
(said so to the user). Only `lobby_roomlist.cpp` is in the image; the other names are invented.
The span is now: zNetMedius.cpp 0x42f910, lobby_roomlist.cpp 0x431f80, lobby_clan.cpp 0x436090,
lobby_ladder.cpp 0x43a480, lobby_state.cpp 0x43cfa0, lobby_status.cpp 0x442880, lobby_chat.cpp
0x4432b0, lobby_playerlist.cpp 0x446080, lobby_game.cpp 0x4466c0, lobby_account.cpp 0x4483f0,
lobby_file.cpp 0x4495f0, lobby_buddies.cpp 0x44fcf0, lobby_lan.cpp 0x451850. Left as guesses:
cut 1 of H (0x4466c0, 0x4469a0 or 0x446bf0), the status and chat cut, and whether the Medius
wrappers are a unit of their own.

```tsv
0x431f80-0x436010	-	the user's decision 2026-12-19: RoomGame makers, the game list and its filters, the room list, BriefingRoom and BriefingRoomDB; the unit of the initialiser 0x54ff70; the file name is in the image (the string 0x5335e0 in this unit's block, used by ~BriefingRoom)	coordinator	2026-12-19	src/gamez/zLobby/lobby_roomlist.cpp	
0x436090-0x43a400	-	the user's decision 2026-12-19: clan messages, roster, invitations, clan stats and the team-game globals; the unit of the initialiser 0x54ffb0, ending with its four registered destructors; file name invented	coordinator	2026-12-19	src/gamez/zLobby/lobby_clan.cpp	guess
0x43a480-0x43cf20	-	the user's decision 2026-12-19: the player and clan ladders; the unit of the initialiser 0x5500a0, ending with its two registered destructors; file name invented	coordinator	2026-12-19	src/gamez/zLobby/lobby_ladder.cpp	guess
0x43cfa0-0x442530	-	the user's decision 2026-12-19: the LOBBY_STATE handler table fill, the handlers and their callbacks, the player info screen, the room player list; no initialiser; file name invented	coordinator	2026-12-19	src/gamez/zLobby/lobby_state.cpp	guess
0x446080-0x446660	-	the user's decision 2026-12-19: the JoinAsSpectator test, the joined count and the game player list (part Ha of H, cut from the game code by the three double UI variable names); no initialiser; file name invented	coordinator	2026-12-19	src/gamez/zLobby/lobby_playerlist.cpp	guess
0x4466c0-0x4483e0	-	the user's decision 2026-12-19: announcements and usage policy (placed here by choice, tied to neither side), the game valves, mission sequence, JoinGame, the random game, CreateGame, BanSelfFromGame (part Hb of H); the unit of the initialiser 0x550350; file name invented	coordinator	2026-12-19	src/gamez/zLobby/lobby_game.cpp	guess
0x4483f0-0x449580	-	the user's decision 2026-12-19: stats, Register, Login, player description, PasswordSecurity (part Hc of H, cut from the game code by the two pooled empty strings; the cut at 0x4483f0 by content); no initialiser; file name invented	coordinator	2026-12-19	src/gamez/zLobby/lobby_account.cpp	guess
0x44fcf0-0x44ff10	-	the user's decision 2026-12-19: the Medius wrappers (close, disconnect, update, connect, InitializeBare), cbErrorMessage and cbBuddyGetPermission joined to lobby_buddies.cpp, which so starts at 0x44fcf0 (no evidence separates them; cbBuddyGetPermission uses its pending list); replaces the 2026-12-18 reading that kept cbBuddyGetPermission with zNetMedius.cpp	coordinator	2026-12-19	src/gamez/zLobby/lobby_buddies.cpp	guess
0x54ff70-0x54ff70	-	the user's decision 2026-12-19: __sinit_lobby_roomlist.cpp (SOCOM 1's scheme): registers ~BriefingRoomDB for the room DB 0x5e8df0	coordinator	2026-12-19	src/gamez/zLobby/lobby_roomlist.cpp	
0x54ffb0-0x54ffb0	-	the user's decision 2026-12-19: __sinit_lobby_clan.cpp (SOCOM 1's scheme, after an invented file name): the four clan lists	coordinator	2026-12-19	src/gamez/zLobby/lobby_clan.cpp	guess
0x5500a0-0x5500a0	-	the user's decision 2026-12-19: __sinit_lobby_ladder.cpp (SOCOM 1's scheme, after an invented file name): the four ladder lists	coordinator	2026-12-19	src/gamez/zLobby/lobby_ladder.cpp	guess
0x550350-0x550350	-	the user's decision 2026-12-19: __sinit_lobby_game.cpp (SOCOM 1's scheme, after an invented file name): the BriefingRoom object 0x5e9160	coordinator	2026-12-19	src/gamez/zLobby/lobby_game.cpp	guess
```

### The Medius wrappers: lobby_medius.cpp (the user's name 2026-12-19)

The user asked whether 0x44fcf0-0x44ff10 can be a file of its own, `lobby_medius.cpp`. Checked:
nothing ties the eight functions to the buddy code and nothing contradicts a unit. No function
of lobby_buddies.cpp calls a wrapper (callers: zNetMedius.cpp, lobby_state.cpp,
lobby_status.cpp, lobby_file.cpp, zNetDme.cpp's zNetUpdate, zanim_menu.cpp); the buddy code
uses neither their two statics (gp 0x559d8c, 0x559d90) nor their two literals. The one link
the other way is cbBuddyGetPermission 0x44ff10, which uses the pending list 0x5e9460 and its
Add 0x451020, as lobby_state.cpp's 0x43f7c0 uses the buddy list from outside. It stays with the
wrappers: it is the last of the eight, after cbErrorMessage, and InitializeBare's wrapper
0x44fe70 takes the address of both. lobby_buddies.cpp starts at 0x44ffa0 again. No initialiser;
the file name is invented and the unit itself is still a guess (no evidence either way).

```tsv
0x44fcf0-0x44ff10	-	the user's decision 2026-12-19 (the user's file name, invented): the Medius wrappers (close, disconnect, update, connect, InitializeBare) with cbErrorMessage and cbBuddyGetPermission as a unit of their own; nothing ties them to lobby_buddies.cpp (none of its functions calls them or uses their statics or literals), nothing proves the unit either	coordinator	2026-12-19	src/gamez/zLobby/lobby_medius.cpp	guess
```

### Batch C of the short runs: 32 runs inside one file (accepted by the user 2026-12-19)

`runctx.py` (scratch): a run whose eight owned functions before and after are led by one file
is inside that file; its nearest neighbour was a stray template instance that keeps another
file's name from its SOCOM 1 pair. 58 functions: 31 emitted library helpers without a name, 26
named (in their rows; the vtable reading for `CZSealBody::IsAi` and `GetSealCtrlAi`: slots +0x2c
IsPlayer, +0x30 IsAi, +0x34 IsRemote, +0x38 GetSealCtrlAi in the vtables of CSealCtrl,
CSealCtrlAi, CSealCtrlCopy, CRemoteCtrl and CSealCtrlSquirm), one game function without a
name (0x33d4d0). Held out: 0x207b30 (sets the defaults of the animation record 0x207710
computes on; the two go together with the boundary runs).

```tsv
0x1b11c0-0x1b1220	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zAI/ai_events.cpp	
0x1b31c0-0x1b3210	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zAI/ai_astar.cpp	
0x1b3280-0x1b32a0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zAI/ai_astar.cpp	
0x1b3a40-0x1b3a40	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zAI/ai_astar.cpp	
0x1b3ae0-0x1b3ae0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zAI/ai_astar.cpp	
0x1b3b10-0x1b3b10	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zAI/ai_astar.cpp	
0x1cb7d0-0x1cb7e0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zAI/ai_maps.cpp	
0x1ccda0-0x1ccda0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zAI/ai_maps.cpp	
0x1cce10-0x1cce10	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zAI/ai_maps.cpp	
0x1cce40-0x1cce40	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zAI/ai_maps.cpp	
0x1d6690-0x1d6690	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zAI/ai_mapwalk.cpp	
0x1e8d40-0x1e8d40	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zAnim/zanim_set.cpp	
0x20bc80-0x20bca0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zBody/body.cpp	
0x20c780-0x20c9a0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zBody/body.cpp	
0x21ff30-0x21ff30	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zFTS/fts_mission.cpp	
0x245aa0-0x245ac0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zGraph/graph_tree.cpp	
0x2b59f0-0x2b5a30	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zSeal/seal_body.cpp	
0x2b5a70-0x2b5ab0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zSeal/seal_body.cpp	
0x2d27c0-0x2d27c0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zSeal/seal_control.cpp	
0x2d2880-0x2d2880	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zSeal/seal_control.cpp	
0x31deb0-0x31ded0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zSeal/seal_unit.cpp	
0x31def0-0x31df00	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zSeal/seal_unit.cpp	
0x31f8e0-0x31f920	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zSeal/seal_unit.cpp	
0x31f9d0-0x31f9e0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zSeal/seal_unit.cpp	
0x32adf0-0x32af90	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zSeal/seal_aistate.cpp	
0x32afb0-0x32afe0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zSeal/seal_aistate.cpp	
0x33b330-0x33b330	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zSeal/seal_airesponse.cpp	
0x33d4d0-0x33d4e0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zSeal/seal_sensors.cpp	
0x364a30-0x364a30	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zTwoD/ztwod_bitmap.cpp	
0x3ebfa0-0x3ebfa0	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zUI/zui.cpp	
0x40a730-0x40a730	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zUI/zui_cleanup.cpp	
0x40a780-0x40a780	-	the user's decision 2026-12-19 (batch C of the short runs): inside this file by the eight owned functions on each side	coordinator	2026-12-19	src/gamez/zUI/zui_cleanup.cpp	
```

### Boundary runs, group 1: below 0x230000 (the user 2026-12-19)

31 functions in 16 runs, shown to the user with address, name and file. The user chose
`ai_vis.cpp` for the visibility weighting (after asking whether that file exists: it does not,
in the image, the lists or SOCOM 1); the answer is read as accepting the rest of the group
(said so to the user). 21 names, in their rows; without a name: the library pieces, the two
CUIVariable thunks, 0x1ff790 (a single load) and 0x2115d0 (helper of 0x2118f0, not read).
Read from callers and earlier rows only, not their bodies: 0x1c76c0, 0x1d7f10, 0x211390.

```tsv
0x1801c8-0x1801d0	-	the user's decision 2026-12-19 (boundary runs, group 1): _exit and _root, paired symbols after the entry point	coordinator	2026-12-19	provider:SCE crt0	
0x1b6590-0x1b6590	-	the user's decision 2026-12-19 (boundary runs, group 1): the cell reset the CAiCell constructor after it calls	coordinator	2026-12-19	src/gamez/zAI/ai_cell.cpp	
0x1c69b0-0x1c6b90	-	the user's decision 2026-12-19 (boundary runs, group 1): two vector<CAiPath::point> instances among that file's	coordinator	2026-12-19	src/gamez/zAI/ai_path.cpp	
0x1c75b0-0x1c76c0	-	the user's decision 2026-12-19 (boundary runs, group 1): three CAiMaps functions before FindTraversableNeighbor and SetOccupied	coordinator	2026-12-19	src/gamez/zAI/ai_maps.cpp	
0x1d3170-0x1d3170	-	the user's decision 2026-12-19 (boundary runs, group 1): part of that file's vector_deleter<CVehicleRdrEntry> destructor	coordinator	2026-12-19	src/gamez/zVehicle/vehicle_main.cpp	
0x1d7e80-0x1d7e80	-	the user's decision 2026-12-19 (boundary runs, group 1): the layer constructor after four functions that cite ai_maplayer.cpp	coordinator	2026-12-19	src/gamez/zAI/ai_maplayer.cpp	
0x1d7f10-0x1d8250	-	the user's decision 2026-12-19 (boundary runs, group 1): the visibility weighting CSealCtrl::ComputeVisibility uses, a new file (the user's name, invented; no ai_vis name in the image, the lists or SOCOM 1; SOCOM 1's ai_vismap.cpp is removed in this build, all 18 functions)	coordinator	2026-12-19	src/gamez/zAI/ai_vis.cpp	
0x1ff790-0x1ff790	-	the user's decision 2026-12-19 (boundary runs, group 1): a one-word getter used by _countKeys before it and CKey::CountKeys	coordinator	2026-12-19	src/gamez/zArchive/zar_main.cpp	
0x201630-0x201630	-	the user's decision 2026-12-19 (boundary runs, group 1): part of the vector_deleter<CKey> destructor	coordinator	2026-12-19	src/gamez/zArchive/zar_main.cpp	
0x207710-0x207710	-	the user's decision 2026-12-19 (boundary runs, group 1): CZBodyAnim::SetMultiplier before GetMaxVelocity and Setup	coordinator	2026-12-19	src/gamez/zBody/body.cpp	
0x207b30-0x207b30	-	the user's decision 2026-12-19 (boundary runs, group 1): sets CZBodyAnim's fields and callback indexes to defaults, between CZBodyAnim functions (an earlier checker read it as zSoftImage code by its caller, the CZSIScriptCommon constructor)	coordinator	2026-12-19	src/gamez/zBody/body.cpp	
0x211390-0x2118f0	-	the user's decision 2026-12-19 (boundary runs, group 1): three CAppCamera helpers (callers GetTetherCamPoints and FTSTick) before StopHeartbeat	coordinator	2026-12-19	src/gamez/zCamera/camera.cpp	
0x22a9a0-0x22a9b0	-	the user's decision 2026-12-19 (boundary runs, group 1): two thunks of CUIVariable's vtable after that file's CUIVariable vector code	coordinator	2026-12-19	src/gamez/zFTS/fts_mission.cpp	
0x22c950-0x22c9f0	-	the user's decision 2026-12-19 (boundary runs, group 1): the EXECUTE_ACTION command; its parser cites fts_action.cpp	coordinator	2026-12-19	src/gamez/zFTS/fts_action.cpp	
0x22de10-0x22de70	-	the user's decision 2026-12-19 (boundary runs, group 1): four emitted C2D in-class virtuals among those emitted in that unit	coordinator	2026-12-19	src/gamez/zTwoD/ztwod_messageq.cpp	
0x22f990-0x22f990	-	the user's decision 2026-12-19 (boundary runs, group 1): deletes the network objects, before ftsNetworkGameUninit	coordinator	2026-12-19	src/gamez/zFTS/fts_network.cpp	
```

Group 1, the bodies read afterwards (2026-12-19, on the user's instruction to read whatever a
name rests on): 0x1c76c0, 0x1d7f10, 0x211390 and 0x2115d0; the readings are in their rows.
The names hold; `CAiVisibility::Compute` takes no arguments; 0x211390's object is a tether
record, not shown to be `CAppCamera`; 0x2115d0 picks the seal nearest to the camera's view
line (name proposed to the user, not yet accepted).

0x2115d0 is `CAppCamera::SpectateNearestInView()` (accepted by the user 2026-12-19). 0x211390:
the user keeps it a `CAppCamera` member only if it works on a `CAppCamera` instance. It does
not: `GetTetherCamPoints` passes `this + 0x94`, a 0x18-byte sub-object of the camera that
SOCOM 1's class does not have. The name `CAppCamera::GetTetherCamRotation` is withdrawn; a
name for the sub-object's class and the method is open.

0x211390 is `CTetherOrbit::Update(f32 dT, const CMatrix*, CMatrix*)` (accepted by the user
2026-12-19; class and method invented). `CTetherOrbit` is the 0x18-byte member of `CAppCamera`
at +0x94: a word +0x00 (not touched here), three angles +0x04..+0x0c, the accumulated yaw input
+0x10 and pitch input +0x14. Its members are not named yet.

### Boundary runs, first half of the rest: 0x240860 to 0x31bd30 (the user 2026-12-20)

61 functions in 28 ranges (25 runs), shown to the user with address, name and file after the
game bodies were read (not opened: the library template pieces, the three thunks and the
eight-byte stubs). Accepted as shown, the five orders lookups with bare names. 36 names, in
their rows. Without a name: the library pieces, 0x2d8190 and 0x2d81d0 (constructors of two
CharacterDynamics parameter records), 0x2f0a20 (float getter +0x89c), 0x31b990 (one-flag
getter), the three CIO virtual defaults. Findings: seal_ik.cpp still exists; `CSealCtrlAi`
+0x10c is its `CSealUnit`; `CSealUnit` has a new typed data block (+0x34 type, +0x38 32 bytes).

```tsv
0x240860-0x240860	-	the user's decision 2026-12-20 (boundary runs, first half): deque push_back before the cdeque code it calls (library; weak, its callers are elsewhere)	coordinator	2026-12-20	src/gamez/zGame/game_state.cpp	
0x241ed0-0x241ed0	-	the user's decision 2026-12-20 (boundary runs, first half): the net-thread starter, cites game_main.cpp	coordinator	2026-12-20	src/gamez/zGame/game_main.cpp	
0x2425f0-0x2425f0	-	the user's decision 2026-12-20 (boundary runs, first half): deque destructor called by ~CGame, after that file's deque code (library)	coordinator	2026-12-20	src/gamez/zGame/game_main.cpp	
0x24f360-0x24f360	-	the user's decision 2026-12-20 (boundary runs, first half): USB keyboard query before GetKeyReadThisFrame	coordinator	2026-12-20	src/gamez/zInput/zin_keyboard.cpp	
0x254fb0-0x255040	-	the user's decision 2026-12-20 (boundary runs, first half): two CMatrix functions after SetRotate	coordinator	2026-12-20	src/gamez/zMath/zmath_matrix.cpp	
0x255d40-0x255d40	-	the user's decision 2026-12-20 (boundary runs, first half): a CPnt3D function after Add	coordinator	2026-12-20	src/gamez/zMath/zmath_pnt3d.cpp	
0x2562d0-0x256300	-	the user's decision 2026-12-20 (boundary runs, first half): four stubs called by BuildMTW before them	coordinator	2026-12-20	src/gamez/zNode/node_io.cpp	
0x257b20-0x257b20	-	the user's decision 2026-12-20 (boundary runs, first half): remove_copy over CNode** after that file's vector code (library)	coordinator	2026-12-20	src/gamez/zNode/node_vector.cpp	
0x257b90-0x257b90	-	the user's decision 2026-12-20 (boundary runs, first half): a CNode box test before InheritRegionMasks	coordinator	2026-12-20	src/gamez/zNode/node_main.cpp	
0x265c10-0x265c10	-	the user's decision 2026-12-20 (boundary runs, first half): uses the asset list and that file's search 0x2664a0	coordinator	2026-12-20	src/gamez/zNode/node_assetlib.cpp	
0x267130-0x2671d0	-	the user's decision 2026-12-20 (boundary runs, first half): ~CVisData and two deque helpers before the ripple code, which uses CVisData (weak: by position)	coordinator	2026-12-20	src/gamez/zNode/node_wave.cpp	
0x271490-0x2714c0	-	the user's decision 2026-12-20 (boundary runs, first half): three _zrdr inlines out of line before IsArray and ReadPacked (weak: emitted copies)	coordinator	2026-12-20	src/gamez/zReader/zrdr_file.cpp	
0x2732b0-0x273460	-	the user's decision 2026-12-20 (boundary runs, first half): two converters after zrdr_toREAL, zrdr_toINT and zrdr_tobool	coordinator	2026-12-20	src/gamez/zReader/zrdr_file.cpp	
0x274470-0x274490	-	the user's decision 2026-12-20 (boundary runs, first half): defaults of three new CIO virtuals after the emitted CFileIO GetMode and GetSize	coordinator	2026-12-20	src/gamez/zUtil/util_bufio.cpp	
0x279600-0x279750	-	the user's decision 2026-12-20 (boundary runs, first half): helpers of that file's deque construction 0x2791f0 (library)	coordinator	2026-12-20	src/gamez/zReader/zrdr_edit.cpp	
0x279840-0x279980	-	the user's decision 2026-12-20 (boundary runs, first half): helpers of that file's deque code (library)	coordinator	2026-12-20	src/gamez/zReader/zrdr_edit.cpp	
0x27abb0-0x27abb0	-	the user's decision 2026-12-20 (boundary runs, first half): node comparison calling that file's deep compare 0x27a080 (weak: by its callee)	coordinator	2026-12-20	src/gamez/zReader/zrdr_local.cpp	
0x288360-0x288700	-	the user's decision 2026-12-20 (boundary runs, first half): four CZSealBody functions before DeleteHostageAnchor	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x2988c0-0x2988e0	-	the user's decision 2026-12-20 (boundary runs, first half): three CZSealBody thunks after that file's destructors	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x2c9780-0x2c9c00	-	the user's decision 2026-12-20 (boundary runs, first half): fireteam and command lookups before GetCommandId	coordinator	2026-12-20	src/gamez/zSeal/seal_command.cpp	
0x2cd630-0x2cd630	-	the user's decision 2026-12-20 (boundary runs, first half): helper of the AllowCommand family before it	coordinator	2026-12-20	src/gamez/zSeal/seal_command.cpp	
0x2cd830-0x2cd830	-	the user's decision 2026-12-20 (boundary runs, first half): swaps two controller mappings (weak: by position)	coordinator	2026-12-20	src/gamez/zSeal/seal_ctrl.cpp	
0x2d5880-0x2d5880	-	the user's decision 2026-12-20 (boundary runs, first half): CZSealBody altitude helper before SetVertical	coordinator	2026-12-20	src/gamez/zSeal/seal_anim.cpp	
0x2d62f0-0x2d62f0	-	the user's decision 2026-12-20 (boundary runs, first half): CZSealBody function after ApplyFall	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2d8190-0x2d81d0	-	the user's decision 2026-12-20 (boundary runs, first half): constructors of two CharacterDynamics parameter records	coordinator	2026-12-20	src/gamez/zSeal/seal_dyn.cpp	
0x2f09c0-0x2f09c0	-	the user's decision 2026-12-20 (boundary runs, first half): seal_ik.cpp still exists (its initialiser 0x54d5d0 follows seal_ex.cpp's 0x54d580); the first stands where SOCOM 1 called TurnSetup, a seal_ik.cpp function	coordinator	2026-12-20	src/gamez/zSeal/seal_ik.cpp	
0x2f0a20-0x2f0d80	-	the user's decision 2026-12-20 (boundary runs, first half): three CZKit functions before GetCurItemType	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x31b9a0-0x31bd30	-	the user's decision 2026-12-20 (boundary runs, first half): six CSealUnit functions before GetCenter	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
```

### Boundary runs, second half: 0x32ccf0 to 0x54e890, and the unowned thunks (the user 2026-12-20)

62 functions and 24 thunks, shown to the user with address, name and file after the game
bodies were read. The user gave seven names (`CSndInstance::IsOtherPlaying`, `utf8_decode`,
`utf8_len`, `utf8_append`, `zVid_GetAvgLuminance`, `zVid_InitLuminanceThread`, `GetImageSize`);
the answer is read as accepting the rest, with the luminance code in zvid_draw.cpp (said so to
the user). 38 names, in their rows. Found: 0x333510 is SOCOM 1's `ai::DrawLine` (0x2f8030,
listed as removed; the pair is not re-made here); 0x54e890 is util_output.cpp's initialiser.
With this every function of the image has an owner.

```tsv
0x32ccf0-0x32ccf0	-	the user's decision 2026-12-20 (boundary runs, second half): helper of HandleEvent before it	coordinator	2026-12-20	src/gamez/zSeal/seal_aievent.cpp	
0x3329b0-0x3329b0	-	the user's decision 2026-12-20 (boundary runs, second half): called by the CSealCtrlSquirm constructor before it (weak: also used by the turret code)	coordinator	2026-12-20	src/gamez/zSeal/seal_squirm.cpp	
0x332aa0-0x3334e0	-	the user's decision 2026-12-20 (boundary runs, second half): AI debug line code using that file's statics	coordinator	2026-12-20	src/gamez/zSeal/seal_ailines.cpp	
0x333510-0x333620	-	the user's decision 2026-12-20 (boundary runs, second half): ai::DrawLine and the mask test before LineTo	coordinator	2026-12-20	src/gamez/zSeal/seal_ailines.cpp	
0x3338b0-0x3338b0	-	the user's decision 2026-12-20 (boundary runs, second half): sets that file's line colour statics, after PushLineColor	coordinator	2026-12-20	src/gamez/zSeal/seal_ailines.cpp	
0x346ca0-0x347480	-	the user's decision 2026-12-20 (boundary runs, second half): vector code of the bank records and the destructor __sinit_zsnd_csnd registers (library)	coordinator	2026-12-20	src/gamez/zSound/zsnd_csnd.cpp	
0x347550-0x347550	-	the user's decision 2026-12-20 (boundary runs, second half): walks the instance list; caller ReleaseSoundInstance	coordinator	2026-12-20	src/gamez/zSound/zsnd_csndinstance.cpp	
0x34b3f0-0x34b3f0	-	the user's decision 2026-12-20 (boundary runs, second half): accessor of the headset object before Headset::Flush	coordinator	2026-12-20	src/Apps/FTS/game/headset.cpp	
0x34e980-0x34ecd0	-	the user's decision 2026-12-20 (boundary runs, second half): four heap functions citing zsys_init.cpp	coordinator	2026-12-20	src/gamez/zSystem/zsys_init.cpp	
0x350d40-0x350f40	-	the user's decision 2026-12-20 (boundary runs, second half): IOP service check after that file's last function (weak: by position; its caller RebootIOP is in zsys_init.cpp)	coordinator	2026-12-20	src/gamez/zSystem/zsys_spr.cpp	
0x3575b0-0x3576a0	-	the user's decision 2026-12-20 (boundary runs, second half): four C2DBitmapPoly overrides before its destructor	coordinator	2026-12-20	src/gamez/zTwoD/c2dbitmap_poly.cpp	
0x35d130-0x35d290	-	the user's decision 2026-12-20 (boundary runs, second half): vector clear and destructors whose callers are that file's (library; weak)	coordinator	2026-12-20	src/gamez/zTwoD/ztwod_font.cpp	
0x364e90-0x364e90	-	the user's decision 2026-12-20 (boundary runs, second half): a C2D function before C2D::Enable	coordinator	2026-12-20	src/gamez/zTwoD/ztwod_main.cpp	
0x365960-0x365960	-	the user's decision 2026-12-20 (boundary runs, second half): accessor of the global vector 0x5c7860 before that file's code	coordinator	2026-12-20	src/gamez/zUtil/util_output.cpp	
0x366110-0x366110	-	the user's decision 2026-12-20 (boundary runs, second half): destructor of the vector 0x5c7860 after that file's last template code	coordinator	2026-12-20	src/gamez/zUtil/util_output.cpp	
0x367690-0x367790	-	the user's decision 2026-12-20 (boundary runs, second half): two CSTable virtual defaults and two UTF-8 helpers before CreateString (the helpers weak: by position)	coordinator	2026-12-20	src/gamez/zUtil/util_stable.cpp	
0x368290-0x368290	-	the user's decision 2026-12-20 (boundary runs, second half): UTF-8 append after the CSTable constructor (weak: by position)	coordinator	2026-12-20	src/gamez/zUtil/util_stable.cpp	
0x36fcd0-0x3709b0	-	the user's decision 2026-12-20 (boundary runs, second half): the luminance capture code at the end of zVideo, no file name of its own (the alternative, a new file, was offered to the user and not taken)	coordinator	2026-12-20	src/gamez/zVideo/zvid_draw.cpp	
0x3828c0-0x3828e0	-	the user's decision 2026-12-20 (boundary runs, second half): three byte accessors before SetAttachNode	coordinator	2026-12-20	src/gamez/zWeapon/zwep_explosive.cpp	
0x382f10-0x382f10	-	the user's decision 2026-12-20 (boundary runs, second half): weak: by position	coordinator	2026-12-20	src/gamez/zWeapon/zwep_ftsweapon.cpp	
0x383f50-0x383f50	-	the user's decision 2026-12-20 (boundary runs, second half): called by the CProjectileNodeEx destructor of that file	coordinator	2026-12-20	src/gamez/zWeapon/zwep_projectile.cpp	
0x3975e0-0x3975e0	-	the user's decision 2026-12-20 (boundary runs, second half): initPssAudio after uninitPssAudio	coordinator	2026-12-20	src/gamez/zMPEG/playpss.cpp	
0x3ffa90-0x3ffbc0	-	the user's decision 2026-12-20 (boundary runs, second half): twenty adjustor thunks of that file's classes after ~C2DCounter	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x409550-0x4095f0	-	the user's decision 2026-12-20 (boundary runs, second half): a CUIVarSTable virtual and three CUIVarManager thunks after the CUIVariable constructor	coordinator	2026-12-20	src/gamez/zUI/zui_var.cpp	
0x411e90-0x411e90	-	the user's decision 2026-12-20 (boundary runs, second half): destructor thunk of that file's unnamed-namespace class	coordinator	2026-12-20	src/gamez/zUI/zui_skb.cpp	
0x41ff00-0x41ff00	-	the user's decision 2026-12-20 (boundary runs, second half): module search; only caller RegisterModule	coordinator	2026-12-20	src/gamez/zSave/zsav_manager.cpp	
0x4b9e30-0x4b9e80	-	the user's decision 2026-12-20 (boundary runs, second half): three text helpers before that file's similar 0x4b9ea0 (weak: their caller is BitmapReticule::ChangeReticule)	coordinator	2026-12-20	src/Apps/FTS/hud/hud_main.cpp	
0x4c2b80-0x4c2fb0	-	the user's decision 2026-12-20 (boundary runs, second half): helpers of that file's Tick, LoadRdr and 0x4c1590	coordinator	2026-12-20	src/Apps/FTS/hud/hud_lensflare.cpp	
0x4c6be0-0x4c6be0	-	the user's decision 2026-12-20 (boundary runs, second half): helper of the CZPauseTest constructor before it	coordinator	2026-12-20	src/Apps/FTS/hud/hud_pausemenu.cpp	
0x54e890-0x54e890	-	the user's decision 2026-12-20 (boundary runs, second half): __sinit_util_output.cpp: registers 0x366110; its slot fits zUtil's place in the initialiser order	coordinator	2026-12-20	src/gamez/zUtil/util_output.cpp	
```

The last four functions without an owner are adjustor thunks of the C++ library's stream
destructors (`basic_ostream` and `basic_istream`, char and wchar_t), exact pairs with SOCOM 1
inside the library's code: library code, classified by the coordinator and reported to the user.

```tsv
0x18c470-0x18c4a0	-	four adjustor thunks of the C++ library's stream destructors (exact pairs, by their symbols), inside the library's code; classified by the coordinator 2026-12-20	coordinator	2026-12-20	provider:MSL	
```

### The unnamed functions of the boundary runs, first pass (the user 2026-12-20)

Eight named, in their rows: the three new `CIO` virtuals (`fread_async`, `fwrite_async`: the
user's spelling; `Sync`), `CWaitHold::Set`, `CSTable::AddString`, `CZFTSWeapon::InvFTSDamage`
(the user's), `PlacedExplosive::IsRemote` and `SetRemote`. The user named three; the answer is
read as accepting the other five (said so to the user). 0x1ff790 is the key list's `begin()`,
library code. Still without a name: 0x2d8190, 0x2d81d0, 0x2f0a20, 0x31b990, 0x33d4d0, 0x34b3f0,
0x365960, 0x367690, 0x3828c0, 0x4c6be0 (what is known of each is in its row).

### The unnamed functions, second pass (the user 2026-12-20)

Four more named, accepted by the user: `CZKit::GetC4Damage` (0x2f0a20; the user asked whether it
is for C4: yes, item 151), `PlacedExplosive::SetHoldDetonation` (0x3828c0),
`CDiPool::dir::HasIndex` (0x33d4d0), `Headset::GetLastSound` (0x34b3f0). Correction: 0x2f0a20
is a `CZKit` function and moves from seal_ik.cpp to seal_kit.cpp (the two range rows of the
first half were changed in settled-pairs.tsv; the block above still shows the old ranges).
seal_ik.cpp keeps `CZSealBody::TurnSetup` and its initialiser. Still without a name: 0x2d8190,
0x2d81d0, 0x31b990 (used only for a remote-controlled seal, on what the controller's virtual
+0x1c returns; it may belong to remote_control.cpp), 0x365960, 0x367690, 0x4c6be0.

0x2d8190 is `THROW_PARAMS::THROW_PARAMS()` (2026-12-20): the record is `CharacterDynamics`'
`m_throw_params`, by the loader's tags. The user renamed the type from the source's
`throw_params` to `THROW_PARAMS`; the source under `src/` is not changed here. Proposed and
not yet decided: `cam_wiggle::cam_wiggle()` for 0x2d81d0 (the `CAMERA_WIGGLE` record:
Amplitude, Duration, Rate), `CRemoteCtrl::IsInVehicle() const` for 0x31b990 with a move to
remote_control.cpp, `CPauseSelection` for the class of 0x4c6be0; no name for 0x365960, 0x367690.

### The last unnamed boundary functions (the user 2026-12-20)

Decided by the user: 0x2d81d0 `CAM_WIGGLE::CAM_WIGGLE()` (both parameter types upper-case;
`throw_params` and `cam_wiggle` renamed in `src/` too: zchar.h, zentity.h and four users);
0x31b990 `CRemoteCtrl::IsInVehicle() const`, moved to remote_control.cpp (the user answered the
move; the name is recorded with it, said so to the user); 0x4c6be0 `CPauseSelection`.
Evidence found for the two the user asked about: 0x367690 is a hook `CreateString` calls with
each string it adds; 0x365960 stands where SOCOM 1 chose the "mp/" or "sp/" folder. Also found:
slot +0x18 (0x367790, 0x409550, recorded as `AddString`) is called only on overflow.

```tsv
0x31b990-0x31b990	-	the user's decision 2026-12-20: a CRemoteCtrl function directly after GetRemoteAiState, the last function of remote_control.cpp	coordinator	2026-12-20	src/gamez/zInput/remote_control.cpp	
```

Accepted by the user 2026-12-20: `CSTable::OnStringAdded(char*)` (0x367690);
`CSTable::OnOverflow` and `CUIVarSTable::OnOverflow` (0x367790, 0x409550) in place of
`AddString`; `GetMissionFolders()` (0x365960, a guess). With these every game function of the
boundary runs has a name.

### Position guesses: the screens and the islands (2026-12-20)

1,590 functions carry the tool's position guess; settled rows cover 101, leaving 1,489 in 643
runs (scratch: `cleanup/guessruns.py`, `cleanup/guessscreen.py`). Two screens: A, the run cites
a source-file string other than its owner's (4 runs; three are header names, one is
mem_overload.cpp); B, the guessed owner is not the majority among the 8 owned, non-guessed
functions on both sides (110 runs, 310 functions: 90 at a file's edge, 205 functions; 20
islands, 105 functions). 533 runs (1,179 functions) pass both.

The islands were read and shown to the user. Decided so far: the run 0x539f68-0x549970 is not
code (34 entries of read-only data the disassembly took for functions: 15 type records and
base lists of classes, 12 string literals, 4 jump tables, 3 tables of the voice codec); the
user puts them under the owner label `not-code`. Each row's description names the function or
class the data belongs to. Proposed and not yet decided: five owner changes (0x1ff7c0-0x1ff8a0
to zar_main.cpp, 0x35d370-0x35fb80 to ztwod_font.cpp, 0x415e10 to zui_skb_srv.cpp, 0x4fef50 and
0x4fefa0 to mem_overload.cpp, 0x5365d0 and 0x537380 to the RSA library) and twelve names.

```tsv
0x539f68-0x549970	-	the user's decision 2026-12-20: not code: 34 entries of read-only data (type records of classes, string literals, jump tables, codec tables) taken for functions; the tool had guessed main.cpp by position	coordinator	2026-12-20	not-code	
```

The islands, the rest (the user 2026-12-20): the user changed one name (`zrdr_findclone`); the
answer is read as accepting the five owner changes and the other eleven names (said so to the
user). The thirteen islands whose guess holds get a row too, so that they no longer count as
open guesses.

```tsv
0x1ff7c0-0x1ff8a0	-	the user's decision 2026-12-20 (position guesses, islands): owner changed: iterator helpers of a small vector whose callers are all archive key code (_countKeys, fixupKey, CKey::CountKeys); library inlines; the tool had guessed orders.cpp	coordinator	2026-12-20	src/gamez/zArchive/zar_main.cpp	
0x35d370-0x35fb80	-	the user's decision 2026-12-20 (position guesses, islands): owner changed: vector and copy code of the font's 20-byte and 72-byte records, every caller in ztwod_font.cpp; the tool had guessed zui.cpp from two stray template pairs (CSaferStr) around it	coordinator	2026-12-20	src/gamez/zTwoD/ztwod_font.cpp	
0x415e10-0x415e10	-	the user's decision 2026-12-20 (position guesses, islands): owner changed: between functions settled in zui_skb_srv.cpp, clearing the members its neighbour 0x415cc0 uses; the tool had guessed zui_skb.cpp	coordinator	2026-12-20	src/gamez/zUI/zui_skb_srv.cpp	
0x4fef50-0x4fefa0	-	the user's decision 2026-12-20 (position guesses, islands): owner changed: the 8-byte pool; its page function cites mem_overload.cpp; the tool had guessed main.cpp	coordinator	2026-12-20	src/Apps/FTS/mem_overload.cpp	
0x5365d0-0x537380	-	the user's decision 2026-12-20 (position guesses, islands): owner changed: MD5 transform and encode, called by the library's MD5Update 0x46d240 and MD5Final 0x46d3a0; the tool had guessed main.cpp	coordinator	2026-12-20	provider:RSA	
0x1d8dc0-0x1d8f60	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): two helpers between paired parse functions	coordinator	2026-12-20	src/gamez/zAnim/zanim_cmd_parse.cpp	
0x207080-0x207240	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): a destructor citing si_script.cpp and its vector helpers	coordinator	2026-12-20	src/gamez/zSoftImage/si_script.cpp	
0x22fcd0-0x22fd30	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): between ftsNetworkSealInit and ftsNetworkPlayerInit	coordinator	2026-12-20	src/gamez/zFTS/fts_network.cpp	
0x230530-0x230530	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): between DMEJoinGameServer and DMEConnectToGameServer	coordinator	2026-12-20	src/gamez/zFTS/fts_network_dme.cpp	
0x2410a0-0x2411e0	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): deque growth helpers among that file's deque code	coordinator	2026-12-20	src/gamez/zGame/game_state.cpp	
0x24f500-0x24f500	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): between keyboard functions	coordinator	2026-12-20	src/gamez/zInput/zin_keyboard.cpp	
0x271270-0x271270	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): archive lookup, caller AddArchive	coordinator	2026-12-20	src/gamez/zReader/zrdr_archive.cpp	
0x279c10-0x27a550	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): the new pre-pass of zrdr_pack before it	coordinator	2026-12-20	src/gamez/zReader/zrdr_local.cpp	
0x32e5c0-0x32e5c0	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): between HandleEvent and EventTick	coordinator	2026-12-20	src/gamez/zSeal/seal_aievent.cpp	
0x420db0-0x420db0	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): after that file's power-off functions	coordinator	2026-12-20	src/gamez/zSystem/zsys_trc.cpp	
0x4afda0-0x4afda0	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): after UnloadTheWorld	coordinator	2026-12-20	src/Apps/FTS/game/database.cpp	
0x4e1f40-0x4e20f0	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): between PoseBitmap::Tick and Init	coordinator	2026-12-20	src/Apps/FTS/hud/hud_posebitmap.cpp	
0x4e7060-0x4e7060	-	position guess confirmed by the coordinator 2026-12-20 (islands, shown to the user): between CTeamMateNames::UnInit and Init	coordinator	2026-12-20	src/Apps/FTS/hud/hud_teammatenames.cpp	
```

The 35 template and library functions whose owner changed are named in their rows (accepted by
the user 2026-12-20): the iterator pieces of `std::vector<zar::CKey*>`; the font's container
code (in each pair the smaller function is `erase`, the larger, citing "vector::insert length
error", is `insert`; two tree `insert_one`); `_zmalloc<eight>`; `MD5Transform` and `Encode`.
Without a name: 0x415e10 (class not identified), the 20-byte record inside `C2DFontEntry` and
the value type of the jamo style map.

### The remaining position guesses: the anchoring check (the user 2026-12-20)

A file's code is one contiguous block, so a guessed run is inside its file when, on each side,
a firm function of that file stands between the run and the nearest function of another file.
Firm: a pair with SOCOM 1 that is not a template instance (no `<` in its symbol), or a function
under a settled row. Scratch: `cleanup/edgecheck.py all`. Over the 1,384 open guesses (623
runs): 597 runs (1,345 functions) anchored on both sides; 21 runs (33) on one side; 5 runs (6)
on neither. The 26 weak runs (39 functions) are bounded on the weak side by template instances
of their own file; their descriptions and callers were read (not the bodies) and every one
fits its owner: 25 template and inline pieces in a file's tail, 12 helpers called only from
their own file, and 0x23d6b0 and 0x23d740, which stand before the destructor fts_controller's
initialiser registers. No owner changed. The user accepted all 1,384 on this basis. Limits:
the check relies on the pairs; it confirms the file, not what a function does; most of these
functions have a description and no name (stage 3). With this every owner in the map is either
a pair's, a settled row's or library.

```tsv
0x180650-0x180650	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/main.cpp	
0x180cb0-0x180cb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/main.cpp	
0x180ce0-0x180ce0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/main.cpp	
0x180ec0-0x180ec0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/main.cpp	
0x181910-0x1819f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/main.cpp	
0x1af300-0x1af350	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_main.cpp	
0x1af3b0-0x1af3b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_main.cpp	
0x1b0510-0x1b0510	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_events.cpp	
0x1b0810-0x1b0810	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_events.cpp	
0x1b0b50-0x1b0b50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zAI/ai_events.cpp	
0x1b0b90-0x1b0bb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zAI/ai_events.cpp	
0x1b13a0-0x1b13b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zAI/ai_events.cpp	
0x1b1440-0x1b1450	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_events.cpp	
0x1b1f60-0x1b1f60	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_astar.cpp	
0x1b2df0-0x1b2e30	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_astar.cpp	
0x1b35c0-0x1b35c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_astar.cpp	
0x1b3fe0-0x1b4040	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_astar.cpp	
0x1b4310-0x1b4310	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zAI/ai_astar.cpp	
0x1b6490-0x1b6490	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zAI/ai_astar.cpp	
0x1b6cc0-0x1b6d20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_map.cpp	
0x1b6e40-0x1b6e40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_map.cpp	
0x1b7540-0x1b7600	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_map.cpp	
0x1b8000-0x1b8000	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_map.cpp	
0x1b8480-0x1b8480	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_map.cpp	
0x1b8550-0x1b8550	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_map.cpp	
0x1b9ec0-0x1ba550	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_map.cpp	
0x1bac80-0x1bace0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_mapio.cpp	
0x1bc520-0x1bc530	-	position guess accepted by the user 2026-12-20 on the anchoring check: bounded by template instances of the same file on both sides; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zAI/ai_mapio.cpp	
0x1bca60-0x1bca60	-	position guess accepted by the user 2026-12-20 on the anchoring check: bounded by template instances of the same file on both sides; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zAI/ai_mapio.cpp	
0x1bdb10-0x1bdb10	-	position guess accepted by the user 2026-12-20 on the anchoring check: bounded by template instances of the same file on both sides; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zAI/ai_mapio.cpp	
0x1c38c0-0x1c38c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_path.cpp	
0x1c4e00-0x1c4e00	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_path.cpp	
0x1c4f40-0x1c5030	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_path.cpp	
0x1c60c0-0x1c60c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_path.cpp	
0x1c63a0-0x1c63b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_path.cpp	
0x1c7db0-0x1c7f50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_maps.cpp	
0x1c8110-0x1c8200	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_maps.cpp	
0x1c9430-0x1c9430	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_maps.cpp	
0x1c9f20-0x1c9f20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_maps.cpp	
0x1cb1a0-0x1cb1a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_maps.cpp	
0x1cb360-0x1cb360	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_maps.cpp	
0x1cd790-0x1cd910	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_mapdata.cpp	
0x1ce230-0x1ce330	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_mapdata.cpp	
0x1cec50-0x1cec90	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_mapdata.cpp	
0x1ced50-0x1cedb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_mapdata.cpp	
0x1cf110-0x1cf110	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_mapdata.cpp	
0x1d0a40-0x1d0a40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zAI/ai_mapdata.cpp	
0x1d10a0-0x1d10e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/vehicle_main.cpp	
0x1d1330-0x1d1330	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/vehicle_main.cpp	
0x1d1b70-0x1d1b70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/vehicle_main.cpp	
0x1d1bc0-0x1d1e40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/vehicle_main.cpp	
0x1d2e60-0x1d2e60	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/vehicle_main.cpp	
0x1d47b0-0x1d47b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_mapwalk.cpp	
0x1d68f0-0x1d68f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAI/ai_mapwalk.cpp	
0x1dd4f0-0x1ddcb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1dfca0-0x1dfda0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1e0430-0x1e0430	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1e1fe0-0x1e1fe0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_cmd_tick.cpp	
0x1e8310-0x1e8310	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_set.cpp	
0x1e8a60-0x1e8b30	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_set.cpp	
0x1e8d80-0x1e8d80	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_set.cpp	
0x1eacd0-0x1eacd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_anim.cpp	
0x1eb740-0x1eb740	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_anim.cpp	
0x1ec4c0-0x1ec4c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_anim.cpp	
0x1ecf40-0x1ecf40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_anim.cpp	
0x1ee680-0x1ee680	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_anim.cpp	
0x1ef350-0x1ef350	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_anim.cpp	
0x1ef8d0-0x1ef8d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_anim.cpp	
0x1f0840-0x1f2850	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f2a20-0x1f2ae0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f3fe0-0x1f3fe0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f46e0-0x1f4900	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f4de0-0x1f57b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f5ce0-0x1f5ce0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f5eb0-0x1f5ee0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f61a0-0x1f61a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f7de0-0x1f7de0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f8420-0x1f8420	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f84e0-0x1f84e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f8610-0x1f8860	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f9160-0x1f9160	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1f94a0-0x1f94a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1fa7d0-0x1fa7d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1fac20-0x1fadd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1fbdf0-0x1fbef0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1fc630-0x1fcfe0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1fd3d0-0x1fdd10	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1fe300-0x1fe300	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zAnim/zanim_menu.cpp	
0x1fee40-0x1fefc0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zArchive/zar_main.cpp	
0x1ff080-0x1ff080	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zArchive/zar_main.cpp	
0x1ffac0-0x1ffae0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zArchive/zar_main.cpp	
0x200a70-0x200a70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zArchive/zar_main.cpp	
0x206750-0x206870	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSoftImage/si_object.cpp	
0x207f60-0x207f60	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x208110-0x208110	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x208160-0x208160	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x2087e0-0x208820	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x20a040-0x20a040	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x20aa90-0x20aa90	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x20ac70-0x20ac70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x20af40-0x20af40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x20b240-0x20b240	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x20b4c0-0x20b620	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x20b940-0x20b940	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x20b9f0-0x20b9f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x20c210-0x20c210	-	position guess accepted by the user 2026-12-20 on the anchoring check: bounded by template instances of the same file on both sides; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x20c410-0x20c410	-	position guess accepted by the user 2026-12-20 on the anchoring check: bounded by template instances of the same file on both sides; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x20cbb0-0x20cbb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zBody/body.cpp	
0x20ce00-0x20cee0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCamera/zcam_main.cpp	
0x20dc20-0x20dc20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCamera/zcam_main.cpp	
0x20de60-0x20de60	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCamera/zcam_main.cpp	
0x20dfc0-0x20dfc0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCamera/zcam_main.cpp	
0x211d40-0x211d40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCamera/camera.cpp	
0x212150-0x212150	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCamera/camera.cpp	
0x212530-0x212ac0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCamera/camera.cpp	
0x215480-0x215480	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCamera/camera.cpp	
0x2155e0-0x2155e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCamera/camera.cpp	
0x215d70-0x215d70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCamera/camera.cpp	
0x2168d0-0x2168d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCamera/camera.cpp	
0x216f50-0x216f50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCamera/camera.cpp	
0x217dd0-0x217e90	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zConsole/con_main.cpp	
0x219100-0x219100	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zConsole/con_ps2.cpp	
0x219440-0x219470	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zEntity/ent_main.cpp	
0x219ec0-0x219ec0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zEntity/ent_main.cpp	
0x21ad50-0x21ae60	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zEntity/ent_target.cpp	
0x21c4b0-0x21c4b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zEntity/ent_target.cpp	
0x21d660-0x21daf0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x220130-0x220130	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x2201f0-0x2201f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x222380-0x2223b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x223eb0-0x223eb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x2244a0-0x2244a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x224540-0x224540	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x2245e0-0x224700	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x226b80-0x226cc0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x228610-0x228610	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x229310-0x229310	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x229b40-0x229b50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x229e30-0x22a010	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x22a240-0x22a240	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_mission.cpp	
0x22b4f0-0x22b4f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_player.cpp	
0x22c3e0-0x22c440	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_player.cpp	
0x22c6e0-0x22c6e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_player.cpp	
0x22ce60-0x22ce60	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_action.cpp	
0x22cf70-0x22cfa0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_action.cpp	
0x22d2a0-0x22d2a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_action.cpp	
0x22d450-0x22d450	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_action.cpp	
0x22dd10-0x22dd20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_action.cpp	
0x22f580-0x22f590	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/ztwod_messageq.cpp	
0x22ff20-0x22ff20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_network.cpp	
0x231750-0x231b70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_remote.cpp	
0x2328d0-0x2328e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_remote.cpp	
0x232ac0-0x232bd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_remote.cpp	
0x233170-0x233170	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_remote.cpp	
0x234890-0x234890	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_net_seal.cpp	
0x23b870-0x23bb10	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_net_persona.cpp	
0x23d1a0-0x23d1f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_controller.cpp	
0x23d320-0x23d320	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_controller.cpp	
0x23d5d0-0x23d620	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_controller.cpp	
0x23d6b0-0x23d740	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zFTS/fts_controller.cpp	
0x23dcc0-0x23dcc0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_objectivecam.cpp	
0x23de00-0x23de50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zFTS/fts_objectivecam.cpp	
0x242470-0x2424b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zGame/game_main.cpp	
0x242760-0x242760	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zGame/game_state.cpp	
0x242f30-0x242f40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zGame/game_state.cpp	
0x2452e0-0x245330	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zGraph/graph_tree.cpp	
0x2453c0-0x2455f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zGraph/graph_tree.cpp	
0x2457b0-0x245870	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zGraph/graph_tree.cpp	
0x249f40-0x249f40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zGrid/grid_main.cpp	
0x24af80-0x24af80	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zGrid/grid_cell.cpp	
0x24f760-0x24f760	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zIntersect/int_main.cpp	
0x2506f0-0x2506f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zIntersect/int_bbox.cpp	
0x2513d0-0x2513e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zIntersect/int_material.cpp	
0x251eb0-0x251f00	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zIntersect/int_material.cpp	
0x252000-0x252070	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zIntersect/int_material.cpp	
0x252430-0x252430	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zIntersect/int_material.cpp	
0x2528b0-0x2528b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zIntersect/int_material.cpp	
0x2528d0-0x2528d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zIntersect/int_material.cpp	
0x253110-0x253110	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zMath/zmath_main.cpp	
0x2568c0-0x2568c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_io.cpp	
0x257170-0x2572d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zNode/node_io.cpp	
0x257540-0x257540	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_vector.cpp	
0x258140-0x258140	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_main.cpp	
0x258900-0x258c20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_main.cpp	
0x258ee0-0x258ee0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_main.cpp	
0x2593b0-0x2593b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_main.cpp	
0x259c50-0x259c70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_main.cpp	
0x25ad80-0x25ad80	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_main.cpp	
0x25b240-0x25b240	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_main.cpp	
0x25d760-0x25d760	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_model.cpp	
0x25dc20-0x25dc20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_model.cpp	
0x25e050-0x25e1a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_model.cpp	
0x25eae0-0x25eae0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_saveload.cpp	
0x25f420-0x25f430	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_saveload.cpp	
0x260270-0x260270	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_world.cpp	
0x2603a0-0x260440	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_world.cpp	
0x261d80-0x261e40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_world.cpp	
0x261f90-0x262050	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_world.cpp	
0x2621a0-0x2621e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_world.cpp	
0x2628d0-0x2628d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_world.cpp	
0x2632f0-0x2632f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_world.cpp	
0x2636f0-0x263790	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_world.cpp	
0x264630-0x264970	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_world.cpp	
0x264c80-0x264c80	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_world.cpp	
0x265d70-0x265d70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_assetlib.cpp	
0x2660b0-0x2660b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_assetlib.cpp	
0x2661d0-0x266260	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_assetlib.cpp	
0x2664a0-0x2664a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_assetlib.cpp	
0x2666e0-0x2666e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_assetlib.cpp	
0x267360-0x267360	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNode/node_wave.cpp	
0x269960-0x2699e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zParticle/zparticle.cpp	
0x26db90-0x26dc40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zParticle/zparticle_instance.cpp	
0x26dd40-0x26dd40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zParticle/zparticle_instance.cpp	
0x2715b0-0x2715b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zReader/zrdr_file.cpp	
0x271dd0-0x271dd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zReader/zrdr_file.cpp	
0x272630-0x272980	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zReader/zrdr_file.cpp	
0x272af0-0x272af0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zReader/zrdr_file.cpp	
0x2739e0-0x273a80	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zReader/zrdr_main.cpp	
0x274980-0x274a90	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zReader/zrdr_parse.cpp	
0x274ab0-0x274ce0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zReader/zrdr_parse.cpp	
0x276520-0x2766f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zReader/zrdr_parse.cpp	
0x278110-0x278110	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zReader/zrdr_parse.cpp	
0x278430-0x278430	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zReader/zrdr_edit.cpp	
0x278940-0x2791f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zReader/zrdr_edit.cpp	
0x27c400-0x27c500	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zRender/zrndr_pipe.cpp	
0x27cdf0-0x27cdf0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zRender/zrndr_pipe.cpp	
0x27ddc0-0x27ddc0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zRender/zrndr_pipe.cpp	
0x27e360-0x27e580	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zRender/zrndr_pipe.cpp	
0x27f9f0-0x27fb70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zRender/zrndr_pipe.cpp	
0x27fdd0-0x27feb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zRender/zrndr_pipe.cpp	
0x27ffe0-0x27fff0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zRender/zrndr_pipe.cpp	
0x280140-0x280180	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zRender/zrndr_pipe.cpp	
0x280220-0x280220	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zRender/zrndr_pipe.cpp	
0x2802d0-0x280330	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zRender/zrndr_pipe.cpp	
0x280770-0x280770	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zRender/zrndr_pipe.cpp	
0x282010-0x282010	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCharacter/char_type.cpp	
0x282170-0x2821c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCharacter/char_type.cpp	
0x2825d0-0x2827e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCharacter/char_type.cpp	
0x285430-0x285430	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCharacter/char_type.cpp	
0x286a00-0x286ba0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zCharacter/char_type.cpp	
0x286d10-0x286d10	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zEntity/pickup_main.cpp	
0x287cd0-0x287db0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zEntity/pickup_main.cpp	
0x2889b0-0x2889b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x288ed0-0x288ed0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x2894e0-0x2896c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x289fd0-0x289fd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x28a5b0-0x28a5b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x28a960-0x28a9c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x28aa90-0x28ab90	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x28acf0-0x28ae10	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x28b350-0x28b350	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x28b540-0x28bb10	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x28e770-0x28e770	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x291500-0x291d70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x292400-0x292e60	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x295fb0-0x295fb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x296690-0x296690	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x2973a0-0x2973a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x298650-0x2986c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal.cpp	
0x2989b0-0x2989b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x298a20-0x298ce0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x299320-0x299320	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x29a000-0x29a000	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x29a210-0x29a280	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x29a6e0-0x29a700	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x29c200-0x29c200	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x29d750-0x29d750	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x29dc00-0x29dc00	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x29f450-0x29f450	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x29f8f0-0x29f8f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x29ff60-0x29ff60	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2a0b10-0x2a0f40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2a0fc0-0x2a0fe0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2a1df0-0x2a1f10	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2a23d0-0x2a23d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2a2970-0x2a2970	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2a2bf0-0x2a2bf0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2a3090-0x2a3110	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2a3c40-0x2a3c50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2a4b50-0x2a53b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2a5530-0x2a5530	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2a8940-0x2a8940	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2a8cd0-0x2a8cd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2aa2d0-0x2aa670	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2ab190-0x2ab190	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2ab3b0-0x2ab630	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2ab980-0x2ab980	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2aed50-0x2aee20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2afc90-0x2afc90	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2b0310-0x2b0310	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2b0db0-0x2b0db0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2b2140-0x2b2140	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2b2300-0x2b2300	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2b2700-0x2b2700	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2b2a50-0x2b2a50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2b2c20-0x2b2c20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2b2cb0-0x2b2cb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2b2d30-0x2b2d30	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_ai.cpp	
0x2b4c10-0x2b4ea0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_anim.cpp	
0x2ba510-0x2ba510	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2ba6e0-0x2ba6e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2bac80-0x2bb0d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2bb4d0-0x2bb4d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2bbc30-0x2bbc30	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2bc1a0-0x2bc1a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2bc3b0-0x2bc510	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2bc700-0x2bc700	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2bd1a0-0x2bd1a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2bd3f0-0x2bd5e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2c18b0-0x2c18b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2c2a60-0x2c2a60	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2c4be0-0x2c4be0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2c4cf0-0x2c4cf0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2c4de0-0x2c57d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2c6560-0x2c6560	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2c7630-0x2c7680	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_body.cpp	
0x2c8db0-0x2c8db0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_cfg.cpp	
0x2c8ee0-0x2c8ee0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_cfg.cpp	
0x2c9270-0x2c9280	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_cfg.cpp	
0x2c9370-0x2c9370	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_cfg.cpp	
0x2c9520-0x2c9520	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_cfg.cpp	
0x2c9d00-0x2ca8d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_command.cpp	
0x2cacf0-0x2cb0e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_command.cpp	
0x2cc810-0x2ccd70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_command.cpp	
0x2d0040-0x2d0160	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_control.cpp	
0x2d2900-0x2d2920	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_control.cpp	
0x2d3910-0x2d3910	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zSeal/seal_control.cpp	
0x2d5310-0x2d5310	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_create.cpp	
0x2d56a0-0x2d57d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_create.cpp	
0x2d8160-0x2d8160	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_dyn.cpp	
0x2d8510-0x2d8510	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2da530-0x2da530	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2db260-0x2db4c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2dc6d0-0x2dc910	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2de1d0-0x2de1d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2de200-0x2de4c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2df8c0-0x2df8c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2dfc30-0x2dfe40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2e0e50-0x2e1250	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2e1630-0x2e1790	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2e1900-0x2e1900	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2e1a50-0x2e1a50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2e2870-0x2e2880	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2e4170-0x2e4170	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2e60a0-0x2e60a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2ea1d0-0x2ea4c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2eaa70-0x2eaa70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2ec5f0-0x2ec5f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2ee1b0-0x2ee1b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_env.cpp	
0x2f0f70-0x2f1070	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2f1880-0x2f1880	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2f2480-0x2f2480	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2f2d70-0x2f2d70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2f4440-0x2f4450	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2f44a0-0x2f44b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2f4770-0x2f4770	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2f5740-0x2f5750	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2f5960-0x2f5960	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2f60b0-0x2f60b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2f7e00-0x2f7e00	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2f8370-0x2f8370	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2f99a0-0x2f99a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2fa4f0-0x2fa780	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2fb0c0-0x2fb0c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2fb380-0x2fb380	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2fba60-0x2fba60	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2fbcb0-0x2fbcc0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2fc3f0-0x2fc3f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2fd800-0x2fdc30	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2fe5f0-0x2fe5f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2fe960-0x2fe9e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x2ff6f0-0x2ff6f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_kit.cpp	
0x300210-0x300210	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x300720-0x3007b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x3017b0-0x302100	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x3026e0-0x3026e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x302c30-0x302d80	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x302da0-0x302db0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x302f60-0x302f60	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x303d20-0x303dd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x303df0-0x303e00	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x304b20-0x304da0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_tasks.cpp	
0x30a570-0x30a570	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_tasks.cpp	
0x30cde0-0x30cde0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_tasks.cpp	
0x30d960-0x30d960	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_tasks.cpp	
0x30ee00-0x3106c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_tasks.cpp	
0x312a60-0x312b80	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_tasks.cpp	
0x312f00-0x313120	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_tasks.cpp	
0x313ed0-0x313ed0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_tasks.cpp	
0x316f00-0x317100	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/anim.cpp	
0x318950-0x318e30	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/anim.cpp	
0x319d10-0x319d80	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/anim.cpp	
0x319ed0-0x31a760	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/anim.cpp	
0x31a900-0x31a990	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/anim.cpp	
0x31b080-0x31b140	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zAnim/anim.cpp	
0x31ca20-0x31cb80	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x31d1a0-0x31d1a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x31dcb0-0x31dce0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x31f6b0-0x31f6b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x31fc20-0x31fc20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x320410-0x3205e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x3209a0-0x3209c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x321bc0-0x321bc0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x3222e0-0x322350	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x322430-0x322570	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x322980-0x322980	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x322f90-0x322f90	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x323be0-0x323c30	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_unit.cpp	
0x327870-0x327870	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x3284d0-0x3284d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x3287a0-0x3287a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x329740-0x329740	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x329cc0-0x329d10	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x329e50-0x329e50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x32a150-0x32a150	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x32a1e0-0x32a430	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x32b480-0x32b480	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x32b8f0-0x32c670	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x32c8e0-0x32c8e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x32c9f0-0x32ca00	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x32ff10-0x32ff10	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aifollow.cpp	
0x3308e0-0x3308e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aifollow.cpp	
0x330980-0x3309c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aifollow.cpp	
0x330d80-0x331000	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aifollow.cpp	
0x3313d0-0x331520	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aifollow.cpp	
0x3343a0-0x3343a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aiscan.cpp	
0x334720-0x334840	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aiscan.cpp	
0x334e70-0x334e70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x3353a0-0x335410	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_aistate.cpp	
0x338a30-0x338b80	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_airesponse.cpp	
0x339990-0x3399f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_airesponse.cpp	
0x339b40-0x339b40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_airesponse.cpp	
0x33a8b0-0x33a8b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_airesponse.cpp	
0x33b190-0x33b190	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_airesponse.cpp	
0x33b920-0x33b920	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_airesponse.cpp	
0x33cae0-0x33cae0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x33d150-0x33d150	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x33d550-0x33d590	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x33d8c0-0x33d8c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSeal/seal_sensors.cpp	
0x342e80-0x3431c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSound/zsnd_csnd.cpp	
0x3432e0-0x343300	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSound/zsnd_csnd.cpp	
0x343340-0x343340	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSound/zsnd_csnd.cpp	
0x343930-0x343a50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSound/zsnd_csnd.cpp	
0x343ba0-0x343ba0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSound/zsnd_csnd.cpp	
0x3443c0-0x3443d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSound/zsnd_csnd.cpp	
0x345b70-0x345b70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSound/zsnd_csnd.cpp	
0x345f70-0x346560	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSound/zsnd_csnd.cpp	
0x347920-0x347920	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSound/zsnd_csndinstance.cpp	
0x34a690-0x34a6d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSound/zsnd_jukebox.cpp	
0x34a770-0x34a7b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSound/zsnd_jukebox.cpp	
0x34c360-0x34c360	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/game/headset.cpp	
0x3507f0-0x3509f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zSystem/zsys_spr.cpp	
0x351ac0-0x351ac0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zValve/valve_list.cpp	
0x351ca0-0x351ca0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zValve/valve_list.cpp	
0x351d60-0x351d90	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zValve/valve_list.cpp	
0x352130-0x352130	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zValve/valve_main.cpp	
0x3526d0-0x352910	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zValve/valve_main.cpp	
0x3540c0-0x354150	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTexture/ztex_main.cpp	
0x354270-0x354270	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTexture/ztex_main.cpp	
0x3556e0-0x3556e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTexture/ztex_manager.cpp	
0x356220-0x356220	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTexture/ztex_manager.cpp	
0x3567e0-0x3567e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTexture/ztex_manager.cpp	
0x356b90-0x356cc0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTexture/ztex_manager.cpp	
0x357f10-0x357fc0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/c2dbitmap_poly.cpp	
0x358810-0x358810	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/c2dbitmap_poly.cpp	
0x358bb0-0x358bb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/c2dbitmap_poly.cpp	
0x360ac0-0x360bb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/c2dline.cpp	
0x3613a0-0x3613a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/ztwod_poly.cpp	
0x361540-0x361630	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/ztwod_poly.cpp	
0x3618e0-0x3618e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on one side; the other side bounded by template instances of the same file; descriptions and callers read, the owner fits	coordinator	2026-12-20	src/gamez/zTwoD/ztwod_poly.cpp	
0x362ee0-0x362ee0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/c2dstring.cpp	
0x3632c0-0x3632c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/c2dstring.cpp	
0x363580-0x363580	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/c2dstring.cpp	
0x363d20-0x363d20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/c2dstring.cpp	
0x363f50-0x363f60	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/c2dstring.cpp	
0x364c30-0x364d20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zTwoD/ztwod_bitmap.cpp	
0x365a50-0x365a50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUtil/util_output.cpp	
0x367c80-0x367cd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUtil/util_stable.cpp	
0x3683d0-0x3684a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUtil/util_memcard.cpp	
0x3689e0-0x3689e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUtil/util_memcard.cpp	
0x368ad0-0x368ad0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUtil/util_memcard.cpp	
0x36e810-0x36e810	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVideo/zvid_init.cpp	
0x36ebd0-0x36ec70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVideo/zvid_init.cpp	
0x36ed60-0x36ef20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVideo/zvid_init.cpp	
0x36f210-0x36f210	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVideo/zvid_init.cpp	
0x36f8e0-0x36f8e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVideo/zvid_draw.cpp	
0x373010-0x373070	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_main.cpp	
0x373120-0x373120	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_main.cpp	
0x373630-0x373790	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_main.cpp	
0x3738c0-0x3738c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_main.cpp	
0x3743d0-0x3746a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_main.cpp	
0x374be0-0x375280	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_main.cpp	
0x375630-0x375630	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_main.cpp	
0x3757d0-0x375940	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_main.cpp	
0x376ae0-0x376ae0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_mesh.cpp	
0x376cb0-0x376cb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_mesh.cpp	
0x376df0-0x376df0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_mesh.cpp	
0x378290-0x378290	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_bands.cpp	
0x378710-0x378850	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_bands.cpp	
0x378e70-0x378e70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_bands.cpp	
0x37c060-0x37c060	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_decal.cpp	
0x37ce20-0x37ce70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_decal.cpp	
0x37d140-0x37d140	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_decal.cpp	
0x37d9b0-0x37db90	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVisual/vis_texfx.cpp	
0x3821d0-0x3821d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weaponlist.cpp	
0x382410-0x382410	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weaponlist.cpp	
0x382f40-0x382f50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_ftsweapon.cpp	
0x3830a0-0x3832c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_ftsweapon.cpp	
0x383400-0x383400	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_ftsweapon.cpp	
0x383e50-0x383ee0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_global.cpp	
0x3845d0-0x384650	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_projectile.cpp	
0x3847f0-0x3847f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_projectile.cpp	
0x384fd0-0x384fd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_projectile.cpp	
0x3856d0-0x3856f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_projectile.cpp	
0x388500-0x388500	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_projectile.cpp	
0x389500-0x389500	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_projectilelist.cpp	
0x38a0f0-0x38a140	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_projectilelist.cpp	
0x38a730-0x38b870	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_projectilelist.cpp	
0x38c210-0x38c320	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38c3f0-0x38c3f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38c510-0x38c510	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38cc80-0x38ccd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38d930-0x38d930	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38de10-0x38de10	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38def0-0x38df10	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38e160-0x38e1d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38e3a0-0x38e400	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38e420-0x38e420	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38e930-0x38e930	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38e9b0-0x38e9b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38eb20-0x38eb20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38ec00-0x38ec00	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38ecb0-0x38ecb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38ed90-0x38edd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x38f390-0x38f8a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_weapon.cpp	
0x390040-0x390190	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_ammo.cpp	
0x3901f0-0x3901f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_ammo.cpp	
0x3902f0-0x3902f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zWeapon/zwep_ammo.cpp	
0x391cf0-0x391d10	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNetwork/zNetDme.cpp	
0x391e10-0x391eb0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNetwork/zNetDme.cpp	
0x392300-0x392300	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNetwork/zNetDme.cpp	
0x392450-0x3924a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNetwork/zNetDme.cpp	
0x3925d0-0x3925d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNetwork/zNetDme.cpp	
0x392970-0x392970	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNetwork/zNetDme.cpp	
0x392f10-0x393210	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zNetwork/zNetDme.cpp	
0x3e2090-0x3e2120	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/veh_turret.cpp	
0x3e29a0-0x3e2c90	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/veh_turret.cpp	
0x3e3180-0x3e3180	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/veh_turret.cpp	
0x3e36e0-0x3e36e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/veh_turret.cpp	
0x3e38e0-0x3e38e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/veh_turret.cpp	
0x3e3ce0-0x3e3ee0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/veh_turret.cpp	
0x3e40a0-0x3e4160	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/veh_turret.cpp	
0x3e46d0-0x3e4790	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/veh_turret.cpp	
0x3e5630-0x3e5630	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/veh_turret.cpp	
0x3e5770-0x3e59d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/veh_turret.cpp	
0x3e5e80-0x3e60d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/veh_turret.cpp	
0x3e65b0-0x3e65b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zVehicle/veh_turret.cpp	
0x3e9110-0x3e91f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui.cpp	
0x3eaf60-0x3eb320	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui.cpp	
0x3ecb50-0x3ecb50	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui.cpp	
0x3ed300-0x3ed300	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui.cpp	
0x3ee480-0x3ee480	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3ee660-0x3ee680	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3ee6a0-0x3ee6a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3ee7a0-0x3ee7c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3ee8e0-0x3ee940	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3eea70-0x3eeef0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3eef10-0x3ef050	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3ef330-0x3ef330	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3f1980-0x3f1980	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3f1ac0-0x3f1b70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3f3ff0-0x3f3ff0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3f7240-0x3f7240	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3f8de0-0x3f8de0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3fa4d0-0x3fa4d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3fe610-0x3fe610	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3fe760-0x3fe760	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3fe820-0x3fe910	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3fe9c0-0x3fe9c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3ff7d0-0x3ff9a0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_2d.cpp	
0x3ffe50-0x3fffe0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_spec.cpp	
0x400c50-0x400cd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_spec.cpp	
0x4010c0-0x4010c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_spec.cpp	
0x401530-0x401550	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_spec.cpp	
0x404670-0x404670	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_spec.cpp	
0x405ae0-0x405ae0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_spec.cpp	
0x406500-0x406500	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_spec.cpp	
0x406db0-0x406db0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_spec.cpp	
0x4072a0-0x407370	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_spec.cpp	
0x407550-0x407550	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_spec.cpp	
0x408650-0x408650	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_var.cpp	
0x408ef0-0x4091f0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_var.cpp	
0x409380-0x409380	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_var.cpp	
0x409ac0-0x409ac0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_cleanup.cpp	
0x409dd0-0x409dd0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_cleanup.cpp	
0x40a260-0x40a260	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_cleanup.cpp	
0x40ad50-0x40afe0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_cleanup.cpp	
0x40c060-0x40c180	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_cleanup.cpp	
0x40dae0-0x40db20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_skb.cpp	
0x40dd20-0x40de90	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_skb.cpp	
0x40e3e0-0x40e980	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_skb.cpp	
0x40eb80-0x40f0d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_skb.cpp	
0x40f1e0-0x40f2b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_skb.cpp	
0x40fb00-0x40fb00	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_skb.cpp	
0x40fe00-0x40fe20	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_skb.cpp	
0x410370-0x4106b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_skb.cpp	
0x411910-0x411910	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/gamez/zUI/zui_skb.cpp	
0x4b56e0-0x4b56e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/game/thezoom.cpp	
0x4c11c0-0x4c11c0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_lensflare.cpp	
0x4c12d0-0x4c1590	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_lensflare.cpp	
0x4c27d0-0x4c28e0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_lensflare.cpp	
0x4d1320-0x4d1320	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_linemap.cpp	
0x4d2b70-0x4d2b70	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_mapcompass.cpp	
0x4d9ae0-0x4d9ae0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_weaponsel.cpp	
0x4da140-0x4da640	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_weaponsel.cpp	
0x4db240-0x4db240	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_weaponsel.cpp	
0x4e8580-0x4e85d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_fader.cpp	
0x4ea6b0-0x4ea6b0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_scorepopup.cpp	
0x4ead00-0x4ead00	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_scorepopup.cpp	
0x4ebf40-0x4ebf40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_scorepopup.cpp	
0x4ecdb0-0x4ece40	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_scorepopup.cpp	
0x4eceb0-0x4ecee0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_scorepopup.cpp	
0x4ed3d0-0x4ed3d0	-	position guess accepted by the user 2026-12-20 on the anchoring check: anchored on both sides	coordinator	2026-12-20	src/Apps/FTS/hud/hud_scorepopup.cpp	
```

## `ai::DrawLine`: the missed pair settled (2026-12-20)

SOCOM 2 0x333510 and SOCOM 1 0x2f8030 were read side by side. Both test the line type against
the mask static, build two points with w = 1, copy the colour static twice with the opacity as
w, transform the two points by the current matrix and call `RenderLineWorld` (0x27fbb0 and
0x249590, a pair) with the four vectors in the same order. SOCOM 2 uses the `CPnt4D`
constructor and the batch transform 0x255040 where SOCOM 1 inlined the copies and called
`_TransformPoint`, the same change `LineTo` shows. Both stand directly before `LineTo`. Only
the callers changed (SOCOM 1 `CTurret::Tick`; SOCOM 2 0x2ad740 and 0x32ed50), which is why
`zSeal-f.md` took it for removed. The `new` row and the `removed` row became one pair row in
`settled-pairs.tsv`; the similarity is 0.152, so the pair rests on this reading. The
coordinator both found and read it: no second agent checked it.
