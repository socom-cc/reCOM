"""Code evidence about globals and classes, read from the instructions of both executables.

Used by ``globaltypes.py`` (the types of named globals). Standard library only; nothing here reads
Ghidra. The register states are the must-analysis of ``dataflow.py`` (addresses from ``lui`` pairs
and ``$gp``) with two more kinds of value:

* ``("const", n)``: ``addiu``/``ori rt, $zero, n`` (moves keep it, anything else that writes the
  register drops it);
* ``("new", n)``: ``v0`` after a call to ``operator new`` whose ``a0`` was ``("const", n)`` after the
  delay slot (the allocation size).

Per function of a side (its extents from ``docs/release/function-map.tsv``) the scan keeps:

* every load and store with a fixed target (``address`` plus the register offset), its width and
  the stored value where it is a constant or an address (a vtable pointer stored into an object, a
  0 or 1 stored into a flag byte);
* every call (``jal``, and a ``j`` that leaves the function: a tail call) with its target and the
  argument registers ``a0``..``a2`` after the delay slot.

``this_accesses`` follows the entry value of ``a0`` through one function (``addiu`` and moves add
an offset; a call drops the caller-saved registers): the loads and stores through it with their
offsets and widths, and the calls that receive ``this`` plus an offset (a base or member
constructor). It is read for constructors and destructors.
"""
from __future__ import annotations

from collections import defaultdict

import dataflow
import mips

A0, A1, A2, V0 = 4, 5, 6, 2
LEFT = frozenset({0x22, 0x2A, 0x1A, 0x2C})  # lwl swl ldl sdl: the access ends at the address
RIGHT = frozenset({0x26, 0x2E, 0x1B, 0x2D})  # lwr swr ldr sdr: the access starts at the address


def access_range(opcode: int, address: int, width: int) -> tuple[int, int]:
    """(first byte, width) an access covers; the left half of an unaligned pair ends at its address."""

    if opcode in LEFT:
        return address - (width - 1), width
    return address, width


def call_target(word: int, pc: int) -> int | None:
    if (word >> 26) in (2, 3):
        return mips.jump_target(word, pc)
    return None


STACK = 1000  # state key of the stack slot sp+k: STACK + k (registers are 0..31)
UNIT_LOADS = {0x20: 1, 0x24: 1, 0x21: 2, 0x25: 2, 0x23: 4, 0x27: 4}  # lb lbu lh lhu lw lwu
UNIT_STORES = {0x28: 1, 0x29: 2, 0x2B: 4}  # sb sh sw


def full(width: int) -> int:
    return (1 << (8 * width)) - 1


def unit_of(value):
    return value if isinstance(value, tuple) and value and value[0] == "unit" and isinstance(value[3], tuple) else None


def mask_step(word: int, state: dict, out: dict, key) -> dict:
    """Read-modify-write of a storage unit: ``("unit", (unit key, width), (), (kept bits, set bits))``.

    A load whose unit is ``key`` starts it (every bit kept); ``andi`` or ``and`` with a constant
    (a ``li`` mask) clears bits, ``ori`` or ``or`` with a constant sets bits, ``or`` with another value
    keeps the unit (the new field value comes from that value, inside the cleared bits). The store of
    such a value to its own unit writes ``~kept | set`` (``written_bits``)."""

    op = word >> 26
    rs, rt, rd = (word >> 21) & 0x1F, (word >> 16) & 0x1F, (word >> 11) & 0x1F
    if op in UNIT_LOADS and key is not None and rt:
        out = dict(out)
        out[rt] = ("unit", (key, UNIT_LOADS[op]), (), (full(UNIT_LOADS[op]), 0))
    elif op in (0x0C, 0x0D) and rt and unit_of(state.get(rs)):
        u = state[rs]
        keep, setb = u[3]
        imm = word & 0xFFFF
        out = dict(out)
        out[rt] = ("unit", u[1], (), (keep & imm, setb & imm) if op == 0x0C else (keep, setb | imm))
    elif op == 0 and (word & 0x3F) in (0x24, 0x25) and rd:
        a, b = state.get(rs), state.get(rt)
        u, other = (a, b) if unit_of(a) else (b, a) if unit_of(b) else (None, None)
        if u is not None and not unit_of(other):
            keep, setb = u[3]
            width = u[1][1]
            n = other[1] & full(width) if isinstance(other, tuple) and other and other[0] == "const" \
                and other[3] == 0 else None
            if (rs == 0 or rt == 0) and (word & 0x3F) == 0x25:
                n = 0  # a move
            out = dict(out)
            if (word & 0x3F) == 0x24:
                if n is None:
                    out.pop(rd, None)  # an unknown mask
                else:
                    out[rd] = ("unit", u[1], (), (keep & n, setb & n))
            else:
                out[rd] = ("unit", u[1], (), (keep, setb | (n or 0)))
    return out


def written_bits(value, key, width: int) -> int | None:
    """The bits a store of ``value`` to the unit ``key`` writes, when it is that unit's modified value
    and writes part of it only; else None."""

    u = unit_of(value)
    if u is None or u[1] != (key, width):
        return None
    keep, setb = u[3]
    bits = (~keep | setb) & full(width)
    return bits if bits not in (0, full(width)) else None


def fixed_target(word: int, state: dict, gp: int | None) -> int | None:
    """The fixed address a load or store goes to (as ``dataflow.references`` computes it)."""

    rs = (word >> 21) & 0x1F
    imm = mips.simm(word)
    if rs == mips.GP and gp is not None:
        return gp + imm
    src = state.get(rs)
    if not isinstance(src, tuple) or not src or not isinstance(src[3], int) or isinstance(src[3], bool):
        return None
    if src[0] == "hi" and src[3] == 0:
        return src[1] + imm
    if src[0] == "addr":
        return src[1] + src[3] + imm
    return None


def _step(word: int, local: int, state: dict, gp: int | None) -> dict:
    out = dataflow._step(word, local, state, gp)
    op = word >> 26
    rs, rt = (word >> 21) & 0x1F, (word >> 16) & 0x1F
    out = mask_step(word, state, out, fixed_target(word, state, gp) if op in UNIT_LOADS else None)
    if op in (0x09, 0x0D) and rs == 0 and rt:
        out = dict(out)
        out[rt] = ("const", mips.simm(word) if op == 0x09 else word & 0xFFFF, (local,), 0)
    elif op == 0x0F and rt and (word & 0xFFFF) not in mips.ADDRESS_HI:
        # a constant's high half (a float's bit pattern: lui v1,0x3fa6; ori v0,v1,0x6666)
        out = dict(out)
        out[rt] = ("const", (word & 0xFFFF) << 16, (local,), 0)
    elif op in (0x09, 0x0D) and rt and isinstance(state.get(rs), tuple) and state[rs][0] == "const" \
            and state[rs][3] == 0:
        out = dict(out)
        n = state[rs][1]
        out[rt] = ("const", (n + mips.simm(word)) & 0xFFFFFFFF if op == 0x09 else n | (word & 0xFFFF), (local,), 0)
    elif rs == mips.SP and op in dataflow.STORES:
        # a value kept in a stack slot (unoptimised code keeps the object's address there)
        out = {k: v for k, v in out.items() if not (k >= STACK and abs(k - STACK - mips.simm(word)) < 8)}
        value = ("const", 0, (), 0) if rt == 0 else state.get(rt)
        if op in (0x2B, 0x3F) and value is not None and value[0] in ("addr", "const", "new"):
            out[STACK + mips.simm(word)] = value
    elif rs == mips.SP and op in (0x23, 0x37) and rt:
        value = state.get(STACK + mips.simm(word))
        if value is not None:
            out = dict(out)
            out[rt] = value
    return out


def flow(words, start: int, count: int, base: int, gp: int | None, new_functions=frozenset(),
         returns_this=frozenset()) -> list:
    """``dataflow._flow`` with constants and allocation results (see the module text); after a call to
    a constructor (``returns_this``) ``v0`` holds the address its ``a0`` held (Metrowerks constructors
    return ``this``)."""

    succ = mips._successors(words, start, count, base)
    first = base + 4 * start
    state_in: list = [None] * count
    pending: list[int] = []
    root = 0
    while True:
        while root < count and state_in[root] is not None:
            root += 1
        if root >= count:
            return state_in
        state_in[root] = {}
        pending.append(root)
        while pending:
            local = pending.pop()
            out = _step(words[start + local], local, state_in[local], gp)
            if local and dataflow.is_call(words[start + local - 1]):
                a0 = out.get(A0)
                out = {r: v for r, v in out.items() if not (mips.CALLER_SAVED >> r) & 1}
                target = call_target(words[start + local - 1], first + 4 * (local - 1))
                if target in new_functions and a0 is not None and a0[0] == "const" and a0[3] == 0:
                    out[V0] = ("new", a0[1], (), 0)
                elif target in returns_this and a0 is not None and a0[0] == "addr" and a0[3] == 0:
                    out[V0] = ("addr", a0[1], (), 0)
            for nxt in succ[local]:
                old = state_in[nxt]
                if old is None:
                    state_in[nxt] = out
                    pending.append(nxt)
                elif old:
                    merged = {r: v for r, v in old.items() if out.get(r) == v}
                    if len(merged) != len(old):
                        state_in[nxt] = merged
                        pending.append(nxt)


def value_of(state: dict, register: int):
    """("addr", address) / ("const", n) / ("new", n) for a register, else None ($zero is 0)."""

    if register == 0:
        return ("const", 0)
    v = state.get(register)
    if v is None or v[3] != 0 or v[0] == "hi":
        return None
    return (v[0], v[1])


class Side:
    """One executable's functions, scanned once for accesses, stored values and calls."""

    def __init__(self, role: str, image, spans, gp: int | None, new_functions=frozenset(), returns_this=frozenset()):
        self.role, self.image, self.gp = role, image, gp
        self.words = mips.words_of(image.data)
        self.spans = sorted(spans)  # (start, size)
        self.new_functions = frozenset(new_functions)
        self.returns_this = frozenset(returns_this)
        self.accesses: dict[int, list[dict]] = defaultdict(list)  # target -> accesses (first byte)
        self.calls: list[dict] = []
        self.scanned = False

    def function_words(self, start: int, size: int) -> tuple[int, int] | None:
        first = (start - self.image.base) // 4
        count = size // 4
        if start < self.image.base or start % 4 or count <= 0 or first + count > len(self.words):
            return None
        return first, count

    def scan(self) -> "Side":
        if self.scanned:
            return self
        for start, size in self.spans:
            self.scan_function(start, size)
        self.scanned = True
        return self

    def scan_function(self, start: int, size: int) -> None:
        place = self.function_words(start, size)
        if place is None:
            return
        first, count = place
        base = self.image.base
        states = flow(self.words, first, count, base, self.gp, self.new_functions, self.returns_this)
        for ref in dataflow.references(self.words, first, count, base, self.gp, states):
            if ref.kind == "addr" or ref.off is None:
                continue
            word = self.words[first + ref.index]
            opcode = word >> 26
            at, width = access_range(opcode, ref.address + ref.off, ref.width)
            value = bits = None
            if ref.kind == "store" and states[ref.index] is not None:
                value = value_of(states[ref.index], (word >> 16) & 0x1F)
                if opcode in UNIT_STORES:
                    bits = written_bits(states[ref.index].get((word >> 16) & 0x1F), at, width)
            self.accesses[at].append({"function": start, "at": start + 4 * ref.index, "kind": ref.kind,
                                      "width": width, "opcode": opcode, "value": value, "gp": ref.gp,
                                      "bits": bits})
        for local in range(count):
            word = self.words[first + local]
            pc = start + 4 * local
            target = call_target(word, pc)
            if target is None or (word >> 26 == 2 and start <= target < start + size):
                continue
            state = states[local]
            if state is None or local + 1 >= count:
                continue
            after = _step(self.words[first + local + 1], local + 1, _step(word, local, state, self.gp), self.gp)
            self.calls.append({"function": start, "at": pc, "target": target, "tail": word >> 26 == 2,
                               "args": [value_of(after, r) for r in (A0, A1, A2)]})

    def accesses_in(self, address: int, size: int) -> list[dict]:
        """Accesses whose first byte lies in [address, address + size), with their offset."""

        out = []
        for at in range(address, address + size):
            for a in self.accesses.get(at, ()):
                out.append(dict(a, offset=at - address))
        # an access that starts before the object and reaches into it
        for back in range(1, 16):
            for a in self.accesses.get(address - back, ()):
                if a["width"] > back:
                    out.append(dict(a, offset=-back))
        return sorted(out, key=lambda a: (a["offset"], a["at"]))


# --- this ---------------------------------------------------------------------------------------

def _this_step(word: int, state: dict) -> dict:
    """Register values: an int (``this`` plus that offset), ``("m", k, add)`` (the pointer loaded from
    ``this+k``, plus ``add``), ``("const", n, (), 0)`` and mask units (``mask_step``)."""

    op = word >> 26
    rs, rt, rd = (word >> 21) & 0x1F, (word >> 16) & 0x1F, (word >> 11) & 0x1F
    src = member_pointer(state.get(rs))
    if op in (0x09, 0x19):  # addiu, daddiu
        out = {r: v for r, v in state.items() if r != rt}
        if rt and isinstance(src, int):
            out[rt] = src + mips.simm(word)
        elif rt and isinstance(src, tuple) and src[0] == "m":
            out[rt] = ("m", src[1], src[2] + mips.simm(word))
        elif rt and rs == 0 and op == 0x09:
            out[rt] = ("const", mips.simm(word), (), 0)
        return out
    if op == 0 and (word & 0x3F) in (0x21, 0x2D, 0x25) and (rs == 0 or rt == 0):
        out = {r: v for r, v in state.items() if r != rd}
        moved = state.get(rs or rt)
        if rd and moved is not None:
            out[rd] = moved
        return out
    written = mips.written_registers(word)
    out = state if not any(r in state for r in written) else {r: v for r, v in state.items() if r not in written}
    key = None
    if op in UNIT_LOADS and isinstance(src, int):
        key = ("this", src + mips.simm(word))
    elif op in UNIT_LOADS and isinstance(src, tuple) and src[0] == "m":
        key = ("via", src[1], src[2] + mips.simm(word))
    out = mask_step(word, state, out, key)
    if op == 0x23 and rt and key is not None and key[0] == "this":
        # a word read through this is a mask unit and, if dereferenced, the pointer member at that offset
        out[rt] = out[rt] + (key[1],)
    return out


def member_pointer(value):
    """A register read as an address: ints (this + k) as they are, the word loaded from this+k as
    ``("m", k, 0)``."""

    if isinstance(value, tuple) and value and value[0] == "unit" and len(value) == 5:
        return ("m", value[4], 0)
    return value


def this_accesses(side: Side, start: int, size: int) -> dict:
    """Loads, stores and calls through the entry ``a0`` of one function (sorted, distinct):
    ``accesses`` (kind, offset, width) through this; ``calls`` (target, offset) receiving this plus an
    offset; ``via`` (k, kind, offset, width) through the pointer member at this+k; ``masks``
    ("this", offset, width, bits) or ("via", k, offset, width, bits): the bits a read-modify-write of a
    storage unit writes."""

    place = side.function_words(start, size)
    if place is None:
        return {"accesses": [], "calls": []}
    first, count = place
    words = side.words
    succ = mips._successors(words, first, count, side.image.base)
    state_in: list = [None] * count
    state_in[0] = {A0: 0}
    pending = [0]
    while pending:
        local = pending.pop()
        out = _this_step(words[first + local], state_in[local])
        if local and dataflow.is_call(words[first + local - 1]):
            out = {r: v for r, v in out.items() if not (mips.CALLER_SAVED >> r) & 1}
        for nxt in succ[local]:
            old = state_in[nxt]
            if old is None:
                state_in[nxt] = out
                pending.append(nxt)
            else:
                merged = {r: v for r, v in old.items() if out.get(r) == v}
                if len(merged) != len(old):
                    state_in[nxt] = merged
                    pending.append(nxt)
    accesses, calls, via, masks = set(), set(), set(), set()
    for local in range(count):
        state = state_in[local]
        if not state:
            continue
        word = words[first + local]
        op = word >> 26
        rs, rt = (word >> 21) & 0x1F, (word >> 16) & 0x1F
        base = member_pointer(state.get(rs))
        if op in dataflow.WIDTH and base is not None:
            kind = "store" if op in dataflow.STORES else "load"
            if isinstance(base, int):
                offset, width = access_range(op, base + mips.simm(word), dataflow.WIDTH[op])
                accesses.add((kind, offset, width))
                key = ("this", offset)
            elif isinstance(base, tuple) and base[0] == "m":
                offset, width = access_range(op, base[2] + mips.simm(word), dataflow.WIDTH[op])
                via.add((base[1], kind, offset, width))
                key = ("via", base[1], offset)
            else:
                key = None
            if key is not None and op in UNIT_STORES:
                bits = written_bits(state.get(rt), key, UNIT_STORES[op])
                if bits is not None:
                    masks.add(key + (UNIT_STORES[op], bits))
        target = call_target(word, start + 4 * local)
        if target is not None and local + 1 < count:
            after = _this_step(words[first + local + 1], _this_step(word, state))
            if isinstance(after.get(A0), int):
                calls.add((target, after[A0]))
    return {"accesses": sorted(accesses), "calls": sorted(calls), "via": sorted(via), "masks": sorted(masks)}
