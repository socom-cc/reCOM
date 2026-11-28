"""The prototype ELF's DWARF 1 ``.debug`` records, read for the return types of its subroutines.

Standard library only (the release tools do not import ``tools/_socom``). DWARF 1 (Unix
International, 1992): a ``.debug`` section is a chain of entries ``<length:4><tag:2><attributes>``;
an entry shorter than 8 bytes is padding. Each attribute is ``<name:2>`` whose low four bits are
its form: 1 address and 2 reference (4 bytes), 3 block with a 2-byte length, 4 block with a 4-byte
length, 5, 6, 7 data of 2, 4, 8 bytes, 8 a NUL-terminated string. A type is ``fund_type`` (2-byte
code), ``mod_fund_type`` (modifier bytes, then the code), ``user_def_type`` (reference to a type
entry) or ``mod_u_d_type`` (modifier bytes, then the reference); modifiers are 1 pointer to,
2 reference to, 3 const, 4 volatile. A subroutine without a type returns void.
"""
from __future__ import annotations

import struct
from pathlib import Path

TAG_CLASS, TAG_ENUM, TAG_GLOBAL_SUB, TAG_STRUCT, TAG_SUB, TAG_TYPEDEF, TAG_UNION = 0x02, 0x04, 0x06, 0x13, 0x14, 0x16, 0x17
TAG_FORMAL = 0x05
AT_NAME, AT_FUND, AT_MOD_FUND, AT_USER, AT_MOD_USER, AT_LOW_PC, AT_SIBLING = 0x0038, 0x0055, 0x0063, 0x0072, 0x0083, 0x0111, 0x0012
COMPOSITES = frozenset({TAG_CLASS, TAG_STRUCT, TAG_UNION})
TYPE_ATTRIBUTES = (AT_FUND, AT_MOD_FUND, AT_USER, AT_MOD_USER)


def debug_section(raw: bytes) -> bytes:
    """The bytes of the section named ``.debug`` of an ELF32 little-endian file."""

    shoff, = struct.unpack_from("<I", raw, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", raw, 0x2E)
    headers = [struct.unpack_from("<IIIIIIIIII", raw, shoff + i * shentsize) for i in range(shnum)]
    strtab = headers[shstrndx]
    for h in headers:
        start = strtab[4] + h[0]
        name = raw[start:raw.index(b"\0", start)]
        if name == b".debug":
            return raw[h[4]:h[4] + h[5]]
    raise ValueError("no .debug section")


def entries(data: bytes) -> dict[int, dict]:
    """Offset -> {tag, attributes {name: value}, children [offsets]} of every entry.

    Children are the entries between an entry and its ``sibling`` reference.
    """

    out: dict[int, dict] = {}
    pos = 0
    while pos + 4 <= len(data):
        length, = struct.unpack_from("<I", data, pos)
        if length < 8:
            pos += max(length, 4)
            continue
        end = pos + length
        tag, = struct.unpack_from("<H", data, pos + 4)
        attrs: dict[int, object] = {}
        at = pos + 6
        while at < end:
            name, = struct.unpack_from("<H", data, at)
            at += 2
            form = name & 0xF
            if form in (1, 2):
                value, = struct.unpack_from("<I", data, at)
                at += 4
            elif form == 3:
                size, = struct.unpack_from("<H", data, at)
                value, at = data[at + 2:at + 2 + size], at + 2 + size
            elif form == 4:
                size, = struct.unpack_from("<I", data, at)
                value, at = data[at + 4:at + 4 + size], at + 4 + size
            elif form == 5:
                value, = struct.unpack_from("<H", data, at)
                at += 2
            elif form == 6:
                value, = struct.unpack_from("<I", data, at)
                at += 4
            elif form == 7:
                value, = struct.unpack_from("<Q", data, at)
                at += 8
            elif form == 8:
                stop = data.index(b"\0", at)
                value, at = data[at:stop].decode("latin-1"), stop + 1
            else:
                raise ValueError(f"DWARF 1 entry at 0x{pos:x}: attribute 0x{name:04x} has unknown form {form}")
            attrs[name] = value
        out[pos] = {"tag": tag, "attributes": attrs}
        pos = end
    return out


def type_kind(table: dict[int, dict], attrs: dict, depth: int = 0) -> str:
    """``void``, ``fundamental``, ``pointer`` (pointer or reference), ``enum``, ``composite``
    (class, structure or union by value) or ``other`` for the type an entry's attributes name."""

    if AT_FUND in attrs:
        return "fundamental"
    if AT_MOD_FUND in attrs:
        mods = attrs[AT_MOD_FUND][:-2]
        return "pointer" if any(m in (1, 2) for m in mods) else "fundamental"
    if AT_USER in attrs or AT_MOD_USER in attrs:
        if AT_MOD_USER in attrs:
            block = attrs[AT_MOD_USER]
            if any(m in (1, 2) for m in block[:-4]):
                return "pointer"
            ref, = struct.unpack_from("<I", block, len(block) - 4)
        else:
            ref = attrs[AT_USER]
        target = table.get(ref)
        if target is None:
            return "other"
        if target["tag"] in COMPOSITES:
            return "composite"
        if target["tag"] == TAG_ENUM:
            return "enum"
        if target["tag"] == TAG_TYPEDEF and depth < 8:
            return type_kind(table, target["attributes"], depth + 1)
        return "other"
    return "void"


def subroutines(path: Path) -> dict[int, dict]:
    """Low pc -> {return: kind, params: [(name, kind)]} of every DWARF subroutine record (kinds
    as ``type_kind``; the parameters are the formal_parameter entries before its sibling)."""

    table = entries(debug_section(Path(path).read_bytes()))
    offsets = sorted(table)
    out: dict[int, dict] = {}
    for index, offset in enumerate(offsets):
        entry = table[offset]
        attrs = entry["attributes"]
        if entry["tag"] not in (TAG_GLOBAL_SUB, TAG_SUB) or AT_LOW_PC not in attrs:
            continue
        sibling = attrs.get(AT_SIBLING, offset + 1)
        params = []
        for child in offsets[index + 1:]:
            if child >= sibling:
                break
            if table[child]["tag"] == TAG_FORMAL:
                params.append((table[child]["attributes"].get(AT_NAME), type_kind(table, table[child]["attributes"])))
        out[attrs[AT_LOW_PC]] = {"return": type_kind(table, attrs), "params": params}
    return out


def subroutine_returns(path: Path) -> dict[int, str]:
    """Low pc -> the kind of type its DWARF subroutine record returns (``type_kind``)."""

    return {pc: row["return"] for pc, row in subroutines(path).items()}


# --- variables and the types they name ------------------------------------------------------
#
# Read for the release lane's global types step (``globaltypes.py``). Tags, attributes, the
# location atoms and the subscript formats are DWARF 1.1.0 (Unix International, 1993), checked
# against the prototype: 689 global_variable and 2,656 local_variable records, of which 881 have a
# fixed address (function or file statics); every addressed record's location is ``OP_ADDR <u32>``.
# Metrowerks writes no typedef and no pointer_type entries: pointers and references are modifiers.

TAG_ARRAY, TAG_GLOBAL_VAR, TAG_LOCAL_VAR, TAG_MEMBER, TAG_UNIT, TAG_SUBTYPE, TAG_INHERIT, TAG_MEMBER_PTR = \
    0x01, 0x07, 0x0C, 0x0D, 0x11, 0x15, 0x1C, 0x1F
TAG_LEXICAL = 0x0B
AT_LOCATION, AT_BYTE_SIZE, AT_SUBSCR, AT_BIT_SIZE, AT_MANGLED = 0x0023, 0x00B6, 0x00A3, 0x00D6, 0x2008
OP_ADDR, OP_CONST, OP_ADD = 0x03, 0x04, 0x07
MOD_POINTER, MOD_REFERENCE, MOD_CONST, MOD_VOLATILE = 0x01, 0x02, 0x03, 0x04
TAG_NAMES = {TAG_CLASS: "class", TAG_STRUCT: "structure", TAG_UNION: "union", TAG_ENUM: "enum"}
# Fundamental type codes Metrowerks writes for the R5900, spelled as the prototype program spells
# them (the stage-2 DWARF import, ``tools/_socom/type_apply.py`` FUND_TYPES, read as a fact, not
# imported): the EE's 64-bit long is longlong; 0x8208 is GNU's FT_unsigned_long_long; 0xA510 the
# 128-bit unsigned integer (u_long128); 0x0015 FT_boolean is bool; FT_pointer (0x000D) void *.
FUNDAMENTAL = {
    0x0001: ("char", 1), 0x0002: ("schar", 1), 0x0003: ("uchar", 1), 0x0004: ("short", 2), 0x0005: ("short", 2),
    0x0006: ("ushort", 2), 0x0007: ("int", 4), 0x0008: ("int", 4), 0x0009: ("uint", 4), 0x000A: ("longlong", 8),
    0x000B: ("longlong", 8), 0x000C: ("ulonglong", 8), 0x000D: ("void *", 4), 0x000E: ("float", 4),
    0x000F: ("double", 8), 0x0014: ("void", None), 0x0015: ("bool", 1), 0x8008: ("longlong", 8),
    0x8208: ("ulonglong", 8), 0xA510: ("uint128", 16)}


class Debug:
    """The prototype's ``.debug`` entries with their tree (parents by sibling chains)."""

    def __init__(self, data: bytes):
        self.table = entries(data)
        self.offsets = sorted(self.table)
        self.parent: dict[int, int] = {}
        self.children: dict[int, list[int]] = {}
        index = {o: i for i, o in enumerate(self.offsets)}
        # An entry with a sibling owns the entries up to it; its first child is the next entry,
        # each later child the sibling of the one before.
        for offset in self.offsets:
            sibling = self.table[offset]["attributes"].get(AT_SIBLING)
            i = index[offset] + 1
            kids = []
            if sibling is not None and i < len(self.offsets) and self.offsets[i] < sibling:
                child = self.offsets[i]
                while child is not None and child < sibling and child in self.table:
                    kids.append(child)
                    self.parent[child] = offset
                    child = self.table[child]["attributes"].get(AT_SIBLING)
            self.children[offset] = kids

    @classmethod
    def load(cls, path: Path) -> "Debug":
        return cls(debug_section(Path(path).read_bytes()))

    def enclosing(self, offset: int, tags) -> int | None:
        at = self.parent.get(offset)
        while at is not None and self.table[at]["tag"] not in tags:
            at = self.parent.get(at)
        return at

    # -- types --

    def describe(self, attrs: dict, depth: int = 0) -> dict:
        """The type an entry's type attribute names, as a tree of plain dicts:

        ``{"kind": "fundamental", "code", "name", "size"}``, ``{"kind": "pointer", "to", "reference"}``,
        ``{"kind": "array", "counts", "element", "size"}``, ``{"kind": "composite"|"enum", "tag", "name",
        "size", "die"}``, ``{"kind": "function"}``, ``{"kind": "member-pointer"}``, ``{"kind": "void"}`` or
        ``{"kind": "unknown", "why"}``. ``const``/``volatile`` are dropped (Ghidra types do not carry them).
        """

        if AT_FUND in attrs:
            return self.fundamental(attrs[AT_FUND])
        if AT_MOD_FUND in attrs:
            block = attrs[AT_MOD_FUND]
            return self.modified(block[:-2], self.fundamental(struct.unpack_from("<H", block, len(block) - 2)[0]))
        if AT_USER in attrs:
            return self.user(attrs[AT_USER], depth)
        if AT_MOD_USER in attrs:
            block = attrs[AT_MOD_USER]
            ref, = struct.unpack_from("<I", block, len(block) - 4)
            return self.modified(block[:-4], self.user(ref, depth))
        return {"kind": "void"}

    @staticmethod
    def fundamental(code: int) -> dict:
        if code not in FUNDAMENTAL:
            return {"kind": "unknown", "why": f"fundamental type 0x{code:04x}"}
        name, size = FUNDAMENTAL[code]
        if code == 0x000D:
            return {"kind": "pointer", "to": {"kind": "void"}, "reference": False}
        if code == 0x0014:
            return {"kind": "void"}
        return {"kind": "fundamental", "code": code, "name": name, "size": size}

    @staticmethod
    def modified(mods: bytes, inner: dict) -> dict:
        # DWARF 1: the first modifier applies to the result of the ones after it.
        out = inner
        for m in reversed(mods):
            if m in (MOD_POINTER, MOD_REFERENCE):
                out = {"kind": "pointer", "to": out, "reference": m == MOD_REFERENCE}
            elif m not in (MOD_CONST, MOD_VOLATILE):
                return {"kind": "unknown", "why": f"type modifier {m}"}
        return out

    def user(self, ref: int, depth: int) -> dict:
        entry = self.table.get(ref)
        if entry is None or depth > 16:
            return {"kind": "unknown", "why": f"type reference 0x{ref:x} {'too deep' if entry else 'missing'}"}
        tag, attrs = entry["tag"], entry["attributes"]
        if tag in TAG_NAMES:
            kind = "enum" if tag == TAG_ENUM else "composite"
            return {"kind": kind, "tag": TAG_NAMES[tag], "name": attrs.get(AT_NAME), "size": attrs.get(AT_BYTE_SIZE),
                    "die": ref}
        if tag == TAG_ARRAY:
            return self.array(ref, attrs, depth)
        if tag == TAG_SUBTYPE:
            return {"kind": "function"}
        if tag == TAG_MEMBER_PTR:
            return {"kind": "member-pointer"}
        if tag == TAG_TYPEDEF:
            return self.describe(attrs, depth + 1)
        return {"kind": "unknown", "why": f"type entry tag 0x{tag:x}"}

    def array(self, ref: int, attrs: dict, depth: int) -> dict:
        data = attrs.get(AT_SUBSCR, b"")
        counts, cursor, element = [], 0, None
        try:
            while cursor < len(data):
                fmt = data[cursor]
                cursor += 1
                if fmt == 0x8:  # FMT_ET: the element type attribute, last
                    encoded, = struct.unpack_from("<H", data, cursor)
                    cursor += 2
                    form = encoded & 0xF
                    if form == 5:
                        value = struct.unpack_from("<H", data, cursor)[0]
                    elif form in (2, 6):
                        value = struct.unpack_from("<I", data, cursor)[0]
                    elif form == 3:
                        size, = struct.unpack_from("<H", data, cursor)
                        value = data[cursor + 2:cursor + 2 + size]
                    else:
                        raise ValueError(f"element form {form}")
                    element = self.describe({encoded: value}, depth + 1)
                    break
                if fmt != 0x0:  # only FMT_FT_C_C (fundamental index, constant bounds) is decoded
                    raise ValueError(f"subscript format {fmt}")
                low, high = struct.unpack_from("<ii", data, cursor + 2)
                cursor += 10
                if low != 0 or high < low - 1:
                    raise ValueError(f"bounds {low}..{high}")
                counts.append(high - low + 1)
        except (ValueError, struct.error) as exc:
            return {"kind": "unknown", "why": f"array 0x{ref:x}: {exc}"}
        if element is None or not counts:
            return {"kind": "unknown", "why": f"array 0x{ref:x} without element or bounds"}
        return {"kind": "array", "counts": counts, "element": element, "size": attrs.get(AT_BYTE_SIZE), "die": ref}

    def layout(self, die: int) -> dict:
        """Members and bases of a composite entry: ``{"members": [(name, offset, type, bit_size)],
        "bases": [(type, offset)]}`` in record order; offsets from ``OP_CONST k OP_ADD``."""

        members, bases = [], []
        for child in self.children.get(die, []):
            entry = self.table[child]
            if entry["tag"] not in (TAG_MEMBER, TAG_INHERIT):
                continue
            attrs = entry["attributes"]
            location = attrs.get(AT_LOCATION, b"")
            offset = None
            if len(location) == 6 and location[0] == OP_CONST and location[5] == OP_ADD:
                offset, = struct.unpack_from("<I", location, 1)
            kind = self.describe(attrs)
            if entry["tag"] == TAG_INHERIT:
                bases.append((kind, offset))
            else:
                members.append((attrs.get(AT_NAME), offset, kind, attrs.get(AT_BIT_SIZE)))
        return {"members": members, "bases": bases}


AT_BIT_OFFSET = 0x00C5


def bitfields(debug: Debug, die: int, base: int = 0, depth: int = 0) -> list[tuple]:
    """Bitfield members of a composite and its bases: ``(name, first bit, bit count)`` with bits
    counted from the object's start (byte * 8 + bit). Metrowerks' ``bit_offset`` is the position of
    the field's lowest bit in its little-endian storage unit (``tools/_socom/type_apply.py`` DECISIONS:
    ``__ct__8CAiEventFv`` sets ``m_visible`` with byte 0x1a bit 0)."""

    out = []
    if depth > 8:
        return out
    for child in debug.children.get(die, []):
        entry = debug.table[child]
        attrs = entry["attributes"]
        location = attrs.get(AT_LOCATION, b"")
        offset = struct.unpack_from("<I", location, 1)[0] if len(location) == 6 and location[0] == OP_CONST else None
        if offset is None:
            continue
        if entry["tag"] == TAG_MEMBER and attrs.get(AT_BIT_SIZE):
            out.append((attrs.get(AT_NAME), (base + offset) * 8 + attrs.get(AT_BIT_OFFSET, 0), attrs[AT_BIT_SIZE]))
        elif entry["tag"] == TAG_INHERIT:
            kind = debug.describe(attrs)
            if kind.get("kind") == "composite":
                out += bitfields(debug, kind["die"], base + offset, depth + 1)
    return sorted(out, key=lambda f: f[1])


def bits_fit(fields: list[tuple], first_byte: int, width: int, bits: int) -> str | None:
    """None when the bits a store writes into the unit at ``first_byte`` are whole bitfields of
    ``fields``; else what they hit (part of a field, or bits no field holds)."""

    written = {first_byte * 8 + i for i in range(8 * width) if bits >> i & 1}
    unit = set(range(first_byte * 8, (first_byte + width) * 8))
    if not any(unit & set(range(start, start + count)) for _, start, count in fields):
        return None  # no bitfield in that unit: a mask on a plain member (flags |= 1)
    covered = set()
    for name, start, count in fields:
        span = set(range(start, start + count))
        hit = span & written
        if hit and hit != span:
            lo = min(hit) - first_byte * 8
            return (f"bit {lo} of the {width}-byte unit at +{first_byte} is part of {name} "
                    f"(bits {start - first_byte * 8}..{start - first_byte * 8 + count - 1})")
        covered |= hit
    stray = sorted(written - covered)
    if stray:
        return f"bit {stray[0] - first_byte * 8} of the {width}-byte unit at +{first_byte} is in no bitfield"
    return None


def type_size(debug: Debug, kind: dict) -> int | None:
    """Bytes of a described type (pointers 4), None when the record does not say."""

    k = kind["kind"]
    if k == "pointer":
        return 4
    if k in ("fundamental", "composite", "enum"):
        return kind.get("size")
    if k == "array":
        element = type_size(debug, kind["element"])
        if element is None:
            return kind.get("size")
        total = element
        for n in kind["counts"]:
            total *= n
        return total
    return None


def variables(debug: Debug) -> list[dict]:
    """Every DWARF variable record with a fixed address (``OP_ADDR``): global variables, file statics
    (a local_variable record of a compile unit) and function statics (one inside a subroutine).

    ``{"die", "address", "name", "mangled", "scope", "unit", "function", "type"}``, by address then entry.
    """

    out = []
    for offset in debug.offsets:
        entry = debug.table[offset]
        if entry["tag"] not in (TAG_GLOBAL_VAR, TAG_LOCAL_VAR):
            continue
        attrs = entry["attributes"]
        location = attrs.get(AT_LOCATION, b"")
        if len(location) != 5 or location[0] != OP_ADDR:
            continue
        address, = struct.unpack_from("<I", location, 1)
        unit = debug.enclosing(offset, (TAG_UNIT,))
        function = debug.enclosing(offset, (TAG_GLOBAL_SUB, TAG_SUB))
        if entry["tag"] == TAG_GLOBAL_VAR:
            scope = "global"
        else:
            scope = "function static" if function is not None else "file static"
        out.append({"die": offset, "address": address, "name": attrs.get(AT_NAME), "mangled": attrs.get(AT_MANGLED),
                    "scope": scope, "unit": debug.table[unit]["attributes"].get(AT_NAME) if unit is not None else None,
                    "function": debug.table[function]["attributes"].get(AT_NAME) if function is not None else None,
                    "type": debug.describe(attrs)})
    return sorted(out, key=lambda v: (v["address"], v["die"]))
