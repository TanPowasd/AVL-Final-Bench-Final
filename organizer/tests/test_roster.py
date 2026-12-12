import json
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
import roster


class TestRoster(unittest.TestCase):
    def load(self, data):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "roster.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            return roster.load_roster(path)

    def test_rejects_invalid_roster_shape(self):
        for invalid in ([], {"catalog": {}}, {"problems": [], "catalog": []}):
            with self.subTest(data=invalid), self.assertRaises(ValueError):
                self.load(invalid)

    def test_rejects_duplicate_or_malformed_problem_lists(self):
        for field in ("problems", "arena", "provisional"):
            for invalid in ("one", ["one", "one"], [""], [" "], ["one "], [{}], None):
                with self.subTest(field=field, value=invalid), self.assertRaisesRegex(ValueError, field):
                    self.load({"catalog": {}, "problems": ["one"], field: invalid})

    def test_track_entries_must_be_selected_not_just_catalogued(self):
        for field in ("arena", "provisional"):
            with self.subTest(field=field), self.assertRaisesRegex(ValueError, field):
                self.load({"catalog": {"reserve": {}}, "problems": [], field: ["reserve"]})

    def test_empty_roster_and_optional_lists(self):
        data = self.load({"problems": [], "catalog": {"reserve": {}}})
        self.assertEqual(data["arena"], [])
        self.assertEqual(data["provisional"], [])
        self.assertEqual(roster.scored_problems(data), [])

    def test_scored_problems_keep_selected_order(self):
        data = self.load({
            "problems": ["z", "game", "trial", "a"], "catalog": {},
            "arena": ["game"], "provisional": ["trial"],
        })
        self.assertEqual(roster.algorithm_problems(data), ["z", "trial", "a"])
        self.assertEqual(roster.scored_problems(data), ["z", "a"])


if __name__ == "__main__":
    unittest.main()
