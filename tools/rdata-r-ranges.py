#!/usr/bin/env python3
"""Give .rdata$r RTTI records to the unit that first defines them, and name them.

cl.exe emits each RTTI record as an ANY COMDAT, and link.exe kept the copy of the first object on
its command line that emits it, so .rdata$r holds each object's new records in link order
(splits.txt order). The records are found from the image's bytes, not from symbols.txt, whose
sizes overlap there: every ??_R4 complete object locator is referenced from the slot in front of
its vftable, and its chain R4 -> R3 (+0x10) -> R2 (R3+0xC, R3+8 entries) -> R1 gives the others.
A record no unit claims goes to
- for an R4, the unit whose .rdata holds its vftable;
- for an R1, R2 or R3, the unit of the R4 after it when that R4's chain reaches it, else the
  unit before it when that unit's compiled object emits it (an earlier object keeps a COMDAT),
  else the unit after it when that one's does.
Owners must not go back in link order; zero padding between objects stays unclaimed.

--names instead checks the RTTI names symbols.txt gives: ??_R4/R3/R2 after the class in the
record's type descriptor, ??_R1 with its member displacements and attributes in MSVC's number
encoding. A record left `lbl_` gets its name; a wrong one is renamed. runblack 1.00 links with
`dtk coff fold`, which folds a recompiled unit's RTTI only onto a named copy in the image.

Every run also lists the vftables whose locator slot a .rdata split puts in another unit than
the vftable (cl.exe emits the two as one COMDAT).

  python tools/rdata-r-ranges.py --version BW1W100                    # report
  python tools/rdata-r-ranges.py --version BW1W100 --apply            # rewrite splits.txt
  python tools/rdata-r-ranges.py --version BW1W100 --names --apply    # rewrite symbols.txt

Needs orig/<version>/*-decrypted.exe, and for records between two units a build of the version
(build/<version>/src/**/*.o).
"""

import argparse
import bisect
import glob
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import symbols_txt  # noqa: E402
from decomp_binary import Coff  # noqa: E402

SECTION = ".rdata$r"
RANGE = re.compile(r"^(\s+)(\S+)(\s+)start:0x([0-9A-Fa-f]+) end:0x([0-9A-Fa-f]+)(.*)$")
HEADER = re.compile(r"^\s+(\S+)\s+type:\S+(?:\s+vaddr:0x([0-9A-Fa-f]+)\s+end:0x([0-9A-Fa-f]+))?")
SIZE = {"R4": 0x14, "R3": 0x10, "R1": 0x18}


class Splits:
    """splits.txt as lines, with the unit ranges and the header's section extents."""

    def __init__(self, path):
        self.path = path
        self.lines = path.read_text().split("\n")

    def scan(self):
        ranges, extents = [], {}
        unit, header = None, False
        for i, line in enumerate(self.lines):
            if line.startswith("Sections:"):
                header = True
            elif line and not line[0].isspace():
                header = False
                unit = line.rstrip().rstrip(":")
            elif header:
                m = HEADER.match(line)
                if m and m[2]:
                    extents[m[1]] = (int(m[2], 16), int(m[3], 16))
            else:
                m = RANGE.match(line)
                if m and unit:
                    ranges.append((i, unit, m[2], int(m[4], 16), int(m[5], 16)))
        return ranges, extents

    def set_range(self, i, start, end):
        m = RANGE.match(self.lines[i])
        self.lines[i] = f"{m[1]}{m[2]}{m[3]}start:0x{start:08X} end:0x{end:08X}{m[6]}"

    def insert(self, unit, section, start, end):
        mine = [r for r in self.scan()[0] if r[1] == unit]
        at = next((r[0] for r in mine if r[3] > start), mine[-1][0] + 1)
        self.lines.insert(at, f"\t{section}{' ' * max(1, 12 - len(section))}start:0x{start:08X} end:0x{end:08X}")

    def write(self):
        self.path.write_text("\n".join(self.lines))


def encode(n):
    """MSVC's encoding of a number in a decorated name."""
    if n < 0:
        return "?" + encode(-n)
    if n == 0:
        return "A@"
    if n <= 10:
        return str(n - 1)
    digits = ""
    while n:
        digits = "ABCDEFGHIJKLMNOP"[n & 15] + digits
        n >>= 4
    return digits + "@"


class Image:
    def __init__(self, version, lo, hi):
        # decomp_binary.PE rejects Creature Isle's decrypted image: read the section table only
        self.data = Path(glob.glob(str(ROOT / "orig" / version / "*-decrypted.exe"))[0]).read_bytes()
        peoff, = struct.unpack_from("<I", self.data, 0x3C)
        count, optsize = struct.unpack_from("<H", self.data, peoff + 6)[0], struct.unpack_from("<H", self.data, peoff + 20)[0]
        base, = struct.unpack_from("<I", self.data, peoff + 24 + 28)
        self.sections = []  # (name, address, raw offset, raw size)
        for i in range(count):
            name, _, rva, size, ptr = struct.unpack_from("<8sIIII", self.data, peoff + 24 + optsize + 40 * i)
            self.sections.append((name.rstrip(b"\0").decode("ascii"), base + rva, ptr, size))
        self.lo, self.hi = lo, hi
        _, address, ptr, size = next(s for s in self.sections if s[0] == ".rdata")
        raw = self.data[ptr:ptr + size]
        # .rdata$r addresses referenced from the rest of .rdata: the vftables' locator slots
        self.refs = {}
        for off in range(0, len(raw) - 3, 4):
            where = address + off
            value, = struct.unpack_from("<I", raw, off)
            if not lo <= where < hi and lo <= value < hi:
                self.refs.setdefault(value, []).append(where)
        self.records = {}  # address -> (kind, size, name)
        self.chains = {}  # R4 -> the records its chain reaches
        for r4 in list(self.refs):
            if not self.walk(r4):
                del self.refs[r4]  # a constant that only looks like an .rdata$r address

    def bytes(self, address, size):
        for _, start, ptr, raw in self.sections:
            if start <= address and address + size <= start + raw:
                return self.data[ptr + address - start:ptr + address - start + size]
        raise ValueError(f"{address:08x}: no file bytes")

    def dword(self, address):
        return struct.unpack("<I", self.bytes(address, 4))[0]

    def sdword(self, address):
        return struct.unpack("<i", self.bytes(address, 4))[0]

    def inside(self, address):
        return self.lo <= address < self.hi

    def type_name(self, descriptor):
        try:
            text = self.bytes(descriptor + 8, 256)
        except ValueError:
            return None
        if not text.startswith((b".?AV", b".?AU")):
            return None
        return text.split(b"\0")[0][4:].decode("ascii")

    def walk(self, r4):
        if r4 + SIZE["R4"] > self.hi or self.dword(r4) != 0:
            return False
        r3 = self.dword(r4 + 0x10)
        if not self.inside(r3) or self.dword(r3) != 0 or not self.inside(self.dword(r3 + 0xC)):
            return False
        r2, count = self.dword(r3 + 0xC), self.dword(r3 + 8)
        r1s = [self.dword(r2 + 4 * i) for i in range(count)] if 0 < count < 64 else []
        cls = self.type_name(self.dword(r4 + 0xC))
        if not r1s or not all(self.inside(r1) for r1 in r1s) or cls is None:
            return False
        self.records[r4] = ("R4", SIZE["R4"], f"??_R4{cls}6B@")  # fix_names prefers its vftable's name
        self.records.setdefault(r3, ("R3", SIZE["R3"], f"??_R3{cls}8"))
        self.records.setdefault(r2, ("R2", 4 * count, f"??_R2{cls}8"))
        for r1 in r1s:
            base = self.type_name(self.dword(r1))
            disp = "".join(encode(self.sdword(r1 + k)) for k in (8, 0xC, 0x10, 0x14))
            self.records.setdefault(r1, ("R1", SIZE["R1"], f"??_R1{disp}{base}8" if base else None))
        self.chains[r4] = {r4, r3, r2, *r1s}
        return True


class Emitted:
    """The RTTI names each unit's compiled object defines (None without an object)."""

    def __init__(self, version):
        self.version = version
        self.cache = {}

    def __call__(self, unit):
        if unit not in self.cache:
            path = ROOT / "build" / self.version / "src" / Path(unit).with_suffix(".o")
            names = None
            if path.exists():
                coff = Coff.read(path)
                names = {s.name for s in coff.symbols.values() if s.section > 0 and s.name.startswith("??_R")}
            self.cache[unit] = names
        return self.cache[unit] or set()


def symbol_names(version):
    out = {}
    for sym in symbols_txt.parse((ROOT / "config" / version / "symbols.txt").read_text()):
        if not sym.is_extern and not sym.is_alias:
            out.setdefault(sym.addr, sym.name)
    return out


def owner_lookup(ranges, section):
    spans = sorted((s, e, u) for _, u, sec, s, e in ranges if sec == section)
    starts = [s for s, _, _ in spans]

    def owner(address):
        j = bisect.bisect_right(starts, address) - 1
        return spans[j][2] if j >= 0 and spans[j][0] <= address < spans[j][1] else None

    return owner


def locator_cuts(image, ranges):
    owner = owner_lookup(ranges, ".rdata")
    return [(slot, owner(slot), owner(slot + 4)) for r4, slots in sorted(image.refs.items())
            for slot in slots if owner(slot) != owner(slot + 4)]


def attribute(version, splits, image):
    """[(gap start, gap end, previous unit, next unit, [[unit, start, end]], problems)]."""
    ranges, _ = splits.scan()
    names = symbol_names(version)
    emitted = Emitted(version)
    vftable_owner = owner_lookup(ranges, ".rdata")
    units = []
    for _, unit, _, _, _ in ranges:
        if not units or units[-1] != unit:
            units.append(unit)
    order = {u: i for i, u in enumerate(units)}
    claimed = sorted((s, e, u) for _, u, sec, s, e in ranges if sec == SECTION)
    pos, gaps = image.lo, []
    for s, e, u in claimed + [(image.hi, image.hi, None)]:
        if s > pos:
            gaps.append((pos, s))
        pos = max(pos, e)

    out = []
    for gs, ge in gaps:
        prev = next((u for s, e, u in claimed if e == gs), None)
        nxt, nxt_end = next(((u, e) for s, e, u in claimed if s == ge), (None, ge))
        problems = []
        here = sorted(a for a in image.records if gs <= a < ge)
        covered = [(a, a + image.records[a][1]) for a in here]
        stray = [a for a in range(gs, ge, 4) if image.dword(a) and not any(s <= a < e for s, e in covered)]
        if stray:
            problems.append(f"bytes outside any record at {stray[0]:08x}")
        if not here:
            if problems:
                out.append((gs, ge, prev, nxt, [], problems))
            continue
        owner = {}
        for a in here:
            if image.records[a][0] == "R4":
                found = {vftable_owner(slot + 4) for slot in image.refs[a]}
                owner[a] = found.pop() if len(found) == 1 else None
                if owner[a] is None:
                    problems.append(f"R4 {a:08x}: no unit holds its vftable")
        first_r4_after = min((r for r in image.chains if ge <= r < nxt_end), default=None)
        for i, a in enumerate(here):
            kind = image.records[a][0]
            if kind == "R4":
                continue
            r4_after = next((b for b in here[i:] if image.records[b][0] == "R4"), None)
            r4_before = next((b for b in reversed(here[:i]) if image.records[b][0] == "R4"), None)
            if r4_after is not None and a in image.chains[r4_after]:
                owner[a] = owner[r4_after]
                continue
            if r4_after is None and first_r4_after is not None and a in image.chains[first_r4_after]:
                owner[a] = nxt
                continue
            before = owner[r4_before] if r4_before is not None else prev
            after = owner[r4_after] if r4_after is not None else nxt
            name = names.get(a, "")
            if before == after:
                owner[a] = before
            elif before and name in emitted(before):
                owner[a] = before
            elif after and name in emitted(after):
                owner[a] = after
            else:
                owner[a] = None
                problems.append(f"{kind} {a:08x} {name or '(unnamed)'}: between {before} and {after}, neither emits it")
        runs = []
        for a in here:
            end = a + image.records[a][1]
            if runs and runs[-1][0] == owner[a]:
                runs[-1][2] = max(runs[-1][2], end)
            else:
                runs.append([owner[a], a, end])
        keys = [order.get(u) for u, _, _ in runs]
        if None in keys or keys != sorted(keys) or (prev and keys[0] < order[prev]) or (nxt and keys[-1] > order[nxt]):
            problems.append("owners out of link order: " + ", ".join(f"{u} at {s:08x}" for u, s, _ in runs))
        out.append((gs, ge, prev, nxt, runs, problems))
    return out


def fill_ranges(version, splits, image, apply):
    changes, problems = [], []
    for gs, ge, prev, nxt, runs, found in attribute(version, splits, image):
        if found:
            problems += [f"{gs:08x}-{ge:08x}: {p}" for p in found]
            continue
        for unit, start, end in runs:
            mine = [r for r in splits.scan()[0] if r[1] == unit and r[2] == SECTION]
            if unit == prev and any(r[4] == gs for r in mine):
                r = next(r for r in mine if r[4] == gs)
                splits.set_range(r[0], r[3], end)
                changes.append(f"{unit}: end {gs:08x} -> {end:08x}")
            elif unit == nxt and any(r[3] == ge for r in mine):
                r = next(r for r in mine if r[3] == ge)
                splits.set_range(r[0], start, r[4])
                changes.append(f"{unit}: start {ge:08x} -> {start:08x}")
            elif not mine:
                splits.insert(unit, SECTION, start, end)
                changes.append(f"{unit}: {start:08x}-{end:08x}")
            else:
                spans = ", ".join(f"{r[3]:08x}-{r[4]:08x}" for r in mine)
                problems.append(f"{gs:08x}-{ge:08x}: {unit} already has {SECTION} {spans}, not {start:08x}-{end:08x}")
    if apply and changes:
        splits.write()
    return changes, problems


def fix_names(version, image, apply):
    path = ROOT / "config" / version / "symbols.txt"
    syms = symbols_txt.parse(path.read_text())
    at = {}
    for sym in syms:
        if not sym.is_extern and not sym.is_alias:
            at.setdefault((sym.section, sym.addr), sym)
    taken = {sym.name: sym.addr for sym in syms}
    # an R4 takes its vftable's name (a class with several vftables has an R4 for each)
    for r4, slots in image.refs.items():
        kind, size, name = image.records[r4]
        vftable = at.get((".rdata", slots[0] + 4))
        if vftable and vftable.name.startswith("??_7" + name[5:-3]):
            image.records[r4] = (kind, size, "??_R4" + vftable.name[4:])
    changes, problems, added = [], [], []
    for address, (kind, size, name) in sorted(image.records.items()):
        if name is None:
            continue
        sym = at.get((".rdata", address))
        if sym and sym.name.startswith("data_0x") and sym.name != f"data_0x{address:08x}":
            # dtk's name for a second copy, carried over from another version's address
            changes.append(f"{address:08x}: {sym.name} -> data_0x{address:08x}")
            sym.text = sym.text.replace(sym.name + " =", f"data_0x{address:08x} =", 1)
            sym.name = f"data_0x{address:08x}"
        if sym and sym.name == name:
            continue
        other = taken.get(name)
        if other is not None and other != address and image.records.get(other, (None, 0, name))[2] in (None, name):
            # the name stays where it is: another record's, or not RTTI at all. Two objects that
            # emit the same record outside a COMDAT each keep a copy; dtk names the second data_0x.
            if not (sym and sym.name == f"data_0x{address:08x}"):
                problems.append(f"{address:08x}: {name} is already the name of {other:08x}")
            continue
        if sym and sym.name.startswith("??_R"):
            changes.append(f"{address:08x}: {sym.name} -> {name}")
            sym.text = sym.text.replace(sym.name + " =", name + " =", 1)
            sym.name = name
        elif sym:
            changes.append(f"{address:08x}: {sym.name} -> {name}")
            attrs = f"type:object size:0x{size:X} scope:global"
            sym.text, sym.name, sym.attrs = f"{name} = .rdata:0x{address:08X}; // {attrs}", name, attrs
        else:
            changes.append(f"{address:08x}: {name}")
            added.append(symbols_txt.parse_line(f"{name} = .rdata:0x{address:08X}; // type:object size:0x{size:X} scope:global"))
    syms = symbols_txt.canonical_order(syms + added)
    # a label dtk sized up to the next symbol it knew of ends at the next one now
    for sym, nxt in zip(syms, syms[1:]):
        if sym.name.startswith("lbl_") and sym.section == nxt.section and sym.addr < nxt.addr < sym.addr + sym.size:
            old = f"size:0x{sym.size:X}"
            sym.text = sym.text.replace(old, f"size:0x{nxt.addr - sym.addr:X}")
            sym.attrs = sym.attrs.replace(old, f"size:0x{nxt.addr - sym.addr:X}")
    if apply and changes:
        path.write_text(symbols_txt.render(syms))
    return changes, problems


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--version", default="BW1W120", help="config/<version> to read (default BW1W120)")
    parser.add_argument("--names", action="store_true", help="check the RTTI names in symbols.txt instead of the ranges")
    parser.add_argument("--apply", action="store_true", help="rewrite splits.txt (symbols.txt with --names)")
    args = parser.parse_args()

    splits = Splits(ROOT / "config" / args.version / "splits.txt")
    ranges, extents = splits.scan()
    image = Image(args.version, *extents[SECTION])
    if args.names:
        changes, problems = fix_names(args.version, image, args.apply)
    else:
        changes, problems = fill_ranges(args.version, splits, image, args.apply)
    for line in changes:
        print(line)
    for slot, locator, vftable in locator_cuts(image, ranges):
        problems.append(f"vftable locator slot {slot:08x} is in {locator}, its vftable in {vftable}")
    for line in problems:
        print("PROBLEM " + line)
    print(f"{len(changes)} changes, {len(problems)} problems")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
