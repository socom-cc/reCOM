# Stage 4: gamez/zArchive

Files: `src/gamez/zArchive/zar.h`, `zar_main.cpp`, `zar_search.cpp`. Map rows: 32 exact, 39
deviating, 3 new, 10 removed (`notes/zArchive.md`). Worker `socom-release-stage4-w3`, 2026-11-28.
Second agent: `socom-release-stage4-check-k5`, 2026-11-28: one divergence (the temp-file write of the secured path in `Insert(CKey*, ...)` tested its result; the release at 0x1dcc04 does not), corrected by the coordinator from its finding; with that, matches the release.

Method: both executables' instructions side by side (objdump of the loaded images, the
comparison's `build/release/check-zArchive` disassembly), every callee and data address mapped
through `function-map.tsv` and `data-map.tsv`; the vtable slots of `CIO` (+8 Open, +0xc Close,
+0x10 IsOpen, +0x14 GetSize, +0x18 GetMode, +0x20 fseek, +0x24 fread, +0x2c fwrite) read from
`util_systemio.h`. Addresses without a tag are the prototype's.

## Layouts

### zar::CZAR (164 -> 180 bytes)

Proven: `operator new(0xb4)` at the release's construction sites (0xa4 in the prototype), the
constructor's stores, and every member function's accesses through `this`.

| prototype | release | member | evidence |
|---|---|---|---|
| +0x00 | +0x00 | vptr (`__vt__Q23zar4CZAR`, exact pair) | constructor 0x1db528 (release) |
| +0x04 | +0x04 | `m_keys` (CKeyRing: was `std::list<CKey*>`, now a vector; size +0x8, data +0xc of CZAR) | constructor calls `__vector_pod<Ui>` ctor on +4; GetOpenKey 0x1da800 (release) |
| +0x10 | +0x10 | `m_pFileAlloc` | constructor, Close |
| +0x14 | +0x14 | `m_pFile` | every function |
| - | +0x18 | `m_tmp_file` (new, `CIO*`; guess: name): the `<name>_tmp.<ext>` CFileIO | Open 0x1dae1c (release) stores it; Close / Close(bool) close and delete it; Insert, WriteDirectory use it |
| +0x18 | +0x1c | `m_databuffer` | ReleaseDataBuffer, ReadDirectory |
| +0x1c | +0x20 | `m_databuffer_size` | ReadDirectory |
| +0x20 | +0x24 | `m_modified` | Close, ReadDirectory, WriteDirectory |
| +0x24 | +0x28 | `m_data_padded` | constructor (16), Open, Insert, WriteDirectory |
| - | +0x2c | `m_data_start` (new, `s32`; guess: name): file position of the data area | ReadDirectory 0x1da624 / 0x1da67c / 0x1da70c (release); added to the key offset by Fetch(CKey*), Fetch(name, void*, int), FetchString; zeroed by the constructor |
| - | +0x30 | `m_write_buffer` (new, `BUFFER*`; guess: name) | BufferWrite 0x1d97d0 (release) makes it; Insert, WriteDirectory read +0x8; Close frees +0x0 (line 1067) and deletes it; constructor zeroes it |
| +0x28 | +0x34 | `m_head` (was `TAIL m_tail`, 96 bytes; now `HEAD`, 100 bytes; guess: member name) | constructor memset(+0x34, 0, 100); ReadDirectory copies 100 bytes |
| +0x88 | +0x98 | `m_root` | everywhere |
| +0x8c | +0x9c | `m_stable` | constructor, NewKey, ReadDirectory, WriteDirectory |
| +0x90 | +0xa0 | `m_filename` | inline SetFilename, ReOpen; CRdrArchive (zReader) |
| +0x94 | +0xa4 | `m_key_buffer` (`__vector_deleter<CKey>`, 12) | NewKey, ReadDirectory, Close |
| +0xa0 | +0xb0 | `m_bCompress` | constructor |
| +0xa1 | +0xb1 | `m_bSecure` | Securify, Unsecurify, Insert, WriteDirectory |

### zar::HEAD (new, 100 bytes) and zar::TAIL (gone)

The record is written first and read from offset 0 (the user's `TAIL -> HEAD`). `zar.h` already
had a `HEAD` with this layout (its +0x10 word was `padding`); now `m_alignment` per the user.
`TAIL` is removed from `zar.h` (a comment keeps its prototype evidence).

| TAIL (prototype) | HEAD (release) | field | evidence |
|---|---|---|---|
| +0x00 .. +0x0c | +0x00 .. +0x0c | flags, key_count, stable_size, stable_ofs | WriteDirectory stores +0x38 / +0x3c / +0x40 of CZAR |
| - | +0x10 | `m_alignment` (new, `s32`) | WriteDirectory stores m_data_padded (0x1d9c6c (release)); ReadDirectory divides by it, signed `div` (0x1da5d8 (release)) |
| +0x10 | +0x14 | reserved[16] | ReadDirectory's copy (8 doublewords) |
| +0x50 | +0x54 | offset: now the size of the data area (the write buffer's fill) | WriteDirectory 0x1d9ca0 (release), ReadDirectory -> m_databuffer_size |
| +0x54 | +0x58 | crc | copy only |
| +0x58 | +0x5c | appversion | Open, ReadDirectory |
| +0x5c | +0x60 | version: 0x20002 written and required (was 0x20001) | constructor, ReadDirectory, WriteDirectory |

File layout (release): HEAD, string table (stable_size), key records (16 bytes each), padding
('P', 0xaf when secured) to a multiple of the alignment, the data. Key offsets count from the data.

### zar::CKey (24 bytes) and zar::CKeyRing (12 bytes)

| prototype | release | member | evidence |
|---|---|---|---|
| +0x00 | +0x00 | CKeyRing base: was `std::list<CKey*>`, now `std::vector<CKey*>` (MSL `__vector_pod<Ui>`; size +0x4, data +0x8) | CKey constructors call `__vector_pod<Ui>`'s ctor; Read reserves / inserts at the end; every walk reads +4 / +8 |
| +0x0c | +0x0c | m_name | Read, Write, FindKey, fixupKey |
| +0x10 | +0x10 | m_size | Read, Write, FindKey (-1 = deleted) |
| +0x14 | +0x14 | m_offset | Read, Write, Insert |

Unchanged size: `vector_imp<CKey>::insert` / `reserve` pair exact; CreateKey indexes the key buffer
by 24. The open-key stack's top is now `back()`.

### zar::BUFFER (new, 16 bytes; guess: every name)

`{ void* m_data; u32 m_capacity; u32 m_size; u32 m_grow_count; }`, made zeroed by BufferWrite,
destroyed by Close (inline: `_free(m_data, "zar_main.cpp", 1067)` when set, all four zeroed,
then `operator delete`). Declared in `zar.h` with an inline constructor and destructor.

## Deviating functions

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x1d9930 | 0x1d7ff0 | NewKey | imm-only: m_stable / m_key_buffer +0x10; temporary key destroyed by 0x1d9a70 (release) | source unchanged |
| 0x1da1e0 | 0x1d8740 | ReleaseDataBuffer | imm-only: m_databuffer +0x1c | source unchanged |
| 0x1dc8d0, 0x1dc9a0 | 0x1db270, 0x1db340 | Securify, Unsecurify | m_bSecure +0xb1 only | source unchanged |
| 0x1d9ae0 | 0x1d8130 | ~CKey | bytes equal, base dtor `__vector_pod<Ui>`'s | source unchanged |
| 0x1ddb90, 0x1ddbd0 | 0x1dc4a0, 0x1dc4e0 | CKey(), CKey(const char*) | bytes equal, base ctor `__vector_pod<Ui>`'s | source unchanged |
| 0x1ddb40 | 0x1dc450 | CKey::InsertKey | `insert(end, 1, &key)` on the vector | source unchanged (`push_back`) |
| 0x1dd6f0 | 0x1dc0e0 | CKey::FindKey | the loop over the vector inline; same tests | source unchanged |
| 0x1d9f70 | 0x1d8480 | _countKeys | same three nested loops over vectors | source unchanged |
| 0x1da0a0 | 0x1d8600 | CKey::fixupKey | same walk over vectors, inlined one level deeper | source unchanged |
| 0x1dcdd0 | 0x1db680 | Insert(const char*, const void*, int) | bytes equal; failed key destroyed by 0x1d9a70 (release) | source unchanged |
| 0x1da780, 0x1da800, 0x1da890 | 0x1d8cd0, 0x1d8d30, 0x1d8dd0 | GetSize, GetOpenKey, FindKey | open key = `back()` of the vector (was `front()`); m_root +0x98 | `back()` |
| 0x1da830, 0x1da900 | 0x1d8d60, 0x1d8e30 | OpenKey(CKey*), OpenKey(const char*) | `push_back` (was `push_front`) | `push_back` |
| 0x1da9d0 | 0x1d8f00 | CloseKey | inline `pop_back` (size - 1), was the list's erase | `pop_back` |
| 0x1daa30 | 0x1d8f70 | CreateKey | `back()` / `push_back`; offsets | `back()` / `push_back` |
| 0x1dc6f0, 0x1dd120, 0x1dd270 | 0x1db0a0, 0x1dbb30, 0x1dbc70 | Fetch(CKey*, ...), Fetch(name, void*, int), FetchString | seek to `m_data_start + key->m_offset`, compared with the same sum | the sum |
| 0x1dce90 | 0x1db880 | FetchAll | returns the count (was `count != 0`); vector walk inline | returns `s32` count; `zar.h` declaration `s32` |
| 0x1dd7c0 | 0x1dc1d0 | CKey::Read | child count signed, negative -> 0; `reserve(count)` first, then read and append each child | as the release |
| 0x1dd8e0 | 0x1dc2d0 | CKey::Write | each field (name, offset, size) secured in place, written, unsecured; the count from a local | as the release |
| 0x1db500 | 0x1d9c50 | CZAR::CZAR | the new members zeroed, memset 100, version 0x20002, SetFilename inline (lines 102 / 109) | as the release |
| 0x1db380 | 0x1d99a0 | ~CZAR | Close() called (was inline), SetFilename inline, root deleted through 0x1d9a70 (release) | Close() call kept, SetFilename's body written inline |
| 0x1db160 | 0x1d97a0 | Close() | also: temp file closed / deleted; root children and the key stack each cleared and swapped with an empty vector; the write buffer deleted | as the release |
| 0x1daf50 | 0x1d9680 | Close(bool) | as Close() without the directory write-back and the write buffer | as the release |
| 0x1daec0 | 0x1d9560 | ReOpen | `if open return true; return Open(m_filename, appver, mode, 16, false)` | as the release |
| 0x1dacb0 | 0x1d9200 | Open | fifth argument (`$t1`): when set and the name is not NULL, `strtok` the name at "." and open `<base>_tmp.<rest>` in a new CFileIO (mode 0x3c) at +0x18; Close() called on failure | five parameters; `tmp_file` defaults to false (decision below) |
| 0x1da250 | 0x1d87b0 | ReadDirectory | HEAD read at offset 0 (100 bytes, version 0x20002); string table and keys follow; padding skipped with `fseek(pad, SEEK_CUR)` (signed, `m_alignment`); data read from there; `m_data_start` set (0 after the switch to the memory stream); line tags 473 / 503 (both allocators) / 544 | as the release |
| 0x1d9b50 | 0x1d81a0 | WriteDirectory | writes the directory first: version, key count, Pack, alignment, string-table fields and the data size into HEAD; HEAD; string table (secured copy: lines 844 / 848); keys; padding buffer (lines 870 / 875) sized by `stable + 100 + CountKeys(root, true) * GetRecordSize()`, signed `%` by m_data_padded; then the temp file's data in 16 MB chunks (calloc line 886, never freed) or the write buffer; m_modified cleared; returns 0 on every path | as the release |
| 0x1dca70 | 0x1db410 | Insert(CKey*, const void*, int) | no seek on the archive's stream: position from the temp file (0 without one); a secured copy inverted with the unrolled ZAR_SECURE loop; data to the temp file or BufferWrite; offset = that position or the buffer's fill before the write; `m_size`; padding one `_malloc`ed buffer (unsigned `%`), written to the same store; line tags 393 / 408 / 442 / 451 (were 371 / 375) | as the release |

Template instances without a fence (no source; the change follows from `CKeyRing` being a
vector): `~CKeyRing` 0x1db6e0 (calls `__vector_pod<Ui>`'s destructor), the copy / assignment
wrappers 0x1dbce0, 0x1dbd10, 0x1dbd40 (now around `__vector_pod<Ui>` operator= / copy ctor), and
`__vector_deleter<CKey>::clear` 0x1dbf60 (its element destructor is now `vector<CKey*>`'s,
0x1dac10 (release)). `srcmarks.py` reports these five as "no definition fence" (see Checks).

Guesses: the names of the three new members, `BUFFER` and its members, `m_head`, whether `Open`'s
fifth parameter had a default; the `CloseKey` top read (both executables) is left out of the
source as before.

## New functions

| release | file | name | what |
|---|---|---|---|
| 0x1d9780 | zar_main.cpp | `zar::CZAR::BufferWrite(const void*, s32)` (guess: name, sheet row 220) | appends to the write buffer, making it on first use; grows to `4096 + n` (empty) or `capacity * grow_count + 512 KB + n`, then to the exact end if needed; `_calloc(capacity, 202, ...)` line 1108 / `_realloc` line 1109; returns n. The map has it `new` without an owner; it is zArchive's (only caller Insert) |
| 0x1d9a70 | zar_main.cpp (comment only) | a compiler-made key destructor copy (guess: CKey's, sheet 2 row 286) | frees the child array (+0x8), deletes the key when asked; run by `delete` of a key; no source of its own |
| 0x1dda40 | zar_search.cpp | `static s32 zar::CKey::GetRecordSize()` (guess: name and static, sheet row 31) | returns 16; called without `this` |
| 0x1dda50 | zar_search.cpp | `s32 zar::CKey::CountKeys(bool deep)` (name: the user's decision, row 32) | 1 plus, when deep, the count of every child (recursive; the release inlines one level) |

The `ok` cells of the three sheet rows are empty, so all names stay provisional.

Names brought to the user's decisions on 2026-12-04 (row 32). Row 31's decided name `GetSize`
is not written: a static `GetSize()` cannot stand beside CKey's accessor `s32 GetSize() const`
(the same parameters), so `GetRecordSize` stays provisional until the coordinator decides.

## Removed functions

| prototype | function | fence | source |
|---|---|---|---|
| 0x1d9910 | `CZAR::SetFilename` | yes: `release: removed` | definition and declaration deleted; its body is inline at the constructor, the destructor and Open (lines 102 / 109 in the release); ReOpen calls Open |
| 0x1db7e0, 0x1db740 | `CZAR::Insert(const char*, s32)`, `(const char*, u32)` | yes: `release: removed` | definitions, declarations and their two callers' calls deleted (zVisual, below) |
| 0x1d8470 | `list<CKey*>::generic_iterator` ctor | no | template, nothing to delete |
| 0x1d9160 | `list<CKey*>::~list` | no | template |
| 0x1d94e0 | `__vector_imp<CKey>::~__vector_imp` | no | template (Open and ~CZAR call Close() now) |
| 0x1d9740 | `std::swap<CKey>(__vector_deleter&, ...)` | no | template inlined into the member swap; the source's `std::swap` stays |
| 0x1daba0, 0x1dabb0, 0x1dabd0 | list iterator `operator*`, two allocator copy ctors | no | templates of the old `do_assign` |

## Statics and data

| release | prototype | row | where marked |
|---|---|---|---|
| 0x4642e8, 0x4642f0 | - | new: "." and "_tmp." | Open's mark |
| 0x4643a0 | - | new: a second "Memory allocation failure" (the vector templates' literal now emitted with zar_main.cpp) | ~CKey's mark (zar.h) |
| 0x4b42a0 | - | new .bss: the zeroed 100-byte HEAD template | ReadDirectory's mark |
| - | 0x49c010 | removed .bss `@681`: the zeroed TAIL template | ReadDirectory's mark |

`DEFAULT_ZAR_NAME`, `DELETED_ZAR_NAME`, `m_memalign`, `hackStr`, `__vt__Q23zar4CZAR` and the RTTI
and file strings pair exact.

## Touched outside the module

- `src/gamez/zSave/zsav_manager.cpp` (a checked module, finished as its note asked): the three
  `Open` calls pass `false` as the fifth argument; the three marks lose "waiting for zArchive"; a
  comment at the Load walks. `docs/release/notes/stage4-zSave.md`, `stage4-zReader.md`: "done with
  zArchive, 2026-11-28".
- `src/gamez/zReader/zrdr_archive.cpp`: nothing to change; its two `source unchanged` marks hold.
- `src/gamez/zVisual/vis_mesh.cpp` (not yet worked, no mark): `CMesh::Write` lost its
  `Insert("vtype", (s32)1)`, `CSubMesh::Write` its `Insert("vtype", (s32)2)` and
  `Insert("matrix_id", (u32)m_matrix_id)`, which no longer compile; both functions are removed in
  the release (map), so the calls are what the release does not have.

## Other modules must follow

- **gamez/zBone** (`zbone.h`, `bone_archive.cpp`): `CScriptArchive` in the release: +0x00 a
  `std::vector<CZSIScript*>` (was `std::list<CZSIScript*>`; the destructor sets its size to 0 and
  runs `__vector_pod<Ui>`'s destructor), +0x0c the `CZAR` (180 bytes, was 164), +0xc0 the pointer
  `_free`d at bone_archive.cpp line 73 (was +0xb0): 196 bytes (was 180). Destructor (0x1dec50
  (release)): free +0xc0, zero it twice, clear the vector (its size is zeroed in the delay slot
  of the `zBoneUnloadAll` call, 0x1dec90 (release), so before the callee runs), `zBoneUnloadAll()`,
  `~CZAR(+0xc)`, the vector's destructor (corrected by `stage4-zBone.md`, 2026-11-28). The static's constructor is in `__sinit_bone_init.cpp` (0x481be8 (release)): the vector at +0 (0x172e10), then `CZAR(+0xc)`, then `sw zero,0xc0`, which confirms the 196 bytes (found by the second agent).
  `LoadAll` (0x1de9d0 (release)) returns `FetchAll(...) > 0` on the `s32` count (the port's
  `return FetchAll(...)` compiles and gives the same truth). `bone_init.cpp`'s `Open` compiles
  with the default.
- **gamez/zNode**: `zdb::CSaveLoad` holds `m_zfile` (CZAR) at +0x4; the byte after it moves +0xa8
  -> +0xb8 (constructor 0x22e540 (release)); four `Open` calls in `node_saveload.cpp` (default).
- **gamez/zSound**: the static `CSnd::m_vagArchive` / `m_bnkArchive` are 180 bytes; two `Open`
  calls (mode 0x21) in `zsnd_csnd.cpp` (default).
- **gamez/zAnim** (`zanim_load.cpp` LoadZAR / OpenZAR), **gamez/zGrid** (`grid_main.cpp`
  ReadClutter), **gamez/zWeapon** (`zwep_weapon.cpp` Init), **Apps/FTS** (`database.cpp` Open and
  `m_filename`, `st_menu.cpp` ReOpen): their CZAR objects grow by 16 bytes and their `Open` calls
  pass 0 in `$t1`; the port compiles them unchanged with the default argument.
- **gamez/zVisual**: `CMesh::Write` and `CSubMesh::Write` are removed in the release; the module's
  pass deletes them (their `Insert` calls are already gone, above).

## Corrected on the way, not release changes

None.

## Checks

- `python tools/release/srcmarks.py --check gamez/zArchive`: 12 findings, all "no definition
  fence in src/" for template instances (5 deviating, 7 removed, listed above); marked 34
  deviating (12 source unchanged), 3 new, 3 removed, 5 data. The other modules: ok.
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain): `units` 241 of 241.

## Open points

- `BufferWrite`'s first allocation is `_calloc(capacity, 202)`: 202 times the capacity (for a
  save of n bytes about 202 * (4096 + n)); the next `_realloc` shrinks it to the plain size. Kept
  as the release has it; the behaviour check should watch the heap during a save.
- The temp-file path (Open's fifth argument) is dead in the release (every call passes 0); its 16
  MB chunk buffer in WriteDirectory is never freed, as in the release.
- Not run in an emulator: archives written by the port now use the release's format (header
  first, version 0x20002); archives on the prototype disc (0x20001, trailer at the end) no longer
  open.
