#!/usr/bin/env python3
"""Write import libraries and lld-link's /vc6imports: layout file from an image's import tables.

lld-link then makes the image's import tables and import thunks itself. The libraries hold
short import members with the original ordinals, hints and names, under the symbols that
symbols.txt gives the import address table's slots (`__imp_<symbol>`). A member is a code import,
which brings a thunk, only where the image has a thunk that no unit in splits.txt covers.

The layout file lists the descriptors, the slots, the hint/name area and the padding an
incremental link left after each DLL's lookup and address tables, in the image's order.

    python tools/import-libs.py IMAGE --symbols symbols.txt --splits splits.txt \\
        --layout imports.txt --llvm-ar llvm-ar --lib MFC42D.DLL=MFC42D.DLL.lib
"""

import argparse
from pathlib import Path
import re
import struct
import subprocess
import tempfile

ORDINAL, NAME, NAME_NOPREFIX, NAME_UNDECORATE = range(4)
IMPORT_CODE, IMPORT_DATA = range(2)
IMP_SYMBOL = re.compile(r"^__imp_(\S+) = \S+:0x([0-9A-Fa-f]+);", re.M)
TEXT_RANGE = re.compile(r"^\s+\.text\S*\s+start:0x([0-9A-Fa-f]+) end:0x([0-9A-Fa-f]+)", re.M)


class Image:
    def __init__(self, path):
        self.data = path.read_bytes()
        pe = self.u32_at(0x3C)
        count = struct.unpack_from("<H", self.data, pe + 6)[0]
        optional = pe + 24
        table = optional + struct.unpack_from("<H", self.data, pe + 20)[0]
        self.base = self.u32_at(optional + 28)
        self.import_directory = self.u32_at(optional + 104)
        # (name, RVA, size, file offset)
        self.sections = []
        for i in range(count):
            header = table + 40 * i
            name = self.data[header : header + 8].rstrip(b"\0").decode()
            _, rva, size, offset = struct.unpack_from("<IIII", self.data, header + 8)
            self.sections.append((name, rva, size, offset))

    def u32_at(self, offset):
        return struct.unpack_from("<I", self.data, offset)[0]

    def offset(self, rva):
        for _, start, size, offset in self.sections:
            if start <= rva < start + size:
                return offset + rva - start
        raise ValueError(f"RVA {rva:#x} is in no section")

    def u32(self, rva):
        return self.u32_at(self.offset(rva))

    def string(self, rva):
        start = self.offset(rva)
        return self.data[start : self.data.index(b"\0", start)].decode()

    # The import address table slots (as addresses) that a `jmp [slot]` outside `covered` uses.
    def thunk_slots(self, slots, covered):
        found = set()
        _, start, size, offset = next(s for s in self.sections if s[0] == ".text")
        text = self.data[offset : offset + size]
        at = text.find(b"\xff\x25")
        while 0 <= at <= size - 6:
            slot = struct.unpack_from("<I", text, at + 2)[0]
            address = self.base + start + at
            if slot in slots and not any(a <= address < b for a, b in covered):
                found.add(slot)
            at = text.find(b"\xff\x25", at + 1)
        return found


def name_type(symbol, name):
    if symbol == name:
        return NAME
    if symbol[1:] == name:
        return NAME_NOPREFIX
    if symbol[1:].split("@")[0] == name:
        return NAME_UNDECORATE
    raise ValueError(f"{symbol} does not import {name}")


def import_member(symbol, dll, ordinal_or_hint, kind, code):
    body = symbol.encode() + b"\0" + dll.encode() + b"\0"
    flags = (IMPORT_CODE if code else IMPORT_DATA) | kind << 2
    return struct.pack("<HHHHIIHH", 0, 0xFFFF, 0, 0x14C, 0, len(body), ordinal_or_hint, flags) + body


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("image", type=Path)
    parser.add_argument("--symbols", type=Path, required=True)
    parser.add_argument("--splits", type=Path, required=True)
    parser.add_argument("--layout", type=Path, required=True)
    parser.add_argument("--llvm-ar", required=True)
    parser.add_argument("--lib", action="append", default=[], metavar="DLL=OUTPUT")
    args = parser.parse_args()

    image = Image(args.image)
    symbols = {int(m[2], 16): m[1] for m in IMP_SYMBOL.finditer(args.symbols.read_text(encoding="utf-8"))}
    covered = [(int(a, 16), int(b, 16)) for a, b in TEXT_RANGE.findall(args.splits.read_text(encoding="utf-8"))]
    thunks = image.thunk_slots(symbols, covered)

    # (DLL, lookup table, address table, name), in descriptor order
    dlls = []
    descriptor = image.import_directory
    while image.u32(descriptor + 12):
        lookups, name, addresses = (image.u32(descriptor + i) for i in (0, 12, 16))
        dlls.append((image.string(name), lookups, addresses, name))
        descriptor += 20

    # The hint/name area: (RVA, layout line)
    names = [(name, f"dllname {dll}") for dll, _, _, name in dlls]
    slots, members, ends = [], {}, {}
    for dll, lookups, addresses, _ in sorted(dlls, key=lambda d: d[2]):
        index = 0
        while value := image.u32(lookups + 4 * index):
            slot = image.base + addresses + 4 * index
            symbol = symbols[slot]
            slots.append(f"slot __imp_{symbol}")
            if value >> 31:
                hint, kind = value & 0xFFFF, ORDINAL
            else:
                hint = struct.unpack_from("<H", image.data, image.offset(value))[0]
                kind = name_type(symbol, image.string(value + 2))
                names.append((value, f"hintname __imp_{symbol}"))
            members.setdefault(dll, []).append(import_member(symbol, dll, hint, kind, slot in thunks))
            index += 1
        ends[dll] = (lookups + 4 * index + 4, addresses + 4 * index + 4)

    # A table ends where the next one starts: the lookup tables before the address tables
    # before the names.
    starts = sorted({t for _, lookups, addresses, _ in dlls for t in (lookups, addresses)} | {min(names)[0]})
    pads = []
    for dll, tables in ends.items():
        lookups, addresses = (min(s for s in starts if s >= end) - end for end in tables)
        if lookups or addresses:
            pads.append(f"pad {dll} {lookups} {addresses}")

    lines = [f"descriptor {d[0]}" for d in dlls] + pads + slots + [line for _, line in sorted(names)]
    args.layout.parent.mkdir(parents=True, exist_ok=True)
    args.layout.write_text("".join(f"{line}\n" for line in lines), encoding="utf-8")

    for lib in args.lib:
        dll, output = lib.split("=", 1)
        output = Path(output)
        output.parent.mkdir(parents=True, exist_ok=True)
        output.unlink(missing_ok=True)
        with tempfile.TemporaryDirectory(dir=output.parent) as directory:
            paths = []
            for i, member in enumerate(members[dll]):
                paths.append(Path(directory) / f"{i:04}.obj")
                paths[-1].write_bytes(member)
            response = Path(directory) / "members.rsp"
            response.write_text("".join(f'"{p.as_posix()}"\n' for p in paths), encoding="utf-8")
            subprocess.run([args.llvm_ar, "--format=coff", "rcsD", str(output), f"@{response}"], check=True)


if __name__ == "__main__":
    main()
