"""Measure actual pipe timing under high eviction pressure, then profile locally."""
import cProfile
import json
from random import Random
import pstats
from cache_revision_lab import ROOT, belady_misses, defense, module
from engine import Bot


cfg=(64,4096,5000)
c,k,n=cfg
path=ROOT.parent/"submissions"/"cache_duel.py"
rows=[]
rng=Random(870931)
labels=rng.sample(range(k),k)
traces={"long_scan":[labels[i%k] for i in range(n)],
        "fresh_and_recent":[labels[rng.randrange(3*c)] if t%3 else labels[(3*c+t//3)%k]
                            for t in range(n)],
        "random_blocks":[]}
for j in range(0,n,c+2):
    perm=rng.sample(labels[:2*c],c+2)
    traces["random_blocks"].extend(perm[:n-j])
for name,trace in traces.items():
    bot=Bot(str(path),dict(role="defender",cache_size=c,universe=k,length=n,seed=1278798))
    cache=set()
    peak=bot.used
    misses=0
    try:
        for t,key in enumerate(trace):
            previous=bot.used
            hit=key in cache
            full=not hit and len(cache)==c
            reply=bot.ask(dict(t=t,key=key,hit=hit,need_evict=full,time_pool=bot.pool))
            if full:
                ev=reply["evict"]
                assert type(ev) is int and ev in cache
                cache.remove(ev)
            else:
                assert reply=={}
            cache.add(key)
            misses+=not hit
            peak=max(peak,bot.used-previous)
        assert bot.ask(dict(t=n,end=True))=={}
        assert not bot.dead
    finally:
        bot.close()
    r=dict(stream=name,steps=n,misses=misses,opt=belady_misses(trace,c),
           measured_seconds=bot.used,peak_step=peak)
    rows.append(r)
    print(name,misses,round(bot.used,4),round(peak,4),flush=True)
profile=cProfile.Profile()
profile.enable()
defense(module("new").Defender,traces["fresh_and_recent"],cfg,180173)
profile.disable()
stats=pstats.Stats(profile)
costs=[]
for (file,line,function),(primitive,calls,own,cumulative,_) in stats.stats.items():
    if file==str(path):
        costs.append(dict(function=function,line=line,calls=calls,own=own,cumulative=cumulative))
report=dict(cases=rows,hottest_by_self_time=sorted(costs,key=lambda x:-x["own"])[:8])
(ROOT/"results"/"revision_cost_profile.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
