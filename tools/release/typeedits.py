"""Stage 3, the last types: a small, hand-checked list of type corrections written to the target.

    python tools/release/typeedits.py --lane apache-proto --plan
    python tools/release/typeedits.py --lane apache-proto --apply build/apache-proto/typeedits/plan.json --dry-run
    python tools/release/typeedits.py --lane apache-proto --apply build/apache-proto/typeedits/plan.json --yes
    python tools/release/typeedits.py --lane apache-proto --confirm-saved build/apache-proto/typeedits/plan.apply-001.json
    python tools/release/typeedits.py --lane apache-proto --discard-unsaved build/apache-proto/typeedits/plan.apply-001.json

The input is the lane's committed ``type-edits.json``:

* ``layouts``: the layout each corrected structure must have at the end, with its evidence;
* ``steps``: the edits that lead there, in order (``remove`` a field, ``add`` one at an offset,
  ``resize``). They run on the structure in place, so the objects, pointers and signatures that use it
  follow. ``side_effects`` names every other structure that may change, and why;
* ``objects``: ``[address, type, room, destructor, initialiser]`` of objects the start-up code registers
  with their class's destructor; typed as ``globals.py`` types data (never over defined data);
* ``prototypes``: ``[address, type of this now, type of this after, why]``.

What the bridge does (GhidraMCP 6.0.0 ``DataTypeService``, read from the class): ``add_struct_field``
calls ``Structure.replaceAtOffset`` at an offset inside the structure and ``growStructure`` first at one
past its end (a negative offset would append: never sent); ``remove_struct_field`` calls
``Structure.delete`` of the first field of that name, which moves the later ones up; ``resize_struct``
calls ``Structure.setLength`` and, without ``force``, refuses to cut a field. Each is one transaction,
none saves. With the tool option "Strict Naming Enforcement" on (the plugin's default; off in this
project's setup, docs/reconstruction/GHIDRA.md "Bridge hazards") ``add_struct_field`` rewrites
the name (``m_owner`` becomes ``bM_owner``). No endpoint reads the option, but the answer carries the
stored name: the first step must be an ``add`` whose name the option would change, and any answer with
another name stops the run. A field whose type grows takes the undefined bytes after it, and grows a
structure it ends; one whose type shrinks leaves undefined bytes (``StructureDB``; the whole step list
was run on Ghidra 12.1.4's own classes in a throwaway archive first).

After the steps every structure of the program is compared with its layout before: only those the
input names may differ, and each of them exactly as it says. Objects that had a corrected type keep it
and take its new length; each is read back. Nothing is saved.
"""
from __future__ import annotations

import argparse
import datetime as _dt
import json
import re
import sys
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))

import ghidra_bridge as gb  # noqa: E402
import globals as gl  # noqa: E402
import lane as lanes  # noqa: E402
import names  # noqa: E402
import references as rf  # noqa: E402
import signatures as sg  # noqa: E402
from names import Refused, Stop, canonical, hx, sha256_text  # noqa: E402

INPUT = Path("docs/apache-proto/type-edits.json")
OUT = Path("build/apache-proto/typeedits")
OWN = "SOCOM 2 prototype"  # how a plate names the target
PLAN_KIND = "socom-type-edits-plan"
LAYOUT, COMMENT, PROTOTYPE = "type-layout", "data-comment-type", "prototype"
STEP_OK = {"add": "Successfully added field '{}' to structure '{}'",
           "remove": "Successfully removed field '{}' from structure '{}'"}


def use_lane(name: str | None):
    global INPUT, OUT, OWN
    which = gl.use_lane(name)
    sg.use_lane(name)
    OWN = "release" if which is lanes.RELEASE else which.target_words
    INPUT, OUT = which.record / "type-edits.json", which.scratch / "typeedits"
    return which


def read_layout(bridge, name: str) -> dict | None:
    text = bridge.get("get_struct_layout", gb.RELEASE_PROGRAM, struct_name=name)
    size = re.search(r"^Size: (\d+) bytes", text, re.M) if isinstance(text, str) else None
    if not size or not re.search(rf"^Structure: {re.escape(name)}$", text, re.M):
        return None
    fields = [[int(m[1]), int(m[2]), m[3].strip(), m[4].strip()] for line in text.splitlines()
              if (m := gl._LAYOUT.match(line))]
    return {"size": int(size[1]), "fields": fields}


def all_layouts(bridge) -> dict[str, dict | None]:
    table = sg.type_table(bridge, gb.RELEASE_PROGRAM)
    wanted = sorted(n for n in table if not n.endswith(("*", "]")))
    return gl.parallel(bridge, wanted, read_layout)


def wanted_layout(spec: dict) -> dict:
    return {"size": spec["size"], "fields": [list(f) for f in spec["fields"]]}


def layout_text(name: str, layout: dict) -> str:
    return f"{name}, {layout['size']} bytes: " + "; ".join(f"+{o} {t} {n}" for o, _, t, n in layout["fields"])


def run_steps(layouts: dict, sizes: dict, steps: list) -> None:
    """The steps' names and offsets against the layouts now: a missing field or structure is refused."""

    fields = {n: {f[3]: f[0] for f in v["fields"]} for n, v in layouts.items() if v}
    for kind, name, *rest in steps:
        if name not in fields:
            raise Refused(f"step {kind} {name}: no such structure")
        if kind == "remove":
            if rest[0] not in fields[name]:
                raise Refused(f"step remove {name}.{rest[0]}: no such field at that point")
            del fields[name][rest[0]]
        elif kind == "add":
            offset, type_name, field = rest
            if not isinstance(offset, int) or offset < 0:
                raise Refused(f"step add {name}.{field}: offset {offset!r}")
            base = re.sub(r"(\s*\*|\[\d+\])+$", "", type_name)
            if len(sizes.get(type_name) or sizes.get(base) or []) != 1 and base not in gl.SCALARS | {"void"}:
                raise Refused(f"step add {name}.{field}: the type {type_name} is not one type of the program")
            fields[name] = {f: o for f, o in fields[name].items() if o != offset}
            if field in fields[name]:
                raise Refused(f"step add {name}.{field}: the name is taken at that point")
            fields[name][field] = offset
        elif kind != "resize":
            raise Refused(f"unknown step {kind!r}")


def build_plan(root: Path, bridge) -> dict:
    text = (root / INPUT).read_text(encoding="utf-8").replace("\r\n", "\n")
    spec = json.loads(text)
    segments = gl.read_segments(bridge, gb.RELEASE_PROGRAM)
    blank = [(lo, hi) for lo, hi, name in segments if name == ".bss"]
    layouts, table = all_layouts(bridge), sg.type_table(bridge, gb.RELEASE_PROGRAM)
    named = {s["type"]: s for s in spec["layouts"]}
    for name in named:
        if not layouts.get(name) or len(table[name]) != 1:
            raise Refused(f"{name} is not one structure of the program")
    done = all(layouts[n] == wanted_layout(s) for n, s in named.items())
    if not done:
        if spec["steps"][0][0] != "add":
            raise Refused("the first step must be an add: its answer shows whether the plugin rewrites field names")
        run_steps(layouts, table, spec["steps"])
    # every structure that holds a changed one by value must be named
    changed = {n for n, s in named.items() if layouts[n] != wanted_layout(s)}
    for holder, layout in layouts.items():
        held = {re.sub(r"(\[\d+\])+$", "", f[2]) for f in (layout or {"fields": []})["fields"]} & changed
        if held and holder not in named and holder not in spec["side_effects"]:
            raise Refused(f"{holder} holds {sorted(held)} by value: the input does not name it")

    data = gl.read_data(bridge, gb.RELEASE_PROGRAM)
    index = gl.DataIndex(data)
    grown = []
    for address, length, name in data:
        if name in changed:
            want = named[name]["size"]
            others = [d for d in index.overlapping(address, max(want, length)) if d[0] != address]
            if others:
                raise Refused(f"{hx(address)} ({name}) has no room for {want} bytes: {others[0]}")
            grown.append({"address": hx(address), "type": name, "before": length, "after": want,
                          "path": table[name][0][0]})
        elif re.sub(r"(\[\d+\])+$", "", name) in changed | set(spec["side_effects"]):
            raise Refused(f"{hx(address)} is a {name}: not handled")

    entries, seen = [], set()
    for address, type_name, room, dtor, sinit in spec["objects"]:
        a = int(address, 16)
        size = named[type_name]["size"] if type_name in named else table[type_name][0][1]
        if a in seen or len(table.get(type_name, [])) != 1 or not size or size > room:
            raise Refused(f"{address}: {type_name} ({size} bytes) does not fit its {room} bytes, or is listed twice")
        seen.add(a)
        if not any(lo <= a and a + size - 1 <= hi for lo, hi in blank):
            raise Refused(f"{address} is not in the zero-filled block")  # there a type makes no reference
        function = names.read_function(bridge, gb.RELEASE_PROGRAM, int(dtor, 16))
        if not function or function["entry"] != int(dtor, 16) or "~" not in function["name"]:
            raise Refused(f"{address}: {dtor} is no destructor")
        live = index.overlapping(a, size)
        if live and [tuple(d) for d in live] != [(a, size, type_name)]:
            raise Refused(f"{address}: {live[0]} lies in the range")
        plate = gl.read_comment(bridge, a)["plate"]
        note = f"Type from the {OWN}'s own start-up code: {sinit} registers this object with {function['name']} ({dtor})"
        entries.append({"address": address, "source_pair": f"registered with {function['name']} ({dtor})", "labels": [],
                        "live": {"stored": []},
                        "type": {"name": type_name, "path": table[type_name][0][0], "length": size, "references": []},
                        "comment": None if plate and plate != note else {"text": note, "before": plate}})
    stored = gl.read_labels(bridge, gb.RELEASE_PROGRAM)
    for entry in entries:
        entry["live"]["stored"] = sorted(stored.get(int(entry["address"], 16), []))

    prototypes = []
    for address, now, after, why in spec["prototypes"]:
        a = int(address, 16)
        fn = names.read_function(bridge, gb.RELEASE_PROGRAM, a)
        if not fn or fn["entry"] != a:
            raise Refused(f"{address}: no function starts there")
        head, _, tail = fn["signature"].partition("(")
        words = head.split(" __stdcall ")
        if len(words) != 2 or words[1] != fn["name"] or not tail.startswith((now + " this", after + " this")):
            raise Refused(f"{address}: the signature is {fn['signature']!r}")
        params = sg.read_variables(bridge, gb.RELEASE_PROGRAM, a)
        want = after + tail[len(now if tail.startswith(now + " this") else after):]
        prototypes.append({"address": address, "name": fn["name"], "why": why, "before": fn["signature"],
                           "after": f"{head}({want}", "send": f"{words[0]} {sg.PLACEHOLDER}({want}",
                           "parameters": [dict(p, type=after) if i == 0 else p for i, p in enumerate(params)]})
    plan = {"kind": PLAN_KIND, "schema_version": 1, "program": gb.RELEASE_PROGRAM, "input_sha256": sha256_text(text),
            "segments": [[hx(lo), hx(hi), n] for lo, hi, n in segments], "selection": "--all",
            "steps": [] if done else spec["steps"],
            "layouts": [{"type": n, "before": layouts[n], "after": wanted_layout(s), "evidence": s["evidence"],
                         "path": table[n][0][0]} for n, s in sorted(named.items())],
            "side_effects": {n: layouts.get(n) for n in sorted(spec["side_effects"])},
            "grown": grown, "entries": sorted(entries, key=lambda e: int(e["address"], 16)), "prototypes": prototypes}
    plan["plan_sha256"] = sha256_text(canonical(plan))
    return plan


def load_plan(path: Path, root: Path) -> dict:
    plan = json.loads(path.read_text(encoding="utf-8"))
    body = {k: v for k, v in plan.items() if k != "plan_sha256"}
    if plan.get("kind") != PLAN_KIND or plan.get("program") != gb.RELEASE_PROGRAM:
        raise Refused(f"{path.name} is not a type edits plan for {gb.RELEASE_PROGRAM}")
    if sha256_text(canonical(body)) != plan["plan_sha256"]:
        raise Refused(f"{path.name} does not match its plan_sha256: regenerate it instead of editing it")
    if sha256_text((root / INPUT).read_text(encoding="utf-8").replace("\r\n", "\n")) != plan["input_sha256"]:
        raise Refused(f"{path.name} was made from another {INPUT.as_posix()}: replan")
    return plan


class Applier(gl.Applier):
    comment_kind = COMMENT

    def run(self) -> None:
        before = None if self.dry_run else rf.snapshot(self.bridge)
        self.layouts()
        super().run()
        for prototype in self.plan["prototypes"]:
            self.prototype(prototype)
        if self.dry_run or not self.bridge.sent:
            return
        # the whole run once more, signatures included, against the prediction
        names.settle(self.bridge)
        now = rf.snapshot(self.bridge)
        self.checks += 1
        predicted = {p["address"]: p["after"] for p in self.plan["prototypes"]}
        changes = []
        for a in sorted(set(now["functions"]) | set(before["functions"])):
            was, got = before["functions"].get(a), now["functions"].get(a)
            if was and hx(a) in predicted:
                was = dict(was, signature=predicted[hx(a)])
            if was != got:
                changes.append({"function": hx(a), "before": was, "after": got})
        want = {d for d in before["data"] if not any(g["address"] == hx(d[0]) for g in self.plan["grown"])} \
            | {(int(g["address"], 16), g["after"], g["type"]) for g in self.plan["grown"]} \
            | {(int(e["address"], 16), e["type"]["length"], e["type"]["name"]) for e in self.plan["entries"]}
        changes += [{"data": [hx(d[0]), d[1], d[2]]} for d in sorted(now["data"] ^ want)]
        changes += [{"what": k} for k in ("labels", "bookmarks") if now[k] != before[k]]
        if changes:
            self.analysis_changes = changes
            raise sg.AnalysisStop(f"the program differs from the prediction at the end ({len(changes)} differences): "
                                  f"{gl.AFTER_ANALYSIS}")

    def layouts(self) -> None:
        plan = self.plan
        now = all_layouts(self.bridge)
        for spec in plan["layouts"]:
            if now.get(spec["type"]) != spec["before"]:
                raise sg.StopBefore(f"{spec['type']} is not laid out as the plan saw it: {gl.AFTER_NOTHING}")
        if not plan["steps"]:
            self.unchanged["layout"] += len(plan["layouts"])
            return
        written = [{"address": hx(self.key(i)), "applied": LAYOUT, "value": layout_text(s["type"], s["after"]),
                    "source_pair": s["evidence"], "type_name": s["type"], "layout": s["after"]}
                   for i, s in enumerate(plan["layouts"]) if s["before"] != s["after"]]
        for g in plan["grown"]:
            row = self.record.get((g["address"], gl.TYPE))
            written.append({"address": g["address"], "applied": gl.TYPE, "type_name": g["type"], "length": g["after"],
                            "value": f"{g['type']} ({g['path']}, {g['after']} bytes)",
                            "source_pair": row["source_pair"] if row else "the corrected type"})
        before = None if self.dry_run else gl.light(self.bridge)
        for kind, name, *rest in plan["steps"]:
            endpoint, body = {
                "remove": lambda: ("remove_struct_field", {"struct_name": name, "field_name": rest[0]}),
                "add": lambda: ("add_struct_field", {"struct_name": name, "offset": rest[0], "field_type": rest[1],
                                                     "field_name": rest[2]}),
                "resize": lambda: ("resize_struct", {"name": name, "new_size": rest[0], "preserve_fields": True,
                                                     "force": False})}[kind]()
            if self.dry_run:
                self.would.append({"address": "-", "applied": "step", "endpoint": endpoint, "body": body})
                continue
            answer = self.bridge.write(endpoint, gb.RELEASE_PROGRAM, **body)
            good = gb.ok_status(answer) if kind == "resize" else \
                answer == STEP_OK[kind].format(rest[-1], name)
            if not good:
                raise sg.StopAfter(f"{endpoint} {body} answered {str(answer)[:300]!r}: the structures are half edited: "
                                   "close the program without saving")
        if self.dry_run:
            self.would += written
            return
        self.attempted += written
        names.settle(self.bridge)
        after = all_layouts(self.bridge)
        wrong = [s["type"] for s in plan["layouts"] if after.get(s["type"]) != s["after"]]
        named = {s["type"] for s in plan["layouts"]} | set(plan["side_effects"])
        wrong += [n for n in sorted(set(now) | set(after)) if n not in named and now.get(n) != after.get(n)]
        for name in plan["side_effects"]:  # the first field alone may differ, by its length
            a, b = now.get(name), after.get(name)
            if not a or not b or a["size"] != b["size"] or a["fields"][1:] != b["fields"][1:] or \
                    a["fields"][0][2:] != b["fields"][0][2:]:
                wrong.append(name)
        if wrong:
            raise sg.StopAfter(f"structures not as planned after the steps: {', '.join(wrong)}: "
                               "close the program without saving")
        light = gl.light(self.bridge)
        grown = {g["address"]: g for g in plan["grown"]}
        want = {(a, grown[hx(a)]["after"], n) if hx(a) in grown else (a, length, n) for a, length, n in before["data"]}
        if light["data"] != want or any(light[k] != before[k] for k in ("functions", "labels", "bookmarks")):
            raise sg.StopAfter("the objects of the corrected types, or something else, are not as planned after the "
                               "steps: close the program without saving")
        self.written += written

    @staticmethod
    def key(index: int) -> int:
        """The record is keyed by address; a structure has none: small numbers no program address uses."""

        return index + 1

    def prototype(self, p: dict) -> None:
        a = int(p["address"], 16)
        live = names.read_function(self.bridge, gb.RELEASE_PROGRAM, a)
        if not live or live["entry"] != a or live["name"] != p["name"]:
            raise sg.StopBefore(f"{p['address']} is not {p['name']} now: {gl.AFTER_NOTHING}")
        if live["signature"] == p["after"]:
            self.unchanged[PROTOTYPE] += 1
            return
        if live["signature"] != p["before"]:
            raise sg.StopBefore(f"{p['address']}: the signature is {live['signature']!r} now: {gl.AFTER_NOTHING}")
        storage = ", ".join(f"{q['name']}={q['storage']}" for q in p["parameters"])
        item = {"address": p["address"], "applied": PROTOTYPE, "value": f"{p['after']} [storage {storage}]",
                "source_pair": f"new ({p['why']})", "signature": p["after"], "parameters": p["parameters"]}
        if self.send(item, "set_function_prototype",
                     lambda r: isinstance(r, str) and r.startswith("Successfully set prototype"),
                     function_address=p["address"], prototype=p["send"], calling_convention="__stdcall") is None:
            return
        if not reads_back(self.bridge, item):
            raise sg.StopAfter(f"prototype {p['address']} does not read back: {gl.AFTER_A_WRITE}")
        self.written.append(item)


def reads_back(bridge, item: dict) -> bool:
    if item["applied"] == LAYOUT:
        return read_layout(bridge, item["type_name"]) == item["layout"]
    if item["applied"] == PROTOTYPE:
        a = int(item["address"], 16)
        live = names.read_function(bridge, gb.RELEASE_PROGRAM, a)
        return bool(live) and live["entry"] == a and live["signature"] == item["signature"] and \
            sg.read_variables(bridge, gb.RELEASE_PROGRAM, a) == item["parameters"]
    return gl.reads_back(bridge, item)


def apply(root: Path, plan_path: Path, bridge, *, dry_run: bool, today: str | None = None) -> dict:
    plan = load_plan(plan_path, root)
    record = names.read_record(root)
    pending = names.unsaved(record)
    if pending and not dry_run:
        raise Refused(f"{names.RECORD.as_posix()} holds {len(pending)} unsaved changes: save and --confirm-saved first")
    check = names.preflight(bridge)
    if not check["ok"]:
        raise Refused("preflight failed: " + "; ".join(check["errors"]))
    (root / OUT).mkdir(parents=True, exist_ok=True)
    used = [int(m[1]) for p in (root / OUT).glob("plan.apply-*.json") if (m := re.search(r"-(\d+)\.json$", p.name))]
    out = root / OUT / ("plan.dry-run.json" if dry_run else f"plan.apply-{max(used, default=0) + 1:03d}.json")
    applier = Applier(bridge, plan, None, dry_run, recorded=set(record), record=record)
    stopped = kind = None
    try:
        applier.run()
    except (Stop, gb.BridgeError) as exc:
        stopped, kind = str(exc), type(exc).__name__
    finally:
        replaced = [record[k] for i in applier.written if (k := (i["address"], i["applied"])) in record]
        if not dry_run and applier.written:
            names.update_record(root, applier.written, today or _dt.date.today().isoformat(), out.name)
    result = {"plan": plan_path.name, "plan_sha256": plan["plan_sha256"], "dry_run": dry_run, "stopped": stopped,
              "stop_kind": kind, "saved": False, "checks": applier.checks, "sent": [] if dry_run else bridge.sent,
              "written": applier.written, "would_write": applier.would,
              "attempted": [] if dry_run else applier.attempted, "remove_by_hand": [], "replaced_rows": replaced,
              "counts": dict(sorted(Counter(w["applied"] for w in (applier.would if dry_run else applier.written)).items())),
              "unchanged": dict(sorted(applier.unchanged.items())), "analysis_changes": applier.analysis_changes,
              "differences_after_the_stop": applier.after_stop}
    out.write_text(canonical(result), encoding="utf-8", newline="\n")
    result["report"] = out.name
    return result


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--root", type=Path, default=HERE.parents[1])
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--plan", action="store_true")
    mode.add_argument("--apply", type=Path, metavar="PLAN")
    mode.add_argument("--confirm-saved", type=Path, metavar="REPORT")
    mode.add_argument("--discard-unsaved", type=Path, metavar="REPORT")
    parser.add_argument("--lane", choices=sorted(lanes.LANES), default=lanes.RELEASE.name)
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--yes", action="store_true")
    parser.add_argument("--url")
    args = parser.parse_args(argv)
    root = args.root.resolve()
    use_lane(args.lane)
    try:
        if args.apply:
            if args.dry_run == args.yes:
                raise Refused("--apply needs exactly one of --dry-run and --yes")
            bridge = gb.Bridge(args.url, read_only=args.dry_run, writes=gb.TYPE_EDIT_WRITES)
            result = apply(root, args.apply.resolve(), bridge, dry_run=args.dry_run)
            print(json.dumps({k: result[k] for k in ("report", "dry_run", "stopped", "stop_kind", "counts", "unchanged",
                                                     "checks")}, indent=1))
            return 1 if result["stopped"] else 0
        bridge = gb.Bridge(args.url, read_only=True)
        check = names.preflight(bridge)
        if not check["ok"]:
            raise Refused("preflight failed: " + "; ".join(check["errors"]))
        if args.confirm_saved:
            print(json.dumps(names.confirm_saved(root, args.confirm_saved.resolve(), bridge, reads_back=reads_back)))
        elif args.discard_unsaved:
            print(json.dumps(names.discard_unsaved(root, args.discard_unsaved.resolve(), bridge, reads_back=reads_back)))
        else:
            plan = build_plan(root, bridge)
            (root / OUT).mkdir(parents=True, exist_ok=True)
            path = root / OUT / "plan.json"
            path.write_text(canonical(plan), encoding="utf-8", newline="\n")
            print(json.dumps({"steps": len(plan["steps"]), "layouts": len(plan["layouts"]), "grown": len(plan["grown"]),
                              "objects": dict(Counter(e["type"]["name"] for e in plan["entries"])),
                              "comments": sum(bool(e["comment"]) for e in plan["entries"]),
                              "prototypes": [p["after"] for p in plan["prototypes"]]}, indent=1))
            print(f"wrote {path.relative_to(root).as_posix()}")
        return 0
    except (Refused, gb.BridgeError) as exc:
        print(f"refused: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
