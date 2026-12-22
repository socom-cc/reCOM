"""Stage 3: name the release's classes from its own RTTI strings (labels and plates only).

    python tools/release/rttinames.py --plan --all            # or --plan --all --check (the reader's proof only)
    python tools/release/rttinames.py --apply build/release/rttinames/plan-all.json --dry-run
    python tools/release/rttinames.py --apply build/release/rttinames/plan-all.json --yes [--batch N] [--only 0x..] [--check-every N]
    python tools/release/rttinames.py --confirm-saved build/release/rttinames/plan-all.apply-001.json
    python tools/release/rttinames.py --discard-unsaved build/release/rttinames/plan-all.apply-001.json

Every Metrowerks RTTI record holds its class name and every vtable points at its record, so the
release names its own classes. The globals step (``globals.py``) named the records and vtables the
data map pairs with a prototype symbol; this step plans a label and a plate for every record and
vtable it left unlabelled whose class the release's own string gives. ``--plan`` reads both ELF
files, ``docs/release/function-map.tsv`` (function extents), ``docs/release/data-map.tsv`` and
``settled-data.tsv`` (why a row was left) and, read-only, both Ghidra programs; nothing is written
to Ghidra. ``--apply`` sends ``create_label`` and ``set_comment`` to ``SCUS_971.34`` only (the
globals step's writes and checks; no type, nothing cleared, never a save).

The reader (proved on the prototype, whose ``__RTTI__`` symbols it must find exactly):

* **A record** is an 8-aligned word pair ``{name, bases}`` outside every function: ``name`` a
  4-aligned pointer, the only word of the image pointing there, to a NUL-terminated C++ class name
  that starts after a NUL (letters, digits, ``_ : < > , @ * &`` and blanks), and not itself a
  record (a vtable's first word points at a record: that pair is no record); ``bases`` 0 or a
  pointer to a list of ``{record, this-offset}`` pairs ended by a 0 word, each a record. A record
  counts when a vtable points at it, a base list names it, or code takes its address and a record
  of the same class name counts otherwise (a local copy used by ``dynamic_cast`` or a throw); a
  ``{char *, 0}`` pair that only code uses (``"DISCONNECT"``, ``"ChatRecipient"``) is no record.
* **A vtable** is a word pointing at a counted record, followed by its this-offset (0 for the
  primary table, negative for a secondary one) and slots: function starts, or a 0 that a function
  start follows (``globaltypes.vtable_pairs`` reads both executables' tables with this reader and
  gives each its full extent, trailing pure virtuals included); a secondary table follows its
  primary's slots and belongs to its group. The prototype gives a group one ``__vt__`` symbol whose
  size covers the secondary tables too, so a secondary table gets no label of its own.

Spelling: ``__RTTI__<class>`` and ``__vt__<class>`` with the class mangled as the prototype's
symbols mangle it; the RTTI string spells templates ``std::list<C2D *, std::allocator<C2D *>>``
and unnamed namespaces ``@unnamed@zui_skb_cpp@``. A string is spelled only with the features the
prototype's own records show (nested names, templates of builtins, named types and pointers, an
unnamed namespace first); anything else is withheld. The readable label (``X::__RTTI``,
``X::__vt``) comes from a debug variable record in the prototype program; it is planned only where
the prototype program holds it for that class, as the globals step carried it.

Another lane (``--lane apache-proto``): the reader is proved on the same symbols (``support/socom.elf``,
the only executable that has them); the lane's reference (``SCUS_971.34``, read with the same reader)
says which classes are new; and the step may run before the lane has a data map.
"""
from __future__ import annotations

import argparse
import bisect
import datetime as _dt
import json
import re
import sys
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path

HERE = Path(__file__).resolve().parent
if str(HERE) not in sys.path:
    sys.path.insert(0, str(HERE))

import dataflow  # noqa: E402
import datapair  # noqa: E402
import elfimage  # noqa: E402
import ghidra_bridge as gb  # noqa: E402
import globals as gl  # noqa: E402
import lane as lanes  # noqa: E402
import mips  # noqa: E402
import mwmangle as mw  # noqa: E402
import names  # noqa: E402
import signatures as sg  # noqa: E402
from names import Refused, Stop, canonical, hx, sha256_text  # noqa: E402

FUNCTION_MAP = Path("docs/release/function-map.tsv")
PROTOTYPE_ELF = Path("support/socom.elf")
OUT = Path("build/release/rttinames")
PLAN_KIND = "socom-release-rttinames-plan"
PLAN_SCHEMA = 1
# record kinds of this step (the globals step's paired rows are data-label, data-label-mangled, data-comment)
LABEL, SECOND, COMMENT = "data-label-rtti", "data-label-rtti-second", "data-comment-rtti"
KINDS = (LABEL, SECOND, COMMENT)
COMMENT_PREFIX = "Name from the release's own RTTI string "
CHECK_EVERY = gl.CHECK_EVERY
# The reader's proof, whatever the lane: the executable with symbols and the map with its extents.
PROOF_MAP = FUNCTION_MAP
OWN, REFERENCE = "release", "prototype"  # how plates, reasons and the record name the two sides
RELEASE_GP: int | None = 0x494670  # what the release entry function moves into gp (stage3-globals.md)
NAME = re.compile(rb"[A-Za-z_@][A-Za-z0-9_:<>, @*&]*\0")
MAX_NAME = 256
MAX_BASES = 64
MIN_OFFSET = -0x10000  # a secondary table's this-offset lies in (MIN_OFFSET, 0)


def use_lane(name: str | None):
    """Run this step for another lane (globals.use_lane): its map, scratch folder, programs and words."""

    global FUNCTION_MAP, OUT, OWN, REFERENCE, COMMENT_PREFIX, RELEASE_GP
    which = gl.use_lane(name)
    FUNCTION_MAP, OUT = which.map_tsv, which.scratch / "rttinames"
    release = which is lanes.RELEASE
    OWN, REFERENCE = ("release", "prototype") if release else (which.target_words, which.reference_words)
    COMMENT_PREFIX = f"Name from the {OWN}'s own RTTI string "
    RELEASE_GP = 0x494670 if release else None  # None: read from the entry function (entry_gp)
    return which


# --- reading an image ---------------------------------------------------------------------------

@dataclass
class Record:
    address: int
    name: str
    name_address: int
    bases: list = field(default_factory=list)  # [(record address, this-offset)]
    evidence: list = field(default_factory=list)  # vtable | base | code


@dataclass
class Table:
    address: int
    record: int
    name: str
    offset: int  # the this-adjustment word, signed
    slots: list = field(default_factory=list)  # slot targets (0: a pure virtual)
    primary: int | None = None  # the group's primary table (None: this is the primary)

    @property
    def end(self) -> int:
        return self.address + 8 + 4 * len(self.slots)


def signed(word: int) -> int:
    return word - (1 << 32) if word & 0x80000000 else word


def name_at(image, address: int) -> str | None:
    """A C++ class name at ``address``: NUL-terminated, starting after a NUL (or the image start)."""

    if not image.contains(address):
        return None
    offset = address - image.base
    match = NAME.match(image.data, offset, offset + MAX_NAME)
    if not match or (offset and image.data[offset - 1] != 0):
        return None
    return match.group(0)[:-1].decode("ascii")


class Spans:
    """Function extents: is an address inside one?"""

    def __init__(self, spans):
        self.spans = sorted(spans)
        self.starts = [s for s, _ in self.spans]
        self.entries = frozenset(self.starts)

    def holds(self, address: int) -> bool:
        k = bisect.bisect_right(self.starts, address) - 1
        return k >= 0 and self.spans[k][0] <= address < self.spans[k][0] + self.spans[k][1]


def code_addresses(image, spans: Spans, gp: int | None) -> Counter:
    """Addresses code takes whole (``addiu``/``ori`` on a high half, ``$gp`` plus an offset), counted."""

    words = mips.words_of(image.data)
    out: Counter = Counter()
    for start, size in spans.spans:
        first, count = (start - image.base) // 4, size // 4
        if first < 0 or count <= 0 or first + count > len(words):
            continue
        for ref in dataflow.references(words, first, count, image.base, gp):
            if ref.kind == "addr":
                out[ref.address] += 1
    return out


def pointers_to(words, base: int, end: int) -> dict[int, list[int]]:
    out: dict[int, list[int]] = defaultdict(list)
    for index, word in enumerate(words):
        if base <= word < end:
            out[word].append(base + 4 * index)
    return out


def find_records(image, spans: Spans, code: Counter) -> dict[int, Record]:
    """The image's RTTI records (see the module text)."""

    words = mips.words_of(image.data)
    pointed = pointers_to(words, image.base, image.end)
    candidates: dict[int, tuple[str, int]] = {}
    for index in range(0 if image.base % 8 == 0 else 1, len(words) - 1, 2):  # 8-aligned pairs
        address = image.base + 4 * index
        target = words[index]
        if target & 3 or len(pointed.get(target, ())) != 1 or spans.holds(address):
            continue
        name = name_at(image, target)
        if name:
            candidates[address] = (name, words[index + 1])
    # a pair whose name pointer is another candidate is a vtable (or a pointer to a record)
    candidates = {a: v for a, v in candidates.items() if image.word(a) not in candidates}
    records: dict[int, Record] = {}
    for address, (name, bases) in candidates.items():
        listed = base_list(image, bases)
        if listed is not None:
            records[address] = Record(address, name, image.word(address), listed)
    while True:  # a base list must name records only
        bad = [a for a, r in records.items() if any(b not in records for b, _ in r.bases)]
        if not bad:
            break
        for a in bad:
            del records[a]
    tables = table_words(image, records, pointed, spans)
    named_by_base = {b for r in records.values() for b, _ in r.bases}
    for r in records.values():
        if r.address in tables:
            r.evidence.append("vtable")
        if r.address in named_by_base:
            r.evidence.append("base")
    proven = {r.name for r in records.values() if r.evidence}
    out = {}
    for r in records.values():
        if code.get(r.address):
            r.evidence.append("code")
        if r.evidence and (r.evidence != ["code"] or r.name in proven):
            out[r.address] = r
    return out


def base_list(image, address: int) -> list | None:
    if address == 0:
        return []
    if address & 3 or not image.contains(address):
        return None
    out = []
    for k in range(MAX_BASES):
        at = address + 8 * k
        if at + 4 > image.end:
            return None
        record = image.word(at)
        if record == 0:
            return out
        if at + 8 > image.end:
            return None
        out.append((record, signed(image.word(at + 4))))
    return None


def table_words(image, records, pointed, spans: Spans) -> set[int]:
    """Records some vtable-shaped word pair points at: {record, this-offset, function start}."""

    out = set()
    for record in records:
        for at in pointed.get(record, ()):
            if at in records or at + 12 > image.end or spans.holds(at):
                continue
            if MIN_OFFSET < signed(image.word(at + 4)) <= 0 and image.word(at + 8) in spans.entries:
                out.add(record)
    return out


def slot_end(words, index: int, entries, taken=frozenset(), base: int = 0) -> int:
    """The end of a slot run from ``index``: function starts, and runs of 0 (pure virtuals) that a
    function start follows. The run stops before an address code takes (``taken``: another object
    starts there, such as a vtable without RTTI, ``{0, 0, slots}``). Trailing pure virtuals cannot be
    told from padding and are not read."""

    end = index
    while end < len(words):
        if end > index and base + 4 * end in taken:
            return end
        if words[end] in entries:
            end += 1
            continue
        zeros = end
        while zeros < len(words) and words[zeros] == 0 and not (zeros > end and base + 4 * zeros in taken):
            zeros += 1
        if zeros == end or zeros >= len(words) or words[zeros] not in entries or base + 4 * zeros in taken:
            return end
        end = zeros
    return end


def find_tables(image, records: dict[int, Record], spans: Spans, code=frozenset()) -> dict[int, Table]:
    """Every vtable pointing at a counted record, with its slots; secondary tables in their group.
    ``code``: the addresses code takes (``code_addresses``), which end a slot run."""

    words = mips.words_of(image.data)
    pointed = pointers_to(words, image.base, image.end)
    out: dict[int, Table] = {}
    for record in sorted(records):
        for at in pointed.get(record, ()):
            if at % 4 or at in records or at + 12 > image.end or spans.holds(at):
                continue
            offset = signed(image.word(at + 4))
            if not (MIN_OFFSET < offset <= 0):
                continue
            index = (at - image.base) // 4 + 2
            end = slot_end(words, index, spans.entries, code, image.base)
            if end == index and not (index + 1 < len(words) and words[index] == record
                                     and MIN_OFFSET < signed(words[index + 1]) < 0):
                continue  # no slot, and no secondary table of the class right after it
            out[at] = Table(at, record, records[record].name, offset, list(words[index:end]))
    # a secondary table follows the slots of its primary (or of an earlier secondary of the group)
    for address in sorted(out):
        t = out[address]
        if t.offset < 0:
            before = next((o for o in out.values() if o.end == address and o.name == t.name), None)
            if before is not None:
                t.primary = before.primary or before.address
    return out


# --- spelling ------------------------------------------------------------------------------------

BUILTIN_WORDS = {"void": "v", "bool": "b", "char": "c", "short": "s", "int": "i", "long": "l", "long long": "x",
                 "float": "f", "double": "d", "long double": "r", "wchar_t": "w"}
WORD_OF = {code: word for word, code in BUILTIN_WORDS.items()}


def rtti_text(components: list[dict]) -> str:
    """The RTTI string of a qualified class name (``std::list<C2D *, std::allocator<C2D *>>``)."""

    return "::".join(_component_text(c) for c in components)


def _component_text(component: dict) -> str:
    if "unnamed" in component:
        return f"@unnamed@{component['unnamed']}@"
    if "local" in component:
        raise mw.MangleError("a local class: the prototype's records show no spelling for one")
    text = component["name"]
    if "args" in component:
        text += "<" + ", ".join(_argument_text(a) for a in component["args"]) + ">"
    return text


def _argument_text(node: dict) -> str:
    if node["t"] == "value":
        return node["value"]
    return _type_text(node)


def _type_text(node: dict) -> str:
    cv = " ".join(mw.CV_WORDS[c] for c in node.get("cv", ""))
    kind = node["t"]
    if kind == "pointer":
        inner = _type_text(node["to"])
        return f"{inner} *" + (f" {cv}" if cv else "")
    if kind == "builtin":
        base = WORD_OF.get(node["code"])
        if base is None:
            raise mw.MangleError(f"the builtin {node['code']!r} has no RTTI spelling")
        if "sign" in node:
            base = f"{mw.SIGNS[node['sign']]} {base}"
    elif kind == "named":
        base = rtti_text(node["name"])
    else:
        raise mw.MangleError(f"a {kind} template argument: no RTTI spelling")
    return f"{cv} {base}" if cv else base


class _Text:
    def __init__(self, text: str):
        self.text, self.pos = text, 0

    def peek(self, word: str) -> bool:
        return self.text.startswith(word, self.pos)

    def take(self, word: str) -> None:
        if not self.peek(word):
            raise mw.MangleError(f"expected {word!r} at {self.pos} of {self.text!r}")
        self.pos += len(word)

    def identifier(self) -> str:
        match = re.compile(r"[A-Za-z_][A-Za-z0-9_]*").match(self.text, self.pos)
        if not match:
            raise mw.MangleError(f"expected a name at {self.pos} of {self.text!r}")
        self.pos = match.end()
        return match.group()


def parse_rtti(text: str) -> list[dict]:
    """The qualified name an RTTI string spells, as ``mwmangle`` components."""

    reader = _Text(text)
    components = _qualified(reader)
    if reader.pos != len(text):
        raise mw.MangleError(f"{text!r}: unread text from {reader.pos}")
    return components


def _qualified(reader: _Text) -> list[dict]:
    out = [_component(reader)]
    while reader.peek("::"):
        reader.take("::")
        out.append(_component(reader))
    return out


def _component(reader: _Text) -> dict:
    if reader.peek("@unnamed@"):
        reader.take("@unnamed@")
        file = reader.identifier()
        reader.take("@")
        return {"unnamed": file}
    out: dict = {"name": reader.identifier()}
    if reader.peek("<"):
        reader.take("<")
        args = [_argument(reader)]
        while reader.peek(", "):
            reader.take(", ")
            args.append(_argument(reader))
        reader.take(">")
        out["args"] = args
    return out


def _argument(reader: _Text) -> dict:
    match = re.compile(r"-?\d+").match(reader.text, reader.pos)
    if match and reader.text[match.end():match.end() + 1] in (",", ">"):
        reader.pos = match.end()
        return {"t": "value", "value": match.group()}
    node = _base(reader)
    while reader.peek(" *"):
        reader.take(" *")
        node = {"t": "pointer", "to": node}
        cv = ""
        while reader.peek(" const") or reader.peek(" volatile"):
            word = "const" if reader.peek(" const") else "volatile"
            reader.take(" " + word)
            cv += "C" if word == "const" else "V"
        if cv:
            node["cv"] = cv
    return node


def _base(reader: _Text) -> dict:
    cv = ""
    while reader.peek("const ") or reader.peek("volatile "):
        word = "const" if reader.peek("const ") else "volatile"
        reader.take(word + " ")
        cv += "C" if word == "const" else "V"
    sign = None
    for word, code in (("unsigned ", "U"), ("signed ", "S")):
        if reader.peek(word):
            reader.take(word)
            sign = code
    for word in sorted(BUILTIN_WORDS, key=len, reverse=True):
        end = reader.pos + len(word)
        if reader.peek(word) and not re.match(r"[A-Za-z0-9_]", reader.text[end:end + 1]):
            reader.take(word)
            node = {"t": "builtin", "code": BUILTIN_WORDS[word]}
            if sign:
                if node["code"] not in mw.SIGNABLE:
                    raise mw.MangleError(f"{word} cannot be signed or unsigned")
                node["sign"] = sign
            break
    else:
        if sign:
            raise mw.MangleError("a sign without a builtin")
        node = {"t": "named", "name": _qualified(reader)}
    if cv:
        node["cv"] = cv
    return node


def features(components: list[dict]) -> set[str]:
    """What a spelling uses: nested, unnamed, unnamed-inner, template, value, pointer, builtin, named,
    signed, cv (the kinds of name the prototype's records must show before the step spells one)."""

    out = set()
    if len(components) > 1:
        out.add("nested")
    for k, c in enumerate(components):
        if "unnamed" in c:
            out.add("unnamed" if k == 0 else "unnamed-inner")
        if "local" in c:
            out.add("local")
        for a in c.get("args", ()):
            out.add("template")
            out |= _argument_features(a)
    return out


def _argument_features(node: dict) -> set[str]:
    out = {"cv"} if node.get("cv") else set()
    if node["t"] == "value":
        return out | {"value"}
    if node["t"] == "pointer":
        return out | {"pointer"} | _argument_features(node["to"])
    if node["t"] == "builtin":
        return out | {"builtin"} | ({"signed"} if "sign" in node else set())
    return out | {"named"} | {"in-" + f for f in features(node["name"])}


def mangled_class(text: str) -> str:
    """The mangled qualified name of an RTTI string; raises ``MangleError`` unless it round-trips."""

    components = parse_rtti(text)
    mangled = mw.mangle_qualified(components)
    back = mw.parse_symbol(mw.RTTI + "__" + mangled)
    if back.get("kind") != "rtti" or mw.mangle(back) != mw.RTTI + "__" + mangled or rtti_text(back["class"]) != text:
        raise mw.MangleError(f"{text!r} does not round-trip through {mangled!r}")
    return mangled


def label_class(label: str) -> tuple[str, str] | None:
    """(kind, the class as the RTTI string spells it) of a record or vtable label, else None."""

    for prefix, kind in ((mw.RTTI + "__", "rtti"), (mw.VTABLE + "__", "vtable")):
        if label.startswith(prefix):
            try:
                parsed = mw.parse_symbol(label)
                if parsed.get("kind") == kind:
                    return kind, rtti_text(parsed["class"])
            except mw.MangleError:
                return kind, "?" + label[len(prefix):]
            return kind, "?" + label[len(prefix):]
    for suffix, kind in (("::" + mw.RTTI, "rtti"), ("::" + mw.VTABLE, "vtable")):
        if label.endswith(suffix):
            return kind, readable_to_rtti(label[:-len(suffix)])
    return None


def readable_text(text: str) -> str:
    """The prototype program's readable spelling of a class: the RTTI string without blanks."""

    return text.replace(" ", "")


def readable_to_rtti(text: str) -> str:
    """Undo ``readable_text`` for a comparison: blanks after commas and before a pointer star."""

    return re.sub(r"(?<=[^\s*])\*", " *", text.replace(",", ", "))


# --- both images ---------------------------------------------------------------------------------

def read_function_map(root: Path, path: Path | None = None) -> list[dict]:
    lines = (root / (path or FUNCTION_MAP)).read_text(encoding="utf-8").splitlines()
    header = lines[0].split("\t")
    return [dict(zip(header, line.split("\t"))) for line in lines[1:]]


NOT_CODE = "not-code"  # the owner label of map entries that are data taken for a function (starts.NOT_CODE)


def spans_of(fmap_rows: list[dict], side: str) -> Spans:
    """The extents of one side's functions; on the target's side without the map entries that are data."""

    out = set()
    for row in fmap_rows:
        if side == "release" and row.get("owner_file") == NOT_CODE:
            continue
        a, n = row[f"{side}_address"], row[f"{side}_size"]
        if a not in ("-", "") and n not in ("-", "", "0"):
            out.add((int(a, 16), int(n)))
    return Spans(out)


class Side:
    """One executable's records and vtables."""

    def __init__(self, image, spans: Spans, gp: int | None):
        self.image, self.spans = image, spans
        self.code = code_addresses(image, spans, gp)
        self.records = find_records(image, spans, self.code)
        self.tables = find_tables(image, self.records, spans, self.code)

    def groups(self) -> dict[int, list[Table]]:
        out: dict[int, list[Table]] = defaultdict(list)
        for t in sorted(self.tables.values(), key=lambda t: t.address):
            out[t.primary or t.address].append(t)
        return dict(out)


def spelled_or_none(text: str) -> str | None:
    try:
        return mangled_class(text)
    except mw.MangleError:
        return None


def cross_check(side: Side, image) -> dict:
    """The reader against the prototype's own symbols: every ``__RTTI__`` symbol a record of that
    class and no other record; every ``__vt__`` symbol with an RTTI word the start of a primary table
    of that class whose group ends inside the symbol (only trailing 0 words may be left unread); no
    table outside a ``__vt__`` symbol."""

    rtti = {s.address: s.name for s in image.symbols if s.name.startswith(mw.RTTI + "__")}
    vt = {s.address: s for s in image.symbols if s.name.startswith(mw.VTABLE + "__")}
    missed = sorted(set(rtti) - set(side.records))
    extra = sorted(set(side.records) - set(rtti))
    spelled = sorted(a for a in rtti if a in side.records and
                     spelled_or_none(side.records[a].name) != rtti[a][len(mw.RTTI) + 2:])
    groups = side.groups()
    exact, short, wrong, without_rtti = 0, [], [], []
    for a, s in sorted(vt.items()):
        if image.word(a) == 0:
            without_rtti.append(s.name)
            continue
        g = groups.get(a)
        end = max(t.end for t in g) if g else None
        if not g or g[0].offset != 0 or spelled_or_none(g[0].name) != s.name[len(mw.VTABLE) + 2:] or end > a + s.size:
            wrong.append(s.name)
        elif end < a + s.size:
            if any(image.word(x) for x in range(end, a + s.size, 4)):
                wrong.append(s.name)
            else:
                short.append(f"{s.name} ({(a + s.size - end) // 4} trailing 0)")
        else:
            exact += 1
    outside = sorted(t.address for t in side.tables.values()
                     if not any(v.address <= t.address < v.address + v.size for v in vt.values()))
    return {"rtti_symbols": len(rtti), "records": len(side.records), "missed": [hx(a) for a in missed],
            "extra": [hx(a) for a in extra], "spelling_differs": [hx(a) for a in spelled],
            "record_evidence": dict(sorted(Counter("+".join(r.evidence) for r in side.records.values()).items())),
            "vt_symbols": len(vt), "vt_without_rtti": without_rtti, "groups_exact": exact,
            "groups_short_by_trailing_zeros": short, "groups_wrong": wrong,
            "tables": len(side.tables), "secondary_tables": sum(1 for t in side.tables.values() if t.primary),
            "tables_outside_a_symbol": [hx(a) for a in outside],
            "ok": not (missed or extra or spelled or wrong or outside)}


def prototype_features(side: Side) -> set[str]:
    out: set[str] = set()
    for r in side.records.values():
        out |= features(parse_rtti(r.name))
    return out


def entry_gp(image, fmap: list[dict], side: str) -> int:
    """The value the image's entry function moves into $gp."""

    size = next((int(r[f"{side}_size"]) for r in fmap if r[f"{side}_address"] == hx(image.entry)), 448)
    gp = datapair.gp_of(image, mips.words_of(image.data), size)
    if gp is None:
        raise Refused(f"no value of $gp found in the entry function at {hx(image.entry)}")
    return gp


def read_proof(root: Path, prototype_image=None) -> Side:
    """The prototype's side, whose symbols prove the reader (``cross_check``)."""

    prototype_image = prototype_image or elfimage.load(root / PROTOTYPE_ELF, "prototype")
    gp_p = next((s.address for s in prototype_image.symbols if s.name == "_gp" and s.address), None)
    return Side(prototype_image, spans_of(read_function_map(root, PROOF_MAP), "prototype"), gp_p)


def read_sides(root: Path, release_image=None, prototype_image=None) -> tuple[Side, Side, list[dict], Side]:
    """(the lane's target, its reference, the function map, the side that proves the reader)."""

    fmap, which = read_function_map(root), names.LANE
    release_image = release_image or elfimage.load(root / names.RELEASE_ELF, names.RELEASE_ROLE)
    gp = RELEASE_GP if RELEASE_GP is not None else entry_gp(release_image, fmap, "release")
    release, proof = Side(release_image, spans_of(fmap, "release"), gp), read_proof(root, prototype_image)
    if which is lanes.RELEASE:
        return release, proof, fmap, proof
    image = elfimage.load(root / which.reference, which.reference_role)
    known = Side(image, spans_of(fmap, "prototype"), entry_gp(image, fmap, "prototype"))
    return release, known, fmap, proof


# --- the plan ------------------------------------------------------------------------------------

def map_rows_by_release(rows: list[dict]) -> dict[int, list[dict]]:
    out: dict[int, list[dict]] = defaultdict(list)
    for row in rows:
        if row["release_address"] not in ("-", ""):
            out[int(row["release_address"], 16)].append(row)
    return dict(out)


def settled_by_release(root: Path) -> dict[int, list[dict]]:
    out: dict[int, list[dict]] = defaultdict(list)
    path = root / gl.SETTLED
    if not path.is_file():
        return {}
    lines = path.read_text(encoding="utf-8").splitlines()
    header = lines[0].split("\t")
    for line in lines[1:]:
        row = dict(zip(header, line.split("\t")))
        if row.get("release", "-") not in ("-", "removed", ""):
            out[int(row["release"], 16)].append(row)
    return dict(out)


def pair_class(row: dict) -> str | None:
    """The class a data-map row's prototype symbol names (``__RTTI__``/``__vt__``), else None."""

    found = label_class(row["prototype_symbol"]) if row["prototype_symbol"] not in ("", "-") else None
    return found[1] if found else None


def why_left(name: str, kind: str, rows_here: list[dict], settled_here: list[dict], prototype_names: set,
             mapped: bool = True) -> dict:
    """Why the globals step left a record or table unlabelled, and the plate's parenthesis.
    ``mapped``: the lane has a data map."""

    what = "record" if kind == "rtti" else "vtable"
    other = [(r, pair_class(r)) for r in rows_here if pair_class(r) not in (None, name)]
    same = [r for r in rows_here if pair_class(r) == name]
    new = name not in prototype_names
    if other:
        row, cls = other[0]
        reason = (f"the data map pairs it with {row['prototype_symbol']} ({row['class']}"
                  + (f", withheld: {row['withhold']}" if row["withhold"] not in ("-", "") else "") + ")")
        note = f"the data map's pair is {cls}; the string decides"
        category = "wrong pair"
    elif same:
        row = same[0]
        flags = row["flags"] if row["flags"] not in ("-", "") else "none"
        reason = (f"the data map's pair {row['prototype_symbol']} is {row['class']}, withheld: {row['withhold']}"
                  if row["withhold"] not in ("-", "") else
                  f"the data map's pair {row['prototype_symbol']} ({row['class']}, flags {flags}) was not named")
        note = f"the data map's pair is {name} too, withheld there"
        category = "pair withheld"
    elif rows_here:
        row = rows_here[0]
        reason = f"a data-map row of class {row['class']} (code uses the address; no pair)"
        category = "map row " + row["class"]
        note = None
    else:
        reason = f"no data-map row (the pairing found no {REFERENCE} {what} for it)" if mapped else \
            "the lane has no data map yet"
        category = "missed"
        note = None
    if note is None:
        note = f"no {REFERENCE} counterpart" if new else \
            f"the {REFERENCE} has the class; " + (f"the data map paired no {what} here" if mapped else "no data map yet")
    if new:
        category = "new class" if category in ("missed",) or category.startswith("map row") else category
    if settled_here:
        reason += "; settled-data.tsv: " + "; ".join(f"{s['prototype']} {s['basis']}" for s in settled_here)
    return {"category": category, "reason": reason, "plate_note": note, "new_class": new}


def plate_text(entry: dict) -> str:
    where = "" if entry["kind"] == "rtti" else f" at {entry['record']}"
    return f'{COMMENT_PREFIX}"{entry["class"]}"{where} ({entry["why"]["plate_note"]})'


def build_plan(root: Path, bridge, release_image=None, prototype_image=None, sides=None, progress=None) -> dict:
    say = progress or (lambda message: None)
    mapped = names.LANE is lanes.RELEASE or (root / gl.DATA_MAP).is_file()  # a later lane may name classes first
    rows, map_sha = gl.load_data_map(root) if mapped else ([], "")
    sides = sides or read_sides(root, release_image, prototype_image)
    release, prototype = sides[:2]
    proof = sides[3] if len(sides) > 3 else prototype
    check = cross_check(proof, proof.image)
    if not check["ok"]:
        raise Refused(f"the reader does not find the prototype's records and tables exactly: {canonical(check)[:600]}")
    proven = prototype_features(proof)
    prototype_names = {r.name for r in prototype.records.values()}
    say("reading the release program")
    segments = gl.read_segments(bridge, gb.RELEASE_PROGRAM)
    rel_data = gl.DataIndex(gl.read_data(bridge, gb.RELEASE_PROGRAM))
    rel_labels = gl.read_labels(bridge, gb.RELEASE_PROGRAM)
    pro_labels = gl.read_labels(bridge, gb.PROTOTYPE_PROGRAM)
    functions = names.function_list(bridge, gb.RELEASE_PROGRAM)
    function_names = {f["name"] for f in functions.values()}
    holders: dict[str, set[int]] = defaultdict(set)
    for a, ls in rel_labels.items():
        for n in ls:
            holders[n].add(a)
    pro_label_names = {n for ls in pro_labels.values() for n in ls}
    by_release = map_rows_by_release(rows)
    settled = settled_by_release(root)
    items = [("rtti", r.address, r) for r in release.records.values()] + \
            [("vtable", t.address, t) for t in release.tables.values()]
    inventory, entries = [], []
    for kind, address, x in sorted(items, key=lambda i: i[1]):
        stored = rel_labels.get(address, [])
        found = [c for c in (label_class(n) for n in stored) if c and c[0] == kind]
        row = {"address": hx(address), "kind": kind, "class": x.name, "labels": stored}
        if kind == "vtable":
            row.update(record=hx(x.record), offset=x.offset, slots=len(x.slots),
                       primary=hx(x.primary) if x.primary else None)
        else:
            row.update(evidence=x.evidence, bases=[hx(b) for b, _ in x.bases])
        if found:
            row["state"] = "labelled right" if all(c[1] == x.name for c in found) else "labelled with another class"
            if row["state"] != "labelled right":
                row["label_classes"] = sorted({c[1] for c in found})
        elif kind == "vtable" and x.primary:
            row["state"] = "secondary"
        elif stored:
            row["state"] = "another label"
        else:
            row["state"] = "unlabelled"
        inventory.append(row)
        if row["state"] in ("unlabelled", "another label"):
            entries.append(new_entry(kind, address, x, by_release.get(address, []), settled.get(address, []),
                                     prototype_names, mapped))
    say(f"{len(entries)} records and tables to decide")
    for entry in entries:
        decide(entry, bridge, release, proven, segments, rel_data, rel_labels, holders, pro_label_names,
               function_names)
    plan = {
        "kind": PLAN_KIND, "schema_version": PLAN_SCHEMA, "program": gb.RELEASE_PROGRAM, "selection": "--all",
        "data_map_sha256": map_sha, "function_map_sha256": text_sha(root / FUNCTION_MAP),
        "settled_sha256": text_sha(root / gl.SETTLED),
        "segments": [[hx(lo), hx(hi), n] for lo, hi, n in segments],
        "prototype_check": check, "prototype_features": sorted(proven),
        "inventory": inventory, "entries": entries,
    }
    plan["summary"] = summarize(plan)
    plan["plan_sha256"] = sha256_text(canonical(plan))
    return plan


def text_sha(path: Path) -> str:
    return sha256_text(path.read_text(encoding="utf-8").replace("\r\n", "\n")) if path.is_file() else ""


def new_entry(kind: str, address: int, x, rows_here, settled_here, prototype_names, mapped: bool = True) -> dict:
    entry = {"address": hx(address), "kind": kind, "class": x.name, "mangled": None, "labels": [],
             "label_reason": None, "comment": None, "comment_reason": None, "type": None,
             "why": why_left(x.name, kind, rows_here, settled_here, prototype_names, mapped),
             "source_pair": f"{OWN} RTTI string {x.name}", "live": {}}
    if kind == "vtable":
        entry.update(record=hx(x.record), offset=x.offset, slots=[hx(s) for s in x.slots],
                     primary=hx(x.primary) if x.primary else None)
    return entry


def decide(entry, bridge, release: Side, proven, segments, rel_data, rel_labels, holders, pro_label_names,
           function_names) -> None:
    address = int(entry["address"], 16)
    state = gl.audit(bridge, gb.RELEASE_PROGRAM, address)
    here = rel_data.containing(address)
    stored = rel_labels.get(address, [])
    entry["live"] = {"primary": state.get("name") or "", "stored": stored,
                     "data": [hx(here[0]), here[1], here[2]] if here else None, "xref_count": state.get("xref_count")}
    entry["label_reason"] = label_guard(entry, bridge, state, here, stored, segments) or \
        plan_labels(entry, release, proven, holders, pro_label_names, function_names)
    if entry["labels"]:
        current = gl.read_comment(bridge, address)
        plate = current["plate"]
        text = plate_text(entry)
        if plate and not plate.startswith(COMMENT_PREFIX):
            entry["comment_reason"] = "a plate comment not written by this step is there"
        else:
            entry["comment"] = {"text": text, "type": "plate", "before": plate}


def label_guard(entry, bridge, state, here, stored, segments) -> str | None:
    address = int(entry["address"], 16)
    if entry["kind"] == "vtable" and entry.get("primary"):
        return (f"a secondary table of the group at {entry['primary']}: the prototype gives a group one "
                "__vt__ symbol, whose size covers its secondary tables")
    if not gl.in_memory(segments, address, 8):
        return f"no release memory block holds {entry['address']}"
    fn = gl.function_at(bridge, address)
    if fn is not None:
        return f"a release function: {fn['name']} at {hx(fn['entry'])}"
    if state.get("is_code_address"):
        return "an instruction holds this address"
    if here is not None and here[0] < address:
        return f"inside the release data item {here[2]} at {hx(here[0])} (an offcut label)"
    if stored:
        return f"the release address already has the label {stored[0]} (reported, not replaced)"
    primary = state.get("name") or ""
    if primary and not gl.is_dynamic(primary, address):
        return f"the release primary symbol {primary} is not a label of the global namespace"
    return None


def plan_labels(entry, release: Side, proven, holders, pro_label_names, function_names) -> str | None:
    text = entry["class"]
    try:
        components = parse_rtti(text)
        mangled = mangled_class(text)
    except mw.MangleError as exc:
        return f"the string does not spell a class the mangler round-trips: {exc}"
    unproven = sorted(features(components) - proven)
    if unproven:
        return (f"the spelling uses {', '.join(unproven)}, which no prototype record shows "
                "(the prototype's symbols cannot prove how it is mangled)")
    entry["mangled"] = mangled
    prefix, suffix = (mw.RTTI, "::" + mw.RTTI) if entry["kind"] == "rtti" else (mw.VTABLE, "::" + mw.VTABLE)
    symbol = f"{prefix}__{mangled}"
    readable = readable_text(text) + suffix
    planned = []
    if readable in pro_label_names and not holders.get(readable):
        planned.append(readable)  # the prototype program's readable label, which the release has nowhere yet
    planned.append(symbol)
    address = int(entry["address"], 16)
    # the other records of the same class: per-unit copies, at each of which the prototype repeats the name
    copies = sorted(a for a, r in release.records.items() if r.name == text and a != address) \
        if entry["kind"] == "rtti" else []
    for name in planned:
        if not name or len(name) > 2000 or any(ch.isspace() or not ch.isprintable() for ch in name):
            return f"the name {name!r} is no valid Ghidra label"
        if name in function_names:
            return f"the name {name} is a release function's name"
        elsewhere = sorted(holders.get(name, set()) - {address})
        if elsewhere and not (name == symbol and set(elsewhere) <= set(copies)):
            return f"the label {name} exists at {', '.join(hx(a) for a in elsewhere)}"
    if copies:
        entry["copies_name"], entry["copies_of"] = symbol, [hx(a) for a in copies]
    entry["labels"] = [{"name": n, "kind": LABEL if i == 0 else SECOND, "present": False}
                       for i, n in enumerate(planned)]
    return None


def summarize(plan: dict) -> dict:
    inv, entries = plan["inventory"], plan["entries"]
    labels = [l for e in entries for l in e["labels"]]
    return {
        "records": sum(1 for r in inv if r["kind"] == "rtti"),
        "tables": sum(1 for r in inv if r["kind"] == "vtable"),
        "secondary_tables": sum(1 for r in inv if r["kind"] == "vtable" and r.get("primary")),
        "states": dict(sorted(Counter(f"{r['kind']} {r['state']}" for r in inv).items())),
        "entries": len(entries),
        "why_left": dict(sorted(Counter(f"{e['kind']} {e['why']['category']}" for e in entries).items())),
        "new_classes": sorted({e["class"] for e in entries if e["why"]["new_class"]}),
        "labels_planned": dict(sorted(Counter(f"{e['kind']} {l['kind']}" for e in entries for l in e["labels"]).items())),
        "labels_total": len(labels),
        "plates_planned": sum(1 for e in entries if e["comment"]),
        "plates_withheld": dict(Counter(e["comment_reason"] for e in entries if e["comment_reason"])),
        "per_unit_copies": sum(1 for e in entries if e.get("copies_of")),
        "withheld": [{"address": e["address"], "kind": e["kind"], "class": e["class"], "reason": e["label_reason"]}
                     for e in entries if e["label_reason"]],
        "wrongly_labelled": [r for r in inv if r["state"] == "labelled with another class"],
    }


def plan_markdown(plan: dict) -> str:
    s = plan["summary"]
    c = plan["prototype_check"]
    lines = [f"# Class names from the {OWN}'s RTTI strings: plan", "",
             f"Plan sha256 `{plan['plan_sha256']}`; data map `{plan['data_map_sha256'][:16] or 'none yet'}`.", "",
             f"- prototype check: {c['records']} records for {c['rtti_symbols']} `__RTTI__` symbols (missed "
             f"{len(c['missed'])}, extra {len(c['extra'])}); {c['groups_exact']} vtable groups exact, "
             f"{len(c['groups_short_by_trailing_zeros'])} short by trailing 0 words, {len(c['groups_wrong'])} wrong, "
             f"{len(c['vt_without_rtti'])} `__vt__` symbols without an RTTI word",
             f"- {OWN}: {s['records']} records, {s['tables']} vtables ({s['secondary_tables']} secondary)",
             f"- states: {s['states']}",
             f"- left by the globals step: {s['why_left']}",
             f"- new classes: {', '.join(s['new_classes']) or 'none'}",
             f"- labels planned: {s['labels_planned']}; plates: {s['plates_planned']}; withheld plates: "
             f"{s['plates_withheld'] or 'none'}",
             f"- wrongly labelled: {len(s['wrongly_labelled'])}", "",
             "| Release | Kind | Class | Why the data map left it | Labels | Withheld |", "|---|---|---|---|---|---|"]
    for e in plan["entries"]:
        lines.append(f"| {e['address']} | {e['kind']} | `{e['class']}` | {e['why']['reason']} | "
                     f"{', '.join('`' + l['name'] + '`' for l in e['labels']) or '-'} | {e['label_reason'] or '-'} |")
    return "\n".join(lines) + "\n"


def write_plan(root: Path, plan: dict) -> Path:
    out = root / OUT
    out.mkdir(parents=True, exist_ok=True)
    (out / "plan-all.json").write_text(canonical(plan), encoding="utf-8", newline="\n")
    (out / "plan-all.md").write_text(plan_markdown(plan), encoding="utf-8", newline="\n")
    return out / "plan-all.json"


def load_plan(path: Path, root: Path) -> dict:
    plan = json.loads(path.read_text(encoding="utf-8"))
    if plan.get("kind") != PLAN_KIND or plan.get("schema_version") != PLAN_SCHEMA:
        raise Refused(f"{path.name} is not a schema {PLAN_SCHEMA} RTTI names plan")
    if plan.get("program") != gb.RELEASE_PROGRAM:
        raise Refused(f"the plan targets {plan.get('program')!r}; writes go to {gb.RELEASE_PROGRAM} only")
    body = {k: v for k, v in plan.items() if k != "plan_sha256"}
    if sha256_text(canonical(body)) != plan.get("plan_sha256"):
        raise Refused(f"{path.name} does not match its plan_sha256: regenerate it instead of editing it")
    for key, path_ in (("data_map_sha256", gl.DATA_MAP), ("function_map_sha256", FUNCTION_MAP),
                       ("settled_sha256", gl.SETTLED)):
        if plan.get(key) != text_sha(root / path_):
            raise Refused(f"{path.name} was made from another {path_.as_posix()}: replan")
    return plan


# --- the apply -----------------------------------------------------------------------------------

class Applier(gl.Applier):
    """The globals step's apply (labels, then the plate; snapshots; stops) with this step's record
    kinds and one more check before each label: no other address holds the name now (a per-unit
    record copy the plan listed excepted)."""

    comment_kind = COMMENT

    def label(self, entry: dict, label: dict, stored: set) -> None:
        name = label["name"]
        if name not in stored:
            allowed = {int(entry["address"], 16)}
            if name == entry.get("copies_name"):
                allowed |= {int(a, 16) for a in entry.get("copies_of", [])}
            elsewhere = [a for a, ls in gl.read_labels(self.bridge, gb.RELEASE_PROGRAM, substring=name).items()
                         if name in ls and a not in allowed]
            if elsewhere:
                raise sg.StopBefore(f"{entry['address']}: the label {name} is at {hx(elsewhere[0])} now: "
                                    f"{gl.AFTER_NOTHING}")
        super().label(entry, label, stored)


def reads_back(bridge, item: dict) -> bool:
    address = int(item["address"], 16)
    if item["applied"] in (LABEL, SECOND):
        return item["value"] in gl.read_labels(bridge, gb.RELEASE_PROGRAM, substring=item["value"]).get(address, [])
    return gl.read_comment(bridge, address)["plate"] == item["value"]


def next_report(root: Path) -> Path:
    out = root / OUT
    out.mkdir(parents=True, exist_ok=True)
    used = [int(m.group(1)) for p in out.glob("plan-all.apply-*.json") if (m := re.search(r"\.apply-(\d+)\.json$", p.name))]
    return out / f"plan-all.apply-{max(used, default=0) + 1:03d}.json"


def apply(root: Path, plan_path: Path, bridge, *, dry_run: bool, batch: int | None = None, only=frozenset(),
          check_every: int = CHECK_EVERY, today: str | None = None) -> dict:
    plan = load_plan(plan_path, root)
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
    out = (root / OUT / f"{plan_path.stem}.dry-run.json") if dry_run else next_report(root)
    applier = Applier(bridge, plan, None, dry_run, batch, only, check_every, recorded=set(names.read_record(root)))
    stopped = kind = None
    try:
        applier.run()
    except (Stop, gb.BridgeError) as exc:
        stopped, kind = str(exc), type(exc).__name__
    finally:
        if not dry_run and applier.written:
            names.update_record(root, applier.written, today or _dt.date.today().isoformat(), out.name)
    result = {
        "plan": plan_path.name, "plan_sha256": plan["plan_sha256"], "selection": plan["selection"],
        "dry_run": dry_run, "stopped": stopped, "stop_kind": kind, "what_to_do": gl.WHAT_TO_DO.get(kind) if kind else None,
        "saved": False, "batch": batch, "batch_full": applier.batch_full, "only": sorted(only),
        "entries_changed": applier.changed_entries, "checks": applier.checks,
        "sent": [] if dry_run else bridge.sent, "written": applier.written, "would_write": applier.would,
        "attempted": [] if dry_run else applier.attempted, "remove_by_hand": [],
        "counts": dict(sorted(Counter(w["applied"] for w in (applier.would if dry_run else applier.written)).items())),
        "unchanged": dict(sorted(applier.unchanged.items())), "skipped": applier.skipped,
        "analysis_changes": applier.analysis_changes, "differences_after_the_stop": applier.after_stop,
    }
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(canonical(result), encoding="utf-8", newline="\n")
    result["report"] = out.name
    return result


def confirm_saved(root: Path, report_path: Path, bridge, today: str | None = None) -> dict:
    return names.confirm_saved(root, report_path, bridge, today, reads_back=reads_back)


def discard_unsaved(root: Path, report_path: Path, bridge) -> dict:
    """After closing without a save: refused while the program holds any write the report sent."""

    result = json.loads(report_path.read_text(encoding="utf-8"))
    present = [f"{i['address']} {i['applied']}" for i in result.get("attempted", []) if reads_back(bridge, i)]
    if present:
        raise Refused(f"{len(present)} writes of {report_path.name} are still in the program "
                      f"({', '.join(present[:10])}): save and --confirm-saved instead")
    rows = names.read_record(root)
    kept = {k: r for k, r in rows.items() if r["state"] != f"unsaved {report_path.name}"}
    names.write_record(root, kept)
    return {"discarded": len(rows) - len(kept), "report": report_path.name}


# --- command line --------------------------------------------------------------------------------

def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("--root", type=Path, default=HERE.parents[1])
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--plan", action="store_true")
    mode.add_argument("--apply", type=Path, metavar="PLAN")
    mode.add_argument("--confirm-saved", type=Path, metavar="REPORT")
    mode.add_argument("--discard-unsaved", type=Path, metavar="REPORT")
    parser.add_argument("--all", action="store_true", help="with --plan: every record and vtable (the only selection)")
    parser.add_argument("--check", action="store_true", help="with --plan: the reader's proof on the prototype only")
    parser.add_argument("--lane", choices=sorted(lanes.LANES), default=lanes.RELEASE.name)
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--yes", action="store_true")
    parser.add_argument("--batch", type=int, metavar="N", help="with --apply: stop after N changed entries")
    parser.add_argument("--only", action="append", default=[], metavar="0xADDR",
                        help="with --apply: this entry only (repeatable), for a pilot")
    parser.add_argument("--check-every", type=int, default=CHECK_EVERY, metavar="N")
    parser.add_argument("--url")
    args = parser.parse_args(argv)
    root = args.root.resolve()
    use_lane(args.lane)
    try:
        if args.plan:
            if args.check:
                prototype = read_proof(root)
                print(json.dumps(cross_check(prototype, prototype.image), indent=1))
                return 0
            if not args.all:
                parser.error("--plan takes --all (the step plans every record and vtable at once)")
            bridge = gb.Bridge(args.url, read_only=True)
            check = names.preflight(bridge)
            if not check["ok"]:
                raise Refused("preflight failed: " + "; ".join(check["errors"]))
            plan = build_plan(root, bridge, progress=lambda m: print(m, file=sys.stderr))
            path = write_plan(root, plan)
            summary = {k: v for k, v in plan["summary"].items() if k != "withheld"}
            print(json.dumps(summary, indent=1))
            print(f"wrote {path.relative_to(root).as_posix()} (plan sha256 {plan['plan_sha256']})")
            return 0
        if args.all or args.check:
            parser.error("--all and --check go with --plan")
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
        bridge = gb.Bridge(args.url, read_only=args.dry_run, writes=gb.RTTI_WRITES)
        result = apply(root, args.apply.resolve(), bridge, dry_run=args.dry_run, batch=args.batch, only=only,
                       check_every=args.check_every)
        print(json.dumps({k: result[k] for k in ("report", "dry_run", "stopped", "stop_kind", "counts", "unchanged",
                                                 "batch_full", "entries_changed", "checks")}, indent=1))
        if result["what_to_do"]:
            print(f"what to do: {result['what_to_do']}")
        return 1 if result["stopped"] else 0
    except (Refused, gb.BridgeError) as exc:
        print(f"refused: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
