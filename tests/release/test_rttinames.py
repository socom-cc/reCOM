"""Stage 3, class names from the release's RTTI strings: the reader, the spelling, the plan and the apply."""
from __future__ import annotations

import struct
from pathlib import Path

import pytest

import asm
import elfimage
import ghidra_bridge as gb
import globals as gl
import names
import rttinames as rn
from fake_globals import FakeGlobals

BASE = 0x400000
F1, F2, F3, F4 = 0x400000, 0x400020, 0x400040, 0x400060  # four functions of 32 bytes
SPANS = [(F1, 0x20), (F2, 0x20), (F3, 0x20), (F4, 0x20)]
# strings
S_BASE, S_DERIVED, S_NEW, S_PAIR, S_COPY, S_SOLO = 0x400100, 0x400108, 0x400118, 0x400120, 0x400130, 0x404100
# records, a base list, a {char *, 0} pair
R_BASE, LIST_D, R_DERIVED, R_NEW, R_COPY, PAIR = 0x400180, 0x400188, 0x400198, 0x4001a0, 0x4001a8, 0x4001b0
R_SOLO = 0x404148  # its first word reads "HA@": a vtable pointing at it looks like a record
# vtables
VT_BASE, VT_DERIVED, VT_SECOND, VT_NORTTI, VT_NEW, VT_SOLO = 0x400200, 0x400210, 0x400224, 0x400230, 0x400240, 0x400250


def put(data: bytearray, address: int, value) -> None:
    offset = address - BASE
    if isinstance(value, bytes):
        data[offset:offset + len(value)] = value
    else:
        struct.pack_into("<I", data, offset, value & 0xFFFFFFFF)


def hi(a):
    return a >> 16


def lo(a):
    return a & 0xFFFF


def build_image(with_new: bool = True, symbols=None) -> elfimage.Image:
    data = bytearray(0x4200)
    # F1 takes the addresses of the code-only record copy and of the {char *, 0} pair
    for k, word in enumerate([asm.lui(asm.A0, hi(R_COPY)), asm.addiu(asm.A0, asm.A0, lo(R_COPY)),
                              asm.lui(asm.A1, hi(PAIR)), asm.addiu(asm.A1, asm.A1, lo(PAIR)), asm.JR_RA, asm.NOP]):
        put(data, F1 + 4 * k, word)
    # F2 takes the address of the vtable without RTTI (it ends the slot run before it)
    for k, word in enumerate([asm.lui(asm.A0, hi(VT_NORTTI)), asm.addiu(asm.A0, asm.A0, lo(VT_NORTTI)), asm.JR_RA, asm.NOP]):
        put(data, F2 + 4 * k, word)
    for f in (F3, F4):
        put(data, f, asm.JR_RA)
    for address, text in ((S_BASE, b"CBase\0"), (S_DERIVED, b"CDerived\0"), (S_NEW, b"CNew\0"),
                          (S_PAIR, b"DISCONNECT\0"), (S_COPY, b"CBase\0"), (S_SOLO, b"CSolo\0")):
        put(data, address, text)
    for address, words in ((R_BASE, [S_BASE, 0]), (LIST_D, [R_BASE, 0, 0]), (R_DERIVED, [S_DERIVED, LIST_D]),
                           (R_COPY, [S_COPY, 0]), (PAIR, [S_PAIR, 0]), (R_SOLO, [S_SOLO, 0]),
                           (VT_BASE, [R_BASE, 0, F3, F4]),
                           (VT_DERIVED, [R_DERIVED, 0, F3, 0, F4]), (VT_SECOND, [R_DERIVED, -8, F4]),
                           (VT_NORTTI, [0, 0, F3]), (VT_SOLO, [R_SOLO, 0, F3])):
        for k, w in enumerate(words):
            put(data, address + 4 * k, w)
    if with_new:
        put(data, R_NEW, S_NEW)
        for k, w in enumerate([R_NEW, 0, F4]):
            put(data, VT_NEW + 4 * k, w)
    words = list(struct.unpack("<%dI" % (len(data) // 4), bytes(data)))
    return elfimage.synthetic(words, base=BASE, symbols=symbols or [])


def proto_symbols():
    sym = lambda a, s, n: elfimage.Symbol(a, s, n, 1, 0)  # noqa: E731
    return [sym(R_BASE, 8, "__RTTI__5CBase"), sym(R_DERIVED, 8, "__RTTI__8CDerived"), sym(R_COPY, 8, "__RTTI__5CBase"),
            sym(R_SOLO, 8, "__RTTI__5CSolo"), sym(VT_BASE, 16, "__vt__5CBase"), sym(VT_DERIVED, 32, "__vt__8CDerived"),
            sym(VT_NORTTI, 12, "__vt__7CNoRtti"), sym(VT_SOLO, 12, "__vt__5CSolo")]


def sides():
    spans = rn.Spans(SPANS)
    release = rn.Side(build_image(), spans, None)
    prototype = rn.Side(build_image(with_new=False, symbols=proto_symbols()), spans, None)
    return release, prototype


# --- the reader --------------------------------------------------------------------------------

def test_records_and_tables():
    release, prototype = sides()
    r = release.records
    assert sorted(r) == [R_BASE, R_DERIVED, R_NEW, R_COPY, R_SOLO]
    assert PAIR not in r  # a {char *, 0} pair only code uses, of a name no vtable or base list proves
    assert r[R_BASE].evidence == ["vtable", "base"] and r[R_COPY].evidence == ["code"]
    assert r[R_DERIVED].bases == [(R_BASE, 0)]
    assert r[R_SOLO].evidence == ["vtable"]  # its vtable was not taken for a record
    t = release.tables
    assert sorted(t) == [VT_BASE, VT_DERIVED, VT_SECOND, VT_NEW, VT_SOLO]
    assert t[VT_DERIVED].slots == [F3, 0, F4]  # a pure virtual between two slots
    assert t[VT_SECOND].primary == VT_DERIVED and t[VT_SECOND].offset == -8 and t[VT_SECOND].slots == [F4]
    assert t[VT_SECOND].end == VT_NORTTI  # stopped before the address code takes, not run into {0, 0, F3}
    check = rn.cross_check(prototype, prototype.image)
    assert check["ok"], check
    assert check["vt_without_rtti"] == ["__vt__7CNoRtti"] and check["groups_exact"] == 3


def test_cross_check_reports_a_missed_record():
    release, prototype = sides()
    image = prototype.image
    image.symbols.append(elfimage.Symbol(PAIR, 8, "__RTTI__10DISCONNECT", 1, 0))
    check = rn.cross_check(prototype, image)
    assert not check["ok"] and check["missed"] == [hex(PAIR)]


@pytest.mark.skipif(not (Path(__file__).resolve().parents[2] / "support" / "socom.elf").is_file(),
                    reason="the prototype ELF is not in support/")
def test_the_reader_finds_the_prototypes_records_exactly():
    root = Path(__file__).resolve().parents[2]
    if not (root / "support" / "SCUS_971.34").is_file():
        pytest.skip("the release ELF is not in support/")
    release, prototype, _, proof = rn.read_sides(root)
    assert proof is prototype  # the release lane: its reference has the symbols
    check = rn.cross_check(prototype, prototype.image)
    assert check["ok"] and check["records"] == check["rtti_symbols"] == 469
    assert check["groups_wrong"] == [] and check["tables_outside_a_symbol"] == []


# --- the spelling ------------------------------------------------------------------------------

def test_spelling_round_trips():
    assert rn.mangled_class("std::list<C2D *, std::allocator<C2D *>>") == "Q23std36list<P3C2D,Q23std16allocator<P3C2D>>"
    assert rn.mangled_class("std::codecvt<wchar_t, char, int>") == "Q23std14codecvt<w,c,i>"
    assert rn.mangled_class("@unnamed@hud_scorepopup_cpp@::CHudPopups") == "Q228@unnamed@hud_scorepopup_cpp@10CHudPopups"
    assert rn.mangled_class("CRebootState") == "12CRebootState"
    assert rn.features(rn.parse_rtti("@unnamed@x_cpp@::A")) == {"nested", "unnamed"}
    assert "value" in rn.features(rn.parse_rtti("Fixed<3>"))
    assert rn.label_class("__RTTI__Q23std8ios_base") == ("rtti", "std::ios_base")
    assert rn.label_class("std::basic_ios<wchar_t,std::char_traits<wchar_t>>::__vt") == \
        ("vtable", "std::basic_ios<wchar_t, std::char_traits<wchar_t>>")
    assert rn.label_class("g_thing") is None
    assert rn.readable_text("std::list<C2D *, std::allocator<C2D *>>") == "std::list<C2D*,std::allocator<C2D*>>"
    with pytest.raises(rn.mw.MangleError):
        rn.mangled_class("not a class")


# --- the plan ----------------------------------------------------------------------------------

HEADER = ("release_address", "release_size", "prototype_address", "prototype_size", "prototype_symbol",
          "prototype_section", "release_section", "class", "evidence", "witnesses", "flags", "withhold", "owner_file")


def maprow(release, proto, symbol, cls="exact", withhold="-"):
    return {"release_address": hex(release), "release_size": "8", "prototype_address": hex(proto),
            "prototype_size": "8", "prototype_symbol": symbol, "prototype_section": ".rodata",
            "release_section": ".rodata", "class": cls, "evidence": "content:1", "witnesses": "1", "flags": "-",
            "withhold": withhold, "owner_file": "-"}


ROWS = [maprow(R_BASE, R_BASE, "__RTTI__5CBase"), maprow(VT_BASE, VT_BASE, "__vt__5CBase"),
        maprow(VT_DERIVED, 0x300000, "__vt__6COther", withhold="order only")]


@pytest.fixture(autouse=True)
def quick_settle(monkeypatch):
    monkeypatch.setattr(names, "QUIET_SECONDS", 0.0)
    monkeypatch.setattr(names, "POLL_SECONDS", 0.0)


def make_root(tmp_path):
    (tmp_path / "docs" / "release").mkdir(parents=True)
    text = "\t".join(HEADER) + "\n" + "".join("\t".join(r[c] for c in HEADER) + "\n" for r in ROWS)
    (tmp_path / gl.DATA_MAP).write_text(text, encoding="utf-8", newline="\n")
    (tmp_path / rn.FUNCTION_MAP).write_text("release_address\trelease_size\n", encoding="utf-8", newline="\n")
    return tmp_path


def make_ghidra(read_only=False):
    g = FakeGlobals(read_only=read_only, writes=gb.RTTI_WRITES)
    r, p = g.release, g.prototype
    r.segments = [("SECTION1", BASE, BASE + 0x41FF)]
    for f in (F1, F2, F3, F4):
        r.add(f, f + 0x1F, f"f_{f:x}")
    r.labels[R_BASE] = ["__RTTI__5CBase"]
    r.labels[VT_BASE] = ["CBase::__vt", "__vt__5CBase"]
    r.labels[R_DERIVED] = ["__RTTI__6COther"]  # a wrong label: reported
    r.labels[R_SOLO] = ["MySolo"]  # a user label: reported, not replaced
    r.labels[0x400300] = ["__vt__5CSolo"]  # the name is taken elsewhere
    p.labels[0x300100] = ["CDerived::__vt", "__vt__8CDerived"]  # the prototype program's readable name
    return g


def reader_for(g):
    reader = FakeGlobals(read_only=True)
    reader.prototype, reader.release = g.prototype, g.release
    return reader


def plan_for(tmp_path, g):
    root = make_root(tmp_path)
    plan = rn.build_plan(root, reader_for(g), sides=sides() + ([],))
    return root, plan, rn.write_plan(root, plan)


def entry(plan, address):
    found = [e for e in plan["entries"] if e["address"] == hex(address)]
    assert len(found) == 1, found
    return found[0]


def test_plan_labels_plates_and_reasons(tmp_path):
    g = make_ghidra()
    root, plan, path = plan_for(tmp_path, g)
    states = {r["address"]: r["state"] for r in plan["inventory"]}
    assert states[hex(R_BASE)] == states[hex(VT_BASE)] == "labelled right"
    assert states[hex(R_DERIVED)] == "labelled with another class"
    assert states[hex(VT_SECOND)] == "secondary" and states[hex(R_SOLO)] == "another label"
    assert plan["summary"]["wrongly_labelled"][0]["label_classes"] == ["COther"]
    assert sorted(e["address"] for e in plan["entries"]) == sorted(hex(a) for a in (R_NEW, R_COPY, R_SOLO, VT_DERIVED,
                                                                                    VT_NEW, VT_SOLO))
    new = entry(plan, R_NEW)
    assert [(x["name"], x["kind"]) for x in new["labels"]] == [("__RTTI__4CNew", rn.LABEL)]
    assert new["why"]["category"] == "new class"
    assert new["comment"]["text"] == 'Name from the release\'s own RTTI string "CNew" (no prototype counterpart)'
    vt = entry(plan, VT_NEW)
    assert vt["comment"]["text"] == f'Name from the release\'s own RTTI string "CNew" at {hex(R_NEW)} (no prototype counterpart)'
    copy = entry(plan, R_COPY)
    assert copy["labels"][0]["name"] == "__RTTI__5CBase" and copy["copies_of"] == [hex(R_BASE)]
    assert "the data map paired no record here" in copy["comment"]["text"]
    derived = entry(plan, VT_DERIVED)
    assert [x["name"] for x in derived["labels"]] == ["CDerived::__vt", "__vt__8CDerived"]
    assert derived["why"]["category"] == "wrong pair"
    assert derived["comment"]["text"].endswith("(the data map's pair is COther; the string decides)")
    assert entry(plan, R_SOLO)["label_reason"] == "the release address already has the label MySolo (reported, not replaced)"
    assert entry(plan, VT_SOLO)["label_reason"] == "the label __vt__5CSolo exists at 0x400300"
    again = rn.build_plan(root, reader_for(g), sides=sides() + ([],))
    assert again["plan_sha256"] == plan["plan_sha256"] and path.with_suffix(".md").is_file()


def test_apply_dry_run_yes_record_confirm(tmp_path):
    g = make_ghidra()
    root, plan, path = plan_for(tmp_path, g)
    dry = rn.apply(root, path, reader_for(g), dry_run=True)
    assert dry["stopped"] is None and dry["counts"] == {rn.COMMENT: 4, rn.LABEL: 4, rn.SECOND: 1}
    done = rn.apply(root, path, g, dry_run=False, today="2026-11-28")
    assert done["stopped"] is None, done["stopped"]
    r = g.release
    assert r.labels[VT_DERIVED] == ["CDerived::__vt", "__vt__8CDerived"]
    assert r.labels[R_COPY] == ["__RTTI__5CBase"] and r.labels[R_BASE] == ["__RTTI__5CBase"]
    assert r.plates[R_NEW].startswith(rn.COMMENT_PREFIX)
    assert {e["endpoint"] for e in g.sent} == {"create_label", "set_comment"}
    rows = names.read_record(root)
    assert rows[(hex(VT_DERIVED), rn.SECOND)]["value"] == "__vt__8CDerived"
    assert rows[(hex(R_NEW), rn.COMMENT)]["source_pair"] == "release RTTI string CNew"
    assert all(k[1] in rn.KINDS for k in rows)
    confirmed = rn.confirm_saved(root, root / rn.OUT / done["report"], reader_for(g), today="2026-11-28")
    assert confirmed["confirmed"] == 9
    again = rn.apply(root, path, g, dry_run=False)
    assert again["written"] == [] and again["unchanged"] == {"comment": 4, "label": 5}


def test_apply_stops_when_the_name_appeared_elsewhere(tmp_path):
    g = make_ghidra()
    root, plan, path = plan_for(tmp_path, g)
    g.release.labels[0x400310] = ["__RTTI__4CNew"]
    result = rn.apply(root, path, g, dry_run=False, only=frozenset({hex(R_NEW)}))
    assert result["stop_kind"] == "StopBefore" and "is at 0x400310" in result["stopped"] and g.sent == []


def test_plan_refused_after_the_data_map_changed(tmp_path):
    g = make_ghidra()
    root, plan, path = plan_for(tmp_path, g)
    with (root / gl.DATA_MAP).open("a", encoding="utf-8", newline="\n") as f:
        f.write("\t".join(maprow(0x400400, 0x300400, "@1")[c] for c in HEADER) + "\n")
    with pytest.raises(names.Refused):
        rn.apply(root, path, reader_for(g), dry_run=True)


def test_the_client_sends_labels_and_plates_only():
    g = FakeGlobals(writes=gb.RTTI_WRITES)
    for endpoint in ("apply_data_type", "rename_label", "save_program", "set_global"):
        with pytest.raises(gb.WriteRefused):
            g.write(endpoint, gb.RELEASE_PROGRAM, address="0x400000", type_name="int", clear_existing=False)
    with pytest.raises(gb.WriteRefused):
        g.write("create_label", gb.PROTOTYPE_PROGRAM, address="0x400000", name="x")
    assert g.sent == []


def test_another_lane_names_classes_before_it_has_a_data_map(tmp_path):
    """The proof stays the prototype's symbols; the lane's reference says which classes are new."""

    rn.use_lane("apache-proto")
    try:
        assert rn.FUNCTION_MAP.as_posix() == "docs/apache-proto/function-map.tsv"
        assert rn.PROOF_MAP.as_posix() == "docs/release/function-map.tsv"
        assert rn.OUT.as_posix() == "build/apache-proto/rttinames"
        assert gl.DATA_MAP.as_posix() == "docs/apache-proto/data-map.tsv" and rn.RELEASE_GP is None
        (tmp_path / "docs/apache-proto").mkdir(parents=True)
        (tmp_path / rn.FUNCTION_MAP).write_text("release_address\trelease_size\n", encoding="utf-8", newline="\n")
        g = make_ghidra()
        g.release.name, g.release.path, g.release.sha256 = gb.RELEASE_PROGRAM, gb.RELEASE_PATH, names.RELEASE_SHA256
        g.prototype.name, g.prototype.path, g.prototype.sha256 = (gb.PROTOTYPE_PROGRAM, gb.PROTOTYPE_PATH,
                                                                  names.PROTOTYPE_SHA256)
        g.extra_programs = [{"name": "socom.elf", "path": "/socom.elf"}]
        reader = reader_for(g)
        reader.extra_programs = g.extra_programs
        target, proof = sides()
        reference = rn.Side(build_image(with_new=False), rn.Spans(SPANS), None)  # no symbols: it proves nothing
        with pytest.raises(names.Refused, match="does not find"):
            rn.build_plan(tmp_path, reader, sides=(target, reference, []))
        plan = rn.build_plan(tmp_path, reader, sides=(target, reference, [], proof))
        assert plan["program"] == "s2_proto.elf" and plan["data_map_sha256"] == ""
        new, known = entry(plan, R_NEW), entry(plan, R_COPY)
        assert new["comment"]["text"] == ('Name from the SOCOM 2 prototype\'s own RTTI string "CNew" '
                                          "(no SOCOM 1 release counterpart)")
        assert known["comment"]["text"].endswith("(the SOCOM 1 release has the class; no data map yet)")
        assert new["source_pair"] == "SOCOM 2 prototype RTTI string CNew"
        path = rn.write_plan(tmp_path, plan)
        assert rn.load_plan(path, tmp_path)["plan_sha256"] == plan["plan_sha256"]
        dry = rn.apply(tmp_path, path, reader, dry_run=True)
        assert dry["stopped"] is None and dry["counts"][rn.LABEL] == 4
        rn.use_lane("release")
        with pytest.raises(names.Refused, match="writes go to SCUS_971.34 only"):
            rn.load_plan(path, tmp_path)
    finally:
        rn.use_lane("release")
    assert rn.OWN == "release" and rn.RELEASE_GP == 0x494670 and rn.COMMENT_PREFIX.startswith("Name from the release's")


def test_the_gp_of_the_known_images():
    root = Path(__file__).resolve().parents[2]
    for path, role, gp in (("support/SCUS_971.34", "release", 0x494670), ("support/s2_proto.elf", "apache-proto", 0x55f9f0)):
        if not (root / path).is_file():
            pytest.skip(f"{path} is not here")
        assert rn.entry_gp(elfimage.load(root / path, role), [], "release") == gp


def test_map_entries_that_are_data_hide_no_record():
    """Read-only data the comparison took for a function holds records: 34 such entries in s2_proto.elf."""

    rows = [{"release_address": hex(a), "release_size": str(n), "prototype_address": hex(a), "prototype_size": str(n),
             "owner_file": "src/a.cpp"} for a, n in SPANS]
    data = {"release_address": hex(R_BASE), "release_size": "8", "prototype_address": "-", "prototype_size": "-",
            "owner_file": "src/a.cpp"}
    assert R_BASE not in rn.Side(build_image(), rn.spans_of(rows + [data], "release"), None).records
    marked = rn.spans_of(rows + [dict(data, owner_file=rn.NOT_CODE)], "release")
    assert marked.spans == rn.Spans(SPANS).spans and R_BASE in rn.Side(build_image(), marked, None).records
