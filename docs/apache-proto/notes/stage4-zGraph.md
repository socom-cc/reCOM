# Stage 4: gamez/zGraph (SOCOM 2 prototype)

Files: `src/gamez/zGraph/` (`graph_graph`, `graph_node`, `graph_edge`, `graph_route`, `graph_tree`, `.cpp` and `.h`).
Map rows: 30 deviating, 43 new, 15 removed, 6 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new function
in the instructions and found no difference in what they do. The point about version 20 maps comes
from that reading.

Method: every deviating and new function read in the instructions of `s2_proto.elf`, Ghidra read-only;
then the instructions run (see Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**Nodes have no name.** `CGNode` is 32 bytes (was 36), `SetName` is gone, and neither the constructor nor
`CGraph::CreateNode` takes a name. The members after it moved up by 4.

**`CGraph::Read` (0x244300)** also fails when the file has no nodes or no edges; `Create` then gives NULL. The release
made an empty graph.

**`BuildTree` (0x244d60).** The random factor on the path cost (`_noise`, never switched on) is gone, and the second
argument, never read. The queue has functions of its own (`CGQueueAtom`'s constructor and `GetNode`, `CGQueue::push`);
nodes and edges have `Reset`, `GetFlags` and `SetFlags`. The tree is made by `PopulateTree` alone.

**`CGraph::Destroy`** is `delete graph`; the destructor did the same work before. The graph's name uses `_zfree` and
`_zstrdup`, with new line tags (55, 64, 65).

**Same work, other shape.** `CGTree::Destroy`, `CGTree::FindNode` and `PopulateTree` were written out for a second
level in the release's instructions; they are plain recursion in the source now. `_release_tree`, `~CGTree` and
`CGTree::RemoveChild` have no function of their own.

**New: 37 of the 43** are list and iterator functions of the C++ library, made for the lists of nodes, edges, trees and queue
atoms. They are listed at the end of `graph_tree.cpp`.

**Compiler only: 13 functions with source.** They call the new library's lists.

## Guesses

- `m_flags` for the edge's word at +0x18, after the approved names `GetFlags` and `SetFlags`.
- `Reset`'s argument is an `int` (the instructions convert it); its name, and those of the other new functions' arguments.
- That `Destroy`, `FindNode` and `PopulateTree` are plain recursion in the original.

## Quirks of the target kept in the source

- `Read` gives up on a file with nodes but no edges (or the reverse) before it reads their records, so the reader
  stands in the wrong place for what follows (`ReadMapSet`: the spores).
- `BuildTree` clears the top four bits of every edge's flags; nothing reads them.
- `PopulateTree` asks the tree's parent, not the child's, to drop a child that has a parent already. A new child never
  has one.
- `BuildRoute` gives true with an empty route when the goal is not reached.
- `BuildTree` would use a NULL node if the queue were empty inside its loop; the loop ends before that.
- Its `remove` compares with an atom that stands in the queue itself, so the target reads it again after it is freed.
  A node is in the queue once, so nothing else can match. The port's library handles this case.

## Where the source stands apart from the map

- `CGQueue::find` (0x245370) has no fence, so no mark; its body is in the class in `graph_tree.cpp`.
- `CGraph::version` and the three static members of `CGraph` are removed and new in the map: the same objects
  at new places.
- `CGraph::m_treeNode` and `m_leafTree` stay `int`, as in SOCOM 1's symbols.

## Touched outside the module

- `zAI`: `CAiMap::CreateGraph` (`ai_mapdata.cpp`) no longer names its nodes, as in SOCOM 2 (0x1cd390);
  `CreateNode()` without a name there and three times in `ai_maps.cpp`. Nothing read the names.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zGraph`: ok; the modules worked before and the
  release lane's marks still ok.
- An emulated R5900 (untracked): 1,140 random runs, the target's instructions against our compiled source: graphs made empty
  or read from a file (also a wrong version, no nodes, no edges), nodes and edges added, found and deleted, about 9,900 routes built.
  Compared after every step: every node and edge with its lists, costs and predecessor, the route, the answers, the reads,
  the callbacks, the frees and the number of live blocks. No difference. `CGEdge::Delete` ran through `DeleteNode` only.
- Every unit of `src/gamez` and `src/Apps` compiles.

## Open points

- Not run in PCSX2.
- Owed by zAI: `CAiMap::read_v20`, `read_v21` and `read_v22` read a graph per map too, `CGraph::Create(io, ...)` (0x1ba430,
  0x1ba200, 0x1b9fd0), when bit 0 of the flags at +0x58 is set. Our `ai_mapio.cpp` has no version from 20 on.
- A map set whose graph has no nodes or no edges gives NULL now, so `CAiMaps::ReadMapSet` goes on to build one
  (`CAiMaps::CreateGraph(false)`; its source is marked untested). The users in `zAI` test for NULL. Whether any map on the
  disc has such a graph was not looked at.
