"""Stage 3 global types: the DWARF variable reader, the code scan, the plan's guards, the apply."""
from __future__ import annotations

import json
import struct

import pytest

import asm
import codefacts
import dwarf1
import elfimage
import ghidra_bridge as gb
import globals as gl
import globaltypes as gt
import names
from fake_globaltypes import FakeGlobalTypes

R, P = 0x400000, 0x300000  # image bases of the synthetic release and prototype


@pytest.fixture(autouse=True)
def quick_settle(monkeypatch):
    monkeypatch.setattr(names, "QUIET_SECONDS", 0.0)
    monkeypatch.setattr(names, "POLL_SECONDS", 0.0)


# --- a synthetic .debug section -----------------------------------------------------------------

def a_name(text):
    return (0x0038, text.encode("latin-1") + b"\0")


def a_size(n):
    return (0x00B6, struct.pack("<I", n))


def a_fund(code):
    return (0x0055, struct.pack("<H", code))


def a_pointer_to_fund(code):
    block = bytes([dwarf1.MOD_POINTER]) + struct.pack("<H", code)
    return (0x0063, struct.pack("<H", len(block)) + block)


def a_user(key):
    return (0x0072, lambda off: struct.pack("<I", off[key]))


def a_addr(address):
    block = bytes([dwarf1.OP_ADDR]) + struct.pack("<I", address)
    return (0x0023, struct.pack("<H", len(block)) + block)


def a_member_at(offset):
    block = bytes([dwarf1.OP_CONST]) + struct.pack("<I", offset) + bytes([dwarf1.OP_ADD])
    return (0x0023, struct.pack("<H", len(block)) + block)


def a_subscr(*counts, element=0x0008):
    block = b"".join(b"\x00" + struct.pack("<Hii", 0x0008, 0, n - 1) for n in counts)
    block += b"\x08" + struct.pack("<HH", 0x0055, element)
    return (0x00A3, struct.pack("<H", len(block)) + block)


def node(tag, *attrs, key=None, children=()):
    return {"tag": tag, "attrs": list(attrs), "key": key, "children": list(children)}


def encode(tree) -> bytes:
    """Entries in preorder, each with a sibling reference past its subtree."""

    flat = []

    def walk(n):
        flat.append(n)
        for c in n["children"]:
            walk(c)
        n["last"] = flat[-1]

    for n in tree:
        walk(n)
    sizes = {id(n): 6 + 6 + sum(2 + (4 if callable(v) else len(v)) for _, v in n["attrs"]) for n in flat}
    offsets, at = {}, 0
    for n in flat:
        offsets[id(n)] = at
        at += sizes[id(n)]
    keys = {n["key"]: offsets[id(n)] for n in flat if n["key"]}
    out = b""
    for n in flat:
        end = offsets[id(n["last"])] + sizes[id(n["last"])]
        body = struct.pack("<HI", 0x0012, end)
        for code, value in n["attrs"]:
            body += struct.pack("<H", code) + (value(keys) if callable(value) else value)
        out += struct.pack("<IH", 6 + len(body), n["tag"]) + body
    return out


def debug_tree():
    foo = node(dwarf1.TAG_CLASS, a_name("CFoo"), a_size(16), key="CFoo", children=[
        node(dwarf1.TAG_MEMBER, a_name("m_a"), a_fund(0x0008), a_member_at(0)),
        node(dwarf1.TAG_MEMBER, a_name("m_b"), a_fund(0x0008), a_member_at(8))])
    bar = node(dwarf1.TAG_CLASS, a_name("CBar"), a_size(4), key="CBar", children=[
        node(dwarf1.TAG_MEMBER, a_name("m_x"), a_fund(0x0008), a_member_at(0))])
    tab = node(dwarf1.TAG_ARRAY, a_subscr(4), key="int4")
    two = node(dwarf1.TAG_ARRAY, a_subscr(2, 3), key="int23")
    variables = [
        node(dwarf1.TAG_GLOBAL_VAR, a_name("gtab"), a_addr(P + 0x100), a_user("int4")),
        node(dwarf1.TAG_GLOBAL_VAR, a_name("gptr"), a_addr(P + 0x110), a_pointer_to_fund(0x0001)),
        node(dwarf1.TAG_GLOBAL_VAR, a_name("gclear"), a_addr(P + 0x120), a_fund(0x0008)),
        node(dwarf1.TAG_GLOBAL_VAR, a_name("gflag"), a_addr(P + 0x310), a_fund(0x0003)),
        node(dwarf1.TAG_GLOBAL_VAR, a_name("gbad"), a_addr(P + 0x320), a_fund(0x0008)),
        node(dwarf1.TAG_GLOBAL_VAR, a_name("gchg"), a_addr(P + 0x330), a_user("CBar")),
        node(dwarf1.TAG_GLOBAL_VAR, a_name("gsa"), a_addr(P + 0x350), a_fund(0x0008)),
        node(dwarf1.TAG_GLOBAL_VAR, a_name("garr2"), a_addr(P + 0x360), a_user("int23")),
        node(dwarf1.TAG_GLOBAL_VAR, a_name("gfloat"), a_addr(P + 0x390), a_fund(0x000E)),
        node(dwarf1.TAG_GLOBAL_VAR, a_name("gsch"), a_addr(P + 0x398), a_fund(0x0002)),
        node(dwarf1.TAG_GLOBAL_SUB, (0x0111, struct.pack("<I", P + 0x40)), children=[
            node(dwarf1.TAG_LOCAL_VAR, a_name("count"), a_addr(P + 0x370), a_fund(0x0009)),
            node(dwarf1.TAG_LOCAL_VAR, a_name("onstack"), (0x0023, struct.pack("<H", 5) + b"\x01\x1d\0\0\0"),
                 a_fund(0x0008))]),
    ]
    return [node(dwarf1.TAG_UNIT, a_name("Z:\\dev\\gamez\\ztest\\x.cpp"), children=[foo, bar, tab, two, *variables])]


def test_dwarf_variables_and_types():
    debug = dwarf1.Debug(encode(debug_tree()))
    found = {v["name"]: v for v in dwarf1.variables(debug)}
    assert sorted(found) == ["count", "garr2", "gbad", "gchg", "gclear", "gflag", "gfloat", "gptr", "gsa", "gsch",
                             "gtab"]
    assert found["count"]["scope"] == "function static" and found["gtab"]["scope"] == "global"
    assert found["gtab"]["unit"].endswith("x.cpp")
    assert found["gtab"]["type"]["kind"] == "array" and found["gtab"]["type"]["counts"] == [4]
    assert found["garr2"]["type"]["counts"] == [2, 3]
    assert found["gptr"]["type"] == {"kind": "pointer", "to": {"kind": "fundamental", "code": 1, "name": "char",
                                                                "size": 1}, "reference": False}
    assert found["gchg"]["type"]["name"] == "CBar" and found["gchg"]["type"]["size"] == 4
    layout = debug.layout(found["gchg"]["type"]["die"])
    assert [(m[0], m[1]) for m in layout["members"]] == [("m_x", 0)]
    assert dwarf1.type_size(debug, found["garr2"]["type"]) == 24


# --- synthetic executables ----------------------------------------------------------------------

LBU, LH, SB = 0x24, 0x21, 0x28


def program_words(base: int) -> list[int]:
    hi = base >> 16
    words = [0] * 128
    sinit = [asm.lui(asm.A0, hi), asm.jal(base + 0x80), asm.addiu(asm.A0, asm.A0, 0x300),  # the constructor
             asm.addu(asm.A0, asm.V0, asm.ZERO), asm.lui(asm.A1, hi), asm.jal(base + 0xC0),  # register
             asm.addiu(asm.A1, asm.A1, 0xA0), asm.JR_RA, asm.NOP]
    user = [asm.lui(asm.AT, hi), asm.lw(asm.V0, 0x308, asm.AT),                # gfoo.m_b
            asm.i_type(LBU, asm.AT, asm.V0, 0x310), asm.i_type(SB, asm.AT, asm.ZERO, 0x310),
            asm.addiu(3, asm.ZERO, 1), asm.i_type(SB, asm.AT, 3, 0x310),          # gflag: 0 and 1 stored
            asm.i_type(LH, asm.AT, asm.V0, 0x320),                               # gbad: 2 bytes of an int
            asm.JR_RA, asm.NOP]
    use2 = [asm.lui(asm.AT, hi), asm.i_type(0x31, asm.AT, 0, 0x390),            # gfloat: lwc1
            asm.i_type(LBU, asm.AT, asm.V0, 0x398), asm.JR_RA, asm.NOP]          # gsch: lbu on a schar
    sinit2 = [asm.lui(asm.A0, hi), asm.lui(asm.A1, hi), asm.addiu(asm.A0, asm.A0, 0x380),  # register gcode2
              asm.jal(base + 0xC0), asm.addiu(asm.A1, asm.A1, 0xA0), asm.JR_RA, asm.NOP]
    words[0:len(sinit)] = sinit
    words[0x10:0x10 + len(user)] = user
    words[0x18:0x18 + len(use2)] = use2
    words[0x38:0x38 + len(sinit2)] = sinit2
    for at in (0x80, 0xA0, 0xC0):
        words[at // 4:at // 4 + 2] = [asm.JR_RA, asm.NOP]
    words[0x100 // 4:0x110 // 4] = [1, 2, 3, 4]       # gtab
    words[0x110 // 4] = base + 0x140                   # gptr -> the string
    data = bytearray(struct.pack("<128I", *words))
    data[0x140:0x146] = b"HELLO\0"
    return list(struct.unpack("<128I", bytes(data)))


FUNCTIONS = [(0x00, 0x24, "__sinit_x.cpp"), (0x40, 0x24, "use__Fv"), (0x60, 0x14, "use2__Fv"),
             (0x80, 8, "__ct__4CFooFv"), (0xA0, 8, "__dt__4CFooFv"), (0xC0, 8, "__register_global_object"),
             (0xE0, 0x1C, "__sinit_y.cpp")]


def images():
    symbols = [elfimage.Symbol(P + o, n, s, elfimage.STT_FUNC, 1) for o, n, s in FUNCTIONS]
    return (elfimage.synthetic(program_words(R), base=R, memsz=0x400),
            elfimage.synthetic(program_words(P), base=P, symbols=symbols, memsz=0x400))


def function_map_text() -> str:
    head = "release_address\trelease_size\tclass\tprototype_address\tprototype_size\tprototype_symbol\n"
    return head + "".join(f"{hex(R + o)}\t{n}\texact\t{hex(P + o)}\t{n}\t{s}\n" for o, n, s in FUNCTIONS)


def test_code_scan_calls_stack_and_constants():
    release, _ = images()
    side = codefacts.Side("release", release, [(R + o, n) for o, n, _ in FUNCTIONS], None,
                          returns_this={R + 0x80}).scan()
    reg = [c for c in side.calls if c["target"] == R + 0xC0]
    assert reg[0]["args"][:2] == [("addr", R + 0x300), ("addr", R + 0xA0)]  # v0 after the constructor is this
    stores = [a["value"] for a in side.accesses[R + 0x310] if a["kind"] == "store"]
    assert stores == [("const", 0), ("const", 1)]
    assert [(a["offset"], a["width"]) for a in side.accesses_in(R + 0x300, 16)] == [(8, 4)]


def test_this_accesses_and_stack_slots():
    words = [asm.addu(asm.S0, asm.A0, asm.ZERO), asm.sw(asm.ZERO, 8, asm.S0), asm.addiu(asm.A0, asm.S0, 16),
             asm.jal(R + 0x40), asm.NOP, asm.lw(asm.V0, 4, asm.S0), asm.JR_RA, asm.NOP] + [0] * 8
    image = elfimage.synthetic(words, base=R)
    side = codefacts.Side("release", image, [(R, 32)], None)
    got = codefacts.this_accesses(side, R, 32)
    assert got == {"accesses": [("load", 4, 4), ("store", 8, 4)], "calls": [(R + 0x40, 16)], "via": [], "masks": []}
    kept = [asm.lui(asm.A0, R >> 16), asm.addiu(asm.A0, asm.A0, 0x300), asm.sw(asm.A0, 0x2C, asm.SP),
            asm.jal(R + 0x40), asm.NOP, asm.lw(asm.A0, 0x2C, asm.SP), asm.jal(R + 0x60), asm.NOP,
            asm.JR_RA, asm.NOP] + [0] * 6
    side = codefacts.Side("release", elfimage.synthetic(kept, base=R), [(R, 40)], None).scan()
    assert [c["args"][0] for c in side.calls] == [("addr", R + 0x300), ("addr", R + 0x300)]


# --- the fake programs and the plan -------------------------------------------------------------

HEADER = ("release_address", "release_size", "prototype_address", "prototype_size", "prototype_symbol",
          "prototype_section", "release_section", "class", "evidence", "witnesses", "flags", "withhold", "owner_file")
OWNER = "src/gamez/zTest/ztest.cpp"
GLOBALS = [  # offset, size, symbol, flags
    (0x100, "16", "gtab", "-"), (0x110, "4", "gptr", "-"), (0x120, "4", "gclear", "-"), (0x300, "16", "gfoo", "-"),
    (0x310, "1", "gflag", "-"), (0x320, "4", "gbad", "-"), (0x330, "4", "gchg", "-"), (0x340, "4", "gsrc", "-"),
    (0x350, "4", "gsa", "single-aligned"), (0x360, "24", "garr2", "-"),
    (0x380, "16", "gcode2", "single-aligned"), (0x390, "4", "gfloat", "single-aligned"), (0x398, "1", "gsch", "-")]


def make_root(tmp_path, layouts=None):
    docs = tmp_path / "docs" / "release"
    docs.mkdir(parents=True)
    rows = [{"release_address": hex(R + o), "release_size": s, "prototype_address": hex(P + o),
             "prototype_size": s, "prototype_symbol": n, "prototype_section": ".data", "release_section": ".data",
             "class": "exact", "evidence": "operand-exact:1", "witnesses": "1", "flags": f, "withhold": "-",
             "owner_file": OWNER} for o, s, n, f in GLOBALS]
    (tmp_path / gl.DATA_MAP).write_text("\t".join(HEADER) + "\n" + "".join(
        "\t".join(r[c] for c in HEADER) + "\n" for r in rows), encoding="utf-8", newline="\n")
    (tmp_path / gt.FUNCTION_MAP).write_text(function_map_text(), encoding="utf-8", newline="\n")
    record = {(hex(R + o), gl.LABEL): {"release_address": hex(R + o), "applied": gl.LABEL, "value": n,
                                        "source_pair": f"p {hex(P + o)} {n} (exact)", "date": "2026-11-27",
                                        "state": "saved 2026-11-27"} for o, _, n, _ in GLOBALS}
    record[(hex(R + 0x40), "reference")] = {"release_address": hex(R + 0x44), "applied": "reference",
                                            "value": f"to {hex(R + 0x308)} READ operand 1 ANALYSIS (pair-load)",
                                            "source_pair": "-", "date": "2026-11-28", "state": "saved 2026-11-28"}
    names.write_record(tmp_path, record)
    (tmp_path / gt.LAYOUTS).write_text(gt.layouts_tsv(layouts if layouts is not None else [
        {"class": "CBar", "verdict": "changed", "kind": "object", "sureness": "proven", "evidence": "test",
         "source": "test"},
        {"class": "CNowhere", "verdict": "changed", "kind": "object", "sureness": "noted", "evidence": "test",
         "source": "test"}]), encoding="utf-8", newline="\n")
    source = tmp_path / "src" / "gamez" / "zTest"
    source.mkdir(parents=True)
    (source / "ztest.cpp").write_text(f"// @socom-artifact defines .bss socom:data:{hex(P + 0x340)}\n", encoding="utf-8")
    return tmp_path


def make_ghidra(read_only=False):
    g = FakeGlobalTypes(read_only=read_only)
    release, prototype = images()
    for program, image in ((g.release, release), (g.prototype, prototype)):
        program.image = image
        for path, size in (("/int", 4), ("/char", 1), ("/uchar", 1), ("/bool", 1), ("/char *", 4), ("/float", 4),
                           ("/schar", 1),
                           ("/project/CFoo", 16), ("/project/CBar", 4), ("/string", None)):
            program.add_type(path, size)
        program.layouts["CFoo"] = [(0, 4, "int", "m_a"), (8, 4, "int", "m_b")]
        program.layouts["CBar"] = [(0, 4, "int", "m_x")]
    r = g.release
    r.segments = [("SECTION4", R, R + 0x1FF), (".bss", R + 0x200, R + 0x3FF)]
    r.data = {R + 0x120: ("undefined4", 4), R + 0x140: ("string", 6)}
    for o, _, n, _ in GLOBALS:
        r.labels[R + o] = [n]
        r.plates[R + o] = f"Release data map: exact pair with prototype {hex(P + o)} {n} (evidence operand-exact:1; flags none)"
    for o, n, _ in FUNCTIONS:
        r.add(R + o, R + o + n - 1, _)
    r.refs_from[R + 0x120] = []
    return g


def reader_for(g):
    reader = FakeGlobalTypes(read_only=True)
    reader.prototype, reader.release = g.prototype, g.release
    return reader


def plan_for(tmp_path, g, layouts=None):
    root = make_root(tmp_path, layouts)
    release, prototype = g.release.image, g.prototype.image
    debug = dwarf1.Debug(encode(debug_tree()))
    by_address = {}
    for v in dwarf1.variables(debug):
        by_address.setdefault(v["address"], []).append(v)
    plan = gt.build_plan(root, reader_for(g), None, release_image=release, prototype_image=prototype,
                         debug=(debug, by_address))
    return root, plan, gt.write_plan(root, plan)


def entry(plan, symbol):
    found = [e for e in plan["entries"] if e["symbol"] == symbol]
    assert len(found) == 1, found
    return found[0]


def test_plan_sources_and_guards(tmp_path):
    g = make_ghidra()
    root, plan, path = plan_for(tmp_path, g)
    tab = entry(plan, "gtab")
    assert tab["group"] == "dwarf" and tab["type"]["name"] == "int[4]" and tab["type"]["builds"] == ["/int[4]"]
    ptr = entry(plan, "gptr")
    assert ptr["type"]["name"] == "char *" and ptr["type"]["references"] == [{"from": hex(R + 0x110), "to": hex(R + 0x140)}]
    # analysis data in the range: planned over a clear (laid only with --clear)
    assert entry(plan, "gclear")["reason"] is None and entry(plan, "gclear")["type"]["name"] == "int"
    assert entry(plan, "gclear")["clear"]["items"][0]["type"] == "undefined4"
    foo = entry(plan, "gfoo")
    assert foo["group"] == "code" and foo["type"]["path"] == "/project/CFoo"
    assert foo["type"]["references_into"] == 1 and foo["source"].startswith("type from code evidence: release")
    flag = entry(plan, "gflag")
    assert flag["type"]["name"] == "bool" and "proven flag" in flag["source"]
    assert entry(plan, "gbad")["reason"].startswith("layout: release load")
    assert "a 2-byte access at +0 of the 4-byte int" in entry(plan, "gbad")["reason"]
    assert entry(plan, "gchg")["reason"].startswith("holds /project/CBar by value")
    assert entry(plan, "gsrc")["group"] == "source" and plan["summary"]["source_only_before"] == 1
    assert entry(plan, "gsrc")["reason"].startswith("source: no definition of gsrc")
    assert entry(plan, "gsa")["reason"] == "the data map flags single-aligned (rule B: no release access to confirm the type)"
    assert entry(plan, "gcode2")["type"]["path"] == "/project/CFoo" and entry(plan, "gcode2")["source"].endswith("(rule A)")
    assert entry(plan, "gfloat")["type"]["name"] == "float" and entry(plan, "gfloat")["source"].endswith("(rule B)")
    assert "lbu (unsigned) on the signed schar" in entry(plan, "gsch")["reason"]
    assert plan["changed_layouts_unmatched"] == ["CNowhere"]
    assert "an array of arrays the plugin cannot build" in entry(plan, "garr2")["reason"]
    assert foo["comment"]["text"].endswith("Type from code evidence: release constructor, registration name CFoo "
                                           f"({hex(R + 0x4)}, {hex(R + 0x14)}); prototype constructor, registration; "
                                           f"members agree with DWARF entry {gt.hx(foo_die(plan))} -> /project/CFoo, "
                                           "16 bytes")
    assert foo["comment"]["text"].split("\n")[0].startswith("Release data map: ")
    s = plan["summary"]
    assert s["planned"] == 7 and s["clear"]["objects"] == 1 and s["planned_single_aligned_by_rule"] == {"A": 1, "B": 1}
    assert s["planned_by_group_kind_block"] == {"code composite uninitialised": 2, "dwarf array initialised": 1,
                                                "dwarf pointer initialised": 1, "dwarf scalar initialised clear": 1,
                                                "dwarf scalar uninitialised": 2}


def foo_die(plan):
    debug = dwarf1.Debug(encode(debug_tree()))
    return next(o for o, e in debug.table.items() if e["attributes"].get(dwarf1.AT_NAME) == "CFoo")


def test_tracked_unchanged_row_lifts_a_derived_or_listed_class(tmp_path):
    g = make_ghidra()
    _, plan, _ = plan_for(tmp_path, g, layouts=[])
    assert entry(plan, "gchg")["type"]["path"] == "/project/CBar"


def test_types_resolution_and_access_rules():
    g = make_ghidra(read_only=True)
    g.release.add_type("/project/PNT", 12)
    g.release.layouts["PNT"] = [(0, 4, "float", "x"), (4, 4, "float", "y"), (8, 4, "float", "z")]
    g.release.add_type("/project/BITS", 4)
    g.release.layouts["BITS"] = [(0, 1, "uchar", "m_c"), (1, 1, "uint:1", "m_on"), (1, 1, "uint:7", "(unnamed)")]
    g.release.add_type("/project/GAP", 8)
    g.release.layouts["GAP"] = [(0, 4, "int", "a")]
    types = gt.Types(g, gt.sg.type_table(g, gb.RELEASE_PROGRAM), frozenset({"/project/CBar"}))
    assert types.check_access("PNT", 0, 8) is None  # a block copy of x and y
    assert "straddles" in types.check_access("PNT", 2, 4)
    assert types.check_access("BITS", 0, 4) is None  # the storage unit of the bitfields
    assert "hits padding" in types.check_access("GAP", 4, 4)
    assert types.check_access("char[16]", 3, 8) is None  # inside an array of scalars
    debug = dwarf1.Debug(encode(debug_tree()))
    bar = {"kind": "composite", "tag": "class", "name": "CBar", "size": 4,
           "die": next(o for o, e in debug.table.items() if e["attributes"].get(dwarf1.AT_NAME) == "CBar")}
    assert "placeholder" in types.resolve(debug, bar)["why"]
    assert types.resolve(debug, {"kind": "fundamental", "code": 0xA510, "name": "uint128", "size": 16})["why"]
    pointer = types.resolve(debug, {"kind": "pointer", "to": {"kind": "fundamental", "code": 8, "name": "int",
                                                              "size": 4}, "reference": False})
    assert pointer["path"] == "/int *" and types.adds(pointer) == ["/int *"] and types.plugin_check(pointer) is None
    g.release.add_type("/other/INT *", 4)
    types = gt.Types(g, gt.sg.type_table(g, gb.RELEASE_PROGRAM), frozenset())
    assert "the plugin takes for int *" in types.plugin_check(pointer)


def test_apply_dry_run_then_yes_record_and_confirm(tmp_path):
    g = make_ghidra()
    root, plan, path = plan_for(tmp_path, g)
    dry = gt.apply(root, path, reader_for(g), dry_run=True)
    assert dry["counts"] == {gt.TYPE_CODE: 2, gt.TYPE_COMMENT: 6, gt.TYPE_DWARF: 4} and not dry["stopped"]
    assert {w["body"]["clear_existing"] for w in dry["would_write"] if w["endpoint"] == "apply_data_type"} == {False}
    done = gt.apply(root, path, g, dry_run=False, today="2026-11-29", groups=("dwarf",))
    assert done["stopped"] is None, done["stopped"]
    assert done["counts"] == {gt.TYPE_COMMENT: 4, gt.TYPE_DWARF: 4}
    assert g.release.data[R + 0x100] == ("int[4]", 16) and g.added_types == ["/int[4]"]
    assert (R + 0x140, "DATA") in g.release.refs_from[R + 0x110]
    assert R + 0x300 not in g.release.data  # the code group was not selected
    plate = g.release.plates[R + 0x110].split("\n")
    assert plate[0].startswith("Release data map:") and plate[1].startswith("Type from the prototype's debug data")
    rows = names.read_record(root)
    assert rows[(hex(R + 0x100), gt.TYPE_DWARF)]["state"] == f"unsaved {done['report']}"
    with pytest.raises(names.Refused):
        gt.apply(root, path, g, dry_run=False)  # unsaved rows first
    confirmed = gt.confirm_saved(root, root / gt.OUT / done["report"], reader_for(g), today="2026-11-29")
    assert confirmed["confirmed"] == 8
    again = gt.apply(root, path, g, dry_run=False, groups=("code",))
    assert again["counts"] == {gt.TYPE_CODE: 2, gt.TYPE_COMMENT: 2}
    gt.confirm_saved(root, root / gt.OUT / again["report"], reader_for(g), today="2026-11-29")
    # the globals step keeps the added line when it replans its plate
    entry_ = {}
    gl.decide_comment(entry_, {"plate": g.release.plates[R + 0x300]}, {
        "flag_set": [], "class": "exact", "prototype_address": hex(P + 0x300), "prototype_symbol": "gfoo",
        "evidence": "operand-exact:1"})
    assert entry_["comment"]["text"] == g.release.plates[R + 0x300]


def test_apply_stops_when_the_type_reads_back_otherwise(tmp_path):
    g = make_ghidra()
    root, plan, path = plan_for(tmp_path, g)
    g.data_effects[R + 0x100] = lambda p: p.data.update({R + 0x180: ("undefined4", 4)})
    done = gt.apply(root, path, g, dry_run=False, only={hex(R + 0x100)})
    assert done["stop_kind"] == "AnalysisStop" and done["what_to_do"] == gl.AFTER_ANALYSIS
    assert names.read_record(root)[(hex(R + 0x100), gt.TYPE_DWARF)]["state"].startswith("unsaved")


def test_apply_stops_on_an_unplanned_type_table_row_and_records_what_was_sent(tmp_path):
    g = make_ghidra()
    root, plan, path = plan_for(tmp_path, g)
    g.data_effects[R + 0x390] = lambda p: p.add_type("/other/surprise", 4)
    done = gt.apply(root, path, g, dry_run=False, only={hex(R + 0x390)})
    assert done["stop_kind"] == "StopAfter" and "the type table gained ['/other/surprise']" in done["stopped"]
    assert done["written"] == [] and len(done["attempted"]) == 1
    assert names.read_record(root)[(hex(R + 0x390), gt.TYPE_DWARF)]["state"] == f"unsaved {done['report']}"
    with pytest.raises(names.Refused):
        gt.apply(root, path, g, dry_run=False)  # the sent write keeps the rerun out
    confirmed = gt.confirm_saved(root, root / gt.OUT / done["report"], reader_for(g), today="2026-11-29")
    assert confirmed["recorded_after_a_stop"] == 1 or confirmed["confirmed"] == 1


def test_a_refused_write_is_recorded_then_dropped_by_the_confirm(tmp_path):
    g = make_ghidra()
    root, plan, path = plan_for(tmp_path, g)
    g.refuse_types.add(R + 0x390)
    done = gt.apply(root, path, g, dry_run=False, only={hex(R + 0x390)})
    assert done["stop_kind"] == "StopAfter"
    assert names.read_record(root)[(hex(R + 0x390), gt.TYPE_DWARF)]["state"].startswith("unsaved")
    confirmed = gt.confirm_saved(root, root / gt.OUT / done["report"], reader_for(g), today="2026-11-29")
    assert confirmed["sent_but_not_in_the_program"] == 1
    assert (hex(R + 0x390), gt.TYPE_DWARF) not in names.read_record(root)


def test_apply_stops_before_a_label_made_after_the_plan(tmp_path):
    g = make_ghidra()
    root, plan, path = plan_for(tmp_path, g)
    g.release.labels[R + 0x104] = ["late_label"]
    done = gt.apply(root, path, g, dry_run=False, only={hex(R + 0x100)})
    assert done["stop_kind"] == "StopBefore" and "late_label" in done["stopped"] and g.sent == []
    assert g.release.data.get(R + 0x100) is None


def test_bit_masks_dwarf_bitfields_and_shifts():
    # lbu v0,2(a0); li v1,-9; and v0,v0,v1; sll a1,a2,3; or v0,v0,a1; sb v0,2(a0): bit 3 of byte +2
    AND, OR = 0x24, 0x25
    words = [asm.i_type(LBU, asm.A0, asm.V0, 2), asm.addiu(3, asm.ZERO, -9), (asm.V0 << 21) | (3 << 16) | (asm.V0 << 11) | AND,
             asm.sll(asm.A1, asm.A2, 3), (asm.V0 << 21) | (asm.A1 << 16) | (asm.V0 << 11) | OR,
             asm.i_type(SB, asm.A0, asm.V0, 2), asm.JR_RA, asm.NOP]
    side = codefacts.Side("release", elfimage.synthetic(words, base=R), [(R, 32)], None)
    assert codefacts.this_accesses(side, R, 32)["masks"] == [("this", 2, 1, 0x08)]
    bits = node(dwarf1.TAG_STRUCT, a_name("CBits"), a_size(4), children=[
        node(dwarf1.TAG_MEMBER, a_name("m_t"), a_fund(0x0009), a_member_at(0), (0x00C5, struct.pack("<H", 0)),
             (0x00D6, struct.pack("<I", 16))),
        node(dwarf1.TAG_MEMBER, a_name("m_a"), a_fund(0x0009), a_member_at(0), (0x00C5, struct.pack("<H", 16)),
             (0x00D6, struct.pack("<I", 1))),
        node(dwarf1.TAG_MEMBER, a_name("m_u"), a_fund(0x0009), a_member_at(0), (0x00C5, struct.pack("<H", 17)),
             (0x00D6, struct.pack("<I", 15)))])
    debug = dwarf1.Debug(encode([bits]))
    fields = dwarf1.bitfields(debug, 0)
    assert fields == [("m_t", 0, 16), ("m_a", 16, 1), ("m_u", 17, 15)]
    assert dwarf1.bits_fit(fields, 2, 1, 0x01) is None
    assert "part of m_u" in dwarf1.bits_fit(fields, 2, 1, 0x02)
    assert dwarf1.bits_fit(fields, 8, 1, 0x02) is None  # a unit holding no bitfield: a plain flags member
    g = make_ghidra(read_only=True)
    g.release.add_type("/project/CBits", 4)
    g.release.layouts["CBits"] = [(0, 2, "uint:16", "m_t"), (2, 1, "uint:1", "m_a"), (2, 2, "uint:15", "m_u")]
    types = gt.Types(g, gt.sg.type_table(g, gb.RELEASE_PROGRAM), frozenset())
    assert "part of m_u" in types.check_bits(debug, "CBits", 2, 1, 0x02)
    assert types.check_bits(debug, "CBits", 2, 1, 0x01) is None
    # the same read-modify-write at a fixed address: lui at; lbu v0,0x310(at); andi v0,v0,0xfe; sb v0,0x310(at)
    fixed = [asm.lui(asm.AT, R >> 16), asm.i_type(LBU, asm.AT, asm.V0, 0x310), asm.i_type(0x0C, asm.V0, asm.V0, 0xFE),
             asm.i_type(SB, asm.AT, asm.V0, 0x310), asm.JR_RA, asm.NOP, 0, 0]
    scan = codefacts.Side("release", elfimage.synthetic(fixed, base=R), [(R, 24)], None).scan()
    assert [a["bits"] for a in scan.accesses[R + 0x310] if a["kind"] == "store"] == [0x01]
    assert gt.shifted({("load", 0, 4), ("load", 84, 4), ("load", 88, 4)},
                      {("load", 0, 4), ("load", 92, 4), ("load", 96, 4)}) == (84, 8)
    assert gt.shifted({("load", 0, 4)}, {("load", 4, 2)}) is None


def test_template_spellings_meet():
    listed = "std::__list_imp<const void *, std::allocator<const void *> >"
    table = "/project/std/__list_imp<void const*, std::allocator<void const*>>"
    assert gt.norm_path(gt.class_path(listed)) == gt.norm_path(table)
    row = {"class": listed, "verdict": "changed", "kind": "object", "sureness": "likely", "evidence": "", "source": ""}
    assert gt.norm_path(table) in gt.changed_set([row], [])
    assert gt.changed_set([row], [dict(row, verdict="unchanged")]) == {}


def test_bool_plate_names_the_prototype_stores():
    class Side:
        def __init__(self, role, accesses):
            self.role, self.accesses = role, accesses

    class Code:
        release = Side("release", {R: [{"kind": "load", "width": 1, "value": None, "at": R + 4}]})
        prototype = Side("prototype", {P: [{"kind": "store", "width": 1, "value": ("const", 1), "at": P + 4}]})

    proven, how = gt.flag_proof(Code, R, P)
    assert proven and how == "stores of 0 or 1: 1 in the prototype"


def test_apply_refuses_a_plan_of_another_map_or_layout_file(tmp_path):
    g = make_ghidra()
    root, plan, path = plan_for(tmp_path, g)
    layouts = (root / gt.LAYOUTS).read_text(encoding="utf-8")
    (root / gt.LAYOUTS).write_text(gt.layouts_tsv([]), encoding="utf-8", newline="\n")
    with pytest.raises(names.Refused, match="another docs/release/changed-layouts.tsv"):
        gt.apply(root, path, reader_for(g), dry_run=True)
    (root / gt.LAYOUTS).write_text(layouts, encoding="utf-8", newline="\n")
    fmap = root / gt.FUNCTION_MAP
    fmap.write_text(fmap.read_text(encoding="utf-8") + "0x400100\t4\tnew\t-\t-\t-\n", encoding="utf-8")
    with pytest.raises(names.Refused, match="another docs/release/function-map.tsv"):
        gt.apply(root, path, reader_for(g), dry_run=True)


def test_bridge_client_refuses_other_writes():
    client = FakeGlobalTypes()
    with pytest.raises(gb.WriteRefused):
        client.write("create_label", gb.RELEASE_PROGRAM, address="0x1", name="x")
    with pytest.raises(gb.WriteRefused):
        client.write("apply_data_type", gb.RELEASE_PROGRAM, address="0x1", type_name="int")
    with pytest.raises(gb.WriteRefused):
        client.write("set_comment", gb.PROTOTYPE_PROGRAM, address="0x1", comment="x", type="plate")


def test_class_path_spelling():
    assert gt.class_path("zdb::CCamera") == "/project/zdb/CCamera"
    assert gt.class_path("std::basic_filebuf<char, std::char_traits<char> >") == \
        "/project/std/basic_filebuf<char, std::char_traits<char>>"
    assert gt.class_path("@unnamed@hud_cpp@::CScoreBmp") == "/project/@unnamed@hud_cpp@/CScoreBmp"
