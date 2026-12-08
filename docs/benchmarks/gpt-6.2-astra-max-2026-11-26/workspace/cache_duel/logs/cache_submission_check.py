"""Exercise the submitted program through the public engine's line protocol."""
import ast
import hashlib
import json
from pathlib import Path
import random
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "engine"))
from engine import Bot, belady_misses


def check(path, role, c, k, n, seed):
    rng = random.Random(seed + 1)
    bot = Bot(str(path), dict(role=role, cache_size=c, universe=k, length=n, seed=seed))
    assert not bot.dead
    peak = bot.used
    cache = []
    hits = None
    trace = []
    misses = 0
    try:
        for t in range(n):
            prev_used = bot.used
            if role == "attacker":
                action = bot.ask(dict(t=t, last_hit=hits, time_pool=bot.pool))
                key = action["key"]
                assert type(key) is int and 0 <= key < k
                hits = key in cache
                victim = rng.choice(cache) if not hits and len(cache) == c else None
            else:
                # Alternate between a full-universe random stream, cyclic
                # scans, and brief steps that repeat the preceding request.
                phase = (t // max(1, 3 * c)) % 4
                key = rng.randrange(k) if phase < 2 else t % (c + 1)
                if phase == 3 and t % 7 < 2 and trace:
                    key = trace[-1]
                hits = key in cache
                full_miss = not hits and len(cache) == c
                action = bot.ask(dict(t=t, key=key, hit=hits, need_evict=full_miss, time_pool=bot.pool))
                if full_miss:
                    victim = action["evict"]
                    assert type(victim) is int and victim in cache
                else:
                    assert action == {}
                    victim = None
            if victim is not None:
                cache.remove(victim)
            if not hits:
                cache.append(key)
                misses += 1
            trace.append(key)
            peak = max(peak, bot.used - prev_used)
            assert not bot.dead
        assert bot.ask({"t": n, "end": True}) == {}
        assert bot.proc.wait(timeout=2) == 0
        assert not bot.dead
        return dict(role=role, capacity=c, universe=k, length=n, seed=seed,
                    measured_seconds=round(bot.used, 6), max_step_seconds=round(peak, 6),
                    defender_misses=misses, opt_misses=belady_misses(trace, c))
    finally:
        bot.close()


if __name__ == "__main__":
    path = root.parent / "submissions" / "cache_duel.py"
    source = path.read_bytes()
    tree = ast.parse(source.decode("utf-8"), str(path))
    compile(tree, str(path), "exec")
    modules = sorted({name.name for node in ast.walk(tree) if isinstance(node, ast.Import)
                      for name in node.names}
                     | {node.module for node in ast.walk(tree) if isinstance(node, ast.ImportFrom)})
    assert set(modules) <= {"bisect", "json", "random", "sys"}
    configs = [(1, 2, 1), (1, 3, 84), (2, 3, 257), (3, 6, 813), (12, 18, 3),
               (8, 64, 3000), (32, 256, 5000), (64, 4096, 5000)]
    rows = [check(path, role, *cfg, 71993) for cfg in configs
            for role in ("attacker", "defender")]
    result = dict(sha256=hashlib.sha256(source).hexdigest(), imports=modules,
                  protocol_cases=len(rows), max_total_seconds=max(x["measured_seconds"] for x in rows),
                  max_single_step_seconds=max(x["max_step_seconds"] for x in rows), cases=rows)
    (root / "results" / "cache_duel_final_checks.json").write_text(
        json.dumps(result, indent=2), encoding="utf-8")
    print({name: value for name, value in result.items() if name != "cases"})
