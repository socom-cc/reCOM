"""Stage 3 global types: a settled pair outranks contradicted, and the types laid for a pair the data map
no longer gives (the plan's stale_types, the type comment refresh, the apply)."""
from __future__ import annotations

import pytest

import dwarf1
import globals as gl
import globaltypes as gt
import names
from test_globaltypes import HEADER, debug_tree, encode, entry, make_ghidra, make_root, reader_for

R, P = 0x400000, 0x300000
OLD_LINE = "Type from the prototype's debug data: an older pair -> /bool, 1 bytes"


@pytest.fixture(autouse=True)
def quick_settle(monkeypatch):
    monkeypatch.setattr(names, "QUIET_SECONDS", 0.0)
    monkeypatch.setattr(names, "POLL_SECONDS", 0.0)


def set_flags(root, symbol, flags):
    path = root / gl.DATA_MAP
    lines = path.read_text(encoding="utf-8").splitlines()
    k = HEADER.index("flags")
    for i, line in enumerate(lines):
        cells = line.split("\t")
        if cells[HEADER.index("prototype_symbol")] == symbol:
            cells[k] = flags
            lines[i] = "\t".join(cells)
    path.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def lay(root, g, offset, kind, value, pair, data, comment=None):
    """A type this step laid earlier for ``pair``: the record rows and the live item."""

    rows = names.read_record(root)
    a = hex(R + offset)
    rows[(a, kind)] = {"release_address": a, "applied": kind, "value": value, "source_pair": pair,
                       "date": "2026-11-28", "state": "saved 2026-11-28"}
    if comment:
        rows[(a, gt.TYPE_COMMENT)] = dict(rows[(a, kind)], applied=gt.TYPE_COMMENT, value=comment)
        g.release.plates[R + offset] = (g.release.plates.get(R + offset) or "") + "\n" + comment
    names.write_record(root, rows)
    g.release.data[R + offset] = data


def plan(root, g):
    debug = dwarf1.Debug(encode(debug_tree()))
    by_address = {}
    for v in dwarf1.variables(debug):
        by_address.setdefault(v["address"], []).append(v)
    built = gt.build_plan(root, reader_for(g), None, release_image=g.release.image,
                          prototype_image=g.prototype.image, debug=(debug, by_address))
    return built, gt.write_plan(root, built)


def stale(built, offset):
    found = [x for x in built["stale_types"] if x["address"] == hex(R + offset)]
    return found[0] if found else None


def test_settled_outranks_contradicted(tmp_path):
    g = make_ghidra()
    root = make_root(tmp_path)
    set_flags(root, "gtab", "contradicted,settled")
    built, _ = plan(root, g)
    assert entry(built, "gtab")["reason"] is None and entry(built, "gtab")["type"]["name"] == "int[4]"
    set_flags(root, "gtab", "contradicted")
    built, _ = plan(root, g)
    assert entry(built, "gtab")["reason"] == "the data map flags contradicted"
    # other flags beside settled keep their effect
    set_flags(root, "gtab", "contradicted,offset-changed,settled")
    built, _ = plan(root, g)
    assert entry(built, "gtab")["reason"] == "the data map flags offset-changed"


def test_same_type_refreshes_the_comment_and_settles_the_address(tmp_path):
    g = make_ghidra()
    root = make_root(tmp_path)
    old = f"p {hex(P + 0x30c)} gold (exact)"
    lay(root, g, 0x310, gt.TYPE_DWARF, "bool (/bool, 1 bytes)", old, ("bool", 1), OLD_LINE)
    built, path = plan(root, g)
    assert built["schema_version"] == 3
    item = stale(built, 0x310)
    assert item["recorded_pair"] == old and item["current_pair"] == f"p {hex(P + 0x310)} gflag (exact)"
    assert item["derived"] == {"name": "bool", "path": "/bool", "length": 1} and item["same_type"] is True
    assert item["action"] == "refresh-comment" and item["why"] is None
    assert built["summary"]["stale_types"] == {"listed": 1, "comment_refresh_planned": 1, "needs_review": 0}
    assert all(e["symbol"] != "gflag" for e in built["entries"])  # typed already: no type planned
    dry = gt.apply(root, path, reader_for(g), dry_run=True, only={hex(R + 0x310)})
    assert dry["counts"] == {gt.TYPE_COMMENT: 1} and dry["unchanged"] == {"type": 1}
    done = gt.apply(root, path, g, dry_run=False, only={hex(R + 0x310)}, today="2026-12-11")
    assert done["stopped"] is None and [s["endpoint"] for s in g.sent] == ["set_comment"]
    plate = g.release.plates[R + 0x310].split("\n")
    assert OLD_LINE not in plate and plate[-1].startswith("Type from the prototype's debug data")
    assert plate[-1].endswith("-> /bool, 1 bytes") and g.release.data[R + 0x310] == ("bool", 1)
    row = names.read_record(root)[(hex(R + 0x310), gt.TYPE_COMMENT)]
    assert row["source_pair"] == item["current_pair"]
    gt.confirm_saved(root, root / gt.OUT / done["report"], reader_for(g), today="2026-12-11")
    assert stale(plan(root, g)[0], 0x310) is None


def test_a_plate_of_this_steps_lines_only_is_refreshed_and_a_foreign_one_is_listed(tmp_path):
    g = make_ghidra()
    root = make_root(tmp_path)
    lay(root, g, 0x310, gt.TYPE_DWARF, "bool (/bool, 1 bytes)", f"p {hex(P + 0x30c)} gold (exact)", ("bool", 1),
        OLD_LINE)
    g.release.plates[R + 0x310] = OLD_LINE  # the globals step removed its own line
    item = stale(plan(root, g)[0], 0x310)
    assert item["action"] == "refresh-comment"
    assert item["refresh"]["comment"]["text"].startswith("Type from the prototype's debug data")
    assert "\n" not in item["refresh"]["comment"]["text"]
    g.release.plates[R + 0x310] = "a note by hand\n" + OLD_LINE
    item = stale(plan(root, g)[0], 0x310)
    assert item["action"] == "list" and item["why"] == "a plate comment not written by the globals step is there"


def test_a_refresh_stops_before_when_the_item_changed(tmp_path):
    g = make_ghidra()
    root = make_root(tmp_path)
    lay(root, g, 0x310, gt.TYPE_DWARF, "bool (/bool, 1 bytes)", f"p {hex(P + 0x30c)} gold (exact)", ("bool", 1),
        OLD_LINE)
    built, path = plan(root, g)
    g.release.data[R + 0x310] = ("uchar", 1)
    done = gt.apply(root, path, g, dry_run=False, only={hex(R + 0x310)})
    assert done["stop_kind"] == "StopBefore" and g.sent == []


def test_no_pair_another_type_or_another_live_item_is_listed(tmp_path):
    g = make_ghidra()
    root = make_root(tmp_path)
    lay(root, g, 0x3a0, gt.TYPE_SOURCE, "int (/int, 4 bytes)", f"p {hex(P + 0x3a0)} gone (exact)", ("int", 4))
    lay(root, g, 0x100, gt.TYPE_DWARF, "char[16] (/char[16], 16 bytes)", f"p {hex(P + 0xf0)} gold (exact)",
        ("char[16]", 16))
    lay(root, g, 0x310, gt.TYPE_DWARF, "bool (/bool, 1 bytes)", f"p {hex(P + 0x30c)} gold (exact)", ("uchar", 1))
    # a type laid for the current pair is not stale
    lay(root, g, 0x110, gt.TYPE_DWARF, "char * (/char *, 4 bytes)", f"p {hex(P + 0x110)} gptr (exact)", ("char *", 4))
    built, path = plan(root, g)
    gone = stale(built, 0x3a0)
    assert gone["current_pair"] is None and gone["action"] == "list" and "needs review" in gone["why"]
    other = stale(built, 0x100)
    assert other["derived"]["name"] == "int[4]" and other["same_type"] is False and other["action"] == "list"
    assert "not the laid /char[16]" in other["why"]
    moved = stale(built, 0x310)
    assert moved["same_type"] is True and moved["action"] == "list" and "not as recorded" in moved["why"]
    assert stale(built, 0x110) is None
    assert built["summary"]["stale_types"] == {"listed": 3, "comment_refresh_planned": 0, "needs_review": 3}
    assert "## Types laid for a pair the data map no longer gives" in (path.with_suffix(".md")).read_text(encoding="utf-8")
    dry = gt.apply(root, path, reader_for(g), dry_run=True, only={hex(R + 0x3a0)})
    assert dry["stopped"] is not None  # a listed address is no entry of the plan
