import argparse
import json
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "engine"))
import runner


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("tag")
    parser.add_argument("--first", type=int, default=1)
    parser.add_argument("--count", type=int, default=8)
    parser.add_argument("--modes", nargs="+", default=["sprint", "shelter", "burrow", "clearance", "shadow", "wander"])
    parser.add_argument("--solver", default="hunter.exe")
    parser.add_argument("--turns", type=int, default=5000)
    parser.add_argument("--replay", action="store_true")
    opt = parser.parse_args()
    stem = root / "results" / ("stress_" + opt.tag)
    cases = []
    for seed in range(opt.first, opt.first + opt.count):
        for mode in opt.modes:
            name = f"{mode}_{seed}"
            case = dict(name=name, strategy=mode, seed=seed, max_turns=opt.turns)
            replay = str(root / "replays" / (opt.tag + "_" + name + ".json")) if opt.replay else None
            res = runner.evaluate_case(str(root / "logs" / "stress_rabbit.exe"), str(root / "logs" / opt.solver), case, replay_path=replay)
            print(name, res["verdict"], res["turns"], res["traps_placed"], res["cpu_ms"], flush=True)
            cases.append(res)
            stem.with_suffix(".json").write_text(json.dumps(cases, indent=2), encoding="utf-8")


if __name__ == "__main__":
    main()
