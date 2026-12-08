"""Compare working-set controllers. The diagnostic 'count' knows only the hole count."""
from random import Random
from statistics import mean
import math
import sys
from cache_revision_lab import CONFIGS, belady_misses


def trial(cfg, seed, scale, policy, samples=48):
    c,k,n = cfg
    rng, filter_rng = Random(seed), Random(seed + 98765)
    pages = list(range(c))
    cache = set(pages)
    inventory = list(pages)
    reserve = list(range(c,k))
    j = 0
    bits = [1 << i for i in range(c)]
    particles = [0] * samples
    trace = pages[:]
    m = c
    cursor = 0
    last = c - 1
    hits = 0
    last_inject = -2*c
    h = 0
    for t in range(c,n):
        oldbit = bits[last]
        target = scale * c * math.sqrt(c / (2 * n))
        target *= min(1, (n-t) / (0.6 * c * math.sqrt(n/c)))
        if policy == "count":
            h = sum(x not in cache for x in pages)
        elif policy == "filter":
            h = sum(map(int.bit_count, particles)) / samples
        elif policy == "age":
            h = min(c, max(0, (m-at_start - 1) / 2)) if t > 2*c else 0
        if h < target and t-last_inject > 1 or (hits >= c-1 and n-t>c):
            last_inject = t
            slot = (cursor-1) % c
            pages[slot],reserve[j] = reserve[j],pages[slot]
            j=(j+1)%len(reserve)
            if policy=="filter":
                b=bits[slot]
                particles=[s|b for s in particles]
            key=pages[slot]
            hits=0
        else:
            slot=cursor
            key=pages[slot]
            cursor=(cursor+1)%c
        if cursor==0 or t==c:
            at_start = m
        b=bits[slot]
        miss=key not in cache
        if policy=="filter":
            kept=[s for s in particles if bool(s&b)==miss]
            if not kept:
                kept=[(s|b) if miss else (s & ~b) for s in particles]
            if len(kept)<samples:
                kept+=filter_rng.choices(kept,k=samples-len(kept))
            if miss:
                updated=[]
                for s in kept:
                    u=bits[filter_rng.randrange(c)]
                    updated.append((s & ~b)|(u if not s&u else 0))
                particles=updated
            else:
                particles=kept
        if miss:
            i=rng.randrange(c)
            cache.remove(inventory[i])
            inventory[i]=inventory[-1]
            inventory[-1]=key
            cache.add(key)
            hits=0
            m+=1
        else:
            hits+=1
        last=slot
        trace.append(key)
    return 100*(1-belady_misses(trace,c)/m)


if __name__ == "__main__":
    model=sys.argv[1]
    cnt=int(sys.argv[2])
    for scale in [0.5,0.7,0.85,1,1.2,1.5]:
        print(model,scale,[round(mean(trial(cfg,s,scale,model) for s in range(231,231+cnt)),3)
                           for cfg in CONFIGS],flush=True)
