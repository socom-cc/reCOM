# Stage 2: the game modules zArchive, zSystem and zUtil (2026-12-15)

Lists `gamez/zArchive`, `gamez/zSystem` and `gamez/zUtil`, each unsplit (list a), made with
`python tools/release/compare.py --lists gamez/<module>` on the apache-proto lane at HEAD 7e9b521c. The
pairing is the lane's map (see `comparison-start.md`). Checked by `apache-proto-check-g27`, who did
not write the tool. Uncertain rows as the lists have them:

| list | uncertain | deviating (`below-line`) | unsure | new | removed | sampled |
|---|---|---|---|---|---|---|
| zArchive a | 83 | 37 (1 weak) | 6 | 22 | 18 | 15 of 43 |
| zSystem a | 76 | 25 | 4 | 36 | 11 | 15 of 42 |
| zUtil a | 64 | 22 (5 weak) | 2 | 26 | 14 | 15 of 43 |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is
the SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first.
Both executables were decoded with `tools/release/`, with scratch scripts in
`build/apache-proto/check-g27/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- for each pair, every paired caller's two call lists were aligned through the map with the pair
  masked, to see whether SOCOM 1's call falls on the same call place ("k of m SOCOM 1 call places
  agree" counts a call in the same aligned stretch as agreeing);
- vtables were read slot by slot with their RTTI names, and the static initialisers' registered
  (object, destructor) pairs were traced;
- file-name strings passed to the allocators and asserts were read for owners.

Ghidra was not needed. Every uncertain row and every sampled row was read, and all 187 committed
pairs of the three modules were cross-checked (see [How the tool did](#how-the-tool-did)).

## zArchive

### What changed between SOCOM 1 and SOCOM 2

- **`zar::CKey` releases its children.** `~CKey` 0x203780 now calls a recursive release 0x2031b0
  (920 bytes) with its own out-of-line helpers 0x203550..0x203750 (deleter and forwarder functors,
  a `for_each`, iterator and per-type vector helpers). SOCOM 1 had four copies of the element
  destructor (0x1d9a70, 0x1d9ae0, 0x1db6e0, 0x1dac10); SOCOM 2 calls the one `~CKey` at all their
  call places, so 0x1d9a70 pairs and the other three are removed.
- **Both `CZAR::Close` functions share a new release, 0x1fee40.** It frees the root key's tree,
  clears the `CKey` vector by swap, and calls the string table's `Destroy` through the new `CSTable`
  vtable (slot +0xc). `Close(bool)` is 0x200820 (the tool paired it with `vector<CKey*>`'s
  destructor); `Close()` is 0x2008c0.
- **`__vector_deleter<CKey>`'s destructor is split in two layers**: the outer 0x1fefe0 (pair) and
  the element loop with the storage release 0x201630 (new).
- **Per-type helpers replace SOCOM 1's shared `vector_pod<unsigned>` ones**: 0x1fef00 (destructor),
  0x1fef70 (swap), 0x1fefb0 (clear), 0x1fefc0 (constructor), and the swap copies 0x203590,
  0x2035b0, 0x2035d0. Out-of-line one-line helpers: 0x1ff080, 0x1ff790, 0x1ffac0, 0x1ffad0 (and the
  iterator helpers 0x1ff7c0..0x1ff8a0 already settled by `apache-proto-check-g20`).
- **New zar_main.cpp code** (file-name string "zar_main.cpp"): a string reader 0x1ffae0 for
  `CZSIObject::Read`, and a setter of the string at +0xa4 (0x200a70) for `LoadWorld` and the archive
  closer 0x205790.
- **`fixupKey` reaches `FindString` through the `CSTable` vtable**; `FetchAll` inlines `FetchLIP`.
- **The `CKey` constructors moved to the end** (0x203810, 0x203830, with the vector constructor
  inlined). The map leaves both unplaced; the tool paired `CKey()` with 0x203710, a subtree delete.
- **Removed**: `Insert(const char*, const void*, int)`, `Fetch` with a callback, `FetchString`, the
  `list` assignment and copy helpers, and inlined `compressed_pair` / allocator helpers.

### The 0.70 line

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 15 | 13 | 2 (0x200820 at 0.267 is `Close(bool)`; 0x201630 at 0.254 is the split-out inner layer) |
| 0.30 to 0.50 | 12 | 12 | 0 |
| 0.50 to 0.70 | 16 | 14 | 2 (0x1fef00 at 0.691, a per-type destructor; 0x203710 at 0.552, a subtree delete) |
| 0.70 and above, sampled | 3 | 3 | 0 |

The sampled rows below the line (12) are all confirmed except 0x1fef00. The three `Fetch` twins
(float, unsigned, int) are byte-identical on both sides and only their call places tell them apart;
they agree.

## zSystem

### What changed between SOCOM 1 and SOCOM 2

- **A sound queue class family sits before zsys_sched.cpp.** 0x34d120..0x34db80 are the
  constructors and virtuals of `CSndQueue`, `CSndQueueEntry`, `CSndVocalQueue` and
  `CSndVocalQueueEntry` (RTTI names; vtables 0x555000, 0x555018, 0x555030, 0x555048). They are
  reached from `CSnd::PostTick`, `PlaySound3D`, `__sinit_zsnd_csnd.cpp` and the forwarders 0x3443c0 /
  0x3443d0. A new initialiser 0x54e600 (between `__sinit_zsnd_jukebox.cpp` and
  `__sinit_zsys_sched.cpp`) builds three vectors 0x5c7020, 0x5c7040, 0x5c7060 and registers their
  destructor 0x34d0b0. The tool gave 0x34d0b0 to `~CSched_Task`, which is inlined into
  `ClearFreeList` and `Clear`, and gave the rest to zsys_sched.cpp by position.
- **zsys_memory.cpp**: `_strdup` 0x34e680 keeps SOCOM 1's body at its place. The debug operators
  `_new`, `_new_vec`, `_delete` and `_delete_vec` are gone (the library operators are used).
  `mem_overload.cpp`'s pooled strdup 0x4fe590 and free 0x4fe630 took the call places of `_strdup` and
  `_free`; each calls the zsys_memory function for what the pools do not serve. The tool paired the
  wrapper 0x4fe590 with `_strdup`.
- **zsys_init.cpp** starts with a small first-fit heap for the network code (0x34e980 free, 0x34eb20
  allocate, 0x34ec70 destroy, 0x34ecd0 create; all cite "zsys_init.cpp"). `zSysPostInit` is empty.
  `zSysUnloadIRX` is gone with `CMemCard::Uninit`'s body. The `CRegistrant` vector's `begin`, `end`,
  pair `swap` and constructor are inlined, and its `clear` 0x350180 is one store.
- **zsys_spr.cpp** has four new functions: stop and save the GIF DMA channel (0x350860), restore it
  (0x3507f0), save the VU0 registers (0x3509f0) and restore them (0x3508d0). `zSysAddDMA` is replaced
  by `sceVu0CopyVector` in `C2DLine::MakePacket`.
- **zsys_trc.cpp**: `TRC_PowerOffThread` is a shell; its work moved to 0x420db0 (hdd/pfs
  `sceDevctl`, `HeadsetAudioShutdown`, `sceCdPowerOff`).

### The 0.70 line

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 9 | 9 | 0 |
| 0.30 to 0.50 | 8 | 8 | 0 |
| 0.50 to 0.70 | 12 | 10 | 2 (0x34d0b0 at 0.63, a sound-vector destructor; 0x4fe590 at 0.50, the pooled wrapper) |
| 0.70 and above, sampled | 7 | 7 | 0 |

The lowest right pair is `RemoveTask(void*, bool)` at 0.071 (2 of 2 call places agree). The two
initialisers marked unsure (0x54e6b0, 0x54e6f0) register the same destructors for the same objects
as in SOCOM 1.

## zUtil

### What changed between SOCOM 1 and SOCOM 2

- **`CSTable` became virtual** (vtable 0x5554c0, vptr at +0xc; `CUIVarSTable` 0x556490): slot +0x8
  `Clear` 0x367a20, +0xc `Destroy` 0x367b30, +0x10 `FindString` 0x367940, +0x14 an empty virtual
  0x367690, +0x18 0x367790 (returns 0; `CUIVarSTable` overrides it with 0x409550). `Destroy` keeps
  SOCOM 1's body with the fields 4 bytes on; the tool paired it with 0x1fee40, and left the real
  0x367b30 new. `~CSTable` calls `Destroy` through the slot. `ReleaseBuffer` is inlined into
  `CRdrFile::Pack`.
- **`CMemCard` is stubbed.** Every member from `chdir` to `Init` is an 8-byte stub returning 0, 1 or
  nothing, in SOCOM 1's order; `Ascii2Sjis` is gone. Each stub sits at its SOCOM 1 call places, so
  the tool's ten `new` stubs are missed pairs and its stub pairs are right. One stub in the middle
  (0x368ad0, after `CreateIconFiles`) is new. A real new function, 0x3689e0, deletes a card file
  (`sceMcDelete`) for 0x240810, which deletes "FTSCORE.ENC" and "ZSEALETC.ENC"; the tool paired it
  with `Exists`, which is the stub 0x368ab0.
- **`CIO` gained three virtuals** (slots +0x30..+0x38, base 0x274470..0x274490). `CMemCardIO`
  overrides them with 0x3684a0 (`sceMcRead`), 0x368450 (`sceMcWrite`) and 0x3683d0 (`sceMcSync`).
- **UTF-8 helpers** in util_stable.cpp's range: decode one character 0x3676a0, sequence length
  0x367740 (17 callers in text and UI code), encode 0x368290.
- **util_sonyio.cpp**: `XferSectorsToCaller` is inlined into `CFileCD::Read`; an upper-case helper
  0x365a50 is split out of `PS2FileName`; `CFileIO::Open` no longer calls `CFileCD::Find`; the
  `CBufferIO` and `CFileIO` copy constructors are gone with their caller.
- **util_output.cpp**: a new global vector 0x5c7860 with an accessor 0x365960, a destructor 0x366110
  after the file's templates, and a new initialiser 0x54e890 (between `__sinit_ztex_manager.cpp`
  and `__sinit_zvid_init.cpp`).

### The 0.70 line

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 14 | 13 | 1 (0x1fee40 at 0.145, zar's release, not `CSTable::Destroy`) |
| 0.30 to 0.50 | 8 | 7 | 1 (0x3689e0 at 0.373, a card-file delete, not `Exists`) |
| 0.50 to 0.70 | 2 | 2 | 0 |
| 0.70 and above, sampled | 8 | 8 | 0 |

Six of the right pairs below 0.30 are `CMemCard` stubs (0.007 to 0.095), each at its one SOCOM 1
call place. `~CSTable` (0.139) and the `CSTable` constructor (0.208) keep 80 of 84 and 80 of 85 call
places.

## Settled pairs

Every uncertain row of the three lists, and every sampled row, has its verdict and reason in the
block. Confirmed pairs give the call places that agree, the paired calls both sides share, or the
vtable slot or registration. "Missed pair" marks a new or removed row that pairs with another row.
A wrong pair is written as a `new` line for its SOCOM 2 side plus a line for its SOCOM 1 side.
Rows already settled are left out: 0x367690 (`apache-proto-check-g20`), 0x367a20 (`g14`, sampled
here and confirmed), removed 0x1dc5a0 (`apache-proto-check-g11`). The block also settles the
unplaced `CKey` constructors 0x203810 and 0x203830, which are in no list.

```
release	prototype	basis	checker	date
0x1c73f0	0x1dc250	vector_pod<unsigned>::do_assign<const unsigned*>: its SOCOM 1 call place agrees; 6 of 6 paired calls common	apache-proto-check-g27	2026-12-15
0x1e4350	0x1dc150	vector_pod<unsigned>::init<const unsigned*>: its SOCOM 1 call place agrees; 5 of 5 paired calls common	apache-proto-check-g27	2026-12-15
0x1feb30	0x1d9780	zar::CZAR::BufferWrite: 3 of 3 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g27	2026-12-15
0x1fecf0	0x1d9930	zar::CZAR::NewKey: its SOCOM 1 call place agrees; 7 of 8 paired calls common	apache-proto-check-g27	2026-12-15
0x1fef00	new	per-type destructor of the temporary vector in the clear-by-swap of 0x1fee40 and 0x2031b0 (deletes the data word +8, then itself on flag); SOCOM 1 used the shared vector_pod<unsigned> destructor there; the tool's pair with 0x1d9ae0 is wrong: 0x1d9ae0's two SOCOM 1 call places (vector_imp<CKey> insert, reserve) now call ~CKey 0x203780	apache-proto-check-g27	2026-12-15
removed	0x1d9ae0	a SOCOM 1 copy of the CKey element destructor (destroys the key's vector); at both its call places (vector_imp<CKey> insert 0x200e50, reserve 0x2013b0) SOCOM 2 calls ~CKey 0x203780	apache-proto-check-g27	2026-12-15
0x1fef70	new	per-type swap (3 words) of the clear-by-swap in 0x1fee40 and 0x2031b0; SOCOM 1 called the shared vector_pod<unsigned>::swap 0x1db080 there	apache-proto-check-g27	2026-12-15
0x1fefb0	new	per-type clear (size = 0) of the same vector; callers 0x1fee40, 0x2031b0	apache-proto-check-g27	2026-12-15
0x1fefc0	new	per-type constructor (3 words zeroed) of the temporary vector; callers 0x1fee40, 0x2031b0	apache-proto-check-g27	2026-12-15
0x1fefe0	0x1dbff0	__vector_deleter<zar::CKey>::~__vector_deleter: 1 of 3 SOCOM 1 call places agree; 2 of 3 paired calls common; outer layer: calls the new 0x201630 (element loop and storage), then deletes itself on flag; Close() now reaches it through 0x1fee40	apache-proto-check-g27	2026-12-15
0x1ff040	0x1db0e0	__vector_deleter<zar::CKey>::swap: 1 of 2 SOCOM 1 call places agree	apache-proto-check-g27	2026-12-15
0x1ff080	new	forwarder to __vector_deleter<CKey>::clear 0x2015b0; callers 0x1fee40, ~CZAR 0x200b10	apache-proto-check-g27	2026-12-15
0x1ff0b0	0x1d9b50	zar::CZAR::WriteDirectory: its SOCOM 1 call place agrees; 14 of 19 paired calls common	apache-proto-check-g27	2026-12-15
0x1ff4f0	0x1d9f70	_countKeys(zar::CKey*): its SOCOM 1 call place agrees; 3 of 4 paired calls common; its iterator helpers are now out of line (0x1ff7c0..0x1ff8a0, settled new by apache-proto-check-g20)	apache-proto-check-g27	2026-12-15
0x1ff790	new	one-instruction accessor put out of line; callers _countKeys 0x1ff4f0 and CKey::CountKeys 0x202f30	apache-proto-check-g27	2026-12-15
0x1ff8c0	0x1da0a0	zar::CKey::fixupKey: its SOCOM 1 call place agrees; passed to CSTable::Pack as the function pointer by WriteDirectory 0x1ff0b0, as in SOCOM 1; reaches FindString through the CSTable vtable (slot +0x10) instead of a direct call	apache-proto-check-g27	2026-12-15
0x1ffac0	new	iterator copy (one word) put out of line; caller fixupKey 0x1ff8c0	apache-proto-check-g27	2026-12-15
0x1ffad0	new	returns a0 (an inline conversion put out of line); caller fixupKey 0x1ff8c0	apache-proto-check-g27	2026-12-15
0x1ffae0	new	zar_main.cpp (file-name string to _malloc): reads a length-prefixed string into a new zeroed buffer; caller CZSIObject::Read 0x206b30	apache-proto-check-g27	2026-12-15
0x1ffc10	0x1da250	zar::CZAR::ReadDirectory: its SOCOM 1 call place agrees; 19 of 20 paired calls common	apache-proto-check-g27	2026-12-15
0x200150	0x1da780	zar::CZAR::GetSize: its SOCOM 1 call place agrees; 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x2001b0	0x1da800	zar::CZAR::GetOpenKey: 22 of 23 SOCOM 1 call places agree	apache-proto-check-g27	2026-12-15
0x2001e0	0x1da830	zar::CZAR::OpenKey(CKey*): sampled; 21 of 23 SOCOM 1 call places agree; 1 of 2 paired calls common	apache-proto-check-g27	2026-12-15
0x200240	0x1da890	zar::CZAR::FindKey: sampled; 3 of 4 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x200290	0x1da900	zar::CZAR::OpenKey(const char*): sampled; 21 of 24 SOCOM 1 call places agree; 1 of 2 paired calls common	apache-proto-check-g27	2026-12-15
0x200360	0x1da9d0	zar::CZAR::CloseKey: 45 of 50 SOCOM 1 call places agree	apache-proto-check-g27	2026-12-15
0x200790	0x1daec0	zar::CZAR::ReOpen: sampled; 3 of 3 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x200820	0x1daf50	zar::CZAR::Close(bool): missed pair; LoadWorld's call 94 of 110 sits at the same place (between ReleaseDataBuffer and Close()); frees the two buffers, then the key and string-table release 0x1fee40 as Close() does; the tool's pair with vector<CKey*>'s destructor 0x1dac10 is wrong (no shared call place)	apache-proto-check-g27	2026-12-15
removed	0x1dac10	vector<zar::CKey*> destructor, a SOCOM 1 copy of the CKey element destructor; at its call places (CreateKey, __vector_deleter<CKey>::clear) SOCOM 2 calls ~CKey 0x203780	apache-proto-check-g27	2026-12-15
0x2008c0	0x1db160	zar::CZAR::Close(): sampled; 19 of 19 SOCOM 1 call places agree; 5 of 14 paired calls common; its key and string-table release is split out into 0x1fee40	apache-proto-check-g27	2026-12-15
0x200a70	new	zar_main.cpp (file-name string twice): sets the string at +0xa4 (frees the old one, _strdup); callers LoadWorld and the archive closer 0x205790	apache-proto-check-g27	2026-12-15
0x200b10	0x1db380	zar::CZAR::~CZAR: sampled; 8 of 10 SOCOM 1 call places agree; data-word slot (1 of 1); 9 of 13 paired calls common	apache-proto-check-g27	2026-12-15
0x200c90	0x1db500	zar::CZAR::CZAR(const char*, CIO*): 10 of 11 SOCOM 1 call places agree; 7 of 10 paired calls common	apache-proto-check-g27	2026-12-15
0x200e50	0x1db770	vector_imp<zar::CKey>::insert: 4 of 4 SOCOM 1 call places agree; 6 of 15 paired calls common	apache-proto-check-g27	2026-12-15
0x2013b0	0x1dbd70	vector_imp<zar::CKey>::reserve: its SOCOM 1 call place agrees; 6 of 8 paired calls common	apache-proto-check-g27	2026-12-15
0x2015b0	0x1dbf60	__vector_deleter<zar::CKey>::clear: sampled; 1 of 3 SOCOM 1 call places agree; Close() and ~CZAR now reach it through the forwarder 0x1ff080 and 0x1fee40	apache-proto-check-g27	2026-12-15
0x201630	new	the element loop and storage release of __vector_deleter<CKey>'s destructor (calls ~CKey 0x203780 per 24-byte key, frees the data, deletes on flag), split out of SOCOM 1's 0x1dbff0; called by its outer layer 0x1fefe0 and by ~CZAR; the tool's pair with 0x1db6e0 is by that call place only	apache-proto-check-g27	2026-12-15
removed	0x1db6e0	SOCOM 1's per-element CKey destructor inside 0x1dbff0's loop (destroys the key's vector_pod); SOCOM 2 calls ~CKey 0x203780 there, inside 0x201630	apache-proto-check-g27	2026-12-15
0x2016f0	0x1dc5d0	zar::CZAR::FetchLIP: 3 of 4 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g27	2026-12-15
0x201810	0x1dc6f0	zar::CZAR::Fetch(CKey*, void*, int, unsigned): 4 of 10 SOCOM 1 call places agree; 2 of 2 paired calls common; the typed Fetch variants (char**, float*, unsigned*, int*, bool*) no longer call it	apache-proto-check-g27	2026-12-15
0x2019f0	0x1dc8d0	zar::CZAR::Securify: 6 of 6 SOCOM 1 call places agree	apache-proto-check-g27	2026-12-15
0x201ac0	0x1dc9a0	zar::CZAR::Unsecurify: sampled; 9 of 10 SOCOM 1 call places agree	apache-proto-check-g27	2026-12-15
0x201b90	0x1dca70	zar::CZAR::Insert(CKey*, const void*, int): its SOCOM 1 call place agrees; 7 of 9 paired calls common	apache-proto-check-g27	2026-12-15
0x201f00	0x1dce90	zar::CZAR::FetchAll: 3 of 6 paired calls common; FetchLIP is inlined; SOCOM 1's only caller CScriptArchive::LoadAll is a removed row, so no call place can be compared; the SOCOM 2 caller 0x205570 has LoadAll's body (one FetchAll call with CZSIScript::CreateAndReadIt's pair 0x207560 as callback); 572 bytes (was 360)	apache-proto-check-g27	2026-12-15
0x202140	0x1dd120	zar::CZAR::Fetch(const char*, void*, int): 52 of 53 SOCOM 1 call places agree; 4 of 5 paired calls common	apache-proto-check-g27	2026-12-15
0x202350	0x1dd3e0	zar::CZAR::Fetch(const char*, char**): 2 of 2 SOCOM 1 call places agree; 4 of 6 paired calls common	apache-proto-check-g27	2026-12-15
0x2025e0	0x1dd4e0	zar::CZAR::Fetch(const char*, float*): 3 of 4 SOCOM 1 call places agree; 2 of 4 paired calls common; byte-identical twins on both sides (Pf, PUi, Pi), told apart by call places only	apache-proto-check-g27	2026-12-15
0x202750	0x1dd560	zar::CZAR::Fetch(const char*, unsigned*): sampled; 2 of 2 SOCOM 1 call places agree; 2 of 4 paired calls common; byte-identical twin, told apart by call places only	apache-proto-check-g27	2026-12-15
0x2028c0	0x1dd5e0	zar::CZAR::Fetch(const char*, int*): 6 of 7 SOCOM 1 call places agree; 2 of 4 paired calls common; byte-identical twin, told apart by call places only	apache-proto-check-g27	2026-12-15
0x202a30	0x1dd660	zar::CZAR::Fetch(const char*, bool*): sampled; its SOCOM 1 call place agrees; 2 of 4 paired calls common	apache-proto-check-g27	2026-12-15
0x202b90	0x1dd6f0	zar::CKey::FindKey: sampled; 13 of 13 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x202dc0	0x1dd8e0	zar::CKey::Write: sampled; its SOCOM 1 call place agrees; 8 of 8 paired calls common	apache-proto-check-g27	2026-12-15
0x202f30	0x1dda50	zar::CKey::CountKeys: its SOCOM 1 call place agrees	apache-proto-check-g27	2026-12-15
0x203170	0x1ddb40	zar::CKey::InsertKey: its SOCOM 1 call place agrees; 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x2031b0	new	releases a key's children recursively (920 bytes; iterator helpers 0x1ff7e0..0x1ff880, the per-type vector helpers, ~CKey); callers 0x1fee40, 0x203710, 0x203750, ~CKey 0x203780	apache-proto-check-g27	2026-12-15
0x203550	new	deleter functor `j delete` with a0 = a1; caller 0x2031b0	apache-proto-check-g27	2026-12-15
0x203560	new	returns a0 (inline conversion put out of line); caller 0x2031b0	apache-proto-check-g27	2026-12-15
0x203570	new	returns a0, as 0x203560; caller 0x2031b0	apache-proto-check-g27	2026-12-15
0x203580	new	returns a0 + 8 (address of a vector data word); caller 0x2031b0	apache-proto-check-g27	2026-12-15
0x203590	new	per-type swap<unsigned>-shaped helper; caller 0x2031b0	apache-proto-check-g27	2026-12-15
0x2035b0	new	per-type swap<unsigned>-shaped helper; caller 0x2031b0	apache-proto-check-g27	2026-12-15
0x2035d0	new	per-type swap<unsigned>-shaped helper; caller 0x2031b0	apache-proto-check-g27	2026-12-15
0x2035f0	new	iterator constructor (stores a1); caller 0x2031b0	apache-proto-check-g27	2026-12-15
0x203600	new	clear-and-free of a vector (swap with an empty temporary, delete the old data); caller 0x2031b0	apache-proto-check-g27	2026-12-15
0x203680	new	for_each over a vector of words, calling the functor in a2; caller 0x2031b0	apache-proto-check-g27	2026-12-15
0x203700	new	per-type clear (size = 0); caller 0x2031b0	apache-proto-check-g27	2026-12-15
0x203710	new	deletes a key with its subtree (0x2031b0, then ~CKey with delete); caller 0x2031b0; the tool's pair with CKey::CKey() is wrong: the constructor is 0x203810	apache-proto-check-g27	2026-12-15
0x203750	new	forwarder to 0x2031b0; its address is loaded by 0x2031b0	apache-proto-check-g27	2026-12-15
0x203780	0x1d9a70	zar::CKey::~CKey: 3 of 3 SOCOM 1 call places agree; 2 of 2 paired calls common; now releases the children (0x2031b0)	apache-proto-check-g27	2026-12-15
0x203810	0x1ddb90	zar::CKey::CKey(): missed pair (unplaced new row, not in a list); same callers NewKey 0x1fecf0 and CreateKey 0x200380; zeroes the 24-byte key with the vector constructor inlined	apache-proto-check-g27	2026-12-15
0x203830	0x1ddbd0	zar::CKey::CKey(const char*): missed pair (unplaced new row; SOCOM 1 side is a removed row of this list); same three callers NewKey, CreateKey, CZAR::CZAR; stores the name at +0xc	apache-proto-check-g27	2026-12-15
0x25cd20	0x1dc390	__list_imp<const void*>::init<generic_iterator>: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g27	2026-12-15
0x1c6ff0	0x1dc0b0	vector_pod<unsigned>::operator=: sampled; 2 of 3 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
removed	0x1daca0	__vector_deleter<CKey>::data: inlined	apache-proto-check-g27	2026-12-15
removed	0x1db080	shared vector_pod<unsigned>::swap: split into per-type copies in SOCOM 2 (0x1fef70 here; others in other units, see the zNode note)	apache-proto-check-g27	2026-12-15
removed	0x1dbcb0	compressed_pair_imp<allocator<CKey>>::first: inlined	apache-proto-check-g27	2026-12-15
removed	0x1dbcc0	compressed_pair_imp<allocator<CKey>>::swap: inlined	apache-proto-check-g27	2026-12-15
removed	0x1dbce0	__list_imp<const void*>::operator=: no SOCOM 2 caller left (the list assignment is gone)	apache-proto-check-g27	2026-12-15
removed	0x1dbd10	list<zar::CKey*>::operator=: no SOCOM 2 caller left	apache-proto-check-g27	2026-12-15
removed	0x1dbd40	__list_imp<const void*> copy constructor: no SOCOM 2 caller left	apache-proto-check-g27	2026-12-15
removed	0x1dc4e0	compressed_pair_imp<allocator<const void*>>::first: inlined	apache-proto-check-g27	2026-12-15
removed	0x1dc4f0	alloc_ptr<__list_deleter node>::get: inlined	apache-proto-check-g27	2026-12-15
removed	0x1dc500	compressed_pair_imp constructor (list node allocator): inlined	apache-proto-check-g27	2026-12-15
removed	0x1dc520	compressed_pair<number, node*> constructor: inlined	apache-proto-check-g27	2026-12-15
removed	0x1dc540	allocator<__list_deleter node>::allocate: inlined	apache-proto-check-g27	2026-12-15
removed	0x1dcdd0	zar::CZAR::Insert(const char*, const void*, int): no SOCOM 2 caller and no body left	apache-proto-check-g27	2026-12-15
removed	0x1dd000	zar::CZAR::Fetch(const char*, callback, void*): no SOCOM 2 caller and no body left	apache-proto-check-g27	2026-12-15
removed	0x1dd270	zar::CZAR::FetchString: no SOCOM 2 caller and no body left	apache-proto-check-g27	2026-12-15
0x34d0b0	new	destructor of the three new 0x20-byte sound vectors 0x5c7020, 0x5c7040, 0x5c7060, registered by the new initialiser 0x54e600 (between __sinit_zsnd_jukebox.cpp and __sinit_zsys_sched.cpp); same body as 0x34d620; the tool's pair with ~CSched_Task is wrong	apache-proto-check-g27	2026-12-15
removed	0x30ad40	CSched_Task::~CSched_Task: inlined; at its two SOCOM 1 call places (ClearFreeList 0x34dd50, Clear 0x34e010) SOCOM 2 calls delete or the free wrapper 0x4fe630 directly	apache-proto-check-g27	2026-12-15
0x34d120	new	CSndQueue helper: walks the vector at +0x14/+0x18; callers 0x34d1e0, 0x34d850; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d180	new	CSndQueue helper: walks the vector at +0x8/+0xc; callers 0x34d1e0, 0x34d3d0, 0x34d850; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d1e0	new	CSndQueue virtual (vtable 0x555000 slot +0xc): calls 0x34d180, 0x34d120; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d210	new	CSndQueue helper (three vector erases); caller 0x34d460; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d390	new	CSndQueue virtual (vtable 0x555000 slot +0x8): stops the instance at +0x1c; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d3d0	new	CSndQueue helper; caller 0x34d9b0; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d460	new	sound queue tick (IsPlaying, ReleaseSoundInstance, 0x34d210); caller CSnd::PostTick 0x343390; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d530	new	virtual of CSndQueue and CSndVocalQueue (slot +0x14 of 0x555000 and 0x555030): frees the entries, clears by swap; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d620	new	per-type vector destructor; caller 0x34d530; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d690	new	per-type vector swap; caller 0x34d530; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d6d0	new	per-type vector clear; caller 0x34d530; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d6e0	new	per-type vector constructor; caller 0x34d530; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d700	new	CSndQueue virtual (slot +0x10): creates a 20-byte CSndQueueEntry (vtable 0x555018); RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d7a0	new	CSndQueue constructor (vtable 0x555000); caller 0x34db40; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d7d0	new	CSndQueueEntry virtual (vtable 0x555018 slot +0x8); RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d800	new	setter of byte +0x10; caller 0x34d890; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d810	new	setter of +0x4/+0x8/+0xc; caller 0x34d9b0; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d820	new	CSndQueueEntry constructor (vtable 0x555018); caller 0x34da90; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d850	new	CSndVocalQueue virtual (vtable 0x555030 slot +0xc); RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d890	new	sound queue call reached by the forwarder 0x3443c0 (settled new by apache-proto-check-g4) from CZSealBody::OnDeath; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d980	new	CSndVocalQueue virtual (slot +0x8): 0x34d390, then +0x20 = -1; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34d9b0	new	sound queue call reached by 0x3443d0 from CCharacterType::PlayAt; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34da90	new	CSndVocalQueue virtual (slot +0x10): creates a 40-byte CSndVocalQueueEntry (vtable 0x555048); RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34db40	new	CSndVocalQueue constructor (vtable 0x555030); caller __sinit_zsnd_csnd.cpp 0x54e2b0; RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34db80	new	CSndVocalQueueEntry virtual (vtable 0x555048 slot +0x8); RTTI names CSndQueue, CSndQueueEntry, CSndVocalQueue, CSndVocalQueueEntry; no such class in SOCOM 1	apache-proto-check-g27	2026-12-15
0x34dbf0	0x30adb0	CSched_Manager::Tick: sampled; 2 of 2 SOCOM 1 call places agree; 2 of 5 paired calls common	apache-proto-check-g27	2026-12-15
0x34dd50	0x30af50	CSched_Manager::ClearFreeList: 8 of 8 SOCOM 1 call places agree; 9 of 19 paired calls common; ~CSched_Task inlined	apache-proto-check-g27	2026-12-15
0x34e010	0x30b280	CSched_Manager::Clear: sampled; 3 of 3 SOCOM 1 call places agree; 2 of 5 paired calls common	apache-proto-check-g27	2026-12-15
0x34e0f0	0x30b340	CSched_Manager::RemoveTask(void*, bool): 2 of 2 SOCOM 1 call places agree	apache-proto-check-g27	2026-12-15
0x34e170	0x30b410	CSched_Manager::RemoveTask(const char*, bool): 19 of 19 SOCOM 1 call places agree; 1 of 3 paired calls common	apache-proto-check-g27	2026-12-15
0x34e240	0x30b4f0	CSched_Manager::AddTask: 19 of 19 SOCOM 1 call places agree; 5 of 8 paired calls common	apache-proto-check-g27	2026-12-15
0x34e400	0x30b6d0	CSched_Manager::CSched_Manager: its SOCOM 1 call place agrees; 3 of 3 paired calls common	apache-proto-check-g27	2026-12-15
0x34e460	0x30b740	remove_if<list<CSched_Task*>::iterator>: sampled; its SOCOM 1 call place agrees; 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x34e550	0x30b830	remove_copy_if<list<CSched_Task*>::iterator>: sampled; its SOCOM 1 call place agrees	apache-proto-check-g27	2026-12-15
0x34e610	0x30b8e0	CSched_Manager::~CSched_Manager: 2 of 2 SOCOM 1 call places agree; 1 of 7 paired calls common	apache-proto-check-g27	2026-12-15
0x34e680	0x30b9e0	_strdup: missed pair; SOCOM 1's body unchanged (strlen, DIntr, malloc, strcpy, EIntr, zVid_Assert with "zsys_memory.cpp", line 719 for 682) at its place before _calloc; called only by 0x4fe590, as _free 0x34e8e0 is called only by the free wrapper 0x4fe630	apache-proto-check-g27	2026-12-15
0x4fe590	new	mem_overload.cpp: pooled strdup (strings up to 24 bytes from the pool allocator 0x4fe940, longer ones through _strdup 0x34e680); it took _strdup's call places (80 agree), as 0x4fe630 took _free's; the tool paired the wrapper	apache-proto-check-g27	2026-12-15
0x34e710	0x30ba70	_calloc: 98 of 111 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g27	2026-12-15
0x34e800	0x30bb60	_memalign: sampled; 11 of 12 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g27	2026-12-15
0x34e980	new	zsys_init.cpp (file-name string; line 1181): frees a block into a small first-fit heap; caller 0x393200 (network heap callback)	apache-proto-check-g27	2026-12-15
0x34eb20	new	zsys_init.cpp (file-name string): allocates from the same first-fit heap; caller 0x393210	apache-proto-check-g27	2026-12-15
0x34ec70	new	zsys_init.cpp (file-name string): destroys the heap; caller 0x392450 (network shutdown)	apache-proto-check-g27	2026-12-15
0x34ecd0	new	zsys_init.cpp (file-name string): creates the heap (_malloc); caller 0x392f10 (network.rdr set-up)	apache-proto-check-g27	2026-12-15
0x34eda0	0x30be90	zSysSetTimerRate: its SOCOM 1 call place agrees	apache-proto-check-g27	2026-12-15
0x34ee50	0x30bf10	zSysReset: its SOCOM 1 call place agrees; 7 of 7 paired calls common	apache-proto-check-g27	2026-12-15
0x34f1d0	0x30c2a0	zSysLoadIRX: sampled; 30 of 32 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g27	2026-12-15
0x34f240	0x30c310	zSysShutdown: sampled; 3 of 3 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g27	2026-12-15
0x34f270	0x30c340	zSysPostInit: sampled; its SOCOM 1 call place agrees; the body is now empty (jr ra)	apache-proto-check-g27	2026-12-15
0x34f280	0x30c360	zSysInit: its SOCOM 1 call place agrees; 2 of 3 paired calls common	apache-proto-check-g27	2026-12-15
0x34f2f0	0x30c3c0	CIOPManager::RebootIOP: sampled; 3 of 3 SOCOM 1 call places agree; 47 of 58 paired calls common	apache-proto-check-g27	2026-12-15
0x34fb40	0x30c970	remove_if<CRegistrant*, bool(*)(CRegistrant&)>: 2 of 2 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x34fc30	0x30ca00	vector_imp<CRegistrant>::erase: 3 of 3 SOCOM 1 call places agree	apache-proto-check-g27	2026-12-15
0x34fe20	0x30cae0	remove_copy_if<CRegistrant*, bool(*)(CRegistrant&)>: sampled; its SOCOM 1 call place agrees	apache-proto-check-g27	2026-12-15
0x350090	0x30cd10	__vector_deleter<CRegistrant>::~__vector_deleter: sampled; 1 of 2 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g27	2026-12-15
0x350100	0x30cd80	CIOPManager::~CIOPManager: its SOCOM 1 call place agrees; 1 of 2 paired calls common; the vector destructor is inlined	apache-proto-check-g27	2026-12-15
0x350180	0x30ce10	__vector_deleter<CRegistrant>::clear: missed pair; first call of its destructor 0x350090 as in SOCOM 1 0x30cd10, and at its place in reserve 0x34fef0; the empty element loop is gone, the final size = 0 store is the same	apache-proto-check-g27	2026-12-15
0x350190	0x30ce60	CSPR::Copy: sampled; 7 of 7 SOCOM 1 call places agree	apache-proto-check-g27	2026-12-15
0x3501e0	0x30cec0	CSPR::Kick: sampled; 23 of 23 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x3502d0	0x30cfb0	zSysFifoKick: 20 of 22 SOCOM 1 call places agree	apache-proto-check-g27	2026-12-15
0x350600	0x30d280	zSysFifoEnable: 4 of 4 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x3507c0	0x30d420	zSysFifoInit: sampled; its SOCOM 1 call place agrees	apache-proto-check-g27	2026-12-15
0x3507f0	new	restores the GIF DMA channel registers (0x10009000..0x10009030) and D_CTRL 0x1000e000 saved by 0x350860, restarting the channel on a flag; callers CVideo::ReadGsMemory and two new video functions (0x36f8e0, 0x36feb0); in zsys_spr.cpp's range	apache-proto-check-g27	2026-12-15
0x350860	new	stops the GIF DMA channel and saves its registers and D_CTRL; same callers; in zsys_spr.cpp's range	apache-proto-check-g27	2026-12-15
0x3508d0	new	restores the VU0 registers (lqc2) from a slot of 0x5c7100 with interrupts off; caller CLoadState::Tick; in zsys_spr.cpp's range	apache-proto-check-g27	2026-12-15
0x3509f0	new	saves the VU0 registers (sqc2) to that slot; caller CLoadState::Tick; in zsys_spr.cpp's range	apache-proto-check-g27	2026-12-15
0x350d10	0x30d650	InterruptFromVIF0: its SOCOM 1 call place agrees	apache-proto-check-g27	2026-12-15
0x420d00	0x404780	_UnPreparePowerOff: its SOCOM 1 call place agrees; 3 of 3 paired calls common	apache-proto-check-g27	2026-12-15
0x420d80	0x404800	TRC_PowerOffThread: its SOCOM 1 call place agrees; 1 of 6 paired calls common; only the thread shell remains; the work is split out into 0x420db0	apache-proto-check-g27	2026-12-15
0x420db0	new	zsys_trc.cpp: the power-off work split out of TRC_PowerOffThread (sceDevctl on "hdd"/"pfs:", HeadsetAudioShutdown, sceCdPowerOff); caller TRC_PowerOffThread 0x420d80	apache-proto-check-g27	2026-12-15
0x54e6b0	0x485630	__sinit_zsys_sched.cpp: registers ~CSched_Manager 0x34e610 for 0x5c7080 as SOCOM 1 registers 0x30b8e0; initialiser table order	apache-proto-check-g27	2026-12-15
0x54e6f0	0x4856d0	__sinit_zsys_init.cpp: registers ~CIOPManager 0x350100 for 0x5c70b0 as SOCOM 1 registers 0x30cd80; initialiser table order	apache-proto-check-g27	2026-12-15
removed	0x30bc40	_new_vec: operator new[] (0x1818f0) now calls the library operator new	apache-proto-check-g27	2026-12-15
removed	0x30bcb0	_delete_vec: operator delete[] (0x181560) now calls the library operator delete	apache-proto-check-g27	2026-12-15
removed	0x30bcf0	_new: the library operator new 0x181a00 calls malloc and __throw at its place	apache-proto-check-g27	2026-12-15
removed	0x30bd60	_delete: its callers now call operator delete 0x181580 or the free wrapper 0x4fe630	apache-proto-check-g27	2026-12-15
removed	0x30c260	zSysUnloadIRX: its only caller CMemCard::Uninit is a stub in SOCOM 2	apache-proto-check-g27	2026-12-15
removed	0x30c940	vector_imp<CRegistrant>::begin: inlined in RebootIOP	apache-proto-check-g27	2026-12-15
removed	0x30c950	vector_imp<CRegistrant>::end: inlined in RebootIOP	apache-proto-check-g27	2026-12-15
removed	0x30ccf0	compressed_pair_imp<allocator<CRegistrant>>::swap: inlined in reserve and insert	apache-proto-check-g27	2026-12-15
removed	0x30cdf0	__vector_deleter<CRegistrant> constructor: inlined in __sinit_zsys_init.cpp	apache-proto-check-g27	2026-12-15
removed	0x30d450	zSysAddDMA: C2DLine::MakePacket calls sceVu0CopyVector at its place	apache-proto-check-g27	2026-12-15
0x1fee40	new	zArchive: the key and string-table release split out of both CZAR::Close functions (0x2008c0, 0x200820): 0x2031b0 on the root key, the CKey vector cleared by swap, then the string table's Destroy through its vtable slot +0xc; the tool's pair with CSTable::Destroy is wrong	apache-proto-check-g27	2026-12-15
0x367b30	0x31d000	CSTable::Destroy: missed pair; vtable slot +0xc of CSTable 0x5554c0 and CUIVarSTable 0x556490, called through that slot by 0x1fee40 and ~CSTable 0x368160; SOCOM 1's body with the fields 4 bytes on (vptr at +0xc): frees the buffer when owned or each string, then clears by swap; "util_stable.cpp" twice as in SOCOM 1	apache-proto-check-g27	2026-12-15
0x367c80	new	per-type swap used by CSTable::Destroy 0x367b30 (SOCOM 1 used the shared vector_pod<unsigned> helpers)	apache-proto-check-g27	2026-12-15
0x367cc0	new	per-type clear used by CSTable::Destroy 0x367b30	apache-proto-check-g27	2026-12-15
0x367cd0	new	per-type constructor used by CSTable::Destroy 0x367b30	apache-proto-check-g27	2026-12-15
0x367790	new	CSTable virtual at vtable 0x5554c0 slot +0x18, returns 0 (CUIVarSTable overrides it with 0x409550); CSTable has no vtable in SOCOM 1	apache-proto-check-g27	2026-12-15
0x3676a0	new	decodes one UTF-8 character (1 to 3 bytes) at *a0; callers C2DString::UpdatePos and new text code (0x362630, 0x362870, 0x41ae40, 0x41b150); no file string, in util_stable.cpp's range	apache-proto-check-g27	2026-12-15
0x367740	new	length of the UTF-8 sequence at *a0 (1, 2 or 3); 17 callers (C2DString::UpdatePos, CTeleType::Tick, new UI text code); no file string, in util_stable.cpp's range	apache-proto-check-g27	2026-12-15
0x368290	new	appends a code point as UTF-8 (1 to 3 calls of 0x1fe300); caller 0x41b620 (new UI text code); between util_stable.cpp and util_memcard.cpp	apache-proto-check-g27	2026-12-15
0x365960	new	returns &0x5c7860, a new 12-byte vector object; caller Unload_MissionReader (result unused); its destructor 0x366110 is registered by the new initialiser 0x54e890	apache-proto-check-g27	2026-12-15
0x366110	new	destructor of the vector 0x5c7860 (size = 0, delete the data, delete on flag), registered by the new initialiser 0x54e890 (between __sinit_ztex_manager.cpp and __sinit_zvid_init.cpp); after util_output.cpp's remove_copy_if	apache-proto-check-g27	2026-12-15
0x365a50	new	upper-cases a string in place (strlen, toupper per byte), split out of PS2FileName; callers CFileIO::Open 0x366f10, PS2FileName 0x367390; between RegisterRebootCallback and zUtilUninit	apache-proto-check-g27	2026-12-15
0x365970	0x31b2d0	CIOPManager::UnRegisterRebootCallback: 2 of 2 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g27	2026-12-15
0x365ae0	0x31b3b0	remove_if<CRegistrant*, delid>: sampled; its SOCOM 1 call place agrees; 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x365bc0	0x31b420	vector_imp<CRegistrant>::insert: its SOCOM 1 call place agrees; 6 of 6 paired calls common	apache-proto-check-g27	2026-12-15
0x366080	0x31b8c0	remove_copy_if<CRegistrant*, delid>: its SOCOM 1 call place agrees	apache-proto-check-g27	2026-12-15
0x366230	0x31b9b0	CFileCD::Read: sampled; 3 of 3 SOCOM 1 call places agree; 21 of 33 paired calls common; XferSectorsToCaller is inlined	apache-proto-check-g27	2026-12-15
0x366600	0x31bdc0	CFileCD::Find: 2 of 4 SOCOM 1 call places agree; 1 of 3 paired calls common; CFileIO::Open no longer calls it	apache-proto-check-g27	2026-12-15
0x3666c0	0x31be60	CFileCD::BuildTOC: its SOCOM 1 call place agrees; 18 of 20 paired calls common; "util_sonyio.cpp" as in SOCOM 1	apache-proto-check-g27	2026-12-15
0x366f10	0x31c6d0	CFileIO::Open: 6 of 6 SOCOM 1 call places agree; data-word slot (1 of 1); 6 of 21 paired calls common; vtable slot +0x8 of CFileIO	apache-proto-check-g27	2026-12-15
0x367390	0x31c930	CFileIO::PS2FileName: sampled; 13 of 15 SOCOM 1 call places agree; 8 of 13 paired calls common	apache-proto-check-g27	2026-12-15
0x3677a0	0x31ccb0	CSTable::CreateString: 14 of 25 SOCOM 1 call places agree; 5 of 11 paired calls common	apache-proto-check-g27	2026-12-15
0x367940	0x31ce90	CSTable::FindString: 0 of 2 SOCOM 1 call places agree; 3 of 3 paired calls common; now virtual (slot +0x10 of 0x5554c0 and 0x556490); fixupKey and _fixup reach it through the vtable; same calls (strlen, strlen, strcmp)	apache-proto-check-g27	2026-12-15
0x367cf0	0x31d150	CSTable::Pack: 2 of 2 SOCOM 1 call places agree; 5 of 8 paired calls common	apache-proto-check-g27	2026-12-15
0x367f50	0x31d350	CSTable::Relocate: sampled; its SOCOM 1 call place agrees; 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x368070	0x31d3e0	CSTable::LoadTable: sampled; 2 of 4 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g27	2026-12-15
0x368160	0x31d4c0	CSTable::~CSTable: 80 of 84 SOCOM 1 call places agree; 1 of 10 paired calls common; sets the vptr 0x5554c0 and calls Destroy through slot +0xc	apache-proto-check-g27	2026-12-15
0x368200	0x31d600	CSTable::CSTable(unsigned, unsigned): 80 of 85 SOCOM 1 call places agree; 2 of 2 paired calls common; stores the vptr 0x5554c0	apache-proto-check-g27	2026-12-15
0x3683d0	new	CMemCardIO override of a new CIO virtual (slot +0x38 of 0x5554e0; CIO 0x555470 and CFileIO use 0x274490): sceMcSync	apache-proto-check-g27	2026-12-15
0x368450	new	CMemCardIO override of a new CIO virtual (slot +0x34; base 0x274480): sceMcWrite	apache-proto-check-g27	2026-12-15
0x3684a0	new	CMemCardIO override of a new CIO virtual (slot +0x30; base 0x274470): sceMcRead	apache-proto-check-g27	2026-12-15
0x3689e0	new	deletes a memory-card file (sceMcDelete, MEMCARD_ERROR); caller 0x240810, which deletes "FTSCORE.ENC" and "ZSEALETC.ENC"; the tool's pair with CMemCard::Exists is wrong (none of its 4 call places)	apache-proto-check-g27	2026-12-15
0x368a90	0x31db60	CMemCard::chdir: missed pair; now a stub returning 1; at its place in UIMC_ChDir 0x1f6740	apache-proto-check-g27	2026-12-15
0x368aa0	0x31dbf0	CMemCard::mkdir: missed pair; stub returning 1; at its place in UIMC_MkDir 0x1f6700	apache-proto-check-g27	2026-12-15
0x368ab0	0x31dc80	CMemCard::Exists: missed pair; stub returning 0; at its place in all 4 SOCOM 1 callers (UIMC_Exists, UIGetNumSavedGames, UIDoesSlotHaveGame, OnListSavedGames)	apache-proto-check-g27	2026-12-15
0x368ac0	0x31dd10	CMemCard::CreateIconFiles: its SOCOM 1 call place agrees; stub returning 0	apache-proto-check-g27	2026-12-15
0x368ad0	new	stub returning 0, second call of UIIsSpaceForSaveGameFile (its result is added to the free space when that is below 180); no SOCOM 1 counterpart	apache-proto-check-g27	2026-12-15
0x368ae0	0x31e2a0	CMemCard::GetFreeSpace: missed pair; stub returning 0; first call of UIIsSpaceForSaveGameFile at SOCOM 1's call place, its result compared with the save size; order: after CreateIconFiles, before Format	apache-proto-check-g27	2026-12-15
0x368af0	0x31e310	CMemCard::Format: its SOCOM 1 call place agrees; stub returning 0	apache-proto-check-g27	2026-12-15
0x368b00	0x31e370	CMemCard::CheckCard: sampled; its SOCOM 1 call place agrees; stub returning 0	apache-proto-check-g27	2026-12-15
0x368b10	0x31e500	CMemCard::IsFormatted: its SOCOM 1 call place agrees; stub returning 0	apache-proto-check-g27	2026-12-15
0x368b20	0x31e5b0	CMemCard::IsInserted: its SOCOM 1 call place agrees; stub returning 0	apache-proto-check-g27	2026-12-15
0x368b30	0x31e680	CMemCard::LoadConfig: missed pair; empty stub; at its place in UILoadConfig 0x1f6520	apache-proto-check-g27	2026-12-15
0x368b40	0x31e6f0	CMemCard::SaveConfig: missed pair; empty stub; at its place in UISaveConfig 0x1f6450	apache-proto-check-g27	2026-12-15
0x368b50	0x31e750	CMemCard::LoadGame: its SOCOM 1 call place agrees; empty stub	apache-proto-check-g27	2026-12-15
0x368b60	0x31e7a0	CMemCard::SaveGame: missed pair; empty stub; at its place in _SaveSavedGame 0x1fa890; UISaveConfig also calls it with "This game is a dummy game." for missing slots	apache-proto-check-g27	2026-12-15
0x368b70	0x31e800	CMemCard::Uninit: missed pair; empty stub; first of the two calls at its place in CGameMenu::LoadFromDesign 0x3eb490	apache-proto-check-g27	2026-12-15
0x368b80	0x31e880	CMemCard::ReInit: missed pair; empty stub; at its place in IOPRebootHandler 0x4b8e90	apache-proto-check-g27	2026-12-15
0x368b90	0x31e960	CMemCard::Init: missed pair; empty stub; second of the two calls in CGameMenu::LoadFromDesign	apache-proto-check-g27	2026-12-15
0x365340	0x31ac80	CBufferIO::fwrite(const char*): sampled; data-word slot (1 of 1); 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x3653e0	0x31ad20	CBufferIO::fflush: sampled; data-word slot (1 of 1); 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x3655d0	0x31af00	CBufferIO::fseek: sampled; data-word slot (1 of 1); 1 of 1 paired calls common	apache-proto-check-g27	2026-12-15
0x365740	0x31b050	CBufferIO::LoadBuffer: sampled; its SOCOM 1 call place agrees; 3 of 4 paired calls common	apache-proto-check-g27	2026-12-15
0x366e40	0x31c600	CFileIO::Close: sampled; 3 of 5 SOCOM 1 call places agree; data-word slot (1 of 1); 2 of 3 paired calls common	apache-proto-check-g27	2026-12-15
0x368700	0x31d8a0	CMemCardIO::ftell: sampled; data-word slot (1 of 1); 3 of 3 paired calls common	apache-proto-check-g27	2026-12-15
0x3687a0	0x31d940	CMemCardIO::Close: sampled; data-word slot (1 of 1); 3 of 3 paired calls common	apache-proto-check-g27	2026-12-15
0x368ba0	0x31ea20	CMemCard::~CMemCard: sampled; its SOCOM 1 call place agrees; 3 of 3 paired calls common	apache-proto-check-g27	2026-12-15
removed	0x31d100	CSTable::ReleaseBuffer: inlined in CRdrFile::Pack (free at its place)	apache-proto-check-g27	2026-12-15
removed	0x31b220	CBufferIO copy constructor: its only caller (list_deleter<CBufferIO>::insert) is gone	apache-proto-check-g27	2026-12-15
removed	0x31bcb0	CFileCD::XferSectorsToCaller: inlined in CFileCD::Read	apache-proto-check-g27	2026-12-15
removed	0x31cb10	CFileIO copy constructor: its only caller (the CBufferIO copy constructor) is gone	apache-proto-check-g27	2026-12-15
removed	0x31e140	Ascii2Sjis: its only caller CreateIconFiles is a stub	apache-proto-check-g27	2026-12-15
```

## New and removed

- **Really new**: zArchive 22 (plus 0x1fef00, 0x201630, 0x203710 from wrong pairs); zSystem 34
  (plus 0x34d0b0 and 0x4fe590); zUtil 15 (plus 0x1fee40 and 0x3689e0). They are the per-type and
  out-of-line helpers, the split-out code, the sound queue classes, the network heap, the DMA and
  VU0 save code, the UTF-8 helpers, the new `CIO` virtuals and the stubs above.
- **Really removed**: zArchive 16 (plus 0x1d9ae0, 0x1dac10, 0x1db6e0 from wrong pairs); zSystem 10
  (plus `~CSched_Task` 0x30ad40); zUtil 5. They are inlined helpers, the debug allocator, functions
  whose callers are gone (the `list` assignment, the copy constructors), and `Ascii2Sjis`.

## Still unsure

- **0x1fef00** (new). Its body is the same as SOCOM 1's `vector<CKey*>` destructor 0x1dac10, but no
  call place joins them: 0x1fef00 destroys the temporaries of the clear-by-swap in 0x1fee40 and
  0x2031b0, while 0x1dac10's call places now call `~CKey`. Read here as a per-type copy.
- **0x368ae0 / 0x368ad0.** Both are `return 0` stubs called by `UIIsSpaceForSaveGameFile`. The first
  call (0x368ae0) sits at `GetFreeSpace`'s call place and its result is compared with the save size,
  so it is `GetFreeSpace`; the second call is new. Only the call order decides it.
- **0x34e680 against 0x4fe590 for `_strdup`.** The body and place say 0x34e680; the call places
  (80) say 0x4fe590. This note follows the tool's own treatment of `_free` (0x34e8e0 exact, its call
  places taken by 0x4fe630).
- **Guessed meanings**: the length-prefixed string reader 0x1ffae0, the network-heap reading of
  0x34e980..0x34ecd0, the DMA and VU0 save/restore reading of 0x3507f0..0x3509f0, and the element
  types of the per-type helpers.

## Conflicts

None. No row of the block contradicts `docs/apache-proto/settled-pairs.tsv` (checked by address on
both sides). The rows already settled there are left out of the block, and they agree with what was
found here (0x367690, 0x367a20, 0x1dc5a0, the zar iterator helpers 0x1ff7c0..0x1ff8a0, the
forwarder 0x3443c0).

## Open questions

Placements for the user:

1. **The sound queue classes** (0x34c8a0..0x34db80 with initialiser 0x54e600): does `headset.cpp`
   grow, or is this a new zSnd file (for example `zsnd_queue.cpp`)? 0x34c880 and 0x34c890 still
   cite "headset.cpp"; the RTTI names follow "headset.cpp" in the string pool and come before
   "zsys_sched.cpp"; the initialiser sits between the zsnd_jukebox and zsys_sched initialisers. The
   tool's zsys_sched.cpp placement of 0x34d0b0..0x34db80 is wrong either way.
2. **mem_overload.cpp's pooled strdup 0x4fe590**: with the zmalloc pools in the new
   `mem_overload.cpp` (the same question as `fts-game-root.md`'s question 3).
3. **The UTF-8 helpers** 0x3676a0 and 0x367740 (between two `CSTable` virtuals) and 0x368290 (after
   the `CSTable` constructor): util_stable.cpp, or a new UTF-8 file?
4. **The global vector 0x5c7860** (accessor 0x365960, destructor 0x366110, initialiser 0x54e890):
   util_output.cpp (the destructor follows its templates) or util_bufio.cpp (the accessor follows
   `CBufferIO`'s constructor)?
5. **The upper-case helper 0x365a50**: util_output.cpp by position (between
   `RegisterRebootCallback` and `zUtilUninit`), though only util_sonyio.cpp code calls it?
6. **zar_main.cpp placements**: 0x1fee40 (the tool's list gives it to util_stable.cpp) and the
   unplaced `CKey` constructors 0x203810 and 0x203830, all inside zar_main.cpp's range.

## Hints for other checkers

- **zAnim / zBone**: 0x205570 (paired unsure with `zBoneLoadAll`) has `CScriptArchive::LoadAll`'s
  body: one `FetchAll` call with `CZSIScript::CreateAndReadIt`'s pair 0x207560 as callback. It is
  called by `zBoneOpen` 0x2059b0 and by 0x205800 (with `ReleaseDataBuffer` after it, as
  `zBoneLoadAll` did).
- **zSound**: 0x34d890 and 0x34d9b0 are the sound queue calls behind the forwarders 0x3443c0 and
  0x3443d0. `__sinit_zsnd_csnd.cpp` 0x54e2b0 builds a `CSndVocalQueue` (0x34db40). 0x34c8a0..0x34d060
  are more queue code, called by `CSnd` members; they are outside these lists.
- **zUI**: 0x1fee40 is not `CSTable::Destroy`, as the zUI-b note doubted; 0x367b30 is, as the
  zAnim-b note suggested. `UISaveConfig` 0x1f6450 calls `SaveConfig`, then loops over seven slots and
  saves "This game is a dummy game." where `Exists` says no. 0x240810 deletes "FTSCORE.ENC" and
  "ZSEALETC.ENC" through 0x3689e0.
- **zFTS / database.cpp**: 0x200820 is `CZAR::Close(bool)` at `LoadWorld`'s call place; 0x200a70 is
  the +0xa4 string setter that `LoadWorld` and 0x205790 call.
- **zReader**: `CSTable::ReleaseBuffer` is inlined into `CRdrFile::Pack`; `CSTable::Relocate` has a
  new caller 0x36a850.
- **zNetwork**: the first-fit heap 0x34e980..0x34ecd0 serves 0x392450, 0x392f10, 0x393200 and
  0x393210.
- **zVideo / state**: `CVideo::ReadGsMemory`, 0x36f8e0 and 0x36feb0 use the DMA save/restore
  0x350860 / 0x3507f0; `CLoadState::Tick` uses the VU0 save/restore 0x3509f0 / 0x3508d0.
- **zScript**: `CZSIObject::Read` 0x206b30 calls the zar_main.cpp string reader 0x1ffae0.

## How the tool did

| class | rows (zArchive, zSystem, zUtil) | right | wrong |
|---|---|---|---|
| deviating, uncertain | 84 (37, 25, 22) | 81 | 3 (0x1fef00, 0x203710, 0x4fe590) |
| unsure | 12 (6, 4, 2) | 7 | 5 (0x200820, 0x201630, 0x34d0b0, 0x1fee40, 0x3689e0) |
| new | 84 (22, 36, 26) | 71 | 13 missed pairs (`_strdup`, `__vector_deleter<CRegistrant>::clear`, `CSTable::Destroy`, ten `CMemCard` stubs) |
| removed | 43 (18, 11, 14) | 31 | 12 missed pairs (`CZAR::Close(bool)`, `CKey(const char*)`, `__vector_deleter<CRegistrant>::clear`, nine `CMemCard` members) |
| deviating, sampled at 0.70 and above | 18 (3, 7, 8) | 18 | 0 |

- Pairs below the line: 96, of which 88 are right. Wrong pairs by band: below 0.30, 3 of 38; 0.30
  to 0.50, 1 of 28; 0.50 to 0.70, 4 of 30.
- Outside the lists: two unplaced new rows are missed pairs (the `CKey` constructors 0x203810,
  0x203830).
- Cross-check: the 187 committed pairs of the three modules were compared by call places, data
  words and calls through the map. 101 agree at every call place, 40 in part, 28 by vtable or other
  data-word slots only, 11 have only differing call places and 7 have no evidence of that kind. The
  8 wrong pairs are all uncertain rows: 6 of them are among the 18 without agreeing call places;
  0x201630 sits at its call place because it is split out of the paired function, and 0x4fe590
  because the wrapper took `_strdup`'s calls. The other 12 were settled by aligned blocks of calls,
  vtable slots or bodies.
- What the tool missed most:
  - functions split into layers or wrappers: the tool paired the new layer and left the old body
    new (`Destroy`, `_strdup`, `Close(bool)`);
  - byte-identical stubs, which only call places tell apart (`CMemCard`);
  - classes that became virtual: the slots, not the calls, place `Destroy` and `FindString`.
