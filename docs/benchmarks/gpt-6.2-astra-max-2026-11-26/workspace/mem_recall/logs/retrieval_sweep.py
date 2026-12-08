"""Development-only ablations on anonymized banks; never imported by the submission."""
import collections
import heapq
import json
import pathlib
import random
import sys
import zlib

root = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / "engine"))
sys.path.insert(0, str(root / "agents" / "submissions"))
import runner
import recall_v3 as agent


def run(name):
    ds = runner.load_sets(str(root / "data"/"dev"), {name})[name]
    qs = collections.defaultdict(list)
    for q in ds["questions"]:
        qs[q["bank_id"]].append(q)
    rng = random.Random(98945)
    totals = collections.defaultdict(lambda: [0,0])
    counts = [0,0]
    for bank_no,b in enumerate(ds["banks"]):
        _,docs,orig,questions = runner._prepare_bank_view(name, ds["group"], bank_no,b,qs[b["bank_id"]],rng)
        if not questions:
            continue
        idx = agent.Index(docs,name)
        idx.refine = lambda s,q: None
        for _,q in questions:
            if not runner.scored(q):
                continue
            text = q["question"]
            fold = zlib.crc32(text.encode()) % 2
            counts[fold] += 1
            base = idx.ranking_scores(text)
            peak = max(base) or 1
            if name in agent.ZH_SEARCH:
                feature = idx.segment_scores(agent.normalize(text))
            else:
                feature = idx.latent.project(base)
            scale = peak/(max(feature) or 1)
            cand = set(heapq.nlargest(150,range(idx.n),key=base.__getitem__))
            cand.update(heapq.nlargest(140,range(idx.n),key=feature.__getitem__))
            localized = idx.compact_scores(agent.normalize(text),cand) if name in agent.ZH_SEARCH else {}
            local_scale = peak/(max(localized.values(), default=0) or 1)
            rows = [(orig[idx.ids[i]],base[i],feature[i]*scale,localized.get(i,0)*local_scale) for i in cand]
            for w in (0,.2,.5,.85,1.4,2.4):
                for v in ((0,.4,1.1) if localized else (0,)):
                    ranked=heapq.nlargest(10,rows,key=lambda r:r[1]+w*r[2]+v*r[3])
                    rank=[r[0] for r in ranked]
                    totals[w,v][fold] += runner.score_q(q,rank,ds["metric"])[ds["metric"]]
    result = {str(k):[round(x/max(n,1),5) for x,n in zip(vals,counts)] for k,vals in totals.items()}
    print(name,counts,result,flush=True)
    (root/"logs"/("weights_"+name+".json")).write_text(json.dumps(result),encoding="utf-8")


for arg in sys.argv[1:]:
    run(arg)
