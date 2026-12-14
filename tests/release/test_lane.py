from __future__ import annotations

from pathlib import Path

import pytest

import compare
import ghidra_bridge as gb
import lane

MAP_HEADER = ("release_address\trelease_size\tclass\tprototype_address\tprototype_size\tprototype_symbol\t"
              "prototype_classification\tprototype_library\towner_file\tsimilarity\tshape_similarity\t"
              "operation_similarity\tsize_delta\tevidence\tflags\tneighbour_group\n")


def record(tmp_path: Path, rows: list[str], approved: list[str] | None = None) -> Path:
    folder = tmp_path / "docs" / "release"
    folder.mkdir(parents=True)
    (folder / "function-map.tsv").write_text(MAP_HEADER + "".join(rows), encoding="utf-8", newline="\n")
    if approved is not None:
        (folder / "approved-names.tsv").write_text(
            "row\trelease\tclass\tname\tdecision\tdate\tnote\n" + "".join(approved), encoding="utf-8", newline="\n")
    return tmp_path


def test_default_lane_is_the_release_lane_with_its_fixed_paths():
    assert lane.get(None) is lane.RELEASE and lane.get("release") is lane.RELEASE
    assert lane.RELEASE.reference_record is None
    assert (lane.RELEASE.map_tsv, lane.RELEASE.comparison, lane.RELEASE.settled) == (
        compare.OUT_TSV, compare.OUT_MD, compare.SETTLED)
    assert (lane.RELEASE.map_json, lane.RELEASE.sheets, lane.RELEASE.lists) == (
        compare.OUT_JSON, compare.SHEETS, compare.LISTS)
    assert (lane.RELEASE.reference, lane.RELEASE.target) == (compare.PROTOTYPE, compare.RELEASE)


def test_unknown_lane_is_refused():
    with pytest.raises(ValueError, match="unknown lane"):
        lane.get("apache")


def test_apache_proto_reads_the_release_as_its_reference():
    which = lane.get("apache-proto")
    assert which.reference == lane.RELEASE.target and which.reference_role == "release"
    assert which.target_role == "apache-proto" and which.reference_record == lane.RELEASE.record
    assert which.map_tsv == Path("docs/apache-proto/function-map.tsv")
    assert which.map_json == Path("build/apache-proto/function-map.json")


def test_reference_functions_take_extent_name_owner_and_provider_from_the_record(tmp_path):
    root = record(tmp_path, [
        # paired with a prototype symbol: the symbol is the name
        "0x140008\t448\tdeviating\t0x140010\t448\tENTRYPOINT\tprovider\tSCE crt0\t-\t0.9\t1\t1\t+0\tsettled\t-\t-\n",
        "0x1d9780\t64\texact\t0x1d8000\t64\tOpen__4CZARFPCc\tauthored\t-\tsrc/gamez/zArchive/zar_main.cpp\t1\t1\t1\t+0\texact\t-\t-\n",
        # new in the release, named in the review, placed in a source file
        "0x1dda40\t24\tnew\t-\t-\t-\t-\t-\tsrc/gamez/zArchive/zar_main.cpp\t-\t-\t-\t-\t-\t-\tgamez/zArchive\n",
        # new, a free function of the review
        "0x1416d0\t96\tnew\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\n",
        # new library code: the provider is in neighbour_group
        "0x411240\t200\tnew\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\tprovider:Medius\n",
        # removed rows have no release address and are not functions of the reference
        "-\t-\tremoved\t0x1d9910\t40\tReOpen__4CZARFv\tauthored\t-\tsrc/gamez/zArchive/zar_main.cpp\t-\t-\t-\t-\t-\t-\t-\n",
    ], [
        "31\t0x1dda40\tzar::CKey\tGetKeySize\tuser's name\t2026-12-03\t-\n",
        "17\t0x1416d0\t(free)\tReboot\taccepted\t2026-12-03\t-\n",
    ])
    found = lane.reference_functions(root, lane.APACHE_PROTO)
    assert list(found) == [0x140008, 0x1416D0, 0x1D9780, 0x1DDA40, 0x411240]
    assert (found[0x140008].name, found[0x140008].size, found[0x140008].library) == ("ENTRYPOINT", 448, "SCE crt0")
    opened = found[0x1D9780]
    assert (opened.name, opened.classification, opened.owner) == (
        "Open__4CZARFPCc", "authored", "src/gamez/zArchive/zar_main.cpp")
    assert found[0x1DDA40].name == "zar::CKey::GetKeySize" and found[0x1DDA40].classification == "authored"
    assert found[0x1416D0].name == "Reboot" and found[0x1416D0].classification == ""
    medius = found[0x411240]
    assert (medius.name, medius.classification, medius.library) == ("sub_411240", "provider", "Medius")
    assert all(f.sized for f in found.values())


def test_reference_functions_work_without_an_approved_names_file(tmp_path):
    root = record(tmp_path, ["0x1dda40\t24\tnew\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\t-\n"])
    assert lane.reference_functions(root, lane.APACHE_PROTO)[0x1DDA40].names == []


def test_the_bridge_reads_the_new_program_and_never_writes_it():
    assert gb.READ_PROGRAMS[gb.APACHE_PROTO_PROGRAM] == "/s2_proto.elf"
    assert gb.APACHE_PROTO_PROGRAM not in gb.PROGRAMS
    bridge = gb.Bridge("http://127.0.0.1:1", read_only=False)
    with pytest.raises(gb.WriteRefused, match="writes go to SCUS_971.34 only"):
        bridge.write("rename_function_by_address", gb.APACHE_PROTO_PROGRAM, function_address="0x180008", new_name="x")
    assert bridge.sent == []


def test_the_line_flags_unsettled_deviating_pairs_below_it_and_lists_hold_them():
    import lists

    def row(cls, similarity, evidence=(), flags=()):
        return {"class": cls, "similarity": similarity, "evidence": list(evidence), "flags": list(flags)}

    rows = [row("deviating", 0.69, ["call-deviating"]), row("deviating", 0.70, ["call"]),
            row("deviating", 0.20, ["settled"]), row("exact", 1.0), row("new", None),
            row("deviating", 0.40, ["position"], ["moved"])]
    assert lane.APACHE_PROTO.carry_line == 0.70 and lane.RELEASE.carry_line is None
    assert lane.mark_below_line(rows, lane.RELEASE) == 0 and all("below-line" not in r["flags"] for r in rows)
    assert lane.mark_below_line(rows, lane.APACHE_PROTO) == 2
    assert [("below-line" in r["flags"]) for r in rows] == [True, False, False, False, False, True]
    assert rows[5]["flags"] == ["below-line", "moved"]
    assert lane.mark_below_line(rows, lane.APACHE_PROTO) == 0  # once
    assert lists.kind(rows[0]) == "weak" and lists.kind(rows[1]) is None
