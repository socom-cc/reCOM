# Stage 4: gamez/zTexture (SOCOM 2 prototype)

Files: `src/gamez/zTexture/` (`ztex_main.cpp`, `ztex_read.cpp`, `ztex_handle.cpp`, `ztex_palette.cpp`, `ztex_manager.cpp`,
`ztex_dyn.cpp`, `ztex.h`). Map rows: 52 deviating, 10 new, 9 removed, 7 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new authored function
in the instructions and found no difference in what they do. Completed after that reading: the callers that use the new
phases, under "Owed by other modules".

Method: every deviating and new function read in the instructions of `s2_proto.elf`, Ghidra read-only;
then the instructions run (see Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**4-bit images take their real size.** `CTexture::Compute64WordMemoryUsage` (0x354160) counts eight texels a word. The
release counted sixteen, so a 4-bit texture got half the blocks it needs and the next one was laid over it.

**Two render phases more (19).** `CTexManager::doSetupBuffers` (0x355830) also makes `TexCustomNS:0` to `2` (phase 17) and
`Subtitles` (phase 18, the whole texture area). All buffers are made by `doAddBuffer`. `DestroyBuffers` clears 19 phases.

**`CTexture::Read` (0x354630)** always gives true, also without the "texdat" record.

**The lists.** The three `CDynTexList::Add` do the work that `SetDynTexList` and the two `CGSTexBuffer::Add` had written out.
Every one of them now grows a full list by one place; the ones for a handle and for a palette left that to the library.

**The palette search** of `Hookup` (0x3568f0) is a function, `CTexture::FindPalette` (0x356be0).

**The chain.** `RelocateAll` (0x3567e0), which the release had dropped, is back and does the standing chain in `Load`.
`WipeChain` (0x356220) gives the packet's storage back. `MakeChain` has one argument and returns it.

**New for other modules:** `CTexture::SetGifReg` and `SetGifTagReg` (0x354150, 0x3540c0), `IsTransparent` (0x354270),
`IsInReverseMipList` (0x356b90), `CGSTexBuffer::Setup` in blocks (0x356cc0).

**The `CTexManager` constructor** (0x356040) is a function; in the release it was inline in the static initialiser. Our source
did not have it: the four sizes, the default borders (0.2, 0.6, 0.4, 0.8) and the room for 128 buffers are new to it.

**Smaller.** The texture's constructor also clears `m_buffer`, `m_format` and `m_gsWords`. `_zfree` and `_zstrdup` everywhere,
most with new line tags.

**Compiler only: 15 functions with source**, marked in the code.

## Guesses

- The names `CGSTexBuffer::ResetChain` (0x355110) and `WipeVector` (0x3556e0), and those of the new functions' arguments.
- That 0x7f as the new register of `SetGifTagReg` means "keep the old one"; that is what it does.
- That `ClearPktBufs` calls `WipeChain` inline: it has the same steps.

## Quirks of the target kept in the source

- `Read` reads the palette number through `m_TEX0` even when that is NULL (a texture without "texdat" or without a TEX0
  register); on the console address 0 can be read.
- `CTexHandle::Destroy` counts down before its NULL test.
- `Load` looks for "TexAlpha:" in the library's name and drops the answer.
- `RelocateAll` has no overflow test, though `MakeChain` has one: when a texture was passed over, the two give
  different addresses.
- `WipeChain` empties the packet twice.
- `doSetupBuffers` does not read its argument.

## Where the source stands apart from the map

- **0x355110 is not a `begin()`.** The map pairs it with a library function of the same size (0x3129a0 (release)), but it writes 0 to
  the chain pointer. It is an inline member in `ztex.h`. Owed, if agreed: the row in `settled-pairs.tsv` and the name in Ghidra.
- `m_renderMapNum` (0x5589d8), `m_freeAfterLoad` (0x559958) and `TexPhase` (0x5c7740) are removed in the map without a new row; they lie
  inside the range of the object before them. They still exist, so they are defined just above their fences. Owed: three
  data rows.
- `m_renderMapNumBytes`, `m_shadowMapSize`, `m_reflectionMapSize`, `m_palId` and three literals are removed and new in the map: the same
  objects at new places.

## Touched outside the module

Nothing. Every unit that includes `ztex.h` compiles as before. The larger 4-bit size, `TexPhase`'s new length and `Read`'s
answer reach the others through the module's own functions only.

## Owed by other modules

- zRender: `_RenderPhase` (`zrender.h`) needs the phases 17 and 18, and `NUM_RENDER_PHASES` 19.
- zNode: `CAssetList::FindTexHandle` (0x2664a0) calls `IsInReverseMipList`. `CSaveLoad`'s test of `Read`'s answer (`node_saveload.cpp`)
  can no longer fail.
- zParticle: `Particle::CreateVisuals` (0x268060) calls `IsTransparent`.
- Apps: `BitmapReticule::Init` (0x4d7a80) calls `SetGifReg`; `CCinematicState` calls `Setup` in blocks (0x4b2f1c) and `WipeChain`
  (0x4b2250), both on phase 18 (0x5c7818). `LoadWorld` (`database.cpp`) puts a library each into the three buffers of phase 17
  (`Add` 0x4b0680, 0x4b06c8, 0x4b0710), turns off their overflow test and hooks them up (0x4b0754, 0x4b0778, 0x4b079c). Until
  then the four new buffers stay empty.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zTexture`: ok; the modules worked before and the
  release lane's marks still ok.
- An emulated R5900 (untracked): 300 random runs, the target's instructions against our compiled source: textures and palettes read from
  random records (also missing ones), libraries, handles and lists made, then 60 random calls each on the manager, its buffers,
  the lists, the batch relocator and the textures. The files, the DMA and the heap were stand-ins. Compared after every call:
  every texture with its select packet, every palette, handle and list, every buffer with its chain, the phase table,
  the answers, and in order the frees, allocations, DMA calls and uncached writes. No difference. Not run there:
  `TakeDrawPacket` (exact) and `po2` by itself.
- Every unit of `src/` and every file of `port/compat` compiles; so do the test hooks, except `spawn` (private members
  of `CDynTexList`) and `sp` (`CGNode::m_name`, gone with zGraph). Both failed before.

## Open points

- Not run in PCSX2. 4-bit textures now take twice the room; a buffer that was just full can pass over textures it took before.
  Only a boot with SOCOM 1's data can show whether that happens.
