# Stage 2: the 2D and render-pipe modules (2026-12-14)

Lists `gamez/zTwoD` and `gamez/zRender`, each unsplit (list a), from
`python tools/release/compare.py --lane apache-proto` at HEAD c2c31415. Checked by
`apache-proto-check-g3`, who did not write the tool. Rows as the map has them (the lists also
carry new rows placed by position and the unplaced ones):

| module | exact | deviating | unsure | new | removed |
|---|---|---|---|---|---|
| zTwoD | 26 | 90 (6 weak) | 4 | 34 (59 in the list, 12 unplaced) | 20 |
| zRender | 7 | 32 (1 weak) | 8 | 30 (34 in the list, 3 unplaced) | 13 |

Every uncertain row and every sampled row was read. Evidence, in this order:
- call sites in already paired callers (both images scanned for `jal`/`j` and loaded code
  addresses), and for the container templates the step and member offset of the call;
- the ordered lists of paired callees;
- vtable slots (every C2D-family vtable on both sides, paired through the destructor slot) and
  the (object, destructor) pairs that the static initialisers register;
- member offsets, sizes and constants.

Disassembly came from the tools' decoder on both executables. Ghidra was not needed. "S2" is the
SOCOM 2 prototype, "S1" the SOCOM 1 release. Similarity is the tool's.

## Checked rows

Every row is in the settled block below with its basis. These needed more than their callers.

| S2 | S1 | tool | verdict | reason |
|---|---|---|---|---|
| 0x363930 | 0x203750 `C2DString::GetString` | deviating 0.020 | **wrong**: S1 0x319550 `Format` | the same strlen/realloc/strcpy body, 0.632 (operations 0.902) against `Format`; `GetString` is in no S2 vtable and has no S2 caller |
| 0x363580 | 0x319550 `C2DString::Format` | deviating 0.147 | **wrong**: new | it sets the string from a text-table ID |
| 0x3618e0 | 0x318a60 `reserve` of `vector_imp<C2DPoly>` | deviating 0.061 | **wrong**: new | the `C2DPoly` copy constructor, called by the real `reserve` 0x361aa0 (S1's caller, 0.368) |
| 0x359e70 | 0x316ad0 `~vector_deleter<C2DFontEntry>` | deviating 0.214 | **wrong**: new | font cleanup put out of line; the font entry vector is gone |
| 0x1d3160 | 0x318a30 `first()` | deviating 0.5, caller-mismatch | **wrong**: S1 0x1a52e0 | `clear` of `vector_deleter<CVehicleRdrEntry>` (zVehicle); S2 0x1d1b70 is a thunk to it |
| 0x359a80 | 0x316360 compressed_pair constructor | deviating 0.571 | **wrong**: new | it stores the halfword -1, a font map helper |
| 0x3f1b60 | 0x319270 `C2DString::Update` | deviating 0.5 | **wrong**: new | a `C2DButton` float setter (+0x5c). S1's `Update` is empty and called on the button's string member (+32); S2's button functions make no call on that member |
| 0x359990, 0x27feb0, 0x359af0, 0x24b560 | 0x316120, 0x316300, 0x316370, 0x316b40 (font entry vector, `C2DFont::GetAssetLibs`) | unsure | **wrong**: new and removed | `C2DFont`'s entry vector became a map and the class lost its vtable. 0x27feb0 is a packet-buffer reset called from `CPipe::Flush` |
| 0x3636d0 | 0x319750 `C2DString::MakePacket` | new / removed | **missed pair** | both `C2DString::Draw` functions call it at S1's place, between `IsOn` and `C2D::Draw`; reworked around the new glyph builder 0x361ed0 |
| 0x358560, 0x3585f0, 0x3586c0 | 0x314f70, 0x315000, 0x3150d0 `FlipImage_*` | new / removed | **missed pairs** | the same sizes (132, 196, 196), order and caller (`BitmapReticule::UpdateAccuracy`) |
| 0x22e3c0 | 0x17b5b0 `C2DString::SetTrans` | new / exact with 0x38ed90 (outside the lists) | **missed pair; the exact pair is wrong** | it sits in the same 10 vtables at S1's slot + 4; 0x38ed90 is a byte-identical setter of another class |
| 0x365060 | 0x31ac00 `C2D::Init` | weak 0.078 | confirmed | the same only caller `CGame::StartEngine`; S1 stores constant screen bounds, S2 computes them from the screen size |
| 0x364f20 to 0x364fa0, 0x365170 | `C2D` `Enable`, `IsOn`, `On`, `Off`, `Draw`, destructor | 0.43 to 0.60, moved | confirmed | vtable slots: 1091 slots of 53 S1 and 59 S2 C2D-family vtables compared, with the four new virtuals after `On` taken into account |
| 0x280980 | 0x24a320 `deque<unsigned>::pop_back` | weak 0.174 | **wrong**: S1 0x24a270 `~vector_deleter<tag_DelayedNode>` | it frees the block at +8; the `CPipe` destructor calls it on +1652 (S1 +1664) at S1's place. `pop_back` is S2 0x279760, which has S1's callers |
| 0x280180 | 0x249af0 `swap` of `vector_imp<CTexHandle>` | deviating 0.553 (sampled) | **wrong**: new | the destructor of `Flush`'s DelayedNode temporary. The swap is S2 0x2800d0, inside the new 0x27fff0 |
| 0x27ff10 | 0x24a180 `~vector_deleter<1>` | deviating 0.531 (sampled) | **wrong**: S1 0x249980 `~vector<1>` | two nested checks and a call of `~vector_deleter<1>` (S2 0x280900): S1's `~vector<1>` shape, 0.723 against it |
| 0x27ffe0 | 0x249ad0 constructor of `vector_imp<CTexPalette>` | deviating 0.222 | **wrong**: new | it zeroes three sizes of a packet buffer, S1's inline `clear` calls |
| 0x280900 | 0x24a270 | unsure 0.588 | **wrong**: S1 0x24a180 | see 0x27ff10 |
| 0x27fdd0, 0x27fe40, 0x27b0d0, 0x356220, 0x281680, 0x281690 | 0x2498f0, 0x249950, 0x249a60, 0x2499e0, 0x24acf0, 0x24b210 | unsure | **wrong**: all six S2 rows new | the global vector at 0x5bc3f0 (the work of S1's `CVisual::Flush`, now at the end of `CPipe::Flush`), the pointer vector at 0x5bcb40, a packet-buffer reset, a byte setter, a member destructor. The S1 rows went to 0x27ff70, removed, 0x280060, removed, removed, removed |
| 0x2806c0 | 0x249f20 `CPipe::~CPipe` | unsure 0.308 | confirmed | S2's zrndr_pipe initialiser 0x54bc10 (S1 0x482fb0, a missed pair) registers it for the `CPipe` object |
| 0x27fe90, 0x27fe80, 0x280970 | 0x249a40, 0x249ac0, 0x249b50 | exact | **wrong** | byte-identical 20- and 8-byte container bodies with three or four copies in S2. Call places give S1 0x249a40 to 0x27ffc0 and 0x280970 to S1 0x24a220; the other two S1 clears are now plain stores in 0x27ffe0 |
| 0x27dfb0 | 0x248280 `CPipe::BuildLightMapList` | new / removed | **missed pair** | called at S1's place in `RenderDelayedNodes`, and through the new 0x27f9f0 from `RenderAtom`; split in two with 0x27ddc0 |

## Settled pairs

Rows for `docs/apache-proto/settled-pairs.tsv` (release = SOCOM 2, prototype = SOCOM 1). The
confirmed below-line, weak, unsure and caller-mismatch pairs are listed so that their flag is
lifted. The new and removed rows that were checked are listed with what they do or where their
work went.

```tsv
release	prototype	basis	checker	date
0x1d3160	0x1a52e0	clear of vector_deleter<CVehicleRdrEntry> (zVehicle, outside these lists; S2 0x1d1b70 is a thunk to it), not first() of the C2DPoly vector	apache-proto-check-g3	2026-12-14
0x22de10	new	C2D base versions of the four virtuals added after On: each sets one bit (3, 1, 2, 5) of the flag byte +0x14	apache-proto-check-g3	2026-12-14
0x22de30	new	C2D base versions of the four virtuals added after On: each sets one bit (3, 1, 2, 5) of the flag byte +0x14	apache-proto-check-g3	2026-12-14
0x22de50	new	C2D base versions of the four virtuals added after On: each sets one bit (3, 1, 2, 5) of the flag byte +0x14	apache-proto-check-g3	2026-12-14
0x22de70	new	C2D base versions of the four virtuals added after On: each sets one bit (3, 1, 2, 5) of the flag byte +0x14	apache-proto-check-g3	2026-12-14
0x22dfc0	0x202030	C2DMessage_Q::Draw (0.455): same vtable slot; 6 of 7 callees paired	apache-proto-check-g3	2026-12-14
0x22e3c0	0x17b5b0	C2DString::SetTrans: one float store, in the same 10 vtables at S1's slot + 4 (field +0x60 is now +0x54). The tool's exact partner 0x38ed90 is a byte-identical setter of another class (one direct caller, new 0x38a730)	apache-proto-check-g3	2026-12-14
0x22e3d0	0x2023f0	C2DMessage_Q::Tick (0.196): same vtable slot; 4 of 11 callees paired	apache-proto-check-g3	2026-12-14
0x22e9e0	0x2027e0	C2DMessage_Q::ScrollUp (0.222): 1 of 1 S1 callers paired	apache-proto-check-g3	2026-12-14
0x22eab0	0x202810	C2DMessage_Q::Add_Message (0.331): 21 of 23 callees paired	apache-proto-check-g3	2026-12-14
0x22f080	0x202d80	C2DMessage_Q::LastMessage (weak, 0.152): walks the message list to the last entry and returns its string, else a default string; the list iterators are inlined. S1's caller PickupAmmo 0x2b4ec0 became S2 0x2f3230	apache-proto-check-g3	2026-12-14
0x22f100	0x202e10	C2DMessage_Q::Clear_Messages (0.273): 4 of 4 S1 callers paired; 1 of 4 callees paired	apache-proto-check-g3	2026-12-14
0x22f1d0	0x202f00	C2DMessage_Q destructor (0.441): same vtable slot; 1 of 1 S1 callers paired; 4 of 5 callees paired	apache-proto-check-g3	2026-12-14
0x22f580	new	returns the address of the message colour table	apache-proto-check-g3	2026-12-14
0x22f590	new	fills the message colour table	apache-proto-check-g3	2026-12-14
0x22f670	0x2033e0	C2DMessage_Q constructor (0.138): 1 of 1 S1 callers paired; 2 of 3 callees paired	apache-proto-check-g3	2026-12-14
0x22f730	0x2035a0	C2DMessageString::SetString (0.655): same vtable slot; 1 of 2 callees paired	apache-proto-check-g3	2026-12-14
0x22f7b0	0x203620	C2DMessageString::Tick (0.231): same vtable slot; 5 of 5 callees paired	apache-proto-check-g3	2026-12-14
0x242fb0	0x24a490	push_back of deque<unsigned> (0.228): 5 of 5 S1 callers paired; 4 of 5 callees paired	apache-proto-check-g3	2026-12-14
0x24b560	new	destructor of a vector with trivial elements (frees the block); its callers include the new zRender helper 0x27fff0	apache-proto-check-g3	2026-12-14
0x250290	0x1f8190	CBBox8::Build (0.510): 1 of 3 S1 callers paired	apache-proto-check-g3	2026-12-14
0x279760	0x24a320	deque<unsigned>::pop_back: S1's callers (RenderUiNodeRecursive, CAlpha::Render, RenderNode, RenderWorld, CVisual::Init), at S1's call place after the recursion	apache-proto-check-g3	2026-12-14
0x27afc0	new	per-frame render step called from CCoreState::Tick (calls 0x22f980 and 0x27b5a0)	apache-proto-check-g3	2026-12-14
0x27b0d0	new	deletes every pointer in the vector at +4 of the global 0x5bcb40 and releases it, at the end of Flush; the tool paired it with swap<CTexPalette>. Its helpers are 0x27b180, 0x27b1f0, 0x27b230, 0x27b240	apache-proto-check-g3	2026-12-14
0x27b180	new	destructor, swap, clear and constructor for 0x27b0d0's vector	apache-proto-check-g3	2026-12-14
0x27b1f0	new	destructor, swap, clear and constructor for 0x27b0d0's vector	apache-proto-check-g3	2026-12-14
0x27b230	new	destructor, swap, clear and constructor for 0x27b0d0's vector	apache-proto-check-g3	2026-12-14
0x27b240	new	destructor, swap, clear and constructor for 0x27b0d0's vector	apache-proto-check-g3	2026-12-14
0x27b260	new	element accessors (flag bits, a float) of a render-entry vector, used by CLensFlareSaturate and new UI code	apache-proto-check-g3	2026-12-14
0x27b2b0	new	element accessors (flag bits, a float) of a render-entry vector, used by CLensFlareSaturate and new UI code	apache-proto-check-g3	2026-12-14
0x27b310	new	element accessors (flag bits, a float) of a render-entry vector, used by CLensFlareSaturate and new UI code	apache-proto-check-g3	2026-12-14
0x27b370	new	element accessors (flag bits, a float) of a render-entry vector, used by CLensFlareSaturate and new UI code	apache-proto-check-g3	2026-12-14
0x27b3e0	new	builds that render-entry vector (callers CLensFlareSaturate::LoadRdr and new 0x4c12d0)	apache-proto-check-g3	2026-12-14
0x27b5a0	new	vector maths for 0x27afc0	apache-proto-check-g3	2026-12-14
0x27b710	new	appends to a growable array (realloc), out of line from S1's RenderDelayedNodes and RenderUiNodeRecursive	apache-proto-check-g3	2026-12-14
0x27b7a0	new	queues a node through 0x27b710 when its alpha (+0x9c) is below 0.99 (callers RenderUiNodeRecursive, RenderMesh, RenderNode)	apache-proto-check-g3	2026-12-14
0x27b7f0	0x2455d0	CPipe::RenderUiNodeRecursive (0.444): 1 of 1 S1 callers paired; 4 of 6 callees paired	apache-proto-check-g3	2026-12-14
0x27ba10	0x245840	CPipe::CAlpha::Render (0.503): 1 of 1 S1 callers paired; 10 of 14 callees paired	apache-proto-check-g3	2026-12-14
0x27bc70	0x245ae0	CPipe::CAlpha::Add (0.263): 1 of 1 S1 callers paired; 7 of 15 callees paired	apache-proto-check-g3	2026-12-14
0x27c060	0x245fd0	CPipe::RenderVisual (0.447): 3 of 3 S1 callers paired; 8 of 11 callees paired	apache-proto-check-g3	2026-12-14
0x27c400	new	destructor of the CPipe member at +1592 (texture list and two texture vectors), out of line from the CPipe destructor	apache-proto-check-g3	2026-12-14
0x27c500	new	constructor of that member	apache-proto-check-g3	2026-12-14
0x27c7e0	0x246620	CPipe::RenderNodeShadow (0.475): 2 of 2 S1 callers paired; 5 of 5 callees paired	apache-proto-check-g3	2026-12-14
0x27ca30	0x246940	CPipe::RenderDelayedNodes (0.418): 1 of 1 S1 callers paired; 2 of 3 callees paired	apache-proto-check-g3	2026-12-14
0x27cbf0	0x246b40	CPipe::SaveDelayedNode (0.330): 1 of 1 S1 callers paired; 2 of 4 callees paired	apache-proto-check-g3	2026-12-14
0x27cdf0	new	adds a node's dynamic textures to a CDynTexList (caller SaveDelayedNode)	apache-proto-check-g3	2026-12-14
0x27ce80	0x246d90	CPipe::RenderMesh (0.344): 4 of 4 S1 callers paired; 16 of 19 callees paired	apache-proto-check-g3	2026-12-14
0x27d360	0x247310	CPipe::RenderNode (0.297): 4 of 4 S1 callers paired; 11 of 16 callees paired	apache-proto-check-g3	2026-12-14
0x27d900	0x247b40	BuildNodeLocalLightList (0.261): 2 of 2 S1 callers paired; 7 of 10 callees paired	apache-proto-check-g3	2026-12-14
0x27ddc0	new	second half of the light-map list build (radius test, insert)	apache-proto-check-g3	2026-12-14
0x27dfb0	0x248280	CPipe::BuildLightMapList, split in two: called at S1's place in RenderDelayedNodes and, through the new 0x27f9f0, from RenderAtom; the bounding-box and vector work (0.271, operations 0.519). Its second half is 0x27ddc0	apache-proto-check-g3	2026-12-14
0x27e360	new	collects a node's light maps (CLightMapVector::Exists, insert); callers RenderUiNodeRecursive and RenderNode	apache-proto-check-g3	2026-12-14
0x27e660	0x248710	CPipe::RenderWorld (0.259): 2 of 2 S1 callers paired; 50 of 74 callees paired	apache-proto-check-g3	2026-12-14
0x27f9f0	new	RenderAtom's landmark and FOG tests put out of line; calls the light-map list build	apache-proto-check-g3	2026-12-14
0x27fb30	new	per-frame calls from CCoreState::Tick into new code at 0x36ee20-0x36ef00 when the CPipe field +0x6e8 is set	apache-proto-check-g3	2026-12-14
0x27fb70	new	per-frame calls from CCoreState::Tick into new code at 0x36ee20-0x36ef00 when the CPipe field +0x6e8 is set	apache-proto-check-g3	2026-12-14
0x27fc90	0x249670	CPipe::Flush (0.269): 3 of 3 S1 callers paired; 12 of 39 callees paired	apache-proto-check-g3	2026-12-14
0x27fdd0	new	destructor of that global vector, registered by S2's zrndr_pipe initialiser; the tool paired it with swap of vector_imp<1>	apache-proto-check-g3	2026-12-14
0x27fe40	new	swap of that global vector; the tool paired it with the compressed_pair swap	apache-proto-check-g3	2026-12-14
0x27fe80	new	clear of that global vector (byte-identical to S1 0x249ac0, its partner on bytes alone)	apache-proto-check-g3	2026-12-14
0x27fe90	new	constructor of the temporary for the global vector 0x5bc3f0 at the end of Flush, the work of S1's CVisual::Flush	apache-proto-check-g3	2026-12-14
0x27feb0	new	resets a packet buffer's vector<1> at +28 (clear, swap with an empty temporary, destroy) and zeroes +0x18; callers CPipe::Flush and CGameMenu::Clear; the same body as 0x356220	apache-proto-check-g3	2026-12-14
0x27ff10	0x249980	~vector<1> (the tool paired it with ~vector_deleter<1> at 0.531): two nested checks, then ~vector_deleter<1>; it destroys the temporary of the vector<1> reset, as S1's Flush does; 0.723 against it	apache-proto-check-g3	2026-12-14
0x27ff70	0x2498f0	swap of vector_imp<1>: the swap step of the vector<1> reset (0x27feb0, 0x356220), with the inner swaps inlined	apache-proto-check-g3	2026-12-14
0x27ffb0	0x249970	clear of vector_imp<1> (exact, identical copy, caller-mismatch): the clear step of the vector<1> reset at S1's place, and it calls clear of vector_deleter<1> as S1's does	apache-proto-check-g3	2026-12-14
0x27ffc0	0x249a40	constructor of vector_imp<1>: the temporary of the vector<1> reset reached from Flush and CGameMenu::Clear. The tool paired S1's function on bytes alone with 0x27fe90	apache-proto-check-g3	2026-12-14
0x27ffe0	new	zeroes the sizes at +0x18, +0x2c and +0x38 of a packet buffer, which S1 did with clear calls; the tool paired it with a vector constructor at 0.222	apache-proto-check-g3	2026-12-14
0x27fff0	new	empties and releases a CTexHandle (+0) and CTexPalette (+12) vector pair; called from Flush (CPipe +1616 and each packet buffer +40) and CGameMenu::Clear. It was the unsure partner of S1 0x21b2b0, outside these lists	apache-proto-check-g3	2026-12-14
0x280060	0x249a60	swap of vector_imp<CTexPalette>: the +12 swap inside 0x27fff0	apache-proto-check-g3	2026-12-14
0x2800b0	0x249ad0	constructor of vector_imp<CTexPalette>: the temporary before the +12 swap inside 0x27fff0	apache-proto-check-g3	2026-12-14
0x2800d0	0x249af0	swap of vector_imp<CTexHandle>: the +0 swap inside 0x27fff0, which takes S1's inline sequence in Flush and CGameMenu::Clear	apache-proto-check-g3	2026-12-14
0x280120	0x249b60	constructor of vector_imp<CTexHandle>: the temporary before the +0 swap inside 0x27fff0	apache-proto-check-g3	2026-12-14
0x280140	new	empties a list (erase over all), out of line from Flush	apache-proto-check-g3	2026-12-14
0x280180	new	destructor of Flush's DelayedNode temporary (calls 0x280980), where S1 called 0x24a270 directly; the tool paired it with swap<CTexHandle> at 0.553	apache-proto-check-g3	2026-12-14
0x2801e0	0x249b80	swap<tag_DelayedNode> (0.103): Flush's swap of member +1652 with its temporary (S1 +1664)	apache-proto-check-g3	2026-12-14
0x280220	new	thunk to 0x280970 (Flush's clear of +1652)	apache-proto-check-g3	2026-12-14
0x2802d0	new	installs the VIF1 interrupt handler (DisableIntc, RemoveIntcHandler, AddIntcHandler, EnableIntc), out of line from CPipe::Init	apache-proto-check-g3	2026-12-14
0x280330	new	sends a packet through zSysSprGetPacket/zSysFifoKick for 0x2812f0, like S1's FIFO_Insert	apache-proto-check-g3	2026-12-14
0x280410	0x249c70	CPipe::FIFO_Signal (0.582): 1 of 1 S1 callers paired; 2 of 2 callees paired	apache-proto-check-g3	2026-12-14
0x2804d0	0x249d00	CPipe::FIFO_Signal (0.646): 2 of 2 S1 callers paired; 3 of 3 callees paired	apache-proto-check-g3	2026-12-14
0x2805b0	0x249e20	InterruptFromVIF1 (0.480): 1 of 1 S1 callers paired; 2 of 2 callees paired	apache-proto-check-g3	2026-12-14
0x2806c0	0x249f20	CPipe destructor (unsure 0.308): S2's zrndr_pipe static initialiser 0x54bc10 registers it for the CPipe object; it clears and destroys the DelayedNode vector (+1652, S1 +1664) at S1's places	apache-proto-check-g3	2026-12-14
0x280770	new	CPipe constructor, out of line from the static initialiser (calloc, DelayedNode resize, members 0x27c500 and 0x2816e0)	apache-proto-check-g3	2026-12-14
0x280840	0x24a080	resize of vector_imp<tag_DelayedNode> (0.548): 1 of 1 S1 callers paired; 3 of 3 callees paired	apache-proto-check-g3	2026-12-14
0x2808f0	0x24a130	clear of vector_deleter<1> (0.200): the first step of the vector<1> reset, at S1's place; S1's empty element loop is gone	apache-proto-check-g3	2026-12-14
0x280900	0x24a180	~vector_deleter<1>: frees the block at +8; called by 0x27ff10; 0.606 against it	apache-proto-check-g3	2026-12-14
0x280970	0x24a220	clear of vector_deleter<tag_DelayedNode>: the CPipe destructor calls it on +1652 (S1 +1664) at S1's place; Flush reaches it through the thunk 0x280220. The tool paired it on bytes alone with S1 0x249b50	apache-proto-check-g3	2026-12-14
0x280980	0x24a270	~vector_deleter<tag_DelayedNode> (the tool paired it with deque pop_back at 0.174): frees the block at +8; the CPipe destructor calls it on +1652 (S1 +1664) at S1's place; 0.588 against it	apache-proto-check-g3	2026-12-14
0x2809f0	0x24a690	erase of vector_imp<tag_DelayedNode> (0.407): 1 of 1 S1 callers paired	apache-proto-check-g3	2026-12-14
0x280b60	0x24a870	insert of vector_imp<tag_DelayedNode> (0.478): 1 of 1 S1 callers paired; 6 of 7 callees paired	apache-proto-check-g3	2026-12-14
0x281270	new	destructor of the global 0x5bcb40, registered by the zrndr_pipe initialiser	apache-proto-check-g3	2026-12-14
0x2812f0	new	a new per-frame screen effect from CCoreState::Tick (sine, cosine, decay, packet)	apache-proto-check-g3	2026-12-14
0x281680	new	sets a byte at +0x30 and a global (caller new 0x1e0f10); the tool paired it with first()	apache-proto-check-g3	2026-12-14
0x281690	new	deleting destructor of the member at CPipe +1672 (called from the CPipe destructor); the tool paired it with a vector_deleter constructor	apache-proto-check-g3	2026-12-14
0x2816e0	new	constructor of a CPipe settings member (defaults; its byte +0x30 is set by 0x281680)	apache-proto-check-g3	2026-12-14
0x356220	new	the vector<1> reset of a packet buffer, the same body as 0x27feb0 (callers WipePktBuf, CCinematicState::UnInit); the tool paired it with ~vector_imp<1>	apache-proto-check-g3	2026-12-14
0x3575b0	new	C2DBitmapPoly overrides of the four new virtuals (unplaced)	apache-proto-check-g3	2026-12-14
0x357600	new	C2DBitmapPoly overrides of the four new virtuals (unplaced)	apache-proto-check-g3	2026-12-14
0x357650	new	C2DBitmapPoly overrides of the four new virtuals (unplaced)	apache-proto-check-g3	2026-12-14
0x3576a0	new	C2DBitmapPoly overrides of the four new virtuals (unplaced)	apache-proto-check-g3	2026-12-14
0x3577d0	0x3142f0	C2DWidePolyline::SetSegments (0.226): 1 of 1 S1 callers paired; 10 of 10 callees paired	apache-proto-check-g3	2026-12-14
0x357e40	0x314110	C2DBitmapPoly::GetAssetLibs (0.281): same vtable slot	apache-proto-check-g3	2026-12-14
0x357f30	new	iterator helpers of the asset-library vector used by GetAssetLibs	apache-proto-check-g3	2026-12-14
0x357f50	new	iterator helpers of the asset-library vector used by GetAssetLibs	apache-proto-check-g3	2026-12-14
0x357fa0	new	iterator helpers of the asset-library vector used by GetAssetLibs	apache-proto-check-g3	2026-12-14
0x357fc0	new	iterator helpers of the asset-library vector used by GetAssetLibs	apache-proto-check-g3	2026-12-14
0x357fd0	0x3149e0	C2DBitmapPoly::Rotate_Zaxis (0.350): 1 of 1 S1 callers paired	apache-proto-check-g3	2026-12-14
0x358270	0x314c80	C2DBitmapPoly::Rotate_Zaxis (0.435): 1 of 1 S1 callers paired; 2 of 2 callees paired	apache-proto-check-g3	2026-12-14
0x358560	0x314f70	C2DBitmapPoly::FlipImage_XYaxis: same size (132), same caller BitmapReticule::UpdateAccuracy (S2 0x4d56a0), same order	apache-proto-check-g3	2026-12-14
0x3585f0	0x315000	C2DBitmapPoly::FlipImage_Yaxis: same size (196), same caller, same order	apache-proto-check-g3	2026-12-14
0x3586c0	0x3150d0	C2DBitmapPoly::FlipImage_Xaxis: same size (196), same caller, same order	apache-proto-check-g3	2026-12-14
0x358810	new	sets a per-vertex float on both polygons of a C2DBitmapPoly through 0x3613a0	apache-proto-check-g3	2026-12-14
0x358b00	0x3153f0	C2DBitmapPoly::SetCenterPos (0.535): 2 of 2 S1 callers paired; 2 of 2 callees paired	apache-proto-check-g3	2026-12-14
0x358bb0	new	sets the position of both polygons of a C2DBitmapPoly	apache-proto-check-g3	2026-12-14
0x358ee0	0x315640	C2DBitmapPoly constructor (0.298): 9 of 10 S1 callers paired; 5 of 6 callees paired	apache-proto-check-g3	2026-12-14
0x359040	new	font map internals (insert and find)	apache-proto-check-g3	2026-12-14
0x3591f0	new	font map internals (insert and find)	apache-proto-check-g3	2026-12-14
0x359460	0x3158f0	C2DFont::Load (0.050): 5 of 7 S1 callers paired; 12 of 18 callees paired	apache-proto-check-g3	2026-12-14
0x359960	new	font map helpers (tree nodes, iterators, constructors)	apache-proto-check-g3	2026-12-14
0x359980	new	font map helpers (tree nodes, iterators, constructors)	apache-proto-check-g3	2026-12-14
0x359990	new	font setter (new font map); the tool paired it with data() at 0.5	apache-proto-check-g3	2026-12-14
0x3599a0	new	font map helpers (tree nodes, iterators, constructors)	apache-proto-check-g3	2026-12-14
0x359a50	new	font map helpers (tree nodes, iterators, constructors)	apache-proto-check-g3	2026-12-14
0x359a60	new	font map helpers (tree nodes, iterators, constructors)	apache-proto-check-g3	2026-12-14
0x359a80	new	stores the halfword -1 (font map helper); the tool paired it with a compressed_pair constructor at 0.571	apache-proto-check-g3	2026-12-14
0x359a90	new	font map helpers (tree nodes, iterators, constructors)	apache-proto-check-g3	2026-12-14
0x359ab0	new	font map helpers (tree nodes, iterators, constructors)	apache-proto-check-g3	2026-12-14
0x359ad0	new	font map helpers (tree nodes, iterators, constructors)	apache-proto-check-g3	2026-12-14
0x359af0	new	deleting destructor of the font's tree (the new map); the tool paired it with C2DFont::GetAssetLibs	apache-proto-check-g3	2026-12-14
0x359b70	new	font map helpers (tree nodes, iterators, constructors)	apache-proto-check-g3	2026-12-14
0x359bc0	new	font map helpers (tree nodes, iterators, constructors)	apache-proto-check-g3	2026-12-14
0x359e70	new	font cleanup: the inline C2DFont destructor work put out of line; the tool paired it at 0.214	apache-proto-check-g3	2026-12-14
0x35fc30	0x316b90	C2DLine::GetAssetLibs (0.281): same vtable slot	apache-proto-check-g3	2026-12-14
0x35fd00	0x316c90	clip3DLine (0.672): 1 of 1 S1 callers paired; 5 of 5 callees paired	apache-proto-check-g3	2026-12-14
0x35fe00	0x316d70	clip3DLine (0.530): 1 of 1 S1 callers paired; 8 of 10 callees paired	apache-proto-check-g3	2026-12-14
0x360020	0x316fb0	Draw2DLine (0.301): 1 of 1 S1 callers paired; 6 of 6 callees paired	apache-proto-check-g3	2026-12-14
0x360370	0x317220	Draw3DLine (0.444): 1 of 1 S1 callers paired; 6 of 6 callees paired	apache-proto-check-g3	2026-12-14
0x3605c0	0x317450	C2DLine::SetClipInfo (0.054): 1 of 1 S1 callers paired	apache-proto-check-g3	2026-12-14
0x360650	0x3174f0	C2DLine::FillClipInfo (0.054): 1 of 1 S1 callers paired	apache-proto-check-g3	2026-12-14
0x3606e0	0x317590	C2DLine::MakePacket (0.170): 1 of 1 S1 callers paired; 3 of 3 callees paired	apache-proto-check-g3	2026-12-14
0x360880	0x3177f0	C2DLine::SetPos (0.620): 2 of 2 S1 callers paired	apache-proto-check-g3	2026-12-14
0x360a00	0x317940	C2DLine::SetTrans (0.245): same vtable slot	apache-proto-check-g3	2026-12-14
0x360ac0	new	C2DLine overrides of the four new virtuals	apache-proto-check-g3	2026-12-14
0x360b10	new	C2DLine overrides of the four new virtuals	apache-proto-check-g3	2026-12-14
0x360b60	new	C2DLine overrides of the four new virtuals	apache-proto-check-g3	2026-12-14
0x360bb0	new	C2DLine overrides of the four new virtuals	apache-proto-check-g3	2026-12-14
0x360c10	0x317990	C2DLine constructor (0.114): 3 of 3 S1 callers paired; 1 of 2 callees paired	apache-proto-check-g3	2026-12-14
0x360d40	0x317da0	C2DTriFan::GetAssetLibs (0.281): same vtable slot	apache-proto-check-g3	2026-12-14
0x360e10	0x317ea0	C2DTriFan::Draw (0.667): same vtable slot; 1 of 1 callees paired	apache-proto-check-g3	2026-12-14
0x360f70	0x317fc0	C2DTriFan constructor (0.180): 3 of 3 S1 callers paired	apache-proto-check-g3	2026-12-14
0x360fc0	0x3180f0	C2DPoly::MakePacket (0.203): 1 of 1 S1 callers paired; 5 of 5 callees paired	apache-proto-check-g3	2026-12-14
0x3612d0	0x318400	C2DPoly::SetPos (0.231): 3 of 3 S1 callers paired	apache-proto-check-g3	2026-12-14
0x361340	0x3184d0	C2DPoly::Load (0.300): 2 of 2 S1 callers paired	apache-proto-check-g3	2026-12-14
0x3613a0	new	C2DPoly per-vertex float setter	apache-proto-check-g3	2026-12-14
0x361430	0x318590	C2DPoly::SetTrans (0.250): same vtable slot	apache-proto-check-g3	2026-12-14
0x361540	new	C2DPoly overrides of the four new virtuals	apache-proto-check-g3	2026-12-14
0x361590	new	C2DPoly overrides of the four new virtuals	apache-proto-check-g3	2026-12-14
0x3615e0	new	C2DPoly overrides of the four new virtuals	apache-proto-check-g3	2026-12-14
0x361630	new	C2DPoly overrides of the four new virtuals	apache-proto-check-g3	2026-12-14
0x361690	0x318630	C2DPoly constructor (0.049): 3 of 3 S1 callers paired	apache-proto-check-g3	2026-12-14
0x361810	0x318930	C2DPoly::GetAssetLibs (0.281): same vtable slot	apache-proto-check-g3	2026-12-14
0x3618e0	new	C2DPoly copy constructor (the list<C2D*> copy inlined), called by reserve 0x361aa0; the tool paired it with reserve at 0.061	apache-proto-check-g3	2026-12-14
0x361aa0	0x318a60	reserve of vector_imp<C2DPoly>: S1's caller (the C2DTriFan constructor), S1's new/fprintf/abort calls; 0.368 (operations 0.644). The tool gave the name to 0x3618e0	apache-proto-check-g3	2026-12-14
0x361e10	new	increments a text-table counter	apache-proto-check-g3	2026-12-14
0x361e20	new	text lookups in the table at 0x5c7840 (callers pop-up dialogs, HUD, lobby, sound, wrapped text)	apache-proto-check-g3	2026-12-14
0x361e40	new	text lookups in the table at 0x5c7840 (callers pop-up dialogs, HUD, lobby, sound, wrapped text)	apache-proto-check-g3	2026-12-14
0x361e60	new	text lookups in the table at 0x5c7840 (callers pop-up dialogs, HUD, lobby, sound, wrapped text)	apache-proto-check-g3	2026-12-14
0x361ec0	new	returns the text table's address	apache-proto-check-g3	2026-12-14
0x361ed0	new	the new C2DString glyph packet builder and its helpers, reached from MakePacket 0x3636d0	apache-proto-check-g3	2026-12-14
0x362630	new	the new C2DString glyph packet builder and its helpers, reached from MakePacket 0x3636d0	apache-proto-check-g3	2026-12-14
0x362870	new	the new C2DString glyph packet builder and its helpers, reached from MakePacket 0x3636d0	apache-proto-check-g3	2026-12-14
0x362ab0	new	the new C2DString glyph packet builder and its helpers, reached from MakePacket 0x3636d0	apache-proto-check-g3	2026-12-14
0x362c40	0x318f30	C2DString::SetFont (0.632): 18 of 21 S1 callers paired	apache-proto-check-g3	2026-12-14
0x362c90	0x318f80	C2DString::UpdatePos (0.230): 12 of 16 S1 callers paired	apache-proto-check-g3	2026-12-14
0x362ee0	new	removes the last character (guess: C2DString::DeleteCharacter)	apache-proto-check-g3	2026-12-14
0x362f20	0x319110	C2DString::AddCharacter (0.256): 4 of 4 S1 callers paired; 1 of 1 callees paired	apache-proto-check-g3	2026-12-14
0x363150	0x319280	C2DString::Load (0.418): same vtable slot	apache-proto-check-g3	2026-12-14
0x363200	0x319340	C2DString::Load (0.408): same vtable slot	apache-proto-check-g3	2026-12-14
0x3632c0	new	sets two floats at +0x8c/+0x90 from two integers	apache-proto-check-g3	2026-12-14
0x3632e0	0x319420	C2DString::Load (0.375): same vtable slot; 3 of 4 S1 callers paired	apache-proto-check-g3	2026-12-14
0x363310	0x319440	C2DString::SetString (0.300): same vtable slot; 7 of 7 S1 callers paired; 5 of 6 callees paired	apache-proto-check-g3	2026-12-14
0x363580	new	sets the string from a text-table ID (guess: C2DString::SetStringID); the tool paired it with Format at 0.147	apache-proto-check-g3	2026-12-14
0x3636d0	0x319750	C2DString::MakePacket, reworked: both C2DString::Draw functions call it at S1's place (between IsOn and C2D::Draw); it builds the GIF tag and calls slot 0x18 of the CTextureRelocMgr as S1 does, and its glyph loop now calls the new builder 0x361ed0 (0.170, operations 0.272)	apache-proto-check-g3	2026-12-14
0x363930	0x319550	C2DString::Format (the tool paired it with GetString 0x203750 at 0.020): the same strlen/realloc/strcpy body, 0.632 (operations 0.902) against Format	apache-proto-check-g3	2026-12-14
0x363ac0	0x3196d0	C2DString::Draw (0.342): same vtable slot; 2 of 2 S1 callers paired; 2 of 2 callees paired	apache-proto-check-g3	2026-12-14
0x363b70	0x319c50	C2DString::Draw (0.209): 9 of 9 S1 callers paired; 2 of 2 callees paired	apache-proto-check-g3	2026-12-14
0x363d20	new	the new C2DString glyph packet builder and its helpers, reached from MakePacket 0x3636d0	apache-proto-check-g3	2026-12-14
0x363f50	new	static float setters (two globals)	apache-proto-check-g3	2026-12-14
0x363f60	new	static float setters (two globals)	apache-proto-check-g3	2026-12-14
0x363f70	0x319ed0	C2DString constructor (0.144): 23 of 23 S1 callers paired; 2 of 3 callees paired	apache-proto-check-g3	2026-12-14
0x364070	new	copies a text-table entry into a buffer with a length limit (callers network configuration and UI)	apache-proto-check-g3	2026-12-14
0x364420	0x31a0f0	C2DBitmap::TickFade (0.500): 1 of 1 S1 callers paired	apache-proto-check-g3	2026-12-14
0x364500	0x31a1d0	C2DBitmap::MakePacket (0.342): 2 of 2 S1 callers paired; 8 of 8 callees paired	apache-proto-check-g3	2026-12-14
0x364800	0x31a5e0	C2DBitmap::Load (0.597): 38 of 49 S1 callers paired	apache-proto-check-g3	2026-12-14
0x364990	0x31a780	C2DBitmap::SetTrans (0.267): same vtable slot; 2 of 5 S1 callers paired	apache-proto-check-g3	2026-12-14
0x364a30	new	C2DBitmap colour setter from a three-float vector (guess: SetColor(const CPnt3D&)); the same stores as SetColor(float, float, float)	apache-proto-check-g3	2026-12-14
0x364c30	new	C2DBitmap overrides of the four new virtuals (they also set GS bits in +0x2c)	apache-proto-check-g3	2026-12-14
0x364c80	new	C2DBitmap overrides of the four new virtuals (they also set GS bits in +0x2c)	apache-proto-check-g3	2026-12-14
0x364cd0	new	C2DBitmap overrides of the four new virtuals (they also set GS bits in +0x2c)	apache-proto-check-g3	2026-12-14
0x364d20	new	C2DBitmap overrides of the four new virtuals (they also set GS bits in +0x2c)	apache-proto-check-g3	2026-12-14
0x364d80	0x31a960	C2DBitmap constructor (0.113): 23 of 25 S1 callers paired	apache-proto-check-g3	2026-12-14
0x364e90	new	turns the +0x14 flag bits into draw flags (0x10, 0x40, 0x80, 0x8); called by the C2DLine, C2DPoly and C2DBitmap constructors	apache-proto-check-g3	2026-12-14
0x364f20	0x317c00	C2D::Enable (0.500): same vtable slot	apache-proto-check-g3	2026-12-14
0x364f40	0x317c20	C2D::IsOn (0.600): 24 of 24 S1 callers paired	apache-proto-check-g3	2026-12-14
0x364f60	0x317c40	C2D::On (0.429): same vtable slot; 3 of 4 S1 callers paired	apache-proto-check-g3	2026-12-14
0x364f80	0x317c60	C2D::Off (0.500): same vtable slot; 3 of 3 S1 callers paired	apache-proto-check-g3	2026-12-14
0x364fa0	0x317c80	C2D::Draw (0.441): same vtable slot; 9 of 9 S1 callers paired	apache-proto-check-g3	2026-12-14
0x365060	0x31ac00	C2D::Init (0.078): 1 of 1 S1 callers paired	apache-proto-check-g3	2026-12-14
0x365170	0x317d20	C2D destructor (0.537): same vtable slot; 48 of 48 S1 callers paired; 1 of 2 callees paired	apache-proto-check-g3	2026-12-14
0x3ed440	0x316290	C2DFont constructor (0.308): 5 of 7 S1 callers paired	apache-proto-check-g3	2026-12-14
0x3f1b60	new	C2DButton float setter (+0x5c), called by SetNormal, SetPressed, Tick and SetActive with a float of the button; the tool paired it with C2DString::Update at 0.5	apache-proto-check-g3	2026-12-14
0x54bc10	0x482fb0	__sinit_zrndr_pipe.cpp: registers nInit, wInit and the CPipe destructor as S1 does; CPipe is now built by the new constructor 0x280770	apache-proto-check-g3	2026-12-14
removed	0x201f90	C2DMessage_Q::SetColor: its only caller CHUD::Tick no longer calls it	apache-proto-check-g3	2026-12-14
removed	0x202c50	C2DMessage_Q::Add_Message wrappers: inlined	apache-proto-check-g3	2026-12-14
removed	0x202c70	C2DMessage_Q::Add_Message wrappers: inlined	apache-proto-check-g3	2026-12-14
removed	0x202ca0	C2DMessage_Q::Add_Message wrappers: inlined	apache-proto-check-g3	2026-12-14
removed	0x202ce0	C2DMessage_Q::Add_Message wrappers: inlined	apache-proto-check-g3	2026-12-14
removed	0x203080	list iterator operator: inlined	apache-proto-check-g3	2026-12-14
removed	0x203750	C2DString::GetString: in no S2 vtable and called by no S2 function; inlined	apache-proto-check-g3	2026-12-14
removed	0x249950	swap of compressed_pair<allocator<1>>: inlined into the three-word swaps	apache-proto-check-g3	2026-12-14
removed	0x2499e0	~vector_imp<1>: S2's resets all destroy through 0x27ff10	apache-proto-check-g3	2026-12-14
removed	0x249ac0	clear of vector_imp<CTexPalette>: done by 0x27ffe0's stores	apache-proto-check-g3	2026-12-14
removed	0x249b50	clear of vector_imp<CTexHandle>: done by 0x27ffe0's stores	apache-proto-check-g3	2026-12-14
removed	0x249db0	FIFO_Insert: inlined into RenderWorld (its zSysSprGetPacket/zSysFifoKick pairs)	apache-proto-check-g3	2026-12-14
removed	0x249f10	second() of compressed_pair<allocator<_word128>>: inlined	apache-proto-check-g3	2026-12-14
removed	0x24a7e0	tag_DelayedNode::operator=: inlined into erase and insert (their sceVu0CopyMatrix calls)	apache-proto-check-g3	2026-12-14
removed	0x24acf0	first() of compressed_pair<allocator<tag_DelayedNode>>: inlined into insert	apache-proto-check-g3	2026-12-14
removed	0x24ad00	swap of compressed_pair<allocator<tag_DelayedNode>>: inlined	apache-proto-check-g3	2026-12-14
removed	0x24ad20	tag_DelayedNode copy constructor: inlined into insert	apache-proto-check-g3	2026-12-14
removed	0x24adb0	deque<unsigned>::grow_buf_back and cdeque do_assign: the deque was rebuilt on the newer MSL (push_back 0x242fb0 calls 0x240b50 and 0x240da0)	apache-proto-check-g3	2026-12-14
removed	0x24b000	deque<unsigned>::grow_buf_back and cdeque do_assign: the deque was rebuilt on the newer MSL (push_back 0x242fb0 calls 0x240b50 and 0x240da0)	apache-proto-check-g3	2026-12-14
removed	0x24b210	vector_deleter constructors: their static-initialiser caller became the CPipe constructor	apache-proto-check-g3	2026-12-14
removed	0x24b260	vector_deleter constructors: their static-initialiser caller became the CPipe constructor	apache-proto-check-g3	2026-12-14
removed	0x3149d0	C2DWidePolyline CPnt2D constructor: inlined	apache-proto-check-g3	2026-12-14
removed	0x316120	data() of the font entry vector	apache-proto-check-g3	2026-12-14
removed	0x316130	C2DFont::GetEntry and GetIndex: the entry vector became a map	apache-proto-check-g3	2026-12-14
removed	0x316230	C2DFont::GetEntry and GetIndex: the entry vector became a map	apache-proto-check-g3	2026-12-14
removed	0x316300	~vector_imp<C2DFontEntry>: the font entry vector is gone	apache-proto-check-g3	2026-12-14
removed	0x316360	compressed_pair constructor of the font entry vector, which S2 no longer has	apache-proto-check-g3	2026-12-14
removed	0x316370	C2DFont::GetAssetLibs: C2DFont has no vtable in S2	apache-proto-check-g3	2026-12-14
removed	0x316420	font entry vector members (insert, swap, operator=, copy constructor, reserve)	apache-proto-check-g3	2026-12-14
removed	0x316860	font entry vector members (insert, swap, operator=, copy constructor, reserve)	apache-proto-check-g3	2026-12-14
removed	0x316880	font entry vector members (insert, swap, operator=, copy constructor, reserve)	apache-proto-check-g3	2026-12-14
removed	0x3168e0	font entry vector members (insert, swap, operator=, copy constructor, reserve)	apache-proto-check-g3	2026-12-14
removed	0x316940	font entry vector members (insert, swap, operator=, copy constructor, reserve)	apache-proto-check-g3	2026-12-14
removed	0x316ad0	~vector_deleter<C2DFontEntry>	apache-proto-check-g3	2026-12-14
removed	0x316b40	clear of vector_deleter<C2DFontEntry>	apache-proto-check-g3	2026-12-14
removed	0x3180e0	compressed_pair constructor of the C2DPoly vector: inlined	apache-proto-check-g3	2026-12-14
removed	0x318a30	first() of compressed_pair<allocator<C2DPoly>>: inlined into reserve	apache-proto-check-g3	2026-12-14
removed	0x318a40	swap of compressed_pair<allocator<C2DPoly>>: inlined into reserve	apache-proto-check-g3	2026-12-14
removed	0x319270	C2DString::Update: an empty body. S1 calls it on the button's string member (+32); S2's button functions make no call on that member	apache-proto-check-g3	2026-12-14
```

## New and removed

- **zTwoD.**
  - Of 59 new rows in the list, 53 are new and 6 are missed pairs (`SetTrans`, the three
    `FlipImage` functions, `reserve<C2DPoly>`, `MakePacket`).
  - Of 20 removed rows, 16 are removed and 4 are missed pairs (`FlipImage` x3, `MakePacket`).
  - Nine S1 functions of wrong pairs join the removed rows. Seven are the old font entry vector
    and `C2DFont::GetAssetLibs`; the other two are `GetString` and the empty `Update`.
  - The new rows are mostly the four new virtuals (base and per class), the font map, the text
    table and the new glyph packet builder. The removals are wrappers and accessors that the
    newer compiler inlines, the font entry vector, and `SetColor` of the message queue, whose
    only caller stopped calling it.
- **zRender.**
  - Of 34 new rows, 29 are new and 5 are missed pairs (0x27dfb0, 0x27ff70, 0x27ffc0, 0x280060,
    0x280120).
  - Of 13 removed rows, 8 are removed and 5 are missed pairs (0x248280, 0x249980, 0x24a220,
    0x249b60, 0x482fb0). Two partners (0x54bc10, the static initialiser, and 0x279760,
    `pop_back`) sit outside the lists.
  - The removals are container helpers inlined by the newer compiler, the deque internals of the
    old MSL, and `FIFO_Insert`, inlined into `RenderWorld`.

Names are given only where the role is plain, and each is marked as a guess.

## Still unsure

None in these lists. Outside them, for their checkers:

- S1 0x21b2b0 `~vector<CTexHandle>` and 0x21b220 `~vector<CTexPalette>`: their tool partners
  0x27fff0 and 0x357220 are not destructors. 0x27fff0 empties a texture-vector pair, and 0x357220
  destroys a whole packet buffer. By call place the temporaries' destructors inside 0x27fff0 are
  0x24b560 and 0x24b4f0.
- S2 0x38ed90 (exact with S1 0x17b5b0) is a setter of another class; S1 0x17b5b0 is 0x22e3c0.
- S2 0x2f3230 continues S1 0x2b4ec0 `PickupAmmo(CZFTSWeapon*, ...)` (it calls `LastMessage`).
- The `C2DOrderItem` vtable (S2 0x557190) differs in 7 slots; `CWeaponSel`'s `Draw` slot holds the
  new 0x4d9560.

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 33 | 30 (the byte-identical template rows read by call place) | 3 (0x27fe90, 0x27fe80, 0x280970) |
| deviating | 122 | 111 | 11 (7 zTwoD, 4 zRender) |
| unsure | 12 | 1 (0x2806c0) | 11 |
| new | 93 list rows | 82 | 11 missed pairs |
| removed | 33 list rows | 24 | 9 missed pairs |

The line of 0.70 on the deviating pairs of these lists (every row below the line read):

| band | pairs | right | wrong |
|---|---|---|---|
| below 0.30 | 44 (zTwoD 34, zRender 10) | 38 | 6 (0x363930 0.020, 0x3618e0 0.061, 0x363580 0.147, 0x280980 0.174, 0x359e70 0.214, 0x27ffe0 0.222) |
| 0.30 to 0.50 | 26 (17, 9) | 26 | 0 |
| 0.50 to 0.70 | 23 (16, 7) | 18 | 5 (0x1d3160 0.5, 0x3f1b60 0.5, 0x27ff10 0.531, 0x280180 0.553, 0x359a80 0.571) |
| 0.70 and above | 29 (23, 6), 7 of them sampled | 29 | 0 |

The twelve unsure pairs are not on the line. Below 0.30: 1 wrong. From 0.30 to 0.50: 1 right,
6 wrong. From 0.50 to 0.70: 4 wrong.

- **Sample.** 30 sampled rows (15 per list), 2 wrong (0x280180 and 0x27ff10, both zRender
  container destructors).
- **Cross-check.** 167 committed pairs (zTwoD 120, zRender 47) were compared by callers, loaded
  addresses and ordered callees. 103 differences were looked at (17 with no agreement, 86
  partial). 25 pairs were wrong: 11 deviating, 11 unsure, 3 exact. One more exact pair outside the
  lists (0x38ed90) was wrong. The other differences are of four kinds:
  - callers or callees that are new in S2 (the text table, the glyph builder, the new per-frame
    render steps);
  - callees that the newer compiler inlines or puts out of line (list iterators, container
    resets, the CPipe constructor and member destructors);
  - vtable slots shifted by the four new C2D virtuals;
  - functions that moved files (`push_back` of `deque<unsigned>`, `CBBox8::Build`, the C2D base
    functions).

What misled it in game code:

- **Same-shaped container templates.** `CPipe` and its packet buffers hold vectors of `1`,
  `CTexHandle`, `CTexPalette` and `tag_DelayedNode`. S2 put the "clear, swap with an empty
  temporary, destroy" sequences out of line (0x27fff0, 0x27feb0, 0x356220) and inlined the inner
  swaps, so the clears, swaps, constructors and destructors no longer match S1's by shape. S2 has
  three or four byte-identical copies of the 8- and 20-byte bodies, so even exact pairs went to
  the wrong copy. The step of the sequence and the member offset decide these pairs.
- **A rebuilt class.** `C2DFont` swapped its entry vector for a map and lost its vtable. The tool
  paired the old vector helpers with new map helpers.
- **One-instruction and empty bodies.** The empty `C2DString::Update` went to a `C2DButton`
  setter through shared callers; `SetTrans` went to a byte-identical setter of another class.
- **Split and moved functions** stay new plus removed: `MakePacket` (now with a glyph builder),
  `BuildLightMapList` (in two halves), the static initialiser (with an out-of-line constructor)
  and `pop_back` (in another S2 file). The three `FlipImage` functions were missed although size,
  order and caller agree.
- **Below the line means recompiled.** 82 of the 93 below-line pairs were right, 38 of them below
  0.30 (`C2DPoly`'s constructor at 0.049). The pairs found through a vtable slot or callers held at
  any similarity; the wrong ones were all small container or font helpers.

## What changed between SOCOM 1 and SOCOM 2

- **zTwoD.** The C2D classes are the same family, but every C2D vtable has four new virtuals
  after `On` that set new flag bits (each shape class overrides them), and the flag byte moved.
  `C2DString` now takes text-table IDs and draws through a new glyph packet builder instead of
  one large `MakePacket`. `C2DFont` was rebuilt on a map and lost its vtable. The message queue
  gained a colour table; its `Add_Message` wrappers and accessors are inlined and `SetColor` lost
  its caller.
- **zRender.** `CPipe` keeps all its render functions. S2 adds:
  - light-map work split out of `BuildLightMapList`, and a light-map collector;
  - an alpha queue helper and RenderAtom's landmark and FOG tests;
  - a render-entry API used by the lens flare;
  - new per-frame effects called from `CCoreState::Tick`.

  `CPipe` is now built by its own constructor and its members are torn down out of line.
  `CPipe::Flush` now empties the global vector at 0x5bc3f0 itself. (Corrected 2026-12-14: an
  earlier wording said `CVisual::Flush`'s work moved here. `CVisual::Flush` survives as
  0x381880, still called from `CPipe::Flush`, and empties another vector, 0x5d8890; see
  `zVisual-zTexture-zEntity.md`.) The removals are container helpers
  inlined by the newer compiler, plus `FIFO_Insert`.

## Layout notes (for stage 3, shown plainly)

- C2D: the flag bits moved from byte +0x15 (on = bit 5) to byte +0x14 (on = bit 6). The new
  virtuals set bits 3, 1, 2 and 5 of +0x14. The four new vtable slots are +0x20 to +0x2c, so S1
  slot k is S2 slot k + 4 from `On` on.
- `C2DString`: the `Format` buffer fields +0x30/+0x34/+0x38 are now +0x2c/+0x30/+0x34, and the
  `SetTrans` field +0x60 is now +0x54.
- `C2DFont` in S2 is about 0x58 bytes, with a map at +0 and no vtable.
- `CPipe`: the DelayedNode vector moved from +1664 to +1652. S2 has a texture-list member at
  +1592, a list at +1604, a CTexHandle/CTexPalette vector pair at +1616/+1628 and a member at
  +1672.
- Packet buffers (both sides): `vector<1>` at +28, the CTexHandle vector at +40, the CTexPalette
  vector at +52.
