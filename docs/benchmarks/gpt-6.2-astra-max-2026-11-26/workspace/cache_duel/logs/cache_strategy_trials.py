"""Local in-process measurements, with the same public paging rules."""
import argparse
from collections import Counter
from pathlib import Path
import random
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "engine"))
sys.path.insert(0, str(root.parent / "submissions"))
from engine import belady_misses, role_seed
from cache_duel import Attacker, Defender


def trial(c, k, n, seed, direction, baseline):
    a_rng = random.Random(role_seed(seed, "attacker"))
    d_rng = random.Random(role_seed(seed, "defender"))
    if direction == "attack":
        bot = Attacker(c, k, n, role_seed(seed, "attacker"))
    else:
        bot = Defender(c, k, n, role_seed(seed, "defender"))
    cache = {}
    marks = set()
    order = list(range(c + 1))
    misses = 0
    hit = None
    trace = []
    cold = c // 2
    modes = Counter()
    for t in range(n):
        if direction == "attack":
            key = bot.request(t, hit)
            modes[bot.mode] += 1
        elif baseline == "lru":
            key = t % (c + 1)
        elif baseline == "fifo":
            if a_rng.random() < 0.8:
                key = a_rng.randrange(max(1, c // 2))
            else:
                cold = c // 2 + (cold - c // 2 + 1) % (k - c // 2)
                key = cold
        elif baseline == "marking":
            if t % len(order) == 0:
                a_rng.shuffle(order)
            key = order[t % len(order)]
        elif baseline == "rand":
            key = a_rng.randrange(min(k, 2 * c))
        else:
            raise ValueError(baseline)
        assert type(key) is int and 0 <= key < k
        hit = key in cache
        full_miss = not hit and len(cache) == c
        if direction == "defend":
            evict = bot.step(t, key, hit, full_miss)
            modes[bot.leader] += 1
        elif full_miss:
            if baseline == "lru" or baseline == "fifo":
                evict = next(iter(cache))
            elif baseline == "rand":
                evict = d_rng.choice(tuple(cache))
            else:
                if len(marks) == c:
                    marks.clear()
                evict = d_rng.choice([x for x in cache if x not in marks])
        if full_miss:
            assert type(evict) is int and evict in cache
            del cache[evict]
        if hit and baseline == "lru":
            del cache[key]
        cache[key] = t
        marks.add(key)
        misses += not hit
        trace.append(key)
    opt = belady_misses(trace, c)
    score = opt / misses
    if direction == "attack":
        score = 1 - score
    return 100 * score, opt, misses, modes


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("direction", choices=("attack", "defend"))
    ap.add_argument("baselines", nargs="+")
    ap.add_argument("--samples", type=int, default=12)
    ap.add_argument("--start", type=int, default=10000)
    ap.add_argument("--csv", default="")
    args = ap.parse_args()
    results = []
    for name in args.baselines:
        for c, k, n in [(8, 64, 3000), (32, 256, 5000), (64, 4096, 5000)]:
            rows = [trial(c, k, n, s, args.direction, name)
                    for s in range(args.start, args.start + args.samples)]
            scores, opts, misses, modes = zip(*rows)
            denom = len(rows)
            result = (name, c, sum(scores) / denom, sum(opts) / denom,
                      sum(misses) / denom, sum(modes, Counter()).most_common())
            results.append(result)
            print("%s C=%d score=%.3f opt=%.1f misses=%.1f %s" % result, flush=True)
    if args.csv:
        import csv
        with (root / "logs" / args.csv).open("w", newline="", encoding="utf-8") as f:
            csv.writer(f).writerows(results)
