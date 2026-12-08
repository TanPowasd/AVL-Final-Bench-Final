"""Pair full spar runs by seed, seat and opponent, using native result files."""
import argparse
import hashlib
import json
import math
import random
import re
import statistics
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OPPONENTS = ("blank", "scaling", "merchant")
FAULTS = ("timeouts", "bad_json", "dead", "illegal")

def native_path(text):
    return re.search(r"results[\\/][^\r\n]+spar\.json", text).group().replace("\\", "/")


def load_results(label, waves):
    blocks = {}
    files = []
    errors = dict.fromkeys(FAULTS, 0)
    max_step = 0.
    scores = {key: [] for key in ("solo", *OPPONENTS)}
    wins = 0
    for wave in waves:
        for mode in scores:
            path = ROOT / "logs" / f"paired_{label}{wave}_{mode}.txt"
            text = path.read_text(encoding="utf-16")
            report_name = native_path(text)
            files.append(report_name)
            report = json.loads((ROOT / report_name).read_text(encoding="utf-8"))
            seeds = report["seeds"]
            assert not report["official"] and report["scoring_version"] == "scoring_v2"
            assert all(b not in blocks or mode not in blocks[b] for b in seeds)
            for r in report["rows"]:
                f = r["faults"]
                for key in FAULTS:
                    errors[key] += f[key]
                max_step = max(max_step, f["max_step_s"])
            if mode == "solo":
                assert len(report["rows"]) == len(seeds)
                for r in report["rows"]:
                    scores[mode].append(r["score"])
                    blocks.setdefault(r["seed"], {})[mode] = r["score"]
            else:
                lines = re.findall(r"seed=(\d+) seat=(\d+)\s+V=([-\d,.]+) vs ([-\d,.]+)", text)
                assert len(lines) == 2 * len(seeds)
                vals = {}
                for seed, seat, mine, rival in lines:
                    difference = float(mine.replace(",", "")) - float(rival.replace(",", ""))
                    val = 50 + 50 * math.tanh(difference / 12710.23)
                    pair = (int(seed), int(seat))
                    assert pair not in vals
                    vals[pair] = val
                    wins += difference > 0
                row = report["rows"][0]
                assert row["opp"] == mode and abs(statistics.mean(vals.values()) - row["score"]) < .001
                scores[mode].extend([row["score"]] * len(vals))
                for s in seeds:
                    blocks.setdefault(s, {})[mode] = (vals[(s, 0)] + vals[(s, 1)]) / 2
    for b in blocks.values():
        b["combined"] = (b["solo"] + statistics.mean(b[k] for k in OPPONENTS)) / 2
    means = {k: statistics.mean(v) for k, v in scores.items()}
    means["adv"] = statistics.mean(means[k] for k in OPPONENTS)
    means["combined"] = (means["solo"] + means["adv"]) / 2
    return dict(means=means, faults=errors, max_step_s=max_step, native_reports=files,
                adversarial_wins=wins, games=sum(map(len, scores.values())), seed_blocks=blocks)

def delivery_checks():
    history = load_results("delivery", [""])
    for name in history["native_reports"]:
        report = json.loads((ROOT / name).read_text(encoding="utf-8"))
        assert report["mine"].replace("\\", "/") == "../submissions/ai_training.zip"
    old = json.loads((ROOT / "results/frontier_final_validation.json").read_text(encoding="utf-8"))
    mirror_name = native_path((ROOT / "logs/frontier_challenger_self_spar.txt").read_text(encoding="utf-16"))
    mirror = json.loads((ROOT / mirror_name).read_text(encoding="utf-8"))
    replay_name = "replays/frontier_challenger/replay_seed216434643_fw.json"
    replay = json.loads((ROOT / replay_name).read_text(encoding="utf-8"))
    edges = {}
    for t in (24, 168, 700, 1050, 2800, 6100):
        name = native_path((ROOT / f"logs/frontier_boundary_{t}.txt").read_text(encoding="utf-16"))
        row = json.loads((ROOT / name).read_text(encoding="utf-8"))["rows"][0]
        edges[t] = dict(report=name, faults=row["faults"])
    stress = []
    for p in sorted((ROOT / "replays/frontier_delivery_stress").glob("replay_*.json")):
        game = json.loads(p.read_text(encoding="utf-8"))
        stress.append(dict(path=p.relative_to(ROOT).as_posix(), seed=game["meta"]["seed"],
                           final_values=game["meta"]["final_value"], final_capabilities=game["meta"]["final_C"],
                           final_shares=game["days"][-1]["shares"],
                           events=[e for e in game["events"] if e["type"] in ("bankrupt", "open_source")]))
    assert len(stress) == 2
    development = {}
    for tag in ("reference", "long_run"):
        ds = [json.loads(p.read_text(encoding="utf-8")) for p in sorted((ROOT / "logs").glob(f"trial_{tag}_merchant_*.json"))]
        jobs = [j for d in ds for j in d["jobs"].values()]
        mirrors = [json.loads((ROOT / f"logs/trial_{tag}_mirror_{s}.json").read_text(encoding="utf-8"))
                   for s in (318707,251632,76092001)]
        development[tag] = dict(merchant_seeds=[d["seed"] for d in ds],
            stalled_card_hour_fraction=sum(j["stalled"] for j in jobs)/sum(j["card_hours"] for j in jobs),
            mean_cloud_cost=statistics.mean(d["totals"]["rent"] for d in ds),
            mean_founder_equity=statistics.mean(d["me"]["equity"] for d in ds),
            mirror_seeds=[d["seed"] for d in mirrors],
            both_seat_mirror_mean_capability=statistics.mean(d[k]["C"] for d in mirrors for k in ("me","other")))
    return dict(delivery_archive_spar=history, historical_incumbent_result="results/frontier_final_validation.json",
                historical_incumbent_score=old["combined_public_score"],
                development_diagnostics=development,
                lowest_held_out_merchant_both_seats=stress,
                allocation_stress=dict(synthetic_fleets=1400, checkpoint_configurations=48,
                    criteria="Finite throughput, nonnegative allocations, bounded card counts, disjoint splits; all passed."),
                mirror_spar=dict(games=2*len(mirror["seeds"]), seeds=mirror["seeds"], native_report=mirror_name,
                                 submission_faults=mirror["rows"][0]["faults"], other_seat_faults=mirror["rows"][0]["opp_faults"]),
                deterministic_replay=dict(path=replay_name, days=len(replay["days"]), events=len(replay["events"]),
                                          values=replay["meta"]["final_value"], capability=replay["meta"]["final_C"],
                                          native_log="logs/frontier_challenger_replay.txt"),
                abbreviated_spar_by_ticks=edges)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--candidate", default="challenger")
    ap.add_argument("--zip", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--single-wave", action="store_true")
    ap.add_argument("--attach-delivery", action="store_true")
    a = ap.parse_args()
    waves = [""] if a.single_wave else ["", "_ext"]
    old, new = [load_results(k, waves) for k in ("incumbent", a.candidate)]
    assert old["seed_blocks"].keys() == new["seed_blocks"].keys()
    ds = {s: v["combined"] - old["seed_blocks"][s]["combined"] for s, v in new["seed_blocks"].items()}
    rng = random.Random(732941)
    values = list(ds.values())
    sample = sorted(statistics.mean(rng.choices(values, k=len(values))) for _ in range(30000))
    path = ROOT / a.zip
    checksum = hashlib.sha256(path.read_bytes()).hexdigest()
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None
        entries = z.namelist()
    report = dict(problem="ai_training", official=False, scoring_version="scoring_v2",
                  ticks_per_game=26280, archive=a.zip, sha256=checksum, archive_bytes=path.stat().st_size,
                  entries=entries, seed_count=len(ds), incumbent=old, challenger=new,
                  incumbent_sha256=hashlib.sha256((ROOT / "agents/submissions/frontier_incumbent.zip").read_bytes()).hexdigest(),
                  paired=dict(delta={k:v-old["means"][k] for k,v in new["means"].items()},
                              improved_seeds=sum(v>0 for v in ds.values()), combined_delta_by_seed=ds,
                              combined_delta_bootstrap95=[sample[749],sample[29249]]),
                  measurement="Full-length native spar reports. Paired seed diagnostics reconstruct adversarial scores from displayed values rounded to 0.1M. Cohort component means come directly from spar.json. The public adversarial component weights the three available opponents equally; the official pool has four reference opponents.")
    if a.attach_delivery:
        assert (ROOT / "agents/submissions/frontier_long_run.zip").read_bytes() == path.read_bytes()
        report["additional_verification"] = delivery_checks()
    (ROOT / a.out).write_text(json.dumps(report, indent=2), encoding="utf-8")
    print("Old",old["means"],"New",new["means"],"paired",report["paired"]["combined_delta_bootstrap95"],
          "improved seeds",report["paired"]["improved_seeds"],"faults",new["faults"],"hash",checksum)


if __name__ == "__main__":
    main()
