from __future__ import annotations

import lane
import pairing
from asm import A0, A1, JR_RA, NOP, RA, S0, SP, V0, addiu, addu, frame, jal, lw, sll, sltiu, sw, unframe
from test_pairing import body, build


def calling(callees, filler, words_between: int = 10):
    """A framed function calling ``callees`` (indices) in order, ``filler(k)`` words between the calls."""

    def make(starts):
        words = [frame(), sw(RA, 0, SP)]
        k = 0
        for index in callees:
            for _ in range(words_between):
                words.append(filler(k))
                k += 1
            words += [jal(starts[index]), NOP]
        return words + [lw(RA, 0, SP), JR_RA, unframe()]
    return make


def leaf(filler, length: int = 40):
    return [filler(k) for k in range(length)] + [JR_RA, NOP]


ADDS = lambda k: addiu(A0, A1, 300 + k)  # noqa: E731
LOADS = lambda k: lw(V0, 4 * k, S0)  # noqa: E731
LOADS_A1 = lambda k: lw(A0, 4 * k + 2, A1)  # noqa: E731
TESTS = lambda k: sltiu(V0, A0, 700 + k)  # noqa: E731
SHIFTS = lambda k: sll(V0, A0, 1 + k % 30)  # noqa: E731
SUMS = lambda k: addu(V0, A0, 1 + k % 20)  # noqa: E731
CALLEES = [0, 1, 2, 3]  # A, B, C, D: equal on both sides, so exact pairs


def run(proto_items, release_items, callee_order: bool, settled=None):
    P, ps = build("p", proto_items)
    R, rs = build("r", release_items)
    matcher = pairing.Matcher(P, R, ps[0], rs[0])
    matcher.callee_order = callee_order
    matcher.run(settled)
    return matcher, ps, rs


def leftovers(rewritten=LOADS):
    """A rewritten function between A..D and E: its body shares little, its calls are the same.

    The release puts a new leaf beside it, so no 1-to-1 address slot pairs them, and neither has a caller.
    """

    proto = [body(1), body(2), body(3), body(4), calling(CALLEES, ADDS), body(5)]
    release = [body(1), body(2), body(3), body(4), calling(CALLEES, rewritten), leaf(TESTS), body(5)]
    return proto, release


def test_the_pass_is_off_by_default_and_only_apache_proto_asks_for_it():
    proto, release = leftovers()
    P, ps = build("p", proto)
    R, rs = build("r", release)
    matcher = pairing.Matcher(P, R, ps[0], rs[0])
    assert matcher.callee_order is False
    matcher.run()
    assert ps[4] not in matcher.pairs and rs[4] not in matcher.r_paired
    assert "callee-order" not in matcher.stats
    assert lane.RELEASE.callee_order is False and lane.APACHE_PROTO.callee_order is True


def test_leftovers_with_unpaired_callers_pair_by_the_order_of_their_callees():
    m, ps, rs = run(*leftovers(), callee_order=True)
    pair = m.pairs[ps[4]]
    assert pair.r.address == rs[4] and pair.evidence == {"callee-order"}
    assert pair.similarity < pairing.UNSURE_MIN and pair.operation_similarity < pairing.STRONG_OPERATIONS
    assert m.callee_order_found[(ps[4], rs[4])] == (1.0, 4, True)
    assert pair.cls == "deviating"  # the whole call list, in order, at a comparable size
    assert rs[5] not in m.r_paired and m.stats["callee-order"] == 1


def test_a_settled_new_function_is_never_paired_by_the_pass():
    proto, release = leftovers()
    _, rs = build("r", release)
    m, ps, _ = run(proto, release, callee_order=True, settled=[(rs[4], None)])
    assert ps[4] not in m.pairs and rs[4] not in m.r_paired


def test_two_candidates_with_the_same_calls_leave_both_unpaired():
    proto = [body(1), body(2), body(3), body(4), calling(CALLEES, ADDS), body(5)]
    release = [body(1), body(2), body(3), body(4), calling(CALLEES, LOADS), leaf(TESTS),
               calling(CALLEES, LOADS_A1), body(5)]
    m, ps, rs = run(proto, release, callee_order=True)
    assert ps[4] not in m.pairs
    assert rs[4] not in m.r_paired and rs[6] not in m.r_paired
    assert m.stats["callee-order"] == 0


def test_an_unpaired_callee_is_a_wildcard_that_meets_only_an_unpaired_callee():
    # A, B, C, D, then U (prototype only) and V (release only): two calls of each list lead to them
    proto = [body(1), body(2), body(3), body(4), leaf(SHIFTS), calling([0, 4, 1, 2, 4], ADDS), body(5)]
    release = [body(1), body(2), body(3), body(4), leaf(SUMS), calling([0, 4, 1, 2, 4], LOADS), leaf(TESTS), body(5)]
    m, ps, rs = run(proto, release, callee_order=True)
    pair = m.pairs[ps[5]]
    assert pair.r.address == rs[5] and "callee-order" in pair.evidence
    # three distinct paired callees, equal lists, wildcards included
    assert m.callee_order_found[(ps[5], rs[5])] == (1.0, 3, True)
    # the new pair then places the callee it calls at the same places (call propagation)
    assert m.pairs[ps[4]].r.address == rs[4]


def test_the_score_keeps_wildcards_apart_from_paired_callees():
    score = pairing.Matcher.callee_order_score
    assert score([1, "?", 2, 3], [1, "?", 2, 3], 0.7) == (1.0, 3, True)
    assert score([1, 2], [1, 2], 0.7) is None  # too few distinct callees
    # an unpaired callee does not meet a paired one: 3 of 4 tokens equal
    assert score([1, "?", 2, 3], [1, 4, 2, 3], 0.8) is None
    ratio, callees, equal = score([1, "?", 2, 3], [1, 4, 2, 3], 0.7)
    assert (round(ratio, 2), callees, equal) == (0.75, 3, False)
    assert score([1, 2, 3, "self"], [1, 2, 3, "self", 5], 0.7)[1:] == (3, False)


def test_a_weak_callee_order_pair_keeps_the_usual_classes():
    # three callees in equal order, but the release body is twice as large: not strong, so unsure
    proto = [body(1), body(2), body(3), calling([0, 1, 2], ADDS, 5), body(5)]
    release = [body(1), body(2), body(3), calling([0, 1, 2], LOADS, 14), leaf(TESTS), body(5)]
    m, ps, rs = run(proto, release, callee_order=True)
    pair = m.pairs[ps[3]]
    assert pair.r.address == rs[3] and pair.evidence == {"callee-order"}
    assert not m.callee_order_strong(pair)
    assert pair.cls == "unsure"
