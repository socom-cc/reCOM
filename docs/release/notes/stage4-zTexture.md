# Stage 4: gamez/zTexture

Files: `src/gamez/zTexture/ztex.h`, `ztex_manager.cpp` (the other unit files unchanged). Map rows:
58 exact, 5 deviating, 3 new, 4 removed (`notes/small-2.md`; the reserve/insert pair below corrected in `settled-pairs.tsv`). Worker `socom-release-stage4-w8`,
2026-11-28.

Second agent: `socom-release-stage4-check-k10`, 2026-11-29: matches the release.

Method: both executables' instructions side by side (objdump listings under
`build/release/stage4-w8/`), callees and data mapped through `function-map.tsv` and
`data-map.tsv`, the callers of the new functions found by scanning the release for `jal`.
Addresses without a tag are the prototype's.

## Layouts

No member moved. `CGSTexBuffer` keeps its offsets (Load, UpdateTextureSelects, DestroyBuffers use
+0x8, +0xc, +0x14, +0x18, +0x1c, +0x24, +0x2c..+0x3c on both sides). What changed is how the
chain packet vector at +0x1c is used: the release reserves it and never sizes it (below), so its
size word stays 0 while its capacity (+0x1c, the first word of MSL's `__vector_imp`: capacity,
size, data, as `reserve` 0x313ef0 (release) reads them) is the room.

## Deviating

| release | prototype | function | finding | source now |
|---|---|---|---|---|
| 0x311010 | 0x2f9b70 | `CBatchRelocator::EndBatchReloc` | 52 bytes: `m_texmanager.data()[0]->Load(true)`; the inline copy of Load and the call of RelocateAll are gone | `buffer->Load(true)` |
| 0x3110b0 | 0x2f9d00 | `CTexture::MIPUpdateTextureSelects` | each MIPTBP word is copied to the stack, its three TBP fields patched there, and written back to the cached word and its uncached alias once, only if a field changed (the prototype stored each field at once, as halfwords or doublewords) | `MIPUpdateTBP` patches a copy and writes it back once |
| 0x3113e0 | 0x2f9f20 | `CGSTexBuffer::UpdateTextureSelects` | the palette loop stores a block only when it changed (RelocateAll's test); the texture loop sets the handle's address and calls the new `CTexture::UpdateTextureSelects(old, addr)`, which returns the next block; a `sync` after the loop (0x3114a8 (release)) | so |
| 0x311600 | 0x2fa270 | `CTexManager::DestroyBuffers` | before the null test each buffer's chain vector goes through the compiler-made accessor 0x249f10 (release) (`jr ra; move v0,a0`) and the answer is dropped (0x311638 (release)) | source unchanged (no effect) |
| 0x312a00 | 0x2fb610 | `CGSTexBuffer::Load` | where the chain is built: `if (m_assetLib && qwc > 2048 && m_assetLib->m_name) strstr(m_assetLib->m_name, "TexAlpha:")` with the answer dropped (0x312a88-0x312aac (release)); then `clear()` and `if (capacity < qwc) reserve(qwc)` where the prototype called `resize(qwc, fill)`; MakeChain writes into the reserved room | so (the empty `if` keeps the test; guess: a debug report compiled out) |

## New

| release | name | what it does | source |
|---|---|---|---|
| 0x3112a0 | `zdb::CTexture::UpdateTextureSelects(unsigned, unsigned)` (guess: name sheet row 395, `ok` empty) | (this, old, addr): copies TEX0 (+0x50), sets TBP0 to addr if it differs, calls MIPUpdateTextureSelects(old, addr) for each mip parent (+0x60 count, +0x64 data), sets CBP (bits 37-50) to the palette's block if a palette (+0x1c) is set and the field differs, writes the word back (cached and uncached) only when something changed; returns addr + the size in blocks (+0x2e). Only caller CGSTexBuffer::UpdateTextureSelects (0x31147c (release)) | written from the release between CGSTexBuffer::UpdateTextureSelects and MIPUpdateTextureSelects (the file runs by falling address); declared in `ztex.h` |
| 0x313ef0 | `std::__vector_imp<_word128>::reserve(unsigned)` (compiler-made template instance) | the capacity test, length error, new n * 16, copy, swap, destroy, delete (see "Pairing"). Callers Load and ReserveChain | no source of its own: a comment-only `new` mark above ReserveChain |
| 0x3129b0 | `zdb::CGSTexBuffer::ReserveChain(unsigned)` (guess: name sheet row 396, `ok` empty) | `m_pktbuf.clear(); if (capacity < n) reserve(n);`. Callers: `LoadWorld` twice (0x1727d8, 0x1727f8 (release); `src/Apps/FTS/game/database.cpp`) | written between Load and Add(CAssetLib *); declared in `ztex.h` |

The rows 0x3112a0 and 0x3129b0 are owner guesses in the map (`ztex_manager.cpp`); the placement agrees: 0x3112a0 lies
between MIPUpdateTextureSelects 0x3110b0 and UpdateTextureSelects 0x3113e0, 0x3129b0 between
Add(CAssetLib *) 0x3127c0 and Load 0x312a00, inside the unit's run, and both work on this unit's
class members.

## Removed

| prototype | function | why |
|---|---|---|
| 0x2fbb90 | `CGSTexBuffer::RelocateAll` | its only caller EndBatchReloc now calls Load, whose standing-chain branch re-lays the addresses the same way; its store-only-if-changed test moved into UpdateTextureSelects' palette loop. Definition and declaration deleted, fence kept |
| 0x2fcb90 | `__vector_imp<1>::resize` | compiler-made: Load reserves instead |
| 0x2fcc00 | `__vector_imp<1>::erase` | compiler-made: its only caller was resize |
| 0x2fccd0 | `__vector_imp<1>::insert(P1, Ui, RC1)` | compiler-made: its only caller was resize; no fence, nothing to mark |

## Pairing

`function-map.tsv` pairs 0x313ef0 (release, 416 bytes) with the prototype's
`__vector_imp<1>::insert(P1, Ui, RC1)` (0x2fccd0, 1076 bytes). From its instructions it is
`reserve(Ui)`: `if (capacity (+0) < n) { if (n >= 0x10000000) length error; new n * 16; copy the
size (+4) elements from data (+8); swap; destroy; delete }`, and its error string is the new
`"vector::reserve length error\n"` (0x46fd00 (release)), while the prototype's
`"vector::insert length error\n"` (0x458f60) is removed. Its callers are Load and ReserveChain,
both `if (capacity < n) reserve(n)`. So the pair is insert removed and reserve new: the
coordinator settled it so in `settled-pairs.tsv` on the checker's confirmation; the module's
marks follow (the `new` mark above ReserveChain).

## Statics and data

| release | prototype | row | where marked |
|---|---|---|---|
| 0x46fcc8 | - | new: `"TexAlpha:"`, Load's dropped name test | Load's mark |
| 0x46fd00 | - | new: `"vector::reserve length error\n"` (reserve's) | Load's mark |
| - | 0x43a850 | removed: `@1379`, resize's fill qword (zero) | Load's mark |
| - | 0x458f60 | removed: `@3819`, `"vector::insert length error\n"` | Load's mark |

## Touched outside the module

Nothing.

## Other modules must follow

- **gamez/zRender** (`zrndr_pipe.cpp`, `InterruptFromVIF1` 0x249e20 (release)): the release starts
  the upload when the word returned by the accessor 0x249f10 (release) on the buffer's +0x1c is
  nonzero: the chain vector's capacity, where the prototype read the size (+0x20). With this
  module's Load the vector stays empty, so the port's test `cmd->pTexAsset->m_pktbuf.size() != 0`
  is now always false and no texture batch would be uploaded: it must become
  `m_pktbuf.capacity() != 0` (worker `socom-release-stage4-w9` has that file). The same accessor
  is DestroyBuffers' dropped call.
- **Apps/FTS/game** (`database.cpp`, `LoadWorld` 0x172370 / deviating): the two new calls of
  `CGSTexBuffer::ReserveChain` (0x1727d8, 0x1727f8 (release)).
- zUI's and zRender's `m_pktbuf.clear(); swap with an empty vector` still release the room as before.

## Behaviour risks for stage 5

- The texture upload depends on the zRender change above; until then the port uploads no batch
  through InterruptFromVIF1.
- `MakeChain` now writes into reserved but unsized room of a `std::vector` (as the release does
  with MSL's vector); with GCC's libstdc++ that works (the storage exists) but is outside the
  vector's contract.
- Select packets are rewritten only when they changed, and UpdateTextureSelects ends with `sync`.

## Corrected on the way, not release changes

None.
