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

All 33 objects have 32 bytes of room. The other class types of that step were compared the same way
(offsets used through `this` in the methods of both games): no other difference in layout.

## Proposed, not applied

1. Correct the type `CSTable` in `s2_proto.elf`.
2. Type 121 more objects that the start-up code registers with their class's destructor: 59
   `CSTable` (after step 1), 56 `DiIntersect`, and one each of `CUIVarManager` (0x584740),
   `CAssetList` (0x590100), `CCompass` (0x5bcce0), `CLightMapVector` (0x5d8890), `CZWeaponList`
   (0x5d8c30), `CZAmmoList` (0x5d8cd0).
3. Readable names: 0x363d00 `C2DString::On`, 0x363d10 `C2DString::Off`, 0x3768b0 `zdb::CMesh::Read`,
   0x3ee430 `CRenderableString::Tick`, 0x3fec20 `CPlainBmp::Draw` (a second one: 0x3fbc60 has the
   name already). All five are single jumps to the base class's function.
4. `this` of 0x4c1060, 0x4c1290 (`CLensFlareManager`) and 0x4c1810, 0x4c1eb0, 0x4c2a30
   (`CLensFlareEntry`) is `CLensFlareSaturate *`, which is wrong. Neither class has a type yet:
   `void *` until their files are reconstructed.

## Left out

- The `C2D` family (`C2DString`, `C2DBitmap`, `C2DBitmapPoly`, `CPlainBmp`, `COverlayLine`,
  `CScoreBmp`): members of the base moved in SOCOM 2, and `C2DString` grew.
- Classes with an empty type or none, template containers, and objects whose room or used offsets
  do not fit the type.
- To check with `DiIntersect`: its `GetIntersect` (0x250360, 0x250710) reads its entries at other
  offsets than SOCOM 1 does (36 became 20), so `IntersectStruct` or its use may have changed.
