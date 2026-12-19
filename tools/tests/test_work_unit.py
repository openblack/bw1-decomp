import importlib.util
from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[2]
SKILL_SCRIPT = ROOT / ".claude" / "skills" / "work-unit" / "work_unit.py"


def load_work_unit_module():
    spec = importlib.util.spec_from_file_location("work_unit", SKILL_SCRIPT)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


wu = load_work_unit_module()


class TestWorkUnitSkill(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.units = wu.parse_configure_units(ROOT)
        cls.by_source = {u["source_path"]: u for u in cls.units}
        cls.by_stem = {}
        for u in cls.units:
            cls.by_stem.setdefault(u["stem_lower"], []).append(u)
        cls.mac_index = wu.load_mac_method_index(ROOT)

    def test_configure_units_parsed(self):
        self.assertGreater(len(self.units), 300)
        self.assertIn("src/Black/Abode.cpp", self.by_source)
        self.assertFalse(any(u["rel"].startswith(("zlib/", "jpeg/", "GameSpy/")) for u in self.units))

    def test_pr_matching_avoids_english_false_positives(self):
        pr = {
            "number": 1157,
            "title": "GenerateCreatureHTML: Verify static storage and version ownership before linking",
            "headRefName": "claim-generatecreaturehtml",
            "files": [],
        }
        primary, header_only = wu.match_pr_to_units(pr, self.units, self.by_source, self.by_stem)
        matched_stems = {self.units[i]["stem"] for i in primary}
        self.assertEqual(matched_stems, {"GenerateCreatureHTML"})
        self.assertEqual(header_only, set())

    def test_neighbour_buffer_locks_adjacent_units(self):
        abode = self.by_source["src/Black/Abode.cpp"]
        open_prs = [
            {
                "number": 1201,
                "title": "Abode: WIP",
                "headRefName": "wu/abode",
                "files": [{"path": "src/Black/Abode.cpp"}],
            }
        ]
        direct, buffer_locks, _ = wu.compute_unit_locks(self.units, open_prs, [], buffer_size=4)
        self.assertIn(abode["index"], direct)
        for delta in (-2, -1, 1, 2):
            adj = abode["index"] + delta
            if 0 <= adj < len(self.units):
                self.assertIn(adj, buffer_locks)

    def test_mac_symbol_index_populated(self):
        self.assertGreater(len(self.mac_index), 1000)

    def test_hard_added_line_checks_and_empty_fn_exception(self):
        def hits(code_line):
            return [msg for pat, msg in wu.HARD_ADDED_LINE_CHECKS if re.search(pat, code_line)]

        self.assertTrue(any("placeholder parameter" in m for m in hits("void Foo(int param_1);")))
        self.assertTrue(any("field_0x" in m for m in hits("int v = obj->field_0x24;")))
        self.assertTrue(any("_UNKNOWN" in m for m in hits("flags |= MESH_FLAG_UNKNOWN_4;")))
        self.assertTrue(any("address-suffixed" in m for m in hits("void CalcDist_0074cd50();")))
        self.assertTrue(any("string/buffer length" in m for m in hits("#define FOO_USER_NAME_LENGTH 64")))
        # Empty unreferenced stub fn_<addr> must not be flagged as an address-suffixed identifier.
        self.assertEqual(hits("void fn_0054B180() {}"), [])

    def test_guard_blocks_vendor_and_other_unit_cpp(self):
        claim = {
            "unit": "CameraModeFree",
            "rel": "Black/CameraModeFree.cpp",
            "source_path": "src/Black/CameraModeFree.cpp",
            "owned_headers": ["src/Black/CameraModeFree.h"],
        }
        self.assertIsNotNone(wu.validate_path_against_claim(ROOT, "src/zlib/inflate.c", claim))


if __name__ == "__main__":
    unittest.main()
