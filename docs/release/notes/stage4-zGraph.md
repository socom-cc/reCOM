# Stage 4: gamez/zGraph

Files: `src/gamez/zGraph/graph_edge.cpp`, `graph_graph.cpp`, `graph_node.cpp`, `graph_route.cpp`,
`graph_tree.cpp` and their headers, `zgraph.h`. Map rows: 50 exact, 1 deviating, 0 removed, 0 new
(`notes/small-3.md`). Worker `socom-release-stage4-w1`, 2026-11-28; second agent `socom-release-stage4-check-k4`, 2026-11-28: matches the release.

Method: both programs' instructions side by side (Ghidra, read-only), every callee and data
address mapped through `function-map.tsv` and `data-map.tsv` (all 21 other callees pair as
exact; `_noise` is `$gp`-0x70dc, -0x6ecc (release)). Addresses without a tag are the
prototype's.

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x213bc0 | 0x210010 | `CGraph::BuildTree(CGNode *, float)` | the absolute value of the node's cost: the prototype converts it to double, calls `fabs` and converts back (`fptodp`, `fabs`, `dptofp`, 0x2102a8..0x2102b8); the release calls `fabsf` on the float (0x213e58 (release)). Everything else is the same instruction for instruction (four words shorter: the two conversion calls and their delay slots) | `(f32)fabs((double)node->m_cost)` is now `fabsf(node->m_cost)` |

Sure: the diff is complete.

## Statics

No deviating, new or removed data rows in the module's owner files.

## Other modules must follow

None.

## Corrected on the way, not release changes

None.

## Exact pairs and callers

- No exact pair needs a source change.

## Checks

- `python tools/release/srcmarks.py --check gamez/zGraph`: ok, 1 deviating.
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain): `units zGraph` 5 of 5.

## Open points

- GCC may inline `fabsf` as `abs.s`; that is the port compiler's choice, not a source difference.
