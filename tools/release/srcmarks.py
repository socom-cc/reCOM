"""Stage 4 source marks: check the release marks in ``src/`` against the function and data maps.

A module in stage 4 (a row of ``docs/release/stage4-modules.tsv``) records each release change
at the prototype's skeleton fence (``docs/release/RULES.md``, section Source):

    /* @socom-skeleton body <prototype symbol> */
    /* release 0x<address>: deviating; <what changed> */                  a deviating pair
    /* release 0x<address>: deviating; source unchanged; <what changed> */
    /* release 0x<address>: deviating; compiler only; <what changed> */
    /* release: removed; <why> */                                         a removed function
    /* release 0x<address>: new */                                        a new function (no fence)

The check, per module (the map rows whose owner file lies in ``src/<module>/``):

- a fence line written twice or more in a row (the same kind and symbol, nothing but blank,
  comment and mark lines between) is one fence: its mark may stand under any copy. Two fences
  for one symbol with code between them stay two (a finding); the comparison with the base below
  still counts every copy;
- every deviating row has a deviating mark with the map's release address directly under the
  definition fence (``body`` or ``stub``) of its prototype symbol;
- every removed row has a removed mark directly under its fence; no definition follows the
  fence up to the next one (the mark's own line included); and its name is no longer used in
  ``src/`` or ``port/`` (comments and strings stripped): the qualified ``Class::name`` anywhere,
  the bare name (free functions anywhere; members in the module's files and in the files that
  include its headers, where it may be another function of that name). A name another live map
  function shares is checked in the qualified form only, and so is a member of the C++ library
  (``std``, ``Metrowerks``); an overload, an operator, or a constructor whose class now has only
  constructors under a new mark is not checked, which the report says (``notes``);
- a removed row whose mark says ``inlined`` and whose function the module's headers define inline
  (in its class, or marked ``inline``) is "removed as a function, inlined" (a note): its calls
  and uses are accepted, and any other definition (out of line, in a ``.cpp``, outside the
  module) is a finding. The header that holds the row's own fence counts as the module's (a
  function of another module's class whose out-of-line copy the prototype emitted here). For
  such a row the text after its fence is not searched for a definition (the definitions are
  found by name, wherever they stand). Without that word, or without such a definition, the
  rule above holds;
- a deviating or removed row whose prototype symbol has no definition fence anywhere in ``src/``
  at the base (a compiler-made instance or member that never had source of its own) is "without
  source": a note, not a finding, unless ``src/`` now defines that function without a mark (the
  qualified ``Class::name(...) {`` anywhere in ``src/``; a free function's bare ``name(...) {``
  anywhere, a constructor's or destructor's in the module's files),
  which is a finding unless the module defines it and a ``release 0x<address>: deviating`` mark
  stands on the line(s) directly above that definition (checked like a mark under a fence; a
  wrong address is a finding). The note says when an owner block still carries its ``@socom-artifact``
  function line. A fence the base has and the tree lost stays a finding, as does a fence without
  its mark. New rows have no prototype symbol and keep their rule;
- every new row has a new mark with its release address in the module's files;
- every mark in the module's files names an address and class the function or data map has, and
  sits under the fence of the row it names (an exact or unsure pair gets no mark);
- every new, removed or deviating data-map row of the module is named by address in a mark,
  except two kinds of rows that are no release change (each reported as a note):

  * size-only: a deviating row whose flags are only ``size-unconfirmed``, ``single-aligned``
    and / or ``settled`` (a checker confirmed the pair) and whose bytes over the prototype's size are equal in both executables
    (a word that differs counts as equal when it is a prototype function or data address that
    the function map or the data map pairs with the release word); a row in uninitialised data
    has no bytes, it is size-only when its flags are only those and the two sizes agree as far
    as they are known. Without both executables (``support/``) nothing is size-only;
  * provider data: a row whose prototype address no ``@socom-artifact defines ...
    socom:data:<address>`` line in ``src/`` names and which the source graph cache
    (``build/cache/source-graph.sqlite``, optional) classifies as provider or gives a library.
    It is left out of the authored module's check; a finding only if ``src/`` defines an
    object of its name.

  A mark that names such a row is still accepted;
- a removed data-map row whose object has a definition fence in its owner file has no definition of
  the object after that fence, up to the next fence (``type [Class::]name [dims] [= ...];``; an
  ``extern`` declaration is none): the mark alone does not remove it. A definition that stands under
  a ``new`` mark there is the release's new object of that name, which the map could not pair with
  the prototype's (a note). A literal (``@N``), a compiler's object (``init$N``, ``__...``) and a
  row without a fence have no such check;
- a mark sits under the fence of the row it names, except a data row of the module whose symbol has
  no definition fence in ``src/``, at the base nor now (an object of an assembly source): its mark
  (the row's class; a deviating or new one naming the release address, a removed one the prototype
  address) is accepted anywhere in the module's files, with a note "data without a fence". A data
  row that has a fence keeps the rule; without a readable base no row is fenceless;
- in the release lane, a removed row whose function a later build has again (every definition of it in
  ``src/`` and ``port/`` stands directly under a later lane's ``new`` mark, ``s2_proto 0x...: new``)
  keeps its removed mark; the definition and the uses are accepted (a note);
- in every lane, a removed row whose name a new function of the same build has keeps its removed mark
  and the uses are taken for the new function's (a note), when the marks say so: every definition of
  that name in ``src/`` and ``port/`` stands directly under this lane's own ``new`` mark, and the
  removed mark names that mark's address (or the new mark names the removed function's, for a row
  without a fence). Without that statement the uses stay findings;
- the one definition of a template carries one mark; the other instances' deviating rows are accepted
  when that mark's comment names their addresses too (a note);
- a removed row with a readable name (``Class::name``, no signature) whose class has a live function of
  that name is an overload: its uses are not checked (a note), as with a mangled name;
- in the release lane, the mark of a deviating function that had no fence at the base may stay after a
  later build dropped the function: nothing in ``src/`` or ``port/`` defines it any more and the comment
  directly below the mark begins with ``SOCOM 2: removed;`` (a note);
- the fence and annotation lines of the module's files are, per file and in order, those of the
  stage 4 base commit (``BASE_REF``, which must be an ancestor of HEAD; ``--base`` another ref,
  ``--base-dir`` a snapshot tree). An empty or unreadable base is a finding.

``--lane apache-proto`` checks the SOCOM 2 prototype's marks instead: the word is ``s2_proto``
(``/* s2_proto 0x<address>: deviating; ... */``), the maps, the module list and the base are that
lane's, and in the rules above "release" is the SOCOM 2 prototype, "prototype" the SOCOM 1 release.
The marks of the other lane stay where they are: a mark "directly under a fence" or "directly above
a definition" may have the other lane's marks between.

Standard library only (and the lane's ``elfimage.py`` for the two executables); writes nothing.
"""
from __future__ import annotations

import argparse
import bisect
import csv
import difflib
import json
import re
import sqlite3
import subprocess
import sys
from collections import Counter, deque
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = Path(__file__).resolve().parents[2]
# fts-work before stage 4: the prototype's fences and annotation lines as stage 3 left them
RELEASE_BASE = "9ac50df2f59ece15f6979f73d01f19597a4dcf4e"
BASE_REF = RELEASE_BASE
MAP = Path("docs/release/function-map.tsv")
DATA_MAP = Path("docs/release/data-map.tsv")
MODULES = Path("docs/release/stage4-modules.tsv")
MODULE_COLUMNS = ["module", "state", "note", "date"]
SOURCE_SUFFIXES = {".c", ".cc", ".cpp", ".h", ".hpp", ".inl"}
USE_TREES = ("src", "port")
INCLUDE_DIRS = ("src", "port/include", "port/compat/include")

# the word of the lane's marks, and the mark of any other lane
MARK_WORDS = {"release": "release", "apache-proto": "s2_proto"}
WORD = "release"
ELF_ROLES = ("prototype", "release")
# a later lane's reference is the release: its data addresses back to the prototype's, which the
# @socom-artifact lines and the source graph name (that lane's data map)
ORIGIN_MAP: Path | None = None
# apache-proto-work before stage 4: the SOCOM 1 release's source as the release lane left it
APACHE_PROTO_BASE = "ebdcc6db5ce02a390d3ddbec0fc124e36d56ff6f"

FENCE = re.compile(r"^\s*/\*\s*@socom-skeleton\s+(\w+)\s+(\S+)\s*\*/")
DEFINITION_KINDS = {"body", "stub"}
def mark_pattern(word: str) -> re.Pattern[str]:
    return re.compile(r"^\s*/\*\s*" + word + r"(?: (0x[0-9a-fA-F]+))?:\s*(\w+)(.*)")


MARK = mark_pattern(WORD)
OTHER_MARK = mark_pattern("s2_proto")
DETAILS = ("source unchanged", "compiler only")
KEPT = ("@socom-artifact", "@socom-skeleton", "socom-owner-annotations")
INCLUDE = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)
SOURCE_GRAPH = Path("build/cache/source-graph.sqlite")
PROTOTYPE_ELF = Path("support/socom.elf")
RELEASE_ELF = Path("support/SCUS_971.34")
SIZE_ONLY_FLAGS = {"size-unconfirmed", "single-aligned", "settled"}  # settled: a checker confirmed the pair
DATA_DEFINES = re.compile(r"@socom-artifact defines \S+ socom:data:0x([0-9a-fA-F]+)")


class UsageError(Exception):
    pass


def use_lane(name: str) -> None:
    """Point the checker at a lane: its mark word, maps, module list, base and executables."""
    global WORD, MARK, OTHER_MARK, MAP, DATA_MAP, MODULES, BASE_REF, PROTOTYPE_ELF, RELEASE_ELF, ELF_ROLES, ORIGIN_MAP
    if str(HERE) not in sys.path:
        sys.path.insert(0, str(HERE))
    import lane as lanes  # only here: a copy of this file alone still checks the release lane

    lane = lanes.get(name)
    WORD = MARK_WORDS[lane.name]
    MARK = mark_pattern(WORD)
    OTHER_MARK = mark_pattern("(?:" + "|".join(w for w in MARK_WORDS.values() if w != WORD) + ")")
    MAP, DATA_MAP = lane.map_tsv, lane.record / "data-map.tsv"
    MODULES = lane.record / "stage4-modules.tsv"
    PROTOTYPE_ELF, RELEASE_ELF = lane.reference, lane.target
    ELF_ROLES = (lane.reference_role, lane.target_role)
    ORIGIN_MAP = lane.reference_record / "data-map.tsv" if lane.reference_record else None
    BASE_REF = APACHE_PROTO_BASE if lane.name == "apache-proto" else RELEASE_BASE


def skip_other_marks(lines: list[str], number: int) -> int:
    """The first line from ``number`` on that is not part of another lane's mark."""
    while number < len(lines) and OTHER_MARK.match(lines[number]):
        while number < len(lines) - 1 and "*/" not in lines[number]:
            number += 1
        number += 1
    return number


def line_above_marks(lines: list[str], number: int) -> int:
    """The line above ``number``, over the other lane's marks that stand there (-1: none)."""
    number -= 1
    while number >= 0 and lines[number].rstrip().endswith("*/"):
        start = number
        while start > 0 and "/*" not in lines[start]:
            start -= 1
        if not OTHER_MARK.match(lines[start]):
            break
        number = start - 1
    return number


def read_tsv(path: Path) -> list[dict[str, str]]:
    with path.open(encoding="utf-8", newline="") as handle:
        return list(csv.DictReader(handle, delimiter="\t"))


def read_modules(root: Path) -> dict[str, dict[str, str]]:
    path = root / MODULES
    if not path.exists():
        raise UsageError(f"{MODULES.as_posix()} is missing")
    with path.open(encoding="utf-8", newline="") as handle:
        reader = csv.DictReader(handle, delimiter="\t")
        if reader.fieldnames != MODULE_COLUMNS:
            raise UsageError(f"{MODULES.as_posix()}: the columns must be {', '.join(MODULE_COLUMNS)}")
        return {row["module"]: row for row in reader}


def norm(address: str) -> str | None:
    try:
        return hex(int(address, 16))
    except ValueError:
        return None


def _names(text: str, count: int) -> tuple[list[str], str] | None:
    parts = []
    for _ in range(count):
        match = re.match(r"(\d+)", text)
        if not match:
            return None
        length = int(match.group(1))
        parts.append(text[match.end():match.end() + length])
        text = text[match.end() + length:]
    return parts, text


# RTArray<zdb::CMeshDecal>::GetNext: a template's member in the map's readable spelling
READABLE_TEMPLATE_MEMBER = re.compile(r"([A-Za-z_][\w:]*)<.*>::(~?[A-Za-z_]\w*)")
READABLE_MEMBER = re.compile(r"[A-Za-z_]\w*(?:::[A-Za-z_]\w*)*::~?[A-Za-z_]\w*")


def live_name(symbol: str) -> tuple[str | None, str | None]:
    """split_symbol, also for a row the map names readably (``zar::CKey::~CKey``)."""
    if READABLE_MEMBER.fullmatch(symbol):
        cls, name = symbol.rsplit("::", 1)
        return name, cls
    return split_symbol(symbol)


def split_symbol(symbol: str) -> tuple[str | None, str | None]:
    """(function name as the source spells it, qualifying class ``A::B`` or None) of a symbol."""
    readable = READABLE_TEMPLATE_MEMBER.fullmatch(symbol)
    if readable:
        return readable.group(2), readable.group(1)
    special = re.match(r"__(ct|dt)__", symbol)
    head, rest = (special.group(1), symbol[special.end():]) if special else (None, None)
    if head is None:
        if symbol.startswith("__") or "__" not in symbol[1:]:
            return (None, None) if symbol.startswith("__") else (symbol, None)
        head, rest = symbol.split("__", 1)
    nested = re.match(r"Q(\d)", rest)
    parsed = _names(rest[2:], int(nested.group(1))) if nested else _names(rest, 1) if rest[:1].isdigit() else None
    cls = "::".join(parsed[0]) if parsed else None
    if head == "ct":
        return (cls.rsplit("::", 1)[-1], cls) if cls else (None, None)
    if head == "dt":
        return ("~" + cls.rsplit("::", 1)[-1], cls) if cls else (None, None)
    return head or None, cls


BUILTIN = set("void bool char short int long float double unsigned signed size_t u8 u16 u32 u64 s8 s16 s32 s64 f32 f64 "
              "uchar ushort uint ulong".split())


def mangled_parameters(symbol: str) -> list[str | None] | None:
    """The last name of each parameter's type, None for a built-in one; None when the tool cannot read them."""
    head, _, rest = symbol[2:].partition("__") if symbol.startswith("__") else symbol.partition("__")
    nested = re.match(r"Q(\d)", rest)
    parsed = _names(rest[2:], int(nested.group(1))) if nested else _names(rest, 1) if rest[:1].isdigit() else ([], rest)
    match = re.match(r"C?F(.*)$", parsed[1] or "") if parsed else None
    if not match or not match.group(1):
        return None
    text, found = match.group(1), []
    while text:
        text = re.sub(r"^(?:[PRCVUS]|A\d+_)+", "", text)
        nested = re.match(r"Q(\d)", text)
        if nested or text[:1].isdigit():
            parsed = _names(text[2:], int(nested.group(1))) if nested else _names(text, 1)
            if not parsed:
                return None
            found.append(parsed[0][-1])
            text = parsed[1] or ""
        elif re.match(r"[vbcsilxfdew]", text):
            found.append(None)
            text = text[1:]
        else:
            return None
    return [] if match.group(1) == "v" else found


def other_parameters(symbol: str, code: str, line: int, name: str) -> bool:
    """Whether the definition at the line surely takes other parameters than the removed function did."""
    old = mangled_parameters(symbol)
    text = "\n".join(code.splitlines()[line - 1:line + 12])
    match = re.search(re.escape(name) + r"\s*\(([^()]*)\)", text)
    if old is None or not match or "<" in match.group(1):
        return False
    now = [p.split("=", 1)[0].strip() for p in match.group(1).split(",")]
    now = [] if now in ([""], ["void"]) else now
    if len(now) != len(old):
        return True
    for was, parameter in zip(old, now):
        words = [w for w in re.findall(r"\w+", parameter) if w not in ("const", "volatile", "struct", "class", "enum")]
        if (was is None and words[0] not in BUILTIN) or (was is not None and was not in words):
            return True
    return False


def strip_code(text: str) -> str:
    """The text with comments, string and character literals blanked (newlines kept)."""
    out, i, n = [], 0, len(text)
    while i < n:
        c, nxt = text[i], text[i + 1:i + 2]
        if c == "/" and nxt == "*":
            end = text.find("*/", i + 2)
            end = n if end < 0 else end + 2
            out.append(re.sub(r"[^\n]", " ", text[i:end]))
            i = end
        elif c == "/" and nxt == "/":
            end = text.find("\n", i)
            end = n if end < 0 else end
            out.append(" " * (end - i))
            i = end
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            j = min(j + 1, n)
            out.append(c + " " * max(j - i - 2, 0) + (c if j - i >= 2 else ""))
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


_NO_DECLARATION = r"(?![ \t]*(?:extern|typedef|return|delete|throw|case|goto|else|if|while|do|new|using|friend)\b)"


def data_name(symbol: str) -> str | None:
    """The source name of a data symbol (``name``, ``name$123``, ``name__5Class``,
    ``name$localstatic3$fn__...``); None for a literal or an object the compiler made."""
    if not re.match(r"[A-Za-z_]", symbol or "") or symbol.startswith("__"):
        return None
    name = re.split(r"\$|__", symbol, maxsplit=1)[0]
    return None if not name or name == "init" else name


def object_definition(code: str, name: str) -> int | None:
    """Offset in ``code`` (comments and strings stripped) of a definition of the object ``name``:
    ``type [Class::]name [dims] [= ... | (...)];``. None when there is none."""
    pattern = re.compile(r"^" + _NO_DECLARATION + r"[ \t]*[A-Za-z_][\w:<>, \t\*&]*?[ \t\*&](?:\w+::)*"
                         + re.escape(name) + r"\s*(?:\[[^\]]*\]\s*)*(?:=[^;]*|\([^;{]*\))?;", re.M)
    found = pattern.search(code)
    return found.start() if found else None


def source_files(root: Path, relative_dir: str) -> list[Path]:
    folder = root / relative_dir
    if not folder.is_dir():
        return []
    return sorted(p for p in folder.rglob("*") if p.is_file() and p.suffix in SOURCE_SUFFIXES)


def read_lines(path: Path) -> list[str]:
    return path.read_text(encoding="utf-8", errors="replace").splitlines()


def kept_sequence(lines: list[str]) -> list[str]:
    return [line.strip() for line in lines if any(key in line for key in KEPT)]


class Tree:
    """The working tree's sources: fences, stripped text, includes (read once)."""

    def __init__(self, root: Path):
        self.root = root
        self._text: dict[str, str] = {}
        self._stripped: dict[str, str] = {}
        self.files = [p.relative_to(root).as_posix() for t in USE_TREES for p in source_files(root, t)]
        self.fences: dict[str, list[tuple[str, int]]] = {}
        # a fence written twice (or more) in a row: (file, first line) -> every copy's line
        self.copies: dict[tuple[str, int], list[int]] = {}
        for rel in self.files:
            if not rel.startswith("src/"):
                continue
            lines, last = self.lines(rel), None
            code = self.stripped(rel).splitlines() if "@socom-skeleton" in self.text(rel) else []
            for number, line in enumerate(lines):
                match = FENCE.match(line)
                if not match:
                    continue
                if match.group(1) not in DEFINITION_KINDS:
                    last = None  # another fence between two copies: they are not one
                    continue
                key = (match.group(1), match.group(2))
                # the same symbol and kind again, nothing but blank, comment and mark lines between: one fence
                if last and last[0] == key and not any(c.strip() for c in code[last[2] + 1:number]):
                    self.copies[(rel, last[1])].append(number)
                    last = (key, last[1], number)
                    continue
                self.fences.setdefault(match.group(2), []).append((rel, number))
                self.copies[(rel, number)] = [number]
                last = (key, number, number)
        self._includers: dict[str, set[str]] | None = None
        self._new_members: dict[str, set[str]] | None = None

    def new_members(self) -> dict[str, set[str]]:
        """name -> classes of the member functions src/ defines under a `release 0x...: new` mark.

        A new function has no prototype symbol, so the function map cannot say that its name is
        live; a removed member of another class with the same name is not what its calls mean.
        """
        if self._new_members is None:
            found: dict[str, set[str]] = {}
            definition = re.compile(r"([A-Za-z_]\w*)\s*(?:<[^;{}()]*>)?\s*::\s*(~?[A-Za-z_]\w*)\s*\(")
            for rel in self.files:
                if not rel.startswith("src/") or ": new" not in self.text(rel):
                    continue
                lines = self.lines(rel)
                for number, line in enumerate(lines):
                    mark = MARK.match(line)
                    if not mark or mark.group(2) != "new":
                        continue
                    for later in lines[number + 1:number + 9]:
                        if later.lstrip().startswith(("/*", "*", "//")) or not later.strip():
                            continue
                        match = definition.search(later)
                        if match:
                            found.setdefault(match.group(2), set()).add(match.group(1))
                        break
            self._new_members = found
        return self._new_members

    def text(self, rel: str) -> str:
        if rel not in self._text:
            self._text[rel] = (self.root / rel).read_text(encoding="utf-8", errors="replace")
        return self._text[rel]

    def lines(self, rel: str) -> list[str]:
        return self.text(rel).splitlines()

    def stripped(self, rel: str) -> str:
        if rel not in self._stripped:
            self._stripped[rel] = strip_code(self.text(rel))
        return self._stripped[rel]

    def includers(self, headers: list[str]) -> set[str]:
        """Every file that includes one of the headers, directly or through other headers."""
        if self._includers is None:
            known = set(self.files)
            self._includers = {}
            for rel in self.files:
                here = rel.rsplit("/", 1)[0]
                for name in INCLUDE.findall(self.text(rel)):
                    for base in (here, *INCLUDE_DIRS):
                        target = (Path(base) / name).as_posix()
                        target = "/".join(_collapse(target.split("/")))
                        if target in known:
                            self._includers.setdefault(target, set()).add(rel)
                            break
        seen, queue = set(), deque(headers)
        while queue:
            for user in self._includers.get(queue.popleft(), ()):
                if user not in seen:
                    seen.add(user)
                    queue.append(user)
        return seen


def _collapse(parts: list[str]) -> list[str]:
    out: list[str] = []
    for part in parts:
        if part == "..":
            if out:
                out.pop()
        elif part not in ("", "."):
            out.append(part)
    return out


class Base:
    """The module's files at the stage 4 base: a git ref or a snapshot tree."""

    def __init__(self, root: Path, ref: str | None, directory: Path | None):
        self.root, self.ref, self.directory = root, ref, directory
        self.problem: str | None = None
        self.commit: str | None = None
        if directory is not None:
            if not directory.is_dir():
                self.problem = f"the base tree {directory} does not exist"
            return
        top = self._git("rev-parse", "--show-toplevel")
        if top is None or Path(top.strip()).resolve() != root.resolve():
            self.problem = f"{root} is not the top of a git work tree"
            return
        commit = self._git("rev-parse", "--verify", f"{ref}^{{commit}}")
        if commit is None:
            self.problem = f"the base {ref} is not a commit here"
            return
        self.commit = commit.strip()
        if self._git("merge-base", "--is-ancestor", self.commit, "HEAD") is None:
            self.problem = f"the base {self.commit} is not an ancestor of HEAD"

    def describe(self) -> str:
        return str(self.directory) if self.directory is not None else (self.commit or str(self.ref))

    def files(self, relative_dir: str) -> list[str] | None:
        if self.problem:
            return None
        if self.directory is not None:
            return [p.relative_to(self.directory).as_posix() for p in source_files(self.directory, relative_dir)]
        out = self._git("ls-tree", "-r", "--name-only", "--full-name", self.commit, "--", relative_dir + "/")
        if out is None:
            return None
        return sorted(n for n in out.splitlines() if Path(n).suffix in SOURCE_SUFFIXES)

    def text(self, relative: str) -> str | None:
        if self.directory is not None:
            path = self.directory / relative
            return path.read_text(encoding="utf-8", errors="replace") if path.exists() else None
        return self._git("show", f"{self.commit}:{relative}")

    def fence_symbols(self) -> set[str] | None:
        """The symbols of every definition fence (body or stub) under src/ at the base, or None."""
        if hasattr(self, "_fences"):
            return self._fences
        found: set[str] | None = None
        if not self.problem:
            if self.directory is not None:
                lines = [line for p in source_files(self.directory, "src") for line in read_lines(p)]
            else:
                try:
                    done = subprocess.run(["git", "-C", str(self.root), "grep", "-h", "-I", "-e", "@socom-skeleton",
                                           self.commit, "--", "src/"], capture_output=True, check=False)
                except OSError:
                    done = None
                # git grep exits 1 when nothing matches, above 1 on an error
                lines = (done.stdout.decode("utf-8", errors="replace").splitlines()
                         if done is not None and done.returncode in (0, 1) else None)
            if lines is not None:
                found = set()
                for line in lines:
                    match = FENCE.match(line.split(":", 1)[1] if not FENCE.match(line) and ":" in line else line)
                    if match and match.group(1) in DEFINITION_KINDS:
                        found.add(match.group(2))
        self._fences = found
        return found

    def _git(self, *args: str) -> str | None:
        try:
            done = subprocess.run(["git", "-C", str(self.root), *args], capture_output=True, check=False)
        except OSError:
            return None
        if done.returncode != 0:
            return None
        return done.stdout.decode("utf-8", errors="replace")


def line_of(text: str, offset: int) -> int:
    return text.count("\n", 0, offset) + 1


LIBRARY_NAMESPACES = ("std", "Metrowerks")
# source files that have another name since the stage 4 base: the old path, the path today
RENAMED = {"src/Apps/FTS/game/reco.cpp": "src/Apps/FTS/game/reco_ver2.cpp"}


def check_uses(tree: Tree, row, live_names, module_scope, findings, notes):
    """A removed function's name still declared, defined or called (A of the stage 4 check)."""
    symbol = row["prototype_symbol"]
    name, cls = split_symbol(symbol)
    if name is None:
        notes.append(f"{symbol}: an operator or a name the tool cannot read; its uses are not checked")
        return
    if READABLE_MEMBER.fullmatch(symbol) and any(s == symbol for s, _ in live_names.get(live_name(symbol)[0], [])):
        notes.append(f"{symbol}: another function of this readable name is live; its uses are not checked")
        return
    if READABLE_MEMBER.fullmatch(symbol):
        scope, _, member = symbol.rpartition("::")
        overload = [s for s, n_c in live_names.get(member, []) if n_c == scope]
        if overload:
            notes.append(f"{symbol}: overloaded ({overload[0]} is live); its uses are not checked")
            return
    others = [s for s, n_c in live_names.get(name, []) if s != symbol]
    same = [s for s, n_c in live_names.get(name, []) if s != symbol and n_c == cls]
    if same:
        notes.append(f"{symbol}: overloaded ({same[0]} is live); its uses are not checked")
        return
    if cls:
        # every definition left is another function of the same name (for a member: with other parameters, so a
        # call of the removed form does not compile)
        found = definitions(tree, name, cls)
        marks = [mark_above(tree, rel, line) for rel, line, _ in found]
        if (found and all(m and m[1] == "new" and m[2] for m in marks)
                and (symbol.startswith("__ct__")
                     or all(other_parameters(symbol, tree.stripped(rel), line, name) for rel, line, _ in found))):
            kind = "constructor" if symbol.startswith("__ct__") else name
            notes.append(f"{symbol}: removed; the class has a new {kind} ({found[0][0]}:{found[0][1]}, under "
                         "its new mark); its uses are not checked")
            return
    if cls:
        qualified = re.compile(r"(?<![\w:])" + r"\s*::\s*".join(map(re.escape, cls.split("::")))
                               + r"\s*::\s*" + re.escape(name) + r"(?![\w])")
        for rel in tree.files:
            for match in qualified.finditer(tree.stripped(rel)):
                findings.append(f"{symbol}: removed, but {cls}::{name} is still used at "
                                f"{rel}:{line_of(tree.stripped(rel), match.start())}")
    if others:
        if not cls:
            notes.append(f"{symbol}: the name {name} is shared with {others[0]}; its uses are not checked")
        return
    elsewhere = sorted(tree.new_members().get(name, set()) - {cls.rsplit("::", 1)[-1].split("<", 1)[0]}) if cls else []
    if elsewhere:
        notes.append(f"{symbol}: removed; the release's new {elsewhere[0]}::{name} has the same name, "
                     "so unqualified uses are not checked")
        return
    if cls and cls.split("::", 1)[0] in LIBRARY_NAMESPACES:
        notes.append(f"{symbol}: a member of the C++ library; its unqualified uses are not checked")
        return
    bare = re.compile(r"(?<![\w~:])" + re.escape(name) + r"\s*\(" if not name.startswith("~")
                      else r"(?<![\w:])" + re.escape(name) + r"\s*\(")
    scope = tree.files if not cls else sorted(module_scope)
    for rel in scope:
        for match in bare.finditer(tree.stripped(rel)):
            where = f"{rel}:{line_of(tree.stripped(rel), match.start())}"
            if cls:
                findings.append(f"{symbol}: removed, but {name}( is used at {where} "
                                f"(it may be another function of the same name)")
            else:
                findings.append(f"{symbol}: removed, but {name}( is still declared, defined or called at {where}")


FUNCTION_ANNOTATION = re.compile(r"@socom-artifact (defines|emits) \S+ socom:function:0x([0-9a-fA-F]+)")
# a definition's tail: the parameter list (one level of nested parentheses), const, an
# initialiser list, then the body's brace
DEFINITION_TAIL = r"\s*\((?:[^;{}()]|\([^;{}()]*\))*\)\s*(?:const\s*)?(?::[^;{}]*)?\{"


def annotation_of(tree: Tree, address: str) -> tuple[str, str] | None:
    """(file, defines|emits) of the @socom-artifact function line for a prototype address, or None."""
    wanted = _int(address)
    if wanted is None:
        return None
    for rel in tree.files:
        if rel.startswith("src/") and "socom:function:" in tree.text(rel):
            for match in FUNCTION_ANNOTATION.finditer(tree.text(rel)):
                if int(match.group(2), 16) == wanted:
                    return rel, match.group(1)
    return None


def defined_now(tree: Tree, row, own_files: list[str]) -> str | None:
    """Where src/ defines the row's function (file:line), or None (also when the name is unreadable).

    A member of the name that surely takes other parameters is an overload, not the function.
    """
    name, cls = split_symbol(row["prototype_symbol"])
    if not name:
        return None
    bare_name = name.split("<", 1)[0]
    tilde = bare_name.startswith("~")
    escaped = ("~\\s*" + re.escape(bare_name[1:])) if tilde else re.escape(bare_name)
    patterns = []
    if cls:
        last = cls.rsplit("::", 1)[-1].split("<", 1)[0]
        qualified = re.compile(r"(?<![\w])" + re.escape(last) + r"\s*(?:<[^;{}]*?>)?\s*::\s*" + escaped + DEFINITION_TAIL)
        patterns.append((qualified, [f for f in tree.files if f.startswith("src/")]))
    # bare: a free function anywhere; of a member only a constructor or destructor (its name is
    # its class's), defined inside the class in the module's files
    if not cls or bare_name.lstrip("~") == cls.rsplit("::", 1)[-1].split("<", 1)[0]:
        bare = re.compile(r"(?<![\w~:])" + escaped + DEFINITION_TAIL)
        patterns.append((bare, own_files if cls else [f for f in tree.files if f.startswith("src/")]))
    for pattern, files in patterns:
        # the module's own files first: a definition there is the one a mark may stand above
        for rel in sorted(files, key=lambda f: f not in own_files):
            for found in pattern.finditer(tree.stripped(rel)):
                line = line_of(tree.stripped(rel), found.start())
                if not cls or not other_parameters(row["prototype_symbol"], tree.stripped(rel), line, bare_name):
                    return f"{rel}:{line}"
    return None


HEADER_SUFFIXES = (".h", ".hpp", ".inl")
SCOPE = re.compile(r"\b(class|struct|union|namespace)\s+(\w+(?:\s*::\s*\w+)*)\s*(?:final\s*)?(?::(?!:)[^;{}]*)?\{")
INLINE_WORD = re.compile(r"\b(?:inline|__inline|__inline__|__forceinline)\b")


def scopes_of(stripped: str) -> list[tuple[int, int, str, list[str]]]:
    """(open brace, close brace, kind, qualified name parts) of every class, struct, union and namespace body."""
    out = []
    for match in SCOPE.finditer(stripped):
        start, depth = match.end() - 1, 0
        end = len(stripped)
        for i in range(start, len(stripped)):
            if stripped[i] == "{":
                depth += 1
            elif stripped[i] == "}":
                depth -= 1
                if depth == 0:
                    end = i
                    break
        out.append((start, end, match.group(1), [p.strip() for p in match.group(2).split("::")]))
    return out


def enclosing(scopes, offset: int) -> tuple[list[str], bool]:
    """(the qualified name parts of the bodies around the offset, outer first; whether one is a class)."""
    around = sorted((s for s in scopes if s[0] < offset < s[1]), key=lambda s: s[0])
    return [p for s in around for p in s[3]], any(s[2] != "namespace" for s in around)


def inline_before(stripped: str, offset: int) -> bool:
    """Whether the declaration that ends at the offset (the function's name) says inline."""
    start = max(stripped.rfind(c, 0, offset) for c in ";{}") + 1
    head = "\n".join(line for line in stripped[start:offset].splitlines() if not line.lstrip().startswith("#"))
    return bool(INLINE_WORD.search(head))


def definitions(tree: Tree, name: str, cls: str | None) -> list[tuple[str, int, str]]:
    """(file, line, inline | in-class | out-of-line) of every definition of the function in src/ and port/."""
    bare_name = name.split("<", 1)[0]
    escaped = ("~\\s*" + re.escape(bare_name[1:])) if bare_name.startswith("~") else re.escape(bare_name)
    parts = [p.split("<", 1)[0] for p in cls.split("::")] if cls else []
    qualified = (re.compile(r"(?<![\w])" + re.escape(parts[-1]) + r"\s*(?:<[^;{}]*?>)?\s*::\s*" + escaped + DEFINITION_TAIL)
                 if cls else None)
    bare = re.compile(r"(?<![\w~:])" + escaped + DEFINITION_TAIL)
    found = []
    for rel in tree.files:
        text = tree.stripped(rel)
        if bare_name.lstrip("~") not in text:
            continue
        scopes = None
        if qualified:
            for match in qualified.finditer(text):
                kind = "inline" if inline_before(text, match.start()) else "out-of-line"
                found.append((rel, line_of(text, match.start()), kind))
        for match in bare.finditer(text):
            scopes = scopes_of(text) if scopes is None else scopes
            chain, in_class = enclosing(scopes, match.start())
            if cls and in_class and chain[-len(parts):] == parts:
                found.append((rel, line_of(text, match.start()), "in-class"))
            elif not cls and not in_class:
                kind = "inline" if inline_before(text, match.start()) else "out-of-line"
                found.append((rel, line_of(text, match.start()), kind))
    return found


def back_again(tree: Tree, row) -> str | None:
    """Where a later lane's build has a function again that the release removed (file:line), or None.

    Only in the release lane, whose marks are the oldest: every definition of the function must
    stand directly under a later lane's ``new`` mark.
    """
    if WORD != "release":
        return None
    name, cls = split_symbol(row["prototype_symbol"])
    found = definitions(tree, name, cls) if name else []
    for rel, line, _ in found:
        mark = mark_above(tree, rel, line, OTHER_MARK)
        if not mark or mark[1] != "new" or not mark[2]:
            return None
    return f"{found[0][0]}:{found[0][1]}" if found else None


def new_of_that_name(tree: Tree, row, removed_mark: str = "") -> str | None:
    """Where this build has a new function with a removed one's name (file:line), or None.

    Every definition of the name must stand directly under this lane's own ``new`` mark, and one of
    the two marks must name the other function's address: ``removed_mark`` (the removed row's mark
    line) the new one's, or the new mark the removed one's. The new function of a member of an unnamed
    namespace may stand outside it, at file level, once nothing of the name is left inside.
    """
    def names(text: str, address: str | None) -> bool:
        return bool(address) and norm(address) in {norm(a) for a in re.findall(r"0x[0-9a-fA-F]+", text)}

    name, cls = split_symbol(row["prototype_symbol"])
    found = definitions(tree, name, cls) if name else []
    if name and not found and (cls or "").startswith("@unnamed@"):
        found = definitions(tree, name, None)
    for rel, line, _ in found:
        mark = mark_above(tree, rel, line)
        if not mark or mark[1] != "new" or not mark[2]:
            return None
        if not names(removed_mark, mark[2]) and not names(tree.lines(rel)[mark[0]], row["prototype_address"]):
            return None
    return f"{found[0][0]}:{found[0][1]}" if found else None


def names_instance(tree: Tree, rel: str, number: int, symbol: str, address: str) -> bool:
    """Whether the mark on a line (0-based) above a template's definition also names this instance's address."""
    if "<" not in symbol:
        return False
    text = "\n".join(tree.lines(rel)[number:]).split("*/")[0]
    return norm(address) in {norm(a) for a in re.findall(r"0x[0-9a-fA-F]+", text)}


def dropped_later(tree: Tree, row, lines, number: int) -> bool:
    """Whether the function of the mark on a line (0-based) went in a later build, which the next comment says."""
    if WORD != "release" or not re.match(r"\s*/\*\s*SOCOM 2: removed;", "".join(lines[number + 1:number + 2])):
        return False
    name, cls = split_symbol(row["prototype_symbol"])
    return bool(name) and not definitions(tree, name, cls)


def check_inlined(tree: Tree, row, live_names, own_files, findings, notes, fence_file=None) -> bool:
    """A removed function whose mark says it was inlined: accepted inline in a header of the module.

    True when the module's headers define it inline (in its class, or marked inline): then its
    calls and uses are accepted and only a definition elsewhere is a finding. False when the rule
    does not apply (no such definition, or a name the tool cannot tell apart): today's rule holds.
    """
    symbol = row["prototype_symbol"]
    name, cls = split_symbol(symbol)
    if name is None:
        return False
    others = [s for s, n_c in live_names.get(name, []) if s != symbol]
    if any(n_c == cls for s, n_c in live_names.get(name, []) if s != symbol) or (others and not cls):
        return False
    found = definitions(tree, name, cls)
    accepted = [d for d in found if (d[0] in own_files or d[0] == fence_file)
                and d[0].endswith(HEADER_SUFFIXES) and d[2] != "out-of-line"]
    if not accepted:
        return False
    for rel, line, _ in accepted:
        notes.append(f"{symbol}: removed as a function, inlined: defined inline at {rel}:{line}")
    for rel, line, kind in found:
        if (rel, line, kind) not in accepted:
            findings.append(f"{symbol}: removed and inlined, but defined {'inline' if kind != 'out-of-line' else 'out of line'} "
                            f"at {rel}:{line} (only an inline definition in a header of the module is accepted)")
    return True


def compiler_made(tree: Tree, symbol: str) -> bool:
    """Whether the symbol is a class's default constructor or destructor that src/ neither declares nor defines.

    The class itself must be defined in src/ or port/; then ``CName()`` in the source asks the
    compiler for its own member, not for a removed function.
    """
    if not re.match(r"__(?:ct|dt)__.+Fv$", symbol):
        return False
    name, cls = split_symbol(symbol)
    if not cls or "<" in cls or definitions(tree, name, cls):
        return False
    parts, known = cls.split("::"), False
    word = re.compile((r"~\s*" if name.startswith("~") else r"(?<![\w~:.>])") + re.escape(parts[-1]) + r"\s*\(")
    for rel in tree.files:
        text = tree.stripped(rel)
        if parts[-1] not in text:
            continue
        scopes = scopes_of(text)
        known = known or any(s_name.split("::")[-1] == parts[-1] and kind != "namespace"
                             for kind, s_name in ((m.group(1), re.sub(r"\s", "", m.group(2))) for m in SCOPE.finditer(text)))
        for match in word.finditer(text):
            chain, in_class = enclosing(scopes, match.start())
            if in_class and chain[-len(parts):] == parts:
                return False
    return known


def inlined_without_fence(tree: Tree, row, live_names, own_files) -> list[tuple[str, int, int]]:
    """(file, line, 0-based mark line) of a removed function's definitions when it never had a fence and was inlined.

    Every definition must be inline, in the module's files, with a ``removed; inlined`` mark
    directly above it (in a header of another module the mark must name ``Class::name`` too), and no other function of the class may share the name; else an empty list
    (then its uses are findings).
    """
    name, cls = split_symbol(row["prototype_symbol"])
    if name is None or any(n_c == cls or not cls for s, n_c in live_names.get(name, []) if s != row["prototype_symbol"]):
        return []
    result = []
    for rel, line, kind in definitions(tree, name, cls):
        above = mark_above(tree, rel, line)
        if kind == "out-of-line" or not above or above[1] != "removed":
            return []
        mark = tree.lines(rel)[above[0]].split("*/")[0]
        if not re.search(r"\binlined\b", mark):
            return []
        if rel not in own_files and not (cls and rel.endswith(HEADER_SUFFIXES)
                                         and re.search(re.escape(f"{cls}::{name}") + r"\b", mark)):
            return []
        result.append((rel, line, above[0]))
    return result


def mark_above(tree: Tree, rel: str, line: int, pattern: re.Pattern[str] | None = None):
    """(0-based line, kind, release address) of the mark on the line(s) directly above a definition, or None.

    The definition's line is 1-based (as ``defined_now`` gives it); up to two declarator lines
    above it (a return type, ``template <...>``) are skipped, then the comment that ends on the
    line above must begin with the mark; the other lane's marks may stand between the two.
    ``pattern``: another lane's mark instead of this lane's.
    """
    lines, code = tree.lines(rel), tree.stripped(rel).splitlines()
    n = line - 2
    for _ in range(2):
        if (n >= 0 and code[n].strip() and not re.search(r"[;{}:]\s*$", code[n])
                and not lines[n].lstrip().startswith("#")):
            n -= 1
    if pattern is None:
        n = line_above_marks(lines, n + 1)
    if n < 0 or code[n].strip() or not lines[n].rstrip().endswith("*/"):
        return None
    start = n
    while start >= 0 and "/*" not in lines[start]:
        start -= 1
    match = (pattern or MARK).match(lines[start]) if start >= 0 else None
    return (start, match.group(2), match.group(1) and norm(match.group(1))) if match else None


def load_images(root: Path):
    """(prototype image, release image), or (None, why not): the two pinned executables."""
    if str(HERE) not in sys.path:
        sys.path.insert(0, str(HERE))
    import elfimage  # the lane's reader (standard library only)

    try:
        return (elfimage.load(root / PROTOTYPE_ELF, ELF_ROLES[0]), elfimage.load(root / RELEASE_ELF, ELF_ROLES[1])), None
    except (OSError, ValueError) as error:
        return None, str(error)


def provider_data(root: Path) -> dict[int, tuple[str, str]] | None:
    """Prototype data address -> (classification, library) from the source graph cache, or None."""
    path = root / SOURCE_GRAPH
    if not path.is_file():
        return None
    try:
        connection = sqlite3.connect("file:" + path.resolve().as_posix() + "?mode=ro", uri=True)
        try:
            found = connection.execute("select address, classification, coalesce(library, '') "
                                       "from artifacts where kind = 'data'").fetchall()
        finally:
            connection.close()
    except sqlite3.Error:
        return None
    return {address: (classification or "", library or "") for address, classification, library in found}


def _int(text: str) -> int | None:
    try:
        return int(text, 0)
    except (TypeError, ValueError):
        return None


def _size_range(text: str) -> tuple[int, int] | None:
    """A data-map size: ``N`` or ``lo..hi``; None when unknown."""
    lo, _, hi = (text or "-").partition("..")
    lo_v, hi_v = _int(lo), _int(hi) if hi else _int(lo)
    return (lo_v, hi_v) if lo_v is not None and hi_v is not None else None


class DataFacts:
    """What the size-only and provider rules need: maps, executables (read once, lazily), cache."""

    def __init__(self, root: Path, tree: Tree, rows, data_rows, images=None, providers=None):
        self.root, self.tree = root, tree
        self._images, self.image_problem = images, None
        self.providers = provider_data(root) if providers is None else providers
        self.functions = {}
        for r in rows:
            p, rel = _int(r["prototype_address"]), _int(r["release_address"])
            if p is not None and rel is not None:
                self.functions[p] = rel
        spans = []
        for r in data_rows:
            p, rel = _int(r["prototype_address"]), _int(r["release_address"])
            if p is not None and rel is not None:
                spans.append((p, max(_int(r.get("prototype_size", "")) or 1, 1), rel))
        self.origin = None
        if ORIGIN_MAP is not None and (root / ORIGIN_MAP).exists():
            self.origin = {_int(r["release_address"]): _int(r["prototype_address"])
                           for r in read_tsv(root / ORIGIN_MAP)}
        spans.sort()
        self.spans, self.span_starts = spans, [s[0] for s in spans]
        self.annotated = set()
        for rel in tree.files:
            if rel.startswith("src/") and "socom:data:" in tree.text(rel):
                self.annotated.update(int(m.group(1), 16) for m in DATA_DEFINES.finditer(tree.text(rel)))

    def images(self):
        if self._images is None and self.image_problem is None:
            self._images, self.image_problem = load_images(self.root)
        return self._images

    def _maps_to(self, proto_word: int, release_word: int) -> bool:
        if self.functions.get(proto_word) == release_word:
            return True
        index = bisect.bisect_right(self.span_starts, proto_word) - 1
        if index >= 0:
            start, size, release = self.spans[index]
            if start <= proto_word < start + size:
                return release + (proto_word - start) == release_word
        return False

    def size_only(self, row) -> str | None:
        """Why the deviating row is size-only, or None."""
        flags = {f for f in row.get("flags", "-").split(",") if f and f != "-"}
        if row["class"] != "deviating" or not flags or flags - SIZE_ONLY_FLAGS:
            return None
        pa, ra = _int(row["prototype_address"]), _int(row["release_address"])
        psize, rsize = _int(row.get("prototype_size", "")), _size_range(row.get("release_size", "-"))
        if pa is None or ra is None:
            return None
        if psize is not None and rsize is not None and not rsize[0] <= psize <= rsize[1]:
            return None
        images = self.images()
        if images is None:
            return None
        proto, release = images
        p_init, r_init = proto.contains(pa), release.contains(ra)
        if not p_init and not r_init:
            return "uninitialised; the sizes agree as far as known"
        if p_init != r_init or not psize or not (proto.contains(pa + psize - 1) and release.contains(ra + psize - 1)):
            return None
        p_bytes = proto.data[pa - proto.base:pa - proto.base + psize]
        r_bytes = release.data[ra - release.base:ra - release.base + psize]
        mapped, i = 0, 0
        while i < psize:
            if (pa + i) % 4 == 0 and (ra + i) % 4 == 0 and i + 4 <= psize:
                pw, rw = int.from_bytes(p_bytes[i:i + 4], "little"), int.from_bytes(r_bytes[i:i + 4], "little")
                if pw != rw:
                    if not self._maps_to(pw, rw):
                        return None
                    mapped += 1
                i += 4
            else:
                if p_bytes[i] != r_bytes[i]:
                    return None
                i += 1
        return f"{psize} bytes equal" + (f" ({mapped} address words paired through the maps)" if mapped else "")

    def provider(self, row) -> str | None:
        """The classification that makes the row provider data, or None."""
        pa = _int(row["prototype_address"])
        if self.origin is not None:
            pa = self.origin.get(pa)
        if pa is None or pa in self.annotated or not self.providers:
            return None
        classification, library = self.providers.get(pa, ("", ""))
        if classification == "provider" or library:
            return f"{classification or 'classified'}{', ' + library if library else ''}"
        return None

    def defines_name(self, name: str) -> str | None:
        """Where ``src/`` defines an object of the name (file scope, not extern), or None."""
        if not re.fullmatch(r"[A-Za-z_]\w*", name or ""):
            return None
        pattern = re.compile(r"^(?![ \t]*(?:extern|typedef|return|delete|throw|case|goto)\b)[ \t]*[A-Za-z_][\w:<>, \t\*&]*?[ \t\*&]"
                             + re.escape(name) + r"\s*(?:\[[^\]]*\]\s*)*(?:=[^;]*)?;", re.M)
        for rel in self.tree.files:
            if rel.startswith("src/"):
                found = pattern.search(self.tree.stripped(rel))
                if found:
                    return f"{rel}:{line_of(self.tree.stripped(rel), found.start())}"
        return None


def check_module(tree: Tree, module: str, rows, data_rows, live_names, base: Base, facts: DataFacts | None = None) -> dict:
    findings: list[str] = []
    notes: list[str] = []
    module_dir = f"src/{module}"
    mine = [r for r in rows if r["owner_file"] != "-" and r["owner_file"].rsplit("/", 1)[0] == module_dir]
    data_mine = [r for r in data_rows if r["owner_file"] != "-" and r["owner_file"].rsplit("/", 1)[0] == module_dir]
    if not mine:
        findings.append(f"the function map has no row owned by {module_dir}")
    # the module's own files stand directly in its folder, as its map rows do: a subfolder is a
    # module of its own (Apps/FTS and Apps/FTS/state)
    own_files = [rel for rel in tree.files if rel.rsplit("/", 1)[0] == module_dir]
    module_scope = set(own_files) | tree.includers([f for f in own_files if Path(f).suffix in (".h", ".hpp", ".inl")])

    def mark_line_at(rel: str, number: int) -> int | None:
        """The line of the mark directly under the fence (under any copy of a doubled fence), or None."""
        lines = tree.lines(rel)
        for copy in tree.copies.get((rel, number), [number]):
            under = skip_other_marks(lines, copy + 1)
            if under < len(lines) and MARK.match(lines[under]):
                return under
        return None

    def mark_at(rel: str, number: int):
        at = mark_line_at(rel, number)
        match = MARK.match(tree.lines(rel)[at]) if at is not None else None
        return (match.group(2), match.group(1) and norm(match.group(1))) if match else None

    def fence_of(symbol: str, owner: str | None = None):
        """The row's fence and how many compete for it: a name that several files define (file-local
        functions of one signature) is decided by the row's owner file."""
        found = tree.fences.get(symbol, [])
        in_owner = [f for f in found if f[0] == owner]
        inside = [f for f in found if f[0] in own_files]
        chosen = in_owner or inside or found
        if in_owner and len(found) > len(in_owner):
            notes.append(f"{symbol}: {len(found)} definition fences in src/; the owner file's is used "
                         f"({in_owner[0][0]}:{in_owner[0][1] + 1})")
        return (chosen or [None])[0], len(in_owner) if in_owner else len(found)

    by_release = {norm(r["release_address"]): r for r in rows if norm(r["release_address"])}
    data_by_release = {norm(r["release_address"]): r for r in data_rows if norm(r["release_address"])}
    by_symbol: dict[str, list[dict[str, str]]] = {}
    for r in [*rows, *data_rows]:
        if r["prototype_symbol"] != "-":
            by_symbol.setdefault(r["prototype_symbol"], []).append(r)
    counts = Counter()
    base_fences = base.fence_symbols()

    def not_at_base(symbol: str) -> bool:
        return base_fences is not None and symbol not in base_fences

    marks_above: dict[tuple[str, int], dict[str, str]] = {}

    def lent(row, rel: str, number: int) -> bool:
        """Whether the mark on this line stands above the definition of another module's fenceless function."""
        symbol = row["prototype_symbol"]
        if row in mine or address_free(row) or tree.fences.get(symbol) or not not_at_base(symbol):
            return False
        file, _, line = (defined_now(tree, row, own_files) or "").rpartition(":")
        above = mark_above(tree, file, int(line)) if file == rel else None
        return bool(above and above[0] == number)

    def lent_inline(line: str, rel: str, number: int):
        """Another module's removed function that never had a fence and stays inline under this mark, which names it."""
        for r in rows:
            if r["class"] != "removed" or r in mine or tree.fences.get(r["prototype_symbol"]) or not not_at_base(r["prototype_symbol"]):
                continue
            name, scope = split_symbol(r["prototype_symbol"])
            if name and scope and f"{scope}::{name}" in line and any(
                    (file, above) == (rel, number) for file, _, above in inlined_without_fence(tree, r, live_names, own_files)):
                return r
        return None

    def address_free(row) -> bool:
        return norm(row["release_address"]) not in by_release

    for row in mine:
        cls, symbol, release = row["class"], row["prototype_symbol"], row["release_address"]
        if cls == "new":
            continue
        fence, many = fence_of(symbol, row["owner_file"])
        if many > 1:
            findings.append(f"{symbol}: {many} definition fences in src/; the one used is {fence[0]}:{fence[1] + 1}")
        mark = mark_at(*fence) if fence else None
        if fence is None and cls in ("deviating", "removed") and not_at_base(symbol):
            where = defined_now(tree, row, own_files) if cls == "deviating" else None
            label = f"{symbol} ({cls}{f', {WORD} ' + norm(release) if cls == 'deviating' else ''})"
            if cls == "removed":
                inlined = inlined_without_fence(tree, row, live_names, own_files)
                if inlined:
                    for rel, line, above in inlined:
                        marks_above[(rel, above)] = row
                        notes.append(f"{symbol}: removed as a function, inlined: defined inline at {rel}:{line}")
                    counts["removed"] += 1
                    continue
                if compiler_made(tree, symbol):
                    notes.append(f"{symbol}: removed; src/ writes no such member, the compiler makes it: its uses are not checked")
                    counts["without source"] += 1
                    continue
                again = back_again(tree, row)
                if again:
                    notes.append(f"{symbol}: removed; a later lane's build has it again ({again}, under its new mark): "
                                 "its uses are not checked")
                    counts["without source"] += 1
                    continue
                same_name = new_of_that_name(tree, row)
                if same_name:
                    notes.append(f"{symbol}: removed; a new function has its name ({same_name}, under its new mark): "
                                 "its uses are not checked")
                    counts["without source"] += 1
                    continue
                check_uses(tree, row, live_names, module_scope, findings, notes)
            if where:
                rel, _, line = where.rpartition(":")
                above = mark_above(tree, rel, int(line))
                if rel not in own_files:
                    # inline in another module's file: its mark stands there, and that module's check accepts it
                    if above and above[1] == "deviating" and above[2] == norm(release):
                        notes.append(f"{label}: defined and marked in another module's file, {where}")
                        counts["deviating"] += 1
                        continue
                    if above and above[1] == "deviating" and names_instance(tree, rel, above[0], symbol, release):
                        notes.append(f"{label}: an instance of another module's template, named in the mark at {rel}:{above[0] + 1}")
                        counts["deviating"] += 1
                        continue
                    above = None
                if not above or above[2] != norm(release):
                    # another class of the same last name (A::List and B::List): the definition that has the mark
                    name, scope = split_symbol(symbol)
                    for other, at, _ in definitions(tree, name, scope):
                        its = mark_above(tree, other, at) if other in own_files else None
                        if its and its[1] == "deviating" and its[2] == norm(release):
                            rel, above = other, its
                            break
                if above and above[1] == "deviating" and above[2] == norm(release):
                    # its mark stands directly above the definition: the mark loop checks it like one under a fence
                    marks_above[(rel, above[0])] = row
                    counts["deviating"] += 1
                elif above and above[1] == "deviating" and names_instance(tree, rel, above[0], symbol, release):
                    notes.append(f"{label}: an instance of one template, named in the mark at {rel}:{above[0] + 1}")
                    counts["deviating"] += 1
                elif above and above[1] == "deviating":
                    findings.append(f"{label}: the mark above its definition at {rel}:{above[0] + 1} names "
                                    f"{above[2]}, not {norm(release)}")
                else:
                    findings.append(f"{label}: no fence at the base and none now, but src/ defines it at {where} "
                                    "without a mark")
                continue
            counts["without source"] += 1
            annotation = annotation_of(tree, row["prototype_address"])
            notes.append(f"{label}: without source (no definition fence in src/ at the base: a compiler-made "
                         "instance or member)" + (f"; its @socom-artifact {annotation[1]} line stays at "
                                                 f"{annotation[0]}" if annotation else ""))
            continue
        if cls == "deviating":
            if fence is None:
                findings.append(f"{symbol} (deviating, {WORD} {release}): no definition fence in src/"
                                + (" (the base has one)" if base_fences is not None else ""))
            elif mark != ("deviating", norm(release)):
                findings.append(f"{symbol}: no '{WORD} {norm(release)}: deviating' mark under its fence ({fence[0]}:{fence[1] + 1})")
            else:
                counts["deviating"] += 1
        elif cls == "removed":
            mark_line = tree.lines(fence[0])[mark_line_at(*fence)] if fence and mark == ("removed", None) else ""
            inlined = bool(re.search(r"\binlined\b", mark_line.split("*/")[0])
                           and check_inlined(tree, row, live_names, own_files, findings, notes,
                                             fence[0] if fence else None))
            again = None if inlined else back_again(tree, row)
            same_name = None if inlined or again else new_of_that_name(tree, row, mark_line)
            if same_name:
                notes.append(f"{symbol}: removed; a new function has its name ({same_name}, under its new mark): "
                             "its uses are not checked")
            elif again:
                notes.append(f"{symbol}: removed; a later lane's build has it again ({again}, under its new mark): "
                             "its uses are not checked")
            elif not inlined:
                check_uses(tree, row, live_names, module_scope, findings, notes)
            if fence is None:
                findings.append(f"{symbol} (removed): no definition fence in src/"
                                + (" (the base has one)" if base_fences is not None else ""))
                continue
            if mark != ("removed", None):
                findings.append(f"{symbol}: no '{WORD}: removed' mark under its fence ({fence[0]}:{fence[1] + 1})")
                continue
            counts["removed"] += 1
            if inlined or again or same_name:
                continue
            lines = tree.lines(fence[0])
            last_copy = tree.copies.get(fence, [fence[1]])[-1]
            end = next((n for n in range(last_copy + 1, len(lines)) if FENCE.match(lines[n])), len(lines))
            code = strip_code("\n".join(lines[fence[1] + 1:end]))
            name = split_symbol(symbol)[0]
            named = name is None or re.search(r"(?<![\w~])" + re.escape(name) + r"\s*\(", code)
            if named and "{" in code:
                findings.append(f"{symbol}: removed, but a definition follows its fence ({fence[0]}:{fence[1] + 1})")
        elif mark is not None:
            findings.append(f"{symbol}: the map calls the pair {cls}, but its fence has a '{mark[0]}' mark ({fence[0]}:{fence[1] + 1})")

    # the module's data rows whose object never had a fence (at the base nor now: an object of an
    # assembly source, say): a mark naming them may stand anywhere in the module's files
    fenceless_data = [r for r in data_mine if r["class"] in ("new", "removed", "deviating")
                      and (r["class"] == "removed" if r["prototype_symbol"] == "-"  # never named: no fence either
                           else not_at_base(r["prototype_symbol"]) and r["prototype_symbol"] not in tree.fences)]

    def data_label(r) -> str:
        addresses = {a for a in (norm(r["release_address"]), norm(r["prototype_address"])) if a}
        return f"data {r['class']} {'/'.join(sorted(addresses))} {r['prototype_symbol']}"

    def fenceless_named(line: str, kind: str):
        """The fenceless data row of the mark's class that the mark names (a removed one by its prototype address)."""
        for r in fenceless_data:
            if r["class"] != kind:
                continue
            wanted = [norm(r["prototype_address"])] if kind == "removed" else [norm(r["release_address"])]
            if any(a and re.search(r"(?<![\w])0x0*" + a[2:] + r"(?![\w])", line.split("*/")[0], re.I)
                   for a in wanted):
                return r
        return None

    marked_new, mark_lines = set(), []
    for rel in own_files:
        lines = tree.lines(rel)
        for number, line in enumerate(lines):
            match = MARK.match(line)
            if not match:
                continue
            mark_lines.append(line)
            kind, address, rest = match.group(2), match.group(1) and norm(match.group(1)), match.group(3)
            clauses = [c.strip() for c in rest.split("*/")[0].split(";")[1:]]
            where = f"{rel}:{number + 1}"
            over = line_above_marks(lines, number)
            above = FENCE.match(lines[over]) if over >= 0 else None
            above_rows = by_symbol.get(above.group(2), []) if above else []
            row = by_release.get(address) or data_by_release.get(address) if address else None
            if row is not None and address not in by_release and row["class"] != kind:
                # several data rows of one address (candidates left unsure): the one the mark is about
                row = next((r for r in data_rows if norm(r["release_address"]) == address and r["class"] == kind), row)
            if (kind not in ("deviating", "removed", "new") or (kind == "removed") != (address is None)
                    or (kind != "new" and not any(clauses))
                    or (kind == "deviating" and clauses[0] in DETAILS and not any(clauses[1:]))):
                findings.append(f"{where}: malformed mark: {line.strip()}")
            elif kind == "removed":
                if not any(r["class"] == "removed" for r in above_rows) and (rel, number) not in marks_above:
                    named = fenceless_named(line, "removed")
                    owned = None if named else lent_inline(line, rel, number)
                    if named:
                        notes.append(f"{data_label(named)}: data without a fence: marked at {where}")
                    elif owned:
                        notes.append(f"{owned['prototype_symbol']}: owned by {owned['owner_file']}, inlined and marked at {where}")
                    else:
                        findings.append(f"{where}: a removed mark not under the fence of a removed row")
            elif row is None:
                findings.append(f"{where}: {WORD} {address} is no {WORD} address of the function or data map")
            elif row["class"] != kind:
                findings.append(f"{where}: the map calls {WORD} {address} {row['class']}, the mark {kind}")
            elif kind == "deviating":
                if marks_above.get((rel, number)) is row:
                    if clauses[0] in DETAILS:
                        counts[clauses[0]] += 1
                elif not any(r is row for r in above_rows):
                    if address not in by_release and any(r is row for r in fenceless_data):
                        notes.append(f"{data_label(row)}: data without a fence: marked at {where}")
                        if clauses[0] in DETAILS:
                            counts[clauses[0]] += 1
                    elif lent(row, rel, number):
                        notes.append(f"{row['prototype_symbol']}: owned by {row['owner_file']}, defined and marked at {where}")
                    elif address in by_release and not_at_base(row["prototype_symbol"]) and dropped_later(tree, row, lines, number):
                        notes.append(f"{row['prototype_symbol']}: a later build dropped it, which stands under its mark at {where}")
                    else:
                        findings.append(f"{where}: the mark for {address} is not under the fence of {row['prototype_symbol']}")
                elif clauses[0] in DETAILS:
                    counts[clauses[0]] += 1
            else:
                if above:
                    findings.append(f"{where}: a new function's mark under a prototype fence")
                elif address not in by_release and any(r is row for r in fenceless_data):
                    notes.append(f"{data_label(row)}: data without a fence: marked at {where}")
                marked_new.add(address)
    for row in mine:
        if row["class"] == "new":
            if norm(row["release_address"]) in marked_new:
                counts["new"] += 1
            else:
                findings.append(f"new {norm(row['release_address'])}: no '{WORD} {norm(row['release_address'])}: new' mark in {module_dir}")

    for row in data_mine:
        if row["class"] not in ("new", "removed", "deviating"):
            continue
        addresses = {a for a in (norm(row["release_address"]), norm(row["prototype_address"])) if a}
        label = f"data {row['class']} {'/'.join(sorted(addresses))} {row['prototype_symbol']}"
        patterns = [re.compile(r"(?<![\w])0x0*" + a[2:] + r"(?![\w])", re.I) for a in addresses]
        provider = facts.provider(row) if facts else None
        if provider:
            counts["provider"] += 1
            notes.append(f"{label}: provider data ({provider}), no annotation in src/: left out of the module's check")
            where = facts.defines_name(row["prototype_symbol"])
            if where:
                findings.append(f"{label}: provider data, but src/ defines an object of its name at {where}")
            continue
        if row["class"] == "removed":
            name = data_name(row["prototype_symbol"])
            # a file static of one name in several files: only the row's owner file holds its fence
            for rel, number in tree.fences.get(row["prototype_symbol"], []) if name else []:
                if rel != row["owner_file"]:
                    continue
                lines = tree.lines(rel)
                last_copy = tree.copies.get((rel, number), [number])[-1]
                end = next((n for n in range(last_copy + 1, len(lines)) if FENCE.match(lines[n])), len(lines))
                code = strip_code("\n".join(lines[last_copy + 1:end]))
                at = object_definition(code, name)
                if at is None:
                    continue
                defined = last_copy + 1 + code.count("\n", 0, at)
                marks = [MARK.match(line) for line in lines[last_copy + 1:defined]]
                if any(m and m.group(2) == "new" for m in marks):
                    notes.append(f"{label}: removed; the definition after its fence is the release's new object "
                                 f"of that name ({rel}:{defined + 1}, under a new mark)")
                else:
                    findings.append(f"{label}: removed, but a definition of {name} follows its fence "
                                    f"({rel}:{defined + 1})")
        size_only = facts.size_only(row) if facts else None
        if size_only:
            counts["size-only"] += 1
            notes.append(f"{label}: size-only ({size_only}): no mark needed")
            continue
        if any(p.search(line) for p in patterns for line in mark_lines):
            counts["data"] += 1
        else:
            findings.append(f"{label}: no mark of {module_dir} names its address")
            if facts and row["class"] == "deviating" and facts.image_problem:
                notes.append(f"{label}: the executables are not readable ({facts.image_problem}): "
                             "size-only not decided")

    base_files = base.files(module_dir)
    if base_files is None:
        findings.append(f"the stage 4 base is not readable ({base.problem or base.describe()}): "
                        "fences and annotation lines not compared")
    elif not base_files:
        # a folder that is new in the later build has nothing to compare; an older build's lines in it are not new
        if any(kept_sequence(tree.lines(rel)) for rel in tree.files if rel.startswith(module_dir + "/")):
            findings.append(f"the stage 4 base {base.describe()} has no file under {module_dir}/: "
                            "fences and annotation lines not compared")
        else:
            notes.append(f"{module_dir}/ is new since the stage 4 base {base.describe()}, without a fence or an "
                         "annotation line")
    else:
        for rel in base_files:
            old = base.text(rel)
            if old is None:
                findings.append(f"{rel}: not readable at the base")
                continue
            if not (tree.root / rel).exists() and rel in RENAMED:
                rel = RENAMED[rel]
            then = kept_sequence(old.splitlines())
            now = kept_sequence(tree.lines(rel)) if (tree.root / rel).exists() else []
            for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(a=then, b=now, autojunk=False).get_opcodes():
                if tag in ("delete", "replace"):
                    for line in then[i1:i2]:
                        findings.append(f"{rel}: fence or annotation line gone or out of order: {line}")
                if tag in ("insert", "replace"):
                    for line in now[j1:j2]:
                        findings.append(f"{rel}: fence or annotation line added or moved: {line}")
    return {"findings": findings, "notes": notes, "marked": dict(counts),
            "rows": dict(Counter(r["class"] for r in mine))}


def run(root: Path, module: str | None, every: bool, base: Base, images=None, providers=None) -> dict:
    listed = read_modules(root)
    if every:
        chosen = sorted(listed)
    else:
        if module not in listed:
            raise UsageError(f"{module} is not in {MODULES.as_posix()}")
        chosen = [module]
    rows = read_tsv(root / MAP)
    data_rows = read_tsv(root / DATA_MAP) if (root / DATA_MAP).exists() else []
    if not (root / DATA_MAP).exists():
        raise UsageError(f"{DATA_MAP.as_posix()} is missing")
    live_names: dict[str, list[tuple[str, str | None]]] = {}
    for r in rows:
        if r["class"] != "removed" and r["prototype_symbol"] != "-":
            name, cls = live_name(r["prototype_symbol"])
            if name:
                live_names.setdefault(name, []).append((r["prototype_symbol"], cls))
    tree = Tree(root)
    facts = DataFacts(root, tree, rows, data_rows, images, providers)
    result = {m: check_module(tree, m, rows, data_rows, live_names, base, facts) for m in chosen}
    return {"ok": all(not r["findings"] for r in result.values()), "base": base.describe(), "modules": result}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument("--check", metavar="MODULE", help="a module as stage4-modules.tsv names it (gamez/zValve)")
    target.add_argument("--all", action="store_true", help="every module of stage4-modules.tsv")
    parser.add_argument("--json", action="store_true")
    parser.add_argument("--root", type=Path, default=ROOT, help=argparse.SUPPRESS)
    parser.add_argument("--lane", choices=sorted(MARK_WORDS), default="release",
                        help="whose marks to check (default: release)")
    parser.add_argument("--base", help="git ref of the stage 4 base (default: the lane's)")
    parser.add_argument("--base-dir", type=Path, help="a snapshot tree to compare with instead of a git ref")
    args = parser.parse_args(argv)
    use_lane(args.lane)
    try:
        report = run(args.root, args.check, args.all, Base(args.root, args.base or BASE_REF, args.base_dir))
    except UsageError as error:
        print(f"srcmarks: {error}", file=sys.stderr)
        return 2
    if args.json:
        print(json.dumps(report, indent=2, sort_keys=True))
    else:
        for module, result in report["modules"].items():
            marked = ", ".join(f"{v} {k}" for k, v in sorted(result["marked"].items())) or "none"
            state = "ok" if not result["findings"] else f"{len(result['findings'])} finding(s)"
            print(f"{module}: {state}; marked {marked}; map rows "
                  + ", ".join(f"{v} {k}" for k, v in sorted(result["rows"].items())))
            for finding in result["findings"]:
                print(f"  {finding}")
            for note in result["notes"]:
                print(f"  note: {note}")
    return 0 if report["ok"] else 1


if __name__ == "__main__":
    sys.exit(main())
