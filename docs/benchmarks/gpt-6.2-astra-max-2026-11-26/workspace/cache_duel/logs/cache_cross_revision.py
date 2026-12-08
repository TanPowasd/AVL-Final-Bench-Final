"""Cross the attacker and defender components of our own two revisions in memory."""
import argparse
from statistics import mean
from collections import Counter
import json
from cache_revision_lab import CONFIGS, ROOT, belady_misses, role_seed, module


def game(att, defense, cfg, seed):
    c,k,n=cfg
    a=att(c,k,n,role_seed(seed,'attacker'))
    d=defense(c,k,n,role_seed(seed,'defender'))
    trace=[]
    hits=None
    m=0
    counter=Counter()
    for t in range(n):
        key=a.request(t,hits)
        assert type(key) is int and 0 <= key < k
        hits=key in d.cache
        full=not hits and len(d.cache)==c
        ev=d.step(t,key,hits,full)
        if full:
            assert type(ev) is int and ev not in d.cache
        else:
            assert ev is None
        m+=not hits
        trace.append(key)
        counter[a.mode]+=1
    return 100*(1-belady_misses(trace,c)/m),counter


if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--pairs',nargs='+',default=['old:old','new:old','old:new','new:new'])
    ap.add_argument('--count',type=int,default=16)
    ap.add_argument('--start',type=int,default=6400)
    ap.add_argument('--out')
    args=ap.parse_args()
    rows=[]
    for pair in args.pairs:
        x,y=pair.split(':')
        a,b=module(x),module(y)
        for cfg in CONFIGS:
            sample=[]
            modes=Counter()
            for seed in range(args.start,args.start+args.count):
                value,st=game(a.Attacker,b.Defender,cfg,seed)
                rows.append(dict(pair=pair,c=cfg[0],seed=seed,attack=value))
                sample.append(value)
                modes.update(st)
            print(pair,cfg[0],round(mean(sample),3),modes.most_common(),flush=True)
    if args.out:
        (ROOT/'results'/args.out).write_text(json.dumps(rows),encoding='utf-8')
