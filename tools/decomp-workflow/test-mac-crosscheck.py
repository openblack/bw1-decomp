#!/usr/bin/env python3
"""End-to-end test of mac-crosscheck.py's `null`/`inlined` gate.

Clones the checkout into a temporary directory (shared objects, only the folders the check reads), puts false and
legitimate address comments on added lines there and runs the script as run-gates.py does (--repo, --base). Every false
one has to be an error, no legitimate one may be. The checkout itself is only read.

  python tools/decomp-workflow/test-mac-crosscheck.py [--repo <checkout>] [--ref origin/main]
"""

import argparse
from concurrent.futures import ThreadPoolExecutor
import os
from pathlib import Path
import re
import shutil
import stat
import subprocess
import sys
import tempfile

SCRIPT = Path(__file__).resolve().with_name("mac-crosscheck.py")
FOLDERS = ["config/BW1M119", "config/BW1MCI119", "config/BW1W120", "config/BW1WCI", "src", "include", "tools"]
CASES = "src/Black/MacCrosscheckCases.h"

# Comments of the tree, falsified in place: (file, comment line, its replacement).
FALSIFIED = [
    ("src/Black/Villager.h", r"BW1W120 00423da0 BW1M119 \S+", "BW1W120 00423da0 BW1M119 inlined"),  # FootballCrowdGoalScored
    ("src/Black/Villager.h", r"BW1W120 0055c9a0 BW1M119 \S+", "BW1W120 0055c9a0 BW1M119 null"),  # IsTouching(Object*, float)
    ("src/Lionhead/LH3DLib/development/LH3DHair.h", r"BW1W120 00846680 BW1M119 .*", "BW1W120 00846680 BW1M119 null"),  # LH3DHair()
    ("src/Lionhead/LH3DLib/development/LH3DHair.h", r"BW1W120 00845b90 BW1M119 .*", "BW1W120 00845b90 BW1M119 inlined"),  # ~LH3DHair()
    ("src/Lionhead/LH3DLib/development/LH3DHair.h", r"BW1W120 00ef752c BW1M119 .*", "BW1W120 00ef752c BW1M119 null"),  # caca_color_hair
    ("src/Lionhead/LHLog/ver4.0/LHLogger.h", r"BW1W120 100279e0 BW1M119 .*", "BW1W120 100279e0 BW1M119 inlined"),  # LHSyslog
    ("src/Lionhead/LHLib/ver5.0/LHJoypad.h", r"BW1W120 inlined BW1M119 0115dc40 .*", "BW1WCI inlined BW1MCI119 null"),  # LHJoypads()
    ("src/Black/Creature.h", r"BW1W120 00c5fcf8 BW1M119 .*", "BW1W120 00c5fcf8 BW1M119 null"),  # Creature::CreatureList
]
# The Windows name is still a placeholder at this address: only the declaration can tell.
PLACEHOLDER = ("config/BW1W120/symbols.txt", "?FootballCrowdGoalScored@Villager@@QAEIXZ", "fn_00423DA0")

FALSE_LABELS = """
class Villager
{
	// BW1WCI 00425040 BW1MCI119 inlined
	uint32_t FootballCrowdGoalScored();
	// BW1W120 inlined BW1M119 null
	void LoadInFlying(GameOSFile& file);
	// BW1WCI inlined BW1MCI119 null
	void SaveInFlying(GameOSFile& file);
	// BW1W120 00423da0 BW1M119 null
	uint32_t fn_00423DA1(int wrong);
};
class Creature
{
	// BW1WCI null BW1MCI119 null
	static uint32_t CheckSum3D;
	// BW1W120 004d0390 BW1M119 inlined
	static LHLinkedList<Creature*> CreatureList;
};
class FireGraphic
{
	class SpritePos
	{
		// BW1W120 inlined BW1M119 inlined
		~SpritePos();
	};
};
struct Point2D
{
	// BW1W120 inlined BW1M119 null
	bool operator==(const Point2D& other) const;
};
class LHSPrintfW
{
	// BW1W120 inlined BW1M119 null
	operator wchar_t*();
};
template <class T>
class LHLinkedListIterator
{
	// BW1W120 inlined BW1M119 inlined
	LHLinkedListIterator(const LHLinkedListIterator<T>& other);
	// BW1W120 inlined BW1M119 null
	LHLinkedNode<T>* operator++(int);
};
// BW1W120 inlined BW1M119 null
extern LH3DMaterial* g_mat_p4;
// BW1W120 inlined BW1M119 null
extern "C" int gzread(gzFile file, void* buffer, unsigned int length);
// BW1WCI 008bb7c0 BW1MCI119 null
void jpeg_start_compress(j_compress_ptr info, int write_all_tables);
extern "C" {
// BW1WCI inlined BW1MCI119 inlined
unsigned int jpeg_write_scanlines(j_compress_ptr info, unsigned char** lines, unsigned int count);
}
"""

LEGITIMATE = """
template <class T>
class LHLinkedListIterator
{
	// BW1W120 inlined BW1M119 inlined
	LHLinkedListIterator(LHLinkedNode<T>* node);
};
class MapCoords
{
	// BW1W120 inlined BW1M119 null
	MapCoords(MapCell* cell);
	// BW1W120 inlined BW1M119 null
	void Set(MapCell* cell);
};
class GameOSFile
{
	// BW1W120 inlined BW1M119 inlined
	void WriteSafe(LHMatrix& matrix);
};
class JoypadSpells
{
	// BW1WCI inlined BW1MCI119 null
	JoypadSpells();
};
class _AFX_DLL_MODULE_STATE
{
	// BW1W120 inlined BW1M119 null
	_AFX_DLL_MODULE_STATE();
};
// BW1W120 00599550 BW1M119 null
void Encode(const char* in, char* out, int length);
// BW1W120 inlined BW1M119 null
bool32_t DeleteDirectory(char* path);
// BW1W120 inlined BW1M119 null
BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved);
// BW1W120 inlined BW1M119 null
void fn_0054B181();
// BW1W120 inlined BW1M119 null
static uint32_t UnusedStatic = 0;
// BW1W120 inlined BW1M119 null
bool operator==(LHPTR<const GSpellSeedInfo> a, LHPTR<const GSpellSeedInfo> b);
"""


def run(*argv, cwd=None):
    return subprocess.run([str(a) for a in argv], cwd=cwd, capture_output=True, text=True, encoding="utf-8", errors="replace")


def git(repo, *args):
    result = run("git", "-c", "user.name=test", "-c", "user.email=test@invalid", "-c", "core.autocrlf=false", *args, cwd=repo)
    if result.returncode:
        sys.exit(f"git {' '.join(map(str, args))}: {result.stderr.strip()}")
    return result.stdout


def clone(source, ref, target):
    git(source, "clone", "-q", "--shared", "--no-checkout", source, target)
    git(target, "sparse-checkout", "set", *FOLDERS)
    git(target, "checkout", "-q", "--detach", ref)
    git(target, "branch", "-f", "case-base")


def labels(path, text):
    return {(path, n) for n, line in enumerate(text.split("\n"), 1) if re.match(r"\s*// BW1W", line)}


def check(repo):
    result = run(sys.executable, SCRIPT, "--repo", repo, "--base", "case-base", "--no-callees")
    errors = set()
    for line in result.stdout.partition("ERROR (")[2].splitlines()[1:]:
        m = re.match(r"  (\S+):(\d+): false-null: ", line)
        if m:
            errors.add((m[1], int(m[2])))
        elif not line.startswith("  "):
            break
    return result, errors


def false_run(repo):
    wanted = set()
    for file, old, new in FALSIFIED:
        path = repo / file
        text = path.read_text(encoding="utf-8")
        found = re.findall(old, text)
        if len(found) != 1:
            sys.exit(f"{file}: {len(found)} comments match {old}: update FALSIFIED")
        line = text[:text.index(found[0])].count("\n") + 1
        if new == found[0]:  # it has to be an edited line, whichever of the two words the tree has by now
            new = new[:-7] + "null" if new.endswith("inlined") else new[:-4] + "inlined"
        path.write_text(text.replace(found[0], new), encoding="utf-8", newline="")
        wanted.add((file, line))
    file, old, new = PLACEHOLDER
    text = (repo / file).read_text(encoding="utf-8")
    placeholder = text.replace(old + " ", new + " ")
    if placeholder == text:
        sys.exit(f"{file}: no {old}: update PLACEHOLDER")
    (repo / CASES).write_text(FALSE_LABELS, encoding="utf-8", newline="")
    # fn_00423DA1 in the source is found by the Windows name alone, FootballCrowdGoalScored() in both runs.
    result, errors = check(repo)
    (repo / file).write_text(placeholder, encoding="utf-8", newline="")
    unnamed = labels(CASES, FALSE_LABELS)
    by_name = next(n for n, line in enumerate(FALSE_LABELS.split("\n"), 1) if "fn_00423DA1" in line) - 1
    second, without = check(repo)
    return [("false labels", result, errors, wanted | unnamed, 1),
            ("false labels, placeholder in symbols.txt", second, without, (wanted | unnamed) - {(CASES, by_name)}, 1)]


def true_run(repo):
    (repo / CASES).write_text(LEGITIMATE, encoding="utf-8", newline="")
    return [("legitimate labels", *check(repo), set(), 0)]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--repo", type=Path, default=SCRIPT.parents[2], help="checkout to clone (default: the one this lies in)")
    parser.add_argument("--ref", default="origin/main", help="revision the cases are put on (default origin/main)")
    args = parser.parse_args()
    ref = git(args.repo, "rev-parse", "--verify", args.ref + "^{commit}").strip()
    temp = Path(tempfile.mkdtemp(prefix="mac-crosscheck-"))
    failed = 0
    try:
        def one(name, job):
            clone(args.repo.resolve(), ref, temp / name)
            return job(temp / name)
        with ThreadPoolExecutor() as pool:
            jobs = [pool.submit(one, "false", false_run), pool.submit(one, "true", true_run)]
            for name, result, errors, wanted, code in [row for job in jobs for row in job.result()]:
                ok = errors == wanted and result.returncode == code
                failed += not ok
                print(f"{'ok  ' if ok else 'FAIL'} {name}: {len(errors & wanted)}/{len(wanted)} expected errors,"
                      f" {len(errors - wanted)} unexpected, exit {result.returncode}")
                for title, rows in (("missed", wanted - errors), ("unexpected", errors - wanted)):
                    for path, line in sorted(rows):
                        print(f"     {title}: {path}:{line}")
                if not ok:
                    print("     " + (result.stdout + result.stderr)[-1500:].replace("\n", "\n     "))
    finally:
        def writable(function, path, _):
            os.chmod(path, stat.S_IWRITE)
            function(path)
        shutil.rmtree(temp, onerror=writable)
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
