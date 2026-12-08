"""Explore online optimal-prefix accounting in local attack simulations."""
from bisect import bisect_right
from random import Random
from math import sqrt
from statistics import mean
import sys

from cache_strategy_trials import belady_misses


def trial(c, k, n, seed, threshold, choice):
    rng = Random(seed)
    size = min(k, 2 * c + 2)
    cache = list(range(c))
    ages = list(range(c)) + [-1] * (size - c)
    confirmed = list(range(1, c + 1)) + [-20000] * (size - c)
    order = dict.fromkeys(range(c))
    lanes = [-2] * (c - 1)
    trace = list(range(c))
    opt = misses = c
    target = max(1, round(threshold * c * sqrt(2 * c / n)))
    for t in range(c, n):
        elig = lanes[0] - 1
        base = max(elig, 0)
        candidates = [q for q in order if ages[q] >= base]
        best = candidates[0]
        diff = misses - confirmed[best]
        if diff < target:
            key = min(range(size), key=ages.__getitem__)
        elif choice == 0:
            key = best
        elif choice == 1:
            key = next(q for q in reversed(candidates) if misses - confirmed[q] >= target)
        elif choice == 2:
            key = next(q for q in reversed(candidates) if misses - confirmed[q] >= max(target, diff * 0.7))
        elif choice == 3:
            key = max(candidates, key=lambda q: (misses - confirmed[q]) * (
                1.0 + 0.7 * bisect_right(lanes, ages[q] + 1) / c))
        else:
            key = next(q for q in reversed(candidates) if confirmed[q] == confirmed[best])
        prev = ages[key]
        if prev != t - 1:
            i = bisect_right(lanes, prev + 1) - 1 if prev >= 0 else -1
            if i < 0:
                opt += 1
            else:
                lanes.pop(i)
                lanes.append(t)
        if key not in cache:
            misses += 1
            cache[rng.randrange(c)] = key
        confirmed[key] = misses
        ages[key] = t
        order.pop(key, None)
        order[key] = None
        trace.append(key)
    assert belady_misses(trace, c) == opt
    return 100 * (1 - opt / misses)


if __name__ == "__main__":
    samples = int(sys.argv[1]) if len(sys.argv) > 1 else 6
    for choice in [0, 1, 2, 4]:
        for threshold in [0.1, 0.4, 0.75, 1.0]:
            print(choice, threshold, [round(mean(trial(c, k, n, s, threshold, choice)
                       for s in range(277, 277 + samples)), 2)
                       for c, k, n in [(8, 64, 3000), (32, 256, 5000), (64, 4096, 5000)]],
                  flush=True)
