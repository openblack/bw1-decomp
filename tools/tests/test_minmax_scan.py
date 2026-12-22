"""Run with python -m unittest discover -s tools/tests -p test_minmax_scan.py.

The scanner on small shapes and on every past correction in minmax_corrections.txt, and what
--check and --diff-base decide. No compiler: the verdicts are given, verification itself runs in
the build workflow.
"""

import contextlib
import importlib.util
import io
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

TOOLS = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(TOOLS))

spec = importlib.util.spec_from_file_location("minmax_scan", TOOLS / "minmax-scan.py")
scan_mod = importlib.util.module_from_spec(spec)
spec.loader.exec_module(scan_mod)


def scan(body):
    with tempfile.NamedTemporaryFile("w", suffix=".cpp", delete=False) as f:
        f.write("void f()\n{\n" + body + "\n}\n")
    try:
        _, cands = scan_mod.scan(f.name)
    finally:
        Path(f.name).unlink()
    return [(c.kind, c.replacements) for c in cands]


class ScanTests(unittest.TestCase):
    def test_ternary_keeps_macro_comparison(self):
        self.assertEqual(scan("x = a < b ? a : b;"), [("ternary", ["min(a, b)", "min(b, a)"])])
        # a < b ? b : a is b > a ? b : a.
        self.assertEqual(scan("x = a < b ? b : a;")[0][1][0], "max(b, a)")

    def test_parenthesised_condition(self):
        self.assertEqual(scan("float c = (base < 1.0f) ? base : 1.0f;")[0][1][0], "min(base, 1.0f)")

    def test_clamp_prefers_lhs_first(self):
        kind, forms = scan("if (x < 0) { x = 0; }")[0]
        self.assertEqual(kind, "clamp")
        self.assertEqual(forms, ["x = max(x, 0);", "x = max(0, x);"])

    def test_compound_assign_clamp(self):
        kind, forms = scan("p += a;\nif (p < 0.0f) { p = 0.0f; }")[0]
        self.assertEqual(kind, "clamp / assign + clamp")
        self.assertIn("p = max(p + a, 0.0f);", forms)

    def test_assign_clamp(self):
        kind, forms = scan("p = v;\nif (v < 0.0f) p = 0.0f;")[0]
        self.assertEqual((kind, forms[0]), ("assign + clamp", "p = max(v, 0.0f);"))

    def test_if_else_and_return_select(self):
        self.assertEqual(scan("if (a < b) s = a; else s = b;")[0][1][0], "s = min(a, b);")
        self.assertEqual(scan("if (a > b) return a;\nreturn b;")[0][1][0], "return max(a, b);")

    def test_two_sided_saturate(self):
        cands = scan("if (f < 0.0f) f = 0.0f; else if (f > 1.0f) f = 1.0f;")
        kinds = [k for k, _ in cands]
        self.assertIn("two-sided clamp (saturate 0..1)", kinds)
        forms = dict(cands)["two-sided clamp (saturate 0..1)"]
        self.assertEqual(forms[0], "f = min(max(f, 0.0f), 1.0f);")
        self.assertIn("CLAMP(f, 0.0f, 1.0f);", forms)

    def test_clamp_include_goes_after_last_include(self):
        lines = ["#include <a.h>", "#include <b.h>", "", "void f();", ""]
        expected = lines[:2] + [scan_mod.CLAMP_INCLUDE] + lines[2:]
        self.assertEqual(scan_mod.add_clamp_include(chr(10).join(lines)), chr(10).join(expected))

    def test_clamp_inject_reads_re_common(self):
        self.assertIn("#define CLAMP(value, low, high)", scan_mod.clamp_inject())

    def test_rejects_non_selects(self):
        self.assertEqual(scan("x = a < b ? c : d;"), [])
        self.assertEqual(scan("if (a < b && c) a = b;"), [])
        self.assertEqual(scan("x = static_cast<int>(a) ? 1 : 2;"), [])
        self.assertEqual(scan("// x = a < b ? a : b;\nconst char* s = \"a < b ? a : b\";"), [])
        self.assertEqual(scan("if (a < b) a = b; else a = c;"), [])


def corrections():
    """[(sources, removed code, [macro])] of minmax_corrections.txt."""
    result = []
    text = (TOOLS / "tests" / "minmax_corrections.txt").read_text(encoding="utf-8")
    for block in text.split("\n\n")[1:]:
        lines = block.strip("\n").split("\n")
        part = {mark: [line[1:] for line in lines if line[0] == mark] for mark in "@-+"}
        result.append((", ".join(s.strip() for s in part["@"]), "\n".join(part["-"]), part["+"]))
    return result


class CorrectionTests(unittest.TestCase):
    def test_every_past_correction_is_found(self):
        cases = corrections()
        self.assertGreater(len(cases), 80)
        for source, old, macros in cases:
            with self.subTest(source):
                found = [scan_mod.norm(form) for _, forms in scan(old) for form in forms]
                self.assertTrue(macros)
                for macro in macros:
                    self.assertTrue(any(scan_mod.norm(macro) in form for form in found), f"{macro} not in {found}")

    def test_corrected_code_is_clean(self):
        for source, _, macros in corrections():
            with self.subTest(source):
                self.assertEqual(scan("\n".join(f"x = {m};" if m[0] == "m" else f"{m};" for m in macros)), [])

    def test_genuine_ifs_are_not_candidates(self):
        for code in (
            # Landscape.cpp, #812: the second test caps another variable.
            "if (min.x > bone.x) { min.x = bone.x; } else if (max.x < bone.x) { max.x = bone.x; }",
            # TerrainMapInfo.cpp, #1018: the second test returns.
            "if (min_x < blockX) min_x = blockX; else if (min_x > endX) return 0.0f;",
            # Footpath.cpp, #525: one compare gives both bounds.
            "if (start < end) { maximum = end; } else { maximum = start; start = end; }",
            # LH3DFragMesh.cpp, #934: code between the returns.
            "if (fraction > 1.0f) { return 1.0f; } FractionRemaining = fraction; return fraction;",
            # GetDesireToBeTakenOver in Town.cpp, b918904cc: the outer test after its min() was restored.
            "x = x > 0.1f ? min(x, 1.0f) : 0.1f;",
            "if (a < b) c = b;",
            "if (LHSys::Width < b) LHSys::Height = b;",
            "int y = a; if (x < b) x = b; else y = b;",
        ):
            with self.subTest(code):
                self.assertEqual(scan(code), [])

    def test_declaration_keeps_its_type(self):
        self.assertEqual(scan("int w = 520;\nif (S::Width - 50 <= 520) w = S::Width - 50;"),
                         [("assign + clamp", ["int w = min(520, S::Width - 50);", "int w = min(S::Width - 50, 520);"])])

    def test_select_before_a_clamp_is_kept(self):
        kinds = [kind for kind, _ in scan("float a = x < y ? x : y;\nif (a > 5.0f) a = 5.0f;")]
        self.assertEqual(kinds, ["clamp / assign + clamp", "ternary"])


def candidates(text):
    with tempfile.TemporaryDirectory() as d:
        path = Path(d) / "a.cpp"
        path.write_text(text)
        return scan_mod.scan(path)[1]


class DiffBaseTests(unittest.TestCase):
    def test_parse_diff(self):
        diff = ("diff --git a/src/a.cpp b/src/a.cpp\n--- a/src/a.cpp\n+++ b/src/a.cpp\n"
                "@@ -3 +3,2 @@ void f()\n-x\n+++ b/src/fake.cpp\n+y\n@@ -9,2 +10,0 @@\n-x\n--- a/z\n"
                "@@ -20,0 +20 @@\n+z\n\\ No newline at end of file\n"
                "--- /dev/null\n+++ b/src/b c.cpp\t\n@@ -0,0 +1,5 @@\n+a\n+b\n+c\n+d\n+e\n")
        self.assertEqual(scan_mod.parse_diff(diff), {"src/a.cpp": [(3, 4), (20, 20)], "src/b c.cpp": [(1, 5)]})

    def test_only_checked_sources(self):
        for path in ("src/zlib/a.cpp", "src/jpeg/a.cpp", "src/mpg123/a.cpp", "src/bink/a.cpp", "src/IFC/a.cpp",
                     "src/GameSpy/src/a.cpp", "src/Black/a.h", "src/Black/a.c", "tools/a.cpp"):
            self.assertFalse(scan_mod.is_checked_source(path), path)
        self.assertTrue(scan_mod.is_checked_source("src/Black/Abode.cpp"))

    def test_touches_the_replaced_lines_only(self):
        cand, = candidates("void f()\n{\n\tp = v;\n\tif (p < 0)\n\t\tp = 0;\n}\n")
        clamp = cand.replacements.index("p = max(p, 0);")
        merged = cand.replacements.index("p = max(v, 0);")
        self.assertTrue(scan_mod.touches(cand, clamp, [(5, 5)]))
        self.assertFalse(scan_mod.touches(cand, clamp, [(1, 3), (6, 9)]))
        self.assertTrue(scan_mod.touches(cand, merged, [(3, 3)]))
        self.assertFalse(scan_mod.touches(cand, merged, []))
        self.assertTrue(scan_mod.touches(cand, clamp, None))

    def test_changed_sources_through_git(self):
        with tempfile.TemporaryDirectory() as d:
            def git(*args):
                subprocess.run(["git", "-c", "user.name=t", "-c", "user.email=t@t", "-c", "core.autocrlf=false", *args],
                               cwd=d, check=True, capture_output=True)

            def write(name, text):
                path = Path(d) / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text, newline="\n")

            body = "".join(f"line {i};\n" for i in range(40))
            git("init", "-q")
            for name in ("edited", "deleted", "renamed", "moved"):
                write(f"src/Black/{name}.cpp", name + "\n" + body)
            write("src/zlib/v.cpp", body)
            git("add", ".")
            git("commit", "-qm", "base")
            git("branch", "base")
            write("src/Black/edited.cpp", "edited\n" + body.replace("line 7;", "line seven;"))
            git("rm", "-q", "src/Black/deleted.cpp")
            git("mv", "src/Black/renamed.cpp", "src/Black/renamed2.cpp")
            git("mv", "src/Black/moved.cpp", "src/Black/moved2.cpp")
            write("src/Black/moved2.cpp", "moved\n" + body.replace("line 9;", "line nine;"))
            write("src/Black/added.cpp", "one\ntwo\n")
            write("src/zlib/v.cpp", "x\n")
            write("README.md", "x\n")
            git("add", ".")
            git("commit", "-qm", "topic")
            with mock.patch.object(scan_mod, "ROOT", d):
                self.assertEqual(scan_mod.changed_sources("base"), {
                    "src/Black/added.cpp": [(1, 2)], "src/Black/edited.cpp": [(9, 9)],
                    "src/Black/moved2.cpp": [(11, 11)]})
                self.assertEqual(scan_mod.changed_sources("HEAD"), {})
                self.assertRaises(ValueError, scan_mod.changed_sources, "no-such-ref")


class CheckTests(unittest.TestCase):
    SOURCE = "void f()\n{\n\tif (a < b)\n\t\ta = b;\n\tx = c < d ? c : d;\n}\n"

    def check(self, verdict, ranges=None, live=True, unit=None, verify=None, source=SOURCE):
        """Exit status and output of check_files on source, with every spelling judged verdict."""
        def judged(cands, *_):
            detail = ["error C2065"] if verdict == "ERROR" else []
            return {}, {i: {k: (verdict, detail) for k in range(len(c.replacements))} for i, c in enumerate(cands)}

        out = io.StringIO()
        with tempfile.TemporaryDirectory() as d, contextlib.redirect_stdout(out), \
                mock.patch.object(scan_mod, "ROOT", d), \
                mock.patch.object(scan_mod.mp, "unit_for", side_effect=unit, return_value={}), \
                mock.patch.object(scan_mod, "verify", side_effect=verify or judged) as run, \
                mock.patch.object(scan_mod, "control_changes_code", return_value=live):
            (Path(d) / "a.cpp").write_text(source)
            status = scan_mod.check_files({"a.cpp": ranges}, 1)
        self.verified = run.called
        return status, out.getvalue()

    def test_only_proven_rewrites_fail(self):
        for verdict in ("SAME", "TARGET"):
            status, out = self.check(verdict)
            self.assertEqual(status, 1)
            self.assertIn("a.cpp:3: hand-expanded clamp", out)
            self.assertIn("  + a = max(a, b);", out)
            self.assertIn("a.cpp:5: hand-expanded ternary", out)
            self.assertIn("python tools/minmax-scan.py --verify --apply a.cpp", out)
        for verdict in ("DIFF", "ERROR", "SAME*", "TARGET*", "DIFF*"):
            self.assertEqual(self.check(verdict)[0], 0, verdict)
        self.assertIn("ERROR error C2065", self.check("ERROR")[1])

    def test_code_this_version_does_not_compile_passes(self):
        self.assertEqual(self.check("SAME", live=False)[0], 0)

    def test_untouched_lines_pass_without_compiling(self):
        self.assertEqual(self.check("SAME", ranges=[(1, 2), (6, 6)])[0], 0)
        self.assertFalse(self.verified)
        status, out = self.check("SAME", ranges=[(5, 5)])
        self.assertEqual((status, "a.cpp:3:" in out, "a.cpp:5:" in out), (1, False, True))

    def test_no_files_unknown_units_and_faults_pass(self):
        with contextlib.redirect_stdout(io.StringIO()), tempfile.TemporaryDirectory() as d, \
                mock.patch.object(scan_mod, "ROOT", d):
            self.assertEqual(scan_mod.check_files({}, 1), 0)
        self.assertEqual(self.check("SAME", unit=ValueError("Unit/source not found"))[0], 0)
        status, out = self.check("SAME", verify=SystemExit("unmodified source does not compile"))
        self.assertEqual((status, "NOT CHECKED" in out), (0, True))

    def test_two_sided_clamp_reports_once(self):
        status, out = self.check("SAME", source="void f()\n{\n\tif (x < 0)\n\t\tx = 0;\n\tif (x > 9)\n\t\tx = 9;\n}\n")
        self.assertEqual((status, out.count("fix:")), (1, 1))

    def test_control_drops_the_select(self):
        self.assertEqual(scan_mod.without_select("x = min(max(f(a, b), 0), 9);"), "x = ((f(a, b)));")
        self.assertEqual(scan_mod.without_select("CLAMP(x, 0, 9);"), ";")

    def test_options(self):
        for args in (["--check", "a.cpp"], ["--verify", "--diff-base", "HEAD"], ["--verify", "--check"],
                     ["--verify", "--check", "--apply", "a.cpp"],
                     ["--verify", "--check", "--diff-base", "HEAD", "a.cpp"]):
            with self.subTest(args), contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as e:
                scan_mod.main(args)
            self.assertEqual(e.exception.code, 2)


if __name__ == "__main__":
    unittest.main()
