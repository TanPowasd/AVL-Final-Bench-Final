"""Exercise near-full universes, partial warm-ups, and late phase transitions."""
from cache_revision_lab import *
from cache_cross_revision import game
from cache_other_defenders import Opponent


if __name__=="__main__":
    v=module("new")
    configs=[(1,2,1),(1,2,501),(2,3,3),(2,4,17),(3,4,904),(8,9,2050),
             (16,17,1001),(16,18,3999),(17,19,3031),(31,33,2101),(32,33,31),
             (32,34,32),(32,35,33),(32,40,34),(32,40,63),(64,65,999),(64,66,5101)]
    rows=[]
    for cfg in configs:
        for seed in [1151,83983,729721]:
            for case in ["self","mixed_marking","noisy_lru","mru_lru_mix"]:
                Opponent.kind=case
                d=v.Defender if case=="self" else Opponent
                score,modes=game(v.Attacker,d,cfg,seed)
                assert 0<=score<=100
                rows.append(dict(c=cfg[0],k=cfg[1],n=cfg[2],seed=seed,
                                 case=case,attack=score,modes=dict(modes)))
    dest=ROOT/"results"/"revision_boundaries.json"
    dest.write_text(json.dumps(rows))
    print(len(rows),"games",len(configs),"configurations")
