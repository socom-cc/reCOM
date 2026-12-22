"""Names of new functions from the user's decisions (docs/release/approved-names.tsv), against a fake bridge."""
from __future__ import annotations

import json
from pathlib import Path

import pytest

import names
import report
import signatures as sg
from fake_ghidra import FakeGhidra
from test_names import image_for, make_root, row
from test_signatures import proto_image_for

DAY = "2026-12-03"
ROWS = [
    row(0x200000, 0x10, "new"),                                                # named (row 10)
    row(0x200010, 0x10, "new"),                                                # created, then named (row 11)
    row(0x200020, 0x10, "new"),                                                # a name of unknown origin (row 12)
    row(0x200030, 0x10, "new"),                                                # a free function (row 13)
    row(0x200040, 0x10, "new"),                                                # inside 0x200030's body (row 14)
    row(0x200050, 0x10, "exact", 0x300050, "Pair__3CFoFv"),                    # not new (row 15)
    row(0x200060, 0x10, "new"),                                                # two rows (16, 17)
    row(0x200070, 0x10, "new"),                                                # malformed class (row 18)
    row(0x200080, 0x10, "new"),                                                # an overload (row 19)
    row(0x200090, 0x10, "new"),                                                # an overload (row 20)
    row(0x2000a0, 0x10, "exact", 0x3000a0, "Add_Message__12C2DMessage_QFPCc"),  # the pair of the same name
    row(0x2000b0, 0x10, "new"),                                                # an approval inside it (row 21)
    row(0x2000c0, 0x10, "new"),                                                # the name is a label there (row 22)
    row(0x2000d0, 0x10, "new"),                                                # no approval: as before
]
APPROVALS = [
    (10, 0x200000, "zdb::CCamera", "InitAltFog", "user's name"),
    (11, 0x200010, "Particle::Source", "EnableBBox", "user, in conversation"),
    (12, 0x200020, "CFo", "Other", "accepted"),
    (13, 0x200030, "-", "PointInWedgeXZ", "accepted"),
    (14, 0x200040, "CFo", "Inside", "accepted"),
    (15, 0x200050, "CFo", "NotNew", "accepted"),
    (16, 0x200060, "CFo", "Twice", "accepted"),
    (17, 0x200060, "CFo", "Again", "accepted"),
    (18, 0x200070, "(free)", "Loose", "accepted"),
    (19, 0x200080, "C2DMessage_Q", "Add_Message", "accepted"),
    (20, 0x200090, "C2DMessage_Q", "Add_Message", "accepted"),
    (21, 0x2000b4, "CFo", "Middle", "accepted"),
    (22, 0x2000c0, "CFo", "Clash", "accepted"),
]
NAMED = {"0x200000": "zdb::CCamera::InitAltFog", "0x200010": "Particle::Source::EnableBBox",
         "0x200030": "PointInWedgeXZ", "0x200080": "C2DMessage_Q::Add_Message",
         "0x200090": "C2DMessage_Q::Add_Message"}


@pytest.fixture(autouse=True)
def quick_settle(monkeypatch):
    monkeypatch.setattr(names, "QUIET_SECONDS", 0.0)
    monkeypatch.setattr(names, "POLL_SECONDS", 0.0)


def write_approvals(root, approvals=APPROVALS, extra=()):
    lines = ["\t".join(names.APPROVAL_COLUMNS)]
    lines += [f"{n}\t0x{a:06x}\t{c}\t{m}\t{d}\t{DAY}\t-" for n, a, c, m, d in approvals]
    (root / names.APPROVALS).write_text("\n".join(list(lines) + list(extra)) + "\n", encoding="utf-8", newline="\n")


def setup(tmp_path, approvals=APPROVALS, extra=()):
    g = FakeGhidra()
    g.prototype.add(0x300050, 0x30005F, "CFo::Pair")
    g.prototype.add(0x3000a0, 0x3000AF, "C2DMessage_Q::Add_Message")
    r = g.release
    r.image = image_for(ROWS)
    for a in (0x200000, 0x200050, 0x200060, 0x200070, 0x200080, 0x200090, 0x2000a0, 0x2000b0, 0x2000c0, 0x2000d0):
        r.add(a, a + 0xF)
    r.code.add(0x200010)
    r.add(0x200020, 0x20002F, "SomeoneName")
    r.add(0x200030, 0x20004F)  # swallows 0x200040
    r.labels[0x2000c0] = ["CFo::Clash"]
    root = make_root(tmp_path, ROWS)
    write_approvals(root, approvals, extra)
    return root, g


def reader_for(g):
    reader = FakeGhidra(read_only=True)
    reader.prototype, reader.release = g.prototype, g.release
    return reader


def plan_for(root, g):
    plan = names.build_plan(root, reader_for(g), None, image=g.release.image)
    return plan, names.write_plan(root, plan)


def by_address(plan):
    return {e["address"]: e for e in plan["entries"]}


def apply_and_save(root, g, path, today=DAY):
    result = names.apply(root, path, g, dry_run=False, today=today)
    assert result["stopped"] is None and result["side_effects"] == []
    names.confirm_saved(root, root / names.OUT / result["report"], g, today=today)
    return result


def test_the_class_and_name_rules():
    ok = [("zdb::CCamera", "InitAltFog"), ("-", "PointInWedgeXZ"), ("CPnt3D", "operator-"),
          ("PersistentGame", "PersistentGame"), ("RTArray<zdb::CMeshDecal>", "GetNext"),
          ("std::__vector_deleter<T>", "~__vector_deleter"), ("CFo", "operator[]"), ("CFo", "operator_delete"),
          ("CFo", "operator_new[]"), ("CFo", "operator_delete[]"), ("CFo", "operator_new"), ("CFo", "operator()"),
          ("CFo", "operator<<"), ("CFo", "operator&&"), ("CFo", "FUN_Helper")]
    for cls, name in ok:
        assert names.approval_problem(cls, name) is None, (cls, name)
    assert names.approval_name("-", "PointInWedgeXZ") == "PointInWedgeXZ"
    assert names.approval_name("zar::CKey", "GetSize") == "zar::CKey::GetSize"
    bad = {("(free)", "PointInWedgeXZ"): "write - for a free function",
           ("(free, file static)", "taskParamCompare"): "write - for a free function",
           ("std::vector (8-byte element)", "~__vector_deleter"): "whitespace",
           ("std", "remove_copy_if<std::list<CEntity*>::generic_iterator<0>,...,bool(*)(CEntity*)>"): "elision",
           ("CFo", ""): "name is empty", ("", "X"): "the class '' is no class name", ("CFo", "~Other"): "does not belong",
           ("-", "~CFo"): "does not belong", ("CFo", "A::B"): "no C++ function name", ("CFo<", "X"): "no qualified",
           ("CFo", "operator?"): "not spelled as the lane spells operators",
           ("CFo", "operatornew[]"): "not spelled as the lane spells operators",
           ("CFo", "operatordelete"): "not spelled as the lane spells operators",
           ("CFo", "operator_int"): "not spelled as the lane spells operators",
           ("-", "FUN_00200000"): "is a Ghidra default name", ("-", "thunk_FUN_00200000"): "Ghidra default name",
           ("CFo", "Get<\x01>"): "U+0001", ("CFo<\x7f>", "Get"): "U+007F", ("CFo", "Geté"): "U+00E9",
           ("CFo", "Get X"): "whitespace"}
    for (cls, name), why in bad.items():
        problem = names.approval_problem(cls, name)
        assert problem and problem.startswith("malformed") and why in problem, (cls, name, problem)


def test_new_functions_are_named_by_decision_and_every_refusal_is_listed(tmp_path):
    root, g = setup(tmp_path, extra=["30\tzz\tCFo\tNoAddress\taccepted\t2026-12-03\t-"])
    plan, path = plan_for(root, g)
    by = by_address(plan)
    assert {a: by[a]["name"] for a in NAMED} == NAMED
    a = by["0x200000"]
    assert a["name_reason"] == "named by the user's decision (name sheet row 10, user's name, 2026-12-03)"
    assert a["decision"]["source"] == "approved-names row 10" and a["label"] is None
    first, clauses = names.plate_clauses(a["plate"])
    assert first == ("Release map: new, no prototype counterpart (evidence call; flags -).")
    assert clauses == [f"Owner {a['owner_file']}",
                       "named by the user's decision (name sheet row 10, user's name, 2026-12-03)"]
    assert by["0x200010"]["function"] == "create"
    assert by["0x2000d0"]["name"] is None and "decision" not in by["0x2000d0"]  # no approval: as before
    assert by["0x200050"]["name"] == "CFo::Pair" and by["0x2000a0"]["name"] == "C2DMessage_Q::Add_Message"
    withheld = {(w["row"], w["release"]): w["reason"] for w in plan["decisions"]["withheld"]}
    assert set(withheld) == {("12", "0x200020"), ("14", "0x200040"), ("15", "0x200050"), ("16", "0x200060"),
                             ("17", "0x200060"), ("18", "0x200070"), ("21", "0x2000b4"), ("22", "0x2000c0"),
                             ("30", "zz")}
    assert "already carries the name SomeoneName, which this lane did not apply" in withheld[("12", "0x200020")]
    assert "no function in the release program at this address (function inside)" in withheld[("14", "0x200040")]
    assert withheld[("15", "0x200050")] == ("not a new row of the current map: it is a exact pair with "
                                           "0x300050 Pair__3CFoFv")
    assert withheld[("16", "0x200060")] == withheld[("17", "0x200060")] == \
        "two approval rows for one address (sheet rows 16, 17)"
    assert "write - for a free function" in withheld[("18", "0x200070")]
    assert withheld[("21", "0x2000b4")] == ("not a new row of the current map: it lies inside the map function "
                                           "at 0x2000b0 (new)")
    assert "is already a label at this entry" in withheld[("22", "0x2000c0")]
    assert "is no 0x address" in withheld[("30", "zz")]
    assert by["0x200020"]["name"] is None and by["0x200020"]["name_reason"].startswith("decision withheld: ")
    same = {s["address"]: s["same_name_as"] for s in plan["decisions"]["same_name"]}
    assert same == {"0x200080": ["0x200090", "0x2000a0"], "0x200090": ["0x200080", "0x2000a0"]}
    assert plan["collisions"] == []  # an overload is named, not refused
    s = plan["summary"]
    assert s["names_by_decision"] == 5 and s["same_name_notes"] == 2
    assert s["decisions_withheld_by_reason"] == {
        "a label at the entry": 1, "a name of unknown origin": 1, "malformed": 2, "no function in the release": 1,
        "not a new row of the map": 2, "two rows for one address": 2}
    text = path.with_suffix(".md").read_text(encoding="utf-8")
    assert "- new functions named by decision (docs/release/approved-names.tsv): 5;" in text
    assert "- 0x200080 C2DMessage_Q::Add_Message: same name as 0x200090, 0x2000a0" in text
    assert "- name sheet row 12, 0x200020: the release function already carries" in text
    # a module plan reports the approvals of its own functions only
    module = names.build_plan(root, reader_for(g), "gamez/zTest", image=g.release.image)
    assert {(w["row"]) for w in module["decisions"]["withheld"]} == {"12", "14", "15", "16", "17", "18", "22"}


def test_the_dry_run_and_the_apply_name_them_and_the_record_says_where_from(tmp_path):
    root, g = setup(tmp_path)
    _, path = plan_for(root, g)
    reader = reader_for(g)
    dry = names.apply(root, path, reader, dry_run=True)
    assert reader.sent == [] and g.release.shown(0x200000) == "FUN_00200000"
    would = {(w["address"], w["value"], w["source_pair"]) for w in dry["would_write"] if w["applied"] == "name"}
    assert would >= {("0x200000", "zdb::CCamera::InitAltFog", "approved-names row 10"),
                     ("0x200030", "PointInWedgeXZ", "approved-names row 13"),
                     ("0x200080", "C2DMessage_Q::Add_Message", "approved-names row 19")}
    assert {w["source_pair"] for w in dry["would_write"] if w["address"] == "0x200000" and w["applied"] == "plate"} \
        == {"new"}

    result = names.apply(root, path, g, dry_run=False, today=DAY)
    assert result["stopped"] is None and result["side_effects"] == []
    r = g.release
    for address, name in NAMED.items():
        assert r.shown(int(address, 16)) == name and r.functions[int(address, 16)]["ns"] is None  # flat, global
    assert r.shown(0x200020) == "SomeoneName" and r.shown(0x200060) == "FUN_00200060"
    assert r.shown(0x2000c0) == "FUN_002000c0" and r.labels[0x2000c0] == ["CFo::Clash"]
    assert "named by the user's decision (name sheet row 11, user, in conversation, 2026-12-03)" in r.plates[0x200010]
    record = (root / names.RECORD).read_text(encoding="utf-8").splitlines()
    assert (f"0x200000\tname\tzdb::CCamera::InitAltFog\tapproved-names row 10\t{DAY}\tunsaved {result['report']}"
            in record)
    assert f"0x200010\tcreate\t0x200010-0x20001f\tnew\t{DAY}\tunsaved {result['report']}" in record
    done = names.confirm_saved(root, root / names.OUT / result["report"], g, today=DAY)
    assert done["confirmed"] == len(result["written"])
    saved = names.read_record(root)
    assert saved[("0x200090", "name")]["source_pair"] == "approved-names row 20"
    assert saved[("0x200090", "name")]["state"] == f"saved {DAY}"
    # a replan changes nothing: the overloads do not collide with the pair of the same name
    again, path = plan_for(root, g)
    assert again["collisions"] == [] and by_address(again)["0x2000a0"]["name"] == "C2DMessage_Q::Add_Message"
    assert names.apply(root, path, g, dry_run=True)["would_write"] == []


def test_a_changed_decision_renames_and_a_withheld_one_keeps_the_lanes_name(tmp_path):
    root, g = setup(tmp_path)
    _, path = plan_for(root, g)
    apply_and_save(root, g, path)
    changed = [x if x[0] != 10 else (10, 0x200000, "zdb::CCamera", "InitFog", "user's name") for x in APPROVALS]
    write_approvals(root, changed)
    with pytest.raises(names.Refused, match="another docs/release/approved-names.tsv"):
        names.apply(root, path, g, dry_run=True)  # the plan was made from the earlier decisions
    plan, path = plan_for(root, g)
    a = by_address(plan)["0x200000"]
    assert a["name"] == "zdb::CCamera::InitFog" and a["stale"]["name_action"] == "rename"
    assert a["stale"]["why"] == names.DECISION_CHANGED
    clause = ("replaces the lane's earlier name zdb::CCamera::InitAltFog (from approved-names row 10, "
              "changed by a later decision)")
    assert clause in a["plate"]
    assert [t["address"] for t in plan["summary"]["stale_lane_names"]] == ["0x200000"]
    dry = names.apply(root, path, g, dry_run=True)
    assert [(w["address"], w["applied"], w["value"]) for w in dry["would_write"] if w["applied"] == "name"] == [
        ("0x200000", "name", "zdb::CCamera::InitFog")]
    apply_and_save(root, g, path, today="2026-12-04")
    assert g.release.shown(0x200000) == "zdb::CCamera::InitFog"
    assert names.read_record(root)[("0x200000", "name")]["source_pair"] == "approved-names row 10"
    _, path = plan_for(root, g)
    assert names.apply(root, path, g, dry_run=True)["would_write"] == []  # the clause stays, nothing to do
    # a row that turns malformed keeps the lane's name and its plate; the plan says why
    write_approvals(root, [x if x[0] != 10 else (10, 0x200000, "zdb::CCamera", "Init Fog", "user's name")
                           for x in APPROVALS])
    plan, path = plan_for(root, g)
    a = by_address(plan)["0x200000"]
    assert a["name"] is None and "the lane's earlier name zdb::CCamera::InitFog stays" in a["name_reason"]
    assert names.apply(root, path, g, dry_run=True)["would_write"] == []


def test_a_removed_row_gives_the_default_name_back(tmp_path):
    root, g = setup(tmp_path)
    _, path = plan_for(root, g)
    apply_and_save(root, g, path)
    write_approvals(root, [x for x in APPROVALS if x[0] not in (10, 13)])
    plan, path = plan_for(root, g)
    by = by_address(plan)
    a = by["0x200000"]
    assert a["name"] == "FUN_00200000" and a["stale"]["name_action"] == "default"
    assert ("replaces the lane's earlier name zdb::CCamera::InitAltFog (from approved-names row 10, "
            "no longer in the approvals file)") in a["plate"]
    assert "named by the user's decision" not in a["plate"]
    assert by["0x200030"]["name"] == "FUN_00200030"
    result = apply_and_save(root, g, path, today="2026-12-04")
    r = g.release
    assert r.functions[0x200000]["own"] is None and r.shown(0x200000) == "FUN_00200000"  # source DEFAULT
    assert r.shown(0x200080) == "C2DMessage_Q::Add_Message"  # the others keep theirs
    record = names.read_record(root)
    assert record[("0x200000", "name")]["value"] == "FUN_00200000" and record[("0x200000", "name")]["source_pair"] == "new"
    assert {(x["release_address"], x["applied"]) for x in result["replaced_rows"]} >= {("0x200000", "name")}
    _, path = plan_for(root, g)
    assert names.apply(root, path, g, dry_run=True)["would_write"] == []


def test_the_record_source_of_a_decision_reads_as_no_pair():
    pair = row(0x200000, 0x10, "deviating", 0x300000, "Foo__3CFoFv")
    assert names.recorded_pair("approved-names row 10") == (None, "new")
    assert not names.pair_changed("approved-names row 10", row(0x200000, 0x10, "new"))
    assert names.pair_changed("approved-names row 10", pair)
    assert names.stale_clause(names.STALE_NAME, "A::B", None, "approved-names row 10") == \
        "replaces the lane's earlier name A::B (from approved-names row 10, corrected in the map)"


def rewrite_map(root, rows):
    data = json.loads((root / "build/release/function-map.json").read_text(encoding="utf-8"))
    data["rows"] = rows
    (root / "build/release/function-map.json").write_text(json.dumps(data), encoding="utf-8")
    (root / "docs/release/function-map.tsv").write_text(report.write_tsv(rows), encoding="utf-8", newline="\n")


def dry_names(root, g):
    _, path = plan_for(root, g)
    result = names.apply(root, path, reader_for(g), dry_run=True)
    return {(w["address"], w["value"]) for w in result["would_write"] if w["applied"] == "name"}, result


def applied(root, g):
    _, path = plan_for(root, g)
    apply_and_save(root, g, path)


@pytest.mark.parametrize("cls, expected, action", [("exact", "CFo::Proto", "rename"),
                                                   ("unsure", "FUN_00200000", "default")])
def test_a_decision_name_the_map_pairs_later_follows_the_stale_rule(tmp_path, cls, expected, action):
    root, g = setup(tmp_path)
    applied(root, g)
    g.prototype.add(0x300000, 0x30000F, "CFo::Proto")
    rows = [row(0x200000, 0x10, cls, 0x300000, "Proto__3CFoFv")] + ROWS[1:]
    rewrite_map(root, rows)
    plan, _ = plan_for(root, g)
    e = by_address(plan)["0x200000"]
    assert e["name"] == expected and e["stale"]["name_action"] == action
    assert ("replaces the lane's earlier name zdb::CCamera::InitAltFog (from approved-names row 10, "
            "corrected in the map)") in e["plate"]
    assert e["decision_withheld"]["reason"].startswith(f"not a new row of the current map: it is a {cls} pair")
    sent, _ = dry_names(root, g)
    assert ("0x200000", expected) in sent
    # the signatures step waits for the names apply
    image = proto_image_for(rows)
    s = sg.build_plan(root, reader_for(g), None, image=g.release.image, prototype_image=image, dwarf={})
    a = {x["address"]: x for x in s["entries"]}["0x200000"]
    assert (a["action"], a["reason_group"]) == ("withheld", "stale-name") or cls == "unsure"


def test_a_replan_before_the_save_keeps_the_overloads_out_of_the_collisions(tmp_path):
    root, g = setup(tmp_path)
    _, path = plan_for(root, g)
    result = names.apply(root, path, g, dry_run=False, today=DAY)
    assert result["stopped"] is None
    assert names.read_record(root)[("0x200080", "name")]["state"].startswith("unsaved")
    again, _ = plan_for(root, g)  # the record rows are not saved yet
    by = by_address(again)
    assert again["collisions"] == [] and by["0x2000a0"]["name"] == "C2DMessage_Q::Add_Message"
    assert {a: by[a]["name"] for a in NAMED} == NAMED
    assert all(by[a]["plate"] == g.release.plates[int(a, 16)] for a in NAMED)


def test_thunks(tmp_path):
    # a default thunk of a decision-named function: its own name by decision
    root, g = setup(tmp_path, approvals=APPROVALS + [(40, 0x2000d0, "CFo", "Jump", "accepted")])
    g.release.add(0x2000d0, 0x2000d7, thunk_of=0x200000)
    g.release.functions[0x2000d0]["end"] = 0x2000df
    plan, path = plan_for(root, g)
    e = by_address(plan)["0x2000d0"]
    assert e["live"]["default_thunk"] and e["name"] == "CFo::Jump"
    apply_and_save(root, g, path)
    assert g.release.shown(0x2000d0) == "CFo::Jump" and g.release.shown(0x200000) == "zdb::CCamera::InitAltFog"
    # a thunk whose target cannot be told: withheld
    root2 = tmp_path / "two"
    root2.mkdir()
    root2, g2 = setup(root2, approvals=[(40, 0x2000d0, "CFo", "Jump", "accepted")])
    g2.release.add(0x2000d0, 0x2000df, "OwnName", thunk_of=0x2000b0)
    plan, _ = plan_for(root2, g2)
    e = by_address(plan)["0x2000d0"]
    assert e["name"] is None and "thunk whose target cannot be told" in e["decision_withheld"]["reason"]


def test_a_hand_rename_is_left_alone_while_the_row_stays_and_when_it_goes(tmp_path):
    root, g = setup(tmp_path)
    applied(root, g)
    g.release.functions[0x200000]["own"] = "zdb::CCamera::ByHand"
    plan, _ = plan_for(root, g)
    e = by_address(plan)["0x200000"]
    assert e["name"] is None and "ByHand, which this lane did not apply" in e["decision_withheld"]["reason"]
    assert "0x200000" not in {a for a, _ in dry_names(root, g)[0]}
    write_approvals(root, [x for x in APPROVALS if x[0] != 10])
    plan, _ = plan_for(root, g)
    e = by_address(plan)["0x200000"]
    assert e["name"] is None and not e.get("stale") and not e.get("decision_withheld")
    assert "0x200000" not in {a for a, _ in dry_names(root, g)[0]}


def test_a_name_equal_to_the_decision_without_a_write_stays_when_the_row_goes(tmp_path):
    root, g = setup(tmp_path, approvals=[(40, 0x2000d0, "CFo", "Same", "accepted")])
    g.release.functions[0x2000d0]["own"] = "CFo::Same"
    applied(root, g)
    assert ("0x2000d0", "name") not in names.read_record(root)
    write_approvals(root, [])
    sent, _ = dry_names(root, g)
    assert by_address(plan_for(root, g)[0])["0x2000d0"]["name"] is None and sent == set()


def test_the_approvals_digest_follows_the_file(tmp_path):
    root, g = setup(tmp_path)
    _, path = plan_for(root, g)
    text = (root / names.APPROVALS).read_text(encoding="utf-8")
    (root / names.APPROVALS).unlink()  # the file removed after the plan
    with pytest.raises(names.Refused, match="another docs/release/approved-names.tsv"):
        names.apply(root, path, g, dry_run=True)
    plan, path = plan_for(root, g)  # a plan without the file
    assert plan["approvals_sha256"] is None and plan["decisions"]["named"] == []
    assert names.apply(root, path, reader_for(g), dry_run=True)["stopped"] is None
    (root / names.APPROVALS).write_text(text, encoding="utf-8", newline="\n")  # the file added after the plan
    with pytest.raises(names.Refused, match="another docs/release/approved-names.tsv"):
        names.apply(root, path, g, dry_run=True)


def test_one_sheet_row_at_two_addresses_withholds_both(tmp_path):
    root, g = setup(tmp_path, approvals=[(40, 0x2000d0, "CFo", "A", "accepted"),
                                         (40, 0x200060, "CFo", "B", "accepted")])
    plan, _ = plan_for(root, g)
    by = by_address(plan)
    for address in ("0x2000d0", "0x200060"):
        assert by[address]["name"] is None
        assert by[address]["decision_withheld"]["reason"] == (
            "one sheet row for two approval rows (sheet row 40 at 0x200060, 0x2000d0)")
    assert plan["summary"]["decisions_withheld_by_reason"] == {"one sheet row for two rows": 2}


def test_a_default_looking_name_is_refused(tmp_path):
    root, g = setup(tmp_path, approvals=[(40, 0x2000d0, "-", "FUN_00200000", "accepted")])
    plan, _ = plan_for(root, g)
    assert by_address(plan)["0x2000d0"]["name"] is None
    assert "is a Ghidra default name" in plan["decisions"]["withheld"][0]["reason"]
    assert "0x2000d0" not in {a for a, _ in dry_names(root, g)[0]}


def test_a_row_turned_malformed_keeps_the_name_and_refreshes_the_map_parts_of_the_plate(tmp_path):
    root, g = setup(tmp_path)
    applied(root, g)
    rows = [dict(ROWS[0], owner_file="src/gamez/zTest/other.cpp")] + ROWS[1:]
    rewrite_map(root, rows)
    write_approvals(root, [x if x[0] != 10 else (10, 0x200000, "zdb::CCamera", "Init Fog", "user's name")
                           for x in APPROVALS])
    plan, _ = plan_for(root, g)
    e = by_address(plan)["0x200000"]
    assert e["name"] is None and "stays" in e["name_reason"]
    assert names.plate_clauses(e["plate"])[1] == [
        "Owner src/gamez/zTest/other.cpp", "named by the user's decision (name sheet row 10, user's name, 2026-12-03)"]
    sent, result = dry_names(root, g)
    assert sent == set()
    assert [(w["address"], w["applied"]) for w in result["would_write"]] == [("0x200000", "plate")]


def test_every_operator_spelling_the_lane_applied_is_accepted():
    record = Path(__file__).resolve().parents[2] / names.RECORD
    if not record.is_file():
        pytest.skip("no record")
    spelled = set()
    for line in record.read_text(encoding="utf-8").splitlines()[1:]:
        cells = line.split("\t")
        if cells[1] == "name" and "operator" in cells[2]:
            spelled.add(names._top_level_split(cells[2])[-1])
    assert spelled and {"operator_new[]", "operator_delete[]"} <= spelled
    assert {s: names.approval_problem("CFo", s) for s in spelled} == {s: None for s in spelled}


def test_signatures_leave_a_function_named_by_decision_alone(tmp_path):
    root, g = setup(tmp_path)
    _, path = plan_for(root, g)
    apply_and_save(root, g, path)
    plan = sg.build_plan(root, reader_for(g), None, image=g.release.image, prototype_image=proto_image_for(ROWS),
                         dwarf={})
    assert {e["address"] for e in plan["entries"]} == {"0x200050", "0x2000a0"}  # the pairs only
    assert plan["stale_signatures"] == []

def test_a_static_initialiser_carries_its_files_name():
    # as the prototype's symbols spell them (__sinit_main.cpp): a free function only
    assert names.approval_problem("-", "__sinit_vparms.cpp") is None
    assert names.approval_problem("-", "__sinit_seal_unknown.cpp") is None
    assert names.approval_problem("CFoo", "__sinit_vparms.cpp") is not None
    assert names.approval_problem("-", "__sinit_.cpp") is not None
    assert names.approval_problem("-", "__sinit_a b.cpp") is not None
    assert names.approval_problem("-", "vparms.cpp") is not None


def test_a_template_function_may_hold_qualified_names_in_its_arguments():
    assert names.approval_problem("std", "find<zdb::CAssetLib**,zdb::CAssetLib*>") is None
    assert names.approval_problem("std::vector<CFoo::point>", "__init<CFoo::point_const*>") is None
    assert names.approval_problem("CFoo", "CBar::Get") is not None
    assert names.approval_problem("CFoo", "Get<CBar>::Set") is not None


@pytest.mark.parametrize("cls, counterpart, named", [
    ("exact", "FUN_00300000", True), ("deviating", "FUN_00300000", True), ("unsure", "FUN_00300000", False),
    ("exact", "CFo::Proto", False), ("deviating", "CFo::Proto", False)])
def test_a_pair_whose_counterpart_has_no_name_takes_the_decision(tmp_path, cls, counterpart, named):
    root, g = setup(tmp_path)
    g.prototype.add(0x300000, 0x30000F, counterpart)
    rewrite_map(root, [row(0x200000, 0x10, cls, 0x300000, "Proto__3CFoFv")] + ROWS[1:])
    plan, path = plan_for(root, g)
    e = by_address(plan)["0x200000"]
    if not named:
        assert e["name"] != "zdb::CCamera::InitAltFog" and "decision" not in e
        assert e["decision_withheld"]["reason"].startswith(f"not a new row of the current map: it is a {cls} pair")
        return
    assert e["name"] == "zdb::CCamera::InitAltFog" and e["label"] is None and "stale" not in e
    first, clauses = names.plate_clauses(e["plate"])
    assert first.startswith(f"Release map: {cls} pair with prototype 0x300000") and "not applied" not in e["plate"]
    assert "named by the user's decision (name sheet row 10, user's name, 2026-12-03)" in clauses
    apply_and_save(root, g, path)
    assert g.release.shown(0x200000) == "zdb::CCamera::InitAltFog"
    assert names.read_record(root)[("0x200000", "name")]["source_pair"] == "approved-names row 10"
    plan, path = plan_for(root, g)  # a replan leaves it alone: the pair does not make the name stale
    assert "stale" not in by_address(plan)["0x200000"]
    assert names.apply(root, path, g, dry_run=True)["would_write"] == []
    # the signatures step says whose name it is, not that the names plan has to run first
    s = sg.build_plan(root, reader_for(g), None, image=g.release.image, dwarf={},
                      prototype_image=proto_image_for([row(0x200000, 0x10, cls, 0x300000, "Proto__3CFoFv")] + ROWS[1:]))
    assert {x["address"]: x for x in s["entries"]}["0x200000"]["reason_group"] == "name"
    # a changed decision renames it, a withdrawn one gives the default name back
    write_approvals(root, [x if x[0] != 10 else (10, 0x200000, "zdb::CCamera", "InitFog", "accepted") for x in APPROVALS])
    plan, path = plan_for(root, g)
    assert by_address(plan)["0x200000"]["stale"]["why"] == names.DECISION_CHANGED
    apply_and_save(root, g, path)
    assert g.release.shown(0x200000) == "zdb::CCamera::InitFog"
    write_approvals(root, [x for x in APPROVALS if x[0] != 10])
    plan, _ = plan_for(root, g)
    e = by_address(plan)["0x200000"]
    assert e["name"] == "FUN_00200000" and e["stale"]["why"] == names.DECISION_WITHDRAWN


def write_classes(root, *rows):
    lines = ["\t".join(names.CLASS_COLUMNS)] + ["\t".join(r) for r in rows]
    (root / names.CLASS_NAMES).write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def test_the_class_part_of_a_name():
    classes = {"CFo": "CBar", "@unnamed@a_cpp@::CBmp": "CBmp", "zdb::COld": "zdb::CNew"}
    for old, new in (("CFo::Tick", "CBar::Tick"), ("CFo::~CFo", "CBar::~CBar"), ("CFo::CFo", "CBar::CBar"),
                     ("@unnamed@a_cpp@::CBmp::@128@__dt", "CBmp::@128@__dt"), ("@unnamed@a_cpp@::CBmp::~CBmp", "CBmp::~CBmp"),
                     ("zdb::COld::COld", "zdb::CNew::CNew"), ("CFoo::Tick", "CFoo::Tick"), ("CFo", "CFo"),
                     ("a::CFo::Tick", "a::CFo::Tick")):
        assert names.renamed_class(old, classes) == new


def test_a_class_the_target_names_otherwise_renames_the_pairs_function(tmp_path):
    root, g = setup(tmp_path)
    applied(root, g)
    assert g.release.shown(0x200050) == "CFo::Pair"
    _, stale_plan = plan_for(root, g)
    write_classes(root, ("CFo", "CBar", "RTTI 0x400000", DAY, "-"))
    with pytest.raises(names.Refused, match="another docs/release/class-names.tsv"):
        names.apply(root, stale_plan, g, dry_run=True)
    plan, path = plan_for(root, g)
    e = by_address(plan)["0x200050"]
    assert e["name"] == "CBar::Pair" and e["label"] == "Pair__3CFoFv"  # the counterpart's symbol stays
    assert e["stale"]["name_action"] == "rename" and e["stale"]["why"] == names.CLASS_RENAMED
    assert ("replaces the lane's earlier name CFo::Pair (from the pair with 0x300050, the program's own RTTI "
            "names the class otherwise)") in e["plate"]
    sent, _ = dry_names(root, g)
    assert sent == {("0x200050", "CBar::Pair")}
    apply_and_save(root, g, path)
    assert g.release.shown(0x200050) == "CBar::Pair" and "Pair__3CFoFv" in g.release.labels[0x200050]
    assert names.read_record(root)[("0x200050", "name")]["value"] == "CBar::Pair"
    _, path = plan_for(root, g)
    assert names.apply(root, path, g, dry_run=True)["would_write"] == []


def test_a_new_function_takes_the_class_at_once_and_a_hand_name_stays(tmp_path):
    root, g = setup(tmp_path)
    write_classes(root, ("CFo", "CBar", "RTTI 0x400000", DAY, "-"))
    plan, _ = plan_for(root, g)
    assert by_address(plan)["0x200050"]["name"] == "CBar::Pair" and "stale" not in by_address(plan)["0x200050"]
    write_classes(root, ("CFo", "CFo", "RTTI 0x400000", DAY, "-"))
    with pytest.raises(names.Refused, match="malformed or repeats"):
        plan_for(root, g)


def test_a_decision_replaces_the_lanes_own_mangled_name(tmp_path):
    symbol = "On__9C2DStringFv"
    rows = [row(0x200000, 0x10, "exact", 0x300000, symbol), row(0x200010, 0x10, "deviating", 0x300010, "Off__9C2DStringFv")]
    g = FakeGhidra()
    g.prototype.add(0x300000, 0x30000F, symbol)
    g.prototype.add(0x300010, 0x30001F, "Off__9C2DStringFv")
    g.release.image = image_for(rows)
    g.release.add(0x200000, 0x20000F)
    g.release.add(0x200010, 0x20001F, "SomeoneName")  # not the lane's: left alone
    root = make_root(tmp_path, rows)
    write_approvals(root, [])
    _, path = plan_for(root, g)
    apply_and_save(root, g, path)
    assert g.release.shown(0x200000) == symbol
    write_approvals(root, [(1, 0x200000, "C2DString", "On", "accepted"), (2, 0x200010, "C2DString", "Off", "accepted")])
    plan, path = plan_for(root, g)
    entries = by_address(plan)
    assert entries["0x200000"]["stale"]["why"] == names.MANGLED_REPLACED
    assert "decision_withheld" in entries["0x200010"]
    apply_and_save(root, g, path)
    assert g.release.shown(0x200000) == "C2DString::On" and g.release.shown(0x200010) == "SomeoneName"
    assert symbol in g.release.plates[0x200000]
    assert not dry_names(root, g)[0]  # nothing left to do


def test_a_plain_c_name_is_no_mangled_symbol():
    assert not names.mangled_only({"prototype_symbol": "memcpy"}, "memcpy")
    assert not names.mangled_only({"prototype_symbol": "__sinit_x.cpp"}, "__sinit_x.cpp")
    assert names.mangled_only({"prototype_symbol": "Read__Q23zdb5CMeshFRQ23zar4CZAR"}, "Read__Q23zdb5CMeshFRQ23zar4CZAR")
