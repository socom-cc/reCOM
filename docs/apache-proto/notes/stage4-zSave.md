# Stage 4: gamez/zSave (SOCOM 2 prototype)

Files: `src/gamez/zSave/` (`zsav_manager.cpp`, `zsav_module.cpp`, `zsave.h`). Map rows: 6 deviating, 1
new, 6 removed, 4 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new function
in the instructions and found no difference in what they do. Corrected here after that reading: the callers
of `GetHeader`, the fourth save module, and what zAnim owes.

Method: every function of the module read in `s2_proto.elf` (instructions), Ghidra read-only. Addresses
here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**No game is saved or loaded.** `CSaveManager::Save` and `Load` are gone, as is `RemoveExtension`. Their
callers were functions of `CMemCard`, which are bare returns now (`stage4-zUtil.md`). What is left runs:

- `CMemCard` still makes its two managers, and the modules (`CMission`, `CUIVarManager`,
  `CValveSaveManager`) still register with them.
- `GetHeader` can still read the header of a saved game from a card (`CMemCardIO` works), but both
  callers, `UIDoesSlotHaveGame` (0x1f9000) and `OnListSavedGames` (0x1fb230), first ask `CMemCard::Exists`,
  which returns false.
- `CZUniversInformationServer::CAcctDB` is a fourth `CSaveModule` (table 0x5568f8); the static initialiser of
  `lobby_file.cpp` (0x5503f0) makes it and registers it with the configuration (`theMemCard.m_config`).
- The modules' `Serialize` and `UnSerialize`, `CSaveModule::SaveRdr` and `CSaveManager::SaveRdr` are
  there, but no call of `Serialize` was found (only `Save` made one), and nothing sets the `m_pZar` that
  `SaveRdr` uses.

**Smaller.** `CSaveManager::FindModule` (new) is the search that `RegisterModule` had in it. The list of
keys to delete (`g_KeyToilet`) is gone: an archive deletes its keys itself (`stage4-zArchive.md`). Names
and buffers go through `_zstrdup` and `_zfree`.

The two classes keep their sizes; `m_AbortLoad`, `m_AbortSave` and `m_Filename` have no use left in the
module.

## Guesses

- `SaveRdr`'s name buffer has 80 characters (the source had 64): the frames leave room for 77 to 92 in the
  SOCOM 1 prototype and 65 to 80 here.

## Quirks of the target kept in the source

- `CSaveManager::SaveRdr` returns false whatever happens.
- A module that is destroyed stays in its manager's list.

## Touched outside the module

Nothing. No code in `src/` or `port/` called `Save` or `Load` any more.

## Checks

- A native 32-bit build of zSave and zArchive with stand-ins for the file and heap functions, under the
  address and undefined-behaviour sanitizers: registering (a second module of a name is left out),
  `FindModule`, a reader of a long name put into a secured archive with `SaveRdr`, and `GetHeader` on that
  file and on one that is missing.
- Not run: the module in the game.

## Open points

- `CSaveModule::TestFlags` (0x21d630) belongs to zFTS in the map; its body in `zsave.h` does what the
  target does.
- For zAnim: both callers ask `GetHeader` for version 10 (0x1f90d4, 0x1fb310). Our `OnListSavedGames` still
  passes the release's 2 and lacks the branches for a dummy and a corrupted game; our `UIDoesSlotHaveGame`
  does not read the header yet (the tests at 0x1f90e4 and 0x1f90f8).
