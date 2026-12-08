"""Paired full-limit rule families, scored by the real judge. No suite is read by a solver."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import argparse
import hashlib
import json
import math
import random
import sys

root = Path.cwd()
sys.path.insert(0, str(root / "engine"))
import common
import runner


def tree(leaves, rnd):
    if len(leaves) == 1:
        return str(leaves[0])
    i = rnd.randrange(1, len(leaves))
    return f"({tree(leaves[:i], rnd)} {tree(leaves[i:], rnd)})"


def make_suite(seed, all_budgets):
    rnd = random.Random(seed)
    cases = []
    for family in range(8):
        arity = [3, 4, 3, 2, 4, 3, 2, 3][family]
        a = list(map(str, range(arity)))
        rnd.shuffle(a)
        x, y, z = a[0], a[1], a[-1]
        arity2 = [2, 3, 3, 3, 2, 2, 4, 3][family]
        other = list(map(str, range(arity2)))
        rnd.shuffle(other)
        u, v = other[:2]
        if family == 0:
            left, right = f"(({x} {z}) ({z} {y}))", u
        elif family == 1:
            left, right = f"(({x} {z}) (({y} {a[2]}) {z}))", f"({u} {v})"
        elif family == 2:
            left, right = f"(({x} ({z} {y})) ({y} {z}))", f"({u} {v})"
        elif family == 3:
            left, right = f"({x} ({x} {y}))", f"({u} {v})"
        elif family == 4:
            left, right = f"(({x} ({y} {z})) ({a[2]} (K {z})))", u
        elif family == 5:
            left, right = f"(({x} {z}) ((K {y}) {z}))", f"({u} {u})"
        elif family == 6:
            left, right = f"(({x} {y}) {y})", f"(({u} {other[3]}) ({v} {other[3]}))"
        else:
            left, right = f"(({x} (K {z})) ({y} {z}))", f"({u} {v})"
        mandatory = tree(rnd.choices(["S","K"],k=3+family%4),rnd) if family%3 else "-"
        budgets = (14,18,21,24) if all_budgets else [(14,21),(18,24)][family%2]
        for n in budgets:
            c = dict(name=f"R{seed}_{family}_{n}", family=f"rule{family}", N=n,
                     a_S=arity, rhs_S=left, a_K=arity2, rhs_K=right, req=mandatory,
                     max_nodes=1000000, time_limit_ms=5000, l_ref=40.)
            cases.append(runner.apply_sk_flip(c, bool(rnd.getrandbits(1))))
    return cases


def main():
    p=argparse.ArgumentParser()
    p.add_argument("source")
    p.add_argument("label")
    p.add_argument("--workers",type=int,default=3)
    p.add_argument("--sets",nargs="+",default=["development","holdout"])
    args=p.parse_args()
    src=Path(args.source).resolve()
    build=root/"logs"/("round2_build_"+args.label)
    build.mkdir(exist_ok=True)
    comp=runner.compile_submission(str(src),str(build))
    if not comp.ok:
        raise RuntimeError(comp.log)
    judge=common.ensure_judge_binary(root)
    for kind in args.sets:
        cases=make_suite(160481 if kind=="development" else 993707,kind=="holdout")
        dest=root/"results"/("round2_"+args.label+"_"+kind+".json")
        rows=runner.evaluate_cases_parallel(judge,comp.exe_path,cases,workers=args.workers)
        report={"sha256":hashlib.sha256(src.read_bytes()).hexdigest(),"suite":kind,
                "inputs":cases, "cases":rows}
        dest.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding="utf-8")
        base_path=root/"results"/("round2_reference_"+kind+".json")
        base=json.loads(base_path.read_text(encoding="utf-8"))["cases"]
        scores=[]
        moves=[]
        for x,y in zip(base,rows):
            assert x["name"]==y["name"]
            if x["log2_steps"]==y["log2_steps"]==0:
                scores.append(50.)
            else:
                scores.append(runner.compute_norm_score(y["log2_steps"],max(.01,x["log2_steps"])))
            moves.append(y["log2_steps"]-x["log2_steps"])
        print(kind, f"{sum(x['verdict']=='AC' for x in rows)}/{len(rows)} AC",
              "paired score",round(sum(scores)/len(scores),3),
              "wins/ties/losses",sum(m>1e-4 for m in moves),sum(abs(m)<=1e-4 for m in moves),
              sum(m < -1e-4 for m in moves),flush=True)

if __name__=="__main__":
    main()
