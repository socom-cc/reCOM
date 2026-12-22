# Stage 3: references, and the last types (prepared on 2026-12-22)

## References

`references.py --lane apache-proto`: 20,877 references to 4,990 addresses, applied on 2026-12-22 and
read back, saved (through the bridge, with the user's permission) and confirmed. Every target was computed a second time
from the executable by separate code.

## A wrong type from the globals step: CSTable

The globals step gave 33 objects (`MultiplayerMsgStrings`) the type `CSTable` as SOCOM 1 has it, 28
bytes. SOCOM 2 changed the class: its constructor 0x368200 stores a vtable pointer at +12 and moves
the members after it. Correct layout, 32 bytes, as the constructor writes it:

| offset | member |
|---|---|
| 0 | the vector base (12 bytes, unchanged) |
| 12 | `__vt` |
| 16 | `m_owner` (1 byte) |
| 20 | `m_buffer` |
| 24 | `m_bytes` |
| 28 | `m_reserve` |

All 33 objects have 32 bytes of room.

The first version of this note said that no other class of that step differs. That was wrong: the
comparison sees only offsets used through `this`, not a class that holds `CSTable` by value.

## What depends on CSTable, and the deque

| type | SOCOM 1 | SOCOM 2 | evidence |
|---|---|---|---|
| `CUIVarSTable` | 28 | 32 | `~CUIVarManager` destroys an array of two with element size 0x20 |
| `CUIVarManager` | 32868 | 32876 | `m_stab` +0x2c, `m_packbuf` +0x6c (0x40851c, 0x408334) |
| `CRdrFile` | 44 | 52 | `LoadFromBuffer` (0x2715b0) allocates 0x34; `m_buffer` +0x28, `m_size` +0x2c, a new word +0x30 |
| `std::deque` | 28 | 24 | no allocator member; start +16, size +20 (`back`, 0x278360) |
| `CRdrEditor` | 72 | 76 | allocations of 0x4c (0x446284); its stack at +0x34 |
| `CGame` | 124 | 120 | its constructor (0x2423d0) writes +0x70 and +0x74 |

The new word of `CRdrFile`, `m_flags`, keeps the flags the file was read with: `zrdr_read`'s third
argument, handed down through `CRdrArchive::FindRdr` and `CRdrFile::Load` to `LoadFromBuffer`. The name
is ours; SOCOM 1's debug symbols call the same value `cur_zrdr_flags`.

| value | effect | tested at |
|---|---|---|
| 1 | skip the archives, read the text file | `zrdr_read` 0x2744a4 |
| 2 | also write the text, preprocessed, to a file named with `pp` appended | `zrdr_read` 0x274694 |
| 4 | use the reader in the archive's own memory (`CZAR::FetchLIP`) instead of a copy; never free it | `Load` 0x27185c, `~CRdrFile` 0x27242c, `zrdr_free` 0x2725cc, `LoadFromBuffer` 0x27173c |

Only 4 is read back from the member. It is passed for `missionlist.rdr` (`CMission::Init`) and the
`<language>LOC.rdr` texts (`CLocale::Load`, `CLocale::Reload`); 1 by `COptions` and, in one case, by
`AnimSet::Load`. `CGameMenu::LoadDialog` passes a variable (0x559ba8, SOCOM 1's `LoadDialogsFromReader`)
that starts at 0 and that no direct access writes. So nothing found passes 2. `Resolve` marks the image (bit 0 of its halfword +2) so that one used
in place is not relocated twice. In-place reading needs a `CBufferIO` archive and has no fallback to
a copy: `Load` returns null and `zrdr_read` goes on to the text file. Files read as text or by
`ReadPacked` keep 0.

`src/gamez/zReader/zrdr.h` names the bits `ZRDR_FLAG_RAW` (1), `ZRDR_FLAG_PREPROCESS` (2) and
`ZRDR_FLAG_IN_PLACE` (4, before `ZRDR_FLAG_ALLOC`, which said the opposite and was used nowhere). SOCOM 1's
`zrdr_read` (0x242040) tests only 1. Our SOCOM 1 source has `m_flags` in `CRdrFile` too, which is wrong
there (`new` of 0x2c, 44 bytes): to be settled when `zrdr_file.cpp` is reconstructed.

`COurGame` holds `CGame` and has further
changes of its own (its states grew): left for its file's reconstruction.

## Applied on 2026-12-22, with the user's approval

`docs/apache-proto/type-edits.json` holds items 1, 2 and 4; `tools/release/typeedits.py --lane
apache-proto` planned and applied them: 253 changes, read back, saved and confirmed. The order of the
structure edits was run on Ghidra 12.1.4's own type classes in a throwaway archive first.

1. Correct the types `CSTable`, `CUIVarSTable`, `CUIVarManager`, `CRdrFile`, `CRdrEditor`, `CGame` and
   the deque (with its three wrappers). The 33 objects follow.
2. Type 121 more objects that the start-up code registers with their class's destructor: 59
   `CSTable`, 56 `DiIntersect`, and one each of `CUIVarManager` (0x584740), `CAssetList` (0x590100),
   `CCompass` (0x5bcce0), `CLightMapVector` (0x5d8890), `CZWeaponList` (0x5d8c30), `CZAmmoList`
   (0x5d8cd0).
3. Readable names: 0x363d00 `C2DString::On`, 0x363d10 `C2DString::Off`, 0x3768b0 `zdb::CMesh::Read`,
   0x3ee430 `CRenderableString::Tick`, 0x3fec20 `CPlainBmp::Draw` (a second one: 0x3fbc60 has the
   name already). All five are single jumps to the base class's function. Approved by
   the user (rows 85006 to 85010 of `approved-names.tsv`), written by `names.py`, saved.
4. `this` of 0x4c1060, 0x4c1290 (`CLensFlareManager`) and 0x4c1810, 0x4c1eb0, 0x4c2a30
   (`CLensFlareEntry`) is `CLensFlareSaturate *`, which is wrong. Neither class has a type yet:
   `void *` until their files are reconstructed.

## Left out

- The `C2D` family (`C2DString`, `C2DBitmap`, `C2DBitmapPoly`, `CPlainBmp`, `COverlayLine`,
  `CScoreBmp`): members of the base moved in SOCOM 2, and `C2DString` grew.
- Classes with an empty type or none, template containers, and objects whose room or used offsets
  do not fit the type.

`DiIntersect` is settled: its constructor (0x24fcb0) and `CDIPoly::GetIntersect` (0x250710) use the
SOCOM 1 offsets and entries of 32 bytes. The offset that moved (36 to 20) is in `CDIBBox`, the
receiver of 0x250360.
