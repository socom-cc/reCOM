# Stage 4: gamez/zTwoD

Files: `src/gamez/zTwoD/ztwod.h`, `ztwod_messageq.cpp`, `ztwod_font.cpp`, `c2dbitmap_poly.cpp`,
`c2dline.cpp`, `c2dstring.cpp`, `ztwod_bitmap.cpp`, `ztwod_poly.cpp`, `ztwod_init.cpp`
(`ztwod_main.cpp` needed nothing). Map rows: 89 exact, 46 deviating, 5 new, 1 removed
(`notes/small-2.md`). Worker `socom-release-stage4-w15`, 2026-11-29.

Second agent: `socom-release-stage4-check-k16`, 2026-12-03: matches the release; all seven C2D tables compared slot by slot against the port's own vtables; the Format buffer corrected to 10528.

Method: as `stage4-zVisual.md` (the k8 listings sliced and diffed per row through both maps; the
C2DString table read from both images). Addresses without a tag are the prototype's.

## Layouts

`C2D` and every C2D-family table (`changed-layouts.tsv`, `release-classes.md`): a new virtual at
+0x20, after Draw, Enable, Off, On; every later slot one further. Declared in `ztwod.h` as
`virtual void SetNode(zdb::CNode*) {}` (guess: the name, name sheet row 4); its body 0x173940
(release) is emitted in orders.cpp's unit (Apps/FTS/game's row). The tables of this module are
marked at the classes (data rows 0x48a610 C2D, 0x48a6d0 C2DPoly, 0x48a670 C2DTriFan, 0x48a540
C2DBitmapPoly, 0x48a730 C2DString, 0x489660 C2DMessageString, 0x489600 C2DMessage_Q (release)).
Most deviating rows of this module are only that shift (marked "source unchanged").

`C2DString`: 140 bytes (was 136; zUI news 140 before the constructor, 0x3e2180 (release)).

| prototype offset | release offset | member | evidence |
|---|---|---|---|
| +0x20 .. +0x28 | same | `m_string`, `m_stringlen_max`, `m_numChars` | the constructor 0x319fd4.. (release) |
| - | +0x2c | `s32 m_allocated` (new; guess: the name) | the constructor `sw zero,44` 0x319ff0, AddCharacter's growth 0x319128..0x319158, SetString (NULL) 0x31952c (release) |
| +0x2c .. +0x84 | +0x30 .. +0x88 | `m_Ustring` .. `m_pos` (all +4) | the constructor, the destructor, ClearAndWipe, Format, the Loads, UpdatePos, MakePacket, Tick |
| +0x70, +0x71 | +0x74, +0x75 | `m_Type` (a byte enum in MW), `m_isCentered` | the constructor `sb` 116 / 117 (release) |
| (pad) +0x72 | +0x76 | `bool m_isRightAligned` (new; guess: the name) | the constructor `sb zero,118` 0x31a084; MakePacket 0x3198b8, 0x319b0c; zUI's LoadSpec functions copy their spec's +18 (0x3a5538, 0x3adf70, 0x3ae888, 0x3af9f0 (release)) |

`C2DMessageString`: 156 bytes (was 152; `new` in Add_Message 0x202898 (release)): m_time,
m_elapsed, m_ttySpeed, m_text at +0x8c .. +0x98 (each +4 with the C2DString).

`C2DMessage_Q`: unchanged (384 bytes; CMission's three queues stay 384 apart). Clear_Messages now
clears `m_font` (+0x1c).

GCC lays these classes out with the vtable pointer first (and a 4-byte enum); recorded, not
imitated.

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x202030 | 0x1ff9a0 | `C2DMessage_Q::Draw` | a message centred itself (m_isCentered) is placed at the box's middle (m_left + m_maxlength / 2); the others as before | as the release |
| 0x2023f0 | 0x1ffd20 | `C2DMessage_Q::Tick` | slots, the members +4, fptosi inline | source unchanged |
| 0x202750 | 0x200070 | `~C2DMessageString` (inline, ztwod.h) | m_text +0x98 | source unchanged |
| 0x202c50 | 0x200130 | `Add_Message(PCciii)` | a forwarder to 0x202810: (text, r, g, b, (s32)m_transstep, false, m_scale) | as the release (the body moved) |
| 0x202c70 | 0x2004b0 | `Add_Message(PCci)` | a forwarder: the queue's colour, time or (s32)m_transstep, false, m_scale | as the release |
| 0x202d80 | 0x200890 | `LastMessage` | m_text +0x98 | source unchanged |
| 0x202e10 | 0x200920 | `Clear_Messages` | m_font = NULL after the list is emptied | as the release |
| 0x202f00 | 0x200a10 | `~C2DMessage_Q` | the inlined Clear_Messages clears m_font | source unchanged |
| 0x203090 | 0x200ba0 | `C2DMessage_Q::Init` | the bitmaps' SetTrans one slot further | source unchanged |
| 0x2035a0, 0x203620 | 0x2010b0, 0x201130 | `C2DMessageString::SetString`, `Tick` | members +4, slots | source unchanged |
| 0x314110, 0x316b90, 0x317da0, 0x318930 | 0x2fd190, 0x2ffb20, 0x300d90, 0x3019d0 | the `GetAssetLibs` of C2DBitmapPoly, C2DLine, C2DTriFan, C2DPoly (no fences) | the children's GetAssetLibs one slot further | source unchanged; marks above the definitions |
| 0x3142f0 | 0x2fd370 | `C2DWidePolyline::SetSegments` | sqrt.s inline (were double sqrt calls); SetTrans slot | source unchanged |
| 0x3151a0, 0x315220, 0x315640 | 0x2fe250, 0x2fe2d0, 0x2fe6f0 | C2DBitmapPoly `SetUseFrameBufferAlpha`, `SetTrans`, constructor | slots, vtable addresses | source unchanged |
| 0x3158f0 | 0x2fea10 | `C2DFont::Load` | m_charlist.reserve(item count) first (the new MSL reserve 0x316940); fptosi inline | the reserve call added |
| 0x316130 | 0x2ff260 | `C2DFont::GetEntry` | a missing '\r' returns NULL (no fallback) | as the release |
| 0x317870, 0x3180f0, 0x318400, 0x3184d0, 0x31a5e0, 0x31a680 | 0x300800, 0x3010e0, 0x3013e0, 0x301510, 0x3035d0, 0x3036d0 | C2DLine::Load, C2DPoly::MakePacket / SetPos / Load, both C2DBitmap::Load | the float-to-int conversions inline (cvt.w.s, were fptosi) | compiler only |
| 0x317990, 0x318630, 0x31a960, 0x31a0f0 | 0x300980, 0x3016d0, 0x3039c0, 0x3030e0 | the C2DLine, C2DPoly, C2DBitmap constructors, C2DBitmap::TickFade | vtable addresses, SetTrans slot | source unchanged |
| 0x318f30 | 0x301fd0 | `C2DString::SetFont` | m_color.w +0x60, SetTrans slot | source unchanged |
| 0x318f80 | 0x302020 | `C2DString::UpdatePos` | a glyph adds (s32)(line + 0.5 + (width - 1) * scale * factor) + xspacing (no right kerning, no >> 4 per line), a line adds line / 16; leading spaces are skipped only after the first line; m_shortLength is not cleared first | as the release |
| 0x319110 | 0x302180 | `C2DString::AddCharacter` | `_realloc(m_string, m_allocated += 50, line 561)` only when m_allocated < m_numChars + 5 (was a realloc to m_numChars + 1 on every character, line 547) | as the release |
| 0x319280, 0x319340, 0x319420 | 0x3022e0, 0x3023a0, 0x302480 | the three `C2DString::Load` | members +4, slots | source unchanged (the three are virtual in both executables: corrected, below) |
| 0x319440 | 0x3024a0 | `C2DString::SetString` | strcmp (was strcasecmp); NULL clears m_allocated too; lines 478 / 487 / 498 (were 466 / 475 / 486) | as the release |
| 0x319550 | 0x3025a0 | `C2DString::Format` | an unknown "$x" escape is kept as "$x" (was dropped); the stack buffer about 10 KB (frame 10672, was 928); `_realloc` line 425 (was 419) | as the release; guess: 10528 bytes (10513..10528 fit the locals area) |
| 0x319750 | 0x302780 | `C2DString::MakePacket` | a right-aligned string shifts each packet's glyphs left by the whole width & 0xfff0 (centred: half); fptosi inline | as the release |
| 0x319c50 | 0x302c50 | `C2DString::Draw(reloc, camera, z)` | fptosi inline | compiler only |
| 0x319cf0 | 0x302cf0 | `C2DString::Tick` | members +4, SetTrans slot | source unchanged |
| 0x319dd0 | 0x302dd0 | `ClearAndWipe` | `_free` lines 74 / 76 (were 72 / 74) | tags |
| 0x319e30 | 0x302e30 | `~C2DString` | `_free` lines 62 / 63 (were 60 / 61) | tags |
| 0x319ed0 | 0x302ed0 | `C2DString::C2DString` | m_allocated and m_isRightAligned cleared; `_malloc` line 33 (was 32) | as the release |
| 0x31abb0 | 0x303c10 | `C2D::Open` | the 2D camera is 1376 bytes (was 1312: zCamera's CCamera) | source unchanged |

## New and removed

| release | function (guess: the names; name sheet rows 179-182, -2 row 397, `ok` empty) | what it does |
|---|---|---|
| 0x201f90 | `C2DMessage_Q::SetColor(const CPnt4D&)` | every queued message's m_color takes the four floats (CHUD::Tick, three times) |
| 0x202810 | `Add_Message(const char* text, int red, int green, int blue, int time, bool centered, float scale)` | the general one: text after leading blanks; colour, time, centred, scale as given; the cut at m_maxlength - 2 * m_XMargin - 8 (was without the 8), spaces before the cut skipped back, the message dropped when no space is left before it; the rest queued recursively |
| 0x202ca0 | `Add_Message(const char*, bool centered, float scale)` | the queue's colour and fade time; scale 0 is the queue's |
| 0x202ce0 | `Add_Message(const char*, int r, int g, int b, bool centered, float scale)` | the queue's fade time; scale 0 is the queue's |
| 0x316940 | `std::vector<C2DFontEntry>::reserve` | MSL template, compiler-made in ztwod_font.cpp for Load (a comment mark there); its string 0x46fed0 "vector::reserve length error" (release) is marked with it |

small-2.md and name sheet row 181/182 read the float as a duration defaulting to +0x120; the
instructions confirm it is the scale (the second agent too): the general Add_Message stores it into
the message's m_scale (+76, 0x202918 (release)), and 0 means the queue's +288 (`m_scale`, 0x202cb8
(release)). Where the float stands among the arguments is not known (EABI: floats in their own
registers).

Approved names (approved-names.tsv, 2026-12-03): SetColor 0x201f90 and the three Add_Message
0x202810, 0x202ca0, 0x202ce0 (accepted); their argument names stay guesses. 0x173940 (SetNode) and
0x316940 are not in the list.

Removed: `C2DFont::SetXSpacing` (definition and declaration deleted, fence kept); its call in
CHUD::Init is deleted (below).

The port helper `C2DMessage_Q::QueueMessage` is gone: its body is in the general Add_Message.

## Statics

The vtables above (marks at the classes in `ztwod.h`); 0x46fed0 (new, the reserve string). The
`order-only` rows (delta0X, delta0Y, delta1Y, @1413) need nothing.

## Touched outside the module

- `src/Apps/FTS/hud/hud_main.cpp` (not yet worked, no mark): `m_myfont->SetXSpacing(2.0f)` in
  CHUD::Init deleted (the function is removed; the release dropped the call).
- `src/gamez/zTwoD/ztwod.h` holds the fence of `C2D::GetAssetLibs` (row 0x173880 (release), owner
  Apps/FTS/game's orders.cpp): its mark is written there ("source unchanged", the slot shift).

## Other modules must follow

- **Apps/FTS/game** (orders.cpp): the mark `release 0x173940: new` for the inline C2D::SetNode
  emitted there (declared in ztwod.h); the C2DOrderItem table (0x489140 (release)) and its members
  move with the C2DString (+4, `changed-layouts.tsv`).
- **gamez/zUI**: CUIMapCtrl and CBmpWithNode override SetNode (0x3b1760, 0x3c3390 (release): store
  the node at +0x210 / +0xa0); Add2dNode, CGameMenu::LoadFromDesign (four times) and
  PrepSkbsForDisplay call it after CNode::Create; the LoadSpec functions of CTickerTapeText,
  CTeleType, CRenderableString, CWrappedText set `m_isRightAligned` from their spec's byte +18
  (the specs need that field); every C2DString-derived class is 4 bytes larger; the new GetSpacing
  override 0x3a1670 (release); `__vt__9C2DVisual` lost Write (zVisual). Done (zUI parts A and B).
- **gamez/zAnim**: zAnimMessageTick calls the new `Add_Message(text, centered, scale)` and
  `Add_Message(text, r, g, b, centered, scale)` where the prototype called the (text, time) and
  (text, r, g, b) ones. Done (zAnim part B, 2026-12-04).
- **Apps/FTS/hud**: CHUD::Tick calls `C2DMessage_Q::SetColor` three times; the HUD classes with
  C2DString members move (BitmapReticule, CTeamNames, CTeamMateNames, CZHudMissionCams ...,
  `changed-layouts.tsv`). The SetColor calls and part A's classes done (Apps/FTS/hud part A,
  2026-12-04); BitmapReticule, CTeamNames, CTeamMateNames: done (Apps/FTS/hud part B, 2026-12-04).
- **gamez/zSeal**: OnDeath's message code (new 0x254020 (release)) calls Add_Message(PCciii). Done with zSeal (2026-12-10): seal.cpp:AnnounceKill.

## Behaviour risks for stage 5

- UpdatePos measures differently (rounded scaled glyph widths, no right kerning): string lengths,
  centring and the message queue's line cut change on screen.
- Add_Message drops a message it cannot cut at a space, and cuts 8 units earlier.
- Clear_Messages leaves the queue without a font: no message shows until Init runs again (as in
  the release).
- SetString's case-sensitive compare now reloads text that differs only in case.
- The right-aligned flag is never set until zUI's specs carry it.

## Corrected on the way, not release changes

- `C2DString::Format`'s buffer: the release's frame is 10672 bytes with the buffer at sp+80 and
  the text spilled at sp+10608, so the locals area is 10528 bytes: `char buffer[10528]` (guess;
  10513..10528 fit). The prototype's area was 784 bytes (the text at sp+864), so the source's old
  `char buffer[800]` never fitted the prototype either.

- The three `C2DString::Load` overloads are virtual (`__vt__9C2DString` +0x68 .. +0x70 (0x472cb0),
  +0x6c .. +0x74 in the release); Load(scale, ...) tail-calls Load(message, font, x, y) through the
  table in both executables. No class overrides them.
