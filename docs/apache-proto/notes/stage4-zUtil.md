# Stage 4: gamez/zUtil (SOCOM 2 prototype)

Files: `src/gamez/zUtil/` (`util_bufio.cpp`, `util_memcard.cpp`, `util_output.cpp`, `util_sonyio.cpp`,
`util_stable.cpp`, their headers, and the new `util_crc.cpp`, `util_options.cpp`,
`util_localization.cpp`, `util_statemachine.cpp`). Map rows: 59 deviating, 103 new, 5 removed, 22
exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every marked function in the
instructions: no wrong result in code that runs. Five remarks, all taken in: one on a path that never
runs (`CFileIO::Close`, below), four on the wording of this note and of comments.

Method: every function of the module read in `s2_proto.elf` (decompilation, and the instructions
where arguments or the order of tests mattered), Ghidra read-only. Addresses here are SOCOM 2's
unless tagged.

## What SOCOM 2 changed

**Texts by language (new, `util_localization.cpp`).** `CLocale` holds lists of texts, one a file
`<name>LOC.rdr`, read from `RUN\LOCALE\<folder>\<name>LOC.zar`. A text is found by its number or by its
message id (`_60001_..._MSG`, hashed into 17 buckets). `CLocale::SetLanguage` reloads every list,
opens the language's voice archive and sets the valve `LanguageChoice`. A number without a text gives
`(UNLOCALIZED)`.

**Program options (new, `util_options.cpp`).** `COptions` is a map from a name to a callback, the type
of its value and when it applies: before or after the IOP restarts. The command line is read first;
when its second reading (after the IOP restart) takes nothing, a default reader file, whose options are
all applied, whichever phase they belong to.

**A state machine (new, `util_statemachine.cpp`).** `CSimpleStateMachine` runs a queue of member
functions, each called with enter, update or leave, by its owner's `Tick` or by a thread of its own.

**The memory card class does nothing any more.** Seventeen functions of `CMemCard` are bare returns:
no card is asked, saved to, loaded from or formatted. What still reaches a card is `CMemCard::Delete`
(new) and `CMemCardIO`, which can now start a read or write and ask later (`fread_async`,
`fwrite_async`, `Sync`; three new virtual functions of `CIO`).

**Files.** `CFileIO::Open` has code to look on the hard disk's partition (`pfs0:/`) first, but it never
runs in this executable: `zSysInit` sets `pfsError` to -1 and `pfsMounted` to 0, and nothing found sets
them otherwise. `CFileCD::Read` reads whole
sectors straight into the caller's buffer, whatever its address; the 8 KB `alignedBuffer` is gone. The
disc's table of contents has room for 450 directories and 1500 files (256 and 1024). A folder in the
root path goes before a name that is looked up there. `PS2FileName` puts `;1` only after such a name,
no longer after one with the root path.

**The string table (`CSTable`)** has a virtual table: `Clear`, `Destroy`, `FindString`, `OnStringAdded`,
`OnOverflow`. New: `utf8_decode`, `utf8_len`, `utf8_append`, `crc32`, `strupr`.

## Guesses

The names of: the files `util_crc.cpp`, `util_options.cpp` and all four new headers; every member of the
new classes; the languages' enumerators; `CSimpleStateMachine`'s events; the option flags;
`CFileIO::m_cd_folder`; `_zsys_public::pfsError` and `pfsMounted`; `CMissionFolder` and
`mission_folders`; `compare_locale_id`; the arguments of `fread_async`, `fwrite_async` and `Sync`.

## Quirks of the target kept in the source

- `CLocale::Init` asks for the console's language only when the language is `'c'`, which nothing stores.
- `CLocaleList::FindById` would give the first text for any number below it; a parsed list always starts
  with number 0, so this is never reached.
- After its first load a list whose strings take less than 0x5c00 bytes keeps them in a block of 0x800 or
  0x5c00 bytes (a bigger one stays in the 0x12c00 buffer). A longer translation may then not fit when
  the language changes. A string left over is NULL first (a message id is hashed as NULL, `strlen`), and
  moving the block then adds the distance to it too: it ends as a stray pointer, not as an empty text.
- `CFileIO::Close`, `fread` and `fseek` of a hard-disk file on a disc boot take the descriptor for the
  disc file's object (one word holds either). Ours has two members and closes the descriptor. Never
  reached, as above.
- `COptions::Parse` passes over an option of the other phase but not over its value, which it then
  takes for the name of a file. An option of type 4 (array) is ignored on the command line.
- `CSTable::CreateString` on a table with a free buffer but no free slot has used the bytes already
  when it refuses the string.
- `GetMissionFolders` gives a list that nothing fills.
- `CSimpleStateMachine`'s constructor leaves `m_done` unset; ours clears it in the port only.

## Where the source stands apart from the map

- The bodies written out several times in the ELF are inline helpers here: `build_disc_path`,
  `file_length`, `cd_read_whole_sectors`, `cd_read_sector`, `CLocaleList::Add`, `Clear`, `Hash`,
  `CLocale::FindList`.
- `_zfree` and `_zstrdup` (`mem_overload.cpp`) stay interim in `zsys.h`: they call `_free` and `_strdup`.

## Touched outside the module

- `zTwoD`: `C2DString::GetLocale` (0x361ec0) and `LocaleChanged` (0x361e10), with their two variables.
- `zSound`: `CSnd::OpenVoiceArchives` (0x343ba0), with its archive and sector. `CSnd::Init` does not call it
  yet (0x3468f0 does).
- `zSystem`: `_zstrdup`; two members of `zSys`, never set until `RebootIOP` is done.
- `port/compat`: `sceScfGetLanguage` (answers English), two command numbers in `libmc.h`.
- The test hook `memcard` builds again; the card behaviour it shows is the branch `fts`'s only.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zUtil`: ok; zReader's and the
  release lane's marks still ok.
- Native 32-bit test of the module's own source with the address sanitizer (untracked): string table,
  UTF-8, `crc32` against the standard check value, options from the command line and from a file, the
  state machine with and without a thread, and **all 1,153 texts of the prototype's 14 language
  readers, each found by number and by message id with the file's own text**.

## Open points

- Not run in an emulator (as zReader).
- For the port, when it boots again: module files opened with the root path have no `;1` now, which
  a disc path needs; and an unaligned read of whole sectors while a voice streams arrived 8 bytes early
  in the SOCOM 1 port, which is why that one had `alignedBuffer`.
