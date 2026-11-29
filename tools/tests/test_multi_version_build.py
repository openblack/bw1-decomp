"""Run with python -m unittest discover -s tools/tests -p test_multi_version_build.py.

The pieces of tools/project.py that write one version's part of a multi-version
build.ninja (configure.py -v all) and merge the parts' tool downloads.
"""

import io
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.ninja_syntax import Writer  # noqa: E402
from tools.project import VersionPartWriter, ninja_statements  # noqa: E402


class PartWriter(unittest.TestCase):
    def write(self, **kwargs):
        out = io.StringIO()
        writer = VersionPartWriter(out, "BW1W100", Writer(io.StringIO()))
        writer.build(**kwargs)
        return writer, out.getvalue()

    def test_version_targets_get_the_version(self):
        writer, text = self.write(outputs="baseline", rule="phony", inputs=Path("build/BW1W100/baseline.json"))
        self.assertTrue(text.startswith("build baseline-BW1W100: phony build"))
        self.assertEqual(writer.targets, {"baseline"})

    def test_references_are_renamed_too(self):
        writer, text = self.write(outputs=Path("build/BW1W100/ok"), rule="check", inputs="config.sha1",
                                  implicit=["all_source"], order_only="post-build")
        self.assertIn("| all_source-BW1W100 || post-build-BW1W100", text.replace("$\n    ", ""))
        self.assertEqual(writer.targets, set())

    def test_paths_and_shared_targets_keep_their_names(self):
        _, text = self.write(outputs=Path("build/BW1W100/report.json"), rule="report",
                             implicit=["objdiff.json", "always", Path("build/tools/objdiff-cli")])
        self.assertNotIn("-BW1W100", text.replace("build/BW1W100", "").replace("build\\BW1W100", ""))

    def test_rules_go_to_the_shared_writer(self):
        out, shared = io.StringIO(), io.StringIO()
        VersionPartWriter(out, "BW1W100", Writer(shared)).rule("cl", command="cl $in")
        self.assertEqual(out.getvalue(), "")
        self.assertEqual(shared.getvalue(), "rule cl\n  command = cl $in\n")

    def test_default_is_renamed(self):
        out = io.StringIO()
        VersionPartWriter(out, "BW1WCI", Writer(io.StringIO())).default("progress")
        self.assertEqual(out.getvalue(), "default progress-BW1WCI\n")


class Statements(unittest.TestCase):
    def test_statements_keep_their_indented_lines(self):
        text = ("# Tooling\nrule download_tool\n  command = x $out\n\n"
                "build build/tools/dtk: download_tool | $\n    tools/download_tool.py\n  tag = v1\n")
        self.assertEqual(ninja_statements(text), [
            "rule download_tool\n  command = x $out",
            "build build/tools/dtk: download_tool | $\n    tools/download_tool.py\n  tag = v1",
        ])


if __name__ == "__main__":
    unittest.main()
