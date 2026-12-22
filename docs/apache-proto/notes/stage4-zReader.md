# Stage 4: gamez/zReader (SOCOM 2 prototype)

The lane's pilot module. Files: `src/gamez/zReader/` (`zrdr.h`, `zrdr_local.h`, `zrdr_archive.cpp`,
`zrdr_edit.cpp`, `zrdr_file.cpp`, `zrdr_local.cpp`, `zrdr_main.cpp`, `zrdr_parse.cpp`, and the new
`zrdr_util.cpp`). Map rows: 67 deviating, 106 new, 34 removed, 2 exact. Written 2026-12-22.

Second agent: `socom-verifier`, 2026-12-22: matches the target on every path in use. Its six points
are corrected: the stream `FindRdr` tests (below), a NULL node given to `IsType`, `CRdrIO`'s destructor
(virtual), `zrdr_sym`'s copy constructor, `ReadArray`'s last argument (a depth), and `zrdr_finduint`'s
conversion (the same as `zrdr_findint`'s).

Method: every function of the module read in `s2_proto.elf` (decompilation, and the instructions
where arguments or the order of tests mattered), Ghidra read-only. Addresses here are SOCOM 2's
unless tagged.

## What SOCOM 2 changed

**The node (`_zrdr`, 8 bytes as before).** An array keeps its element count in the 16-bit `length`
(+2); SOCOM 1 kept the count plus one in an extra first element. `array[0]` is the first element.
Bit 10 of the first word is new: the array belongs to another, equal node (`shared`; name: guess).

**The compiled image** starts with 12 bytes (SOCOM 1: 8):

| offset | size | content |
|---|---|---|
| +0 | 2 | version, compared with the word at 0x557efc (1); another one is refused |
| +2 | 2 | flags; bit 0: the image holds addresses (resolved) |
| +4 | 4 | bytes of the string table, which follows the header |
| +8 | 4 | offset of the root node (16-aligned); its elements follow it |

**Equal arrays are stored once.** `CRdrFile::Pack` first runs `zrdr_dedupe`: an array equal to one met
before is freed and shares that one's nodes. Two empty arrays do not count as equal.

**A real preprocessor.** `CRdrIO` (68 bytes, table 0x554170), a `CBufferIO`, reads a text file whole
and rewrites it before the parser sees it: `#define` with a value that replaces the word, `#undef`,
`#ifdef` / `#else` / `#endif` (nested), `#include` with a name relative to the file's folder. SOCOM 1
read the directives inside the tokenizer, never filled its symbol list and had no `#define`. The file
stack (`CFileStack`, `fstack`) and the globals `cur_zrdr_flags` and `cur_zrdr_path` are gone.

**Flags.** `zrdr_read`'s flags go on to `FindRdr` and `Load`: 1 `ZRDR_FLAG_RAW` skips the archives, 2
`ZRDR_FLAG_PREPROCESS` writes the preprocessed text to `<name>pp`, 4 `ZRDR_FLAG_NONALLOC` uses the
image where it lies in the archive's memory. `CRdrFile` keeps them (+0x30).

**Smaller changes.** A number read from a value of another type is 0 (SOCOM 1 left the output alone).
`zrdr_tobool` takes a real. An empty text file gives NULL. The ASCII writer (`_zrdr::Write`,
`_OutputASCII`, `_NeedQuotes`) is gone. New: `zrdr_toRfloat`, `zrdr_toIRECT`, `zrdr_findIRECT`,
`zrdr_find_string_idx`, `_zrdr::IsType`, `_zrdr::MakeArray`, `CRdrEditor::addfloatnode`,
`CRdrFile::LoadFromBuffer`, `CRdrArchive::FindArchive`, `zrdr_newarray`, `zrdr_compare`.

## Where the source stands apart from the map

- `zrdr_freearray` (its file name is "zrdr_util.cpp" now), `zrdr_countarray` and `zrdr_IsComplex` moved
  between files. Their fences cannot move, so they stay where SOCOM 1's fences are; the marks say so.
- `_zfree` (0x4fe630, `mem_overload.cpp`) gives a block back to one of six pools. Interim, in `zsys.h`:
  it calls `_free`, because our `_calloc` does not use the pools yet.

## Guesses

Names of: the bit `shared`, the image header and its members, the version object, `CRdrIO`'s members,
the members of `zrdr_sym`, the symbol table's type and `m_first`, `_dump_syms` (0x274980, an empty
loop), the two counters of `zrdr_dedupe`, `IRECT`'s members.

## Quirks of the target kept in the source

- An image met already resolved (one used in place a second time) gets its root's array set to the root
  node itself, though the elements stand one node after it (0x271900).
- A tag that is an array's last element gives the place behind the array.
- `#ifdef`, `#define`, `#undef` and `#include` without a blank after them end in the string's range error;
  a directive is cut at a `;` even inside quotes; more than 7 nested `#ifdef`s overrun the array.
- `Load` does not free its copy when the archive read fails.

One deviation, in the port only: `#endif` without `#ifdef` reads the byte before an array in the ELF;
ours reads false. The loop ends there either way.

## Corrected on the way, not a SOCOM 2 change

- `CRdrArchive::FindRdr` tests the stream the archive reads (`m_pFile`, +0x14) in both games (0x270f30;
  0x23ba94 in the SOCOM 1 prototype); our source tested the stream it allocated. They are the same one
  for every `CRdrArchive`.

## Touched outside the module

- `zUtil`: `CSTable::Relocate` (0x367f50) takes over the new buffer; `CSTable::FindString` (0x367940) finds
  empty strings, without which a packed `""` loses its text; `CBufferIO`'s buffer members are
  protected. Still SOCOM 1's there: the virtual hooks `OnStringAdded` / `OnOverflow`, and the three
  new virtual functions of `CIO`.
- `zMath`: `struct IRECT`. `zSystem`: `_zfree`.
- 250 places in 37 files of other modules read an array's count or elements directly. They now use the
  new layout with the same behaviour; no mark, since those modules have not been worked.
- `CZAnimMain::AnimLoadAnimList` used `zrdr_flat_nexttag`, which is gone. SOCOM 2 has no text animation
  loader any more; until zAnim is worked it uses `zrdr_flat_findtag_startidx`, which compares the
  whole word "NAME" where the old one compared its first four letters.
- `ChatPacketHandler` no longer prints the chat list (0x232724: `pop`, then `Set`, as here).
- `RdrFetch_CharacterType` passes flags 0 to `FindRdr` (0x281c34). The save manager's call of `Load`
  passes 0; SOCOM 2 has no such call (zSave's part).
- Test hooks `zreader` and `camcmd` follow the new layout.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zReader`: ok.
- Native 32-bit test of the module's own source (untracked): 13 text readers (directives, nesting,
  includes, quotes, the `pp` file), pack and resolve both ways, finders, editor, `zrdr_pack`; no
  memory error or leak under the address sanitizer.
- **All 42 compiled readers of `READERC.ZAR`, `SOUNDRDR.ZAR` and `ZWEAPON.ZAR` load, resolve back to
  their own bytes, and, cloned and packed again by our `Pack`, give images byte for byte equal to the
  game's.** A separate decoder in Python reads the same values from 41 of them (all but the sound
  reader).

## Open points

- Not run in an emulator. The reader now takes SOCOM 2's images only, so the port cannot boot with
  SOCOM 1's data any more, nor with SOCOM 2's until more modules are done.
