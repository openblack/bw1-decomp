"""Lay out VC6 incremental contributions for a subsequent lld-link PE link."""

import struct
import sys
from pathlib import Path

from decomp_binary import Coff
from port_version import parse_splits, parse_symbols


def write_object(sections, definitions):
    strings = bytearray(4)
    symbols = bytearray()
    indices = {}

    def symbol(name, value=0, section=0, kind=0, storage=2):
        if name not in indices:
            indices[name] = len(symbols) // 18
            symbols.extend(struct.pack("<IIIhHBB", 0, len(strings), value, section, kind, storage, 0))
            strings.extend(name.encode("ascii") + b"\0")
        return indices[name]

    for name, fields in definitions.items():
        symbol(name, *fields)

    out = bytearray(20 + 40 * len(sections))
    for i, (name, flags, data, relocations) in enumerate(sections):
        start = len(out)
        if not flags & 0x80:
            out.extend(data)
        struct.pack_into("<8sIIIIIIHHI", out, 20 + 40 * i, name.encode(), 0, 0, len(data),
                         0 if flags & 0x80 else start, len(out) if relocations else 0, 0, len(relocations), 0, flags)
        for offset, target, kind in relocations:
            out.extend(struct.pack("<IIH", offset, symbol(target), kind))

    struct.pack_into("<HHIIIHH", out, 0, 0x14C, len(sections), 0, len(out), len(indices), 0, 0)
    struct.pack_into("<I", strings, 0, len(strings))
    return out + symbols + strings


def check_dialog_bss(sec, ordered, symbols):
    sizes = {
        "?theApp@@3VCLHDialogLibApp@@A": 0xC8,
        "_CameraParamsDialog": 0x6C,
        "_ProgressDialog": 0xE8,
        "_DialogType": 4,
    }
    alignment_code = (sec.flags >> 20) & 0xF
    if [sym.name for sym in ordered] != list(sizes) or alignment_code != 4:
        raise ValueError("Unexpected LHDialogLib BSS layout")
    end = 0
    for sym in ordered:
        size = sizes[sym.name]
        aligned = (end + 7) & ~7
        if sym.value != aligned or symbols[sym.name]["size"] != size:
            raise ValueError(f"Incorrect BSS allocation for {sym.name}")
        end = sym.value + size
    if end != sec.size:
        raise ValueError("Incorrect LHDialogLib BSS extent")


def layout(obj, directory, unit, deleting_destructor_slot):
    _, units = parse_splits(directory / "splits.txt")
    owner, = (item for item in units if item["name"] == unit)
    ranges = {name: (lo, hi) for name, lo, hi, _ in owner["secs"]}
    symbols = {s["name"]: s for s in parse_symbols(directory / "symbols.txt") if "name" in s}
    addresses = {key: sym["addr"] for key, sym in symbols.items()}
    thunks = {}
    for name in addresses:
        if name.startswith("@ILT+"):
            _, target = name.split("_", 1)
            thunks.setdefault(target, []).append(name)

    def symbol_name(sym):
        if sym.name == "_THIS_FILE":
            return sym.name + "$" + Path(unit).stem
        return sym.name

    def reference(sym):
        if sym.storage == 105 and sym.name.startswith("??_E"):
            fallback, = struct.unpack_from("<I", sym.aux[0])
            target = obj.symbols[fallback].name
            entry = f"@ILT+{deleting_destructor_slot}_{target}"
            if entry not in thunks[target]:
                raise ValueError(f"Missing weak reference thunk for {sym.name}")
            return entry
        if sym.name in thunks:
            entry, = thunks[sym.name]
            return entry
        return symbol_name(sym)

    groups = {key: [] for key in ranges}
    for sec in obj.sections:
        if sec.name.startswith((".debug", ".drectve")):
            continue
        group = sec.name
        lo, hi = ranges[group]
        members = [s for s in obj.symbols.values() if s.section == sec.index
                   and s.storage in (2, 3, 6) and s.name != sec.name]
        anchor = next(s for s in members if s.value == 0)
        key = symbol_name(anchor)
        start = addresses[key]
        if group in (".bss", ".CRT$XCU"):
            start = lo
        if group == ".rdata" and ".rdata$a" in ranges:
            late_start, late_end = ranges[".rdata$a"]
            if late_start <= start < late_end:
                group = ".rdata$a"
                lo, hi = late_start, late_end
        if not lo <= start < hi:
            if not (sec.flags & 0x1000 and key.startswith(("??1", "??_C", "__unwindfunclet$??1", "__ehfuncinfo$??1"))):
                raise ValueError(f"{key} is outside {unit}")
            continue
        groups[group].append((start, sec, members))

    sections = []
    definitions = {}
    for name, contributions in groups.items():
        lo, hi = ranges[name]
        contributions.sort(key=lambda item: item[0])
        if not contributions or contributions[0][0] != lo:
            raise ValueError(f"Missing {name} contribution in {unit}")
        for i, (start, sec, members) in enumerate(contributions):
            end = contributions[i + 1][0] if i + 1 < len(contributions) else hi
            code = bool(sec.flags & 0x20)
            if name in (".bss", ".CRT$XCU"):
                if len(contributions) != 1:
                    raise ValueError(f"Multiple {name} contributions")
                index = len(sections) + 1
                relocations = []
                slots = {r.offset: r for r in sec.relocations}
                occupied = set()
                ordered = sorted(members, key=lambda item: item.value)
                if sec.bss:
                    check_dialog_bss(sec, ordered, symbols)
                for j, sym in enumerate(ordered):
                    limit = ordered[j + 1].value if j + 1 < len(ordered) else sec.size
                    size = symbols[sym.name]["size"]
                    if not sec.bss and size != limit - sym.value:
                        raise ValueError(f"Incorrect storage size for {sym.name}")
                    offset = addresses[sym.name] - start
                    span = range(offset, offset + size)
                    if offset < 0 or offset + size > end - start or occupied.intersection(span):
                        raise ValueError(f"Invalid allocation for {sym.name}")
                    occupied.update(span)
                    definitions[sym.name] = (offset, index, sym.type, sym.storage)
                    if not sec.bss:
                        r = slots.pop(sym.value)
                        if size != 4 or obj.bytes(sec.index, r.offset, size) != bytes(size):
                            raise ValueError(f"Unexpected initializer {sym.name}")
                        relocations.append((offset, reference(obj.symbols[r.symbol_index]), r.type))
                if slots:
                    raise ValueError(f"Unplaced relocations in {name}")
                if sec.bss:
                    for offset in range(end - start):
                        if offset not in occupied and (offset == 0 or offset - 1 in occupied):
                            definitions[f"gap_02_{start + offset:08X}_data"] = (offset, index, 0, 3)
                else:
                    for label, address in addresses.items():
                        if start <= address < end and address - start not in occupied:
                            definitions[label] = (address - start, index, 0, 3)
                sections.append((name, sec.flags, bytes(end - start), relocations))
                continue
            data = obj.bytes(sec.index, 0, sec.size)
            reserve = end - start - sec.size
            divisor = 4 if code else 10 if name == ".xdata$x" else 5
            alignment = min(end & -end, 16)
            limit = start + sec.size + sec.size // divisor
            aligned = (limit + alignment - 1) & -alignment
            if aligned != end:
                anchor = next(sym for sym in members if sym.value == 0)
                if symbols[symbol_name(anchor)]["size"] != sec.size:
                    raise ValueError(f"Unverified incremental contribution at {start:#x}")
            if reserve < 0:
                raise ValueError(f"{unit} outgrew {name} at {start:#x}")
            merge = name == ".rdata" and i > 0
            index = len(sections) if merge else len(sections) + 1
            offset = start - lo if merge else 0
            for sym in members:
                storage = 2 if sym.storage == 2 else 3
                definitions[symbol_name(sym)] = (offset + sym.value, index, sym.type, storage)
            if reserve:
                number, segment = (0, "text") if code else (2, "data") if name == ".data" else (1, "rdata")
                label = f"gap_{number:02}_{start + len(data):08X}_{segment}"
                definitions[label] = (offset + len(data), index, 0x20 if code else 0, 3)
                data += (b"\xcc" if code else b"\0") * reserve
            relocations = []
            for r in sec.relocations:
                sym = obj.symbols[r.symbol_index]
                if sym.name == "__except_list":
                    if r.type != 6 or data[r.offset:r.offset + 4] != bytes(4):
                        raise ValueError("Expected FS:[0] for the exception chain")
                    continue
                relocations.append((offset + r.offset, reference(sym), r.type))
            if merge:
                _, flags, previous, fixups = sections.pop()
                if offset != len(previous):
                    raise ValueError(f"Discontinuous {name} in {unit}")
                data = previous + data
                relocations = fixups + relocations
            else:
                flags = sec.flags & ~0x1000
            sections.append((name, flags, data, relocations))
    return write_object(sections, definitions)


if __name__ == "__main__":
    source, directory, unit, slot, output = sys.argv[1:]
    Path(output).write_bytes(layout(Coff.read(source), Path(directory), unit, int(slot)))
