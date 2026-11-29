"""The lane's own names, labels and signatures from pairs the map has corrected since, against a fake bridge."""
from __future__ import annotations

import pytest

import ghidra_bridge as gb
import names
import signatures as sg
from fake_ghidra import FakeGhidra
from test_names import image_for, make_root, row
from test_signatures import proto_image_for

OLD = "0x300000 DumpLog__7COutputFPCc (exact)"
ROWS = [
    row(0x200000, 0x10, "deviating", 0x300010, "zUtilInit__FPCc"),  # the lane's stale name: corrected
    row(0x200010, 0x10, "deviating", 0x300020, "Bar__Fv"),          # analysis named it: untouched
    row(0x200020, 0x10, "deviating", 0x300030, "Same__Fv"),         # the lane's name, pair unchanged: untouched
    row(0x200030, 0x10, "new"),                                     # stale, the present class gets no name
    row(0x200040, 0x10, "deviating", 0x300050, "Keep__Fi"),         # the lane's prototype, pair unchanged
]
PROTO = {0x300000: "COutput::DumpLog", 0x300010: "zUtilInit", 0x300020: "Bar", 0x300030: "Same",
         0x300040: "CBad::Thing", 0x300050: "Keep"}
DUMPLOG_SIG = "void __stdcall COutput::DumpLog(char * filename) [storage filename=a0_lo:4]"


@pytest.fixture(autouse=True)
def quick_settle(monkeypatch):
    monkeypatch.setattr(names, "QUIET_SECONDS", 0.0)
    monkeypatch.setattr(names, "POLL_SECONDS", 0.0)


def record_row(address, applied, value, pair):
    return {"release_address": address, "applied": applied, "value": value, "source_pair": pair,
            "date": "2026-11-26", "state": "saved 2026-11-26"}


def setup(tmp_path):
    g = FakeGhidra()
    p, r = g.prototype, g.release
    for address, name in PROTO.items():
        p.add(address, address + 0xF, name)
    p.sign(0x300010, "void", "__stdcall", [("char *", "name")])
    p.sign(0x300050, "int", "__stdcall", [("int", "a")])
    for address, name in ((0x200000, "COutput::DumpLog"), (0x200010, "AnalysisName"), (0x200020, "OldName"),
                          (0x200030, "CBad::Thing"), (0x200040, "Keep")):
        r.add(address, address + 0xF, name)
    r.labels[0x200000] = ["DumpLog__7COutputFPCc", "LAB_keep"]  # several labels at the entry
    r.labels[0x200030] = ["Thing__4CBadFv"]
    r.sign(0x200000, "void", "__stdcall", [("char *", "filename")])
    r.sign(0x200030, "int", "__stdcall", [])
    r.sign(0x200040, "int", "__stdcall", [("int", "b")])
    r.image = image_for(ROWS)
    root = make_root(tmp_path, ROWS)
    thing = "0x300040 Thing__4CBadFv (exact)"
    rows = [record_row("0x200000", "name", "COutput::DumpLog", OLD),
            record_row("0x200000", "label", "DumpLog__7COutputFPCc", OLD),
            record_row("0x200000", "prototype", DUMPLOG_SIG, OLD),
            record_row("0x200020", "name", "OldName", "0x300030 Same__Fv (deviating)"),
            record_row("0x200030", "name", "CBad::Thing", thing),
            record_row("0x200030", "label", "Thing__4CBadFv", thing),
            record_row("0x200030", "prototype", "int __stdcall CBad::Thing(void)", thing),
            record_row("0x200040", "prototype", "int __stdcall Keep(int b) [storage b=a0_lo:4]",
                       "0x300050 Keep__Fi (deviating)")]
    names.write_record(root, {(x["release_address"], x["applied"]): x for x in rows})
    return root, g


def reader_for(g):
    reader = FakeGhidra(read_only=True)
    reader.prototype, reader.release = g.prototype, g.release
    return reader


def names_plan(root, g):
    plan = names.build_plan(root, reader_for(g), None, image=g.release.image)
    return plan, names.write_plan(root, plan)


def test_pair_changed_rules():
    present = row(0x200000, 0x10, "deviating", 0x300010, "zUtilInit__FPCc")
    assert names.pair_changed(OLD, present)
    assert not names.pair_changed("0x300010 zUtilInit__FPCc (exact)", present)  # only the class changed
    assert names.pair_changed("0x300010 zUtilInit__FPCc (exact)", dict(present, **{"class": "unsure"}))
    assert not names.pair_changed("0x300010 zUtilInit__FPCc (unsure)", dict(present, **{"class": "unsure"}))
    assert names.pair_changed(OLD, row(0x200000, 0x10, "new")) and names.pair_changed(OLD, None)
    assert not names.pair_changed("new", row(0x200000, 0x10, "new"))


def test_the_lane_corrects_its_own_stale_names_and_leaves_others(tmp_path):
    root, g = setup(tmp_path)
    plan, path = names_plan(root, g)
    by = {e["address"]: e for e in plan["entries"]}
    a = by["0x200000"]
    assert (a["name"], a["label"], a["previous_name"]) == ("zUtilInit", "zUtilInit__FPCc", None)
    assert (a["stale"]["name_action"], a["stale"]["label_action"], a["stale"]["label_to"]) == (
        "rename", "rename", "zUtilInit__FPCc")
    assert "replaces the lane's earlier name COutput::DumpLog (from the pair with 0x300000, corrected in the map)" \
        in a["plate"]
    # a name analysis gave on a pair that is not exact: the old guard
    assert by["0x200010"]["name"] is None and "Ghidra already names it AnalysisName" in by["0x200010"]["name_reason"]
    # the lane's name whose pair the map still has: the old guard too
    assert by["0x200020"]["name"] is None and "stale" not in by["0x200020"]
    assert "Ghidra already names it OldName" in by["0x200020"]["name_reason"]
    # the present class gets no name: the DEFAULT name comes back, the label stays for the hand
    d = by["0x200030"]
    assert d["name"] == "FUN_00200030" and d["label"] is None and d["stale"]["name_action"] == "default"
    assert d["stale"]["label_action"].startswith("remove by hand")
    assert "replaces the lane's earlier name CBad::Thing (from the pair with 0x300040" in d["plate"]
    assert [s["address"] for s in plan["summary"]["stale_lane_names"]] == ["0x200000", "0x200030"]
    assert plan["summary"]["names_by_class"] == {"deviating": 2}  # zUtilInit, Keep; the DEFAULT name is no name

    result = names.apply(root, path, g, dry_run=False, today="2026-11-29")
    assert result["stopped"] is None and not result["side_effects"]
    sent = [(s["endpoint"], s["body"].get("new_name") or s["body"].get("name")) for s in result["sent"]
            if s["body"].get("function_address") in ("0x200000", "0x200030") or s["body"].get("address") in ("0x200000", "0x200030")]
    assert sent == [("rename_function_by_address", "zUtilInit"), ("rename_label", "zUtilInit__FPCc"), ("set_comment", None),
                    ("rename_function_by_address", "FUN_00200030"), ("set_comment", None)]
    r = g.release
    assert r.shown(0x200000) == "zUtilInit" and r.functions[0x200000]["ns"] is None  # global, flat
    assert r.labels[0x200000] == ["zUtilInit__FPCc", "LAB_keep"]  # the other label untouched
    assert r.functions[0x200030]["own"] is None and r.shown(0x200030) == "FUN_00200030"  # source DEFAULT
    assert r.labels[0x200030] == ["Thing__4CBadFv"]  # the lane deletes no label
    assert r.shown(0x200010) == "AnalysisName" and r.shown(0x200020) == "OldName"
    assert [x["address"] for x in result["stale_by_hand"]] == ["0x200030"]
    assert {(x["release_address"], x["applied"]) for x in result["replaced_rows"]} >= {
        ("0x200000", "name"), ("0x200000", "label"), ("0x200030", "name")}

    names.confirm_saved(root, root / names.OUT / result["report"], g, today="2026-11-29")
    record = names.read_record(root)
    assert record[("0x200000", "name")]["value"] == "zUtilInit"
    assert record[("0x200000", "label")]["value"] == "zUtilInit__FPCc"
    assert record[("0x200000", "name")]["source_pair"] == "0x300010 zUtilInit__FPCc (deviating)"
    assert record[("0x200030", "name")]["value"] == "FUN_00200030"
    # a later replan plans nothing new: the dry run would write nothing
    again, path = names_plan(root, g)
    assert names.apply(root, path, g, dry_run=True)["would_write"] == []
    assert [s["address"] for s in again["summary"]["stale_lane_names"]] == ["0x200030"]  # the label, by hand
    r.labels[0x200030] = []  # the coordinator removed it by hand
    assert names_plan(root, g)[0]["summary"]["stale_lane_names"] == []


def test_a_close_without_saving_restores_the_superseded_rows(tmp_path):
    import copy

    root, g = setup(tmp_path)
    before = names.read_record(root)
    closed = copy.deepcopy(g.release)  # the program as saved
    _, path = names_plan(root, g)
    result = names.apply(root, path, g, dry_run=False, today="2026-11-29")
    assert names.read_record(root)[("0x200000", "name")]["value"] == "zUtilInit"
    reopened = FakeGhidra(read_only=True)
    reopened.prototype, reopened.release = g.prototype, closed
    done = names.discard_unsaved(root, root / names.OUT / result["report"], reopened)
    assert done["restored"] >= 3 and names.read_record(root) == before


def test_a_dry_run_lists_the_corrections_without_sending(tmp_path):
    root, g = setup(tmp_path)
    _, path = names_plan(root, g)
    reader = reader_for(g)
    result = names.apply(root, path, reader, dry_run=True)
    would = [(w["address"], w["applied"], w["value"]) for w in result["would_write"] if w["applied"] != "plate"]
    assert would == [("0x200000", "name", "zUtilInit"), ("0x200000", "label", "zUtilInit__FPCc"),
                     ("0x200030", "name", "FUN_00200030"), ("0x200040", "label", "Keep__Fi")]  # the last: ordinary
    assert [w["endpoint"] for w in result["would_write"] if w["address"] == "0x200000"] == [
        "rename_function_by_address", "rename_label", "set_comment"]
    assert reader.sent == [] and g.release.shown(0x200000) == "COutput::DumpLog"


def test_signatures_replace_the_lanes_stale_prototype(tmp_path):
    root, g = setup(tmp_path)
    image = proto_image_for(ROWS)
    # before the names apply: the stale name stops the signature
    plan = sg.build_plan(root, reader_for(g), None, image=g.release.image, prototype_image=image, dwarf={})
    a = {e["address"]: e for e in plan["entries"]}["0x200000"]
    assert (a["action"], a["reason_group"]) == ("withheld", "stale-name")
    _, path = names_plan(root, g)
    names.confirm_saved(root, root / names.OUT / names.apply(root, path, g, dry_run=False)["report"], g)

    plan = sg.build_plan(root, reader_for(g), None, image=g.release.image, prototype_image=image, dwarf={})
    by = {e["address"]: e for e in plan["entries"]}
    a = by["0x200000"]
    assert (a["action"], a["replaces"]) == ("write", "void __stdcall zUtilInit(char * filename)")
    assert a["expected"]["signature"] == "void __stdcall zUtilInit(char * name)"
    clause = ("replaces the lane's earlier signature void __stdcall COutput::DumpLog(char * filename) "
              "(from the pair with 0x300000, corrected in the map)")
    assert names.SIGNATURE_CLAUSE in a["plate"]["after"] and clause in a["plate"]["after"]
    # the lane's prototype on an unchanged pair: the old guard
    assert by["0x200040"]["action"] == "withheld" and "the pair is not exact" in by["0x200040"]["reason"]
    stale = {s["address"]: s["action"] for s in plan["stale_signatures"]}
    assert stale["0x200000"].startswith("replaced")
    assert stale["0x200030"].startswith("kept (the map gives no pair (new))") and sg.RESET_BY_HAND in stale["0x200030"]

    writer = FakeGhidra(writes=gb.SIGNATURE_WRITES)
    writer.prototype, writer.release = g.prototype, g.release
    path = sg.write_plan(root, plan)
    result = sg.apply(root, path, writer, dry_run=False, classes=("exact", "deviating"), today="2026-11-29")
    assert result["stopped"] is None and g.release.signature(0x200000) == "void __stdcall zUtilInit(char * name)"
    sg.confirm_saved(root, root / sg.OUT / result["report"], writer, today="2026-11-29")
    record = names.read_record(root)
    assert record[("0x200000", "prototype")]["source_pair"] == "0x300010 zUtilInit__FPCc (deviating)"
    # the names step keeps both clauses on a replan, and the signatures replan plans nothing
    _, path = names_plan(root, g)
    assert names.apply(root, path, g, dry_run=True)["would_write"] == []
    plan = sg.build_plan(root, reader_for(g), None, image=g.release.image, prototype_image=image, dwarf={})
    assert {e["address"]: e for e in plan["entries"]}["0x200000"]["action"] == "unchanged"
    assert "0x200000" not in {s["address"] for s in plan["stale_signatures"]}


def test_rename_label_is_sent_only_in_its_one_form():
    g = FakeGhidra()
    g.release.add(0x200000, 0x20000F, "F")
    g.release.labels[0x200000] = ["Old"]
    for body in ({"address": "0x200000", "old_name": "Old", "new_name": "Old"},
                 {"address": "0x200000", "old_name": "", "new_name": "New"},
                 {"address": "0x200000", "old_name": "Old", "new_name": "New", "extra": "x"}):
        with pytest.raises(gb.WriteRefused):
            g.write("rename_label", gb.RELEASE_PROGRAM, **body)
    with pytest.raises(gb.WriteRefused):
        FakeGhidra(writes=gb.SIGNATURE_WRITES).write("rename_label", gb.RELEASE_PROGRAM, address="0x200000",
                                                    old_name="Old", new_name="New")
    with pytest.raises(gb.WriteRefused):
        FakeGhidra(read_only=True).write("rename_label", gb.RELEASE_PROGRAM, address="0x200000",
                                         old_name="Old", new_name="New")
    assert "already exists" in g.write("rename_label", gb.RELEASE_PROGRAM, address="0x200000", old_name="Old",
                                       new_name="F")["error"]  # the function's own name at the address
    assert g.write("rename_label", gb.RELEASE_PROGRAM, address="0x200000", old_name="Old",
                   new_name="New")["status"] == "success"
    assert g.release.labels[0x200000] == ["New"] and g.release.shown(0x200000) == "F"
