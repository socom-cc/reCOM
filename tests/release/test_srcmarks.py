from __future__ import annotations

import json
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

import srcmarks

MAP_HEADER = "release_address\trelease_size\tclass\tprototype_address\tprototype_size\tprototype_symbol\towner_file\n"
MAP_ROWS = [
    ("0x30d7e0", "deviating", "0x2f60b0", "MakeCallbacks__6CValveF11VALVE_STATE", "src/gamez/zValve/a.cpp"),
    ("0x30ef00", "deviating", "0x2f77e0", "__ct__6CValveFPCcUi10VALVE_TYPE", "src/gamez/zValve/a.cpp"),
    ("0x30d680", "exact", "0x2f5f50", "DeleteCallbacks__6CValveFv", "src/gamez/zValve/a.cpp"),
    ("-", "removed", "0x2f8730", "debugValve__FP6CValveb", "src/gamez/zValve/a.cpp"),
    ("-", "removed", "0x2f8600", "GetValue__14VALVE_CMD_DATAFv", "src/gamez/zValve/a.cpp"),
    ("-", "removed", "0x2f8640", "Peek__14VALVE_CMD_DATAFv", "src/gamez/zValve/a.cpp"),
    ("0x30ff00", "new", "-", "-", "src/gamez/zValve/a.cpp"),
    ("0x400000", "deviating", "0x3f0000", "Other__Fv", "src/gamez/zOther/o.cpp"),
    ("0x400100", "exact", "0x3f0100", "GetValue__6COtherFv", "src/gamez/zOther/o.cpp"),
]
DATA_HEADER = "release_address\trelease_size\tprototype_address\tprototype_size\tprototype_symbol\tclass\towner_file\n"
DATA_ROWS = [
    ("-", "-", "0x43a7e0", "112", "valveWatch$1141", "removed", "src/gamez/zValve/a.cpp"),
    ("0x5271d0", "28", "0x50ead0", "28", "valvePool", "exact", "src/gamez/zValve/a.cpp"),
]

CLEAN = """/* socom-owner-annotations begin socom:work:x
 * @socom-artifact defines main socom:function:0x2f60b0
 * @socom-artifact defines main socom:function:0x2f8730
 * @socom-artifact defines main socom:data:0x43a7e0
 * socom-owner-annotations end socom:work:x */
#include "zvalve.h"

/* @socom-skeleton stub debugValve__FP6CValveb */
/* release: removed; the debug hook (its table valveWatch$1141 0x43a7e0 went with it) */

/* @socom-skeleton stub GetValue__14VALVE_CMD_DATAFv */
/* release: removed; inlined into Compare */

/* @socom-skeleton stub Peek__14VALVE_CMD_DATAFv */
/* release: removed; no caller */

/* @socom-skeleton body MakeCallbacks__6CValveF11VALVE_STATE */
/* release 0x30d7e0: deviating; source unchanged; the debugValve call dropped */
void CValve::MakeCallbacks(VALVE_STATE state)
{
	/* the prototype called debugValve(this, 1) here */
	const char *text = "debugValve(";
}

/* @socom-skeleton body __ct__6CValveFPCcUi10VALVE_TYPE */
/* release 0x30ef00: deviating; the watch walk dropped */
CValve::CValve(const char *name, u32 value, VALVE_TYPE type)
{
	int v = GetValue(); // another class's GetValue, the name is ambiguous
}

/* @socom-skeleton body DeleteCallbacks__6CValveFv */
void CValve::DeleteCallbacks()
{
}

/* release 0x30ff00: new */
void CValve::Fresh()
{
}
"""
HEADER = """/* @socom-skeleton decl 14VALVE_CMD_DATA */
class VALVE_CMD_DATA
{
public:
	bool Compare();
};
/* @socom-skeleton end 14VALVE_CMD_DATA */
"""
INCLUDER = '#include "gamez/zValve/zvalve.h"\nvoid Use()\n{\n}\n'
STRANGER = "void Unrelated()\n{\n}\n"


def make_tree(tmp: Path, source: str = CLEAN, base_source: str | None = None, listed: bool = True,
              data_rows=DATA_ROWS, files: dict[str, str] | None = None, base: bool = True):
    root, base_root = tmp / "root", tmp / "base"
    (root / "docs/release").mkdir(parents=True)
    lines = [f"{r}\t4\t{c}\t{p}\t4\t{s}\t{o}\n" for r, c, p, s, o in MAP_ROWS]
    (root / srcmarks.MAP).write_text(MAP_HEADER + "".join(lines), encoding="utf-8")
    (root / srcmarks.DATA_MAP).write_text(DATA_HEADER + "".join("\t".join(r) + "\n" for r in data_rows),
                                          encoding="utf-8")
    modules = "module\tstate\tnote\tdate\n" + ("gamez/zValve\tpilot\tnote.md\t2026-11-28\n" if listed else "")
    (root / srcmarks.MODULES).write_text(modules, encoding="utf-8")
    tree = {"src/gamez/zValve/a.cpp": source, "src/gamez/zValve/zvalve.h": HEADER,
            "src/gamez/zOther/o.cpp": INCLUDER, "src/gamez/zOther/s.cpp": STRANGER,
            "port/compat/p.cpp": "void Port()\n{\n}\n", **(files or {})}
    for rel, text in tree.items():
        (root / rel).parent.mkdir(parents=True, exist_ok=True)
        (root / rel).write_text(text, encoding="utf-8")
    if base:
        for rel, text in {"src/gamez/zValve/a.cpp": base_source or CLEAN, "src/gamez/zValve/zvalve.h": HEADER}.items():
            (base_root / rel).parent.mkdir(parents=True, exist_ok=True)
            (base_root / rel).write_text(text, encoding="utf-8")
    else:
        base_root.mkdir()
    return root, base_root


def check(tmp: Path, capsys, **tree) -> tuple[int, dict]:
    root, base = make_tree(tmp, **tree)
    code = srcmarks.main(["--check", "gamez/zValve", "--json", "--root", str(root), "--base-dir", str(base)])
    return code, json.loads(capsys.readouterr().out)["modules"]["gamez/zValve"]


def findings_of(tmp, capsys, **tree) -> list[str]:
    return check(tmp, capsys, **tree)[1]["findings"]


def test_clean_module_passes_and_counts(tmp_path, capsys):
    code, result = check(tmp_path, capsys)
    assert (code, result["findings"]) == (0, [])
    assert result["marked"] == {"deviating": 2, "source unchanged": 1, "removed": 3, "new": 1, "data": 1}


def test_text_report(tmp_path, capsys):
    root, base = make_tree(tmp_path)
    assert srcmarks.main(["--all", "--root", str(root), "--base-dir", str(base)]) == 0
    assert "gamez/zValve: ok; marked 1 data, 2 deviating, 1 new, 3 removed, 1 source unchanged" in capsys.readouterr().out


def test_missing_and_wrong_deviating_marks(tmp_path, capsys):
    source = CLEAN.replace("/* release 0x30d7e0: deviating; source unchanged; the debugValve call dropped */\n", "")
    source = source.replace("release 0x30ef00: deviating", "release 0x30ef04: deviating")
    findings = findings_of(tmp_path, capsys, source=source, base_source=source)
    assert any("MakeCallbacks__6CValveF11VALVE_STATE: no 'release 0x30d7e0: deviating'" in f for f in findings)
    assert any("__ct__6CValveFPCcUi10VALVE_TYPE: no 'release 0x30ef00" in f for f in findings)
    assert any("release 0x30ef04 is no release address of the function or data map" in f for f in findings)


def test_detail_clause_needs_what_changed(tmp_path, capsys):
    source = CLEAN.replace("deviating; source unchanged; the debugValve call dropped", "deviating; source unchanged")
    findings = findings_of(tmp_path, capsys, source=source)
    assert len(findings) == 1 and "malformed mark" in findings[0]


def test_a_declaration_and_calls_of_removed_functions(tmp_path, capsys):
    header = HEADER.replace("\tbool Compare();\n", "\tbool Compare();\n\tint Peek();\n") + "void debugValve(CValve *, bool);\n"
    files = {"src/gamez/zValve/zvalve.h": header,
             "src/gamez/zOther/o.cpp": INCLUDER.replace("{\n}", "{\n\tdebugValve(0, false);\n\tcmd.Peek();\n}"),
             "src/gamez/zOther/s.cpp": STRANGER.replace("{\n}", "{\n\tqueue.Peek();\n}"),
             "port/compat/p.cpp": "int x = VALVE_CMD_DATA::GetValue == 0;\nvoid Port()\n{\n\tdebugValve(0, true);\n}\n"}
    findings = findings_of(tmp_path, capsys, files=files)
    assert sorted(findings) == sorted([
        "GetValue__14VALVE_CMD_DATAFv: removed, but VALVE_CMD_DATA::GetValue is still used at port/compat/p.cpp:1",
        "Peek__14VALVE_CMD_DATAFv: removed, but Peek( is used at src/gamez/zOther/o.cpp:5 "
        "(it may be another function of the same name)",
        "Peek__14VALVE_CMD_DATAFv: removed, but Peek( is used at src/gamez/zValve/zvalve.h:6 "
        "(it may be another function of the same name)",
        "debugValve__FP6CValveb: removed, but debugValve( is still declared, defined or called at port/compat/p.cpp:4",
        "debugValve__FP6CValveb: removed, but debugValve( is still declared, defined or called at src/gamez/zOther/o.cpp:4",
        "debugValve__FP6CValveb: removed, but debugValve( is still declared, defined or called at src/gamez/zValve/zvalve.h:9",
    ])


def test_b_definition_on_the_mark_line(tmp_path, capsys):
    source = CLEAN.replace("(its table valveWatch$1141 0x43a7e0 went with it) */",
                           "(its table valveWatch$1141 0x43a7e0 went with it) */ void debugValve(CValve *, bool) { }")
    findings = findings_of(tmp_path, capsys, source=source)
    assert "debugValve__FP6CValveb: removed, but a definition follows its fence (src/gamez/zValve/a.cpp:8)" in findings
    assert any("debugValve( is still declared, defined or called at src/gamez/zValve/a.cpp:9" in f for f in findings)


def test_c_removed_member_defined_again_later(tmp_path, capsys):
    source = CLEAN + "u16 VALVE_CMD_DATA::GetValue()\n{\n\treturn 0;\n}\n"
    findings = findings_of(tmp_path, capsys, source=source)
    assert findings == ["GetValue__14VALVE_CMD_DATAFv: removed, but VALVE_CMD_DATA::GetValue is still used at src/gamez/zValve/a.cpp:41"]


def test_d_fence_moved_to_the_end(tmp_path, capsys):
    block = "/* @socom-skeleton stub Peek__14VALVE_CMD_DATAFv */\n/* release: removed; no caller */\n"
    source = CLEAN.replace(block + "\n", "") + "\n" + block
    findings = findings_of(tmp_path, capsys, source=source)
    assert any("gone or out of order: /* @socom-skeleton stub Peek__14VALVE_CMD_DATAFv */" in f for f in findings)
    assert any("added or moved: /* @socom-skeleton stub Peek__14VALVE_CMD_DATAFv */" in f for f in findings)


def test_e_annotation_line_moved_out_of_its_block(tmp_path, capsys):
    line = " * @socom-artifact defines main socom:data:0x43a7e0\n"
    source = CLEAN.replace(line, "").replace("void CValve::DeleteCallbacks()\n{\n", "void CValve::DeleteCallbacks()\n{\n" + line)
    findings = findings_of(tmp_path, capsys, source=source)
    assert len(findings) == 2 and all("socom:data:0x43a7e0" in f for f in findings)


def test_fence_and_annotation_lines_must_stay(tmp_path, capsys):
    source = CLEAN.replace(" * @socom-artifact defines main socom:function:0x2f8730\n", "")
    source = source.replace("/* @socom-skeleton body DeleteCallbacks__6CValveFv */\n", "")
    gone = [f for f in findings_of(tmp_path, capsys, source=source) if "gone or out of order" in f]
    assert len(gone) == 2 and any("socom:function:0x2f8730" in f for f in gone)


def test_f_empty_base_is_a_finding(tmp_path, capsys):
    findings = findings_of(tmp_path, capsys, base=False)
    assert len(findings) == 1 and "has no file under src/gamez/zValve/" in findings[0]


def test_f_a_folder_new_since_the_base_needs_no_comparison(tmp_path, capsys):
    """A module of its own in the later build only: no fence and no annotation line in it, so nothing to compare."""
    bare = "\n".join(line for line in CLEAN.splitlines() if not srcmarks.kept_sequence([line])) + "\n"
    root, base = make_tree(tmp_path, source=bare, files={"src/gamez/zValve/zvalve.h": STRANGER}, base=False)
    code = srcmarks.main(["--check", "gamez/zValve", "--json", "--root", str(root), "--base-dir", str(base)])
    result = json.loads(capsys.readouterr().out)["modules"]["gamez/zValve"]
    assert not any("has no file under" in f for f in result["findings"])
    assert any(n.startswith("src/gamez/zValve/ is new since the stage 4 base") for n in result["notes"])


def test_f_one_annotation_line_in_a_new_folder_stays_a_finding(tmp_path, capsys):
    bare = "\n".join(line for line in CLEAN.splitlines() if not srcmarks.kept_sequence([line])) + "\n"
    files = {"src/gamez/zValve/zvalve.h": "/* @socom-artifact emits main socom:function:0x2f7000 */\n" + STRANGER}
    findings = findings_of(tmp_path, capsys, source=bare, files=files, base=False)
    assert any("has no file under src/gamez/zValve/" in f for f in findings)


def test_f_root_that_is_no_git_top_is_a_finding(tmp_path, capsys):
    root, _ = make_tree(tmp_path)
    code = srcmarks.main(["--check", "gamez/zValve", "--json", "--root", str(root), "--base", "no-such-ref"])
    findings = json.loads(capsys.readouterr().out)["modules"]["gamez/zValve"]["findings"]
    assert code == 1 and len(findings) == 1 and "is not the top of a git work tree" in findings[0]


@pytest.mark.skipif(shutil.which("git") is None, reason="git is not installed")
def test_f_base_must_be_an_ancestor_of_head(tmp_path, capsys):
    root, _ = make_tree(tmp_path)

    def git(*args):
        return subprocess.run(["git", "-C", str(root), "-c", "user.name=t", "-c", "user.email=t@example.invalid",
                               "-c", "commit.gpgsign=false", *args], capture_output=True, text=True, check=True).stdout.strip()

    git("init", "-q")
    git("add", "-A")
    git("commit", "-q", "-m", "base")
    good = git("rev-parse", "HEAD")
    git("checkout", "-q", "--orphan", "other")
    git("commit", "-q", "-m", "elsewhere")
    stray = git("rev-parse", "HEAD")
    git("checkout", "-q", good)
    assert srcmarks.main(["--check", "gamez/zValve", "--root", str(root), "--base", good]) == 0
    capsys.readouterr()
    code = srcmarks.main(["--check", "gamez/zValve", "--json", "--root", str(root), "--base", stray])
    findings = json.loads(capsys.readouterr().out)["modules"]["gamez/zValve"]["findings"]
    assert code == 1 and findings == [f"the stage 4 base is not readable (the base {stray} is not an ancestor of HEAD): "
                                      "fences and annotation lines not compared"]


def test_g_changed_static_needs_a_mark(tmp_path, capsys):
    source = CLEAN.replace(" (its table valveWatch$1141 0x43a7e0 went with it)", "")
    findings = findings_of(tmp_path, capsys, source=source)
    assert findings == ["data removed 0x43a7e0 valveWatch$1141: no mark of src/gamez/zValve names its address"]


def test_mark_on_an_exact_pair(tmp_path, capsys):
    source = CLEAN.replace("/* @socom-skeleton body DeleteCallbacks__6CValveFv */\n",
                           "/* @socom-skeleton body DeleteCallbacks__6CValveFv */\n/* release 0x30d680: deviating; x */\n")
    findings = findings_of(tmp_path, capsys, source=source)
    assert any("the map calls the pair exact" in f for f in findings)
    assert any("the map calls release 0x30d680 exact, the mark deviating" in f for f in findings)


def test_malformed_and_misplaced_marks(tmp_path, capsys):
    source = CLEAN + "/* release 0x30d7e0: changed */\n/* release: removed; stray */\n/* release 0x400000: deviating; elsewhere */\n"
    findings = findings_of(tmp_path, capsys, source=source)
    assert any("malformed mark" in f for f in findings)
    assert any("a removed mark not under the fence of a removed row" in f for f in findings)
    assert any("the mark for 0x400000 is not under the fence of Other__Fv" in f for f in findings)


def test_new_row_needs_its_mark_and_no_fence(tmp_path, capsys):
    source = CLEAN.replace("/* release 0x30ff00: new */\n", "")
    assert any("new 0x30ff00: no 'release 0x30ff00: new' mark" in f for f in findings_of(tmp_path, capsys, source=source))
    source = CLEAN.replace("/* release 0x30ff00: new */\n", "/* @socom-skeleton body Fresh__6CValveFv */\n/* release 0x30ff00: new */\n")
    findings = findings_of(tmp_path / "b", capsys, source=source, base_source=source)
    assert findings == ["src/gamez/zValve/a.cpp:38: a new function's mark under a prototype fence"]


def test_module_not_listed_is_refused(tmp_path, capsys):
    root, base = make_tree(tmp_path, listed=False)
    code = srcmarks.main(["--check", "gamez/zValve", "--root", str(root), "--base-dir", str(base)])
    assert code == 2 and "is not in docs/release/stage4-modules.tsv" in capsys.readouterr().err


def uses_of(tmp_path, symbol, live, source):
    path = tmp_path / "src/gamez/zValve/a.cpp"
    path.parent.mkdir(parents=True)
    path.write_text(source, encoding="utf-8")
    live_names, findings, notes = {}, [], []
    for other in live:
        name, cls = srcmarks.live_name(other)
        live_names.setdefault(name, []).append((other, cls))
    scope = {"src/gamez/zValve/a.cpp"}
    srcmarks.check_uses(srcmarks.Tree(tmp_path), {"prototype_symbol": symbol}, live_names, scope, findings, notes)
    return findings, notes


def test_a_removed_library_member_is_checked_qualified_only(tmp_path):
    findings, notes = uses_of(tmp_path, "data__Q23std9_Array<c>Fv", [], "void F() { v.data(); }\n")
    assert findings == [] and "C++ library" in notes[0]


def test_a_removed_readable_name_is_an_overload_of_the_live_member(tmp_path):
    source = "float CValve::Look(int n)\n{\n\treturn 0.0f;\n}\n"
    findings, notes = uses_of(tmp_path, "CValve::Look", ["Look__6CValveFi"], source)
    assert findings == [] and "overloaded" in notes[0]
    findings, _ = uses_of(tmp_path / "b", "CValve::Look", ["Look__7CValvesFi"], source)
    assert findings


def test_a_readable_live_name_is_an_overload_of_the_same_member(tmp_path):
    source = "zar::CKey::~CKey()\n{\n}\n"
    findings, notes = uses_of(tmp_path, "__dt__Q23zar4CKeyFv", ["zar::CKey::~CKey"], source)
    assert findings == [] and "overloaded" in notes[0]


def test_without_the_live_row_the_same_member_is_a_finding(tmp_path):
    findings, _ = uses_of(tmp_path, "__dt__Q23zar4CKeyFv", ["zar::CZAR::~CZAR"], "zar::CKey::~CKey()\n{\n}\n")
    assert findings


AGAIN = "\n/* s2_proto 0x4500a0: new */\nint VALVE_CMD_DATA::Peek()\n{\n\treturn 1;\n}\n\nvoid Caller(VALVE_CMD_DATA& cmd)\n{\n\tcmd.Peek();\n}\n"
PEEK_REMOVED = "/* release: removed; no caller */\n"


def test_a_function_a_later_lane_has_again_is_accepted(tmp_path, capsys):
    source = CLEAN.replace(PEEK_REMOVED, PEEK_REMOVED + AGAIN)
    status, report = check(tmp_path, capsys, source=source)
    assert status == 0, report
    assert any("has it again" in note for note in report["notes"])


def test_every_definition_of_it_needs_the_later_mark(tmp_path, capsys):
    source = CLEAN.replace(PEEK_REMOVED, PEEK_REMOVED + AGAIN.replace("/* s2_proto 0x4500a0: new */\n", ""))
    assert findings_of(tmp_path, capsys, source=source)


def test_a_later_deviating_mark_does_not_bring_it_back(tmp_path, capsys):
    source = CLEAN.replace(PEEK_REMOVED, PEEK_REMOVED + AGAIN.replace(": new", ": deviating; more"))
    assert findings_of(tmp_path, capsys, source=source)


ATOM = "class CAtom\n{\npublic:\n%s\tCAtom(int n, float c) : m_n(n) {}\n\tint m_n;\n};\nvoid F() { Use(CAtom(1, 2.0f)); }\n"


def test_a_removed_copy_constructor_beside_a_new_constructor(tmp_path):
    findings, notes = uses_of(tmp_path, "__ct__5CAtomFRC5CAtom", [], ATOM % "\t/* release 0x245310: new; built in place */\n")
    assert findings == [] and "new constructor" in notes[0]


def test_a_constructor_without_a_new_mark_stays_a_finding(tmp_path):
    findings, _ = uses_of(tmp_path, "__ct__5CAtomFRC5CAtom", [], ATOM % "")
    assert len(findings) == 2


BODY = "%svoid CBody::SetSpeed(CRecord *record)\n{\n\trecord->m_speed = 1.0f;\n}\nvoid F(CRecord *r) { CBody::SetSpeed(r); }\n%s"
NEW_FORM = "/* release 0x207710: new; for a record */\n"


def test_a_removed_member_beside_a_new_one_of_its_name(tmp_path):
    findings, notes = uses_of(tmp_path, "SetSpeed__5CBodyFb", [], BODY % (NEW_FORM, ""))
    assert findings == [] and "new SetSpeed" in notes[0]


def test_a_member_whose_old_definition_is_still_there_stays_a_finding(tmp_path):
    old = "void CBody::SetSpeed(bool fast)\n{\n}\n"
    assert uses_of(tmp_path, "SetSpeed__5CBodyFb", [], BODY % (NEW_FORM, old))[0]
    assert uses_of(tmp_path / "unmarked", "SetSpeed__5CBodyFb", [], BODY % ("", ""))[0]


def test_a_new_member_with_the_same_parameters_stays_a_finding(tmp_path):
    assert uses_of(tmp_path, "SetSpeed__5CBodyFP7CRecord", [], BODY % (NEW_FORM, ""))[0]


def test_mangled_parameters():
    assert srcmarks.mangled_parameters("Peek__14VALVE_CMD_DATAFv") == []
    assert srcmarks.mangled_parameters("SetMultiplier__10CZBodyAnimFb") == [None]
    assert srcmarks.mangled_parameters("Fetch__Q23zar4CZARFPQ23zar4CKeyPviUi") == ["CKey", None, None, None]
    assert srcmarks.mangled_parameters("CopyValues__10CZBodyAnimFP10CZBodyAnim") == ["CZBodyAnim"]


def test_symbol_names_and_stripping():
    assert srcmarks.split_symbol("__ct__6CValveFPCcUi10VALVE_TYPE") == ("CValve", "CValve")
    assert srcmarks.split_symbol("__dt__10CValvePoolFv") == ("~CValvePool", "CValvePool")
    assert srcmarks.split_symbol("GetValue__14VALVE_CMD_DATAFv") == ("GetValue", "VALVE_CMD_DATA")
    assert srcmarks.split_symbol("Tick__Q23zar4CZARFv") == ("Tick", "zar::CZAR")
    assert srcmarks.split_symbol("debugValve__FP6CValveb") == ("debugValve", None)
    assert srcmarks.split_symbol("__as__6CValveFRC6CValve") == (None, None)
    stripped = srcmarks.strip_code('a("f(") /* g( */ // h(\n\'(\' i(')
    assert "f(" not in stripped and "g(" not in stripped and "h(" not in stripped and "i(" in stripped
    assert stripped.count("\n") == 1


# size-only and provider data rows (no mark needed; each a note)

import sqlite3

import elfimage

FLAGGED_HEADER = ("release_address\trelease_size\tprototype_address\tprototype_size\tprototype_symbol\tclass\tflags\t"
                  "owner_file\n")
OWNER = "src/gamez/zValve/a.cpp"
FLAGGED_ROWS = [
    ("-", "-", "0x43a7e0", "112", "valveWatch$1141", "removed", "refs-unaligned", OWNER),
    # 12 bytes, the middle word the prototype address of MakeCallbacks (the release word pairs)
    ("0x200000", "0..16", "0x100000", "12", "tableA", "deviating", "size-unconfirmed", OWNER),
    # one byte differs
    ("0x200010", "4", "0x100010", "4", "tableB", "deviating", "size-unconfirmed,single-aligned", OWNER),
    # equal bytes, but a flag that is a real deviation
    ("0x200020", "4", "0x100020", "4", "tableC", "deviating", "content-changed", OWNER),
    # uninitialised (in neither image's bytes), sizes agree / disagree
    ("0x300000", "1..8", "0x180000", "1", "flagD", "deviating", "size-unconfirmed", OWNER),
    ("0x300010", "8", "0x180010", "4", "flagE", "deviating", "size-unconfirmed", OWNER),
]
PROTO_WORDS = [0x11223344, 0x2F60B0, 0x55, 0, 0xAABBCCDD, 0, 0, 0, 0x77, 0, 0, 0]
RELEASE_WORDS = [0x11223344, 0x30D7E0, 0x55, 0, 0xAABBCCDE, 0, 0, 0, 0x77, 0, 0, 0]


def flagged_check(tmp, capsys, monkeypatch, rows=FLAGGED_ROWS, images=True, providers=None, files=None):
    root, base = make_tree(tmp, files=files)
    (root / srcmarks.DATA_MAP).write_text(FLAGGED_HEADER + "".join("\t".join(r) + "\n" for r in rows), encoding="utf-8")
    if images:
        pair = (elfimage.synthetic(PROTO_WORDS, base=0x100000), elfimage.synthetic(RELEASE_WORDS, base=0x200000))
        monkeypatch.setattr(srcmarks, "load_images", lambda _root: (pair, None))
    if providers is not None:
        (root / srcmarks.SOURCE_GRAPH).parent.mkdir(parents=True)
        connection = sqlite3.connect(root / srcmarks.SOURCE_GRAPH)
        connection.execute("create table artifacts (kind text, address integer, classification text, library text)")
        connection.executemany("insert into artifacts values ('data', ?, ?, ?)", providers)
        connection.commit()
        connection.close()
    code = srcmarks.main(["--check", "gamez/zValve", "--json", "--root", str(root), "--base-dir", str(base)])
    return code, json.loads(capsys.readouterr().out)["modules"]["gamez/zValve"]


def test_size_only_rows_need_no_mark(tmp_path, capsys, monkeypatch):
    code, result = flagged_check(tmp_path, capsys, monkeypatch)
    assert sorted(result["findings"]) == [
        "data deviating 0x100010/0x200010 tableB: no mark of src/gamez/zValve names its address",
        "data deviating 0x100020/0x200020 tableC: no mark of src/gamez/zValve names its address",
        "data deviating 0x180010/0x300010 flagE: no mark of src/gamez/zValve names its address",
    ]
    assert code == 1 and result["marked"]["size-only"] == 2 and result["marked"]["data"] == 1
    assert "data deviating 0x100000/0x200000 tableA: size-only (12 bytes equal (1 address words paired through the maps)): " \
           "no mark needed" in result["notes"]
    assert "data deviating 0x180000/0x300000 flagD: size-only (uninitialised; the sizes agree as far as known): " \
           "no mark needed" in result["notes"]


def test_a_mark_on_a_size_only_row_is_still_accepted(tmp_path, capsys, monkeypatch):
    rows = FLAGGED_ROWS[:2]
    files = {OWNER: CLEAN.replace("the debugValve call dropped", "the debugValve call dropped; tableA 0x200000 the same")}
    code, result = flagged_check(tmp_path, capsys, monkeypatch, rows=rows, files=files)
    assert (code, result["findings"]) == (0, []) and result["marked"]["size-only"] == 1


def test_without_the_executables_nothing_is_size_only(tmp_path, capsys, monkeypatch):
    code, result = flagged_check(tmp_path, capsys, monkeypatch, rows=FLAGGED_ROWS[:2], images=False)
    assert code == 1 and result["findings"] == [
        "data deviating 0x100000/0x200000 tableA: no mark of src/gamez/zValve names its address"]
    assert any("the executables are not readable" in n and "size-only not decided" in n for n in result["notes"])


def test_provider_data_is_left_out(tmp_path, capsys, monkeypatch):
    rows = [FLAGGED_ROWS[0], ("0x200040", "0..264", "0x100040", "257", "_ctype_", "deviating", "size-unconfirmed", OWNER)]
    code, result = flagged_check(tmp_path, capsys, monkeypatch, rows=rows, images=False,
                                 providers=[(0x100040, "provider", "newlib")])
    assert (code, result["findings"]) == (0, []) and result["marked"]["provider"] == 1
    assert result["notes"] == ["data deviating 0x100040/0x200040 _ctype_: provider data (provider, newlib), "
                               "no annotation in src/: left out of the module's check"]


def test_provider_data_defined_in_src_is_a_finding(tmp_path, capsys, monkeypatch):
    rows = [FLAGGED_ROWS[0], ("0x200040", "0..264", "0x100040", "257", "_ctype_", "deviating", "size-unconfirmed", OWNER)]
    files = {"src/gamez/zOther/s.cpp": STRANGER + "const unsigned char _ctype_[257] = { 0 };\n"}
    code, result = flagged_check(tmp_path, capsys, monkeypatch, rows=rows, images=False,
                                 providers=[(0x100040, "provider", "newlib")], files=files)
    assert code == 1 and result["findings"] == [
        "data deviating 0x100040/0x200040 _ctype_: provider data, but src/ defines an object of its name at "
        "src/gamez/zOther/s.cpp:4"]


def test_annotated_or_authored_rows_are_no_provider_data(tmp_path, capsys, monkeypatch):
    rows = [FLAGGED_ROWS[0], ("0x200040", "0..264", "0x100040", "257", "_ctype_", "deviating", "size-unconfirmed", OWNER),
            ("0x200050", "4", "0x100050", "4", "mine", "deviating", "size-unconfirmed", OWNER)]
    files = {"src/gamez/zOther/s.cpp": "/* @socom-artifact defines main socom:data:0x100040 */\n" + STRANGER}
    code, result = flagged_check(tmp_path, capsys, monkeypatch, rows=rows, images=False, files=files,
                                 providers=[(0x100040, "provider", "newlib"), (0x100050, "authored", "")])
    assert code == 1 and "provider" not in result["marked"]
    assert sorted(result["findings"]) == [
        "data deviating 0x100040/0x200040 _ctype_: no mark of src/gamez/zValve names its address",
        "data deviating 0x100050/0x200050 mine: no mark of src/gamez/zValve names its address",
    ]


def test_object_definitions_are_told_from_uses():
    tree_root = Path(__file__).resolve().parent  # any root: defines_name reads only the given tree's files

    class FakeTree:
        files = ["src/x.cpp"]

        @staticmethod
        def stripped(_rel):
            return "extern int counter;\nint f()\n{\n\treturn counter;\n}\nstatic int counter = 1;\n"

    facts = srcmarks.DataFacts.__new__(srcmarks.DataFacts)
    facts.tree, facts.root = FakeTree(), tree_root
    assert facts.defines_name("counter") == "src/x.cpp:6"
    assert facts.defines_name("@1199") is None


# rows without source of their own (no definition fence at the base)

TEMPLATE = "clear__Q23std40__vector_deleter<i,Q23std11allocator<i>>Fv"
IMPLICIT = "__dt__8CKeyRingFv"
EXTRA_ROWS = [("0x30e000", "deviating", "0x2f7000", TEMPLATE), ("-", "removed", "0x2f7080", "__dt__Q23std7list<i>Fv"),
              ("0x30e100", "deviating", "0x2f7100", IMPLICIT)]


def fenceless_check(tmp, capsys, source=CLEAN, files=None):
    root, base = make_tree(tmp, source=source, files=files)
    extra = "".join(f"{r}\t4\t{c}\t{p}\t4\t{s}\t{OWNER}\n" for r, c, p, s in EXTRA_ROWS)
    with (root / srcmarks.MAP).open("a", encoding="utf-8") as handle:
        handle.write(extra)
    code = srcmarks.main(["--check", "gamez/zValve", "--json", "--root", str(root), "--base-dir", str(base)])
    return code, json.loads(capsys.readouterr().out)["modules"]["gamez/zValve"]


def test_rows_without_a_fence_at_the_base_are_notes(tmp_path, capsys):
    files = {"src/gamez/zOther/s.cpp": "/* @socom-artifact emits main socom:function:0x2f7000 */\n" + STRANGER}
    code, result = fenceless_check(tmp_path, capsys, files=files)
    assert (code, result["findings"]) == (0, [])
    assert result["marked"]["without source"] == 3
    assert (f"{TEMPLATE} (deviating, release 0x30e000): without source (no definition fence in src/ at the base: "
            "a compiler-made instance or member); its @socom-artifact emits line stays at src/gamez/zOther/s.cpp"
            in result["notes"])
    assert any(n.startswith("__dt__Q23std7list<i>Fv (removed): without source") for n in result["notes"])

def test_a_renamed_file_keeps_its_fences_and_annotations(tmp_path, capsys, monkeypatch):
    def run(tmp, source):
        root, base = make_tree(tmp, source=source)
        (root / "src/gamez/zValve/a.cpp").rename(root / "src/gamez/zValve/b.cpp")
        srcmarks.main(["--check", "gamez/zValve", "--json", "--root", str(root), "--base-dir", str(base)])
        return json.loads(capsys.readouterr().out)["modules"]["gamez/zValve"]["findings"]

    gone = "fence or annotation line gone or out of order"
    assert any(gone in f for f in run(tmp_path / "a", CLEAN))
    monkeypatch.setitem(srcmarks.RENAMED, "src/gamez/zValve/a.cpp", "src/gamez/zValve/b.cpp")
    assert not any(gone in f for f in run(tmp_path / "b", CLEAN))
    lost = run(tmp_path / "c", CLEAN.replace(" * @socom-artifact defines main socom:function:0x2f8730\n", ""))
    assert any(f.startswith("src/gamez/zValve/b.cpp: " + gone) for f in lost)


def test_a_removed_row_without_a_fence_that_a_later_lane_has_again(tmp_path, capsys):
    def run(tmp, mark):
        source = CLEAN + f"\n{mark}int CKeyRing::Count()\n{{\n\treturn 1;\n}}\n\nvoid Use(CKeyRing& ring)\n{{\n\tring.Count();\n}}\n"
        root, base = make_tree(tmp, source=source)
        with (root / srcmarks.MAP).open("a", encoding="utf-8") as handle:
            handle.write(f"-\t4\tremoved\t0x2f7200\t4\tCount__8CKeyRingFv\t{OWNER}\n")
        srcmarks.main(["--check", "gamez/zValve", "--json", "--root", str(root), "--base-dir", str(base)])
        return json.loads(capsys.readouterr().out)["modules"]["gamez/zValve"]

    result = run(tmp_path / "a", "/* s2_proto 0x4500b0: new */\n")
    assert result["findings"] == []
    assert any("Count__8CKeyRingFv: removed; a later lane's build has it again" in note for note in result["notes"])
    assert run(tmp_path / "b", "")["findings"]


def test_a_fence_deleted_since_the_base_stays_a_finding(tmp_path, capsys):
    source = CLEAN.replace("/* @socom-skeleton body MakeCallbacks__6CValveF11VALVE_STATE */\n"
                           "/* release 0x30d7e0: deviating; source unchanged; the debugValve call dropped */\n", "")
    code, result = fenceless_check(tmp_path, capsys, source=source)
    assert code == 1
    assert ("MakeCallbacks__6CValveF11VALVE_STATE (deviating, release 0x30d7e0): no definition fence in src/ "
            "(the base has one)") in result["findings"]
    assert any("gone or out of order: /* @socom-skeleton body MakeCallbacks" in f for f in result["findings"])


def test_a_fenceless_row_the_module_now_defines_is_a_finding(tmp_path, capsys):
    code, result = fenceless_check(tmp_path, capsys, source=CLEAN + "CKeyRing::~CKeyRing()\n{\n}\n")
    assert code == 1 and result["findings"] == [
        f"{IMPLICIT} (deviating, release 0x30e100): no fence at the base and none now, but src/ defines it at "
        "src/gamez/zValve/a.cpp:41 without a mark"]
    header = HEADER + "class CKeyRing\n{\npublic:\n\t~CKeyRing() { }\n};\n"
    code, result = fenceless_check(tmp_path / "b", capsys, files={"src/gamez/zValve/zvalve.h": header})
    assert code == 1 and result["findings"] == [
        f"{IMPLICIT} (deviating, release 0x30e100): no fence at the base and none now, but src/ defines it at "
        "src/gamez/zValve/zvalve.h:11 without a mark"]


# a removed function inlined: defined inline in a header of the module (the mark says "inlined")

INLINED = CLEAN.replace("/* release: removed; no caller */", "/* release: removed; inlined into Compare */")
IN_CLASS = HEADER.replace("\tbool Compare();\n", "\tbool Compare();\n\tint Peek() { return 0; }\n")
CALLERS = {"src/gamez/zOther/o.cpp": INCLUDER.replace("{\n}", "{\n\tcmd.Peek();\n}"),
           "src/gamez/zOther/s.cpp": STRANGER.replace("{\n}", "{\n\tqueue.Peek();\n}")}


def test_an_inlined_function_defined_in_its_class_is_accepted_with_its_calls(tmp_path, capsys):
    code, result = check(tmp_path, capsys, source=INLINED, files={"src/gamez/zValve/zvalve.h": IN_CLASS, **CALLERS})
    assert (code, result["findings"]) == (0, [])
    assert ("Peek__14VALVE_CMD_DATAFv: removed as a function, inlined: defined inline at src/gamez/zValve/zvalve.h:6"
            in result["notes"])


def test_an_inlined_function_marked_inline_out_of_its_class_is_accepted(tmp_path, capsys):
    header = HEADER.replace("\tbool Compare();\n", "\tbool Compare();\n\tint Peek();\n")
    header += "\ninline int\nVALVE_CMD_DATA::Peek()\n{\n\treturn 0;\n}\n"
    files = {"src/gamez/zValve/zvalve.h": header, **CALLERS,
             "port/compat/p.cpp": "int x = &VALVE_CMD_DATA::Peek != 0;\nvoid Port()\n{\n}\n"}
    code, result = check(tmp_path, capsys, source=INLINED, files=files)
    assert (code, result["findings"]) == (0, [])
    assert ("Peek__14VALVE_CMD_DATAFv: removed as a function, inlined: defined inline at src/gamez/zValve/zvalve.h:11"
            in result["notes"])


def test_an_inlined_function_also_defined_out_of_line_is_a_finding(tmp_path, capsys):
    source = INLINED + "int VALVE_CMD_DATA::Peek()\n{\n\treturn 1;\n}\n"
    findings = findings_of(tmp_path, capsys, source=source, base_source=INLINED,
                           files={"src/gamez/zValve/zvalve.h": IN_CLASS, **CALLERS})
    assert findings == ["Peek__14VALVE_CMD_DATAFv: removed and inlined, but defined out of line at "
                        "src/gamez/zValve/a.cpp:41 (only an inline definition in a header of the module is accepted)"]


def test_an_inlined_function_defined_only_in_a_cpp_stays_a_finding(tmp_path, capsys):
    source = INLINED + "inline int VALVE_CMD_DATA::Peek()\n{\n\treturn 1;\n}\n"
    findings = findings_of(tmp_path, capsys, source=source, base_source=INLINED)
    assert findings == ["Peek__14VALVE_CMD_DATAFv: removed, but VALVE_CMD_DATA::Peek is still used at "
                        "src/gamez/zValve/a.cpp:41"]


def test_an_out_of_line_definition_in_a_header_is_not_inline(tmp_path, capsys):
    header = HEADER + "int VALVE_CMD_DATA::Peek()\n{\n\treturn 0;\n}\n"
    findings = findings_of(tmp_path, capsys, source=INLINED, files={"src/gamez/zValve/zvalve.h": header})
    assert findings == ["Peek__14VALVE_CMD_DATAFv: removed, but VALVE_CMD_DATA::Peek is still used at "
                        "src/gamez/zValve/zvalve.h:8"]


def test_an_inline_definition_outside_the_module_is_not_accepted(tmp_path, capsys):
    other = "class VALVE_CMD_DATA\n{\npublic:\n\tint Peek() { return 0; }\n};\n"
    findings = findings_of(tmp_path, capsys, source=INLINED,
                           files={"src/gamez/zOther/zother.h": other, "src/gamez/zValve/zvalve.h": IN_CLASS})
    assert findings == ["Peek__14VALVE_CMD_DATAFv: removed and inlined, but defined inline at "
                        "src/gamez/zOther/zother.h:4 (only an inline definition in a header of the module is accepted)"]


def test_an_inlined_function_called_by_code_after_its_fence_is_accepted(tmp_path, capsys):
    # new code placed after the removed function's fence calls the inline body: no definition
    mark = "/* release: removed; inlined into Compare */\n"
    source = INLINED.replace(mark + "\n/* @socom-skeleton body MakeCallbacks",
                             mark + "\nstatic void Helper()\n{\n\tcmd.Peek();\n}\n\n/* @socom-skeleton body MakeCallbacks")
    assert source != INLINED
    code, result = check(tmp_path, capsys, source=source, base_source=INLINED,
                         files={"src/gamez/zValve/zvalve.h": IN_CLASS, **CALLERS})
    assert (code, result["findings"]) == (0, [])
    findings = findings_of(tmp_path / "b", capsys, source=source.replace("inlined into Compare */\n\nstatic", "gone */\n\nstatic"),
                           base_source=INLINED, files=CALLERS)
    assert "Peek__14VALVE_CMD_DATAFv: removed, but a definition follows its fence (src/gamez/zValve/a.cpp:14)" in findings


def test_an_inlined_function_whose_fence_is_in_another_modules_header_is_accepted(tmp_path, capsys):
    # a function of another module's class: the prototype emitted its out-of-line copy in this
    # module's unit, its fence and inline body stand in the class's own header
    fence = "/* @socom-skeleton stub Peek__14VALVE_CMD_DATAFv */\n/* release: removed; inlined into Compare */\n"
    source = INLINED.replace(fence + "\n", "")
    assert source != INLINED
    other = ("class VALVE_CMD_DATA;\n" + fence.replace(" stub ", " body ")
             + "inline int VALVE_CMD_DATA::Peek()\n{\n\treturn 0;\n}\n")
    root, base = make_tree(tmp_path, source=source, base_source=source,
                           files={"src/gamez/zOther/zother.h": other, **CALLERS})
    (base / "src/gamez/zOther").mkdir(parents=True)
    (base / "src/gamez/zOther/zother.h").write_text(other, encoding="utf-8")
    code = srcmarks.main(["--check", "gamez/zValve", "--json", "--root", str(root), "--base-dir", str(base)])
    result = json.loads(capsys.readouterr().out)["modules"]["gamez/zValve"]
    assert (code, result["findings"]) == (0, [])
    assert ("Peek__14VALVE_CMD_DATAFv: removed as a function, inlined: defined inline at src/gamez/zOther/zother.h:4"
            in result["notes"])


def test_an_inline_definition_without_the_word_stays_a_finding(tmp_path, capsys):
    findings = findings_of(tmp_path, capsys, files={"src/gamez/zValve/zvalve.h": IN_CLASS, **CALLERS})
    assert sorted(findings) == sorted([
        "Peek__14VALVE_CMD_DATAFv: removed, but Peek( is used at src/gamez/zOther/o.cpp:4 "
        "(it may be another function of the same name)",
        "Peek__14VALVE_CMD_DATAFv: removed, but Peek( is used at src/gamez/zValve/zvalve.h:6 "
        "(it may be another function of the same name)",
    ])


# a fenceless deviating row: its mark directly above the module's definition

def test_a_mark_directly_above_a_fenceless_definition_is_its_mark(tmp_path, capsys):
    header = HEADER + "class CKeyRing\n{\npublic:\n\t/* release 0x30e100: deviating; source unchanged; y */\n\t~CKeyRing() { }\n};\n"
    code, result = fenceless_check(tmp_path, capsys, files={"src/gamez/zValve/zvalve.h": header})
    assert (code, result["findings"]) == (0, [])
    assert result["marked"]["deviating"] == 3 and result["marked"]["source unchanged"] == 2
    source = CLEAN + "/* release 0x30e100: deviating; the ring\n   is walked once */\ninline\nCKeyRing::~CKeyRing()\n{\n}\n"
    code, result = fenceless_check(tmp_path / "b", capsys, source=source)
    assert (code, result["findings"]) == (0, []) and result["marked"]["deviating"] == 3


def test_another_lanes_mark_may_stand_between_the_mark_and_a_fenceless_definition(tmp_path, capsys):
    marks = "/* release 0x30e100: deviating; the ring */\n/* s2_proto 0x4500b0: deviating; compiler only */\n"
    code, result = fenceless_check(tmp_path, capsys, source=CLEAN + marks + "CKeyRing::~CKeyRing()\n{\n}\n")
    assert (code, result["findings"]) == (0, []) and result["marked"]["deviating"] == 3


DROPPED = "/* release 0x30e100: deviating; the ring */\n/* SOCOM 2: removed; with the class */\n"


def test_the_mark_of_a_function_a_later_build_dropped_may_stay(tmp_path, capsys):
    code, result = fenceless_check(tmp_path, capsys, source=CLEAN + "\n" + DROPPED)
    assert (code, result["findings"]) == (0, []) and any("a later build dropped it" in n for n in result["notes"])


def test_a_mark_without_a_function_needs_the_removed_line_below_it(tmp_path, capsys):
    code, result = fenceless_check(tmp_path, capsys, source=CLEAN + "\n" + DROPPED.split("\n")[0] + "\n\n" + DROPPED.split("\n")[1] + "\n")
    assert code == 1 and any("0x30e100 is not under the fence" in f for f in result["findings"])


def test_a_dropped_function_that_is_still_defined_is_a_finding(tmp_path, capsys):
    code, result = fenceless_check(tmp_path, capsys, source=CLEAN + "\n" + DROPPED + "\nCKeyRing::~CKeyRing()\n{\n}\n")
    assert code == 1 and result["findings"]


def test_the_definition_with_the_mark_is_chosen_among_two_of_one_name(tmp_path, capsys):
    plain = "namespace other {\nCKeyRing::~CKeyRing()\n{\n}\n}\n"
    marked = "/* release 0x30e100: deviating; the ring */\nCKeyRing::~CKeyRing()\n{\n}\n"
    code, result = fenceless_check(tmp_path, capsys, source=CLEAN + plain + marked)
    assert (code, result["findings"]) == (0, []) and result["marked"]["deviating"] == 3


def test_a_fenceless_function_defined_and_marked_in_another_modules_file(tmp_path, capsys):
    marked = "/* release 0x30e100: deviating; the ring */\ninline CKeyRing::~CKeyRing()\n{\n}\n"
    files = {"src/gamez/zOther/ring.h": marked}
    code, result = fenceless_check(tmp_path, capsys, files=files)
    assert (code, result["findings"]) == (0, []) and result["marked"]["deviating"] == 3
    # the other module's own check takes that mark, but no mark of the same address elsewhere
    def other(tmp):
        root, base = tmp / "root", tmp / "base"
        with (root / srcmarks.MODULES).open("a", encoding="utf-8") as handle:
            handle.write("gamez/zOther\tpilot\tnote.md\t2026-11-28\n")
        srcmarks.main(["--check", "gamez/zOther", "--json", "--root", str(root), "--base-dir", str(base)])
        return [f for f in json.loads(capsys.readouterr().out)["modules"]["gamez/zOther"]["findings"] if "0x30e100" in f]
    assert other(tmp_path) == []
    files["src/gamez/zOther/ring.h"] = marked.replace("*/\n", "*/\nint g_iStray;\n")
    code, result = fenceless_check(tmp_path / "b", capsys, files=files)
    assert code == 1 and any("without a mark" in f for f in result["findings"])
    assert len(other(tmp_path / "b")) == 1


def test_a_removed_function_without_a_fence_may_stay_inline_under_its_mark(tmp_path, capsys, monkeypatch):
    gone = ("-", "removed", "0x2f7180", "__ct__4CTagFi")
    monkeypatch.setattr(sys.modules[__name__], "EXTRA_ROWS", [*EXTRA_ROWS, gone])
    body = "class CTag\n{\npublic:\n\tCTag(int n);\n};\n%sinline CTag::CTag(int n)\n{\n}\nvoid UseTag()\n{\n\tCTag* tag = new CTag(1);\n}\n"
    path = "src/gamez/zValve/tag.cpp"
    code, result = fenceless_check(tmp_path / "a", capsys, files={path: body % "/* release: removed; inlined; into UseTag */\n"})
    assert (code, result["findings"]) == (0, [])
    assert any("defined inline at src/gamez/zValve/tag.cpp:7" in n for n in result["notes"])
    # without the mark, without the word, or no longer inline: the uses are findings
    for number, text in enumerate((body % "", body % "/* release: removed; the tag */\n",
                                   (body % "/* release: removed; inlined; into UseTag */\n").replace("inline CTag", "CTag"))):
        code, result = fenceless_check(tmp_path / str(number), capsys, files={path: text})
        assert code == 1 and any(f.startswith("__ct__4CTagFi: removed, but") for f in result["findings"])


def test_a_removed_function_without_a_fence_inline_in_another_modules_header(tmp_path, capsys, monkeypatch):
    gone = ("-", "removed", "0x2f7180", "Holds__4CTagFi")
    monkeypatch.setattr(sys.modules[__name__], "EXTRA_ROWS", [*EXTRA_ROWS, gone])
    head = "class CTag\n{\npublic:\n%s\tbool Holds(int n)\n\t{\n\t\treturn n == 1;\n\t}\n};\n"
    use = {"src/gamez/zValve/tag.cpp": "void UseTag(CTag* tag)\n{\n\ttag->Holds(1);\n}\n"}
    good = "\t/* release: removed; inlined; CTag::Holds, zValve's in the map */\n"
    path = "src/gamez/zOther/tag.h"
    code, result = fenceless_check(tmp_path / "a", capsys, files={**use, path: head % good})
    assert (code, result["findings"]) == (0, [])
    assert any(f"defined inline at {path}:5" in n for n in result["notes"])
    # the other module's own check takes that mark, but not a stray one
    def other(tmp):
        root, base = tmp / "root", tmp / "base"
        with (root / srcmarks.MODULES).open("a", encoding="utf-8") as handle:
            handle.write("gamez/zOther\tpilot\tnote.md\t2026-12-24\n")
        srcmarks.main(["--check", "gamez/zOther", "--json", "--root", str(root), "--base-dir", str(base)])
        return [f for f in json.loads(capsys.readouterr().out)["modules"]["gamez/zOther"]["findings"] if "removed mark" in f]
    assert other(tmp_path / "a") == []
    fenceless_check(tmp_path / "c", capsys, files={**use, path: good + "int g_iStray;\n" + head % ""})
    assert len(other(tmp_path / "c")) == 1
    # without the mark, without the word, or a mark that does not name the function; or the body in a .cpp
    for number, files in enumerate(({path: head % ""}, {path: head % good.replace("inlined; ", "")},
                                    {path: head % good.replace("CTag::Holds", "the tag")}, {path[:-1] + "cpp": head % good})):
        code, result = fenceless_check(tmp_path / str(number), capsys, files={**use, **files})
        assert code == 1 and any(f.startswith("Holds__4CTagFi: removed, but") for f in result["findings"])


def test_an_instance_of_another_modules_template_named_in_its_mark(tmp_path, capsys, monkeypatch):
    row = ("0x30e200", "deviating", "0x2f7180", "near_to<i>__FRCiRCi")
    monkeypatch.setattr(sys.modules[__name__], "EXTRA_ROWS", [*EXTRA_ROWS, row])
    path, body = "src/gamez/zOther/near.h", "template<typename T>\nbool near_to(const T& a, const T& b)\n{\n\treturn a == b;\n}\n"
    code, result = fenceless_check(tmp_path / "a", capsys, files={path: "/* release 0x30e300: deviating; the float instance; the int one 0x30e200 */\n" + body})
    assert not [f for f in result["findings"] if f.startswith("near_to<i>")]
    assert any("an instance of another module's template" in n for n in result["notes"])
    code, result = fenceless_check(tmp_path / "b", capsys, files={path: "/* release 0x30e300: deviating; the float instance */\n" + body})
    assert code == 1 and any(f.startswith("near_to<i>") and "without a mark" in f for f in result["findings"])


def test_a_removed_constructor_the_source_never_wrote_may_be_asked_of_the_compiler(tmp_path, capsys, monkeypatch):
    gone = ("-", "removed", "0x2f7180", "__ct__4CTagFv")
    monkeypatch.setattr(sys.modules[__name__], "EXTRA_ROWS", [*EXTRA_ROWS, gone])
    use = "void UseTag()\n{\n\tTake(CTag());\n}\n"
    path = "src/gamez/zValve/tag.cpp"
    code, result = fenceless_check(tmp_path / "a", capsys, files={path: "class CTag : public CBase\n{\npublic:\n\tint m_n;\n};\n" + use})
    assert (code, result["findings"]) == (0, [])
    assert any(n.startswith("__ct__4CTagFv: removed; src/ writes no such member") for n in result["notes"])
    # declared (defined or not), or the class unknown: the use is a finding
    for number, head in enumerate(("class CTag\n{\npublic:\n\tCTag();\n};\n", "class CTag\n{\npublic:\n\tCTag() {}\n};\n", "")):
        code, result = fenceless_check(tmp_path / str(number), capsys, files={path: head + use})
        assert code == 1 and any(f.startswith("__ct__4CTagFv: removed, but") for f in result["findings"])


def test_a_removed_overload_with_the_readable_name_of_a_live_row(tmp_path, capsys, monkeypatch):
    gone = ("-", "removed", "0x2f71a0", "CQueue::Add")
    path, use = "src/gamez/zValve/queue.cpp", "void CQueue::Add(int n)\n{\n\tm_n = n;\n}\n"
    monkeypatch.setattr(sys.modules[__name__], "EXTRA_ROWS", [*EXTRA_ROWS, gone, ("0x3370f0", "exact", "0x2f71c0", "CQueue::Add")])
    code, result = fenceless_check(tmp_path / "a", capsys, files={path: use})
    assert not [f for f in result["findings"] if f.startswith("CQueue::Add: removed")]
    assert any(n.startswith("CQueue::Add: another function of this readable name is live") for n in result["notes"])
    # without the live row the name still in the source is a finding
    monkeypatch.setattr(sys.modules[__name__], "EXTRA_ROWS", [*EXTRA_ROWS[:-2], gone])
    code, result = fenceless_check(tmp_path / "b", capsys, files={path: use})
    assert code == 1 and any(f.startswith("CQueue::Add: removed, but") for f in result["findings"])


def test_a_template_member_in_readable_spelling():
    assert srcmarks.split_symbol("RTArray<zdb::CMeshDecal>::GetNext") == ("GetNext", "RTArray")
    assert srcmarks.split_symbol("zdb::RTArray<int>::~RTArray") == ("~RTArray", "zdb::RTArray")


def test_an_overload_with_other_parameters_is_not_the_function(tmp_path):
    path = tmp_path / "src/gamez/zMath/m.cpp"
    path.parent.mkdir(parents=True)
    path.write_text("void CMatrix::Transform(const CPnt4D* in, CPnt4D* out, s32 count) const\n{\n}\n", encoding="utf-8")
    row = {"prototype_symbol": "Transform__7CMatrixCFP6CPnt3Di"}
    assert srcmarks.defined_now(srcmarks.Tree(tmp_path), row, []) is None
    path.with_suffix(".h").write_text("inline void CMatrix::Transform(CPnt3D* points, s32 count) const\n{\n}\n", encoding="utf-8")
    assert srcmarks.defined_now(srcmarks.Tree(tmp_path), row, []) == "src/gamez/zMath/m.h:1"


def test_a_mark_above_a_fenceless_definition_with_the_wrong_address(tmp_path, capsys):
    source = CLEAN + "/* release 0x30e104: deviating; the ring */\nCKeyRing::~CKeyRing()\n{\n}\n"
    code, result = fenceless_check(tmp_path, capsys, source=source)
    assert code == 1 and sorted(result["findings"]) == [
        f"{IMPLICIT} (deviating, release 0x30e100): the mark above its definition at src/gamez/zValve/a.cpp:41 "
        "names 0x30e104, not 0x30e100",
        "src/gamez/zValve/a.cpp:41: release 0x30e104 is no release address of the function or data map"]


def test_a_mark_not_directly_above_a_fenceless_definition_is_none(tmp_path, capsys):
    source = CLEAN + "/* release 0x30e100: deviating; the ring */\n\nCKeyRing::~CKeyRing()\n{\n}\n"
    code, result = fenceless_check(tmp_path, capsys, source=source)
    assert code == 1 and sorted(result["findings"]) == [
        f"{IMPLICIT} (deviating, release 0x30e100): no fence at the base and none now, but src/ defines it at "
        "src/gamez/zValve/a.cpp:43 without a mark",
        f"src/gamez/zValve/a.cpp:41: the mark for 0x30e100 is not under the fence of {IMPLICIT}"]


def test_scopes_and_inline_words():
    text = srcmarks.strip_code("namespace zdb {\ntemplate <class T> class A : public B<T>\n{\n\tvoid f() { }\n};\n}\n"
                               "#define X 1\ninline void A::g()\n{\n}\n")
    scopes = srcmarks.scopes_of(text)
    assert [(kind, parts) for _, _, kind, parts in scopes] == [("namespace", ["zdb"]), ("class", ["A"])]
    assert srcmarks.enclosing(scopes, text.index("f()")) == (["zdb", "A"], True)
    assert srcmarks.inline_before(text, text.index("A::g")) and not srcmarks.inline_before(text, text.index("f()"))


# data rows without a fence (an object of an assembly source): the mark anywhere in the module

ASM_DATA = ("0x500000", "16", "0x480000", "16", "vu0_Code", "deviating", OWNER)
OLD_DATA = ("-", "-", "0x480200", "8", "oldTable", "removed", OWNER)
FENCED_DATA = ("0x500100", "4", "0x480100", "4", "valveCount", "deviating", OWNER)


def test_a_fenceless_data_row_is_marked_anywhere_in_the_module(tmp_path, capsys):
    source = (CLEAN + "/* release 0x500000: deviating; the microcode grew */\nextern u_long128 vu0_Code[];\n"
              "/* release: removed; oldTable (0x480200) left the assembly source */\n")
    code, result = check(tmp_path, capsys, source=source, data_rows=[*DATA_ROWS, ASM_DATA, OLD_DATA])
    assert (code, result["findings"]) == (0, []) and result["marked"]["data"] == 3
    assert "data deviating 0x480000/0x500000 vu0_Code: data without a fence: marked at src/gamez/zValve/a.cpp:41" \
        in result["notes"]
    assert "data removed 0x480200 oldTable: data without a fence: marked at src/gamez/zValve/a.cpp:43" in result["notes"]


def test_a_removed_data_row_without_a_symbol_is_marked_by_its_address(tmp_path, capsys):
    nameless = ("-", "-", "0x480300", "-", "-", "removed", OWNER)
    rows = [*DATA_ROWS, nameless]
    code, result = check(tmp_path, capsys, source=CLEAN + "/* release: removed; 0x480300: the string \"OLD\" */\n", data_rows=rows)
    assert (code, result["findings"]) == (0, []) and result["marked"]["data"] == 2
    findings = findings_of(tmp_path / "b", capsys, source=CLEAN + "/* release: removed; 0x480304: a word */\n", data_rows=rows)
    assert sorted(findings) == ["data removed 0x480300 -: no mark of src/gamez/zValve names its address",
                                "src/gamez/zValve/a.cpp:41: a removed mark not under the fence of a removed row"]


def test_a_data_mark_takes_the_row_of_its_class_among_unsure_ones(tmp_path, capsys):
    new = ("0x500300", "-", "-", "-", "-", "new", OWNER)
    unsure = ("0x500300", "8", "0x480400", "8", "lines", "unsure", OWNER)
    for name, rows in (("a", [new, unsure]), ("b", [unsure, new])):
        code, result = check(tmp_path / name, capsys, source=CLEAN + "/* release 0x500300: new; the lines */\n",
                             data_rows=[*DATA_ROWS, *rows])
        assert (code, result["findings"]) == (0, [])


def test_a_data_row_with_a_fence_keeps_its_mark_under_it(tmp_path, capsys):
    source = CLEAN + "/* @socom-skeleton stub valveCount */\nint valveCount;\n\n/* release 0x500100: deviating; wider */\n"
    findings = findings_of(tmp_path, capsys, source=source, base_source=source, data_rows=[*DATA_ROWS, FENCED_DATA])
    assert findings == ["src/gamez/zValve/a.cpp:44: the mark for 0x500100 is not under the fence of valveCount"]
    # a fence only the tree has (none at the base) still keeps the rule
    findings = findings_of(tmp_path / "b", capsys, source=source, data_rows=[*DATA_ROWS, FENCED_DATA])
    assert "src/gamez/zValve/a.cpp:44: the mark for 0x500100 is not under the fence of valveCount" in findings


def test_a_fenceless_data_row_without_a_mark_stays_a_finding(tmp_path, capsys):
    source = CLEAN + "/* release: removed; the assembly table went */\n"
    findings = findings_of(tmp_path, capsys, source=source, data_rows=[*DATA_ROWS, ASM_DATA, OLD_DATA])
    assert sorted(findings) == [
        "data deviating 0x480000/0x500000 vu0_Code: no mark of src/gamez/zValve names its address",
        "data removed 0x480200 oldTable: no mark of src/gamez/zValve names its address",
        "src/gamez/zValve/a.cpp:41: a removed mark not under the fence of a removed row",
    ]


MC_FENCE = "/* @socom-skeleton body MakeCallbacks__6CValveF11VALVE_STATE */\n"
MC_MARK = "/* release 0x30d7e0: deviating; source unchanged; the debugValve call dropped */\n"
PEEK_FENCE = "/* @socom-skeleton stub Peek__14VALVE_CMD_DATAFv */\n"
PEEK_MARK = "/* release: removed; no caller */\n"


def test_a_doubled_fence_with_the_mark_between_the_copies(tmp_path, capsys):
    source = CLEAN.replace(MC_FENCE + MC_MARK, MC_FENCE + MC_MARK + "\n/* the prototype's file had it twice */\n" + MC_FENCE)
    code, result = check(tmp_path, capsys, source=source, base_source=source)
    assert (code, result["findings"]) == (0, []) and result["marked"]["deviating"] == 2


def test_a_doubled_fence_with_the_mark_under_the_last_copy(tmp_path, capsys):
    source = CLEAN.replace(MC_FENCE + MC_MARK, MC_FENCE + MC_FENCE + MC_MARK)
    source = source.replace(PEEK_FENCE + PEEK_MARK, PEEK_FENCE + PEEK_FENCE + PEEK_MARK)
    code, result = check(tmp_path, capsys, source=source, base_source=source)
    assert (code, result["findings"]) == (0, [])
    assert result["marked"]["deviating"] == 2 and result["marked"]["removed"] == 3


def test_two_fences_with_a_body_between_stay_two(tmp_path, capsys):
    body = "void CValve::MakeCallbacks(VALVE_STATE state)\n{\n\t/* the prototype called debugValve(this, 1) here */\n"
    source = CLEAN.replace(body, body + "}\n" + MC_FENCE + "void Spare()\n{\n")
    findings = findings_of(tmp_path, capsys, source=source, base_source=source)
    assert findings == ["MakeCallbacks__6CValveF11VALVE_STATE: 2 definition fences in src/; the one used is "
                        "src/gamez/zValve/a.cpp:17"]
    # another fence between the copies makes them two as well
    source = CLEAN.replace(MC_FENCE + MC_MARK, MC_FENCE + "/* @socom-skeleton decl 6CValve */\n" + MC_FENCE + MC_MARK)
    findings = findings_of(tmp_path / "b", capsys, source=source, base_source=source)
    assert findings == ["MakeCallbacks__6CValveF11VALVE_STATE: 2 definition fences in src/; the one used is "
                        "src/gamez/zValve/a.cpp:17",
                        "MakeCallbacks__6CValveF11VALVE_STATE: no 'release 0x30d7e0: deviating' mark under its fence "
                        "(src/gamez/zValve/a.cpp:17)"]


def test_a_doubled_fence_that_lost_a_copy_is_a_finding(tmp_path, capsys):
    base_source = CLEAN.replace(MC_FENCE + MC_MARK, MC_FENCE + MC_FENCE + MC_MARK)
    findings = findings_of(tmp_path, capsys, base_source=base_source)
    assert findings == ["src/gamez/zValve/a.cpp: fence or annotation line gone or out of order: " + MC_FENCE.strip()]


def test_a_fenceless_data_mark_of_the_wrong_class_stays_a_finding(tmp_path, capsys):
    source = CLEAN + "/* release 0x500000: new */\n/* release: removed; vu0_Code 0x480000 */\n"
    findings = findings_of(tmp_path, capsys, source=source, data_rows=[*DATA_ROWS, ASM_DATA])
    assert sorted(findings) == [
        "src/gamez/zValve/a.cpp:41: the map calls release 0x500000 deviating, the mark new",
        "src/gamez/zValve/a.cpp:42: a removed mark not under the fence of a removed row",
    ]

def test_a_name_other_files_define_too_takes_the_owner_files_fence(tmp_path, capsys):
    # file-local functions of one signature in other modules: the row's owner file decides, a note says so
    other = MC_FENCE + "static void MakeCallbacks(VALVE_STATE state)\n{\n}\n"
    files = {"src/gamez/zOther/b.cpp": other, "src/gamez/zThird/c.cpp": other}
    code, result = check(tmp_path, capsys, files=files, base_files=files) if "base_files" in make_tree.__code__.co_varnames \
        else check(tmp_path, capsys, files=files)
    assert (code, result["findings"]) == (0, [])
    assert ["MakeCallbacks__6CValveF11VALVE_STATE: 3 definition fences in src/; the owner file's is used "
            "(src/gamez/zValve/a.cpp:17)"] == [n for n in result["notes"] if "definition fences" in n]


def test_a_subfolder_is_not_the_modules_own(tmp_path, capsys):
    # a mark above a definition in a subfolder belongs to the subfolder's module, not to this one
    files = {"src/gamez/zValve/sub/d.cpp": "/* release 0x30e500: new */\nvoid Elsewhere()\n{\n}\n"}
    code, result = check(tmp_path, capsys, files=files)
    assert (code, result["findings"]) == (0, [])

def test_a_new_member_of_another_class_with_a_removed_members_name(tmp_path, capsys):
    # the release's new COther::Peek is defined under a new mark: calls of Peek( are not the removed one's
    header = HEADER.replace("\tbool Compare();\n", "\tbool Compare();\n\tint Peek();\n")
    files = {"src/gamez/zValve/zvalve.h": header,
             "src/gamez/zOther/o.cpp": INCLUDER.replace("{\n}", "{\n\tcmd.Peek();\n}")}
    findings = findings_of(tmp_path, capsys, files=files)
    assert sorted(f for f in findings if "Peek(" in f) != []
    files["src/gamez/zOther/n.cpp"] = "/* release 0x30e600: new */\nint COther::Peek()\n{\n\treturn 0;\n}\n"
    code, result = check(tmp_path / "b", capsys, files=files)
    assert [f for f in result["findings"] if "Peek(" in f] == []
    assert any("the release's new COther::Peek has the same name" in n for n in result["notes"])
    # a new member of the SAME class does not excuse the removed one's calls
    files["src/gamez/zOther/n.cpp"] = "/* release 0x30e600: new */\nint VALVE_CMD_DATA::Peek()\n{\n\treturn 0;\n}\n"
    code, result = check(tmp_path / "c", capsys, files=files)
    assert [f for f in result["findings"] if "Peek(" in f] != []


def test_a_settled_pair_with_equal_bytes_is_still_size_only(tmp_path, capsys, monkeypatch):
    """A checker's row confirms a pair; that must not turn a size-only row into one that needs a mark."""
    rows = [FLAGGED_ROWS[0], ("0x200000", "0..16", "0x100000", "12", "tableA", "deviating", "settled,size-unconfirmed", OWNER),
            ("0x200020", "4", "0x100020", "4", "tableC", "deviating", "settled,content-changed", OWNER)]
    code, result = flagged_check(tmp_path, capsys, monkeypatch, rows=rows)
    assert result["findings"] == ["data deviating 0x100020/0x200020 tableC: no mark of src/gamez/zValve names its address"]
    assert code == 1 and result["marked"]["size-only"] == 1


# -- a removed data row whose object is still defined after its fence ---------------------------------

FENCED = "/* @socom-skeleton stub valveWatch$1141 */\n"
REMOVED_MARK = "/* release: removed; 0x43a7e0 valveWatch$1141: the debug table is gone */\n"


def fenced_tree(tmp, capsys, after: str, data_rows=DATA_ROWS, files=None):
    """The clean module with a fence for the removed table at its end, ``after`` under it."""
    source = CLEAN + "\n" + FENCED + after
    return check(tmp, capsys, source=source, base_source=CLEAN + "\n" + FENCED, data_rows=data_rows, files=files)[1]


def test_h_removed_data_still_defined(tmp_path, capsys):
    result = fenced_tree(tmp_path, capsys, REMOVED_MARK + "static const int valveWatch[28] = { 1, 2 };\n")
    assert result["findings"] == ["data removed 0x43a7e0 valveWatch$1141: removed, but a definition of valveWatch "
                                  "follows its fence (src/gamez/zValve/a.cpp:44)"]


def test_h_removed_data_mark_alone_and_other_text_pass(tmp_path, capsys):
    after = (REMOVED_MARK + "extern int valveWatch[28];\n/* static int valveWatch[28]; */\n"
             "void CValve::Late()\n{\n\tint n = sizeof(valveWatch);\n\treturn valveWatch;\n}\n")
    assert fenced_tree(tmp_path, capsys, after)["findings"] == []


def test_h_a_definition_under_a_new_mark_is_the_new_object(tmp_path, capsys):
    rows = DATA_ROWS + [("0x5272f0", "-", "-", "-", "-", "new", "src/gamez/zValve/a.cpp")]
    after = REMOVED_MARK + "/* release 0x5272f0: new; the same table, moved */\nstatic int valveWatch[28];\n"
    result = fenced_tree(tmp_path, capsys, after, data_rows=rows)
    assert result["findings"] == []
    assert any("the release's new object of that name (src/gamez/zValve/a.cpp:45, under a new mark)" in n
               for n in result["notes"])


def test_h_a_static_of_that_name_in_another_file_is_not_the_row(tmp_path, capsys):
    other = FENCED + "static int valveWatch[28];\n"
    result = fenced_tree(tmp_path, capsys, REMOVED_MARK, files={"src/gamez/zValve/b.cpp": other})
    assert not any("follows its fence" in f for f in result["findings"])


def test_h_data_names():
    assert srcmarks.data_name("aiLogEnabled__11CSealCtrlAi") == "aiLogEnabled"
    assert srcmarks.data_name("mainicon_normal$2751") == "mainicon_normal" and srcmarks.data_name("_dT") == "_dT"
    assert srcmarks.data_name("tlist$localstatic3$GetComboList__5CFooFv") == "tlist"
    assert srcmarks.data_name("@1234") is None and srcmarks.data_name("init$2752") is None
    assert srcmarks.data_name("__vt__6CValve") is None and srcmarks.data_name("-") is None
    code = "bool CSealCtrlAi::aiLogEnabled = false;\n"
    assert srcmarks.object_definition(code, "aiLogEnabled") == 0
    assert srcmarks.object_definition("\tstatic const CPnt3D tint(128.0f, 128.0f, 128.0f);\n", "tint") == 0
    assert srcmarks.object_definition("extern bool aiLogEnabled;\n\taiLogEnabled = true;\n", "aiLogEnabled") is None
    assert srcmarks.object_definition("\treturn aiLogEnabled;\n\tx = aiLogEnabled;\n", "aiLogEnabled") is None


# ---- --lane apache-proto: another mark word, the other lane's marks passed over ----

LANE_MAP_ROWS = [
    ("0x352000", "deviating", "0x30d7e0", "MakeCallbacks__6CValveF11VALVE_STATE", "src/gamez/zValve/a.cpp"),
    ("-", "removed", "0x30d680", "DeleteCallbacks__6CValveFv", "src/gamez/zValve/a.cpp"),
    ("0x352100", "new", "-", "-", "src/gamez/zValve/a.cpp"),
]
LANE_SOURCE = """/* @socom-skeleton body MakeCallbacks__6CValveF11VALVE_STATE */
/* release 0x30d7e0: deviating; the debugValve call dropped
 * (its table went with it) */
/* s2_proto 0x352000: deviating; the state is a byte */
void CValve::MakeCallbacks(VALVE_STATE state)
{
}

/* s2_proto 0x352100: new */
void CValve::Sort()
{
}

/* @socom-skeleton body DeleteCallbacks__6CValveFv */
/* s2_proto: removed; no caller */
"""


@pytest.fixture
def lane_restored():
    yield
    srcmarks.use_lane("release")


def lane_tree(tmp_path: Path, source: str) -> list[str]:
    root, base = tmp_path / "tree", tmp_path / "base"
    for top, text in ((root, source), (base, LANE_SOURCE)):
        (top / "src/gamez/zValve").mkdir(parents=True)
        (top / "src/gamez/zValve/a.cpp").write_text(text, encoding="utf-8")
    record = root / "docs/apache-proto"
    record.mkdir(parents=True)
    (record / "function-map.tsv").write_text(
        MAP_HEADER + "".join("\t".join((a, "8", c, p, "8", s, o)) + "\n" for a, c, p, s, o in LANE_MAP_ROWS),
        encoding="utf-8")
    (record / "data-map.tsv").write_text(DATA_HEADER, encoding="utf-8")
    (record / "stage4-modules.tsv").write_text("module\tstate\tnote\tdate\ngamez/zValve\twritten\t-\t-\n",
                                               encoding="utf-8")
    return ["--lane", "apache-proto", "--check", "gamez/zValve", "--root", str(root), "--base-dir", str(base)]


def test_lane_marks_stand_under_the_other_lanes(tmp_path, capsys, lane_restored):
    assert srcmarks.main(lane_tree(tmp_path, LANE_SOURCE)) == 0, capsys.readouterr().out


def test_lane_needs_its_own_marks(tmp_path, capsys, lane_restored):
    source = LANE_SOURCE.replace("/* s2_proto 0x352000: deviating; the state is a byte */\n", "")
    assert srcmarks.main(lane_tree(tmp_path, source)) == 1
    assert "no 's2_proto 0x352000: deviating' mark" in capsys.readouterr().out


def test_lane_mark_with_a_release_address_is_a_finding(tmp_path, capsys, lane_restored):
    source = LANE_SOURCE.replace("s2_proto 0x352000", "s2_proto 0x30d7e0")
    assert srcmarks.main(lane_tree(tmp_path, source)) == 1
    assert "0x30d7e0 is no s2_proto address" in capsys.readouterr().out


# a new function of the build with a removed one's name

SAME_NAME = LANE_SOURCE.replace("void CValve::Sort()", "void CValve::DeleteCallbacks()").replace(
    "/* s2_proto: removed; no caller */", "/* s2_proto: removed; DeleteCallbacks 0x352100, another function, is new */")
SAME_NAME_USED = SAME_NAME + "void Caller(CValve& valve)\n{\n\tvalve.DeleteCallbacks();\n}\n"


def test_a_new_function_may_have_a_removed_ones_name(tmp_path, capsys, lane_restored):
    assert srcmarks.main(lane_tree(tmp_path, SAME_NAME_USED)) == 0, capsys.readouterr().out
    assert "a new function has its name" in capsys.readouterr().out


def test_the_new_mark_may_name_the_removed_function(tmp_path, capsys, lane_restored):
    source = SAME_NAME_USED.replace("DeleteCallbacks 0x352100, another function, is new", "no caller")
    source = source.replace("/* s2_proto 0x352100: new */", "/* s2_proto 0x352100: new; not SOCOM 1's (0x30d680 (release)) */")
    assert srcmarks.main(lane_tree(tmp_path, source)) == 0, capsys.readouterr().out


def test_without_the_other_address_in_a_mark_the_uses_stay_findings(tmp_path, capsys, lane_restored):
    source = SAME_NAME_USED.replace("DeleteCallbacks 0x352100, another function, is new", "no caller")
    assert srcmarks.main(lane_tree(tmp_path, source)) == 1
    assert "DeleteCallbacks__6CValveFv: removed, but" in capsys.readouterr().out


def test_every_definition_of_that_name_needs_a_new_mark(tmp_path, capsys, lane_restored):
    source = SAME_NAME_USED + "\nvoid CValve::DeleteCallbacks(int)\n{\n}\n"
    assert srcmarks.main(lane_tree(tmp_path, source)) == 1
    assert "DeleteCallbacks__6CValveFv: removed, but" in capsys.readouterr().out


def test_a_use_of_the_removed_function_without_a_new_one_stays_a_finding(tmp_path, capsys, lane_restored):
    source = LANE_SOURCE + "void Caller(CValve& valve)\n{\n\tvalve.DeleteCallbacks();\n}\n"
    assert srcmarks.main(lane_tree(tmp_path, source)) == 1
    assert "DeleteCallbacks__6CValveFv: removed, but" in capsys.readouterr().out


# ... when the removed one stood in an unnamed namespace, and the new one at file level

UNNAMED = "SetPoint__Q215@unnamed@a_cpp@6CValveFi"
UNNAMED_SOURCE = LANE_SOURCE.replace("void CValve::Sort()", "static void SetPoint(int point, CValve* valve)") + (
    f"\n/* @socom-skeleton stub {UNNAMED} */\n/* s2_proto: removed; SetPoint 0x352100 */\n"
    "void Caller(CValve* valve)\n{\n\tSetPoint(1, valve);\n}\n")


def unnamed_check(tmp_path, monkeypatch, source):
    with monkeypatch.context() as patch:
        patch.setitem(globals(), "LANE_MAP_ROWS",
                      LANE_MAP_ROWS + [("-", "removed", "0x30d6c0", UNNAMED, "src/gamez/zValve/a.cpp")])
        patch.setitem(globals(), "LANE_SOURCE", LANE_SOURCE + f"\n/* @socom-skeleton stub {UNNAMED} */\n")
        return srcmarks.main(lane_tree(tmp_path, source))


def test_a_new_file_level_function_with_the_name_of_an_unnamed_namespaces(tmp_path, capsys, lane_restored, monkeypatch):
    code = unnamed_check(tmp_path, monkeypatch, UNNAMED_SOURCE)
    out = capsys.readouterr().out
    assert code == 0 and "SetPoint" in out and "a new function has its name" in out, out


def test_a_file_level_function_needs_the_marks_that_name_each_other(tmp_path, capsys, lane_restored, monkeypatch):
    unmarked = UNNAMED_SOURCE.replace("removed; SetPoint 0x352100", "removed; no caller")
    assert unnamed_check(tmp_path, monkeypatch, unmarked) == 1
    assert f"{UNNAMED}: removed, but SetPoint( is" in capsys.readouterr().out


def test_what_is_left_in_the_unnamed_namespace_stays_a_finding(tmp_path, capsys, lane_restored, monkeypatch):
    left = "\nvoid CValve::SetPoint(int point)\n{\n}\n"
    assert unnamed_check(tmp_path, monkeypatch, UNNAMED_SOURCE + left) == 1
    assert f"{UNNAMED}: removed, but" in capsys.readouterr().out


# one template, several rows

INSTANCES = [("0x352200", "deviating", "0x30d900", "Clamp<i>__FPi", "src/gamez/zValve/a.cpp"), ("0x352300", "deviating", "0x30d980", "Clamp<f>__FPf", "src/gamez/zValve/a.cpp")]


def instances(tmp_path, monkeypatch, comment):
    monkeypatch.setattr(sys.modules[__name__], "LANE_MAP_ROWS", LANE_MAP_ROWS + INSTANCES)
    source = LANE_SOURCE + f"/* s2_proto 0x352200: deviating; compiler only; {comment} */\n" + "template <class T> bool Clamp(T *value)\n{\n\treturn false;\n}\n"
    return srcmarks.main(lane_tree(tmp_path, source))


def test_a_templates_mark_names_its_other_instances(tmp_path, capsys, lane_restored, monkeypatch):
    assert instances(tmp_path, monkeypatch, "for int; the float one, 0x352300, the same") == 0, capsys.readouterr().out


def test_an_instance_the_templates_mark_does_not_name_is_a_finding(tmp_path, capsys, lane_restored, monkeypatch):
    assert instances(tmp_path, monkeypatch, "for int") == 1
    assert "names 0x352200, not 0x352300" in capsys.readouterr().out
