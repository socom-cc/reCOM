"""Stage 3, types for named globals: from the prototype's debug data, code evidence and the source.

    python tools/release/globaltypes.py --plan gamez/zCamera            # or --plan --all [--globals-plan P]
    python tools/release/globaltypes.py --layouts                        # the derived changed-layout list
    python tools/release/globaltypes.py --apply build/release/globaltypes/plan-gamez-zCamera.json --dry-run
    python tools/release/globaltypes.py --apply <plan> --yes [--batch N] [--only 0x..] [--check-every N] [--groups dwarf,code,source]
    python tools/release/globaltypes.py --apply <plan> --clear --dry-run|--yes [--groups dwarf,code,source,globals]
    python tools/release/globaltypes.py --confirm-saved build/release/globaltypes/plan-all.apply-001.json
    python tools/release/globaltypes.py --discard-unsaved build/release/globaltypes/plan-all.apply-001.json

The decisions of 2026-11-28 (RULES.md, "Stage 3: types for globals, the decisions of 2026-11-28"):
``changed-accepted`` rows of the changed-layout list stop withholding and put their note on the
plate; a ``vtable`` row withholds only where the class's own evidence does not show its object
layout holds (``vtable_verdict``); group ``source`` types a global from the declaration in ``src/``
its owner annotation ties to it (``srcdecl.py``), with every guard of the debug group and more; and
``--clear`` lays a planned type over analysis data that carries no information, through the bridge
client's clear allowance (``ghidra_bridge.CLEAR_WRITES``), group ``globals`` being the globals step's
own step C decisions.

A tool of its own beside ``globals.py`` (which names the paired objects and carried the 250 types
the prototype program had): this step has other sources, other guards and another record kind, and
a mode of ``globals.py`` would have had to replan its labels and comments with every run. It reuses
that step's readers and its one type write.

The globals it types: the named globals of the release (a ``data-label`` row of
``docs/release/ghidra-applied.tsv``) on a committed pair of ``docs/release/data-map.tsv`` whose
release address holds no data item yet. Sources, in this order, each kept with its evidence:

* **dwarf**: the prototype ELF's DWARF 1 variable records at the prototype address (globals, file
  statics, function statics; ``dwarf1.variables``), every record there agreeing and naming the
  pair's symbol. The record's type is resolved to a type of the release program's table by path:
  fundamental types by the lane's spelling (``dwarf1.FUNDAMENTAL``: the EE long is ``longlong``;
  Metrowerks writes ``bool`` as unsigned char, so a 1-byte unsigned global is ``bool`` only where
  every store to it in both executables stores 0 or 1, the user's rule for proven flags), pointers
  ``T *`` beside their target, arrays ``T[n]`` beside their element, enums and composites by name
  and size, a composite also by its members: every named member of the record at its offset, every
  base as a ``super_`` component at its offset.
* **code**: for a global without a variable record, release code that names its class: the static
  initialiser's ``__register_global_object(&global, destructor, ..)`` (the destructor's map pair
  names the class), a constructor called on the global's address, a vtable pointer stored at its
  start. Every release witness must name the same class; the prototype's witnesses at the
  counterpart are recorded beside them. The type is the class's path ``/project/<scopes>/<Name>``.
* nothing else: a global that only ``src/`` defines is counted as ``source only``.

Guards, each with its reason in the plan: the pair (exact, or deviating with only the flags in
``ALLOWED_FLAGS``; ``contradicted`` (except beside ``settled``: a checker decided the pair),
``offset-changed`` and the other flags, unsure, withheld and settled-as-removed rows get nothing;
``single-aligned`` alone only by rule A, a ``code`` entry whose
class the release's own registration names, or rule B, a ``dwarf`` entry with release accesses
that all fit the type in width, opcode class and bit mask); never a placeholder type
(``docs/release/ghidra-types.tsv``), an empty, a zero-length or an anonymous type, a two-dimensional
array the plugin cannot build, or a name ``apply_data_type`` resolves to another type; the size (the
prototype symbol's size, the map's release size or bounds, and the room before the next paired
object, label, data item or the block end); the layout agreement (every load and store with a fixed
target into the object, in the release and in the prototype at the counterpart, must start a
component of exactly its width: padding, two members, a narrower or wider access withhold; an
unaligned ``lwl``/``ldl`` pair or a block access inside an array of scalars is accepted, a bitfield
unit by its declared width, and an access wider than a member that covers whole members exactly
when the paired function of the other executable makes the same access, ``paired_whole_access``,
with a plate line); no class whose layout the release changed by value (``LAYOUTS``, and
the evidence the tool derives); undefined bytes only (analysis data in the range goes to the clear
list with what a clear would drop: never cleared here); no code in the range; and, in initialised
data, every pointer component's value predicted as the reference the new data makes.

What the bridge does (GhidraMCP 6.0.0 and Ghidra 12.1.4, read from the classes; see RULES.md):
``apply_data_type`` resolves the name with ``ServiceUtils.resolveDataType`` (well-known names first,
then the root ``/<name>``, then the first type of any category whose name equals it, case ignored,
then ``T[n]`` as ``new ArrayDataType(T, n)`` and ``T *`` as ``new PointerDataType(T)``); with
``clear_existing`` false it calls ``Listing.createData`` only. ``CodeManager.createCodeUnit`` clones
the type into the program (a type of the table is itself), refuses zero length and any overlap, and
stores the data with ``DataTypeManagerDB.getResolvedID``, i.e. ``resolve``: a type the table holds
returns itself; a new array or pointer of table types is added as one ``ArrayDB`` or ``PointerDB``
record in its element's category (no composite, the element is the table's own); then
``addDataReferences`` adds a DATA reference from every pointer component whose value is not 0 or all
ones. ``set_comment`` replaces the plate with the old plate plus one line.
"""
from __future__ import annotations

import argparse
import bisect
import datetime as _dt
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path, PureWindowsPath

HERE = Path(__file__).resolve().parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))

import codefacts  # noqa: E402
import datapair  # noqa: E402
import dwarf1  # noqa: E402
import elfimage  # noqa: E402
import ghidra_bridge as gb  # noqa: E402
import globals as gl  # noqa: E402
import mwmangle as mw  # noqa: E402
import names  # noqa: E402
import protofacts  # noqa: E402
import rttinames  # noqa: E402
import signatures as sg  # noqa: E402
import srcdecl  # noqa: E402
import vtables  # noqa: E402
from names import Refused, Stop, canonical, hx, sha256_text  # noqa: E402

OUT = Path("build/release/globaltypes")
LAYOUTS = Path("docs/release/changed-layouts.tsv")
LAYOUT_COLUMNS = ("class", "verdict", "kind", "sureness", "evidence", "source", "note")
# changed-accepted: the user accepts the prototype type although the release changed it; the note
# says what differs and the plate quotes it (decision of 2026-11-28 for zdb::DiIntersect)
VERDICTS = ("changed", "unchanged", "changed-accepted")
PLACEHOLDERS = Path("docs/release/ghidra-types.tsv")
FUNCTION_MAP = Path("docs/release/function-map.tsv")
PROTOTYPE_ELF = Path("support/socom.elf")
GLOBALS_PLAN = Path("build/release/globals/plan-all.json")
APPROVALS = Path("docs/release/clear-approved.tsv")
APPROVAL_COLUMNS = ("release_address", "symbol", "group", "approved_by", "date", "note")
NOT_APPROVED = "clear not approved by the user yet"
PLAN_KIND = "socom-release-globaltypes-plan"
PLAN_SCHEMA = 3  # 2: groups source and globals, the clear entries, accepted and vtable-only layout rows;
# 3: stale_types (types this step laid for a pair the data map no longer gives the address)
TYPE_DWARF, TYPE_CODE, TYPE_COMMENT = "data-type-dwarf", "data-type-code", "data-type-comment"
TYPE_SOURCE, CLEAR = "data-type-source", "data-clear"
REFERENCE = "reference"
# the group's record kind for the type; globals: the globals step's own kind (its decision, the prototype
# program's data item), written by this tool only after a clear
TYPE_KINDS = {"dwarf": TYPE_DWARF, "code": TYPE_CODE, "source": TYPE_SOURCE, "globals": gl.TYPE}
GROUPS = ("dwarf", "code", "source", "globals")
DEFAULT_GROUPS = ("dwarf", "code", "source")
# what a clear may remove: analysis items that carry no information (decision of 2026-11-28)
CLEARABLE = frozenset({"undefined1", "undefined2", "undefined4", "undefined8", "pointer", "undefined *"})
LANE_TYPES = frozenset({gl.TYPE, TYPE_DWARF, TYPE_CODE, TYPE_SOURCE})
CLEAR_SOURCE = "ANALYSIS"  # the source a re-added reference gets (the bridge cannot send DEFAULT)
CHECK_EVERY = 25
RELEASE_GP = 0x494670  # what the release entry function moves into gp (stage3-globals.md)
# Deviating-pair flags that question neither the layout nor the size (the size guard checks bounds).
ALLOWED_FLAGS = frozenset({"settled", "size-unconfirmed", "content-changed", "section-changed", "pointer-changed",
                           "constant-as-address", "unrelocated-word", "identical-copy", "ref-by-new"})
SCALAR_SIZES = {"char": 1, "schar": 1, "uchar": 1, "bool": 1, "short": 2, "ushort": 2, "int": 4, "uint": 4,
                "longlong": 8, "ulonglong": 8, "float": 4, "double": 8, "uint16": 16}
_COMPONENT = re.compile(r"^\s*(\d+) \|\s*(\d+) \| (.*?)\s* \| (.*)$")
_ARRAY = re.compile(r"^(.*?)((?:\[\d+\])+)$")
_BITFIELD = re.compile(r"^(.*):(\d+)$")
WRITES = frozenset({"apply_data_type", "set_comment"})

AFTER_NOTHING, AFTER_A_WRITE, AFTER_ANALYSIS = gl.AFTER_NOTHING, gl.AFTER_A_WRITE, gl.AFTER_ANALYSIS
WHAT_TO_DO = gl.WHAT_TO_DO


# --- inputs ------------------------------------------------------------------------------------

def text_sha(path: Path) -> str:
    return sha256_text(path.read_text(encoding="utf-8").replace("\r\n", "\n")) if path.is_file() else "-"


def read_approvals(root: Path) -> dict:
    """The clears the user approved (``docs/release/clear-approved.tsv``): rows by release address
    (with the symbol the user saw), and group-wide rows ``<group>\t*\t<approved by>\t<date>\t<note>``
    that approve every clear of a group that passes the guards."""

    path = root / APPROVALS
    out = {"addresses": {}, "groups": {}}
    if not path.is_file():
        return out
    lines = path.read_text(encoding="utf-8").replace("\r\n", "\n").splitlines()
    if not lines or tuple(lines[0].split("\t")) != APPROVAL_COLUMNS:
        raise Refused(f"{APPROVALS.as_posix()} must have the columns {APPROVAL_COLUMNS}")
    for line in lines[1:]:
        if not line.strip() or line.startswith("#"):
            continue
        cells = line.split("\t")
        if len(cells) >= 2 and cells[1] == "*" and cells[0] in GROUPS:
            row = dict(zip(("group", "symbol", "approved_by", "date", "note"), cells))
            if not row.get("approved_by") or not row.get("date"):
                raise Refused(f"{APPROVALS.as_posix()}: the group line {cells[0]} needs who approved it and when")
            out["groups"][cells[0]] = row
            continue
        row = dict(zip(APPROVAL_COLUMNS, cells))
        if not re.fullmatch(r"0x[0-9a-f]+", row.get("release_address", "")) or not row.get("symbol") \
                or not row.get("approved_by") or not row.get("date"):
            raise Refused(f"{APPROVALS.as_posix()}: the row {line[:60]!r} needs an address, the symbol, who "
                          "approved it and when")
        out["addresses"][row["release_address"]] = row
    return out


def mark_approvals(entries: list[dict], approvals: dict) -> None:
    """Every planned clear says whether the user approved it: its address and symbol on a row, or its
    group on a group-wide row."""

    for e in entries:
        c = e.get("clear")
        if not c or not e["type"]:
            continue
        row = approvals["addresses"].get(e["address"])
        if row is not None and row["symbol"] == e["symbol"]:
            c["approved"], c["approval"] = True, f"{row['approved_by']} {row['date']}"
        elif e["group"] in approvals["groups"]:
            row = approvals["groups"][e["group"]]
            c["approved"], c["approval"] = True, f"{row['approved_by']} {row['date']} (every clear of {e['group']})"
        else:
            c["approved"] = False
            c["approval"] = (f"{NOT_APPROVED} (the approved row names {row['symbol']})" if row is not None
                             else NOT_APPROVED)


def read_placeholders(root: Path) -> frozenset[str]:
    path = root / PLACEHOLDERS
    if not path.is_file():
        return frozenset()
    lines = path.read_text(encoding="utf-8").splitlines()[1:]
    return frozenset(line.split("\t")[0] for line in lines if line.strip())


def read_layouts(root: Path) -> list[dict]:
    path = root / LAYOUTS
    if not path.is_file():
        return []
    lines = path.read_text(encoding="utf-8").replace("\r\n", "\n").splitlines()
    if not lines or tuple(lines[0].split("\t")) != LAYOUT_COLUMNS:
        raise Refused(f"{LAYOUTS.as_posix()} must have the columns {LAYOUT_COLUMNS}")
    rows = []
    for line in lines[1:]:
        if not line.strip() or line.startswith("#"):
            continue
        row = dict(zip(LAYOUT_COLUMNS, line.split("\t")))
        if row.get("verdict") not in VERDICTS:
            raise Refused(f"{LAYOUTS.as_posix()}: verdict of {row.get('class')!r} is not one of {', '.join(VERDICTS)}")
        if row["verdict"] == "changed-accepted" and (row.get("note") in (None, "", "-") or row.get("source") in ("", "-")):
            raise Refused(f"{LAYOUTS.as_posix()}: {row['class']} is changed-accepted without a note and a source "
                          "(the plate quotes the note)")
        row.setdefault("note", "-")
        rows.append(row)
    return rows


def class_path(qualified: str) -> str:
    """``zdb::CCamera`` -> ``/project/zdb/CCamera`` (the stage-2 import's categories; template
    arguments closed as the archive spells them, ``>>`` without a blank)."""

    while re.search(r">\s+>", qualified):
        qualified = re.sub(r">\s+>", ">>", qualified)
    parts, depth, cur = [], 0, ""
    for i, ch in enumerate(qualified):
        if ch == "<":
            depth += 1
        elif ch == ">":
            depth -= 1
        if depth == 0 and qualified.startswith("::", i):
            parts.append(cur)
            cur = ""
            continue
        if depth == 0 and ch == ":" and i and qualified[i - 1] == ":":
            continue
        cur += ch
    parts.append(cur)
    return "/project/" + "/".join(p for p in parts if p)


def named_globals(root: Path) -> dict[str, dict]:
    """Release address -> its ``data-label`` record row (the names the globals step laid and has not
    removed since: ``gl.superseded``)."""

    rows = names.read_record(root)
    return {k[0]: row for k, row in rows.items() if k[1] == gl.LABEL and not gl.superseded(rows, k)}


def function_rows(root: Path) -> list[dict]:
    path = root / FUNCTION_MAP
    lines = path.read_text(encoding="utf-8").splitlines()
    header = lines[0].split("\t")
    return [dict(zip(header, line.split("\t"))) for line in lines[1:]]


class Code:
    """Both executables scanned (``codefacts.Side``), with the function map's names."""

    def __init__(self, root: Path, release_image, prototype_image, fmap_rows: list[dict]):
        self.release_image, self.prototype_image = release_image, prototype_image
        self.symbol_of_release: dict[int, str] = {}
        self.release_of_proto: dict[int, int] = {}
        self.proto_of_release: dict[int, int] = {}
        rspans, pspans = set(), set()
        for row in fmap_rows:
            r = None if row["release_address"] in ("-", "") else int(row["release_address"], 16)
            p = None if row["prototype_address"] in ("-", "") else int(row["prototype_address"], 16)
            if r is not None and row["release_size"] not in ("-", "", "0"):
                rspans.add((r, int(row["release_size"])))
            if p is not None and row["prototype_size"] not in ("-", "", "0"):
                pspans.add((p, int(row["prototype_size"])))
            if r is not None and p is not None and row["class"] in ("exact", "deviating"):
                self.symbol_of_release[r] = row["prototype_symbol"]
                self.release_of_proto[p] = r
                self.proto_of_release[r] = p
        self.symbols_of_proto: dict[int, list[str]] = defaultdict(list)
        for s in sorted(prototype_image.symbols, key=lambda s: (s.address, s.name)):
            if s.kind == elfimage.STT_FUNC and s.name not in self.symbols_of_proto[s.address]:
                self.symbols_of_proto[s.address].append(s.name)
        self.rows = fmap_rows
        self.parts: dict[str, dict | None] = {}
        new_p = {a for a, ss in self.symbols_of_proto.items() if any(self.form(s) == "new" for s in ss)}
        new_r = {r for r, s in self.symbol_of_release.items() if self.form(s) == "new"}
        ctor_p = {a for a, ss in self.symbols_of_proto.items() if any(self.form(s) == "constructor" for s in ss)}
        ctor_r = {r for r, s in self.symbol_of_release.items() if self.form(s) == "constructor"}
        gp_p = next((s.address for s in prototype_image.symbols if s.name == "_gp" and s.address), None)
        self.release = codefacts.Side("release", release_image, sorted(rspans), RELEASE_GP, new_r, ctor_r)
        self.prototype = codefacts.Side("prototype", prototype_image, sorted(pspans), gp_p, new_p, ctor_p)
        self.register_r = {r for r, s in self.symbol_of_release.items() if s == "__register_global_object"}
        self.register_p = {a for a, ss in self.symbols_of_proto.items() if "__register_global_object" in ss}
        self.rspans, self.pspans = sorted(rspans), sorted(pspans)

    def scan(self) -> "Code":
        self.release.scan()
        self.prototype.scan()
        return self

    def demangled(self, symbol: str) -> dict | None:
        if symbol not in self.parts:
            try:
                structured = mw.demangle_function(symbol)
                self.parts[symbol] = mw.function_parts(structured) if structured else None
            except mw.MangleError:
                self.parts[symbol] = None
        return self.parts[symbol]

    def form(self, symbol: str) -> str | None:
        parts = self.demangled(symbol)
        if not parts:
            return None
        if parts["form"] == "operator" and parts["name"] in ("operator new", "operator new[]") and not parts["scope"]:
            return "new"
        return parts["form"] if parts["form"] in ("constructor", "destructor") else None

    def class_of(self, symbol: str) -> str | None:
        """The qualified class of a member function; an unnamed namespace is spelled as the type
        archive's categories and the RTTI names spell it (``@unnamed@hud_scorepopup_cpp@``)."""

        parts = self.demangled(symbol)
        if not parts or not parts["scope"]:
            return None
        names_ = [f"@unnamed@{node['unnamed']}@" if "unnamed" in node else text
                  for node, text in zip(parts["scope_nodes"], parts["scope"])]
        return "::".join(names_)

    def proto_symbol(self, address: int) -> str | None:
        found = self.symbols_of_proto.get(address)
        return found[0] if found else None


# --- the release type table ---------------------------------------------------------------------

class Types:
    """The release program's type table, layouts read through the bridge (cached)."""

    def __init__(self, bridge, release_types: dict, placeholders: frozenset):
        self.bridge, self.by_name, self.placeholders = bridge, release_types, placeholders
        self.paths = {p: (n, s) for n, found in release_types.items() for p, s in found}
        self.by_norm = {norm_path(p): p for p in self.paths}  # one spelling of template arguments
        self.layouts: dict[str, list | None] = {}
        self.enums: dict[str, bool] = {}

    def size(self, name: str) -> int | None:
        if name.endswith("*"):
            return 4
        array = _ARRAY.match(name)
        if array and name not in self.by_name:
            inner = self.size(array.group(1).strip())
            if inner is None:
                return None
            for n in re.findall(r"\[(\d+)\]", array.group(2)):
                inner *= int(n)
            return inner
        found = self.by_name.get(name, [])
        if len(found) == 1:
            return found[0][1]
        return SCALAR_SIZES.get(name) if name in SCALAR_SIZES else None

    def path_of(self, name: str) -> str | None:
        found = self.by_name.get(name, [])
        return found[0][0] if len(found) == 1 else None

    def layout(self, name: str) -> list | None:
        """[(offset, size, type, field)] of a structure, None when the bridge reads none."""

        if name not in self.layouts:
            text = self.bridge.get("get_struct_layout", gb.RELEASE_PROGRAM, struct_name=name)
            out = None
            if isinstance(text, str) and text.startswith("Structure: ") and \
                    text.splitlines()[0][len("Structure: "):].strip() == name:
                out = []
                for line in text.splitlines():
                    match = _COMPONENT.match(line)
                    if match:
                        out.append((int(match.group(1)), int(match.group(2)), match.group(3).strip(),
                                    match.group(4).strip()))
            self.layouts[name] = out
        return self.layouts[name]

    def is_enum(self, name: str) -> bool:
        if name not in self.enums:
            text = self.bridge.get("get_enum_values", gb.RELEASE_PROGRAM, enum_name=name)
            self.enums[name] = isinstance(text, str) and text.startswith("Enumeration:") and \
                text.splitlines()[0][len("Enumeration:"):].strip() == name
        return self.enums[name]

    def kind(self, name: str) -> str:
        """pointer | array | bitfield | scalar | enum | structure | opaque."""

        if name.endswith("*"):
            return "pointer"
        if _ARRAY.match(name):
            return "array"
        if _BITFIELD.match(name):
            return "bitfield"
        if name in SCALAR_SIZES and (self.path_of(name) in (None, "/" + name)):
            return "scalar"
        if re.fullmatch(r"undefined\d*", name):
            return "padding"
        if self.layout(name) is not None:
            return "structure"
        if self.is_enum(name):
            return "enum"
        return "opaque"

    # -- walking a type --

    def by_value(self, name: str, depth: int = 0) -> list[str]:
        """Paths of the composites a type holds by value (itself, bases, members, array elements)."""

        kind = self.kind(name)
        if depth > 16 or kind in ("pointer", "scalar", "enum", "bitfield", "padding"):
            return []
        if kind == "array":
            return self.by_value(_ARRAY.match(name).group(1).strip(), depth + 1)
        out = [self.path_of(name) or name]
        for _, _, t, _ in self.layout(name) or []:
            out += self.by_value(t, depth + 1)
        return sorted(set(out))

    def pointer_offsets(self, name: str, depth: int = 0) -> tuple[list[int] | None, str | None]:
        kind = self.kind(name)
        if depth > 16:
            return None, f"{name}: nested too deep"
        if kind == "pointer":
            return [0], None
        if kind in ("scalar", "enum", "bitfield", "padding"):
            return [], None
        if kind == "array":
            match = _ARRAY.match(name)
            counts = [int(n) for n in re.findall(r"\[(\d+)\]", match.group(2))]
            element = match.group(1).strip() + "".join(f"[{n}]" for n in counts[1:])
            inner, why = self.pointer_offsets(element, depth + 1)
            size = self.size(element)
            if inner is None:
                return None, why
            if inner and not size:
                return None, f"{element} has no known size"
            return [k * size + o for k in range(counts[0]) for o in inner], None
        if kind == "opaque":
            return None, f"the layout of {name} is not readable through the bridge"
        out = []
        for offset, _, t, _ in self.layout(name):
            inner, why = self.pointer_offsets(t, depth + 1)
            if inner is None:
                return None, f"{name}+{offset}: {why}"
            out += [offset + o for o in inner]
        return sorted(out), None

    def check_access(self, name: str, k: int, w: int, depth: int = 0) -> str | None:
        """None when an access of ``w`` bytes at ``k`` fits the type, else why not."""

        size = self.size(name)
        if size is None:
            return f"{name} has no known size"
        if k == 0 and w == size:
            return None
        if k < 0 or k + w > size:
            return f"a {w}-byte access at +{k} leaves the {size}-byte {name}"
        kind = self.kind(name)
        if depth > 16:
            return f"{name}: nested too deep"
        if kind in ("pointer", "scalar", "enum"):
            return f"a {w}-byte access at +{k} of the {size}-byte {name}"
        if kind == "padding":
            return f"a {w}-byte access at +{k} hits padding"
        if kind == "array":
            match = _ARRAY.match(name)
            counts = [int(n) for n in re.findall(r"\[(\d+)\]", match.group(2))]
            element = match.group(1).strip() + "".join(f"[{n}]" for n in counts[1:])
            e = self.size(element)
            if not e:
                return f"{element} has no known size"
            index, inner = divmod(k, e)
            if inner + w <= e:
                why = self.check_access(element, inner, w, depth + 1)
                return None if why is None else f"[{index}]: {why}"
            if self.scalar_array(element):
                return None  # a block access inside an array of scalars (a copy of characters)
            if inner == 0 and w % e == 0 and w in (8, 16):
                return None  # a block copy of whole elements
            return f"a {w}-byte access at +{k} straddles two elements of {name}"
        if kind == "opaque":
            return f"an access inside {name}, whose layout the bridge cannot read"
        comps = [c for c in self.layout(name) if c[0] < k + w and k < c[0] + max(c[1], 1)]
        bits = [c for c in comps if _BITFIELD.match(c[2])]
        if bits:
            unit = max(SCALAR_SIZES.get(_BITFIELD.match(c[2]).group(1).strip(), 1) for c in bits)
            if w <= unit and k % w == 0:
                return None  # the bitfield's storage unit, read or written whole
            return f"a {w}-byte access at +{k} over bitfields of {name}"
        if not comps:
            return f"a {w}-byte access at +{k} hits padding of {name}"
        if len(comps) > 1:
            last = comps[-1]
            if w in (8, 16) and comps[0][0] == k and last[0] + (self.size(last[2]) or 0) == k + w:
                return None  # a block copy of whole members (ld/sd, lq/sq), starting and ending on members
            return f"a {w}-byte access at +{k} straddles {comps[0][3]} and {comps[1][3]} of {name}"
        offset, _, t, field = comps[0]
        inner = self.size(t)
        if inner is None or k < offset or k + w > offset + inner:
            return f"a {w}-byte access at +{k} leaves {field} of {name}"
        why = self.check_access(t, k - offset, w, depth + 1)
        return None if why is None else f"{field}: {why}"

    def whole_members(self, name: str, k: int, w: int, depth: int = 0) -> list | None:
        """The components an access of ``w`` bytes at ``k`` covers exactly, when it is wider than one
        member: it starts at a component's first byte and ends at a component's last byte, every
        component it touches lies wholly inside it (a bitfield with its whole storage unit, the
        declared type's size, aligned), and the components leave no gap (no padding). Descends while
        the access lies inside one component. ``[(structure, offset, size, type, field)]``, else None."""

        if depth > 16:
            return None
        kind = self.kind(name)
        if kind == "array":
            match = _ARRAY.match(name)
            counts = [int(n) for n in re.findall(r"\[(\d+)\]", match.group(2))]
            element = match.group(1).strip() + "".join(f"[{n}]" for n in counts[1:])
            e = self.size(element)
            if not e:
                return None
            inner = k % e
            return self.whole_members(element, inner, w, depth + 1) if inner + w <= e else None
        if kind != "structure":
            return None
        comps = [c for c in self.layout(name) if c[0] < k + w and k < c[0] + max(c[1], 1)]
        if not comps:
            return None
        if len(comps) == 1 and comps[0][0] <= k and k + w <= comps[0][0] + comps[0][1]:
            offset, size, t, _ = comps[0]
            if offset == k and size == w:
                return None  # not wider than a member: the ordinary check decides
            return self.whole_members(t, k - offset, w, depth + 1)
        covered = k
        for offset, size, t, _ in sorted(comps):
            if offset < k or offset + size > k + w or offset > covered:
                return None  # cuts a member, or a gap (padding) before it
            bits = _BITFIELD.match(t)
            if bits:
                unit = SCALAR_SIZES.get(bits.group(1).strip())
                if not unit or offset - offset % unit < k or offset - offset % unit + unit > k + w:
                    return None  # cuts the bitfield's storage unit
            covered = max(covered, offset + size)
        if covered != k + w:
            return None
        return [(name, offset, size, t, field) for offset, size, t, field in sorted(comps)]

    def scalar_array(self, element: str) -> bool:
        kind = self.kind(element)
        if kind == "scalar":
            return True
        if kind == "array":
            match = _ARRAY.match(element)
            counts = re.findall(r"\[(\d+)\]", match.group(2))
            return self.scalar_array(match.group(1).strip() + "".join(f"[{n}]" for n in counts[1:]))
        return False

    def check_bits(self, debug, name: str, k: int, w: int, bits: int, depth: int = 0) -> str | None:
        """None when a read-modify-write of the ``w``-byte unit at ``k`` writes whole bitfields of the
        structure holding it, by the debug data's record (``get_struct_layout`` prints no bit offsets);
        a mask on a unit without bitfields is a plain member's (``flags |= 1``)."""

        kind = self.kind(name)
        if depth > 16:
            return None
        if kind == "array":
            match = _ARRAY.match(name)
            counts = [int(n) for n in re.findall(r"\[(\d+)\]", match.group(2))]
            element = match.group(1).strip() + "".join(f"[{n}]" for n in counts[1:])
            e = self.size(element)
            return self.check_bits(debug, element, k % e, w, bits, depth + 1) if e else None
        if kind != "structure":
            return None
        comps = [c for c in self.layout(name) if c[0] < k + w and k < c[0] + max(c[1], 1)]
        if any(_BITFIELD.match(c[2]) for c in comps):
            raw = re.sub(r"@[0-9a-f]+$", "", name).split("<")[0]
            die = class_die(debug, raw)
            if die is None:
                return f"bits {bits:#x} at +{k}: the bit layout of {name} is not in the debug data"
            why = dwarf1.bits_fit(dwarf1.bitfields(debug, die), k, w, bits)
            return f"bits {bits:#x} written at +{k}: {why}" if why else None
        if len(comps) == 1 and comps[0][0] <= k and k + w <= comps[0][0] + comps[0][1]:
            return self.check_bits(debug, comps[0][2], k - comps[0][0], w, bits, depth + 1)
        return None

    # -- resolving a debug type ------------------------------------------------------------------

    def resolve(self, debug, kind: dict, depth: int = 0) -> dict:
        """``{"name", "path", "size", "builds"}`` or ``{"why"}`` for a ``dwarf1`` type description."""

        k = kind["kind"]
        if depth > 12:
            return {"why": "the debug type nests too deep"}
        if k == "fundamental":
            name = kind["name"]
            if name == "uint128":
                return {"why": "a 128-bit integer: the plugin resolves the name uint16 as a 2-byte ushort"}
            found = [p for p, s in self.by_name.get(name, []) if p == "/" + name and s == kind["size"]]
            if not found:
                return {"why": f"the release has no built-in /{name} of {kind['size']} bytes"}
            return {"name": name, "path": "/" + name, "size": kind["size"], "builds": None}
        if k == "pointer":
            to = kind["to"]
            if to["kind"] == "void":
                return {"name": "void *", "path": "/void *", "size": 4, "builds": None if "/void *" in self.paths else "pointer"}
            if to["kind"] in ("function", "member-pointer"):
                return {"why": f"a pointer to a {to['kind'].replace('-', ' ')}: the debug data's subroutine type has "
                               "no name in the release table"}
            inner = self.resolve(debug, to, depth + 1)
            if "why" in inner:
                return {"why": f"pointer to: {inner['why']}"}
            if inner["path"] in self.placeholders:
                return {"why": f"a pointer to the placeholder type {inner['path']}"}
            name = inner["name"] + " *"
            path = inner["path"].rsplit("/", 1)[0] + "/" + name
            return {"name": name, "path": path, "size": 4, "builds": None if path in self.paths else "pointer",
                    "inner": inner}
        if k == "array":
            counts = kind["counts"]
            if any(n <= 0 for n in counts):
                return {"why": "a zero-length array in the debug data"}
            inner = self.resolve(debug, kind["element"], depth + 1)
            if "why" in inner:
                return {"why": f"array element: {inner['why']}"}
            # Ghidra names an array of arrays outer dimension first (DataTypeUtilities.getArrayDimensions):
            # int[17] of int[3] is int[17][3]
            base = inner.get("base", inner["name"])
            dims = list(counts) + inner.get("dims", [])
            name = base + "".join(f"[{n}]" for n in dims)
            path = inner["path"].rsplit("/", 1)[0] + "/" + name
            size = inner["size"]
            for n in counts:
                size *= n
            out = {"name": name, "path": path, "size": size, "base": base, "dims": dims, "inner": inner}
            if path in self.paths:
                if self.paths[path][1] != size:
                    return {"why": f"{path} has {self.paths[path][1]} bytes in the release, the record {size}"}
                return dict(out, builds=None)
            if len(dims) > 1:
                return {"why": f"{name}: an array of arrays the plugin cannot build (it reads one dimension) and the "
                               "table does not hold"}
            return dict(out, builds="array")
        if k in ("composite", "enum"):
            return self.resolve_named(debug, kind)
        return {"why": f"a {k} type in the debug data" + (f" ({kind['why']})" if kind.get("why") else "")}

    def resolve_named(self, debug, kind: dict) -> dict:
        raw, size = kind.get("name"), kind.get("size")
        if not raw or raw.startswith("@"):
            return {"why": f"an anonymous {kind.get('tag', 'type')} of the debug data ({raw or 'no name'})"}
        if not size:
            return {"why": f"{raw}: the debug data has a declaration only (no size)"}
        # Metrowerks names a template without its arguments; the archive spells them, or adds @<hash>
        # where DWARF repeated a name
        names_ = sorted(n for n in self.by_name if n == raw or (n.startswith((raw + "@", raw + "<")) and "@" not in raw)
                        and not n.endswith(("*", "]")))
        candidates = [(n, p, s) for n in names_ for p, s in self.by_name[n]]
        sized = [c for c in candidates if c[2] == size and c[1] not in self.placeholders]
        if not sized:
            if any(c[1] in self.placeholders for c in candidates):
                return {"why": f"{raw} is a placeholder type in the release ({PLACEHOLDERS.as_posix()})"}
            if candidates:
                return {"why": f"{raw}: release types of that name have {sorted({c[2] for c in candidates})} bytes, "
                               f"the debug data {size}"}
            return {"why": f"the release table has no type {raw}"}
        if kind["kind"] == "enum":
            fits = [c for c in sized if self.is_enum(c[0])]
            if len(fits) != 1:
                return {"why": f"{len(fits)} release enums named {raw} of {size} bytes"}
            n, p, s = fits[0]
            return {"name": n, "path": p, "size": s, "builds": None}
        fits, why = [], {}
        for n, p, s in sized:
            reason = self.compare_layout(debug, kind["die"], n)
            if reason is None:
                fits.append((n, p, s))
            else:
                why[p] = reason
        if len(fits) != 1:
            if not fits:
                first = sorted(why.items())[0]
                return {"why": f"{first[0]} does not match the debug data's members: {first[1]}"}
            return {"why": f"{len(fits)} release types named {raw} match the debug data"}
        n, p, s = fits[0]
        return {"name": n, "path": p, "size": s, "builds": None}

    def plugin_check(self, found: dict) -> str | None:
        """None when ``apply_data_type`` with ``found['name']`` gets exactly ``found['path']``
        (``ServiceUtils.resolveDataType``): a table type by its name; a type the table lacks only as
        ``T[n]`` or ``T *`` built on a ``T`` that resolves to its own path."""

        name, path = found["name"], found["path"]
        if path in self.paths:
            return gl.resolves_to(name, path, self.by_name)
        same = sorted(p for n, hits in self.by_name.items() if n.lower() == name.lower() for p, _ in hits)
        if same:
            return f"the table holds {same[0]}, which the plugin takes for {name}"
        inner = found.get("inner")
        if inner is None:
            return f"{path} is not in the table and is no array or pointer the plugin builds"
        if not (name == inner["name"] + " *" or (name.startswith(inner["name"] + "[") and name.count("[") == 1)):
            return f"the plugin would build {name} on another base than {inner['name']}"
        return self.plugin_check(inner)

    def adds(self, found: dict) -> list[str]:
        """The paths ``createData`` adds to the table (``DataTypeManagerDB.resolve``): arrays and pointers
        the table lacks, never a composite (their bases are the table's)."""

        out, at = [], found
        while at is not None and at["path"] not in self.paths:
            out.append(at["path"])
            at = at.get("inner")
        return sorted(out)

    def compare_layout(self, debug, die: int, name: str) -> str | None:
        comps = self.layout(name)
        if comps is None:
            return "not a structure the bridge can read (a union?)"
        dl = debug.layout(die)
        if not dl["members"] and not dl["bases"]:
            return "the debug data lists no member"
        if not comps:
            return "empty in the release"
        by_field = defaultdict(list)
        for offset, _, t, field in comps:
            by_field[field].append((offset, t))
        for member, offset, _, bits in dl["members"]:
            if not member:
                continue
            here = by_field.get(member, [])
            if not here:
                return f"no component {member}"
            if not bits and offset is not None and all(o != offset for o, _ in here):
                return f"{member} at +{[o for o, _ in here][0]}, the debug data +{offset}"
        for base, offset in dl["bases"]:
            base_name = base.get("name") or ""
            base_size = base.get("size") or 0
            hit = [c for c in comps if c[0] == offset and c[3].startswith("super_")
                   and (c[2] == base_name or c[2].startswith((base_name + "@", base_name + "<")))]
            if not hit and base_size > 1:
                return f"no base {base_name} at +{offset}"
        return None


# --- the changed layouts ------------------------------------------------------------------------

def derive_layouts(code: Code, data_rows: list[dict], debug, variables: dict) -> list[dict]:
    """Classes whose layout the release changed, from evidence the code and the data map give."""

    found: dict[str, list] = defaultdict(list)
    # vtables, paired by RTTI name: slots compared one by one, and the this-offsets of secondary tables
    pt, rt, _ = vtable_pairs(code, data_rows)
    for name, text in vtable_evidence(code, data_rows):
        found[name].append(("vtable", "proven", text))
    by_name_p, by_name_r = defaultdict(set), defaultdict(set)
    for t in pt.values():
        by_name_p[t.name].add(t.offset)
    for t in rt.values():
        by_name_r[t.name].add(t.offset)
    for name in sorted(set(by_name_p) & set(by_name_r)):
        if by_name_p[name] != by_name_r[name]:
            found[name].append(("object", "proven", f"secondary vtables at this-offsets {sorted(by_name_p[name])} in "
                                                    f"the prototype, {sorted(by_name_r[name])} in the release (a base moved)"))
    qualified = defaultdict(set)  # last name -> the qualified classes the mangled symbols give
    for symbols in code.symbols_of_proto.values():
        for symbol in symbols:
            cls = code.class_of(symbol)
            if cls:
                qualified[cls.split("::")[-1].split("<")[0]].add(cls)
    shifts = defaultdict(list)  # (class, from, shift) -> the functions that show it
    # member functions of deviating pairs: what they do through this and through pointer members
    for row in code.rows:
        if row["class"] != "deviating" or row["release_address"] in ("-", "") or row["prototype_address"] in ("-", ""):
            continue
        symbol = row["prototype_symbol"]
        form = code.form(symbol)
        cls = code.class_of(symbol)
        if not cls or code.demangled(symbol) is None:
            continue
        p, r = int(row["prototype_address"], 16), int(row["release_address"], 16)
        ps = codefacts.this_accesses(code.prototype, p, int(row["prototype_size"]))
        rs = codefacts.this_accesses(code.release, r, int(row["release_size"]))
        pa = set(map(tuple, ps["accesses"]))
        ra = set(map(tuple, rs["accesses"]))
        where = f"{symbol} ({hx(p)} / {hx(r)})"
        die = class_die(debug, cls)
        # bit masks: the release must write whole bitfields of the debug data's class
        fields = dwarf1.bitfields(debug, die) if die is not None else []
        for m in rs["masks"]:
            if m[0] == "this" and fields:
                why = dwarf1.bits_fit(fields, m[1], m[2], m[3])
                if why:
                    found[cls].append(("object", "proven", f"{where}: the release writes bits {m[3]:#x} of the "
                                                           f"{m[2]}-byte unit at +{m[1]}; {why}"))
        if form in ("constructor", "destructor") and set(ps["masks"]) != set(rs["masks"]):
            found[cls].append(("object", "likely", f"{where}: bit masks written through this, prototype "
                                                   f"{mask_text(set(ps['masks']) - set(rs['masks']))}, release "
                                                   f"{mask_text(set(rs['masks']) - set(ps['masks']))}"))
        # accesses that move by one constant from some offset on (a member inserted or widened)
        # only for a class the debug data records (a scope that is a namespace has no record)
        moved = shifted(pa, ra) if die is not None else None
        if moved:
            shifts[(cls, moved[0], moved[1])].append(where)
        pvia, rvia = defaultdict(set), defaultdict(set)
        for k, kind, off, w in ps["via"]:
            pvia[k].add((kind, off, w))
        for k, kind, off, w in rs["via"]:
            rvia[k].add((kind, off, w))
        for k in sorted(pvia):
            k_rel = k + moved[1] if moved and k >= moved[0] else k
            if k_rel not in rvia:
                continue
            inner = shifted(pvia[k], rvia[k_rel])
            pointee = member_pointee(debug, die, k) if die is not None else None
            if inner and pointee:
                names_ = qualified.get(pointee, set())
                target = next(iter(names_)) if len(names_) == 1 else pointee
                shifts[(target, inner[0], inner[1])].append(f"{where} through the pointer member at +{k}")
        if form not in ("constructor", "destructor"):
            continue
        # calls that receive this plus an offset: only those that place a subobject (a base or member
        # constructor or destructor, an array of members) say something about the layout
        pc = {(s, o) for t, o in ps["calls"] if subobject_call(code, s := code.proto_symbol(t) or "")}
        rc = {(s, o) for t, o in rs["calls"] if subobject_call(code, s := code.symbol_of_release.get(t) or "")}
        if pa == ra and pc == rc:
            continue
        only_p, only_r = sorted(pa - ra) + sorted(pc - rc), sorted(ra - pa) + sorted(rc - pc)
        size = class_size(debug, cls)
        past = sorted((x for x in ra - pa if size and x[1] + x[2] > size), key=lambda x: (x[1], x))  # the first, every run
        found[cls].append(("object", "proven" if past else "likely",
                           f"{form} {symbol} ({hx(p)} / {hx(r)}): through this, prototype only "
                           f"{short(only_p)}, release only {short(only_r)}"
                           + (f"; the release reaches +{past[0][1]} past the {size}-byte prototype class" if past else "")))
    # allocation sizes passed to operator new for a constructor, site by site in paired functions: an
    # inlined constructor calls its first member's constructor on the new block, so a prototype site
    # counts only where its size is the class's own size in the debug data
    sites = {"prototype": defaultdict(lambda: defaultdict(set)), "release": defaultdict(lambda: defaultdict(set))}
    for side, symbol_of, label in ((code.prototype, code.proto_symbol, "prototype"),
                                   (code.release, code.symbol_of_release.get, "release")):
        for call in side.calls:
            arg = call["args"][0]
            if not arg or arg[0] != "new":
                continue
            symbol = symbol_of(call["target"])
            if symbol and code.form(symbol) == "constructor":
                sites[label][call["function"]][code.class_of(symbol)].add(arg[1])
    for p_fn, by_class in sorted(sites["prototype"].items()):
        r_fn = code.release_of_proto.get(p_fn)
        if r_fn is None:
            continue
        for cls, p_sizes in sorted(by_class.items()):
            r_sizes = sites["release"].get(r_fn, {}).get(cls)
            size = class_size(debug, cls)
            if r_sizes and size and p_sizes == {size} and len(r_sizes) == 1 and r_sizes != p_sizes:
                found[cls].append(("object", "proven", f"operator new gets {size} bytes (the class's size) before "
                                                       f"the constructor at {hx(p_fn)} in the prototype, "
                                                       f"{next(iter(r_sizes))} at {hx(r_fn)} in the release"))
    # one method shows a shift: likely; two independent methods with the same start and shift: proven
    for (cls, start, by), where in sorted(shifts.items()):
        sure = "proven" if len(set(where)) >= 2 else "likely"
        found[cls].append(("object", sure, f"accesses from +{start} on are {by:+d} bytes further in the release "
                                           f"in {len(set(where))} paired methods: {'; '.join(sorted(set(where))[:3])}"))
    # the data map: a paired object whose fields the release reaches at other offsets (a pair the
    # check withholds or contradicts is no evidence); its class from the debug record, qualified by
    # the prototype's mangled member functions where one class has that last name
    for row in data_rows:
        if "offset-changed" not in row["flag_set"] or "contradicted" in row["flag_set"] or row["withhold"] != "-" \
                or not gl.committed(row):
            continue
        for v in variables.get(int(row["prototype_address"], 16), []):
            t = v["type"]
            while t["kind"] == "array":
                t = t["element"]
            if t["kind"] == "composite" and t.get("name") and not t["name"].startswith("@"):
                names_ = qualified.get(t["name"], set())
                cls = next(iter(names_)) if len(names_) == 1 else t["name"]
                found[cls].append(("object", "likely", f"data map: {row['prototype_symbol']} "
                                                       f"({row['prototype_address']}) is offset-changed"))
                break
    out = []
    for cls in sorted(found):
        seen = []
        for kind, sure, text in found[cls]:
            if (kind, sure, text) not in seen:
                seen.append((kind, sure, text))
        # the row's kind: object when any evidence moves a member; its sureness that kind's best
        kind = "object" if any(k == "object" for k, _, _ in seen) else "vtable"
        sure = "proven" if any(s == "proven" for k, s, _ in seen if k == kind) else "likely"
        out.append({"class": cls, "verdict": "changed", "kind": kind, "sureness": sure,
                    "evidence": "; ".join(t for _, _, t in seen), "source": "derived"})
    return out


# --- vtables, slot by slot ----------------------------------------------------------------------
#
# One reader for both executables: ``rttinames.find_tables`` (a table is a word pointing at a
# counted RTTI record, its this-offset, and a run of function starts with pure virtuals, 0, inside;
# the run stops before an address code takes). Its run cannot read trailing pure virtuals, so each
# side's table is then given its full extent: the prototype's up to the next table of its group or
# the end of its ``__vt__`` symbol (zero words included); the release's run plus the zero words
# that follow it up to the next object (another table, an RTTI record, an address code takes, a
# start of the data map), of which only those the prototype also has as pure virtuals at the
# paired place count (a zero there may be padding: the vtables of both executables start 16-aligned).
# The two slot lists are then aligned through the function map; a slot count differs only by a
# slot inserted or removed (``vtables.find_tables`` read the prototype by its symbol, secondary
# tables included, and stopped the release at two zero words: the defect of 2026-11-28).

MAX_TRAILING_ZEROS = 16


def vtable_pairs(code: Code, data_rows: list[dict]) -> tuple[dict, dict, list]:
    """Both sides' tables (``rttinames.Table``, with ``extent`` and ``room`` set) and their pairs,
    read once per ``code``."""

    if getattr(code, "vtable_cache", None) is not None:
        return code.vtable_cache
    pro, rel = code.prototype_image, code.release_image
    gp_p = next((s.address for s in pro.symbols if s.name == "_gp" and s.address), None)
    sides = {role: rttinames.Side(image, rttinames.Spans(spans), gp) for role, image, spans, gp in
             (("prototype", pro, code.pspans, gp_p), ("release", rel, code.rspans, RELEASE_GP))}
    symbols = sorted((s.address, s.address + s.size) for s in pro.symbols if s.name.startswith("__vt__") and s.size)
    starts = {int(r["release_address"], 16) for r in data_rows if r.get("release_address") not in (None, "-", "")}
    for role, side in sides.items():
        image = side.image
        at = sorted(side.tables)
        boundaries = set(at) | set(side.records) | set(side.code)
        if role == "release":
            boundaries |= starts
        for k, address in enumerate(at):
            t = side.tables[address]
            following = at[k + 1] if k + 1 < len(at) else image.end
            if role == "prototype":
                i = bisect.bisect_right(symbols, (address, float("inf"))) - 1
                if i >= 0 and symbols[i][0] <= address < symbols[i][1]:
                    end = min(following, symbols[i][1])
                    t.extent = [image.word(a) for a in range(address + 8, end, 4)] if end >= t.end else list(t.slots)
                    t.room = 0
                    continue
            t.extent, t.room = list(t.slots), trailing_zeros(image, t.end, boundaries, following)
    pt, rt = sides["prototype"].tables, sides["release"].tables
    code.vtable_cache = (pt, rt, vtables.pair_tables(pt, rt))
    return code.vtable_cache


def vtable_evidence(code: Code, data_rows: list[dict]) -> list[tuple[str, str]]:
    """(class, evidence) for every paired table whose slots the release inserted or removed."""

    out = []
    for p, r in vtable_pairs(code, data_rows)[2]:
        cmp = compare_slots(code, p, r)
        if cmp["inserted"] or cmp["removed"]:
            which = "primary vtable" if p.offset == 0 and r.offset == 0 else f"secondary vtable (this {p.offset})"
            out.append((p.name, f"{which} {cmp['prototype']} slots at {hx(p.address)} in the prototype, "
                                f"{cmp['release']} at {hx(r.address)} in the release: {short_edits(cmp['texts'])}"))
    return out


def trailing_zeros(image, start: int, boundaries: set, following: int) -> int:
    """Zero words from ``start`` up to the next object (a boundary, the next table, a non-zero word)."""

    n = 0
    while n < MAX_TRAILING_ZEROS:
        a = start + 4 * n
        if a >= following or a + 4 > image.end or a in boundaries or image.word(a) != 0:
            break
        n += 1
    return n


def slot_token(value: int, mapping: dict | None):
    """A slot as compared: a pure virtual, a function the map pairs (by its release address), or a
    function of one side only."""

    if value == 0:
        return ("pure",)
    if mapping is None:
        return ("fn", value)
    return ("fn", mapping[value]) if value in mapping else ("only", value)


def align_slots(p_tokens: list, r_tokens: list) -> list[tuple]:
    """Edit operations ``(op, prototype index, release index)``, op in equal / now / inserted /
    removed, from a longest common subsequence of the two lists (ties: the earliest match)."""

    n, m = len(p_tokens), len(r_tokens)
    best = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            best[i][j] = best[i + 1][j + 1] + 1 if p_tokens[i] == r_tokens[j] else max(best[i + 1][j], best[i][j + 1])
    out, i, j = [], 0, 0
    pending_p, pending_r = [], []

    def flush():
        for a, b in zip(pending_p, pending_r):
            out.append(("now", a, b))
        out.extend(("removed", a, None) for a in pending_p[len(pending_r):])
        out.extend(("inserted", None, b) for b in pending_r[len(pending_p):])
        pending_p.clear()
        pending_r.clear()

    while i < n or j < m:
        if i < n and j < m and p_tokens[i] == r_tokens[j] and best[i][j] == best[i + 1][j + 1] + 1:
            flush()
            out.append(("equal", i, j))
            i, j = i + 1, j + 1
        elif j < m and (i == n or best[i][j + 1] >= best[i + 1][j]):
            pending_r.append(j)
            j += 1
        else:
            pending_p.append(i)
            i += 1
    flush()
    return out


def compare_tables(p_extent: list, r_extent: list, r_room: int, mapping: dict | None) -> dict:
    """The prototype's slots beside the release's: ``r_room`` zero words after the release's run may
    be pure virtuals; as many count as make the release agree best with the prototype (none where
    the prototype has no pure virtual there). Returns the counts and the edits."""

    p_tokens = [slot_token(v, mapping) for v in p_extent]
    best = None
    for extra in range(r_room + 1):
        r_slots = list(r_extent) + [0] * extra
        edits = align_slots(p_tokens, [slot_token(v, None) for v in r_slots])
        cost = sum(1 for e in edits if e[0] != "equal")
        if best is None or cost < best[0]:
            best = (cost, r_slots, edits)
    _, r_slots, edits = best
    return {"prototype": len(p_extent), "release": len(r_slots), "edits": edits,
            "p_slots": list(p_extent), "r_slots": r_slots,
            "inserted": sum(1 for e in edits if e[0] == "inserted"),
            "removed": sum(1 for e in edits if e[0] == "removed")}


def compare_slots(code: Code, p, r) -> dict:
    """``compare_tables`` for a paired table, with its edits as text: the release offset of an
    inserted or replaced slot, the prototype offset of a removed one; inserted and removed first."""

    cmp = compare_tables(p.extent, r.extent, r.room, code.release_of_proto)
    moved, now = [], []
    for op, i, j in cmp["edits"]:
        pn = slot_name(code, cmp["p_slots"][i], "prototype") if i is not None else None
        rn = slot_name(code, cmp["r_slots"][j], "release") if j is not None else None
        if op == "inserted":
            moved.append(f"+{8 + 4 * j:#x} {rn} inserted")
        elif op == "removed":
            moved.append(f"+{8 + 4 * i:#x} {pn} removed")
        elif op == "now":
            now.append(f"+{8 + 4 * j:#x} {pn} now {rn}")
    cmp["texts"] = moved + now
    return cmp


def slot_name(code: Code, value: int, side: str) -> str:
    if value == 0:
        return "a pure virtual (0)"
    if side == "release":
        symbol = code.symbol_of_release.get(value)
        return symbol or f"FUN_{value:08x}"
    return code.proto_symbol(value) or hx(value)


def short_edits(edits, limit=6) -> str:
    return "; ".join(edits[:limit]) + (f" (+{len(edits) - limit} more)" if len(edits) > limit else "")


def shifted(p: set, r: set) -> tuple[int, int] | None:
    """(start, shift) when the release accesses are the prototype's with every access from ``start``
    on moved by one constant ``shift`` (not 0), else None. Accesses are (kind, offset, width)."""

    if not p or not r or p == r:
        return None
    for start in sorted({x[1] for x in p}):
        low = {x for x in p if x[1] < start}
        high = {x for x in p if x[1] >= start}
        rest = r - low
        if not low <= r or not rest:
            continue
        by = min(x[1] for x in rest) - start
        if by and {(k, o + by, w) for k, o, w in high} == rest:
            return start, by
    return None


def mask_text(masks) -> str:
    return ", ".join(f"+{m[1]}:{m[3]:#x}" if m[0] == "this" else f"+{m[1]}->+{m[2]}:{m[4]:#x}"
                     for m in sorted(masks)[:4]) or "nothing"


def class_die(debug, qualified: str) -> int | None:
    """A complete composite record of the class (its last name, the size all records agree on)."""

    if not hasattr(debug, "composite_dies"):
        dies = defaultdict(list)
        for o in debug.offsets:
            e = debug.table[o]
            if e["tag"] in dwarf1.COMPOSITES and e["attributes"].get(dwarf1.AT_BYTE_SIZE) and debug.children.get(o):
                dies[e["attributes"].get(dwarf1.AT_NAME)].append(o)
        debug.composite_dies = dies
    size = class_size(debug, qualified)
    last = qualified.split("::")[-1].split("<")[0]
    found = [o for o in debug.composite_dies.get(last, []) if debug.table[o]["attributes"][dwarf1.AT_BYTE_SIZE] == size]
    return found[0] if size and found else None


def member_pointee(debug, die: int, offset: int) -> str | None:
    """The class a pointer member at ``offset`` points to, by the debug data's record."""

    for name, at, kind, bits in debug.layout(die)["members"]:
        if at == offset and not bits and kind["kind"] == "pointer" and kind["to"].get("kind") == "composite":
            pointee = kind["to"].get("name")
            return pointee if pointee and not pointee.startswith("@") else None
    return None


def subobject_call(code: Code, symbol: str) -> bool:
    return bool(symbol) and (code.form(symbol) in ("constructor", "destructor")
                             or symbol in ("__destroy_arr", "__construct_array", "__construct_new_array"))


def short(items, limit=4) -> str:
    text = ", ".join("+%d:%s%d" % (x[1], x[0][0], x[2]) if len(x) == 3 else f"{x[0]}@+{x[1]}" for x in items[:limit])
    return (text or "nothing") + (f" (+{len(items) - limit} more)" if len(items) > limit else "")


def class_size(debug, qualified: str) -> int | None:
    """The byte size the debug data gives every composite of that (last) name, if they agree."""

    if not hasattr(debug, "composite_sizes"):
        sizes = defaultdict(set)
        for e in debug.table.values():
            if e["tag"] in dwarf1.COMPOSITES and e["attributes"].get(dwarf1.AT_BYTE_SIZE):
                sizes[e["attributes"].get(dwarf1.AT_NAME)].add(e["attributes"][dwarf1.AT_BYTE_SIZE])
        debug.composite_sizes = sizes
    last = qualified.split("::")[-1]
    last = last.split("<")[0] if "<" in last else last
    found = debug.composite_sizes.get(last, set())
    return next(iter(found)) if len(found) == 1 else None


def changed_set(derived: list[dict], tracked: list[dict]) -> dict[str, dict]:
    """Path -> the row that withholds it: tracked ``changed`` rows and derived rows the file does not
    mark ``unchanged``."""

    out = {}
    kept = {norm_path(class_path(r["class"])) for r in tracked if r["verdict"] in ("unchanged", "changed-accepted")}
    for row in derived:
        path = norm_path(class_path(row["class"]))
        if path not in kept:
            out[path] = row
    for row in tracked:
        if row["verdict"] == "changed":
            out[norm_path(class_path(row["class"]))] = row
    return out


def accepted_set(tracked: list[dict]) -> dict[str, dict]:
    """Path -> a ``changed-accepted`` row: the type is laid with the row's note on the plate."""

    return {norm_path(class_path(r["class"])): r for r in tracked if r["verdict"] == "changed-accepted"}


_SLOTS = re.compile(r"primary vtable (\d+) slots at \S+ in the prototype, (\d+) at \S+ in the release")


def vtable_slots(row: dict) -> tuple[int, int] | None:
    """(release, prototype) slot counts of a vtable row's evidence."""

    match = _SLOTS.search(row.get("evidence", ""))
    return (int(match.group(2)), int(match.group(1))) if match else None


def norm_path(path: str) -> str:
    """A type path or class name as one spelling: ``const T`` as ``T const``, no blanks (the demangler
    writes ``std::__list_imp<const void *, std::allocator<const void *> >``, the archive
    ``__list_imp<void const*, std::allocator<void const*>>``)."""

    text = re.sub(r"\bconst\s+((?:[A-Za-z_]\w*::)*[A-Za-z_]\w*)", r"\1 const", path)
    return re.sub(r"\s+", "", text)


def layouts_tsv(rows: list[dict]) -> str:
    return "\t".join(LAYOUT_COLUMNS) + "\n" + "".join(
        "\t".join(str(r.get(c, "-")).replace("\t", " ") for c in LAYOUT_COLUMNS) + "\n" for r in rows)


# --- the plan ----------------------------------------------------------------------------------

def load_debug(root: Path):
    debug = dwarf1.Debug.load(root / PROTOTYPE_ELF)
    by_address: dict[int, list[dict]] = defaultdict(list)
    for v in dwarf1.variables(debug):
        by_address[v["address"]].append(v)
    return debug, dict(by_address)


def symbol_matches(record: dict, symbol: str) -> bool:
    """The record names the pair's ELF symbol: its name, its mangled name, or ``name$N`` (a static)."""

    if symbol in (record["name"], record["mangled"]):
        return True
    return bool(record["name"]) and re.fullmatch(re.escape(record["name"]) + r"\$\d+", symbol or "") is not None


def flag_proof(code: Code, r: int, p: int) -> tuple[bool, str]:
    """Is every store to the byte, in both executables, a 0 or a 1 (a proven flag)?"""

    seen = Counter()
    for side, address in ((code.release, r), (code.prototype, p)):
        for a in side.accesses.get(address, ()):
            if a["kind"] != "store":
                continue
            seen[side.role] += 1
            if a["width"] != 1 or not a["value"] or a["value"][0] != "const" or a["value"][1] not in (0, 1):
                return False, f"a store at {hx(a['at'])} ({side.role}) is not a 0 or 1 byte"
    text = " and ".join(f"{n} in the {role}" for role, n in sorted(seen.items(), key=lambda x: x[0] != "release"))
    return (True, f"stores of 0 or 1: {text}") if seen else (False, "no store to read")


def class_bases(code: Code) -> dict[str, frozenset]:
    """Class -> every base its RTTI records list (both executables, closed over bases of bases)."""

    direct = defaultdict(set)
    for table in list(code.prototype_tables.values()) + list(code.release_tables.values()):
        if table.offset == 0:
            direct[table.name].update(table.bases)
    out = {}
    for name in direct:
        seen, todo = set(), list(direct[name])
        while todo:
            b = todo.pop()
            if b not in seen and b != name:
                seen.add(b)
                todo.extend(direct.get(b, ()))
        out[name] = frozenset(seen)
    return out


def code_evidence(code: Code, r: int, p: int) -> dict:
    """The classes release and prototype code name for the object at r / p."""

    out = {"release": [], "prototype": []}
    rtables = code.release_tables
    ptables = code.prototype_tables
    for side, address, symbol_of, tables, key in (
            (code.release, r, code.symbol_of_release.get, rtables, "release"),
            (code.prototype, p, code.proto_symbol, ptables, "prototype")):
        register = code.register_r if key == "release" else code.register_p
        for call in side.calls:
            a0 = call["args"][0]
            if a0 != ("addr", address):
                continue
            if call["target"] in register:
                dtor = call["args"][1]
                symbol = symbol_of(dtor[1]) if dtor and dtor[0] == "addr" else None
                if symbol and code.form(symbol) == "destructor":
                    out[key].append({"kind": "registration", "at": hx(call["at"]), "class": code.class_of(symbol),
                                     "via": symbol})
                else:
                    out[key].append({"kind": "registration", "at": hx(call["at"]), "class": None,
                                     "via": hx(dtor[1]) if dtor else "unknown destructor"})
                continue
            symbol = symbol_of(call["target"])
            if symbol and code.form(symbol) == "constructor":
                out[key].append({"kind": "constructor", "at": hx(call["at"]), "class": code.class_of(symbol), "via": symbol})
        for a in side.accesses.get(address, ()):
            value = a["value"]
            if a["kind"] == "store" and a["width"] == 4 and value and value[0] == "addr":
                table = tables.get(value[1]) or tables.get(value[1] - 8)
                if table is not None and table.offset == 0:
                    out[key].append({"kind": "vtable", "at": hx(a["at"]), "class": table.name, "via": hx(table.address)})
    return out


def build_plan(root: Path, bridge, module: str | None, release_image=None, prototype_image=None, code=None,
               debug=None, progress=None, globals_plan: Path | None = GLOBALS_PLAN) -> dict:
    """``debug``: (``dwarf1.Debug``, variables by address) instead of the prototype ELF's (tests);
    ``globals_plan``: the globals step's plan whose step C decisions the clear list reuses (None: none)."""

    say = progress or (lambda message: None)
    rows, map_sha = gl.load_data_map(root)
    fmap_rows = function_rows(root)
    fmap_sha = text_sha(root / FUNCTION_MAP)
    release_image = release_image or elfimage.load(root / names.RELEASE_ELF, "release")
    prototype_image = prototype_image or elfimage.load(root / PROTOTYPE_ELF, "prototype")
    say("reading the debug data and scanning both executables")
    debug, variables = debug or load_debug(root)
    if code is None:
        code = Code(root, release_image, prototype_image, fmap_rows).scan()
    psizes = {s.address: s.size for s in prototype_image.symbols if s.name.startswith("__vt__")}
    code.prototype_tables = vtables.find_tables(prototype_image, {a for a, _ in code.pspans}, psizes)
    code.release_tables = vtables.find_tables(release_image, {a for a, _ in code.rspans})
    code.bases = class_bases(code)
    derived = derive_layouts(code, rows, debug, variables)
    tracked = read_layouts(root)
    changed = changed_set(derived, tracked)
    accepted = accepted_set(tracked)
    say("reading the release program")
    segments = gl.read_segments(bridge, gb.RELEASE_PROGRAM)
    rel_data = gl.DataIndex(gl.read_data(bridge, gb.RELEASE_PROGRAM))
    rel_labels = gl.read_labels(bridge, gb.RELEASE_PROGRAM)
    rel_types = sg.type_table(bridge, gb.RELEASE_PROGRAM)
    types = Types(bridge, rel_types, read_placeholders(root))
    named = named_globals(root)
    annotations = protofacts.data_annotations(root)
    record = names.read_record(root)
    added_refs = sorted(int(m.group(1), 16) for (a, kind), row in record.items() if kind == "reference"
                        and (m := re.match(r"to (0x[0-9a-f]+)", row["value"])))
    # every release start the data map knows (paired, new, unsure): the next object begins there
    committed_starts = sorted({int(r["release_address"], 16) for r in rows if r["release_address"] not in ("-", "")})
    chosen = [r for r in gl.select(rows, module) if r["release_address"] in named]
    by_release = defaultdict(list)
    for r in rows:
        if r["release_address"] not in ("-", ""):
            by_release[r["release_address"]].append(r)
    lane_typed = {k[0] for k in record if k[1] in LANE_TYPES}
    ctx = {"root": root, "accepted": accepted, "vtables": {}, "this": {}, "sources": {}, "code": code,
           "methods": methods_by_class(code), "allocations": allocation_sizes(code), "lane_typed": lane_typed,
           "added_refs": added_refs}
    entries, counts = [], Counter()
    say(f"{len(chosen)} named globals in the selection")
    states = gl.parallel(bridge, sorted({int(r["release_address"], 16) for r in chosen}),
                         lambda c, a: gl.audit(c, gb.RELEASE_PROGRAM, a))
    for row in chosen:
        r = int(row["release_address"], 16)
        here = rel_data.containing(r)
        # an item that starts there and is not analysis data without information counts as typed
        if here is not None and not (here[2].startswith("undefined") or (here[0] == r and here[2] in CLEARABLE)):
            counts["typed already"] += 1
            continue
        entry = decide(bridge, row, r, states[r], code, debug, variables, types, changed, segments, rel_data,
                       rel_labels, committed_starts, release_image, by_release, annotations, added_refs, ctx)
        entries.append(entry)
    gplan = globals_decisions(root, globals_plan, module, map_sha)
    if gplan is not None:
        say(f"the globals step's {len(gplan['decisions'])} clear-list decisions ({gplan['file']})")
        merge_globals(entries, gplan, rows, states, types, segments, rel_data, release_image, ctx, bridge)
    say("plates and the clear list")
    planned = [e for e in entries if e["type"]]
    plates = gl.parallel(bridge, [int(e["address"], 16) for e in planned], lambda c, a: gl.read_comment(c, a))
    for e in planned:
        plan_plate(e, plates[int(e["address"], 16)])
        check_code_in_range(bridge, e, release_image)
    clears = [e for e in entries if e["type"] and e.get("clear")]
    plan_clears(bridge, clears, rel_data, rel_labels, record)
    mark_approvals(entries, read_approvals(root))
    for e in entries:
        if e.get("clear") and not e["type"] and e.get("planned_type"):
            e["clear"].update(clear_facts(bridge, e))
    say("the layout check on the types laid already")
    existing = check_existing(record, rows, code, types, changed, module, debug)
    source_check = source_against_applied(record, rows, annotations, types, module, ctx)

    def derive(row: dict) -> dict:
        # the type this step derives now for the address's current pair, as if the laid item were not there
        r = int(row["release_address"], 16)
        data = gl.DataIndex([d for d in rel_data.items if d[0] != r])
        own = dict(ctx, vtables=dict(ctx["vtables"]), this=dict(ctx["this"]), sources=dict(ctx["sources"]),
                   lane_typed=ctx["lane_typed"] - {row["release_address"]})
        return decide(bridge, row, r, gl.audit(bridge, gb.RELEASE_PROGRAM, r), code, debug, variables, types,
                      changed, segments, data, rel_labels, committed_starts, release_image, by_release, annotations,
                      added_refs, own)
    say("the types laid for a pair the data map no longer gives")
    stale = stale_types(bridge, record, rows, module, derive)
    plan = {
        "kind": PLAN_KIND, "schema_version": PLAN_SCHEMA, "program": gb.RELEASE_PROGRAM,
        "selection": module or "--all", "data_map_sha256": map_sha, "function_map_sha256": fmap_sha,
        "layouts_sha256": text_sha(root / LAYOUTS), "approvals_sha256": text_sha(root / APPROVALS),
        "segments": [[hx(lo), hx(hi), name] for lo, hi, name in segments],
        "changed_layouts": [dict(row, path=types.by_norm.get(key, class_path(row["class"])))
                            for key, row in sorted(changed.items())],
        # list rows (changed or unchanged) whose class matches no type of the release table
        "changed_layouts_unmatched": sorted({row["class"] for row in derived + tracked
                                             if norm_path(class_path(row["class"])) not in types.by_norm}),
        "named_without_data_map_row": sum(1 for a in named if a not in by_release),
        "entries": entries, "not_entries": dict(sorted(counts.items())), "existing_types": existing,
        "accepted_layouts": [dict(row, path=types.by_norm.get(key, class_path(row["class"])))
                             for key, row in sorted(accepted.items())],
        "vtable_classes": [ctx["vtables"][k] for k in sorted(ctx["vtables"])],
        "globals_plan": None if gplan is None else {"file": gplan["file"], "plan_sha256": gplan["plan_sha256"],
                                                    "decisions": len(gplan["decisions"])},
        "source_against_applied": source_check,
        "stale_types": stale,
        # declarations the release's own code contradicts: for the user (src/ is not changed here)
        "source_defects": [{"address": e["address"], "symbol": e["symbol"],
                            "declaration": f"{e['evidence']['source']['file']}:{e['evidence']['source']['line']} "
                                           f"{e['evidence']['source']['text'][:120]}", "finding": e["reason"]}
                           for e in entries if e["group"] == "source" and e["evidence"].get("source")
                           and "uses the word as a float" in (e["reason"] or "")],
    }
    plan["summary"] = summarize(plan)
    plan["plan_sha256"] = sha256_text(canonical(plan))
    return plan


def decide(bridge, row, r, state, code, debug, variables, types, changed, segments, rel_data, rel_labels,
           committed_starts, image, by_release, annotations, added_refs, ctx) -> dict:
    p = int(row["prototype_address"], 16) if row["prototype_address"] not in ("-", "") else None
    entry = {"address": hx(r), "prototype": row["prototype_address"], "symbol": row["prototype_symbol"],
             "class": row["class"], "flags": row["flag_set"], "module": row["module"],
             "release_size": row["release_size"], "prototype_size": row["prototype_size"],
             "source_pair": gl.source_pair(row), "labels": [], "comment": None, "group": None, "source": None,
             "type": None, "reason": None, "clear": None, "evidence": {}, "accesses": {}, "notes": [],
             "live": {"xref_count": state.get("xref_count"), "type": state.get("type") or "",
                      "length": state.get("length") or 0}}
    records = variables.get(p, []) if p is not None else []
    entry["evidence"]["debug_records"] = [{"die": hx(v["die"]), "name": v["name"], "scope": v["scope"],
                                           "unit": v["unit"], "function": v["function"]} for v in records]
    evidence = code_evidence(code, r, p) if p is not None else {"release": [], "prototype": []}
    entry["evidence"]["code"] = evidence
    owner = annotations.get(p) if p is not None else None
    entry["group"] = "dwarf" if records else ("code" if evidence["release"] else ("source" if owner else None))
    entry["block"] = "initialised" if image.contains(r) else "uninitialised"
    # the pair
    rows_here = [x for x in by_release.get(row["release_address"], []) if x is not row]
    bad = [f for f in row["flag_set"] if f not in ALLOWED_FLAGS]
    if "settled" in row["flag_set"]:
        # a checker decided the pair; contradicted then only says a weaker witness still disagrees
        bad = [f for f in bad if f != "contradicted"]
    # a pair on one aligned witness: rule A (the release's own registration names the class) or rule B
    # (release accesses that fit the type in width and opcode class), decided below
    single = bad == ["single-aligned"]
    if not gl.committed(row):
        return withhold(entry, f"the data map class is {row['class']}")
    if row["withhold"] != "-":
        return withhold(entry, f"withheld by the data map: {row['withhold']}")
    if bad and not single:
        return withhold(entry, f"the data map flags {', '.join(bad)}")
    if any(gl.committed(x) for x in rows_here):
        return withhold(entry, "conflicting rows: the release address has another committed pair")
    if not gl.in_memory(segments, r):
        return withhold(entry, "no release memory block holds the address")
    # the source
    if records:
        found = from_debug(entry, records, debug, types, code, r, p)
    elif evidence["release"]:
        found = from_code(entry, evidence, debug, types, code.bases)
    elif owner:
        found = from_source(entry, owner, types, debug, ctx)
    else:
        return withhold(entry, "no debug record, no code evidence and no source annotation")
    if found is None:
        return entry
    if single and entry["group"] == "code":
        if not any(e["kind"] == "registration" for e in evidence["release"]):
            return withhold(entry, "the data map flags single-aligned (rule A: no release registration names the class)")
        found["source"] += ("; the pair rests on one aligned witness: the type is the class the release's own "
                            "registration names, not the pairing's (rule A)")
    entry["source"] = found["source"]
    why = types.plugin_check(found)
    if why:
        return withhold(entry, f"name resolution: {why}")
    adds = types.adds(found)
    if any(not re.search(r"(\*|\])$", p) for p in adds):
        return withhold(entry, f"the write would add {adds[0]} to the type table")
    # changed layouts by value: an accepted row puts its note on the plate; a vtable-only row withholds
    # only where nothing shows that the object layout holds
    why = layout_rows(entry, found, types, changed, ctx)
    if why:
        return withhold(entry, why)
    # the size
    length = found["size"]
    why = size_guard(entry, row, r, length, segments, rel_data, rel_labels, committed_starts)
    if why:
        return withhold(entry, why)
    # the layout agreement: release accesses (up to the room after the object) and the prototype's
    rel_acc = code.release.accesses_in(r, length)
    pro_acc = code.prototype.accesses_in(p, length) if p is not None else []
    entry["accesses"] = {"release": len(rel_acc), "prototype": len(pro_acc)}
    kind = types.kind(found["name"])
    scalar = entry["group"] in ("dwarf", "source") and kind in ("scalar", "pointer")
    images = {"release": code.release_image, "prototype": code.prototype_image}
    whole: list[tuple] = []
    for side, accesses, counterpart in (("release", rel_acc, pro_acc), ("prototype", pro_acc, rel_acc)):
        for a in accesses:
            if a["offset"] >= length:
                # another object (the data map's lower bound is the furthest access it gives this one)
                continue
            problem = layout_problem(types, debug, code, found["name"], a, scalar, side, counterpart, images[side],
                                     whole)
            if problem:
                return withhold(entry, f"layout: {side} {a['kind']} at {hx(a['at'])}: {problem}")
    if whole:
        entry["notes"] += whole_access_notes([(a, m) for side, a, m in whole if side == "release"])
        entry["evidence"]["whole_member_accesses"] = [
            {"side": side, "at": hx(a["at"]), "function": hx(a["function"]), "kind": a["kind"], "offset": a["offset"],
             "width": a["width"], "members": f"{member_text(m[0])}..{member_text(m[-1])}"} for side, a, m in whole]
    inside = [a for a in rel_acc if 0 <= a["offset"] < length]
    if entry["group"] == "source":
        why = source_access_guard(entry, found, kind, inside, types, ctx)
        if why:
            return withhold(entry, why)
    if single and entry["group"] in ("dwarf", "source"):
        if not inside:
            return withhold(entry, "the data map flags single-aligned (rule B: no release access to confirm the type)")
        entry["source"] += (f"; the pair rests on one aligned witness: {len(inside)} "
                            "release accesses fit the type in width and opcode class (rule B)")
    for note in entry["notes"]:
        entry["source"] += "; " + note
    # analysis data in the range: the clear list (the user's decision of 2026-11-28: a clear only of
    # analysis items that carry no information, planned and applied apart with --clear)
    over = rel_data.overlapping(r, length)
    if over:
        why = clear_items_guard(r, length, over, ctx["lane_typed"])
        entry["clear"] = {"items": [[hx(a), n, t] for a, n, t in over], "planned": why is None, "why": why}
        if why:
            entry["planned_type"] = dict(found, references=[])
            return withhold(entry, f"analysis defined data in the range, and the clear is not allowed: {why}")
    # what the type does once laid
    references = []
    if entry["block"] == "initialised":
        offsets, why = types.pointer_offsets(found["name"])
        if offsets is None:
            return withhold(entry, why)
        for k in offsets:
            if (r + k) % 4 or k + 4 > length:
                return withhold(entry, f"a pointer component at +{k} is not word aligned")
            value = image.word(r + k)
            if value in (0, 0xFFFFFFFF):
                continue
            # the clear removes the analysis items, so their own targets count as they are
            risk = gl.pointer_risk(bridge, value, segments, rel_data)
            if risk:
                return withhold(entry, f"the pointer at +{k} holds {hx(value)}, {risk}: Data Reference analysis may "
                                       "define data or code there")
            references.append({"from": hx(r + k), "to": hx(value)})
    elif not image.contains(r) and image.contains(r + length - 1):
        return withhold(entry, "the range crosses the end of the initialised data")
    lo = bisect.bisect_right(added_refs, r)
    hi = bisect.bisect_left(added_refs, r + length)
    entry["type"] = {"name": found["name"], "path": found["path"], "length": length, "builds": adds,
                     "references": references, "references_into": hi - lo, "sure": entry["size_sureness"]}
    return entry


def layout_rows(entry: dict, found: dict, types, changed: dict, ctx: dict) -> str | None:
    """The changed-layout guard over every composite the type holds by value. A ``changed-accepted``
    row adds its note; a row of kind ``vtable`` (a slot gained or lost moves no member) adds the slot
    counts where the object layout holds by its own evidence (``vtable_verdict``), else withholds."""

    for path in types.by_value(found["name"]):
        key = norm_path(path)
        if key in ctx["accepted"]:
            row = ctx["accepted"][key]
            entry["notes"].append(f"{path}: the release differs from this type: {row['note']} "
                                  f"(accepted, {row['source']})")
            continue
        if key not in changed:
            continue
        row = changed[key]
        if row["kind"] == "vtable":
            verdict = vtable_verdict(key, path, row, types, ctx)
            if verdict["holds"]:
                entry["notes"].append(f"{path}: its vtable differs in the release ({verdict['slots']}); "
                                      f"the object layout holds ({verdict['evidence']})")
                continue
            return (f"holds {path} by value, whose vtable the release changed ({verdict['slots']}) and whose object "
                    f"layout is not shown to hold: {verdict['evidence']}")
        return f"holds {path} by value, whose layout the release changed ({row['kind']}, {row['sureness']})"
    return None


def vtable_verdict(key: str, path: str, row: dict, types, ctx: dict) -> dict:
    """Does the object layout of a class whose vtable alone changed hold? Its paired member
    functions' accesses through ``this``: those the release has and the prototype has not must start a
    component of their width in the release type, and no release access may reach past the type; the
    ``operator new`` sizes before its constructor at paired sites, where the prototype allocates the
    type's own size, must be that size in the release too (an inlined constructor of a derived class
    allocates more and says nothing). No paired method that touches ``this`` is no evidence."""

    cache = ctx["vtables"]
    if key in cache:
        return cache[key]
    name, size = types.paths.get(path, (path.rsplit("/", 1)[-1], None))
    slots = vtable_slots(row)
    info = this_check(key, name, types, ctx)
    allocs = ctx["allocations"].get(key, {})
    against = list(info["release_only_bad"]) + list(info["past"])
    if size and allocs.get("prototype") == {size} and allocs.get("release", {size}) != {size}:
        against.append(f"operator new gets {sorted(allocs['release'])} bytes in the release, {size} in the prototype")
    parts = [f"{info['methods']} paired member functions touch this ({info['constructors']} constructors or "
             f"destructors), {info['same']} with the same accesses in both executables"]
    if allocs:
        parts.append("operator new sizes " + ", ".join(f"{side} {sorted(s)}" for side, s in sorted(allocs.items())))
    if against:
        parts.append("against: " + "; ".join(against[:3]))
    if not info["methods"]:
        parts.append("no evidence")
    holds = bool(info["methods"]) and not against
    verdict = {"class": row["class"], "path": path, "holds": holds,
               "slots": f"{slots[0]} slots against {slots[1]}" if slots else "slot counts not in the row",
               "evidence": "; ".join(parts), "methods": info["methods"], "same": info["same"],
               "constructors": info["constructors"], "against": against[:5], "functions": info["functions"][:12],
               "allocations": {k: sorted(v) for k, v in allocs.items()}}
    cache[key] = verdict
    return verdict


def this_check(key: str, name: str, types, ctx: dict) -> dict:
    """Every paired (exact or deviating) member function of the class: its accesses through ``this``
    in both executables, each release access checked against the release type (``check_access``):
    ``bad`` any that does not fit, ``release_only_bad`` one the prototype does not make, ``past`` one
    that reaches past the type's size."""

    cache = ctx["this"]
    if key in cache:
        return cache[key]
    code = ctx["code"]
    size = types.size(name)
    out = {"methods": 0, "same": 0, "constructors": 0, "bad": [], "release_only_bad": [], "past": [], "functions": []}
    for row in ctx["methods"].get(key, []):
        p, r = int(row["prototype_address"], 16), int(row["release_address"], 16)
        ra = set(map(tuple, codefacts.this_accesses(code.release, r, int(row["release_size"]))["accesses"]))
        pa = set(map(tuple, codefacts.this_accesses(code.prototype, p, int(row["prototype_size"]))["accesses"]))
        if not ra and not pa:
            continue
        out["methods"] += 1
        out["same"] += ra == pa
        out["constructors"] += code.form(row["prototype_symbol"]) in ("constructor", "destructor")
        where = f"{row['prototype_symbol']} ({hx(r)})"
        for kind, offset, width in sorted(ra):
            if size and offset + width > size:
                out["past"].append(f"{where} {kind} +{offset}:{width} reaches past the {size}-byte type")
            why = types.check_access(name, offset, width)
            if why:
                text = f"{where} {kind} +{offset}:{width}: {why}"
                if not out["bad"] or out["bad"][-1].split(" ")[0] != row["prototype_symbol"]:
                    out["bad"].append(text)
                if (kind, offset, width) not in pa:
                    out["release_only_bad"].append(text)
        out["functions"].append(row["prototype_symbol"])
    cache[key] = out
    return out


def methods_by_class(code) -> dict[str, list[dict]]:
    """Class path (one spelling) -> the paired member function rows of the function map."""

    out = defaultdict(list)
    for row in code.rows:
        if row["class"] not in ("exact", "deviating") or row["release_address"] in ("-", "") \
                or row["prototype_address"] in ("-", "") or row["release_size"] in ("-", "", "0"):
            continue
        cls = code.class_of(row["prototype_symbol"])
        if cls:
            out[norm_path(class_path(cls))].append(row)
    return dict(out)


def allocation_sizes(code) -> dict[str, dict[str, set]]:
    """Class path -> side -> the ``operator new`` sizes passed before its constructor."""

    out = defaultdict(lambda: defaultdict(set))
    for side, symbol_of, label in ((code.prototype, code.proto_symbol, "prototype"),
                                   (code.release, code.symbol_of_release.get, "release")):
        for call in side.calls:
            arg = call["args"][0]
            if not arg or arg[0] != "new":
                continue
            symbol = symbol_of(call["target"])
            if symbol and code.form(symbol) == "constructor":
                out[norm_path(class_path(code.class_of(symbol)))][label].add(arg[1])
    return {k: dict(v) for k, v in out.items()}


def clear_items_guard(r: int, length: int, over: list, lane_typed: set) -> str | None:
    """Why the analysis items in ``[r, r + length)`` may not be cleared, or None: each must lie inside
    the range (``CodeManager.clearCodeUnits`` widens the start to the item holding it and deletes every
    item that starts in the range whole), be one of ``CLEARABLE`` and be no item this lane typed."""

    for a, n, t in over:
        if a < r or a + n > r + length:
            return f"the item {t} at {hx(a)} ({n} bytes) reaches outside the type's extent"
        if t not in CLEARABLE:
            return f"the item at {hx(a)} is {t}, not an analysis item without information"
        if hx(a) in lane_typed:
            return f"the item at {hx(a)} is a type this lane laid"
    return None


SOURCE_FUNDAMENTALS = {
    "char": "char", "signed char": "schar", "unsigned char": "uchar", "short": "short", "short int": "short",
    "signed short": "short", "unsigned short": "ushort", "unsigned short int": "ushort", "int": "int",
    "signed": "int", "signed int": "int", "unsigned": "uint", "unsigned int": "uint",
    # the EE's long is 64 bits (dwarf1.FUNDAMENTAL)
    "long": "longlong", "long int": "longlong", "unsigned long": "ulonglong", "long long": "longlong",
    "unsigned long long": "ulonglong", "float": "float", "double": "double", "bool": "bool",
    # the source's own spellings (src/gamez/zSystem/zsys_primitive.h) and the SDK's
    "u8": "uchar", "s8": "schar", "u16": "ushort", "s16": "short", "u32": "uint", "s32": "int", "u64": "ulonglong",
    "s64": "longlong", "f32": "float", "f64": "double", "u_char": "uchar", "u_short": "ushort", "u_int": "uint",
    "u_long": "ulonglong", "uint8_t": "uchar", "int8_t": "schar", "uint16_t": "ushort", "int16_t": "short",
    "uint32_t": "uint", "int32_t": "int", "size_t": "uint"}
# element types of an array the skeleton writes for an object it has no type for (int[45], unsigned char[208])
PLACEHOLDER_ELEMENTS = frozenset({"char", "schar", "uchar", "int", "uint"})


def resolve_source(types, decl: dict) -> dict:
    """A source declaration's type as a release table type, like ``Types.resolve`` does for a debug
    type: a fundamental by the lane's spelling, a class, enum or structure by path (qualified names)
    or by its one table type of that name; pointers beside their target, arrays beside their element."""

    base = re.sub(r"\s+", " ", decl["base"]).strip()
    if base in ("void",) and decl["pointers"]:
        inner = {"name": "void", "path": "/void", "size": None, "builds": None}
    elif base in SOURCE_FUNDAMENTALS:
        name = SOURCE_FUNDAMENTALS[base]
        size = SCALAR_SIZES[name]
        if not [p for p, s in types.by_name.get(name, []) if p == "/" + name and s == size]:
            return {"why": f"the release has no built-in /{name} of {size} bytes"}
        inner = {"name": name, "path": "/" + name, "size": size, "builds": None}
    else:
        if "u_long128" in base or "128" in base:
            return {"why": f"{base}: a 128-bit type the plugin cannot name"}
        path = types.by_norm.get(norm_path(class_path(base))) if "::" in base or "<" in base else None
        if path is None:
            last = base.split("::")[-1]
            if "<" in last:
                return {"why": f"{base}: a template the release table does not hold by that path"}
            found = [p for p, _ in types.by_name.get(last, [])]
            real = [p for p in found if p not in types.placeholders]
            if not real:
                if found:
                    return {"why": f"{base} is a placeholder type in the release ({PLACEHOLDERS.as_posix()})"}
                return {"why": f"the release table has no type {base}"}
            if len(real) > 1:
                return {"why": f"{len(real)} release types are named {last}: {', '.join(sorted(real)[:3])}"}
            path = real[0]
        if path in types.placeholders:
            return {"why": f"{path} is a placeholder type in the release ({PLACEHOLDERS.as_posix()})"}
        name, size = types.paths[path]
        if not size:
            return {"why": f"{path} is empty (no size) in the release"}
        kind = types.kind(name)
        if kind == "structure" and not types.layout(name):
            return {"why": f"{path} has no components in the release"}
        if kind == "opaque":
            return {"why": f"{path} is no structure, enum or scalar the bridge can read (a typedef or a union?)"}
        if types.path_of(name) != path:
            return {"why": f"{len(types.by_name.get(name, []))} release types are named {name}"}
        inner = {"name": name, "path": path, "size": size, "builds": None}
    for _ in range(decl["pointers"]):
        name = inner["name"] + " *"
        path = inner["path"].rsplit("/", 1)[0] + "/" + name
        if inner["path"] in types.placeholders:
            return {"why": f"a pointer to the placeholder type {inner['path']}"}
        inner = {"name": name, "path": path, "size": 4, "builds": None if path in types.paths else "pointer",
                 "inner": inner}
    if inner["size"] is None:
        return {"why": "void by value"}
    dims = decl["dims"]
    if not dims:
        return inner
    if any(d is None for d in dims):
        return {"why": "an array without an extent in the declaration"}
    if any(not isinstance(d, int) or d <= 0 for d in dims):
        return {"why": f"an array extent the reader does not evaluate ({dims})"}
    name = inner["name"] + "".join(f"[{n}]" for n in dims)
    path = inner["path"].rsplit("/", 1)[0] + "/" + name
    size = inner["size"]
    for n in dims:
        size *= n
    out = {"name": name, "path": path, "size": size, "base": inner["name"], "dims": dims, "inner": inner}
    if path in types.paths:
        if types.paths[path][1] != size:
            return {"why": f"{path} has {types.paths[path][1]} bytes in the release, the declaration {size}"}
        return dict(out, builds=None)
    if len(dims) > 1:
        return {"why": f"{name}: an array of arrays the plugin cannot build (it reads one dimension) and the table "
                       "does not hold"}
    return dict(out, builds="array")


def declared_text(decl: dict) -> str:
    return (decl["base"] + " " + "*" * decl["pointers"]).strip() + "".join(
        f"[{'' if d is None else d}]" for d in decl["dims"])


def placeholder(decl: dict, proto: int) -> str | None:
    """Why a declaration is a skeleton placeholder for an object of unknown type, or None: an integer
    array (``int``, ``uint``, ``char``, ``schar``, ``uchar``) of exactly the symbol's size, or a comment
    that calls it a placeholder."""

    element = SOURCE_FUNDAMENTALS.get(re.sub(r"\s+", " ", decl["base"]).strip())
    if decl["dims"] and not decl["pointers"] and element in PLACEHOLDER_ELEMENTS \
            and all(isinstance(d, int) for d in decl["dims"]):
        total = SCALAR_SIZES[element]
        for d in decl["dims"]:
            total *= d
        if proto and total == proto:
            return (f"{decl['file']}:{decl['line']} declares {declared_text(decl)}, an {element} array of exactly the "
                    f"symbol's {proto} bytes (the skeleton's spelling for an object of unknown type)")
    comment = decl.get("comment") or ""
    if re.search(r"\bplaceholder\b(?! was)", comment, re.I):
        return f"the comment at {decl['file']}:{decl['line']} calls the declaration a placeholder"
    if re.search(r"\b(unproven|not proven|guess(?:ed|es)?|unknown type)\b", comment, re.I):
        return f"the comment at {decl['file']}:{decl['line']} says the type is unproven or a guess"
    return None


def from_source(entry, owner: str, types, debug, ctx) -> dict | None:
    """The type the reconstructed source declares for the object, with every guard a provisional
    source needs (``AGENTS.md``: existing source is provisional)."""

    decl = srcdecl.find(ctx["root"], owner, entry["symbol"], ctx["sources"])
    if "why" in decl:
        if re.match(r"init\$\d+$", entry["symbol"]):
            return withhold(entry, f"source: a compiler guard flag ({entry['symbol']}): no declaration in {owner}") and None
        return withhold(entry, f"source: {decl['why']}") and None
    entry["evidence"]["source"] = {"file": decl["file"], "line": decl["line"], "fence": decl["fence"],
                                   "declares": declared_text(decl), "text": decl["text"][:200]}
    if decl["port"]:
        return withhold(entry, f"source: {decl['file']}:{decl['line']} lies in a SOCOM_PORT conditional "
                               "(a port-only spelling)") and None
    if decl["reference"]:
        return withhold(entry, f"source: {decl['file']}:{decl['line']} declares a reference") and None
    proto = int(entry["prototype_size"]) if entry["prototype_size"].isdigit() else 0
    why = placeholder(decl, proto)
    if why:
        return withhold(entry, f"source: skeleton placeholder: {why}") and None
    found = resolve_source(types, decl)
    if "why" in found:
        return withhold(entry, f"source: {decl['file']}:{decl['line']} declares {declared_text(decl)}: "
                               f"{found['why']}") and None
    kind = types.kind(found["name"])
    if kind == "structure":
        # a debug record of the class, where one exists, must agree with the release type's members
        raw = re.sub(r"@[0-9a-f]+$", "", found["name"]).split("<")[0]
        die = class_die(debug, raw)
        if die is not None and types.paths.get(found["path"], (None, None))[1] == class_size(debug, raw):
            why = types.compare_layout(debug, die, found["name"])
            if why:
                return withhold(entry, f"source: {found['path']} does not match the debug data's members: {why}") and None
    found["source"] = (f"type from the reconstructed source (not from debug data): {decl['file']}:{decl['line']} "
                       f"declares {declared_text(decl)}")
    return found


def source_access_guard(entry, found, kind, inside, types, ctx) -> str | None:
    """The source group's checks on top of the debug group's: a scalar, pointer or enum needs at least
    one release access (each already checked in width and opcode class); a class instance must agree
    with the accesses through ``this`` of the class's paired methods."""

    if kind in ("scalar", "pointer", "enum") and not inside:
        return "source: no release access to confirm a scalar or pointer the source declares"
    if kind == "structure":
        key = norm_path(found["path"])
        info = this_check(key, found["name"], types, ctx)
        if info["bad"]:
            return f"source: the class's paired methods access this outside the type: {info['bad'][0]}"
        entry["evidence"]["this"] = {k: info[k] for k in ("methods", "same", "constructors")}
    return None


FPU_LOAD, FPU_STORE, SW = 0x31, 0x39, 0x2B
SIGNED_LOADS = {1: 0x20, 2: 0x21}  # lb, lh
UNSIGNED_LOADS = {1: 0x24, 2: 0x25}  # lbu, lhu
SIGNED = frozenset({"char", "schar", "short"})
UNSIGNED = frozenset({"uchar", "bool", "ushort"})
OPNAMES = {0x20: "lb", 0x24: "lbu", 0x21: "lh", 0x25: "lhu", 0x23: "lw", 0x27: "lwu", 0x31: "lwc1", 0x39: "swc1",
           0x28: "sb", 0x29: "sh", 0x2B: "sw", 0x37: "ld", 0x3F: "sd"}


def opcode_problem(name: str, a: dict) -> str | None:
    """The opcode class a scalar's accesses must have: FPU loads and stores (or ``sw zero``) for
    ``float``; ``lb``/``lh`` for signed and ``lbu``/``lhu`` for unsigned 1- and 2-byte types; no FPU
    access for a pointer."""

    op, load = a["opcode"], a["kind"] == "load"
    text = OPNAMES.get(op, hex(op))
    if name == "float":
        # an FPU access, or a constant's bit pattern stored from a GPR (sw zero; lui/ori then sw)
        if op in (FPU_LOAD, FPU_STORE) or (op == SW and a["value"] and a["value"][0] == "const"):
            return None
        return f"{text} on a float (an FPU access or the store of a constant expected)"
    if load and name in SIGNED and op == UNSIGNED_LOADS.get(a["width"]):
        return f"{text} (unsigned) on the signed {name}"
    if load and name in UNSIGNED and op == SIGNED_LOADS.get(a["width"]):
        return f"{text} (signed) on the unsigned {name}"
    if name.endswith("*") and op in (FPU_LOAD, FPU_STORE):
        return f"{text} on a pointer"
    return None


COP1, FMT_S, FMT_W = 0x11, 0x10, 0x14
CVT_S, CVT_D, CVT_W, TRUNC_W = 0x20, 0x21, 0x24, 0x0D
S_READS_FS_ONLY = frozenset({0x05, 0x06, 0x07, 0x24, 0x0D})  # abs, mov, neg, cvt.w, trunc.w
S_READS_FT_ONLY = frozenset({0x04})  # sqrt.s fd, ft (R5900)
S_NO_DEST = frozenset(range(0x30, 0x40)) | frozenset({0x18, 0x19, 0x1A, 0x1B})  # compares; adda/suba/mula/madda (ACC)
JR_RA = 0x03E00008
FPU_SCAN = 64  # instructions followed from the access


def fpu_reads_writes(word: int) -> tuple[set, set]:
    """(FPU registers an instruction reads, those it writes), for the integer check below."""

    op = word >> 26
    ft, fs, fd = (word >> 16) & 31, (word >> 11) & 31, (word >> 6) & 31
    if op == FPU_LOAD:
        return set(), {ft}
    if op == FPU_STORE:
        return {ft}, set()
    if op != COP1:
        return set(), set()
    rs, funct = (word >> 21) & 31, word & 63
    if rs == 0x00:  # mfc1 rt, fs
        return {fs}, set()
    if rs == 0x04:  # mtc1 rt, fs
        return set(), {fs}
    if rs in (FMT_S, FMT_W):
        reads = {fs} if funct in S_READS_FS_ONLY or rs == FMT_W else {ft} if funct in S_READS_FT_ONLY else {fs, ft}
        return reads, set() if funct in S_NO_DEST else {fd}
    return set(), set()


def fpu_integer_problem(image, name: str, a: dict, side: str) -> str | None:
    """An integer whose word an FPU load reads is an integer only when that register goes through
    ``cvt.s.w`` (or ``cvt.d.w``) before any other FPU use; an integer an FPU store writes must come
    from ``cvt.w.s`` (or ``trunc.w.s``). Followed in straight line from the access (up to ``jr ra``
    or FPU_SCAN instructions), branches not taken into account."""

    if image is None or name not in ("int", "uint") or a["opcode"] not in (FPU_LOAD, FPU_STORE):
        return None
    at = a["at"]
    if not image.contains(at):
        return None
    register = (image.word(at) >> 16) & 31
    float_use = f"declared {name}, the {side} uses the word as a float"
    if a["opcode"] == FPU_LOAD:
        for k in range(1, FPU_SCAN):
            w = image.word(at + 4 * k) if image.contains(at + 4 * k) else JR_RA
            if w >> 26 == COP1 and (w >> 21) & 31 == FMT_W and w & 63 in (CVT_S, CVT_D) and (w >> 11) & 31 == register:
                return None
            reads, writes = fpu_reads_writes(w)
            if register in reads:
                return f"{float_use} (lwc1 at {hx(at)}, then {hx(at + 4 * k)} uses f{register} without cvt.s.w)"
            if register in writes or w == JR_RA:
                return None
        return None
    for k in range(1, FPU_SCAN):
        w = image.word(at - 4 * k) if image.contains(at - 4 * k) else JR_RA
        if w == JR_RA:
            break
        reads, writes = fpu_reads_writes(w)
        if register in writes:
            if w >> 26 == COP1 and (w >> 21) & 31 == FMT_S and w & 63 in (CVT_W, TRUNC_W):
                return None
            return f"{float_use} (swc1 at {hx(at)} stores f{register} from {hx(at - 4 * k)}, not from cvt.w.s)"
    return f"{float_use} (swc1 at {hx(at)} stores f{register}, whose source is not found)"


def access_problem(types: Types, debug, name: str, a: dict, scalar: bool, image=None, side: str = "release") -> str | None:
    """Width, opcode class (scalars of the debug group) and bit mask of one access against a type."""

    if a["offset"] < 0:
        return f"an access at {hx(a['at'])} starts {-a['offset']} bytes before the object"
    problem = types.check_access(name, a["offset"], a["width"])
    if problem is None and scalar:
        problem = opcode_problem(name, a)
    if problem is None and scalar:
        problem = fpu_integer_problem(image, name, a, side)
    if problem is None and a.get("bits") is not None:
        problem = types.check_bits(debug, name, a["offset"], a["width"], a["bits"])
    return problem


WIDTH_WORDS = {2: "halfword", 4: "word", 8: "doubleword", 16: "quadword"}


def paired_whole_access(types: Types, code: Code, name: str, a: dict, side: str, counterpart: list[dict]):
    """The one rule for an access wider than a member (the user's order of 2026-11-28, for C2D's four
    bytes at +12): accepted when it covers whole members exactly (``Types.whole_members``) and the
    paired function of the other executable (function map, exact or deviating) makes the same access
    (kind, opcode, offset and width) at the counterpart. ``(members, the other access)`` or None."""

    if a["offset"] < 0:
        return None
    members = types.whole_members(name, a["offset"], a["width"])
    if members is None:
        return None
    other = (code.proto_of_release if side == "release" else code.release_of_proto).get(a["function"])
    if other is None:
        return None
    same = [b for b in counterpart if b["function"] == other and b["offset"] == a["offset"]
            and b["width"] == a["width"] and b["kind"] == a["kind"] and b["opcode"] == a["opcode"]]
    return (members, same[0]) if same else None


def member_text(member: tuple) -> str:
    structure, offset, _, t, field = member
    shown = field if field and field != "(unnamed)" else f"(unnamed {t})"
    return f"{structure}.{shown}@+{offset}"


def whole_access_notes(accepted: list[tuple]) -> list[str]:
    """Plate lines for the accepted accesses, one per member run and width, with every offset."""

    runs: dict[tuple, set] = defaultdict(set)
    for a, members in accepted:
        runs[(a["width"], member_text(members[0]), member_text(members[-1]))].add(a["offset"])
    return [f"a {WIDTH_WORDS.get(w, f'{w}-byte')} access over members {first}..{last} at "
            f"{', '.join(f'+{k}' for k in sorted(offsets))}, the same in the prototype"
            for (w, first, last), offsets in sorted(runs.items())]


def layout_problem(types: Types, debug, code: Code, name: str, a: dict, scalar: bool, side: str,
                   counterpart: list[dict], image=None, accepted: list | None = None) -> str | None:
    """``access_problem``, with the whole-member rule for a width that fits no member: the bit mask is
    still checked; an accepted access goes to ``accepted`` (for the plate)."""

    problem = access_problem(types, debug, name, a, scalar, image, side)
    if problem is None or a["offset"] < 0 or types.check_access(name, a["offset"], a["width"]) is None:
        return problem
    found = paired_whole_access(types, code, name, a, side, counterpart)
    if found is None:
        return problem
    if a.get("bits") is not None:
        why = types.check_bits(debug, name, a["offset"], a["width"], a["bits"])
        if why:
            return why
    if accepted is not None:
        accepted.append((side, a, found[0]))
    return None


def check_existing(record: dict, rows: list[dict], code: Code, types: Types, changed: dict, module, debug) -> list[dict]:
    """The same layout check on the types the globals step laid (``data-type`` rows): what contradicts."""

    by_release = {}
    for r in rows:
        if gl.committed(r):
            by_release.setdefault(r["release_address"], r)
    out = []
    for (address, kind), row in sorted(record.items(), key=lambda kv: int(kv[0][0], 16)):
        if kind not in LANE_TYPES:
            continue
        pair = by_release.get(address)
        if module and (pair is None or pair["module"] != module):
            continue
        match = re.match(r"^(.*) \((/.*), (\d+) bytes\)$", row["value"])
        if not match:
            out.append({"address": address, "type": row["value"], "finding": "the record value does not parse"})
            continue
        name, path, length = match.group(1), match.group(2), int(match.group(3))
        if name in gl.DYNAMIC_STRINGS or name.startswith("char["):
            continue  # strings: the bytes, not members
        r = int(address, 16)
        p = int(pair["prototype_address"], 16) if pair else None
        findings = []
        hit = [x for x in types.by_value(name) if norm_path(x) in changed]
        if hit:
            row_ = changed[norm_path(hit[0])]
            findings.append(f"holds {hit[0]} by value ({row_['kind']}, {row_['sureness']})")
        scalar = types.kind(name) in ("scalar", "pointer")
        rel_acc = code.release.accesses_in(r, length)
        pro_acc = code.prototype.accesses_in(p, length) if p is not None else []
        for side, accesses, counterpart in (("release", rel_acc, pro_acc), ("prototype", pro_acc, rel_acc)):
            for a in accesses:
                if a["offset"] >= length:
                    continue
                problem = layout_problem(types, debug, code, name, a, scalar, side, counterpart,
                                         code.release_image if side == "release" else code.prototype_image)
                if problem:
                    findings.append(f"{side} {a['kind']} at {hx(a['at'])}: {problem}")
                    break
        if findings:
            out.append({"address": address, "type": path, "symbol": pair["prototype_symbol"] if pair else "-",
                        "finding": "; ".join(findings)})
    return out


def withhold(entry: dict, reason: str) -> dict:
    entry["reason"] = reason
    return entry


def describe(kind: dict) -> str:
    k = kind["kind"]
    if k == "pointer":
        return describe(kind["to"]) + " *"
    if k == "array":
        return describe(kind["element"]) + "".join(f"[{n}]" for n in kind["counts"])
    if k in ("composite", "enum"):
        return f"{kind.get('tag')} {kind.get('name')} ({kind.get('size')} bytes)"
    return kind.get("name") or k


def from_debug(entry, records, debug, types, code, r, p) -> dict | None:
    if not all(symbol_matches(v, entry["symbol"]) for v in records):
        withhold(entry, f"a debug record at the prototype address names {records[0]['name']}, not {entry['symbol']}")
        return None
    resolved = [types.resolve(debug, v["type"]) for v in records]
    why = [x["why"] for x in resolved if "why" in x]
    if why:
        withhold(entry, f"debug type {describe(records[0]['type'])}: {why[0]}")
        return None
    if len({(x["name"], x["path"], x["size"]) for x in resolved}) > 1:
        withhold(entry, "the debug records at the address disagree: " +
                 ", ".join(sorted({x["path"] for x in resolved})))
        return None
    found = dict(resolved[0])
    v = records[0]
    note = ""
    if found["name"] == "uchar" and v["type"]["kind"] == "fundamental" and v["type"]["code"] == 0x0003:
        proven, how = flag_proof(code, r, p)
        if proven:
            found.update(name="bool", path="/bool")
            note = f"; bool: a proven flag ({how}), unsigned char in the record"
            if "release" not in how:
                note = f"; bool by the prototype's stores ({how}; the release only reads it), unsigned char in the record"
        else:
            note = f"; unsigned char ({how})"
    # release code that names the object's class must name the class the record gives
    named, _ = decided_class(entry["evidence"]["code"]["release"], code.bases)
    if named and v["type"]["kind"] == "composite" and norm_path(class_path(named)) != norm_path(found["path"]):
        withhold(entry, f"the debug data says {found['path']}, release code names {named}")
        return None
    scopes = sorted({x["scope"] for x in records})
    unit = PureWindowsPath(v["unit"]).name if v["unit"] else ""  # the compile unit's file name only
    found["source"] = (f"type from the prototype's debug data: {', '.join(scopes)} {v['name']} "
                       f"(DWARF entry {hx(v['die'])}{', ' + unit if unit else ''}"
                       f"{', in ' + v['function'] if v['function'] else ''}) is {describe(v['type'])}{note}")
    return found


def decided_class(found: list[dict], bases: dict) -> tuple[str | None, str | None]:
    """The class one side's witnesses name: the registered destructor's class, else the vtable class
    every other stored vtable is a base of. A constructor call alone decides nothing: an inlined
    constructor calls its first member's or base's constructor on the same address."""

    reg = {e["class"] for e in found if e["kind"] == "registration"}
    vt = {e["class"] for e in found if e["kind"] == "vtable"}
    if None in reg:
        return None, "a registration whose destructor has no paired name"
    if len(reg) > 1:
        return None, f"registrations name several classes: {sorted(reg)}"
    if reg:
        cls = next(iter(reg))
        stray = sorted(c for c in vt if c != cls and c not in bases.get(cls, ()))
        if stray:
            return None, f"the registration names {cls}, a stored vtable {stray[0]} (no base of it)"
        return cls, None
    if vt:
        top = [c for c in vt if all(o == c or o in bases.get(c, ()) for o in vt)]
        if len(top) != 1:
            return None, f"stored vtables of {sorted(vt)}, none the derived class of the others"
        return top[0], None
    return None, "only constructor calls name a class (no registration, no vtable store)"


def from_code(entry, evidence, debug, types, bases) -> dict | None:
    cls, why = decided_class(evidence["release"], bases)
    if cls is None:
        withhold(entry, f"code evidence: {why}")
        return None
    other, _ = decided_class(evidence["prototype"], bases)
    if other and other != cls:
        withhold(entry, f"code evidence: the release names {cls}, the prototype {other}")
        return None
    path = types.by_norm.get(norm_path(class_path(cls)), class_path(cls))
    if path in types.placeholders:
        withhold(entry, f"code names {cls}, a placeholder type in the release ({PLACEHOLDERS.as_posix()})")
        return None
    if path not in types.paths:
        withhold(entry, f"code names {cls}; the release table has no {path}")
        return None
    name, size = types.paths[path]
    if types.path_of(name) != path:
        withhold(entry, f"code names {cls}; {len(types.by_name.get(name, []))} release types are named {name}")
        return None
    if not size or types.layout(name) in (None, []):
        withhold(entry, f"code names {cls}; {path} is empty or not a readable structure")
        return None
    last = cls.split("::")[-1]
    dies = [o for o, e in debug.table.items() if e["tag"] in dwarf1.COMPOSITES
            and e["attributes"].get(dwarf1.AT_NAME) == last and e["attributes"].get(dwarf1.AT_BYTE_SIZE) == size]
    layout_note = "no debug record of the class to compare"
    if dies:
        why = types.compare_layout(debug, dies[0], name)
        if why:
            withhold(entry, f"code names {cls}; {path} does not match the debug data's members: {why}")
            return None
        layout_note = f"members agree with DWARF entry {hx(dies[0])}"
    kinds = ", ".join(sorted({e['kind'] for e in evidence['release']}))
    return {"name": name, "path": path, "size": size, "builds": None,
            "source": f"type from code evidence: release {kinds} name {cls} "
                      f"({', '.join(e['at'] for e in evidence['release'][:3])}); prototype "
                      f"{', '.join(sorted({e['kind'] for e in evidence['prototype']})) or 'none'}; {layout_note}"}


def size_guard(entry, row, r, length, segments, rel_data, rel_labels, committed_starts) -> str | None:
    if not length:
        return "a zero-length type"
    proto = int(row["prototype_size"]) if row["prototype_size"].isdigit() else 0
    if proto and proto != length:
        return f"the type is {length} bytes, the prototype symbol {proto}"
    size = row["release_size"]
    if size.isdigit():
        if int(size) != length:
            return f"the type is {length} bytes, the release object {size}"
        sure = "confirmed by the data map"
    else:
        lo, _, hi = size.partition("..")
        if not lo.isdigit() or not hi.isdigit():
            return f"no release size ({size})"
        if not int(lo) <= length <= int(hi):
            return f"the type is {length} bytes, the release object between {lo} and {hi}"
        sure = f"bounded by the data map ({size}: the furthest access and the room before the next paired object)"
    block = next(((lo_, hi_) for lo_, hi_, _ in segments if lo_ <= r <= hi_), None)
    limits = [block[1] + 1]
    k = bisect.bisect_right(committed_starts, r)
    if k < len(committed_starts):
        limits.append(committed_starts[k])
    later_labels = [a for a in rel_labels if a > r]
    if later_labels:
        limits.append(min(later_labels))
    room = min(limits) - r
    entry["room"] = room
    if length > room:
        return f"the type is {length} bytes; the next object of the data map, label or the block end is {room} bytes on"
    entry["size_sureness"] = sure + ("" if length < room else "; it ends where the next object starts")
    return None


PLATE_LINES = ("Type from the prototype's debug data", "Type from code evidence", "Type from the reconstructed source",
               "Type from the prototype program's data item")


def plan_plate(entry: dict, current: dict) -> None:
    line = entry["source"][0].upper() + entry["source"][1:] + f" -> {entry['type']['path']}, {entry['type']['length']} bytes"
    if entry.get("clear"):
        items = ", ".join(f"{t} at {a} ({n} bytes)" for a, n, t in entry["clear"]["items"])
        line += f"; laid after clearing analysis data (the user's decision of 2026-11-28): {items}"
    line = line.replace("\n", " ")
    plate = current["plate"] or ""
    if line in plate.split("\n"):
        entry["comment"] = {"text": plate, "type": "plate", "before": plate, "line": line}
        return
    if plate and not plate.startswith(gl.COMMENT_PREFIX) and \
            not all(x.startswith(PLATE_LINES) for x in plate.split("\n") if x):  # a plate of this step's lines only
        entry["comment_reason"] = "a plate comment not written by the globals step is there"
        return
    kept = [x for x in plate.split("\n") if x and not x.startswith(PLATE_LINES)]
    entry["comment"] = {"text": "\n".join(kept + [line]), "type": "plate", "before": plate, "line": line}


def check_code_in_range(bridge, entry: dict, image) -> None:
    if entry["block"] != "initialised":
        return
    r, length = int(entry["address"], 16), entry["type"]["length"]
    for w in range(r & ~3, r + length, 4):
        if gl.audit(bridge, gb.RELEASE_PROGRAM, w).get("is_code_address") or gl.function_at(bridge, w) is not None:
            entry["type"] = None
            entry["comment"] = None
            withhold(entry, f"code at {hx(w)} in the range")
            return


def clear_facts(bridge, entry: dict) -> dict:
    """What a clear of the analysis items in the range would drop (an entry whose clear is withheld)."""

    items, lost = [], 0
    for a, n, t in entry["clear"]["items"]:
        address = int(a, 16)
        kind = gl.data_kind(t)
        places = range(address, address + n, 4) if kind == "pointer" else [address]
        refs = [hx(target) for w in places for target, _ in gl.refs_from(bridge, w)]
        lost += len(refs)
        items.append({"address": a, "length": n, "type": t, "kind": kind, "references_from": refs})
    return {"type": entry["planned_type"]["path"], "bytes": entry["planned_type"]["size"], "items": items,
            "references_dropped": lost}


# --- the globals step's clear-list decisions ---------------------------------------------------------

# this step's own reasons that speak against a type (the globals step's decision is then not used)
AGAINST = ("layout:", "holds ", "the type is", "the debug data says", "the debug records", "code evidence: the release",
           "conflicting rows", "withheld by the data map", "the data map flags", "the data map class",
           "no release memory", "the range crosses", "code at", "a pointer component", "the pointer at",
           "source: the class's paired methods", "analysis defined data in the range, and the clear is not allowed")


def globals_decisions(root: Path, path: Path | None, module: str | None, map_sha: str) -> dict | None:
    """The step C entries of the globals step's plan (``globals.py --plan``): the type it decided from
    the prototype program's data item and why it did not lay it (analysis data in the range)."""

    if path is None:
        return None
    file = path if path.is_absolute() else root / path
    if not file.is_file():
        return None
    gp = json.loads(file.read_text(encoding="utf-8"))
    if gp.get("kind") != gl.PLAN_KIND or gp.get("schema_version") != gl.PLAN_SCHEMA:
        raise Refused(f"{file.name} is not a schema {gl.PLAN_SCHEMA} globals plan")
    body = {k: v for k, v in gp.items() if k != "plan_sha256"}
    if sha256_text(canonical(body)) != gp.get("plan_sha256"):
        raise Refused(f"{file.name} does not match its plan_sha256")
    if gp.get("data_map_sha256") != map_sha:
        raise Refused(f"{file.name} was made from another {gl.DATA_MAP.as_posix()}: replan the globals step first")
    decisions = {}
    for e in gp["entries"]:
        if not e.get("step_c") or (module and e["module"] != module):
            continue
        decisions[e["address"]] = {"name": e["step_c"]["type"], "length": e["step_c"]["bytes"],
                                   "reason": e["type_reason"], "prototype": e["prototype"], "symbol": e["symbol"]}
    rel = file.relative_to(root).as_posix() if file.is_relative_to(root) else file.name
    return {"file": rel, "plan_sha256": gp["plan_sha256"], "decisions": decisions}


def new_entry(row: dict, r: int, state: dict, image) -> dict:
    return {"address": hx(r), "prototype": row["prototype_address"], "symbol": row["prototype_symbol"],
            "class": row["class"], "flags": row["flag_set"], "module": row["module"],
            "release_size": row["release_size"], "prototype_size": row["prototype_size"],
            "source_pair": gl.source_pair(row), "labels": [], "comment": None, "group": None, "source": None,
            "type": None, "reason": None, "clear": None, "notes": [],
            "evidence": {"debug_records": [], "code": {"release": [], "prototype": []}}, "accesses": {},
            "block": "initialised" if image.contains(r) else "uninitialised",
            "live": {"xref_count": state.get("xref_count"), "type": state.get("type") or "",
                     "length": state.get("length") or 0}}


def merge_globals(entries, gplan, rows, states, types, segments, rel_data, image, ctx, bridge) -> None:
    """The globals step's decisions on the clear list: where this step plans a type there, both must
    agree (else neither is laid); where this step's own evidence speaks against a type, nothing is
    laid; otherwise the globals step's type is planned (group ``globals``) over the clear."""

    by_address = {e["address"]: e for e in entries}
    row_of = {}
    for r in rows:
        if gl.committed(r):
            row_of.setdefault(r["release_address"], r)
    for address, d in sorted(gplan["decisions"].items(), key=lambda kv: int(kv[0], 16)):
        e = by_address.get(address)
        brief = dict(d, plan=gplan["file"])
        if e is not None and e["type"]:
            e["evidence"]["globals_step"] = brief
            if e["type"]["name"] == d["name"] and e["type"]["length"] == d["length"]:
                if e["group"] == "source" and e.get("clear"):
                    # the prototype program's item outranks the reconstructed source, which agrees
                    e["group"] = "globals"
                    e["source"] = (f"type from the prototype program's data item, as the globals step decided: "
                                   f"{d['name']} at prototype {e['prototype']} ({d['reason']}); the reconstructed "
                                   f"source declares the same ({e['evidence']['source']['file']}:"
                                   f"{e['evidence']['source']['line']})")
                else:
                    e["source"] += "; the globals step decided the same type from the prototype program's data item"
                continue
            if {e["type"]["name"], d["name"]} == {"bool", "uchar"} and e["type"]["name"] == "bool" \
                    and ("bool: a proven flag" in e["source"] or "bool by the prototype's stores" in e["source"]):
                # the same byte; bool by the user's rule for proven flags (2026-10-24)
                e["source"] += "; the globals step's prototype item is uchar, bool by the rule for proven flags"
                continue
            mine = f"{e['type']['name']} ({e['type']['length']} bytes)"
            e["type"], e["comment"] = None, None
            withhold(e, f"the globals step decided {d['name']} ({d['length']} bytes) from the prototype program's data "
                        f"item, this step {mine}: the two steps disagree")
            continue
        if e is not None and (e["reason"] or "").startswith(AGAINST):
            e["evidence"]["globals_step"] = brief
            e["reason"] += f" (the globals step's {d['name']} is not used)"
            continue
        if e is None:
            row = row_of.get(address)
            if row is None:
                continue
            r = int(address, 16)
            here = rel_data.containing(r)
            if here is not None and here[0] == r and (address in ctx["lane_typed"]
                                                      or (here[2] == d["name"] and here[1] == d["length"])):
                # typed already by this lane or with the decided type (the plan's loop counted it): the
                # globals plan's clear-list entry is done; any other item there is still reported below
                continue
            state = states.get(r) or gl.audit(bridge, gb.RELEASE_PROGRAM, r)
            e = new_entry(row, r, state, image)
            entries.append(e)
            by_address[address] = e
        e["evidence"]["this_step"] = e["reason"]
        e["evidence"]["globals_step"] = brief
        e.update(reason=None, group="globals", clear=None, type=None)
        e.pop("planned_type", None)
        decide_globals(e, d, types, segments, rel_data, image, ctx, bridge)
    entries.sort(key=lambda x: int(x["address"], 16))


def decide_globals(e, d, types, segments, rel_data, image, ctx, bridge) -> None:
    r, name, length = int(e["address"], 16), d["name"], d["length"]
    paths = [p for p, _ in types.by_name.get(name, [])]
    path = next((p for p in paths if gl.resolves_to(name, p, types.by_name) is None), None)
    e["source"] = (f"type from the prototype program's data item, as the globals step decided: {name} at prototype "
                   f"{e['prototype']} ({d['reason']})")
    if path is None:
        withhold(e, f"name resolution: {name} does not resolve to one release type")
        return
    over = rel_data.overlapping(r, length)
    if not over:
        withhold(e, "no analysis data in the range now: the globals step's own apply lays the type")
        return
    why = clear_items_guard(r, length, over, ctx["lane_typed"])
    e["clear"] = {"items": [[hx(a), n, t] for a, n, t in over], "planned": why is None, "why": why}
    if why:
        e["planned_type"] = {"name": name, "path": path, "size": length, "references": []}
        withhold(e, f"analysis defined data in the range, and the clear is not allowed: {why}")
        return
    references = []
    if e["block"] == "initialised":
        offsets, why = types.pointer_offsets(name)
        if offsets is None:
            withhold(e, why)
            return
        for k in offsets:
            if (r + k) % 4 or k + 4 > length:
                withhold(e, f"a pointer component at +{k} is not word aligned")
                return
            value = image.word(r + k)
            if value in (0, 0xFFFFFFFF):
                continue
            risk = gl.pointer_risk(bridge, value, segments, rel_data)
            if risk:
                withhold(e, f"the pointer at +{k} holds {hx(value)}, {risk}: Data Reference analysis may define data "
                            "or code there")
                return
            references.append({"from": hx(r + k), "to": hx(value)})
    elif not image.contains(r) and image.contains(r + length - 1):
        withhold(e, "the range crosses the end of the initialised data")
        return
    added = ctx["added_refs"]
    into = bisect.bisect_left(added, r + length) - bisect.bisect_right(added, r)
    e["type"] = {"name": name, "path": path, "length": length, "builds": [], "references": references,
                 "references_into": into, "sure": "the globals step's decision"}


# --- the clear: what it removes, what must come back ---------------------------------------------

def neighbours(rel_data, r: int, length: int) -> dict:
    k = bisect.bisect_left(rel_data.starts, r)
    before = rel_data.items[k - 1] if k > 0 else None
    j = bisect.bisect_left(rel_data.starts, r + length)
    after = rel_data.items[j] if j < len(rel_data.items) else None
    return {"before": [hx(before[0]), before[1], before[2]] if before else None,
            "after": [hx(after[0]), after[1], after[2]] if after else None}


def plan_clears(bridge, clears: list[dict], rel_data, rel_labels, record) -> None:
    """Per planned clear: the items it removes, every reference from the range (all of them go:
    ``ReferenceDBManager.removeAllReferencesFrom`` over the range) and whether the new type makes each
    again (a pointer component at that address with that value, DATA) or the entry re-adds it with
    ``add_memory_reference`` (READ, WRITE or DATA, operand 0, source ANALYSIS), the reference count to
    every address of the range (all stay: references are stored at their source), the stored labels,
    and the neighbouring data items."""

    spans = {e["address"]: (int(e["address"], 16), e["type"]["length"]) for e in clears}
    addresses = sorted({a for r, n in spans.values() for a in range(r, r + n)})
    froms = gl.parallel(bridge, addresses, lambda c, a: gl.refs_from(c, a))
    tos = gl.parallel(bridge, addresses, lambda c, a: gl.audit(c, gb.RELEASE_PROGRAM, a).get("xref_count") or 0)
    for e in clears:
        r, length = spans[e["address"]]
        inside = sorted(a for a in rel_labels if r < a < r + length)
        own = {record.get((e["address"], kind), {}).get("value") for kind in (gl.LABEL, gl.MANGLED)} - {None}
        stray = sorted(set(rel_labels.get(r, [])) - own)
        refs = [{"from": hx(a), "to": hx(t), "type": k} for a in range(r, r + length) for t, k in froms[a]]
        made = {(x["from"], x["to"]) for x in e["type"]["references"]}
        recreated, again, lost = [], [], []
        for ref in refs:
            if (ref["from"], ref["to"]) in made and ref["type"] == "DATA":
                recreated.append(ref)
            elif ref["type"] in gb.REFERENCE_TYPES:
                again.append(dict(ref, operand=0, source=CLEAR_SOURCE))
            else:
                lost.append(ref)
        old = {(x["from"], x["to"]) for x in refs}
        e["clear"].update({
            "items": [{"address": a, "length": n, "type": t} for a, n, t in e["clear"]["items"]],
            "extent": [e["address"], length], "neighbours": neighbours(rel_data, r, length),
            "labels_at_start": sorted(rel_labels.get(r, [])), "references_from": refs, "recreated": recreated,
            "re_add": again, "made_new": [x for x in e["type"]["references"] if (x["from"], x["to"]) not in old],
            "references_to": {hx(a): tos[a] for a in range(r, r + length) if tos[a]},
            "stays": "references to the range, the labels, the plates and other comments, bookmarks, function bodies "
                     "(CodeManager.clearCodeUnits keeps comments and touches no symbol)"})
        why = None
        if inside:
            why = f"the stored label {rel_labels[inside[0]][0]} at {hx(inside[0])} lies inside: another object lives there"
        elif stray:
            why = f"the stored label {stray[0]} at the start is not this object's"
        elif lost:
            why = (f"the reference from {lost[0]['from']} to {lost[0]['to']} ({lost[0]['type']}) would be lost with no "
                   "way back")
        if why:
            e["clear"]["planned"], e["clear"]["why"] = False, why
            e["type"], e["comment"] = None, None
            withhold(e, f"analysis defined data in the range, and the clear is not allowed: {why}")


# --- the source against the types laid already ----------------------------------------------------

def source_against_applied(record, rows, annotations, types, module, ctx) -> dict:
    """The types laid already (this step's and the globals step's) against the reconstructed source's
    declaration of the same object: listed, never acted on."""

    by_release = {}
    for r in rows:
        if gl.committed(r):
            by_release.setdefault(r["release_address"], r)
    out = {"compared": 0, "agree": 0, "not_readable": 0, "placeholders": 0, "spelling": [], "contradictions": []}
    for (address, kind), row in sorted(record.items(), key=lambda kv: int(kv[0][0], 16)):
        if kind not in LANE_TYPES:
            continue
        pair = by_release.get(address)
        if pair is None or (module and pair["module"] != module):
            continue
        owner = annotations.get(int(pair["prototype_address"], 16))
        match = re.match(r"^(.*) \((/.*), (\d+) bytes\)$", row["value"])
        if not owner or not match:
            continue
        decl = srcdecl.find(ctx["root"], owner, pair["prototype_symbol"], ctx["sources"])
        if "why" not in decl and placeholder(decl, int(pair["prototype_size"]) if pair["prototype_size"].isdigit() else 0):
            out["placeholders"] += 1  # the skeleton's spelling for an object it had no type for: no claim
            continue
        found = resolve_source(types, decl) if "why" not in decl else decl
        if "why" in found:
            out["not_readable"] += 1
            continue
        out["compared"] += 1
        applied = match.group(2)
        if norm_path(found["path"]) == norm_path(applied):
            out["agree"] += 1
            continue
        item = {"address": address, "symbol": pair["prototype_symbol"], "applied": applied, "kind": kind,
                "source": found["path"], "declaration": f"{decl['file']}:{decl['line']} {decl['text'][:120]}"}
        # Metrowerks writes bool as unsigned char; a proven flag is bool (the user's rule); char is signed
        pair_ = {applied.split("/")[-1], found["path"].split("/")[-1]}
        if pair_ in ({"bool", "uchar"}, {"char", "schar"}):
            out["spelling"].append(item)
        else:
            out["contradictions"].append(item)
    return out


_TYPE_VALUE = re.compile(r"^(.*) \((/.*), (\d+) bytes\)$")  # a type row's value: "<name> (<path>, <n> bytes)"
_PAIR_P = re.compile(r"^p (0x[0-9a-fA-F]+) ")  # globals.source_pair(): "p <address> <symbol> (<class>)"
NO_REMOVAL = ("the bridge client sends no write that turns a data item back into undefined bytes "
              "(apply_data_type with clear_existing true clears only to lay another type): needs review")


def stale_types(bridge, record: dict, rows: list[dict], module: str | None, derive) -> list[dict]:
    """The addresses whose latest type of this step was laid for a pair the data map no longer gives
    there (another prototype object, or no committed pair). A newer row of this step (the type or
    its comment) for the current pair that names the laid type settles it. ``derive(row)``: the
    entry ``decide`` makes for the current pair with the laid item set aside. Same type and the live
    item as recorded: a refresh of the type comment (``refresh``); otherwise listed with the reason."""

    current, modules = defaultdict(list), defaultdict(set)
    for x in rows:
        for column in ("release_address", "prototype_address"):
            if x[column] not in ("-", ""):
                modules[x[column]].add(x["module"])
        if gl.committed(x):
            current[x["release_address"]].append(x)
    by_address = defaultdict(dict)
    for (a, kind), row in record.items():
        if kind in LANE_TYPES or kind == TYPE_COMMENT:
            by_address[a][kind] = row
    out = []
    for a in sorted(by_address, key=lambda x: int(x, 16)):
        pairs = {int(x["prototype_address"], 16) for x in current.get(a, [])}
        def holds(row):
            m = _PAIR_P.match(row["source_pair"])
            return m is None or int(m.group(1), 16) in pairs  # a row corrected by hand is not a pair
        laid = [row for k, row in by_address[a].items() if k in LANE_TYPES]
        if not laid:
            continue
        latest = max(laid, key=lambda row: (row["date"], holds(row)))
        value = _TYPE_VALUE.match(latest["value"])
        if holds(latest) or not value:
            continue
        name, path, length = value.group(1), value.group(2), int(value.group(3))
        if any(row is not latest and row["date"] >= latest["date"] and _PAIR_P.match(row["source_pair"])
               and holds(row) and f"-> {path}, {length} bytes" in row["value"] for row in by_address[a].values()):
            continue
        recorded_p = _PAIR_P.match(latest["source_pair"]).group(1)
        if module and module not in modules.get(a, set()) | modules.get(recorded_p, set()):
            continue
        cur = current.get(a, [])
        live = gl.audit(bridge, gb.RELEASE_PROGRAM, int(a, 16))
        item = {"address": a, "laid": {"kind": latest["applied"], "value": latest["value"], "date": latest["date"]},
                "recorded_pair": latest["source_pair"], "current_pair": "; ".join(gl.source_pair(x) for x in cur) or None,
                "live": {"type": live.get("type") or "", "length": live.get("length") or 0},
                "derived": None, "same_type": None, "action": "list", "why": None}
        live_as_recorded = item["live"] == {"type": name, "length": length}
        if not cur:
            item["why"] = "no committed pair at the address now; " + NO_REMOVAL
        elif len(cur) > 1:
            item["why"] = "several committed pairs at the address"
        else:
            entry = derive(cur[0])
            t = entry["type"] or entry.get("planned_type")
            if t:
                n = t.get("length", t.get("size"))
                item["derived"] = {"name": t["name"], "path": t["path"], "length": n}
                item["same_type"] = (t["name"], n) == (name, length)
            if not t:
                item["why"] = f"no type derived for the current pair: {entry['reason']}"
            elif not item["same_type"]:
                item["why"] = f"the current pair's type is {t['path']}, not the laid {path}; " + NO_REMOVAL
            elif not live_as_recorded:
                item["why"] = f"the live item is {item['live']['type']} ({item['live']['length']} bytes), not as recorded"
            elif not entry["type"]:
                item["why"] = f"the current pair's type is withheld: {entry['reason']}"
            elif entry.get("clear"):
                item["why"] = "other analysis data lies in the range"
            else:
                plan_plate(entry, gl.read_comment(bridge, int(a, 16)))
                if not entry["comment"]:
                    item["why"] = entry.get("comment_reason") or "no comment planned"
                else:
                    item["action"] = "refresh-comment"
                    item["refresh"] = dict(entry, refresh=True, clear=None)
        out.append(item)
    return out


def summarize(plan: dict) -> dict:
    entries = plan["entries"]
    planned = [e for e in entries if e["type"]]
    def group_reason(reason: str) -> str:
        for prefix, group in (("the data map flags single-aligned (rule", "single-aligned, rule A or B not met"), ("the data map flags", "map flag"), ("withheld by the data map", "map withhold"),
                              ("the data map class", "map class"), ("conflicting rows", "conflicting rows"),
                              ("source: skeleton placeholder", "source: skeleton placeholder"),
                              ("source: a compiler guard flag", "source: compiler guard flag (no declaration)"),
                              ("source: no release access", "source: no release access"),
                              ("source: the class's paired methods", "source: accesses through this"),
                              ("source:", "source: declaration not usable"),
                              ("no debug record, no code evidence and no source", "no source"),
                              ("a debug record at the prototype address names", "record names another symbol"),
                              ("debug type", "debug type not resolved"), ("the debug records", "records disagree"),
                              ("the debug data says", "debug and code disagree"), ("code evidence", "code evidence unclear"),
                              ("code names", "code type not usable"), ("holds", "changed layout"),
                              ("the globals step decided", "the two steps disagree"),
                              ("the type is", "size"), ("no release size", "size"), ("a zero-length", "size"),
                              ("layout:", "layout disagreement"),
                              ("analysis defined data in the range, and the clear", "clear not allowed"),
                              ("no analysis data in the range now", "globals step lays it"),
                              ("the pointer at", "pointer target"), ("a pointer component", "pointer alignment"),
                              ("code at", "code in range"), ("the range crosses", "block end"),
                              ("name resolution", "name resolution"), ("the write would add", "adds a composite"),
                              ("no release memory", "outside memory")):
            if reason.startswith(prefix):
                return group
        return "other"
    def kind_of(e):
        name = e["type"]["name"]
        if name.endswith("*"):
            return "pointer"
        if "[" in name:
            return "array"
        if name in SCALAR_SIZES:
            return "scalar"
        return "composite"
    withheld = [e for e in entries if e["reason"]]
    by_group = Counter((e["group"] or "none") for e in entries)
    clears = [e for e in planned if e.get("clear")]
    items = [i for e in clears for i in e["clear"]["items"]]
    return {
        "untyped_named_globals": len(entries), "typed_already": plan["not_entries"].get("typed already", 0),
        "with_debug_record": sum(1 for e in entries if e["evidence"]["debug_records"]),
        "with_release_code_evidence": sum(1 for e in entries if e["evidence"]["code"]["release"]),
        "entries_by_group": dict(sorted(by_group.items())),
        "planned": len(planned),
        "planned_without_clear": len(planned) - len(clears),
        "planned_with_clear": len(clears),
        "planned_single_aligned_by_rule": {"A": sum(1 for e in planned if "(rule A)" in e["source"]),
                                           "B": sum(1 for e in planned if "(rule B)" in e["source"])},
        "planned_by_group_kind_block": dict(sorted(Counter(f"{e['group']} {kind_of(e)} {e['block']}"
                                                           + (" clear" if e.get("clear") else "")
                                                           for e in planned).items())),
        "planned_types": dict(sorted(Counter(e["type"]["path"] for e in planned).items())),
        "planned_building_a_table_type": sum(1 for e in planned if e["type"]["builds"]),
        "planned_with_an_accepted_layout": sum(1 for e in planned if "(accepted, " in e["source"]),
        "planned_holding_a_changed_vtable": sum(1 for e in planned if "its vtable differs" in e["source"]),
        "references_predicted": sum(len(e["type"]["references"]) for e in planned),
        "references_into_planned": sum(e["type"]["references_into"] for e in planned),
        "withheld": dict(sorted(Counter(group_reason(e["reason"]) for e in withheld).items())),
        "withheld_by_group": dict(sorted(Counter(f"{e['group'] or 'none'}: {group_reason(e['reason'])}"
                                                 for e in withheld).items())),
        "clear": {"objects": len(clears), "by_group": dict(sorted(Counter(e["group"] for e in clears).items())),
                  "items_by_type": dict(sorted(Counter(i["type"] for i in items).items())),
                  "bytes": sum(e["type"]["length"] for e in clears),
                  "references_removed": sum(len(e["clear"]["references_from"]) for e in clears),
                  "recreated_by_the_type": sum(len(e["clear"]["recreated"]) for e in clears),
                  "re_added": sum(len(e["clear"]["re_add"]) for e in clears),
                  "references_to_the_ranges": sum(sum(e["clear"]["references_to"].values()) for e in clears),
                  "withheld": sum(1 for e in entries if e.get("clear") and not e["type"]),
                  "approved_by_group": dict(sorted(Counter(e["group"] for e in clears
                                                           if e["clear"].get("approved")).items())),
                  "not_approved_by_group": dict(sorted(Counter(e["group"] for e in clears
                                                               if not e["clear"].get("approved")).items()))},
        "source_defects": len(plan["source_defects"]),
        "source_only_before": sum(1 for e in entries if e["group"] == "source"),
        "comments_planned": sum(1 for e in planned if e["comment"] and e["comment"]["before"] != e["comment"]["text"]),
        "changed_layout_classes": len(plan["changed_layouts"]),
        "accepted_layout_classes": len(plan["accepted_layouts"]),
        "vtable_classes_met": {"holds": sum(1 for v in plan["vtable_classes"] if v["holds"]),
                               "withheld": sum(1 for v in plan["vtable_classes"] if not v["holds"])},
        "types_laid_already_contradicted": len(plan["existing_types"]),
        "source_against_applied": {k: (len(v) if isinstance(v, list) else v)
                                   for k, v in plan["source_against_applied"].items()},
        "changed_layout_rows_matching_no_table_type": len(plan["changed_layouts_unmatched"]),
        "stale_types": {"listed": len(plan["stale_types"]),
                        "comment_refresh_planned": sum(1 for x in plan["stale_types"] if x["action"] == "refresh-comment"),
                        "needs_review": sum(1 for x in plan["stale_types"] if x["action"] == "list")},
    }


def plan_markdown(plan: dict) -> str:
    s = plan["summary"]
    lines = [f"# Global types plan: {plan['selection']}", "",
             f"Data map `{plan['data_map_sha256'][:16]}`, function map `{plan['function_map_sha256'][:16]}`, "
             f"layouts `{plan['layouts_sha256'][:16]}`; plan sha256 `{plan['plan_sha256']}`.", ""]
    lines += [f"- {k.replace('_', ' ')}: {v}" for k, v in s.items()]
    planned = [e for e in plan["entries"] if e["type"] and not e.get("clear")]
    if planned:
        lines += ["", "## Planned", "", "| Release | Symbol | Group | Type | Bytes | Block | References | Into |",
                  "|---|---|---|---|---|---|---|---|"]
        lines += [f"| {e['address']} | `{e['symbol']}` | {e['group']} | `{e['type']['path']}` | {e['type']['length']} | "
                  f"{e['block']} | {', '.join(x['to'] for x in e['type']['references']) or '-'} | "
                  f"{e['type']['references_into']} |" for e in planned]
    clear = [e for e in plan["entries"] if e["type"] and e.get("clear")]
    if clear:
        lines += ["", "## Planned over a clear (`--clear`)", "",
                  "| Release | Symbol | Group | Type | Items cleared | References removed / made again / re-added | To | Approved |",
                  "|---|---|---|---|---|---|---|---|"]
        lines += [f"| {e['address']} | `{e['symbol']}` | {e['group']} | `{e['type']['path']}` | "
                  f"{', '.join(i['type'] + '@' + i['address'] for i in e['clear']['items'])} | "
                  f"{len(e['clear']['references_from'])} / {len(e['clear']['recreated'])} / {len(e['clear']['re_add'])} | "
                  f"{sum(e['clear']['references_to'].values())} | {e['clear'].get('approval', '-')} |" for e in clear]
    held = [e for e in plan["entries"] if e.get("clear") and not e["type"]]
    if held:
        lines += ["", "## Clear withheld", "", "| Release | Symbol | Reason |", "|---|---|---|"]
        lines += [f"| {e['address']} | `{e['symbol']}` | {e['reason']} |" for e in held]
    if plan["vtable_classes"]:
        lines += ["", "## Classes whose vtable alone changed", "", "| Class | Slots | Object layout | Evidence |",
                  "|---|---|---|---|"]
        lines += [f"| `{v['class']}` | {v['slots']} | {'holds' if v['holds'] else 'withheld'} | {v['evidence']} |"
                  for v in plan["vtable_classes"]]
    if plan["source_defects"]:
        lines += ["", "## Source declarations the release contradicts (for the user; src/ unchanged)", "",
                  "| Release | Symbol | Declaration | Finding |", "|---|---|---|---|"]
        lines += [f"| {x['address']} | `{x['symbol']}` | {x['declaration']} | {x['finding']} |"
                  for x in plan["source_defects"]]
    sa = plan["source_against_applied"]
    if sa["contradictions"] or sa["spelling"]:
        lines += ["", "## Types laid already that the source declares otherwise (listed, not acted on)", "",
                  "| Release | Symbol | Applied | Source | Declaration |", "|---|---|---|---|---|"]
        lines += [f"| {x['address']} | `{x['symbol']}` | `{x['applied']}` | `{x['source']}` | {x['declaration']} |"
                  for x in sa["contradictions"] + sa["spelling"]]
    if plan["stale_types"]:
        lines += ["", "## Types laid for a pair the data map no longer gives", "",
                  "| Release | Laid | Recorded pair | Current pair | Derived now | Action | Why |", "|---|---|---|---|---|---|---|"]
        lines += [f"| {x['address']} | `{x['laid']['value']}` | {x['recorded_pair']} | {x['current_pair'] or '-'} | "
                  f"{'`' + x['derived']['path'] + '`' if x['derived'] else '-'} | {x['action']} | {x['why'] or '-'} |"
                  for x in plan["stale_types"]]
    if plan["existing_types"]:
        lines += ["", "## Types laid already that the layout check contradicts", "", "| Release | Symbol | Type | Finding |",
                  "|---|---|---|---|"]
        lines += [f"| {x['address']} | `{x.get('symbol', '-')}` | `{x['type']}` | {x['finding']} |"
                  for x in plan["existing_types"]]
    if plan["changed_layouts"]:
        lines += ["", "## Classes whose layout the release changed", "", "| Class | Kind | Sureness | Source |",
                  "|---|---|---|---|"]
        lines += [f"| `{x['class']}` | {x['kind']} | {x['sureness']} | {x['source']} |" for x in plan["changed_layouts"]]
    return "\n".join(lines) + "\n"


def write_plan(root: Path, plan: dict) -> Path:
    out = root / OUT
    out.mkdir(parents=True, exist_ok=True)
    stem = gl.plan_stem(plan["selection"])
    (out / f"{stem}.json").write_text(canonical(plan), encoding="utf-8", newline="\n")
    (out / f"{stem}.md").write_text(plan_markdown(plan), encoding="utf-8", newline="\n")
    return out / f"{stem}.json"


def load_plan(path: Path, root: Path) -> dict:
    plan = json.loads(path.read_text(encoding="utf-8"))
    if plan.get("kind") != PLAN_KIND or plan.get("schema_version") != PLAN_SCHEMA:
        raise Refused(f"{path.name} is not a schema {PLAN_SCHEMA} global types plan")
    if plan.get("program") != gb.RELEASE_PROGRAM:
        raise Refused(f"the plan targets {plan.get('program')!r}; writes go to {gb.RELEASE_PROGRAM} only")
    body = {k: v for k, v in plan.items() if k != "plan_sha256"}
    if sha256_text(canonical(body)) != plan.get("plan_sha256"):
        raise Refused(f"{path.name} does not match its plan_sha256: regenerate it instead of editing it")
    if plan.get("data_map_sha256") != gl.current_map_sha(root):
        raise Refused(f"{path.name} was made from another {gl.DATA_MAP.as_posix()}: replan")
    if plan.get("function_map_sha256") != text_sha(root / FUNCTION_MAP):
        raise Refused(f"{path.name} was made from another {FUNCTION_MAP.as_posix()}: replan")
    if plan.get("approvals_sha256") != text_sha(root / APPROVALS):
        raise Refused(f"{path.name} was made from another {APPROVALS.as_posix()}: replan")
    if plan.get("layouts_sha256") != text_sha(root / LAYOUTS):
        raise Refused(f"{path.name} was made from another {LAYOUTS.as_posix()}: replan")
    return plan


# --- the apply ---------------------------------------------------------------------------------

class Applier(gl.Applier):
    """The globals step's run loop and snapshot; this step's type write, comment and record kinds.
    ``clear``: only the entries planned over a clear, each through ``apply_data_type`` with
    ``clear_existing`` true (the bridge client's clear allowance); without it only the others."""

    def __init__(self, *args, groups=DEFAULT_GROUPS, clear=False, **kwargs):
        super().__init__(*args, **kwargs)
        self.groups = set(groups)
        self.clear = clear

    def run(self) -> None:
        def keep(e):
            if not (e["group"] in self.groups and bool(e.get("clear")) == self.clear):
                return False
            if self.clear and e["type"] and not e["clear"].get("approved"):
                self.not_approved[e["group"]] += 1  # the user's decision covers the list they saw only
                return False
            return True
        self.not_approved = Counter()
        self.plan_entries = self.plan["entries"]
        # the stale types whose type comment is refreshed for the current pair (the type stays)
        refresh = [x["refresh"] for x in self.plan.get("stale_types", []) if x.get("refresh")]
        self.plan = dict(self.plan, entries=[e if keep(e) else dict(e, type=None, comment=None)
                                             for e in self.plan["entries"] + refresh])
        if self.clear:
            held = sorted(e["address"] for e in self.plan_entries if e["address"] in self.only and e["type"]
                          and e.get("clear") and not e["clear"].get("approved"))
            if held:
                raise sg.StopBefore(f"--only {held[0]}: {NOT_APPROVED} ({APPROVALS.as_posix()}): {AFTER_NOTHING}")
            if self.only:  # the counts are for the selection
                self.not_approved = Counter(e["group"] for e in self.plan_entries if e["group"] in self.groups
                                            and e["address"] in self.only and e["type"] and e.get("clear")
                                            and not e["clear"].get("approved"))
        super().run()

    def entry(self, entry: dict) -> bool:
        if not entry["type"]:
            return False
        address = int(entry["address"], 16)
        writes = len(self.would) + len(self.bridge.sent)
        state = gl.audit(self.bridge, gb.RELEASE_PROGRAM, address)
        if state.get("is_code_address") or state.get("is_function_entry"):
            raise sg.StopBefore(f"{entry['address']} holds code now: {AFTER_NOTHING}")
        if gl.function_at(self.bridge, address) is not None:
            raise sg.StopBefore(f"{entry['address']} lies in a function now: {AFTER_NOTHING}")
        if entry.get("refresh"):
            t = entry["type"]
            if state.get("type") != t["name"] or state.get("length") != t["length"]:
                raise sg.StopBefore(f"{entry['address']}: the item is {state.get('type')!r} {state.get('length')!r} "
                                    f"now, the comment refresh is for {t['name']} {t['length']}: {AFTER_NOTHING}")
            self.unchanged["type"] += 1
        elif entry.get("clear"):
            self.clear_type(entry, state)
        else:
            self.type(entry, state)
        if entry["comment"]:
            self.comment(entry)
        return len(self.would) + len(self.bridge.sent) > writes

    def code_in_range(self, entry: dict, address: int, length: int) -> None:
        if entry["block"] != "initialised":
            return
        for w in range(address & ~3, address + length, 4):
            if gl.audit(self.bridge, gb.RELEASE_PROGRAM, w).get("is_code_address") or \
                    gl.function_at(self.bridge, w) is not None:
                raise sg.StopBefore(f"{entry['address']}: code at {hx(w)} in the range now: {AFTER_NOTHING}")

    def type(self, entry: dict, state: dict) -> None:
        address, t = int(entry["address"], 16), entry["type"]
        kind = TYPE_KINDS[entry["group"]]
        if state.get("type") == t["name"] and state.get("length") == t["length"]:
            self.unchanged["type"] += 1
            return
        if state.get("xref_count") != entry["live"]["xref_count"]:
            raise sg.StopBefore(f"{entry['address']}: {state.get('xref_count')} references to it now, the plan saw "
                                f"{entry['live']['xref_count']}: {AFTER_NOTHING}")
        rel_data = gl.DataIndex(gl.read_data(self.bridge, gb.RELEASE_PROGRAM))
        live = rel_data.overlapping(address, t["length"])
        if live:
            raise sg.StopBefore(f"{entry['address']}: defined data {live[0][2]} at {hx(live[0][0])} lies in the range "
                                f"now: {AFTER_NOTHING}")
        inside = sorted(a for a in self.expected["labels"] if address < a < address + t["length"])
        if inside:
            # a label made after the plan: the type would turn it into an offcut
            raise sg.StopBefore(f"{entry['address']}: the label {sorted(self.expected['labels'][inside[0]])[0]} at "
                                f"{hx(inside[0])} lies in the range now: {AFTER_NOTHING}")
        self.code_in_range(entry, address, t["length"])
        segments = [(int(lo, 16), int(hi, 16), n) for lo, hi, n in self.plan["segments"]]
        for ref in t["references"]:
            risk = gl.pointer_risk(self.bridge, int(ref["to"], 16), segments, rel_data)
            if risk:
                raise sg.StopBefore(f"{entry['address']}: the pointer target {ref['to']} is {risk} now: {AFTER_NOTHING}")
        before_refs = {int(x["from"], 16): gl.refs_from(self.bridge, int(x["from"], 16)) for x in t["references"]}
        # the type table, read around every write: it may gain exactly the planned arrays and pointers
        table = table_paths(self.bridge) if not self.dry_run else None
        if table is not None and set(t["builds"]) & table:
            self.unchanged["built type present"] += 1  # an earlier write of this run built it already
            t = dict(t, builds=sorted(set(t["builds"]) - table))
        value = f"{t['name']} ({t['path']}, {t['length']} bytes)"
        item = self.item(entry, kind, value, type_name=t["name"], length=t["length"])
        want = (address, t["length"], t["name"])
        if self.send(item, "apply_data_type", lambda a: gl.ok_type(a, entry), address=entry["address"],
                     type_name=t["name"], clear_existing=False, strict_mode="off") is None:
            self.expected["data"].add(want)
            return
        names.settle(self.bridge)
        back = gl.audit(self.bridge, gb.RELEASE_PROGRAM, address)
        if back.get("type") != t["name"] or back.get("length") != t["length"]:
            raise sg.StopAfter(f"apply_data_type {entry['address']} read back {back.get('type')!r} "
                               f"{back.get('length')!r}: {AFTER_A_WRITE}")
        if back.get("xref_count") != state.get("xref_count"):
            raise sg.StopAfter(f"{entry['address']}: references to it went from {state.get('xref_count')} to "
                               f"{back.get('xref_count')}: {AFTER_A_WRITE}")
        for ref in t["references"]:
            made = gl.refs_from(self.bridge, int(ref["from"], 16))
            new = sorted(set(made) - set(before_refs[int(ref["from"], 16)]))
            if [target for target, _ in new] != [int(ref["to"], 16)]:
                raise sg.StopAfter(f"{entry['address']}: the references from {ref['from']} gained "
                                   f"{[(hx(a), k) for a, k in new]}, planned {ref['to']}: {AFTER_A_WRITE}")
            self.references.append(dict(ref, kinds=sorted({k for _, k in new})))
        self.table_after(entry, table, t)
        self.written.append(item)
        self.expected["data"].add(want)
        self.check(f"after the type at {entry['address']}")

    def table_after(self, entry: dict, table, t: dict) -> None:
        if table is None:
            return
        now = table_paths(self.bridge)
        added, lost = sorted(now - table), sorted(table - now)
        if added != t["builds"] or lost:
            raise sg.StopAfter(f"{entry['address']}: the type table gained {added} and lost {lost}, planned "
                               f"{t['builds']}: {AFTER_A_WRITE}")

    def range_state(self, address: int, length: int) -> tuple[dict, dict]:
        """(references from each address of the range, references to each address) as the plan stores them."""

        froms, tos = {}, {}
        for a in range(address, address + length):
            for target, kind in gl.refs_from(self.bridge, a):
                froms.setdefault(hx(a), []).append([hx(target), kind])
            n = gl.audit(self.bridge, gb.RELEASE_PROGRAM, a).get("xref_count") or 0
            if n:
                tos[hx(a)] = n
        return {k: sorted(v) for k, v in froms.items()}, tos

    def clear_type(self, entry: dict, state: dict) -> None:
        """The type over a clear: every check of ``type`` against the plan, then the range exactly as
        planned (items, neighbours, labels, references from and to every address), one
        ``apply_data_type`` with ``clear_existing`` true (clear and create in one transaction, rolled back
        when the create fails), then the read-back: the item, nothing else in the range, the
        neighbours, the references to every address unchanged, from it exactly those the type makes;
        then the planned re-adds, one ``add_memory_reference`` each."""

        address, t, c = int(entry["address"], 16), entry["type"], entry["clear"]
        n = t["length"]
        kind = TYPE_KINDS[entry["group"]]
        if state.get("type") == t["name"] and state.get("length") == n:
            self.unchanged["type"] += 1
            return
        if state.get("xref_count") != entry["live"]["xref_count"]:
            raise sg.StopBefore(f"{entry['address']}: {state.get('xref_count')} references to it now, the plan saw "
                                f"{entry['live']['xref_count']}: {AFTER_NOTHING}")
        rel_data = gl.DataIndex(gl.read_data(self.bridge, gb.RELEASE_PROGRAM))
        live = [[hx(a), ln, ty] for a, ln, ty in rel_data.overlapping(address, n)]
        planned = [[i["address"], i["length"], i["type"]] for i in c["items"]]
        if live != planned:
            raise sg.StopBefore(f"{entry['address']}: the range holds {live} now, the plan cleared {planned}: "
                                f"{AFTER_NOTHING}")
        if not self.neighbours_as_planned(neighbours(rel_data, address, n), c["neighbours"]):
            raise sg.StopBefore(f"{entry['address']}: the data items next to the range are "
                                f"{neighbours(rel_data, address, n)} now, the plan saw {c['neighbours']}: {AFTER_NOTHING}")
        inside = sorted(a for a in self.expected["labels"] if address < a < address + n)
        if inside:
            raise sg.StopBefore(f"{entry['address']}: the label {sorted(self.expected['labels'][inside[0]])[0]} at "
                                f"{hx(inside[0])} lies in the range now: {AFTER_NOTHING}")
        at_start = sorted(self.expected["labels"].get(address, set()))
        if not set(at_start) <= set(c["labels_at_start"]):
            raise sg.StopBefore(f"{entry['address']}: the labels {at_start} are there now, the plan saw "
                                f"{c['labels_at_start']}: {AFTER_NOTHING}")
        froms, tos = self.range_state(address, n)
        planned_froms = {}
        for ref in c["references_from"]:
            planned_froms.setdefault(ref["from"], []).append([ref["to"], ref["type"]])
        if froms != {k: sorted(v) for k, v in planned_froms.items()} or tos != self.references_to(c, address, n):
            raise sg.StopBefore(f"{entry['address']}: the references from or to the range differ from the plan's "
                                f"(from {froms}, to {tos}): {AFTER_NOTHING}")
        self.code_in_range(entry, address, n)
        segments = [(int(lo, 16), int(hi, 16), x) for lo, hi, x in self.plan["segments"]]
        for ref in t["references"]:
            risk = gl.pointer_risk(self.bridge, int(ref["to"], 16), segments,
                                   gl.DataIndex([d for d in rel_data.items if not address <= d[0] < address + n]))
            if risk:
                raise sg.StopBefore(f"{entry['address']}: the pointer target {ref['to']} is {risk} now: {AFTER_NOTHING}")
        table = table_paths(self.bridge) if not self.dry_run else None
        if table is not None and set(t["builds"]) & table:
            self.unchanged["built type present"] += 1
            t = dict(t, builds=sorted(set(t["builds"]) - table))
        item = self.item(entry, kind, f"{t['name']} ({t['path']}, {n} bytes)", type_name=t["name"], length=n)
        cleared = [dict(self.item(entry, CLEAR, f"{i['type']}, {i['length']} bytes, cleared for {t['name']} "
                                                f"({t['path']}, {n} bytes) at {entry['address']}",
                                  type_name=t["name"], length=n, object=entry["address"]), address=i["address"])
                   for i in c["items"]]
        old = {(int(i["address"], 16), i["length"], i["type"]) for i in c["items"]}
        want = (address, n, t["name"])
        if not self.dry_run:
            # the clear is undone with a refused create only while no other transaction is open
            status = self.bridge.get("analysis_status", gb.RELEASE_PROGRAM)
            if not isinstance(status, dict) or status.get("analyzing") is not False:
                raise sg.StopBefore(f"{entry['address']}: analysis is not idle ({str(status)[:120]}), the clear "
                                    f"waits: {AFTER_NOTHING}")
            self.attempted.extend(cleared)  # recorded with the type even when the write stops the run
        if self.send(item, "apply_data_type", lambda a: gl.ok_type(a, entry), address=entry["address"],
                     type_name=t["name"], clear_existing=True, strict_mode="off") is None:
            self.would.extend(cleared)
            for ref in c["re_add"]:
                self.would.append(dict(self.reference_item(entry, ref), endpoint="add_memory_reference"))
            self.expected["data"] = (self.expected["data"] - old) | {want}
            return
        names.settle(self.bridge)
        back = gl.audit(self.bridge, gb.RELEASE_PROGRAM, address)
        if back.get("type") != t["name"] or back.get("length") != n:
            raise sg.StopAfter(f"apply_data_type {entry['address']} read back {back.get('type')!r} "
                               f"{back.get('length')!r}: {AFTER_A_WRITE}")
        after = gl.DataIndex(gl.read_data(self.bridge, gb.RELEASE_PROGRAM))
        here = after.overlapping(address, n)
        if here != [want] or not self.neighbours_as_planned(neighbours(after, address, n), c["neighbours"]):
            raise sg.StopAfter(f"{entry['address']}: the range reads {here} and its neighbours "
                               f"{neighbours(after, address, n)}, planned {[want]} and {c['neighbours']}: {AFTER_A_WRITE}")
        before_tos = tos
        froms, tos = self.range_state(address, n)
        if tos != before_tos:
            raise sg.StopAfter(f"{entry['address']}: the references to the range changed after the clear: "
                               f"{AFTER_A_WRITE}")
        expected = {}
        for ref in c["recreated"] + [dict(x, type="DATA") for x in c["made_new"]]:
            expected.setdefault(ref["from"], []).append([ref["to"], ref["type"]])
        if froms != {k: sorted(v) for k, v in expected.items()}:
            raise sg.StopAfter(f"{entry['address']}: the references from the range read {froms}, planned {expected} "
                               f"(made again by the type): {AFTER_A_WRITE}")
        for ref in c["recreated"] + c["made_new"]:
            self.references.append({"from": ref["from"], "to": ref["to"], "kinds": ["DATA"]})
        self.table_after(entry, table, t)
        self.written.append(item)
        self.written.extend(cleared)
        self.expected["data"] = (self.expected["data"] - old) | {want}
        for ref in c["re_add"]:
            self.re_add(entry, ref)
        self.check(f"after the type over a clear at {entry['address']}")

    def planned_items(self) -> set:
        """(address, length, type) of every type the plan lays: what a neighbour may have become."""

        if not hasattr(self, "_planned_items"):
            self._planned_items = {(e["address"], e["type"]["length"], e["type"]["name"])
                                   for e in self.plan_entries if e["type"]}
        return self._planned_items

    def neighbours_as_planned(self, now: dict, planned: dict) -> bool:
        for side in ("before", "after"):
            got, want = now[side], planned[side]
            if got != want and (got is None or tuple(got) not in self.planned_items()):
                return False
        return True

    def references_to(self, c: dict, address: int, n: int) -> dict:
        """The references to the range the plan saw plus those the plan's own types made since
        (a pointer component of a planned type, present now, whose value points into the range)."""

        out = dict(c["references_to"])
        for e in self.plan_entries:
            if not e["type"]:
                continue
            laid = (int(e["address"], 16), e["type"]["length"], e["type"]["name"])
            if laid not in self.expected["data"]:
                continue
            for ref in e["type"]["references"] + (e.get("clear") or {}).get("re_add", []):
                if address <= int(ref["to"], 16) < address + n:
                    out[ref["to"]] = out.get(ref["to"], 0) + 1
        return out

    def reference_item(self, entry: dict, ref: dict) -> dict:
        return dict(self.item(entry, REFERENCE, f"to {ref['to']} {ref['type']} operand {ref['operand']} "
                                                f"{ref['source']} (re-added after the clear at {entry['address']})"),
                    address=ref["from"], target=ref["to"])

    def re_add(self, entry: dict, ref: dict) -> None:
        item = self.reference_item(entry, ref)
        answer = self.send(item, "add_memory_reference",
                           lambda a: gb.ok_status(a) and a.get("is_primary") is True,
                           from_address=ref["from"], to_address=ref["to"], ref_type=ref["type"],
                           source_type=ref["source"], operand_index=ref["operand"])
        if answer is None:
            return
        made = gl.refs_from(self.bridge, int(ref["from"], 16))
        if made != [(int(ref["to"], 16), ref["type"])]:
            raise sg.StopAfter(f"add_memory_reference {ref['from']} -> {ref['to']} reads back {made}: {AFTER_A_WRITE}")
        self.written.append(item)
        self.references.append({"from": ref["from"], "to": ref["to"], "kinds": [ref["type"]], "re_added": True})

    def comment(self, entry: dict) -> None:
        address, c = int(entry["address"], 16), entry["comment"]
        current = gl.read_comment(self.bridge, address)
        if current["plate"] == c["text"]:
            self.unchanged["comment"] += 1
            return
        if current["plate"] != c["before"]:
            raise sg.StopBefore(f"{entry['address']}: the plate comment is {current['plate']!r} now, the plan saw "
                                f"{c['before']!r}: {AFTER_NOTHING}")
        item = self.item(entry, TYPE_COMMENT, c["line"])
        if self.send(item, "set_comment", gb.ok_status, address=entry["address"], comment=c["text"],
                     type="plate") is None:
            return
        back = gl.read_comment(self.bridge, address)
        if back["plate"] != c["text"] or {k: v for k, v in back.items() if k != "plate"} != \
                {k: v for k, v in current.items() if k != "plate"}:
            raise sg.StopAfter(f"set_comment {entry['address']} read back {back!r}: {AFTER_A_WRITE}")
        self.written.append(item)


def table_paths(bridge) -> set[str]:
    return {p for found in sg.type_table(bridge, gb.RELEASE_PROGRAM).values() for p, _ in found}


def reads_back(bridge, item: dict) -> bool:
    address = int(item["address"], 16)
    if item["applied"] in TYPE_KINDS.values():
        state = gl.audit(bridge, gb.RELEASE_PROGRAM, address)
        return state.get("type") == item["type_name"] and state.get("length") == item["length"]
    if item["applied"] == CLEAR:
        # the item is gone where the planned type now lies over it
        state = gl.audit(bridge, gb.RELEASE_PROGRAM, int(item["object"], 16))
        return state.get("type") == item["type_name"] and state.get("length") == item["length"]
    if item["applied"] == REFERENCE:
        return any(target == int(item["target"], 16) for target, _ in gl.refs_from(bridge, address))
    return item["value"] in (gl.read_comment(bridge, address)["plate"] or "").split("\n")


def next_report(root: Path, stem: str) -> Path:
    out = root / OUT
    out.mkdir(parents=True, exist_ok=True)
    used = [int(m.group(1)) for p in out.glob(f"{stem}.apply-*.json") if (m := re.search(r"\.apply-(\d+)\.json$", p.name))]
    return out / f"{stem}.apply-{max(used, default=0) + 1:03d}.json"


def clear_allowance(plan: dict, groups, only=frozenset()) -> dict:
    """What the bridge client's clear allowance lets through for this run: each planned (address,
    type) once, and each planned re-added reference."""

    chosen = [e for e in plan["entries"] if e["type"] and e.get("clear") and e["clear"].get("approved")
              and e["group"] in set(groups) and (not only or e["address"] in only)]
    return {"types": frozenset((e["address"], e["type"]["name"]) for e in chosen),
            "references": frozenset((r["from"], r["to"], r["type"]) for e in chosen for r in e["clear"]["re_add"])}


def apply(root: Path, plan_path: Path, bridge, *, dry_run: bool, batch: int | None = None, only=frozenset(),
          check_every: int = CHECK_EVERY, groups=DEFAULT_GROUPS, clear: bool = False, today: str | None = None) -> dict:
    plan = load_plan(plan_path, root)
    unknown = sorted(set(groups) - set(GROUPS))
    if unknown:
        raise Refused(f"--groups: {unknown[0]} is not one of {', '.join(GROUPS)}")
    if not dry_run and clear and bridge.writes is not gb.CLEAR_WRITES:
        raise Refused("--clear needs the bridge client's clear allowance (ghidra_bridge.CLEAR_WRITES)")
    if not clear and bridge.writes is gb.CLEAR_WRITES:
        raise Refused("the clear allowance is for --clear only")
    if not dry_run:
        pending = names.unsaved(names.read_record(root))
        if pending:
            reports = sorted({row["state"].split(" ", 1)[1] for row in pending})
            raise Refused(f"{names.RECORD.as_posix()} holds {len(pending)} unsaved changes ({', '.join(reports)}): "
                          "save and --confirm-saved (or --discard-unsaved) first")
    check = names.preflight(bridge)
    if not check["ok"]:
        raise Refused("preflight failed: " + "; ".join(check["errors"]))
    segments = gl.read_segments(bridge, gb.RELEASE_PROGRAM)
    if [[hx(lo), hx(hi), n] for lo, hi, n in segments] != plan["segments"]:
        raise Refused("the release program's memory blocks differ from the plan's: replan")
    suffix = ".clear" if clear else ""
    out = (root / OUT / f"{plan_path.stem}{suffix}.dry-run.json") if dry_run else next_report(root, plan_path.stem)
    applier = Applier(bridge, plan, None, dry_run, batch, only, check_every, recorded=set(names.read_record(root)),
                      groups=groups, clear=clear)
    stopped = kind = None
    try:
        applier.run()
    except (Stop, gb.BridgeError) as exc:
        stopped, kind = str(exc), type(exc).__name__
    finally:
        # every write sent is recorded unsaved, also one whose read-back stopped the run: a rerun is
        # refused until the report is confirmed (what reads back) or discarded
        if not dry_run:
            done = {(i["address"], i["applied"]) for i in applier.written}
            pending = applier.written + [i for i in applier.attempted if (i["address"], i["applied"]) not in done]
            if pending:
                names.update_record(root, pending, today or _dt.date.today().isoformat(), out.name)
    result = {
        "plan": plan_path.name, "plan_sha256": plan["plan_sha256"], "selection": plan["selection"],
        "groups": sorted(groups), "clear": clear, "dry_run": dry_run, "stopped": stopped, "stop_kind": kind,
        "what_to_do": WHAT_TO_DO.get(kind) if kind else None, "saved": False, "batch": batch,
        "batch_full": applier.batch_full, "only": sorted(only), "entries_changed": applier.changed_entries,
        "checks": applier.checks, "sent": [] if dry_run else bridge.sent, "written": applier.written,
        "would_write": applier.would, "attempted": [] if dry_run else applier.attempted, "remove_by_hand": [],
        "counts": dict(sorted(Counter(w["applied"] for w in (applier.would if dry_run else applier.written)).items())),
        "unchanged": dict(sorted(applier.unchanged.items())), "skipped": applier.skipped,
        "analysis_changes": applier.analysis_changes, "differences_after_the_stop": applier.after_stop,
        "references_made": applier.references,
        NOT_APPROVED.replace(" ", "_"): dict(sorted(getattr(applier, "not_approved", Counter()).items())),
    }
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(canonical(result), encoding="utf-8", newline="\n")
    result["report"] = out.name
    return result


def confirm_saved(root: Path, report_path: Path, bridge, today: str | None = None) -> dict:
    """Rows of writes sent before a stop are kept only where the saved program holds them."""

    result = json.loads(report_path.read_text(encoding="utf-8"))
    done = {(i["address"], i["applied"]) for i in result["written"]}
    rows = names.read_record(root)
    dropped = 0
    for item in result.get("attempted", []):
        key = (item["address"], item["applied"])
        if key not in done and rows.get(key, {}).get("state") == f"unsaved {report_path.name}" \
                and not reads_back(bridge, item):
            del rows[key]
            dropped += 1
    if dropped:
        names.write_record(root, rows)
    try:
        out = names.confirm_saved(root, report_path, bridge, today, reads_back=reads_back)
    except Refused:
        if not dropped:
            raise
        out = {"confirmed": 0, "recorded_after_a_stop": 0, "report": report_path.name}
    out["sent_but_not_in_the_program"] = dropped
    return out


def discard_unsaved(root: Path, report_path: Path, bridge) -> dict:
    result = json.loads(report_path.read_text(encoding="utf-8"))
    present = [f"{i['address']} {i['applied']}" for i in result.get("attempted", []) if reads_back(bridge, i)]
    if present:
        raise Refused(f"{len(present)} writes of {report_path.name} are still in the program "
                      f"({', '.join(present[:10])}): save and --confirm-saved instead")
    rows = names.read_record(root)
    kept = {k: r for k, r in rows.items() if r["state"] != f"unsaved {report_path.name}"}
    names.write_record(root, kept)
    return {"discarded": len(rows) - len(kept), "report": report_path.name}


# --- command line ------------------------------------------------------------------------------

def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--root", type=Path, default=HERE.parents[1])
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--plan", nargs="?", const="", metavar="MODULE")
    mode.add_argument("--layouts", action="store_true", help="write the derived changed-layout list under build/")
    mode.add_argument("--apply", type=Path, metavar="PLAN")
    mode.add_argument("--confirm-saved", type=Path, metavar="REPORT")
    mode.add_argument("--discard-unsaved", type=Path, metavar="REPORT")
    parser.add_argument("--all", action="store_true", help="with --plan: every named global")
    parser.add_argument("--globals-plan", type=Path, default=GLOBALS_PLAN,
                        help="with --plan: the globals step's plan whose clear-list decisions are reused")
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--yes", action="store_true")
    parser.add_argument("--batch", type=int, metavar="N", help="with --apply: stop after N changed entries")
    parser.add_argument("--only", action="append", default=[], metavar="0xADDR")
    parser.add_argument("--check-every", type=int, default=CHECK_EVERY, metavar="N")
    parser.add_argument("--groups", default=",".join(DEFAULT_GROUPS),
                        help=f"with --apply: any of {', '.join(GROUPS)} (globals only with --clear)")
    parser.add_argument("--clear", action="store_true",
                        help="with --apply: only the entries planned over a clear of analysis data (user 2026-11-28)")
    parser.add_argument("--url")
    args = parser.parse_args(argv)
    root = args.root.resolve()
    try:
        if args.layouts:
            rows, _ = gl.load_data_map(root)
            debug, variables = load_debug(root)
            code = Code(root, elfimage.load(root / names.RELEASE_ELF, "release"),
                        elfimage.load(root / PROTOTYPE_ELF, "prototype"), function_rows(root)).scan()
            derived = derive_layouts(code, rows, debug, variables)
            path = root / OUT / "changed-layouts.derived.tsv"
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(layouts_tsv(derived), encoding="utf-8", newline="\n")
            print(f"wrote {path.relative_to(root).as_posix()} ({len(derived)} classes)")
            return 0
        if args.plan is not None:
            if bool(args.plan) == args.all:
                parser.error("--plan takes either a module or --all")
            bridge = gb.Bridge(args.url, read_only=True)
            check = names.preflight(bridge)
            if not check["ok"]:
                raise Refused("preflight failed: " + "; ".join(check["errors"]))
            plan = build_plan(root, bridge, args.plan or None, progress=lambda m: print(m, file=sys.stderr),
                              globals_plan=args.globals_plan)
            path = write_plan(root, plan)
            print(json.dumps(plan["summary"], indent=1))
            print(f"wrote {path.relative_to(root).as_posix()} (plan sha256 {plan['plan_sha256']})")
            return 0
        if args.all:
            parser.error("--all goes with --plan")
        if args.confirm_saved or args.discard_unsaved:
            bridge = gb.Bridge(args.url, read_only=True)
            check = names.preflight(bridge)
            if not check["ok"]:
                raise Refused("preflight failed: " + "; ".join(check["errors"]))
            done = (confirm_saved(root, args.confirm_saved.resolve(), bridge) if args.confirm_saved
                    else discard_unsaved(root, args.discard_unsaved.resolve(), bridge))
            print(json.dumps(done))
            return 0
        if args.dry_run == args.yes:
            print("refused: --apply needs exactly one of --dry-run and --yes", file=sys.stderr)
            return 2
        only = frozenset(hx(int(a, 16)) for a in args.only)
        groups = tuple(g.strip() for g in args.groups.split(",") if g.strip())
        if "globals" in groups and not args.clear:
            raise Refused("--groups globals: the globals step's decisions are laid only over a clear (--clear)")
        if args.clear:
            allowance = clear_allowance(load_plan(args.apply.resolve(), root), groups, only)
            bridge = gb.Bridge(args.url, read_only=args.dry_run, writes=gb.CLEAR_WRITES,
                               clears=allowance["types"], clear_references=allowance["references"])
        else:
            bridge = gb.Bridge(args.url, read_only=args.dry_run, writes=gb.GLOBALTYPES_WRITES)
        result = apply(root, args.apply.resolve(), bridge, dry_run=args.dry_run, batch=args.batch, only=only,
                       check_every=args.check_every, groups=groups, clear=args.clear)
        print(json.dumps({k: result[k] for k in ("report", "dry_run", "groups", "clear", "stopped", "stop_kind",
                                                 "counts", "unchanged", "batch_full", "entries_changed", "checks")},
                         indent=1))
        if result["what_to_do"]:
            print(f"what to do: {result['what_to_do']}")
        return 1 if result["stopped"] else 0
    except (Refused, gb.BridgeError, elfimage.InputRefused) as exc:
        print(f"refused: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
