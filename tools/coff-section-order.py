import argparse
from collections import defaultdict
from pathlib import Path
import struct

from decomp_binary import Coff
from symbols_txt import parse


def unit_ranges(splits, unit):
    current_unit = None
    ranges = defaultdict(list)
    for line in splits.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        if not line[0].isspace():
            current_unit = line.split(":", 1)[0]
            continue
        if current_unit == unit:
            section, *attributes = line.split()
            values = dict(attribute.split(":", 1) for attribute in attributes if ":" in attribute)
            ranges[section].append((int(values["start"], 0), int(values["end"], 0)))
    return ranges


def requested_order(obj, splits, symbols, unit, sections):
    ranges = unit_ranges(splits, unit)
    names = defaultdict(set)
    for symbol in parse(symbols.read_text(encoding="utf-8")):
        if symbol.section not in sections:
            continue
        if any(start <= symbol.addr < end for start, end in ranges[symbol.section]):
            names[symbol.section, symbol.name].add(symbol.addr)

    by_section = defaultdict(list)
    for symbol in obj.symbols.values():
        by_section[symbol.section].append(symbol)
    order = list(range(1, len(obj.sections) + 1))
    for name in sections:
        ranks = {}
        for section in obj.sections:
            if section.name != name or not section.size:
                continue
            anchors = {
                address - symbol.value
                for symbol in by_section[section.index]
                if symbol.value < section.size
                for address in names[name, symbol.name]
            }
            if not anchors:
                continue
            if len(anchors) != 1:
                raise ValueError(f"{unit}: ambiguous {name} anchors for COFF section {section.index}")
            rank = anchors.pop()
            if not any(start <= rank and rank + section.size <= end for start, end in ranges[name]):
                raise ValueError(f"{unit}: {name} contribution at {rank:#x} exceeds the unit's split")
            ranks[section.index] = rank
        placed = sorted(ranks, key=ranks.__getitem__)
        if not placed:
            raise ValueError(f"{unit}: no named COFF contributions for {name}")
        for a, b in zip(placed, placed[1:]):
            if ranks[a] + obj.section(a).size > ranks[b]:
                raise ValueError(f"{unit}: overlapping {name} contributions near {ranks[b]:#x}")
        for slot, source in zip(sorted(ranks), placed):
            order[slot - 1] = source
    return order


def order_coff(obj, order):
    new_index = {section: index for index, section in enumerate(order, 1)}
    result = bytearray(obj.data)
    for source, destination in new_index.items():
        start = 20 + (source - 1) * 40
        output = 20 + (destination - 1) * 40
        result[output:output + 40] = obj.data[start:start + 40]

    symbol_table = struct.unpack_from("<I", obj.data, 8)[0]
    for symbol in obj.symbols.values():
        if symbol.section <= 0:
            continue
        record = symbol_table + symbol.index * 18
        struct.pack_into("<h", result, record + 12, new_index[symbol.section])
        section = obj.section(symbol.section)
        if symbol.storage == 3 and symbol.name == section.name and symbol.aux:
            aux = symbol.aux[0]
            if aux[14] == 5:
                low, high = struct.unpack_from("<H2xH", aux, 12)
                associated = low | high << 16
                index = new_index[associated]
                struct.pack_into("<H", result, record + 18 + 12, index & 0xffff)
                struct.pack_into("<H", result, record + 18 + 16, index >> 16)
    return result


def main():
    parser = argparse.ArgumentParser(description="Order compiled COFF contributions by original symbol placement.")
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("symbols", type=Path)
    parser.add_argument("splits", type=Path)
    parser.add_argument("unit")
    parser.add_argument("sections", nargs="+")
    args = parser.parse_args()
    try:
        obj = Coff.read(args.source)
        order = requested_order(obj, args.splits, args.symbols, args.unit, args.sections)
        args.output.write_bytes(order_coff(obj, order))
    except (OSError, ValueError) as error:
        parser.exit(1, f"{error}\n")


if __name__ == "__main__":
    main()
