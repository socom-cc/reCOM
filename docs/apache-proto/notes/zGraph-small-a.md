# Stage 2: six small game modules, zGraph to zConsole (2026-12-15)

Lists `gamez/zGraph`, `gamez/zSoftImage`, `gamez/zValve`, `gamez/zVideo`, `gamez/zMPEG` and
`gamez/zConsole`, each unsplit (list a), made with
`python tools/release/compare.py --lane apache-proto --lists gamez/<module>`. The pairing is the
lane's map (`compare.py --lane apache-proto`, see `comparison-start.md`). Checked at HEAD 7e9b521c
by `apache-proto-check-g28`, who did not write the tool. Rows as the map has them:

| module | exact | deviating | unsure | new | removed | list a |
|---|---|---|---|---|---|---|
| zGraph | 9 | 31 (2 `weak`; 27 in the list) | 1 | 40 (4 unplaced rows placed in the list) | 12 | 80 uncertain, 15 sampled of 29 |
| zSoftImage | 0 | 15 (13 in the list) | 4 | 10 | 14 | 41 uncertain, 15 sampled of 15 |
| zValve | 3 | 29 (2 `weak`; 21 in the list) | 1 | 11 | 1 | 34 uncertain, 15 sampled of 27 |
| zVideo | 7 | 17 (14 in the list) | 2 | 10 | 2 | 28 uncertain, 15 sampled of 17 |
| zMPEG | 8 | 30 (1 `weak`; 16 in the list) | 0 | 1 | 2 | 19 uncertain, 15 sampled of 29 |
| zConsole | 14 | 23 (13 in the list) | 0 | 3 | 1 | 18 uncertain (one exact row among them), 15 sampled of 23 |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. Both
executables were decoded with `tools/release/`, with scratch scripts in `build/apache-proto/check-g28/`:

- callers and loaded code addresses come from a scan of both images (`jal`/`j`, `lui` pairs, data
  words);
- call lists were compared through the map: for each pair, every paired caller's two call lists
  were aligned with the pair masked, to see whether SOCOM 1's call falls on the same call place;
- vtables were read slot by slot, with RTTI names;
- the static initialisers' registered (object, destructor) pairs and their .bss blocks were traced;
- file-name strings (`__FILE__` arguments of the allocator and assert calls) were followed to
  their loaders.

Ghidra was not needed. Every committed pair of the six modules was cross-checked, not only the
sample.

## The 0.70 line

The deviating pairs of the lists, every one checked (call places, calls, vtable slots,
registrations, file-name strings), and the pairs at 0.70 and above:

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 34 | 32 | 2 (0x217dd0 at 0.237, a split-out handler adder paired with `FindHandler`; 0x351ac0 at 0.136, `weak`, a split-out pool release paired with `FlushNames`) |
| 0.30 to 0.50 | 43 | 43 | 0 |
| 0.50 to 0.70 | 27 | 25 | 2 (0x245310 at 0.571 and 0x245460 at 0.600, one-instruction `zGraph` helpers paired one role off) |
| 0.70 and above, sampled | 25 | 25 | 0 |
| 0.70 and above, all (cross-check) | 41 | 41 | 0 |

By module (pairs / confirmed):

| module | below 0.30 | 0.30 to 0.50 | 0.50 to 0.70 | 0.70 and above, sampled | 0.70 and above, all |
|---|---|---|---|---|---|
| zGraph | 13 / 13 | 12 / 12 | 2 / 0 | 1 / 1 | 4 / 4 |
| zSoftImage | 4 / 4 | 8 / 8 | 1 / 1 | 2 / 2 | 2 / 2 |
| zValve | 10 / 9 | 7 / 7 | 4 / 4 | 5 / 5 | 8 / 8 |
| zVideo | 2 / 2 | 7 / 7 | 5 / 5 | 3 / 3 | 3 / 3 |
| zMPEG | 2 / 2 | 4 / 4 | 10 / 10 | 8 / 8 | 14 / 14 |
| zConsole | 3 / 2 | 5 / 5 | 5 / 5 | 6 / 6 | 10 / 10 |

Low similarity measured the newer compiler and library, not identity. The lowest right pairs are
`CGraph::Destroy` at 0.014 (now a jump into the deleting destructor; its four callers agree) and
`CZSIObject::Read(unsigned char*, ...)` at 0.046. Two of the four wrong pairs are split-out code
paired with the function it left; the other two are `zGraph` one-instruction helpers, where the
tool paired by position among same-shaped stubs.

The tool's other errors:

- `unsure`: 8 rows, 2 wrong (0x206060, 0x245480).
- `exact`: 0x245540 is wrong (same two instructions, another role).
- `new` and `removed`: 4 missed pairs (0x217f70, 0x351500, 0x351a60, 0x245ae0).

## zGraph

- **Typed lists with per-type helpers.** SOCOM 1's `BuildTree`, `FindNode` and `CGTree::Destroy`
  used the shared `__list_deleter<const void*>` helpers and inlined the rest. SOCOM 2 calls one
  set of out-of-line iterator helpers per list (default constructor, `begin`, `end`, `!=`,
  `++`, dereference, assignment, copy):
  - the CGQueueAtom queue: 0x245320, 0x245400..0x245490;
  - the graph's node list (+4): 0x245550..0x2455f0;
  - the graph's edge list (+0x10): 0x2454a0..0x245540;
  - `CGTree::FindNode`'s child list: 0x2457b0..0x245870 (0x2457b0 and 0x2457d0 are also called by
    `CGTree::Destroy` and 0x3220e0);
  - `CGTree::Destroy`: 0x245aa0, 0x245ab0, 0x245ac0.
- **The queue.** `CGQueueAtom` is 8 bytes (node, cost). 0x245310 is its `(CGNode*, float)`
  constructor (SOCOM 1 built it inline). `BuildTree` now inserts through two wrappers (0x2452e0, a
  sorted insert before an iterator; 0x245330, an append) and removes through `remove` 0x2453c0,
  which calls the `remove_if<binder2nd<equal_to<CGQueueAtom>>>` core 0x245ae0 (SOCOM 1 0x214840).
  It no longer copies the cheapest atom. `CGQueue::find` 0x245370 and `insert` 0x245ca0 inline the
  `compressed_pair` accessors.
- **One role off.** The tool paired three one-instruction queue helpers with the wrong SOCOM 1
  stubs:
  - 0x245310, the atom constructor, with the iterator constructor 0x214170;
  - 0x245460, an iterator copy, with the atom copy constructor 0x214210;
  - 0x245480, an iterator default constructor, with `tail()` 0x214230.

  The exact pair 0x245540 / 0x214240 (`compressed_pair second()`) is the same: 0x245540 is the edge
  iterator's default constructor. All four SOCOM 1 stubs are inlined in SOCOM 2.
- **CGTree::Destroy** inlines `transform` and `_release_tree` and calls itself (0x245938). At
  `~CGTree`'s place it calls 0x1b13c0, a `list<const void*>` deleting destructor that 18
  destructors share; `~CGTree` has no copy of its own.
- **CGraph::Destroy** is `delete graph`: `j ~CGraph` with flag 1. **CGNode** lost its name:
  `SetName` is gone and `~CGNode` frees no string.
- **BuildTree's node loop** resets each node through 0x2455a0 (+0x18 = 0, +0x1c = -10000000.0).
  Its edge loop keeps the low 28 bits of edge word +0x18 (0x245500, 0x2454f0).

All 27 deviating pairs of the list except 0x245310 and 0x245460 are right; the graph, node, route
and edge functions keep their order and callers. The unsure 0x245480 is new. Of the 12 removed
rows, 11 are inlined library code or `SetName`; 0x214840 pairs with the unplaced 0x245ae0.

## zSoftImage

- **The script archive moved to zBone.** SOCOM 1's `CScriptArchive::Fetch`, `ReadIt`, `Share`,
  `Load`, the `CZSIScript(const char*)` constructor and the global commons vector (with its
  `List` destructor and `__sinit_si_script.cpp`) are gone. `CScriptArchive::LoadAll` is inlined
  into `zBoneLoadAll` 0x205570, which passes `CreateAndReadIt` 0x207560 to `FetchAll` as SOCOM 1
  passed 0x1e0090. Lookups by name go through zBone's 0x205410.
- **`CZSIScript` lost its time setters.** `SetTimeScale` (vtable +0x14 is now 0), `SetFrameRate`
  and `SetLoopTime` are removed; `~CZSIScript` only deletes.
- **New script-common teardown.** 0x207080 (cites `si_script.cpp`, line 606) frees a common record
  through the helpers 0x207180, 0x2071f0, 0x207230, 0x207240 and the already settled 0x207b30. It
  is called from `~CScriptArchive` through zBone's 0x205bb0.
- **New key-table queries**: 0x206750 (for `CZBodyAnim::Setup`), 0x206870 (for the new 0x2b4c10)
  and 0x207710 (for the zBone motion reader 0x2044a0).
- **0x206060 is not `vector_pod<unsigned>::data() const`.** It returns the address of the global
  0x563270, for `AnimSetup`, `AnimSet::Load`, 0x318b30 and 0x318c30. 0x206070 sets the gp object
  (gp-0x68e8) that `CZSIScript::Read` searches through 0x205410. Both sit between zBone's 0x206050
  and the si_object code.

The four position and rotation getters pair by `AnimPush`'s call order (`PosRaw`, `PosFast`,
`RotRaw`, `RotFast` on both sides), which settles the two unsure `GetPos` rows.
`CreateAndReadIt` (unsure) is right by its `FetchAll` argument place.

## zValve

- **`CValve::Uninit` now works.** SOCOM 1's 0x30de90 was empty (`jr ra`); SOCOM 2's 0x351500 runs
  `remove_if`, `erase` and `FlushNames`. Its sole caller is `StopEngine` at the same place (between
  `~CSealAnim` and `CSnd::Uninit`), and it sits after `Open` in both files. The tool had it new and
  SOCOM 1's removed.
- **`FlushNames` is 0x351a60**, not 0x351ac0: the same count of entries with bit 0 of byte +7 and
  the +0x14 to +0x18 copy when its argument is set. Callers `Close`, `Reset`, `Uninit` and 0x351ac0.
  0x351ac0 is the pool release block split out of `~CValvePool`.
- **`Close` and `Reset`** are twins (0.076 each) told apart by their callers: `CMission::Close` and
  `ReOpen_Unload1` call `Close`; `ReOpen_Load` and `CCoreState::UnInit` call `Reset`, as in
  SOCOM 1.
- **Two new zAnim commands.** `RegisterCommands` 0x353b30 registers "VALVE" with `CmdParseCmp` and
  `CmdTickCmp` as before, plus VBIT (parse 0x352910, tick 0x352900) and VWATCH (parse 0x352770,
  tick 0x3526d0). It is now called by `HUDRegisterCommands`, not `CMission::Init`.
- **Split and out-of-line code**: `remove_if`'s iterator helpers 0x351ca0, 0x351d60, 0x351d70,
  0x351d90; `Serialize`'s per-valve "NAME"/"VAL" writer 0x352130.
- **The unsure `~CValveList` 0x351fa0** is right: `__sinit_valve_list.cpp` registers it for the
  list 0x5c76b8, as SOCOM 1's registers 0x30e930 for 0x5271a8.

## zVideo

- **`zvid_KickPacket` 0x36f4a0** (unsure) is right: the same body plus a fourth argument that
  copies the packet to the scratchpad (`CSPR::Copy`). It has 7 callers now; `ApplyBrightness`,
  `zvid_MpegReset` and the new 0x36ed60 kick through it.
- **`zvid_MpegReset` 0x36e970** (unsure) is right: its call place in `zVid_Swap`, the same first
  path (packet 0x50b980, 17 quadwords, the 96/0 store, `FlushCache`) and a branch for a new mode.
  0x36ed60 repeats that first path for `RebootIOP` and `OnCloseAndSwitch`.
- **`zVid_ZTestOn` / `zVid_ZTestOff` are removed**: `CCoreState::Tick` no longer calls them. It
  calls the new 0x36f210 (a fixed packet 0x50b880 through `zvid_KickPacket`) after `zVid_Swap`.
- **New GS packet code**: display offsets and rects for `CCinematicState::Init` (0x36ebd0,
  0x36ec70, with the vsync wait 0x36e810); packet writers for the render code 0x27fb30/0x27fb70
  (0x36ee20, 0x36eee0, 0x36ef00); a store-image path (0x36ef20 for 0x27b5a0, calling 0x36f8e0, a
  twin of `ReadGsMemory`).
- **The capture file.** SOCOM 2's `RestoreImage` cites "zvid_capture.cpp"; "zvid_draw.cpp", which
  SOCOM 1's cites, is not in SOCOM 2. See the open questions.
- `__sinit_zvid_init.cpp` (sampled) is right: its .bss block 0x5c7d90 lies just before zvid_init's
  data on both sides (SOCOM 1 0x529708).

## zMPEG

- **`audioDecCreate` 0x396840** (`weak`) is right. It is now called once, from `CMPEG::Init` through
  the new 0x3975e0, which sits after `uninitPssAudio` and fills the decoder 0x5daec0 (SOCOM 1:
  called from `startPss`).
- **Removed**: `CMPEG::SetMaxHeight` (`CCinematicState::Init` has no call and no store at its place)
  and `setFillImageTags` (`startPss` no longer calls it).
- `setLoadImageTagsYX` 0x397650 (0.210) is right: the same 572 bytes, its only caller at its place.
- `sendToIOP2area` 0x395fe0 (0.179): 24 of 24 calls in order.

The other pairs keep their places; the "not called" places in the cross-check are callers that
moved (`uninitPssAudio`, `loadImage`, `strFileRead`).

## zConsole

- **`FindHandler` is 0x217f70**, not 0x217dd0: the same walk comparing +4 with the id, the handler
  list now at +0x20 (was +0x18); callers 0x217dd0 and `RecvPacket`. The tool had it new.
- **0x217dd0 is new**: a handler adder split out of `OnConnect`. It calls `FindHandler`, then
  updates +8/+0xc or builds a 16-byte `CHandler`, and is called three times by `OnConnect`. The
  `CHandler` constructor 0x217d80 (exact, flagged caller-mismatch) is right: 0x217dd0 took its call.
- **Other split-out code**: 0x217e90 (lookup by name, out of `RecvPacket`), 0x219100 (`CAckList`
  clear, out of `~CAckList`).
- **Removed**: SOCOM 1's `basic_string::assign(const basic_string&, pos, n)` 0x1eeb60, the old
  library member. Its places hold the new `assign` 0x277140 or the replace core 0x18ca30, and the
  `CConsole` constructor no longer calls it.
- `__sinit_con_ps2.cpp` 0x54a7d0 registers `~CConsole` 0x2184a0 for the console 0x5636b8 built
  with "default console", as in SOCOM 1.

## Settled pairs

Every uncertain row of the six lists has its verdict and reason here, with the sampled rows at
0.70 and above. 0x207b30 (new) is already settled by `apache-proto-check-g4`; this check agrees and
leaves it out. A wrong pair is written as a `new` line for its SOCOM 2 side plus the line of the
real pair or a `removed` line.

```
release	prototype	basis	checker	date
0x243b30	0x212370	CGraph::FindEdge: its call place in plan_addleg agrees	apache-proto-check-g28	2026-12-15
0x243be0	0x212460	CGraph::GetNodeByNodeEx: 3 of 3 callers agree (plan_addleg, CAiMaps::CreateGraph, CAiMap::CreateGraph)	apache-proto-check-g28	2026-12-15
0x243c60	0x212510	CGraph::GetNodeByIndex: weak; its two call places in Read agree	apache-proto-check-g28	2026-12-15
0x243cc0	0x2125c0	CGraph::CreateEdge: 4 of 4 callers agree; CGNode::FindEdge, new, the CGEdge constructor and three inserts in order	apache-proto-check-g28	2026-12-15
0x243dc0	0x2126c0	CGraph::DeleteNode: its call place in RegisterPathPlan agrees; remove_if, CGEdge::Delete and erase in order	apache-proto-check-g28	2026-12-15
0x243f70	0x212850	CGraph::CreateNode: 4 of 4 callers agree; new, the CGNode constructor, insert	apache-proto-check-g28	2026-12-15
0x243fd0	0x2128c0	CGraph::~CGraph: its call place in Create(CFileIO&) agrees; CGraph::Destroy now jumps into it	apache-proto-check-g28	2026-12-15
0x2441c0	0x212ad0	CGraph::CGraph: its call place in Create(CFileIO&) agrees; two list constructors, free, strdup	apache-proto-check-g28	2026-12-15
0x244250	0x212b70	CGraph::Destroy: its four callers (CAiMaps::FreeTables, ~CAiMaps, CAiMap::DestroyGraph, CAiMap::CreateGraph) agree; now a jump into the deleting destructor with flag 1 where SOCOM 1 had the teardown inline	apache-proto-check-g28	2026-12-15
0x244260	0x212da0	CGraph::Create(const char*): 2 of 2 callers agree; new, two list constructors, free, strdup	apache-proto-check-g28	2026-12-15
0x244300	0x212e50	CGraph::Read: its call place in Create(CFileIO&) agrees; 8 of 8 calls in order	apache-proto-check-g28	2026-12-15
removed	0x213200	CGNode::SetName: CAiMap::CreateGraph has nothing at its place (between CreateNode and GetNodeByNodeEx); ~CGNode frees no name any more	apache-proto-check-g28	2026-12-15
0x244600	0x213100	CGNode::FindEdge: its call place in CreateEdge agrees	apache-proto-check-g28	2026-12-15
0x2446d0	0x213270	CGNode::~CGNode: CGNode vtable slot (0x553e28, SOCOM 1 0x489708); 5 of 5 vtable neighbours paired	apache-proto-check-g28	2026-12-15
0x2447a0	0x213330	CGNode::CGNode: sampled; its call place in CreateNode agrees	apache-proto-check-g28	2026-12-15
0x244840	0x2133d0	CGRoute::Append: its call place in BuildRoute (after Clear, before BuildTree) agrees	apache-proto-check-g28	2026-12-15
0x244880	0x213420	CGRoute::~CGRoute: 2 of 2 callers agree (plan_addleg, RegisterPathPlan)	apache-proto-check-g28	2026-12-15
0x2449c0	0x213540	CGEdge::Delete: its call place in DeleteNode agrees; two remove_if calls	apache-proto-check-g28	2026-12-15
removed	0x2138d0	list<CGTree*>::~list: BuildRoute no longer calls it, and its other caller _release_tree is inlined into CGTree::Destroy	apache-proto-check-g28	2026-12-15
0x244ab0	0x213610	CGraph::BuildRoute: 2 of 2 callers agree; Clear, Append, BuildTree, FindNode, Destroy, PostProcess in order	apache-proto-check-g28	2026-12-15
removed	0x213b80	__list_imp<const void*>::remove: inlined; PopulateTree calls remove_if 0x1b0bd0 itself	apache-proto-check-g28	2026-12-15
0x244c10	0x213960	CGraph::PopulateTree: its call place in BuildTree agrees	apache-proto-check-g28	2026-12-15
0x244d60	0x213bc0	CGraph::BuildTree: its call place in BuildRoute agrees; the queue constructor, insert, find, fabsf, PopulateTree and erase in order	apache-proto-check-g28	2026-12-15
0x2452e0	new	queue insert(iterator, const CGQueueAtom&) wrapper calling insert 0x245ca0; BuildTree's sorted insert	apache-proto-check-g28	2026-12-15
0x245310	new	CGQueueAtom::CGQueueAtom(CGNode*, float): stores the node at +0 and the cost at +4; BuildTree builds the atom with it before the sorted insert; the tool's pair with the queue iterator constructor 0x214170 is wrong	apache-proto-check-g28	2026-12-15
removed	0x214170	queue iterator constructor from a node: inlined; begin() 0x245470 and end() 0x245420 build their iterators themselves	apache-proto-check-g28	2026-12-15
0x245320	new	queue iterator copy (one word); caller BuildTree	apache-proto-check-g28	2026-12-15
0x245330	new	appends a (node, cost) atom to the queue through insert 0x245ca0; BuildTree's empty-queue path	apache-proto-check-g28	2026-12-15
0x245370	0x214180	CGQueue::find: its call place in BuildTree (after fabsf) agrees; the same walk comparing the node at +8, second() inlined	apache-proto-check-g28	2026-12-15
0x2453c0	new	queue remove(const CGQueueAtom&): binds the atom and calls the remove_if core 0x245ae0; stands at SOCOM 1's remove_if call place in BuildTree	apache-proto-check-g28	2026-12-15
0x2453f0	new	returns a CGQueueAtom's node (word +0); caller BuildTree	apache-proto-check-g28	2026-12-15
0x245400	new	queue iterator !=; caller BuildTree	apache-proto-check-g28	2026-12-15
0x245420	new	queue end() (list + 4); caller BuildTree	apache-proto-check-g28	2026-12-15
0x245430	new	queue iterator dereference (node + 8); caller BuildTree	apache-proto-check-g28	2026-12-15
0x245440	new	queue iterator post-increment; caller BuildTree	apache-proto-check-g28	2026-12-15
0x245460	new	queue iterator copy (one word) in BuildTree's cheapest-atom search; the tool's pair with the CGQueueAtom copy constructor 0x214210 (two words) is wrong	apache-proto-check-g28	2026-12-15
removed	0x214210	CGQueueAtom copy constructor: BuildTree no longer copies the cheapest atom; it passes a reference to remove 0x2453c0	apache-proto-check-g28	2026-12-15
0x245470	new	queue begin() (word +8); caller BuildTree	apache-proto-check-g28	2026-12-15
0x245480	new	queue iterator default constructor (returns this); BuildTree calls it on fresh iterators before assigning them; the tool's unsure pair with tail() 0x214230 is wrong	apache-proto-check-g28	2026-12-15
removed	0x214230	__list_deleter<CGQueueAtom>::tail: inlined; end() 0x245420, find and the remove_if core compute list + 4 themselves	apache-proto-check-g28	2026-12-15
0x245490	new	queue empty() (size word is 0); caller BuildTree	apache-proto-check-g28	2026-12-15
0x2454a0	new	edge-list iterator !=; BuildTree's edge loop	apache-proto-check-g28	2026-12-15
0x2454c0	new	edge-list end(); BuildTree's edge loop	apache-proto-check-g28	2026-12-15
0x2454d0	new	edge-list iterator post-increment; BuildTree's edge loop	apache-proto-check-g28	2026-12-15
0x2454f0	new	sets edge word +0x18 (BuildTree keeps its low 28 bits)	apache-proto-check-g28	2026-12-15
0x245500	new	reads edge word +0x18; BuildTree's edge loop	apache-proto-check-g28	2026-12-15
0x245510	new	edge-list iterator dereference (node + 8); BuildTree's edge loop	apache-proto-check-g28	2026-12-15
0x245520	new	edge-list iterator assignment; BuildTree's edge loop	apache-proto-check-g28	2026-12-15
0x245530	new	edge-list begin(); BuildTree's edge loop	apache-proto-check-g28	2026-12-15
0x245540	new	edge-list iterator default constructor (returns this), called once in BuildTree's edge loop before begin() is assigned; the tool's exact pair with compressed_pair second() 0x214240 rests on the same two instructions only	apache-proto-check-g28	2026-12-15
removed	0x214240	compressed_pair_imp second() of the queue: inlined into find 0x245370, the remove_if core 0x245ae0 and BuildTree	apache-proto-check-g28	2026-12-15
removed	0x214250	~__list_deleter<CGQueueAtom>: inlined; BuildTree calls erase 0x245be0 at its place	apache-proto-check-g28	2026-12-15
0x245550	new	node-list iterator !=; BuildTree's node loop	apache-proto-check-g28	2026-12-15
0x245570	new	node-list end(); BuildTree's node loop	apache-proto-check-g28	2026-12-15
0x245580	new	node-list iterator post-increment; BuildTree's node loop	apache-proto-check-g28	2026-12-15
0x2455a0	new	resets a CGNode (+0x18 = 0, +0x1c = the float of its argument; BuildTree passes -10000000)	apache-proto-check-g28	2026-12-15
0x2455c0	new	node-list iterator dereference (node + 8); BuildTree's node loop	apache-proto-check-g28	2026-12-15
0x2455d0	new	node-list iterator assignment; BuildTree's node loop	apache-proto-check-g28	2026-12-15
0x2455e0	new	node-list begin(); BuildTree's node loop	apache-proto-check-g28	2026-12-15
0x2455f0	new	node-list iterator default constructor (returns this); BuildTree's node loop	apache-proto-check-g28	2026-12-15
removed	0x214400	CGTree::RemoveChild: inlined; PopulateTree calls remove_if 0x1b0bd0 itself and BuildTree no longer calls it	apache-proto-check-g28	2026-12-15
removed	0x214450	CGTree::~CGTree: its place in CGTree::Destroy now calls 0x1b13c0, a list<const void*> deleting destructor that 18 destructors share	apache-proto-check-g28	2026-12-15
0x245600	0x2142c0	CGTree::FindNode: its call place in BuildRoute agrees	apache-proto-check-g28	2026-12-15
0x2457b0	new	list iterator !=; callers FindNode, CGTree::Destroy and 0x3220e0	apache-proto-check-g28	2026-12-15
0x2457d0	new	list iterator pre-increment; callers FindNode, CGTree::Destroy and 0x3220e0	apache-proto-check-g28	2026-12-15
0x2457f0	new	list iterator copy; caller FindNode	apache-proto-check-g28	2026-12-15
0x245800	new	list iterator !=; caller FindNode	apache-proto-check-g28	2026-12-15
0x245820	new	list end(); caller FindNode	apache-proto-check-g28	2026-12-15
0x245830	new	list iterator post-increment; caller FindNode	apache-proto-check-g28	2026-12-15
0x245850	new	list iterator dereference (node + 8); caller FindNode	apache-proto-check-g28	2026-12-15
0x245860	new	list begin(); caller FindNode	apache-proto-check-g28	2026-12-15
0x245870	new	list iterator copy; caller FindNode	apache-proto-check-g28	2026-12-15
removed	0x214680	transform<list<CGTree*>::iterator, ..., CGTree* (*)(CGTree*)>: inlined; CGTree::Destroy walks the children itself	apache-proto-check-g28	2026-12-15
removed	0x214730	_release_tree: inlined into CGTree::Destroy, which now calls itself (0x245938)	apache-proto-check-g28	2026-12-15
0x245880	0x2144f0	CGTree::Destroy: its call place in BuildRoute agrees; transform and _release_tree inlined	apache-proto-check-g28	2026-12-15
0x245aa0	new	list iterator dereference (node + 8); caller CGTree::Destroy; owner guess graph_tree.cpp	apache-proto-check-g28	2026-12-15
0x245ab0	new	list iterator constructor from a node; caller CGTree::Destroy; owner guess graph_tree.cpp	apache-proto-check-g28	2026-12-15
0x245ac0	new	list iterator constructor from a node (a second copy); caller CGTree::Destroy; owner guess graph_tree.cpp	apache-proto-check-g28	2026-12-15
0x245ae0	0x214840	remove_if<binder2nd<equal_to<CGQueueAtom>>>: missed pair; the same walk comparing the node word at +8 with the bound atom's node and erasing the equal run, erase now inlined; reached through BuildTree's remove 0x2453c0 at SOCOM 1's call place; owner guess graph_tree.cpp	apache-proto-check-g28	2026-12-15
removed	0x214b20	compressed_pair_imp first() of the queue node: inlined into insert 0x245ca0	apache-proto-check-g28	2026-12-15
removed	0x214b30	compressed_pair_imp second() of the queue node allocator: inlined into insert 0x245ca0	apache-proto-check-g28	2026-12-15
removed	0x214b40	compressed_pair_imp constructor of the queue node: inlined into insert 0x245ca0	apache-proto-check-g28	2026-12-15
0x245ca0	0x2149d0	__list_deleter<CGQueueAtom>::insert: the same 16-byte node and "Memory allocation failure" path; callers BuildTree and its wrappers 0x2452e0 and 0x245330	apache-proto-check-g28	2026-12-15
0x245dd0	0x214b70	CGTreePool::~CGTreePool: registered by __sinit_graph_tree.cpp for 0x58db80 (SOCOM 1 0x4ef4a0)	apache-proto-check-g28	2026-12-15
0x54b380	0x482700	__sinit_graph_tree.cpp: builds the pool's list at 0x58db80 and registers ~CGTreePool for it, as SOCOM 1 does for 0x4ef4a0	apache-proto-check-g28	2026-12-15
0x206060	new	returns the address of the global 0x563270; callers AnimSetup, AnimSet::Load, 0x318b30, 0x318c30; sits between zBone's 0x206050 and 0x206070; the tool's unsure pair with vector_pod<unsigned>::data() const is wrong	apache-proto-check-g28	2026-12-15
removed	0x1e0080	vector_pod<unsigned>::data() const: CZSIScript::Read's lookup now goes through zBone's 0x205410	apache-proto-check-g28	2026-12-15
0x206070	new	sets the gp object (gp-0x68e8) that CZSIScript::Read searches through 0x205410; caller AnimSetup	apache-proto-check-g28	2026-12-15
0x2060a0	0x1deeb0	CZSIObject::Read(unsigned char*, unsigned, const char*): its call place in ReadLIP after Initalize agrees	apache-proto-check-g28	2026-12-15
0x206190	0x1defe0	CZSIObject::GetRotFast: AnimPush calls PosRaw, PosFast, RotRaw, RotFast in the same order on both sides	apache-proto-check-g28	2026-12-15
0x206290	0x1df170	CZSIObject::GetRotRaw: the same AnimPush order; calls Slerp	apache-proto-check-g28	2026-12-15
0x2064f0	0x1df090	CZSIObject::GetPosFast: unsure, confirmed; the same AnimPush order (PosRaw, PosFast, RotRaw, RotFast)	apache-proto-check-g28	2026-12-15
0x2065c0	0x1df320	CZSIObject::GetPosRaw: unsure, confirmed; the same AnimPush order (PosRaw, PosFast, RotRaw, RotFast)	apache-proto-check-g28	2026-12-15
0x206750	new	CZSIObject position query on the key tables 0x563480/0x563490; caller CZBodyAnim::Setup	apache-proto-check-g28	2026-12-15
0x206870	new	small query on the key table 0x563490; caller the new 0x2b4c10	apache-proto-check-g28	2026-12-15
0x2068d0	0x1df3f0	CZSIObject::GetVelRaw: its call place in CZBodyAnimBlend::GetVelocity agrees	apache-proto-check-g28	2026-12-15
0x206ae0	0x1df540	CZSIObject::~CZSIObject: sampled; its call place agrees	apache-proto-check-g28	2026-12-15
0x206b30	0x1df590	CZSIObject::Read(CZSIScript*, CZAR&): its call place agrees; cites "si_object.cpp"	apache-proto-check-g28	2026-12-15
0x206d10	0x1df7c0	CZSIObject::Initalize: 2 call places agree	apache-proto-check-g28	2026-12-15
0x206d80	0x1df820	CZSIObject::CZSIObject: Read passes it with the destructor to __construct_new_array, as in SOCOM 1	apache-proto-check-g28	2026-12-15
removed	0x1df880	CZSIScript::SetTimeScale: its vtable slot +0x14 is gone (SOCOM 2's +0x14 is 0)	apache-proto-check-g28	2026-12-15
removed	0x1df9f0	CZSIScript::SetFrameRate: its caller CScriptArchive::Fetch is removed	apache-proto-check-g28	2026-12-15
removed	0x1dfa50	CZSIScript::SetLoopTime: its callers CopyValues and Update are removed	apache-proto-check-g28	2026-12-15
0x206e20	0x1df890	CZSIScript::ReadLIP: vtable slot +0x10 of CZSIScript 0x5539a0 and CZBodyAnim 0x5539c0	apache-proto-check-g28	2026-12-15
0x206f70	0x1dfa90	CZSIScript::GetObject: sampled; its call place agrees; 3 of 3 calls common	apache-proto-check-g28	2026-12-15
0x207080	new	deleting destructor of a script-common record: frees +0 (si_script.cpp line 606), clears the vector at +0x38 (0x207240, 0x207230, 0x2071f0, 0x207180), calls 0x207b30, decrements gp-0x68dc, deletes +0x40; caller zBone's 0x205bb0 (from ~CScriptArchive); guess ~CZSIScriptCommon	apache-proto-check-g28	2026-12-15
0x207180	new	vector deleter destructor (frees +8); caller 0x207080	apache-proto-check-g28	2026-12-15
0x2071f0	new	swaps three words (vector swap); caller 0x207080	apache-proto-check-g28	2026-12-15
0x207230	new	sets a vector's size to 0; caller 0x207080	apache-proto-check-g28	2026-12-15
0x207240	new	vector constructor (three zero words); caller 0x207080	apache-proto-check-g28	2026-12-15
removed	0x1dfd00	~__vector_imp<CZSIObject*>: ~CZSIScript now only deletes	apache-proto-check-g28	2026-12-15
0x207260	0x1dfba0	CZSIScript::~CZSIScript: vtable slot +8; its call place in ~CZBodyAnim agrees	apache-proto-check-g28	2026-12-15
0x2072d0	0x1dfd70	CZSIScript::Read(CZAR&, int): vtable slot +0xc; cites "si_script.cpp"	apache-proto-check-g28	2026-12-15
removed	0x1e0290	vector_pod<unsigned>::end() const: CreateAndReadIt's lookup now goes through zBone's 0x205410	apache-proto-check-g28	2026-12-15
removed	0x1e02b0	vector_pod<unsigned>::begin() const: CreateAndReadIt's lookup now goes through zBone's 0x205410	apache-proto-check-g28	2026-12-15
removed	0x1e02c0	CZSIScript::ReadIt: its caller CScriptArchive::Fetch is removed	apache-proto-check-g28	2026-12-15
removed	0x1e02f0	CZSIScript::Load: BodyAddAnim has nothing at its place	apache-proto-check-g28	2026-12-15
removed	0x1e0360	CZSIScript::Load(const char*, bool): BodyAddAnim has nothing at its place	apache-proto-check-g28	2026-12-15
removed	0x1e03d0	CZSIScript::Share: its callers, the Fetch functions, are removed or now call zrdr_read	apache-proto-check-g28	2026-12-15
removed	0x1e0480	CZSIScript::CZSIScript(const char*): its caller CScriptArchive::Fetch is removed	apache-proto-check-g28	2026-12-15
0x207560	0x1e0090	CZSIScript::CreateAndReadIt: unsure, confirmed; zBoneLoadAll 0x205570 passes it to FetchAll as SOCOM 1's CScriptArchive::LoadAll (inlined into zBoneLoadAll) passed 0x1e0090; stores the CZSIScript vtable; cites "si_script.cpp"	apache-proto-check-g28	2026-12-15
0x2076e0	0x1e0620	CZSIScript::CZSIScript(): its call place in BodyAddAnim agrees	apache-proto-check-g28	2026-12-15
0x207710	new	computes +0x14 from +0x10, +0x18 and the flag bits of byte +0x49; caller the zBone motion reader 0x2044a0	apache-proto-check-g28	2026-12-15
0x207cb0	0x1e0690	CZSIScriptCommon::CZSIScriptCommon: 2 of 2 callers agree (Read, CreateAndReadIt)	apache-proto-check-g28	2026-12-15
removed	0x1e07f0	CZSIScriptCommon::List::~List: the global commons vector 0x4b4430 is gone	apache-proto-check-g28	2026-12-15
0x20bcd0	0x1e0770	vector_pod<unsigned>::erase: 15 call places agree	apache-proto-check-g28	2026-12-15
removed	0x481c20	__sinit_si_object.cpp: its CSTable global 0x4b4400 is gone; no SOCOM 2 initialiser takes its place	apache-proto-check-g28	2026-12-15
removed	0x481c60	__sinit_si_script.cpp: it built the commons vector 0x4b4430, which is gone	apache-proto-check-g28	2026-12-15
0x350f60	0x30d680	CValve::DeleteCallbacks: its call place agrees; 2 of 5 calls common	apache-proto-check-g28	2026-12-15
0x351000	0x30d750	CValve::AddCallback: sampled; 2 call places agree; 2 of 2 calls common	apache-proto-check-g28	2026-12-15
0x351090	0x30d7e0	CValve::MakeCallbacks: 140 call places agree	apache-proto-check-g28	2026-12-15
0x351130	0x30d8a0	CValve::Parse: its call place agrees; 7 of 13 calls common	apache-proto-check-g28	2026-12-15
0x3512c0	0x30db30	CValve::Close: its callers CMission::Close and ReOpen_Unload1 are SOCOM 1 Close's (Close and Reset are twins told apart by callers)	apache-proto-check-g28	2026-12-15
0x351350	0x30dc50	CValve::Reset: its callers ReOpen_Load and CCoreState::UnInit are SOCOM 1 Reset's	apache-proto-check-g28	2026-12-15
0x3513e0	0x30dd70	CValve::Open: sampled; its call place agrees; 8 of 9 calls common	apache-proto-check-g28	2026-12-15
0x351500	0x30de90	CValve::Uninit: missed pair; its sole caller StopEngine at the same place on both sides (between ~CSealAnim and CSnd::Uninit); SOCOM 1's body was empty, SOCOM 2's runs remove_if, erase and FlushNames; after Open in both files	apache-proto-check-g28	2026-12-15
0x351590	0x30deb0	CValve::GetByName: 31 call places agree	apache-proto-check-g28	2026-12-15
0x351690	0x30dfc0	CValve::Create(const char*, VALVE_TYPE): 126 call places agree	apache-proto-check-g28	2026-12-15
0x351770	0x30e140	CValve::Create(const char*, unsigned, VALVE_TYPE): 38 call places agree	apache-proto-check-g28	2026-12-15
0x3518d0	0x30e3b0	CValvePool::Acquire: sampled; 2 call places agree; 8 of 8 calls common	apache-proto-check-g28	2026-12-15
0x351a60	0x30e530	CValvePool::FlushNames: missed pair; the same count of entries with bit 0 of byte +7 and the +0x14 to +0x18 copy when its argument is set, returning count != 0; callers Close, Reset, Uninit and 0x351ac0	apache-proto-check-g28	2026-12-15
0x351ac0	new	the pool release block split out of ~CValvePool (if +0xc: clear it, FlushNames(1), delete each valve, free +0x14, zero +0x10/+0x14/+0x18); the tool's weak pair with FlushNames is wrong	apache-proto-check-g28	2026-12-15
0x351ba0	0x30e600	remove_if<list<CValve*>::iterator, ...>: 2 call places agree	apache-proto-check-g28	2026-12-15
0x351ca0	new	list iterator copy; helper of remove_if 0x351ba0	apache-proto-check-g28	2026-12-15
0x351cb0	0x30e330	CValvePool::Release: its call place agrees; 3 of 3 calls common	apache-proto-check-g28	2026-12-15
0x351d60	new	list iterator dereference (+8); helper of remove_if 0x351ba0	apache-proto-check-g28	2026-12-15
0x351d70	new	list iterator !=; helper of remove_if 0x351ba0	apache-proto-check-g28	2026-12-15
0x351d90	new	list iterator pre-increment; helper of remove_if 0x351ba0	apache-proto-check-g28	2026-12-15
0x351db0	0x30e720	remove_copy_if<list<CValve*>::iterator, ...>: its call place agrees; 2 of 2 calls common	apache-proto-check-g28	2026-12-15
0x351f10	0x30e840	CValvePool::~CValvePool: registered by __sinit_valve_list.cpp for the pool 0x5c76e0, as in SOCOM 1	apache-proto-check-g28	2026-12-15
0x351fa0	0x30e930	CValveList::~CValveList: unsure, confirmed; __sinit_valve_list.cpp registers it for the list 0x5c76b8, as SOCOM 1's registers 0x30e930 for 0x5271a8	apache-proto-check-g28	2026-12-15
0x352000	0x30e9d0	CValveSaveManager::UnSerialize: vtable slot +0x10 (SOCOM 1 vtable 0x48a510)	apache-proto-check-g28	2026-12-15
0x3520e0	0x30eac0	CValveSaveManager::Serialize: vtable slot +0xc	apache-proto-check-g28	2026-12-15
0x352130	new	the per-valve "NAME"/"VAL" writer loop, split out of Serialize	apache-proto-check-g28	2026-12-15
0x352290	0x30ec60	CValve::SetName: sampled; its call place agrees; cites "valve_main.cpp"	apache-proto-check-g28	2026-12-15
0x352350	0x30ed20	CValve::AssignName: sampled; 2 call places agree; cites "valve_main.cpp"	apache-proto-check-g28	2026-12-15
0x3523f0	0x30edb0	CValve::~CValve: 2 call places agree; cites "valve_main.cpp"	apache-proto-check-g28	2026-12-15
0x352540	0x30ef00	CValve::CValve: 2 call places agree; 2 of 3 calls common; cites "valve_main.cpp"	apache-proto-check-g28	2026-12-15
0x3526d0	new	tick of the new zAnim command VWATCH; registered by RegisterCommands 0x353b30	apache-proto-check-g28	2026-12-15
0x352770	new	parse of VWATCH ("INPUT_VALVE"; cites "valve_main.cpp"); registered by RegisterCommands 0x353b30	apache-proto-check-g28	2026-12-15
0x352900	new	tick of the new zAnim command VBIT (calls VALVE_CMD_DATA::Compare); registered by RegisterCommands 0x353b30	apache-proto-check-g28	2026-12-15
0x352910	new	parse of VBIT ("get", "set", "clr"; cites "valve_main.cpp"); registered by RegisterCommands 0x353b30	apache-proto-check-g28	2026-12-15
0x352c80	0x30f010	CValve::CmdParseCmp: registered with "VALVE" on both sides; 23 of 23 calls common	apache-proto-check-g28	2026-12-15
0x3533d0	0x30f7c0	CValve::ParseOperator: 5 call places agree; 14 of 14 calls common	apache-proto-check-g28	2026-12-15
0x353690	0x30f960	VALVE_CMD_DATA::Compare: 2 call places agree; 8 of 8 calls common	apache-proto-check-g28	2026-12-15
0x353b30	0x30fc40	CValve::RegisterCommands: weak; registers "VALVE" with CmdParseCmp and CmdTickCmp on both sides, plus VBIT and VWATCH; its caller moved from CMission::Init to HUDRegisterCommands	apache-proto-check-g28	2026-12-15
0x36de00	0x31eb20	CVideo::ApplyBrightness: its call place after zSysFifoEnd agrees; now kicks its packet through zvid_KickPacket	apache-proto-check-g28	2026-12-15
0x36de40	0x31eb90	CVideo::Brightness: its call place in CBrightnessTuner::UpdateUIVar agrees	apache-proto-check-g28	2026-12-15
0x36df90	0x31ec80	CVideo::Clear: 5 call places agree	apache-proto-check-g28	2026-12-15
removed	0x31ed90	zVid_ZTestOn: CCoreState::Tick no longer calls it	apache-proto-check-g28	2026-12-15
removed	0x31edf0	zVid_ZTestOff: CCoreState::Tick no longer calls it	apache-proto-check-g28	2026-12-15
0x36e0f0	0x31ee50	zVid_Assert: sampled; 4 call places agree	apache-proto-check-g28	2026-12-15
0x36e180	0x31eed0	zVid_Swap: 8 call places agree; 11 of 18 calls common	apache-proto-check-g28	2026-12-15
0x36e700	0x31f480	SetDynamicLOD: its call place agrees	apache-proto-check-g28	2026-12-15
0x36e810	new	waits for vsync (sceGsSyncV, a second time when a field flag is set); callers playPss and CCinematicState::Init	apache-proto-check-g28	2026-12-15
0x36e8b0	0x31f570	zVid_Sync0: sampled; 7 call places agree	apache-proto-check-g28	2026-12-15
0x36e920	0x31f5e0	zVid_ClearColor: its call place in RenderWorld after SetGSReg agrees	apache-proto-check-g28	2026-12-15
0x36e970	0x31f730	zvid_MpegReset: unsure, confirmed; its call place in zVid_Swap; the same first path (packet 0x50b980, 17 quadwords, the 96/0 store, FlushCache), now through zvid_KickPacket, plus a branch for a new mode	apache-proto-check-g28	2026-12-15
0x36ebd0	new	writes display offsets from a rect (640/448 minus, 0x6c00/0x7200) into packet words 0x50ba60/0x50ba80; caller CCinematicState::Init	apache-proto-check-g28	2026-12-15
0x36ec70	new	writes a rect into packet words 0x50ba50/0x50ba70; caller CCinematicState::Init	apache-proto-check-g28	2026-12-15
0x36ed60	new	zvid_MpegReset's first path on its own (packet 0x50b980, 17 quadwords, zvid_KickPacket); callers RebootIOP and OnCloseAndSwitch, right after RestoreImage	apache-proto-check-g28	2026-12-15
0x36ee20	new	builds and kicks a packet at 0x50bb60; callers 0x27fb30 and 0x27fb70	apache-proto-check-g28	2026-12-15
0x36eee0	new	stores a 64-bit value to the uncached packet word 0x50bc30; callers 0x27fb30 and 0x27fb70	apache-proto-check-g28	2026-12-15
0x36ef00	new	stores a zero-extended 32-bit value to packet word 0x50bc50; callers 0x27fb30 and 0x27fb70	apache-proto-check-g28	2026-12-15
0x36ef20	new	computes a GS rect from float constants and calls the store-image code 0x36f8e0; caller 0x27b5a0	apache-proto-check-g28	2026-12-15
0x36f050	0x31f8d0	zVid_Scissor: 10 call places agree	apache-proto-check-g28	2026-12-15
0x36f170	0x31f9b0	SetGSReg: its call place agrees; 2 of 2 calls common	apache-proto-check-g28	2026-12-15
0x36f210	new	kicks the fixed packet 0x50b880 (7 quadwords) through zvid_KickPacket; caller CCoreState::Tick, right after zVid_Swap	apache-proto-check-g28	2026-12-15
0x36f230	0x31fa40	zVid_Open: its call place agrees; 3 of 6 calls common	apache-proto-check-g28	2026-12-15
0x36f300	0x31fb20	zVid_Init: its call place agrees; 3 of 3 calls common	apache-proto-check-g28	2026-12-15
0x36f4a0	0x31f840	zvid_KickPacket: unsure, confirmed; the same body plus a fourth argument that copies the packet to the scratchpad (CSPR::Copy); its call place in zVid_Swap; 7 callers now	apache-proto-check-g28	2026-12-15
0x36f590	0x31fc50	zvid_SetVideoMode: 2 call places agree; 4 of 4 paired calls common	apache-proto-check-g28	2026-12-15
0x36f850	0x320360	CVideo::Fade: 4 call places agree	apache-proto-check-g28	2026-12-15
0x36f8e0	new	a GS-to-memory store like ReadGsMemory (DIntr, 0x350860, SetDefStoreImage, ExecStoreImage, 0x3507f0, EIntr; data 0x5c8104); caller 0x36ef20	apache-proto-check-g28	2026-12-15
0x36fa70	0x31ff50	CVideo::ReadGsMemory: its call place in CCinematicState::UnInit agrees	apache-proto-check-g28	2026-12-15
0x36fb40	0x3200b0	CVideo::RestoreImage: its call place in RebootIOP agrees; now cites "zvid_capture.cpp" (SOCOM 1's cites "zvid_draw.cpp")	apache-proto-check-g28	2026-12-15
0x54e8d0	0x485870	__sinit_zvid_init.cpp: sampled; its .bss block 0x5c7d90 lies just before zvid_init's data on both sides (SOCOM 1 0x529708); 6 of 6 calls common	apache-proto-check-g28	2026-12-15
removed	0x34fe80	CMPEG::SetMaxHeight: its only caller CCinematicState::Init has no call and no store at its place	apache-proto-check-g28	2026-12-15
0x3957f0	0x34fff0	CMPEG::End: 4 call places agree	apache-proto-check-g28	2026-12-15
0x395860	0x350110	CMPEG::IdleTick: 2 call places agree	apache-proto-check-g28	2026-12-15
0x395930	0x3501b0	CMPEG::Tick: 2 call places agree; 3 of 5 calls common	apache-proto-check-g28	2026-12-15
0x3959b0	0x350230	CMPEG::Run: its call places agree; 7 of 7 calls common	apache-proto-check-g28	2026-12-15
0x395ac0	0x350320	CMPEG::Uninit: its call place agrees	apache-proto-check-g28	2026-12-15
0x395bd0	0x3503f0	CMPEG::Init: 2 call places agree; 5 of 10 calls common	apache-proto-check-g28	2026-12-15
0x395fe0	0x3508c0	sendToIOP2area: 24 of 24 calls in order	apache-proto-check-g28	2026-12-15
0x396350	0x350c20	iopGetArea: sampled; its call place agrees	apache-proto-check-g28	2026-12-15
0x396430	0x350d00	audioDecSendToIOP: sampled; its call place agrees; 3 of 3 calls common	apache-proto-check-g28	2026-12-15
0x396610	0x350ed0	audioDecEndPut: sampled; its call place agrees	apache-proto-check-g28	2026-12-15
0x396810	0x3510c0	audioDecDelete: sampled; its call place agrees	apache-proto-check-g28	2026-12-15
0x396840	0x3510e0	audioDecCreate: weak; now called once, from CMPEG::Init through the new 0x3975e0 (SOCOM 1: from startPss); calls snd_InitMovieSound	apache-proto-check-g28	2026-12-15
0x3968e0	0x351150	fillBuff: its call place agrees	apache-proto-check-g28	2026-12-15
0x3969d0	0x351220	backgroundCallback: its call place agrees	apache-proto-check-g28	2026-12-15
0x396c70	0x351480	audioCallback: its call place agrees; 5 of 5 calls common	apache-proto-check-g28	2026-12-15
0x396d90	0x351560	videoCallback: its call place agrees; 3 of 3 calls common	apache-proto-check-g28	2026-12-15
0x396ed0	0x351680	playPss: its call place agrees; 7 of 11 calls common	apache-proto-check-g28	2026-12-15
0x3970a0	0x351920	stopPss: sampled; 3 call places agree; 3 of 3 calls common	apache-proto-check-g28	2026-12-15
0x397140	0x3519b0	tickPss: sampled; 2 call places agree; 11 of 12 calls common	apache-proto-check-g28	2026-12-15
0x397400	0x351c30	startPss: 2 call places agree; 13 of 16 calls common	apache-proto-check-g28	2026-12-15
0x3975e0	new	calls audioDecCreate on the decoder 0x5daec0 with its fields +0x18/+0x1c/+0x24 and clears a gp flag; caller CMPEG::Init; follows uninitPssAudio; guess name initPssAudio	apache-proto-check-g28	2026-12-15
removed	0x3520d0	setFillImageTags: startPss no longer calls it	apache-proto-check-g28	2026-12-15
0x397650	0x351e90	setLoadImageTagsYX: the same 572 bytes; its only caller (setLoadImageTags) at its place	apache-proto-check-g28	2026-12-15
0x397960	0x3521b0	strFileClose: sampled; its call place agrees; 3 of 3 calls common	apache-proto-check-g28	2026-12-15
0x3979c0	0x352200	strFileRewind: sampled; its call place agrees; 3 of 3 calls common	apache-proto-check-g28	2026-12-15
0x397a30	0x352270	strFileOpen: its call place agrees; 11 of 12 calls common	apache-proto-check-g28	2026-12-15
0x217d20	0x1ee010	CHandler::~CHandler: sampled; its call place agrees; 2 of 2 calls common	apache-proto-check-g28	2026-12-15
0x217d80	0x1ee070	CHandler::CHandler: exact; its only caller is the split-out handler adder 0x217dd0, which took the call from OnConnect	apache-proto-check-g28	2026-12-15
0x217dd0	new	adds or updates a console handler: FindHandler 0x217f70, then sets +8/+0xc or news a 16-byte CHandler, constructs it and inserts it into the list at +0x20; called three times by OnConnect, split out of it; guess name AddHandler; the tool's pair with FindHandler is wrong	apache-proto-check-g28	2026-12-15
0x217e90	new	finds a handler by name (strcmp over the handler list); split out of RecvPacket	apache-proto-check-g28	2026-12-15
0x217f70	0x1ee0c0	CConsole::FindHandler: missed pair; the same walk comparing +4 with the id (list now at +0x20, was +0x18); callers 0x217dd0 and RecvPacket	apache-proto-check-g28	2026-12-15
0x218000	0x1ee180	CConsole::OnConnect: CConsole vtable slot; registers "msg", "ping" and "error" with their handlers as SOCOM 1 does	apache-proto-check-g28	2026-12-15
0x2181d0	0x1ee480	CConsole::RecvPacket: its call place in Tick agrees; 18 of 20 calls common	apache-proto-check-g28	2026-12-15
0x2184a0	0x1ee940	CConsole::~CConsole: registered by __sinit_con_ps2.cpp; 5 of 5 vtable neighbours paired	apache-proto-check-g28	2026-12-15
0x2185c0	0x1eea50	CConsole::CConsole: its call place in __sinit_con_ps2.cpp agrees	apache-proto-check-g28	2026-12-15
removed	0x1eeb60	basic_string::assign(const basic_string&, size_type, size_type): the old library member; its places hold the new assign 0x277140 or the replace core 0x18ca30, and the CConsole constructor no longer calls it	apache-proto-check-g28	2026-12-15
0x218720	0x1eee50	CPacketMsg::~CPacketMsg: sampled; vtable slot; 5 of 5 vtable neighbours paired	apache-proto-check-g28	2026-12-15
0x2187c0	0x1eeef0	CPacket::Compare: the only call of CAckList::FindPacket on both sides	apache-proto-check-g28	2026-12-15
0x2188e0	0x1ef000	CPacket::~CPacket: sampled; vtable slot; its call place agrees	apache-proto-check-g28	2026-12-15
0x218960	0x1ef070	CPacket::CPacket: sampled; its call place agrees; 2 of 2 calls common	apache-proto-check-g28	2026-12-15
0x218b00	0x1ef210	CPacket::OnRecvPacket: its call place in Tick agrees; 8 of 8 calls common	apache-proto-check-g28	2026-12-15
0x218c90	0x1ef3d0	CConsole::Send: sampled; 2 call places agree; 6 of 6 calls common	apache-proto-check-g28	2026-12-15
0x218da0	0x1ef4d0	CConsole::Tick: its call place in CGame::Tick agrees; 3 of 3 calls common	apache-proto-check-g28	2026-12-15
0x218e80	0x1ef5b0	CConsole::Disconnect: its call place in ~CConsole agrees; sceDeci2Close	apache-proto-check-g28	2026-12-15
0x218ed0	0x1ef610	CConsole::Initalize: its call place in the constructor agrees; two memsets	apache-proto-check-g28	2026-12-15
0x218f60	0x1ef6a0	CConsole::CheckEvent: sampled; its call place agrees; 6 of 6 calls common	apache-proto-check-g28	2026-12-15
0x219050	0x1ef7a0	CAckList::FindPacket: its call place in RecvPacket agrees	apache-proto-check-g28	2026-12-15
0x219100	new	clears a CAckList: deletes each packet through vtable +8 with flag 1, nulls it, then erases every node; caller ~CAckList; guess name Clear	apache-proto-check-g28	2026-12-15
0x2191b0	0x1ef860	CAckList::~CAckList: its call place in ~CConsole agrees	apache-proto-check-g28	2026-12-15
0x54a7d0	0x481de0	__sinit_con_ps2.cpp: registers ~CConsole 0x2184a0 for the console 0x5636b8 built with "default console", as SOCOM 1 does	apache-proto-check-g28	2026-12-15
```

## Conflicts

None. No row above contradicts `docs/apache-proto/settled-pairs.tsv`. The settled 0x207b30 (new,
`apache-proto-check-g4`) agrees with this check. The settled row `0x27bc70 / 0x245ae0` names
SOCOM 1's 0x245ae0 (`CPipe::CAlpha::Add`), not SOCOM 2's 0x245ae0 above.

## Still unsure

- **One-instruction stubs.** The roles of the zGraph helpers (default constructor, copy,
  dereference) are read from how `BuildTree`, `FindNode` and `CGTree::Destroy` use them; bodies
  such as `jr ra; move v0,a0` fit several library members. 0x245540 is settled new by its use; if
  byte identity is preferred for such stubs, its exact pair with 0x214240 could stand instead.
- **0x245a80** (exact with `allocator<unsigned long>::allocator()` 0x3dff90, not a list row).
  `CGTree::Destroy` calls it twice on a child's list + 4 and reads +4 of the result, as a
  `compressed_pair` accessor would; the pair rests on its two instructions. Its other callers are
  `CSealCtrlAi::AnimSignal`, `UpdateStackFlags` and `CZObjectiveList::FreeList`.
- **0x36ed60 against 0x36e970.** Both run `zvid_MpegReset`'s first path. 0x36e970 keeps the name
  by its call place in `zVid_Swap`; 0x36ed60 serves `RebootIOP` and `OnCloseAndSwitch`.
- **Guessed names**: `AddHandler` 0x217dd0 and `Clear` 0x219100 (zConsole), `initPssAudio`
  0x3975e0 (zMPEG), `~CZSIScriptCommon` 0x207080 (zSoftImage), the pool release 0x351ac0 (zValve),
  and the meaning of the CGNode reset 0x2455a0 and of edge word +0x18.

## Open questions

1. **zVideo, the capture file.** SOCOM 2's `RestoreImage` cites "zvid_capture.cpp" and
   "zvid_draw.cpp" is gone. Should the block `Fade`..`RestoreImage` (0x36f850..0x36fcd0, with the
   new 0x36f8e0) be filed as `zvid_capture.cpp` instead of `zvid_draw.cpp`? The unplaced capture
   code after it (0x36fcd0, 0x36feb0, 0x3704e0, 0x370540, 0x3709b0) would go with it.
2. **zSoftImage, 0x206060 and 0x206070.** They lie at the start of the list's `si_script.cpp`
   range, between zBone's 0x206050 and the si_object code, and serve the anim and bone set-up
   (`AnimSetup`, `AnimSet::Load`, the 0x205410 lookup). I think they belong to `bone_init.cpp`.
3. **zGraph, the unplaced 0x245aa0, 0x245ab0, 0x245ac0, 0x245ae0.** Their only callers are
   `CGTree::Destroy` and `BuildTree`'s remove 0x2453c0, and they lie between `Destroy`'s helpers
   and the queue's `erase`/`insert`: `graph_tree.cpp`.
4. **0x245a80's file** (the hud-b note's open question 4). It lies inside the graph_tree code,
   between `CGTree::Destroy`'s helper 0x245a90 and 0x245aa0, and `Destroy` calls it twice. I think
   its single copy belongs to `graph_tree.cpp`.

## Hints for other checkers

- **zBone.** SOCOM 1's `CScriptArchive::LoadAll` 0x1de9d0 is inlined into `zBoneLoadAll` 0x205570,
  which passes `CreateAndReadIt` 0x207560 to `FetchAll`. 0x205bb0 (from `~CScriptArchive`) calls
  the new 0x207080. 0x206060 / 0x206070 are settled new here (see open question 2).
- **zRender.** 0x27fb30 and 0x27fb70 call the new zVideo packet writers 0x36ee20, 0x36eee0,
  0x36ef00; 0x27b5a0 calls 0x36ef20 (a GS rect, then the store-image code 0x36f8e0); 0x2812f0 calls
  the unplaced 0x36fcd0.
- **zVideo capture code.** The unplaced 0x36fcd0, 0x36feb0 (shares the data word 0x5c8104 with
  0x36f8e0), 0x3704e0, 0x370540 and 0x3709b0 look like the rest of `zvid_capture.cpp`.
- **Apps/FTS state code.** `CCinematicState::Init` calls the new 0x36e810, 0x36ebd0 and 0x36ec70
  and no longer calls `CMPEG::SetMaxHeight`. `CCoreState::Tick` calls the new 0x36f210 and no
  longer calls `zVid_ZTestOn`/`Off`. `StopEngine` calls `CValve::Uninit` 0x351500.
- **zAI.** 0x1b13c0 is not `~CGTree` alone: it is a `list<const void*>` deleting destructor that 18
  destructors call (`~CAiEventList`, `~CAiPathQueue`, `~CEntityList`, `~CValveList`, ...).
  0x2457b0 and 0x2457d0 (zGraph list helpers) are also called by 0x3220e0.
- **zCamera.** SOCOM 1's `basic_string::assign(const&, pos, n)` 0x1eeb60 is settled removed here;
  this agrees with the zCamera note's 0x277140.
- **HUD.** `HUDRegisterCommands` now calls `CValve::RegisterCommands` 0x353b30, which registers
  VBIT and VWATCH besides "VALVE".

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 41 (1 in the lists) | 40 | 1 (0x245540, a one-instruction stub paired with another role) |
| deviating | 145 (104 `below-line` in the lists, 41 at 0.70 and above) | 141 | 4 (0x217dd0, 0x351ac0, 0x245310, 0x245460) |
| unsure | 8 | 6 (0x2064f0, 0x2065c0, 0x207560, 0x351fa0, 0x36e970, 0x36f4a0) | 2 (0x206060, 0x245480) |
| new | 75 (4 unplaced rows the zGraph list placed) | 71 | 4 missed pairs (0x217f70 `FindHandler`, 0x351500 `CValve::Uninit`, 0x351a60 `FlushNames`, 0x245ae0 `remove_if<binder2nd<equal_to<CGQueueAtom>>>`) |
| removed | 32 | 30 | 2 missed pairs (0x30de90, 0x214840) |

- Sample: 25 sampled rows at 0.70 and above, all confirmed.
- Cross-check: every committed pair of the six modules was compared by vtable slots, call places
  and calls through the map. None at 0.70 or above differs.
- The wrong pairs follow the known faults: split-out code paired with the function it left
  (0x217dd0, 0x351ac0), and runs of one-instruction helpers paired by position (0x245310,
  0x245460, 0x245480, 0x245540). A missed pair sat next to each split. The static initialisers
  (`con_ps2`, `zvid_init`, `valve_list`, `graph_tree`) are all right.
