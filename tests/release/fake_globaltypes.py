"""The fake bridge for the global types step (GhidraMCP 6.0.0, Ghidra 12.1.4), on top of the globals one.

Added to ``FakeGlobals``, as the classes have it: ``get_struct_layout`` prints each component's
field name; ``apply_data_type`` resolves ``T[n]`` (one dimension) and ``T *`` it does not hold
by building them on ``T`` (``ServiceUtils.resolveDataType``) and the new data's type is then in the
table (``DataTypeManagerDB.resolve`` adds the array or pointer record); a name with two dimensions
the table lacks is an unknown type; a pointer component gets a DATA reference to its value.
"""
from __future__ import annotations

import re

import ghidra_bridge as gb
from fake_globals import FakeGlobals
from fake_ghidra import TYPE_SIZES


class FakeGlobalTypes(FakeGlobals):
    def __init__(self, *, read_only=False, writes=gb.GLOBALTYPES_WRITES):
        super().__init__(read_only=read_only, writes=writes)
        self.added_types = []

    def get_get_struct_layout(self, q):
        p = self.program(q["program"])
        name = q["struct_name"]
        if name not in p.layouts:
            return f"Data type is not a structure: {name}" if name in p.types else f"Structure not found: {name}"
        rows = "".join(f"{o:6d} | {s:4d} | {t:<20s} | {f}\n" for o, s, t, f in p.layouts[name])
        return f"Structure: {name}\nSize: 0 bytes\nAlignment: 1\n\nLayout:\nOffset | Size | Type | Name\n-------|------|------|-----\n{rows}"

    def type_length(self, p, name, address):
        if name in p.types:
            return p.types[name][0][1]
        if name.endswith("*"):
            return 4
        match = re.fullmatch(r"(.*?)\[(\d+)\]", name)
        if match and "[" not in match.group(1):
            inner = self.type_length(p, match.group(1).strip(), address)
            return None if inner is None else inner * int(match.group(2))
        if match:
            return None  # resolveDataType reads one dimension: "int[2][3]" is unknown unless held
        return TYPE_SIZES.get(name)

    def pointer_offsets(self, p, name):
        if name.endswith("*"):
            return [0]
        match = re.fullmatch(r"(.*?)\[(\d+)\]", name)
        if match:
            element = match.group(1).strip()
            size = self.type_length(p, element, 0) or 0
            return [k * size + o for k in range(int(match.group(2))) for o in self.pointer_offsets(p, element)]
        return [o for o, s, t, f in p.layouts.get(name, []) if t.endswith("*")]

    def post_apply_data_type(self, p, d):
        name = d["type_name"]
        known = name in p.types
        answer = super().post_apply_data_type(p, d)
        if isinstance(answer, str) and answer.startswith("Successfully") and not known and name not in ("string",):
            path = "/" + name  # the element's category: the root for the built-ins of these tests
            p.add_type(path, self.type_length(p, name, 0))
            self.added_types.append(path)
        return answer
