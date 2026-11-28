"""Stage 3 global types, the decisions of 2026-11-28: accepted layout rows, the source group, vtable-only
rows, and the clear of analysis data (the plan's guards, the bridge client's allowance, the apply)."""
from __future__ import annotations

import struct

import pytest

import asm
import dwarf1
import elfimage
import ghidra_bridge as gb
import globals as gl
import globaltypes as gt
import names
import signatures as sg
import srcdecl
from fake_globaltypes import FakeGlobalTypes
from test_globaltypes import a_name, encode, node, plan_for, entry, make_ghidra, reader_for

R, P = 0x400000, 0x300000
OWNER = "src/gamez/zTest/ztest.cpp"


@pytest.fixture(autouse=True)
def quick_settle(monkeypatch):
    monkeypatch.setattr(names, "QUIET_SECONDS", 0.0)
    monkeypatch.setattr(names, "POLL_SECONDS", 0.0)


# --- decision 1: an accepted changed layout ---------------------------------------------------------

def test_accepted_row_lays_the_type_and_quotes_the_note(tmp_path):
    g = make_ghidra()
    layouts = [{"class": "CBar", "verdict": "changed-accepted", "kind": "object", "sureness": "proven",
                "evidence": "test", "source": "user 2026-11-28", "note": "the release sets a fourth flag in byte +2"},
               {"class": "CNowhere", "verdict": "changed", "kind": "object", "sureness": "noted", "evidence": "test",
                "source": "test", "note": "-"}]
    _, plan, _ = plan_for(tmp_path, g, layouts=layouts)
    chg = entry(plan, "gchg")
    assert chg["type"]["path"] == "/project/CBar"
    assert "the release differs from this type: the release sets a fourth flag in byte +2 (accepted, user 2026-11-28)" \
        in chg["comment"]["line"]
    assert plan["summary"]["planned_with_an_accepted_layout"] == 1
    assert [x["class"] for x in plan["accepted_layouts"]] == ["CBar"]


def test_accepted_rows_lift_derived_rows_only_for_their_class():
    derived = [{"class": "zdb::DiIntersect", "verdict": "changed", "kind": "object", "sureness": "proven",
                "evidence": "", "source": "derived"},
               {"class": "zdb::CDI", "verdict": "changed", "kind": "object", "sureness": "proven", "evidence": "",
                "source": "derived"}]
    tracked = [dict(derived[0], verdict="changed-accepted", note="bit 3", source="user 2026-11-28")]
    changed = gt.changed_set(derived, tracked)
    assert sorted(changed) == [gt.norm_path("/project/zdb/CDI")]
    assert sorted(gt.accepted_set(tracked)) == [gt.norm_path("/project/zdb/DiIntersect")]


def test_an_accepted_row_needs_a_note(tmp_path):
    (tmp_path / "docs" / "release").mkdir(parents=True)
    (tmp_path / gt.LAYOUTS).write_text(gt.layouts_tsv([{"class": "X", "verdict": "changed-accepted", "kind": "object",
                                                        "sureness": "proven", "evidence": "e", "source": "user",
                                                        "note": "-"}]), encoding="utf-8")
    with pytest.raises(names.Refused, match="without a note"):
        gt.read_layouts(tmp_path)


# --- a second synthetic world: the source group, vtable rows, the clear ----------------------------

LW, SW, LWC1, SWC1 = 0x23, 0x2B, 0x31, 0x39


def cop1_s(funct, fd, fs, ft):
    return (0x11 << 26) | (0x10 << 21) | (ft << 16) | (fs << 11) | (fd << 6) | funct


def cvt_s_w(fd, fs):
    return (0x11 << 26) | (0x14 << 21) | (fs << 11) | (fd << 6) | 0x20
FUNCTIONS = [(0x00, 0x20, "use__Fv"), (0x40, 0x10, "__ct__3CVtFv"), (0x60, 0x10, "Get__4CBoxFv"),
             (0x80, 0x10, "Get__4CBadFv"), (0xA0, 0x10, "__ct__3CVbFv"), (0xC0, 0x30, "fpu__Fv")]
# offset, size, symbol, group: globals (a decision of the globals step) or source (a declaration)
OBJECTS = [(0x200, 4, "gc_one"), (0x210, 12, "gc_multi"), (0x220, 4, "gc_ptr"), (0x230, 4, "gc_ptr2"),
           (0x240, 8, "gc_lab"), (0x250, 8, "gc_str"), (0x260, 8, "gc_lane"), (0x270, 4, "gc_nb"), (0x274, 4, "gc_after"),
           (0x280, 4, "gc_cross"), (0x2A0, 8, "gs_arr"),
           (0x404, 4, "gs_int"), (0x408, 4, "gs_ptr"), (0x40C, 4, "gs_flt"), (0x410, 12, "gs_ph"), (0x420, 8, "gs_box"),
           (0x428, 8, "gs_bad"), (0x430, 4, "gs_port"), (0x434, 1, "init$12"), (0x438, 4, "gs_noacc"),
           (0x440, 8, "gvt"), (0x450, 8, "gvb"), (0x290, 4, "gc_tail"),
           (0x460, 4, "gs_fw"), (0x464, 4, "gs_fr"), (0x468, 4, "gs_fs"), (0x46C, 4, "gs_fsw"), (0x470, 4, "tadr$7"),
           (0x474, 4, "locals")]
DECISIONS = {0x200: ("float", 4), 0x210: ("PNT", 12), 0x220: ("char *", 4), 0x230: ("int", 4), 0x240: ("int[2]", 8),
             0x250: ("char[8]", 8), 0x260: ("int[2]", 8), 0x270: ("float", 4), 0x280: ("float", 4),
             0x290: ("float", 4)}
APPROVED = ("gc_one", "gc_multi", "gc_ptr", "gc_ptr2")  # gc_nb waits for the user
SOURCE = f"""// @socom-artifact defines .data socom:data:{hex(P + 0x2A0)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x404)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x408)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x40C)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x410)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x420)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x428)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x430)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x434)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x438)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x440)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x450)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x460)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x464)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x468)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x46C)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x470)}
// @socom-artifact defines .bss socom:data:{hex(P + 0x474)}

/* @socom-skeleton stub gs_arr */
static float gs_arr[2] = {{1.0f, 2.0f}};

/* @socom-skeleton stub gs_int */
static int gs_int;

/* @socom-skeleton stub gs_ptr */
char *gs_ptr;

/* @socom-skeleton stub gs_flt */
static float gs_flt; /* the camera's speed */

/* @socom-skeleton stub gs_ph */
static int gs_ph[3];

/* @socom-skeleton stub gs_box */
static CBox gs_box;

/* @socom-skeleton stub gs_bad */
static CBad gs_bad;

#ifdef SOCOM_PORT
/* @socom-skeleton stub gs_port */
static int gs_port;
#endif

/* @socom-skeleton stub gs_noacc */
static int gs_noacc;

/* @socom-skeleton stub gvt */
static CVt gvt;

/* @socom-skeleton stub gvb */
static CVb gvb;

/* @socom-skeleton stub gs_fw */
static int gs_fw = 0x42c40000;

/* @socom-skeleton stub gs_fr */
static int gs_fr;

/* @socom-skeleton stub gs_fs */
static int gs_fs;

/* @socom-skeleton stub gs_fsw */
static int gs_fsw;

void drain()
{{
	u32 tadr;
	tadr = 1;
}}

/* @socom-skeleton stub locals */
/* port: element type unproven (the earlier port had int) */
static void *locals;
"""


def words_of(base: int) -> list[int]:
    hi = base >> 16
    words = [0] * 256
    words[0:7] = [asm.lui(asm.AT, hi), asm.lw(asm.V0, 0x404, asm.AT), asm.lw(3, 0x408, asm.AT),
                  asm.i_type(LWC1, asm.AT, 0, 0x40C), asm.i_type(LWC1, asm.AT, 0, 0x2A0), asm.JR_RA, asm.NOP]
    words[0x40 // 4:0x40 // 4 + 3] = [asm.sw(asm.ZERO, 4, asm.A0), asm.JR_RA, asm.NOP]
    words[0x60 // 4:0x60 // 4 + 3] = [asm.lw(asm.V0, 4, asm.A0), asm.JR_RA, asm.NOP]
    words[0x80 // 4:0x80 // 4 + 3] = [asm.lw(asm.V0, 4, asm.A0), asm.JR_RA, asm.NOP]
    words[0xA0 // 4:0xA0 // 4 + 3] = [asm.sw(asm.ZERO, 8, asm.A0), asm.JR_RA, asm.NOP]
    # an int read by the FPU as a float, one converted, one stored from cvt.w.s, one stored from add.s
    words[0xC0 // 4:0xC0 // 4 + 11] = [asm.lui(asm.AT, hi), asm.i_type(LWC1, asm.AT, 2, 0x460), cop1_s(0x00, 4, 2, 2),
                                       asm.i_type(LWC1, asm.AT, 6, 0x464), cvt_s_w(6, 6), cop1_s(0x24, 8, 4, 0),
                                       asm.i_type(SWC1, asm.AT, 8, 0x468), cop1_s(0x00, 10, 4, 4),
                                       asm.i_type(SWC1, asm.AT, 10, 0x46C), asm.JR_RA, asm.NOP]
    words[0x220 // 4] = base + 0x300  # gc_ptr -> the string
    words[0x2A0 // 4:0x2A0 // 4 + 2] = [0x3F800000, 0x40000000]
    data = bytearray(struct.pack("<256I", *words))
    data[0x300:0x308] = b"HELLO!!\0"
    return list(struct.unpack("<256I", bytes(data)))


def world(tmp_path):
    docs = tmp_path / "docs" / "release"
    docs.mkdir(parents=True)
    rows = [{"release_address": hex(R + o), "release_size": str(n), "prototype_address": hex(P + o),
             "prototype_size": str(n), "prototype_symbol": s, "prototype_section": ".data", "release_section": ".data",
             "class": "exact", "evidence": "operand-exact:1", "witnesses": "1", "flags": "-", "withhold": "-",
             "owner_file": OWNER} for o, n, s in OBJECTS]
    header = ("release_address", "release_size", "prototype_address", "prototype_size", "prototype_symbol",
              "prototype_section", "release_section", "class", "evidence", "witnesses", "flags", "withhold", "owner_file")
    (tmp_path / gl.DATA_MAP).write_text("\t".join(header) + "\n" + "".join(
        "\t".join(r[c] for c in header) + "\n" for r in rows), encoding="utf-8", newline="\n")
    head = "release_address\trelease_size\tclass\tprototype_address\tprototype_size\tprototype_symbol\n"
    (tmp_path / gt.FUNCTION_MAP).write_text(head + "".join(f"{hex(R + o)}\t{n}\texact\t{hex(P + o)}\t{n}\t{s}\n"
                                                           for o, n, s in FUNCTIONS), encoding="utf-8", newline="\n")
    record = {(hex(R + o), gl.LABEL): {"release_address": hex(R + o), "applied": gl.LABEL, "value": s,
                                       "source_pair": f"p {hex(P + o)} {s} (exact)", "date": "2026-11-27",
                                       "state": "saved 2026-11-27"} for o, _, s in OBJECTS}
    record[(hex(R + 0x264), gt.TYPE_DWARF)] = {"release_address": hex(R + 0x264), "applied": gt.TYPE_DWARF,
                                               "value": "pointer (/pointer, 4 bytes)", "source_pair": "-",
                                               "date": "2026-11-28", "state": "saved 2026-11-28"}
    names.write_record(tmp_path, record)
    (tmp_path / gt.LAYOUTS).write_text(gt.layouts_tsv([
        {"class": "CVt", "verdict": "changed", "kind": "vtable", "sureness": "proven", "source": "test", "note": "-",
         "evidence": "primary vtable 3 slots at 0x300a00 in the prototype, 4 at 0x400a00 in the release"},
        {"class": "CVb", "verdict": "changed", "kind": "vtable", "sureness": "proven", "source": "test", "note": "-",
         "evidence": "primary vtable 5 slots at 0x300b00 in the prototype, 4 at 0x400b00 in the release"}]),
        encoding="utf-8", newline="\n")
    approve(tmp_path, [f"{hex(R + o)}\t{s}\tglobals\tuser\t2026-11-28\tthe list" for o, _, s in OBJECTS if s in APPROVED])
    (tmp_path / "src" / "gamez" / "zTest").mkdir(parents=True)
    (tmp_path / OWNER).write_text(SOURCE, encoding="utf-8")
    entries = [{"address": hex(R + o), "prototype": hex(P + o), "symbol": s, "module": "gamez/zTest",
                "type_reason": "analysis defined data in the range (step C)",
                "step_c": {"type": DECISIONS[o][0], "bytes": DECISIONS[o][1], "items": []}}
               for o, _, s in OBJECTS if o in DECISIONS]
    body = {"kind": gl.PLAN_KIND, "schema_version": gl.PLAN_SCHEMA, "program": gb.RELEASE_PROGRAM, "selection": "--all",
            "data_map_sha256": gl.current_map_sha(tmp_path), "entries": entries}
    body["plan_sha256"] = names.sha256_text(names.canonical(body))
    (tmp_path / gt.GLOBALS_PLAN).parent.mkdir(parents=True)
    (tmp_path / gt.GLOBALS_PLAN).write_text(names.canonical(body), encoding="utf-8", newline="\n")
    return tmp_path


def approve(root, lines):
    (root / gt.APPROVALS).write_text("\t".join(gt.APPROVAL_COLUMNS) + "\n" + "".join(x + "\n" for x in lines),
                                     encoding="utf-8", newline="\n")


def images():
    symbols = [elfimage.Symbol(P + o, n, s, elfimage.STT_FUNC, 1) for o, n, s in FUNCTIONS]
    return (elfimage.synthetic(words_of(R), base=R, memsz=0x800),
            elfimage.synthetic(words_of(P), base=P, symbols=symbols, memsz=0x800))


def ghidra(**kw):
    g = FakeGlobalTypes(**kw)
    release, prototype = images()
    for program, image in ((g.release, release), (g.prototype, prototype)):
        program.image = image
        for path, size in (("/int", 4), ("/char", 1), ("/uchar", 1), ("/float", 4), ("/char *", 4), ("/string", None),
                           ("/int[2]", 8), ("/char[8]", 8), ("/project/PNT", 12), ("/project/CBox", 8),
                           ("/project/CBad", 8), ("/project/CVt", 8), ("/project/CVb", 8)):
            program.add_type(path, size)
        program.layouts.update({"PNT": [(0, 4, "float", "x"), (4, 4, "float", "y"), (8, 4, "float", "z")],
                                "CBox": [(0, 4, "int", "a"), (4, 4, "int", "b")], "CBad": [(0, 4, "int", "a")],
                                "CVt": [(0, 4, "int *", "__vt"), (4, 4, "int", "m_x")],
                                "CVb": [(0, 4, "int *", "__vt"), (4, 4, "int", "m_x")]})
    r = g.release
    r.segments = [("SECTION4", R, R + 0x3FF), (".bss", R + 0x400, R + 0x7FF)]
    r.data = {R + 0x200: ("undefined4", 4), R + 0x210: ("undefined4", 4), R + 0x214: ("undefined4", 4),
              R + 0x218: ("undefined4", 4), R + 0x220: ("pointer", 4), R + 0x230: ("undefined4", 4),
              R + 0x240: ("undefined4", 4), R + 0x250: ("string", 8), R + 0x260: ("undefined4", 4),
              R + 0x264: ("pointer", 4), R + 0x270: ("undefined4", 4), R + 0x274: ("int", 4),
              R + 0x27C: ("undefined8", 8), R + 0x290: ("undefined8", 8), R + 0x300: ("string", 8)}
    r.refs_from = {R + 0x220: [(R + 0x300, "DATA")], R + 0x230: [(R + 0x304, "DATA")]}
    r.refs_to = {R + 0x200: ["From 00400000 in use [READ]"], R + 0x214: ["From 00400004 in use [READ]"]}
    for o, _, s in OBJECTS:
        r.labels[R + o] = [s]
        r.plates[R + o] = f"Release data map: exact pair with prototype {hex(P + o)} {s} (evidence operand-exact:1; flags none)"
    r.labels[R + 0x244] = ["another_object"]
    for o, n, s in FUNCTIONS:
        r.add(R + o, R + o + n - 1, s)
    return g


def reader(g):
    out = FakeGlobalTypes(read_only=True)
    out.prototype, out.release = g.prototype, g.release
    return out


def plan2(tmp_path, g):
    root = world(tmp_path)
    release, prototype = images()
    debug = dwarf1.Debug(encode([node(dwarf1.TAG_UNIT, a_name("Z:\\dev\\gamez\\ztest\\x.cpp"))]))
    plan = gt.build_plan(root, reader(g), None, release_image=release, prototype_image=prototype, debug=(debug, {}))
    return root, plan, gt.write_plan(root, plan)


# --- decision 2: the source group ------------------------------------------------------------------

def test_source_reader_finds_fenced_and_unfenced_declarations(tmp_path):
    (tmp_path / "a.cpp").write_text(
        "/* x */\nnamespace {\nfloat peek;\n}\n/* @socom-skeleton stub m_v__4CFoo */\nshort CFoo::m_v = -1;\n"
        "static const char *const names[3] = { \"a\", \"b;\", \"c\" }; /* the names */\n"
        "void f() { static int tmp; tmp = 1; }\nvoid g() { static int tmp; }\n"
        "zdb::DiIntersect dilr0(16);\nvoid (*hook)(int);\n", encoding="utf-8")
    found = srcdecl.find(tmp_path, "a.cpp", "m_v__4CFoo")
    assert (found["base"], found["scope"], found["fence"], found["line"]) == ("short", "CFoo", "stub", 6)
    names_ = srcdecl.find(tmp_path, "a.cpp", "names")
    assert names_["base"] == "char" and names_["pointers"] == 1 and names_["dims"] == [3] and "the names" in names_["comment"]
    assert srcdecl.find(tmp_path, "a.cpp", "peek")["base"] == "float"
    assert "ambiguous" in srcdecl.find(tmp_path, "a.cpp", "tmp$12")["why"]
    assert srcdecl.find(tmp_path, "a.cpp", "dilr0")["constructor_args"] is True
    assert srcdecl.find(tmp_path, "a.cpp", "hook")["why"] == "a pointer to a function"
    assert srcdecl.variable_of("N_ATOMS__Q23zdb5CGrid") == ("N_ATOMS", "CGrid", False)
    assert srcdecl.variable_of("dilr__18@unnamed@seal_cpp@") == ("dilr", None, True)


def test_source_group_plans_scalars_pointers_arrays_and_instances(tmp_path):
    g = ghidra()
    _, plan, _ = plan2(tmp_path, g)
    assert entry(plan, "gs_int")["type"]["name"] == "int" and entry(plan, "gs_int")["group"] == "source"
    assert entry(plan, "gs_ptr")["type"]["name"] == "char *"
    flt = entry(plan, "gs_flt")
    assert flt["comment"]["line"].startswith(f"Type from the reconstructed source (not from debug data): {OWNER}:")
    assert "declares float -> /float, 4 bytes" in flt["comment"]["line"]
    arr = entry(plan, "gs_arr")
    assert arr["type"]["name"] == "float[2]" and arr["type"]["builds"] == ["/float[2]"] and arr["block"] == "initialised"
    assert entry(plan, "gs_box")["type"]["path"] == "/project/CBox"
    assert "skeleton placeholder" in entry(plan, "gs_ph")["reason"]
    assert "access this outside the type" in entry(plan, "gs_bad")["reason"]
    assert "SOCOM_PORT" in entry(plan, "gs_port")["reason"]
    assert entry(plan, "init$12")["reason"].startswith("source: a compiler guard flag")
    assert entry(plan, "gs_noacc")["reason"] == "source: no release access to confirm a scalar or pointer the source declares"
    s = plan["summary"]
    assert s["withheld_by_group"]["source: source: skeleton placeholder"] == 2  # gs_ph and locals
    assert "says the type is unproven or a guess" in entry(plan, "locals")["reason"]
    assert "declares tadr as an automatic local, not the static object tadr$7" in entry(plan, "tadr$7")["reason"]
    # integers the FPU reads or writes
    assert entry(plan, "gs_fw")["reason"].startswith("layout: release load at 0x4000c4: declared int, the release uses "
                                                     "the word as a float (lwc1 at 0x4000c4, then 0x4000c8 uses f2")
    assert entry(plan, "gs_fr")["type"]["name"] == "int"  # lwc1 then cvt.s.w
    assert entry(plan, "gs_fs")["type"]["name"] == "int"  # swc1 from cvt.w.s
    assert "swc1 at 0x4000e0 stores f10 from 0x4000dc, not from cvt.w.s" in entry(plan, "gs_fsw")["reason"]
    assert [x["symbol"] for x in plan["source_defects"]] == ["gs_fw", "gs_fsw"]
    assert s["source_defects"] == 2


# --- decision 3: vtable-only rows --------------------------------------------------------------------

def test_vtable_rows_withhold_only_without_object_evidence(tmp_path):
    g = ghidra()
    _, plan, _ = plan2(tmp_path, g)
    vt = entry(plan, "gvt")
    assert vt["type"]["path"] == "/project/CVt"
    assert "its vtable differs in the release (4 slots against 3)" in vt["comment"]["line"]
    vb = entry(plan, "gvb")
    assert vb["type"] is None and "whose vtable the release changed (4 slots against 5)" in vb["reason"]
    verdicts = {v["class"]: v for v in plan["vtable_classes"]}
    assert verdicts["CVt"]["holds"] and verdicts["CVt"]["methods"] == 1
    assert not verdicts["CVb"]["holds"] and verdicts["CVb"]["against"]


# --- decision 4: the clear -----------------------------------------------------------------------------

def test_clear_plan_guards(tmp_path):
    g = ghidra()
    _, plan, _ = plan2(tmp_path, g)
    one = entry(plan, "gc_one")
    assert one["group"] == "globals" and one["type"]["name"] == "float"
    assert one["clear"]["items"] == [{"address": hex(R + 0x200), "length": 4, "type": "undefined4"}]
    assert one["clear"]["references_to"] == {hex(R + 0x200): 1}
    assert len(entry(plan, "gc_multi")["clear"]["items"]) == 3
    ptr = entry(plan, "gc_ptr")
    assert ptr["clear"]["recreated"] == [{"from": hex(R + 0x220), "to": hex(R + 0x300), "type": "DATA"}]
    assert ptr["clear"]["re_add"] == [] and ptr["type"]["references"] == [{"from": hex(R + 0x220), "to": hex(R + 0x300)}]
    again = entry(plan, "gc_ptr2")
    assert again["clear"]["re_add"] == [{"from": hex(R + 0x230), "to": hex(R + 0x304), "type": "DATA", "operand": 0,
                                         "source": "ANALYSIS"}]
    assert "another_object" in entry(plan, "gc_lab")["reason"]
    assert "is string, not an analysis item" in entry(plan, "gc_str")["reason"]
    assert "a type this lane laid" in entry(plan, "gc_lane")["reason"]
    assert "reaches outside" in entry(plan, "gc_cross")["reason"]
    nb = entry(plan, "gc_nb")
    assert nb["clear"]["neighbours"]["after"] == [hex(R + 0x274), 4, "int"]
    assert "laid after clearing analysis data (the user's decision of 2026-11-28): undefined4 at" in nb["comment"]["line"]
    assert plan["summary"]["clear"]["objects"] == 5 and plan["globals_plan"]["decisions"] == len(DECISIONS)
    assert "reaches outside" in entry(plan, "gc_tail")["reason"]  # an item that starts inside and reaches past
    assert plan["summary"]["clear"]["approved_by_group"] == {"globals": 4}
    assert nb["clear"]["approved"] is False and nb["clear"]["approval"] == gt.NOT_APPROVED


def test_bridge_client_clear_allowance():
    plain = FakeGlobalTypes()
    with pytest.raises(gb.WriteRefused):
        plain.write("apply_data_type", gb.RELEASE_PROGRAM, address="0x400200", type_name="float", clear_existing=True)
    with pytest.raises(gb.WriteRefused):  # the globals step's client
        FakeGlobalTypes(writes=gb.GLOBALS_WRITES).write("apply_data_type", gb.RELEASE_PROGRAM, address="0x400200",
                                                         type_name="float", clear_existing=True)
    client = FakeGlobalTypes(writes=gb.CLEAR_WRITES, clears={("0x400200", "float")},
                             clear_references={("0x400230", "0x400304", "DATA")})
    client.release.image = images()[0]
    with pytest.raises(gb.WriteRefused):
        client.write("apply_data_type", gb.RELEASE_PROGRAM, address="0x400204", type_name="float", clear_existing=True)
    with pytest.raises(gb.WriteRefused):
        client.write("apply_data_type", gb.RELEASE_PROGRAM, address="0x400200", type_name="int", clear_existing=True)
    with pytest.raises(gb.WriteRefused):
        client.write("add_memory_reference", gb.RELEASE_PROGRAM, from_address="0x400230", to_address="0x400308",
                     ref_type="DATA", source_type="ANALYSIS", operand_index=0)
    client.write("apply_data_type", gb.RELEASE_PROGRAM, address="0x400200", type_name="float", clear_existing=True)
    with pytest.raises(gb.WriteRefused):  # once
        client.write("apply_data_type", gb.RELEASE_PROGRAM, address="0x400200", type_name="float", clear_existing=True)


def clear_client(plan, g, groups=("globals",), only=frozenset()):
    allowance = gt.clear_allowance(plan, groups, only)
    client = FakeGlobalTypes(writes=gb.CLEAR_WRITES, clears=allowance["types"], clear_references=allowance["references"])
    client.prototype, client.release = g.prototype, g.release
    return client


def test_clear_apply_reads_back_and_records(tmp_path):
    g = ghidra()
    root, plan, path = plan2(tmp_path, g)
    dry = gt.apply(root, path, reader(g), dry_run=True, groups=("globals",), clear=True)
    assert not dry["stopped"] and dry["counts"] == {gl.TYPE: 4, gt.CLEAR: 6, gt.REFERENCE: 1, gt.TYPE_COMMENT: 4}
    assert dry["clear_not_approved_by_the_user_yet"] == {"globals": 1}
    assert {w["body"]["clear_existing"] for w in dry["would_write"] if w.get("endpoint") == "apply_data_type"} == {True}
    plain = gt.apply(root, path, reader(g), dry_run=True, groups=("source",))
    assert all(not w.get("body", {}).get("clear_existing") for w in plain["would_write"])
    with pytest.raises(names.Refused, match="clear allowance"):
        gt.apply(root, path, FakeGlobalTypes(), dry_run=False, groups=("globals",), clear=True)
    client = clear_client(plan, g)
    done = gt.apply(root, path, client, dry_run=False, groups=("globals",), clear=True, today="2026-11-29")
    assert done["stopped"] is None, done["stopped"]
    r = g.release
    assert r.data[R + 0x200] == ("float", 4) and r.data[R + 0x210] == ("PNT", 12)
    assert R + 0x214 not in r.data and R + 0x218 not in r.data
    assert r.data[R + 0x274] == ("int", 4)  # the neighbour
    assert r.refs_from[R + 0x220] == [(R + 0x300, "DATA")]  # made again by char *
    assert r.refs_from[R + 0x230] == [(R + 0x304, "DATA")]  # re-added
    assert r.refs_to[R + 0x214] == ["From 00400004 in use [READ]"]  # references to the range stay
    assert r.labels[R + 0x270] == ["gc_nb"] and r.plates[R + 0x200].split("\n")[0].startswith("Release data map:")
    assert r.data[R + 0x270] == ("undefined4", 4)  # gc_nb: planned, not approved, not cleared
    rows = names.read_record(root)
    assert rows[(hex(R + 0x214), gt.CLEAR)]["value"].startswith("undefined4, 4 bytes, cleared for PNT")
    assert rows[(hex(R + 0x210), gl.TYPE)]["state"] == f"unsaved {done['report']}"
    assert rows[(hex(R + 0x230), gt.REFERENCE)]["value"].startswith(f"to {hex(R + 0x304)} DATA operand 0 ANALYSIS")
    confirmed = gt.confirm_saved(root, root / gt.OUT / done["report"], reader(g), today="2026-11-29")
    assert confirmed["confirmed"] == len(done["written"])
    # the globals step, replanned, finds its type present and plans nothing for these objects
    g.prototype.data[P + 0x200] = ("float", 4)
    e = {"address": hex(R + 0x200), "prototype": hex(P + 0x200), "type": None, "type_reason": None, "step_c": None}
    row = {"flag_set": [], "release_size": "4", "class": "exact", "prototype_size": "4"}
    rel_data = gl.DataIndex(gl.read_data(reader(g), gb.RELEASE_PROGRAM))
    gl.decide_type(e, row, reader(g), g.release.image, [(R, R + 0x3FF, "SECTION4")], rel_data,
                   gl.DataIndex(gl.read_data(reader(g), gb.PROTOTYPE_PROGRAM)),
                   sg.type_table(reader(g), gb.PROTOTYPE_PROGRAM), sg.type_table(reader(g), gb.RELEASE_PROGRAM),
                   gl.TypeInfo(reader(g), sg.type_table(reader(g), gb.RELEASE_PROGRAM)), [R + 0x200])
    assert e["type"]["present"] is True and e["step_c"] is None
    # a second run changes nothing
    again = gt.apply(root, path, clear_client(plan, g), dry_run=False, groups=("globals",), clear=True)
    assert again["written"] == [] and again["unchanged"]["type"] == 4


def test_clear_stops_before_when_the_range_changed(tmp_path):
    g = ghidra()
    root, plan, path = plan2(tmp_path, g)
    g.release.refs_to[R + 0x218] = ["From 00400008 in use [READ]"]  # a reference into the range after the plan
    done = gt.apply(root, path, clear_client(plan, g, only={hex(R + 0x210)}), dry_run=False, groups=("globals",),
                    clear=True, only={hex(R + 0x210)})
    assert done["stop_kind"] == "StopBefore" and done["sent"] == []
    assert g.release.data[R + 0x214] == ("undefined4", 4)


def test_a_refused_create_rolls_the_clear_back(tmp_path):
    g = ghidra()
    root, plan, path = plan2(tmp_path, g)
    client = clear_client(plan, g, only={hex(R + 0x210)})
    client.refuse_types.add(R + 0x210)
    done = gt.apply(root, path, client, dry_run=False, groups=("globals",), clear=True, only={hex(R + 0x210)})
    assert done["stop_kind"] == "StopAfter"
    assert g.release.data[R + 0x214] == ("undefined4", 4) and R + 0x210 in g.release.data  # rolled back
    rows = names.read_record(root)
    assert rows[(hex(R + 0x210), gl.TYPE)]["state"].startswith("unsaved")
    assert rows[(hex(R + 0x214), gt.CLEAR)]["state"].startswith("unsaved")
    out = gt.confirm_saved(root, root / gt.OUT / done["report"], reader(g), today="2026-11-29")
    assert out["sent_but_not_in_the_program"] == 4  # the type row and the three clear rows
    assert (hex(R + 0x214), gt.CLEAR) not in names.read_record(root)


def test_only_approved_clears_are_laid(tmp_path):
    g = ghidra()
    root, plan, path = plan2(tmp_path, g)
    allowance = gt.clear_allowance(plan, ("globals",))
    assert (hex(R + 0x270), "float") not in allowance["types"] and len(allowance["types"]) == 4
    done = gt.apply(root, path, clear_client(plan, g, only={hex(R + 0x270)}), dry_run=False, groups=("globals",),
                    clear=True, only={hex(R + 0x270)})
    assert done["stop_kind"] == "StopBefore" and gt.NOT_APPROVED in done["stopped"] and done["sent"] == []
    # the approval file is an input of the plan: another one needs a replan
    approve(root, ["globals\t*\tuser\t2026-11-29\tevery clear of the group"])
    with pytest.raises(names.Refused, match="clear-approved.tsv: replan"):
        gt.apply(root, path, reader(g), dry_run=True, groups=("globals",), clear=True)
    release, prototype = images()
    debug = dwarf1.Debug(encode([node(dwarf1.TAG_UNIT, a_name("Z:\\dev\\gamez\\ztest\\x.cpp"))]))
    plan = gt.build_plan(root, reader(g), None, release_image=release, prototype_image=prototype, debug=(debug, {}))
    assert entry(plan, "gc_nb")["clear"]["approved"] is True and "every clear of globals" in entry(plan, "gc_nb")["clear"]["approval"]
    # a row whose symbol is not the planned object's approves nothing
    approve(root, [f"{hex(R + 0x270)}\tother_name\tglobals\tuser\t2026-11-29\t-"])
    plan = gt.build_plan(root, reader(g), None, release_image=release, prototype_image=prototype, debug=(debug, {}))
    assert entry(plan, "gc_nb")["clear"]["approved"] is False and "names other_name" in entry(plan, "gc_nb")["clear"]["approval"]
    with pytest.raises(names.Refused, match="needs who approved it"):
        approve(root, ["dwarf\t*"])
        gt.read_approvals(root)


def test_a_clear_waits_while_analysis_runs(tmp_path):
    g = ghidra()
    root, plan, path = plan2(tmp_path, g)
    client = clear_client(plan, g, only={hex(R + 0x200)})
    original = client.get_analysis_status
    calls = []

    def busy_at_the_write(q):  # idle for the preflight, busy right before the clear
        answer = original(q)
        if q["program"] != gb.RELEASE_PATH:
            return answer
        calls.append(1)
        return dict(answer, analyzing=len(calls) > 1)
    client.get_analysis_status = busy_at_the_write
    done = gt.apply(root, path, client, dry_run=False, groups=("globals",), clear=True, only={hex(R + 0x200)})
    assert done["stop_kind"] == "StopBefore" and "analysis is not idle" in done["stopped"] and done["sent"] == []
    assert g.release.data[R + 0x200] == ("undefined4", 4)


def test_the_fake_clear_widens_the_end_like_clearcodeunits():
    g = ghidra()
    r = g.release
    r.data[R + 0x2C0] = ("undefined8", 8)
    r.refs_from[R + 0x2C4] = [(R + 0x300, "DATA")]
    g.clear_code_units(r, R + 0x2BC, R + 0x2C1)  # the end lies inside the item: it goes whole, with its reference
    assert R + 0x2C0 not in r.data and R + 0x2C4 not in r.refs_from
    answer = g.post_apply_data_type(r, {"address": hex(R + 0x214), "type_name": "int", "clear_existing": False})
    assert answer == {"error": f"Error applying data type: Conflicting data exists at address {R + 0x214:08x}"}


def test_placeholder_rule_and_slot_counts():
    decl = {"base": "unsigned char", "pointers": 0, "dims": [28], "file": "f.cpp", "line": 3, "comment": ""}
    assert "exactly the symbol's 28 bytes" in gt.placeholder(decl, 28)
    assert gt.placeholder(decl, 32) is None  # not the symbol's size: a real buffer, checked like any array
    assert gt.placeholder(dict(decl, base="float", dims=[7]), 28) is None
    assert gt.placeholder(dict(decl, dims=[], comment="/* port: the skeleton placeholder was int[45] */"), 4) is None
    assert gt.placeholder(dict(decl, dims=[], comment="/* placeholder: a CAiCell */"), 4)
    assert gt.vtable_slots({"evidence": "primary vtable 21 slots at 0x1 in the prototype, 22 at 0x2 in the release"}) == (22, 21)


def test_the_globals_group_needs_clear(tmp_path, capsys):
    assert gt.main(["--root", str(tmp_path), "--apply", str(tmp_path / "x.json"), "--dry-run", "--groups", "globals"]) == 2
    assert "only over a clear" in capsys.readouterr().err


def test_a_clear_plan_entry_is_not_laid_without_clear(tmp_path):
    g = ghidra()
    root, plan, path = plan2(tmp_path, g)
    done = gt.apply(root, path, g, dry_run=False, groups=("source",))
    assert done["stopped"] is None, done["stopped"]
    assert g.cleared == [] and all(not s["body"].get("clear_existing") for s in g.sent)
    assert g.release.data[R + 0x404] == ("int", 4) and g.release.data[R + 0x200] == ("undefined4", 4)
