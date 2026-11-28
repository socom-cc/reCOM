"""The declaration in ``src/`` that a stage-4 annotation ties to a prototype data symbol (standard library).

The prototype's source tree carries, per physical object, one owner annotation
``@socom-artifact defines <section> socom:data:0x<address>`` (``protofacts.data_annotations``: a
definition outranks an emission, then the first file in path order). This reader finds, in that
owning file, the declaration of the object's ELF symbol and splits it into what a type needs:

* the stage-5 skeleton fence ``/* @socom-skeleton stub <symbol> */`` (or ``body``) that precedes the
  generated declaration, else the one definition of the symbol's variable name in the file
  (``name$N`` and ``name$localstaticN$..`` are function statics named ``name``; ``name__<n><Class>``
  a static member defined as ``Class::name``; ``name__<n>@unnamed@<file>@`` a name in the file's
  unnamed namespace). Two definitions of the name in the file are ambiguous and give nothing;
* the declared type: the base spelling with storage class and cv-qualifiers dropped, the pointer
  depth, and the array extents (``None`` for ``[]``); a reference, a pointer to a function or a
  declarator list gives nothing;
* the comments attached to it (the block between the fence and the declaration and the rest of
  its last line), whether it lies inside a preprocessor conditional naming ``SOCOM_PORT`` (a
  port-only spelling), and its 1-based line.

Source is provisional (``AGENTS.md``): this module only reads text; what a declaration may be used
for is decided by its caller.
"""
from __future__ import annotations

import re
from pathlib import Path

FENCE = re.compile(r"/\* @socom-skeleton (stub|body) (\S+) \*/")
STORAGE = frozenset({"static", "extern", "const", "volatile", "register", "mutable", "struct", "class", "union",
                     "enum", "typename"})
NOT_A_DECLARATION = frozenset({"return", "typedef", "goto", "case", "else", "new", "delete", "sizeof", "operator",
                               "using", "friend", "inline", "virtual", "template", "throw", "do", "if", "while",
                               "for", "switch", "namespace", "public", "private", "protected", "default"})
_HEAD = re.compile(r"^(?:[A-Za-z_]\w*(?:\s*<[^;{}()]*>)?\s*(?:::\s*)?|\*\s*|&\s*)+$")
_DIM = re.compile(r"\[\s*([^\]]*?)\s*\]")
_ATTRIBUTE = re.compile(r"__attribute__\s*\(\(.*?\)\)", re.S)
_CONDITIONAL = re.compile(r"^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)$")


class Source:
    """One source file: the text, the text with comments and literals blanked, the comments, and
    the lines inside a ``SOCOM_PORT`` conditional."""

    def __init__(self, text: str):
        self.text = text.replace("\r\n", "\n")
        self.code, self.comments = blank(self.text)
        self.port_lines = port_lines(self.text)
        self.line_starts = [0] + [m.end() for m in re.finditer(r"\n", self.text)]
        self.braces = brace_spans(self.code)

    def in_block(self, offset: int) -> bool:
        """Inside a function body or a statement block (not only namespaces, ``extern "C"`` or
        initializer braces): a declaration there is a local."""

        return any(a < offset < b and kind == "block" for a, b, kind in self.braces)

    def in_type_body(self, offset: int) -> bool:
        return any(a < offset < b and kind == "type" for a, b, kind in self.braces)

    def line_of(self, offset: int) -> int:
        lo, hi = 0, len(self.line_starts)
        while lo + 1 < hi:
            mid = (lo + hi) // 2
            if self.line_starts[mid] <= offset:
                lo = mid
            else:
                hi = mid
        return lo + 1


def blank(text: str) -> tuple[str, list[tuple[int, int, str]]]:
    """``text`` with comments, string and character literals and preprocessor lines replaced by
    blanks (newlines kept, quotes kept), and the comments as (start, end, text)."""

    out, comments, i, n = list(text), [], 0, len(text)
    line_start = True
    while i < n:
        ch = text[i]
        if line_start and ch == "#" or (line_start and ch in " \t" and text[i:].lstrip(" \t").startswith("#")):
            # a preprocessor line (with continuations)
            j = i
            while j < n:
                end = text.find("\n", j)
                end = n if end < 0 else end
                if end > 0 and text[end - 1] == "\\":
                    j = end + 1
                    continue
                break
            for k in range(i, end):
                if out[k] != "\n":
                    out[k] = " "
            i = end
            continue
        line_start = ch == "\n"
        if text.startswith("/*", i):
            end = text.find("*/", i + 2)
            end = n if end < 0 else end + 2
            comments.append((i, end, text[i:end]))
            for k in range(i, end):
                if out[k] != "\n":
                    out[k] = " "
            i = end
            continue
        if text.startswith("//", i):
            end = text.find("\n", i)
            end = n if end < 0 else end
            comments.append((i, end, text[i:end]))
            for k in range(i, end):
                out[k] = " "
            i = end
            continue
        if ch in "\"'":
            j = i + 1
            while j < n and text[j] != ch and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            for k in range(i + 1, min(j, n)):
                out[k] = " "
            i = j + 1
            continue
        if ch not in " \t":
            line_start = ch == "\n"
        i += 1
    return "".join(out), comments


def brace_spans(code: str) -> list[tuple[int, int, str]]:
    """(open, close, kind) of every brace pair of the blanked code; kind is ``namespace`` (a namespace
    or ``extern "C"``), ``type`` (a class, struct, union or enum body), ``init`` (an initializer) or
    ``block`` (a function body or a statement block)."""

    out, stack = [], []
    for i, ch in enumerate(code):
        if ch == "{":
            s = max(code.rfind(";", 0, i), code.rfind("{", 0, i), code.rfind("}", 0, i))
            head = code[s + 1:i].strip()
            if re.search(r"(?:^|\s)namespace(?:\s+\w+)?$", head) or re.search(r'extern\s*"\s*"$', head):
                kind = "namespace"
            elif head.endswith("=") or head.endswith(",") or head == "" and stack and stack[-1][1] == "init":
                kind = "init"
            elif re.search(r"\b(class|struct|union|enum)\b", head) and ")" not in head:
                kind = "type"
            else:
                kind = "block"
            stack.append((i, kind))
        elif ch == "}" and stack:
            a, kind = stack.pop()
            out.append((a, i, kind))
    return sorted(out)


def port_lines(text: str) -> set[int]:
    """1-based lines inside any branch of a preprocessor conditional whose condition names SOCOM_PORT."""

    stack, out = [], set()
    for number, line in enumerate(text.split("\n"), 1):
        match = _CONDITIONAL.match(line)
        if match:
            word, rest = match.group(1), match.group(2)
            if word in ("if", "ifdef", "ifndef"):
                stack.append("SOCOM_PORT" in rest)
            elif word == "elif" and stack:
                stack[-1] = stack[-1] or "SOCOM_PORT" in rest
            elif word == "endif" and stack:
                stack.pop()
            continue
        if any(stack):
            out.add(number)
    return out


def variable_of(symbol: str) -> tuple[str, str | None, bool]:
    """(the variable name, the class that qualifies its definition or None, in an unnamed namespace)."""

    name = symbol.split("$", 1)[0]
    if name.startswith("__"):
        return name, None, False
    match = re.match(r"^(.+?)__(\d+)(.*)$", name)
    if match:
        base, count, rest = match.group(1), int(match.group(2)), match.group(3)
        scope = rest[:count]
        if scope.startswith("@unnamed@") and len(scope) == count and rest == scope:
            return base, None, True
        if len(scope) == count and rest == scope and re.fullmatch(r"[A-Za-z_]\w*", scope):
            return base, scope, False
    match = re.match(r"^(.+?)__Q(\d)(.*)$", name)
    if match:
        base, parts, rest = match.group(1), [], match.group(3)
        for _ in range(int(match.group(2))):
            length = re.match(r"^(\d+)", rest)
            if not length:
                return base, "?", False
            n = int(length.group(1))
            parts.append(rest[len(length.group(1)):len(length.group(1)) + n])
            rest = rest[len(length.group(1)) + n:]
        if rest or not parts or not re.fullmatch(r"[A-Za-z_]\w*", parts[-1]):
            return base, "?", False  # a template or an unparsed scope: not resolved here
        return base, parts[-1], False
    return name, None, False


def find(root: Path, path: str, symbol: str, cache: dict | None = None) -> dict:
    """The declaration of ``symbol`` in ``path`` (repo-relative), or ``{"why": ...}``."""

    cache = {} if cache is None else cache
    source = cache.get(path)
    if source is None:
        file = root / path
        if not file.is_file():
            return {"why": f"{path} is missing"}
        source = cache[path] = Source(file.read_text(encoding="utf-8", errors="replace"))
    name, scope, unnamed = variable_of(symbol)
    if scope == "?":
        return {"why": f"{symbol} is a member of a nested or template scope"}
    fences = [m for m in FENCE.finditer(source.text) if m.group(2) == symbol]
    if len(fences) > 1:
        return {"why": f"{len(fences)} skeleton fences for {symbol} in {path}"}
    # name$N, name$localstaticN$..: a static local of a function; anything else lives at file or
    # namespace scope (a local of the same name is another object)
    local = "$" in symbol
    if fences:
        fence = fences[0]
        stop = next((m.start() for m in FENCE.finditer(source.text, fence.end())), len(source.text))
        found = [d for d in declarations(source, name, fence.end(), stop) if d.get("scope") == scope]
        if not found:
            return {"why": f"no declaration of {name} after the skeleton fence of {symbol}"}
        decl = dict(found[0], fence=fence.group(1))
        if local and "why" not in decl and not decl["static"]:
            return {"why": f"{path}:{decl['line']} declares {name} as an automatic local, not the static object {symbol}"}
        decl["comment"] = attached_comment(source, fence.end(), decl)
    else:
        found = [d for d in declarations(source, name, 0, len(source.text))
                 if d.get("scope") == scope and not d.get("extern")]
        if local:
            automatic = [d for d in found if source.in_block(d["offset"]) and not d.get("static")]
            found = [d for d in found if source.in_block(d["offset"]) and d.get("static")]
            if not found and automatic:
                return {"why": f"{path}:{automatic[0]['line']} declares {name} as an automatic local, not the static "
                               f"object {symbol}"}
        else:
            found = [d for d in found if not source.in_block(d["offset"]) and not source.in_type_body(d["offset"])]
        if not found:
            return {"why": f"no definition of {name} in {path} (no skeleton fence for {symbol})"}
        if len({d["offset"] for d in found}) > 1:
            return {"why": f"{len(found)} definitions of {name} in {path} (lines "
                           f"{', '.join(str(d['line']) for d in found[:4])}): ambiguous"}
        decl = dict(found[0], fence=None)
        decl["comment"] = attached_comment(source, None, decl)
    decl.update(file=path, unnamed=unnamed, port=decl["line"] in source.port_lines)
    return decl


def declarations(source: Source, name: str, start: int, stop: int) -> list[dict]:
    """Every statement in ``[start, stop)`` that declares ``name`` as an object."""

    out = []
    for m in re.finditer(r"(?<![\w.])(?<!->)" + re.escape(name) + r"(?!\w)", source.code[start:stop]):
        i = start + m.start()
        decl = parse_at(source, i, name)
        if decl is not None:
            out.append(decl)
    return out


def parse_at(source: Source, i: int, name: str) -> dict | None:
    code = source.code
    s = max(code.rfind(";", 0, i), code.rfind("{", 0, i), code.rfind("}", 0, i))
    head = code[s + 1:i]
    head = _ATTRIBUTE.sub(" ", head).strip()
    if not head:
        return None
    if re.search(r"\(\s*\*\s*$", head):
        return {"why": "a pointer to a function", "offset": i, "line": source.line_of(i), "scope": None,
                "text": statement_text(source, s + 1, i)}
    if not _HEAD.match(head):
        return None
    words = re.findall(r"[A-Za-z_]\w*", re.sub(r"<[^;{}()]*>", "", head))
    if not words or any(w in NOT_A_DECLARATION for w in words):
        return None
    extern = "extern" in words
    scope = None
    qualified = re.search(r"((?:[A-Za-z_]\w*\s*::\s*)+)$", head)
    if qualified:
        parts = [p.strip() for p in qualified.group(1).split("::") if p.strip()]
        scope = parts[-1]
        head = head[:qualified.start()].strip()
    tail_at = i + len(name)
    dims_match = re.match(r"\s*((?:\[[^\]]*\]\s*)*)", code[tail_at:])
    dims_text = dims_match.group(1)
    after = code[tail_at + dims_match.end():]
    after = _ATTRIBUTE.sub(lambda m: " " * len(m.group(0)), after, count=1).lstrip()
    if not after or after[0] not in "=;({,":
        return None
    if after[0] == ",":
        return {"why": "a declarator list", "offset": i, "line": source.line_of(i), "scope": scope,
                "text": statement_text(source, s + 1, i)}
    pointers = head.count("*")
    reference = "&" in head
    base_words = [w for w in re.split(r"\s+", re.sub(r"[*&]", " ", head).strip()) if w]
    base = " ".join(w for w in base_words if w not in STORAGE)
    if not base:
        return None
    dims = []
    for d in _DIM.findall(dims_text):
        if d == "":
            dims.append(None)
        elif re.fullmatch(r"0[xX][0-9a-fA-F]+|\d+", d):
            dims.append(int(d, 0))
        else:
            dims.append(d)  # an expression: the caller withholds it
    end = code.find(";", tail_at)
    end = len(code) if end < 0 else end
    return {"offset": i, "line": source.line_of(i), "scope": scope, "extern": extern, "base": base,
            "const": "const" in words, "static": "static" in words, "pointers": pointers, "reference": reference, "dims": dims,
            "constructor_args": after[0] == "(", "text": statement_text(source, s + 1, end + 1),
            "end": end}


def statement_text(source: Source, start: int, end: int) -> str:
    text = source.code[start:end]
    return re.sub(r"\s+", " ", text).strip()[:300]


def attached_comment(source: Source, fence_end: int | None, decl: dict) -> str:
    """The comments between the fence (or the line before the declaration) and the declaration's end
    of line."""

    begin = fence_end if fence_end is not None else source.line_starts[max(decl["line"] - 2, 0)]
    end_line = source.line_of(decl.get("end", decl["offset"]))
    stop = source.line_starts[end_line] if end_line < len(source.line_starts) else len(source.text)
    return " ".join(c for a, b, c in source.comments if begin <= a < stop)
