"""The lanes the comparison tools can run for (standard library only).

A lane compares a *target* executable with a *reference* one. The tools were written for the
release lane, so their columns, variables and prose say "release" for the target and
"prototype" for the reference; a later lane keeps those words as the names of its two sides
(docs/apache-proto/RULES.md) and differs only in what this module records: the two files,
the record and scratch folders, and where the reference's names and owners come from.
"""
from __future__ import annotations

import csv
from dataclasses import dataclass
from pathlib import Path

import ghidra_bridge as gb
import protofacts


@dataclass(frozen=True)
class Lane:
    name: str
    title: str
    reference: Path  # the known side ("prototype" in the tools' terms)
    reference_role: str  # elfimage.KNOWN_INPUTS role
    reference_words: str  # how prose names it
    target: Path  # the side under study ("release" in the tools' terms)
    target_role: str
    target_words: str
    record: Path  # tracked record folder
    scratch: Path  # ignored build folder
    reference_record: Path | None = None  # a stripped reference: the lane that named it
    # a deviating pair below this similarity carries nothing over until a checker settled it
    # (flag ``below-line``; the user's decision of 2026-12-13 for apache-proto, a first baseline)
    carry_line: float | None = None
    # pair leftover functions by the ordered images of their callees (pairing.Matcher.callee_order_pass):
    # for a lane whose callers changed too much for call propagation to reach a whole library
    callee_order: bool = False
    # Ghidra (stage 3): the program the steps write, the one they read names from, and every
    # program the lane's rules expect open in the project (None: just those two)
    target_program: str = "SCUS_971.34"
    target_path: str = "/socom-release"
    reference_program: str = "socom.elf"
    reference_path: str = "/socom.elf"
    open_programs: tuple[tuple[str, str], ...] | None = None
    # the words of the plate comment the names step writes at a function
    plate_prefix: str = "Release map: "
    plate_reference: str = "prototype"

    @property
    def settled(self) -> Path:
        return self.record / "settled-pairs.tsv"

    @property
    def map_tsv(self) -> Path:
        return self.record / "function-map.tsv"

    @property
    def comparison(self) -> Path:
        return self.record / "COMPARISON.md"

    @property
    def map_json(self) -> Path:
        return self.scratch / "function-map.json"

    @property
    def sheets(self) -> Path:
        return self.scratch / "sheets"

    @property
    def lists(self) -> Path:
        return self.scratch / "lists"


RELEASE = Lane(
    "release", "Release comparison: prototype SCUS-972.05 against release SCUS-971.34",
    Path("support/socom.elf"), "prototype", "SOCOM 1 prototype",
    Path("support/SCUS_971.34"), "release", "SOCOM 1 release",
    Path("docs/release"), Path("build/release"))

APACHE_PROTO = Lane(
    "apache-proto",
    "SOCOM 2 prototype comparison: SOCOM 1 release SCUS-971.34 against SOCOM 2 prototype SCUS-973.68",
    Path("support/SCUS_971.34"), "release", "SOCOM 1 release",
    Path("support/s2_proto.elf"), "apache-proto", "SOCOM 2 prototype",
    Path("docs/apache-proto"), Path("build/apache-proto"), reference_record=Path("docs/release"), carry_line=0.70,
    callee_order=True,
    target_program=gb.APACHE_PROTO_PROGRAM, target_path=gb.APACHE_PROTO_PATH,
    reference_program="SCUS_971.34", reference_path="/socom-release",
    open_programs=tuple(sorted(gb.READ_PROGRAMS.items())),  # RULES.md: three programs are open
    plate_prefix="SOCOM 2 prototype map: ", plate_reference="SOCOM 1 release")

LANES = {lane.name: lane for lane in (RELEASE, APACHE_PROTO)}


def get(name: str | None) -> Lane:
    if not name:
        return RELEASE
    try:
        return LANES[name]
    except KeyError:
        raise ValueError("unknown lane %r (known: %s)" % (name, ", ".join(sorted(LANES)))) from None


def use_programs(lane: Lane) -> None:
    """Point the Ghidra client at the lane's two programs (ghidra_bridge.use_programs)."""

    gb.use_programs(lane.reference_program, lane.reference_path, lane.target_program, lane.target_path,
                    None if lane.open_programs is None else dict(lane.open_programs))


def sha256_of(role: str) -> str:
    """The pinned SHA-256 of the executable with this elfimage role."""

    import elfimage

    return {known: digest for digest, known in elfimage.KNOWN_INPUTS.items()}[role]


def mark_below_line(rows: list[dict], lane: Lane) -> int:
    """Flag the deviating rows under the lane's line that no checker settled; returns their count."""

    if lane.carry_line is None:
        return 0
    count = 0
    for row in rows:
        if (row["class"] == "deviating" and row["similarity"] is not None and row["similarity"] < lane.carry_line
                and "settled" not in row["evidence"] and "below-line" not in row["flags"]):
            row["flags"].append("below-line")
            row["flags"].sort()
            count += 1
    return count


def reference_functions(root: Path, lane: Lane) -> dict[int, protofacts.ProtoFunction]:
    """The functions of a stripped reference, from the record of the lane that studied it.

    Extent: that lane's map. Name: the symbol of the function it was paired with (a fact of the
    debug data), else the name approved in that lane's review (``Class::name``), else none.
    Owner, classification and library: the map's columns; a new function there carries its
    provider in ``neighbour_group``.
    """

    record = root / lane.reference_record
    approved: dict[int, str] = {}
    path = record / "approved-names.tsv"
    if path.is_file():
        with open(path, newline="", encoding="utf-8") as handle:
            for row in csv.DictReader(handle, delimiter="\t"):
                if not row["release"].startswith("0x") or not row["name"] or row["name"] == "-":
                    continue
                scope = row["class"]
                approved[int(row["release"], 16)] = (
                    row["name"] if scope in ("", "-", "(free)", "(file)") else scope + "::" + row["name"])
    out: dict[int, protofacts.ProtoFunction] = {}
    with open(record / "function-map.tsv", newline="", encoding="utf-8") as handle:
        for row in csv.DictReader(handle, delimiter="\t"):
            if not row["release_address"].startswith("0x"):
                continue
            address = int(row["release_address"], 16)
            symbol = row["prototype_symbol"] if row["prototype_symbol"] != "-" else ""
            name = symbol or approved.get(address, "")
            owner = row["owner_file"] if row["owner_file"] != "-" else ""
            classification = row["prototype_classification"] if row["prototype_classification"] != "-" else ""
            library = row["prototype_library"] if row["prototype_library"] != "-" else ""
            group = row["neighbour_group"]
            if not classification and group.startswith("provider:"):
                classification, library = "provider", group[len("provider:"):]
            elif not classification and owner.startswith("src/"):
                classification = "authored"
            out[address] = protofacts.ProtoFunction(
                address, int(row["release_size"]), [name] if name else [], classification, library, owner,
                "defines" if owner else "")
    return dict(sorted(out.items()))
