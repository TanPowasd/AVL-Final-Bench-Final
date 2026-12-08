"""Measure two-level working sets against independently uniform replacement."""
from random import Random
from statistics import mean
import sys
from cache_revision_lab import CONFIGS, belady_misses


def trial(cfg, seed, b, extra, delay, block, shape):
    c, k, n = cfg
    rng = Random(seed)
    h = c - b
    pool = list(range(h, h + b + extra))
    ring = 0
    edge = 0
    wait = 0
    hits = 0
    burst = 0
    trace = []
    cache, order = set(), []
    misses = 0
    current = pool[:b]
    reserve = pool[b:]
    for i in range(n):
        if burst or wait >= delay or hits >= h:
            if not burst:
                burst = block
            burst -= 1
            if shape == "churn":
                if edge % b == 0:
                    loc = (edge // b) % b
                    new = reserve.pop(0)
                    reserve.append(current[loc])
                    current[loc] = new
                key = current[edge % b]
            elif shape == "ping":
                lo = (edge // b) % 2
                offset = (edge % b) if (edge // (2 * b)) % 2 == 0 else b-1-(edge%b)
                key = pool[(lo * b + offset) % len(pool)]
            else:
                key = pool[edge % len(pool)]
            edge += 1
            wait = 0
            hits = 0
        else:
            key = ring % h
            ring += 1
            wait += 1
        if key in cache:
            hits += 1
        else:
            misses += 1
            hits = 0
            if len(cache) == c:
                j = rng.randrange(c)
                cache.remove(order[j])
                order[j] = order[-1]
                order.pop()
            order.append(key)
            cache.add(key)
        trace.append(key)
    return 100 * (1 - belady_misses(trace, c) / misses)


if __name__ == "__main__":
    samples = int(sys.argv[1])
    for cfg in CONFIGS:
        c, k, n = cfg
        bests = []
        for b in [max(1, c//16), max(2, c//8), max(3, c//4), c//2]:
            for ex in [max(1,b//2), b, 2*b]:
                for size in sorted({1, max(1,b//2), b, 2*b}):
                    for delay in sorted({max(1, round(size * d * n / (b * c)))
                                         for d in (.3, 1, 3)}):
                        for shape in ('cycle','churn','ping'):
                            if shape=='ping' and ex!=b:
                                continue
                            avg = mean(trial(cfg, 9217+s, b, ex, delay, size, shape)
                                       for s in range(samples))
                            bests.append((round(avg,3), b, ex, delay, size, shape))
        print(c, sorted(bests,reverse=True)[:8], flush=True)
