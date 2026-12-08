"""Independent full-board oracle and generated workloads. Run from minimum_effort."""
import argparse
import bisect
import functools
import itertools
import json
import os
from pathlib import Path
import random
import subprocess
import time

LIMIT = 10**9
MOD = LIMIT + 7
LOG = Path("logs")
EXE = LOG / "solver.exe"


def encode(ranks, hist, schedule=None):
    out = [f"{len(ranks)} {len(hist)} {int(schedule is not None)}", " ".join(map(str, ranks))]
    out += [f"{u+1} {-m} {t}" for m, t, u in hist]
    if schedule is not None:
        out += [str(len(schedule))] + [f"{u+1} {p+1}" for u, p in schedule]
    return "\n".join(out) + "\n"


def unmet(board, ranks):
    first = {}
    for k, row in enumerate(board):
        first.setdefault(row[2], k)
    return [(u, first[u]) for u in range(len(ranks)) if first[u] >= ranks[u]]


def cost(a, b):
    return 1 << (abs(a[0] - b[0]) + abs(a[1] - b[1]))


def enumerate_answers(ranks, hist, horizon, vary_times):
    """Enumerate every useful score and all chronological choices for this tiny domain."""
    board = sorted(hist)
    lowest = -board[-1][0]
    T = max(r[1] for r in hist)
    ans = {}
    trail = []
    def visit(board, previous, paid):
        bad = unmet(board, ranks)
        if not bad:
            shape = tuple((row[2], board.index(row)) for row in trail)
            ans[shape] = min(ans.get(shape, paid), paid)
            return
        if len(bad) > LIMIT - previous: return
        for u, index in bad:
            after = paid + cost(board[index], board[ranks[u]-1])
            times = range(previous+1, LIMIT - len(bad) + 2) if vary_times else (previous+1,)
            for t in times:
                for m in range(lowest, LIMIT+1):
                    row = (-m, t, u)
                    trail.append(row)
                    insert = bisect.bisect(board, row)
                    visit(board[:insert] + [row] + board[insert:], t, after)
                    trail.pop()
    visit(board, T, 0)
    return ans


def execute(case, expect=None, tag="case", timeout=15):
    t = time.perf_counter()
    try:
        ans = subprocess.run([str(EXE)], input=case.encode(), stdout=subprocess.PIPE,
                             stderr=subprocess.PIPE, timeout=timeout, check=True)
        value = int(ans.stdout)
        if expect is not None and value != expect % MOD:
            raise ValueError(f"expected {expect % MOD}, got {value}")
    except BaseException:
        (LOG / f"{tag}.in").write_text(case, encoding="ascii")
        if expect is not None:
            (LOG / f"{tag}.out").write_text(str(expect % MOD) + "\n", encoding="ascii")
        raise
    return (time.perf_counter()-t)*1000, value


def differential(seed, count):
    rng = random.Random(seed)
    general = fixed = deep = zero = 0
    worst = 0
    while general < count:
        n = rng.randint(2, 5)
        M = rng.randint(n, min(9, n*2))
        H = rng.choices([1,2,3,4,5], [2,5,6,4,1])[0]
        width = rng.randint(2, 6) if H < 5 else 3
        T = LIMIT-H
        pairs = rng.sample(list(itertools.product(range(LIMIT-width,LIMIT+rng.choice([0,1])),
                                                  range(T-7, T+1))), M)
        if all(t != T for _,t in pairs): continue
        owners = list(range(n)) + rng.choices(range(n), k=M-n)
        rng.shuffle(owners)
        hist = [(-m,t,u) for (m,t),u in zip(pairs,owners)]
        board = sorted(hist)
        first = [next(k+1 for k, row in enumerate(board) if row[2]==u) for u in range(n)]
        ranks = [max(1,min(M,r + rng.randint(-2,3))) for r in first]
        if all(r <= t for r,t in zip(first,ranks)) and zero > count//15: continue
        answers = enumerate_answers(ranks, hist, H, H <= 4)
        if not answers: continue
        rng.shuffle(hist)
        ms, _ = execute(encode(ranks,hist), min(answers.values()), f"general_{seed}_{general}")
        worst = max(worst,ms)
        zero += () in answers
        general += 1
        shapes = list(answers)
        # Include a long trace and a shape chosen without looking at its cost.
        for shape in set((max(shapes, key=len), rng.choice(shapes))):
            execute(encode(ranks,hist,shape), answers[shape], f"fixed_{seed}_{fixed}")
            fixed += 1
            deep += len(shape)>=4
    print(json.dumps(dict(seed=seed,general=general,fixed=fixed,longer_shapes=deep,zero=zero,
                          max_general_wall_ms=round(worst,1))),flush=True)


def stress(seed):
    rng = random.Random(seed)
    for kind in ("spread","dense","ties","loose","chain","spare","band","large"):
        for trial in range(3):
            K = 10
            n = 1024 if kind=="large" else (20 if kind in ("band","spare") else 12)
            m = 30000 if kind=="large" else (90 if kind in ("band","spare") else n*2)
            # Owners start with distinct best positions and all are rescuable
            # by filling the top ten slots in a suitable order.
            scores = [LIMIT-100-i*(10000 if kind in ("spread","band") else 1) for i in range(m)]
            if kind=="ties": scores = [LIMIT-20-i//3 for i in range(m)]
            top = LIMIT-K
            hist = [(-s,top-(i if kind=="ties" else rng.randint(0,60)),i % n)
                    for i,s in enumerate(scores)]
            hist[0] = (hist[0][0],top,0)
            b = sorted(hist)
            ranks = [m] * n
            howmany = (5 if kind in ("spare","band") else
                       8 if kind=="loose" else 10)
            chosen = list(range(n-howmany,n))
            if kind=="chain": chosen = list(range(1, howmany+1))
            for k,u in enumerate(chosen):
                ranks[u] = (k+1 if kind in ("spread","band","chain") else howmany)
            rng.shuffle(hist)
            case = encode(ranks,hist)
            name = f"stress_{kind}_{seed}_{trial}"
            (LOG / f"{name}.in").write_text(case,encoding="ascii")
            try:
                elapsed, val = execute(case,tag=name,timeout=3.5)
                print(name, round(elapsed,1), val, flush=True)
            except subprocess.TimeoutExpired:
                print(name, "TIMEOUT",flush=True)


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("--seed", type=int, default=11)
    p.add_argument("--count", type=int, default=200)
    p.add_argument("--stress", action="store_true")
    args = p.parse_args()
    if args.stress: stress(args.seed)
    else: differential(args.seed,args.count)
