# Stage 4: gamez/zArchive (SOCOM 2 prototype)

Files: `src/gamez/zArchive/` (`zar_main.cpp`, `zar_search.cpp`, `zar.h`). Map rows: 49 deviating, 36
new, 19 removed, 7 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new function
of the archive's own classes in the instructions and found no difference in what they do, and no key freed
twice or lost that the target does not lose too. A few library instances were not read. `LoadWorld` was
corrected after that reading (see "Touched outside the module").

Method: every function of the module read in `s2_proto.elf` (decompilation, and the instructions where
arguments, widths or the order of tests mattered), Ghidra read-only. Addresses here are SOCOM 2's unless
tagged.

## What SOCOM 2 changed

The file format is the SOCOM 1 release's (version 0x20002), and so are most functions: 29 of the 49
deviating rows differ only in what the compiler made of them.

**The archive owns its keys.** Both `Close` functions call the new `CZAR::ReleaseDirectory`. Keys made
with `new` (an archive being written) are deleted there with everything below them; of keys that were
read, which lie in `m_key_buffer`, only the arrays of children are freed. In SOCOM 1 the maker of a key
had to delete it: doing that now deletes it twice. The work is done by `CKey::Release`, and a key's
destructor frees the child arrays of all the keys below it.

**An archive can be filled up to a size (new).** When the new member `m_file_size` is not 0,
`WriteDirectory` writes 'B' (0xbd in a secured archive) behind the data up to that size. `CZAR` is 184
bytes (180), and the members from `m_data_start` on moved by four. Nothing found sets the member.

**`CZAR::ReadString` (new)** reads a string stored behind its length. `CZSIObject::Read` is its caller.

**`CZAR::SetFilename`** has a body of its own again (`LoadWorld` and `zBoneCloseMission` call it).

**Smaller.** `BufferWrite` first asks for as many bytes as it needs (the release asked for 202 times as
many). The header is cleared in place. Strings and buffers go through `_zstrdup` and `_zfree`.

**Removed.** `FetchString`, `Fetch` with a callback, `Insert` by name, and the word `hackStr`, which is
`si_script.cpp`'s now.

## Guesses

- The name of `m_file_size`, and that the two callbacks given to `for_each` are functions of the file
  (`DeleteKey`, `ReleaseKey`).
- 0x48d44c (release), one byte with no reader, was the empty allocator of the list code.

## Quirks of the target kept in the source

- The filling up counts neither the padding behind the directory nor the data of a temp file, so the file
  ends up larger than asked for by that much.
- A secured archive that is loaded whole from a file it opened itself is inverted twice, once in
  `ReadDirectory` and again in `Fetch`: what `Fetch` gives is still inverted. Streamed (mode 0x20), or on
  a stream of the caller's (the saved games), it is right. The release does the same.
- An archive whose header gives no data size (`BNKSTORE.ZAR`, `VAGSTORE.ZAR`) can only be read streamed:
  loaded whole, `m_data_start` stays 0. The game opens both streamed.
- `FetchLIP` and `FetchAll` leave out `m_data_start`: they are right only for an archive loaded whole.
- The 16 MB buffer for a temp file's data is never freed.

## Where the source stands apart from the map

- `ReleaseDirectory`, `SetFilename` and the `Fetch` functions are written once and called; the target has
  several of them inline.
- The second half of `ReadDirectory` keeps the port's option `SOCOM_PORT_HEAP_KEEP_MENU_ZAR`.

## Touched outside the module

All but `LoadWorld` keep their behaviour, and none carries a mark:

- `zWeapon/zwep_projectilelist.cpp`: a helper `fetch_string` in place of `CZAR::FetchString`. SOCOM 2's
  `ZWepReader::Read` (0x38a4f0) reads another format.
- `zBone/bone_archive.cpp`: a helper `fetch_script` in place of `Fetch` with a callback.
- `zSoftImage/si_script.cpp`: defines `hackStr`. In SOCOM 2 nothing sets it.
- `Apps/FTS/game/database.cpp`: `LoadWorld` ends with `SetFilename(NULL)` as SOCOM 2's does (0x4b099c). Before,
  it could give the literal "ROOT" to `_free` when no library had been opened: a change of behaviour.
- `zSave/zsav_manager.cpp`: `Save` makes its header key with `CreateKey` and `Insert`, and no longer
  deletes keys. SOCOM 2 has no `Save`: the zSave commit takes it out.

## Checks

- A native 32-bit build of the module, `util_stable.cpp` and `util_bufio.cpp` with stand-ins for the file
  and heap functions, under the address and undefined-behaviour sanitizers. The checker of `delete` sizes
  was off: `CIO` has no virtual destructor in the target either. Every archive of the prototype's disc
  (36, and an empty `READERM.ZAR` left out) was opened, its keys listed, and each key's data fetched;
  names, sizes, offsets, child counts and checksums compared with a reader written separately in Python:
  36 of 36 streamed, 34 of 34 loaded whole (without the two stores above). Each was closed and opened again.
- With the same build, archives written and read back: plain, secured, filled up (plain and secured), too
  large to be filled, with a temp file, and a secured one on a stream of the caller's. The headers, padding, filling and data were read by Python too.
- Every block was freed exactly once, apart from the temp file's buffer.
- Not run: the module in the game.

## Open points

- What `m_file_size` is for, and whether a tool rather than the game set it.
- `zBoneCloseMission` calls `SetFilename(NULL)` too (0x2057c4); that comes with zBone.
- Two pairs of the map look missed, compiler-made library code of the key vector: the release's 0x1dac10 with
  0x1fef00 and 0x1db080 with 0x1fef70 (now removed and new). No effect on the source.
- zBone and zSoftImage take over `hackStr` and `ReadString` when they are worked.
