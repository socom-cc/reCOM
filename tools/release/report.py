"""Deterministic outputs: the function map (TSV and JSON) and COMPARISON.md."""
from __future__ import annotations

import json
from collections import Counter, defaultdict

from protofacts import module_of

CLASSES = ("exact", "deviating", "unsure", "new", "removed")
TSV_COLUMNS = (
    "release_address", "release_size", "class", "prototype_address", "prototype_size", "prototype_symbol",
    "prototype_classification", "prototype_library", "owner_file", "similarity", "shape_similarity",
    "operation_similarity", "size_delta", "evidence", "flags", "neighbour_group",
)


def hx(value) -> str:
    return "0x%06x" % value if isinstance(value, int) else "-"


def fmt(value) -> str:
    return "%.3f" % value if isinstance(value, float) else "-"


def build_rows(matcher, proto_facts: dict, release_found: dict) -> list[dict]:
    """One row per release function (address order), then one per removed prototype function."""

    rows = []
    owner_by_r = {}
    defined_by_r = {}  # owners from definitions, not from emitted template instances
    group_by_r = {}
    for f in matcher.R:
        pair_address = matcher.r_paired.get(f.address)
        if pair_address is None:
            continue
        facts = proto_facts.get(pair_address)
        if facts and facts.owner:
            owner_by_r[f.address] = facts.owner
            if facts.owner_kind == "defines":
                defined_by_r[f.address] = facts.owner
        if facts:
            group_by_r[f.address] = (module_of(facts.owner) if facts.owner else
                                     ("provider:" + facts.library if facts.classification == "provider"
                                      else facts.classification or "unclassified"))
    ordered = [f.address for f in matcher.R]
    for index, f in enumerate(matcher.R):
        pair_address = matcher.r_paired.get(f.address)
        evidence_found = sorted(release_found.get(f.address, ()))
        row = {
            "release_address": f.address, "release_size": f.size, "class": "new",
            "prototype_address": None, "prototype_size": None, "prototype_symbol": "",
            "prototype_names": [], "prototype_classification": "", "prototype_library": "",
            "owner_file": "", "similarity": None, "shape_similarity": None, "operation_similarity": None,
            "size_delta": None, "evidence": [], "flags": [], "found_by": evidence_found,
            "neighbour_group": "", "prototype_unsized": False, "prototype_owner": "",
        }
        if pair_address is not None:
            pair = matcher.pairs[pair_address]
            facts = proto_facts.get(pair_address)
            row.update({
                "class": pair.cls, "prototype_address": pair.p.address, "prototype_size": pair.p.size,
                "similarity": round(pair.similarity, 3), "shape_similarity": round(pair.shape_similarity, 3),
                "operation_similarity": round(pair.operation_similarity, 3),
                "size_delta": f.size - pair.p.size, "evidence": sorted(pair.evidence), "flags": sorted(pair.flags),
            })
            if facts:
                row.update({
                    "prototype_symbol": facts.name, "prototype_names": list(facts.names),
                    "prototype_classification": facts.classification, "prototype_library": facts.library,
                    "owner_file": facts.owner, "prototype_unsized": not facts.sized,
                    "prototype_owner": facts.owner,
                })
                if facts.owner_kind == "emits":
                    # a template instance is emitted where it is first used: when the release
                    # puts it among another file's definitions, that file emits it now
                    before = next((defined_by_r[a] for a in reversed(ordered[:index]) if a in defined_by_r), "")
                    after = next((defined_by_r[a] for a in ordered[index + 1:] if a in defined_by_r), "")
                    if before != after:
                        # the nearest functions of other files, emitted instances included
                        own = facts.owner
                        before = next((owner_by_r[a] for a in reversed(ordered[:index])
                                       if owner_by_r.get(a, own) != own), "")
                        after = next((owner_by_r[a] for a in ordered[index + 1:] if owner_by_r.get(a, own) != own), "")
                    if before and before == after and before != facts.owner:
                        row["owner_file"] = before
                        row["flags"] = sorted(set(row["flags"]) | {"owner-moved"})
        else:
            # a new function between two release functions owned by the same file probably belongs there
            before = next((owner_by_r[a] for a in reversed(ordered[:index]) if a in owner_by_r), "")
            after = next((owner_by_r[a] for a in ordered[index + 1:] if a in owner_by_r), "")
            if before and before == after:
                row["owner_file"] = before
                row["flags"] = ["owner-guess"]
            group_before = next((group_by_r[a] for a in reversed(ordered[:index]) if a in group_by_r), "")
            group_after = next((group_by_r[a] for a in ordered[index + 1:] if a in group_by_r), "")
            if group_before and group_before == group_after:
                row["neighbour_group"] = group_before
            same = [p for p in matcher.p_by_key.get(f.key, ())]
            if same:
                row["flags"] = sorted(set(row["flags"]) | {"copy"})
            if f.address in matcher.blocked_r:
                row["evidence"] = ["settled"]
        rows.append(row)
    for p in matcher.P:
        if p.address in matcher.pairs:
            continue
        facts = proto_facts.get(p.address)
        rows.append({
            "release_address": None, "release_size": None, "class": "removed",
            "prototype_address": p.address, "prototype_size": p.size,
            "prototype_symbol": facts.name if facts else "", "prototype_names": list(facts.names) if facts else [],
            "prototype_classification": facts.classification if facts else "",
            "prototype_library": facts.library if facts else "", "owner_file": facts.owner if facts else "",
            "prototype_unsized": bool(facts and not facts.sized),
            "prototype_owner": facts.owner if facts else "",
            "similarity": None, "shape_similarity": None, "operation_similarity": None, "size_delta": None,
            "evidence": ["settled"] if p.address in matcher.blocked_p else [],
            "flags": ["unsized-symbol"] if (facts and not facts.sized) else [], "found_by": [],
            "neighbour_group": "",
        })
    return rows


def apply_settled_owners(rows: list[dict], settled: list[dict]) -> None:
    """Owners and flags a checker fixed in the settled file (flag ``owner-settled`` on a changed owner)."""

    for item in settled:
        if not item.get("owner") and not item.get("flags"):
            continue
        for row in rows:
            if item.get("span") is not None:
                hit = row["release_address"] is not None and item["span"][0] <= row["release_address"] <= item["span"][1]
            elif item["release"] is not None:
                hit = row["release_address"] == item["release"]
            else:
                hit = row["release_address"] is None and row["prototype_address"] == item["prototype"]
            if not hit:
                continue
            if item.get("owner", "").startswith("provider:"):
                # a provider library a checker named: no source file, a library group
                row["owner_file"] = ""
                row["neighbour_group"] = item["owner"]
                row["flags"] = sorted(set(row["flags"]) - {"owner-guess"} | {"owner-settled"})
            elif item.get("owner") and row["owner_file"] != item["owner"]:
                row["owner_file"] = item["owner"]
                row["flags"] = sorted(set(row["flags"]) - {"owner-guess", "owner-moved"} | {"owner-settled"})
            if item.get("flags"):
                row["flags"] = sorted(set(row["flags"]) | set(item["flags"]))


def static_init_owners(rows: list[dict]) -> int:
    """A static initialiser ``__sinit_<file>`` belongs to <file>: take the owner from its name."""

    by_name = {}
    for row in rows:
        if row["owner_file"]:
            by_name.setdefault(row["owner_file"].rsplit("/", 1)[-1], row["owner_file"])
    fixed = 0
    for row in rows:
        name = row["prototype_symbol"] or ""
        if name.startswith("__sinit_") and not row["owner_file"]:
            owner = by_name.get(name[len("__sinit_"):])
            if owner:
                row["owner_file"] = owner
                row["flags"] = sorted(set(row["flags"]) | {"owner-sinit"})
                fixed += 1
    return fixed


def write_tsv(rows: list[dict]) -> str:
    lines = ["\t".join(TSV_COLUMNS)]
    for row in rows:
        values = [
            hx(row["release_address"]), str(row["release_size"]) if row["release_size"] is not None else "-",
            row["class"], hx(row["prototype_address"]),
            str(row["prototype_size"]) if row["prototype_size"] is not None else "-",
            row["prototype_symbol"] or "-", row["prototype_classification"] or "-", row["prototype_library"] or "-",
            row["owner_file"] or "-", fmt(row["similarity"]), fmt(row["shape_similarity"]),
            fmt(row["operation_similarity"]),
            "%+d" % row["size_delta"] if row["size_delta"] is not None else "-",
            ",".join(row["evidence"]) or "-", ",".join(row["flags"]) or "-", row["neighbour_group"] or "-",
        ]
        lines.append("\t".join(v.replace("\t", " ") for v in values))
    return "\n".join(lines) + "\n"


def row_bytes(row) -> int:
    return row["release_size"] if row["release_size"] is not None else row["prototype_size"]


def group_label(row) -> str:
    if row["class"] == "new":
        return "(new: no prototype counterpart)"
    c = row["prototype_classification"]
    if c == "provider":
        return "provider: " + (row["prototype_library"] or "?")
    if not c:
        return "(no size in the symbol table: crt0)" if row.get("prototype_unsized") else "(unclassified)"
    return c


def module_label(row) -> str:
    module = module_of(row["owner_file"])
    if module:
        return module
    if row["class"] == "new":
        group = row["neighbour_group"]
        if group.startswith("provider:"):
            return "(provider: %s)" % group[len("provider:"):]
        return group if "/" in group else "(new, unplaced)"
    if row["prototype_classification"] == "provider":
        return "(provider: %s)" % (row["prototype_library"] or "?")
    return "(no owner file)"


def tally(rows, label):
    table = defaultdict(lambda: Counter())
    for row in rows:
        key = label(row)
        table[key][row["class"]] += 1
        table[key][row["class"] + "_bytes"] += row_bytes(row)
    return table


def _table(table, order=None, limit=None) -> list[str]:
    head = "| group | " + " | ".join(CLASSES) + " | " + " | ".join(c + " bytes" for c in CLASSES) + " |"
    out = [head, "|" + "---|" * (1 + 2 * len(CLASSES))]
    keys = order or sorted(table)
    for key in keys[:limit] if limit else keys:
        counts = table[key]
        out.append("| %s | %s | %s |" % (
            key.replace("|", "\\|"),
            " | ".join(str(counts[c]) for c in CLASSES),
            " | ".join(str(counts[c + "_bytes"]) for c in CLASSES),
        ))
    return out


def histogram(values, edges=(0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0)) -> list[int]:
    counts = [0] * (len(edges) - 1)
    for v in values:
        for k in range(len(edges) - 1):
            if v < edges[k + 1] or k == len(edges) - 2:
                counts[k] += 1
                break
    return counts


def markdown(data: dict, rows: list[dict]) -> str:
    out = []
    add = out.append
    lane = data.get("lane")
    command = "python tools/release/compare.py" + (" --lane " + lane["name"] if lane else "")
    scratch = lane["scratch"] if lane else "build/release"
    add("# " + (lane["title"] if lane else "Release comparison: prototype SCUS-972.05 against release SCUS-971.34"))
    add("")
    add("Generated by `%s`; do not edit by hand. The per-function" % command)
    add("table is [function-map.tsv](function-map.tsv); a machine-readable copy with every")
    add("field is written to `%s/function-map.json`." % scratch)
    add("")
    if lane:
        add("**Terms.** The tool was written for the SOCOM 1 release lane and keeps its words: in this")
        add("document, in the map's columns and in the sheets, **release** means the executable under")
        add("study (the %s, `%s`) and **prototype** means the known" % (lane["target"], lane["target_file"]))
        add("side (the %s, `%s`). The known side is stripped too: its" % (lane["reference"], lane["reference_file"]))
        add("function extents, names, owners and classification are read from `%s/`" % lane["reference_record"])
        add("(the map and the approved names), not from a symbol table.")
        add("")
        if lane.get("carry_line") is not None:
            add("**The line.** A deviating pair with a similarity below %.2f carries nothing over (no name, no" % (
                lane["carry_line"]))
            add("type) until a checker has settled it: flag `below-line`, %d rows. Check lists hold them" % (
                lane["below_line"]))
            add("as uncertain rows.")
            add("")
    add("## Inputs")
    add("")
    add("| role | SHA-256 | entry | loaded image | functions |")
    add("|---|---|---|---|---|")
    for side in ("prototype", "release"):
        info = data["inputs"][side]
        add("| %s | `%s` | %s | %s bytes at %s | %d |" % (
            side, info["sha256"], hx(info["entry"]), info["image_bytes"], hx(info["base"]), info["functions"]))
    add("")
    if lane:
        add("Prototype-side functions are the rows of `%s/function-map.tsv`." % lane["reference_record"])
        add("Release-side functions are found without symbols (below).")
    else:
        add("Prototype functions are the sized FUNC symbols plus the sweep-found code where the")
        add("symbol table gives no size (crt0). Release functions are found without symbols (below).")
    add("")
    add("## Classes")
    add("")
    add("- **exact**: equal masked instructions and layout (address operands masked: `j`/`jal`")
    add("  targets, address-range `lui` immediates, `$gp` offsets, low halves paired with an")
    add("  address `lui` through the function's control flow), and every call and data")
    add("  operand consistent with the other pairs;")
    add("- **deviating**: the same function with differences;")
    add("- **unsure**: a candidate pair the evidence does not settle (see the unsure section);")
    add("- **new**: release function with no prototype counterpart;")
    add("- **removed**: prototype function with no release counterpart.")
    add("")
    add("Similarity is `difflib.SequenceMatcher.ratio()` over the masked instruction words,")
    add("2M/(n+m) with M instructions matched in order: the share of instructions equal.")
    add("Shape similarity is the same over instructions with every immediate removed; flag")
    add("`imm-only` marks equal-size pairs whose shapes are identical, so only immediates or")
    add("offsets differ (such a pair is deviating whatever its similarity). Operation similarity")
    add("is the same over the operations alone (no registers, immediates or targets): it")
    add("survives register-allocation changes.")
    add("")
    add("A function's references are its calls, tail calls and loaded code addresses (function")
    add("pointers), in instruction order. An exact pair maps them position for position; any other")
    add("pair aligns the two ordered lists on the targets already paired (targets that occur once")
    add("in both lists first, so a repeated SDK call cannot pull its neighbours to the wrong")
    add("occurrence), and between two such anchors maps the unpaired targets that resemble each")
    add("other (similarity >= 0.20 or operation similarity >= 0.50), in order; when exactly one")
    add("unpaired target is left on each side between the same two anchors, that 1-to-1 slot pairs")
    add("them (evidence `slot-only`). A callee is paired when the callers' votes for")
    add("it have a strict majority, exact callers first. Strings and `(file, line)` tokens of the")
    add("debug allocators count as identity evidence only when exactly one function on each side")
    add("uses them; source-file names alone never do.")
    add("")
    add("Flags: `callee-changed` (a reference leads to a function paired elsewhere: the callee was")
    add("replaced), `call-and-slot` (referenced at the prototype function's place by a paired")
    add("caller and in its slot between the order anchors), `role-only` (an exact caller references")
    add("it at the same place but the body was rewritten: the prototype name may not carry over),")
    add("`owner-moved` (a template instance the release emits among another file's functions;")
    add("the owner is that file and the prototype owner is kept in the JSON copy), `moved` (out of")
    add("order), `ambiguous`, `low-similarity`, `owner-guess`, `copy`.")
    add("")
    add("## Totals")
    add("")
    totals = tally(rows, lambda r: "all")
    authored = tally([r for r in rows if r["prototype_classification"] == "authored"], lambda r: "authored")
    authored_new = tally([r for r in rows if r["prototype_classification"] == "authored"
                          or (r["class"] == "new" and "/" in module_label(r) and not module_label(r).startswith("("))],
                         lambda r: "x")
    add("| scope | " + " | ".join(CLASSES) + " | " + " | ".join(c + " bytes" for c in CLASSES) + " |")
    add("|" + "---|" * (1 + 2 * len(CLASSES)))
    for name, table in (("all functions", totals.get("all", Counter())),
                        ("authored (by prototype classification)", authored.get("authored", Counter())),
                        ("authored, with new functions placed in authored modules", authored_new.get("x", Counter()))):
        add("| %s | %s | %s |" % (name, " | ".join(str(table[c]) for c in CLASSES),
                                   " | ".join(str(table[c + "_bytes"]) for c in CLASSES)))
    add("")
    imm_only = [r for r in rows if r["class"] == "deviating" and "imm-only" in r["flags"]]
    add("Bytes are release sizes, prototype sizes for removed functions. Of the deviating")
    add("functions, %d (%d bytes) differ only in immediates or offsets (`imm-only`)." % (
        len(imm_only), sum(r["release_size"] for r in imm_only)))
    moved = [r for r in rows if "moved" in r["flags"]]
    add("%d pairs are out of order relative to the order anchors (`moved`)." % len(moved))
    add("")
    add("## By prototype classification")
    add("")
    table = tally(rows, group_label)
    out.extend(_table(table, sorted(table, key=lambda k: (-sum(table[k][c] for c in CLASSES), k))))
    add("")
    add("## By module")
    add("")
    add("Module = `gamez/<module>` or `Apps/FTS/<part>` of the owning source file (prototype")
    add("annotations; new functions take the file of their paired neighbours when both agree,")
    add("flag `owner-guess`). Sorted by changed bytes (deviating + unsure + new + removed).")
    add("")
    table = tally(rows, module_label)

    def changed(key):
        return sum(table[key][c + "_bytes"] for c in ("deviating", "unsure", "new", "removed"))

    out.extend(_table(table, sorted(table, key=lambda k: (-changed(k), k))))
    add("")
    add("## Function discovery and coverage (release)")
    add("")
    disc = data["discovery"]
    add("Starts by first evidence: " + ", ".join("%s %d" % kv for kv in sorted(disc["evidence"].items())) + ".")
    add("")
    validation = disc.get("prototype_validation")
    if validation and lane:
        add("The prototype side has no symbol table to check the discovery against: its %d functions are the" % (
            validation["truth"]))
        add("rows of the earlier lane's map, which that lane's checks settled.")
        add("")
    elif validation:
        add("The same discovery run on the prototype, with its symbols hidden, against its symbol")
        add("table: %(truth)d sized functions; %(exact_extent)d found with the exact extent, "
            "%(start_only)d with the right start but another end, %(missed)d missed (%(missed_bytes)d bytes), "
            "%(false_starts)d starts that are not symbols (%(false_bytes)d bytes)." % validation)
        add("")
    add("| cluster start | end | functions | covered bytes | zero padding | unexplained bytes |")
    add("|---|---|---|---|---|---|")
    for c in data["coverage"]["clusters"]:
        add("| %s | %s | %d | %d | %d | %d |" % (hx(c["start"]), hx(c["end"]), c["functions"], c["covered"],
                                                  c["padding"], sum(u["nonzero_bytes"] for u in c["unexplained"])))
    add("")
    gaps = [g for c in data["coverage"]["clusters"] for g in c["unexplained"]]
    gaps.sort(key=lambda g: (-g["nonzero_bytes"], g["start"]))
    add("Unexplained gaps (non-zero bytes between found functions): %d." % len(gaps))
    if gaps:
        add("")
        add("| start | end | non-zero bytes |")
        add("|---|---|---|")
        for g in gaps[:40]:
            add("| %s | %s | %d |" % (hx(g["start"]), hx(g["end"]), g["nonzero_bytes"]))
        if len(gaps) > 40:
            add("")
            add("(%d more in the JSON copy.)" % (len(gaps) - 40))
    add("")
    add("## Masking rule check (prototype relocations)")
    add("")
    mask = data["mask_audit"]
    if lane:
        add("Not applicable in this lane: the prototype side is stripped and carries no relocations, so the")
        add("masking rule cannot be checked against them here (it was, in the release lane's comparison).")
        add("")
    add("Every relocated instruction field of the prototype's functions against the masking rule:")
    add("%(agree)d masked fields carry a relocation; %(missed)d relocated fields are not masked; "
        "%(extra)d masked fields have no relocation (%(extra_hi)d `lui`, %(extra_lo)d low halves, "
        "%(extra_gp)d `$gp`). The extra masks are mostly integer constants inside the address "
        "range (0x100000, 0x3f0000) and linker-defined symbols; a difference in such a constant "
        "is invisible to exact matching." % mask)
    add("")
    add("## Similarity distributions and thresholds")
    add("")
    dist = data["distributions"]
    edges = ["%.1f-%.1f" % (k / 10, (k + 1) / 10) for k in range(10)]
    add("| similarity | " + " | ".join(edges) + " |")
    add("|" + "---|" * 11)
    for name in sorted(dist):
        add("| %s | %s |" % (name, " | ".join(str(v) for v in dist[name])))
    add("")
    add("`call`: non-exact pairs made by call-tree propagation (the pairing does not look at")
    add("similarity, so this is the distribution of real counterparts); `position`: pairs from the")
    add("positional alignment (which needs %.2f to propose a pair); `string`: pairs from unique" % data["thresholds"]["unsure"])
    add("shared strings; `global`: mutual best matches anywhere among the functions left over")
    add("(moved code, similarity >= %.2f); `null`: a prototype function of a call/position pair against the release" % data["thresholds"]["unsure"])
    add("functions two places before and after its partner, of comparable size (unrelated pairs).")
    add("Small functions look alike (accessors, stubs), so the null of all sizes has a tail near")
    add("1.0; for them the order between anchors decides and a pair is unsure (`ambiguous`) when an")
    add("unpaired alternative in the same gap scores within 0.05.")
    add("")
    t = data["thresholds"]
    add("Thresholds, from the >= 16-instruction rows: %.1f%% of null pairs stay below %.2f and"
        % (100 * t["null_below_deviating"], t["deviating"]))
    add("%.1f%% below %.2f, while %.1f%% of call-tree counterparts reach %.2f. So:"
        % (100 * t["null_below_unsure"], t["unsure"], 100 * t["call_at_or_above_deviating"], t["deviating"]))
    add("")
    add("- a positional, `global` or `call-deviating` pair is deviating at similarity >= %.2f, unsure" % t["deviating"])
    add("  from %.2f to %.2f, unless it is referenced at its place by a paired caller and in its" % (
        t["unsure"], t["deviating"]))
    add("  slot with operation similarity >= %.2f (`call-and-slot`);" % t["call_slot_operations"])
    add("- a pair with independent evidence (called at the same call site of an exact pair, a")
    add("  unique shared string, the entry point) is deviating at similarity >= %.2f or operation" % t["strong_similarity"])
    add("  similarity >= %.2f; a pair an exact caller references at the same place and in its slot" % t["strong_operations"])
    add("  is deviating whatever its similarity (`role-only`); otherwise unsure (`low-similarity`);")
    add("- `slot-only` (deviating, weak by its evidence): the only unpaired function on each side")
    add("  between two consecutive order anchors, or between the same two anchors of a paired caller's")
    add("  references; no similarity or n-gram prefilter, but the size ratio must be >= 0.10, an address")
    add("  slot needs operation similarity >= 0.25, a reference slot must also lie in the function's")
    add("  own address slot, and paired callers on both sides must lie within 64 KB of each other in the")
    add("  prototype; a positional pair alone between its anchors that misses the thresholds becomes")
    add("  `slot-only` too;")
    add("- below 256 bytes, an operation similarity >= 0.60 stands in for the 3-gram prefilter;")
    add("- a global look-alike under 256 bytes outside its slot needs callers that agree (a paired")
    add("  caller on one side whose partner calls the other) unless neither side has paired callers;")
    add("- an exact byte match whose calls lead to functions paired elsewhere is deviating")
    add("  (`callee-changed`) when it is in order, unsure when moved; one whose data operands point")
    add("  to another kind of region (`ref-kind`) is unsure.")
    add("")
    if lane and lane.get("callee_order"):
        add("Callee order (this lane only, evidence `callee-order`): functions left unpaired on both sides")
        add("whose callers are unpaired too, or whose library a newer compiler rebuilt, are paired by the")
        add("ordered list of their calls. Each call target is mapped through the pairs (an unpaired target")
        add("is a wildcard that meets only an unpaired target); a pair needs equal lists, or an alignment of")
        add("ratio >= %.2f, with at least %d distinct paired callees matched and a size ratio >= %.2f; each" % (
            t["callee_order_ratio"], t["callee_order_min"], t["callee_order_size"]))
        add("must be the other's best, and no other function of either side, paired or not, may come within")
        add("%.2f of the score (a paired function its own partner fits better does not count). The pass" % (
            t["callee_order_margin"]))
        add("repeats with call propagation until it adds nothing, and never touches a settled row. Such a")
        add("pair is deviating with >= %d distinct callees matched, or with equal lists and a size ratio" % (
            t["callee_order_strong"]))
        add(">= %.2f; otherwise the rules above decide (mostly unsure)." % t["callee_order_strong_size"])
        add("")
    vt = data.get("vtables")
    if vt:
        add("## Virtual function tables")
        add("")
        add("Tables are found through their RTTI records (the release keeps them) and paired by class")
        add("name and this-offset: %(prototype)d prototype tables, %(release)d release tables, %(paired)d paired. "
            "%(slots_paired)d slot places agree with the pairs; %(new_virtuals)d release functions in a slot "
            "are new (new virtuals or new overrides), %(removed_virtuals)d prototype functions in a slot are "
            "removed. Evidence `vtable-slot`: the function fills the same slot of paired tables (anchored on "
            "pairs made by other evidence, ancestors' and descendants' tables included); it pairs functions "
            "without callers and outranks order among byte-identical copies. Flag `identical-copy`: equal "
            "bytes exist elsewhere and no slot, caller or settled row decided which copy this is." % vt)
        add("")
    changes = data.get("vtable_changes") or []
    if changes:
        add("### Slots added and dropped per paired table")
        add("")
        add("Slot offsets from the table start (+0x8 is the first slot); `family` marks slots another table of")
        add("the same class family showed as added or dropped (a base class's change inherited by its")
        add("descendants).")
        add("")
        add("| class | prototype | release | slots | dropped | inserted | from family |")
        add("|---|---|---|---|---|---|---|")
        for c in changes:
            add("| %s%s | %s | %s | %d / %d | %s | %s | %s |" % (
                c["class"].replace("|", "\\|"), " (offset %d)" % c["offset"] if c["offset"] else "",
                hx(c["prototype"]), hx(c["release"]), c["prototype_slots"], c["release_slots"],
                " ".join("+0x%x" % x for x in c["dropped"]) or "-", " ".join("+0x%x" % x for x in c["inserted"]) or "-",
                " ".join("+0x%x" % x for x in c["from_family"]) or "-"))
        add("")
    add("## Settled by a checker")
    add("")
    settled = data.get("settled", [])
    add("Rows of [settled-pairs.tsv](settled-pairs.tsv), applied before any pairing (evidence")
    add("`settled`; a settled pair is exact when its bytes, calls and data operands agree, otherwise")
    add("deviating). %d rows." % len(settled))
    if settled:
        add("")
        add("| release | prototype | basis | checker | date | owner, flags |")
        add("|---|---|---|---|---|---|")
        for item in settled:
            if item.get("span"):
                low, high = item["span"]
                release = hx(low) if low == high else "%s-%s" % (hx(low), hx(high))
                proto = "(owner only)"
            else:
                release = hx(item["release"]) if item["release"] is not None else "removed"
                proto = hx(item["prototype"]) if item["prototype"] is not None else "new"
            extra = ", ".join(x for x in [item.get("owner", "")] + list(item.get("flags", [])) if x) or "-"
            add("| %s | %s | %s | %s | %s | %s |" % (release, proto, item["basis"].replace("|", "\\|"),
                                                     item["checker"], item["date"], extra))
    add("")
    add("## Unsure pairs")
    add("")
    unsure = [r for r in rows if r["class"] == "unsure"]
    reasons = Counter()
    for r in unsure:
        reason = [f for f in r["flags"] if f in ("ambiguous", "ref-kind", "low-similarity")]
        if not reason and "callee-changed" in r["flags"] and "moved" in r["flags"]:
            reason = ["callee-changed,moved"]
        reasons[",".join(reason) or "other"] += 1
    add("%d pairs: " % len(unsure) + ", ".join("%s %d" % kv for kv in sorted(reasons.items())) + ".")
    add("")
    add("| release | prototype | symbol | similarity | evidence | flags |")
    add("|---|---|---|---|---|---|")
    for r in sorted(unsure, key=lambda r: (-row_bytes(r), r["release_address"]))[:40]:
        add("| %s | %s | `%s` | %s | %s | %s |" % (hx(r["release_address"]), hx(r["prototype_address"]),
                                                   r["prototype_symbol"].replace("|", "\\|"), fmt(r["similarity"]),
                                                   ",".join(r["evidence"]), ",".join(r["flags"])))
    if len(unsure) > 40:
        add("")
        add("(%d more in function-map.tsv.)" % (len(unsure) - 40))
    add("")
    add("## Largest new functions")
    add("")
    add("| release | size | probable owner | between functions of |")
    add("|---|---|---|---|")
    new = sorted((r for r in rows if r["class"] == "new"), key=lambda r: (-r["release_size"], r["release_address"]))
    for r in new[:25]:
        add("| %s | %d | %s | %s |" % (hx(r["release_address"]), r["release_size"], r["owner_file"] or "-",
                                     r["neighbour_group"] or "-"))
    add("")
    add("## Largest removed functions")
    add("")
    add("| prototype | size | symbol | owner |")
    add("|---|---|---|---|")
    removed = sorted((r for r in rows if r["class"] == "removed"),
                     key=lambda r: (-r["prototype_size"], r["prototype_address"]))
    for r in removed[:25]:
        add("| %s | %d | `%s` | %s |" % (hx(r["prototype_address"]), r["prototype_size"],
                                         r["prototype_symbol"].replace("|", "\\|"), r["owner_file"] or "-"))
    add("")
    add("## Regenerate")
    add("")
    add("```powershell")
    add(command)
    add(command + " --sheet gamez/zArchive   # a check sheet under %s/sheets/" % scratch)
    add(command + " --lists gamez/zSeal --split 6   # check lists under %s/lists/" % scratch)
    add(command + " --sheet gamez/zSeal --list a     # the sheet of one list")
    add("uv run --no-project --with pytest python -m pytest tests/release -q")
    add("```")
    add("")
    add("A pair settled by a checker goes into `%s/settled-pairs.tsv` (release address or" % (
        lane["record"] if lane else "docs/release"))
    add("`removed`, prototype address or `new`, basis, checker, date); an address that is not a")
    add("function start of its image stops the run.")
    add("")
    if lane:
        add("The tool reads `%s` and `%s` (refused unless their" % (lane["reference_file"], lane["target_file"]))
        add("SHA-256 values are the pinned ones) and the record under `%s/`. Same inputs, same bytes." % (
            lane["reference_record"]))
    else:
        add("The tool reads `support/socom.elf` and `support/SCUS_971.34` (refused unless their")
        add("SHA-256 values are the pinned ones), the optional `build/cache/source-graph.sqlite`")
        add("for prototype classification, and the `src/` annotations for owners. Same inputs, same bytes.")
    add("")
    return "\n".join(out)


def write_json(data: dict, rows: list[dict]) -> str:
    payload = dict(data)
    payload["rows"] = rows
    return json.dumps(payload, indent=1, sort_keys=True) + "\n"
