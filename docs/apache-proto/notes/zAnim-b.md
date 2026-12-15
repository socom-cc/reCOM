# Stage 2: the game module zAnim, list b (2026-12-14)

List `gamez/zAnim`, list b, made with
`python tools/release/compare.py --lane apache-proto --lists gamez/zAnim` (sheet with
`--sheet gamez/zAnim --list b`) at HEAD e78eaa5d. The pairing is the lane's map
(`compare.py --lane apache-proto`, see `comparison-start.md`). Checked by `apache-proto-check-g16`,
who did not write the tool. List b holds the owner files `zanim_menu.cpp` (its second part),
`anim.cpp`, `zanim_anim.cpp`, `anim_main.cpp` and `zanim_sequence.cpp`; list a is in `zAnim-a.md`.
Rows as the map has them for list b's owner ranges:

| list | exact | deviating | unsure | new | removed | list b |
|---|---|---|---|---|---|---|
| zAnim b | 51 (1 in the uncertain list) | 227 (130 `below-line` in the list, 6 of them weak) | 9 (8 in the list; 0x1ebb60 is list a's) | 63 | 55 | 257 uncertain, 15 sampled |

Words: "SOCOM 2" is the SOCOM 2 prototype (`s2_proto.elf`, the tool's "release") and "SOCOM 1" is the
SOCOM 1 release (`SCUS_971.34`, the tool's "prototype"). Rows give the SOCOM 2 address first. The
method is list a's, with copies of its scratch scripts in `build/apache-proto/check-g16/`:

- the UI command table and the `AddCmd` registrations joined by name on both sides (list a's
  `uitab.py` and `cmdtab.py`);
- call places: each paired caller's two call lists aligned with the pair masked;
- vtable slots with RTTI names; the static initialisers read in order, with the globals each
  registered destructor is given;
- globals, strings and the debug allocator's file and line arguments (`_malloc(size, "anim.cpp",
  line)`) for the rows without callers.

Ghidra was not needed. Every committed pair of list b's owner ranges (287) was cross-checked, not only
the sample.

## What changed between SOCOM 1 and SOCOM 2

- **`AnimSet` (anim.cpp) was rebuilt.** SOCOM 1 keeps two `vector_pod<unsigned short>` tables indexed
  by `AnimType` (ids at +0x40/+0x44, base animations at +0x4c/+0x50) and eight `CBlendable` pointers
  at +0x64..+0x80. SOCOM 2 keeps one vector of record pointers (+0x48/+0x4c; record +0 the id, +2 the
  base animation) and embeds the eight blendables at +0x60 (48 bytes each).
  - `AnimId` 0x318ea0 and `BaseAnim` 0x316ea0 read the records; most `BaseAnim` callers in
    `CZSealBody` now go through a new 84-byte wrapper 0x2b4ea0 (225 of the 304 SOCOM 1 call
    places).
  - `AnimSet` has an out-of-line constructor 0x31a140 and destructor 0x319ed0, given to
    `__construct_new_array` by `AnimSet::Load`. `Close` is gone: `CloseAll` 0x319e60 still walks the
    list, with an empty body.
  - `CZSealBody::ReadMotionRdr` is gone; `AnimSet::Load` reads motion.rdr and calls
    `AddBlendable(int, float, float)` itself.
  - The blendable helpers (`MaxTrans1`, `AddBlendable`, `Clear`) and the `unsigned short` vector
    helpers are inlined.
  - New anim-set code used by `CZSealBody` (0x318b30..0x318e30 and their workers
    0x31a2f0..0x31a990, one with `rand`), and a new 600-entry table 0x5bfba0 that
    `__sinit_anim.cpp` constructs.
- **Four anim.cpp functions moved and were missed.** `AddBlendable` 0x3155e0, `SetMaxMotion` 0x315a00
  and `DefineFPAnims` 0x315c40 stand before the anim.cpp range, in SOCOM 1's order, with no owner;
  `InitializeAnimNames` is 0x317200. The tool has all four SOCOM 1 sides removed.
- **`CZAnim` (zanim_anim.cpp).**
  - `ClearNodePtrs`, `ClearValvePtrs` and `CreateRootNode` are inlined.
  - New out-of-line pieces: 0x1ecf40 (sets the root node: clear the references, store the node,
    `GetNodes`, `CreateInstanceNode`), 0x1ec4c0 (stops the called animations, for `State`) and
    0x1ef8d0 (the health reset, for `Reset`).
  - `find_if` is inlined into the `CZAnimArgList` getters, and there is a new getter 0x1ee680 for
    node arguments (type 3).
  - `ActivateEx(int, ...)` is split into the varargs entry 0x1ef2f0 and a `va_list` worker 0x1ef350.
  - `~CZAnimEx` is inlined into `CZAnimExVector::Free` 0x1efec0.
  - `LoadSaveNodeStates`, `GetNodeRefName` and `HealthInit` went with the text loader.
- **`CZAnimMain` (anim_main.cpp).** The text loader's helpers are gone (`NewSeq`, `SeqAppendCmd`,
  `NewAnim`, both `GetCmdEntry`, `OpenFile`). `NewAnimSet` and `SplitName` are inlined. `Open` is
  now called by `HUDRegisterCommands` 0x224a60, not by `CMission::Init` (which calls
  `HUDRegisterCommands`).
- **The UI commands of zanim_menu.cpp.**
  - 17 new commands: GameHasSpectatorPassword, GameRejectsRank, ClanGameClosed,
    ClanGameSwapSides, CanJoinRoom, VCButton, HostLANGame, DoAllSelCharsHaveEquip1-3, CopyUIVar,
    UpdateSelItemValves, ChooseEquip1-3, ChooseSecondary, ChoosePrimary.
  - Two parse callbacks (0x1fac20 for SendChatText and SendMediusChat, 0x1fadd0 for CopyUIVar).
  - StoreSOP and SetSkbPurpose are dropped from the table.
  - The equipment choosing was rewritten into a recursive group of helpers (0x1fd3d0, 0x1fd640,
    0x1fd870) with a primary-weapon chooser 0x1fdd10 and a selection-valve update 0x1fc9b0.
    `ChooseEquipmentForCharacter` 0x1fd290 calls them.
  - SendChatText and SendMediusChat share the sender 0x1fc630 with two send callbacks.
  - The `CMenuStack` constructor 0x1fa7d0 is out of line.
  - The `vector_pod<unsigned>`, `__vector_imp<char*>`, `compressed_pair` and `EQUIP_ITEM` vector
    helpers are inlined, and so is `CWeaponListReader::Next`.
- **zanim_sequence.cpp** is unchanged in identity: its nine pairs are confirmed by call places.

## The 0.70 line

The deviating pairs of list b, every one checked (UI table entries, call places, calls, vtable
slots, static initialisers, globals):

| band | pairs | confirmed | wrong |
|---|---|---|---|
| below 0.30 | 22 | 22 | 0 |
| 0.30 to 0.50 | 51 | 50 | 1 (0x1efec0 at 0.372: `CZAnimExVector::Free`, not `~CZAnimEx`) |
| 0.50 to 0.70 | 57 | 56 | 1 (0x1ef350 at 0.565: the `va_list` worker; `ActivateEx` is 0x1ef2f0) |
| 0.70 and above, sampled | 5 | 5 | 0 |
| 0.70 and above, all (cross-check) | 92 | 92 | 0 |

128 of the 130 pairs below the line are right. The 15 sampled rows are 10 below-line rows of the
uncertain list (all confirmed) and 5 at 0.70 and above. Low similarity measured inlining and the
rebuilt `AnimSet`, not identity. The lowest right pairs are `CZAnimExVector::Reset` at 0.085
(`CZAnimEx::Reset` inlined) and `ChooseEquipmentForCharacter` at 0.104 (rewritten around the new
helpers).

Both wrong pairs sit beside a new SOCOM 2 function that took over part of the work: the tool paired
the inlined callee's name (`~CZAnimEx`) and the worker instead of the entry. The other errors are
outside the deviating class:

- `unsure`: 8 rows, 3 wrong. 0x1ecf40 and 0x1ee680 are new functions standing where SOCOM 1 called
  the function the tool names; 0x285680 is the `CCharacterWeap` assignment, not `swap`.
- `new`: 2 missed pairs in the list (`ActivateEx` 0x1ef2f0, `InitializeAnimNames` 0x317200) and
  3 unplaced ones outside it (0x3155e0, 0x315a00, 0x315c40).

## Checked rows

Every uncertain row of the list has its verdict and reason in [Settled pairs](#settled-pairs), in
list a's form: the UI table entry, "k of m SOCOM 1 call places agree", and the paired calls both
sides share. "Missed pair" marks a new row that pairs with a SOCOM 1 function. A wrong pair is
written as a `new` line for its SOCOM 2 side plus a `removed` line, or the line of the real pair,
for its SOCOM 1 side.

The sampled rows (15), all confirmed: 0x1e5ae0, 0x1e5dd0, 0x1e5ed0, 0x1e60d0, 0x1e9e20, 0x1ea310,
0x1eb450, 0x1ed180, 0x1ed750, 0x1effb0, 0x1f9310, 0x1f9390, 0x1fb130, 0x1fe360, 0x1fe9f0.

The block also settles rows outside the list that settle rows of this list:

- the missed pairs 0x3155e0, 0x315a00 and 0x315c40, whose SOCOM 1 sides are removed rows of the
  list;
- the SOCOM 1 sides of the wrong pairs: 0x1d04d0, 0x1cc500, 0x1d91c0.

Not repeated, because they are settled already: 0x20bc80, 0x20bca0 and 0x318ad0 (`settled-pairs.tsv`),
and SOCOM 1 0x1cbe20, the tool's partner of 0x1ecf40. List a's block pairs 0x1cbe20 with 0x1ebb60.

The cross-check (287 committed pairs, 0x1ebb60 among them) found:

- 240 agree by UI table entry or call place. Three of them are wrong (0x1ecf40, 0x1ee680 and
  0x285680). Each stands at the call place of a function SOCOM 2 inlines, which is why the tool took
  that name.
- 47 have no such evidence and were settled another way:
  - 19 by vtable slot and RTTI name: the `CZAnimArg` family, `CZAnimEx`, `zdb::CNodeEx`,
    `UIVarMixin`, `~C2DBitmap` and `C2D::SetCanHandleInput`. `C2D`'s vtable gained four slots after
    `On`, so that one is slot 17 in SOCOM 2 and slot 13 in SOCOM 1.
  - 14 by the static initialisers: the three `__sinit_` pairs and `__sinit_zanim_anim.cpp`; the six
    `__arraydtor$` registered in the same order; `~AnimSet::List` and `~CAnimAuxData::CList` by
    their globals; `~CMenuStack` and `CMenuHistory`'s constructor through the menu stack.
  - 2 by shared globals: the wildcard `Next` and `Init`.
  - 3 by equal bytes and position: `AnimSchedulerTick`, `SetPistolAnim` and `UILobbyEventHandler`.
  - 2 by body: `PistolFPAnim` and `RifleFPAnim`.
  - 5 through a moved caller:
    - `Open` (now called by `HUDRegisterCommands`);
    - `CZAnimArgList::GetCmd` (the same type constant; SOCOM 1's callers are removed);
    - `Inherit` (now through 0x318950);
    - `~__vector_deleter<basic_string>` (now called by the `AnimSet` destructor);
    - `~__vector_imp<char*>` 0x1f9bd0 (called by the `CSTable` code in both executables).
  - 2 wrong: 0x1efec0 and 0x1ef350.
- The five deviating pairs under 0.70 in these ranges that the list does not hold (0x1fa3a0,
  0x1fea70, 0x20bcd0, 0x20bdd0, 0x20be20; their SOCOM 1 sides lie in other files) all agree.
  0x1fa3a0 is the `C2D` slot above.

## Settled pairs

```
release	prototype	basis	checker	date	owner	flags
0x1e4ec0	0x1c34e0	ZAnimWildcardApply: 2 of 10 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e5010	0x1c3620	ZAnimWildcardNext: the same globals as SOCOM 1 (the two 32-byte buffers 0x5622f0/0x562310 = 0x4b3370/0x4b3390) and the same "%d" sprintf; its only caller is the new RIPPLE_NODE_GROUP tick 0x1e0720 (SOCOM 1's caller AnimLoadNameZRDR is removed); Apply, Next, Init in SOCOM 1's order	apache-proto-check-g16	2026-12-14		
0x1e5120	0x1c3720	ZAnimWildcardInit: the same five word pairs of the wildcard buffers (0x5622f0.. = 0x4b3370..), strlen and the same "%d" sprintf; only caller the new RIPPLE_NODE_GROUP tick 0x1e0720 (SOCOM 1's AnimLoadNameZRDR is removed)	apache-proto-check-g16	2026-12-14		
0x1e53e0	0x1c39b0	CZAnimNameIndexTable::AddName: 8 of 9 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e5870	0x1c3e00	CZAnimNameTable::Unload: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x1e5920	0x1c3ea0	CZAnimNameTable::AddName: 1 of 3 SOCOM 1 call places agree; 9 of 9 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e5ae0	0x1c4040	sampled; CZAnimNameTable::GetName: 1 of 3 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x1e5b20	0x1c4080	CZAnimMain::GetDirectionRelativeToNode: 3 of 3 SOCOM 1 call places agree; 4 of 6 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e5be0	0x1c4210	CZAnimMain::GetDatabaseNode: 1 of 2 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e5dd0	0x1c43f0	sampled; CZAnimMain::GetNodeSearchScope: 1 of 2 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e5ed0	0x1c44d0	sampled; CZAnimMain::SequenceRunning: 1 of 1 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e5fe0	0x1c45e0	CZAnimMain::SequenceExists: 1 of 1 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e60d0	0x1c46a0	sampled; CZAnimMain::ResumeSequence: 1 of 1 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e6670	0x1c4bb0	CZAnimMain::SeqRunning: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x1e66c0	0x1c4bf0	CZAnimMain::StateRunning: 7 of 7 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x1e6b20	0x1c5270	CZAnimMain::GetAnimSet: 32 of 38 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x1e6c00	0x1c5340	CZAnimMain::GetAnim: 55 of 61 SOCOM 1 call places agree; 4 of 7 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e6e50	0x1c56f0	CZAnimMain::GetAnimSetIndex: 5 of 7 SOCOM 1 call places agree; 3 of 7 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e72a0	0x1c5a50	CZAnimMain::AddCmd: 103 of 104 SOCOM 1 call places agree; 2 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e73f0	0x1c5c50	CZAnimMain::GetCmd: 2 of 3 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1e7b10	0x1c63a0	CZAnimMain::Open: the same body (Unload, four expf, InitCommands, NewAnimSet inlined); the call moved from CMission::Init into HUDRegisterCommands 0x224a60, which CMission::Init calls (CMission::Init 0x226160 has nothing at SOCOM 1's place)	apache-proto-check-g16	2026-12-14		
0x1e9e20	0x1c99b0	sampled; CZAnim::Unload: 1 of 2 SOCOM 1 call places agree; 8 of 9 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ea310	0x1c9e00	sampled; CZAnim::Copy: 2 of 2 SOCOM 1 call places agree; 32 of 34 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ea8a0	0x1ca860	CZAnim::LoadNodeNames: 3 of 28 SOCOM 1 call places agree; 14 of 14 paired calls common	apache-proto-check-g16	2026-12-14		
0x1eacd0	new	tail-calls CZAnim::LoadNodeNames 0x1ea8a0 (zrdr, name, 0, 0, a flag of the current animation 0x562158); callers CTRegion::Parse 0x305720 and the RESET_BODY_PARTS parse callback 0x2d5730	apache-proto-check-g16	2026-12-14		
0x1eacf0	0x1cac70	CZAnim::AddNewNodeRef: 4 of 5 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g16	2026-12-14		
0x1eaec0	0x1caec0	CZAnim::GetCallAnimRef: 4 of 4 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1eb310	0x1cb2f0	CZAnim::GetTexture: 2 of 2 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1eb450	0x1cb450	sampled; CZAnim::GetParticleSource: 1 of 1 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g16	2026-12-14		
0x1eb560	0x1cb570	CZAnim::GetValve: 2 of 3 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1eb740	new	ZAnimWildcardApply, GetAnimSet, then CZAnimNameIndexTable::AddName: an AddName through a wildcard; caller the new 0x22c9f0	apache-proto-check-g16	2026-12-14		
0x1eb8b0	0x1cb970	CZAnim::CreateInstanceNode: 2 of 7 SOCOM 1 call places agree; 9 of 9 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ebc50	0x1cbf30	CZAnim::GetNodes: 3 of 11 SOCOM 1 call places agree; 12 of 14 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ebe70	0x1cc0e0	CZAnim::GetNodeRef: 1 of 4 SOCOM 1 call places agree; 1 of 2 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ebf20	0x1cc140	CZAnim::GetNode: 57 of 64 SOCOM 1 call places agree; 11 of 12 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ec4c0	new	stops the running called animations (12-byte entries at +0x54, count +0x3b) with Running and Stop inlined; CZAnim::State 0x1eca60 calls it where SOCOM 1's State has the loop inline; proposed name CZAnim::StopCallAnims (guess)	apache-proto-check-g16	2026-12-14		guess
0x1eca60	0x1ccb30	CZAnim::State: 13 of 13 SOCOM 1 call places agree; 5 of 6 paired calls common	apache-proto-check-g16	2026-12-14		
0x1eceb0	0x1ccfb0	CZAnim::GetRootNode: 1 of 1 SOCOM 1 call places agree; 0 of 1 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ecf40	new	not CZAnim::SaveNodeStates (that is 0x1ebb60, list a): if the root index byte is unset returns 0, else clears the node references (ClearNodePtrs inlined), releases the instance at +0x3c through its vtable, stores the node as the root reference, then GetNodes and CreateInstanceNode, returns 1; FindClones, ParseNetworkPacketArgs, ActivateArgV and OnWeaponHit call it where SOCOM 1 inlines that sequence; proposed name CZAnim::SetRootNode(zdb::CNode*) (guess)	apache-proto-check-g16	2026-12-14		guess
0x1ed050	0x1cd000	CZAnim::Stop: 26 of 28 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ed180	0x1cd130	sampled; CZAnim::Resume: 5 of 5 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ed260	0x1cd200	CZAnim::Pause: 6 of 6 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ed340	0x1cd2d0	CZAnim::Running: 20 of 22 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ed3f0	0x1cd380	CZAnim::GetAvailable: 5 of 5 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ed610	0x1cd580	CZAnim::FindClones: 1 of 1 SOCOM 1 call places agree; 4 of 6 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ed750	0x1cd890	sampled; CZAnim::MakeClones: 1 of 1 SOCOM 1 call places agree; 1 of 2 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ed880	0x1cd9d0	CZAnim::RestartClones: 1 of 1 SOCOM 1 call places agree; 0 of 1 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ed8e0	0x1cdac0	CZAnim::Start: 1 of 1 SOCOM 1 call places agree; 4 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ed990	0x1cdc40	CZAnim::Reset: 1 of 1 SOCOM 1 call places agree; 3 of 4 paired calls common	apache-proto-check-g16	2026-12-14		
0x1edb40	0x1cdd40	CZAnim::Refresh: 9 of 11 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g16	2026-12-14		
0x1edea0	0x1ce1a0	~CZAnimArgList: slot 0 of the CZAnimArgList vtable (SOCOM 2 0x5538d8, SOCOM 1 0x489290) on both sides	apache-proto-check-g16	2026-12-14		
0x1ee020	0x1ce340	CZAnimArgList::ParseNetworkPacketArgs: 1 of 1 SOCOM 1 call places agree; 14 of 15 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ee310	0x1ce6b0	CZAnimArgList::AddNetworkPacketArgs: 1 of 1 SOCOM 1 call places agree; 7 of 7 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ee4c0	0x1ce880	CZAnimArgList::GetCmd(int): the same element type constant (1) and list walk as SOCOM 1; its SOCOM 1 callers taskFindParam and CTSpecial are removed; SOCOM 2's new CT* task callers call it directly	apache-proto-check-g16	2026-12-14		
0x1ee5a0	0x1ce9b0	CZAnimArgList::GetValve: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x1ee680	new	a new CZAnimArgList getter for element type 3 (node): bounds check 250, find_if inlined, returns the element +0xc; CZAnim::GetNode 0x1ebf20 calls it where SOCOM 1 calls find_if; the tool's pair with find_if 0x1cc500 is wrong; proposed name CZAnimArgList::GetNode(int) (guess)	apache-proto-check-g16	2026-12-14		guess
0x1ee770	0x1ceae0	CZAnimArgList::GetCharP: 41 of 44 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x1ee850	0x1cec10	CZAnimArgList::GetPnt3D: 23 of 23 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x1eebf0	0x1ceff0	CZAnimArgCharP::Copy: slot 1 of the CZAnimArgCharP vtable on both sides	apache-proto-check-g16	2026-12-14		
0x1eed00	0x1cf110	CZAnim::ActivateArgV: 2 of 2 SOCOM 1 call places agree; 30 of 32 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ef2f0	0x1cf870	CZAnim::ActivateEx(int, ...): the varargs entry (saves a1..t3, builds the va_list, calls 0x1ef350); ExecuteAction_CQBAttack calls it at SOCOM 1's place; missed pair (the tool gave this name to 0x1ef350)	apache-proto-check-g16	2026-12-14		
0x1ef350	new	the va_list worker of CZAnim::ActivateEx 0x1ef2f0 (its only caller), in SOCOM 1 inline in ActivateEx; builds the argument list (list_deleter constructor) and activates; the tool's pair with ActivateEx (0.565, position) is wrong; proposed name CZAnim::ActivateExV (guess)	apache-proto-check-g16	2026-12-14		guess
0x1ef4e0	0x1cfa80	CZAnim::Activate: 27 of 33 SOCOM 1 call places agree; 13 of 14 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ef7b0	0x1cfd40	CZAnimMain::NetworkReceive: 1 of 1 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g16	2026-12-14		
0x1ef8d0	new	20 bytes: resets the health object at CZAnim+0x30 (copies +8 to +4 and +0x10 to +0xc); caller CZAnim::Reset 0x1ed990, inline in SOCOM 1's Reset	apache-proto-check-g16	2026-12-14		
0x1ef920	0x1c9770	CZAnimEx::IsAlive: slot 2 of the CZAnimEx vtable (RTTI "CZAnimEx") on both sides	apache-proto-check-g16	2026-12-14		
0x1ef9c0	0x1cff10	CZAnimEx::OnWeaponHit: slot 0 of the CZAnimEx vtable on both sides; calls 0x1ecf40 where SOCOM 1 inlines it	apache-proto-check-g16	2026-12-14		
0x1efe10	0x1d0360	CZAnimExVector::Reset: the same element loop with CZAnimEx::Reset(0, 0) inlined (copies +0x18 to +0x14, +0x20 to +0x1c); only caller CZAnimSet::Reset on both sides	apache-proto-check-g16	2026-12-14		
0x1efec0	0x1d03e0	CZAnimExVector::Free (not ~CZAnimEx): per element it stores the CZAnimEx vtable 0x553960, calls SetNodeEx and deletes (~CZAnimEx inlined), then clears the size; CZAnimSet::Unload calls it where SOCOM 1 calls Free; missed pair	apache-proto-check-g16	2026-12-14		
0x1effb0	0x1d0460	sampled; CZAnimExVector::Add: 1 of 1 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f0010	0x1d0540	CZAnim::OnWeaponHitInit: 2 of 4 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f67e0	0x1d3730	UIInitializeOptions: UI command table entry "InitOptions" on both sides; 20 of 20 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f6b40	0x1d3a40	UISetStickPreset: UI command table entry "SetStickPreset" on both sides; 13 of 13 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f6d10	0x1d3ba0	UIStoreOptions: UI command table entry "StoreOptions" on both sides; 1 of 1 SOCOM 1 call places agree; 35 of 36 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f71d0	0x1d3f50	UISwitchProgressiveVideo: UI command table entry "SwitchProgressiveVideo" on both sides; 5 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f72b0	0x1d4020	UICheckVideoMode: UI command table entry "CheckVideoMode" on both sides; 5 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f76a0	0x1d43f0	UISetFilters: UI command table entry "SetFilters" on both sides; 25 of 25 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f7a30	0x1d4750	UIFlushMenuHistory: UI command table entry "FlushMenuHistory" on both sides; 2 of 3 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f7c30	0x1d49b0	UISetMenuState: UI command table entry "SetMenuState" on both sides; 6 of 6 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f7db0	0x1d4af0	UISendChatText: UI command table entry "SendChatText" on both sides	apache-proto-check-g16	2026-12-14		
0x1f7de0	new	send callback of SendChatText (passed to 0x1fc630): SendChat to a recipient, else SendChatMsg	apache-proto-check-g16	2026-12-14		
0x1f7e20	0x1d4b70	UICheckForcedLaunch: UI command table entry "CheckForcedLaunch" on both sides; 5 of 10 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f8240	0x1d4da0	UIForceMPLaunch: UI command table entry "ForceMPLaunch" on both sides; 5 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f8330	0x1d4e80	UIIsTerrorist: UI command table entry "IsTerrorist" on both sides	apache-proto-check-g16	2026-12-14		
0x1f83f0	0x1d4f30	UISendMediusChat: UI command table entry "SendMediusChat" on both sides	apache-proto-check-g16	2026-12-14		
0x1f8420	new	send callback of SendMediusChat (passed to 0x1fc630): tail call to CZOnlineLobby::SendChat	apache-proto-check-g16	2026-12-14		
0x1f84e0	new	UI command 0xab "GameHasSpectatorPassword" (name UIGameHasSpectatorPassword); tests the game's spectator password (0x447c40)	apache-proto-check-g16	2026-12-14		
0x1f8560	0x1d5310	UIGameHasPassword: UI command table entry "GameHasPassword" on both sides; 4 of 4 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f8610	new	UI command 0xc0 "GameRejectsRank" (name UIGameRejectsRank); asks the lobby whether the game rejects the rank (0x447ab0)	apache-proto-check-g16	2026-12-14		
0x1f8690	new	UI command 0x9c "ClanGameClosed" (name UIClanGameClosed); asks the lobby whether the clan game is closed (0x447b50)	apache-proto-check-g16	2026-12-14		
0x1f8710	new	UI command 0xb8 "ClanGameSwapSides" (name UIClanGameSwapSides); valve "mp_locked_game", CZOnlineLobby::ForceStatusReport, START/FINISH	apache-proto-check-g16	2026-12-14		
0x1f8860	new	UI command 0xb9 "CanJoinRoom" (name UICanJoinRoom); asks the lobby whether a room can be joined (0x433540)	apache-proto-check-g16	2026-12-14		
0x1f89a0	0x1d5420	UICreateMPGame: UI command table entry "CreateMPGame" on both sides; 1 of 1 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f8bd0	0x1d5610	UIRefreshGameList: UI command table entry "RefreshGameList" on both sides; 4 of 7 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f8f20	0x1d58e0	UIGetNumSavedGames: UI command table entry "GetNumSavedGames" on both sides; 4 of 4 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f9000	0x1d59b0	UIDoesSlotHaveGame: UI command table entry "DoesSlotHaveGame" on both sides; 5 of 8 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f9160	new	UI command 0x4b "VCButton" (name UIVCButton); INPUT_STRING, 0x393490 twice	apache-proto-check-g16	2026-12-14		
0x1f9240	0x1d5a90	UICheckJoinMP: UI command table entry "CheckJoinMP" on both sides; 1 of 2 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f9310	0x1d5b30	sampled; UIJoinGameServer: UI command table entry "JoinGameServer" on both sides; 3 of 3 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f9390	0x1d5bb0	sampled; UIDisconnectFromGameServer: UI command table entry "DisconnectFromGameServer" on both sides; 6 of 6 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f94a0	new	UI command 0xb7 "HostLANGame" (name UIHostLANGame); CMission::CreateNetGame and DestroyNetGame, ReleaseUIResources	apache-proto-check-g16	2026-12-14		
0x1f9520	0x1d5c70	UIUnInitNetwork: UI command table entry "UnInitNetwork" on both sides; 0 of 1 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f9570	0x1d5d40	UILobbyEventHandler: equal bytes; it stands between UIUnInitNetwork and UIIsNetwork as in SOCOM 1; its address is passed to the lobby by LobbyConnect 0x1f2360 where SOCOM 1's UIInitNetwork passes it	apache-proto-check-g16	2026-12-14		
0x1f95a0	0x1d5d70	UIIsSessionMaster: UI command table entry "IsSessionMaster" on both sides	apache-proto-check-g16	2026-12-14		
0x1f95e0	0x1d5db0	UISwitchMenu: UI command table entry "SwitchMenu" on both sides; 12 of 14 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f9a00	0x1d61a0	UISetMission: UI command table entry "SetMission" on both sides; 8 of 8 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f9b10	0x1d62a0	CMenuHistory::CMenuHistory: the same calls (two reserve, strcpy, insert); now called through the CMenuStack constructor 0x1fa7d0, which SOCOM 1's __sinit_zanim_menu.cpp inlines	apache-proto-check-g16	2026-12-14		
0x1f9ca0	0x1d6470	CMenuStack::FlushHistory: 3 of 3 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f9e10	0x1d65e0	Unload_MissionReader: 1 of 1 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f9e90	0x1d66b0	CMenuStack::PopUpDialog: 1 of 1 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1f9ff0	0x1d6810	CMenuStack::GetPopUp: 3 of 3 SOCOM 1 call places agree; 6 of 6 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fa140	0x1d69c0	CWrappedText::CWrappedText: 2 of 2 SOCOM 1 call places agree; 5 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fa3c0	0x1d6cc0	CPlainBmp::CPlainBmp: 8 of 18 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fa480	0x1d6da0	CMenuStack::AddToHistory: 1 of 1 SOCOM 1 call places agree; 2 of 2 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fa610	0x1d6f30	~CMenuStack: the destructor that __sinit_zanim_menu.cpp registers for the menu stack on both sides	apache-proto-check-g16	2026-12-14		
0x1fa7d0	new	CMenuStack constructor (strcpy, CMenuHistory constructor 0x1f9b10), called by __sinit_zanim_menu.cpp; SOCOM 1's static initialiser has it inline; proposed name CMenuStack::CMenuStack (guess)	apache-proto-check-g16	2026-12-14		guess
0x1fa870	0x1d70d0	GetDatabase: returns the address of the database-name buffer (0x562380 = 0x449e40); 16 of 21 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x1fa880	0x1d70e0	SetDatabase: strcpy into the same buffer (0x562380 = 0x449e40); 4 of 4 paired callers agree (UnSerialize, GameSignalPacketHandler, RemoteGameUpdateCallback, JoinGame)	apache-proto-check-g16	2026-12-14		
0x1fac20	new	parse callback of UI commands "SendChatText" and "SendMediusChat" (the new fourth field of their table entries); reads ARGUMENT and RECIP_UIVAR; cites "zanim_menu.cpp"	apache-proto-check-g16	2026-12-14		
0x1fadd0	new	parse callback of UI command 0xbd "CopyUIVar" (the new fourth field of the table entry); reads "From"; cites "zanim_menu.cpp"	apache-proto-check-g16	2026-12-14		
0x1fb0b0	0x1d7600	OnReplayMission: UI command table entry "ReplayMission" on both sides; 3 of 3 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fb130	0x1d7670	sampled; OnRemoveEquipment: UI command table entry "RemoveEquipment" on both sides; 7 of 8 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fb230	0x1d77d0	OnListSavedGames: UI command table entry "ListSavedGames" on both sides; 21 of 31 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fb5f0	0x1d7a30	GetMissionNumber: 1 of 1 SOCOM 1 call places agree; 12 of 12 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fb820	0x1d7c30	OnIsEquipmentSelected: UI command table entry "IsEquipmentSelected" on both sides; 4 of 5 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fb970	0x1d7db0	OnDoAllSelCharsHaveWeapon: UI command table entry "DoAllSelCharsHaveWeapon" on both sides; 8 of 11 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fbdf0	new	UI command 0xb6 "DoAllSelCharsHaveEquip3" (name UIDoAllSelCharsHaveEquip3); calls the equip check 0x1fbef0	apache-proto-check-g16	2026-12-14		
0x1fbe00	new	UI command 0xb5 "DoAllSelCharsHaveEquip2" (name UIDoAllSelCharsHaveEquip2); calls the equip check 0x1fbef0	apache-proto-check-g16	2026-12-14		
0x1fbe10	new	UI command 0xb4 "DoAllSelCharsHaveEquip1" (name UIDoAllSelCharsHaveEquip1); calls the equip check 0x1fbef0	apache-proto-check-g16	2026-12-14		
0x1fbe20	new	UI command 0xbd "CopyUIVar" (name UICopyUIVar); CUIVarManager Find, Add and CUIVariable::Set (copies one UI variable to another)	apache-proto-check-g16	2026-12-14		
0x1fbef0	new	equip check of DoAllSelCharsHaveEquip1-3 (INPUT_STRING, UiCharSet, CWeaponListReader::Next inlined)	apache-proto-check-g16	2026-12-14		
0x1fc360	0x1d8180	OnCloseAndSwitch: UI command table entry "CloseAndSwitch" on both sides; 10 of 11 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fc4d0	0x1d82d0	OnChooseDefaultEquipmentOnly: UI command table entry "ChooseDefaultEquipmentOnly" on both sides; 8 of 9 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fc630	new	chat sender shared by SendChatText (callback 0x1f7de0, a2 = 0) and SendMediusChat (callback 0x1f8420, a2 = 1)	apache-proto-check-g16	2026-12-14		
0x1fc9b0	new	updates the selection valves primsel, secsel and equip1sel..equip3sel; callers UpdateSelItemValves, ChooseSecondary, ChooseEquipmentForCharacter, 0x1fd640 and 0x1fdd10	apache-proto-check-g16	2026-12-14		
0x1fcc10	new	UI command 0x09 "UpdateSelItemValves" (name UIUpdateSelItemValves); calls the selection-valve update 0x1fc9b0	apache-proto-check-g16	2026-12-14		
0x1fcc20	new	UI command 0x08 "ChooseEquip3" (name UIChooseEquip3); GetWeaponId, CValve::GetByName, the selected-characters iterator, 0x1fd3d0	apache-proto-check-g16	2026-12-14		
0x1fcd00	new	UI command 0x07 "ChooseEquip2" (name UIChooseEquip2); GetWeaponId, CValve::GetByName, the selected-characters iterator, 0x1fd3d0	apache-proto-check-g16	2026-12-14		
0x1fcde0	new	UI command 0x06 "ChooseEquip1" (name UIChooseEquip1); GetWeaponId, CValve::GetByName, the selected-characters iterator, 0x1fd3d0	apache-proto-check-g16	2026-12-14		
0x1fcec0	new	UI command 0x05 "ChooseSecondary" (name UIChooseSecondary); SetupCharacterWeapon, UpdateCharWeaponUiVars, 0x1fc9b0	apache-proto-check-g16	2026-12-14		
0x1fcfe0	new	UI command 0x04 "ChoosePrimary" (name UIChoosePrimary); calls the primary-weapon chooser 0x1fdd10	apache-proto-check-g16	2026-12-14		
0x1fd0b0	0x1d84e0	ExecuteChooseEquipment: UI command table entry "ChooseEquipment" on both sides; 5 of 6 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fd180	0x1d8630	ExecuteChooseDefaultEquipment: UI command table entry "ChooseDefaultEquipment" on both sides; 7 of 8 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fd290	0x1d87d0	ChooseEquipmentForCharacter: 1 of 1 SOCOM 1 call place agrees (ChooseEquipment 0x1fd0b0); the body now calls the new choosers 0x1fdd10, 0x1fd3d0 and the valve update 0x1fc9b0	apache-proto-check-g16	2026-12-14		
0x1fd3d0	new	equipment chooser for one character (CCharacterWeap constructor 0x2856b0, SetupCharacterWeapon, UpdateCharWeaponUiVars, insert); callers ChooseEquip1-3, ChooseEquipmentForCharacter, 0x1fd870 and 0x1fdd10 (recursive group with 0x1fd640 and 0x1fd870)	apache-proto-check-g16	2026-12-14		
0x1fd640	new	weapon chooser helper (CCharacterWeap constructor 0x2856b0, SetupCharacterWeapon, insert, calls 0x1fd870); caller 0x1fd3d0	apache-proto-check-g16	2026-12-14		
0x1fd870	new	weapon chooser helper (CCharacterWeap constructor 0x2856b0, SetupCharacterWeapon, calls 0x1fd3d0); callers 0x1fd3d0, 0x1fd640 and 0x1fdd10	apache-proto-check-g16	2026-12-14		
0x1fdd10	new	primary-weapon chooser (IsM203Weapon, SetupCharacterWeapon); callers ChoosePrimary 0x1fcfe0 and ChooseEquipmentForCharacter	apache-proto-check-g16	2026-12-14		
0x1fdee0	0x1d89f0	__vector_imp<CCharacterWeap>::do_assign: 3 of 3 SOCOM 1 call places agree; 7 of 10 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fe300	new	appends one character to a basic_string<char> through the new string worker 0x18ca30; callers OnDoAllSelCharsHaveWeapon and the equip check 0x1fbef0 (CWeaponListReader::Next inlined); proposed name basic_string::push_back(char) (guess)	apache-proto-check-g16	2026-12-14		guess
0x1fe360	0x1d91e0	sampled; __vector_imp<EQUIP_ITEM>::insert: 1 of 1 SOCOM 1 call places agree; 6 of 11 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fe580	0x1d8ce0	__vector_imp<CCharacterWeap>::insert: 3 of 4 SOCOM 1 call places agree; 7 of 12 paired calls common	apache-proto-check-g16	2026-12-14		
0x1fe9f0	0x1d95d0	sampled; __vector_deleter<CCharacterWeap>::clear: 3 of 3 SOCOM 1 call places agree; 0 of 1 paired calls common	apache-proto-check-g16	2026-12-14		
0x203a00	0x1dde00	CSequence::Weight: 8 of 10 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x203b10	0x1ddf10	CSequence::LinearWeight: 3 of 5 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x203bc0	0x1ddfd0	CSequence::Tick: 2 of 2 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x203c80	0x1de090	LineIntersectPlane: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x203d20	0x1de130	ClipToBox: 1 of 1 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x2040e0	0x1de4d0	GetFractionalRotations: 1 of 1 SOCOM 1 call places agree; 4 of 4 paired calls common	apache-proto-check-g16	2026-12-14		
0x2043c0	0x1de800	quadW: 8 of 9 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x209a80	0x1ddd90	PushAnim: 7 of 7 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g16	2026-12-14		
0x20bee0	0x1de950	RTList<ACTIVE_ANIM>::Add: 3 of 3 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x285680	new	not compressed_pair::swap: copies a 12-byte CCharacterWeap (two bytes, two words), the assignment operator; callers do_assign 0x1fdee0 and insert 0x1fe580; it sits in char_type.cpp beside ~CCharacterWeap 0x285630 and the constructor 0x2856b0; proposed name CCharacterWeap::operator= (guess)	apache-proto-check-g16	2026-12-14	src/gamez/zCharacter/char_type.cpp	guess
0x3155e0	0x2d1c70	AnimSet::AddBlendable(int, float, float): the same search for the AnimType's index, then the blendable entry filled from f12/f13 (CBlendable::AddBlendable inlined); AnimSet::Load now calls it per motion.rdr entry (SOCOM 1's caller CZSealBody::ReadMotionRdr is removed); missed pair, unplaced	apache-proto-check-g16	2026-12-14	src/gamez/zAnim/anim.cpp	
0x315a00	0x2d1ed0	AnimSet::SetMaxMotion: eight blendables, each the max of its four translations (CBlendable::MaxTrans1 inlined), stored at +0..+0x1c; CZSealBody::SetMaxMotion 0x2c85b0 calls it at SOCOM 1's place; missed pair, unplaced	apache-proto-check-g16	2026-12-14	src/gamez/zAnim/anim.cpp	
0x315c40	0x2d1f50	AnimSet::DefineFPAnims: new CAnimsByFP with _malloc(2400, "anim.cpp", ...) (line 2587, SOCOM 1 line 1408), Clear inlined as the -1 fill; AnimSet::Load calls it at SOCOM 1's place, after 0x317200; missed pair, unplaced	apache-proto-check-g16	2026-12-14	src/gamez/zAnim/anim.cpp	
0x316ea0	0x2d9580	AnimSet::BaseAnim: the same bounds check and -1 default; it now reads the record pointer's +2 where SOCOM 1 reads a short vector; most SOCOM 1 callers now go through the new CZSealBody wrapper 0x2b4ea0 (it stands at 225 of the 304 call places and calls BaseAnim); 2 direct places agree	apache-proto-check-g16	2026-12-14		
0x316f00	new	helper of DefineFPAnims 0x315c40 (its only caller; SOCOM 1 has this code inline): starts with AnimId's record lookup (+0x48/+0x4c)	apache-proto-check-g16	2026-12-14		
0x317000	new	helper of DefineFPAnims 0x315c40 (its only caller; SOCOM 1 has this code inline): starts with AnimId's record lookup (+0x48/+0x4c)	apache-proto-check-g16	2026-12-14		
0x317100	new	helper of DefineFPAnims 0x315c40 (its only caller; SOCOM 1 has this code inline): starts with AnimId's record lookup (+0x48/+0x4c)	apache-proto-check-g16	2026-12-14		
0x317200	0x2d95c0	InitializeAnimNames: the same anim name strings in the same order ("Fire stand", "Fire crouch", ...); AnimSet::Load calls it at SOCOM 1's place; the map insert went to 0x319d80; missed pair	apache-proto-check-g16	2026-12-14		
0x318140	0x2de350	AnimSet::Load: 1 of 1 SOCOM 1 call places agree; 21 of 27 paired calls common	apache-proto-check-g16	2026-12-14		
0x318750	0x2de770	AnimSet::Inherit: SOCOM 1's Load calls it after the parent-name loop; SOCOM 2's Load calls that loop as 0x318950, which calls Inherit; both copy the parent's tables with insert	apache-proto-check-g16	2026-12-14		
0x318950	new	finds an anim set's parent by name in AnimSet::List (0x5c17d0; c_str, strcmp) and calls Inherit; callers AnimSet::Load and Inherit (recursion); SOCOM 1's Load has this loop inline	apache-proto-check-g16	2026-12-14		
0x318b30	new	new anim-set lookup (0x31a670, 0x31a4c0, 0x206060, 0x206050); callers the new CZSealBody code 0x2bac80 and 0x2c4e40	apache-proto-check-g16	2026-12-14		
0x318c30	new	new anim-set variant picker (0x31a760 with rand, 0x31a4c0); callers PushBlend, PopBlend, MixAnims, 0x2ba5b0, 0x2ba6e0 and 0x318db0	apache-proto-check-g16	2026-12-14		
0x318db0	new	jumps to 0x318c30 with a2 = 0; 12 CZSealBody callers; stands at 6 of AnimId's SOCOM 1 call places	apache-proto-check-g16	2026-12-14		
0x318dc0	new	wrapper of 0x31a580; callers the new CZSealBody code 0x2bac80 and 0x2c4e40	apache-proto-check-g16	2026-12-14		
0x318e30	new	wrapper of 0x31a760; caller CZSealBody::PopBlend	apache-proto-check-g16	2026-12-14		
0x318ea0	0x2dea20	AnimSet::AnimId: 6 of 19 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x318f00	0x2dea60	AnimSet::Load(_zrdr*): AnimSet::Load() calls it between zrdr_read and zrdr_free as in SOCOM 1 (1 of 1 call place agrees); strcmp and insert	apache-proto-check-g16	2026-12-14		
0x319d10	new	string-keyed map lookup (basic_string, find, ~basic_string) on the map 0x5bf2c0; caller CSealCtrlAi::AcquireDatabaseHandles	apache-proto-check-g16	2026-12-14		
0x319d80	new	string-keyed map lookup on FindAnimType's map 0x5bf280; only caller InitializeAnimNames 0x317200	apache-proto-check-g16	2026-12-14		
0x319df0	0x2df200	FindAnimType: 18 of 24 SOCOM 1 call places agree; 3 of 3 paired calls common	apache-proto-check-g16	2026-12-14		
0x319e60	0x2df540	AnimSet::CloseAll: the same walk over AnimSet::List (0x5c17d4/0x5c17d8 = 0x521d44/0x521d48); the loop body is now empty (Close inlined to nothing); caller 0x243970 on both sides	apache-proto-check-g16	2026-12-14		
0x319ed0	new	AnimSet destructor: frees the CAnimsByFP at +0x5c (free cites "anim.cpp", line 2602), clears the eight embedded blendables, destroys the name vector; given to __construct_new_array by AnimSet::Load; proposed name AnimSet::~AnimSet (guess)	apache-proto-check-g16	2026-12-14		guess
0x31a140	new	AnimSet constructor: zeroes the members and clears the eight embedded blendables (memset, -1); given to __construct_new_array by AnimSet::Load; proposed name AnimSet::AnimSet (guess)	apache-proto-check-g16	2026-12-14		guess
0x31a2f0	new	worker of 0x31a900 (its only caller); no calls	apache-proto-check-g16	2026-12-14		
0x31a3f0	new	worker of 0x31a990 (its only caller); no calls	apache-proto-check-g16	2026-12-14		
0x31a4c0	new	worker of 0x318b30 and 0x318c30; no calls	apache-proto-check-g16	2026-12-14		
0x31a580	new	worker of 0x318dc0 (its only caller); no calls	apache-proto-check-g16	2026-12-14		
0x31a670	new	worker of 0x318b30 (its only caller); no calls	apache-proto-check-g16	2026-12-14		
0x31a760	new	picks an entry of an anim variant list (rand); callers 0x318c30 and 0x318e30	apache-proto-check-g16	2026-12-14		
0x31a8a0	0x2df5b0	CBlendable::Contains: 6 of 6 SOCOM 1 call places agree	apache-proto-check-g16	2026-12-14		
0x31a900	new	works on the new 600-entry table 0x5bfba0 (calls 0x31a2f0); caller 0x205370	apache-proto-check-g16	2026-12-14		
0x31a990	new	works on the new 600-entry table 0x5bfba0 (calls 0x31a3f0); caller 0x205320	apache-proto-check-g16	2026-12-14		
0x31aa10	0x2df9c0	__vector_imp<basic_string>::insert: 1 of 1 SOCOM 1 call places agree; 13 of 15 paired calls common	apache-proto-check-g16	2026-12-14		
0x31aee0	0x2dfe60	__vector_deleter<basic_string>::clear: 2 of 2 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g16	2026-12-14		
0x31af80	0x2dff30	~CAnimAuxData::CList: the destructor __sinit_anim.cpp registers for the second list global (0x5c17f0 = 0x521d60), after AnimSet::List's, on both sides	apache-proto-check-g16	2026-12-14		
0x31b000	0x2dffa0	~AnimSet::List: the destructor __sinit_anim.cpp registers for AnimSet::List (0x5c17d0 = 0x521d40), which CloseAll walks	apache-proto-check-g16	2026-12-14		
0x31b080	new	array destructor of the new 600-entry table 0x5bfba0 (__destroy_arr with 0x31b0a0), registered by __sinit_anim.cpp	apache-proto-check-g16	2026-12-14		
0x31b0a0	new	element destructor of the 600-entry table 0x5bfba0 (deletes, then itself when flagged); __sinit_anim.cpp	apache-proto-check-g16	2026-12-14		
0x31b140	new	element constructor of the 600-entry table 0x5bfba0 (two shorts -1, bitfields, a word 0); __sinit_anim.cpp	apache-proto-check-g16	2026-12-14		
0x365210	0x1d68e0	C2D::C2D: 6 of 7 SOCOM 1 call places agree; 1 of 1 paired calls common	apache-proto-check-g16	2026-12-14		
0x54a420	0x481a80	__sinit_anim_main.cpp: clears the same CZAnimMain globals (0x5621xx = 0x4b31xx, 0x5622d4/d8 = 0x4b3354/58), and a few more	apache-proto-check-g16	2026-12-14		
0x54a4d0	0x481b10	__sinit_zanim_menu.cpp: the same calls (CSTable constructor, two __register_global_object, the menu stack); the registered destructor is ~CMenuStack 0x1fa610 / 0x1d6f30	apache-proto-check-g16	2026-12-14		
0x54d8a0	0x484c10	__sinit_anim.cpp: the same CSTable, the six 18-element AnimType arrays with their __arraydtor$ in the same order, the name maps, AnimSet::List and CAnimAuxData::CList; SOCOM 2 adds two maps and the 600-entry table 0x5bfba0	apache-proto-check-g16	2026-12-14		
removed	0x1c4f20	CZAnimMain::SeqAppendCmd: its callers AnimLoadQuadAlignCmd and AnimLoadSeq (text loader) are removed	apache-proto-check-g16	2026-12-14		
removed	0x1c5100	CZAnimMain::SeqSetName: its only caller AnimLoadSeq (text loader) is removed	apache-proto-check-g16	2026-12-14		
removed	0x1c5130	CZAnimMain::NewSeq: its only caller AnimLoadSeq (text loader) is removed	apache-proto-check-g16	2026-12-14		
removed	0x1c5510	CZAnimMain::NewAnim: its only caller AnimLoadAnim (text loader) is removed	apache-proto-check-g16	2026-12-14		
removed	0x1c5620	CZAnimMain::NewAnimSet: inlined into GetAnimSetIndex 0x1e6e50 and Open 0x1e7b10 (CZAnimSet::Init, _realloc and memset at its place); its third caller NewAnim is removed	apache-proto-check-g16	2026-12-14		
removed	0x1c5b50	CZAnimMain::GetCmdEntry(const char*, bool): its four callers (NewCmd, AnimParseCmd, AnimLoadQuadAlignCmd, AnimLoadSeq) are removed	apache-proto-check-g16	2026-12-14		
removed	0x1c5c10	CZAnimMain::GetCmdEntry(unsigned short): its only caller CTSpecial::Tick is removed	apache-proto-check-g16	2026-12-14		
removed	0x1c5f90	CZAnimMain::SplitName: inlined into GetAnim 0x1e6c00 and AddCmd 0x1e72a0 (strstr and _strdup at its place); its other callers NewAnim and GetCmdEntry are removed	apache-proto-check-g16	2026-12-14		
removed	0x1c6220	CZAnimMain::OpenFile: its callers zAnimLoadObjectMotionSIScriptForObject and load_si_script are removed	apache-proto-check-g16	2026-12-14		
removed	0x1ca3b0	CZAnim::LoadSaveNodeStates: its only caller AnimLoadAnim (text loader) is removed	apache-proto-check-g16	2026-12-14		
removed	0x1cabe0	CZAnim::GetNodeRefName: its callers (the zAnimLoadObjectMotionSIScript parsers) are removed	apache-proto-check-g16	2026-12-14		
removed	0x1cb8b0	CZAnim::ClearValvePtrs: inlined into Refresh 0x1edb40; FindClones and RestartClones now reach it through Start and Refresh	apache-proto-check-g16	2026-12-14		
removed	0x1cb8f0	CZAnim::ClearNodePtrs: inlined into Refresh 0x1edb40 and the new 0x1ecf40 (count byte +0x36, references +0x40)	apache-proto-check-g16	2026-12-14		
removed	0x1cbca0	CZAnim::CreateRootNode: its callers CreateInstanceNode 0x1eb8b0 and Refresh 0x1edb40 have nothing at its place; the created-root code is in GetNodes 0x1ebc50 ("%s::created_root")	apache-proto-check-g16	2026-12-14		
removed	0x1cc500	find_if<list<CZAnimArg*>, ...>: inlined into the CZAnimArgList getters (0x1ee4c0, 0x1ee5a0, 0x1ee680, 0x1ee770, 0x1ee850)	apache-proto-check-g16	2026-12-14		
removed	0x1cfa50	__list_imp<const void*>::__list_imp(): inlined (ActivateEx's worker 0x1ef350 calls the list_deleter constructor; the two CGraph callers 0x244c10 and 0x244d60 have nothing at its place)	apache-proto-check-g16	2026-12-14		
removed	0x1cfe80	CZAnim::HealthInit: its only caller AnimLoadAnim (text loader) is removed	apache-proto-check-g16	2026-12-14		
removed	0x1d04d0	~CZAnimEx: inlined into CZAnimExVector::Free 0x1efec0; the vtable 0x553960 is referenced only by 0x1efec0 and OnWeaponHitInit	apache-proto-check-g16	2026-12-14		
removed	0x1d4930	vector_pod<unsigned>::empty: inlined; FlushMenuHistory 0x1f7a30 and SwitchMenu 0x1f95e0 have nothing or insert at its places	apache-proto-check-g16	2026-12-14		
removed	0x1d4940	vector_pod<unsigned>::pop_back: inlined (FlushMenuHistory, SwitchMenu, ~CMenuStack)	apache-proto-check-g16	2026-12-14		
removed	0x1d4950	vector_pod<unsigned>::back: inlined (FlushMenuHistory, SwitchMenu, FlushHistory)	apache-proto-check-g16	2026-12-14		
removed	0x1d4970	vector_pod<unsigned>::push_back: inlined; its 18 callers call vector_pod<unsigned>::insert directly	apache-proto-check-g16	2026-12-14		
removed	0x1d4990	__vector_imp<char*>::back: inlined (FlushMenuHistory, SwitchMenu, ~CMenuStack)	apache-proto-check-g16	2026-12-14		
removed	0x1d5050	UIStoreSOP: UI command 0x19 "StoreSOP" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g16	2026-12-14		
removed	0x1d5300	char_traits<char>::length: inlined; its places now hold the new basic_string helpers 0x18c8d0 and 0x18ca30 (library)	apache-proto-check-g16	2026-12-14		
removed	0x1d6150	__vector_imp<char*>::empty: inlined (SwitchMenu 0x1f95e0 has nothing at its places)	apache-proto-check-g16	2026-12-14		
removed	0x1d6400	compressed_pair<allocator<unsigned>, unsigned>::compressed_pair: inlined at its 44 places (nothing there in the paired callers)	apache-proto-check-g16	2026-12-14		
removed	0x1d7550	OnSetSkbPurpose: UI command 0x0d "SetSkbPurpose" is not in SOCOM 2's UI command table; no other reference	apache-proto-check-g16	2026-12-14		
removed	0x1d80b0	CWeaponListReader::Next: inlined into OnDoAllSelCharsHaveWeapon 0x1fb970 and the equip check 0x1fbef0; the character append goes through 0x1fe300	apache-proto-check-g16	2026-12-14		
removed	0x1d8170	compressed_pair constructor of CWeaponListReader's string: inlined into OnDoAllSelCharsHaveWeapon 0x1fb970	apache-proto-check-g16	2026-12-14		
removed	0x1d84d0	__vector_deleter<CCharacterWeap>::data: inlined (ChooseDefaultEquipmentOnly, ChooseDefaultEquipment have nothing at its places)	apache-proto-check-g16	2026-12-14		
removed	0x1d8cd0	compressed_pair<allocator<CCharacterWeap>, unsigned>::first: inlined into do_assign 0x1fdee0 and reserve 0x285fe0	apache-proto-check-g16	2026-12-14		
removed	0x1d91c0	compressed_pair<allocator<CCharacterWeap>, unsigned>::swap: inlined into insert 0x1fe580 and reserve 0x285fe0; the tool's pair with 0x285680 is wrong	apache-proto-check-g16	2026-12-14		
removed	0x1d95b0	compressed_pair<allocator<EQUIP_ITEM>, unsigned>::swap: inlined into __vector_imp<EQUIP_ITEM>::insert 0x1fe360	apache-proto-check-g16	2026-12-14		
removed	0x1d9620	~__vector_deleter<EQUIP_ITEM>: inlined into OnDoAllSelCharsHaveWeapon 0x1fb970 (delete at its places)	apache-proto-check-g16	2026-12-14		
removed	0x1d9740	__vector_deleter<EQUIP_ITEM>::destroy: inlined into insert 0x1fe360; its other caller ~__vector_deleter<EQUIP_ITEM> is removed	apache-proto-check-g16	2026-12-14		
removed	0x2d1ec0	vector_pod<unsigned short>::data: inlined (Inherit and Load(_zrdr*) have nothing at its places; AddBlendable is now 0x3155e0)	apache-proto-check-g16	2026-12-14		
removed	0x2d9430	vector_pod<unsigned short>::operator[]: inlined into DefineFPAnims 0x315c40 (its only caller)	apache-proto-check-g16	2026-12-14		
removed	0x2d9440	vector_pod<unsigned short>::size: inlined into DefineFPAnims 0x315c40 (its only caller)	apache-proto-check-g16	2026-12-14		
removed	0x2d9540	CAnimsByFP::Clear: inlined into DefineFPAnims 0x315c40 (its only caller)	apache-proto-check-g16	2026-12-14		
removed	0x2df160	vector<basic_string>::~vector: inlined into the AnimSet destructor 0x319ed0, which calls ~__vector_deleter<basic_string> 0x31ae70	apache-proto-check-g16	2026-12-14		
removed	0x2df1c0	__vector_deleter<basic_string>::__vector_deleter: inlined into Load(_zrdr*) 0x318f00	apache-proto-check-g16	2026-12-14		
removed	0x2df1e0	vector_pod<unsigned short>::vector_pod: inlined into Load(_zrdr*) 0x318f00	apache-proto-check-g16	2026-12-14		
removed	0x2df280	GetAnimTypeMax: a constant, inlined into CZSealBody::BindAnimSet 0x2c8c60	apache-proto-check-g16	2026-12-14		
removed	0x2df290	AnimSet::Close: CloseAll 0x319e60 still walks the list with an empty body; the blendables are embedded and cleared by the destructor 0x319ed0	apache-proto-check-g16	2026-12-14		
removed	0x2df5a0	compressed_pair<allocator<basic_string>, unsigned>::compressed_pair: inlined into __sinit_anim.cpp (stores of zero)	apache-proto-check-g16	2026-12-14		
removed	0x2df600	CBlendable::MaxTrans1: inlined into SetMaxMotion 0x315a00 (eight times)	apache-proto-check-g16	2026-12-14		
removed	0x2df650	CBlendable::AddBlendable: inlined into AnimSet::AddBlendable 0x3155e0	apache-proto-check-g16	2026-12-14		
removed	0x2df6a0	CBlendable::Clear: inlined (memset and -1 stores in the AnimSet constructor 0x31a140 and destructor 0x319ed0)	apache-proto-check-g16	2026-12-14		
removed	0x2df700	vector_pod<unsigned short>::insert: the AnimType tables became pointer vectors; Inherit and Load(_zrdr*) call the shared pointer-vector insert at its places	apache-proto-check-g16	2026-12-14		
removed	0x2dfdd0	compressed_pair<allocator<basic_string>, unsigned>::swap: inlined into insert 0x31aa10	apache-proto-check-g16	2026-12-14		
removed	0x2e00d0	vector<AnimType>::vector(): __sinit_anim.cpp now builds its six arrays with 0x2dec00, the 20-byte __vector_deleter<AnimType> constructor (exact pair with SOCOM 1 0x29f830)	apache-proto-check-g16	2026-12-14		
removed	0x2e0110	allocator<AnimType>::allocator: its only caller vector<AnimType>::vector() is removed	apache-proto-check-g16	2026-12-14		
```

## New and removed

- **Really new (58, plus 4 SOCOM 2 sides of wrong pairs).**
  - anim.cpp: the `AnimSet` constructor and destructor, the parent lookup 0x318950, the anim-set
    code 0x318b30..0x318e30 and its workers 0x31a2f0..0x31a990, the map lookups 0x319d10 and
    0x319d80, the `DefineFPAnims` helpers 0x316f00, 0x317000 and 0x317100, and the 600-entry table's
    constructor, destructor and array destructor (0x31b140, 0x31b0a0, 0x31b080).
  - zanim_anim.cpp: 0x1eacd0, 0x1eb740, 0x1ec4c0, 0x1ef8d0 (and 0x1ecf40, 0x1ee680, 0x1ef350 from
    wrong pairs).
  - zanim_menu.cpp: the 17 UI commands, the 2 parse callbacks, the chat sender and its two
    callbacks, the `CMenuStack` constructor, the equipment helpers, the string append 0x1fe300 (and
    0x285680 from a wrong pair).
- **Really removed (50, plus 3 SOCOM 1 sides of wrong pairs).**
  - Helpers of the removed text loader: `SeqAppendCmd`, `SeqSetName`, `NewSeq`, `NewAnim`, both
    `GetCmdEntry`, `OpenFile`, `LoadSaveNodeStates`, `GetNodeRefName`, `HealthInit`.
  - UI commands dropped from the table: StoreSOP, SetSkbPurpose.
  - Inlined:
    - `NewAnimSet`, `SplitName`, `ClearValvePtrs`, `ClearNodePtrs`, `CreateRootNode`, `find_if`,
      `~CZAnimEx`;
    - `CBlendable`'s `MaxTrans1`, `AddBlendable` and `Clear`; `CAnimsByFP::Clear`;
      `GetAnimTypeMax`; `AnimSet::Close` (now empty);
    - `CWeaponListReader::Next`, `char_traits<char>::length`;
    - the vector, list and `compressed_pair` template helpers.
  - `vector<AnimType>::vector()` and its allocator: `__sinit_anim.cpp` builds its arrays with the
    20-byte `__vector_deleter<AnimType>` constructor 0x2dec00 instead.
  - `vector_pod<unsigned short>::insert`: the AnimType tables are pointer vectors now.

## Still unsure

- **The `ActivateEx` split.** The block gives the name to the varargs entry 0x1ef2f0 (SOCOM 1's
  callers call it at the same place) and calls the worker 0x1ef350 new. If a split function should
  keep its pair on the larger half, the two lines swap roles.
- **0x3155e0 as `AnimSet::AddBlendable(int, float, float)`.** The signature (AnimType in a1, two
  floats in f12/f13) and the index search agree. Its caller changed from
  `CZSealBody::ReadMotionRdr` to `AnimSet::Load`, so no call place confirms it.
- **The new anim-set code** 0x318b30..0x31a990 and the 600-entry table 0x5bfba0: their purpose
  (animation variants, chosen with `rand`) is read from callers only; no names are proposed.
- **Guessed names**:
  - 0x1ec4c0 `CZAnim::StopCallAnims`, 0x1ecf40 `CZAnim::SetRootNode`, 0x1ef350 `CZAnim::ActivateExV`;
  - 0x1ee680 `CZAnimArgList::GetNode(int)`, 0x1fa7d0 `CMenuStack::CMenuStack`;
  - 0x1fe300 `basic_string::push_back(char)`, 0x285680 `CCharacterWeap::operator=`;
  - 0x31a140 `AnimSet::AnimSet`, 0x319ed0 `AnimSet::~AnimSet`.

## Open questions for the user

The owner column of the block carries these proposals; please confirm or move them.

- **0x3155e0..0x316dac** (`AddBlendable`, `SetMaxMotion`, `DefineFPAnims`; no owner in the map) to
  `anim.cpp`. In SOCOM 1 anim.cpp starts with the same three at 0x2d1c70, after `CZSealBody`'s
  `WepWaitOn`..`GetWeaponState`; in SOCOM 2 they follow `GetWeaponState` 0x3155c0 and lead into
  `SetPistolAnim` 0x316db0. `DefineFPAnims` allocates with "anim.cpp".
- **0x285630..0x2856b0** (`~CCharacterWeap` 0x285630, the assignment 0x285680): the list gives them
  to `zanim_menu.cpp` only because SOCOM 1 emitted these templates there. In SOCOM 2 they sit inside
  `char_type.cpp` (after `SetupCharacterWeapon` 0x2855c0, before `FindGear` 0x2856d0), beside the
  `CCharacterWeap` constructor 0x2856b0. Proposed: `char_type.cpp` (the block sets it for 0x285680).
- **0x365210 `C2D::C2D`**: in SOCOM 2 it sits among `C2D`'s own functions in `ztwod_main.cpp`
  (after `~C2D` 0x365170, before `CBufferIO::fwrite` 0x365310). The other way round,
  `~C2DBitmap` 0x1fa340 and `C2D::SetCanHandleInput` 0x1fa3a0 are now emitted inside zanim_menu.cpp's
  range (SOCOM 1: 0x177fb0 and 0x173980, in the zTwoD files). Do inline functions keep their SOCOM 1
  owner or move to the unit that now emits them? This is the same question list a asks.
- **0x1ebb60** (list a's `CZAnim::SaveNodeStates`) to `zanim_anim.cpp`: agreed. It stands between
  `CreateInstanceNode` 0x1eb8b0 and `GetNodes` 0x1ebc50 as in SOCOM 1.

## Hints for other modules' checkers

- **zUtil (util_stable.cpp).** The pair `~CSTable` 0x368160 / 0x31d4c0 (0.139) is doubtful.
  SOCOM 2's 0x368160 only deletes twice. The new 0x367b30 cites "util_stable.cpp" twice and calls
  `~__vector_imp<char*>` 0x1f9bd0, as SOCOM 1's `~CSTable` does, and is held in two data words
  (0x5554cc, 0x55649c). Check whether 0x367b30 is the destructor body.
- **zCharacter.** 0x285680 copies a `CCharacterWeap` (two bytes, two words). The constructor
  0x2856b0 (zCamera-zCharacter note) and `~CCharacterWeap` 0x285630 sit with it in `char_type.cpp`.
- **zTwoD.** `C2D`'s vtable has four new slots after `On` (0x22de10..0x22de70), so every later
  virtual is four slots further in SOCOM 2. Pair `C2D` virtuals by name order, not slot index.
- **zSeal.** `CZSealBody` now reaches `AnimSet::BaseAnim` through the new wrapper 0x2b4ea0 and
  `AnimId` through 0x318db0 (jump to 0x318c30). `ReadMotionRdr` is gone (motion.rdr is read by
  `AnimSet::Load`), and `SetMaxMotion` 0x2c85b0 calls the moved `AnimSet::SetMaxMotion` 0x315a00.
- **zFTS / HUD.** `HUDRegisterCommands` 0x224a60 now calls `CZAnimMain::Open`.
- **Library.** Where SOCOM 1 calls `char_traits<char>::length`, SOCOM 2 now calls the new
  `basic_string` workers 0x18c8d0 and 0x18ca30. Identical vector constructors and destructors show
  up again here: `__sinit_anim.cpp` uses the `__vector_deleter<AnimType>` constructor 0x2dec00 in
  place of SOCOM 1's `vector<AnimType>` constructor, and `~__vector_imp<char*>` 0x1f9bd0 has six
  byte-identical copies. Pair these by caller, never by bytes.
- **General.** A function split in two (varargs entry and `va_list` worker) or a callee inlined into
  a new caller makes the tool name the wrong half. Check the call place of SOCOM 1's callers. The
  debug allocator's `(size, "file.cpp", line)` arguments place unplaced blocks (here "anim.cpp").

## How the tool did

| class | rows | right | wrong |
|---|---|---|---|
| exact | 51 (1 in the list) | 51 | 0 |
| deviating | 227 (130 `below-line` in the list, 15 sampled) | 225 | 2 (0x1efec0, 0x1ef350) |
| unsure | 8 (list b) | 5 | 3 (0x1ecf40, 0x1ee680, 0x285680) |
| new | 63 | 61 (3 of them settled before, by check-g4) | 2 missed pairs (`ActivateEx` 0x1ef2f0, `InitializeAnimNames` 0x317200) |
| removed | 55 | 50 | 5 have a SOCOM 2 partner (`Free` = 0x1efec0; `AddBlendable`, `SetMaxMotion`, `DefineFPAnims` = the unplaced 0x3155e0, 0x315a00, 0x315c40; `InitializeAnimNames` = 0x317200) |

- Sample: 15 sampled rows, all confirmed.
- What the tool missed most:
  - functions that moved out of the owner range (three anim.cpp functions placed before it, with no
    owner) or that changed shape completely (`InitializeAnimNames`, 19852 to 3892 bytes, its map
    insert put out of line). Their strings and allocator arguments settle them at once.
  - new functions that took over part of an old one. The tool then names the new function after
    the inlined callee or the old entry (0x1ecf40, 0x1ee680, 0x1efec0, 0x1ef350).
