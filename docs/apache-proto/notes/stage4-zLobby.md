# Stage 4: gamez/zLobby (SOCOM 2 prototype)

The module is written in two parts. Part 1 (2026-12-23): `lobby_file.cpp` (65 new), `lobby_buddies.cpp` (35 new), `lobby_chat.cpp` (6 deviating,
2 exact, 31 new), `lobby_clan.cpp` (45 deviating, 4 exact, 31 new), `lobby_account.cpp` (8 deviating, 9 new). Part 2: the other eight files; it adds its own
section and the row in `stage4-modules.tsv`.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then compared by an emulated R5900.
Addresses are SOCOM 2's unless tagged.

# Part 1: the servers' list, accounts, friends, chat and clans

Second agent (part 1, 2026-12-23): no fault. Fresh seeds, 15626 and 15968 steps, 0 differ. One pair of the map was wrong: 0x443dd0 is not `cbFilterClanMessage` but the lobby's chat filter
switch (it takes a flag, makes a 44-byte request with it at +0x28 and is called twice by `LobbyReadyToConnectStateHandler`); SOCOM 1's `cbFilterClanMessage` is gone. Corrected in the
source, the map and Ghidra: it is `LobbyToggleChatFilter`, a new function (the user's decision). The tests do not see `UpdateDependents`; `LobbyChangeIntVar` was compared by reading.

## What SOCOM 2 changed

**The servers' list** (`lobby_file.cpp`). A server of its own (MUIS, from `network.rdr`) tells the lobby servers, their players and the news. The command
"GetServerList" (0x449680) runs a state machine that asks for them; without that server the list is the one lobby server of `network.rdr` ("SOCOM Online",
never usable by its status). A server's description names the patch it wants (`$~v0001 http://...`).

**The accounts** (`theUniverse`, 0x5e9300): name, password (only with the valve SecurePassword), town, gender and, per map and side, the last weapons. The
list is a module of the memory card's configuration ("CAcctDB"), registered by the static initialiser 0x5503f0. SOCOM 2 never saves that
configuration (`stage4-zSave.md`), so the accounts live as long as the game runs. No card is written, read or formatted by this code.

**The player's record** (`lobby_account.cpp`) is 232 binary bytes, version 'C'. Older records are brought up step by step: SOCOM 1's text ("Q", "N"),
then 'A', then 'B'. The rating counts from 1000.

**Friends, ignored players and requests** (`lobby_buddies.cpp`) are new: three lists of the server shown by three UI variables.

**Chat** (`lobby_chat.cpp`): a line may go to one player; his account is looked up first, and the lines wait in two queues for the player's number and the text filter.

**Clans** (`lobby_clan.cpp`): the leader's messages can be changed and deleted, the clan has a rating (the mean of its best eight members) that goes to the clans'
ladder, the roster shows each member's state, and a game can be for one clan or clan against clan (`SetClanGame` 0x439770, `EncodeTeamGame` 0x4398e0,
`IsClanGameOpen` 0x439830, `OnCorrectClanTeam` 0x4380f0). Nearly all requests refuse unless the lobby is open and active.

An integer UI variable is written only when it changes (0x44917c "LadderRating", 0x436e90 "ClanRating"): `LobbyChangeIntVar`.

## Guesses

Names: `Clan_Rating` (0x559d0c), `Ladder_Rank` (0x559d24), `Ladder_Total` (0x559d28), `StoredPlayerStats`, `DefaultPlayerStats`, `PlayerStats`, `PlayerStatsA`,
`PlayerStatsB` and their members, `g_cCreateGameClanType` (0x559d14), `ResetClanCallback` (0x4381c0), `m_login_time`, `ClanMessageVec`, `ChatCensorQueue`,
`ChatPlayerQueue`, `LogPlayerStats` (0x442880), `theUniverse`, the statics of `lobby_file.cpp`, `CAcctInfo` and its parts, the three lists of `lobby_buddies.cpp`, and the
records and members of the library's requests in `port/compat/include/medius.h`. The rows 0x438f60 and 0x439170 are the lists' `Add` functions; their marks stand above
the item constructors in `lobby_local.h`.

## Quirks of the target kept in the source

- Accounts: every update clears the whole record, its list of weapons too, and that list's memory is lost. A map name of eight letters is not ended.
- Servers: the list of an earlier visit stays when the one-server list is built, the news are never emptied, and a refused request is not noticed: the
  command then never ends (only a menu waits for it).
- `DeleteClanMessage`, `ModifyClanMessage` and three functions of the friends test 0 instead of the request's result.
- `cbFilterPlayerDescription` writes past the 39 bytes of the description when the text is longer. `LobbyToggleChatFilter` (0x443dd0) makes its request and sends nothing. `cbFilterChat` puts the uncensored line
  into the room, also one meant for one player. `cbQuitClan` leaves the members in the list.
- `cbFilterChat` and `InvitePlayerToClan`'s chat message copy 64 bytes whatever the text's length.
- Not kept (each with a comment): texts copied past a short literal end there (clan names, a clan's description, `ModifyClanMessage`); request buffers that the target
  leaves partly unset are cleared; the badge's buffer has 32 bytes (4 there); a missing description prints as nothing.
- `SOCOM_PORT` only: `ReadSideProfile` reads into a word of its own (the target writes words to odd addresses; nothing calls it there).

## Where the source stands apart from the map

- Functions that SOCOM 1 had stay under their fences in `zNetMedius.cpp`; the marks name the new file. The new files share `lobby_local.h`, to which the clan and invitation
  lists and the statics they need moved.
- `lobby_status.cpp` and `lobby_ladder.cpp` hold only what part 1 calls: `LogPlayerStats`, `LogGameStats`, `LogMediusResponse`, `CheckMediusCallbackStatus`,
  `CheckMediusRequestResult`; `GetLadderRank` (0x43ac80) and its two numbers.
- `MakeDefaultPlayerStats` is a helper for code that the target has in place in `Login`, `Register` and `DecodeAccountStats`.
- Removed: `LobbySendStats`, `Ladder_Rating`, `Team`, the 128 bytes of `PlayerDescription`.
- The removed string "DISABLED" (0x471850 (release)) is named in the mark of "(Leader)" (0x533850).

## Touched outside the part

No marks unless said; behaviour as before.

- Functions of part 2 in `zNetMedius.cpp`: `LobbyReadyToConnectStateHandler` (the record goes into the player's information; `EncodeTeamGame`), `LobbyActiveStateHandler`
  (`RequestPlayerStats`), `CreateNewGameStateHandler` (`SetClanGame`, `EncodeTeamGame`), `JoinGame` and `DoJoinRandomGame` (`DecodeTeamGame`), `cbAccountLogin` (the
  login's time, 0x43ec54), `Open` (the new record's fields), `ReleaseUIResources` (`ResetClanCallback`).
- `znet.h`: `SendChat`, `GetClanMessages`, `FindClanMember`, `Logout`, `RemovePlayerFromClan`, `GetInvitedPlayers`, `GetClanRoster` have SOCOM 2's arguments and answers; `m_login_time`.
- `gamez/zAnim/zanim_menu.cpp`: the calls of `SendChat` and `GetClanMessages`, two mark texts, a local declaration gone.
- `gamez/zFTS/fts_mission.cpp`: under `SOCOM_PORT` `theMemCard` and `theUIVarManager` are built first (`init_priority`), since this module's static initialisers use them. In the
  target the link order does that.
- `port/compat`: the stand-ins of the written functions are gone from `lobby_offline.cpp`; `medius.h` and `medius_offline.cpp` have the new library calls, which all fail.

## Checks

- Emulated against the target, 0 differ: clans, chat, accounts and friends 93799 steps (124 functions), the servers' list and the accounts of `lobby_file.cpp` 11971 steps
  (32 functions). A shorter run of each also compared the names that the callbacks give to `CheckMediusCallbackStatus`: 7814 and 1989 steps, 0 differ.
  Compared are the answers, the requests' bytes, the events, the UI variables' contents, the lists, the statics and (not for `lobby_file.cpp`) the blocks left allocated.
- Left out of the comparison: padding, bytes behind a text's end that either side takes from its stack, and the second of two equal `CValve::Create` calls.
- Stand-ins on both sides, so not tested: the C library's text and memory functions, the allocator, `CRdrEditor`, `CUIVariable`, `CUIVarManager::Add`, `CValve`, the `zrdr_find*`
  functions, the library's calls (their answer is chosen by the test), `PushState`, `IsSpectator`, `OnSealTeam`, `FindRoom`, `LookupMediusCallbackStatus`, `zNetInitEx`, `zNetEnableVoice`,
  `LobbyConnect`, `KM_GetServerKey`, `MediusConnectionIndex`, `SaveRdr`, `CMsgQueue::Push`, and the state machine's `Start`, `Tick`, `IsDone`, constructor and destructor.
- One more run of 9734 steps had one difference: two members with equal ratings (836) stand in the other order in the roster (see below).
- Altered single instructions as controls: 41 of 130 in the first group (12 seeds) and 47 of 150 in `lobby_file.cpp` (14 seeds) were not noticed; 40 and 46 of the noticed ones ended in
  an exception. The reasons, read from the instructions: saved registers and stack frames; the test for an empty list (any other multiple gives the same); a pointer that the callee does
  not use or that a stand-in ignores; addresses tested against NULL; an ignored answer; the default record, which 0x448630 and 0x448ae0 make twice in line, so that the first is
  written over; the unsent request of 0x443dd0; 64-bit forms of the same addition; branches that end one `nop` earlier.
  Two were only reached too seldom: 0x438158 (`OnSealTeam`) and 0x439798 are noticed with 70 seeds.
- Not run: a NULL text in `Censor` (0x44396c) and no chat variable in `UpdateRoomChatDisplay` (0x443e4c); both tests stand in ours, by reading.
- Read only, not run: the destructors, the static initialisers' order (checked in the port's link instead), the edits to part 2's functions, and the order of members with equal
  ratings (the two libraries sort them differently).
- Compile sweeps, fail 0: `zLobby`, `zNetwork`, `zAnim`, `zFTS`, `zSeal`, `zEntity`, `zWeapon`, `zCharacter`, `zCamera`, `zGame`, `zInput`, `zSound`, `zVehicle`, `zUI`, `zAI`,
  `zSave`, `zTwoD`, `Apps/`; the two changed `port/compat` files compile. Test hooks, with and without the trace: 40 of 41 compile; `spawn/hook_spawn.cpp` does not, as before.
- `srcmarks.py --all`: 0 findings in both lanes (this module has no row there yet; its check names only rows of part 2). `literals.py`: 0 off. `audit docblocks`,
  `audit source-trace`, `guard provider`, `audit docs --strict`: ok.

Data: none of these files reads a data file, except the servers' addresses, which zNetwork takes from `network.rdr` (only in SOCOM 2's data; without it the network does not
start and "GetServerList" ends with an empty address). The commands and screens that call this code are in SOCOM 2's menus; SOCOM 1's data, which the build loads today, has
none for friends, clan messages or the servers' list.

## Open points

- For part 2, an integer variable tested before it is written: the ladder's places at 0x43ade8, 0x43b0a8, 0x43ab48 and 0x43af58 (`LobbySetIntVar` in ours writes always).
- For part 2: `cbBuddyGetPermission` (0x44ff10): `BuddyConfirmationVec.Add(message)`, then the top dialog's virtual function +0x28. `UpdateAccountStats` every 300000 ms from the active
  state, first after 120000 (0x559d48). `Ladder_Rank` and `Ladder_Total` are set by 0x43ad80, 0x43aec0 and 0x43b040; until then the rank is 0. `cbGetPlayerInfo` (0x43f7c0),
  `LadderRankingDB::Add` (0x43ba50) and `cbRefreshDMEJoinedCount` (0x446190) read the record with `DecodeAccountStats`. A listed game's clan word is the record's +0x3c; ours takes
  `GenericField3`, which stays 0 until then. `cbLobbyServerConnect` may call `UpdateRoomChatDisplay`.
- zFTS: `cbChatMessage` (0x443a00) in a running game shows "<name> : <text>" by `CMsgQueue::Push` (0x21d9d0) on the mission's queue (0x584090) with kind 1 (message type 2) or 5 (type 1).
  That class is not in our source; the line is dropped until then. `SetPlayerStats` and `GetPlayerStats` are called by 0x23bfc0.
  `GetTeamGameType` is called by 0x233f20, 0x23ae60 and 0x23c220.
- Apps/FTS: `CMenuState::OnChatMessage` (0x4b8940) calls `UpdateRoomChatDisplay`.
- Nothing calls `Serialize` or `UnSerialize` of the accounts, in the target neither.
- Apps/FTS (`st_mpexit.cpp`): 0x4e3420, 0x4e5120 and `GetNewRating` (0x4e53c0, at 0x4e5640) call `SetPlayerStats` and `GetPlayerStats`.
- Part 2, also: `LobbyReadyToConnectStateHandler` calls `LobbyToggleChatFilter(0)` near its entry (0x43ed60) and `(1)` on the way out (0x43f110); `cbGetPlayerInfo` (0x43f7c0) asks
  `BuddyDB::Find` for "FRIEND" (0x43f94c) and copies the friend's online state (`BuddyVec` and `BuddyDB` have to move to `lobby_local.h`); `cbGameWorldPlayerListCallback` (0x446360) reads the
  record with `DecodeAccountStats` too; `IsClanGameOpen` is called by `ClanGameClosed` (0x447b50) and `cbGetRandomGameList` (0x447e20); log calls `LogMediusResponse` and `LogGameStats` in
  0x432c70, 0x446190, 0x446360, 0x451ad0 and 0x452040.
