"""Changed layouts: vtables compared slot by slot, one reader for both executables (globaltypes)."""
from __future__ import annotations

import struct
from types import SimpleNamespace

import asm
import elfimage
import globaltypes as gt

# --- the comparison alone -------------------------------------------------------------------------

MAP = {1: 11, 2: 12, 3: 13, 4: 14}


def test_pure_virtuals_in_the_middle_are_slots():
    c = gt.compare_tables([1, 0, 0, 2, 3], [11, 0, 0, 12, 13], 0, MAP)
    assert (c["prototype"], c["release"], c["inserted"], c["removed"]) == (5, 5, 0, 0)


def test_trailing_pure_virtuals_count_where_the_prototype_has_them():
    # the release's run stops before its trailing zero words; two follow before the next object
    c = gt.compare_tables([1, 0, 2, 0], [11, 0, 12], 2, MAP)
    assert (c["release"], c["inserted"], c["removed"]) == (4, 0, 0)
    # padding: the prototype has no slot there, so the zero words are not counted
    c = gt.compare_tables([1, 2], [11, 12], 3, MAP)
    assert (c["release"], c["inserted"], c["removed"]) == (2, 0, 0)


def test_a_real_inserted_slot():
    c = gt.compare_tables([1, 2, 3], [11, 99, 12, 13], 0, MAP)
    assert (c["prototype"], c["release"], c["inserted"], c["removed"]) == (3, 4, 1, 0)
    assert [e for e in c["edits"] if e[0] != "equal"] == [("inserted", None, 1)]


def test_a_real_removed_slot():
    c = gt.compare_tables([1, 4, 2, 3], [11, 12, 13], 0, MAP)
    assert (c["prototype"], c["release"], c["inserted"], c["removed"]) == (4, 3, 0, 1)
    assert [e for e in c["edits"] if e[0] != "equal"] == [("removed", 1, None)]


def test_a_replaced_slot_moves_nothing():
    c = gt.compare_tables([1, 2], [11, 77], 0, MAP)
    assert (c["inserted"], c["removed"]) == (0, 0)
    assert [e[0] for e in c["edits"]] == ["equal", "now"]


def test_a_slot_lost_at_the_end_is_removed_when_the_next_object_follows():
    c = gt.compare_tables([1, 2, 3], [11, 12], 0, MAP)
    assert (c["release"], c["removed"]) == (2, 1)


# --- both executables, read by rttinames' reader ----------------------------------------------------

P_BASE, R_BASE = 0x300000, 0x400000
NAMES = ("CA", "CB", "CC", "CD")


def fn(base, k):
    return base + 0x20 * k


def build(base, nfun, tables, symbols=()):
    """An image: ``nfun`` functions of 32 bytes, the class names and their records, and the tables
    ``{class: (address, slots)}`` (a slot is a function index, or 0 for a pure virtual)."""

    data = bytearray(0x400)
    for k in range(nfun):
        struct.pack_into("<I", data, 0x20 * k, asm.JR_RA)
    records = {}
    for k, name in enumerate(NAMES):
        text = name.encode() + b"\0"
        data[0x100 + 4 * k:0x100 + 4 * k + len(text)] = text
        records[name] = base + 0x180 + 8 * k
        struct.pack_into("<II", data, 0x180 + 8 * k, base + 0x100 + 4 * k, 0)
    for name, (address, slots) in tables.items():
        words = [records[name], 0] + [0 if s == 0 else fn(base, s) for s in slots]
        for k, w in enumerate(words):
            struct.pack_into("<I", data, address - base + 4 * k, w)
    words = list(struct.unpack("<%dI" % (len(data) // 4), bytes(data)))
    return elfimage.synthetic(words, base=base, symbols=list(symbols))


def code_for(prototype_tables, release_tables, prototype_sizes):
    # prototype functions 1..6, release 1..7: 1..5 pair; 6 only in the prototype, 6 and 7 only in the release
    syms = [elfimage.Symbol(a, prototype_sizes[n], f"__vt__2{n}", 1, 0) for n, (a, _) in prototype_tables.items()]
    pro = build(P_BASE, 7, prototype_tables, syms)
    rel = build(R_BASE, 8, release_tables)
    release_of_proto = {fn(P_BASE, k): fn(R_BASE, k) for k in range(1, 6)}
    return SimpleNamespace(
        prototype_image=pro, release_image=rel,
        pspans=[(fn(P_BASE, k), 0x20) for k in range(1, 7)], rspans=[(fn(R_BASE, k), 0x20) for k in range(1, 8)],
        release_of_proto=release_of_proto,
        symbol_of_release={r: f"f{k}" for k, r in enumerate(release_of_proto.values(), 1)},
        proto_symbol=lambda a: f"f{(a - P_BASE) // 0x20}")


def test_both_executables_slot_by_slot():
    prototype = {"CA": (P_BASE + 0x200, [1, 0, 0, 2, 0]),  # pure virtuals inside and at the end
                 "CB": (P_BASE + 0x220, [1, 2, 3]),
                 "CC": (P_BASE + 0x240, [1, 6, 2]),
                 "CD": (P_BASE + 0x260, [3])}
    release = {"CA": (R_BASE + 0x200, [1, 0, 0, 2, 0]),  # then one padding word before CB
               "CB": (R_BASE + 0x220, [1, 7, 2, 3]),  # a slot inserted
               "CC": (R_BASE + 0x240, [1, 2]),  # a slot removed, the next table right after it
               "CD": (R_BASE + 0x250, [3])}
    sizes = {"CA": 28, "CB": 20, "CC": 20, "CD": 12}
    code = code_for(prototype, release, sizes)
    pt, rt, pairs = gt.vtable_pairs(code, [])
    assert sorted(rt) == [R_BASE + 0x200, R_BASE + 0x220, R_BASE + 0x240, R_BASE + 0x250]
    assert rt[R_BASE + 0x200].slots == [fn(R_BASE, 1), 0, 0, fn(R_BASE, 2)]  # the run: no trailing zero
    assert rt[R_BASE + 0x200].room == 2 and rt[R_BASE + 0x240].room == 0
    assert pt[P_BASE + 0x200].extent == [fn(P_BASE, 1), 0, 0, fn(P_BASE, 2), 0]  # the symbol's extent
    got = {p.name: gt.compare_slots(code, p, r) for p, r in pairs}
    assert (got["CA"]["prototype"], got["CA"]["release"], got["CA"]["inserted"], got["CA"]["removed"]) == (5, 5, 0, 0)
    assert (got["CB"]["release"], got["CB"]["inserted"]) == (4, 1) and got["CB"]["texts"] == ["+0xc FUN_004000e0 inserted"]
    assert (got["CC"]["release"], got["CC"]["removed"]) == (2, 1) and got["CC"]["texts"] == ["+0xc f6 removed"]
    assert (got["CD"]["inserted"], got["CD"]["removed"]) == (0, 0)
    evidence = dict(gt.vtable_evidence(code, []))
    assert sorted(evidence) == ["CB", "CC"]
    assert evidence["CB"].startswith("primary vtable 3 slots at 0x300220 in the prototype, 4 at 0x400220 in the release")
    assert gt.vtable_slots({"evidence": evidence["CC"]}) == (2, 3)


def test_a_prototype_symbol_that_covers_a_secondary_table():
    # the prototype's __vt__ symbol holds the primary and its secondary table; only the primary's
    # words before the secondary are its slots
    prototype = {"CA": (P_BASE + 0x200, [1, 2]), "CB": (P_BASE + 0x260, [3])}
    release = {"CA": (R_BASE + 0x200, [1, 2]), "CB": (R_BASE + 0x260, [3])}
    code = code_for(prototype, release, {"CA": 28, "CB": 12})  # 8 + 2 slots, then the secondary's 12 bytes
    image = code.prototype_image
    # a secondary table of CA right after its primary: {record, -8, slot}
    record = image.word(P_BASE + 0x200)
    data = bytearray(image.data)
    struct.pack_into("<III", data, 0x210, record, (-8) & 0xFFFFFFFF, fn(P_BASE, 4))
    words = list(struct.unpack("<%dI" % (len(data) // 4), bytes(data)))
    code.prototype_image = elfimage.synthetic(words, base=P_BASE, symbols=image.symbols)
    rdata = bytearray(code.release_image.data)
    struct.pack_into("<III", rdata, 0x210, code.release_image.word(R_BASE + 0x200), (-8) & 0xFFFFFFFF, fn(R_BASE, 4))
    words = list(struct.unpack("<%dI" % (len(rdata) // 4), bytes(rdata)))
    code.release_image = elfimage.synthetic(words, base=R_BASE)
    pt, rt, pairs = gt.vtable_pairs(code, [])
    assert pt[P_BASE + 0x200].extent == [fn(P_BASE, 1), fn(P_BASE, 2)]
    assert pt[P_BASE + 0x210].offset == -8 and pt[P_BASE + 0x210].primary == P_BASE + 0x200
    assert gt.vtable_evidence(code, []) == []
