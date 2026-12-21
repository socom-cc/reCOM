"""Stage 3 names for another lane: its record, its programs, and the refusals between lanes."""
from __future__ import annotations

import json

import pytest

import ghidra_bridge as gb
import lane
import names
import report
import test_names as base
from elfimage import APACHE_PROTO_SHA256, PROTOTYPE_SHA256, RELEASE_SHA256
from fake_ghidra import FakeGhidra

RELEASE_LANE_PROGRAMS = {"socom.elf": "/socom.elf", "SCUS_971.34": "/socom-release"}
SOCOM_ELF = {"name": "socom.elf", "path": "/socom.elf"}


@pytest.fixture(autouse=True)
def quick_and_restored(monkeypatch):
    monkeypatch.setattr(names, "QUIET_SECONDS", 0.0)
    monkeypatch.setattr(names, "POLL_SECONDS", 0.0)
    yield
    names.use_lane("release")


def apache_root(tmp_path, rows=base.ROWS):
    data = {"rows": rows,
            "inputs": {"release": {"sha256": APACHE_PROTO_SHA256}, "prototype": {"sha256": RELEASE_SHA256}},
            "settled": [{"release": 0x200030, "prototype": None, "checker": "check-t", "basis": "-", "date": "-",
                         "flags": [], "owner": "", "span": None}]}
    (tmp_path / "build/apache-proto").mkdir(parents=True)
    (tmp_path / "docs/apache-proto/notes").mkdir(parents=True)
    (tmp_path / "build/apache-proto/function-map.json").write_text(json.dumps(data), encoding="utf-8")
    (tmp_path / "docs/apache-proto/function-map.tsv").write_text(report.write_tsv(rows), encoding="utf-8", newline="\n")
    (tmp_path / "docs/apache-proto/notes/zTest.md").write_text("checked by check-t: 0x200030 is new\n", encoding="utf-8")
    return tmp_path


def apache_ghidra(**kwargs):
    """The fake bridge as the apache-proto lane sees the project: three programs, the SOCOM 2 one the target."""

    g = base.make_ghidra(**{"release_sha": APACHE_PROTO_SHA256, **kwargs})
    g.prototype.sha256 = RELEASE_SHA256
    g.extra_programs = [SOCOM_ELF]
    return g


def apache_reader(g):
    reader = FakeGhidra(read_only=True)
    reader.prototype, reader.release, reader.extra_programs = g.prototype, g.release, g.extra_programs
    return reader


def test_the_release_lane_is_the_default_and_keeps_its_constants():
    which = names.use_lane(None)
    assert which is lane.RELEASE and names.LANE is lane.RELEASE
    assert (gb.PROTOTYPE_PROGRAM, gb.RELEASE_PROGRAM) == ("socom.elf", "SCUS_971.34")
    assert gb.PROGRAMS == RELEASE_LANE_PROGRAMS and gb.OPEN_PROGRAMS == RELEASE_LANE_PROGRAMS
    assert names.MAP_TSV.as_posix() == "docs/release/function-map.tsv"
    assert names.MAP_JSON.as_posix() == "build/release/function-map.json"
    assert names.RECORD.as_posix() == "docs/release/ghidra-applied.tsv"
    assert names.APPROVALS.as_posix() == "docs/release/approved-names.tsv"
    assert names.NOTES.as_posix() == "docs/release/notes" and names.OUT.as_posix() == "build/release/names"
    assert names.RELEASE_ELF.as_posix() == "support/SCUS_971.34" and names.RELEASE_ROLE == "release"
    assert (names.RELEASE_SHA256, names.PROTOTYPE_SHA256) == (RELEASE_SHA256, PROTOTYPE_SHA256)
    assert names.PLATE_PREFIX == "Release map: " and names.PLATE_REFERENCE == "prototype"


def test_apache_proto_points_the_step_at_its_record_and_programs():
    which = names.use_lane("apache-proto")
    assert which is lane.APACHE_PROTO
    assert (gb.PROTOTYPE_PROGRAM, gb.PROTOTYPE_PATH) == ("SCUS_971.34", "/socom-release")
    assert (gb.RELEASE_PROGRAM, gb.RELEASE_PATH) == ("s2_proto.elf", "/s2_proto.elf")
    assert gb.PROGRAMS == {"SCUS_971.34": "/socom-release", "s2_proto.elf": "/s2_proto.elf"}
    assert gb.OPEN_PROGRAMS == {**RELEASE_LANE_PROGRAMS, "s2_proto.elf": "/s2_proto.elf"}
    assert names.MAP_TSV.as_posix() == "docs/apache-proto/function-map.tsv"
    assert names.RECORD.as_posix() == "docs/apache-proto/ghidra-applied.tsv"
    assert names.APPROVALS.as_posix() == "docs/apache-proto/approved-names.tsv"
    assert names.OUT.as_posix() == "build/apache-proto/names"
    assert names.RELEASE_ELF.as_posix() == "support/s2_proto.elf" and names.RELEASE_ROLE == "apache-proto"
    assert (names.RELEASE_SHA256, names.PROTOTYPE_SHA256) == (APACHE_PROTO_SHA256, RELEASE_SHA256)
    assert names.compare_command().endswith("compare.py --lane apache-proto")


def test_apache_proto_plans_and_applies_into_its_own_program_and_record(tmp_path):
    names.use_lane("apache-proto")
    g = apache_ghidra()
    root = apache_root(tmp_path)
    plan = names.build_plan(root, apache_reader(g), "gamez/zTest", image=g.release.image)
    assert plan["program"] == "s2_proto.elf" and plan["reference_program"] == "SCUS_971.34"
    assert (plan["release_sha256"], plan["prototype_sha256"]) == (APACHE_PROTO_SHA256, RELEASE_SHA256)
    path = names.write_plan(root, plan)
    assert path.parent == root / "build/apache-proto/names"
    result = names.apply(root, path, g, dry_run=False, today="2026-12-20")
    assert result["stopped"] is None and result["side_effects"] == [] and result["counts"] == base.WRITES
    assert result["sent"] and all(s["program"] == "/s2_proto.elf" for s in result["sent"])
    r = g.release
    assert r.name == "s2_proto.elf" and r.shown(0x200000) == "CFo::Foo" and r.labels[0x200000] == ["Foo__3CFoFv"]
    assert r.plates[0x200000].startswith("SOCOM 2 prototype map: exact pair with SOCOM 1 release 0x300000 Foo__3CFoFv")
    assert r.plates[0x200030].startswith("SOCOM 2 prototype map: new, no SOCOM 1 release counterpart")
    assert not any("Release map" in plate or "pair with prototype" in plate for plate in r.plates.values())
    assert g.prototype.plates == {} and g.prototype.labels == {}  # the reference is never written
    record = (root / "docs/apache-proto/ghidra-applied.tsv").read_text(encoding="utf-8").splitlines()
    assert len(record) == 1 + sum(base.WRITES.values())
    assert not (root / "docs/release").exists() and not (root / "build/release").exists()
    names.confirm_saved(root, root / names.OUT / result["report"], g, today="2026-12-21")
    again = names.apply(root, path, g, dry_run=False, today="2026-12-22")
    assert again["stopped"] is None and again["written"] == []


def test_apache_proto_preflight_wants_all_three_programs_open(tmp_path):
    names.use_lane("apache-proto")
    g = apache_ghidra()
    assert names.preflight(g)["ok"]
    g.extra_programs = []
    check = names.preflight(g)
    assert not check["ok"] and "expected exactly" in check["errors"][0]
    wrong = apache_ghidra(release_sha=RELEASE_SHA256)  # the target records another executable
    assert any("s2_proto.elf records" in e for e in names.preflight(wrong)["errors"])


def test_writes_follow_the_lane_and_never_reach_the_reference():
    names.use_lane("apache-proto")
    g = apache_ghidra()
    with pytest.raises(gb.WriteRefused, match="s2_proto.elf only"):
        g.write("set_comment", "SCUS_971.34", address="0x300000", comment="x")
    with pytest.raises(gb.WriteRefused):
        g.write("set_comment", "socom.elf", address="0x300000", comment="x")
    names.use_lane("release")
    with pytest.raises(gb.WriteRefused, match="SCUS_971.34 only"):
        base.make_ghidra().write("set_comment", "s2_proto.elf", address="0x200000", comment="x")


def test_a_plan_of_one_lane_is_refused_under_the_other(tmp_path):
    names.use_lane("apache-proto")
    g = apache_ghidra()
    root = apache_root(tmp_path)
    path = names.write_plan(root, names.build_plan(root, apache_reader(g), "gamez/zTest", image=g.release.image))
    assert names.main(["--root", str(root), "--apply", str(path), "--dry-run"]) == 2  # main: the release lane
    assert gb.RELEASE_PROGRAM == "SCUS_971.34"
    with pytest.raises(names.Refused, match="writes go to SCUS_971.34 only"):
        names.load_plan(path, root)
    names.use_lane("apache-proto")
    assert names.load_plan(path, root)["program"] == "s2_proto.elf"


def test_a_map_of_the_other_lane_is_refused(tmp_path):
    root = apache_root(tmp_path)
    names.use_lane("apache-proto")
    names.load_map(root)
    (root / "build/release").mkdir(parents=True)
    (root / "docs/release").mkdir(parents=True)
    for name in ("build/{}/function-map.json", "docs/{}/function-map.tsv"):
        (root / name.format("release")).write_bytes((root / name.format("apache-proto")).read_bytes())
    names.use_lane("release")
    with pytest.raises(names.Refused, match="other executables"):
        names.load_map(root)


def test_the_function_starts_step_follows_the_lane():
    import starts

    assert starts.use_lane("apache-proto") is lane.APACHE_PROTO
    assert starts.OUT.as_posix() == "build/apache-proto/starts"
    assert starts.NAMES_PLAN.as_posix() == "build/apache-proto/names/plan-all.json"
    assert (starts.RELEASE_SHA256, starts.PROTOTYPE_SHA256) == (APACHE_PROTO_SHA256, RELEASE_SHA256)
    assert gb.RELEASE_PROGRAM == "s2_proto.elf" and names.RECORD.as_posix() == "docs/apache-proto/ghidra-applied.tsv"
    assert starts.use_lane("release") is lane.RELEASE
    assert starts.OUT.as_posix() == "build/release/starts"
    assert starts.NAMES_PLAN.as_posix() == "build/release/names/plan-all.json"
    assert (starts.RELEASE_SHA256, starts.PROTOTYPE_SHA256) == (RELEASE_SHA256, PROTOTYPE_SHA256)


def test_the_signatures_step_follows_the_lane():
    import signatures

    assert signatures.use_lane("apache-proto") is lane.APACHE_PROTO
    assert signatures.OUT.as_posix() == "build/apache-proto/signatures"
    assert signatures.PROTOTYPE_ELF.as_posix() == "support/SCUS_971.34"
    assert (signatures.RELEASE_SHA256, signatures.PROTOTYPE_SHA256) == (APACHE_PROTO_SHA256, RELEASE_SHA256)
    assert signatures.DERIVE_MANGLED is False  # a stripped reference has no mangled symbols to derive from
    assert gb.RELEASE_PROGRAM == "s2_proto.elf" and names.RECORD.as_posix() == "docs/apache-proto/ghidra-applied.tsv"
    assert signatures.use_lane("release") is lane.RELEASE
    assert signatures.OUT.as_posix() == "build/release/signatures"
    assert signatures.PROTOTYPE_ELF.as_posix() == "support/socom.elf" and signatures.DERIVE_MANGLED is True
    assert (signatures.RELEASE_SHA256, signatures.PROTOTYPE_SHA256) == (RELEASE_SHA256, PROTOTYPE_SHA256)


def test_unknown_programs_are_refused():
    with pytest.raises(gb.BridgeError, match="not two known programs"):
        gb.use_programs("SCUS_971.34", "/socom-release", "other.elf", "/other.elf")
    with pytest.raises(gb.BridgeError, match="not two known programs"):
        gb.use_programs("SCUS_971.34", "/socom-release", "SCUS_971.34", "/socom-release")
    assert gb.PROGRAMS == RELEASE_LANE_PROGRAMS
