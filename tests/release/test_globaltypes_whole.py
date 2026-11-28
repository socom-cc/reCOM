"""The global types step's one rule for an access wider than a member (C2D's four bytes at +12)."""
from __future__ import annotations

from types import SimpleNamespace

import ghidra_bridge as gb
import globaltypes as gt
from fake_globaltypes import FakeGlobalTypes


def make_types():
    g = FakeGlobalTypes(read_only=True)
    r = g.release
    for path, size in (("/int", 4), ("/uchar", 1), ("/uint", 4), ("/project/C2Dlist", 12), ("/project/C2D", 28),
                       ("/project/C2DBitmap", 40), ("/project/GAPPY", 8), ("/project/UNITS", 8)):
        r.add_type(path, size)
    r.layouts["C2Dlist"] = [(0, 4, "int", "a"), (4, 4, "int", "b"), (8, 4, "int", "c")]
    r.layouts["C2D"] = [(0, 12, "C2Dlist", "super_C2Dlist"), (12, 1, "uchar:8", "(unnamed)"),
                        (13, 1, "uchar:8", "(unnamed)"), (14, 1, "uchar:8", "(unnamed)"), (15, 1, "uchar:8", "(unnamed)"),
                        (16, 4, "int", "m_uivar"), (20, 1, "uchar", "m_active"), (21, 1, "uint:1", "m_on"),
                        (24, 4, "uint:26", "m_unused"), (27, 1, "uint:6", "(unnamed)")]
    r.layouts["C2DBitmap"] = [(0, 28, "C2D", "super_C2D"), (28, 4, "int", "m_x"), (32, 4, "int", "m_y")]
    r.layouts["GAPPY"] = [(0, 1, "uchar", "a"), (2, 2, "ushort", "b")]
    r.layouts["UNITS"] = [(0, 4, "int", "a"), (4, 2, "uint:3", "bits")]
    return gt.Types(g, gt.sg.type_table(g, gb.RELEASE_PROGRAM), frozenset())


def test_whole_members():
    types = make_types()
    assert "over bitfields of C2D" in types.check_access("C2DBitmap", 12, 4)  # the ordinary check withholds
    members = types.whole_members("C2DBitmap", 12, 4)
    assert [(m[0], m[1]) for m in members] == [("C2D", 12), ("C2D", 13), ("C2D", 14), ("C2D", 15)]
    assert types.whole_members("C2D[2]", 40, 4)[0][:2] == ("C2D", 12)  # the second element
    assert len(types.whole_members("C2D", 12, 8)) == 5  # the four bytes and m_uivar, each whole
    assert types.whole_members("C2D", 14, 4) is None  # cuts m_uivar (+16..+19)
    assert types.whole_members("C2D", 24, 2) is None  # cuts the uint storage unit at +24
    assert types.whole_members("C2D", 20, 4) is None  # +22..+23 hold no component (padding)
    assert types.whole_members("GAPPY", 0, 4) is None  # a gap at +1 (padding)
    assert types.whole_members("C2D", 16, 4) is None  # exactly one member: the ordinary check decides
    assert types.whole_members("UNITS", 4, 4) is None  # leaves the type's components at +6 (padding)


def counterpart_code():
    return SimpleNamespace(proto_of_release={0x488180: 0x470cf0}, release_of_proto={0x470cf0: 0x488180})


def access(function, at, offset=12, width=4, kind="store", opcode=0x2B):
    return {"function": function, "at": at, "offset": offset, "width": width, "kind": kind, "opcode": opcode,
            "value": ("addr", 0x48C570), "gp": False, "bits": None}


def test_the_rule_needs_the_same_access_in_the_paired_function():
    types = make_types()
    code = counterpart_code()
    release = access(0x488180, 0x4881e0)
    proto = access(0x470cf0, 0x470d50)
    accepted = []
    assert gt.layout_problem(types, None, code, "C2DBitmap", release, False, "release", [proto], accepted=accepted) is None
    assert gt.layout_problem(types, None, code, "C2DBitmap", proto, False, "prototype", [release], accepted=accepted) is None
    assert len(accepted) == 2
    note = gt.whole_access_notes([(a, m) for side, a, m in accepted if side == "release"])
    assert note == ["a word access over members C2D.(unnamed uchar:8)@+12..C2D.(unnamed uchar:8)@+15 at +12, "
                    "the same in the prototype"]
    # no paired access, another width, another kind or an unpaired function: withheld as before
    for other in ([], [access(0x470cf0, 0x470d50, width=2)], [access(0x470cf0, 0x470d50, kind="load", opcode=0x23)],
                  [access(0x470000, 0x470010)]):
        why = gt.layout_problem(types, None, code, "C2DBitmap", release, False, "release", other)
        assert why and "over bitfields of C2D" in why
    lonely = access(0x499999, 0x4999a0)
    assert gt.layout_problem(types, None, code, "C2DBitmap", lonely, False, "release", [proto])
    # an access that cuts a member stays withheld even when the prototype makes it too
    cut = access(0x488180, 0x4881f0, offset=14)
    assert gt.layout_problem(types, None, code, "C2DBitmap", cut, False, "release", [access(0x470cf0, 0x470d60, offset=14)])
