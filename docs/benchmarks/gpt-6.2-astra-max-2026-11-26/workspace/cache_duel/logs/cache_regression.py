"""Sanity checks and in-process, full-length local regressions for Cache Duel."""
import argparse
from collections import Counter
from random import Random
from statistics import mean
from time import perf_counter

from cache_strategy_trials import Attacker, Defender, belady_misses, role_seed


CONFIGS = [(8, 64, 3000), (32, 256, 5000), (64, 4096, 5000)]


def play(c, k, n, seed, kind):
    att = Attacker(c, k, n, role_seed(seed, "attacker"))
    dfd = Defender(c, k, n, role_seed(seed, "defender"))
    rng = Random(seed)
    seq = rng.sample(range(k), min(k, c + 1))
    other = rng.sample(range(k), min(k, c + 3))
    pattern = [rng.choice(seq) for _ in range(c * 3 + 5)]
    pattern += seq
    cache, trace = set(), []
    hit = None
    misses = 0
    modes = Counter()
    start = perf_counter()
    for t in range(n):
        if kind == "self":
            key = att.request(t, hit)
        elif kind == "motif":
            key = pattern[t % len(pattern)]
        elif kind == "shift":
            block = t // (3 * c)
            active = seq if block % 2 == 0 else other
            key = active[t % len(active)]
        elif kind == "insert":
            key = rng.randrange(k) if t % (c + 7) == 1 else seq[t % len(seq)]
        elif kind == "permutation":
            if t % len(seq) == 0:
                rng.shuffle(seq)
            key = seq[t % len(seq)]
        elif kind == "uniform":
            key = rng.randrange(k)
        else:
            raise ValueError(kind)
        assert type(key) is int and 0 <= key < k
        hit = key in cache
        full_miss = not hit and len(cache) >= c
        victim = dfd.step(t, key, hit, full_miss)
        if full_miss:
            assert type(victim) is int and victim in cache
            cache.remove(victim)
        else:
            assert victim is None
        cache.add(key)
        assert cache == dfd.cache
        trace.append(key)
        misses += not hit
        modes[(att.mode if kind == "self" else dfd.leader)] += 1
    dt = perf_counter() - start
    opt = belady_misses(trace, c)
    return 100 * opt / misses, dt, modes


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("kinds", nargs="+")
    ap.add_argument("--samples", type=int, default=5)
    ap.add_argument("--start", type=int, default=52)
    ap.add_argument("--edges", action="store_true")
    args = ap.parse_args()
    configs = CONFIGS if not args.edges else [(1, 2, 1), (1, 2, 120), (2, 3, 300),
                                               (3, 5, 120), (5, 7, 700), (12, 102, 3)]
    for kind in args.kinds:
        for cfg in configs:
            rows = [play(*cfg, s, kind)
                    for s in range(args.start, args.start + args.samples)]
            scores, times, modes = zip(*rows)
            print(kind, cfg[0], "def %.2f max_s %.3f" % (mean(scores), max(times)),
                  sum(modes, Counter()).most_common(), flush=True)
