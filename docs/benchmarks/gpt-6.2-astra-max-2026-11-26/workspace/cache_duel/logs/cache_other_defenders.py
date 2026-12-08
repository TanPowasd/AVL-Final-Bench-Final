"""Compare our revisions against independent textbook and mixed eviction policies."""
from cache_revision_lab import *
from cache_cross_revision import game


class Opponent:
    kind = ""
    def __init__(self,c,k,n,seed):
        self.c=c
        self.cache=set()
        self.rng=Random(seed)
        self.order=[]
        self.freq={}
        self.bits=set()
        self.protected={}
        self.marked=set()
        self.age={}

    def step(self,t,key,hit,need):
        c=self.c
        if len(self.marked)==c and key not in self.marked:
            self.marked.clear()
        v=None
        if need:
            if self.kind=="second_chance":
                while self.order[0] in self.bits:
                    p=self.order.pop(0)
                    self.bits.remove(p)
                    self.order.append(p)
                v=self.order[0]
            elif self.kind=="segmented_lru":
                v=min(self.cache-self.protected.keys(),key=self.age.__getitem__)
            elif self.kind=="two_choices":
                v=min(self.rng.sample(self.order,2),key=self.age.__getitem__)
            elif self.kind=="noisy_lru":
                v=(min(self.cache,key=self.age.__getitem__) if self.rng.random()<.83
                   else self.rng.choice(self.order))
            elif self.kind=="mru_lru_mix":
                choose=min if self.rng.random()<.5 else max
                v=choose(self.cache,key=self.age.__getitem__)
            elif self.kind=="decayed_lfu":
                v=min(self.cache,key=lambda k:self.freq[k]*(.5**((t-self.age[k])/(3*c))))
            else:
                choices=self.cache-self.marked
                if self.rng.random()<.66:
                    v=min(choices,key=self.age.__getitem__)
                else:
                    v=self.rng.choice(sorted(choices))
            self.cache.remove(v)
            self.order.remove(v)
            self.bits.discard(v)
            self.protected.pop(v,None)
            self.freq.pop(v,None)
        if hit:
            self.protected.pop(key,None)
            self.protected[key]=None
            if len(self.protected)>max(1,c//2):
                del self.protected[next(iter(self.protected))]
        else:
            self.order.append(key)
        self.marked.add(key)
        self.bits.add(key)
        self.cache.add(key)
        self.freq[key]=1+self.freq.get(key,0)*(.5**((t-self.age.get(key,t))/(3*c)))
        self.age[key]=t
        return v


if __name__=="__main__":
    old,new=module("old"),module("guarded")
    rows=[]
    for kind in ["second_chance","segmented_lru","two_choices","noisy_lru",
                 "mru_lru_mix","decayed_lfu","mixed_marking"]:
        Opponent.kind=kind
        for cfg in CONFIGS:
            vals=[]
            for seed in range(8132290,8132322):
                score=[game(v.Attacker,Opponent,cfg,seed)[0] for v in [old,new]]
                vals.append(score)
                rows.append(dict(case=kind,c=cfg[0],seed=seed,score=score))
            print(kind,cfg[0],[round(mean(x),3) for x in zip(*vals)],flush=True)
    (ROOT/"results"/"revision_other_defenders.json").write_text(json.dumps(rows))
