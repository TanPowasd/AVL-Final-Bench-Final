import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import score_all


class TestReportPublication(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        problem = self.root / "fmm_q"
        self.summary = self.root / "results/summary.json"
        self.leaderboard = problem / "results/leaderboard.json"
        profile = problem / "config/scoring_v2.json"
        source = problem / "agents/submissions/alice.cpp"
        for path in (self.summary, self.leaderboard, profile, source):
            path.parent.mkdir(parents=True)
        self.summary.write_text("previous summary", encoding="utf-8")
        self.leaderboard.write_text("previous leaderboard", encoding="utf-8")
        profile.write_text('{"profile_revision": "fixture"}', encoding="utf-8")
        source.write_text("// fixture", encoding="utf-8")
        self.row = {"submission": "alice", "submission_sha256": score_all._digest(source),
                    "status": "AC", "score": 75.0}
        self.report = {"official": True, "scoring_version": "fmm_q_v2", "profile_revision": "fixture",
                       "profile_sha256": score_all._digest(profile), "leaderboard": [self.row]}

    def run_report(self):
        def score(command, **_):
            out = Path(command[command.index("--out") + 1])
            out.write_text(json.dumps(self.report), encoding="utf-8")
            return 0

        argv = ["score_all.py", "--score-existing", "--name", "alice", "--problems", "fmm_q"]
        with (patch.object(score_all, "ORGANIZER_ROOT", self.root), patch.object(sys, "argv", argv),
              patch.object(subprocess, "call", score)):
            score_all.main()

    def test_invalid_auxiliary_metrics_preserve_last_good_results(self):
        failed_path = self.summary.with_name("failed_summary.json")
        for field, value in (("regime_scores", {"R1": float("nan")}),
                             ("regime_scores", {"R1": "\ud800"}),
                             ("max_speedup_passed", "Infinity"),
                             ("pass_count", float("inf"))):
            with self.subTest(field=field, value=value), patch.dict(self.row, {field: value}):
                failed_path.unlink(missing_ok=True)
                with self.assertRaises(SystemExit) as error:
                    self.run_report()
                self.assertEqual(error.exception.code, 1)
                self.assertEqual(self.summary.read_text(encoding="utf-8"), "previous summary")
                self.assertEqual(self.leaderboard.read_text(encoding="utf-8"), "previous leaderboard")
                failed = json.loads(failed_path.read_text(encoding="utf-8"))
                self.assertFalse(failed["official"])
                self.assertEqual(failed["problems"]["fmm_q"]["status"], "invalid_result")
                self.assertEqual(failed["total_score"], 0.0)

    def test_finite_metrics_publish_normally(self):
        self.row["regime_scores"] = {"R1": 80.0}
        self.run_report()
        self.assertEqual(json.loads(self.leaderboard.read_text(encoding="utf-8")), self.report)
        summary = json.loads(self.summary.read_text(encoding="utf-8"))
        self.assertTrue(summary["official"])
        self.assertEqual(summary["problems"]["fmm_q"]["regime_scores"], {"R1": 80.0})
        self.assertEqual(summary["total_score"], round(75.0 / len(score_all.SCORED_PROBLEMS), 2))
