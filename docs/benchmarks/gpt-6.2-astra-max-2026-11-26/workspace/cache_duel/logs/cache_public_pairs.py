"""Seed-paired public scores. Compare the matched means with the spar reports."""
import argparse
import hashlib
import json
from random import Random
from statistics import mean
from cache_revision_lab import CONFIGS, PUBLIC, ROOT, attack, defense, sequence, module, belady_misses


def aggregate(nums):
    avg=mean(nums)
    rng=Random(718230)
    boots=sorted(mean(rng.choices(nums,k=len(nums))) for _ in range(2000))
    return dict(mean=avg, lower=boots[int(.025*len(boots))], upper=boots[int(.975*len(boots))])


def summarize(rows):
    per_seed={}
    for r in rows:
        group = per_seed.setdefault(r["seed"],[[],[]])
        for i in range(2):
            group[i].append((r["attack"][i]+r["defense"][i])/2)
    old=[mean(x[0]) for x in per_seed.values()]
    new=[mean(x[1]) for x in per_seed.values()]
    return dict(old=mean(old),new=mean(new),delta=aggregate([b-a for a,b in zip(old,new)]))


if __name__=="__main__":
    ap=argparse.ArgumentParser()
    ap.add_argument("group",choices=["matched","holdout"])
    a=ap.parse_args()
    source=ROOT/"results"/"20261126-003759-1795624679386385700"/"spar.json"
    used=set(json.loads(source.read_text(encoding="utf-8"))["seeds"])
    if a.group=="matched":
        seeds=sorted(used)
    else:
        rng=Random(9738179600)
        seeds=[]
        while len(seeds)<128:
            s=rng.randrange(1,2**31)
            if s not in used:
                seeds.append(s)
                used.add(s)
    previous,final=module("old"),module("new")
    variants=(previous,final)
    rows=[]
    for name in PUBLIC:
        for cfg in CONFIGS:
            section=[]
            for seed in seeds:
                tr=list(sequence(name,cfg,seed,previous))
                opt=belady_misses(tr,cfg[0])
                record=dict(seed=seed,case=name,c=cfg[0],
                            attack=[attack(v.Attacker,cfg,seed,name)[0] for v in variants],
                            defense=[100*opt/defense(v.Defender,tr,cfg,seed) for v in variants])
                section.append(record)
            rows.extend(section)
            for field in ["attack","defense"]:
                print(name,cfg[0],field,[round(mean(r[field][i] for r in section),4)
                                           for i in range(2)],flush=True)
    result = dict(seeds=seeds,summary=summarize(rows),rows=rows,
                  source_sha256=hashlib.sha256((ROOT.parent/"submissions"/"cache_duel.py").read_bytes()).hexdigest())
    (ROOT/"results"/("revision_public_"+a.group+".json")).write_text(json.dumps(result),encoding="utf-8")
    print(result["summary"],flush=True)
