"""Search request schedules against the public uniform eviction rule."""
import random
from math import sqrt
from statistics import mean
from cache_strategy_trials import belady_misses


def score(c, k, n, seed, scale, head, tail, gap):
    rng = random.Random(seed)
    cache = list(range(c))
    trace = cache[:]
    misses = c
    active = cache[:]
    cold = list(range(c, k))
    pointer = 0
    index = 0
    steps = 10000
    hits = 0
    recent = []
    interval = n / c * scale
    batch = max(1, round(c * sqrt(c / (2 * n)) * head))
    burst_index = 0
    last_miss = 0
    for t in range(c, n):
        duration = n - t
        done = duration < tail * c * sqrt(n / c)
        need = (steps >= interval or hits >= c - 1 or batch > 0)
        if gap and len(recent) >= c:
            need = hits >= c - 1 or batch > 0 or (
                steps >= max(2, interval * 0.25) and
                last_miss - recent[-c] < max(1, gap * c * sqrt(2 * c / n)))
        if need and (not done or hits >= c - 1 and duration > 2 * c):
            p = (index - 1 - burst_index) % c
            active[p], cold[pointer] = cold[pointer], active[p]
            pointer = (pointer + 1) % len(cold)
            key = active[p]
            steps, hits = 0, 0
            if batch:
                batch -= 1
                burst_index += 1
            else:
                burst_index = 0
        else:
            key = active[index]
            index = (index + 1) % c
            steps += 1
            burst_index = 0
        if key not in cache:
            misses += 1
            last_miss += 1
            hits = 0
            cache[rng.randrange(c)] = key
        else:
            hits += 1
        recent.append(last_miss)
        trace.append(key)
    return 100 * (1 - belady_misses(trace, c) / misses)


if __name__ == "__main__":
    configs = [(8, 64, 3000), (32, 256, 5000), (64, 4096, 5000)]
    for scale, head, tail, gap in [(1, 0, 0, 0), (1, 1, 0, 0), (1, 1, 0.7, 0),
                                   (1, 2, 0.7, 0), (1.4, 1, 0.7, 0),
                                   (0.85, 1, 0.7, 0), (1, 1, 0.7, 0.7),
                                   (1, 1, 0.7, 1), (1, 1, 0.7, 1.4)]:
        print((scale, head, tail, gap), [
            round(mean(score(*cfg, s, scale, head, tail, gap)
                       for s in range(1431, 1491)), 3) for cfg in configs], flush=True)
