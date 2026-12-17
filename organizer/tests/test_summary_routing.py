"""Synthetic CLI routing test. No score script or contestant is executed.

Usage: python organizer/tests/test_summary_routing.py
"""
import json
import pathlib
import sys
import tempfile
import types
import unittest
from unittest.mock import patch

SOURCE = (pathlib.Path(__file__).resolve().parents[1] / "score_all.py").read_text(encoding="utf-8")
SOURCE_CODE = compile(SOURCE, "organizer/score_all.py", "exec")
ARENA = "rift_era"
ALGO = "minimum_effort"
OFFICIAL = b'{"official": true, "model": "existing"}\n'


class SummaryRouting(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = pathlib.Path(temp.name)
        self.src = self.root / "fixtures"
        self.src.mkdir()
        (self.src / (ARENA + ".zip")).write_bytes(b"not executable")
        (self.src / (ALGO + ".cpp")).write_bytes(b"not executable")
        self.results = self.root / "results"
        self.results.mkdir()
        self.arena = self.results / "arena_summary.json"
        self.algo = self.results / "summary.json"
        for path in (self.arena, self.algo):
            path.write_bytes(OFFICIAL)

    def run_cli(self, *args, rc=0):
        names = [ARENA, ALGO]
        extensions = {ARENA: ".zip", ALGO: ".cpp"}
        roster = types.SimpleNamespace(
            ORGANIZER_ROOT=self.root,
            algorithm_problems=lambda _: [ALGO],
            arena_problems=lambda _: {ARENA},
            load_roster=lambda: None,
            problem_ext_map=lambda _: extensions,
            problems_by_category=lambda category, _: (ARENA,) if category == "strategy" else (ALGO,),
            provisional_problems=lambda _: set(),
            scored_problems=lambda _: [ALGO],
            selected_problems=lambda _: names,
        )
        with patch.dict(sys.modules, {"roster": roster}):
            scope = {"__name__": "score_all_test"}
            exec(SOURCE_CODE, scope)
        scope["clear_problem_submissions"] = lambda _: None
        scope["dispatch_submissions"] = lambda source, model, problems: {
            p: source / (p + extensions[p]) for p in problems
        }
        scope["extract_problem_metric"] = lambda *a, **kw: {"status": "OK", "score": 9}

        def mock_scoring(command, **kwargs):
            assert command[-2] == "--out"
            if not rc:
                pathlib.Path(command[-1]).write_text("{}", encoding="utf-8")
            return rc

        with patch("subprocess.call", side_effect=mock_scoring), patch.object(
            sys, "argv", ["score_all.py", str(self.src), "--name", "new", *args]
        ):
            try:
                scope["main"]()
            except SystemExit as exc:
                return exc.code
        return 0

    def read(self, name):
        return json.loads((self.results / name).read_text(encoding="utf-8"))

    def test_failed_arena_preserves_official(self):
        self.assertEqual(self.run_cli("--track", "arena", rc=3), 1)
        self.assertEqual(self.arena.read_bytes(), OFFICIAL)
        self.assertFalse(self.read("failed_arena_summary.json")["official"])

    def test_failed_arena_out_alias_preserves_official(self):
        # A directory alias has the same resolved path as the canonical output.
        alias = self.root / "alias"
        try:
            alias.symlink_to(self.results, target_is_directory=True)
        except (OSError, NotImplementedError) as exc:
            self.skipTest(f"Directory symlinks unavailable: {exc}")
        self.assertEqual(self.run_cli("--track", "arena", "--out", str(alias / self.arena.name), rc=3), 1)
        self.assertEqual(self.arena.read_bytes(), OFFICIAL)
        self.assertFalse(self.read("failed_arena_summary.json")["official"])

    def test_practice_arena_cannot_write_standing(self):
        self.assertEqual(self.run_cli("--track", "arena", "--rift-ticks", "200", "--out", str(self.arena)), 2)
        self.assertEqual(self.arena.read_bytes(), OFFICIAL)

    def test_non_arena_cannot_write_arena_standing(self):
        self.assertEqual(self.run_cli("--out", str(self.arena)), 2)
        self.assertEqual(self.arena.read_bytes(), OFFICIAL)

    def test_good_arena_writes_official(self):
        self.assertEqual(self.run_cli("--track", "arena"), 0)
        self.assertTrue(self.read("arena_summary.json")["official"])
        self.assertEqual(self.read("arena_summary.json")["model"], "new")
        self.assertEqual(self.algo.read_bytes(), OFFICIAL)

    def test_practice_arena_keeps_default_practice_output(self):
        self.assertEqual(self.run_cli("--track", "arena", "--rift-ticks", "200"), 0)
        self.assertFalse(self.read("practice_arena_summary.json")["official"])
        self.assertEqual(self.arena.read_bytes(), OFFICIAL)

    def test_failed_algorithm_unchanged(self):
        self.assertEqual(self.run_cli(rc=3), 1)
        self.assertFalse(self.read("failed_summary.json")["official"])
        self.assertEqual(self.algo.read_bytes(), OFFICIAL)

    def test_explicit_alternate_failure_output_unchanged(self):
        output = self.results / "scratch.json"
        self.assertEqual(self.run_cli("--track", "arena", "--out", str(output), rc=3), 1)
        self.assertFalse(self.read("scratch.json")["official"])
        self.assertEqual(self.arena.read_bytes(), OFFICIAL)


if __name__ == "__main__":
    unittest.main()
