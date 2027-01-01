#!/usr/bin/env python3
"""Rename a compiled object's compiler-numbered initializer labels after the target's symbols.

The build (configure.py `label_objects`, on for every compiled unit) renames the labels cl gave
our object (_$E<n>, _$S<n>) to whatever the target split calls the same initializer, right
after cl. symbols.txt names them after their address instead of their number: _$E_<address>
for an initializer stub, body or atexit thunk, _$S_<address> for its .CRT$XCU slot or for the
guard byte an atexit thunk keeps in .bss (tools/relabel-initializers.py gives them). A header
change then cannot renumber them, and objdiff pairs the two by name as before. The labels are
local symbols, so the link (and every hash) does not see the names.

Pairing is relabel-initializers.py's: .CRT$XCU slots in order, by code shape, a label no slot
reaches (a function-local static's atexit thunk) through the function both objects define that
refers to it, and the thunks and guards a paired label refers to, in order. A function-local
static's guard (_?$S<n>@<scope>) pairs with the target's guard of the same function and block.
A label that does not pair keeps its number.

EH funclets ($L<n>) and the tables they use ($T<n>) are renamed the same way, to the target's name
for the same funclet or table: tools/funclets.py pairs them through each function's EH tables and
keeps only the pairs whose bytes agree. A header change that renumbers them then leaves
symbols.txt and the reports as they were. A compiled label that already holds a name a pair takes
moves to an unused number.

MSVC 7.0 (LHLog's 1.20 and 1.30 units) gives the jump table it emits inside a function's code a
static symbol ($L<n>) where MSVC 6 writes a label; objdiff would end the function there, so the
step makes those symbols labels too. Neither changes the link.

    python tools/label-objects.py <target .o> <compiled .o>     # rename in place
    python tools/label-objects.py <target .o> <compiled .o> -n  # only print the renames
"""

import argparse
import collections
import importlib.util
from pathlib import Path
import re
import struct
import sys

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
_spec = importlib.util.spec_from_file_location("relabel_initializers", TOOLS / "relabel-initializers.py")
relabel = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(relabel)
import funclets  # noqa: E402

SYMBOL_SIZE = 18
STORAGE_STATIC = 3
STORAGE_LABEL = 6
SECTION_HEADER_SIZE = 40
CNT_CODE = 0x20
NUMBERED_LABEL = re.compile(r"^\$L\d+$")
# A function-local static's guard: cl numbers it in the same sequence, and the rest of its name
# says which function and block it belongs to.
SCOPED_GUARD = re.compile(r"^_\?\$S\d+(@.+)$")


def guard_renames(target, compiled):
    """{compiled guard: target guard} for the function-local static guards (_?$S<n>@<scope>) of
    one function and block that each object defines once."""
    def guards(obj):
        found = collections.defaultdict(list)
        for sym in obj.symbols.values():
            match = SCOPED_GUARD.match(sym.name)
            if match and sym.section > 0:
                found[match.group(1)].append(sym.name)
        return found
    mine, theirs = guards(compiled), guards(target)
    return {mine[scope][0]: theirs[scope][0] for scope in mine.keys() & theirs.keys()
            if len(mine[scope]) == 1 and len(theirs[scope]) == 1}


def renames(target_path, compiled_path):
    """{compiled label: target name} for the initializers and the function-local static guards
    the two objects pair."""
    target, compiled = relabel.Initializers(target_path), relabel.Initializers(compiled_path)
    found, slots = relabel.renames(target, compiled)
    out = {}
    for index, label in found.items():
        name = target.name(index)
        if name != label:
            out[label] = name
    slot_names = {offset: target.name(slot) for offset, slot, _ in target.entries if slot is not None}
    for offset, label in slots.items():
        name = slot_names.get(offset)
        if name is not None and name != label:
            out[label] = name
    for label, name in guard_renames(target, compiled).items():
        if name != label:
            out[label] = name
    # Never give two symbols one name, nor take a name the object already uses.
    names = {compiled.name(i) for i in compiled.symbols}
    taken = [n for n in out.values() if list(out.values()).count(n) > 1 or n in names]
    return {old: new for old, new in out.items() if new not in taken}


FUNCLET_LABEL = re.compile(r"^\$([LT])(\d+)$")


def scope_labels(obj, function):
    section, start = obj.where[function]
    for offset, table, pos, size, _ in obj.referenced_tables(function):
        if size != 12 or obj.reader.code((table, pos), size) != b"\xff" * 4 + bytes(8):
            continue
        labels = []
        for field in (4, 8):
            reloc = obj.relocs[table].get(pos + field)
            if reloc is None:
                break
            symbol = obj.coff.symbols[reloc.symbol_index]
            if symbol.section != section or symbol.value <= start:
                break
            labels.append(symbol)
        if len(labels) == 2:
            yield (offset, *(label.value - start for label in labels)), labels


def scope_label_renames(target, compiled):
    if not any(name.startswith(".L") for name in target.where):
        return {}
    found = {}
    for function in target.where.keys() & compiled.where.keys():
        if function.startswith(("$", ".")):
            continue
        section, _ = target.where[function]
        if not any(name.startswith(".L") for _, name in target.defined[section]):
            continue
        theirs = dict(scope_labels(compiled, function))
        for key, labels in scope_labels(target, function):
            if key not in theirs:
                continue
            for original, native in zip(labels, theirs[key]):
                if original.storage != STORAGE_STATIC or not original.name.startswith(".L"):
                    continue
                if native.storage != STORAGE_LABEL or not NUMBERED_LABEL.fullmatch(native.name):
                    continue
                if found.setdefault(native.name, original.name) != original.name:
                    return {}
    return found if len(set(found.values())) == len(found) else {}


def funclet_renames(target_path, compiled_path):
    """{compiled funclet or table: target name} for the pairs tools/funclets.py finds."""
    try:
        target = funclets.Funclets(target_path)
        compiled = funclets.Funclets(compiled_path)
        pairs = funclets.renames(target, compiled)
        scopes = scope_label_renames(target, compiled)
    except funclets.BinaryError:
        return {}
    return {c: t for t, c in (pairs or {}).items() if c != t} | scopes


def static_names(data):
    _, _, _, symtab, count, _, _ = struct.unpack_from("<HHIIIHH", data, 0)
    strtab = symtab + count * SYMBOL_SIZE
    names = []
    i = 0
    while i < count:
        at = symtab + i * SYMBOL_SIZE
        if data[at + 16] in (STORAGE_STATIC, STORAGE_LABEL):
            names.append(symbol_name(data, at, strtab))
        i += 1 + data[at + 17]
    return names


def make_room(mapping, names):
    """`mapping` plus a move to an unused number for each compiled label whose name a renamed
    label takes."""
    out = dict(mapping)
    for name in names:
        if name in out.values() and name not in out and not FUNCLET_LABEL.match(name):
            out = {old: new for old, new in out.items() if new != name}
    taken = set(out.values())
    numbers = [int(m.group(2)) for n in list(names) + list(taken) for m in [FUNCLET_LABEL.match(n)] if m]
    fresh = max(numbers, default=0) + 1
    for name in names:
        if name in taken and name not in out:
            out[name] = f"${FUNCLET_LABEL.match(name).group(1)}{fresh}"
            fresh += 1
    return out


def symbol_name(data, at, strtab):
    raw = data[at:at + 8]
    if raw[:4] == b"\0\0\0\0":
        (offset,) = struct.unpack_from("<I", raw, 4)
        end = data.index(b"\0", strtab + offset)
        return data[strtab + offset:end].decode("latin-1")
    return raw.rstrip(b"\0").decode("latin-1")


def rename_symbols(data, mapping):
    """`data` (a COFF object) with its static symbols and labels renamed per `mapping`: the new
    names are appended to the string table, which cl puts at the end of the file."""
    _, _, _, symtab, count, _, _ = struct.unpack_from("<HHIIIHH", data, 0)
    strtab = symtab + count * SYMBOL_SIZE
    (strsize,) = struct.unpack_from("<I", data, strtab)
    if strtab + strsize != len(data):
        raise SystemExit("string table is not at the end of the object")
    out = bytearray(data)
    extra = bytearray()
    i = 0
    renamed = 0
    while i < count:
        at = symtab + i * SYMBOL_SIZE
        name = symbol_name(data, at, strtab)
        storage, aux = data[at + 16], data[at + 17]
        if storage in (STORAGE_STATIC, STORAGE_LABEL) and name in mapping:
            new = mapping[name].encode("latin-1")
            if len(new) <= 8:
                out[at:at + 8] = new.ljust(8, b"\0")
            else:
                out[at:at + 8] = b"\0\0\0\0" + struct.pack("<I", strsize + len(extra))
                extra += new + b"\0"
            renamed += 1
        i += 1 + aux
    struct.pack_into("<I", out, strtab, strsize + len(extra))
    return bytes(out + extra), renamed


def demote_code_labels(data):
    """`data` with the static $L<n> symbols in its code sections (MSVC 7.0's jump tables) made
    labels, as MSVC 6 writes them, and their names."""
    _, sections, _, symtab, count, optional, _ = struct.unpack_from("<HHIIIHH", data, 0)
    first = 20 + optional
    code = {index + 1 for index in range(sections)
            if struct.unpack_from("<I", data, first + index * SECTION_HEADER_SIZE + 36)[0] & CNT_CODE}
    strtab = symtab + count * SYMBOL_SIZE
    out = bytearray(data)
    demoted = []
    i = 0
    while i < count:
        at = symtab + i * SYMBOL_SIZE
        (section,) = struct.unpack_from("<h", data, at + 12)
        storage, aux = data[at + 16], data[at + 17]
        if storage == STORAGE_STATIC and not aux and section in code:
            name = symbol_name(data, at, strtab)
            if NUMBERED_LABEL.match(name):
                out[at + 16] = STORAGE_LABEL
                demoted.append(name)
        i += 1 + aux
    return bytes(out), demoted


def exception_tables(obj):
    for section in obj.sections:
        if section.name != ".xdata$x" or not section.size:
            continue
        labels = sorted((s.value, s.name) for s in obj.symbols.values()
                        if s.section == section.index and not s.name.startswith("."))
        references = sorted((r.offset, r.type, obj.symbols[r.symbol_index].name)
                            for r in section.relocations)
        yield labels, obj.bytes(section.index, 0, section.size), references


def check_exception_tables(target, data):
    expected = list(exception_tables(funclets.Coff.read(target)))
    compiled = list(exception_tables(funclets.Coff(data)))
    if not expected:
        sys.exit(f"{target}: missing exception data")
    for table in expected:
        if not table[0] or compiled.count(table) != 1:
            sys.exit(f"{target}: no unique compiled exception table for {table[0]}")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("target", type=Path, help="the target's split object")
    p.add_argument("compiled", type=Path, help="our compiled object (rewritten in place)")
    p.add_argument("-n", "--dry-run", action="store_true")
    p.add_argument("--check-xdata", action="store_true")
    args = p.parse_args()
    original = args.compiled.read_bytes()
    data, demoted = demote_code_labels(original)
    # Nothing split yet: only the labels change.
    mapping = renames(args.target, args.compiled) if args.target.is_file() else {}
    if args.target.is_file():
        extra = {old: new for old, new in funclet_renames(args.target, args.compiled).items()
                 if old not in mapping and new not in mapping.values()}
        if extra:
            mapping = make_room({**mapping, **extra}, static_names(data))
    if args.dry_run:
        for name in demoted:
            print(f"{name}: static -> label")
        for old, new in sorted(mapping.items()):
            print(f"{old} -> {new}")
        return 0
    if mapping:
        data, renamed = rename_symbols(data, mapping)
    if args.check_xdata:
        check_exception_tables(args.target, data)
    if data != original:
        args.compiled.write_bytes(data)
    return 0


if __name__ == "__main__":
    sys.exit(main())
