# Stage 4: gamez/zTwoD (SOCOM 2 prototype)

Files: `src/gamez/zTwoD/` (`c2dbitmap_poly.cpp`, `c2dline.cpp`, `c2dstring.cpp`, `ztwod_bitmap.cpp`, `ztwod_font.cpp`, `ztwod_init.cpp`,
`ztwod_main.cpp`, `ztwod_messageq.cpp`, `ztwod_poly.cpp`, `ztwod.h`). Map rows: 89 deviating, 136 new, 25 removed, 30 exact.
Written 2026-12-22.

Second agent: 2026-12-23, a reader who had not written the module read every deviating and new authored function against the instructions,
those that no run had reached too, and the edits in other modules. No fault in the module. One difference in the hud, left for the hud's
own work (Open points). The only run was the one for that difference.

Method: every deviating and new authored function read in the instructions of `s2_proto.elf`, then nearly all of them run against our
compiled source (see Checks). Ghidra read-only. Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**Flags and PRIM.** The flags of `C2D` are bits of one byte (+0x14); `m_isGouraud` is new. Bitmaps, polygons and lines keep their GS PRIM
in `m_drawFlags`. It is made by `C2D::GetDrawFlags` (0x364e90) and kept right by four new virtual functions: `SetHasTexture`, `SetAA`,
`SetIsTrans`, `SetOn`. A quad passes them to its two triangles. Code that stored `m_hasTexture` or `m_isTrans` itself has to call them now.

**Window coordinates.** `C2D::Init` (0x365060) takes the edges and the scale from the render size and the aspect; it had constants for
640 x 448. A polygon keeps its vertices as given and converts them when it is drawn. Bitmaps without a transform, polygons and lines lie at
`zVid.maxZ`. The last register of a vertex is XYZ2 (was XYZF2).

**Fonts** (`ztwod_font.cpp`). `C2DFont` is a class without a table: the characters in a `std::map` by their 16-bit code, any number of
textures, a drop shadow, the font's name. A glyph (`C2DFontEntry`) has a list of elements, each a box of the texture with a place and two
scales. `LoadChar` (0x35b770) reads both forms of a glyph: SOCOM 1's `( A ( left top ) ( right bottom ) ... )` and the new
`( Code n Elems ( ( UL ... LR ... DispPos ... HorScale ... VertScale ... ) ... ) ... )`.
`GetEntry` (0x359bc0) gives the entry of a character; `C2DFontKorean` composes a syllable (U+AC00 .. U+D7A3) from its two or three letters,
with the styles and layouts of the face's `Korean` part.

**Strings** (`c2dstring.cpp`). The text is UTF-8, positions are pixels in floats (were 1/16 pixels). `C2DStringView` (0x362ab0) walks
over the glyphs, their elements and shadows; `C2DStringPacket` (0x361ed0) collects the sprites and starts a new packet when the texture
changes. A centred or right-aligned string is moved by its measured length. `GetString`, `Update`, `m_height` and `m_charheight` are gone.

**Languages.** `SetString`, the three `Load` and `Format` can take a message id ("_...") and show its text in the chosen language
(`CLocale`, zUtil). A string knows its message number; after a change of the language it fetches its text again when it is drawn.
`FormatText` (0x364070) puts arguments in the place of "$1s" .. "$9s".

**The message queue.** One `Add_Message` (0x22eab0) is left. A message takes one of six colours from a table (`InitColorTable`, 0x22f590),
fades in and out at 280 a second and goes when it has faded. A queue that does not descend fades its background in while it holds a message
and out when it is empty; its full opacity is 76.8 (was 64). That is why `ScrollUp` has the frame time as an argument.

**Asset libraries.** `GetAssetLibs` of polygons, quads, lines and fans now adds a library that is not in the list yet; SOCOM 1 never added one.

## Font data

Our `C2DFont::Load` was run on these files, and every glyph and the packets of a string of all of them are the target's:
- SOCOM 2 prototype and SOCOM 2 release, `READERC.ZAR`, `fonts.rdr`: faces `font_titlebar_01` (124 and 166 glyphs) and `font_text_01`
  (166 and 185). They use the new form, two textures (`font_text_01.tif`, `font_special_01.tif`) and drop shadows. No face has a `Korean` part.
- SOCOM 1, `fonts.rdr`: `Gothic_13`, `ocrb`, `arialblack`, `myriad_password`, `myriad_load`, `myriad`, the old form.

So the finished code can load both games' fonts. SOCOM 1's texts are Latin-1: a character above 0x7f in them is not valid UTF-8 and comes
out as another glyph. `CHUD::Init` still asks for `arialblack`, which SOCOM 2's file does not have (hud's to change).

## Guesses

Names made up here:
- `ztwod.h`: `m_drawFlags`, `m_isGouraud`, `m_locale_scale`, `m_locale_offset`, `m_msg_id`, `m_locale_changes`, `ScrollDown`, the members of
  `C2DFont`, `C2DFontEntry`, `C2DFontElement`, `C2DFontDisp`, `C2DFontEntryPtr`.
- `c2dstring.cpp`: `locale`, `locale_changes`, `glyph_offset_y1`, `glyph_offset_y2`, `glyph_prim`, the members of `C2DStringView` and
  `C2DStringPacket`, `total_scale`, `get_locale_scale`, `get_locale_offset_x`, `get_locale_offset_y`.
- `ztwod_messageq.cpp`: `text_fade_speed`, `text_opacity`, `background_fade_speed`, `background_opacity`, `text_offset_y`, `color_table`.
- `ztwod_init.cpp`: `unused_scale_x`, `unused_scale_y`.
- `ztwod_font.cpp`: `FontPoint`, `FontRect`, `FontPointAt`, `set_box`, `find_name`, `add_name`, the tables `lead_jamo`, `vowel_jamo`, `trail_jamo`,
  `jamo_names`, `part_names`, and all members of the Korean classes.

`SetOn` is an approved name, but the function sets the Gouraud flag (PRIM bit IIP), not `m_on`. Its overrides are marked with that name.
The default `localize = false` of `SetString` and the three `Load` is ours: the target passes the argument in every call. It keeps the callers
in modules that are not worked yet as they were.

## Quirks of the target kept in the source

- `C2DBitmap::SetTrans` and `C2DPoly::SetTrans` turn blending off at 128 and on again right after. `C2DLine::SetTrans` toggles it.
- `C2DPoly::MakePacket` in PAL leaves out the top of the window, so the picture is about 1800 lines too high.
- The second vertex of a bitmap has the first one's depth.
- `glyph_prim` keeps the blend bit: after the first blended string all strings are blended.
- `AddCharacter` and `DeleteCharacter` work on one byte, not on one UTF-8 character.
- A text that ends inside a UTF-8 character is read on past its end, up to the next 0 byte that starts a character. `DeleteCharacter` on a
  two-byte character makes such a text, and so do SOCOM 1's Latin-1 texts whose last
  letter is 0xC0 .. 0xDF or whose last but one is 0xE0 or above.
- `ClearAndWipe` does not clear `m_allocated`; `AddCharacter` on a wiped string that had room left writes to address 0.
- `Add_Message` measures the localized text, but cuts the given one.
- `C2DFontKorean::Compose` leaves the entry's texture at 0, though the boxes are those of the face's Korean texture.
- `C2DFont::Load` divides by 0 for a face without `charoffsets`. A character that stands twice in the file gets the elements of both.
- `SetString` looks the text's scale and offset up three times and takes nothing from them.
- `C2D::Init` sets two numbers that nothing reads.
- The constructor of `C2DString` leaves `m_msg_id` and `m_locale_changes` unset; the port clears them (`SOCOM_PORT`).

## Where the source stands apart from the map

- `C2DFont`'s constructor, destructor and `InitDefaults` are zUI rows (0x3ed440, 0x3ed300, 0x3ed3f0); ours stand in `ztwod.h` and
  `ztwod_font.cpp`. The functions of `IPNT2D` (0x359a50, 0x359960, 0x359980, 0x359990) are `FontPoint` in `ztwod_font.cpp`, their only user.
- The map calls `zOffset`, `delta1X`, `m_botx` and `m_boty` removed or new; they are the release's objects at another address. The marks say so.
- No map row has an address for `m_botx` (0x559990), `unused_scale_x` (0x559980), `text_fade_speed` (0x557dc4), `lead_jamo` (0x526d50).
- The removed 0x202ca0 and 0x202ce0 (release) have the map symbol `C2DMessage_Q::Add_Message`, as the live 0x22eab0 has; the mark checker
  knows this case now. `C2DFontEntry`'s default constructor has no row: the target builds it in place in `operator[]` (0x35bc20).
- `CTextureRelocMgr`'s virtual functions stand in another order in the target's table; ours has no effect outside our own code.

## Touched outside the module

Same behaviour, no marks; owed to the modules' own work.
- `Apps/FTS/game/orders.cpp` and `Apps/FTS/hud/` (`hud_actionbitmap`, `hud_bitmapreticule`, `hud_fader`, `hud_ingame_weaponsel`,
  `hud_lensflare`, `hud_letterbox`, `hud_linemap`, `hud_main`, `hud_missioncams`, `hud_newhudmap`, `hud_pausemenu`, `hud_posebitmap`,
  `hud_scorepopup`, `hud_teammatenames`, `hud_teamnames`, `hud_weaponsel`): stores of 1/16 pixels became `C2DString::SetPos`; stores of
  `m_hasTexture` and `m_isTrans` became calls; `Update()` dropped. In `CHUD::Tick` the queue's `SetColor` is gone, as in 0x4bb3e0.
- `gamez/zUI` (`zui.cpp`, `zui.h`, `zui_2d.cpp`, `zui_skb.cpp`): `C2DFont::Unload`, all of a font's textures in the batch, the overrides of
  `SetString` with the new argument, `m_string` for `GetString()`.
- `gamez/zAnim/zanim_cmd_tick.cpp`: `zAnimMessageTick` has one call of `Add_Message`, as 0x1e4000. The target also takes a message number (done with zAnim).
- `gamez/zFTS` (`fts_mission.cpp`, `fts_remote.cpp`), `gamez/zSeal` (`seal.cpp`, `seal_kit.cpp`, `seal_unit.cpp`),
  `gamez/zSound/zsnd_csnd.cpp`: the queue's new arguments, colour and time as the target passes them.

## Checks

- Compile sweep: `gamez/zTwoD` 9 of 9, `gamez/` 211 of 211, `Apps` 39 of 39 (all 250 units of `src/`); every `C2D` symbol an object needs is
  defined in one of them. The program was not linked or started here.
- `srcmarks.py --lane apache-proto --check gamez/zTwoD`: ok; the other modules of `stage4-modules.tsv` ok;
  `srcmarks.py --all` exit 0. `literals.py`: 1026 literals, 0 off. `audit docblocks`, `audit source-trace`, `audit docs --strict`, `guard provider`: ok.
- `diff4.py` was read for every "compiler only" mark; `strcmp.py`: the strings differ only where the code does.
- Emulator, the target's instructions against our compiled source, with members, calls and packets compared:
  - bitmaps, polygons, quads, lines and fans (setters, `Load`, `SetPos`, drawing with and without a matrix, children, `TickFade`, asset
    libraries, `C2D::Init` for each video mode, destructors): 1500 random runs, 0 differ;
  - 3D and 2D lines, both clippers, `C2DWidePolyline`: 400 runs, 0 differ;
  - fonts (both forms, Korean), strings, languages, `FormatText`, the message queue: 120 runs, 0 differ. It found one constant that was one
    unit off in the last place (1.143 in `Add_Message`);
  - the six SOCOM 1 faces and the four of SOCOM 2, see Font data: 0 differ.
- No run reached: `C2D::Open`, `C2DString::GetLocale`, `On` and `Off` of a string, `C2D`'s own `SetHasTexture`, `SetAA` and `SetOn`, and the library code
  the compiler made; these were read. The test's memory manager, texture handles and reader calls are stand-ins. A text that ends inside a
  UTF-8 character was left out of the runs: both sides read on, but what lies there differs.
- The emulator leaves packet words that the target does not write (depth and ADC of a glyph's first corner, upper words of the UV) out of the
  comparison; the port writes 0 there.

## Open points

- hud, to be decided when it is worked: the target still shifts two string positions right by 4, though they are pixels now. In
  `WordIntersectionTest` (0x4e6f88, 0x4e6f94) names that overlap are mostly not recognised; `CZLineMap::TickWayPoints` (0x4cea6c, 0x4ceb90)
  puts a map name it moves at (x / 16, y / 16 + 3). It looks like an oversight of the prototype. Ours compares and moves in pixels, which
  is what SOCOM 1 does. The target also goes on with the next name after a move, ours starts over.
- hud: `CZPauseTest::Init` (0x4c42f0) has a `C2DBitmapPoly` with an opacity for each corner as background, and more bitmaps.
- New calls of `Add_Message` in functions of other modules: `SpecVotePacketHandler` (0x231870), `RejectPacketHandler` (0x2319f0),
  `CMsgEditor::SendToPlayer` (0x23fcf0), `UpdateAiMapLoc` (0x2f03e0), `CCoreState::OnChatMessage` (0x4b2110), `CHUD::ReInit_Init` (0x4be5c8),
  `ActExecNiceOne` (0x4ed894).
- zUI: `CWrappedText` wraps in `SetString` (0x3fca60), has "#C" colours, stands 3 pixels higher and ends at `zVid.renderHeight`; `CTickerTapeText` is
  gone; `CRenderableString::Draw` (0x3fcfc0) compares with the position and the locale offset, which is always 0.
- hud: `CHUD::Init` (0x4bd3d0) calls `SetGlyphOffsetY1(5.0)` and `SetGlyphOffsetY2(6.0)`, `~CHUD` sets both to 0; until then the glyphs stand as
  the font says. `CHUD::Tick` (0x4bb3e0) empties a queue of its own (0x584090) into `Add_Message`. `C2DString::FormatTextInt` (0x4c0b50) is a hud row.
- zFTS: `CMission::Init` (0x226160) calls `InitColorTable` and loads the text list "HudC". Without it no message id has a text.
- zUI gives strings depths up to 16777210; `zVid.maxZInt` is 65535 (a 16-bit depth buffer). Left as it is: zUI's to settle.
- `m_shortLength` after a draw is the exact right edge of the string; SOCOM 1's was half a pixel less.
