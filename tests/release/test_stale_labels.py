"""Stage 3 globals, the stale rule (the user's decision of 2026-12-03): a data label the lane laid from a
pair the map has corrected since is removed while it is still as laid; its plate line goes; types stay."""
from __future__ import annotations

import importlib.util
import subprocess
from pathlib import Path

import pytest

import ghidra_bridge as gb
import globals as gl
import globaltypes as gt
import names
from fake_globals import FakeGlobals
from test_globals import HEADER, OWNER, ROWS, make_ghidra, make_root, maprow, reader_for

BEFORE_THE_RULE = "94069420"  # the last commit whose globals.py has no stale rule

OLD = 0x4001C0  # the lane's label from a pair the map no longer has (the row is new now)
MOVED_FROM, MOVED_TO = 0x4001D0, 0x4001E0  # a name the map moved to another release address
OLD_SOURCE = "p 0x300200 g_old (deviating)"
OLD_PLATE = ("Release data map: deviating pair with prototype 0x300200 g_old (evidence operand-aligned:1; "
             "flags single-aligned, size-unconfirmed)")
MOVED_SOURCE = "p 0x300210 g_moved (deviating)"
MOVED_PLATE = "Release data map: deviating pair with prototype 0x300210 g_moved (evidence operand-aligned:1; flags none)"
TYPE_LINE = "Type from code evidence -> /int, 4 bytes"


@pytest.fixture(autouse=True)
def quick_settle(monkeypatch):
    monkeypatch.setattr(names, "QUIET_SECONDS", 0.0)
    monkeypatch.setattr(names, "POLL_SECONDS", 0.0)


def newrow(release: int) -> dict:
    return dict(maprow(release, "-", 0, "-", "-", cls="new", evidence="code:3"), prototype_address="-",
                prototype_size="-", release_size="-", owner_file=OWNER)


def write_record(root, rows: list[tuple]) -> None:
    """rows: (address, applied, value, source, date, state)."""

    text = "\t".join(names.RECORD_COLUMNS) + "\n" + "".join("\t".join(r) + "\n" for r in rows)
    (root / names.RECORD).write_text(text, encoding="utf-8", newline="\n")


def world(tmp_path, *, moved=False, record=None, plate=OLD_PLATE, live_old=("g_old",)):
    g = make_ghidra()
    r = g.release
    rows = list(ROWS) + [newrow(OLD)]
    if live_old:
        r.labels[OLD] = list(live_old)
    r.refs_to[OLD] = ["From 00200020 in f [READ]"]
    if plate is not None:
        r.plates[OLD] = plate
    recorded = [(hex(OLD), gl.LABEL, "g_old", OLD_SOURCE, "2026-11-27", "saved 2026-11-27"),
                (hex(OLD), gl.COMMENT, OLD_PLATE, OLD_SOURCE, "2026-11-27", "saved 2026-11-27")]
    if moved:
        rows += [newrow(MOVED_FROM), maprow(MOVED_TO, 4, 0x300210, 4, "g_moved", evidence="settled:1", flags="settled")]
        g.prototype.labels[0x300210] = ["g_moved"]
        r.labels[MOVED_FROM] = ["g_moved"]
        r.plates[MOVED_FROM] = MOVED_PLATE
        r.refs_to[MOVED_FROM] = ["From 00200030 in f [READ]"]
        recorded += [(hex(MOVED_FROM), gl.LABEL, "g_moved", MOVED_SOURCE, "2026-11-27", "saved 2026-11-27"),
                     (hex(MOVED_FROM), gl.COMMENT, MOVED_PLATE, MOVED_SOURCE, "2026-11-27", "saved 2026-11-27")]
    root = make_root(tmp_path, rows)
    write_record(root, record if record is not None else recorded)
    plan = gl.build_plan(root, reader_for(g), "gamez/zTest", image=r.image)
    return g, root, plan, gl.write_plan(root, plan)


def stale_at(plan, address):
    found = [s for s in plan["stale_labels"] if s["address"] == hex(address)]
    assert len(found) == 1, plan["stale_labels"]
    return found[0]


def dry(g):
    d = FakeGlobals(read_only=True)
    d.prototype, d.release = g.prototype, g.release
    return d


# --- the plan ----------------------------------------------------------------------------------

def test_a_stale_label_is_planned_for_removal_with_its_plate(tmp_path):
    g, root, plan, path = world(tmp_path)
    s = stale_at(plan, OLD)
    assert s["why"].startswith("the data map has the address as new now")
    seen = {"source_pair": OLD_SOURCE, "date": "2026-11-27", "state": "saved 2026-11-27"}
    assert s["labels"] == [{"name": "g_old", "kind": gl.LABEL, "source_pair": OLD_SOURCE, "action": "remove",
                            "reason": None, "record_row": dict(seen, value="g_old")}]
    assert s["comment"] == {"text": "", "before": OLD_PLATE, "recorded": OLD_PLATE,
                            "record_row": dict(seen, value=OLD_PLATE)}
    assert s["comment_action"].startswith("remove")
    assert plan["schema_version"] == 2
    assert plan["summary"]["stale_labels"] == {"addresses": 1, "labels_to_remove": 1, "labels_left": {},
                                               "comments_to_correct": 1, "comments_left": {}, "types_by_hand": 0}
    md = path.with_suffix(".md").read_text(encoding="utf-8")
    assert "## Labels this lane applied that the map no longer supports" in md and "`g_old`" in md


def test_the_other_summary_numbers_do_not_move(tmp_path):
    g = make_ghidra()
    base = gl.build_plan(make_root(tmp_path / "a"), reader_for(g), "gamez/zTest", image=g.release.image)
    _, _, plan, _ = world(tmp_path / "b")
    before = {k: v for k, v in base["summary"].items() if k not in ("stale_labels", "not_named_rows")}
    after = {k: v for k, v in plan["summary"].items() if k not in ("stale_labels", "not_named_rows")}
    assert before == after and base["summary"]["stale_labels"]["addresses"] == 0


# --- the apply ---------------------------------------------------------------------------------

def test_dry_run_apply_record_confirm_and_replan(tmp_path):
    g, root, plan, path = world(tmp_path)
    result = gl.apply(root, path, dry(g), dry_run=True)
    assert result["stopped"] is None
    first = [(w["address"], w["endpoint"], w["applied"]) for w in result["would_write"]][:2]
    assert first == [(hex(OLD), "delete_label", gl.REMOVED[gl.LABEL]), (hex(OLD), "set_comment", gl.REMOVED[gl.COMMENT])]
    assert result["would_write"][0]["body"] == {"address": hex(OLD), "name": "g_old"}
    assert result["counts"][gl.REMOVED[gl.LABEL]] == 1 and result["counts"][gl.REMOVED[gl.COMMENT]] == 1

    applied = gl.apply(root, path, g, dry_run=False, today="2026-12-03")
    assert applied["stopped"] is None, applied["stopped"]
    assert OLD not in g.release.labels and g.release.plates[OLD] == ""
    assert g.sent[0]["endpoint"] == "delete_label" and g.sent[0]["response"]["deleted_names"] == ["g_old"]
    rows = names.read_record(root)
    removed = rows[(hex(OLD), gl.REMOVED[gl.LABEL])]
    assert removed["value"] == "g_old" and removed["source_pair"] == "stale: " + OLD_SOURCE
    assert removed["state"] == f"unsaved {applied['report']}"
    assert rows[(hex(OLD), gl.REMOVED[gl.COMMENT])]["value"] == OLD_PLATE
    assert rows[(hex(OLD), gl.LABEL)]["state"] == "saved 2026-11-27"  # history stays
    assert gl.superseded(rows, (hex(OLD), gl.LABEL)) and gl.superseded(rows, (hex(OLD), gl.COMMENT))

    done = gl.confirm_saved(root, root / gl.OUT / applied["report"], reader_for(g), today="2026-12-03")
    assert done["confirmed"] >= 2
    assert names.read_record(root)[(hex(OLD), gl.REMOVED[gl.LABEL])]["state"] == "saved 2026-12-03"
    again = gl.build_plan(root, reader_for(g), "gamez/zTest", image=g.release.image)
    assert again["stale_labels"] == []  # the removal supersedes the old rows
    assert hex(OLD) not in gt.named_globals(root)


def test_discard_after_a_close_without_saving(tmp_path):
    g, root, plan, path = world(tmp_path)
    applied = gl.apply(root, path, g, dry_run=False, only=frozenset({hex(OLD)}))
    report = root / gl.OUT / applied["report"]
    with pytest.raises(names.Refused, match="still in the program"):
        gl.discard_unsaved(root, report, reader_for(g))
    g.release.labels[OLD] = ["g_old"]  # closed without saving: the label and plate are back
    g.release.plates[OLD] = OLD_PLATE
    assert gl.discard_unsaved(root, report, reader_for(g))["discarded"] == 2
    assert not gl.superseded(names.read_record(root), (hex(OLD), gl.LABEL))


def test_a_moved_name_is_removed_before_it_is_laid_again(tmp_path):
    g, root, plan, path = world(tmp_path, moved=True)
    assert stale_at(plan, MOVED_FROM)["labels"][0]["action"] == "remove"
    to = next(e for e in plan["entries"] if e["address"] == hex(MOVED_TO))
    assert [l["name"] for l in to["labels"]] == ["g_moved"]
    result = gl.apply(root, path, dry(g), dry_run=True)
    order = [(w["address"], w["endpoint"]) for w in result["would_write"]]
    assert order.index((hex(MOVED_FROM), "delete_label")) < order.index((hex(MOVED_TO), "create_label"))
    # a pilot of the new address alone would put the name at two addresses
    alone = gl.apply(root, path, g, dry_run=False, only=frozenset({hex(MOVED_TO)}))
    assert alone["stop_kind"] == "StopBefore" and f"add --only {hex(MOVED_FROM)}" in alone["stopped"] and g.sent == []
    both = gl.apply(root, path, g, dry_run=False, only=frozenset({hex(MOVED_TO), hex(MOVED_FROM)}))
    assert both["stopped"] is None, both["stopped"]
    assert [x["endpoint"] for x in g.sent][:2] == ["delete_label", "set_comment"]
    assert MOVED_FROM not in g.release.labels and g.release.labels[MOVED_TO] == ["g_moved"]


def test_a_hand_renamed_label_is_left_alone(tmp_path):
    g, root, plan, path = world(tmp_path, live_old=("UserName2",))
    s = stale_at(plan, OLD)
    assert s["labels"][0]["action"] is None and "changed or removed by hand" in s["labels"][0]["reason"]
    assert plan["summary"]["stale_labels"]["labels_left"] == {"changed by hand": 1}
    result = gl.apply(root, path, g, dry_run=False)
    assert all(x["body"].get("name") != "g_old" for x in g.sent if x["endpoint"] == "delete_label")
    assert g.release.labels[OLD] == ["UserName2"]
    assert {"address": hex(OLD), "applied": gl.LABEL, "value": "g_old", "reason": s["labels"][0]["reason"]} \
        in result["stale_left"]


def test_a_hand_edited_plate_is_left_alone(tmp_path):
    g, root, plan, path = world(tmp_path, plate="someone's note")
    s = stale_at(plan, OLD)
    assert s["comment"] is None and "changed by hand" in s["comment_reason"]
    assert s["labels"][0]["action"] == "remove"


def test_a_stale_plate_keeps_the_type_lines_and_a_stale_type_is_left_by_hand(tmp_path):
    record = [(hex(OLD), gl.LABEL, "g_old", OLD_SOURCE, "2026-11-27", "saved 2026-11-27"),
              (hex(OLD), gl.COMMENT, OLD_PLATE, OLD_SOURCE, "2026-11-27", "saved 2026-11-27"),
              (hex(OLD), gl.TYPE, "int (/int, 4 bytes)", OLD_SOURCE, "2026-11-27", "saved 2026-11-27")]
    g, root, plan, path = world(tmp_path, record=record, plate=OLD_PLATE + "\n" + TYPE_LINE)
    g.release.data[OLD] = ("int", 4)
    s = stale_at(plan, OLD)
    assert s["comment"]["text"] == TYPE_LINE and s["comment_action"].startswith("rewrite")
    assert s["types"][0]["value"] == "int (/int, 4 bytes)" and s["types"][0]["reason"].startswith("by hand")
    result = gl.apply(root, path, g, dry_run=False)
    assert result["stopped"] is None, result["stopped"]
    assert g.release.plates[OLD] == TYPE_LINE and g.release.data[OLD] == ("int", 4)  # the data stays
    assert any(x["applied"] == gl.TYPE and x["reason"].startswith("by hand") for x in result["stale_left"])
    assert all(x["endpoint"] != "apply_data_type" or x["body"]["address"] != hex(OLD) for x in g.sent)


def test_an_unsaved_row_is_left_and_the_moved_name_waits(tmp_path):
    record = [(hex(MOVED_FROM), gl.LABEL, "g_moved", MOVED_SOURCE, "2026-11-27", "unsaved plan-x.apply-001.json")]
    g, root, plan, path = world(tmp_path, moved=True, record=record)
    s = stale_at(plan, MOVED_FROM)
    assert s["labels"][0]["action"] is None and s["labels"][0]["reason"].startswith("the record row is unsaved")
    to = next(e for e in plan["entries"] if e["address"] == hex(MOVED_TO))
    assert to["labels"] == [] and to["label_reason"].startswith(f"the lane's stale label g_moved stays at {hex(MOVED_FROM)}")
    assert to["comment"] is None
    with pytest.raises(names.Refused, match="unsaved"):
        gl.apply(root, path, g, dry_run=False)


def test_code_at_the_address_leaves_the_label(tmp_path):
    g2, root, plan, path = world(tmp_path)
    g2.release.add(OLD, OLD + 0xF, "zbar")
    again = gl.build_plan(root, reader_for(g2), "gamez/zTest", image=g2.release.image)
    s = stale_at(again, OLD)
    assert s["labels"][0]["action"] is None and s["labels"][0]["reason"].startswith("a release function holds")
    assert s["comment"] is None and s["comment_reason"].startswith("a release function holds")


def test_a_label_that_changed_after_the_plan_stops_before(tmp_path):
    g, root, plan, path = world(tmp_path)
    g.release.labels[OLD] = ["Renamed"]
    result = gl.apply(root, path, g, dry_run=False)
    assert result["stop_kind"] == "StopBefore" and "g_old the plan would remove is not there now" in result["stopped"]
    assert g.sent == []


def test_a_delete_that_answers_otherwise_stops_after(tmp_path):
    g, root, plan, path = world(tmp_path)
    g.post_delete_label = lambda p, d: {"success": False, "deleted_count": 0, "deleted_names": []}
    result = gl.apply(root, path, g, dry_run=False)
    assert result["stop_kind"] == "StopAfter" and "delete_label at 0x4001c0 answered" in result["stopped"]
    assert result["written"] == [] and (hex(OLD), gl.REMOVED[gl.LABEL]) not in names.read_record(root)


def test_a_label_of_the_name_in_another_namespace_goes_too_and_stops_the_run(tmp_path):
    g, root, plan, path = world(tmp_path)
    g.release.ns_labels = {OLD: ["g_old"]}  # e.g. Inner::g_old: list_globals does not show it
    assert stale_at(plan, OLD)["labels"][0]["action"] == "remove"  # nothing the plan can read tells
    result = gl.apply(root, path, g, dry_run=False)
    assert result["stop_kind"] == "StopAfter" and "deleted 2 labels" in result["stopped"]
    assert "close the program without saving, --discard-unsaved this report" in result["stopped"]
    assert result["written"] == [] and [a["applied"] for a in result["attempted"]] == [gl.REMOVED[gl.LABEL]]
    assert not any(k[1] in gl.REMOVED.values() for k in names.read_record(root))
    g.release.labels[OLD], g.release.ns_labels[OLD] = ["g_old"], ["g_old"]  # closed without saving
    assert gl.discard_unsaved(root, root / gl.OUT / result["report"], reader_for(g))["discarded"] == 0


# --- the client and the record rule --------------------------------------------------------------

def test_the_client_sends_delete_label_with_one_name_only():
    g = FakeGlobals()
    for body in ({"address": "0x400000"}, {"address": "0x400000", "name": ""}, {"address": "0x400000", "name": " "},
                 {"address": "0x400000", "name": "x", "extra": 1}):
        with pytest.raises(gb.WriteRefused):
            g.write("delete_label", gb.RELEASE_PROGRAM, **body)
    with pytest.raises(gb.WriteRefused):
        g.write("delete_label", gb.PROTOTYPE_PROGRAM, address="0x400000", name="x")
    assert g.sent == []
    assert "delete_label" in gb.GLOBALS_WRITES
    assert all("delete_label" not in s for s in (gb.WRITES, gb.GLOBALTYPES_WRITES, gb.RTTI_WRITES, gb.CLEAR_WRITES,
                                                 gb.SIGNATURE_WRITES, gb.STARTS_WRITES, gb.REFERENCE_WRITES))


def test_superseded_reads_values_not_dates():
    rows = {("0x1", gl.LABEL): {"value": "g_old", "date": "2026-12-05"},
            ("0x1", gl.REMOVED[gl.LABEL]): {"value": "g_old", "date": "2026-12-03"}}
    assert gl.superseded(rows, ("0x1", gl.LABEL))  # a removal row stands only while it is the latest event
    rows[("0x1", gl.LABEL)] = {"value": "g_new", "date": "2026-11-01"}  # another name
    assert not gl.superseded(rows, ("0x1", gl.LABEL))


def test_drop_relaid_keeps_a_removal_written_later_in_the_same_run(tmp_path):
    root = make_root(tmp_path, ROWS)
    write_record(root, [("0x1", gl.LABEL, "x", "p 0x2 x (exact)", "2026-12-03", "saved 2026-12-03"),
                        ("0x1", gl.REMOVED[gl.LABEL], "x", "stale: p 0x2 x (exact)", "2026-12-03", "saved 2026-12-03")])
    label = {"address": "0x1", "applied": gl.LABEL, "value": "x"}
    removal = {"address": "0x1", "applied": gl.REMOVED[gl.LABEL], "value": "x"}
    assert gl.drop_relaid(root, [label, removal]) == 0
    assert gl.drop_relaid(root, [removal, label]) == 1
    assert ("0x1", gl.REMOVED[gl.LABEL]) not in names.read_record(root)


# --- the reviewer's cases (r11) ----------------------------------------------------------------------

def write_map(root, rows):
    text = "\t".join(HEADER) + "\n" + "".join("\t".join(r[c] for c in HEADER) + "\n" for r in rows)
    (root / gl.DATA_MAP).write_text(text, encoding="utf-8", newline="\n")


def replan(root, g):
    plan = gl.build_plan(root, reader_for(g), "gamez/zTest", image=g.release.image)
    return plan, gl.write_plan(root, plan)


def deletes(g):
    return [x["body"] for x in g.sent if x["endpoint"] == "delete_label"]


def confirm(root, g, result, day):
    return gl.confirm_saved(root, root / gl.OUT / result["report"], reader_for(g), today=day)


OLD_PAIR = maprow(OLD, 4, 0x300200, 4, "g_old", "deviating", "operand-aligned:1", "single-aligned,size-unconfirmed")


@pytest.mark.parametrize("second_day", ["2026-12-03", "2026-12-04"])
def test_a_come_back_is_the_lanes_again_and_stale_again_later(tmp_path, second_day):
    g, root, plan, path = world(tmp_path)
    confirm(root, g, gl.apply(root, path, g, dry_run=False, today="2026-12-03"), "2026-12-03")
    g.prototype.labels[0x300200] = ["g_old"]
    write_map(root, list(ROWS) + [OLD_PAIR])  # the map returns to the old pair (the same day, or later)
    plan, path = replan(root, g)
    assert plan["stale_labels"] == []
    assert [l["name"] for l in next(e for e in plan["entries"] if e["address"] == hex(OLD))["labels"]] == ["g_old"]
    result = gl.apply(root, path, g, dry_run=False, today=second_day)
    assert result["stopped"] is None, result["stopped"]
    rows = names.read_record(root)
    assert (hex(OLD), gl.REMOVED[gl.LABEL]) not in rows and (hex(OLD), gl.REMOVED[gl.COMMENT]) not in rows
    confirm(root, g, result, second_day)
    rows = names.read_record(root)
    assert not gl.superseded(rows, (hex(OLD), gl.LABEL)) and hex(OLD) in gt.named_globals(root)
    write_map(root, list(ROWS) + [newrow(OLD)])  # and the pair goes again
    plan, path = replan(root, g)
    assert stale_at(plan, OLD)["labels"][0]["action"] == "remove"
    g.sent.clear()
    result = gl.apply(root, path, g, dry_run=False, today=second_day)
    assert result["stopped"] is None and deletes(g) == [{"address": hex(OLD), "name": "g_old"}]


def test_a_plan_older_than_the_record_stops_before(tmp_path):
    g, root, plan, path = world(tmp_path)
    write_record(root, [(hex(OLD), gl.LABEL, "g_old", OLD_SOURCE, "2026-11-27", "saved 2026-11-27"),
                        (hex(OLD), gl.COMMENT, OLD_PLATE, OLD_SOURCE, "2026-11-27", "saved 2026-11-27"),
                        (hex(OLD), gl.REMOVED[gl.LABEL], "g_old", "stale: " + OLD_SOURCE, "2026-12-03",
                         "saved 2026-12-03")])  # removed and saved meanwhile; then g_old laid there by hand
    result = gl.apply(root, path, g, dry_run=False)
    assert result["stop_kind"] == "StopBefore" and "is not the one the plan read" in result["stopped"]
    assert g.sent == []
    write_record(root, [(hex(OLD), gl.LABEL, "g_old", OLD_SOURCE, "2026-11-28", "saved 2026-11-28"),
                        (hex(OLD), gl.COMMENT, OLD_PLATE, OLD_SOURCE, "2026-11-27", "saved 2026-11-27")])
    assert gl.apply(root, path, g, dry_run=False)["stop_kind"] == "StopBefore" and g.sent == []  # another date


def test_a_held_entry_leaves_the_stale_plate_to_the_rule(tmp_path):
    rec = [(hex(OLD), gl.LABEL, "g_old", OLD_SOURCE, "2026-11-27", "saved 2026-11-27"),
           (hex(OLD), gl.COMMENT, OLD_PLATE, OLD_SOURCE, "2026-11-27", "saved 2026-11-27"),
           (hex(MOVED_FROM), gl.LABEL, "g_moved", MOVED_SOURCE, "2026-11-27", "unsaved x.json")]
    g, root, plan, path = world(tmp_path, moved=True, record=rec)
    write_map(root, list(ROWS) + [newrow(MOVED_FROM), maprow(OLD, 4, 0x300210, 4, "g_moved", evidence="settled:1",
                                                             flags="settled")])
    plan, path = replan(root, g)
    e = next(e for e in plan["entries"] if e["address"] == hex(OLD))
    assert e["labels"] == [] and e["label_reason"].startswith("the lane's stale label g_moved stays")
    s = stale_at(plan, OLD)
    assert s["labels"][0]["action"] == "remove"
    assert s["comment"]["text"] == "" and s["comment_action"].startswith("remove")  # not handed to the held entry


def test_a_mangled_stale_label_and_its_readable_one(tmp_path):
    rec = [(hex(OLD), gl.LABEL, "CX::g_old", OLD_SOURCE, "2026-11-27", "saved 2026-11-27"),
           (hex(OLD), gl.MANGLED, "g_old__2CX", OLD_SOURCE, "2026-11-27", "saved 2026-11-27"),
           (hex(OLD), gl.COMMENT, OLD_PLATE, OLD_SOURCE, "2026-11-27", "saved 2026-11-27")]
    g, root, plan, path = world(tmp_path, record=rec, live_old=("CX::g_old", "g_old__2CX"))
    assert [(l["kind"], l["action"]) for l in stale_at(plan, OLD)["labels"]] == [(gl.LABEL, "remove"), (gl.MANGLED, "remove")]
    result = gl.apply(root, path, g, dry_run=False, check_every=1, today="2026-12-03")
    assert result["stopped"] is None, result["stopped"]
    assert deletes(g) == [{"address": hex(OLD), "name": "CX::g_old"}, {"address": hex(OLD), "name": "g_old__2CX"}]
    rows = names.read_record(root)
    assert rows[(hex(OLD), gl.REMOVED[gl.MANGLED])]["value"] == "g_old__2CX"
    assert gl.superseded(rows, (hex(OLD), gl.MANGLED)) and OLD not in g.release.labels


def test_batch_runs_the_stale_corrections_first(tmp_path):
    g, root, plan, path = world(tmp_path, moved=True)
    first = gl.apply(root, path, g, dry_run=False, batch=1, today="2026-12-03")
    assert first["batch_full"] and {w["address"] for w in first["written"]} == {hex(OLD)}
    confirm(root, g, first, "2026-12-03")
    plan, path = replan(root, g)
    second = gl.apply(root, path, g, dry_run=False, batch=2, today="2026-12-03")
    order = [(w["address"], w["applied"]) for w in second["written"]]
    assert order[:2] == [(hex(MOVED_FROM), gl.REMOVED[gl.LABEL]), (hex(MOVED_FROM), gl.REMOVED[gl.COMMENT])]
    assert sum(1 for a, ls in g.release.labels.items() if "g_moved" in ls) <= 1


def test_other_cases_of_the_review(tmp_path):
    # a user label beside the lane's: only the lane's goes
    g, root, plan, path = world(tmp_path / "a", live_old=("UserX", "g_old"))
    assert gl.apply(root, path, g, dry_run=False)["stopped"] is None and g.release.labels[OLD] == ["UserX"]
    # the name is a function's elsewhere: only the label goes
    g, root, plan, path = world(tmp_path / "b")
    g.release.add(0x400140, 0x40015F, "g_old")
    plan, path = replan(root, g)
    assert gl.apply(root, path, g, dry_run=False)["stopped"] is None and 0x400140 in g.release.functions
    assert deletes(g) == [{"address": hex(OLD), "name": "g_old"}]
    # a function at the address after the plan: nothing sent
    g, root, plan, path = world(tmp_path / "c")
    g.release.add(OLD, OLD + 0xF, "zbar")
    assert gl.apply(root, path, g, dry_run=False)["stop_kind"] == "StopBefore" and g.sent == []
    # rows of other steps are never stale
    for kind in ("data-label-rtti", "label", "data-type-dwarf"):
        g, root, plan, path = world(tmp_path / kind, record=[(hex(OLD), kind, "g_old", OLD_SOURCE, "2026-11-27",
                                                               "saved 2026-11-27")])
        assert plan["stale_labels"] == []
    # a withheld pair of the same address keeps the label
    g, root, plan, path = world(tmp_path / "d")
    write_map(root, list(ROWS) + [maprow(OLD, 4, 0x300200, 4, "g_old", withhold="bytes differ")])
    assert replan(root, g)[0]["stale_labels"] == []


def test_without_stale_labels_the_plan_and_writes_equal_the_tool_before_the_rule(tmp_path):
    """The tool as it was before the stale rule (commit 94069420): the same plan apart from the schema
    and the new key, and the same dry-run writes."""

    repo = Path(__file__).resolve().parents[2]
    try:
        text = subprocess.run(["git", "show", f"{BEFORE_THE_RULE}:tools/release/globals.py"], cwd=repo,
                              capture_output=True, text=True, encoding="utf-8", check=True).stdout
    except (OSError, subprocess.CalledProcessError):
        pytest.skip(f"git history with {BEFORE_THE_RULE} is not available")
    (tmp_path / "old").mkdir()
    module = tmp_path / "old" / "globals_before_rule.py"
    module.write_text(text, encoding="utf-8")
    spec = importlib.util.spec_from_file_location("globals_before_rule", module)
    old = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(old)
    for with_record in (False, True):
        g = make_ghidra()
        root = make_root(tmp_path / str(with_record))
        if with_record:  # a row of this step whose pair stands, and a row of another step
            write_record(root, [("0x400000", gl.LABEL, "CFoo::m_Count", "p 0x300000 m_Count__4CFoo (exact)",
                                 "2026-11-27", "saved 2026-11-27"),
                                ("0x400054", "data-label-rtti", "x", "release RTTI", "2026-11-27", "saved 2026-11-27")])
        a = old.build_plan(root, reader_for(g), "gamez/zTest", image=g.release.image)
        b = gl.build_plan(root, reader_for(g), "gamez/zTest", image=g.release.image)
        assert a["schema_version"] == 1 and b["schema_version"] == 2 and b["stale_labels"] == []
        assert set(b) - set(a) == {"stale_labels"}
        assert all(a[k] == b[k] for k in a if k not in ("schema_version", "summary", "plan_sha256"))
        assert {k: v for k, v in b["summary"].items() if k != "stale_labels"} == a["summary"]
        pa = old.write_plan(root, a)
        kept = pa.with_name("before-rule.json")
        kept.write_text(pa.read_text(encoding="utf-8"), encoding="utf-8")
        wa = old.apply(root, kept, reader_for(g), dry_run=True)["would_write"]
        wb = gl.apply(root, gl.write_plan(root, b), reader_for(g), dry_run=True)["would_write"]
        assert wa == wb and wb
        with pytest.raises(gl.Refused):
            gl.load_plan(kept, root)  # the new tool refuses a schema 1 plan
