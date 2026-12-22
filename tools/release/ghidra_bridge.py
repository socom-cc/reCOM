"""A small HTTP client for the GhidraMCP bridge, for the release lane (standard library only).

Facts this client relies on were read from the installed plugin (GhidraMCP 6.0.0, its
``EndpointRegistry``, ``FunctionService``, ``CommentService``, ``SymbolLabelService``,
``DocumentationHashService``, ``ServiceUtils``, ``MultiToolProgramProvider`` and
``NamingPolicy`` classes), from Ghidra 12.1.4's ``SymbolManager``, ``FunctionSymbol`` and
``FunctionDB``, and checked with read-only probes:

* every endpoint takes ``program`` from the query string. The plugin looks a program up by
  its project path first (then by name ignoring case, path-contains, name without extension),
  so this client always sends the path (``/socom-release``, ``/socom.elf``), never a bare name
  and never an empty value (which would mean the active program);
* writes are JSON POST bodies; a GET value is URL-decoded twice, so a value holding
  ``= & % +`` is percent-encoded twice (``docs/reconstruction/GHIDRA.md``, "Bridge hazards");
* answers are HTTP 200 with JSON (``{"error": ...}`` on failure) or plain text;
* ``get_function_by_address``, ``rename_function_by_address`` and ``get_plate_comment``
  resolve an address to the function *containing* it when none starts there, so callers
  compare the reported entry with the address they asked for;
* ``create_label`` calls ``SymbolTable.createLabel``, which renames a function whose name is
  still DEFAULT (``FUN_...``, or a default thunk) instead of adding a label
  (``SymbolManager.tryUpdatingDefaultFunction``); with a user-defined function name it adds a
  separate, non-primary label. So a function is renamed before its label is added;
* a thunk whose name is DEFAULT shows its target's name (``FunctionSymbol.doGetName``);
* ``rename_function_by_address`` calls ``Function.setName(new_name, USER_DEFINED)``, which keeps the
  function's namespace (``SymbolDB.setName``) and never parses ``::``: a name such as
  ``COutput::DumpLog`` is one flat symbol in the global namespace (the release program has no
  class namespace: ``list_namespaces`` shows only ``switchD_`` ones). Sent the function's own
  default name (``FUN_<address>``), it gives the function back its DEFAULT name:
  ``FunctionSymbol.validateNameSource`` turns that name into source DEFAULT. An empty name is
  refused by the plugin;
* ``set_plate_comment`` sleeps 500 ms after each call; ``set_comment`` with ``type=plate``
  writes the same comment (``Listing.setComment(entry, PLATE)``, which is what
  ``Function.setComment`` does) without the sleep;
* ``get_function_documentation`` lists the labels in the body of the function starting at an
  address (it decompiles, so it is slow, about 0.5 s); ``get_function_labels`` lists them for
  the first function of a given name;
* ``get_function_by_address`` prints ``Function.getSignature()``, i.e.
  ``FunctionDefinitionDataType.getPrototypeString(true)``: ``[noreturn ]<return> [<convention> ]
  <name>(<type> <name>, ...)``; ``get_function_variables`` lists each parameter's name, type name
  and storage (it decompiles, about 0.2 s); ``list_data_types`` prints
  ``name | category | size bytes | path`` for every type of the program;
* ``set_function_prototype`` (signatures step only) is described in ``signatures.py``;
* ``delete_label`` (globals step, stale labels only) is described at ``GLOBALS_WRITES``;
* no endpoint used here saves the program.

Only the GET endpoints in ``READS`` and the POST endpoints in ``WRITES`` can be sent. A
write is refused unless its program is the release program, and a read-only client
refuses every write. Every write sent is kept in ``sent`` with its answer.
"""
from __future__ import annotations

import http.client
import json
import os
import re
from urllib.parse import quote, urlsplit

DEFAULT_URL = "http://127.0.0.1:8089"
PROTOTYPE_PROGRAM = "socom.elf"
PROTOTYPE_PATH = "/socom.elf"
RELEASE_PROGRAM = "SCUS_971.34"
RELEASE_PATH = "/socom-release"
PROGRAMS = {PROTOTYPE_PROGRAM: PROTOTYPE_PATH, RELEASE_PROGRAM: RELEASE_PATH}
# docs/apache-proto/RULES.md: the SOCOM 2 prototype's program can be read by every lane; it is
# written only after ``use_programs`` made it the target (a step run with ``--lane apache-proto``)
APACHE_PROTO_PROGRAM = "s2_proto.elf"
APACHE_PROTO_PATH = "/s2_proto.elf"
READ_PROGRAMS = {**PROGRAMS, APACHE_PROTO_PROGRAM: APACHE_PROTO_PATH}
# the programs a step's preflight expects open, no more and no fewer
OPEN_PROGRAMS = dict(PROGRAMS)
_RELEASE_LANE = (PROTOTYPE_PROGRAM, PROTOTYPE_PATH, RELEASE_PROGRAM, RELEASE_PATH)


def use_programs(reference: str, reference_path: str, target: str, target_path: str,
                 open_programs: dict[str, str] | None = None) -> None:
    """Make ``target`` the program the steps write and ``reference`` the one they read names from.

    The steps were written for the release lane and say ``RELEASE_PROGRAM`` for the target and
    ``PROTOTYPE_PROGRAM`` for the reference (tools/release/lane.py); a later lane keeps those
    names and changes what they hold. Both programs must be ones this client may read.
    """

    global PROTOTYPE_PROGRAM, PROTOTYPE_PATH, RELEASE_PROGRAM, RELEASE_PATH, PROGRAMS, OPEN_PROGRAMS
    if READ_PROGRAMS.get(reference) != reference_path or READ_PROGRAMS.get(target) != target_path or reference == target:
        raise BridgeError(f"{reference!r} at {reference_path!r} and {target!r} at {target_path!r} are not two known programs")
    programs = {reference: reference_path, target: target_path}
    expected = dict(open_programs) if open_programs is not None else dict(programs)
    if not set(programs.items()) <= set(expected.items()):
        raise BridgeError("the lane's two programs must be among the programs it expects open")
    PROTOTYPE_PROGRAM, PROTOTYPE_PATH, RELEASE_PROGRAM, RELEASE_PATH = reference, reference_path, target, target_path
    PROGRAMS, OPEN_PROGRAMS = programs, expected


def use_release_programs() -> None:
    use_programs(*_RELEASE_LANE)

# Read-only GET endpoints (each checked in the plugin: no transaction, no save).
READS = frozenset({
    "list_open_programs", "analysis_status", "get_program_options", "list_functions_enhanced",
    "get_function_by_address", "get_plate_comment", "get_function_labels", "audit_global",
    "get_function_documentation", "get_xrefs_from",
    # signatures step: DataTypeService.listDataTypes walks the data type manager;
    # FunctionService.getFunctionVariables reads the parameters (and decompiles, read-only)
    "list_data_types", "get_function_variables",
    # function starts step (tools/release/starts.py): ProgramScriptService.listBookmarks,
    # AnalysisService.findCodeGaps (invokeAndWait, no transaction), ListingService.listDefinedData,
    # FunctionService.disassembleFunction (instructions from the entry to the body's end),
    # XrefCallGraphService getXrefsTo; none opens a transaction
    "list_bookmarks", "find_code_gaps", "list_data_items", "disassemble_function", "get_xrefs_to",
    # group mangled (signatures.py): DataTypeService.getEnumValues finds a type by name, case
    # ignored, in every category (ServiceUtils.findDataTypeByNameInAllCategories) and prints an
    # enum's name, size and values; no transaction
    "get_enum_values",
    # globals step (tools/release/globals.py), each read in the plugin: ListingService.listGlobals
    # (the stored symbols of the global namespace), ListingService.listSegments (the memory blocks),
    # CommentService.getComment (every comment kind at any address), DataTypeService.getStructLayout
    # (a structure's defined components); none opens a transaction
    "list_globals", "list_segments", "get_comment", "get_struct_layout",
})
NO_PROGRAM = frozenset({"list_open_programs"})
# The only writes the names step sends; none of them saves. rename_label
# (SymbolLabelService.renameLabel) is sent only for the lane's own stale mangled label: it takes the
# symbol of SymbolType LABEL named old_name among the symbols at the address (not the function
# symbol, not another label there), refuses when a LABEL named new_name is at the address already,
# and calls Symbol.setName(new_name, USER_DEFINED), which keeps the label's namespace
# (SymbolDB.setName -> setNameAndNamespace(name, getParentNamespace())) and fails when any symbol
# of that name is at the address (SymbolManager.checkDuplicateSymbolName); a label of the name
# elsewhere is no obstacle (labels allow duplicates). One transaction, no save.
WRITES = frozenset({"create_function", "create_label", "rename_function_by_address", "set_comment", "rename_label"})
# The only writes the signatures step sends (tools/release/signatures.py); none of them saves.
SIGNATURE_WRITES = frozenset({"set_function_prototype", "set_comment"})
# The only writes the function starts step sends (tools/release/starts.py); none of them saves.
# disassemble_bytes is always sent with restrict_to_execute_memory false: the plugin passes that
# flag to DisassembleCommand as its followFlow argument (FunctionService.disassembleBytes).
STARTS_WRITES = frozenset({"disassemble_bytes", "create_function"})
# The only writes the globals step sends (tools/release/globals.py); none of them saves or clears.
# apply_data_type is sent only with clear_existing false (DataTypeService.applyDataType then does
# Listing.createData alone, which refuses any overlap with an instruction or defined data); the
# client refuses any other form. set_global, apply_data_classification and rename_data are in no
# set: the first two clear code units, the last applies a global naming policy.
# delete_label (SymbolLabelService.deleteLabel; the user's decision of 2026-12-03) is sent only for
# the lane's own stale data label, one name at one address, while that label is still live as the
# record says: in one transaction (committed only when something was deleted) it takes the symbols
# at the address (SymbolTable.getSymbols), skips every one whose SymbolType is not LABEL (a function
# symbol is never touched) and, with a name, every LABEL of another name (without a name or with an
# empty one it would delete every label there: the client refuses that form); so it deletes every
# LABEL of exactly the given name, in any namespace. list_globals shows the global namespace only,
# so a label of that name in another namespace is not visible beforehand: the tool requires
# deleted_count 1 and stops after the write otherwise (close without saving). It calls
# Symbol.delete(); for a label that is CodeSymbol.delete(true), which keeps the references to the
# address, and SymbolManager.doRemoveSymbol, which removes the symbol, drops its association from
# the references (ReferenceDBManager.symbolRemoved) and, when it was primary, makes the first
# remaining non-default symbol primary; with none left the dynamic name (DAT_...) shows again. No
# code unit, data type, comment or reference is changed, no analysis is started. It answers
# {success, deleted_count, deleted_names[, errors]}, or {success: false, message} when the address
# has no symbol.
GLOBALS_WRITES = frozenset({"create_label", "apply_data_type", "set_comment", "delete_label"})
# The only writes the global types step sends (tools/release/globaltypes.py): the type, with
# clear_existing false as above, and the plate that names its source. No label, nothing cleared or saved.
GLOBALTYPES_WRITES = frozenset({"apply_data_type", "set_comment"})
# The only writes the RTTI names step sends (tools/release/rttinames.py): a label and its plate at an
# unlabelled RTTI record or vtable. No type, nothing cleared or saved.
RTTI_WRITES = frozenset({"create_label", "set_comment"})
# The clear mode of the global types step (globaltypes.py --apply --clear; the user's decision of
# 2026-11-28): the only place apply_data_type goes with clear_existing true. DataTypeService.applyDataType
# then runs, in one transaction that is rolled back when createData throws (SwingThreadingStrategy
# ends it with commit false), Listing.clearCodeUnits(address, address + length - 1, false) and
# Listing.createData; CodeManager.clearCodeUnits widens the start to the code unit holding it and the
# END to the last address of the code unit holding the end (adjustEndForDelaySlot returns
# cu.getMaxAddress() for any code unit, data included): an item that starts inside the range and
# reaches past it would go whole, with its references, and nothing would re-create the bytes after
# the range; globaltypes.py prevents it (clear_items_guard in the plan, the exact match of the live
# items with the planned ones before the write). The start cannot reach the previous object: at an
# offcut address getCodeUnitAt gives none, nothing is cleared and createData fails with a conflict.
# It removes every reference FROM the widened range (of any type and source), its equates, data
# settings and code units, keeps the comments, the symbols and every reference TO the range, and
# clears no context. The rollback of a refused create holds only while no other transaction is open,
# so the tool reads analysis_status idle before every clear write. The client lets it through only for an (address,
# type name) the run's plan allows, once each, and add_memory_reference only for a planned re-add.
CLEAR_WRITES = frozenset({"apply_data_type", "set_comment", "add_memory_reference"})
# The only write the references step sends (tools/release/references.py); it saves nothing.
# add_memory_reference (XrefCallGraphService.addMemoryReference) runs ReferenceManager.addMemoryReference
# in one transaction; the client sends it only with a data type (READ, WRITE, DATA: a flow type could
# change fall-through), an explicit source (ANALYSIS or USER_DEFINED) and an operand of 0 or more.
REFERENCE_WRITES = frozenset({"add_memory_reference"})
# The only writes the type edits step sends (tools/release/typeedits.py, which describes the three
# structure edits); none of them saves. An add needs its offset, a resize never forces.
TYPE_EDIT_WRITES = frozenset({"add_struct_field", "remove_struct_field", "resize_struct", "apply_data_type",
                              "set_comment", "set_function_prototype"})
REFERENCE_TYPES = frozenset({"READ", "WRITE", "DATA"})
REFERENCE_SOURCES = frozenset({"ANALYSIS", "USER_DEFINED"})

_FUNCTION = re.compile(r"^Function: (.*) at ([0-9a-fA-F]+)$")
_BODY = re.compile(r"^Body: ([0-9a-fA-F]+) - ([0-9a-fA-F]+)$")
_LABEL = re.compile(r"^Address: ([0-9a-fA-F]+), Name: (.*), Source: (\w+)$")
_SPECIAL = re.compile(r"[=&%+]")


class BridgeError(RuntimeError):
    """The bridge could not be reached or answered something unexpected."""


class WriteRefused(BridgeError):
    """A write this client must not send."""


def _value(value) -> str:
    text = str(value).lower() if isinstance(value, bool) else str(value)
    encoded = quote(text, safe="")
    return quote(encoded, safe="") if _SPECIAL.search(text) else encoded


class Bridge:
    """Keep-alive client; ``read_only`` refuses every write (dry runs and plans)."""

    def __init__(self, url: str | None = None, *, read_only: bool = True, timeout: float = 120.0,
                 writes: frozenset = WRITES, clears=frozenset(), clear_references=frozenset()):
        self.url = (url or os.environ.get("SOCOM_GHIDRA_URL") or DEFAULT_URL).rstrip("/")
        parts = urlsplit(self.url)
        if parts.scheme != "http" or not parts.hostname:
            raise BridgeError(f"bridge URL must be http://host:port, not {self.url!r}")
        self.host, self.port = parts.hostname, parts.port or 80
        self.read_only = read_only
        self.writes = writes  # the write endpoints this client may send (WRITES or SIGNATURE_WRITES)
        # the clear allowance (CLEAR_WRITES only): (address, type name) pairs and (from, to, type) re-adds
        self.clears = set(clears) if writes is CLEAR_WRITES else set()
        self.clear_references = set(clear_references) if writes is CLEAR_WRITES else set()
        self.timeout = timeout
        self.sent: list[dict] = []  # every write sent, in order, with its answer
        self._conn: http.client.HTTPConnection | None = None

    def _send(self, method: str, path: str, body: bytes | None = None):
        headers = {"Content-Type": "application/json"} if body is not None else {}
        for attempt in (0, 1):
            if self._conn is None:
                self._conn = http.client.HTTPConnection(self.host, self.port, timeout=self.timeout)
            try:
                self._conn.request(method, path, body=body, headers=headers)
                response = self._conn.getresponse()
                text = response.read().decode("utf-8")
                break
            except (OSError, http.client.HTTPException) as exc:
                self._conn.close()
                self._conn = None
                # A GET is retried once on a fresh connection; a write never is.
                if attempt or method != "GET":
                    raise BridgeError(f"bridge request failed: {method} {path.split('?')[0]}: {exc}") from exc
        if response.status != 200:
            raise BridgeError(f"bridge answered HTTP {response.status} to {method} {path.split('?')[0]}: {text[:200]}")
        try:
            return json.loads(text)
        except json.JSONDecodeError:
            return text

    def clones(self, count: int) -> list["Bridge"]:
        """Read-only clients on their own connections (the bridge serves three requests at once)."""

        return [Bridge(self.url, read_only=True, timeout=self.timeout) for _ in range(count)]

    def get(self, endpoint: str, program: str | None = None, **params):
        if endpoint not in READS:
            raise BridgeError(f"{endpoint} is not a read this tool may send")
        if endpoint not in NO_PROGRAM:
            if program not in READ_PROGRAMS:
                raise BridgeError(f"{endpoint} needs program= one of {sorted(READ_PROGRAMS)}, not {program!r}")
            params["program"] = READ_PROGRAMS[program]
        query = "&".join(f"{quote(k, safe='')}={_value(v)}" for k, v in params.items() if v is not None)
        return self._send("GET", f"/{endpoint}" + (f"?{query}" if query else ""))

    def write(self, endpoint: str, program: str, **body):
        if self.read_only:
            raise WriteRefused(f"read-only bridge: {endpoint} not sent")
        if endpoint not in self.writes:
            raise WriteRefused(f"{endpoint} is not a write this tool may send")
        if program != RELEASE_PROGRAM or "program" in body:
            raise WriteRefused(f"writes go to {RELEASE_PROGRAM} only, not {program!r}")
        if endpoint == "apply_data_type" and body.get("clear_existing") is not False:
            # the plugin's default is true: it would clear the code units in the range first; only
            # the clear mode's own client lets it through, for a planned address and type, once
            key = (body.get("address"), body.get("type_name"))
            if self.writes is not CLEAR_WRITES or body.get("clear_existing") is not True or key not in self.clears:
                raise WriteRefused("apply_data_type is sent only with clear_existing false, except by the clear mode "
                                   "of the global types step for a planned address and type")
            self.clears.discard(key)
        if endpoint == "rename_label" and not (
                isinstance(body.get("old_name"), str) and isinstance(body.get("new_name"), str)
                and body["old_name"] and body["new_name"] and body["old_name"] != body["new_name"]
                and set(body) == {"address", "old_name", "new_name"}):
            raise WriteRefused("rename_label is sent only with an address, an old name and another new name")
        if endpoint == "delete_label" and not (
                set(body) == {"address", "name"} and isinstance(body["name"], str) and body["name"].strip()
                and isinstance(body["address"], str) and body["address"]):
            # without a name the plugin deletes every label at the address
            raise WriteRefused("delete_label is sent only with an address and the one name to remove")
        if endpoint == "add_memory_reference" and self.writes is CLEAR_WRITES:
            key = (body.get("from_address"), body.get("to_address"), body.get("ref_type"))
            if key not in self.clear_references:
                raise WriteRefused("the clear mode sends add_memory_reference only for a planned re-add")
            self.clear_references.discard(key)
        if endpoint == "add_memory_reference" and not (
                body.get("ref_type") in REFERENCE_TYPES and body.get("source_type") in REFERENCE_SOURCES
                and isinstance(body.get("operand_index"), int) and body["operand_index"] >= 0):
            raise WriteRefused("add_memory_reference is sent only with ref_type READ, WRITE or DATA, source_type "
                               "ANALYSIS or USER_DEFINED and an operand index of 0 or more")
        if endpoint == "add_struct_field" and not (isinstance(body.get("offset"), int) and body["offset"] >= 0):
            raise WriteRefused("add_struct_field is sent only with an offset of 0 or more (it would append)")
        if endpoint == "resize_struct" and (body.get("force") is not False or body.get("preserve_fields") is not True):
            raise WriteRefused("resize_struct is sent only with force false and preserve_fields true")
        path = PROGRAMS[program]
        payload = json.dumps({"program": path, **body}, sort_keys=True).encode("utf-8")
        record = {"endpoint": endpoint, "program": path, "body": body, "response": None}
        self.sent.append(record)
        try:
            record["response"] = self._send("POST", f"/{endpoint}?program={_value(path)}", payload)
        except BridgeError as exc:
            record["response"] = {"transport_error": str(exc)}
            raise
        return record["response"]


# --- parsers -------------------------------------------------------------------------------

def parse_function(text) -> dict | None:
    """``get_function_by_address`` text: name, entry, body min/max, signature; None if none."""

    if not isinstance(text, str) or not text.startswith("Function: "):
        return None
    out: dict = {}
    for line in text.splitlines():
        if match := _FUNCTION.match(line):
            out["name"] = match.group(1)
        elif line.startswith("Entry: "):
            out["entry"] = int(line[7:].strip(), 16)
        elif line.startswith("Signature: "):
            out["signature"] = line[11:].strip()
        elif match := _BODY.match(line):
            out["body_min"], out["body_max"] = int(match.group(1), 16), int(match.group(2), 16)
    if not {"name", "entry", "body_min", "body_max"} <= out.keys():
        raise BridgeError(f"cannot parse get_function_by_address answer: {text[:200]!r}")
    out["noreturn"] = out.get("signature", "").startswith("noreturn ")
    return out


def parse_labels(text) -> list[tuple[int, str]]:
    """``get_function_labels`` text: (address, name) of each label in the body."""

    if not isinstance(text, str):
        raise BridgeError(f"get_function_labels answered {text!r}")
    out = []
    for line in text.splitlines():
        if match := _LABEL.match(line.strip()):
            out.append((int(match.group(1), 16), match.group(2)))
    return out


def parse_documentation_labels(value, address: int) -> list[tuple[int, str]]:
    """``get_function_documentation``: (address, name) of each label of the function at ``address``."""

    if not isinstance(value, dict) or "error" in value or not isinstance(value.get("labels"), list):
        raise BridgeError(f"get_function_documentation {address:#x}: {str(value)[:200]!r}")
    if int(str(value.get("source_address")), 16) != address:
        raise BridgeError(f"get_function_documentation {address:#x} answered {value.get('source_address')}")
    return [(address + int(row["relative_offset"]), row["name"]) for row in value["labels"]]


def ok_status(response) -> bool:
    return isinstance(response, dict) and response.get("status") == "success"


def ok_create(response) -> bool:
    return isinstance(response, dict) and response.get("success") is True


def program_option(response, name: str):
    if not isinstance(response, dict) or not isinstance(response.get("options"), list):
        raise BridgeError("get_program_options answer is not an option list")
    return next((row.get("value") for row in response["options"] if row.get("name") == name), None)
