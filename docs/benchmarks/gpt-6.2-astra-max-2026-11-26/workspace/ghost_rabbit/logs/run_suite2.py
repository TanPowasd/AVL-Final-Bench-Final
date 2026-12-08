import argparse
import json
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "engine"))
import runner

ap = argparse.ArgumentParser()
ap.add_argument("output")
ap.add_argument("solver")
ap.add_argument("judge")
ap.add_argument("modes", nargs="+")
ap.add_argument("--seeds", nargs="+", type=int, required=True)
ap.add_argument("--jobs", type=int, default=1)
args = ap.parse_args()
cases = [dict(name=f"{m}_{s}", strategy=m, seed=s, max_turns=5000) for s in args.seeds for m in args.modes]
def play(case):
    return runner.evaluate_case(str(root/"logs"/args.judge), str(root/"logs"/args.solver), case)
done = []
report=root/"results"/(args.output+".json")
with ThreadPoolExecutor(max_workers=args.jobs) as pool:
    for r in pool.map(play, cases):
        done.append(r)
        print(r["name"], r["verdict"], r["turns"], r["cpu_ms"], flush=True)
        report.write_text(json.dumps(done, indent=2), encoding="utf-8")
