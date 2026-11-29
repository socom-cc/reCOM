from __future__ import annotations

import json
import shutil
import subprocess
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
