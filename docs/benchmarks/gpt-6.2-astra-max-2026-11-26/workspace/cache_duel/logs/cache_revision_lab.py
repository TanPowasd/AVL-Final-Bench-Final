"""Paired measurements on the public rules and procedurally generated traces."""
import argparse
from bisect import bisect_right
from collections import Counter
import hashlib
import importlib.util
import json
from pathlib import Path
from random import Random
from statistics import mean
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "engine"))
from engine import belady_misses, role_seed

CONFIGS = [(8, 64, 3000), (32, 256, 5000), (64, 4096, 5000)]
PUBLIC = ("fifo", "marking", "rand", "lru")
STRESS = ("moving_perms", "offset_perms", "phase_mix", "bursts", "interleaved",
          "motif", "skew_shift", "conditional", "clockwork", "cold_loops", "self_trace")


def module(name):
    path = (ROOT.parent / "submissions" / "cache_duel.py" if name == "new"
            else ROOT / "agents" / "submissions" / "cache_verified_r2_candidate.py" if name == "guarded"
            else ROOT / "agents" / "submissions" / "cache_before_round2.py" if name == "old"
            else ROOT / "logs" / (name + ".py"))
    spec = importlib.util.spec_from_file_location(name, path)
    obj = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(obj)
    return obj


class PrefixCost:
    def __init__(self, c, k):
        self.lanes = [-2] * (c - 1)
        self.last = [-1] * k
        self.opt = 0

    def add(self, t, k):
        s = self.last[k]
        self.last[k] = t
        if s >= 0 and s == t - 1:
            return
        i = bisect_right(self.lanes, s + 1) - 1 if s >= 0 else -1
        if i >= 0:
            self.lanes.pop(i)
            self.lanes.append(t)
        else:
            self.opt += 1


def attack(bot_class, cfg, seed, opponent, prefix=False):
    c, k, n = cfg
    policy = bot_class(c, k, n, role_seed(seed, "attacker"))
    ds = role_seed(seed, "defender")
    rng = Random(ds * (31 if opponent == "marking" else 13) + (17 if opponent == "marking" else 5))
    cache = set()
    order = []
    marks = set()
    if opponent == "marking":
        dummy = list(range(c + 1))
        rng.shuffle(dummy)
    history = []
    snapshots = []
    cost = PrefixCost(c, k) if prefix else None
    miss, hit = 0, None
    modes = Counter()
    for t in range(n):
        key = policy.request(t, hit)
        assert type(key) is int and 0 <= key < k
        modes[policy.mode] += 1
        hit = key in cache
        if not hit:
            miss += 1
            if len(cache) >= c:
                if opponent == "marking":
                    if not cache - marks:
                        marks.clear()
                    victim = rng.choice(sorted(cache - marks))
                elif opponent == "rand":
                    i = rng.randrange(c)
                    victim = order[i]
                    order[i] = order[-1]
                    order.pop()
                else:
                    victim = order.pop(0)
                cache.remove(victim)
            cache.add(key)
            if opponent != "marking":
                order.append(key)
        elif opponent == "lru":
            order.remove(key)
            order.append(key)
        if opponent == "marking":
            marks.add(key)
        history.append(key)
        if prefix:
            cost.add(t, key)
            snapshots.append((cost.opt, miss))
    opt = belady_misses(history, c)
    if prefix:
        assert opt == cost.opt
    return 100 * (1 - opt / miss), opt, miss, snapshots, modes


def sequence(name, cfg, seed, old):
    c, k, n = cfg
    rng = Random(seed)
    if name in PUBLIC:
        s = role_seed(seed, "attacker")
        rng = Random(s * ({"fifo": 7, "marking": 31, "rand": 13, "lru": 1}[name])
                     + {"fifo": 1, "marking": 17, "rand": 5, "lru": 0}[name])
        order = list(range(c + 1))
        cold = 0
        for t in range(n):
            if name == "fifo":
                if rng.random() < .8:
                    yield rng.randrange(max(1, c // 2))
                else:
                    cold = (cold + 1) % (k - c // 2)
                    yield c // 2 + cold
            elif name == "marking":
                if t % len(order) == 0:
                    rng.shuffle(order)
                yield order[t % len(order)]
            elif name == "rand":
                yield rng.randrange(min(k, 2 * c))
            else:
                yield t % (c + 1)
        return
    if name == "self_trace":
        a = old.Attacker(c, k, n, role_seed(seed, "attacker"))
        d = old.Defender(c, k, n, role_seed(seed, "defender"))
        hit = None
        for t in range(n):
            key = a.request(t, hit)
            hit = key in d.cache
            d.step(t, key, hit, not hit and len(d.cache) == c)
            yield key
        return
    labels = rng.sample(range(k), k)
    q = c + 1
    pages = labels[:q]
    spare = labels[q:]
    perm = pages[:]
    rng.shuffle(perm)
    i = rng.randrange(q)
    ring = labels[q:q + c // 2 + 1]
    j = 0
    motif = rng.choices(pages, k=3 * c) + pages
    flips = [rng.randrange(4) for _ in range(c)]
    prev = pages[0]
    for t in range(n):
        if name in ("moving_perms", "offset_perms"):
            if i >= q:
                if name == "moving_perms":
                    for _ in range(max(1, c // 12)):
                        p, s = rng.randrange(q), rng.randrange(len(spare))
                        pages[p], spare[s] = spare[s], pages[p]
                perm = pages[:]
                rng.shuffle(perm)
                i = 0
            key = perm[i]
            i += 1
        elif name == "phase_mix":
            if t % (4 * c + 1) == 0:
                for p in rng.sample(range(c), max(1, c // 5)):
                    s = rng.randrange(len(spare))
                    pages[p], spare[s] = spare[s], pages[p]
                rng.shuffle(pages)
            if rng.random() < .38:
                key = pages[rng.randrange(max(2, c // 5))]
            else:
                i = (i + 1) % q
                key = pages[i]
        elif name == "bursts":
            if t % (5 * c + 7) == 0:
                rng.shuffle(labels)
                pages = labels[:c + 2]
            key = prev if rng.random() < .34 else pages[rng.randrange(len(pages))]
        elif name == "interleaved":
            if rng.random() < .67:
                key = pages[i % len(pages)]
                i += 1
            else:
                key = ring[j % len(ring)]
                j += 1
        elif name == "motif":
            key = motif[t % len(motif)]
        elif name == "skew_shift":
            if t % (19 * c) == 0:
                rng.shuffle(labels)
            key = labels[min(k - 1, int(2.8 * c * rng.random() ** 2.7))]
        elif name == "conditional":
            if prev == pages[0] or t % (3 * c + 1) == 0:
                i = rng.randrange(q)
            i = (i + (1 if flips[t % c] else 3)) % q
            key = pages[i]
        elif name == "clockwork":
            if t % (3 * c) < 2 * c:
                key = pages[t % q]
            else:
                key = labels[q + t % (q + 1)]
        else:
            if rng.random() < .57:
                key = pages[rng.randrange(max(1, c // 2))]
            elif rng.random() < .55:
                i += 1
                key = labels[c + i % (c + 5)]
            else:
                j += 1
                key = labels[3 * c + j % (2 * c + 1)]
        prev = key
        yield key


def defense(typ, trace, cfg, seed):
    c, k, n = cfg
    bot = typ(c, k, n, role_seed(seed, "defender"))
    cache = set()
    misses = 0
    for t, key in enumerate(trace):
        hit = key in cache
        full = len(cache) == c and not hit
        vic = bot.step(t, key, hit, full)
        if full:
            assert type(vic) is int and vic in cache
            cache.remove(vic)
        else:
            assert vic is None
        misses += not hit
        cache.add(key)
    return misses


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("kind", choices=("attack", "defense", "prefix"))
    ap.add_argument("--cases", nargs="+")
    ap.add_argument("--variants", nargs="+", default=["old", "new"])
    ap.add_argument("--count", type=int, default=12)
    ap.add_argument("--start", type=int, default=42000)
    ap.add_argument("--out")
    args = ap.parse_args()
    variants = [module(x) for x in args.variants]
    old = module("old")
    rows = []
    for name in args.cases or (STRESS if args.kind == "defense" else PUBLIC):
        for cfg in CONFIGS:
            results = []
            for seed in range(args.start, args.start + args.count):
                if args.kind == "defense":
                    tr = list(sequence(name, cfg, seed, old))
                    o = belady_misses(tr, cfg[0])
                    vals = [100 * o / defense(v.Defender, tr, cfg, seed) for v in variants]
                elif args.kind == "attack":
                    vals = [attack(v.Attacker, cfg, seed, name)[0] for v in variants]
                else:
                    sc, _, _, h, _ = attack(old.Attacker, cfg, seed, name, prefix=True)
                    scores = [100 * (1 - opt / miss) for opt, miss in h]
                    vals = [sc, max(scores), max(scores[len(h)//2:]), max(scores[-cfg[0]*4:])]
                results.append(vals)
                rows.append(dict(case=name, c=cfg[0], seed=seed, vals=vals))
            print(name, cfg[0], [round(mean(column), 3) for column in zip(*results)], flush=True)
    if args.out:
        out = ROOT / "results" / args.out
        out.write_text(json.dumps(dict(kind=args.kind, variants=args.variants, rows=rows)),
                       encoding="utf-8")
