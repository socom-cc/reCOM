# Stage 4: gamez/zLobby (SOCOM 2 prototype)

The module was written in two parts. Part 1 (2026-12-23): `lobby_file.cpp` (65 new), `lobby_buddies.cpp` (35 new), `lobby_chat.cpp` (6 deviating,
2 exact, 31 new), `lobby_clan.cpp` (45 deviating, 4 exact, 31 new), `lobby_account.cpp` (8 deviating, 9 new). Part 2: the other eight files (below, before the open points).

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

# Part 2: the lobby's states, rooms, games, ladders and the local network

Second agent (part 2, 2026-12-23): no fault. A fresh build is byte for byte the author's last; 19772 steps with fresh seeds, 0 differ; five chosen controls noticed. Read against the instructions: the
states and their times, the errors, the local network, `zNetHost`, the game record's formats, the ranks, the rooms' constructors. The three pairs doubted below are confirmed as wrong. Not compared one by one:
the records of `medius.h` (their sizes are, by the runs), every reader of `znet.h`'s layouts in zFTS and Apps/FTS. A variable of type string with a NULL text would become the game's name in the target
(0x4520c8, 0x43ef04), ours keeps "testgame"; `CUIVariable` never stores NULL. Comments and the open points corrected.

`lobby_state.cpp`, `lobby_roomlist.cpp`, `lobby_game.cpp`, `lobby_ladder.cpp`, `lobby_lan.cpp`, `lobby_medius.cpp`, `lobby_playerlist.cpp`, `lobby_status.cpp`: 101 deviating, 11 exact, 94 new
functions (2026-12-23). The module's row in `stage4-modules.tsv` is for both parts.

## What SOCOM 2 changed

**Rooms** (`lobby_roomlist.cpp`). All rooms come from the server's list (one call, 112 bytes a room, no session key). The rooms of `mp_rooms.rdr`, the persistent games and their clones are gone. A room
has a bit for each rank that may enter (`+0x28`); "+Clan - <name>" is only shown to that clan. `cbRoomList` keeps the rooms and no longer shows them: `UpdateRoomListDisplay` does when the menu asks.

**Games.** A game's rules travel with it: 40 of the 256 free bytes of the server's record are `GameStats` (version 'D': rounds, minutes, spectators, equipment, order in the list, ranks, 32 maps).
`EncodeGameStats` (0x446bf0) writes them, `DecodeGameStats` (0x446d30) also reads the older kinds 'A' to 'C' and the first one without a letter. So a list needs no further request for each game: the requests for a
game's security, information and the password are gone. A map sequence has 32 entries. A game may let spectators in with a password of their own (`JoinType` 1), and asks for ranks and for clans.
A random game is chosen from the list as before; the filters are the menu's.

**Ladders** (`lobby_ladder.cpp`): the players' ladder counts from 1 and shows the clan's tag; new are the clans' ladder, its leaders, and the numbers of all players and clans. A player's rank is a
share of the ladder: the best twentieth, three tenths, 85 in a hundred, the rest.

**The local network** (`lobby_lan.cpp`): a room without a server. A query goes out, each host answers with a game's record (0x190 bytes), and the menus use the same list.

**Players** (`lobby_playerlist.cpp`, `lobby_state.cpp`): a room's players show where they are (lobby, room, game). The game's page has three lists: SEALs, terrorists, spectators. A player's page
reads the record of part 1.

**States.** The lobby's own state "ready to connect" also turns the server's text filter off for the game (0x43ed60) and on again (0x43f110). `UpdateAccountStats` runs every 300000 ms in the active state, first
after 120000. `EndSessionStateHandler` does nothing on leaving. `RecoverFromNetError` asks the handler at `m_net_error_handler` only for errors below 32; the others restart the game at once. A callback goes
through `CheckMediusCallbackStatus` nearly everywhere.

## Guesses

Names of my own: `GameStats` and its members, `RoomGame::Take`, `m_unk_194`, `m_unk_199`, `LANGame`'s members, `LanRoom` (0x559d94), `LanGame` (0x5e9470), `ClanLadder_Rank`, `ClanLadder_Total`,
`g_bExecutingClanLadderQuery`, `LobbyClose`, `LobbyConnectionType`, `LobbyConnectCallback`, `LobbyServerConnection` (0x559cc0), `next_player_list_time`, `next_account_stats_time`,
`p_rdr_ed_speclist`, `g_bForceSpectator`, `BriefingRoomDB::Add` (0x434270), `IsSwitchTeamsOK`'s place, `JoinedGamePlayerCount`, the members of `PlayerStats` that the player's page names
(`m_counts`, `m_head_shots`, `m_rounds_won`, `m_rounds_lost`), and the helpers for code that stands in line in the target (`SetSequenceDatabase`, `LobbyGameLevel`, `LobbyGameStatus`, `AddRanks`,
`AddOnlineState`, `AddLadderText`). Records and members of the library's requests are in `port/compat/include/medius.h`.

## Pairs of the map that say something else

- 0x434270 was paired with `BriefingRoom`'s constructor; it is `BriefingRoomDB::Add`, with the constructor in line. Corrected in the map and in Ghidra 2026-12-23, as are the next two.
- 0x4348f0 (named an allocator before) is an empty function called with a room and ""; `BriefingRoom::SetPassword`, a guess.
- 0x4320b0 (paired with the assignment of `MediusGameListResponse` before) is that of `MediusGameList_ExtraInfoResponse`, SOCOM 2's longer record.

## Quirks of the target kept in the source

- `LanJoinGame` puts the minutes into the round-time valve, whose other writers count in seconds, and is true also for a game that it does not find. `LanOpenGameList` forgets an open room.
- `RefreshDMEJoinedCount` tests its "outstanding" flag the wrong way round. The flags of the ladder, the clans' ladder and the player lists stay set after a refused request.
- A player's page gives the rating to `GetLadderRank`, which wants a place.
- `cbGetClanLadderRanking` asks for the list from the place itself, not from two above it. `cbClearGameListFilter` does not read the password filter. `GamePassesFilters` with the locked filter 0 passes nothing.
- `JoinGame` and `LanJoinGame` write a line "%s %d" of the map numbers that nobody reads; here only a comment.
- Not kept (each with a comment): texts copied past the end of a short one end there; a new game's `m_stale` starts false (unset there); the constructor of a room clears its whole record.
- The port's own: `AdvanceMissionSequence` does not read behind the 32nd entry; the LAN's functions test for a list that is not open. `SOCOM_PORT` only: `GetGameRulesSet` and `LobbyGameStatus` test for the valve and the game;
  `LobbyReadyToConnectStateHandler` uses `theMission.m_pNetGame` untested, as the target.

## Where the source stands apart from the map

- Functions that SOCOM 1 had stay in `zNetMedius.cpp`, their marks name the new file. The room's constructor (it has no fence) moved to `lobby_roomlist.cpp`. `BriefingRoomDB::FindRoom(int)` (0x434450, new) stands
  beside the one by name, and its mark in `lobby_roomlist.cpp`: `srcmarks.py` does not tell the two overloads apart.
- `RoomGame` has no virtual destructor: the target deletes games with a plain delete.
- `UpdateRoomListDisplay` sorts with `std::stable_sort`; rooms with equal keys may stand in another order than in the target, as may players of equal names.

## Changed in part 1's files

- `lobby_local.h`: the declarations of part 2; `BuddyDB` and `BuddyVec` moved here from `lobby_buddies.cpp` (`cbGetPlayerInfo` asks `BuddyDB::Find`).
- `zlobby.h`: members of `PlayerStats` named; the LAN functions with their real answers; the comment on the port's stand-ins gone. `lobby_account.cpp`: only those members' names.
- `lobby_status.cpp`: `LogNetAddressList` (0x442990) and `LogMediusRequest` (0x442a20), both without effect. `lobby_ladder.cpp`: the rest of the ladders;
  `LobbySetIntVar` is gone, `LobbyChangeIntVar` leaves a variable alone that has the value.

## Touched outside the module

No marks unless said; behaviour as before.

- `gamez/zNetwork/znet.h`: `BriefingRoom`'s layout, the lobby's map sequence (32), the answers of `Bailout` and `RejoinRoom`. `zNetDme.cpp`: the LAN record has the names of the server's record (it is one);
  `zNetHost` gives the players' limit (+0x24 of the record), which was taken for a port before.
- `gamez/zFTS/fts_net_game.cpp`: the game object still holds 12 maps, the lobby 32: copied through a buffer of 32, the rest 0 (`SetLobbySequence`, a helper).
- `gamez/zAnim/zanim_menu.cpp`: the port's cut of the sequence to 11 maps is gone.
- `port/compat`: the stand-ins of the written functions are gone; `lobby_offline.cpp` has only zFTS's `SetRadioChannel`, `SetJoinRound` and `NetSendSwapSides`. `medius.h`, `medius_offline.cpp`, `dme.h`,
  `dme_offline.cpp` have the new calls (all fail or do nothing) and SOCOM 2's records.

Offline: nothing here runs in single player. The LAN menus open with an empty list; `LanCreateGame` answers true, and `zNetHost` then fails.

## Checks of part 2

- Emulated against the target, 0 differ: 23338 steps over all functions (163 called by themselves, most of the others from them), 19122 steps over the 39 that need more rooms and games, and
  18809 steps of both kinds with the names that callbacks give to `CheckMediusCallbackStatus`. Compared are answers, every request's bytes and size (against the target's `memset`), events, UI variables,
  valves, rooms, games, ladders, players, the statics, the connection records and the objects left allocated; `LookupMediusCallbackStatus` for all codes from -1003 to 5.
  The sizes found one fault: the request for a new room has 148 bytes (a last word, 0), ours had 144. The first reading had stored the server's connection in the lobby's index (0x43f410).
- Part 1's comparison on the same build: 46830 steps, one difference, the known one: two clan members with equal ratings in the other order. (`lobby_file.cpp` was not changed and not run again.)
- Left out of the comparison: padding, bytes behind a text's end, the words that `SendEndGameReport` leaves unset, a random game's `m_stale` (unset there, read by nobody), and the order of two
  entries with equal names. The players of a room therefore have names of their own in the test.
- Stand-ins on both sides, so not tested: the C library's text and memory functions, `rand`, the allocators, `CRdrEditor`, `CUIVariable`, `CUIVarManager::Add`, `CValve`, `CMissionList::GetType` and `GetName`,
  `GetDatabase`, `SetDatabase`, `CMission::UpdateNetGame`, `CGame::Switch`, `C2DString::GetText`, `zSysSleep`, `OnSealTeam`, `OnTerrTeam`, `IsSpectator`, all functions of `CZNetwork`, every call of Medius and DME
  (the test chooses the answer), `CZOnlineLobby::Close` and `RegisterUIVariables`, the game state's `OnChatMessage`, the event handler and `m_net_error_handler`.
- Altered single instructions as controls, with the coverage run's seeds: 130 of 9532 reached instructions. 70 were noticed by a difference; 14 only ended in exceptions, whatever bit was altered (jump targets,
  the stack's return address); 46 were not noticed. Those, read one by one: saved registers and returns (11); a register that already holds the value, or an argument that the callee or the stand-in
  does not use (8); another operation with the same result, as `x - 0` for `x + 0` (7); a branch that enters or leaves one to three instructions beside, with the same effect in the cases that occur (9); the
  library's sort and insertion (5); an address used twice in the same altered form, and bytes behind a text's end (3). The last three were a matter of the inputs: the end of the loop over
  the rooms in `CanJoinRoom` (0x4335e8), the spectators' password bit in `JoinGame` (0x44775c) and an unchanged `room_rank_bits` in `JoinRoom` (0x4338c8). With inputs for them (90 seeds, 0 differ unaltered)
  each is noticed within three seeds.
- Not reached by any run: values that no element can have (a missing child of a variable, 0x4467f0 and the like), `PushState` with a full queue block, the sort's branches for long lists (the library's), `cbGameList` without a
  record. Read only: the destructors, the static initialisers' order, NULL variables, the port's own guards, the edits outside the module.
- Text of every string: all literals of the module exist in the target. `diff4.py` on the six marks that say "source unchanged" or "compiler only": each constant that differs belongs to the layouts named there
  or to the library's in-line code.
- Compile sweeps, fail 0: `zLobby`, `zNetwork`, `zAnim`, `zFTS`, `zSeal`, `zEntity`, `zWeapon`, `zCharacter`, `zCamera`, `zGame`, `zInput`, `zSound`, `zVehicle`, `zUI`, `Apps/FTS`; the changed `port/compat` files compile; no symbol
  of the lobby or the network is missing or defined twice among those objects. Not linked, not booted. Test hooks, with and without the trace: 40 of 41 compile; `spawn/hook_spawn.cpp` does not, as before.
- `srcmarks.py --all`: 0 findings in the release's lane, exit 0. With `--lane apache-proto` it now has one finding and exit 1: this module's, named under the open points; all others are ok. With the start
  commit `f4adde5f` as `--base` this module has 0 findings. `literals.py`: 0 off. `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.

## Open points

- zFTS: `cbChatMessage` (0x443a00) in a running game shows "<name> : <text>" by `CMsgQueue::Push` (0x21d9d0) on the mission's queue (0x584090) with kind 1 (message type 2) or 5 (type 1).
  That class is not in our source; the line is dropped until then. `GetPlayerStats` and `GetLadderRank` are called by 0x23bfc0.
  `GetTeamGameType` is called by 0x233f20, 0x23ae60 and 0x23c220; `IsTeamGame` by 0x23c220 and 0x233f20; `ComeFromLan` by 0x233f20; `IsJoiningAsSpectator` by 0x239a70, 0x239dd0, 0x239e00, 0x23aa90 and
  0x23c220; `SendChat` by 0x23fcf0 (`fts_msgEditor.cpp`).
- zFTS: the number of spectators (`m_NumSpec`, 0x5593e8) is not in our source: `EncodeGameStats` writes 0 for it. The game object's `RoundBlock` has 12 maps (32 in SOCOM 2), so a longer sequence
  is cut for the clients. The own team's word (0x5593f4) is `m_net_team` in ours. `SetRadioChannel`, `SetJoinRound` and `NetSendSwapSides` are still stand-ins in `lobby_offline.cpp`.
- Apps/FTS: `CMenuState::OnChatMessage` (0x4b8940) calls `UpdateRoomChatDisplay`, `FindRoom` (0x4344b0) and the chat list's insert (0x444440). `ComeFromLan` is called by 0x4bb3e0 (`hud_main`), 0x4eb680
  (`hud_scorepopup`) and 0x4e3a80 (`st_mpexit`). `st_mpexit.cpp` still calls `GetLadderRanking`, `st_load.cpp` `GetDMEJoinedCount`: neither is called there in the target.
- Apps/FTS (`st_mpexit.cpp`): 0x4e3420, 0x4e5120 and `GetNewRating` (0x4e53c0, at 0x4e5640) call `SetPlayerStats` and `GetPlayerStats`.
- Nothing calls `Serialize` or `UnSerialize` of the accounts, in the target neither.
- The module's folder is new since the base of stage 4, so `srcmarks.py` has no fences to compare in it (it allows for that since 2026-12-23); those of `zNetMedius.cpp` are compared by the check of `gamez/zNetwork`.
