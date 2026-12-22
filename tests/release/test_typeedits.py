"""Stage 3, the last types: a structure corrected in place, its objects, new objects, a ``this`` type."""
from __future__ import annotations

import json

import pytest

import ghidra_bridge as gb
import globals as gl
import names
import typeedits as te
from fake_globals import FakeGlobals

BSS, OLD, NEW, F_THIS, F_DTOR = 0x500000, 0x500000, 0x500040, 0x400000, 0x400040
SPEC = {
    "layouts": [
        {"type": "CTab", "size": 12, "evidence": "constructor 0x400000",
         "fields": [[0, 4, "void *", "__vt"], [4, 4, "uint", "m_a"], [8, 4, "uint", "m_b"]]},
        {"type": "CHolder", "size": 16, "evidence": "new of 0x10 bytes",
         "fields": [[0, 12, "CTab", "m_tab"], [12, 4, "uint", "m_c"]]}],
    "side_effects": {},
    "steps": [["add", "CTab", 0, "void *", "__vt"], ["remove", "CHolder", "m_c"], ["add", "CTab", 4, "uint", "m_a"],
              ["add", "CTab", 8, "uint", "m_b"], ["add", "CHolder", 12, "uint", "m_c"]],
    "objects": [["0x500040", "CTab", 12, "0x400040", "__sinit_x.cpp"]],
    "prototypes": [["0x400000", "CWrong *", "void *", "CRight has no type yet"]],
}


class FakeTypes(FakeGlobals):
    """Structures with named fields: an add replaces what it overlaps and may grow the structure; a
    field whose type grew takes the free bytes after it, and grows a structure it ends."""

    rewrite = False  # the plugin's strict naming option

    def size(self, p, t):
        return 4 if t.endswith("*") or t == "uint" else p.structs[t][0]

    def propagate(self, p):
        for name in list(p.structs):
            size, fields = p.structs[name]
            for i, (o, s, t, n) in enumerate(fields):
                want = self.size(p, t)
                end = fields[i + 1][0] if i + 1 < len(fields) else None
                if want > s and (end is None or o + want <= end):
                    fields[i] = [o, want, t, n]
                    size = max(size, o + want)
            p.structs[name] = (size, fields)
            path = p.types[name][0][0]
            p.types[name] = [(path, size)]
            for a, (t, _) in list(p.data.items()):
                if t == name:
                    p.data[a] = (name, size)

    def get_get_struct_layout(self, q):
        p = self.program(q["program"])
        if q["struct_name"] not in p.structs:
            return f"Structure not found: {q['struct_name']}"
        size, fields = p.structs[q["struct_name"]]
        rows = "".join(f"{o:6d} | {s:4d} | {t:<20s} | {n}\n" for o, s, t, n in fields)
        return f"Structure: {q['struct_name']}\nSize: {size} bytes\nAlignment: 1\n\nLayout:\n{rows}"

    def post_add_struct_field(self, p, d):
        name, field, at, length = d["struct_name"], d["field_name"], d["offset"], self.size(p, d["field_type"])
        field = "p" + field if self.rewrite else field
        size, fields = p.structs[name]
        kept = [f for f in fields if f[0] + f[1] <= at or f[0] >= at + length]
        p.structs[name] = (max(size, at + length), sorted(kept + [[at, length, d["field_type"], field]]))
        self.propagate(p)
        return f"Successfully added field '{field}' to structure '{name}'"

    def post_remove_struct_field(self, p, d):
        size, fields = p.structs[d["struct_name"]]
        gone = next(f for f in fields if f[3] == d["field_name"])
        kept = [[o - gone[1] if o > gone[0] else o, s, t, n] for o, s, t, n in fields if n != gone[3]]
        p.structs[d["struct_name"]] = (size - gone[1], kept)
        self.propagate(p)
        return f"Successfully removed field '{gone[3]}' from structure '{d['struct_name']}'"


@pytest.fixture(autouse=True)
def quick(monkeypatch):
    monkeypatch.setattr(names, "QUIET_SECONDS", 0.0)
    monkeypatch.setattr(names, "POLL_SECONDS", 0.0)
    te.use_lane(None)


def setup(tmp_path, spec=SPEC, read_only=False):
    (tmp_path / te.INPUT).parent.mkdir(parents=True, exist_ok=True)
    (tmp_path / te.INPUT).write_text(json.dumps(spec), encoding="utf-8")
    g = FakeTypes(read_only=read_only, writes=gb.TYPE_EDIT_WRITES)
    r = g.release
    r.segments = [("SECTION1", 0x400000, 0x4001FF), (".bss", BSS, BSS + 0xFF)]
    r.structs = {"CTab": (8, [[0, 4, "uint", "m_a"], [4, 4, "uint", "m_b"]]),
                 "CHolder": (12, [[0, 8, "CTab", "m_tab"], [8, 4, "uint", "m_c"]]),
                 "CWrong": (4, [[0, 4, "uint", "x"]])}
    for name, (size, _) in r.structs.items():
        r.add_type(f"/project/{name}", size)
    r.add(F_THIS, F_THIS + 0x1F, "CRight::Tick")
    r.sign(F_THIS, "void", "__stdcall", [("CWrong *", "this"), ("float", "dT")])
    r.add(F_DTOR, F_DTOR + 0x1F, "CTab::~CTab")
    r.data[OLD] = ("CTab", 8)
    return g


def make_plan(tmp_path, g):
    reader = FakeTypes(read_only=True)
    reader.prototype, reader.release = g.prototype, g.release
    plan = te.build_plan(tmp_path, reader)
    path = tmp_path / te.OUT / "plan.json"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(te.canonical(plan), encoding="utf-8", newline="\n")
    return plan, path


def test_apply_record_and_confirm(tmp_path):
    g = setup(tmp_path)
    plan, path = make_plan(tmp_path, g)
    assert [x["address"] for x in plan["grown"]] == ["0x500000"]
    result = te.apply(tmp_path, path, g, dry_run=False)
    assert result["stopped"] is None, result["stopped"]
    r = g.release
    assert r.structs["CTab"] == (12, SPEC["layouts"][0]["fields"])
    assert r.structs["CHolder"] == (16, SPEC["layouts"][1]["fields"])
    assert r.data == {OLD: ("CTab", 12), NEW: ("CTab", 12)}
    assert r.signature(F_THIS) == "void __stdcall CRight::Tick(void * this, float dT)"
    assert r.plates[NEW] == ("Type from the release's own start-up code: __sinit_x.cpp registers this object with "
                             "CTab::~CTab (0x400040)")
    assert result["counts"] == {te.LAYOUT: 2, gl.TYPE: 2, te.COMMENT: 1, te.PROTOTYPE: 1}
    assert not any("save" in s["endpoint"] for s in result["sent"])
    done = names.confirm_saved(tmp_path, tmp_path / te.OUT / result["report"], g, "2026-01-01", reads_back=te.reads_back)
    assert done["confirmed"] == 6 and not names.unsaved(names.read_record(tmp_path))
    assert make_plan(tmp_path, g)[0]["steps"] == []  # a second plan has nothing to edit


def test_dry_run_sends_nothing(tmp_path):
    g = setup(tmp_path, read_only=True)
    result = te.apply(tmp_path, make_plan(tmp_path, g)[1], g, dry_run=True)
    assert result["stopped"] is None and result["counts"]["step"] == 5 and not g.sent


def test_a_rewritten_field_name_stops_at_the_first_write(tmp_path):
    g = setup(tmp_path)
    path = make_plan(tmp_path, g)[1]
    g.rewrite = True
    result = te.apply(tmp_path, path, g, dry_run=False)
    assert result["stop_kind"] == "StopAfter" and "p__vt" in result["stopped"]
    assert len(result["sent"]) == 1 and not result["written"]


@pytest.mark.parametrize("change, message", [
    (lambda s, g: s["layouts"].pop(1), "holds"),  # CHolder not named
    (lambda s, g: s["steps"].insert(0, s["steps"].pop(1)), "first step must be an add"),
    (lambda s, g: g.release.data.update({NEW + 8: ("uint", 4)}), "lies in the range"),
    (lambda s, g: g.release.data.update({OLD + 8: ("uint", 4)}), "no room"),
    (lambda s, g: s["objects"][0].__setitem__(2, 8), "does not fit"),
    (lambda s, g: s["prototypes"][0].__setitem__(1, "CTab *"), "the signature is"),
])
def test_plan_refusals(tmp_path, change, message):
    spec = json.loads(json.dumps(SPEC))
    g = setup(tmp_path)
    change(spec, g)
    (tmp_path / te.INPUT).write_text(json.dumps(spec), encoding="utf-8")
    with pytest.raises(names.Refused, match=message):
        make_plan(tmp_path, g)


def test_the_clients_guards(tmp_path):
    g = setup(tmp_path)
    with pytest.raises(gb.WriteRefused):
        g.write("add_struct_field", gb.RELEASE_PROGRAM, struct_name="CTab", field_name="x", field_type="uint", offset=-1)
    with pytest.raises(gb.WriteRefused):
        g.write("resize_struct", gb.RELEASE_PROGRAM, name="CTab", new_size=4, preserve_fields=True, force=True)
    assert not g.sent
