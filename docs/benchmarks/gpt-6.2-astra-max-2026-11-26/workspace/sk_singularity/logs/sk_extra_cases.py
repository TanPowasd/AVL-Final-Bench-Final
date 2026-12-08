"""Generate independent closed rules and check solver outputs with the public judge."""
from pathlib import Path
import json
import random
import sys

root = Path.cwd()
sys.path.insert(0, str(root / "engine"))
import common
import runner


def tree(rng, labels):
    if len(labels) == 1:
        return str(labels[0])
    k = rng.randrange(1, len(labels))
    return f"({tree(rng, labels[:k])} {tree(rng, labels[k:])})"


def make(seed, index):
    rng = random.Random(seed)
    a = rng.randint(2, 4)
    b = rng.randint(1, 4)
    labels = list(range(a)) + [rng.randrange(a)]
    if index % 3 == 0:
        labels.append(rng.choice(["S", "K"]))
    rng.shuffle(labels)
    other = list(range(b))
    rng.shuffle(other)
    other = other[:1 + index % min(b, 3)]
    if index % 4 == 1:
        other.append(rng.randrange(b))
    req_size = 1 + (index * 3) % 7
    req = tree(rng, rng.choices(["S", "K"], k=req_size)) if index % 4 != 0 else "-"
    return dict(name=f"generated_{seed}", family="generated", N=(14,18,21,24)[index % 4],
                a_S=a, a_K=b, rhs_S=tree(rng, labels), rhs_K=tree(rng, other),
                req=req, time_limit_ms=1500, max_nodes=(1000000,16000,1400,1000000)[index%4], l_ref=20)


cases = [make(103 + 307*i, i) for i in range(12)]
cases.extend([
    dict(name="unary_identity",family="edge",N=24,a_S=1,a_K=1,rhs_S="0",rhs_K="0",
         req="((S K) (K S))",time_limit_ms=650,max_nodes=100,l_ref=4),
    dict(name="discard_loop",family="edge",N=14,a_S=1,a_K=2,rhs_S="(S 0)",rhs_K="0",
         req="(S S)",time_limit_ms=750,max_nodes=100,l_ref=4),
    dict(name="whole_required",family="edge",N=8,a_S=3,a_K=2,rhs_S="((0 2) (1 2))",rhs_K="0",
         req="(((K (S S)) (S K)) ((K S) K))",time_limit_ms=350,max_nodes=100,l_ref=4),
    dict(name="tiny_node_budget",family="edge",N=18,a_S=3,a_K=2,rhs_S="((0 1) (0 2))",
         rhs_K="1",req="(S K)",time_limit_ms=600,max_nodes=16,l_ref=4),
])
paired = []
for c in cases:
    paired.append(c)
    f = runner.apply_sk_flip(c, True)
    f["name"] += "_flip"
    paired.append(f)
judge = common.ensure_judge_binary(root)
build = root / "logs" / "extra_build"
build.mkdir(exist_ok=True)
comp = runner.compile_submission(str(root.parent / "submissions/sk_singularity.cpp"), str(build))
if not comp.ok:
    raise RuntimeError(comp.log)
rows = runner.evaluate_cases_parallel(judge, comp.exe_path, paired, workers=3)
report = {"cases":rows, "wrong":[], "n":len(rows)}
for row in rows:
    if row["verdict"] != "AC" or (row["name"].startswith("unary_identity") and row["exact_steps"] != 23):
        report["wrong"].append((row["name"],row["verdict"],row["exact_steps"]))
path = root / "results" / "sk_generated.json"
path.write_text(json.dumps(report, ensure_ascii=False, indent=2),encoding="utf-8")
print(f"{len(rows)-len(report['wrong'])}/{len(rows)} checks passed",report["wrong"])
print("max CPU ms",max(x["cpu_ms"] for x in rows),"max memory MiB",max(x["mem_mb"] for x in rows))
raise SystemExit(bool(report["wrong"]))
