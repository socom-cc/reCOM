"""The fake bridge for the global types step (GhidraMCP 6.0.0, Ghidra 12.1.4), on top of the globals one.

Added to ``FakeGlobals``, as the classes have it: ``get_struct_layout`` prints each component's
field name; ``apply_data_type`` resolves ``T[n]`` (one dimension) and ``T *`` it does not hold
by building them on ``T`` (``ServiceUtils.resolveDataType``) and the new data's type is then in the
table (``DataTypeManagerDB.resolve`` adds the array or pointer record); a name with two dimensions
the table lacks is an unknown type; a pointer component gets a DATA reference to its value.

With ``clear_existing`` true (``DataTypeService.applyDataType``, in one transaction): when a code
unit is at the address (none at an offcut address inside an item) ``Listing.clearCodeUnits(address,
address + length - 1, false)``, which in ``CodeManager.clearCodeUnits`` widens the start to the item
holding it and the end to the last address of the item holding the end (``adjustEndForDelaySlot``
returns ``cu.getMaxAddress()``), removes every reference from the widened range (``ReferenceDBManager.removeAllReferencesFrom``,
of any type and source; their entries at the targets go too) and every item that starts in the
range, whole; comments, labels and references to the range stay. Then ``createData``; when that
fails the transaction ends with commit false (``SwingThreadingStrategy``), so nothing changed.
``add_memory_reference`` adds one reference (``fake_references`` has the full model).
"""
from __future__ import annotations

import re

import ghidra_bridge as gb
from fake_globals import FakeGlobals
from fake_ghidra import TYPE_SIZES


class FakeGlobalTypes(FakeGlobals):
    def __init__(self, *, read_only=False, writes=gb.GLOBALTYPES_WRITES, clears=frozenset(), clear_references=frozenset()):
        super().__init__(read_only=read_only, writes=writes)
        self.added_types = []
        self.cleared = []  # (start, end) of every clear
        if writes is gb.CLEAR_WRITES:
            self.clears, self.clear_references = set(clears), set(clear_references)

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

    def clear_code_units(self, p, start, end):
        holder = next((a for a, (t, n) in p.data.items() if a < start < a + n), None)
        if holder is not None:
            start = holder
        # adjustEndForDelaySlot: the end goes to the last address of the code unit holding it
        tail = next((a + n - 1 for a, (t, n) in p.data.items() if a <= end < a + n), None)
        if tail is not None:
            end = tail
        for a in sorted(x for x in p.refs_from if start <= x <= end):
            for target, _ in p.refs_from.pop(a):
                p.refs_to[target] = [s for s in p.refs_to.get(target, []) if not s.startswith(f"From {a:08x} ")]
        for a in [x for x in p.data if start <= x <= end]:
            del p.data[a]
        self.cleared.append((start, end))

    def post_apply_data_type(self, p, d):
        if d["clear_existing"] is True:
            address, name = int(d["address"], 16), d["type_name"]
            length = self.type_length(p, name, address)
            if length is None:
                return f"ERROR: Unknown data type: {name}."
            saved = (dict(p.data), {k: list(v) for k, v in p.refs_from.items()},
                     {k: list(v) for k, v in p.refs_to.items()}, list(self.cleared))
            offcut = any(a < address < a + n for a, (t, n) in p.data.items())
            if not offcut:
                self.clear_code_units(p, address, address + max(length - 1, 0))
            answer = self.post_apply_data_type(p, dict(d, clear_existing=False))
            if not (isinstance(answer, str) and answer.startswith("Successfully")):
                p.data, p.refs_from, p.refs_to, self.cleared = saved  # endTransaction(tx, false)
            return answer
        name = d["type_name"]
        known = name in p.types
        answer = super().post_apply_data_type(p, d)
        if isinstance(answer, str) and answer.startswith("Successfully") and not known and name not in ("string",):
            path = "/" + name  # the element's category: the root for the built-ins of these tests
            p.add_type(path, self.type_length(p, name, 0))
            self.added_types.append(path)
        return answer

    def post_add_memory_reference(self, p, d):
        at, to = int(d["from_address"], 16), int(d["to_address"], 16)
        here = p.refs_from.setdefault(at, [])
        primary = not here
        if not any(t == to for t, _ in here):
            here.append((to, d["ref_type"]))
            p.refs_to.setdefault(to, []).append(f"From {at:08x} in data [{d['ref_type']}]")
        return {"status": "success", "from_address": "%08x" % at, "to_address": "%08x" % to,
                "ref_type": d["ref_type"], "source_type": d["source_type"], "operand_index": d["operand_index"],
                "is_primary": primary}
