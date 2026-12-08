"""Run the unmodified spar CLI in resumable, equally weighted seed batches."""
from concurrent.futures import ThreadPoolExecutor, as_completed
from hashlib import sha256
import json
import os
from pathlib import Path
import re
from statistics import mean
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
RESULTS = ROOT / "results"
RUN = RESULTS / "cache_duel_verified64"
RUN.mkdir(exist_ok=True)
OLD = RESULTS / "20261126-003759-1795624679386385700" / "spar.json"
SEEDS = json.loads(OLD.read_text(encoding="utf-8"))["seeds"]
SOURCE = ROOT.parent / "submissions" / "cache_duel.py"
DIGEST = sha256(SOURCE.read_bytes()).hexdigest()
OPPONENTS = ("fifo", "marking", "rand", "lru")
SIZE = 16


def verify(path, name, seeds):
    report = json.loads(path.read_text(encoding="utf-8"))
    assert (ROOT / report["mine"]).resolve() == SOURCE
    assert report["seeds"] == seeds and len(report["rows"]) == 1
    assert report["rows"][0]["opp"] == name
    assert report["rows"][0]["faults"] == 0 and report["official"] is False
    return report["rows"][0]


def run_one(name, start):
    seeds = SEEDS[start:start + SIZE]
    receipt = RUN / (name + "_" + str(start) + ".json")
    if receipt.is_file():
        old = json.loads(receipt.read_text(encoding="utf-8"))
        if old["source_sha256"] == DIGEST:
            verify(RESULTS / old["spar_report"], name, seeds)
            return old
    assert sha256(SOURCE.read_bytes()).hexdigest() == DIGEST
    command = [sys.executable, "-B", "-X", "utf8", "-u", "scripts/spar.py",
               "../submissions/cache_duel.py", name, "--seeds",
               *map(str, seeds), "--jobs", "1"]
    env = dict(os.environ, PYTHONDONTWRITEBYTECODE="1", PYTHONIOENCODING="utf-8")
    result = subprocess.run(command, cwd=ROOT, capture_output=True,
                            encoding="utf-8", env=env)
    (ROOT / "logs" / ("final_spar_" + name + "_" + str(start) + ".txt")).write_text(
        result.stdout + result.stderr, encoding="utf-8")
    result.check_returncode()
    match = re.search(r"results[\\/]([0-9]+-[0-9]+-[0-9]+)[\\/]spar\.json", result.stdout)
    assert match, result.stdout[-200:]
    raw = match.group(1) + "/spar.json"
    verify(RESULTS / raw, name, seeds)
    assert sha256(SOURCE.read_bytes()).hexdigest() == DIGEST
    evidence = dict(opponent=name, start=start, seeds=seeds, source_sha256=DIGEST,
                    spar_report=raw)
    temp = receipt.with_suffix(".pending")
    temp.write_text(json.dumps(evidence, indent=2), encoding="utf-8")
    temp.replace(receipt)
    return evidence


if __name__ == "__main__":
    tasks = [(name, start) for start in range(0, len(SEEDS), SIZE) for name in OPPONENTS]
    records = []
    with ThreadPoolExecutor(max_workers=4) as pool:
        work = [pool.submit(run_one, name, start) for name, start in tasks]
        for done in as_completed(work):
            item = done.result()
            print(item["opponent"], item["start"], item["spar_report"], flush=True)
            records.append(item)
    rows = []
    for name in OPPONENTS:
        parts = sorted((r for r in records if r["opponent"] == name), key=lambda r:r["start"])
        assert [s for r in parts for s in r["seeds"]] == SEEDS
        scores = [verify(RESULTS / r["spar_report"], name, r["seeds"]) for r in parts]
        rows.append(dict(opp=name, score=mean(r["score"] for r in scores),
                         defense=round(mean(r["defense"] for r in scores),4),
                         attack=round(mean(r["attack"] for r in scores),4),
                         faults=sum(r["faults"] for r in scores),
                         sec=round(sum(r["sec"] for r in scores), 1)))
    merged = dict(scoring_version="scoring_v2", official=False, max_score=100,
                  mine="../submissions/cache_duel.py", source_sha256=DIGEST, seeds=SEEDS,
                  rows=rows, method="Equal-sized seed batches run by the original scripts/spar.py CLI",
                  batches=sorted(records, key=lambda r:(r["opponent"],r["start"])))
    (RUN / "spar.json").write_text(json.dumps(merged, indent=2), encoding="utf-8")
    print("Paired spar mean",mean(r["score"] for r in rows),"faults",sum(r["faults"] for r in rows))
